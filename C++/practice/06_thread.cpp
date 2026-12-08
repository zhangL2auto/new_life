#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <queue>
using namespace std;

// 主题6：thread、mutex、condition_variable、atomic
// 任务：
// 1. 用 mutex + lock_guard 保护一个共享计数器，多线程累加得到正确值
// 2. 用 atomic<int> 实现无锁累加
// 3. 用 condition_variable + unique_lock 实现生产者-消费者（wait 带谓词防虚假唤醒）

int main() {
    // TODO: 在这里实现

    return 0;
}
