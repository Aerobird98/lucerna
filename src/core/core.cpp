#include <algorithm>

#include "color.hpp"
#include "grid.hpp"
#include "utf8.hpp"

namespace lucerna {

// Colour.

static int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

std::optional<Color> Color::parse(std::string_view text) {
    if (text.empty() || text[0] != '#') return std::nullopt;
    text.remove_prefix(1);
    if (text.size() != 3 && text.size() != 6) return std::nullopt;

    std::uint32_t rgb = 0;
    for (char c : text) {
        int digit = hexDigit(c);
        if (digit < 0) return std::nullopt;
        // "#abc" means "#aabbcc".
        rgb = text.size() == 3 ? (rgb << 8) | static_cast<std::uint32_t>(digit * 17)
                               : (rgb << 4) | static_cast<std::uint32_t>(digit);
    }
    return fromHex(rgb);
}

// UTF-8.

std::u32string decodeUtf8(std::string_view text) {
    std::u32string out;
    out.reserve(text.size());
    std::size_t i = 0;
    while (i < text.size()) {
        unsigned char lead = static_cast<unsigned char>(text[i]);
        int length = lead < 0x80 ? 1 : (lead >> 5) == 0x6 ? 2
                                   : (lead >> 4) == 0xe   ? 3
                                   : (lead >> 3) == 0x1e  ? 4
                                                          : 0;
        char32_t codepoint = length == 1 ? lead : length == 2 ? lead & 0x1f
                                              : length == 3   ? lead & 0x0f
                                                              : lead & 0x07;
        bool valid = length > 0 && i + length <= text.size();
        for (int k = 1; valid && k < length; k++) {
            unsigned char next = static_cast<unsigned char>(text[i + k]);
            valid = (next >> 6) == 0x2;
            codepoint = (codepoint << 6) | (next & 0x3f);
        }
        // Overlong forms, surrogates and values past U+10FFFF are not text.
        static constexpr char32_t kSmallest[] = {0, 0, 0x80, 0x800, 0x10000};
        valid = valid && codepoint >= kSmallest[length] && codepoint <= 0x10ffff &&
                (codepoint < 0xd800 || codepoint > 0xdfff);
        if (valid) {
            out.push_back(codepoint);
            i += static_cast<std::size_t>(length);
        } else {
            out.push_back(U'�');
            i += 1;
        }
    }
    return out;
}

void appendUtf8(std::string &out, char32_t c) {
    if (c < 0x80) {
        out.push_back(static_cast<char>(c));
    } else if (c < 0x800) {
        out.push_back(static_cast<char>(0xc0 | (c >> 6)));
        out.push_back(static_cast<char>(0x80 | (c & 0x3f)));
    } else if (c < 0x10000) {
        out.push_back(static_cast<char>(0xe0 | (c >> 12)));
        out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3f)));
        out.push_back(static_cast<char>(0x80 | (c & 0x3f)));
    } else {
        out.push_back(static_cast<char>(0xf0 | (c >> 18)));
        out.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3f)));
        out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3f)));
        out.push_back(static_cast<char>(0x80 | (c & 0x3f)));
    }
}

// Grid.

int cellSide(int width, int height, int cols, int rows, int unit) {
    if (cols <= 0 || rows <= 0) return unit;
    return std::max(1, std::min(width / cols, height / rows) / unit) * unit;
}

void Grid::resize(int cols, int rows) {
    cols_ = std::max(cols, 0);
    rows_ = std::max(rows, 0);
    cells_.assign(static_cast<std::size_t>(cols_) * rows_, Cell{});
}

void Grid::write(int x, int y, char32_t glyph, std::optional<Color> fg, std::optional<Color> bg) {
    Cell &cell = cells_[index(x, y)];
    cell.glyph = glyph;
    if (fg) cell.fg = *fg;
    if (bg) {
        cell.bg = *bg;
        cell.open = false;
    }
}

void Grid::put(int x, int y, char32_t glyph, std::optional<Color> fg, std::optional<Color> bg) {
    if (inside(x, y)) write(x, y, glyph, fg, bg);
}

int Grid::print(int x, int y, std::u32string_view text, std::optional<Color> fg, std::optional<Color> bg) {
    if (y < 0 || y >= rows_) return 0;
    int written = 0;
    for (std::size_t i = 0; i < text.size(); i++) {
        long column = static_cast<long>(x) + static_cast<long>(i);
        if (column >= cols_) break;
        if (column < 0) continue;
        write(static_cast<int>(column), y, text[i], fg, bg);
        written++;
    }
    return written;
}

void Grid::fill(int x, int y, int width, int height, char32_t glyph, std::optional<Color> fg,
                std::optional<Color> bg) {
    int left = std::max(x, 0);
    int top = std::max(y, 0);
    int right = static_cast<int>(std::min<long>(static_cast<long>(x) + width, cols_));
    int bottom = static_cast<int>(std::min<long>(static_cast<long>(y) + height, rows_));
    for (int row = top; row < bottom; row++) {
        for (int column = left; column < right; column++) write(column, row, glyph, fg, bg);
    }
}

void Grid::open(int x, int y, int width, int height) {
    fill(x, y, width, height, U' ', kWhite, kBlack);
    for (int row = std::max(y, 0); row < std::min(y + height, rows_); row++) {
        for (int column = std::max(x, 0); column < std::min(x + width, cols_); column++) cells_[index(column, row)].open = true;
    }
}

void Grid::clear(Color bg) { std::fill(cells_.begin(), cells_.end(), Cell{U' ', kWhite, bg}); }

std::uint64_t Grid::hash(std::uint64_t seed) const {
    auto mix = [&seed](std::uint32_t value) {
        for (int i = 0; i < 4; i++) {
            seed ^= (value >> (8 * i)) & 0xff;
            seed *= 1099511628211ULL;
        }
    };
    mix(static_cast<std::uint32_t>(cols_));
    mix(static_cast<std::uint32_t>(rows_));
    for (const Cell &cell : cells_) {
        mix(static_cast<std::uint32_t>(cell.glyph));
        mix(static_cast<std::uint32_t>(cell.fg.r << 16 | cell.fg.g << 8 | cell.fg.b));
        mix(static_cast<std::uint32_t>(cell.bg.r << 16 | cell.bg.g << 8 | cell.bg.b));
        if (cell.open) mix(1);
    }
    return seed;
}

std::string Grid::text() const {
    std::string out;
    std::size_t keep = 0;  // Length of out up to the last row with a glyph.
    for (int row = 0; row < rows_; row++) {
        std::size_t lineStart = out.size();
        std::size_t lineEnd = lineStart;
        for (int column = 0; column < cols_; column++) {
            char32_t glyph = at(column, row).glyph;
            appendUtf8(out, glyph);
            if (glyph != U' ') lineEnd = out.size();
        }
        out.resize(lineEnd);
        out.push_back('\n');
        if (lineEnd > lineStart) keep = out.size();
    }
    out.resize(keep);
    return out;
}

}  // namespace lucerna
