class threadpool{
    std::atomic<bool> done;
    threadsafe_queue<function_wrapper> pool_work_queue;
    typedef std::queue<function_wrapper> local_queue_type;
    static thread_local std::unique_ptr<local_queue_type> local_work_queue;
    std::vector<std::thread> threads;
    join_threads joiner;

    void worker_thread(){
        local_work_queue.reset(new local_queue_type);
        while(!done)
            run_pending_task();
    }
    public:
    threadpool(): done(false), joiner(threads){
        const unsigned thread_count = std::thread::hardware_concurrency();
        try{
            for(unsigned i=0;i<thread_count;++i)
                threads.push_back(new std::thread(&threadpool::worker_thread, this));
        }catch(...){
            done = true;
            throw;
        }
    }
    ~threadpool(){
        done = true;
    }
    template<typename FunctionType>
        std::future<typename std::result_of<FunctionType()>::type> submit(FunctionType f){
            typedef typename std::result_of<FunctionType()>::type result_type;
            std::packaged_task<result_type()> task(f);
            std::future<result_type> res(task.get_future());
            if(local_work_queue)
                local_work_queue->push(std::move(task));
            else
                pool_work_queue.push(std::move(task));
            return res;
        }
    void run_pending_task(){
        function_wrapper task;
        if(local_work_queue && !local_work_queue->empty()){
            task = std::move(local_work_queue->front());
            local_work_queue->pop();
            task();
        }
        else if(pool_work_queue.try_pop(task))
            task();
        else
            std::this_thread::yield();
    }
};
