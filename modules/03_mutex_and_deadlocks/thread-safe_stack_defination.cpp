#include <exception>
#include <memory>
#include <mutex>
#include <thread>
#include <iostream>
#include <stack>
struct empty_stack: std::exception{
	const char* what() const noexcept override{
		return "empty stack";
	}
};
template<typename T>
class threadsafe_stack{
	private:
		std::stack<T> data;
		mutable std::mutex m;
	public:
		threadsafe_stack(){}
		threadsafe_stack(const threadsafe_stack& other){
			std::lock_guard<std::mutex> lock(other.m);
			data=other.data;
		}
		threadsafe_stack& operator=(const threadsafe_stack&) = delete;
		void push(T new_value){
			std::lock_guard<std::mutex> lock(m);
			data.push(std::move(new_value));
		}
		std::shared_ptr<T> pop(){
			std::lock_guard<std::mutex> lock(m);
			if(data.empty()) throw empty_stack();
			std::shared_ptr<T> const res(std::make_shared<T>(data.top()));
			data.pop();
			return res;
		}
		void pop(T& value){
			std::lock_guard<std::mutex> lock(m);
			if(data.empty()) throw empty_stack();
			value = data.top();
			data.pop();
		}
		bool empty() const{
			std::lock_guard<std::mutex> lock(m);
			return data.empty();
		}
};
//breaks: std::stack<int> st;
threadsafe_stack<int> st;
void f(){
	for(int i=0;i<10000;i++){
		st.push(i);
	}
	for(int i=0;i<10000;i++){
		if((*st.pop())%1000==0){
		//if((st.top())%1000==0){
		//	st.pop();
			std::cout<<i<<"\n";
		}
	}
}
int main(){
	std::thread t1(f);
	std::thread t2(f);
	t1.join();
	t2.join();
	return 0;
}
