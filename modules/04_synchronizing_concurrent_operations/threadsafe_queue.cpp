#include <queue>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <iostream>
#include <utility>

template<typename T>
class threadsafe_queue{
	private:
		mutable std::mutex mut;
		std::queue<T> data_queue;
		std::condition_variable data_cond;
	public:
		threadsafe_queue(){}
		threadsafe_queue(threadsafe_queue const& other){
			std::lock_guard<std::mutex> lk(other.mut);
			data_queue=other.data_queue;
		}
		void push(T new_value){
			std::lock_guard<std::mutex> lk(mut);
			data_queue.push(new_value);
			data_cond.notify_one();
		}
		void wait_and_pop(T& value){
			std::unique_lock<std::mutex> lk(mut);
			data_cond.wait(lk, [this]{return !data_queue.empty();});
			value=data_queue.front();
			data_queue.pop();
		}
		std::shared_ptr<T> wait_and_pop(){
			std::unique_lock<std::mutex> lk(mut);
			data_cond.wait(lk, [this]{return !data_queue.empty();});
			std::shared_ptr<T> res(std::make_shared<T>(data_queue.front()));
			data_queue.pop();
			return res;
		}
		bool try_pop(T& value){
			std::lock_guard<std::mutex> lk(mut);
			if(data_queue.empty())
				return false;
			value=data_queue.front();
			data_queue.pop();
			return true;
		}
		std::shared_ptr<T> try_pop(){
			std::lock_guard<std::mutex> lk(mut);
			if(data_queue.empty())
				return std::shared_ptr<T>();
			std::shared_ptr<T> res(std::make_shared<T>(data_queue.front()));
			data_queue.pop();
			return res;
		}
		bool empty() const{
			std::lock_guard<std::mutex> lk(mut);
			return data_queue.empty();
		}
};
threadsafe_queue<std::pair<int,int>> tq;
void f(){
	for(int i =0;i<1000;i++)
                tq.push({i,i+3});
	for(int i =0;i<100;i++)
		std::cout << tq.wait_and_pop()->first << "\n";
	std::pair<int,int> y;
	for(int i =0;i<100;i++){
		tq.wait_and_pop();
		std::cout << y.first << " "<< y.second << "\n";
	}
	for(int i=0;i<100;i++)
		std::cout << tq.try_pop()->first << "\n";
	std::pair<int,int> x;
	for(int i =0;i<100;i++)
		std::cout << tq.try_pop(x) << "\n";
}
void f2(){
	for(int i =0;i<100;i++)
                std::cout << tq.wait_and_pop()->first << "\n";
        std::pair<int,int> y;
        for(int i =0;i<100;i++){
		tq.wait_and_pop();
                std::cout << y.first <<  " " << y.second << "\n";
	}
        for(int i=0;i<100;i++)
                std::cout << tq.try_pop()->first << "\n";
        std::pair<int,int> x;
        for(int i =0;i<100;i++)
                std::cout << tq.try_pop(x) << "\n";
}
int main(){
	std::thread t(f);
	std::thread t2(f2);
	t.join();
	t2.join();
	return 0;
}
