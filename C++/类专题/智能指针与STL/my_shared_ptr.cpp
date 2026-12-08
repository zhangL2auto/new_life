#include <atomic>
#include <iostream>
#include <string>
#include <utility>
using namespace std;

// ============================================================
// 手写简化版 shared_ptr
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 my_shared_ptr.cpp -o my_shared_ptr && ./my_shared_ptr
//
// 核心只有三件事：
//   1. 一个裸指针 ptr_
//   2. 一个引用计数 count_（这里用 atomic 模拟线程安全）
//   3. 拷贝时 ++，析构时 --，减到 0 就 delete
//
// 注意：这是教学版，不含 weak_ptr、删除器、别名构造等完整功能。
// ============================================================

template <typename T>
class MySharedPtr {
public:
    explicit MySharedPtr(T* p = nullptr)
        : ptr_(p), count_(p ? new atomic<long>(1) : nullptr) {
    }

    MySharedPtr(const MySharedPtr& o)
        : ptr_(o.ptr_), count_(o.count_) {
        if (count_) {
            ++(*count_);
        }
    }

    MySharedPtr(MySharedPtr&& o) noexcept
        : ptr_(o.ptr_), count_(o.count_) {
        o.ptr_ = nullptr;
        o.count_ = nullptr;
    }

    MySharedPtr& operator=(const MySharedPtr& o) {
        if (this != &o) {
            MySharedPtr tmp(o);   // 先复制一份，保证异常安全
            swap(tmp);
        }
        return *this;
    }

    MySharedPtr& operator=(MySharedPtr&& o) noexcept {
        if (this != &o) {
            release();
            ptr_ = o.ptr_;
            count_ = o.count_;
            o.ptr_ = nullptr;
            o.count_ = nullptr;
        }
        return *this;
    }

    ~MySharedPtr() {
        release();
    }

    T* get() const { return ptr_; }

    T& operator*() const { return *ptr_; }

    T* operator->() const { return ptr_; }

    explicit operator bool() const { return ptr_ != nullptr; }

    long use_count() const { return count_ ? count_->load() : 0L; }

    void reset(T* p = nullptr) {
        MySharedPtr tmp(p);
        swap(tmp);
    }

    void swap(MySharedPtr& o) noexcept {
        std::swap(ptr_, o.ptr_);
        std::swap(count_, o.count_);
    }

private:
    void release() {
        if (count_ && --(*count_) == 0) {
            delete ptr_;
            delete count_;
        }
        ptr_ = nullptr;
        count_ = nullptr;
    }

    T* ptr_;
    atomic<long>* count_;
};

struct Tracked {
    string name;

    explicit Tracked(string n) : name(std::move(n)) {
        cout << "构造 Tracked(" << name << ")" << endl;
    }

    ~Tracked() {
        cout << "析构 Tracked(" << name << ")" << endl;
    }

    void hello() const {
        cout << "hello from " << name << endl;
    }
};

int main() {
    cout << "===== 1. 基本使用 =====" << endl;
    MySharedPtr<Tracked> p1(new Tracked("p1"));
    cout << "p1.use_count() = " << p1.use_count() << endl;
    p1->hello();

    cout << "\n===== 2. 拷贝：计数 +1 =====" << endl;
    {
        MySharedPtr<Tracked> p2 = p1;
        cout << "p1.use_count() = " << p1.use_count() << endl;
        cout << "p2.use_count() = " << p2.use_count() << endl;
    }
    cout << "离开作用域后 p1.use_count() = " << p1.use_count() << endl;

    cout << "\n===== 3. 移动：不增加计数，源指针置空 =====" << endl;
    MySharedPtr<Tracked> p3 = std::move(p1);
    cout << "p1.use_count() = " << p1.use_count() << endl;
    cout << "p3.use_count() = " << p3.use_count() << endl;
    cout << "p1 是否为空: " << (p1 ? "否" : "是") << endl;

    cout << "\n===== 4. reset：释放当前对象 =====" << endl;
    p3.reset();
    cout << "p3.use_count() = " << p3.use_count() << endl;

    cout << "\n===== 5. 最后一个 shared_ptr 析构时释放对象 =====" << endl;
    return 0;
}
