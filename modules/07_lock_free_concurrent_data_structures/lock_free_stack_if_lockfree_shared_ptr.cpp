template<typename T>
class lock_free_stack{
    private:
        struct node{
            std::shared_ptr<T> data;
            std::shared_ptr<node> next;
            node(const T& data_): data(std::make_shared<T>(data_)){}
        };
        std::shared_ptr<node> head;
    public:
        void push(const T& data){
            const std::shared_ptr<node> new_node = std::make_shared<node>(data);
            new_node->next=std::atomic_load(&head);//using free function overload of shared_pointers
            while(!std::atomic_compare_exchange_weak(&head, &new_node->next,new_node));//using free function overload
        }
        std::shared_ptr<T> pop(){
            std::shared_ptr<node> old_head = std::atomic_load(&head);//using free function
            while(old_head && !std::atomic_compare_exchange_weak(&head, &old_head, std::atomic_load(&old_head->next)));//using free function
            if(old_head){
                std::atomic_store(&old_head->next, std::shared_ptr<node>());//using free function
                reutrn old_head->data;
            }
            return std::shared_ptr<T>();
        }
        ~lock_free_stack(){
            while(pop());
        }
};
