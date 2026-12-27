#include "PCH.h"

#include "Hooks.h"
#include "I18n.h"

namespace
{
    void SetupLog()
    {
        const auto logsFolder = SKSE::log::log_directory();
        if (!logsFolder) {
            SKSE::stl::report_and_fail("no log directory");
        }

        const auto path = *logsFolder / "FasterShadowsCN.log";
        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path.string(), true);
        auto logger = std::make_shared<spdlog::logger>("log", std::move(sink));
        spdlog::set_default_logger(std::move(logger));
        spdlog::set_level(spdlog::level::info);
        spdlog::flush_on(spdlog::level::info);
    }

    void OnMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        if (!a_msg) {
            return;
        }
        switch (a_msg->type) {
        case SKSE::MessagingInterface::kPostLoad:
        case SKSE::MessagingInterface::kPostPostLoad:
        case SKSE::MessagingInterface::kDataLoaded:
            if (I18n::Ready() && !Hooks::Installed()) {
                Hooks::Install();
            }
            break;
        default:
            break;
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    SetupLog();
    SKSE::log::info("FasterShadowsCN loading");

    // log = true would replace SetupLog's logger with CommonLib's own.
    SKSE::Init(a_skse, SKSE::InitInfo{ .log = false });

    if (I18n::Load()) {
        if (!Hooks::Install()) {
            SKSE::log::info("FasterShadows.dll or SKSE Menu Framework is not ready yet; will retry on messages");
        }
    } else {
        SKSE::log::warn("no translation table, Faster Shadows is left in English");
    }

    if (!SKSE::GetMessagingInterface()->RegisterListener(OnMessage)) {
        SKSE::log::error("failed to register the message listener");
        return false;
    }

    SKSE::log::info("FasterShadowsCN loaded");
    return true;
}
