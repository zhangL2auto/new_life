#include <iostream>
#include <cstring>
using namespace std;

// 主题2：构造/析构、深浅拷贝、拷贝/移动语义、三/五法则
class Buffer {
public:
    size_t size_;
    char* data_;

    // 构造函数
    explicit Buffer(size_t n = 0)
        : size_(n), data_(n ? new char[n] : nullptr) {
        cout << "构造 size=" << size_ << endl;
    }

    // 析构函数
    ~Buffer() {
        delete[] data_;
        cout << "析构" << endl;
    }

    // 拷贝构造（深拷贝）
    Buffer(const Buffer& o)
        : size_(o.size_), data_(o.size_ ? new char[o.size_] : nullptr) {
        if (data_) memcpy(data_, o.data_, size_);
        cout << "拷贝构造" << endl;
    }

    // 拷贝赋值（注意自赋值、异常安全）
    Buffer& operator=(const Buffer& o) {
        if (this != &o) {
            char* tmp = o.size_ ? new char[o.size_] : nullptr;
            if (tmp) memcpy(tmp, o.data_, o.size_);
            delete[] data_;
            data_ = tmp;
            size_ = o.size_;
        }
        cout << "拷贝赋值" << endl;
        return *this;
    }

    // 移动构造（偷资源，原对象置空）
    Buffer(Buffer&& o) noexcept
        : size_(o.size_), data_(o.data_) {
        o.size_ = 0;
        o.data_ = nullptr;
        cout << "移动构造" << endl;
    }

    // 移动赋值
    Buffer& operator=(Buffer&& o) noexcept {
        if (this != &o) {
            delete[] data_;
            data_ = o.data_;
            size_ = o.size_;
            o.data_ = nullptr;
            o.size_ = 0;
        }
        cout << "移动赋值" << endl;
        return *this;
    }
};

Buffer makeBuf() { return Buffer(16); }  // 触发移动（NRVO 可能优化掉）

int main() {
    Buffer b(10);              // 构造
    Buffer c = b;              // 拷贝构造（深拷贝，互不影响）
    Buffer d(std::move(b));    // 移动构造，b 被掏空
    Buffer e;
    e = makeBuf();             // 移动赋值

    return 0;                  // 依次析构
}
