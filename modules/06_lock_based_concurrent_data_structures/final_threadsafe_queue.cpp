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
        std::unique_ptr<node> pop_head(){//can be overloaded with void return type
            std::unique_ptr<node> old_head = std::move(head);
            head = std::move(old_head->next);
            return old_head;
        }
        std::unique_lock<std::mutex> wait_for_data(){
            std::unique_lock<std::mutex> head_lock(head_mutex);
            data_cond.wait(head_lock, [&]{return head.get()!=get_tail();});
            return head_lock;//removed_move_nrvo_optimization;
        }
        std::unique_ptr<node> wait_pop_head(){
            std::unique_lock<std::mutex> head_lock(wait_for_data());
            return pop_head();
        }
        //can optimise return type no return required
        std::unique_ptr<node> wait_pop_head(T& value){
            std::unique_lock<std::mutex> head_lock(wait_for_data());
            value = std::move(*head->data);//can be done outside the lock if the noexcept copy or move assignment is there extra overload
            return pop_head();
        }

        std::unique_ptr<node> try_pop_head(){
            std::lock_guard<std::mutex> head_lock(head_mutex);
            if(head.get()==get_tail()){
                return std::unique_ptr<node>();
            }
            return pop_head();
        }
        std::unique_ptr<node> try_pop_head(T& value){
            std::lock_guard<std::mutex> head_lock(head_mutex);
            if(head.get()==get_tail()){
                return std::unique_ptr<node>();
            }
            value=std::move(*head->data);//can be done outside the lock if the noexcept copy or move assignment is there extra overload
            return pop_head();
        }
    public:
        threadsafe_queue():head(new node), tail(head.get()){}
        threadsafe_queue(const threadsafe_queue& other)=delete;
        threadsafe_queue& operator=(const threadsafe_queue& other)=delete;
        std::shared_ptr<T> try_pop();
        bool try_pop(T& value);
        std::shared_ptr<T> wait_and_pop();
        void wait_and_pop(T& value);
        void push(T new_value);
        bool empty();
};
template<typename T>
void threadsafe_queue<T>::push(T new_value){
    std::shared_ptr<T> new_data(std::make_shared<T>(std::move(new_value)));
    std::unique_ptr<node> p(new_node);
    {
        std::lock_guard<std::mutex> tail_lock(tail_mutex);
        tail->data=new_data;
        node* const new_tail = p.get();//should be moved above the lock_guard and inside braces
        tail->next = std::move(p);
        tail =new_tail;
    }
    data_cond.notify_one();
}
template<typename T>
std::shared_ptr<T> threadsafe_queue<T>::wait_and_pop(){
    std::unique_ptr<node> const old_head = wait_pop_head();
    return old_head->data;
}
template<typename T>
void threadsafe_queue<T>::wait_and_pop(T& value){
    std::unique_ptr<node> const old_head = wait_pop_head(value);//unused variable can optimise function and this declaration
}

template<typename T>
std::shared_ptr<T> threadsafe_queue<T>::try_pop(){
    std::unique_ptr<node> old_head = try_pop_head();
    return old_head ? old_head-> data : std::shared_ptr<T>();
}
template<typename T>
bool threadsafe_queue<T>::try_pop(T& value){
    std::unique_ptr<node> const old_head=try_pop_head(value);
    return old_head!=nullptr;
}
template<typename T>
bool threadsafe_queue<T>::empty(){
    std::lock_guard<std::mutex> head_lock(head_mutex);
    return (head.get()==get_tail());
}
