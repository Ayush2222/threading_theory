#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>

std::thread t2,t1;
std::atomic<bool> ready{false};
void task1(){
	while(!ready.load()) {}
	std::cout << "Thread 1: Waiting for Thread2 to finish...\n";
	if(t2.joinable()){
		t2.join();
	}
	std::cout << "Thread 1 Done!\n";
}
void task2(){
	while(!ready.load()){}
	std::cout << "Thread 2: Waiting For Thread1 to finish...\n";
	if(t1.joinable()){
		t1.join();
	}
	std::cout << "Thread 2: Done!\n";
}

int main(){
	t1 = std::thread(task1);
	t2 = std::thread(task2);

	ready.store(true);
	std::this_thread::sleep_for(std::chrono::seconds(10));
	std::cout << "Main:Still deadlocked...\n";
	if(t1.joinable()){
		t1.join();
	}
	if(t2.joinable()){
		t2.join();
	}
	return 0;
}
