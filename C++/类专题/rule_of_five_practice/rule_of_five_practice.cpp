#include <iostream>
#include <utility>
using namespace std;

// ============================================================
// 五法则 练习：请你补全 4 个函数（拷贝构造 / 拷贝赋值 / 移动构造 / 移动赋值）
//
// 场景：Box 拥有一个堆上的 int（p_ 指向它）。
// 目标：让下面 4 个测试都输出正确数值，且程序不崩溃。
//
// 提示（每个函数只需 1~2 行）：
//   拷贝构造：p_ = new int(*o.p_);           // 另 new 一个，复制值
//   拷贝赋值：if(this!=&o){ delete p_; p_ = new int(*o.p_); }
//   移动构造：p_ = o.p_; o.p_ = nullptr;     // 拿指针 + 对方置空
//   移动赋值：if(this!=&o){ delete p_; p_ = o.p_; o.p_ = nullptr; }
//
// 当前是"空壳"（p_ 置 nullptr），所以直接运行会输出 -1 / 0（错误值），
// 填完后应输出正确数值。
// ============================================================

class Box {
    int* p_;
public:
    Box(int v) : p_(new int(v)) { cout << "  构造 *p_=" << *p_ << endl; }

    ~Box() { delete p_; cout << "  析构" << endl; }

    // ---- TODO 1：拷贝构造 ----
    Box(const Box& o) : p_(nullptr) {
        // 在这里写（提示：p_ = new int(*o.p_);）
    }

    // ---- TODO 2：拷贝赋值 ----
    Box& operator=(const Box& o) {
        // 在这里写（记得先 if (this != &o)）
        return *this;
    }

    // ---- TODO 3：移动构造 ----
    Box(Box&& o) noexcept : p_(nullptr) {
        // 在这里写（提示：p_ = o.p_; o.p_ = nullptr;）
    }

    // ---- TODO 4：移动赋值 ----
    Box& operator=(Box&& o) noexcept {
        // 在这里写
        return *this;
    }

    int value() const { return p_ ? *p_ : -1; }
};

int main() {
    cout << "===== 测试 1：拷贝构造 =====" << endl;
    {
        Box a(10);
        Box b = a;                          // 应触发「拷贝构造」
        cout << "  b.value()=" << b.value() << "（应为 10）" << endl;
    }

    cout << "\n===== 测试 2：拷贝赋值 =====" << endl;
    {
        Box a(20);
        Box c(0);
        c = a;                              // 应触发「拷贝赋值」
        cout << "  c.value()=" << c.value() << "（应为 20）" << endl;
    }

    cout << "\n===== 测试 3：移动构造 =====" << endl;
    {
        Box a(30);
        Box d = std::move(a);               // 应触发「移动构造」
        cout << "  d.value()=" << d.value() << "（应为 30）" << endl;
    }

    cout << "\n===== 测试 4：移动赋值 =====" << endl;
    {
        Box a(40);
        Box e(0);
        e = std::move(a);                   // 应触发「移动赋值」
        cout << "  e.value()=" << e.value() << "（应为 40）" << endl;
    }

    cout << "\n如果 4 个数值都正确、且没崩溃，说明你写对了！" << endl;
    return 0;
}
