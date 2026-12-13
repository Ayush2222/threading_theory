template<typename Iterator>
void parallel_partial_sum(Iterator first, Iterator last){
    typedef typename Iterator::value_type value_type;
    struct process_chunk{
        void operator()(Iterator begin, Iterator last, std::future<value_type>* previous_end_value, std::promise<value_type>* end_value){
            try{
                Iterator end = last;
                ++end;
                std::partial_sum(begin, end, begin);
                if(previous_end_value){
                    value_type& addend=previous_end_value->get();
                    *last += addend;
                    if(end_value)
                        end_value->set_value(*last);
                    std::for_each(begin, last, [addend](value_type& item){ item+=addend;});
                }
                else if(end_value)
                    end_value->set_value(*last);
            }
            catch(...){
                if(end_value)
                    end_value->set_exception(std::current_exception());
                else
                    throw;
            }
        }
    };

    const unsigned long length = std::distance(first, last);
    if(!length)
        return;
    const unsigned long min_per_thread = 25;
    const unsigned long max_threads = (length+min_per_thread-1)/min_per_thread;
    const unsigned long hardware_threads = std::thread:hardware_concurrency();
    const unsigned long num_threads = std::min(hardware_threads!=0 ? hardware_threads : 2, max_threads);
    const unsigned long block_size = length/ num_threads;
    typedef typename Iterator::value_type value_type;
    std::vector<std::thread> threads(num_threads-1);
    std::vector<std::promise<value_type> > end_values(num_threads-1);
    std::vector<std::future<value_type> > previous_end_values;
    join_threads joiner(threads);
    Iterator block_start = first;
    for(unsigned long i =0;i<(num_threads-1);++i){
        Iterator block_last = block_start;
        std::advance(block_last, block_size-1);
        threads[i] = std::thread(process_chunk(), block_start, block_last, (i!=0) ? &previous_end_values[i-1] : 0, &end_values[i]);
        block_start = block_last;
        ++block_start;
        previous_end_values.push_back(end_values[i].get_future());
    }
    Iterator final_element = block_start;
    std::Advance(final_element, std::distance(block_start, last) -1);
    process_chunk()(blcok_start, final_element, (num_threads>1) ? &previous_end_values.back() : 0, 0);
}
