#include <thread>
#include <future>
#include <list>
#include <iostream>
#include <chrono>
#include <algorithm>
#include <random>

std::list<int> make_random_list(std::size_t count, int min_val = 0, int max_val = 100000) {
    std::random_device rd;                                      // Non-deterministic seed
    std::mt19937 gen(rd());                                     // Mersenne Twister engine
    std::uniform_int_distribution<int> dist(min_val, max_val);  // Inclusive range [min_val, max_val]

    std::list<int> result;
    for (std::size_t i = 0; i < count; ++i) {
        result.push_back(dist(gen));
    }
    return result;
}

template<typename T>
std::list<T> sequential_quick_sort(std::list<T> input){
	if(input.empty()) return input;
	std::list<T> result;
	result.splice(result.begin(), input, input.begin());
	const T& pivot = *(result.begin());
	auto divide_point=std::partition(input.begin(), input.end(), [&](const T& t){return t<pivot;});
	std::list<T> lower_part;
	lower_part.splice(lower_part.end(), input, input.begin(), divide_point);
	auto new_lower(sequential_quick_sort(std::move(lower_part)));
	auto new_higher(sequential_quick_sort(std::move(input)));
	result.splice(result.end(), new_higher);
	result.splice(result.begin(), new_lower);
	return result;
}

template<typename T>
std::list<T> parallel_quick_sort(std::list<T> input){
	if(input.empty()) return input;
	std::list<T> result;
	result.splice(result.begin(), input, input.begin());
	const T& pivot = *(result.begin());
	auto divide_point = std::partition(input.begin(), input.end(), [&](const T& t){return t<pivot;});
	std::list<T> lower_part;
	lower_part.splice(lower_part.end(), input, input.begin(), divide_point);
	std::future<std::list<T>> new_lower(std::async(&parallel_quick_sort<T>, std::move(lower_part)));
	auto new_higher(parallel_quick_sort(std::move(input)));
	result.splice(result.end(), new_higher);
	result.splice(result.begin(), new_lower.get());
	return result;
}

int main(){
	int count = 1;
	while(count<=100000){
	std::list<int> l(make_random_list(count));
	std::list<int> l2(l);
	auto s = std::chrono::high_resolution_clock::now();
	l=sequential_quick_sort(std::move(l));
	auto e = std::chrono::high_resolution_clock::now();
	std::cout << std::chrono::duration<double, std::chrono::seconds::period>(e-s).count() << "\n";
        auto s2 = std::chrono::high_resolution_clock::now();
        l2=parallel_quick_sort(std::move(l2));
        auto e2 = std::chrono::high_resolution_clock::now();
	std::cout << std::chrono::duration<double, std::chrono::seconds::period>(e2-s2).count() << "\n";
	std::cout << std::endl;
	count*=10;
	}
	return 0;
}
