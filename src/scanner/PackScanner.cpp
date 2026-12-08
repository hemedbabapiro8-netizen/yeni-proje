#include "scanner/PackScanner.h"

#include <fstream>
#include <system_error>

#include <nlohmann/json.hpp>

namespace resource_pack_saver {
namespace {

bool safeRelative(const std::filesystem::path &path) {
    for (const auto &part : path) {
        if (part == "..") return false;
    }
    return !path.is_absolute();
}

bool readString(const nlohmann::json &object, const char *key, std::string &out) {
    if (!object.contains(key) || !object.at(key).is_string()) return false;
    out = object.at(key).get<std::string>();
    return !out.empty();
}

bool isResourcePack(const nlohmann::json &manifest) {
    if (!manifest.contains("header") || !manifest.at("header").is_object()) return false;
    if (!manifest.contains("modules") || !manifest.at("modules").is_array()) return false;
    for (const auto &module : manifest.at("modules")) {
        if (module.is_object() && module.value("type", "") == "resources") return true;
    }
    return false;
}

bool calculateSize(const std::filesystem::path &root, std::uint64_t limit,
                   std::uint64_t &size, std::string &error) {
    std::error_code ec;
    if (!std::filesystem::is_directory(root, ec) || ec) {
        error = "Kaynak dizini okunamıyor: " + root.string();
        return false;
    }
    for (std::filesystem::recursive_directory_iterator it(root, ec), end; it != end; it.increment(ec)) {
        if (ec) { error = "Dizin tarama hatası: " + ec.message(); return false; }
        const auto relative = it->path().lexically_relative(root);
        if (!safeRelative(relative)) { error = "Güvensiz dosya yolu: " + relative.string(); return false; }
        if (it->is_symlink(ec)) { if (ec) { error = ec.message(); return false; } continue; }
        if (!it->is_regular_file(ec)) { if (ec) { error = ec.message(); return false; } continue; }
        const auto fileSize = it->file_size(ec);
        if (ec) { error = "Dosya boyutu okunamadı: " + it->path().string(); return false; }
        if (fileSize > limit - size) { error = "Paket boyutu sınırı aşıldı"; return false; }
        size += fileSize;
    }
    return true;
}

} // namespace

std::vector<PackCandidate> PackScanner::scan(const std::filesystem::path &root,
                                             std::uint64_t maximumPackSize,
                                             std::string &error) {
    std::vector<PackCandidate> result;
    error.clear();
    if (root.empty()) { error = "Kaynak dizini ayarlanmamış"; return result; }
    std::error_code ec;
    if (!std::filesystem::is_directory(root, ec) || ec) {
        error = "Kaynak dizinine erişim izni yok veya dizin bulunamadı";
        return result;
    }

    for (std::filesystem::directory_iterator it(root, ec), end; it != end; it.increment(ec)) {
        if (ec) { error = "Kaynak dizini okunamadı: " + ec.message(); return {}; }
        if (!it->is_directory(ec) || ec || it->is_symlink(ec)) continue;
        const auto manifestPath = it->path() / "manifest.json";
        std::ifstream stream(manifestPath, std::ios::binary);
        if (!stream) continue;
        try {
            nlohmann::json manifest;
            stream >> manifest;
            if (!isResourcePack(manifest)) continue;
            const auto &header = manifest.at("header");
            PackCandidate candidate;
            if (!readString(header, "uuid", candidate.uuid) ||
                !readString(header, "name", candidate.name)) continue;
            if (header.contains("version")) {
                candidate.version = header.at("version").dump();
            }
            if (header.contains("description") && header.at("description").is_string())
                candidate.description = header.at("description").get<std::string>();
            if (!calculateSize(it->path(), maximumPackSize, candidate.size, error)) continue;
            candidate.source = it->path();
            candidate.key = candidate.uuid + "|" + candidate.version + "|" + std::to_string(candidate.size);
            result.push_back(std::move(candidate));
        } catch (const std::exception &) {
            continue;
        }
    }
    return result;
}

} // namespace resource_pack_saver
