#pragma once

#include <atomic>
#include <mutex>
#include <optional>
#include <thread>

#include <pl/Config.hpp>
#include <pl/Mod.hpp>

#include "mod/Config.h"
#include "scanner/PackScanner.h"

namespace resource_pack_saver {

class ResourcePackSaverMod {
public:
    static ResourcePackSaverMod &instance();

    bool load();
    bool enable();
    bool disable();
    bool unload();

private:
    ResourcePackSaverMod();
    void scanAsync();
    void renderPending();
    void copyPending();
    void skipPending();
    void saveConfig();

    ll::mod::NativeMod &mSelf;
    std::optional<pl::config::ConfigFile<ModConfig>> mConfigFile;
    ModConfig mConfig{};
    std::mutex mMutex;
    std::optional<PackCandidate> mPending;
    std::thread mWorker;
    std::atomic_bool mStopping{false};
};

} // namespace resource_pack_saver
