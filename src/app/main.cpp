// The Lucerna program: an SDL3 window that runs a game written in Nox.
//
//   lucerna [game/main.nox] [--frames N]
//
// F5 loads the game's scripts again; when a script fails, its error is
// shown in the window until then.
//
// Until the font renderer lands, glyphs are drawn with SDL's built-in 8x8
// debug font, which knows only ASCII: other glyphs show as '?'.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#include "../core/grid.hpp"
#include "../core/utf8.hpp"
#include "../script/script.hpp"

namespace {

using namespace lucerna;

constexpr int kCellSize = 16;
// About a second of script work in one callback before it is stopped.
constexpr long kStepLimit = 100'000'000;

struct Options {
    std::filesystem::path main = "main.nox";
    long frames = -1;  // Quit after this many frames; -1: never.
};

bool parseArgs(int argc, char **argv, Options &options) {
    bool haveMain = false;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--frames" && i + 1 < argc) {
            options.frames = std::strtol(argv[++i], nullptr, 10);
        } else if (!arg.empty() && arg[0] != '-' && !haveMain) {
            options.main = arg;
            haveMain = true;
        } else {
            return false;
        }
    }
    return true;
}

bool isModifier(SDL_Keycode key) {
    switch (key) {
        case SDLK_LSHIFT:
        case SDLK_RSHIFT:
        case SDLK_LCTRL:
        case SDLK_RCTRL:
        case SDLK_LALT:
        case SDLK_RALT:
        case SDLK_LGUI:
        case SDLK_RGUI:
        case SDLK_CAPSLOCK:
        case SDLK_MODE:
            return true;
        default:
            return false;
    }
}

// The name a script gets for a key: SDL's name in lower case with spaces
// as underscores ("a", "up", "keypad_8", "f1"), "enter" for Return, and
// "ctrl+", "alt+" and "shift+" in front while those are held.
std::string keyName(const SDL_KeyboardEvent &event) {
    std::string name = SDL_GetKeyName(event.key);
    for (char &c : name) {
        c = c == ' ' ? '_' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (name == "return") name = "enter";
    std::string prefix;
    if (event.mod & SDL_KMOD_CTRL) prefix += "ctrl+";
    if (event.mod & SDL_KMOD_ALT) prefix += "alt+";
    if (event.mod & SDL_KMOD_SHIFT) prefix += "shift+";
    return prefix + name;
}

// Fills the grid with the script's error, a line of it per row.
void showError(Grid &grid, const std::string &error) {
    Color red = Color::fromHex(0xff6060);
    Color text = Color::fromHex(0xe0e0e0);
    grid.clear(Color::fromHex(0x200808));
    grid.print(1, 1, decodeUtf8("The script failed. F5: load it again, Escape: quit."), red);
    int row = 3;
    std::size_t start = 0;
    while (start < error.size() && row < grid.rows()) {
        std::size_t end = error.find('\n', start);
        if (end == std::string::npos) end = error.size();
        std::u32string line = decodeUtf8(std::string_view(error).substr(start, end - start));
        // Wrap what does not fit.
        std::size_t width = static_cast<std::size_t>(std::max(grid.cols() - 2, 1));
        for (std::size_t at = 0; at < line.size() || at == 0; at += width) {
            if (row >= grid.rows()) break;
            grid.print(1, row++, std::u32string_view(line).substr(at, width), text);
            if (line.empty()) break;
        }
        start = end + 1;
    }
}

void render(SDL_Renderer *renderer, const Grid &grid) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    for (int y = 0; y < grid.rows(); y++) {
        for (int x = 0; x < grid.cols(); x++) {
            const Cell &cell = grid.at(x, y);
            SDL_FRect rect{static_cast<float>(x * kCellSize), static_cast<float>(y * kCellSize),
                           static_cast<float>(kCellSize), static_cast<float>(kCellSize)};
            SDL_SetRenderDrawColor(renderer, cell.bg.r, cell.bg.g, cell.bg.b, 255);
            SDL_RenderFillRect(renderer, &rect);
        }
    }
    // The debug font is 8x8: draw it twice as large.
    SDL_SetRenderScale(renderer, 2.0f, 2.0f);
    char text[2] = {0, 0};
    for (int y = 0; y < grid.rows(); y++) {
        for (int x = 0; x < grid.cols(); x++) {
            const Cell &cell = grid.at(x, y);
            if (cell.glyph == U' ') continue;
            text[0] = cell.glyph < 0x7f && cell.glyph > 0x20 ? static_cast<char>(cell.glyph) : '?';
            SDL_SetRenderDrawColor(renderer, cell.fg.r, cell.fg.g, cell.fg.b, 255);
            SDL_RenderDebugText(renderer, static_cast<float>(x * kCellSize / 2), static_cast<float>(y * kCellSize / 2),
                                text);
        }
    }
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    SDL_RenderPresent(renderer);
}

// Makes the window fit the grid the script asked for.
void applyConfig(SDL_Window *window, SDL_Renderer *renderer, const ScreenConfig &config) {
    int width = config.cols * kCellSize;
    int height = config.rows * kCellSize;
    SDL_SetWindowTitle(window, config.title.c_str());
    SDL_SetWindowSize(window, width, height);
    SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    SDL_SetRenderLogicalPresentation(renderer, width, height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
}

}  // namespace

int main(int argc, char **argv) {
    Options options;
    if (!parseArgs(argc, argv, options)) {
        std::cerr << "usage: lucerna [game/main.nox] [--frames N]\n";
        return 2;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL_Init: " << SDL_GetError() << "\n";
        return 1;
    }
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Lucerna", 60 * kCellSize, 34 * kCellSize,
                                     SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY, &window, &renderer)) {
        std::cerr << "SDL_CreateWindowAndRenderer: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderVSync(renderer, 1);

    Grid grid;
    int status = 0;
    {
        Script script(grid);
        script.setStepLimit(kStepLimit);
        script.load(options.main);
        ScreenConfig shown = script.config();
        applyConfig(window, renderer, shown);

        Uint64 last = SDL_GetTicksNS();
        bool running = true;
        for (long frame = 0; running && frame != options.frames; frame++) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_QUIT) {
                    running = false;
                } else if (event.type == SDL_EVENT_KEY_DOWN) {
                    if (event.key.key == SDLK_F5) {
                        script.reload();
                    } else if (script.failed()) {
                        if (event.key.key == SDLK_ESCAPE) running = false;
                    } else if (!isModifier(event.key.key)) {
                        script.key(keyName(event.key));
                    }
                }
            }

            Uint64 now = SDL_GetTicksNS();
            script.update(static_cast<double>(now - last) / 1e9);
            last = now;
            script.draw();
            if (script.quitRequested()) running = false;

            if (script.config() != shown) {
                shown = script.config();
                applyConfig(window, renderer, shown);
            }
            if (script.failed()) showError(grid, script.error());
            render(renderer, grid);
        }
        // A test run (--frames) fails when the script does.
        if (options.frames >= 0 && script.failed()) status = 1;
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}
