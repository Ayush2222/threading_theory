#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <memory>
#include <mutex>
#include <numeric>
#include <queue>
#include <random>
#include <thread>
#include <type_traits>
#include <vector>

template <typename T>
std::vector<T> random_vector(std::size_t size, T min_val, T max_val) {
  static_assert(std::is_arithmetic_v<T>);
  thread_local std::mt19937 gen(std::random_device{}());

  using Dist = std::conditional_t<std::is_integral_v<T>,
                              std::uniform_int_distribution<T>,
                              std::uniform_real_distribution<T>>;

  Dist dist(min_val, max_val);

  std::vector<T> vec;
  vec.reserve(size);
  std::generate_n(std::back_inserter(vec), size, [&] { return dist(gen); });
  return vec;
}

template <typename T>
class threadsafe_queue {
 private:
  mutable std::mutex mut;
  std::queue<std::shared_ptr<T>> data_queue;
  std::condition_variable data_cond;

 public:
  threadsafe_queue() = default;

  void wait_and_pop(T& value) {
    std::unique_lock<std::mutex> lk(mut);
    data_cond.wait(lk, [this] { return !data_queue.empty(); });
    value = std::move(*data_queue.front());
    data_queue.pop();
  }

  bool try_pop(T& value) {
    std::lock_guard<std::mutex> lk(mut);
    if (data_queue.empty()) {
      return false;
    }
    value = std::move(*data_queue.front());
    data_queue.pop();
    return true;
  }

  std::shared_ptr<T> wait_and_pop() {
    std::unique_lock<std::mutex> lk(mut);
    data_cond.wait(lk, [this] { return !data_queue.empty(); });
    std::shared_ptr<T> res = data_queue.front();
    data_queue.pop();
    return res;
  }

  std::shared_ptr<T> try_pop() {
    std::lock_guard<std::mutex> lk(mut);
    if (data_queue.empty()) {
      return std::shared_ptr<T>();
    }
    std::shared_ptr<T> res = data_queue.front();
    data_queue.pop();
    return res;
  }

  void push(T new_value) {
    std::shared_ptr<T> data(std::make_shared<T>(std::move(new_value)));
    std::lock_guard<std::mutex> lk(mut);
    data_queue.push(data);
    data_cond.notify_one();
  }

  bool empty() const {
    std::lock_guard<std::mutex> lk(mut);
    return data_queue.empty();
  }
};

struct TrialResult {
  double elapsed_ms;
  double ops_per_sec;
};

struct BenchmarkStats {
  int threads;
  int total_ops;
  int trials;
  double mean_ms;
  double median_ms;
  double variance_ms2;  // Sample variance (N - 1) in ms^2
  double mean_ops_per_sec;
};

TrialResult run_single_trial(int num_threads, int total_ops) {
  threadsafe_queue<int> q;
  std::atomic<int> waiting_threads{0};
  std::atomic<int> active_threads{num_threads};
  std::atomic<int> ready_threads{0};
  std::atomic<bool> go{false};

  auto worker = [&](int ops_for_thread) {
    constexpr int t = 1000;
    auto ints = random_vector<int>(ops_for_thread, 1, 6 * t);

    // Signal ready and wait so RNG/allocation isn't included in timing
    ready_threads.fetch_add(1, std::memory_order_release);
    while (!go.load(std::memory_order_acquire)) {
      std::this_thread::yield();
    }

    for (int i : ints) {
      if (i <= t) {
        int prev_waiting = waiting_threads.fetch_add(1, std::memory_order_acq_rel);
        int curr_active = active_threads.load(std::memory_order_acquire);
        if (prev_waiting >= curr_active - 1) {
          q.push(i);
        } else {
          int val;
          q.wait_and_pop(val);
        }
        waiting_threads.fetch_sub(1, std::memory_order_acq_rel);
      } else if (i <= 2 * t) {
        int val;
        q.try_pop(val);
      } else if (i <= 3 * t) {
        int prev_waiting = waiting_threads.fetch_add(1, std::memory_order_acq_rel);
        int curr_active = active_threads.load(std::memory_order_acquire);
        if (prev_waiting >= curr_active - 1) {
          q.push(i);
        } else {
          q.wait_and_pop();
        }
        waiting_threads.fetch_sub(1, std::memory_order_acq_rel);
      } else if (i <= 4 * t) {
        q.try_pop();
      } else if (i <= 5 * t) {
        q.push(i);
      } else {
        (void)q.empty();
      }
    }

    active_threads.fetch_sub(1, std::memory_order_acq_rel);
    q.push(1);
  };

  std::vector<std::thread> workers;
  workers.reserve(num_threads);

  int base_ops = total_ops / num_threads;
  int remainder = total_ops % num_threads;
  for (int tid = 0; tid < num_threads; ++tid) {
    int ops = base_ops + (tid < remainder ? 1 : 0);
    workers.emplace_back(worker, ops);
  }

  // Wait until all threads have generated their inputs
  while (ready_threads.load(std::memory_order_acquire) < num_threads) {
    std::this_thread::yield();
  }

  auto start = std::chrono::steady_clock::now();
  go.store(true, std::memory_order_release);

  for (auto& th : workers) {
    th.join();
  }
  auto end = std::chrono::steady_clock::now();

  double elapsed_ms = std::chrono::duration<double, std::milli>(end - start).count();
  double ops_per_sec = (elapsed_ms > 0.0) ? (total_ops / (elapsed_ms / 1000.0)) : 0.0;

  return {elapsed_ms, ops_per_sec};
}

BenchmarkStats run_benchmark(int num_threads, int total_ops, int num_trials = 10) {
  std::vector<double> times_ms;
  times_ms.reserve(num_trials);

  double sum_ops_per_sec = 0.0;

  for (int k = 0; k < num_trials; ++k) {
    TrialResult r = run_single_trial(num_threads, total_ops);
    times_ms.push_back(r.elapsed_ms);
    sum_ops_per_sec += r.ops_per_sec;
  }

  double sum_ms = std::accumulate(times_ms.begin(), times_ms.end(), 0.0);
  double mean_ms = sum_ms / num_trials;

  double sq_diff_sum = 0.0;
  for (double t : times_ms) {
    double diff = t - mean_ms;
    sq_diff_sum += diff * diff;
  }
  double variance_ms2 = (num_trials > 1) ? (sq_diff_sum / (num_trials - 1)) : 0.0;

  std::sort(times_ms.begin(), times_ms.end());
  double median_ms = 0.0;
  if (num_trials % 2 == 0) {
    median_ms = 0.5 * (times_ms[num_trials / 2 - 1] + times_ms[num_trials / 2]);
  } else {
    median_ms = times_ms[num_trials / 2];
  }

  return {
      num_threads,
      total_ops,
      num_trials,
      mean_ms,
      median_ms,
      variance_ms2,
      sum_ops_per_sec / num_trials,
  };
}

int main() {
  constexpr int total_ops = 100'000;
  constexpr int max_threads = 64;
  constexpr int num_trials = 10;

  std::cout << std::left
            << std::setw(10) << "Threads"
            << std::setw(13) << "Total Ops"
            << std::setw(13) << "Mean (ms)"
            << std::setw(13) << "Median (ms)"
            << std::setw(15) << "Var (ms^2)"
            << "Throughput (M ops/s)\n"
            << std::string(82, '-') << "\n";

  // Sweep powers of 2: 1, 2, 4, 8, 16, 32, 64
  for (int threads = 1; threads <= max_threads; threads *= 2) {
    auto stats = run_benchmark(threads, total_ops, num_trials);
    std::cout << std::left
              << std::setw(10) << stats.threads
              << std::setw(13) << stats.total_ops
              << std::fixed << std::setprecision(3)
              << std::setw(13) << stats.mean_ms
              << std::setw(13) << stats.median_ms
              << std::setprecision(4)
              << std::setw(15) << stats.variance_ms2
              << std::setprecision(3) << (stats.mean_ops_per_sec / 1e6) << "\n";
  }

  return 0;
}
