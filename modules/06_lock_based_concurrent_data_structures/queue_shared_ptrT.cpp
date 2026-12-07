#include <algorithm>
#include <iterator>
#include <random>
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
#include <thread>
#include <queue>
#include <mutex>
#include <future>
template<typename T>
class threadsafe_queue{
        private:
            mutable std::mutex mut;
            std::queue<std::shared_ptr<T>> data_queue;
            std::condition_variable data_cond;
        public:
            threadsafe_queue(){}
            void wait_and_pop(T& value){
                std::unique_lock<std::mutex> lk(mut);
                data_cond.wait(lk, [this]{return !data_queue.empty();});
                value=std::move(*data_queue.front());
                data_queue.pop();
            }
            bool try_pop(T& value){
                std::lock_guard<std::mutex> lk(mut);
                if(data_queue.empty())
                    return false;
                value = std::move(*data_queue.front());
                data_queue.pop();
                return true;
            }
            std::shared_ptr<T> wait_and_pop(){
                std::unique_lock<std::mutex> lk(mut);
                data_cond.wait(lk,[this]{return !data_queue.empty();});
                std::shared_ptr<T> res = data_queue.front();
                data_queue.pop();
                return res;
            }
            std::shared_ptr<T> try_pop(){
                std::lock_guard<std::mutex> lk(mut);
                if(data_queue.empty())
                    return std::shared_ptr<T>();
                std::shared_ptr<T> res=data_queue.front();
                data_queue.pop();
                return res;
            }
            void push(T new_value){
                std::shared_ptr<T> data(std::make_shared<T>(std::move(new_value)));
                std::lock_guard<std::mutex> lk(mut);
                data_queue.push(data);
                data_cond.notify_one();
            }
            bool empty() const{
                std::lock_guard<std::mutex> lk(mut);
                return data_queue.empty();
            }
};
threadsafe_queue<int> q;
std::atomic<int> waiting_threads = 0;
int threads = 6;
int total = 10;
std::atomic<bool> go{false};
std::atomic<int> active_threads{threads};
void f(){
    while(!go);
    int nums = total/threads;
    int t = 1000;
    auto ints = random_vector<int>(nums, 1, 6*t);   
    for(int j =0;j<(int)(ints.size());j++){
        int i = ints[j];
        if(i<=t){
            int prev_waiting = waiting_threads.fetch_add(1, std::memory_order_acq_rel);
            int curr_active = active_threads.load(std::memory_order_acquire);
            if(prev_waiting>=curr_active-1){
                q.push(i);
            }else{
                int val;
                q.wait_and_pop(val);
            }
            waiting_threads.fetch_sub(1,std::memory_order_acq_rel);
        }else if(i<=2*t){
            int val;
            q.try_pop(val);
        }else if(i<=3*t){
            int prev_waiting = waiting_threads.fetch_add(1, std::memory_order_acq_rel);
            int curr_active = active_threads.load(std::memory_order_acquire);
            if(prev_waiting>=curr_active-1){
                q.push(i);
            }else{
                q.wait_and_pop();
            }  
            waiting_threads.fetch_sub(1,std::memory_order_acq_rel);
           
        }else if(i<=4*t){
            q.try_pop();
        }else if(i<=5*t){
            q.push(i);
        }else if(i<=6*t){
            if(q.empty()){}
        }
    }
    active_threads.fetch_sub(1, std::memory_order_acq_rel);
    q.push(1);
}
int main(){
    std::vector<std::thread> v(threads);
    for(auto& i : v){
        i = std::thread(f);
    } 
    go = true;
    for(auto& i : v){
        i.join();
    }
    return 0;
}
