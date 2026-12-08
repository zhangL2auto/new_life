#include <iostream>
#include <cstring>
#include <utility>
using namespace std;

// ============================================================
// 五法则 简单版：先看"出错"，再看"正确做法"
// 编译运行（先 cd 到本目录）：
//   g++ -std=c++17 rule_of_five_simple.cpp -o rule_of_five_simple.exe && ./rule_of_five_simple.exe
// ============================================================

// ========== 反面教材：只写 构造 + 析构，不写拷贝/移动 ==========
class BadBuffer {
public:
    int* data;
    int size;
    BadBuffer(int n) : data(new int[n]), size(n) {}
    ~BadBuffer() { delete[] data; }
    // 故意不写拷贝构造/拷贝赋值/移动
    // -> 编译器自动生成默认版本，都是"浅拷贝"（只复制指针值）
};

void demo_bad() {
    cout << "===== 反面教材：浅拷贝有多危险 =====" << endl;
    BadBuffer a(10);
    BadBuffer b = a;   // 默认拷贝构造：b.data = a.data（只抄地址！）
    cout << "a.data 地址 = " << (void*)a.data << endl;
    cout << "b.data 地址 = " << (void*)b.data << endl;
    cout << "两者是同一块内存吗？ " << (a.data == b.data ? "是（危险！）" : "否") << endl;
    cout << "若就这样结束，a 和 b 都会 delete[] 同一块内存 -> double free 崩溃" << endl;
    cout << "（为了演示不崩溃，这里手动让 b 放弃这块内存）" << endl;
    b.data = nullptr;   // 仅演示用：让 b 不 delete，避免真的崩溃
}

// ========== 正确做法：五法则 ==========
class GoodBuffer {
    int* data_;
    int size_;
public:
    explicit GoodBuffer(int n = 0)
        : data_(n ? new int[n]() : nullptr), size_(n) {
        cout << "  构造 size=" << size_ << endl;
    }

    ~GoodBuffer() {
        delete[] data_;
        cout << "  析构" << endl;
    }

    // ① 拷贝构造：深拷贝（盖一栋一模一样的新房）
    GoodBuffer(const GoodBuffer& o)
        : data_(o.size_ ? new int[o.size_] : nullptr), size_(o.size_) {
        if (data_) memcpy(data_, o.data_, o.size_ * sizeof(int));
        cout << "  拷贝构造（深拷贝）" << endl;
    }

    // ② 拷贝赋值：先拆旧房，再盖新房
    GoodBuffer& operator=(const GoodBuffer& o) {
        if (this != &o) {                 // 防止自赋值 a = a
            int* tmp = o.size_ ? new int[o.size_] : nullptr;
            if (tmp) memcpy(tmp, o.data_, o.size_ * sizeof(int));
            delete[] data_;               // 拆旧房
            data_ = tmp;                  // 换成新房
            size_ = o.size_;
        }
        cout << "  拷贝赋值" << endl;
        return *this;
    }

    // ③ 移动构造：直接把钥匙给你（偷指针，不复制内容）
    GoodBuffer(GoodBuffer&& o) noexcept
        : data_(o.data_), size_(o.size_) {
        o.data_ = nullptr;                // 原主人放弃
        o.size_ = 0;
        cout << "  移动构造（偷资源）" << endl;
    }

    // ④ 移动赋值：先拆自己旧房，再接钥匙
    GoodBuffer& operator=(GoodBuffer&& o) noexcept {
        if (this != &o) {
            delete[] data_;               // 拆自己的旧房
            data_ = o.data_;              // 接钥匙
            size_ = o.size_;
            o.data_ = nullptr;
            o.size_ = 0;
        }
        cout << "  移动赋值" << endl;
        return *this;
    }

    int* data() const { return data_; }
    int size() const { return size_; }
};

int main() {
    demo_bad();

    cout << "\n===== 正确做法：五法则 =====" << endl;
    {
        cout << "[1] 构造 a(3)" << endl;
        GoodBuffer a(3);

        cout << "[2] 拷贝构造：GoodBuffer b = a;" << endl;
        GoodBuffer b = a;

        cout << "[3] 拷贝赋值：GoodBuffer c; c = a;" << endl;
        GoodBuffer c;
        c = a;

        cout << "[4] 移动构造：GoodBuffer d = std::move(a);" << endl;
        GoodBuffer d = std::move(a);

        cout << "[5] 移动赋值：GoodBuffer e; e = std::move(b);" << endl;
        GoodBuffer e;
        e = std::move(b);

        cout << "（准备离开作用域，按相反顺序依次析构）" << endl;
    }
    cout << "作用域结束，全部安全释放，无 double free" << endl;

    return 0;
}
