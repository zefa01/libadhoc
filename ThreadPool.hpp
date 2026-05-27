#include <iostream>
#include <vector>
#include <thread>
#include <atomic>

#include "ThreadSafeQueue.hpp"

struct ThreadPool {
    using WorkerFnT = void (*)(void *);
    explicit ThreadPool(uint const numWorkers, uint const backlog = 1024) 
        : mPoolThread{ std::thread([this] { churn(); }) }
        , mHaltSignal{ false }
        , mQueueCap{ std::min((uint)1024, backlog) }   
        , mWorkQueue{ mQueueCap } {

        auto const totalWorkers = std::min(std::thread::hardware_concurrency(), numWorkers);
        mWorkers.reserve(totalWorkers);
        for (uint i{}; i < totalWorkers; ++i)
            mWorkers.emplace_back(WorkerContext{ i });        
    }
    ~ThreadPool() {
        while (not mWorkQueue.empty())
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        mHaltSignal.store(true);
        mPoolThread.join();
    }
    bool push(WorkerFnT fn, void * arg) {
        return mWorkQueue.size() < mQueueCap 
            && mWorkQueue.enqueue(TaskContext { .fn = fn, .arg = arg });
    }
private:
    struct WorkerContext {
        uint id;
        std::thread t;
        std::atomic<bool> free;

        explicit WorkerContext(uint tid) 
            : id{ tid }
            , free{ true } 
        {}
        WorkerContext(WorkerContext && other)
            : id{ other.id }
            , t{ std::move(other.t) }
            , free{ other.free.load() }            
        {}
    };
    struct TaskContext {
        WorkerFnT fn;
        void * arg;
    };
    std::thread mPoolThread;
    std::atomic<bool> mHaltSignal;
    uint mQueueCap;
    std::vector<WorkerContext> mWorkers;
    ThreadSafeQueue<TaskContext> mWorkQueue;

    void churn() {
        while (1) {
            if (mHaltSignal.load()) {
                for (auto & w : mWorkers)
                    if (w.t.joinable())
                        w.t.join();
                break;
            }

            if (mWorkQueue.empty()) {
                std::this_thread::yield();
                continue;
            }

            for (auto & w : mWorkers) {
                if (not w.free.load())
                    continue;

                TaskContext task;
                if (not mWorkQueue.dequeue(task))
                    return;
                
                if (w.t.joinable())
                    w.t.join();

                w.free.store(false);
                w.t = std::thread{ [&](void *) {
                    task.fn(task.arg); 
                    w.free.store(true);
                }, (void *)0 };
                break;
            }
        }
    }
};