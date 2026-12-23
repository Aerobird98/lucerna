#include "script.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

#include "../core/rl.hpp"
#include "../core/utf8.hpp"
#include "../font/tiles.hpp"
#include "nox.h"
#include "rl.hpp"

namespace lucerna {

namespace {

// A colour argument: nil or left out (nothing), "#rrggbb", "#rgb" or a
// number 0xRRGGBB. Reports an error and gives nothing for anything else.
std::optional<Color> colorArg(NoxVM *vm, int arg, int argc) {
    if (arg > argc || nox_is_nil(vm, arg)) return std::nullopt;
    if (nox_is_number(vm, arg)) {
        double value = nox_to_number(vm, arg);
        if (value >= 0 && value <= 0xffffff && value == std::floor(value)) {
            return Color::fromHex(static_cast<std::uint32_t>(value));
        }
    } else if (nox_is_string(vm, arg)) {
        size_t length = 0;
        const char *text = nox_to_string(vm, arg, &length);
        if (auto color = Color::parse(std::string_view(text, length))) return color;
    }
    nox_error_kind(vm, "argument", "argument %d is not a colour: give \"#rrggbb\", \"#rgb\" or a number 0xrrggbb",
                   arg);
    return std::nullopt;
}

// A glyph argument: a string of one character, or its code point.
char32_t glyphArg(NoxVM *vm, int arg) {
    if (nox_is_number(vm, arg)) {
        double value = nox_to_number(vm, arg);
        if (value >= 0 && value <= 0x10ffff && value == std::floor(value)) return static_cast<char32_t>(value);
    } else if (nox_is_string(vm, arg)) {
        size_t length = 0;
        const char *text = nox_to_string(vm, arg, &length);
        std::u32string glyphs = decodeUtf8(std::string_view(text, length));
        if (glyphs.size() == 1) return glyphs[0];
    }
    nox_error_kind(vm, "argument", "argument %d is not one character", arg);
    return U' ';
}

// An integer field of the options map at [index], or [fallback].
int intField(NoxVM *vm, int index, const char *name, int fallback, int min, int max) {
    NoxType type = nox_get_field(vm, index, name);
    int value = fallback;
    if (type == NOX_TYPE_NUMBER) {
        double number = nox_to_number(vm, -1);
        if (number >= min && number <= max && number == std::floor(number)) {
            value = static_cast<int>(number);
        } else {
            nox_error_kind(vm, "argument", "%s must be a whole number from %d to %d", name, min, max);
        }
    } else if (type != NOX_TYPE_NIL) {
        nox_error_kind(vm, "argument", "%s must be a number", name);
    }
    nox_pop(vm, 1);
    return value;
}

}  // namespace

// The screen module.

void Script::openScreen() {
    static const NoxFunction functions[] = {
        {"open", screenOpen, 0, 1},
        {"run", screenRun, 1, 1},
        {"quit", screenQuit, 0, 0},
        {"cols", screenCols, 0, 0},
        {"rows", screenRows, 0, 0},
        {"clear", screenClear, 0, 1},
        {"put", screenPut, 3, 5},
        {"print", screenPrint, 3, 5},
        {"fill", screenFill, 5, 7},
        {"get", screenGet, 2, 2},
        {"shade", screenShade, 7, 9},
        {"tile", screenTile, 1, 1},
        {"display", screenDisplay, 0, 0},
        {"keyAt", screenKeyAt, 1, 1},
        {"placeOf", screenPlaceOf, 1, 1},
        {"kept", screenKept, 0, 0},
        {"animate", screenAnimate, 3, 4},
        {"letter", screenLetter, 2, 2},
        {nullptr, nullptr, 0, 0},
    };
    nox_new_library(vm_, "screen", functions);
    nox_register_module(vm_, "screen");
}

// screen.open([cols = 60, rows = 34, scale = 2, font = "font.png",
// tiles = "tiles.png", tile = 16, sheet = "sheet.png", title = "Lucerna"]):
// the size of the grid in cells, the points a pixel of the font takes, a
// PNG pixel font beside the main script (SDL's built-in one if left out),
// a PNG picture of tiles and their side in pixels (the font's if left
// out), or one picture of both instead (a sheet), and the title of the
// window. Clears the grid.
int Script::screenOpen(NoxVM *vm, int argc) {
    Script &script = of(vm);
    ScreenConfig config;
    if (argc >= 1 && !nox_is_nil(vm, 1)) {
        if (!nox_is_map(vm, 1)) return nox_error_kind(vm, "argument", "screen.open takes a map of options");
        config.cols = intField(vm, 1, "cols", config.cols, 1, 1000);
        config.rows = intField(vm, 1, "rows", config.rows, 1, 1000);
        config.scale = intField(vm, 1, "scale", config.scale, 1, 16);
        // Whether the window follows the grid, and the fewest cells it may
        // be made to hold: [cols, rows].
        NoxType follows = nox_get_field(vm, 1, "window");
        if (follows == NOX_TYPE_BOOL) {
            config.window = nox_to_bool(vm, -1);
        } else if (follows != NOX_TYPE_NIL) {
            nox_error_kind(vm, "argument", "window must be true or false");
        }
        nox_pop(vm, 1);
        if (nox_has_error(vm)) return 0;
        NoxType least = nox_get_field(vm, 1, "least");
        if (least == NOX_TYPE_LIST && nox_len(vm, -1) == 2) {
            for (int i = 0; i < 2; i++) {
                nox_push_number(vm, i);
                nox_get_index(vm, -2);
                double number = nox_is_number(vm, -1) ? nox_to_number(vm, -1) : -1;
                nox_pop(vm, 1);
                if (number < 1 || number > 1000 || number != std::floor(number)) {
                    nox_error_kind(vm, "argument", "least must be two whole numbers from 1 to 1000");
                    break;
                }
                (i == 0 ? config.leastCols : config.leastRows) = static_cast<int>(number);
            }
        } else if (least != NOX_TYPE_NIL) {
            nox_error_kind(vm, "argument", "least must be a list of two numbers: [cols, rows]");
        }
        nox_pop(vm, 1);
        if (nox_has_error(vm)) return 0;
        // A PNG file beside the main script.
        auto picture = [&](const char *option, std::string &out) {
            NoxType type = nox_get_field(vm, 1, option);
            if (type == NOX_TYPE_STRING) {
                size_t length = 0;
                const char *name = nox_to_string(vm, -1, &length);
                std::filesystem::path path = script.root_ / std::string(name, length);
                std::string bytes;
                if (path.extension() != ".png") {
                    nox_error_kind(vm, "argument", "%s must be a .png file", option);
                } else if (!script.read(path, bytes)) {
                    nox_error_kind(vm, "argument", "no %s file %s", option, path.string().c_str());
                } else {
                    // UTF-8, as SDL takes names (path.string() is not on
                    // Windows).
                    std::u8string name = path.generic_u8string();
                    out.assign(reinterpret_cast<const char *>(name.data()), name.size());
                }
            } else if (type != NOX_TYPE_NIL) {
                nox_error_kind(vm, "argument", "%s must be a string", option);
            }
            nox_pop(vm, 1);
        };
        picture("font", config.font);
        if (nox_has_error(vm)) return 0;
        picture("tiles", config.tiles);
        if (nox_has_error(vm)) return 0;
        config.tileSize = intField(vm, 1, "tile", 0, 1, 256);
        if (nox_has_error(vm)) return 0;
        picture("sheet", config.sheet);
        if (nox_has_error(vm)) return 0;
        if (!config.sheet.empty() && (!config.font.empty() || !config.tiles.empty())) {
            return nox_error_kind(vm, "argument", "a sheet has the font and the tiles: give no font or tiles with it");
        }
        NoxType type = NOX_TYPE_NIL;
        type = nox_get_field(vm, 1, "title");
        if (type == NOX_TYPE_STRING) {
            size_t length = 0;
            const char *title = nox_to_string(vm, -1, &length);
            config.title.assign(title, length);
        } else if (type != NOX_TYPE_NIL) {
            nox_error_kind(vm, "argument", "title must be a string");
        }
        nox_pop(vm, 1);
        if (nox_has_error(vm)) return 0;
    }
    script.config_ = config;
    script.grid_.resize(config.cols, config.rows);
    return 0;
}

// screen.run([key = ..., update = ..., draw = ..., click = ..., hover = ...,
// hold = ..., drag = ..., resize = ..., close = ..., back = ...,
// monkey = ...]): the
// functions the engine calls.
// Any of them may be left out.
int Script::screenRun(NoxVM *vm, int) {
    Script &script = of(vm);
    if (!nox_is_map(vm, 1)) return nox_error_kind(vm, "argument", "screen.run takes a map of functions");

    std::array<NoxHandle *, kCallbackCount> handles{};
    for (int i = 0; i < kCallbackCount; i++) {
        NoxType type = nox_get_field(vm, 1, kCallbacks[i]);
        if (type == NOX_TYPE_FUNCTION) {
            handles[i] = nox_ref(vm, -1);
        } else if (type != NOX_TYPE_NIL) {
            nox_error_kind(vm, "argument", "%s must be a function", kCallbacks[i]);
        }
        nox_pop(vm, 1);
    }
    if (nox_has_error(vm)) {
        for (NoxHandle *handle : handles) {
            if (handle != nullptr) nox_unref(vm, handle);
        }
        return 0;
    }

    script.releaseCallbacks();
    script.callbacks_ = handles;
    return 0;
}

// screen.display(): [width, height, density, touch, platform], where the
// grid is shown: the room for it in pixels, how many pixels a point is (1
// is about 160 an inch, so width / density / 160 is inches), whether there
// is a touch screen, and the name of the system.
int Script::screenDisplay(NoxVM *vm, int) {
    const Display &display = of(vm).display_;
    nox_new_map(vm);
    nox_push_number(vm, display.width);
    nox_set_field(vm, -2, "width");
    nox_push_number(vm, display.height);
    nox_set_field(vm, -2, "height");
    nox_push_number(vm, display.density);
    nox_set_field(vm, -2, "density");
    nox_push_bool(vm, display.touch);
    nox_set_field(vm, -2, "touch");
    nox_push_string(vm, display.platform.c_str());
    nox_set_field(vm, -2, "platform");
    return 1;
}

namespace {

// A key's name without what is held with it ("ctrl+", "alt+", "shift+"),
// which is given back as the prefix.
std::string_view bareKey(std::string_view name, std::string_view &prefix) {
    std::size_t at = 0;
    for (std::string_view held : {"ctrl+", "alt+", "shift+"}) {
        if (name.substr(at).rfind(held, 0) == 0) at += held.size();
    }
    prefix = name.substr(0, at);
    return name.substr(at);
}

}  // namespace

// screen.keyAt(place): the name of the key that is where a US keyboard has
// the key `place`, on the keyboard of the player ("z" for "y" on a German
// one). What is held with it stays in front ("shift+y" gives "shift+z").
int Script::screenKeyAt(NoxVM *vm, int) {
    if (!nox_is_string(vm, 1)) return nox_error_kind(vm, "argument", "screen.keyAt takes the name of a key");
    std::string_view prefix;
    std::string_view place = bareKey(nox_to_string(vm, 1, nullptr), prefix);
    const Keys &keys = of(vm).keys_;
    auto found = keys.find(std::string(place));
    std::string name = std::string(prefix) + (found == keys.end() ? std::string(place) : found->second);
    nox_push_lstring(vm, name.data(), name.size());
    return 1;
}

// screen.placeOf(name): where the key `name` is, as the name of the key a
// US keyboard has there: the other way of screen.keyAt.
int Script::screenPlaceOf(NoxVM *vm, int) {
    if (!nox_is_string(vm, 1)) return nox_error_kind(vm, "argument", "screen.placeOf takes the name of a key");
    std::string_view prefix;
    std::string_view name = bareKey(nox_to_string(vm, 1, nullptr), prefix);
    std::string place(name);
    for (const auto &[at, key] : of(vm).keys_) {
        if (key == name) {
            place = at;
            break;
        }
    }
    place.insert(0, prefix);
    nox_push_lstring(vm, place.data(), place.size());
    return 1;
}

// screen.kept(): what the close callback of the script before returned,
// when F5 loaded the scripts again; nil otherwise, and once the main
// script has run.
int Script::screenKept(NoxVM *vm, int) {
    Script &script = of(vm);
    if (script.kept_.empty()) return 0;
    nox_get_module(vm, "json");
    nox_get_field(vm, -1, "decode");
    nox_push_lstring(vm, script.kept_.data(), script.kept_.size());
    if (nox_call(vm, 1) != NOX_OK) return 0;
    return 1;
}

// screen.quit(): close the window once this frame is over.
int Script::screenQuit(NoxVM *vm, int) {
    of(vm).quit_ = true;
    return 0;
}

int Script::screenCols(NoxVM *vm, int) {
    nox_push_number(vm, of(vm).grid_.cols());
    return 1;
}

int Script::screenRows(NoxVM *vm, int) {
    nox_push_number(vm, of(vm).grid_.rows());
    return 1;
}

// screen.clear(bg?): every cell a space on [bg], black if left out.
int Script::screenClear(NoxVM *vm, int argc) {
    std::optional<Color> bg = colorArg(vm, 1, argc);
    if (nox_has_error(vm)) return 0;
    of(vm).grid_.clear(bg.value_or(kBlack));
    of(vm).overdraw_.clear();
    return 0;
}

Overdraw &Script::drawn() {
    // (A grid opened anew since the picture began is a new picture.)
    if (!overdraw_.fits(grid_.cols(), grid_.rows())) overdraw_.begin(grid_.cols(), grid_.rows());
    return overdraw_;
}

bool Script::drawnWrong(NoxVM *vm, const std::string &fault) {
    if (fault.empty()) return false;
    nox_error_kind(vm, "screen", "%s", fault.c_str());
    return true;
}

// screen.put(x, y, glyph, fg?, bg?): a colour left out keeps the cell's.
int Script::screenPut(NoxVM *vm, int argc) {
    int x = nox_check_integer(vm, 1);
    int y = nox_check_integer(vm, 2);
    // A nil glyph keeps the cell's own, as a nil colour does.
    bool keep = nox_is_nil(vm, 3);
    char32_t glyph = keep ? U' ' : glyphArg(vm, 3);
    std::optional<Color> fg = colorArg(vm, 4, argc);
    std::optional<Color> bg = colorArg(vm, 5, argc);
    if (nox_has_error(vm)) return 0;
    Script &script = of(vm);
    Grid &grid = script.grid_;
    if (script.strict_ && drawnWrong(vm, script.drawn().put(x, y))) return 0;
    if (keep) {
        if (x < 0 || y < 0 || x >= grid.cols() || y >= grid.rows()) return 0;
        glyph = grid.at(x, y).glyph;
    }
    grid.put(x, y, glyph, fg, bg);
    return 0;
}

// screen.print(x, y, text, fg?, bg?): gives the number of cells written.
int Script::screenPrint(NoxVM *vm, int argc) {
    int x = nox_check_integer(vm, 1);
    int y = nox_check_integer(vm, 2);
    size_t length = 0;
    const char *text = nox_check_string(vm, 3, &length);
    std::optional<Color> fg = colorArg(vm, 4, argc);
    std::optional<Color> bg = colorArg(vm, 5, argc);
    if (nox_has_error(vm)) return 0;
    Script &script = of(vm);
    std::u32string decoded = decodeUtf8(std::string_view(text, length));
    if (script.strict_ && drawnWrong(vm, script.drawn().print(x, y, decoded, bg.has_value()))) return 0;
    int written = script.grid_.print(x, y, decoded, fg, bg);
    nox_push_number(vm, written);
    return 1;
}

// screen.fill(x, y, width, height, glyph, fg?, bg?)
int Script::screenFill(NoxVM *vm, int argc) {
    int x = nox_check_integer(vm, 1);
    int y = nox_check_integer(vm, 2);
    int width = nox_check_integer(vm, 3);
    int height = nox_check_integer(vm, 4);
    char32_t glyph = glyphArg(vm, 5);
    std::optional<Color> fg = colorArg(vm, 6, argc);
    std::optional<Color> bg = colorArg(vm, 7, argc);
    if (nox_has_error(vm)) return 0;
    Script &script = of(vm);
    if (script.strict_ && drawnWrong(vm, script.drawn().fill(x, y, width, height))) return 0;
    script.grid_.fill(x, y, width, height, glyph, fg, bg);
    return 0;
}

// screen.get(x, y): the glyph of a cell as a string, nil outside the grid.
int Script::screenGet(NoxVM *vm, int) {
    int x = nox_check_integer(vm, 1);
    int y = nox_check_integer(vm, 2);
    if (nox_has_error(vm)) return 0;
    const Grid &grid = of(vm).grid_;
    if (!grid.inside(x, y)) return 0;
    std::string glyph;
    appendUtf8(glyph, grid.at(x, y).glyph);
    nox_push_lstring(vm, glyph.data(), glyph.size());
    return 1;
}

// screen.shade(x, y, width, height, light, lx, ly, mask?, least?): tints
// the colours of a rectangle of cells by a light that rl.light gave, its
// cell lx, ly falling on x, y: each of red, green and blue times the
// light's, but never less than least times (0 if left out). With a mask,
// only where the mask is not 0.
int Script::screenShade(NoxVM *vm, int argc) {
    int x = nox_check_integer(vm, 1);
    int y = nox_check_integer(vm, 2);
    int width = nox_check_integer(vm, 3);
    int height = nox_check_integer(vm, 4);
    int lx = nox_check_integer(vm, 6);
    int ly = nox_check_integer(vm, 7);
    double least = nox_opt_number(vm, 9, 0);
    if (nox_has_error(vm)) return 0;
    Field *channels[3] = {nullptr, nullptr, nullptr};
    const char *names[3] = {"red", "green", "blue"};
    if (nox_is_map(vm, 5)) {
        for (int i = 0; i < 3; i++) {
            nox_get_field(vm, 5, names[i]);
            channels[i] = toField(vm, -1);
            nox_pop(vm, 1);
        }
    }
    if (channels[0] == nullptr || channels[1] == nullptr || channels[2] == nullptr) {
        return nox_error_kind(vm, "argument", "argument 5 is not a light that rl.light gave");
    }
    Field *mask = nullptr;
    if (argc >= 8 && !nox_is_nil(vm, 8)) {
        mask = toField(vm, 8);
        if (mask == nullptr) return nox_error_kind(vm, "argument", "argument 8 is not a field");
    }
    Grid &grid = of(vm).grid_;
    auto tint = [](Color color, const double light[3]) {
        auto channel = [](std::uint8_t value, double by) {
            return static_cast<std::uint8_t>(std::clamp(std::lround(value * by), 0L, 255L));
        };
        return Color{channel(color.r, light[0]), channel(color.g, light[1]), channel(color.b, light[2])};
    };
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {
            int cx = x + col;
            int cy = y + row;
            int fx = lx + col;
            int fy = ly + row;
            if (!grid.inside(cx, cy) || !channels[0]->inside(fx, fy)) continue;
            if (mask != nullptr && (!mask->inside(fx, fy) || mask->at(fx, fy) == 0)) continue;
            double light[3] = {std::max(least, channels[0]->at(fx, fy)), std::max(least, channels[1]->at(fx, fy)),
                               std::max(least, channels[2]->at(fx, fy))};
            const Cell &cell = grid.at(cx, cy);
            grid.put(cx, cy, cell.glyph, tint(cell.fg, light), tint(cell.bg, light));
        }
    }
    return 0;
}

// screen.tile(n): the character that stands for tile n (from 0) of the
// tiles that screen.open asked for.
int Script::screenTile(NoxVM *vm, int) {
    int index = nox_check_integer(vm, 1);
    if (nox_has_error(vm)) return 0;
    if (index < 0 || index >= kMaxTiles) return nox_error_kind(vm, "argument", "no tile %d", index);
    nox_push_number(vm, static_cast<double>(kFirstTile + static_cast<char32_t>(index)));
    return 1;
}

// screen.animate(glyph, frames, seconds, scatter?): a cell with [glyph]
// shows it and the frames - 1 characters after it in turn, each for
// [seconds]; with scatter, not all cells in step. frames 1 makes it still.
int Script::screenAnimate(NoxVM *vm, int argc) {
    char32_t glyph = glyphArg(vm, 1);
    int frames = nox_check_integer(vm, 2);
    double seconds = nox_check_number(vm, 3);
    bool scatter = argc >= 4 && nox_to_bool(vm, 4);
    if (nox_has_error(vm)) return 0;
    if (frames < 1 || frames > 256) return nox_error_kind(vm, "argument", "an animation has 1 to 256 frames, not %d", frames);
    if (!(seconds > 0)) return nox_error_kind(vm, "argument", "a frame lasts more than 0 seconds");
    of(vm).animations_.set(glyph, {frames, seconds, scatter});
    return 0;
}

// screen.letter(character, drawn): a cell with [character] is drawn with
// the glyph of [drawn] from now on, for a letter the font keeps in the
// cell of another character. The grid holds the letter itself.
int Script::screenLetter(NoxVM *vm, int) {
    char32_t character = glyphArg(vm, 1);
    char32_t drawn = glyphArg(vm, 2);
    if (nox_has_error(vm)) return 0;
    of(vm).letters_[character] = drawn;
    return 0;
}

}  // namespace lucerna
