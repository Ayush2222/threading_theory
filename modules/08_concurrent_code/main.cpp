#include <atomic>
#include <vector>
#include <list>
#include <future>
#include <algorithm>
#include <thread>
template<typename T>
class lock_free_stack{
    private:
        struct node;
        struct alignas(16) counted_node_ptr{
            int external_count;
            node* ptr;
        };
        struct node{
            std::shared_ptr<T> data;
            std::atomic<int> internal_count;
            counted_node_ptr next;
            node(T&& data_): data(std::make_shared<T>(std::move(data_))), internal_count(0) {}
        };
        std::atomic<counted_node_ptr> head{counted_node_ptr{0,nullptr}};
        void increase_head_count(counted_node_ptr& old_counter){
            counted_node_ptr new_counter;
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
        void push(T&& data){
            counted_node_ptr new_node;
            new_node.ptr=new node(std::move(data));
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
                    const int count_increase = old_head.external_count-2;
                    if(ptr->internal_count.fetch_add(count_increase, std::memory_order_release)==-count_increase){
                        ptr->internal_count.load(std::memory_order_acquire);
                        delete ptr;
                    }
                    return res;
                }else if(ptr->internal_count.fetch_add(-1, std::memory_order_release)==1){
                    ptr->internal_count.load(std::memory_order_acquire);
                    delete ptr;
                }
            }
        }
};

template<typename T>
struct sorter{
    struct chunk_to_sort{
        std::list<T> data;
        std::promise<std::list<T>> promise;
    };
    
    lock_free_stack<chunk_to_sort> chunks;
    std::mutex m;
    std::vector<std::thread> threads;
    unsigned const max_thread_count;
    std::atomic<bool> end_of_data;
    sorter(): max_thread_count(std::thread::hardware_concurrency()-1), end_of_data(false) {}
    ~sorter(){
        end_of_data = true;
        std::lock_guard<std::mutex> lk(m);
        for(unsigned i=0;i<threads.size();++i){
            threads[i].join();
        }
    }
    void try_sort_chunk(){
        std::shared_ptr<chunk_to_sort> chunk = chunks.pop();
        if(chunk)
            sort_chunk(chunk);
    } 
    std::list<T> do_sort(std::list<T>& chunk_data){
        if(chunk_data.empty()){
            return chunk_data;
        }
        std::list<T> result;
        result.splice(result.begin(), chunk_data, chunk_data.begin());
        const T& partition_val = *result.begin();
        typename std::list<T>::iterator divide_point = std::partition(chunk_data.begin(), chunk_data.end(), [&](const T& val){return val<partition_val;});
        chunk_to_sort new_lower_chunk;
        new_lower_chunk.data.splice(new_lower_chunk.data.end(), chunk_data, chunk_data.begin(), divide_point);
        std::future<std::list<T>> new_lower = new_lower_chunk.promise.get_future();      
        
        chunks.push(std::move(new_lower_chunk));
        {
            std::lock_guard<std::mutex> lk(m);
            if(threads.size()<max_thread_count){
                threads.push_back(std::thread(&sorter<T>::sort_thread, this)); 
            }
        }
        std::list<T> new_higher(do_sort(chunk_data));
        result.splice(result.end(), new_higher);
        while(new_lower.wait_for(std::chrono::seconds(0)) != std::future_status::ready){
            try_sort_chunk();
        }
        result.splice(result.begin(), new_lower.get());
        return result;
    }
    void sort_chunk(std::shared_ptr<chunk_to_sort> const& chunk){
       chunk->promise.set_value(do_sort(chunk->data));
    }
    void sort_thread(){
       while(!end_of_data){
           try_sort_chunk();
           std::this_thread::yield();
       }
    }
};
template<typename T>
std::list<T> parallel_quick_sort(std::list<T> input){
    if(input.empty())
        return input;
    sorter<T> s;
    return s.do_sort(input);
}
#include <random>
#include <iostream>
int main(){
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dist(1,1000000);
    for(int count = 1; count <= 1e9;count*=10){
        auto st = std::chrono::high_resolution_clock::now();
        std::list<int> v;
        for(int i=0;i<count;i++) v.push_back(dist(gen));
        parallel_quick_sort(v);
        auto en = std::chrono::high_resolution_clock::now();
        std::cout << std::chrono::duration_cast<std::chrono::microseconds>(en-st).count() << "us\n";
    }
    return 0;
}
