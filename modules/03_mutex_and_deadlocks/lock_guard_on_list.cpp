#include <list>
#include <mutex>
#include <algorithm>
#include <thread>
#include <iostream>
std::list<int> some_list;
std::mutex some_mutex;
void add_to_list(int new_value){
	std::lock_guard<std::mutex> guard(some_mutex);
	some_list.push_back(new_value);
}
bool list_contains(int value_to_find){
	std::lock_guard<std::mutex> guard(some_mutex);
	return std::find(some_list.begin(), some_list.end(), value_to_find)!=some_list.end();
}
void f(){
	for(int i =0;i<10000;i++){
		add_to_list(i);
	}
}
void g(){
	for(int i=1000;i<10000;i++){
		if(!list_contains(i)){
			std::cout << i << "\n";
		}
	}
}
int main(){
	std::thread t(f);
	std::thread t2(g);
	t.join();
	t2.join();
	return 0;
}
