#include <condition_variable>
#include <mutex>
#include <chrono>
std::condition_variable cv;
bool done;
std::mutex m;
bool wait_loop(){
	auto const timeout = std::chrono::steady_clock::now()+std::chrono::milliseconds(5000);
	std::unique_lock<std::mutex> lk(m);
	while(!done){
		if(cv.wait_until(lk,timeout)==std::cv_status::timeout)
			break;
	} // loop required due to spurious wakeups, false notifications, already satisfied_condition
	  // can be modernised:
	// return cv.wait_until(lk, timeout ,[]{return done});
	return done;
}

int main(){
	std::thread t(wait_loop);
	t.join();
	return 0;
}
