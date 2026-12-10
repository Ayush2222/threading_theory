#include <memory>
#include <algorithm>
#include <atomic>
template<typename T>
class lock_free_stack{
    private:
        struct node;
        struct counted_node_ptr{
            int external_count;
            node* ptr;
        };
        struct node{
            std::shared_ptr<T> data;
            std::atomic<int> internal_count;
            counted_node_ptr next;
            node(const T& data_): data(std::make_shared<T>(data_)), internal_count(0) {}
        };
        std::atomic<counted_node_ptr> head;

        void increase_head_count(counted_node_ptr& old_counter){
            counted_node_ptr new_counter;//declared a new counted node ptr 
            
            do{
                new_counter=old_counter;//init to old_counter
                ++new_counter.external_count;//increases the external count necessary to prevent deletion in overall algorithm
            }while(!head.compare_exchange_strong(old_counter, new_counter));
            //if the current head == old_counter ie. the head which is a counted node ptr == old_counter then change head to the new_counter 
            //else change the old_counter to the current new head and again run this loop
            //this will eventually get one head of which it will implicitly increase the external count of the that head
                                           
            //after the counter is increased of the that head
            //we need to change the old counter also as when compare_exchange_strong returns true the old_counter = head but the old_counter is not changed to the new properties of the new_counter ie the external count
            old_counter.external_count = new_counter.external_count;//requires the old_counter obj to be not null
        }
    public:
        ~lock_free_stack(){
            while(pop());
        }
        void push(const T& data){
            counted_node_ptr new_node;
            new_node.ptr = new node(data);
            new_node.external_count = 1;
            new_node.ptr->next = head.load();
            while(!head.compare_exchange_weak(new_node.ptr->next, new_node));
         }
        std::shared_ptr<T> pop(){
            counted_node_ptr old_head = head.load();
            for(;;){
                increase_head_count(old_head);//increases the external counter of the head that this thread believes is the head-currently but if the head changes when this function is itself executing then this will increase the head count of that head and it will change the old_head pointer also with it(passed by ref).
                node* const ptr = old_head.ptr;//just a variable decl;
                if(!ptr)
                    return std::shared_ptr<T>();
                if(head.compare_exchange_strong(old_head, ptr->next)){//again checks the head and old head and replaces head to the next element of the headnode
                    std::shared_ptr<T> res;
                    res.swap(ptr->data);
                    const int count_increase = old_head.external_count-2;//-1 due to head ptr itself and -1 due to increase_head_count(old_head) in this itself
                    if(ptr->internal_count.fetch_add(count_increase)==-count_increase)//net = 0 -> delete else not delete some other thread will delete that is currently at or before the init of ptr and after increase head count step
                        delete ptr;
                    return res;
                }else if(ptr->internal_count.fetch_sub(1)==1)//-=1 due to increase_head_count(old_head) and true -> due to some other thread already popped this node then this thread should delete as it had increased the count forcing other thread not to delete
                    delete ptr;
            }
        }
};

#include <iostream>
using namespace std;
int main(){
    struct node{
        int x;
        void* y;
    };
    cout << (std::atomic<node>::is_always_lock_free) << "\n";
    std::atomic<node> m;
    cout << m.is_lock_free() << "\n";
    return 0;
}
