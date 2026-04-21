# Async C++ worker
Efficient C++ worker, to run jobs in parallel


## Usage
To use this class you just need to include the header "async_worker_pool.hpp".

You start by instantiating the worker pool. You need to provide the task that the workers will be executed, as an *std::function<output_type_t (inputs...)>*. You can also specify the number of workers. The constructor spawns the specified numbers of workers, each running in a separate thread.

You can then add tasks using the *add_task(inputs...)* method, with the inputs for the task. It will return a future with the result type.

You can then get results asynchronously, using *std::future::get()*.



```c++
#include <iostream>

#include "async_worker_pool.hpp"

int main()
{
    int NUMBER_OF_WORKERS = 4;
    std::function<int(int)> multiply_by_two = [](int in) {return in * 2;};

    // When the class is instantiated, the worker threads are launched
    // in this case 4 threads
    AsyncWorkerPool<int, int> worker(multiply_by_two, 4);
    
    // Add a couple tasks to the queue, to run asynchronously 
    std::future<int> result_1 = worker.add_task(5);
    std::future<int> result_2 = worker.add_task(7);

    // Time computing/getting results`
    std::cout << "Result 1: " << result_1.get() << std::endl; 
    std::cout << "Result 2: " << result_2.get() << std::endl;
}
```

## How it works
Each of the worker threads are started when the object is constructed and are terminated when the object is destructed.
The object has an internal queue of tasks that need to be processed. The *add_task* method adds a task to this queue and returns an std::future, which will eventually get the result of the task. 

The worker threads are basically while cycles, that keep taking tasks from the queue and executing them, sending the result to the owner of the corresponding future.

When the destructor is called, all the workers are stopped and their respective threads joined.