#include <mutex>
#include <memory>
#include <utility>
#include <condition_variable>
#include <type_traits>
template<typename T>
class threadsafe_queue{
    private:
        struct node{
            std::shared_ptr<T> data;
            std::unique_ptr<node> next;
        };
        std::mutex head_mutex;
        std::unique_ptr<node> head;
        std::mutex tail_mutex;
        node* tail;
        std::condition_variable data_cond;
        node* get_tail(){
            std::lock_guard<std::mutex> tail_lock(tail_mutex);
            return tail;
        }
        std::unique_lock<std::mutex> wait_for_data(){
            std::unique_lock<std::mutex> head_lock(head_mutex);
            data_cond.wait(head_lock, [&]{return head.get()!=get_tail();});
            return head_lock;//removed_move_nrvo_optimization;
        }
        std::unique_ptr<node> wait_pop_head(){
            std::unique_lock<std::mutex> head_lock(wait_for_data());
            std::unique_ptr<node> old_head = std::move(head);
            head = std::move(old_head->next);
            return old_head;
        }
        void wait_pop_head(T& value){
            std::unique_ptr<node> old_head;
            std::unique_lock<std::mutex> head_lock(wait_for_data());
            if constexpr (std::is_move_assignable_v<T>) {
                value = std::move(*head->data);
            } else {
                value = *head->data;
            }
            old_head = std::move(head);
            head = std::move(old_head->next);
        }
        std::unique_ptr<node> try_pop_head(){
            std::unique_ptr<node> old_head;
            {
            std::lock_guard<std::mutex> head_lock(head_mutex);
            if(head.get()==get_tail()){
                return std::unique_ptr<node>();
            }
            old_head = std::move(head);
            head = std::move(old_head->next);
            }
            return old_head;
        }
        bool try_pop_head(T& value){
            std::unique_ptr<node> old_head;
            {
            std::lock_guard<std::mutex> head_lock(head_mutex);
            if(head.get()==get_tail()){
                return false;
            }
            if constexpr (std::is_move_assignable_v<T>) {
                value = std::move(*head->data);
            } else {
                value = *head->data;
            }
            old_head = std::move(head);
            head = std::move(old_head->next);
            }
            return true;
        }
    public:
        threadsafe_queue():head(new node), tail(head.get()){}
        threadsafe_queue(const threadsafe_queue& other)=delete;
        threadsafe_queue& operator=(const threadsafe_queue& other)=delete;
        std::shared_ptr<T> try_pop(){
            std::unique_ptr<node> old_head = try_pop_head();
            return old_head ? old_head-> data : std::shared_ptr<T>();
        }
        bool try_pop(T& value) requires std::is_nothrow_move_assignable_v<T>{
            std::unique_ptr<node> old_head = try_pop_head();
            if(!old_head)
                return false;
            value = std::move(*old_head->data);
            return true;
        }
        bool try_pop(T& value)
            requires (!std::is_nothrow_move_assignable_v<T> && std::is_nothrow_copy_assignable_v<T>){
            std::unique_ptr<node> old_head = try_pop_head();
            if(!old_head) return false;
            value = *old_head->data;
            return true;
        }
        bool try_pop(T& value)
            requires (!std::is_nothrow_move_assignable_v<T> && !std::is_nothrow_copy_assignable_v<T>){
            return try_pop_head(value);
        }
        void wait_and_pop(T& value) requires std::is_nothrow_move_assignable_v<T>{
            std::unique_ptr<node> const old_head = wait_pop_head();
            value = std::move(*old_head->data);
        }
        void wait_and_pop(T& value)
            requires (!std::is_nothrow_move_assignable_v<T> && std::is_nothrow_copy_assignable_v<T>){
            std::unique_ptr<node> const old_head = wait_pop_head();
            value = *old_head->data;
        }
        void wait_and_pop(T& value)
            requires (!std::is_nothrow_move_assignable_v<T> && !std::is_nothrow_copy_assignable_v<T>){
            wait_pop_head(value);
        }
        std::shared_ptr<T> wait_and_pop(){
            std::unique_ptr<node> const old_head = wait_pop_head();
            return old_head->data;
        }
        void push(T new_value){
                std::shared_ptr<T> new_data(std::make_shared<T>(std::move(new_value)));
            std::unique_ptr<node> p(new node);
            {
                node* const new_tail = p.get();
                std::lock_guard<std::mutex> tail_lock(tail_mutex);
                tail->data=std::move(new_data);
                tail->next = std::move(p);
                tail =new_tail;
            }
            data_cond.notify_one();
        }
        bool empty(){
            std::lock_guard<std::mutex> head_lock(head_mutex);
            return (head.get()==get_tail());
        }
};
