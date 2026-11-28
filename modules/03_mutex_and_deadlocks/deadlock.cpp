#include <thread>
#include <mutex>
std::mutex m;
std::mutex m2;
void f(){
	std::lock_guard<std::mutex> l(m);
	std::lock_guard<std::mutex> l2(m2);
}	
void g(){
	std::lock_guard<std::mutex> l2(m2);
	std::lock_guard<std::mutex> l(m);
}
int main(){
	std::thread t(f);
	std::thread t2(g);
	t.join();
	t2.join();
	return 0;
}
