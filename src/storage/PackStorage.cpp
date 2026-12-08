#include "storage/PackStorage.h"

#include <fstream>
#include <system_error>

namespace resource_pack_saver {
namespace {

bool safeRelative(const std::filesystem::path &path) {
    if (path.is_absolute()) return false;
    for (const auto &part : path) if (part == "..") return false;
    return true;
}

} // namespace

bool PackStorage::copyApproved(const PackCandidate &candidate,
                               const std::filesystem::path &dataDirectory,
                               std::uint64_t maximumStorageSize,
                               std::string &error) {
    error.clear();
    std::error_code ec;
    const auto destinationRoot = dataDirectory / "ResourcePacks";
    std::filesystem::create_directories(destinationRoot, ec);
    if (ec) { error = "Mod veri dizini oluşturulamadı: " + ec.message(); return false; }
    const auto destination = destinationRoot / candidate.uuid;
    const auto temporary = destinationRoot / (candidate.uuid + ".partial");
    std::filesystem::remove_all(temporary, ec);
    if (ec) { error = "Geçici kopya temizlenemedi: " + ec.message(); return false; }
    std::filesystem::create_directories(temporary, ec);
    if (ec) { error = "Geçici dizin oluşturulamadı: " + ec.message(); return false; }

    std::uint64_t stored = 0;
    for (std::filesystem::recursive_directory_iterator it(candidate.source, ec), end; it != end; it.increment(ec)) {
        if (ec) { error = "Kaynak okunamadı: " + ec.message(); break; }
        const auto relative = it->path().lexically_relative(candidate.source);
        if (!safeRelative(relative) || it->is_symlink(ec)) { error = "Güvensiz veya sembolik dosya yolu reddedildi"; break; }
        if (!it->is_regular_file(ec)) continue;
        const auto size = it->file_size(ec);
        if (ec || size > maximumStorageSize - stored) { error = "Depolama sınırı aşıldı veya dosya boyutu okunamadı"; break; }
        const auto out = temporary / relative;
        std::filesystem::create_directories(out.parent_path(), ec);
        if (ec) { error = "Hedef dizin oluşturulamadı: " + ec.message(); break; }
        std::ifstream input(it->path(), std::ios::binary);
        std::ofstream output(out, std::ios::binary | std::ios::trunc);
        if (!input || !output) { error = "Dosya kopyalama izni reddedildi: " + it->path().string(); break; }
        output << input.rdbuf();
        if (!output) { error = "Dosya kopyalama başarısız: " + it->path().string(); break; }
        if (std::filesystem::file_size(out, ec) != size || ec) { error = "Kopya boyutu doğrulanamadı"; break; }
        stored += size;
    }
    if (!error.empty()) { std::filesystem::remove_all(temporary, ec); return false; }
    std::filesystem::remove_all(destination, ec);
    if (ec) { error = "Eski paket değiştirilemedi: " + ec.message(); std::filesystem::remove_all(temporary, ec); return false; }
    std::filesystem::rename(temporary, destination, ec);
    if (ec) { error = "Paket son konumuna alınamadı: " + ec.message(); std::filesystem::remove_all(temporary, ec); return false; }
    return true;
}

} // namespace resource_pack_saver
