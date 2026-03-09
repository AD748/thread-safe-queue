#include <iostream>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>

template <typename T>
class ThreadSafeQueue {
private:
    std::queue<T> q;
    mutable std::mutex mtx;
    std::condition_variable cv;

public:
    ThreadSafeQueue() {}

    ThreadSafeQueue(const ThreadSafeQueue&) = delete;
    ThreadSafeQueue& operator=(const ThreadSafeQueue&) = delete;

    void push(T value) {
        {
            std::lock_guard<std::mutex> lock(mtx);
            q.push(std::move(value));
        }
        cv.notify_one();
    }

    T wait_and_pop() {
        std::unique_lock<std::mutex> lock(mtx);

        cv.wait(lock, [this] { return !q.empty(); });

        T value = std::move(q.front());
        q.pop();
        return value;
    }

    bool try_pop(T& value) {
        std::lock_guard<std::mutex> lock(mtx);

        if (q.empty())
            return false;

        value = std::move(q.front());
        q.pop();
        return true;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(mtx);
        return q.empty();
    }
};

ThreadSafeQueue<int> queue;

void producer(int id) {
    for (int i = 0; i < 5; i++) {
        int value = id * 100 + i;
        queue.push(value);

        std::cout << "Producer " << id << " pushed " << value << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

void consumer(int id) {
    for (int i = 0; i < 5; i++) {
        int value = queue.wait_and_pop();

        std::cout << "Consumer " << id << " popped " << value << std::endl;
    }
}

int main() {

    std::vector<std::thread> producers;
    std::vector<std::thread> consumers;

    for (int i = 0; i < 2; i++)
        producers.emplace_back(producer, i);

    for (int i = 0; i < 2; i++)
        consumers.emplace_back(consumer, i);

    for (auto& t : producers)
        t.join();

    for (auto& t : consumers)
        t.join();

    return 0;
}