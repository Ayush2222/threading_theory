#include <atomic>
#include <thread>
#include <cassert>
#include <chrono>
struct X{
	int i;
	std::string s;
};
std::atomic<X*> p;
std::atomic<int> a;
std::atomic<bool> go;
void create_x(){
	while(!go);
	//std::this_thread::yield();
	X* x = new X;
	x->i = 42;
	x->s = "hello";
	a.store(99, std::memory_order_release);
	p.store(x,std::memory_order_release);
}
void use_x(){
	//while(!go);
	//std::this_thread::yield();
	X* x;
	while(!(x=p.load(std::memory_order_consume)));
		//₹std::this_thread::sleep_for(std::chrono::microseconds(1));
	assert(a.load(std::memory_order_acquire)==99);
	assert(x->i==42);
	assert(x->s=="hello");
}
int main(){	
	std::thread t1(create_x);
	std::thread t2(use_x);
	go = true;	
	t1.join();
	t2.join();
	return 0;
}
