#include "GameInstall.hpp"
#include "AssetPack.hpp"
#include "Binary.hpp"
#include "Assets.hpp"
#include <fstream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace pc {
namespace {
// A range of a file, read on demand (the ROM is 128 MB, the data file 200 MB).
struct Range {
    std::uint64_t offset = 0, size = 0;
};

class Source {
public:
    explicit Source(const std::filesystem::path& path) : stream_(path, std::ios::binary | std::ios::ate) {
        if (!stream_) {
            throw std::runtime_error("Cannot open " + path.string());
        }
        size_ = std::uint64_t(stream_.tellg());
    }

    std::uint64_t size() const {
        return size_;
    }

    std::vector<std::uint8_t> read(Range r) {
        if (r.offset > size_ || r.size > size_ - r.offset) {
            throw std::runtime_error("File range out of bounds");
        }
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(r.size));
        stream_.clear();
        stream_.seekg(static_cast<std::streamoff>(r.offset));
        if (!stream_.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(r.size))) {
            throw std::runtime_error("Cannot read file");
        }
        return bytes;
    }

private:
    std::ifstream stream_;
    std::uint64_t size_ = 0;
};

void extract(Source& source, const std::map<std::string, Range>& files, const std::filesystem::path& folder) {
    for (const auto& [name, range] : files) {
        // Validate before touching disk, including Windows path aliases and streams.
        const auto key = assetKey(name);
        if (key.empty() || name.find_first_of(":\\") != std::string::npos ||
            name.find('\0') != std::string::npos || name.find("./") != std::string::npos ||
            name.find(" /") != std::string::npos || name.back() == '.' || name.back() == ' ') {
            throw std::runtime_error("Invalid resource path");
        }
        const auto path = folder / std::filesystem::path(assetFileName(name));
        std::filesystem::create_directories(path.parent_path());
        const auto bytes = source.read(range);
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out.write(reinterpret_cast<const char*>(bytes.data()),
                       static_cast<std::streamsize>(bytes.size()))) {
            throw std::runtime_error("Cannot write " + path.string());
        }
    }
}

// Nintendo DS ROM: file name table (directories, then names) and file
// allocation table (start and end of each file).
std::map<std::string, Range> romFiles(Source& rom) {
    const auto header = rom.read({0, 0x200});
    const Binary h(header);
    const Range fnt{h.u32(0x40), h.u32(0x44)}, fat{h.u32(0x48), h.u32(0x4c)};
    const auto names = rom.read(fnt), table = rom.read(fat);
    const Binary n(names), f(table);
    std::map<std::string, Range> files;
    const auto walk = [&](auto& self, unsigned directory, const std::string& path, int depth) -> void {
        if (depth > 16) {
            throw std::runtime_error("ROM directories too deep");
        }
        const std::size_t entry = 8 * (directory & 0xfff);
        std::size_t p = n.u32(entry);
        unsigned id = n.u16(entry + 4);
        for (;;) {
            const unsigned type = n.u8(p++);
            if (!type) {
                break;
            }
            const unsigned length = type & 0x7f;
            const auto bytes = n.slice(p, length);
            p += length;
            const std::string name(bytes.begin(), bytes.end());
            if (type & 0x80) {
                self(self, n.u16(p), path + name + "/", depth + 1);
                p += 2;
                continue;
            }
            const std::uint32_t start = f.u32(8 * id), end = f.u32(8 * id + 4);
            ++id;
            if (end < start || end > rom.size()) {
                throw std::runtime_error("Invalid ROM file range");
            }
            files.emplace(path + name, Range{start, end - start});
        }
    };
    walk(walk, 0xf000, "", 0);
    return files;
}

// Zip archive (the Android .obb): every file of its central directory (zip64
// too). Only files stored without compression can be copied: the data file
// keeps its sounds that way.
struct ZipEntry {
    Range range;
    bool stored = true;
};

std::map<std::string, ZipEntry> zipFiles(Source& zip) {
    const std::uint64_t tail = std::min<std::uint64_t>(zip.size(), 65536 + 22);
    const auto end = zip.read({zip.size() - tail, tail});
    std::size_t record = std::string::npos;
    if (end.size() < 22) {
        throw std::runtime_error("Truncated zip archive");
    }
    for (std::size_t i = end.size() - 22; i + 1 > 0; --i) {
        if (end[i] == 0x50 && end[i + 1] == 0x4b && end[i + 2] == 5 && end[i + 3] == 6) {
            record = i;
            break;
        }
    }
    if (record == std::string::npos) {
        throw std::runtime_error("Not a zip archive");
    }
    const Binary e(end);
    std::uint64_t count = e.u16(record + 10), size = e.u32(record + 12), offset = e.u32(record + 16);
    if ((count == 0xffff || offset == 0xffffffff) && record >= 20 && e.u32(record - 20) == 0x07064b50) {
        const auto zip64 = zip.read({e.u64(record - 12), 56});
        const Binary z(zip64);
        if (z.u32(0) != 0x06064b50) {
            throw std::runtime_error("Invalid zip64 directory");
        }
        count = z.u64(32);
        size = z.u64(40);
        offset = z.u64(48);
    }
    const auto directory = zip.read({offset, size});
    const Binary d(directory);
    std::map<std::string, ZipEntry> files;
    std::size_t p = 0;
    for (std::uint64_t i = 0; i < count; ++i) {
        if (d.u32(p) != 0x02014b50) {
            throw std::runtime_error("Invalid zip directory");
        }
        const unsigned method = d.u16(p + 10);
        std::uint64_t packed = d.u32(p + 20), unpacked = d.u32(p + 24), local = d.u32(p + 42);
        const unsigned nameLength = d.u16(p + 28), extra = d.u16(p + 30), comment = d.u16(p + 32);
        const auto bytes = d.slice(p + 46, nameLength);
        const std::string name(bytes.begin(), bytes.end());
        // Zip64 sizes and offset, in that order, for the fields that do not fit.
        for (std::size_t x = p + 46 + nameLength; x + 4 <= p + 46 + nameLength + extra;) {
            const unsigned id = d.u16(x), length = d.u16(x + 2);
            if (id == 1) {
                std::size_t at = x + 4;
                if (unpacked == 0xffffffff) {
                    unpacked = d.u64(at);
                    at += 8;
                }
                if (packed == 0xffffffff) {
                    packed = d.u64(at);
                    at += 8;
                }
                if (local == 0xffffffff) {
                    local = d.u64(at);
                }
            }
            x += 4 + length;
        }
        p += 46 + nameLength + extra + comment;
        if (name.empty() || name.back() == '/') {
            continue;
        }
        ZipEntry entry;
        entry.stored = method == 0 && packed == unpacked;
        if (entry.stored) {
            const auto header = zip.read({local, 30});
            const Binary h(header);
            if (h.u32(0) != 0x04034b50) {
                throw std::runtime_error("Invalid zip entry");
            }
            entry.range = {local + 30 + h.u16(26) + h.u16(28), unpacked};
        }
        files.emplace(name, entry);
    }
    return files;
}

std::string lowerCase(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') {
            c = char(c - 'A' + 'a');
        }
    }
    return text;
}

constexpr const char* mobilePrefix = "data/SOUND/MOBILE/";
} // namespace

std::string romGameCode(const std::filesystem::path& path) {
    try {
        Source rom(path);
        if (rom.size() < 0x200) {
            return {};
        }
        const auto header = rom.read({0, 0x200});
        // Header checksum (CRC-16 of 0x000-0x15d), present in every DS ROM.
        std::uint16_t crc = 0xffff;
        for (std::size_t i = 0; i < 0x15e; ++i) {
            crc ^= header[i];
            for (int bit = 0; bit < 8; ++bit) {
                crc = (crc & 1) ? std::uint16_t((crc >> 1) ^ 0xa001) : std::uint16_t(crc >> 1);
            }
        }
        if (crc != Binary(header).u16(0x15e)) {
            return {};
        }
        return std::string(header.begin() + 12, header.begin() + 16);
    } catch (const std::exception&) {
        return {};
    }
}

static std::map<std::string, Range> validatedRom(const std::filesystem::path& path, Source& rom) {
    const auto code = romGameCode(path);
    if (code.empty()) {
        throw std::runtime_error(path.string() + " is not a Nintendo DS ROM");
    }
    if (code != europeanGameCode) {
        throw std::runtime_error(path.string() + " is not the European Dragon Quest V (game code " + code +
                                 ", expected YV5P)");
    }
    auto files = romFiles(rom);
    if (!files.contains("data/SOUND/sound_data.sdat")) {
        throw std::runtime_error("The ROM has no game data");
    }
    return files;
}

void extractRom(const std::filesystem::path& path, const std::filesystem::path& folder) {
    Source rom(path);
    extract(rom, validatedRom(path, rom), folder);
}

// The sounds are in assets/sound (as in the Dragon Quest IV .obb); another
// layout is accepted when it has AKB recordings: those (and snd_vol.dat)
// are taken from any folder.
static std::map<std::string, Range> mobileFiles(const std::filesystem::path& path, Source& zip,
                                                std::size_t& recordings) {
    const auto entries = zipFiles(zip);
    std::map<std::string, Range> files;
    std::size_t compressed = 0;
    const std::string soundFolder = "assets/sound/";
    for (const auto& [name, entry] : entries) {
        const auto lower = lowerCase(name);
        if (lower.compare(0, soundFolder.size(), soundFolder) != 0 || lower.size() == soundFolder.size()) {
            continue;
        }
        if (!entry.stored) {
            ++compressed;
            continue;
        }
        files.emplace(mobilePrefix + name.substr(soundFolder.size()), entry.range);
        recordings += lower.ends_with(".akb");
    }
    if (!recordings) {
        files.clear();
        for (const auto& [name, entry] : entries) {
            const auto lower = lowerCase(name);
            const auto base = name.substr(name.find_last_of('/') + 1);
            if (!lower.ends_with(".akb") && lowerCase(base) != "snd_vol.dat") {
                continue;
            }
            if (!entry.stored) {
                ++compressed;
                continue;
            }
            if (files.emplace(mobilePrefix + base, entry.range).second) {
                recordings += lower.ends_with(".akb");
            }
        }
    }
    if (!recordings) {
        throw std::runtime_error(
            path.string() +
            " does not contain the sounds of the Android version of Dragon Quest V (no AKB recordings" +
            (compressed ? ", " + std::to_string(compressed) + " compressed files skipped)" : ")"));
    }
    return files;
}

std::size_t extractMobileSounds(const std::filesystem::path& path, const std::filesystem::path& folder) {
    Source zip(path);
    std::size_t recordings = 0;
    extract(zip, mobileFiles(path, zip, recordings), folder);
    return recordings;
}

static void indexRanges(InstallFiles& files, const std::shared_ptr<Source>& src,
                        const std::map<std::string, Range>& ranges) {
    for (const auto& [name, r] : ranges) {
        auto key = assetKey(name);
        if (key.empty() || key.find('\0') != std::string::npos || r.offset > src->size() ||
            r.size > src->size() - r.offset) {
            throw std::runtime_error("Invalid resource entry");
        }
        files[key] = [src, range = r] { return src->read(range); };
    }
}

void indexRom(const std::filesystem::path& path, InstallFiles& files) {
    auto src = std::make_shared<Source>(path);
    indexRanges(files, src, validatedRom(path, *src));
}

void indexInstalledGame(const std::filesystem::path& path, InstallFiles& files) {
    auto src = std::make_shared<Source>(path);
    for (const auto& e : readAssetIndex(path)) {
        if (assetKey(e.name) != e.name || files.contains(e.name)) {
            throw std::runtime_error("Invalid asset key");
        }
        files[e.name] = [src, range = Range{e.offset, e.size}, hash = e.hash] {
            auto bytes = src->read(range);
            if (assetHash(bytes) != hash) {
                throw std::runtime_error("Invalid installed resource");
            }
            return bytes;
        };
    }
}

void indexMobileSounds(const std::filesystem::path& path, InstallFiles& files) {
    auto src = std::make_shared<Source>(path);
    std::size_t recordings = 0;
    indexRanges(files, src, mobileFiles(path, *src, recordings));
}
} // namespace pc
