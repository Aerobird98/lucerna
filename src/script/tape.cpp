#include "tape.hpp"

#include <algorithm>
#include <charconv>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <sstream>

#ifdef _WIN32
    #include <io.h>
#else
    #include <unistd.h>
#endif

#include "nox.h"
#include "pack/pack.hpp"
#include "script.hpp"
#include "core/pointer.hpp"

namespace lucerna {

namespace tape {

std::string key(std::string_view name) { return "key " + std::string(name); }

std::string click(int x, int y, std::string_view button) {
    return "click " + std::to_string(x) + " " + std::to_string(y) + " " + std::string(button);
}

std::string hover(int x, int y) { return "hover " + std::to_string(x) + " " + std::to_string(y); }

std::string leave() { return "leave"; }

std::string hold(int x, int y) { return "hold " + std::to_string(x) + " " + std::to_string(y); }

std::string drag(int fromX, int fromY, int x, int y) {
    return "drag " + std::to_string(fromX) + " " + std::to_string(fromY) + " " + std::to_string(x) + " " +
           std::to_string(y);
}

std::string display(const Display &display) {
    char density[32];
    std::snprintf(density, sizeof density, "%.17g", display.density);
    return "display " + std::to_string(display.width) + " " + std::to_string(display.height) + " " + density + " " +
           (display.touch ? "1" : "0") + " " + (display.platform.empty() ? "-" : display.platform);
}

std::string keys(const Keys &keys) {
    std::string line = "keys";
    for (const auto &[place, name] : keys) line += " " + place + " " + name;
    return line;
}

std::string frame(double seconds) {
    char text[32];
    std::snprintf(text, sizeof text, "%.4f", seconds);
    return std::string("frame ") + text;
}

std::string reload() { return "reload"; }

std::string restart() { return "restart"; }

std::string away() { return "away"; }

std::string pointer(const PointerEvent &e) {
    switch (e.kind) {
        case PointerEvent::Kind::Hover: return hover(e.x, e.y);
        case PointerEvent::Kind::Leave: return leave();
        case PointerEvent::Kind::Click: return click(e.x, e.y, e.button);
        case PointerEvent::Kind::Hold: return hold(e.x, e.y);
        case PointerEvent::Kind::Drag: return drag(e.fromX, e.fromY, e.x, e.y);
    }
    return {};
}

std::string line(std::string_view text) { return "line " + std::string(text); }
std::string end() { return "end"; }

std::optional<std::string> heard(std::string_view line) {
    if (line.rfind("line ", 0) != 0) return std::nullopt;
    return std::string(line.substr(5));
}

bool feed(Script &script, std::string_view line) {
    std::istringstream words{std::string(line)};
    std::string word;
    if (!(words >> word)) return false;
    int x = 0;
    int y = 0;
    if (word == "key") {
        std::string name;
        if (!(words >> name)) return false;
        script.key(name);
    } else if (word == "click") {
        std::string button;
        if (!(words >> x >> y >> button)) return false;
        script.click(x, y, button);
    } else if (word == "hover") {
        if (!(words >> x >> y)) return false;
        script.hover(x, y);
    } else if (word == "leave") {
        script.leave();
    } else if (word == "hold") {
        if (!(words >> x >> y)) return false;
        script.hold(x, y);
    } else if (word == "drag") {
        int toX = 0;
        int toY = 0;
        if (!(words >> x >> y >> toX >> toY)) return false;
        script.drag(x, y, toX, toY);
    } else if (word == "display") {
        Display display;
        int touch = 0;
        if (!(words >> display.width >> display.height >> display.density >> touch >> display.platform)) return false;
        display.touch = touch != 0;
        if (display.platform == "-") display.platform.clear();
        script.setDisplay(display);
    } else if (word == "keys") {
        Keys keys;
        std::string place;
        std::string name;
        while (words >> place) {
            if (!(words >> name)) return false;
            keys[place] = name;
        }
        script.setKeys(keys);
    } else if (word == "frame") {
        double seconds = 0;
        if (!(words >> seconds)) return false;
        script.update(seconds);
        script.draw();
    } else if (word == "reload") {
        script.reload();
    } else if (word == "restart") {
        script.restart();
    } else if (word == "away") {
        script.closing();  // What it returns is for a reload; this one goes on.
    } else {
        return false;
    }
    return true;
}

}  // namespace tape

namespace {

constexpr std::string_view kHeader = "lucerna proof 1";
constexpr char kAlphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

// A frame's line as tape::frame writes it, `frame SECONDS`: those in a row
// are one line of a proof, `frame SECONDS xCOUNT`. Any other line stays as
// it is, so that what is read is written back the same.
// The most lines a tape is read into, about 10 hours of frames at 60 a
// second: a proof that says it holds more (a run of frames a billion long)
// is broken, and the memory it would take is not asked for.
constexpr long kMostLines = 1L << 21;
// And the most bytes a run of frames is read into: that many lines as
// frames are written, and no more for a run of a frame written long.
constexpr size_t kMostRun = static_cast<size_t>(kMostLines) * 16;

bool plainFrame(std::string_view line) {
    return line.rfind("frame ", 0) == 0 && line.find(' ', 6) == std::string_view::npos;
}

// The box a crash ends, and the scripts it names (Recorder::catchCrashes).
Recorder *crashBox = nullptr;
NoxVM *crashVM = nullptr;

std::string escaped(std::string_view text) {
    std::string out;
    for (char c : text) {
        if (c == '\\') {
            out += "\\\\";
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\r') {
            out += "\\r";
        } else {
            out += c;
        }
    }
    return out;
}

std::string unescaped(std::string_view text) {
    std::string out;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '\\' && i + 1 < text.size()) {
            char next = text[++i];
            out += next == 'n' ? '\n' : next == 'r' ? '\r' : next;
        } else {
            out += text[i];
        }
    }
    return out;
}

}  // namespace

std::string toBase64(std::string_view bytes) {
    std::string out;
    size_t i = 0;
    for (; i + 2 < bytes.size(); i += 3) {
        unsigned n = (static_cast<unsigned char>(bytes[i]) << 16) | (static_cast<unsigned char>(bytes[i + 1]) << 8) |
                     static_cast<unsigned char>(bytes[i + 2]);
        out += kAlphabet[n >> 18];
        out += kAlphabet[(n >> 12) & 63];
        out += kAlphabet[(n >> 6) & 63];
        out += kAlphabet[n & 63];
    }
    if (i < bytes.size()) {
        unsigned n = static_cast<unsigned char>(bytes[i]) << 16;
        if (i + 1 < bytes.size()) n |= static_cast<unsigned char>(bytes[i + 1]) << 8;
        out += kAlphabet[n >> 18];
        out += kAlphabet[(n >> 12) & 63];
        out += i + 1 < bytes.size() ? kAlphabet[(n >> 6) & 63] : '=';
        out += '=';
    }
    return out;
}

std::optional<std::string> fromBase64(std::string_view text) {
    if (text.size() % 4 != 0) return std::nullopt;
    auto value = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };
    std::string out;
    for (size_t i = 0; i < text.size(); i += 4) {
        int pad = (text[i + 3] == '=') + (text[i + 2] == '=');
        if (pad > 0 && i + 4 != text.size()) return std::nullopt;
        int a = value(text[i]);
        int b = value(text[i + 1]);
        int c = pad >= 2 ? 0 : value(text[i + 2]);
        int d = pad >= 1 ? 0 : value(text[i + 3]);
        if (a < 0 || b < 0 || c < 0 || d < 0) return std::nullopt;
        unsigned n = (a << 18) | (b << 12) | (c << 6) | d;
        out += static_cast<char>(n >> 16);
        if (pad < 2) out += static_cast<char>((n >> 8) & 255);
        if (pad < 1) out += static_cast<char>(n & 255);
    }
    return out;
}

std::string Proof::write() const {
    std::string out(kHeader);
    out += "\nversion " + version + "\ngame " + game + "\nentropy " + std::to_string(entropy) + "\n";
    for (const auto &[name, bytes] : files) out += "file " + name + " " + toBase64(bytes) + "\n";
    if (!error.empty()) out += "error " + escaped(error) + "\n";
    if (!report.empty()) out += "report " + escaped(report) + "\n";
    out += "tape\n";
    for (size_t i = 0; i < tape.size();) {
        size_t same = i + 1;
        if (plainFrame(tape[i])) {
            while (same < tape.size() && tape[same] == tape[i]) same++;
        }
        out += tape[i] + (same - i > 1 ? " x" + std::to_string(same - i) : "") + "\n";
        i = same;
    }
    return out;
}

Recorder::~Recorder() {
    if (crashBox == this) crashBox = nullptr;
    if (file_ != nullptr) std::fclose(file_);
}

bool Recorder::begin(const std::filesystem::path &path, const std::string &version, const std::string &game,
                     std::uint64_t entropy, const std::filesystem::path &store) {
    Proof head;
    head.version = version;
    head.game = game;
    head.entropy = entropy;
    std::error_code error;
    std::vector<std::filesystem::path> names;
    for (const auto &entry : std::filesystem::directory_iterator(store, error)) {
        std::string name = entry.path().filename().string();
        if (entry.is_regular_file(error) && !name.empty() && name[0] != '.') names.push_back(entry.path());
    }
    std::sort(names.begin(), names.end());
    for (const auto &name : names) {
        std::string bytes;
        if (readWhole(name, bytes)) head.files.emplace_back(name.filename().string(), std::move(bytes));
    }
    std::filesystem::create_directories(path.parent_path(), error);
    file_ = std::fopen(path.string().c_str(), "wb");
    if (file_ == nullptr) return false;
    path_ = path;
    std::string text = head.write();
    std::fwrite(text.data(), 1, text.size(), file_);
    std::fflush(file_);
    return true;
}

void Recorder::put(const std::string &line) {
    std::fwrite(line.data(), 1, line.size(), file_);
    std::fputc('\n', file_);
}

void Recorder::give(const std::string &line) {
    if (file_ == nullptr) return;
    if (line.rfind("frame ", 0) == 0) {
        if (line == frame_) {
            frames_++;
        } else {
            flushFrames();
            frame_ = line;
            frames_ = 1;
        }
        // About a second of frames: what led here is on the disk.
        if (++since_ >= 60) flush();
        return;
    }
    flushFrames();
    put(line);
}

void Recorder::flushFrames() {
    if (frames_ > 0) put(frame_ + (frames_ > 1 ? " x" + std::to_string(frames_) : ""));
    frame_.clear();
    frames_ = 0;
}

void Recorder::flush() {
    if (file_ == nullptr) return;
    flushFrames();
    std::fflush(file_);
    since_ = 0;
}

bool Recorder::proof(const std::string &error, const std::string &report, const std::filesystem::path &to) {
    if (file_ == nullptr) return false;
    flush();
    std::error_code failure;
    std::filesystem::create_directories(to.parent_path(), failure);
    std::filesystem::copy_file(path_, to, std::filesystem::copy_options::overwrite_existing, failure);
    if (failure) return false;
    std::FILE *out = std::fopen(to.string().c_str(), "ab");
    if (out == nullptr) return false;
    std::string line = "error " + escaped(error) + "\n";
    if (!report.empty()) line += "report " + escaped(report) + "\n";
    std::fwrite(line.data(), 1, line.size(), out);
    return std::fclose(out) == 0;
}

namespace {

// What a crash handler may use: no allocation, no locks but the box's own.
void writeAll(int file, const char *text, size_t length) {
    while (length > 0) {
#ifdef _WIN32
        int wrote = _write(file, text, static_cast<unsigned>(length));
#else
        auto wrote = write(file, text, length);
#endif
        if (wrote <= 0) return;
        text += wrote;
        length -= static_cast<size_t>(wrote);
    }
}

void writeText(int file, const char *text) { writeAll(file, text, std::strlen(text)); }

void writeNumber(int file, long number) {
    char digits[24];
    int at = sizeof digits;
    do {
        digits[--at] = static_cast<char>('0' + number % 10);
        number /= 10;
    } while (number > 0);
    writeAll(file, digits + at, sizeof digits - static_cast<size_t>(at));
}

// [text] as escaped() writes it.
void writeEscaped(int file, const char *text, size_t length) {
    for (size_t i = 0; i < length; i++) {
        writeAll(file, text[i] == '\n' ? "\\n" : text[i] == '\\' ? "\\\\" : text + i, text[i] == '\n' || text[i] == '\\' ? 2 : 1);
    }
}

const char *signalName(int signal) {
    switch (signal) {
        case SIGSEGV: return "SIGSEGV, a bad memory access";
        case SIGFPE: return "SIGFPE, an arithmetic fault";
        case SIGILL: return "SIGILL, an illegal instruction";
        case SIGABRT: return "SIGABRT, an abort";
#ifdef SIGBUS
        case SIGBUS: return "SIGBUS, a bad memory access";
#endif
        default: return "a signal";
    }
}

const int kCrashSignals[] = {SIGSEGV, SIGFPE, SIGILL, SIGABRT,
#ifdef SIGBUS
                             SIGBUS
#endif
};

}  // namespace

void Recorder::crashed(int signal) {
    Recorder *box = crashBox;
    if (box != nullptr && box->file_ != nullptr) {
        // What the box held back, then the error.
        std::fflush(box->file_);
#ifdef _WIN32
        int file = _fileno(box->file_);
#else
        int file = fileno(box->file_);
#endif
        if (box->frames_ > 0) {
            writeAll(file, box->frame_.data(), box->frame_.size());
            if (box->frames_ > 1) {
                writeText(file, " x");
                writeNumber(file, box->frames_);
            }
            writeText(file, "\n");
        }
        writeText(file, "error The program crashed (");
        writeText(file, signalName(signal));
        writeText(file, ")");
        static char where[4096];
        size_t length = crashVM != nullptr ? nox_where(crashVM, where, sizeof where) : 0;
        if (length > 0) {
            writeText(file, " while the scripts ran:\\n");
            writeEscaped(file, where, length);
        }
        writeText(file, "\n");
    }
    std::signal(signal, SIG_DFL);
    std::raise(signal);
}

void Recorder::catchCrashes() {
    crashBox = this;
    for (int signal : kCrashSignals) std::signal(signal, [](int caught) { Recorder::crashed(caught); });
}

void Recorder::scripts(NoxVM *vm) { crashVM = vm; }

void Recorder::end() {
    if (crashBox == this) crashBox = nullptr;
    if (file_ == nullptr) return;
    std::fclose(file_);
    file_ = nullptr;
    std::error_code error;
    std::filesystem::remove(path_, error);
}

std::optional<Proof> Proof::read(std::string_view text, std::string &why) {
    Proof proof;
    bool header = false;
    bool taped = false;
    size_t number = 0;
    while (!text.empty()) {
        size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
        number++;
        while (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.empty()) continue;
        if (!header) {
            if (line != kHeader) {
                why = "not a proof: it does not begin with \"" + std::string(kHeader) + "\"";
                return std::nullopt;
            }
            header = true;
            continue;
        }
        if (taped && line.rfind("error ", 0) == 0) {
            proof.error = unescaped(line.substr(6));  // A box ends with it (Recorder::proof).
            continue;
        }
        if (taped && line.rfind("report ", 0) == 0) {
            proof.report = unescaped(line.substr(7));
            continue;
        }
        if (taped) {
            size_t times = line.rfind(" x");
            long count = 0;
            bool run = times != std::string_view::npos && plainFrame(line.substr(0, times));
            if (run) {
                const char *end = line.data() + line.size();
                std::from_chars_result read = std::from_chars(line.data() + times + 2, end, count);
                run = read.ec == std::errc{} && read.ptr == end && count > 0;
            }
            if (run) {
                // A line ends without its \r, so the frame of a run does too.
                std::string_view base = line.substr(0, times);
                while (!base.empty() && base.back() == '\r') base.remove_suffix(1);
                if (count > kMostLines - static_cast<long>(proof.tape.size()) ||
                    static_cast<size_t>(count) > kMostRun / (base.size() + 1)) {
                    why = "line " + std::to_string(number) + ": the tape is longer than a proof can be";
                    return std::nullopt;
                }
                for (long i = 0; i < count; i++) proof.tape.emplace_back(base);
            } else {
                proof.tape.emplace_back(line);
            }
            continue;
        }
        size_t space = line.find(' ');
        std::string_view word = line.substr(0, space);
        std::string_view rest = space == std::string_view::npos ? std::string_view{} : line.substr(space + 1);
        if (word == "version") {
            proof.version = rest;
        } else if (word == "game") {
            proof.game = rest;
        } else if (word == "entropy") {
            auto [at, failure] = std::from_chars(rest.data(), rest.data() + rest.size(), proof.entropy);
            if (failure != std::errc{}) {
                why = "line " + std::to_string(number) + ": the entropy is no number";
                return std::nullopt;
            }
        } else if (word == "file") {
            size_t gap = rest.find(' ');
            std::optional<std::string> bytes =
                gap == std::string_view::npos ? std::optional<std::string>("") : fromBase64(rest.substr(gap + 1));
            if (!bytes) {
                why = "line " + std::to_string(number) + ": the file is not base64";
                return std::nullopt;
            }
            proof.files.emplace_back(std::string(rest.substr(0, gap)), std::move(*bytes));
        } else if (word == "error") {
            proof.error = unescaped(rest);
        } else if (word == "report") {
            proof.report = unescaped(rest);
        } else if (word == "tape") {
            taped = true;
        } else {
            why = "line " + std::to_string(number) + ": \"" + std::string(word) + "\" is not part of a proof";
            return std::nullopt;
        }
    }
    if (!header) {
        why = "not a proof: it is empty";
        return std::nullopt;
    }
    return proof;
}

long Proof::frames() const {
    long count = 0;
    for (const std::string &line : tape) count += line.rfind("frame ", 0) == 0;
    return count;
}

std::uint64_t Monkey::next() {
    // SplitMix64, as Script::entropy.
    std::uint64_t z = (state_ += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

std::vector<std::string> Monkey::frame(int cols, int rows, const Offers &offered) {
    static const std::vector<std::string> kKeys = [] {
        std::vector<std::string> keys = {"up", "down", "left", "right", "enter", "escape", "space", "tab",
                                         "backspace", "pageup", "pagedown", "home", "end", ".", ",", "/",
                                         "shift+.", "shift+,", "shift+/", "f1"};
        for (char c = 'a'; c <= 'z'; c++) {
            keys.emplace_back(1, c);
            keys.push_back("shift+" + std::string(1, c));
        }
        for (char c = '0'; c <= '9'; c++) keys.emplace_back(1, c);
        for (char c = '1'; c <= '9'; c++) keys.push_back("keypad_" + std::string(1, c));
        return keys;
    }();
    std::vector<std::string> lines;
    // About one thing in four frames: as fast as a game is played, slow
    // enough for it to answer.
    if (below(4) != 0 || cols <= 0 || rows <= 0) return lines;
    if (offered) {
        // Nothing offered: the game is busy (walking on its own, say), and
        // a player mostly lets it be, but now and then breaks in.
        std::vector<std::vector<std::string>> offers = offered();
        if (offers.empty()) {
            if (below(4) != 0) return lines;
        } else if (below(2) == 0) {
            return offers[static_cast<std::size_t>(below(static_cast<int>(offers.size())))];
        }
    }
    int roll = below(100);
    int x = below(cols);
    int y = below(rows);
    if (roll < 70) {
        lines.push_back(tape::key(kKeys[static_cast<std::size_t>(below(static_cast<int>(kKeys.size())))]));
    } else if (roll < 85) {
        lines.push_back(tape::hover(x, y));
        lines.push_back(tape::click(x, y, below(4) == 0 ? "right" : "left"));
    } else if (roll < 93) {
        lines.push_back(tape::hover(x, y));
    } else if (roll < 96) {
        lines.push_back(tape::hold(x, y));
    } else if (roll == 96 && below(2) == 0) {
        // Put away, as a phone puts a program away for another (and may
        // never bring it back): the game keeps what it must, and goes on.
        lines.push_back(tape::away());
    } else if (roll < 97) {
        // Another window, a phone or a tablet: the game lays itself out
        // anew, and every screen of it is drawn on more sizes of grid.
        Display display;
        display.width = 320 + below(2241);
        display.height = 320 + below(1281);
        display.density = 1 + below(3) * 0.5;
        display.touch = below(2) == 0;
        display.platform = display.touch ? "android" : "linux";
        lines.push_back(tape::display(display));
    } else {
        // One roll after the other: the order in which a call's arguments
        // are worked out is the compiler's (gcc and clang differ).
        int toX = below(cols);
        int toY = below(rows);
        lines.push_back(tape::drag(x, y, toX, toY));
    }
    return lines;
}

}  // namespace lucerna
