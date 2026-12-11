// Animated tiles: a character whose cell shows, in turn, it and the
// characters after it, as tiles laid out one frame after another in the
// tile picture do. The grid keeps the first frame; whatever draws it asks
// for the frame to show now.
#pragma once

#include <unordered_map>

namespace lucerna {

struct Animation {
    int frames = 1;         // How many characters, from the first on.
    double seconds = 0.25;  // How long each one shows.
    bool scatter = false;   // Whether cells start at different frames, so
                            // that a room of them does not flicker in step.
};

class Animations {
   public:
    // [first] is animated from now on; frames of 1 or less make it still.
    void set(char32_t first, Animation animation);
    void clear() { animations_.clear(); }
    bool empty() const { return animations_.empty(); }

    // The character a cell at x, y with [glyph] shows [time] seconds in.
    char32_t frame(char32_t glyph, int x, int y, double time) const;

   private:
    std::unordered_map<char32_t, Animation> animations_;
};

}  // namespace lucerna
