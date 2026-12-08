#include <iostream>
#include <memory>
#include <string>
#include <vector>
using namespace std;

// ============================================================
// 第 1 章练习：智能指针基础（自己写，别对照参考答案）
//
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 01_smart_ptr_practice.cpp -o p1 && ./p1
//
// 每题都留了 TODO，写完直接运行，看输出是否和"期望输出"一致。
// 参考文档：01_智能指针基础.md
// ============================================================

#define CHECK(...)                                                       \
    do {                                                              \
        cout << ((__VA_ARGS__) ? "[PASS] " : "[FAIL] ") << #__VA_ARGS__ \
             << "  (line " << __LINE__ << ")" << endl;                \
    } while (0)

// ------------------------------------------------------------
// 题 1：RAII
// 写一个 Guard 类，构造时接管一个 int*（new 出来），析构时 delete 并打印。
// 然后在 task_raii() 里验证：即使中途 return / 抛异常，也会析构。
// ------------------------------------------------------------
class Guard {
public:
    explicit Guard(int value) {
        // TODO: new 一块 int，存 value，打印 "acquire"
    }

    ~Guard() {
        // TODO: delete 并打印 "release"
    }

    int value() const {
        // TODO: 返回管理的值
        return 0;
    }

private:
    int* p_ = nullptr;
};

void task_raii() {
    // TODO 1：正常作用域，观察 acquire / release 的顺序
    {
        Guard g(42);
        cout << "g.value() = " << g.value() << endl;
    }

    // TODO 2：提前 return 的分支函数，确认 release 仍会打印
    auto early_return = [](bool flag) {
        Guard g(7);
        if (flag) {
            return;  // 观察这里 return 后有没有 release
        }
        cout << "not returned early" << endl;
    };
    early_return(true);

    // TODO 3：抛异常，确认栈展开时也会 release
    try {
        Guard g(1);
        throw runtime_error("boom");
    } catch (const exception& e) {
        cout << "caught: " << e.what() << endl;
    }
}

// ------------------------------------------------------------
// 题 2：unique_ptr
// ------------------------------------------------------------
void task_unique_ptr() {
    // TODO a：用 make_unique 创建 unique_ptr<int>，值为 10，打印 *p
    // TODO b：把所有权 move 给另一个 unique_ptr，打印两边 get() 指针
    //        检查：move 之后原指针为空
    // TODO c：用 reset 换成新值；用 release 放弃所有权（记得手动 delete）
    // TODO d：放到容器里 vector<unique_ptr<int>>，用 push_back(move(p))

    // 验证（写完上面的代码后取消注释）：
    // unique_ptr<int> p = make_unique<int>(10);
    // cout << *p << endl;
    // unique_ptr<int> q = move(p);
    // CHECK(p == nullptr);
    // CHECK(q != nullptr && *q == 10);
}

// ------------------------------------------------------------
// 题 3：shared_ptr 与引用计数
// ------------------------------------------------------------
void task_shared_ptr() {
    // TODO a：make_shared<int>(5)，打印 use_count（应为 1）
    // TODO b：拷贝一份，打印 use_count（应为 2）
    // TODO c：函数传值时 +1，传引用时不 +1，分别观察
    // TODO d：放进 vector<shared_ptr<int>>，底层 vector 扩容会不会改变计数？
    //        思考：vector 扩容要移动 shared_ptr，move 不改变计数

    // 验证（写完上面的代码后取消注释）：
    // auto s = make_shared<int>(5);
    // CHECK(s.use_count() == 1);
    // auto t = s;
    // CHECK(s.use_count() == 2);
    // t.reset();
    // CHECK(s.use_count() == 1);
}

// ------------------------------------------------------------
// 题 4：weak_ptr 与 lock
// ------------------------------------------------------------
void task_weak_ptr() {
    // TODO a：拿一个 shared_ptr 的 weak_ptr，观察 use_count 不变
    // TODO b：lock() 成功时拿到 shared_ptr，use_count +1，出了作用域 -1
    // TODO c：原 shared_ptr reset 之后，lock() 返回空，expired() 为 true

    // 验证（写完上面的代码后取消注释）：
    // shared_ptr<int> sp = make_shared<int>(9);
    // weak_ptr<int> wp = sp;
    // CHECK(sp.use_count() == 1);
    // if (auto locked = wp.lock()) {
    //     CHECK(*locked == 9);
    // }
    // sp.reset();
    // CHECK(wp.expired());
    // CHECK(wp.lock() == nullptr);
}

// ------------------------------------------------------------
// 题 5：循环引用
// 先写"有问题的版本"（两个方向都用 shared_ptr），观察析构不打印；
// 再把其中一个方向改成 weak_ptr，观察析构正常打印。
// ------------------------------------------------------------
struct Node {
    string name;
    // TODO：先把 prev 写成 shared_ptr，运行后观察；
    //       然后改成 weak_ptr，再运行对比。
    shared_ptr<Node> prev;
    shared_ptr<Node> next;

    explicit Node(string n) : name(std::move(n)) {
        cout << "Node(" << name << ") 构造" << endl;
    }
    ~Node() { cout << "Node(" << name << ") 析构" << endl; }
};

void task_cycle() {
    // TODO：创建 a、b 互相指向，然后让 a、b 离开作用域
    //       期望输出：两个析构都打印
    auto a = make_shared<Node>("A");
    auto b = make_shared<Node>("B");

    a->next = b;
    b->prev = a;  // 这一行是循环引用的根源

    cout << "a.use_count = " << a.use_count() << endl;
    cout << "b.use_count = " << b.use_count() << endl;

    // TODO 思考题：为什么 weak_ptr 能打破循环？把答案写在下面注释里
    // 答：
}

// ------------------------------------------------------------
// 题 6（加分）：make_shared 与 shared_ptr(new T) 的区别
// 用文字回答即可：
// 1) 内存分配次数：
// 2) 异常安全：
// 3) 控制块与对象是否在同一块内存：
// ------------------------------------------------------------

int main() {
    cout << "===== 题 1：RAII =====" << endl;
    task_raii();

    cout << "\n===== 题 2：unique_ptr =====" << endl;
    task_unique_ptr();

    cout << "\n===== 题 3：shared_ptr =====" << endl;
    task_shared_ptr();

    cout << "\n===== 题 4：weak_ptr =====" << endl;
    task_weak_ptr();

    cout << "\n===== 题 5：循环引用 =====" << endl;
    task_cycle();

    return 0;
}
