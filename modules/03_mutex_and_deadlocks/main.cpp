#include <thread>

using namespace std;

int a = 5;
int b;
void f(){
	a=3;
}
void g(){
	//b=a; causes race
}
int main(){
	thread t(f);
	thread t2(g);	
	t.join();
	t2.join();
	return 0;
}
