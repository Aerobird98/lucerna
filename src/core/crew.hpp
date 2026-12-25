// A crew that shares work among the cores of the processor: what falls into
// parts that do not touch one another is done sooner, and comes out the same.
#pragma once

#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace lucerna {

// Threads that are kept, asleep while there is nothing to do (the Thread
// Pool pattern).
class Crew {
   public:
    // At most so many work at once, whoever asks among them. (They are first
    // called for when there is work to share.)
    explicit Crew(int most = static_cast<int>(std::thread::hardware_concurrency())) : most_(most) {}
    ~Crew();
    Crew(const Crew &) = delete;
    Crew &operator=(const Crew &) = delete;

    // Does work(part) for every part from 0 on, so many of them, each done by
    // whoever is free; and is back when all are done.
    void share(int parts, const std::function<void(int)> &work);

   private:
    void toil(std::unique_lock<std::mutex> &lock);

    int most_;
    std::vector<std::thread> threads_;
    std::mutex mutex_;  // For all that follows.
    std::condition_variable begun_, done_;
    const std::function<void(int)> *work_ = nullptr;
    int parts_ = 0;
    int next_ = 0;  // The first part no one has taken yet,
    int left_ = 0;  // and how many are not done.
    bool over_ = false;
};

}  // namespace lucerna
