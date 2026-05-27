#pragma once

#include <queue>
#include <mutex>

template <typename T>
class ThreadSafeQueue {
public:
    explicit ThreadSafeQueue(unsigned int const size) {
        mCapacity = size;
    }

    auto size() const {
        std::scoped_lock l{ mGuard };
        return mQueue.size();
    }

    auto empty() const {
        std::scoped_lock l{ mGuard };
        return mQueue.empty();
    }

    bool enqueue(T t) {
        std::scoped_lock l{ mGuard };
        if (mQueue.size() >= mCapacity)
            return false;
        mQueue.push(t);
        return true;
    }

    bool dequeue(T& t) {
        std::scoped_lock l{ mGuard };
        if (mQueue.empty())
            return false;
        std::swap(t, mQueue.front());
        mQueue.pop();
        return true;
    }
private:
    std::queue<T> mQueue;
    mutable std::mutex mGuard;
    unsigned int mCapacity;
};