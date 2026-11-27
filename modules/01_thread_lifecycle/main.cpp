#include <iostream>
#include <thread>

int main() {
    std::jthread worker([] {
        std::cout << "C++20 jthread configured and running.\n";
    });
    return 0;
}
