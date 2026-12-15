/*
class threadpool{
    std::atomic_bool done;
    threadsafe_queue<std::function<void()> > work_queue;
    std::vector<std::thread> threads;
    join_threads joiner;
    void worker_thread(){
        while(!done){
            std::function<void()> task;
            if(work_queue.try_pop(task))
                task();
            else
                std::this_thread::yield();
        }
    }
    public:
    threadpool(): done(false), joiner(threads) {
        const unsigned thread_count = std::thread::hardware_concurrency();
        try{
            for(unsigned i=0;i<thread_count;++i)
                threads.push_back(std::thread(&threadpool::worker_thread, this));
        }
        catch(...){
            done = true;
            throw;
        }
    }
    ~threadpool(){
        done = true;
    }
    template<typename Func>
    void submit(Func f){
        work_queue.push(std::function<void()>(f));
    }
};
*/
int main(){return 0;}
