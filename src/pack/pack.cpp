#include "pack.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>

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

struct Package::State {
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
    return package;
}

bool Package::read(const std::string &name, std::string &out) const {
    // Names as a script gives them: "./a/b" and "a\b" are "a/b".
    std::string plain = name;
    std::replace(plain.begin(), plain.end(), '\\', '/');
    while (plain.rfind("./", 0) == 0) plain.erase(0, 2);
    int index = mz_zip_reader_locate_file(&state_->zip, plain.c_str(), nullptr, 0);
    if (index < 0 || mz_zip_reader_is_file_a_directory(&state_->zip, static_cast<mz_uint>(index))) return false;
    std::size_t size = 0;
    void *data = mz_zip_reader_extract_to_heap(&state_->zip, static_cast<mz_uint>(index), &size, 0);
    if (data == nullptr) return false;
    out.assign(static_cast<const char *>(data), size);
    mz_free(data);
    return true;
}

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

bool packFolder(const std::filesystem::path &folder, std::string &out, std::string &error) {
    std::error_code failed;
    if (!std::filesystem::is_regular_file(folder / "main.nox", failed)) {
        error = folder.string() + " has no main.nox";
        return false;
    }
    std::vector<std::pair<std::string, std::string>> files;
    auto walk = std::filesystem::recursive_directory_iterator(folder, failed);
    for (auto it = std::filesystem::begin(walk); !failed && it != std::filesystem::end(walk); it.increment(failed)) {
        std::string leaf = it->path().filename().string();
        bool tools = it->is_directory() && it.depth() == 0 && leaf == "tools";
        if (leaf.rfind('.', 0) == 0 || tools) {
            if (it->is_directory()) it.disable_recursion_pending();
            continue;
        }
        if (!it->is_regular_file()) continue;
        std::string bytes;
        if (!readWhole(it->path(), bytes)) {
            error = "cannot read " + it->path().string();
            return false;
        }
        files.emplace_back(it->path().lexically_relative(folder).generic_string(), std::move(bytes));
    }
    if (failed) {
        error = "cannot read the folder " + folder.string();
        return false;
    }
    std::sort(files.begin(), files.end());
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

bool readWhole(const std::filesystem::path &path, std::string &out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return !file.bad();
}

bool writeWhole(const std::filesystem::path &path, const std::string &bytes) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(file.flush());
}

}  // namespace lucerna
