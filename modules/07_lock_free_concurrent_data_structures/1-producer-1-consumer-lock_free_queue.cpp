template<typename T>
class lock_free_queue{
    private:
        struct node{
            std::shared_ptr<T> data;
            node* next;
            node(): next(nullptr) {}
        };
        alignas(64) std::atomic<node*> head;
        alignas(64) std::atomic<node*> tail;
        node* pop_head(){
            node* const old_head =head.load(std::memory_order_relaxed);//
            if(old_head==tail.load(std::memory_order_acquire))//
                return nullptr;
            head.store(old_head->next, std::memory_order_relaxed);//
            return old_head;
        }
    public:
        lock_free_queue(): head(new node), tail(head.load()) {}
        lock_free_queue(const lock_free_queue& other)=delete;
        lock_free_queue& operator=(const lock_free_queue & other)=delete;
        ~lock_free_queue(){
            while(node* const old_head = head.load()){
                head.store(old_head->next);
                delete old_head;
            }
        }
        std::shared<T> pop(){
            node* old_head= pop_head();
            if(!old_head) return std::shared_ptr<T>();
            const std::shared_ptr<T> res(old_head->data);//data_access
            delete old_head;
            return res;
        }
        void push(T new_value){
            std::shared_ptr<T> new_data(std::make_shared<T>(data));
            node* p = new node;
            node* const old_tail=tail.load(std::memory_order_relaxed);//
            old_tail->data.swap(new_data);//data_store
            old_tail->next = p;
            tail.store(p, std::memory_order_release);//
        }
};
