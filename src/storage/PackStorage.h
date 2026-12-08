#pragma once

#include "scanner/PackScanner.h"

namespace resource_pack_saver {

class PackStorage {
public:
    static bool copyApproved(const PackCandidate &candidate,
                             const std::filesystem::path &dataDirectory,
                             std::uint64_t maximumStorageSize,
                             std::string &error);
};

} // namespace resource_pack_saver
