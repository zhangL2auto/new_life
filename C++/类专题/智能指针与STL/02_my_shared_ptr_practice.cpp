#include <iostream>
#include <string>
#include <utility>
using namespace std;

// ============================================================
// 第 2 章练习：不看资料，手写简化版 shared_ptr
//
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 02_my_shared_ptr_practice.cpp -o p2 && ./p2
//
// 规则：先别打开 my_shared_ptr.cpp，写完再对照。
// 目标：全部 CHECK 变成 [PASS]。
//
// 必须实现：构造、拷贝构造、析构、operator*、operator->、use_count
// 加分项：  拷贝赋值、移动构造、get、reset
// ============================================================

#define CHECK(...)                                                       \
    do {                                                              \
        cout << ((__VA_ARGS__) ? "[PASS] " : "[FAIL] ") << #__VA_ARGS__ \
             << "  (line " << __LINE__ << ")" << endl;                \
    } while (0)

// ------------------------------------------------------------
// 骨架：只给了成员变量和空函数体
// 提示：
//   1. 引用计数用 int* 还是 int* + 控制块？先用 int* 最简单。
//   2. 拷贝构造：ptr_ = other.ptr_，计数 +1。
//   3. 析构：计数 -1，减到 0 时 delete 对象和计数。
//   4. 别忘了 this 自我赋值的情况（operator=）。
// ------------------------------------------------------------
template <typename T>
class MySharedPtr {
public:
    // 题 0：默认构造
    MySharedPtr() noexcept : ptr_(nullptr), count_(nullptr) {}

    // 题 1：接管裸指针，计数初始化为 1
    explicit MySharedPtr(T* p) {
        (void)p;
        // TODO
    }

    // 题 2：拷贝构造，计数 +1
    MySharedPtr(const MySharedPtr& other) {
        (void)other;
        // TODO
    }

    // 题 3（加分）：拷贝赋值，先处理旧资源，再接管新资源
    MySharedPtr& operator=(const MySharedPtr& other) {
        (void)other;
        // TODO
        return *this;
    }

    // 题 4（加分）：移动构造，直接偷走指针，计数不变
    MySharedPtr(MySharedPtr&& other) noexcept {
        (void)other;
        // TODO
    }

    // 题 5（加分）：移动赋值
    MySharedPtr& operator=(MySharedPtr&& other) noexcept {
        (void)other;
        // TODO
        return *this;
    }

    // 题 6：析构
    ~MySharedPtr() {
        // TODO
    }

    // 题 7：解引用
    T& operator*() const {
        // TODO
        return *ptr_;
    }

    // 题 8：箭头
    T* operator->() const {
        // TODO
        return ptr_;
    }

    // 题 9：当前计数，空指针算 0
    long use_count() const {
        // TODO
        return 0;
    }

    // 题 10（加分）：get
    T* get() const {
        // TODO
        return ptr_;
    }

    // 题 11（加分）：reset，放弃当前对象，改管新指针
    void reset(T* p = nullptr) {
        (void)p;
        // TODO
    }

    explicit operator bool() const { return ptr_ != nullptr; }

private:
    T* ptr_;
    int* count_;
};

// ------------------------------------------------------------
// 测试用类型：能统计"当前存活对象数"
// ------------------------------------------------------------
struct Tracked {
    static int alive;
    int value;

    explicit Tracked(int v) : value(v) {
        ++alive;
        cout << "  Tracked(" << value << ") 构造, alive=" << alive << endl;
    }
    ~Tracked() {
        --alive;
        cout << "  Tracked(" << value << ") 析构, alive=" << alive << endl;
    }
};
int Tracked::alive = 0;

int main() {
    cout << "===== 1. 构造与 use_count =====" << endl;
    {
        MySharedPtr<Tracked> p(new Tracked(1));
        CHECK(p.use_count() == 1);
        CHECK(Tracked::alive == 1);
    }
    CHECK(Tracked::alive == 0);  // 出作用域后被释放

    cout << "\n===== 2. 拷贝构造 =====" << endl;
    {
        MySharedPtr<Tracked> p(new Tracked(2));
        MySharedPtr<Tracked> q(p);
        CHECK(p.use_count() == 2);
        CHECK(q.use_count() == 2);
        CHECK(Tracked::alive == 1);  // 只有一个对象
        CHECK(q->value == 2);
        CHECK((*q).value == 2);
    }
    CHECK(Tracked::alive == 0);  // 最后一个出作用域才释放

    cout << "\n===== 3. 拷贝赋值 =====" << endl;
    {
        MySharedPtr<Tracked> p(new Tracked(3));
        MySharedPtr<Tracked> q(new Tracked(4));
        CHECK(Tracked::alive == 2);

        q = p;  // 题 3：q 原本的 Tracked(4) 应该被释放
        CHECK(q.use_count() == 2);
        CHECK(Tracked::alive == 1);
        CHECK(q->value == 3);
    }
    CHECK(Tracked::alive == 0);

    cout << "\n===== 4. 移动（加分） =====" << endl;
    {
        MySharedPtr<Tracked> p(new Tracked(5));
        MySharedPtr<Tracked> q(std::move(p));
        CHECK(q.use_count() == 1);
        CHECK(p.use_count() == 0);
        CHECK(Tracked::alive == 1);
    }
    CHECK(Tracked::alive == 0);

    cout << "\n===== 5. reset（加分） =====" << endl;
    {
        MySharedPtr<Tracked> p(new Tracked(6));
        p.reset(new Tracked(7));
        CHECK(p.use_count() == 1);
        CHECK(p->value == 7);
        CHECK(Tracked::alive == 1);
        p.reset();
        CHECK(p.use_count() == 0);
        CHECK(Tracked::alive == 0);
    }

    cout << "\n===== 6. 自我赋值（加分） =====" << endl;
    {
        MySharedPtr<Tracked> p(new Tracked(8));
        MySharedPtr<Tracked>& ref = p;
        p = ref;
        CHECK(p.use_count() == 1);
        CHECK(Tracked::alive == 1);
    }
    CHECK(Tracked::alive == 0);

    return 0;
}
