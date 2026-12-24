#include "Assets.hpp"
#include "AssetPack.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace pc {
// Asset names are the ROM's byte strings (a few use Shift-JIS), compared case-insensitively.
std::string assetKey(std::string name) {
    for (char& c : name) {
        if (c == '\\') {
            c = '/';
        }
        if (c >= 'A' && c <= 'Z') {
            c += 'a' - 'A';
        }
    }
    if (name.empty() || name[0] == '/' || (name.size() > 1 && name[1] == ':')) {
        throw std::runtime_error("Absolute asset path rejected");
    }
    std::string result;
    std::size_t start = 0;
    while (start <= name.size()) {
        const auto end = std::min(name.find('/', start), name.size());
        const auto part = name.substr(start, end - start);
        if (part == "..") {
            throw std::runtime_error("Asset path traversal rejected");
        }
        if (!part.empty() && part != ".") {
            if (!result.empty()) {
                result += '/';
            }
            result += part;
        }
        start = end + 1;
    }
    return result;
}

// File names on disk keep non-ASCII bytes as %XX (see assetFileName).
std::string assetNameFromFile(const std::string& file) {
    std::string name;
    for (std::size_t i = 0; i < file.size(); ++i) {
        if (file[i] == '%' && i + 2 < file.size()) {
            name += static_cast<char>(std::stoi(file.substr(i + 1, 2), nullptr, 16));
            i += 2;
        } else {
            name += file[i];
        }
    }
    return name;
}

std::string assetFileName(const std::string& name) {
    static const char digits[] = "0123456789ABCDEF";
    std::string file;
    for (unsigned char c : name) {
        if (c >= 0x80 || c == '%') {
            file += '%';
            file += digits[c >> 4];
            file += digits[c & 15];
        } else {
            file += static_cast<char>(c);
        }
    }
    return file;
}

void Assets::add(const std::filesystem::path& root) {
    std::unordered_map<std::string, Entry> files;
    if (std::filesystem::is_regular_file(root)) {
        for (const auto& e : readAssetIndex(root)) {
            const auto name = assetKey(e.name);
            if (name != e.name || !files.emplace(name, Entry{root, e.offset, e.size, e.hash, true}).second) {
                throw std::runtime_error("Invalid or duplicate packed asset path: " + e.name);
            }
        }
    } else {
        if (!std::filesystem::is_directory(root)) {
            throw std::runtime_error("Assets directory missing: " + root.string());
        }
        for (const auto& entry : std::filesystem::recursive_directory_iterator(root)) {
            if (!entry.is_regular_file()) {
                continue;
            }
            const auto name =
                assetKey(assetNameFromFile(entry.path().lexically_relative(root).generic_string()));
            if (!files.emplace(name, Entry{entry.path()}).second) {
                throw std::runtime_error("Ambiguous asset name: " + name);
            }
        }
    }
    for (auto& [name, entry] : files) {
        files_.insert_or_assign(name, std::move(entry));
    }
}

std::vector<std::uint8_t> Assets::read(const std::string& name) const {
    const auto found = files_.find(assetKey(name));
    if (found == files_.end()) {
        throw std::runtime_error("Asset missing: " + name);
    }
    const auto& entry = found->second;
    std::ifstream stream(entry.path, std::ios::binary | std::ios::ate);
    if (!stream) {
        throw std::runtime_error("Cannot open asset: " + name);
    }
    const auto size = entry.packed ? std::streamoff(entry.size) : std::streamoff(stream.tellg());
    if (size < 0) {
        throw std::runtime_error("Cannot size asset: " + name);
    }
    std::vector<std::uint8_t> data(static_cast<std::size_t>(size));
    stream.seekg(static_cast<std::streamoff>(entry.offset));
    if (!stream.read(reinterpret_cast<char*>(data.data()), size)) {
        throw std::runtime_error("Cannot read asset: " + name);
    }
    if (entry.packed && assetHash(data) != entry.hash) {
        throw std::runtime_error("Asset checksum mismatch: " + name);
    }
    return data;
}

bool Assets::contains(const std::string& name) const {
    return files_.contains(assetKey(name));
}

std::vector<std::string> Assets::names() const {
    std::vector<std::string> result;
    result.reserve(files_.size());
    for (const auto& [name, entry] : files_) {
        result.push_back(name);
    }
    std::sort(result.begin(), result.end());
    return result;
}
} // namespace pc
