#include <algorithm>
#include <chrono>
#include <future>
#include <iostream>
#include <iterator>
#include <random>
#include <thread>
#include <vector>

std::vector<int> make_random_vec(std::size_t count, int min_val = 0, int max_val = 100000) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(min_val, max_val);
    std::vector<int> result;
    result.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        result.push_back(dist(gen));
    }
    return result;
}

template <typename T>
std::vector<T> sequential_quick_sort(std::vector<T> input) {
    if (input.empty()) return input;
    std::vector<T> result;
    result.reserve(input.size());
    result.push_back(input.front());
    const T& pivot = result.front();
    auto divide_point = std::partition(input.begin() + 1, input.end(), [&](const T& t) { return t < pivot; });
    std::vector<T> lower_part(std::make_move_iterator(input.begin() + 1), std::make_move_iterator(divide_point));
    std::vector<T> upper_part(std::make_move_iterator(divide_point), std::make_move_iterator(input.end()));
    auto new_lower(sequential_quick_sort(std::move(lower_part)));
    auto new_higher(sequential_quick_sort(std::move(upper_part)));
    result.insert(result.end(), std::make_move_iterator(new_higher.begin()), std::make_move_iterator(new_higher.end()));
    result.insert(result.begin(), std::make_move_iterator(new_lower.begin()), std::make_move_iterator(new_lower.end()));
    return result;
}

template <typename T>
std::vector<T> parallel_quick_sort(std::vector<T> input, int depth) {
    if (input.empty()) return input;
    if (depth <= 0) return sequential_quick_sort(std::move(input));
    std::vector<T> result;
    result.reserve(input.size());
    result.push_back(input.front());
    const T& pivot = result.front();
    auto divide_point = std::partition(input.begin() + 1, input.end(), [&](const T& t) { return t < pivot; });
    std::vector<T> lower_part(std::make_move_iterator(input.begin() + 1), std::make_move_iterator(divide_point));
    std::vector<T> upper_part(std::make_move_iterator(divide_point), std::make_move_iterator(input.end()));
    std::future<std::vector<T>> new_lower(std::async(std::launch::async, &parallel_quick_sort<T>, std::move(lower_part), depth - 1));
    auto new_higher(parallel_quick_sort(std::move(upper_part), depth - 1));
    auto lower_sorted(new_lower.get());
    result.insert(result.end(), std::make_move_iterator(new_higher.begin()), std::make_move_iterator(new_higher.end()));
    result.insert(result.begin(), std::make_move_iterator(lower_sorted.begin()), std::make_move_iterator(lower_sorted.end()));
    return result;
}

int main() {
    unsigned hc = std::thread::hardware_concurrency();
    int max_depth = 0;
    for (unsigned t = 1; t < hc; t <<= 1) ++max_depth;

    int count = 1;
    while (count <= 100000000) {
        std::vector<int> l = make_random_vec(static_cast<std::size_t>(count));
        std::vector<int> l2(l);
        auto s = std::chrono::high_resolution_clock::now();
        l = sequential_quick_sort(std::move(l));
        auto e = std::chrono::high_resolution_clock::now();
        std::cout << std::chrono::duration<double, std::chrono::seconds::period>(e - s).count() << "\n";
        auto s2 = std::chrono::high_resolution_clock::now();
        l2 = parallel_quick_sort(std::move(l2), max_depth);
        auto e2 = std::chrono::high_resolution_clock::now();
        std::cout << std::chrono::duration<double, std::chrono::seconds::period>(e2 - s2).count() << "\n";
        std::cout << std::endl;
        count *= 10;
    }
    return 0;
}
