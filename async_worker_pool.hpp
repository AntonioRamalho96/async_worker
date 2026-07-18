/*
MIT License

Copyright (c) 2023 AntonioRamalho96

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#include <atomic>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

/**
 * @brief Thread pool that executes work items asynchronously.
 *
 * @tparam O The output type produced by each task.
 * @tparam I The input type passed to each task handler.
 *
 * Each worker consumes values of type I, runs the provided function,
 * and produces results of type O.
 */
template<typename O, typename I>
class AsyncWorkerPool {
public:

    struct Task
    {
        Task(const I& input) : input{input} {}
        inline std::future<O> get_future() { return promise.get_future(); }
        inline void set_value(const O& value) { promise.set_value(value); }
        inline I get_input() const { return input; }
    private:
        I input;
        std::promise<O> promise;
    };

    /**
     * @brief Construct a new Async Worker Pool object
     * 
     * @param fn functions that the workers will execute for each task
     * @param n_workers number of threads processing requests
     */
    AsyncWorkerPool(const std::function<O (const I&)> &fn, int n_workers = 1) : m_fn{fn}
    {
        for (int i = 0; i < n_workers; ++i)
            m_worker_threads.emplace_back([this]() { this->work(); });
    }

    ~AsyncWorkerPool()
    {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_stop = true;
        }
        m_cv.notify_all();
        for (auto& thread : m_worker_threads)
        {
            thread.join();
        }
    }

    /**
     * @brief Add a task to the worker pool
     * 
     * @param input input arguments for the task
     * @return std::future<O> future for the result
     */
    std::future<O> add_task(const I& input)
    {
        Task t{input};
        std::future<O> future = t.get_future();
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_task_queue.emplace(std::move(t));
        }
        m_cv.notify_one();
        return future;
    }

private:
    // Synchronisation
    std::mutex m_mutex{};
    std::condition_variable m_cv{};
    std::atomic<bool> m_stop{false};
    
    // Queue of tasks
    std::queue<Task> m_task_queue{};

    // Function to process tasks
    std::function<O (const I&)> m_fn;

    // Threads that actually execute the work
    std::vector<std::thread> m_worker_threads{};

    // Thread cycle, processing tasks until stopped
    void work()
    {
        while(!m_stop)
        {
            // Wait for a task to be available or process to be stopped
            std::unique_lock<std::mutex> lock(m_mutex);
            m_cv.wait(lock, [this]() { return !m_task_queue.empty() || m_stop; });

            // If there is an indication to stop, we exit the loop immediately
            if(m_stop) break;

            // Get the task from the queue and unlock other workers
            Task t = std::move(m_task_queue.front()); // Move is safe because it is immediately removed from the queue
            m_task_queue.pop();
            lock.unlock();
            
            // Actually execute the task as set the value in the promise
            t.set_value(m_fn(t.get_input()));
        }
    }

};