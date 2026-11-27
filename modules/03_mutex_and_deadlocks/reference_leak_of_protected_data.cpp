#include <mutex>
#include <thread>
#include <iostream>

class some_data{
	int a;
	std::string b;
	public:
	void do_something(){this->a=5;std::cout<<this->a;}
};
class data_wrapper{
	private:
		some_data data;
		std::mutex m;
	public:
		template<typename Function>
		void process_data(Function func){
			std::lock_guard<std::mutex> lock(m);
			func(data);
		}
};
some_data* unprotected;
void malicious_function(some_data& protected_data){
	unprotected =&protected_data;
}
data_wrapper x;
void foo(){
	x.process_data(malicious_function);
	unprotected->do_something();
}
using namespace std;
int main(){
	thread t(foo);
	thread t2(foo);
	t.join();
	t2.join();
	return 0;
}
