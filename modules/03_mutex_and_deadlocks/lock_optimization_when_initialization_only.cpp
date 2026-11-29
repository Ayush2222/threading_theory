std::shared_ptr<some_resource> resource_ptr;
std::once_flag resource_flag;
void init_resource(){
	resource_ptr.reset(new some_resource);
}
void foo(){
	std::call_once(resource_flag, init_resource); // the init_resource can also be a class with operator()
	resource_ptr->do_something();
}
