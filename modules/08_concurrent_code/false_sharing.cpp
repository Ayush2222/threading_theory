#include <atomic>
#include <iostream>
#include <new>
#include <thread>
#include <chrono>
#include <iostream>
#include <new>
/*
int main() {
#ifdef __cpp_lib_hardware_interference_size
    std::cout << "Constructive interference size: "
              << std::hardware_constructive_interference_size << " bytes\n";
    std::cout << "Destructive interference size:  "
              << std::hardware_destructive_interference_size << " bytes\n";
#else
    std::cout << "std::hardware_*_interference_size is not defined by this standard library.\n";
#endif
}
*/
#ifdef __cpp_lib_hardware_interference_size
    constexpr std::size_t cache_line_size = std::hardware_destructive_interference_size;
#else
    constexpr std::size_t cache_line_size = 64;
#endif

struct SharedCounters{
    alignas(cache_line_size) std::atomic<int> count_a{0};
    alignas(cache_line_size) std::atomic<int> count_b{0};
};
struct SharedCountersnaive{
    std::atomic<int> count_a{0};
    std::atomic<int> count_b{0};
};
 
int main(){
    SharedCounters counters;
    SharedCountersnaive counters2;
    std::cout << "Cache line size: " << cache_line_size << " bytes\n";
    std::cout << "Offset of count_a: " << offsetof(SharedCounters, count_a) << "\n";
    std::cout << "Offset of count_b: " << offsetof(SharedCounters, count_b) << "\n";

    constexpr long int iterations = 100'000'000;
    auto s = std::chrono::high_resolution_clock::now();
    std::thread t1([&]{
            for(int j=0;j<100;++j){
            for(int i = 0; i<iterations; ++i) {
                counters.count_a.fetch_add(1, std::memory_order_relaxed);
            }}
            });
    std::thread t2([&]{
            for(int j=0;j<100;++j){
            for(int i =0;i<iterations;++i){
                counters.count_b.fetch_add(1, std::memory_order_relaxed);
            }}
            });
    t1.join();
    t2.join();
    auto e = std::chrono::high_resolution_clock::now();
    auto s3 = std::chrono::high_resolution_clock::now();
    std::thread t3([&]{
            for(int j=0;j<100;++j){
            for(int i = 0; i<iterations; ++i) {
                counters2.count_a.fetch_add(1, std::memory_order_relaxed);
            }}
            });
    std::thread t4([&]{
            for(int j=0;j<100;++j){
            for(int i =0;i<iterations;++i){
                counters2.count_b.fetch_add(1, std::memory_order_relaxed);
            }}
            });
    t3.join();
    t4.join();
    auto e3 = std::chrono::high_resolution_clock::now();
    auto a = std::chrono::duration_cast<std::chrono::microseconds>(e-s).count();
    auto b = std::chrono::duration_cast<std::chrono::microseconds>(e3-s3).count();
    auto ops1 = ((long double)1e10)/a;
    auto ops2 = ((long double)1e10)/b;
    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(e-s).count() << "ms " << ops1 << "Mops\n";
    std::cout << std::chrono::duration_cast<std::chrono::milliseconds>(e3-s3).count() << "ms " << ops2 << "Mops\n";
    std::cout << "count_a: " << counters.count_a << ", count_b: " << counters.count_b << "\n";
    return 0;
}
