// The files of a game in one.
#include "pack/pack.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

#include "core/disk.hpp"
#include "test.hpp"

using namespace lucerna;

TEST(Pack) {
    std::string error;
    std::string bytes;
    std::string big(5000, 'x');
    CHECK(packFiles({{"main.nox", "print(1);"}, {"art/sheet.png", big}}, bytes, error));
    CHECK(bytes.size() < big.size());
    std::string again;
    CHECK(packFiles({{"main.nox", "print(1);"}, {"art/sheet.png", big}}, again, error) && again == bytes);
    std::optional<Package> package = Package::open(bytes, error);
    CHECK(package.has_value());
    if (package) {
        std::string out;
        CHECK(package->read("main.nox", out) && out == "print(1);");
        CHECK(package->read("./art/sheet.png", out) && out == big);
        CHECK(package->read("art\\sheet.png", out) && out == big);
        CHECK(!package->read("none.nox", out));
        CHECK(!package->read("art", out));
        CHECK(package->names() == std::vector<std::string>({"main.nox", "art/sheet.png"}));
    }
    // Found by the fuzzer: a file that says it is far longer than its packed
    // bytes can make (here 4 GB) is not read, and its room not asked for.
    {
        std::string bomb = bytes;
        std::size_t entry = bomb.rfind("PK\x01\x02");  // The central record of art/sheet.png.
        CHECK(entry != std::string::npos);
        for (int i = 0; i < 4; i++) bomb[entry + 24 + static_cast<std::size_t>(i)] = '\xff';
        std::optional<Package> broken = Package::open(bomb, error);
        std::string out;
        CHECK(broken && broken->read("main.nox", out) && !broken->read("art/sheet.png", out));
    }
    // A folder packed: its tools, its tests and its art stay out.
    {
        std::filesystem::path folder = std::filesystem::temp_directory_path() / "lucerna_pack_test";
        std::filesystem::remove_all(folder);
        std::filesystem::create_directories(folder / "tools");
        std::filesystem::create_directories(folder / "tests");
        std::filesystem::create_directories(folder / "art");
        for (const char *name : {"main.nox", "rules.nox", "rules_test.nox", "tools/measure.nox", "tests/screens.txt", "art/tiles.py"}) {
            std::ofstream(folder / name) << "print(1);";
        }
        std::string packed;
        CHECK(packFolder(folder, "0", packed, error));
        std::optional<Package> fromFolder = Package::open(packed, error);
        CHECK(fromFolder.has_value());
        if (fromFolder) {
            std::vector<std::string> names = fromFolder->names();
            std::sort(names.begin(), names.end());
            CHECK(names == std::vector<std::string>({"main.nox", "package.txt", "rules.nox"}));
        }
        std::filesystem::remove_all(folder);
    }
    // What a package says of itself.
    PackageInfo info = parseInfo("name: avernus\r\ntitle:  Lucerna: Avernus \nengine: 0.99.40\nother: x\n");
    CHECK(info.name == "avernus" && info.title == "Lucerna: Avernus" && info.engine == "0.99.40");
    CHECK(parseInfo("name: ../up").name.empty() && parseInfo("no colon").name.empty());
    CHECK(parseInfo(infoText(info)).title == info.title);
    CHECK(laterVersion("1.0.0", "0.99.40") && laterVersion("0.99.41", "0.99.40") && laterVersion("0.100", "0.99.40"));
    CHECK(!laterVersion("0.99.40", "0.99.40") && !laterVersion("0.99", "0.99.0") && !laterVersion("", "0.1"));
    std::string told;
    CHECK(packFiles({{"package.txt", infoText(info)}, {"main.nox", ""}}, told, error));
    std::optional<Package> telling = Package::open(told, error);
    CHECK(telling && telling->info().name == "avernus" && telling->info().engine == "0.99.40");
    CHECK(package && package->info().name.empty());
    // No archive, and an archive that is no game.
    CHECK(!Package::open("not a zip", error));
    std::string other;
    CHECK(packFiles({{"readme.txt", "hello"}}, other, error));
    CHECK(!Package::open(other, error) && error.find("main.nox") != std::string::npos);
    // A program with a package after it, and with another in its place.
    std::string program = "the program";
    std::string one = fused(program, bytes);
    CHECK(one.size() == program.size() + bytes.size() + 16);
    std::string two = fused(one, other);
    CHECK(two.size() == program.size() + other.size() + 16);
    std::filesystem::path file = std::filesystem::temp_directory_path() / "lucerna_test_fused";
    CHECK(writeWhole(file, one));
    std::optional<std::string> found = fusedPackage(file);
    CHECK(found && *found == bytes);
    CHECK(writeWhole(file, program));
    CHECK(!fusedPackage(file));
    std::filesystem::remove(file);
}
