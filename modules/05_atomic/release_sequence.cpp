#include <atomic>
#include <vector>
#include <thread>
std::vector<int> queue_data;
std::atomic<int> count;
std::atomic<int> max_cnt = 20;
//std::atomic<bool> go{false};
void populate_queue(){
//	while(!go);
	const unsigned number_of_items =20;
	queue_data.clear();
	for(unsigned i=0;i<number_of_items;++i){
		queue_data.push_back(i);
	}
	count.store(number_of_items, std::memory_order_release);
}
void process(int x){}
void consume_queue_items(){
	while(true){
		if(max_cnt.load(std::memory_order_acquire)==0){break;}
		int item_index;
		if((item_index=count.fetch_sub(1,std::memory_order_acquire))<=0){
			//wait_for_more_items();
			continue;
		}
		process(queue_data[item_index-1]);
		max_cnt.fetch_sub(1, std::memory_order_acquire);
	}
}
int main(){
	std::thread a(populate_queue);
	std::thread b(consume_queue_items);
	std::thread c(consume_queue_items);
	//go=true;
	a.join();
	b.join();
	c.join();
	return 0;
}
