#include <exception>
#include <mutex>
#include <memory>
#include <stack>
struct empty_stack: std::exception{
        const char* what() const noexcept override{
            return "empty_stack";   
        }
};
template<typename T>
class threadsafe_stack{
    private:
        std::stack<T> data;
        mutable std::mutex m;
    public:
        threadsafe_stack(){}
        threadsafe_stack(const threadsafe_stack& other){
            std::lock_guard<std::mutex> lock(other.m);
            data = other.data;
        }
        threadsafe_stack& operator=(const threadsafe_stack&)=delete;
        void push(T new_value){
            std::lock_guard<std::mutex> lock(m);
            data.push(std::move(new_value));
        }
        std::shared_ptr<T> pop(){
            std::lock_guard<std::mutex> lock(m);
            if(data.empty()) throw empty_stack();
            const std::shared_ptr<T> res(std::make_shared<T>(std::move(data.top())));
            data.pop();
            return res;
        }
        void pop(T& value){
            std::lock_guard<std::mutex> lock(m);
            if(data.empty()) throw empty_stack();
            value = std::move(data.top());
            data.pop();
        }
        bool empty() const{
            std::lock_guard<std::mutex> lock(m);
            return data.empty();
        }
};
#include <iostream>
#include <thread>
#include <vector>
#include <random>

std::vector<int> generateRandomVector(std::size_t s, int min_val, int max_val) {
    // 1. Seed the engine once across all function calls
    thread_local static std::random_device rd;
    thread_local static std::mt19937 gen(rd());

    std::uniform_int_distribution<int> distrib(min_val, max_val);

    // 2. Pre-allocate a vector of size s
    std::vector<int> result(s);

    // 3. Fill the vector with random numbers
    for (std::size_t i = 0; i < s; ++i) {
        result[i] = distrib(gen);
    }

    return result;
}
threadsafe_stack<int> st;
void f(){
     std::size_t s = 10000;
     const int max = 10000;
     std::vector<int> random_nums = generateRandomVector(s, 1, max);
     for(int i =0;i<(int)s;i++){
         if(random_nums[i]<=max/2){
            try{st.pop();}catch(const empty_stack&){st.push(random_nums[i]);}
         }else{
            st.push(random_nums[i]);
         }
     }
}
int main(){
    std::thread t1(f);
    std::thread t2(f);
    std::thread t3(f);
    std::thread t4(f);
    t1.join();
    t2.join();
    t3.join();
    t4.join();
    return 0;
}
