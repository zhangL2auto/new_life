#include <iostream>
#include <utility>
#include <windows.h>
using namespace std;

// ============================================================
// 五法则 最简教程（只管 1 个 int 的版本）
// 编译运行（先 cd 到本目录）：
//   g++ -std=c++17 rule_of_five_tutorial.cpp -o tutorial.exe && ./tutorial.exe
//
// 一句话：Box 拥有一个堆上的 int（p_ 指向它）。
//   构造     = 申请这块内存
//   析构     = 释放这块内存
//   拷贝     = 另 new 一块，把值复制过来
//   移动     = 直接把指针递过去（不 new）
// ============================================================

// ---------- 反面教材：只写 构造 + 析构 ----------
class BadBox {
public:
    int* p;
    BadBox(int v) : p(new int(v)) {}
    ~BadBox() { delete p; }
    // 没写拷贝 -> 编译器默认只抄指针（浅拷贝）
};

class BadBox2 {
public:
    int * p;

    BadBox2(int v) : p(new int(v)) {}
    ~BadBox2() { delete p;}
};

void demo_bad2() {
    BadBox2 a(10);
    BadBox2 b = a;
    cout << 'a.p 地址 = ' << (void*)a.p << endl;
}

void demo_bad() {
    cout << "===== 反面教材：浅拷贝会怎样 =====" << endl;
    BadBox a(10);
    BadBox b = a;                     // 默认浅拷贝：b.p 和 a.p 是同一个地址
    cout << "a.p 地址 = " << (void*)a.p << endl;
    cout << "b.p 地址 = " << (void*)b.p << endl;
    cout << "b.p 地址2 = " << b.p << endl;
    cout << "b.p 的值 = " << *b.p << endl;
    cout << "两者相同？ " << (a.p == b.p ? "是（危险！会 double free）" : "否") << endl;
    cout << "若就这样结束：a 和 b 都 delete 同一块 -> 崩溃" << endl;
    b.p = nullptr;   // 仅演示用：让 b 不 delete，避免真崩溃
}

class RightBox2 {
public:
    int * p;

    RightBox2(int v) : p(new int(v)) {}
    ~RightBox2() { delete p;}
    RightBox2(const RightBox2& o) : p(o.p? new int(*o.p) : nullptr) {}
    RightBox2& operator=(const RightBox2& o){
        if (this != &o){
            delete p;
            p = o.p? new int(*o.p) : nullptr;
        }
        return *this;
    }
    RightBox2(RightBox2&& o) noexcept : p(o.p){
        o.p = nullptr;
    }

    RightBox2& operator= (RightBox2&& o) noexcept {
        if (this != &o){
            delete p;
            p = o.p;
            p = nullptr;
        }
        return *this;
    }
};
// ---------- 正确做法：五法则完整版 ----------
class Box {
    int* p_;
public:
    // 1) 构造：申请一个 int
    Box(int v) : p_(new int(v)) {
        cout << "  构造 *p_=" << *p_ << endl;
    }

    // 2) 析构：释放
    ~Box() {
        delete p_;
        cout << "  析构" << endl;
    }

    // 3) 拷贝构造：别人有 int，我 new 一个新的，把值复制过来（深拷贝）
    Box(const Box& o) : p_(o.p_ ? new int(*o.p_) : nullptr) {
        cout << "  拷贝构造" << endl;
    }

    // 4) 拷贝赋值：先删自己的旧 int，再 new 一个新的复制对方
    Box& operator=(const Box& o) {
        if (this != &o) {           // 防止 a = a 先把自己删了
            delete p_;              // 先删自己的旧
            p_ = o.p_ ? new int(*o.p_) : nullptr;   // 再照对方新建一个
        }
        cout << "  拷贝赋值" << endl;
        return *this;
    }

    // 5) 移动构造：直接拿走对方的指针，对方置空（偷，不 new）
    Box(Box&& o) noexcept : p_(o.p_) {
        o.p_ = nullptr;             // 原主人放弃
        cout << "  移动构造" << endl;
    }

    // 6) 移动赋值：先删自己的旧，再拿走对方指针
    Box& operator=(Box&& o) noexcept {
        if (this != &o) {
            delete p_;             // 先拆自己的旧房
            p_ = o.p_;             // 再拿对方的
            o.p_ = nullptr;
        }
        cout << "  移动赋值" << endl;
        return *this;
    }

    int value() const { return p_ ? *p_ : -1; }
};

int main() {
    SetConsoleOutputCP(CP_UTF8);
    demo_bad();

    cout << "\n===== 正确做法：五法则 =====" << endl;

    cout << "[1] 拷贝构造：Box b = a;" << endl;
    Box a(10);
    Box b = a;
    cout << "    b.value()=" << b.value() << " (应为 10)" << endl;

    cout << "\n[2] 拷贝赋值：c = a;" << endl;
    Box c(0);
    c = a;
    cout << "    c.value()=" << c.value() << " (应为 10)" << endl;

    cout << "\n[3] 移动构造：Box d = std::move(a);" << endl;
    Box d = std::move(a);
    cout << "    d.value()=" << d.value() << " (应为 10)" << endl;
    cout << "    a.value()=" << a.value() << " (应为 -1，表示已被掏空)" << endl;

    cout << "\n[4] 移动赋值：e = std::move(b);" << endl;
    Box e(0);
    e = std::move(b);
    cout << "    e.value()=" << e.value() << " (应为 10)" << endl;

    cout << "\n===== 作用域结束，依次析构（不会崩溃）=====" << endl;
    return 0;
}
