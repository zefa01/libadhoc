#include "ThreadPool.hpp"
#include <mutex>

std::mutex L;

int main() {
    ThreadPool tpool(2, 5);
    tpool.push([](void * vp) -> void { std::scoped_lock G{L}; std::cout << "worker 1\n"; }, 0);
    tpool.push([](void * vp) -> void { std::scoped_lock G{L}; std::cout << "worker 2\n"; }, 0);
    tpool.push([](void * vp) -> void { std::scoped_lock G{L}; std::cout << "worker 3\n"; }, 0);
    tpool.push([](void * vp) -> void { std::scoped_lock G{L}; std::cout << "worker 4\n"; }, 0);
    tpool.push([](void * vp) -> void { std::scoped_lock G{L}; std::cout << "worker 5\n"; }, 0);
}