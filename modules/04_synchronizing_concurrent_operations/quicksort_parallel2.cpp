#include <algorithm>
#include <chrono>
#include <future>
#include <iostream>
#include <list>
#include <random>
#include <thread>
#include <utility>

std::list<int> make_random_list(std::mt19937& gen, std::size_t n, int lo = 0, int hi = 100000) {
    std::uniform_int_distribution<int> dist(lo, hi);
    std::list<int> out;
    for (std::size_t i = 0; i < n; ++i) out.push_back(dist(gen));
    return out;
}

template <typename T>
std::list<T> sequential_quick_sort(std::list<T> in) {
    if (in.empty()) return in;
    std::list<T> res;
    res.splice(res.begin(), in, in.begin());
    const T& piv = *res.begin();
    auto mid = std::partition(in.begin(), in.end(), [&](const T& x) { return x < piv; });
    std::list<T> lo;
    lo.splice(lo.end(), in, in.begin(), mid);
    auto s_lo = sequential_quick_sort(std::move(lo));
    auto s_hi = sequential_quick_sort(std::move(in));
    res.splice(res.end(), s_hi);
    res.splice(res.begin(), s_lo);
    return res;
}

template <typename T>
std::list<T> parallel_quick_sort(std::list<T> in, int depth) {
    if (in.empty()) return in;
    if (depth <= 0) return sequential_quick_sort(std::move(in));
    std::list<T> res;
    res.splice(res.begin(), in, in.begin());
    const T& piv = *res.begin();
    auto mid = std::partition(in.begin(), in.end(), [&](const T& x) { return x < piv; });
    std::list<T> lo;
    lo.splice(lo.end(), in, in.begin(), mid);
    auto fut = std::async(std::launch::async, &parallel_quick_sort<T>, std::move(lo), depth - 1);
    auto s_hi = parallel_quick_sort(std::move(in), depth - 1);
    res.splice(res.end(), s_hi);
    res.splice(res.begin(), fut.get());
    return res;
}

int main() {
    std::random_device rd;
    std::mt19937 gen(rd());
    unsigned hc = std::thread::hardware_concurrency();
    int max_depth = 0;
    for (unsigned t = 1; t < hc; t <<= 1) ++max_depth;

    for (int count = 1; count <= 100000000; count *= 10) {
        auto l1 = make_random_list(gen, static_cast<std::size_t>(count));
        auto l2 = l1;

        auto s1 = std::chrono::high_resolution_clock::now();
        l1 = sequential_quick_sort(std::move(l1));
        auto e1 = std::chrono::high_resolution_clock::now();
        std::cout << std::chrono::duration<double>(e1 - s1).count() << '\n';

        auto s2 = std::chrono::high_resolution_clock::now();
        l2 = parallel_quick_sort(std::move(l2), max_depth);
        auto e2 = std::chrono::high_resolution_clock::now();
        std::cout << std::chrono::duration<double>(e2 - s2).count() << "\n\n";
    }
    return 0;
}
