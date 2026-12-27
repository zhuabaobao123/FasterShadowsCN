#pragma once

namespace I18n
{
    // Loads FasterShadowsCN.json from the folder that contains this DLL.
    // Returns false when the file is missing, unreadable, or invalid; the
    // plugin then leaves the original English text in place.
    bool Load();

    // Exact lookup. Returns nullptr when the text has no entry.
    const char* Translate(const char* a_text);

    // Exact lookup with a fallback to the caller's own pointer.
    const char* TranslateOrSelf(const char* a_text);

    // True when a non-empty table is loaded.
    bool Ready();
}
