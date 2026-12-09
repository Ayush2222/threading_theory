template<typename T>
class lock_free_stack{
    private:
        std::atomic<unsigned> threads_in_pop;
        std::atomic<node*> to_be_deleted;
        
        static void delete_nodes(node* nodes){
            while(nodes){
                node* next = nodes->next;
                delete nodes;
                nodes = next;
            }
        }

        void try_reclaim(node* old_head){
            if(threads_in_pop==1){//why not do !--threads_in_pop??? ->may cause issues
                //inside this the threads_in_pop may not be 1 anymore some other thread may enter before the below lines get executed
                //but the old_head cannot be seen by any new threads as it is already removed from the stack and is in try_reclaim
                //so here we can safely delete the old_head

                node* nodes_to_delete=to_be_deleted.exchange(nullptr);
                //claiming the list to_be_deleted so the global to_be_deleted is set to nullptr
                
                if(!--threads_in_pop){//again checking still if this is the only remaining node in the pop() function active ->yes then we can delete our list
                    delete_nodes(nodes_to_delete);
                }else if(nodes_to_delete){//->no then there are some nodes in the pop function and we check if the nodes_to_delete is non_empty ->yes then chain the pending nodes (ie nodes_to_delete .append(to_be_deleted)) 
                    chain_pending_nodes(nodes_to_delete);
                }

                delete old_head;
            }else{
                //cannot delete the current node 
                    chain_pending_node(old_head);//single node chaining at the beginning of the curent list of to_be_deleted
                    --threads_in_pop;
            }
        }

        void chain_pending_nodes(node* nodes){
            node* last = nodes;
            while(node* const next = last->next){
                last = next;
            }
            //finds the last node and calls the chain_pending_nodes function on the first and last pointers of list
            chain_pending_nodes(nodes, last);
        }
        void chain_pending_nodes(node* first, node* last){ // chains the current list with the to_be_deleted list that other threads may build up
            last->next=to_be_deleted;
            while(!to_be_deleted.compare_exchange_weak(last->next, first));//to set to_be_deleted to the first node but in betwn some other thread might change to_be_deleted then we will need to first change last->next to the current to_be_deleted and then change the to_be_deleted to first
        }
        void chain_pending_node(node* n){
            chain_pending_nodes(n,n);//single node chain
        }
    public:
        std::shared_ptr<T> pop(){
            ++threads_in_pop;
            node* old_head = head.load();
            while(old_head && !head.compare_exchange_weak(old_head, old_head->next));
            std::shared_ptr<T> res;
            if(old_head){
                res.swap(old_head->data);
            }
            try_reclaim(old_head);//decrements threads_in_pop
            return res;
        }

