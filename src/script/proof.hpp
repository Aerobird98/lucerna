// A proof: a tape (tape.hpp) with what the run began from and how it
// failed, as one text file.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lucerna {

// A proof is a text file of lines, as a tape is: a header (`lucerna proof 1`), then
// `version`, `game`, `entropy` (Script::entropySeed), `file NAME BASE64`
// for each file the game's store held when the run began, `error TEXT`
// (what the script failed with, if it did: \n for a new line, \\ for \),
// `report JSON` (Nox's report of that error: the variables of every
// function running when it was raised, see nox_set_report), and `tape`
// followed by the lines of the tape. A box ends with its `error` and
// `report` after the tape, as does one of a program that crashed. Kept text, so that a proof
// can be read and diffed. Frames in a row of the same length are one line
// there, `frame SECONDS xCOUNT`.
struct Proof {
    std::string version;  // Of the engine that recorded it.
    std::string game;     // Its name, as the store is named.
    std::uint64_t entropy = 0;
    std::vector<std::pair<std::string, std::string>> files;  // The store as the run began: name, bytes.
    std::string error;                                       // What the script failed with; empty if it did not.
    std::string report;                                      // Nox's report of the error (JSON); empty without one.
    std::vector<std::string> tape;

    std::string write() const;
    // The proof in a text; nullopt and why if it is not one.
    static std::optional<Proof> read(std::string_view text, std::string &why);
    // How many frames the tape holds.
    long frames() const;
};

// A text on one line of a proof: \n for a new line, \\ for \.
std::string escaped(std::string_view text);

// Base64, for the bytes of a file on one line.
std::string toBase64(std::string_view bytes);
std::optional<std::string> fromBase64(std::string_view text);

}  // namespace lucerna
