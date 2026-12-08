#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <queue>
using namespace std;

// 主题6：thread、mutex、condition_variable、atomic
mutex mtx;
int counter = 0;

void add(int n) {
    for (int i = 0; i < n; ++i) {
        lock_guard<mutex> lg(mtx);   // RAII 锁，作用域结束自动解锁
        ++counter;
    }
}

int main() {
    // 1) mutex 保护临界区
    thread t1(add, 100000), t2(add, 100000);
    t1.join();
    t2.join();
    cout << "counter=" << counter << endl;   // 200000，不加锁会得到错误值

    // 2) atomic 无锁原子操作（简单场景更高效）
    atomic<int> ac{0};
    auto f = [&] {
        for (int i = 0; i < 100000; ++i) ++ac;
    };
    thread t3(f), t4(f);
    t3.join();
    t4.join();
    cout << "atomic=" << ac << endl;         // 200000

    // 3) condition_variable 生产者-消费者
    mutex m;
    condition_variable cv;
    queue<int> q;
    bool done = false;

    thread producer([&] {
        for (int i = 1; i <= 3; ++i) {
            {
                lock_guard<mutex> lg(m);
                q.push(i);
            }
            cv.notify_one();                 // 通知消费者
        }
        {
            lock_guard<mutex> lg(m);         // 写 done 也要加锁，避免数据竞争
            done = true;
        }
        cv.notify_one();
    });

    thread consumer([&] {
        while (true) {
            unique_lock<mutex> ul(m);
            cv.wait(ul, [&] { return !q.empty() || done; });  // 谓词防虚假唤醒
            while (!q.empty()) {
                cout << "consume " << q.front() << endl;
                q.pop();
            }
            if (done) break;
        }
    });

    producer.join();
    consumer.join();

    return 0;
}
