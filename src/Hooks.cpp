#include "PCH.h"

#include "Hooks.h"
#include "I18n.h"

// FasterShadows.dll resolves the SKSE Menu Framework cimgui exports lazily via
// GetProcAddress. The original DLL is closed-source and only ships an old
// source snapshot, so we leave the file on disk untouched and replace its
// GetProcAddress import at runtime. Only the exports that carry text are
// wrapped; everything else is forwarded untouched.

namespace
{
    using GetProcAddressFn = FARPROC(WINAPI*)(HMODULE, LPCSTR);

    struct ImVec2
    {
        float x;
        float y;
    };

    // RenderFunction is a function pointer (void(__stdcall*)()); on x64 it is
    // an ordinary 8-byte pointer.
    using AddSectionItemFn = void (*)(const char*, void*);
    using TextVFn = void (*)(const char*, va_list);
    using LabelFn = void (*)(const char*);
    using CheckboxFn = bool (*)(const char*, bool*);
    using BeginComboFn = bool (*)(const char*, const char*, int);
    using SliderIntFn = bool (*)(const char*, int*, int, int, const char*, int);
    using SelectableBoolFn = bool (*)(const char*, bool, int, ImVec2);

    constexpr std::size_t kFormatBufferSize = 4096;
    constexpr std::size_t kMaxShims = 16;

    struct ShimEntry
    {
        const char* name;
        void* function;
    };

    std::atomic<bool> g_installed{ false };
    HMODULE g_target{ nullptr };
    HMODULE g_menuFramework{ nullptr };
    GetProcAddressFn g_realGetProcAddress{ nullptr };

    ShimEntry g_shims[kMaxShims]{};
    std::size_t g_shimCount{ 0 };

    AddSectionItemFn g_addSectionItem{ nullptr };
    TextVFn g_textDisabled{ nullptr };
    TextVFn g_textWrapped{ nullptr };
    LabelFn g_separatorText{ nullptr };
    CheckboxFn g_checkbox{ nullptr };
    BeginComboFn g_beginCombo{ nullptr };
    SliderIntFn g_sliderInt{ nullptr };
    SelectableBoolFn g_selectableBool{ nullptr };

    void CallTextV(TextVFn a_real, const char* a_fmt, va_list a_args)
    {
        if (!a_real) {
            return;
        }
        if (!a_fmt) {
            a_real(a_fmt, a_args);
            return;
        }

        // First try the format string itself, so parameterized entries keep
        // their arguments (for example "Now: lamps %u, sun %u.").
        if (const char* translated = I18n::Translate(a_fmt)) {
            a_real(translated, a_args);
            return;
        }

        // FasterShadows also passes already-built strings through "%s", such
        // as the "Takes effect after a restart." hint. Format once and look up
        // the result.
        if (std::strchr(a_fmt, '%')) {
            char buffer[kFormatBufferSize];
            va_list copy;
            va_copy(copy, a_args);
            const int length = std::vsnprintf(buffer, sizeof(buffer), a_fmt, copy);
            va_end(copy);

            if (length > 0 && static_cast<std::size_t>(length) < sizeof(buffer)) {
                const char* translated = I18n::Translate(buffer);
                if (translated) {
                    static_assert(sizeof(va_list) == sizeof(std::uintptr_t));
                    const char* slot = translated;
                    va_list fake = reinterpret_cast<va_list>(&slot);
                    a_real("%s", fake);
                    return;
                }
            }
        }

        a_real(a_fmt, a_args);
    }

    void ShimTextDisabledV(const char* a_fmt, va_list a_args)
    {
        CallTextV(g_textDisabled, a_fmt, a_args);
    }

    void ShimTextWrappedV(const char* a_fmt, va_list a_args)
    {
        CallTextV(g_textWrapped, a_fmt, a_args);
    }

    void ShimSeparatorText(const char* a_label)
    {
        if (g_separatorText) {
            g_separatorText(I18n::TranslateOrSelf(a_label));
        }
    }

    bool ShimCheckbox(const char* a_label, bool* a_value)
    {
        return g_checkbox ? g_checkbox(I18n::TranslateOrSelf(a_label), a_value) : false;
    }

    bool ShimBeginCombo(const char* a_label, const char* a_preview, int a_flags)
    {
        return g_beginCombo
            ? g_beginCombo(I18n::TranslateOrSelf(a_label), I18n::TranslateOrSelf(a_preview), a_flags)
            : false;
    }

    bool ShimSliderInt(const char* a_label, int* a_value, int a_min, int a_max, const char* a_format, int a_flags)
    {
        return g_sliderInt
            ? g_sliderInt(
                  I18n::TranslateOrSelf(a_label),
                  a_value,
                  a_min,
                  a_max,
                  I18n::TranslateOrSelf(a_format),
                  a_flags)
            : false;
    }

    bool ShimSelectableBool(const char* a_label, bool a_selected, int a_flags, ImVec2 a_size)
    {
        return g_selectableBool
            ? g_selectableBool(I18n::TranslateOrSelf(a_label), a_selected, a_flags, a_size)
            : false;
    }

    std::string TranslateSectionPath(const char* a_path)
    {
        std::string result;
        result.reserve(std::strlen(a_path) + 32);

        const std::string_view path{ a_path };
        std::size_t start = 0;
        for (;;) {
            const auto slash = path.find('/', start);
            const auto segment = path.substr(start, slash == std::string_view::npos ? std::string_view::npos : slash - start);
            const std::string key{ segment };
            if (const char* translated = I18n::Translate(key.c_str())) {
                result += translated;
            } else {
                result += segment;
            }
            if (slash == std::string_view::npos) {
                break;
            }
            result.push_back('/');
            start = slash + 1;
        }
        return result;
    }

    void ShimAddSectionItem(const char* a_path, void* a_renderer)
    {
        if (!g_addSectionItem) {
            return;
        }
        if (!a_path) {
            g_addSectionItem(a_path, a_renderer);
            return;
        }

        const auto translated = TranslateSectionPath(a_path);
        SKSE::log::info("AddSectionItem path: {} -> {}", a_path, translated);
        g_addSectionItem(translated.c_str(), a_renderer);
    }

    FARPROC WINAPI GetProcAddressShim(HMODULE a_module, LPCSTR a_name)
    {
        if (a_name && !IS_INTRESOURCE(a_name) && a_module && a_module == g_menuFramework) {
            for (std::size_t i = 0; i < g_shimCount; ++i) {
                if (std::strcmp(a_name, g_shims[i].name) == 0) {
                    return reinterpret_cast<FARPROC>(g_shims[i].function);
                }
            }
        }
        return g_realGetProcAddress(a_module, a_name);
    }

    std::uintptr_t* FindIatSlot(HMODULE a_module, std::string_view a_function)
    {
        if (!a_module) {
            return nullptr;
        }

        const auto base = reinterpret_cast<std::uint8_t*>(a_module);
        const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
            return nullptr;
        }

        const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE) {
            return nullptr;
        }

        const auto& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        if (directory.VirtualAddress == 0 || directory.Size == 0) {
            return nullptr;
        }

        const auto descriptors = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + directory.VirtualAddress);
        for (auto descriptor = descriptors; descriptor->Name != 0; ++descriptor) {
            const auto nameThunk = reinterpret_cast<const IMAGE_THUNK_DATA64*>(
                base + (descriptor->OriginalFirstThunk ? descriptor->OriginalFirstThunk : descriptor->FirstThunk));
            auto iatThunk = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + descriptor->FirstThunk);

            for (std::size_t i = 0; nameThunk[i].u1.AddressOfData != 0; ++i) {
                if (IMAGE_SNAP_BY_ORDINAL64(nameThunk[i].u1.Ordinal)) {
                    continue;
                }
                const auto imported = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + nameThunk[i].u1.AddressOfData);
                if (a_function == imported->Name) {
                    return reinterpret_cast<std::uintptr_t*>(&iatThunk[i].u1.Function);
                }
            }
        }

        return nullptr;
    }

    void AddShim(const char* a_name, void* a_shim, void* a_original)
    {
        if (!a_original) {
            SKSE::log::warn("SKSE Menu Framework has no export {}, left untranslated", a_name);
            return;
        }
        if (g_shimCount >= kMaxShims) {
            return;
        }
        g_shims[g_shimCount++] = ShimEntry{ a_name, a_shim };
    }

    void ResolveOriginals()
    {
        const auto resolve = [](const char* a_name) -> void* {
            return reinterpret_cast<void*>(g_realGetProcAddress(g_menuFramework, a_name));
        };

        g_addSectionItem = reinterpret_cast<AddSectionItemFn>(resolve("AddSectionItem"));
        g_textDisabled = reinterpret_cast<TextVFn>(resolve("igTextDisabledV"));
        g_textWrapped = reinterpret_cast<TextVFn>(resolve("igTextWrappedV"));
        g_separatorText = reinterpret_cast<LabelFn>(resolve("igSeparatorText"));
        g_checkbox = reinterpret_cast<CheckboxFn>(resolve("igCheckbox"));
        g_beginCombo = reinterpret_cast<BeginComboFn>(resolve("igBeginCombo"));
        g_sliderInt = reinterpret_cast<SliderIntFn>(resolve("igSliderInt"));
        g_selectableBool = reinterpret_cast<SelectableBoolFn>(resolve("igSelectable_Bool"));

        g_shimCount = 0;
        AddShim("AddSectionItem", reinterpret_cast<void*>(&ShimAddSectionItem), reinterpret_cast<void*>(g_addSectionItem));
        AddShim("igTextDisabledV", reinterpret_cast<void*>(&ShimTextDisabledV), reinterpret_cast<void*>(g_textDisabled));
        AddShim("igTextWrappedV", reinterpret_cast<void*>(&ShimTextWrappedV), reinterpret_cast<void*>(g_textWrapped));
        AddShim("igSeparatorText", reinterpret_cast<void*>(&ShimSeparatorText), reinterpret_cast<void*>(g_separatorText));
        AddShim("igCheckbox", reinterpret_cast<void*>(&ShimCheckbox), reinterpret_cast<void*>(g_checkbox));
        AddShim("igBeginCombo", reinterpret_cast<void*>(&ShimBeginCombo), reinterpret_cast<void*>(g_beginCombo));
        AddShim("igSliderInt", reinterpret_cast<void*>(&ShimSliderInt), reinterpret_cast<void*>(g_sliderInt));
        AddShim("igSelectable_Bool", reinterpret_cast<void*>(&ShimSelectableBool), reinterpret_cast<void*>(g_selectableBool));
    }
}

bool Hooks::Install()
{
    if (g_installed.load(std::memory_order_acquire)) {
        return true;
    }
    if (!I18n::Ready()) {
        return false;
    }

    if (!g_target) {
        g_target = GetModuleHandleW(L"FasterShadows.dll");
    }
    if (!g_target) {
        return false;
    }

    if (!g_menuFramework) {
        g_menuFramework = GetModuleHandleW(L"SKSEMenuFramework.dll");
    }
    if (!g_menuFramework) {
        SKSE::log::warn("SKSE Menu Framework is not loaded; Faster Shadows has no menu to translate");
        return false;
    }

    const auto slot = FindIatSlot(g_target, "GetProcAddress");
    if (!slot) {
        SKSE::log::error("could not find GetProcAddress in FasterShadows.dll's import table");
        return false;
    }

    const auto hookAddress = reinterpret_cast<std::uintptr_t>(&GetProcAddressShim);
    if (*slot == hookAddress) {
        g_installed.store(true, std::memory_order_release);
        return true;
    }

    if (!g_realGetProcAddress) {
        const auto kernel32 = GetModuleHandleW(L"kernel32.dll");
        g_realGetProcAddress = reinterpret_cast<GetProcAddressFn>(::GetProcAddress(kernel32, "GetProcAddress"));
    }
    if (!g_realGetProcAddress) {
        SKSE::log::error("could not resolve the real GetProcAddress");
        return false;
    }

    ResolveOriginals();
    if (g_shimCount == 0) {
        SKSE::log::error("none of the SKSE Menu Framework exports could be resolved");
        return false;
    }

    DWORD oldProtect = 0;
    if (!VirtualProtect(slot, sizeof(std::uintptr_t), PAGE_EXECUTE_READWRITE, &oldProtect)) {
        SKSE::log::error("VirtualProtect failed on the GetProcAddress import ({})", GetLastError());
        return false;
    }
    const auto previous = *slot;
    *slot = hookAddress;
    DWORD ignored = 0;
    VirtualProtect(slot, sizeof(std::uintptr_t), oldProtect, &ignored);
    FlushInstructionCache(GetCurrentProcess(), slot, sizeof(std::uintptr_t));

    if (*slot != hookAddress) {
        SKSE::log::error("the GetProcAddress import did not keep the shim");
        return false;
    }

    SKSE::log::info(
        "patched FasterShadows' GetProcAddress import ({:x} -> {:x}), {} text shims active",
        previous,
        hookAddress,
        g_shimCount);

    g_installed.store(true, std::memory_order_release);
    return true;
}

bool Hooks::Installed()
{
    return g_installed.load(std::memory_order_acquire);
}
