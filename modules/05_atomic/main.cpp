#include <atomic>
#include <thread>
#include <iostream>

class spinlock_mutex{
	std::atomic_flag flag;
	public:
	spinlock_mutex(): flag(ATOMIC_FLAG_INIT){}
	void lock(){
		while(flag.test_and_set(std::memory_order_acquire));
	}
	void unlock(){
		flag.clear(std::memory_order_release);
	}
};

int main(){
	std::cout << std::atomic<bool>::is_always_lock_free << "\n";//compile time check
	std::atomic<bool> a;
	std::cout << a.is_lock_free() << "\n";//runtime check
	
	std::atomic<bool> b(true);
	std::cout << (b=true) << "\n";// new_value output after assignment

	std::atomic<bool> c;
	bool x = c.load(std::memory_order_acquire);
	std::cout << x << " " << c << "\n";
	c.store(true);
	x = c.exchange(false, std::memory_order_acq_rel);//x will be the old value
	std::cout << x << " " << c << "\n";

	bool expected = false;
	std::atomic<bool> m;
	while(!m.compare_exchange_weak(expected, true) && !expected);
	//m=false -> true only when exchanged as expected is also false
	//when spurious faliure no problam as expected == m
	//m=true -> expected = false then after failing once expected will be set to true and loop break immediately;
	//final value = true
	bool e2 =true;
	std::atomic<bool> m2{true};
	while(!m2.compare_exchange_weak(e2, false) && e2);
	//m2=false -> expected will first change to false and then loop will break; as we are anyways setting to false
	//m2=true -> once the expected = m2 then they will change m2 to false 
	//in spurious faliure no problem as the e2 == m2 
	//final value = false

	bool e3=false;
	std::atomic<bool> m3;
	while(!m3.compare_exchange_weak(e3,false) && !e3);
	//m3=false then expected will equal it and change to false and then break;//no-change && returns true
	//m3=true then expected will be set to true after match failed and loop break;//problem we never changed to false after e3 becomes true;// no change and returns false
	//in spurious faliure  when e3==false and m3==false it returns false
	//anyways this is superficial we never want to expect the same value and set also to the same value;
	//similar in true, true case as well
	return 0;
}
