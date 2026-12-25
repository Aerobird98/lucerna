// The picture in the window, without the program around it: what the window
// shows already is not drawn again, and whatever is new is.
#include "../../src/app/view.hpp"

#include <SDL3/SDL.h>

#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <unordered_map>
#include <vector>

using namespace lucerna;

static int failures = 0;

static void expect(bool condition, const char *what) {
    if (condition) return;
    std::cerr << "FAILED: " << what << "\n";
    failures++;
}

static void look(SDL_Window *window, SDL_Renderer *renderer, const std::string &cube) {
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

    // What the window lost, or has another size for, is drawn anew.
    view.renew();
    expect(changes(), "a window that lost its picture has it drawn anew");
    SDL_SetWindowSize(window, 330, 170);
    SDL_SyncWindow(window);
    expect(changes(), "and so has a window of another size");
    expect(!changes(), "once");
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
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    if (failures > 0) return 1;
    std::cout << "view_test: ok\n";
    return 0;
}
