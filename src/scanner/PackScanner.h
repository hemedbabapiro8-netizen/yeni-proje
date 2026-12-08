#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace resource_pack_saver {

struct PackCandidate {
    std::filesystem::path source;
    std::string key;
    std::string name;
    std::string uuid;
    std::string version;
    std::string description;
    std::uint64_t size = 0;
};

class PackScanner {
public:
    static std::vector<PackCandidate> scan(const std::filesystem::path &root,
                                           std::uint64_t maximumPackSize,
                                           std::string &error);
};

} // namespace resource_pack_saver
