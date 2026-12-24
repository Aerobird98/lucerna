#include "proof.hpp"

#include <charconv>
#include <system_error>

#include "tape.hpp"

namespace lucerna {

namespace {

constexpr std::string_view kHeader = "lucerna proof 1";
constexpr char kAlphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

// The most lines a tape is read into, about 10 hours of frames at 60 a
// second: a proof that says it holds more (a run of frames a billion long)
// is broken, and the memory it would take is not asked for.
constexpr std::size_t kMostLines = std::size_t{1} << 21;
// And the most bytes a run of frames is read into: that many lines as
// frames are written, and no more for a run of a frame written long.
constexpr std::size_t kMostRun = kMostLines * 16;

std::string unescaped(std::string_view text) {
    std::string out;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '\\' && i + 1 < text.size()) {
            char next = text[++i];
            out += next == 'n' ? '\n' : next == 'r' ? '\r'
                                                    : next;
        } else {
            out += text[i];
        }
    }
    return out;
}

// A line of what a run began from, read into the proof; what is wrong with
// it, or nothing.
std::string readHead(std::string_view word, std::string_view rest, Proof &proof) {
    if (word == "version") {
        proof.version = rest;
    } else if (word == "game") {
        proof.game = rest;
    } else if (word == "entropy") {
        auto [at, failure] = std::from_chars(rest.data(), rest.data() + rest.size(), proof.entropy);
        if (failure != std::errc{}) return "the entropy is no number";
    } else if (word == "file") {
        size_t gap = rest.find(' ');
        std::optional<std::string> bytes =
            gap == std::string_view::npos ? std::optional<std::string>("") : fromBase64(rest.substr(gap + 1));
        if (!bytes) return "the file is not base64";
        proof.files.emplace_back(std::string(rest.substr(0, gap)), std::move(*bytes));
    } else {
        return "\"" + std::string(word) + "\" is not part of a proof";
    }
    return {};
}

// A line of the tape, as often as it was given; what is wrong with it, or
// nothing.
std::string readTaped(std::string_view line, std::vector<std::string> &tape) {
    tape::Run run = tape::run(line);
    if (run.count > 1 && (tape.size() + run.count > kMostLines || run.count > kMostRun / (run.line.size() + 1))) {
        return "the tape is longer than a proof can be";
    }
    tape.insert(tape.end(), run.count, std::string(run.line));
    return {};
}

}  // namespace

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
        if (tape::isFrame(tape[i])) {
            while (same < tape.size() && tape[same] == tape[i]) same++;
        }
        out += tape::times(tape[i], same - i) + "\n";
        i = same;
    }
    return out;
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
        size_t space = line.find(' ');
        std::string_view word = line.substr(0, space);
        std::string_view rest = space == std::string_view::npos ? std::string_view{} : line.substr(space + 1);
        std::string problem;
        // A box ends with its error, after the tape (Recorder::proof).
        if (word == "error") {
            proof.error = unescaped(rest);
        } else if (word == "report") {
            proof.report = unescaped(rest);
        } else if (taped) {
            problem = readTaped(line, proof.tape);
        } else if (word == "tape") {
            taped = true;
        } else {
            problem = readHead(word, rest, proof);
        }
        if (!problem.empty()) {
            why = "line " + std::to_string(number) + ": " + problem;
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

}  // namespace lucerna
