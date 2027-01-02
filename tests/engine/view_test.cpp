// The picture in the window, without the program around it: what the window
// shows already is not drawn again, and whatever is new is.
#include "../../src/app/view.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <unordered_map>
#include <vector>

#include "test.hpp"

using namespace lucerna;

// What the window shows, pixel by pixel.
static std::vector<std::uint8_t> pixels(SDL_Renderer *renderer) {
    SDL_Surface *shown = SDL_RenderReadPixels(renderer, nullptr);
    if (shown == nullptr) return {};
    auto *first = static_cast<std::uint8_t *>(shown->pixels);
    std::vector<std::uint8_t> bytes(first, first + static_cast<std::ptrdiff_t>(shown->pitch) * shown->h);
    SDL_DestroySurface(shown);
    return bytes;
}

static void look(SDL_Window *window, SDL_Renderer *&renderer, const std::string &cube) {
    // A font of blocks, 2 by 3 pixels each.
    std::string error;
    std::vector<std::uint8_t> white(32 * 48 * 4, 255);
    View view(renderer, *Font::fromPixels(white.data(), 32, 48, error));
    Grid grid(16, 8);
    Animations animations;
    std::unordered_map<char32_t, char32_t> letters;
    Scene scene;
    double time = 0;
    auto changes = [&] {
        expect(view.draw(grid, animations, letters, scene, time), "a picture is drawn");
        return view.changed();
    };
    expect(changes(), "the first picture is new");
    expect(!changes(), "the same picture is not");
    grid.clear();
    grid.put(2, 1, U'@', kWhite);
    expect(changes(), "a glyph more is new");
    grid.clear();
    grid.put(2, 1, U'@', kWhite);
    expect(!changes(), "a grid written again as it was is not");
    letters[U'@'] = U'A';
    expect(changes(), "a letter that shows as another glyph is new");

    // An animated cell shows as often as it has another frame.
    grid.put(3, 1, U'a', kWhite);
    animations.set(U'a', {.frames = 2, .seconds = 0.5, .scatter = false});
    expect(changes(), "an animated cell is new");
    time = 0.4;
    expect(!changes(), "and is not while its frame lasts");
    time = 0.6;
    expect(changes(), "but is with its next frame");

    // The picture under the grid: a cube of two frames, the first a tick long.
    std::optional<Model> model = Model::read(cube, error);
    expect(model.has_value(), "the cube is read");
    if (!model) return;
    scene.models.push_back(*model);
    scene.things.push_back({});
    scene.left = 4, scene.top = 2, scene.width = 8, scene.height = 4, scene.changes = 1;
    grid.open(4, 2, 8, 4);
    time = 0;
    expect(changes(), "a cube under the grid is new");
    time = 0.1;
    expect(!changes(), "and is not while it stands still");
    time = 0.2;
    expect(changes(), "but is as it moves");

    // It is dimmed with the cells it shows under.
    auto brightest = [&] {
        std::vector<std::uint8_t> shown = pixels(renderer);
        int most = 0;
        for (std::size_t i = 0; i + 3 < shown.size(); i += 4) most = std::max(most, shown[i] + shown[i + 1] + shown[i + 2]);
        return most;
    };
    Grid whole = grid;
    grid.fill(0, 0, 16, 8, U' ', kWhite, kBlack);
    grid.open(4, 2, 8, 4);
    expect(changes(), "the cube alone");
    int bright = brightest();
    grid.dim(4, 2, 8, 4, 0.5);
    expect(changes() && bright > 0 && std::abs(brightest() - bright / 2) <= 3, "a dimmed cube is half as bright");
    grid = whole;
    changes();

    // An eye that is among the voxels has the same place under the grid, here one that looks
    // at the cube; each pixel of what it sees is as many of the window's wide as it says.
    time = 0;
    changes();
    const std::vector<std::uint8_t> afar = pixels(renderer);
    scene.eye = Eye{.x = 12, .y = 10, .z = 9, .turn = 3.9, .up = -0.5};
    expect(changes() && !changes() && brightest() > 0, "what an eye among them sees is new, once");
    // So many pixels side by side are alike at the least where any are not.
    auto wide = [&] {
        const std::vector<std::uint8_t> shown = pixels(renderer);
        int least = 320, run = 0;
        for (std::size_t at = 4; at < shown.size(); at += 4) {
            run++;
            if (std::equal(&shown[at], &shown[at] + 3, &shown[at - 4])) continue;
            least = std::min(least, run);
            run = 0;
        }
        return least;
    };
    expect(wide() == 1, "its pixels are as fine as the window's");
    scene.eye->grain = 5;
    expect(changes() && !changes() && wide() == 5, "or wider, also where they do not fit it evenly");
    scene.eye.reset();
    expect(changes() && !changes() && pixels(renderer) == afar, "and the picture from afar is there again");

    // What the window lost, or has another size for, is drawn anew.
    view.renew();
    expect(changes(), "a window that lost its picture has it drawn anew");
    SDL_SetWindowSize(window, 330, 170);
    SDL_SyncWindow(window);
    expect(changes(), "and so has a window of another size");
    expect(!changes(), "once");

    // A lost graphics device takes the renderer's textures with it: another
    // renderer shows the same picture, the cube too.
    std::vector<std::uint8_t> before = pixels(renderer);
    SDL_DestroyRenderer(renderer);
    renderer = SDL_CreateRenderer(window, nullptr);
    view.drawWith(renderer);
    expect(changes(), "another renderer has the picture drawn anew");
    expect(pixels(renderer) == before, "and shows what the last one did");
}

// Every glyph shows as it is in the font, to the pixel, wherever it lies in
// the atlas.
static void letters(SDL_Window *window, SDL_Renderer *renderer) {
    // 16 by 16 glyphs of 8 by 8 pixels, each a pattern of its own (the space none).
    std::string error;
    std::vector<std::uint8_t> drawn(128 * 128 * 4, 255);
    for (int y = 0; y < 128; y++) {
        for (int x = 0; x < 128; x++) {
            int which = y / 8 * 16 + x / 8;
            bool there = which != ' ' && (which >> (x + y) % 8 & 1) != 0;
            drawn[(y * 128 + x) * 4 + 3] = there ? 255 : 0;
        }
    }
    View view(renderer, *Font::fromPixels(drawn.data(), 128, 128, error));
    const std::vector<char32_t> &chars = view.font().chars();
    Grid grid(16, 16);
    for (std::size_t i = 0; i < chars.size(); i++) grid.put(static_cast<int>(i % 16), static_cast<int>(i / 16), chars[i], kWhite);
    for (int side : {130, 400}) {
        SDL_SetWindowSize(window, side, side);
        SDL_SyncWindow(window);
        expect(view.draw(grid, {}, {}, {}, 0), "the glyphs are drawn");
        SDL_Surface *shown = SDL_RenderReadPixels(renderer, nullptr);
        int cell = view.cellSize();
        Atlas atlas(view.font(), cell / view.unit());
        int wrong = 0;
        for (int y = 0; y < 16 * cell; y++) {
            for (int x = 0; x < 16 * cell; x++) {
                std::size_t which = static_cast<std::size_t>(y / cell) * 16 + x / cell;
                if (which >= chars.size()) continue;
                int slot = atlas.slot(chars[which]);
                std::size_t at = static_cast<std::size_t>(atlas.slotY(slot) + y % cell) * atlas.width() + atlas.slotX(slot) + x % cell;
                Uint8 red = 0;
                int margin = (side - 16 * cell) / 2;
                SDL_ReadSurfacePixel(shown, margin + x, margin + y, &red, nullptr, nullptr, nullptr);
                if (red != atlas.pixels()[at * 4 + 3]) wrong++;
            }
        }
        SDL_DestroySurface(shown);
        expect(wrong == 0, "each as it is in the font");
    }
}

int main(int argc, char **argv) {
    if (argc != 2) {
        std::cerr << "usage: view_test CUBE.vox\n";
        return 2;
    }
    std::ifstream file(argv[1], std::ios::binary);
    std::string cube{std::istreambuf_iterator<char>(file), {}};
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!SDL_Init(SDL_INIT_VIDEO) || !SDL_CreateWindowAndRenderer("view_test", 320, 160, 0, &window, &renderer)) {
        std::cerr << SDL_GetError() << "\n";
        return 1;
    }
    look(window, renderer, cube);
    letters(window, renderer);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    if (failures > 0) return 1;
    std::cout << "view_test: ok\n";
    return 0;
}
