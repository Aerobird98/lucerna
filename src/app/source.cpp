// Where a game is read from (source.hpp).
#include "source.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "../core/disk.hpp"
#include "../pack/pack.hpp"
#include "../script/library.hpp"
#include "../script/script.hpp"
#include "files.hpp"
#include "options.hpp"

namespace lucerna {

Script::FileReader scriptReader(Reader read) {
    return [read](const std::filesystem::path &path, std::string &out) { return read(textOf(path.generic_u8string()), out); };
}

Reader folderReader(const std::filesystem::path &folder) {
    Reader own = diskReader();
    std::string text;
    if (!own(textOf((folder / "package.txt").generic_u8string()), text) || parseInfo(text).base.empty()) return own;
    const std::filesystem::path base = folder / pathOf(parseInfo(text).base);
    return [folder, base, own, rest = folderReader(base)](const std::string &file, std::string &out) {
        if (own(file, out)) return true;
        std::filesystem::path within = pathOf(file).lexically_relative(folder);
        if (within.empty() || *within.begin() == "..") return false;
        // What the game has in the stead of this one goes by the name of the base.
        const std::filesystem::path name = folderName(base);
        if (*within.begin() == name) {
            const std::filesystem::path stead = within.lexically_relative(name);
            if (own(textOf((folder / stead).generic_u8string()), out)) within = stead;
        }
        return rest(textOf((base / within).generic_u8string()), out);
    };
}

// When a script of the game in [folder] (or a folder in it) last changed.
std::filesystem::file_time_type newestScript(const std::filesystem::path &folder) {
    std::filesystem::file_time_type newest{};
    std::error_code failed;
    for (std::filesystem::recursive_directory_iterator it(folder, failed), end; !failed && it != end; it.increment(failed)) {
        if (it->path().extension() != ".nox") continue;
        std::filesystem::file_time_type time = it->last_write_time(failed);
        if (!failed && time > newest) newest = time;
    }
    return newest;
}

// A package as a source; false and an error if the bytes are none.
bool fromPackage(std::string bytes, const std::string &name, Source &source, std::string &error) {
    std::optional<Package> package = Package::open(std::move(bytes), error);
    if (!package) return false;
    source.read = [package = *package](const std::string &file, std::string &out) { return package.read(file, out); };
    source.main = "main.nox";
    const PackageInfo &info = package->info();
    source.name = info.name.empty() ? name : info.name;
    // A package of a later engine may ask for what this one has not got.
    if (laterVersion(info.engine, LUCERNA_VERSION)) {
        source.refusal = "This game was made for Lucerna " + info.engine + ", and this is Lucerna " LUCERNA_VERSION ". Get the newer Lucerna to play it.";
    }
    return true;
}

// A package of the disk as a source.
bool fromFile(const std::filesystem::path &file, Source &source, std::string &error) {
    // (Through SDL, which finds a file of an Android package too.)
    std::string bytes;
    if (!diskReader()(textOf(file.generic_u8string()), bytes)) {
        error = "cannot read " + file.string();
        return false;
    }
    if (!fromPackage(std::move(bytes), file.stem().string(), source, error)) {
        error = file.string() + ": " + error;
        return false;
    }
    return true;
}

// The engine's own first screen (lib/launcher.nox), which offers the
// games there are.
Source launcher() {
    Source source;
    source.read = [](const std::string &file, std::string &out) {
        if (file != "main.nox") return false;
        out = librarySource("launcher");
        return true;
    };
    source.main = "main.nox";
    source.name = "launcher";
    source.launcher = true;
    return source;
}

std::filesystem::path gamesFolder() { return userFolder("games"); }

// What a package of the disk is called: its title, else its name, else its
// file's. Read once for a file as it is (its size and time), since the
// list is asked for again and again.
std::string titleOf(const std::filesystem::path &file) {
    struct Known {
        std::uintmax_t size;
        std::filesystem::file_time_type time;
        std::string title;
    };
    static std::map<std::filesystem::path, Known> known;
    std::error_code failed;
    std::uintmax_t size = std::filesystem::file_size(file, failed);
    std::filesystem::file_time_type time = std::filesystem::last_write_time(file, failed);
    auto found = known.find(file);
    if (found != known.end() && found->second.size == size && found->second.time == time) return found->second.title;
    std::string title = textOf(file.stem().u8string());
    std::string bytes;
    std::string error;
    if (readWhole(file, bytes)) {
        if (std::optional<Package> package = Package::open(std::move(bytes), error)) {
            const PackageInfo &info = package->info();
            if (!info.title.empty()) {
                title = info.title;
            } else if (!info.name.empty()) {
                title = info.name;
            }
        }
    }
    known[file] = {size, time, title};
    return title;
}

// The packages there are: beside the program, where it was started, and
// in the user's folder of games. Of two files of one name, the first found.
std::vector<Script::GameFile> gamesThere() {
    std::vector<std::filesystem::path> folders;
    std::error_code failed;
    if (std::filesystem::path own = ownProgram(); !own.empty()) folders.push_back(own.parent_path());
    folders.push_back(std::filesystem::current_path(failed));
    folders.push_back(gamesFolder());
    folders.push_back(sharedFolder());
    std::vector<Script::GameFile> games;
    std::vector<std::filesystem::path> stems;
    for (const std::filesystem::path &folder : folders) {
        for (const std::filesystem::path &found : filesIn(folder)) {
            if (found.extension() != kPackageExtension || std::find(stems.begin(), stems.end(), found.stem()) != stems.end()) continue;
            stems.push_back(found.stem());
            std::filesystem::path file = std::filesystem::absolute(found, failed);
            games.push_back({titleOf(file), textOf(file.u8string())});
        }
    }
    std::sort(games.begin(), games.end(),
              [](const Script::GameFile &a, const Script::GameFile &b) { return a.name < b.name; });
    return games;
}

namespace {

bool lookForSource(const Options &options, bool named, Source &source, std::string &error) {
    std::error_code failed;
    if (!named) {
        // The game fused to the program is the program.
        std::filesystem::path own = ownProgram();
        if (!own.empty()) {
            if (std::optional<std::string> bytes = fusedPackage(own)) {
                return fromPackage(std::move(*bytes), own.stem().string(), source, error);
            }
        }
    }
    std::filesystem::path main = options.main;
    if (std::filesystem::is_directory(main, failed)) main /= "main.nox";
    if (main.extension() == kPackageExtension) return fromFile(main, source, error);
    // No game named and none here: the games there are, to choose from.
    if (!named && !std::filesystem::exists(main, failed)) {
        source = launcher();
        return true;
    }
    source.read = folderReader(main.parent_path());
    source.main = main;
    source.name = folderName(main.parent_path()).string();
    source.folder = std::filesystem::absolute(main).parent_path();
    return true;
}

}  // namespace

bool findSource(const Options &options, bool named, Source &source) {
    std::string error;
    bool found = lookForSource(options, named, source, error);
    if (!found) std::cerr << "lucerna: " << error << "\n";
    return found;
}

}  // namespace lucerna
