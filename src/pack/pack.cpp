#include "pack.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <string_view>

#include "../core/disk.hpp"
#include "miniz.h"

namespace lucerna {

namespace {

constexpr char kTailWord[] = "LUCERNA1";
constexpr std::size_t kTailSize = 16;

std::string tailOf(std::uint64_t length) {
    std::string tail;
    for (int i = 0; i < 8; i++) tail.push_back(static_cast<char>((length >> (8 * i)) & 0xff));
    tail.append(kTailWord, 8);
    return tail;
}

// The length of the package a tail of 16 bytes tells of; false if the
// bytes are no tail.
bool tailLength(const char *tail, std::uint64_t &length) {
    if (std::memcmp(tail + 8, kTailWord, 8) != 0) return false;
    length = 0;
    for (int i = 0; i < 8; i++) length |= static_cast<std::uint64_t>(static_cast<unsigned char>(tail[i])) << (8 * i);
    return true;
}

}  // namespace

bool isTest(const std::filesystem::path &file) { return file.filename().string().ends_with("_test.nox"); }

PackageInfo parseInfo(const std::string &text) {
    PackageInfo info;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(at, end - at);
        at = end + 1;
        std::size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        auto trimmed = [](std::string part) {
            const char *space = " \t\r";
            std::size_t from = part.find_first_not_of(space);
            if (from == std::string::npos) return std::string();
            return part.substr(from, part.find_last_not_of(space) - from + 1);
        };
        std::string key = trimmed(line.substr(0, colon));
        std::string value = trimmed(line.substr(colon + 1));
        if (key == "name") {
            // A name is a folder's: nothing in it that leads elsewhere.
            bool plain = !value.empty() && std::all_of(value.begin(), value.end(), [](unsigned char c) {
                return std::isalnum(c) || c == '_' || c == '-';
            });
            if (plain) info.name = value;
        } else if (key == "title") {
            info.title = value;
        } else if (key == "engine") {
            info.engine = value;
        } else if (key == "base") {
            info.base = value;
        }
    }
    return info;
}

std::string infoText(const PackageInfo &info) {
    std::string text;
    if (!info.name.empty()) text += "name: " + info.name + "\n";
    if (!info.title.empty()) text += "title: " + info.title + "\n";
    if (!info.engine.empty()) text += "engine: " + info.engine + "\n";
    return text;
}

bool laterVersion(const std::string &a, const std::string &b) {
    auto numbers = [](const std::string &version) {
        std::vector<long> parts;
        long part = 0;
        for (char c : version) {
            if (c == '.') {
                parts.push_back(part);
                part = 0;
            } else if (c >= '0' && c <= '9') {
                part = part * 10 + (c - '0');
            }
        }
        parts.push_back(part);
        return parts;
    };
    std::vector<long> left = numbers(a);
    std::vector<long> right = numbers(b);
    left.resize(std::max(left.size(), right.size()), 0);
    right.resize(left.size(), 0);
    return left > right;
}

struct Package::State {
    PackageInfo info;
    std::string bytes;
    mz_zip_archive zip{};
    bool opened = false;
    ~State() {
        if (opened) mz_zip_reader_end(&zip);
    }
};

std::optional<Package> Package::open(std::string bytes, std::string &error) {
    Package package;
    package.state_ = std::make_shared<State>();
    State &state = *package.state_;
    state.bytes = std::move(bytes);
    if (!mz_zip_reader_init_mem(&state.zip, state.bytes.data(), state.bytes.size(), 0)) {
        error = "not a package (a zip archive)";
        return std::nullopt;
    }
    state.opened = true;
    if (mz_zip_reader_locate_file(&state.zip, "main.nox", nullptr, 0) < 0) {
        error = "the package has no main.nox at its root";
        return std::nullopt;
    }
    std::string text;
    if (package.read("package.txt", text)) state.info = parseInfo(text);
    return package;
}

bool Package::read(const std::string &name, std::string &out) const {
    // Names as a script gives them: "./a/b" and "a\b" are "a/b".
    std::string plain = name;
    std::replace(plain.begin(), plain.end(), '\\', '/');
    while (plain.starts_with("./")) plain.erase(0, 2);
    int index = mz_zip_reader_locate_file(&state_->zip, plain.c_str(), nullptr, 0);
    if (index < 0 || mz_zip_reader_is_file_a_directory(&state_->zip, static_cast<mz_uint>(index))) return false;
    // A file's packed bytes are in the package, and deflate makes no byte
    // into more than 1032 (a stored file is as long as it was): a file that
    // says otherwise of itself is broken or a trap, and the room it asks
    // for is not given.
    mz_zip_archive_file_stat stat{};
    if (!mz_zip_reader_file_stat(&state_->zip, static_cast<mz_uint>(index), &stat) ||
        stat.m_comp_size > state_->bytes.size() || stat.m_uncomp_size > stat.m_comp_size * 1032 + 64) {
        return false;
    }
    std::size_t size = 0;
    void *data = mz_zip_reader_extract_to_heap(&state_->zip, static_cast<mz_uint>(index), &size, 0);
    if (data == nullptr) return false;
    out.assign(static_cast<const char *>(data), size);
    mz_free(data);
    return true;
}

const PackageInfo &Package::info() const { return state_->info; }

std::vector<std::string> Package::names() const {
    std::vector<std::string> names;
    mz_uint count = mz_zip_reader_get_num_files(&state_->zip);
    for (mz_uint i = 0; i < count; i++) {
        if (mz_zip_reader_is_file_a_directory(&state_->zip, i)) continue;
        char name[1024];
        mz_zip_reader_get_filename(&state_->zip, i, name, sizeof name);
        names.emplace_back(name);
    }
    return names;
}

bool packFiles(const std::vector<std::pair<std::string, std::string>> &files, std::string &out, std::string &error) {
    mz_zip_archive zip{};
    if (!mz_zip_writer_init_heap(&zip, 0, 0)) {
        error = "cannot begin a package";
        return false;
    }
    for (const auto &[name, bytes] : files) {
        if (!mz_zip_writer_add_mem(&zip, name.c_str(), bytes.data(), bytes.size(), MZ_BEST_COMPRESSION)) {
            error = "cannot add " + name;
            mz_zip_writer_end(&zip);
            return false;
        }
    }
    void *data = nullptr;
    std::size_t size = 0;
    if (!mz_zip_writer_finalize_heap_archive(&zip, &data, &size)) {
        error = "cannot finish the package";
        mz_zip_writer_end(&zip);
        return false;
    }
    out.assign(static_cast<const char *>(data), size);
    mz_free(data);
    mz_zip_writer_end(&zip);
    return true;
}

std::filesystem::path folderName(const std::filesystem::path &folder) {
    return std::filesystem::absolute(folder / ".").lexically_normal().parent_path().filename();
}

// The files of a game's folder that a package of it holds, by name, and those of its base;
// package.txt goes into `info` instead.
static bool collect(const std::filesystem::path &folder, std::map<std::string, std::string> &files, PackageInfo &info, std::string &error) {
    std::error_code failed;
    auto walk = std::filesystem::recursive_directory_iterator(folder, failed);
    for (auto it = std::filesystem::begin(walk); !failed && it != std::filesystem::end(walk); it.increment(failed)) {
        std::string leaf = it->path().filename().string();
        // Its tools, its tests with what they go by (proofs, saved games)
        // and what its pictures and sounds are made with stay out of the
        // game.
        bool aside = it->is_directory() && it.depth() == 0 &&
                     (leaf == "tools" || leaf == "tests" || leaf == "art" || leaf == "extern");
        if (leaf.starts_with('.') || aside) {
            if (it->is_directory()) it.disable_recursion_pending();
            continue;
        }
        if (!it->is_regular_file()) continue;
        if (isTest(it->path())) continue;
        std::string name = it->path().lexically_relative(folder).generic_string();
        std::string bytes;
        if (!readWhole(it->path(), bytes)) {
            error = "cannot read " + it->path().string();
            return false;
        }
        if (name == "package.txt") {
            info = parseInfo(bytes);
        } else {
            files.emplace(std::move(name), std::move(bytes));
        }
    }
    if (failed) {
        error = "cannot read the folder " + folder.string();
        return false;
    }
    if (info.base.empty()) return true;
    const std::filesystem::path base = folder / pathOf(info.base);
    std::map<std::string, std::string> under;
    PackageInfo of;
    if (!collect(base, under, of, error)) return false;
    std::map<std::string, std::string> rest;
    for (auto &[name, bytes] : under) rest.emplace(files.contains(name) ? (folderName(base) / name).generic_string() : name, std::move(bytes));
    files.merge(rest);
    return true;
}

bool packFolder(const std::filesystem::path &folder, const std::string &engine, std::string &out,
                std::string &error) {
    std::error_code failed;
    if (!std::filesystem::is_regular_file(folder / "main.nox", failed)) {
        error = folder.string() + " has no main.nox";
        return false;
    }
    std::map<std::string, std::string> all;
    PackageInfo info;
    if (!collect(folder, all, info, error)) return false;
    std::vector<std::pair<std::string, std::string>> files(all.begin(), all.end());
    // With no name of its own, the folder's (if that can be a name).
    if (info.name.empty()) info.name = parseInfo("name: " + folderName(folder).string()).name;
    info.engine = engine;
    files.insert(files.begin(), {"package.txt", infoText(info)});
    return packFiles(files, out, error);
}

std::string fused(const std::string &program, const std::string &package) {
    std::size_t length = program.size();
    std::uint64_t old = 0;
    if (length >= kTailSize && tailLength(program.data() + length - kTailSize, old) && old + kTailSize <= length) {
        length -= static_cast<std::size_t>(old) + kTailSize;
    }
    return program.substr(0, length) + package + tailOf(package.size());
}

std::optional<std::string> fusedPackage(const std::filesystem::path &program) {
    std::ifstream file(program, std::ios::binary | std::ios::ate);
    if (!file) return std::nullopt;
    std::streamoff size = file.tellg();
    if (size < static_cast<std::streamoff>(kTailSize)) return std::nullopt;
    char tail[kTailSize];
    file.seekg(size - static_cast<std::streamoff>(kTailSize));
    file.read(tail, kTailSize);
    std::uint64_t length = 0;
    if (!file || !tailLength(tail, length)) return std::nullopt;
    if (length + kTailSize > static_cast<std::uint64_t>(size)) return std::nullopt;
    std::string bytes(static_cast<std::size_t>(length), '\0');
    file.seekg(size - static_cast<std::streamoff>(kTailSize + length));
    file.read(bytes.data(), static_cast<std::streamsize>(length));
    if (!file) return std::nullopt;
    return bytes;
}

}  // namespace lucerna
