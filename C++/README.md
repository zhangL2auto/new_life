# C++ 一天突击复习计划（面试向）

> 适用：有 C++ 基础、5 年没用、需要用一天捡起来并熟悉面试题。
> 配套文件：`面试高频题.md`（题目+答案）、`examples/`（可编译运行的示例）。

---

## 时间表（约 10 小时）

| 时间段 | 主题 | 重点内容 | 对应示例 |
|---|---|---|---|
| 09:00-10:30 | 基础语法 | 指针/引用、const 位置、内存布局、static、struct/class 区别、类型转换、sizeof | `examples/01_pointers_references.cpp` |
| 10:30-12:00 | 类与对象 | 构造/析构、初始化列表、深浅拷贝、拷贝/移动语义、三/五法则、const 成员函数 | `examples/02_class_rule_of_five.cpp` |
| 13:00-14:30 | 继承与多态 | 虚函数、vtable、纯虚函数、虚析构、override/final、菱形继承 | `examples/03_virtual_polymorphism.cpp` |
| 14:30-16:00 | 内存管理与智能指针 | new/delete vs malloc/free、RAII、unique_ptr/shared_ptr/weak_ptr、循环引用 | `examples/04_smart_pointer.cpp` |
| 16:00-17:30 | STL | vector/map/unordered_map、迭代器失效、reserve/resize、sort、lambda | `examples/05_stl.cpp` |
| 17:30-18:30 | 并发基础 | thread/mutex/condition_variable、atomic、死锁 | `examples/06_thread.cpp` |
| 18:30-19:30 | 手写高频代码题 | 单例、简化 shared_ptr、快排、字符串类 | `examples/07_handwritten.cpp` |
| 19:30-20:00 | 过一遍面试题 | 快速过 `面试高频题.md`，查漏补缺 | `面试高频题.md` |

---

## 使用方法

1. **先看计划**，按时间段逐个主题过。
2. **边看边编译运行示例**，不要只看代码。示例都带注释和输出。
3. **每个主题看完后**，去 `面试高频题.md` 里找对应题，口头作答。
4. **最后 1 小时**手写 `07_handwritten.cpp` 里的代码（不看答案）。

### 编译运行

**g++（MinGW / Linux）**
```bash
g++ -std=c++17 01_pointers_references.cpp -o 01.exe && 01.exe
g++ -std=c++17 06_thread.cpp -o 06.exe -pthread && 06.exe
```

**MSVC（Visual Studio 开发者命令行）**
```bash
cl /EHsc /std:c++17 01_pointers_references.cpp
```

其余示例同理，替换文件名即可。

---

## 每天最该记住的 10 个核心考点

1. 指针 vs 引用；`const` 在不同位置的含义
2. 构造/析构、初始化列表、**三/五法则**
3. 虚函数原理（vtable）、**基类析构必须 virtual**
4. **深拷贝 vs 浅拷贝**
5. RAII 思想、智能指针三兄弟、**循环引用**
6. `new/delete` 与 `malloc/free` 的区别
7. 右值引用与移动语义（`std::move`）
8. STL 容器选择、**迭代器失效**
9. `map`（红黑树）vs `unordered_map`（哈希）
10. C++11 新特性：`auto`、lambda、`nullptr`、`override`、`constexpr`
