#include "scene.hpp"

#include <cmath>
#include <utility>

namespace lucerna {

void Scene::renew() {
    Scene fresh;
    fresh.set = set + 1;
    fresh.changes = changes + 1;
    *this = std::move(fresh);
}

std::optional<Point> Scene::shown(int x, int y) const {
    double across = (x - eyeX) - (y - eyeY);
    double down = (x - eyeX) + (y - eyeY);
    int column = static_cast<int>(std::floor(left + width / 2.0 + across * zoom / 2));
    int row = static_cast<int>(std::floor(top + height / 2.0 + down * zoom / 4));
    if (column < left || row < top || column >= left + width || row >= top + height) return std::nullopt;
    return Point{column, row};
}

std::optional<Point> Scene::under(int column, int row) const {
    if (column < left || row < top || column >= left + width || row >= top + height) return std::nullopt;
    double across = (column + 0.5 - left - width / 2.0) * 2 / zoom;
    double down = (row + 0.5 - top - height / 2.0) * 4 / zoom;
    return Point{static_cast<int>(std::floor(eyeX + (down + across) / 2 + 0.5)),
                 static_cast<int>(std::floor(eyeY + (down - across) / 2 + 0.5))};
}

bool Scene::reaches(int x, int y) const {
    // A cell is two halves wide and one high, and what stands on it one
    // or two of those high, or deep.
    double half = zoom / 2;
    double across = ((x - eyeX) - (y - eyeY)) * half;
    double down = ((x - eyeX) + (y - eyeY) - 1) * half / 2;
    // (Moved by a cell both ways, the eye goes two of the halves across, or one
    // down.)
    return std::abs(across) <= width / 2.0 + 3 * half && std::abs(down) <= height / 2.0 + 3 * half;
}

}  // namespace lucerna
