class function_wrapper{
    //type erasure mechanism -> helps to directly assign the impl = std::move(other.impl); which implicitly gives the unique_ptr to the function type related to the other.impl and handles proper deletion due to unique_ptr
    struct impl_base{
        virtual void call()=0;
        virtual ~impl_base() {}//necessary to destroy the object as unique_ptr does not have control block
    };
    std::unique_ptr<impl_base> impl;
    template<typename F>
        struct impl_type : impl_base{
            F f;
            impl_type(F&& f_): f(std::move(f_)) {}
            void call() {f();}
        };
    
    public:
    template<typename F>
        function_wrapper(F&& f):
            impl(new impl_type<F>(std::move(f)))
        {}
    void operator()(){impl->call();}
    
    function_wrapper() = default;

    function_wrapper(function_wrapper&& other): impl(std::move(other.impl))
    {}
    function_wrapper& operator=(function_wrapper&& other){
        impl = std::move(other.impl);
        return *this;
    }

    //deleted copy semantics
    function_wrapper(const function_wrapper&)=delete;
    function_wrapper(function_wrapper&)=delete;
    function_wrapper& operator=(function_wrapper&)=delete;
};
class threadpool{
    std::atomic<bool> done;
    thread_safe_queue<function_wrapper> work_queue;
    std::vector<std::thread> threads;
    join_threads joiner;
    void worker_thread(){
        while(!done){
            function_wrapper task;
            if(work_queue.try_pop(task))
                task();
            else
                std::this_thread::yield();
        }
    }
    public:
    thread_pool(): done(false), joiner(threads){
        const unsigned thread_count = std::thread::hardware_concurrency();
        try{
            for(unsigned i=0;i<thread_count;++i)
                threads.push_back(std::thread(&threadpool::worker_thread, this));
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
            std::packaged_task<result_type()> task(std::move(f));
            std::future<result_type> res(task.get_future());
            work_queue.push(std::move(task));
            return res;
        }
    //processes outstanding task while waiting for your chunk to complete
    void run_pending_task(){:wq
        function_wrapper task;
        if(work_queue.try_pop(task))
            task();
        else
            std::this_thread::yield();
    }
};
