#include <future>
#include <cassert>
#include <iostream>
#include <string>
#include <utility>
int main(){
	std::promise<int> p;
	std::future<int> f(p.get_future());
	//std::future<int> test(p.get_future());
	assert(f.valid());
	std::shared_future<int> sf(std::move(f));
	assert(!f.valid());
	assert(sf.valid());

	std::promise<std::string> p2;
	std::shared_future<std::string> sf2(p2.get_future());
	
	std::promise<std::pair<int,int>> p3;
	auto sf3 = p3.get_future().share();

	return 0;
}
