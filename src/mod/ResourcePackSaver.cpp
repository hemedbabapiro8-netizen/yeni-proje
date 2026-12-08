#include "mod/ResourcePackSaver.h"

#include <chrono>
#include <filesystem>
#include <string>
#include <vector>

#include <pl/ModMenu.hpp>

#include "storage/PackStorage.h"

namespace resource_pack_saver {
namespace {
constexpr std::string_view kModuleId = "resource_pack_saver";
constexpr std::string_view kScanButton = "resource_pack_saver.scan";
constexpr std::string_view kCopyButton = "resource_pack_saver.copy";
constexpr std::string_view kSkipButton = "resource_pack_saver.skip";

std::string formatBytes(std::uint64_t bytes) {
    if (bytes < 1024) return std::to_string(bytes) + " B";
    if (bytes < 1024 * 1024) return std::to_string(bytes / 1024) + " KiB";
    return std::to_string(bytes / (1024 * 1024)) + " MiB";
}
} // namespace

ResourcePackSaverMod &ResourcePackSaverMod::instance() {
    static ResourcePackSaverMod instance;
    return instance;
}

ResourcePackSaverMod::ResourcePackSaverMod() : mSelf(*ll::mod::NativeMod::current()) {}

void ResourcePackSaverMod::saveConfig() {
    if (mConfigFile) {
        mConfigFile->value() = mConfig;
        if (!mConfigFile->save()) mSelf.getLogger().error("Config kaydedilemedi");
    }
}

bool ResourcePackSaverMod::load() {
    auto &self = mSelf;
    std::error_code ec;
    std::filesystem::create_directories(self.getDataDir(), ec);
    if (ec) { self.getLogger().error("Data dizini oluşturulamadı: {}", ec.message()); return false; }
    std::filesystem::create_directories(self.getConfigDir(), ec);
    if (ec) { self.getLogger().error("Config dizini oluşturulamadı: {}", ec.message()); return false; }

    mConfigFile.emplace(ModConfig{}, self.getConfigDir() / "config.json", self.getConfigDir() / "config.schema.json");
    if (!mConfigFile->load()) { self.getLogger().error("Config yüklenemedi"); return false; }
    mConfig = mConfigFile->value();
    self.getLogger().info("{} yüklendi. Kaynak dizini yalnızca kullanıcı tarafından yapılandırılır.", self.getName());
    return true;
}

bool ResourcePackSaverMod::enable() {
    mStopping = false;
    if (!mConfig.enabled) return true;
    using namespace pl::modmenu;
    ModuleInfo module{
        .moduleId = std::string(kModuleId),
        .displayName = "Resource Pack Saver",
        .description = "Kullanıcının yetkilendirdiği dizinde Resource Pack arar; kopyalamadan önce onay ister.",
        .modId = mSelf.getId(),
        .defaultEnabled = true,
        .hideInHudEditor = true,
        .configs = {
            {"automaticDetection", "Automatic Detection", ConfigType::Toggle, "true"},
            {"autoSave", "Auto Save (disabled by safety policy)", ConfigType::Toggle, "false"},
            {"notifications", "Notifications", ConfigType::Toggle, "true"},
        },
        .onToggle = [this](std::string_view, bool enabled) { mConfig.enabled = enabled; saveConfig(); },
        .onConfigChanged = [this](std::string_view, std::string_view key, std::string_view value) {
            if (key == "automaticDetection") mConfig.automaticDetection = value == "true";
            if (key == "autoSave") mConfig.autoSave = false;
            if (key == "notifications") mConfig.notifications = value == "true";
            saveConfig();
        },
    };
    if (!registerModule(module)) {
        mSelf.getLogger().error("Mod Menu modülü kaydedilemedi");
        return false;
    }

    ButtonInfo scan{.buttonId = std::string(kScanButton), .moduleId = std::string(kModuleId),
                    .displayName = "Scan Now", .modId = mSelf.getId(), .label = "Scan Now",
                    .behavior = ButtonBehavior::Click,
                    .onEvent = [this](std::string_view, ButtonEvent event, float) { if (event == ButtonEvent::Click) scanAsync(); }};
    ButtonInfo copy{.buttonId = std::string(kCopyButton), .moduleId = std::string(kModuleId),
                    .displayName = "Kopyala", .modId = mSelf.getId(), .label = "Kopyala",
                    .behavior = ButtonBehavior::Click,
                    .onEvent = [this](std::string_view, ButtonEvent event, float) { if (event == ButtonEvent::Click) copyPending(); }};
    ButtonInfo skip{.buttonId = std::string(kSkipButton), .moduleId = std::string(kModuleId),
                    .displayName = "Atla", .modId = mSelf.getId(), .label = "Atla",
                    .behavior = ButtonBehavior::Click,
                    .onEvent = [this](std::string_view, ButtonEvent event, float) { if (event == ButtonEvent::Click) skipPending(); }};
    registerButton(scan); registerButton(copy); registerButton(skip);
    if (mConfig.automaticDetection) scanAsync();
    return true;
}

void ResourcePackSaverMod::scanAsync() {
    if (mWorker.joinable()) mWorker.join();
    const auto source = mConfig.sourceDirectory;
    const auto maxPack = mConfig.maximumPackSize;
    mWorker = std::thread([this, source, maxPack] {
        std::string error;
        auto candidates = PackScanner::scan(source, maxPack, error);
        {
            std::lock_guard lock(mMutex);
            if (mStopping) return;
            if (!error.empty()) { mSelf.getLogger().warn("Tarama başarısız: {}", error); return; }
            for (auto &candidate : candidates) {
                if (candidate.key == mConfig.lastSeenKey && mConfig.notificationShown) continue;
                mPending = candidate;
                mConfig.lastSeenKey = candidate.key;
                mConfig.notificationShown = true;
                saveConfig();
                mSelf.getLogger().info("Onay bekleyen paket: {} ({}; sürüm {})", candidate.name, formatBytes(candidate.size), candidate.version);
                break;
            }
        }
        renderPending();
    });
}

void ResourcePackSaverMod::renderPending() {
    std::lock_guard lock(mMutex);
    if (!mPending) return;
    std::vector<pl::modmenu::DrawCommand> commands;
    commands.push_back({.type = pl::modmenu::DrawCommandType::Text, .x = 40, .y = 80, .size = 24,
                        .color = 0xffffffff, .text = "Kopyalama onayı gerekli: " + mPending->name});
    commands.push_back({.type = pl::modmenu::DrawCommandType::Text, .x = 40, .y = 112, .size = 18,
                        .color = 0xffffffff, .text = "Boyut: " + formatBytes(mPending->size) + " | Sürüm: " + mPending->version});
    pl::modmenu::submitDrawCommands(kModuleId, commands);
}

void ResourcePackSaverMod::copyPending() {
    std::lock_guard lock(mMutex);
    if (!mPending) return;
    std::string error;
    if (!PackStorage::copyApproved(*mPending, mSelf.getDataDir(), mConfig.maximumStorageSize, error)) {
        mSelf.getLogger().error("Resource Pack kopyalanamadı: {}", error);
        return;
    }
    mSelf.getLogger().info("Resource Pack kopyalandı: {}", mPending->name);
    mPending.reset();
}

void ResourcePackSaverMod::skipPending() {
    std::lock_guard lock(mMutex);
    if (!mPending) return;
    mSelf.getLogger().info("Resource Pack kullanıcı tarafından atlandı: {}", mPending->name);
    mPending.reset();
}

bool ResourcePackSaverMod::disable() {
    mStopping = true;
    if (mWorker.joinable()) mWorker.join();
    pl::modmenu::unregisterButton(kScanButton);
    pl::modmenu::unregisterButton(kCopyButton);
    pl::modmenu::unregisterButton(kSkipButton);
    pl::modmenu::unregisterModule(kModuleId);
    return true;
}

bool ResourcePackSaverMod::unload() {
    if (mWorker.joinable()) mWorker.join();
    mConfigFile.reset();
    return true;
}

} // namespace resource_pack_saver
