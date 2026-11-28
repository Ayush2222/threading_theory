std::unique_lock<std::mutex> get_lock(){
	extern std::mutex some_mutex;
	std::unique_lock<std::mutex> lk(some_mutex);
	prepare_data();
	return lk;//using move_semantics to move the underlying mutex
}
void process_data(){
	std::unique_lock<std::mutex> lk(get_lock());
	do_something();
}
