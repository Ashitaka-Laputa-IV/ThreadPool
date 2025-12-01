#include <thread>
int a = 0;

void func() {
    for (int i = 0; i < 1000; i++) {
        a++;
    }
}

int main() {
    std::thread 
}