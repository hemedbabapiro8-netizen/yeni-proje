#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include <pl/Config.hpp>

namespace resource_pack_saver {

struct ModConfig {
    int version = 1;
    bool enabled = true;
    bool automaticDetection = true;
    bool autoSave = false;
    bool notifications = true;
    std::uint64_t maximumPackSize = 512ULL * 1024ULL * 1024ULL;
    std::uint64_t maximumStorageSize = 2ULL * 1024ULL * 1024ULL * 1024ULL;
    std::string sourceDirectory;
    std::string lastSeenKey;
    bool notificationShown = false;
};

nlohmann::json makeDefaultConfigJson();
nlohmann::json makeConfigSchemaJson();

} // namespace resource_pack_saver

template <> struct pl::config::Schema<resource_pack_saver::ModConfig> {
    static constexpr std::string_view title = "Resource Pack Saver Config";
    static constexpr std::string_view description = "Only user-authorized readable directories may be scanned.";

    static constexpr FieldSchema field(std::string_view name) {
        if (name == "version") return {.title = "Schema version", .readOnly = true};
        if (name == "enabled") return {.title = "Enabled"};
        if (name == "automaticDetection") return {.title = "Automatic detection", .description = "Scan only the explicitly configured source directory."};
        if (name == "autoSave") return {.title = "Auto save", .description = "Kept false by default; confirmation is required before copying."};
        if (name == "notifications") return {.title = "Notifications"};
        if (name == "maximumPackSize") return {.title = "Maximum pack size in bytes", .minimum = 1};
        if (name == "maximumStorageSize") return {.title = "Maximum storage size in bytes", .minimum = 1};
        if (name == "sourceDirectory") return {.title = "Authorized source directory", .description = "Must be readable by the mod; do not enter a protected Minecraft private path."};
        if (name == "lastSeenKey") return {.title = "Last observed pack key", .readOnly = true};
        if (name == "notificationShown") return {.title = "Notification shown", .readOnly = true};
        return {};
    }
};
