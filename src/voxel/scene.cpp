#include "scene.hpp"

#include <cmath>

namespace lucerna {

std::optional<std::pair<int, int>> Scene::shown(int x, int y) const {
    double across = (x - eyeX) - (y - eyeY);
    double down = (x - eyeX) + (y - eyeY);
    int column = static_cast<int>(std::floor(left + width / 2.0 + across * zoom / 2));
    int row = static_cast<int>(std::floor(top + height / 2.0 + down * zoom / 4));
    if (column < left || row < top || column >= left + width || row >= top + height) return std::nullopt;
    return std::make_pair(column, row);
}

std::optional<std::pair<int, int>> Scene::under(int column, int row) const {
    if (column < left || row < top || column >= left + width || row >= top + height) return std::nullopt;
    double across = (column + 0.5 - left - width / 2.0) * 2 / zoom;
    double down = (row + 0.5 - top - height / 2.0) * 4 / zoom;
    return std::make_pair(static_cast<int>(std::floor(eyeX + (down + across) / 2 + 0.5)),
                          static_cast<int>(std::floor(eyeY + (down - across) / 2 + 0.5)));
}

}  // namespace lucerna
