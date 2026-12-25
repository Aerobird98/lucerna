#include "crew.hpp"

#include <algorithm>

namespace lucerna {

Crew::~Crew() {
    {
        std::lock_guard lock(mutex_);
        over_ = true;
    }
    begun_.notify_all();
    for (std::thread &thread : threads_) thread.join();
}

void Crew::share(int parts, const std::function<void(int)> &work) {
    for (int others = std::min(most_, parts) - 1 - static_cast<int>(threads_.size()); others > 0; others--) {
        threads_.emplace_back([this] {
            std::unique_lock lock(mutex_);
            while (!over_) {
                toil(lock);
                begun_.wait(lock, [&] { return over_ || next_ < parts_; });
            }
        });
    }
    std::unique_lock lock(mutex_);
    work_ = &work;
    parts_ = parts;
    next_ = 0;
    left_ = parts;
    if (parts > 1) begun_.notify_all();
    toil(lock);
    done_.wait(lock, [&] { return left_ == 0; });
}

// Takes one part after another until none is left to take.
void Crew::toil(std::unique_lock<std::mutex> &lock) {
    while (next_ < parts_) {
        int part = next_++;
        lock.unlock();
        (*work_)(part);
        lock.lock();
        if (--left_ == 0) done_.notify_one();
    }
}

}  // namespace lucerna
