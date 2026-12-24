// The recorder: a proof (proof.hpp) written while the run it is of goes on.
#pragma once

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>

struct NoxVM;

namespace lucerna {

// The black box: a proof written as a run goes, to the file `path`, so
// that what led to an error, or to a crash of the program, is there when
// it is wanted. begin() writes the header and the store as it is; give()
// adds a line. The file is made whole (flushed) at most every second and
// when asked (see flush), and removed by end() when the run ends well.
class Recorder {
   public:
    // Begins the box: the store's files as they are now (not those whose
    // names begin with '.', which a game cannot write).
    bool begin(const std::filesystem::path &path, const std::string &version, const std::string &game,
               std::uint64_t entropy, const std::filesystem::path &store);
    void give(const std::string &line);
    void flush();
    // The box with the error and Nox's report of it, as a proof, written
    // to `to`.
    bool proof(const std::string &error, const std::string &report, const std::filesystem::path &to);
    // A crash of the program (a signal: a bug in C++ or in C) ends this
    // box with an error that names it and the lines the scripts of `vm`
    // were at (see scripts), as a run that failed does, and the program
    // then ends as the crash would have. Until end() or another box.
    void catchCrashes();
    // The scripts whose lines a crash names: the VM that runs, or nullptr.
    static void scripts(NoxVM *vm);
    // The run ended well: no box is left.
    void end();
    bool recording() const { return file_ != nullptr; }
    ~Recorder();

   private:
    static void crashed(int signal);
    void put(const std::string &line);
    void flushFrames();
    std::filesystem::path path_;
    std::FILE *file_ = nullptr;
    std::string frame_;  // The frame line held back, and how many in a row.
    long frames_ = 0;
    long since_ = 0;  // Frames since the last flush.
};

}  // namespace lucerna
