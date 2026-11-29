#include <iostream>
#include <thread>
#include <mutex>

bool flag;
std::mutex m;
void wait_for_flag(){
	std::unique_lock<std::mutex> lk(m);
	while(!flag){
		lk.unlock();
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
		std::cout<<"hi";
		lk.lock();
	}
}
void f(){
	std::this_thread::sleep_for(std::chrono::milliseconds(300));
	flag = true;
}
int main(){

	std::thread t(wait_for_flag);
	std::thread t2(f);

	t.join();
	t2.join();
	return 0;
}
