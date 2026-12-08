#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>
using namespace std;

// ============================================================
// 智能指针最简教程
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 smart_pointer_tutorial.cpp -o smart_pointer_tutorial && ./smart_pointer_tutorial
//
// 一句话：
//   unique_ptr = 独占所有权，只能 move，不能 copy
//   shared_ptr = 共享所有权，引用计数归零才释放
//   weak_ptr   = 观察者，不增加引用计数，用来打破循环引用
// ============================================================

struct A {
    string name;

    explicit A(string n) : name(std::move(n)) {
        cout << "  构造 A(" << name << ")" << endl;
    }

    ~A() {
        cout << "  析构 A(" << name << ")" << endl;
    }

    void hello() const {
        cout << "  hello from " << name << endl;
    }
};

void demo_unique() {
    cout << "\n===== 1. unique_ptr：独占所有权 =====" << endl;

    unique_ptr<A> u = make_unique<A>("u");
    u->hello();

    // auto u2 = u;                 // 编译错误：unique_ptr 不能拷贝
    unique_ptr<A> u2 = std::move(u); // 只能转移所有权
    cout << "  move 后 u 是否为空: " << (u ? "否" : "是") << endl;
    u2->hello();

    cout << "  u2.reset() 会释放对象" << endl;
    u2.reset();
}

void demo_unique_container() {
    cout << "\n===== 2. unique_ptr 放进 vector =====" << endl;

    vector<unique_ptr<A>> vec;
    vec.push_back(make_unique<A>("v1"));
    vec.push_back(make_unique<A>("v2"));

    for (const auto& p : vec) {
        p->hello();
    }

    cout << "  vector 离开作用域后，元素自动释放" << endl;
}

void demo_shared() {
    cout << "\n===== 3. shared_ptr：共享所有权 =====" << endl;

    shared_ptr<A> s1 = make_shared<A>("s1");
    cout << "  s1.use_count() = " << s1.use_count() << endl;

    {
        shared_ptr<A> s2 = s1;
        cout << "  拷贝后 s1.use_count() = " << s1.use_count() << endl;
        cout << "  s2.use_count() = " << s2.use_count() << endl;
    }

    cout << "  离开作用域后 s1.use_count() = " << s1.use_count() << endl;

    cout << "  s1.reset() 后对象释放" << endl;
    s1.reset();
}

void demo_weak() {
    cout << "\n===== 4. weak_ptr：观察者 =====" << endl;

    shared_ptr<A> s = make_shared<A>("weak-target");
    weak_ptr<A> w = s;

    cout << "  s.use_count() = " << s.use_count() << "（weak 不增加计数）" << endl;
    cout << "  w.expired() = " << w.expired() << endl;

    if (auto sp = w.lock()) {
        cout << "  lock() 成功，use_count() = " << sp.use_count() << endl;
    }

    s.reset();
    cout << "  s.reset() 后 w.expired() = " << w.expired() << endl;

    if (auto sp = w.lock()) {
        cout << "  不应该走到这里" << endl;
    } else {
        cout << "  lock() 失败，对象已经释放" << endl;
    }
}

struct Node {
    string name;
    shared_ptr<Node> next;
    weak_ptr<Node> prev;   // 用 weak_ptr 打破循环，防止泄漏

    explicit Node(string n) : name(std::move(n)) {}

    ~Node() {
        cout << "  析构 Node(" << name << ")" << endl;
    }
};

void demo_cycle() {
    cout << "\n===== 5. weak_ptr 打破循环引用 =====" << endl;

    auto n1 = make_shared<Node>("n1");
    auto n2 = make_shared<Node>("n2");

    n1->next = n2;
    n2->prev = n1;

    cout << "  n1.use_count() = " << n1.use_count() << endl;
    cout << "  n2.use_count() = " << n2.use_count() << endl;
    cout << "  如果 prev 也写成 shared_ptr，两个 Node 都不会析构" << endl;
    cout << "  离开作用域后应该看到两个 Node 析构" << endl;
}

int main() {
    demo_unique();
    demo_unique_container();
    demo_shared();
    demo_weak();
    demo_cycle();
    return 0;
}
