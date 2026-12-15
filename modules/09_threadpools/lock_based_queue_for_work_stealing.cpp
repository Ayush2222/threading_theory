class work_stealing_queue{
    private:
        typedef function_wrapper data_type;
        std::deque<data_type> queue;
        mutable std::mutex mutex
    public:
        work_stealing_queue(){}
        work_stealing_queue(const work_stealing_queue& other) = delete;
        work_stealing_queue& operator=(const work_stealing_queue& other) = delete;

        void push(data_type data){
            std::lock_guard<std::mutex> lock(mutex);
            queue.push_front(std::move(data));
        }
        bool empty() const{
            std::lock_guard<std::mutex> lock(mutex);
            return queue.empty();
        }
        bool try_pop(data_type& res){
            std::lock_guard<std::mutex> lock(mutex);
            if(queue.empty()){
                return false;
            }
            res = std::move(queue.front());
            queue.pop_front();
            return true;
        }
        bool try_steal(data_type& res){
            std::lock_guard<std::mutex> lock(mutex);
            if(queue.empty())
                return false;
            res = std::move(queue.back());
            queue.pop_back();
            return true;
        }
};


