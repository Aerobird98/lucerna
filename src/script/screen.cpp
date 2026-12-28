#include <algorithm>
#include <cmath>
#include <optional>

#include "../core/disk.hpp"
#include "../core/utf8.hpp"
#include "../font/tiles.hpp"
#include "args.hpp"
#include "nox.h"
#include "rl.hpp"
#include "script.hpp"

namespace lucerna {

namespace {

// The glyph at [index]: a string of one character, or its code point; nothing,
// and no error, for anything else.
std::optional<char32_t> glyphAt(NoxVM *vm, int index) {
    if (nox_is_number(vm, index)) {
        double value = nox_to_number(vm, index);
        if (value >= 0 && value <= 0x10ffff && value == std::floor(value)) return static_cast<char32_t>(value);
    } else if (nox_is_string(vm, index)) {
        std::u32string glyphs = decodeUtf8(textAt(vm, index));
        if (glyphs.size() == 1) return glyphs[0];
    }
    return std::nullopt;
}
// Argument [arg], which must be a glyph.
char32_t glyphArg(NoxVM *vm, int arg) {
    std::optional<char32_t> glyph = glyphAt(vm, arg);
    if (!glyph) nox_error_kind(vm, "argument", "argument %d is not one character", arg);
    return glyph.value_or(U' ');
}

// A key's name without what is held with it ("ctrl+", "alt+", "shift+"),
// which is given back as the prefix.
std::string_view bareKey(std::string_view name, std::string_view &prefix) {
    std::size_t at = 0;
    for (std::string_view held : {"ctrl+", "alt+", "shift+"}) {
        if (name.substr(at).starts_with(held)) at += held.size();
    }
    prefix = name.substr(0, at);
    return name.substr(at);
}

}  // namespace

// The screen module: the grid, and what the engine calls of a game.
struct Script::Screen {
    // screen.open([cols = 60, rows = 34, scale = 2, font = "font.png",
    // tiles = "tiles.png", tile = 16, sheet = "sheet.png", title = "Lucerna"]):
    // the size of the grid in cells, the points a pixel of the font takes, a
    // PNG pixel font beside the main script (SDL's built-in one if left out),
    // a PNG picture of tiles and their side in pixels (the font's if left
    // out), or one picture of both instead (a sheet), and the title of the
    // window. Clears the grid.
    static int open(NoxVM *vm, int) {
        Script &script = of(vm);
        ScreenConfig config;
        if (given(vm, 1)) {
            if (!nox_is_map(vm, 1)) return nox_error_kind(vm, "argument", "screen.open takes a map of options");
            numberOption(vm, 1, "cols", config.cols, 1, 1000);
            numberOption(vm, 1, "rows", config.rows, 1, 1000);
            numberOption(vm, 1, "scale", config.scale, 1, 16);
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
            int at = nox_get_top(vm);
            auto cells = [&](int i, int &out) { return numberItem(vm, at, i, out) && out >= 1 && out <= 1000; };
            if (least != NOX_TYPE_NIL &&
                !(least == NOX_TYPE_LIST && nox_len(vm, at) == 2 && cells(0, config.leastCols) && cells(1, config.leastRows))) {
                nox_error_kind(vm, "argument", "least must be [cols, rows], whole numbers from 1 to 1000");
            }
            nox_pop(vm, 1);
            if (nox_has_error(vm)) return 0;
            // A PNG file beside the main script.
            auto picture = [&](const char *option, std::string &out) {
                std::optional<std::string> name = textOption(vm, 1, option);
                if (!name) return;
                std::filesystem::path path = script.root_ / *name;
                std::string bytes;
                if (path.extension() != ".png") {
                    nox_error_kind(vm, "argument", "%s must be a .png file", option);
                } else if (!script.read(path, bytes)) {
                    nox_error_kind(vm, "argument", "no %s file %s", option, path.string().c_str());
                } else {
                    out = textOf(path.generic_u8string());
                }
            };
            picture("font", config.font);
            if (nox_has_error(vm)) return 0;
            picture("tiles", config.tiles);
            if (nox_has_error(vm)) return 0;
            numberOption(vm, 1, "tile", config.tileSize, 1, 256);
            if (nox_has_error(vm)) return 0;
            picture("sheet", config.sheet);
            if (nox_has_error(vm)) return 0;
            if (!config.sheet.empty() && (!config.font.empty() || !config.tiles.empty())) {
                return nox_error_kind(vm, "argument", "a sheet has the font and the tiles: give no font or tiles with it");
            }
            config.title = textOption(vm, 1, "title").value_or(config.title);
            if (nox_has_error(vm)) return 0;
        }
        script.config_ = config;
        script.grid_.resize(config.cols, config.rows);
        return 0;
    }

    // screen.run([key = ..., update = ..., draw = ..., ...]): the functions the
    // engine calls (kCallbacks). Any of them may be left out.
    static int run(NoxVM *vm, int) {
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
    static int display(NoxVM *vm, int) {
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
        const Script &script = of(vm);
        nox_push_number(vm, cellSide(display.width, display.height, script.grid_.cols(), script.grid_.rows(), script.unit_));
        nox_set_field(vm, -2, "cell");
        return 1;
    }

    // screen.keyAt(place): the name of the key that is where a US keyboard has
    // the key `place`, on the keyboard of the player ("z" for "y" on a German
    // one). What is held with it stays in front ("shift+y" gives "shift+z").
    static int keyAt(NoxVM *vm, int) {
        std::string_view prefix;
        std::string_view place = bareKey(textArg(vm, 1), prefix);
        if (nox_has_error(vm)) return 0;
        const Keys &keys = of(vm).keys_;
        auto found = keys.find(std::string(place));
        std::string name = std::string(prefix) + (found == keys.end() ? std::string(place) : found->second);
        nox_push_lstring(vm, name.data(), name.size());
        return 1;
    }

    // screen.placeOf(name): where the key `name` is, as the name of the key a
    // US keyboard has there: the other way of screen.keyAt.
    static int placeOf(NoxVM *vm, int) {
        std::string_view prefix;
        std::string_view name = bareKey(textArg(vm, 1), prefix);
        if (nox_has_error(vm)) return 0;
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
    static int kept(NoxVM *vm, int) {
        Script &script = of(vm);
        if (script.kept_.empty()) return 0;
        nox_get_module(vm, "json");
        nox_get_field(vm, -1, "decode");
        nox_push_lstring(vm, script.kept_.data(), script.kept_.size());
        if (nox_call(vm, 1) != NOX_OK) return 0;
        return 1;
    }

    // screen.quit(): close the window once this frame is over.
    static int quit(NoxVM *vm, int) {
        of(vm).quit_ = true;
        return 0;
    }

    static int cols(NoxVM *vm, int) {
        nox_push_number(vm, of(vm).grid_.cols());
        return 1;
    }

    static int rows(NoxVM *vm, int) {
        nox_push_number(vm, of(vm).grid_.rows());
        return 1;
    }

    // screen.clear(bg?): every cell a space on [bg], black if left out.
    static int clear(NoxVM *vm, int) {
        std::optional<Color> bg = colorArg(vm, 1);
        if (nox_has_error(vm)) return 0;
        of(vm).grid_.clear(bg.value_or(kBlack));
        of(vm).overdraw_.clear();
        return 0;
    }

    // Whether something may not be drawn as [draw] says to the overdraw of the
    // picture, with the error raised: only a strict script is told (setStrict).
    template <typename Draw>
    static bool wrong(NoxVM *vm, Draw draw) {
        Script &script = of(vm);
        if (!script.strict_) return false;
        // (A grid opened anew since the picture began is a new picture.)
        Overdraw &drawn = script.overdraw_;
        if (!drawn.fits(script.grid_.cols(), script.grid_.rows())) drawn.begin(script.grid_.cols(), script.grid_.rows());
        std::string fault = draw(drawn);
        if (!fault.empty()) nox_error_kind(vm, "screen", "%s", fault.c_str());
        return !fault.empty();
    }

    // screen.put(x, y, glyph, fg?, bg?): a colour left out keeps the cell's.
    static int put(NoxVM *vm, int) {
        int x = nox_check_integer(vm, 1);
        int y = nox_check_integer(vm, 2);
        // A nil glyph keeps the cell's own, as a nil colour does.
        bool keep = nox_is_nil(vm, 3);
        char32_t glyph = keep ? U' ' : glyphArg(vm, 3);
        std::optional<Color> fg = colorArg(vm, 4);
        std::optional<Color> bg = colorArg(vm, 5);
        if (nox_has_error(vm) || wrong(vm, [&](Overdraw &drawn) { return drawn.put(x, y); })) return 0;
        Grid &grid = of(vm).grid_;
        if (keep && grid.inside(x, y)) glyph = grid.at(x, y).glyph;
        grid.put(x, y, glyph, fg, bg);
        return 0;
    }

    // screen.print(x, y, text, fg?, bg?): gives the number of cells written.
    static int print(NoxVM *vm, int) {
        int x = nox_check_integer(vm, 1);
        int y = nox_check_integer(vm, 2);
        std::u32string text = decodeUtf8(textArg(vm, 3));
        std::optional<Color> fg = colorArg(vm, 4);
        std::optional<Color> bg = colorArg(vm, 5);
        if (nox_has_error(vm) || wrong(vm, [&](Overdraw &drawn) { return drawn.print(x, y, text, bg.has_value()); })) return 0;
        nox_push_number(vm, of(vm).grid_.print(x, y, text, fg, bg));
        return 1;
    }

    // screen.fill(x, y, width, height, glyph, fg?, bg?)
    static int fill(NoxVM *vm, int) {
        int x = nox_check_integer(vm, 1);
        int y = nox_check_integer(vm, 2);
        int width = nox_check_integer(vm, 3);
        int height = nox_check_integer(vm, 4);
        char32_t glyph = glyphArg(vm, 5);
        std::optional<Color> fg = colorArg(vm, 6);
        std::optional<Color> bg = colorArg(vm, 7);
        if (nox_has_error(vm) || wrong(vm, [&](Overdraw &drawn) { return drawn.fill(x, y, width, height); })) return 0;
        of(vm).grid_.fill(x, y, width, height, glyph, fg, bg);
        return 0;
    }

    // screen.get(x, y): the glyph of a cell as a string, nil outside the grid.
    static int get(NoxVM *vm, int) {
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

    // A field of a map laid over a rectangle of the grid, as arguments 1 to 4
    // (x, y, width, height), 6 and 7 (the cell of the map that falls on x, y)
    // and, if it is given, 8 (a mask) tell.
    struct Over {
        Point first;
        Point from;
        int width;
        int height;
        const Field *mask;

        explicit Over(NoxVM *vm)
            : first{nox_check_integer(vm, 1), nox_check_integer(vm, 2)},
              from{nox_check_integer(vm, 6), nox_check_integer(vm, 7)},
              width(nox_check_integer(vm, 3)),
              height(nox_check_integer(vm, 4)),
              mask(given(vm, 8) ? fieldArg(vm, 8) : nullptr) {}

        // visit(cell, at) for every cell of the grid that one of the field's
        // falls on, at [at], where the mask is not 0.
        template <typename Visit>
        void each(const Grid &grid, const Field &field, Visit visit) const {
            for (Point cell : grid.part(first.x, first.y, width, height)) {
                Point at = cell - first + from;
                if (field.inside(at) && (mask == nullptr || (mask->inside(at) && mask->at(at) != 0))) visit(cell, at);
            }
        }
    };

    // screen.lay(x, y, width, height, field, fx, fy, mask, looks, ground?):
    // draws a field over a rectangle of cells, its cell fx, fy falling on x, y:
    // each as the map `looks` has it for its number, [glyph, fg, bg?]; what it
    // has no look for stays as it is. A look with no ground of its own is on
    // `ground` (black if left out). With a mask, only where the mask is not 0.
    static int lay(NoxVM *vm, int) {
        const Over over(vm);
        const Field *field = fieldArg(vm, 5);
        const Color ground = colorArg(vm, 10).value_or(kBlack);
        if (nox_has_error(vm)) return 0;
        ByNumber<Cell> looks(vm, 9, "a look, [glyph, fg, bg?], for a number", [&](int look) -> std::optional<Cell> {
            const int parts = nox_is_list(vm, look) ? nox_len(vm, look) : 0;
            for (int i = 0; i < parts; i++) {
                nox_push_number(vm, i);
                nox_get_index(vm, look);
            }
            const std::optional<char32_t> glyph = parts < 2 ? std::nullopt : glyphAt(vm, look + 1);
            const std::optional<Color> fg = parts < 2 ? std::nullopt : colorAt(vm, look + 2);
            const bool own = parts > 2 && !nox_is_nil(vm, look + 3);
            const std::optional<Color> bg = own ? colorAt(vm, look + 3) : ground;
            nox_set_top(vm, look);
            if (!glyph || !fg || !bg) return std::nullopt;
            return Cell{*glyph, *fg, *bg};
        });
        if (nox_has_error(vm)) return 0;
        Grid &grid = of(vm).grid_;
        over.each(grid, *field, [&](Point cell, Point at) {
            if (const Cell *look = looks.find(field->at(at))) grid.put(cell.x, cell.y, look->glyph, look->fg, look->bg);
        });
        return 0;
    }

    // screen.shade(x, y, width, height, light, lx, ly, mask?, least?): tints
    // the colours of a rectangle of cells by a light that rl.light gave, its
    // cell lx, ly falling on x, y: each of red, green and blue times the
    // light's, but never less than least times (0 if left out). With a mask,
    // only where the mask is not 0.
    static int shade(NoxVM *vm, int) {
        const Over over(vm);
        const std::optional<LitFields> lit = lightArg(vm, 5);
        double least = nox_opt_number(vm, 9, 0);
        if (nox_has_error(vm)) return 0;
        Grid &grid = of(vm).grid_;
        over.each(grid, *lit->front(), [&](Point cell, Point at) {
            auto channel = [&](std::uint8_t value, const Field *by) {
                return static_cast<std::uint8_t>(std::clamp(std::lround(value * std::max(least, by->at(at))), 0L, 255L));
            };
            auto tint = [&](Color color) { return Color{channel(color.r, (*lit)[0]), channel(color.g, (*lit)[1]), channel(color.b, (*lit)[2])}; };
            const Cell &was = grid.at(cell.x, cell.y);
            grid.put(cell.x, cell.y, was.glyph, tint(was.fg), tint(was.bg));
        });
        return 0;
    }

    // screen.tile(n): the character that stands for tile n (from 0) of the
    // tiles that screen.open asked for.
    static int tile(NoxVM *vm, int) {
        int index = nox_check_integer(vm, 1);
        if (nox_has_error(vm)) return 0;
        if (index < 0 || index >= kMaxTiles) return nox_error_kind(vm, "argument", "no tile %d", index);
        nox_push_number(vm, static_cast<double>(kFirstTile + static_cast<char32_t>(index)));
        return 1;
    }

    // screen.animate(glyph, frames, seconds, scatter?): a cell with [glyph]
    // shows it and the frames - 1 characters after it in turn, each for
    // [seconds]; with scatter, not all cells in step. frames 1 makes it still.
    static int animate(NoxVM *vm, int) {
        char32_t glyph = glyphArg(vm, 1);
        int frames = nox_check_integer(vm, 2);
        double seconds = nox_check_number(vm, 3);
        bool scatter = nox_to_bool(vm, 4);
        if (nox_has_error(vm)) return 0;
        if (frames < 1 || frames > 256) return nox_error_kind(vm, "argument", "an animation has 1 to 256 frames, not %d", frames);
        if (!(seconds > 0)) return nox_error_kind(vm, "argument", "a frame lasts more than 0 seconds");
        of(vm).animations_.set(glyph, {frames, seconds, scatter});
        return 0;
    }

    // screen.letter(character, drawn): a cell with [character] is drawn with
    // the glyph of [drawn] from now on, for a letter the font keeps in the
    // cell of another character. The grid holds the letter itself.
    static int letter(NoxVM *vm, int) {
        char32_t character = glyphArg(vm, 1);
        char32_t drawn = glyphArg(vm, 2);
        if (nox_has_error(vm)) return 0;
        of(vm).letters_[character] = drawn;
        return 0;
    }
};

const NoxFunction Script::kScreen[] = {
    {"open", Screen::open, 0, 1},
    {"run", Screen::run, 1, 1},
    {"quit", Screen::quit, 0, 0},
    {"cols", Screen::cols, 0, 0},
    {"rows", Screen::rows, 0, 0},
    {"clear", Screen::clear, 0, 1},
    {"put", Screen::put, 3, 5},
    {"print", Screen::print, 3, 5},
    {"fill", Screen::fill, 5, 7},
    {"get", Screen::get, 2, 2},
    {"lay", Screen::lay, 9, 10},
    {"shade", Screen::shade, 7, 9},
    {"tile", Screen::tile, 1, 1},
    {"display", Screen::display, 0, 0},
    {"keyAt", Screen::keyAt, 1, 1},
    {"placeOf", Screen::placeOf, 1, 1},
    {"kept", Screen::kept, 0, 0},
    {"animate", Screen::animate, 3, 4},
    {"letter", Screen::letter, 2, 2},
    {nullptr, nullptr, 0, 0},
};

}  // namespace lucerna
