#pragma once
#include <atomic>
#include <condition_variable>
#include <thread>
#include <mutex>
#include <vector>
namespace gpu {
// One writer per horizontal band. Commands within a band retain submission
// order, including coplanar decals, and no worker outlives the pass.
class Jobs {
  std::vector<std::thread> workers;
  std::mutex mutex;
  std::condition_variable start, finished;
  std::atomic<unsigned> next{0};
  unsigned epoch = 0, waiting = 0, end = 0;
  bool stop = false;
  void (*work)(unsigned) = nullptr;
  void consume() {
    for (;;) {
      auto i = next.fetch_add(1, std::memory_order_relaxed);
      if (i >= end)
        return;
      work(i);
    }
  }
  void loop() {
    std::unique_lock lock(mutex);
    unsigned last = 0;
    for (;;) {
      start.wait(lock, [&] { return epoch != last || stop; });
      if (stop)
        return;
      last = epoch;
      lock.unlock();
      consume();
      lock.lock();
      if (--waiting == 0)
        finished.notify_one();
    }
  }

public:
  Jobs() {
    unsigned count = std::min(8u, std::thread::hardware_concurrency());
    workers.reserve(count);
    for (unsigned i = 1; i < count; i++) {
      try {
        workers.emplace_back([this] { loop(); });
      } catch (const std::system_error &) {
        break;
      }
    }
  }
  ~Jobs() {
    {
      std::lock_guard lock(mutex);
      stop = true;
    }
    start.notify_all();
    for (auto &w : workers)
      w.join();
  }
  void run(unsigned n, void (*fn)(unsigned)) {
    std::unique_lock lock(mutex);
    work = fn;
    end = n;
    next = 0;
    ++epoch;
    waiting = unsigned(workers.size());
    lock.unlock();
    start.notify_all();
    consume();
    lock.lock();
    finished.wait(lock, [&] { return !waiting; });
  }
};
inline Jobs &jobs() {
  static Jobs queue;
  return queue;
}
} // namespace gpu
