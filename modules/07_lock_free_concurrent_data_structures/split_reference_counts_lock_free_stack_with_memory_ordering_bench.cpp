#include <algorithm>
#include <array>
#include <atomic>
#include <barrier>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <string_view>
#include <thread>
#include <vector>

template<typename T>
class lock_free_stack{
    private:
        struct node;
        //struct counted_node_ptr{
          //  int external_count;
          // garbage in between for 4 byte int causes CAS loop to be unbounded  
          //node* ptr;
        //};
        struct alignas(16) counted_node_ptr {
            int64_t external_count;
            node* ptr;
        };
        struct node{
            std::shared_ptr<T> data;
            std::atomic<int64_t> internal_count;
            counted_node_ptr next;
            node(const T& data_): data(std::make_shared<T>(data_)), internal_count(0) {}
        };
        std::atomic<counted_node_ptr> head{counted_node_ptr{0, nullptr}};
        void increase_head_count(counted_node_ptr& old_counter){
            counted_node_ptr new_counter{};
            do{
                new_counter = old_counter;
                ++new_counter.external_count;
            }while(!head.compare_exchange_strong(old_counter, new_counter, std::memory_order_acquire, std::memory_order_relaxed));
            old_counter.external_count=new_counter.external_count;
        }
    public:
        ~lock_free_stack(){
            while(pop());
        }
        bool is_lock_free() const noexcept {
            return head.is_lock_free();
        }
        void push(const T& data){
            counted_node_ptr new_node{};
            new_node.ptr=new node(data);
            new_node.external_count = 1;
            new_node.ptr->next = head.load(std::memory_order_relaxed);
            while(!head.compare_exchange_weak(new_node.ptr->next, new_node, std::memory_order_release, std::memory_order_relaxed));
        }
        std::shared_ptr<T> pop(){
            counted_node_ptr old_head = head.load(std::memory_order_relaxed);
            for(;;){
                increase_head_count(old_head);
                node* const ptr = old_head.ptr;
                if(!ptr)
                    return std::shared_ptr<T>();
                if(head.compare_exchange_strong(old_head, ptr->next, std::memory_order_relaxed)){//implied relaxed semantics in case of failure
                    std::shared_ptr<T> res;
                    res.swap(ptr->data);
                    const int64_t count_increase = old_head.external_count-2;
                    if(ptr->internal_count.fetch_add(count_increase, std::memory_order_release)==-count_increase)
                        delete ptr;
                    return res;
                }else if(ptr->internal_count.fetch_add(-1, std::memory_order_relaxed)==1){
                    ptr->internal_count.load(std::memory_order_acquire);
                    delete ptr;
                }
            }
        }
};

// ============================================================================
// Benchmark Configuration (constexpr)
// ============================================================================
constexpr std::size_t kNumRuns        = 5;       // Repeated benchmark runs per thread count
constexpr std::size_t kOpsPerThread   = 50'00000;  // Push+Pop pairs measured per thread per run
constexpr std::size_t kWarmupOps      = 5'00000;   // Unmeasured warm-up pairs per thread
constexpr std::size_t kPrefillCount   = 1'024;   // Initial nodes so pop() rarely hits empty
constexpr std::array<std::size_t, 4> kThreadCounts = {1, 2, 4, 8};

using Clock = std::chrono::steady_clock;

// ============================================================================
// Latency Statistics
// ============================================================================
struct LatencyStats {
    std::size_t count = 0;
    double min_ns     = 0.0;
    double mean_ns    = 0.0;
    double stddev_ns  = 0.0;
    double p50_ns     = 0.0;  // Median
    double p90_ns     = 0.0;
    double p95_ns     = 0.0;
    double p99_ns     = 0.0;  // Tail latency
    double p999_ns    = 0.0;  // Deep tail
    double p9999_ns   = 0.0;  // Extreme tail
    double max_ns     = 0.0;
};

LatencyStats compute_stats(std::vector<int64_t>& samples_ns) {
    LatencyStats s{};
    if (samples_ns.empty()) return s;

    std::sort(samples_ns.begin(), samples_ns.end());
    s.count  = samples_ns.size();
    s.min_ns = static_cast<double>(samples_ns.front());
    s.max_ns = static_cast<double>(samples_ns.back());

    const double sum = std::accumulate(samples_ns.begin(), samples_ns.end(), 0.0);
    s.mean_ns = sum / static_cast<double>(s.count);

    double sq_diff_sum = 0.0;
    for (int64_t v : samples_ns) {
        const double diff = static_cast<double>(v) - s.mean_ns;
        sq_diff_sum += diff * diff;
    }
    s.stddev_ns = std::sqrt(sq_diff_sum / static_cast<double>(s.count));

    auto percentile = [&](double p) -> double {
        const double idx = (p / 100.0) * static_cast<double>(s.count - 1);
        const auto lo    = static_cast<std::size_t>(idx);
        const auto hi    = std::min(lo + 1, s.count - 1);
        const double frac = idx - static_cast<double>(lo);
        return static_cast<double>(samples_ns[lo]) * (1.0 - frac) +
               static_cast<double>(samples_ns[hi]) * frac;
    };

    s.p50_ns   = percentile(50.0);
    s.p90_ns   = percentile(90.0);
    s.p95_ns   = percentile(95.0);
    s.p99_ns   = percentile(99.0);
    s.p999_ns  = percentile(99.9);
    s.p9999_ns = percentile(99.99);
    return s;
}

void print_table_header() {
    std::cout << std::left  << std::setw(8)  << "Op"
              << std::right << std::setw(10) << "Min(ns)"
              << std::setw(10) << "Mean(ns)"
              << std::setw(10) << "Std(ns)"
              << std::setw(10) << "p50(ns)"
              << std::setw(10) << "p90(ns)"
              << std::setw(10) << "p95(ns)"
              << std::setw(10) << "p99(ns)"
              << std::setw(11) << "p99.9(ns)"
              << std::setw(12) << "p99.99(ns)"
              << std::setw(11) << "Max(ns)"
              << '\n'
              << std::string(110, '-') << '\n';
}

void print_stats_row(std::string_view label, const LatencyStats& s) {
    std::cout << std::left  << std::setw(8)  << label
              << std::right << std::fixed << std::setprecision(1)
              << std::setw(10) << s.min_ns
              << std::setw(10) << s.mean_ns
              << std::setw(10) << s.stddev_ns
              << std::setw(10) << s.p50_ns
              << std::setw(10) << s.p90_ns
              << std::setw(10) << s.p95_ns
              << std::setw(10) << s.p99_ns
              << std::setw(11) << s.p999_ns
              << std::setw(12) << s.p9999_ns
              << std::setw(11) << s.max_ns
              << '\n';
}

// ============================================================================
// Single Benchmark Run (Contended Push + Pop)
// ============================================================================
struct RunResult {
    std::vector<int64_t> push_ns;
    std::vector<int64_t> pop_ns;
    double elapsed_sec = 0.0;
    uint64_t sink      = 0;
};

RunResult execute_single_run(std::size_t num_threads) {
    lock_free_stack<int> stack;
    for (std::size_t i = 0; i < kPrefillCount; ++i) {
        stack.push(static_cast<int>(i));
    }

    // Separate per-thread storage to avoid false sharing or locking during timing
    std::vector<std::vector<int64_t>> thread_push(num_threads);
    std::vector<std::vector<int64_t>> thread_pop(num_threads);
    for (std::size_t t = 0; t < num_threads; ++t) {
        thread_push[t].resize(kOpsPerThread);
        thread_pop[t].resize(kOpsPerThread);
    }

    std::atomic<uint64_t> global_sink{0};
    Clock::time_point wall_start{};
    Clock::time_point wall_end{};

    auto on_start_complete = [&]() noexcept { wall_start = Clock::now(); };
    auto on_end_complete   = [&]() noexcept { wall_end = Clock::now(); };

    std::barrier start_barrier(static_cast<std::ptrdiff_t>(num_threads), on_start_complete);
    std::barrier end_barrier(static_cast<std::ptrdiff_t>(num_threads), on_end_complete);

    std::vector<std::thread> workers;
    workers.reserve(num_threads);

    for (std::size_t tid = 0; tid < num_threads; ++tid) {
        workers.emplace_back([&, tid]() {
            uint64_t local_sink = 0;

            // Warm-up phase (stabilizes allocator caches and CPU frequency)
            for (std::size_t i = 0; i < kWarmupOps; ++i) {
                stack.push(static_cast<int>(i));
                if (auto val = stack.pop()) local_sink += *val;
            }

            // Synchronized start for maximum contention
            start_barrier.arrive_and_wait();

            auto& push_buf = thread_push[tid];
            auto& pop_buf  = thread_pop[tid];

            for (std::size_t i = 0; i < kOpsPerThread; ++i) {
                const auto t0 = Clock::now();
                stack.push(static_cast<int>(i));
                const auto t1 = Clock::now();
                auto val = stack.pop();
                const auto t2 = Clock::now();

                if (val) local_sink += *val;

                push_buf[i] = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
                pop_buf[i]  = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();
            }

            end_barrier.arrive_and_wait();
            global_sink.fetch_add(local_sink, std::memory_order_relaxed);
        });
    }

    for (auto& th : workers) th.join();

    RunResult res;
    res.elapsed_sec = std::chrono::duration<double>(wall_end - wall_start).count();
    res.sink        = global_sink.load(std::memory_order_relaxed);

    const std::size_t total_samples = num_threads * kOpsPerThread;
    res.push_ns.reserve(total_samples);
    res.pop_ns.reserve(total_samples);

    for (std::size_t t = 0; t < num_threads; ++t) {
        res.push_ns.insert(res.push_ns.end(), thread_push[t].begin(), thread_push[t].end());
        res.pop_ns.insert(res.pop_ns.end(), thread_pop[t].begin(), thread_pop[t].end());
    }
    return res;
}

int main() {
    {
        lock_free_stack<int> probe;
        std::cout << "Hardware concurrency : " << std::thread::hardware_concurrency() << " threads\n"
                  << "head.is_lock_free()  : " << (probe.is_lock_free() ? "YES (16B CAS)" : "NO (libatomic lock!)") << '\n'
                  << "Configured runs      : " << kNumRuns << '\n'
                  << "Ops/thread/run       : " << kOpsPerThread << " pushes + " << kOpsPerThread << " pops\n\n";
    }

    uint64_t prevent_dce = 0;

    for (std::size_t num_threads : kThreadCounts) {
        std::vector<int64_t> all_push_ns;
        std::vector<int64_t> all_pop_ns;
        all_push_ns.reserve(kNumRuns * num_threads * kOpsPerThread);
        all_pop_ns.reserve(kNumRuns * num_threads * kOpsPerThread);

        double total_wall_sec = 0.0;

        std::cout << "==============================================================================================================\n"
                  << "Threads: " << num_threads
                  << " | Total measured ops across " << kNumRuns << " runs: "
                  << (kNumRuns * num_threads * kOpsPerThread * 2) << '\n'
                  << "==============================================================================================================\n";

        for (std::size_t run = 0; run < kNumRuns; ++run) {
            RunResult r = execute_single_run(num_threads);
            total_wall_sec += r.elapsed_sec;
            prevent_dce    += r.sink;

            const double ops_per_sec =
                static_cast<double>(num_threads * kOpsPerThread * 2) / r.elapsed_sec;

            // Compute per-run summary before moving into aggregate
            std::vector<int64_t> run_push = r.push_ns;
            std::vector<int64_t> run_pop  = r.pop_ns;
            const LatencyStats ps = compute_stats(run_push);
            const LatencyStats qs = compute_stats(run_pop);

            std::cout << "  Run " << (run + 1) << "/" << kNumRuns
                      << " | Wall: " << std::fixed << std::setprecision(3) << (r.elapsed_sec * 1e3) << " ms"
                      << " | Throughput: " << std::setprecision(2) << (ops_per_sec / 1e6) << " Mops/s"
                      << " | Push p50/p99: " << std::setprecision(0) << ps.p50_ns << "/" << ps.p99_ns << " ns"
                      << " | Pop p50/p99: "  << qs.p50_ns << "/" << qs.p99_ns << " ns\n";

            all_push_ns.insert(all_push_ns.end(), r.push_ns.begin(), r.push_ns.end());
            all_pop_ns.insert(all_pop_ns.end(), r.pop_ns.begin(), r.pop_ns.end());
        }

        const double avg_mops =
            static_cast<double>(kNumRuns * num_threads * kOpsPerThread * 2) / total_wall_sec / 1e6;

        std::vector<int64_t> combined_ns;
        combined_ns.reserve(all_push_ns.size() + all_pop_ns.size());
        combined_ns.insert(combined_ns.end(), all_push_ns.begin(), all_push_ns.end());
        combined_ns.insert(combined_ns.end(), all_pop_ns.begin(), all_pop_ns.end());

        std::cout << "\nAggregate across " << kNumRuns << " runs (Avg Throughput: "
                  << std::fixed << std::setprecision(2) << avg_mops << " Mops/s):\n";
        print_table_header();
        print_stats_row("Push", compute_stats(all_push_ns));
        print_stats_row("Pop",  compute_stats(all_pop_ns));
        print_stats_row("All",  compute_stats(combined_ns));
        std::cout << '\n';
    }

    // Prevent compiler from optimizing away popped values
    std::cout << "Checksum (ignore): " << prevent_dce << '\n';
    return 0;
}
