#include "scene.hpp"

#include <algorithm>
#include <climits>
#include <cmath>
#include <functional>
#include <limits>
#include <numeric>
#include <utility>

namespace lucerna {

namespace {

constexpr double kNever = std::numeric_limits<double>::infinity();

}  // namespace

Lamp hung(const Field &opaque, const Light &light) {
    constexpr double kBefore = kCellVoxels / 2.0 + kBlockVoxels;
    Lamp lamp{light, (light.at.x + 0.5) * kCellVoxels, (light.at.y + 0.5) * kCellVoxels};
    std::vector<Point> open;
    for (Point way : kStraight) {
        const Point at = light.at + way;
        if (opaque.inside(at) && opaque.at(at) == 0) open.push_back(way);
    }
    if (opaque.inside(light.at) && opaque.at(light.at) != 0 && open.size() == 1) {
        lamp.x += open[0].x * kBefore;
        lamp.y += open[0].y * kBefore;
    }
    return lamp;
}

void Scene::renew() {
    Scene fresh;
    fresh.set = set + 1;
    fresh.changes = changes + 1;
    *this = std::move(fresh);
}

Point Ring::cell() const { return {static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y))}; }

Point Eye::cell() const { return {static_cast<int>(std::floor(x / kCellVoxels)), static_cast<int>(std::floor(y / kCellVoxels))}; }

std::array<Place, 3> Eye::ways() const {
    return {{{std::cos(turn) * std::cos(up), std::sin(turn) * std::cos(up), std::sin(up)},
             {-std::sin(turn), std::cos(turn), 0},
             {-std::cos(turn) * std::sin(up), -std::sin(turn) * std::sin(up), std::cos(up)}}};
}

double Eye::row(int rows) const { return 2 * std::tan(high / 2) / rows; }

void Scene::gather() {
    std::array<double, 6> now{static_cast<double>(changes), eyeX, eyeY, zoom, static_cast<double>(width), static_cast<double>(height)};
    if (eye) now = {static_cast<double>(changes), static_cast<double>(eye->cell().x), static_cast<double>(eye->cell().y)};
    if (std::exchange(gathered_, now) == now) return;
    things.clear();
    rings.clear();
    for (Point at : reached(piles)) {
        const bool seen = !sight.inside(at) || sight.at(at) != 0;
        for (Placed thing : piles.at(at)) {
            if (!seen) thing.look = Look::kMemory;
            thing.ground = high(at);
            thing.z += thing.ground;
            things.push_back(thing);
            if (seen && thing.rings > 0) rings.push_back({static_cast<double>(at.x), static_cast<double>(at.y), thing.rings, thing.late, models[static_cast<std::size_t>(thing.model)].round()});
        }
    }
    lying = things.size();
    for (Placed thing : put) {
        thing.ground = high({thing.x, thing.y});
        things.push_back(thing);
    }
    rings.insert(rings.end(), stirred.begin(), stirred.end());
}

bool Scene::holds(double column, double row) const { return column >= left && row >= top && column < left + width && row < top + height; }

Place Scene::toward(int column, int row) const {
    const auto [ahead, right, above] = eye->ways();
    const double aside = (column + 0.5 - left - width / 2.0) * eye->row(height);
    const double up = (top + height / 2.0 - row - 0.5) * eye->row(height);
    Place way{};
    for (std::size_t i = 0; i < 3; i++) way[i] = ahead[i] + right[i] * aside + above[i] * up;
    return way;
}

std::optional<Point> Scene::shown(int x, int y, int z) const {
    double across = ((x - eyeX) - (y - eyeY)) * zoom / 2;
    double down = ((x - eyeX) + (y - eyeY)) * zoom / 4 - z * zoom / (2 * kCellVoxels);
    if (eye) {
        const Place off{(x + 0.5) * kCellVoxels - eye->x, (y + 0.5) * kCellVoxels - eye->y, high({x, y}) + z - eye->z};
        auto far = [&](const Place &way) { return std::inner_product(off.begin(), off.end(), way.begin(), 0.0); };
        const auto [ahead, right, above] = eye->ways();
        if (far(ahead) <= 0) return std::nullopt;
        across = far(right) / far(ahead) / eye->row(height);
        down = -far(above) / far(ahead) / eye->row(height);
    }
    const double column = std::floor(left + width / 2.0 + across);
    const double row = std::floor(top + height / 2.0 + down);
    if (!holds(column, row)) return std::nullopt;
    return Point{static_cast<int>(column), static_cast<int>(row)};
}

std::optional<Point> Scene::under(int column, int row) const {
    if (!holds(column, row)) return std::nullopt;
    if (eye) {
        // (The first cell on whose other side it is than on that of the one it comes from.)
        const Place way = toward(column, row);
        Point cell = eye->cell();
        const bool under = eye->z < high(cell);
        for (double far = 0; far < kFarthest * kCellVoxels;) {
            auto side = [&](int at, double from, double way) { return ((at + (way > 0 ? 1 : 0)) * kCellVoxels - from) / way; };
            const double toX = way[0] == 0 ? kNever : side(cell.x, eye->x, way[0]);
            const double toY = way[1] == 0 ? kNever : side(cell.y, eye->y, way[1]);
            const double to = std::min({toX, toY, static_cast<double>(kFarthest * kCellVoxels)});
            for (const double end : {far, to}) {
                if ((eye->z + way[2] * end < high(cell)) != under) return cell;
            }
            far = to;
            (toX < toY ? cell.x : cell.y) += (toX < toY ? way[0] : way[1]) > 0 ? 1 : -1;
        }
        return std::nullopt;
    }
    double across = (column + 0.5 - left - width / 2.0) * 2 / zoom;
    double down = (row + 0.5 - top - height / 2.0) * 4 / zoom;
    return Point{static_cast<int>(std::floor(eyeX + (down + across) / 2 + 0.5)),
                 static_cast<int>(std::floor(eyeY + (down - across) / 2 + 0.5))};
}

std::vector<int> Scene::before(int column, int row) const {
    const Place from{eye->x, eye->y, eye->z};
    const Place way = toward(column, row);
    // How far on it comes into a box, if it does.
    auto into = [&](const Place &corner, double wide, double high) {
        const auto [part, last] = Box{corner, {corner[0] + wide, corner[1] + wide, corner[2] + high}}.crossed(from, way);
        return part < last ? part : kNever;
    };
    std::vector<std::pair<double, int>> all;
    for (int i = 0; i < static_cast<int>(things.size()); i++) {
        const Placed &thing = things[static_cast<std::size_t>(i)];
        const Model &model = models[static_cast<std::size_t>(thing.model)];
        const Place corner{static_cast<double>(thing.x * kCellVoxels + thing.dx), static_cast<double>(thing.y * kCellVoxels + thing.dy), static_cast<double>(thing.z)};
        if ((i < static_cast<int>(lying) && model.moves()) || into(corner, kCellVoxels, kMostHigh) == kNever) continue;
        double far = kNever;
        model.each(model.frameAt(std::max(0, thing.still)), thing.turn, [&](const Voxel &voxel) {
            if (!through(model.paint(voxel.color).matter)) far = std::min(far, into({corner[0] + voxel.x, corner[1] + voxel.y, corner[2] + voxel.z}, 1, 1));
        });
        if (far < kNever) all.emplace_back(far - thing.nearer(), i);
    }
    std::sort(all.begin(), all.end());
    std::vector<int> found;
    for (const auto &[far, thing] : all) {
        found.push_back(thing);
        if (thing < static_cast<int>(lying)) break;
    }
    return found;
}

std::vector<int> Scene::seen(int column, int row) const {
    if (!holds(column, row)) return {};
    if (eye) return before(column, row);
    // The picture as it is at one pixel a voxel, from the far corner of the
    // level's first cell: of it, what that cell of the grid shows (of its
    // middle, were it wider than a cell of the level).
    constexpr int kWide = 2 * kCellVoxels;
    double dots = kWide / zoom;
    int side = std::clamp(static_cast<int>(std::lround(dots)), 1, kWide);
    int left0 = static_cast<int>(std::lround((eyeX - eyeY) * kCellVoxels + (column + 0.5 - left - width / 2.0) * dots - side / 2.0));
    int top0 = static_cast<int>(std::lround((eyeX + eyeY + 1) * kCellVoxels / 2 + (row + 0.5 - top - height / 2.0) * dots - side / 2.0));
    struct Dot {
        int depth = INT_MIN;
        int thing = -1;
    };
    std::vector<Dot> nearest(static_cast<std::size_t>(side) * side);
    for (int i = 0; i < static_cast<int>(things.size()); i++) {
        const Placed &thing = things[static_cast<std::size_t>(i)];
        int fromX = (thing.x - thing.y) * kCellVoxels + thing.dx - thing.dy - left0;
        int fromY = (thing.x + thing.y) * kCellVoxels / 2 + ((thing.dx + thing.dy) >> 1) - thing.z - top0;
        if (fromX <= -kCellVoxels || fromX >= side + kCellVoxels || fromY <= -kCellVoxels || fromY >= side + kMostHigh) continue;
        int near = (thing.x + thing.y) * kCellVoxels + thing.dx + thing.dy + thing.z + thing.nearer();
        const Model &model = models[static_cast<std::size_t>(thing.model)];
        model.each(model.frameAt(std::max(0, thing.still)), thing.turn, [&](const Voxel &voxel) {
            if (through(model.paint(voxel.color).matter)) return;
            // Two dots wide and as many high.
            int x = fromX + voxel.x - voxel.y - 1;
            int y = fromY + (voxel.x + voxel.y) / 2 - voxel.z - 1;
            int depth = near + voxel.x + voxel.y + voxel.z;
            for (int dot = 0; dot < 4; dot++) {
                int atX = x + dot % 2;
                int atY = y + dot / 2;
                if (atX < 0 || atY < 0 || atX >= side || atY >= side) continue;
                Dot &at = nearest[static_cast<std::size_t>(atY) * side + atX];
                if (depth > at.depth) at = {depth, i};
            }
        });
    }
    std::vector<int> found;
    std::vector<int> count(things.size(), 0);
    for (const Dot &dot : nearest) {
        if (dot.thing >= 0 && count[static_cast<std::size_t>(dot.thing)]++ == 0) found.push_back(dot.thing);
    }
    std::stable_sort(found.begin(), found.end(), [&](int one, int other) { return count[static_cast<std::size_t>(one)] > count[static_cast<std::size_t>(other)]; });
    return found;
}

int Scene::ground(Point cell, Point beside) const {
    constexpr int kFoot = 8;
    constexpr int kNothing = INT_MIN;
    std::array<int, kFoot * kFoot> tops{};
    tops.fill(kNothing);
    constexpr int kFrom = (kCellVoxels - kFoot) / 2;
    for (Point at : piles.about(cell, 1)) {
        const int left = (at.x - cell.x) * kCellVoxels - beside.x - kFrom;
        const int top = (at.y - cell.y) * kCellVoxels - beside.y - kFrom;
        if (left <= -kCellVoxels || left >= kFoot || top <= -kCellVoxels || top >= kFoot) continue;
        for (const Placed &thing : piles.at(at)) {
            const Model &model = models[static_cast<std::size_t>(thing.model)];
            if (!model.firm) continue;
            model.each(model.frameAt(0), thing.turn, [&](const Voxel &voxel) {
                const int x = left + voxel.x;
                const int y = top + voxel.y;
                if (x < 0 || y < 0 || x >= kFoot || y >= kFoot || through(model.paint(voxel.color).matter)) return;
                int &tall = tops[static_cast<std::size_t>(y) * kFoot + static_cast<std::size_t>(x)];
                tall = std::max(tall, high(at) + thing.z + voxel.z + 1);
            });
        }
    }
    const auto least = tops.begin() + kFoot * kFoot / 4 - 1;
    std::nth_element(tops.begin(), least, tops.end(), std::greater<>());
    return *least == kNothing ? high(cell) : *least;
}

bool Scene::reaches(Point at) const {
    if (eye) {
        const Point off = at - eye->cell();
        return std::max(std::abs(off.x), std::abs(off.y)) <= kFarthest;
    }
    // A cell is two halves wide and one high, and what stands on it one
    // or two of those high, or deep.
    double half = zoom / 2;
    double across = ((at.x - eyeX) - (at.y - eyeY)) * half;
    double down = ((at.x - eyeX) + (at.y - eyeY) - 1) * half / 2;
    // (Moved by a cell both ways, the eye goes two of the halves across, or one
    // down.)
    return std::abs(across) <= width / 2.0 + 3 * half && std::abs(down) <= height / 2.0 + 3 * half;
}

}  // namespace lucerna
