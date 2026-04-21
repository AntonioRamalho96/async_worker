#include <iostream>
#include <chrono>
#include <cassert>

#include <ctime>
#include "async_worker_pool.hpp"


int main()
{
    const int N_REQUESTS = 10000;

    // Time constructor
    auto start = std::chrono::high_resolution_clock::now();
    std::function<int(int)> multiply_by_two = [](const int &input) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        return input * 2;
    };
    AsyncWorkerPool<int, int> worker(multiply_by_two, 4);
    auto end = std::chrono::high_resolution_clock::now();
    std::cout << "Constructor took: " << std::chrono::duration_cast<std::chrono::microseconds>(end - start).count() << "us" << std::endl;

    // Time adding tasks
    start = std::chrono::high_resolution_clock::now();
    std::vector<std::future<int>> futures;
    futures.reserve(N_REQUESTS);
    for (int i = 0; i < N_REQUESTS; ++i) {
        futures.push_back(worker.add_task(i));
    }
    end = std::chrono::high_resolution_clock::now();
    std::cout << "Adding tasks took: " << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count() << "ms" << std::endl;
    
    // Time computing/getting results
    start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < N_REQUESTS; ++i) {
        assert(futures[i].get() == i * 2);
    }
    end = std::chrono::high_resolution_clock::now();
    std::cout << "Getting results took: " << std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count() << "ms" << std::endl;


    return 0;
}