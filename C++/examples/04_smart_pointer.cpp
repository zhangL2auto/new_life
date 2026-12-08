/*
 * @Author: ZhangL
 * @Date: 2026-12-04 16:42:53
 * @LastEditors: ZhangL
 * @LastEditTime: 2026-12-07 14:25:16
 * @FilePath: /突破/C++/examples/04_smart_pointer.cpp
 */
#include <iostream>
#include <memory>
using namespace std;

// 主题4：RAII、unique_ptr / shared_ptr / weak_ptr、循环引用
struct A {
    int v = 42;
    ~A() { cout << "~A" << endl; }
};

// 循环引用演示
struct Node {
    shared_ptr<Node> next;
    weak_ptr<Node> prev;   // 用 weak_ptr 打破循环，防止泄漏
    ~Node() { cout << "~Node" << endl; }
};

int main() {
    // unique_ptr：独占所有权，只能移动不能拷贝
    unique_ptr<A> u = make_unique<A>();
    cout << "u->v=" << u->v << endl;
    // auto u2 = u;            // 编译错误：不能拷贝
    auto u2 = std::move(u);    // 转移所有权
    cout << "after move, u is " << (u ? "not null" : "null") << endl;

    // shared_ptr：引用计数
    shared_ptr<A> s1 = make_shared<A>();
    shared_ptr<A> s2 = s1;
    cout << "use_count=" << s1.use_count() << endl;   // 2

    // weak_ptr：不增加计数，用 lock() 转 shared_ptr
    weak_ptr<A> w = s1;
    if (auto sp = w.lock()) {
        cout << "weak lock ok, use_count=" << sp.use_count() << endl;  // 3
    }

    // 循环引用：shared_ptr 相互持有会导致泄漏，weak_ptr 解决
    {
        auto n1 = make_shared<Node>();
        auto n2 = make_shared<Node>();
        n1->next = n2;
        n2->prev = n1;   // weak_ptr 不增加计数，出作用域可正常释放
    }
    cout << "scope end, nodes released" << endl;

    return 0;
}
