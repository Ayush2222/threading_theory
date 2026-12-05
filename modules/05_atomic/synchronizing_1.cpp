#include <vector>
#include <atomic>
#include <iostream>
#include <chrono>
#include <thread>
std::vector<int> data;
std::atomic<bool> data_ready{false};

void reader_thread(){
	while(!data_ready.load()){
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	std::cout << "The answer=" << data[0] << "\n";
}
void writer_thread(){
	data.push_back(42);
	data_ready = true;
}
//driver_code
#include <thread>
int main(){
	std::jthread j(reader_thread);
	std::jthread j2(writer_thread);
	return 0;
}
