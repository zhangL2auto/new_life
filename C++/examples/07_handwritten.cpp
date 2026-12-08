#include <iostream>
#include <algorithm>
#include <atomic>
using namespace std;

// 主题7：高频手写题（单例、简化 shared_ptr、快排）

// 1) 单例：C++11 局部 static 初始化线程安全（懒汉）
class Singleton {
public:
    static Singleton& get() {
        static Singleton inst;   // 第一次调用时构造，且线程安全
        return inst;
    }
    Singleton(const Singleton&) = delete;
    Singleton& operator=(const Singleton&) = delete;
private:
    Singleton() { cout << "Singleton created" << endl; }
};

// 2) 简化 shared_ptr（核心：指针 + 引用计数）
template <typename T>
class MySharedPtr {
    T* ptr_;
    atomic<int>* cnt_;
public:
    explicit MySharedPtr(T* p = nullptr)
        : ptr_(p), cnt_(p ? new atomic<int>(1) : nullptr) {}

    MySharedPtr(const MySharedPtr& o)
        : ptr_(o.ptr_), cnt_(o.cnt_) {
        if (cnt_) ++(*cnt_);
    }

    MySharedPtr& operator=(MySharedPtr o) {   // 拷贝交换惯用法
        swap(ptr_, o.ptr_);
        swap(cnt_, o.cnt_);
        return *this;
    }

    ~MySharedPtr() { release(); }

    T* operator->() const { return ptr_; }
    T& operator*() const { return *ptr_; }
    int use_count() const { return cnt_ ? int(*cnt_) : 0; }

private:
    void release() {
        if (cnt_ && --(*cnt_) == 0) {
            delete ptr_;
            delete cnt_;
        }
    }
};

// 3) 快排（原地分治）
int partitionArr(int a[], int l, int r) {
    int pivot = a[r];
    int i = l - 1;
    for (int j = l; j < r; ++j)
        if (a[j] < pivot)
            swap(a[++i], a[j]);
    swap(a[i + 1], a[r]);
    return i + 1;
}

void quickSort(int a[], int l, int r) {
    if (l < r) {
        int p = partitionArr(a, l, r);
        quickSort(a, l, p - 1);
        quickSort(a, p + 1, r);
    }
}

int main() {
    // 单例
    Singleton::get();
    Singleton::get();   // 只构造一次

    // shared_ptr
    MySharedPtr<int> p1(new int(10));
    MySharedPtr<int> p2 = p1;
    cout << "*p1=" << *p1 << " use_count=" << p1.use_count() << endl;  // 2

    // 快排
    int a[] = {3, 1, 4, 1, 5, 9, 2, 6};
    quickSort(a, 0, 7);
    for (int x : a) cout << x << " ";
    cout << endl;

    return 0;
}
