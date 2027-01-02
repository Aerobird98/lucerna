#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

#include "../core/utf8.hpp"
#include "../font/tiles.hpp"
#include "args.hpp"
#include "nox.h"
#include "rl.hpp"
#include "script.hpp"

namespace lucerna {

namespace {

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
            const OptionMap options(vm, 1);
            options.number("cols", config.cols, 1, 1000);
            options.number("rows", config.rows, 1, 1000);
            options.number("scale", config.scale, 1, 16);
            options.number("tile", config.tileSize, 1, 256);
            options.text("title", config.title);
            // Whether the window follows the grid, and the fewest cells it may
            // be made to hold: [cols, rows].
            options.flag("window", config.window);
            options.read("least", "[cols, rows], whole numbers from 1 to 1000", [&](int at) {
                auto fine = [](int cells) { return cells >= 1 && cells <= 1000; };
                return itemsAt(vm, at, 2, config.leastCols, config.leastRows) && fine(config.leastCols) && fine(config.leastRows);
            });
            const std::pair<const char *, std::string *> pictures[] = {{"font", &config.font}, {"tiles", &config.tiles}, {"sheet", &config.sheet}};
            for (auto [name, path] : pictures) {
                std::string file;
                std::string bytes;
                options.text(name, file);
                if (!file.empty()) *path = script.fileArg(1, file, ".png", bytes);
            }
            if (!config.sheet.empty() && (!config.font.empty() || !config.tiles.empty())) {
                nox_error_argument(vm, 1, "a sheet has the font and the tiles: give no font or tiles with it");
            }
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
        const OptionMap options(vm, 1);
        std::array<NoxHandle *, kCallbackCount> handles{};
        for (int i = 0; i < kCallbackCount; i++) {
            options.read(kCallbacks[i], "a function", [&](int at) {
                if (nox_is_function(vm, at)) handles[i] = nox_ref(vm, at);
                return handles[i] != nullptr;
            });
        }
        // (With an error it is the new ones that go.)
        if (!nox_has_error(vm)) std::swap(script.callbacks_, handles);
        for (NoxHandle *handle : handles) {
            if (handle != nullptr) nox_unref(vm, handle);
        }
        return 0;
    }

    // screen.display(): [width, height, density, touch, platform], where the
    // grid is shown: the room for it in pixels, how many pixels a point is (1
    // is about 160 an inch, so width / density / 160 is inches), whether there
    // is a touch screen, and the name of the system.
    static int display(NoxVM *vm, int) {
        const Script &script = of(vm);
        const Display &display = script.display_;
        nox_new_map(vm);
        setField(vm, "width", display.width);
        setField(vm, "height", display.height);
        setField(vm, "density", display.density);
        setField(vm, "touch", display.touch);
        setField(vm, "platform", display.platform);
        setField(vm, "cell", cellSide(display.width, display.height, script.grid_.cols(), script.grid_.rows(), script.unit_));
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
        pushValue(vm, std::string(prefix) + (found == keys.end() ? std::string(place) : found->second));
        return 1;
    }

    // screen.down(key): whether a key is held down, by its name as it is pressed alone
    // ("w", "left_shift"): for a game that goes on by itself meanwhile.
    static int down(NoxVM *vm, int) {
        const std::string key(textArg(vm, 1));
        if (nox_has_error(vm)) return 0;
        of(vm).asksDown_ = true;
        pushValue(vm, of(vm).down_.contains(key));
        return 1;
    }

    // screen.take(taken): the pointer is the game's, or the player's again: taken it is
    // not to be seen, wherever it is moved comes as a slide, without end, and its buttons
    // are keys: "mouse_left", "mouse_right" and "mouse_middle".
    static int take(NoxVM *vm, int) {
        of(vm).takes_ = nox_to_bool(vm, 1);
        return 0;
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
        pushValue(vm, place);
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
        pushValue(vm, script.kept_);
        return nox_call(vm, 1) == NOX_OK ? 1 : 0;
    }

    // screen.quit(): close the window once this frame is over.
    static int quit(NoxVM *vm, int) {
        of(vm).quit_ = true;
        return 0;
    }

    static int cols(NoxVM *vm, int) {
        pushValue(vm, of(vm).grid_.cols());
        return 1;
    }

    static int rows(NoxVM *vm, int) {
        pushValue(vm, of(vm).grid_.rows());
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
        const Point at = cellArg(vm, 1);
        // A nil glyph keeps the cell's own, as a nil colour does.
        bool keep = nox_is_nil(vm, 3);
        char32_t glyph = keep ? U' ' : glyphArg(vm, 3);
        std::optional<Color> fg = colorArg(vm, 4);
        std::optional<Color> bg = colorArg(vm, 5);
        if (nox_has_error(vm) || wrong(vm, [&](Overdraw &drawn) { return drawn.put(at.x, at.y); })) return 0;
        Grid &grid = of(vm).grid_;
        if (keep && grid.inside(at.x, at.y)) glyph = grid.at(at.x, at.y).glyph;
        grid.put(at.x, at.y, glyph, fg, bg);
        return 0;
    }

    // screen.print(x, y, text, fg?, bg?): gives the number of cells written.
    static int print(NoxVM *vm, int) {
        const Point at = cellArg(vm, 1);
        std::u32string text = decodeUtf8(textArg(vm, 3));
        std::optional<Color> fg = colorArg(vm, 4);
        std::optional<Color> bg = colorArg(vm, 5);
        if (nox_has_error(vm) || wrong(vm, [&](Overdraw &drawn) { return drawn.print(at.x, at.y, text, bg.has_value()); })) return 0;
        pushValue(vm, of(vm).grid_.print(at.x, at.y, text, fg, bg));
        return 1;
    }

    // screen.fill(x, y, width, height, glyph, fg?, bg?)
    static int fill(NoxVM *vm, int) {
        const Point at = cellArg(vm, 1);
        int width = nox_check_integer(vm, 3);
        int height = nox_check_integer(vm, 4);
        char32_t glyph = glyphArg(vm, 5);
        std::optional<Color> fg = colorArg(vm, 6);
        std::optional<Color> bg = colorArg(vm, 7);
        if (nox_has_error(vm) || wrong(vm, [&](Overdraw &drawn) { return drawn.fill(at.x, at.y, width, height); })) return 0;
        of(vm).grid_.fill(at.x, at.y, width, height, glyph, fg, bg);
        return 0;
    }

    // screen.get(x, y): the glyph of a cell as a string, nil outside the grid.
    static int get(NoxVM *vm, int) {
        const auto [x, y] = cellArg(vm, 1);
        if (nox_has_error(vm)) return 0;
        const Grid &grid = of(vm).grid_;
        if (!grid.inside(x, y)) return 0;
        std::string glyph;
        appendUtf8(glyph, grid.at(x, y).glyph);
        pushValue(vm, glyph);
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
            : first(cellArg(vm, 1)),
              from(cellArg(vm, 6)),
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
        ByNumber<Cell> looks(vm, 9, "looks, each [glyph, fg, bg?],", [&](int at) {
            Cell look{U' ', kWhite, ground};
            return itemsAt(vm, at, 2, look.glyph, look.fg, look.bg) ? std::optional(look) : std::nullopt;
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

    // screen.dim(x, y, width, height, light): makes a rectangle of cells darker,
    // [light] times as bright (0 to 1), and what is drawn under them as well.
    static int dim(NoxVM *vm, int) {
        const Point at = cellArg(vm, 1);
        int width = nox_check_integer(vm, 3);
        int height = nox_check_integer(vm, 4);
        double light = nox_check_number(vm, 5);
        if (nox_has_error(vm)) return 0;
        if (!(light >= 0 && light <= 1)) return nox_error_argument(vm, 5, "the light must be between 0 and 1");
        of(vm).grid_.dim(at.x, at.y, width, height, light);
        return 0;
    }

    // screen.tile(n): the character that stands for tile n (from 0) of the
    // tiles that screen.open asked for.
    static int tile(NoxVM *vm, int) {
        int index = nox_check_integer(vm, 1);
        if (nox_has_error(vm)) return 0;
        if (index < 0 || index >= kMaxTiles) return nox_error_argument(vm, 1, "no tile %d", index);
        pushValue(vm, kFirstTile + static_cast<char32_t>(index));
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
        if (frames < 1 || frames > 256) return nox_error_argument(vm, 2, "an animation has 1 to 256 frames, not %d", frames);
        if (!(seconds > 0)) return nox_error_argument(vm, 3, "a frame lasts more than 0 seconds");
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
    {"dim", Screen::dim, 5, 5},
    {"tile", Screen::tile, 1, 1},
    {"display", Screen::display, 0, 0},
    {"keyAt", Screen::keyAt, 1, 1},
    {"placeOf", Screen::placeOf, 1, 1},
    {"down", Screen::down, 1, 1},
    {"take", Screen::take, 1, 1},
    {"kept", Screen::kept, 0, 0},
    {"animate", Screen::animate, 3, 4},
    {"letter", Screen::letter, 2, 2},
    {nullptr, nullptr, 0, 0},
};

}  // namespace lucerna
