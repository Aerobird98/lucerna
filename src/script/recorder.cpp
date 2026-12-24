#include "recorder.hpp"

#include <algorithm>
#include <csignal>
#include <cstring>
#include <system_error>
#include <utility>
#include <vector>

#ifdef _WIN32
    #include <io.h>
#else
    #include <unistd.h>
#endif

#include "nox.h"
#include "pack/pack.hpp"
#include "proof.hpp"
#include "tape.hpp"

namespace lucerna {

namespace {

// The box a crash ends, and the scripts it names (Recorder::catchCrashes).
Recorder *crashBox = nullptr;
NoxVM *crashVM = nullptr;

}  // namespace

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
    if (frames_ > 0) put(tape::times(frame_, static_cast<std::size_t>(frames_)));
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
        writeAll(file, text[i] == '\n' ? "\\n" : text[i] == '\\' ? "\\\\"
                                                                 : text + i,
                 text[i] == '\n' || text[i] == '\\' ? 2 : 1);
    }
}

const char *signalName(int signal) {
    switch (signal) {
        case SIGSEGV:
            return "SIGSEGV, a bad memory access";
        case SIGFPE:
            return "SIGFPE, an arithmetic fault";
        case SIGILL:
            return "SIGILL, an illegal instruction";
        case SIGABRT:
            return "SIGABRT, an abort";
#ifdef SIGBUS
        case SIGBUS:
            return "SIGBUS, a bad memory access";
#endif
        default:
            return "a signal";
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

}  // namespace lucerna
