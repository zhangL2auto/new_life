# 第 2 章：手写简化版 shared_ptr

> 配套脚本：[my_shared_ptr.cpp](my_shared_ptr.cpp)
>
> 一句话：`shared_ptr` 的核心 = 裸指针 + 引用计数；拷贝加一，析构减一，减到零就释放。

---

## 1. 本章目标

不看资料，能写出一个可运行的最小版本：

- 构造
- 拷贝构造
- 移动构造
- 拷贝赋值
- 移动赋值
- 析构
- `operator*`
- `operator->`
- `use_count`
- `reset`
- `get`

并保证：

- 不 double free
- 自赋值不崩溃
- 移动后源对象为空
- 最后一个 `shared_ptr` 析构时释放对象

---

## 2. 数据结构

最小版本只需要两个成员：

```cpp
template <typename T>
class MySharedPtr {
private:
    T* ptr_;               // 指向对象
    std::atomic<long>* count_;  // 指向引用计数
};
```

为什么计数要用指针？

因为多个 `MySharedPtr` 对象要共享同一个计数。如果计数是普通成员，每个对象各有一份，就无法同步。

可以把它理解成：

```text
MySharedPtr p1 ──┐
                 ├──> T 对象
MySharedPtr p2 ──┘
                 └──> 引用计数
```

---

## 3. 构造与析构

### 3.1 构造

```cpp
explicit MySharedPtr(T* p = nullptr)
    : ptr_(p), count_(p ? new std::atomic<long>(1) : nullptr) {
}
```

- 有对象：计数初始化为 1
- 空指针：计数为空

### 3.2 析构

```cpp
~MySharedPtr() {
    release();
}
```

### 3.3 release

```cpp
void release() {
    if (count_ && --(*count_) == 0) {
        delete ptr_;
        delete count_;
    }
    ptr_ = nullptr;
    count_ = nullptr;
}
```

关键点：

- 只有计数减到 0 才 `delete` 对象
- 计数也要释放
- 最后把指针置空，避免悬空

---

## 4. 拷贝构造

```cpp
MySharedPtr(const MySharedPtr& o)
    : ptr_(o.ptr_), count_(o.count_) {
    if (count_) {
        ++(*count_);
    }
}
```

拷贝表示“多一个人共享”，所以计数 +1。

---

## 5. 移动构造

```cpp
MySharedPtr(MySharedPtr&& o) noexcept
    : ptr_(o.ptr_), count_(o.count_) {
    o.ptr_ = nullptr;
    o.count_ = nullptr;
}
```

移动表示“所有权转交”，不增加计数，源对象置空。

移动后：

```cpp
p1.use_count() == 0
p1 == nullptr
```

---

## 6. 拷贝赋值

推荐用“拷贝 + swap”：

```cpp
MySharedPtr& operator=(const MySharedPtr& o) {
    if (this != &o) {
        MySharedPtr tmp(o);  // 先复制一份，计数 +1
        swap(tmp);           // 交换后 tmp 析构，释放旧资源
    }
    return *this;
}
```

好处：

- 自动处理自赋值
- 异常安全
- 逻辑简单

如果不先复制，直接释放自己再复制对方，遇到 `p = p` 就会先把自己释放掉。

---

## 7. 移动赋值

```cpp
MySharedPtr& operator=(MySharedPtr&& o) noexcept {
    if (this != &o) {
        release();           // 先释放自己
        ptr_ = o.ptr_;       // 接管对方资源
        count_ = o.count_;
        o.ptr_ = nullptr;
        o.count_ = nullptr;
    }
    return *this;
}
```

注意：

- 先判断自赋值
- 先释放自己的旧资源
- 再接管对方
- 对方置空

---

## 8. reset 与 get

```cpp
T* get() const { return ptr_; }

void reset(T* p = nullptr) {
    MySharedPtr tmp(p);
    swap(tmp);
}
```

`reset` 用临时对象交换，临时对象析构时释放旧资源，逻辑和拷贝赋值一致。

`get` 只返回裸指针，不转移所有权。

---

## 9. 引用计数与线程安全

```cpp
std::atomic<long>* count_;
```

用 `atomic<long>` 是为了让计数增减成为原子操作。

但要注意：

```text
引用计数线程安全
≠
对象本身线程安全
```

多个线程同时通过 `shared_ptr` 修改同一个对象，仍然需要互斥锁。

---

## 10. 与标准库 shared_ptr 的差距

教学版没有实现：

- `weak_ptr`
- 自定义删除器
- 别名构造
- `enable_shared_from_this`
- 完整控制块
- 异常安全细节
- 数组支持
- 分配器

所以它只用于理解原理，不要在生产代码里替代 `std::shared_ptr`。

---

## 11. 常见错误

### 11.1 两个独立 shared_ptr 管理同一个裸指针

```cpp
T* raw = new T;
MySharedPtr<T> p1(raw);
MySharedPtr<T> p2(raw);  // 两个独立计数，double free
```

正确写法：

```cpp
MySharedPtr<T> p1(new T);
MySharedPtr<T> p2 = p1;
```

### 11.2 计数用普通 int

如果计数是每个对象各一份，拷贝后两个对象计数不同步，释放时机就错了。

### 11.3 忘记释放计数

```cpp
delete ptr_;      // 只释放对象
// 忘记 delete count_;
```

计数本身也是堆上的资源，也要释放。

### 11.4 自赋值

```cpp
p = p;
```

必须先判断 `this != &o`，或者使用拷贝-swap。

---

## 12. 自测

闭卷完成：

- [ ] 写出 `MySharedPtr` 的成员变量
- [ ] 写出构造、拷贝构造、移动构造
- [ ] 写出析构和 `release`
- [ ] 写出拷贝赋值和移动赋值
- [ ] 解释为什么计数要用指针
- [ ] 解释为什么移动不增加计数
- [ ] 解释为什么拷贝赋值要先复制再交换
- [ ] 解释引用计数线程安全和对象线程安全的区别

测试用例：

```cpp
MySharedPtr<Tracked> p1(new Tracked("p1"));
auto p2 = p1;                 // use_count == 2
auto p3 = std::move(p1);      // p1 为空
p3.reset();                   // 释放对象
```

运行 `my_shared_ptr.cpp` 对照输出。
