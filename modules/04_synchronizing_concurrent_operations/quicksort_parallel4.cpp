#include <algorithm>
#include <chrono>
#include <future>
#include <iostream>
#include <iterator>
#include <random>
#include <thread>
#include <vector>

std::vector<int> make_random_vec(std::mt19937& gen, std::size_t count, int min_val = 0, int max_val = 100000) {
    std::uniform_int_distribution<int> dist(min_val, max_val);
    std::vector<int> result;
    result.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        result.push_back(dist(gen));
    }
    return result;
}

template <typename T>
void sequential_quick_sort(std::vector<T>& v, std::size_t l, std::size_t r) {
    while (l < r) {
        if (r - l <= 32) {
            for (std::size_t i = l + 1; i < r; ++i) {
                T key = std::move(v[i]);
                std::size_t j = i;
                while (j > l && key < v[j - 1]) {
                    v[j] = std::move(v[j - 1]);
                    --j;
                }
                v[j] = std::move(key);
            }
            return;
        }
        std::size_t m = l + ((r - l) >> 1);
        if (v[m] < v[l]) std::iter_swap(v.begin() + m, v.begin() + l);
        if (v[r - 1] < v[l]) std::iter_swap(v.begin() + (r - 1), v.begin() + l);
        if (v[r - 1] < v[m]) std::iter_swap(v.begin() + (r - 1), v.begin() + m);
        T pivot = v[m];

        auto mid1 = std::partition(v.begin() + l, v.begin() + r, [&](const T& t) { return t < pivot; });
        auto mid2 = std::partition(mid1, v.begin() + r, [&](const T& t) { return !(pivot < t); });
        std::size_t p1 = static_cast<std::size_t>(std::distance(v.begin(), mid1));
        std::size_t p2 = static_cast<std::size_t>(std::distance(v.begin(), mid2));

        if (p1 - l < r - p2) {
            sequential_quick_sort(v, l, p1);
            l = p2;
        } else {
            sequential_quick_sort(v, p2, r);
            r = p1;
        }
    }
}

template <typename T>
void parallel_quick_sort(std::vector<T>& v, std::size_t l, std::size_t r, int depth) {
    if (l >= r) return;
    if (depth <= 0 || r - l < 4096) {
        sequential_quick_sort(v, l, r);
        return;
    }
    std::size_t m = l + ((r - l) >> 1);
    if (v[m] < v[l]) std::iter_swap(v.begin() + m, v.begin() + l);
    if (v[r - 1] < v[l]) std::iter_swap(v.begin() + (r - 1), v.begin() + l);
    if (v[r - 1] < v[m]) std::iter_swap(v.begin() + (r - 1), v.begin() + m);
    T pivot = v[m];

    auto mid1 = std::partition(v.begin() + l, v.begin() + r, [&](const T& t) { return t < pivot; });
    auto mid2 = std::partition(mid1, v.begin() + r, [&](const T& t) { return !(pivot < t); });
    std::size_t p1 = static_cast<std::size_t>(std::distance(v.begin(), mid1));
    std::size_t p2 = static_cast<std::size_t>(std::distance(v.begin(), mid2));

    auto new_lower = std::async(std::launch::async, [&v, l, p1, depth]() {
        parallel_quick_sort(v, l, p1, depth - 1);
    });
    parallel_quick_sort(v, p2, r, depth - 1);
    new_lower.get();
}

int main() {
    std::random_device rd;
    std::mt19937 gen(rd());
    unsigned hc = std::thread::hardware_concurrency();
    int max_depth = 0;
    for (unsigned t = 1; t < hc; t <<= 1) ++max_depth;

    int count = 1;
    while (count <= 1000000000) {
        std::vector<int> l = make_random_vec(gen, static_cast<std::size_t>(count));
        std::vector<int> l2(l);

        auto s = std::chrono::high_resolution_clock::now();
        sequential_quick_sort(l, 0, l.size());
        auto e = std::chrono::high_resolution_clock::now();
        std::cout << std::chrono::duration<double, std::chrono::seconds::period>(e - s).count() << "\n";

        auto s2 = std::chrono::high_resolution_clock::now();
        parallel_quick_sort(l2, 0, l2.size(), max_depth);
        auto e2 = std::chrono::high_resolution_clock::now();
        std::cout << std::chrono::duration<double, std::chrono::seconds::period>(e2 - s2).count() << "\n";
        std::cout << std::endl;

        count *= 10;
    }
    return 0;
}
