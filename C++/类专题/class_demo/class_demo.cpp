#include <iostream>
#include <string>
#include <cstring>
#include <utility>
#include <memory>
#include <vector>
#include <list>
#include <deque>
#include <stack>
#include <queue>
#include <map>
#include <unordered_map>
#include <algorithm>
#include <mutex>
#include <thread>
#include <atomic>
#include <condition_variable>
using namespace std;

// ============================================================
// C++ 类：从基础到进阶 完整示例（16 章）
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 class_demo.cpp -o class_demo.exe && ./class_demo.exe
//   （用 g++ 也行；Xcode 里直接 Cmd+Shift+B / F5）
// 按章节边看输出边学，配合《类知识点.md》
// ============================================================

// ===== 第1章：类的基本语法 & 访问控制 =====
class Student {
private:          // 私有：只有类内部能访问（class 默认就是 private）
    string name_;
    int age_;

public:           // 公有：外部都能访问
    void setName(const string& n) { name_ = n; }   // 成员函数
    void setAge(int a) { age_ = a; }

    void print() const {   // const 成员函数：承诺不改成员
        cout << "  Student: name=" << name_ << ", age=" << age_ << endl;
    }

protected:        // 受保护：类内部 + 派生类能访问，外部不能
    int id_ = 0;
};

// struct：默认 public，适合当"数据打包"
struct Point {
    int x;   // 默认 public
    int y;
};

// ===== 第2章：构造函数 =====
class Box {
public:
    int w, h;

    Box() : w(0), h(0) {                          // 默认构造
        cout << "  Box() 默认构造" << endl;
    }

    Box(int ww, int hh) : w(ww), h(hh) {          // 带参构造 + 初始化列表
        cout << "  Box(int,int) 带参构造" << endl;
    }

    Box(int a) : Box(a, a) {                      // 委托构造（调用上面的）
        cout << "  Box(int) 委托构造" << endl;
    }
};

// explicit：禁止隐式转换
class Money {
public:
    int yuan;
    explicit Money(int y) : yuan(y) {}   // 加 explicit 后 Money m = 100; 会报错
};

// ===== 第3章：析构函数 + RAII =====
class Resource {
    int* p_;
public:
    Resource(int val) : p_(new int(val)) { cout << "  Resource 构造" << endl; }
    ~Resource() {                          // 析构：自动释放资源
        delete p_;
        cout << "  Resource 析构（释放内存）" << endl;
    }
    int get() const { return *p_; }
};

// ===== 第4章：五法则（拷贝/移动） =====
class Buffer {
    size_t size_;
    char* data_;
public:
    Buffer(size_t n = 0) : size_(n), data_(n ? new char[n] : nullptr) {
        cout << "  Buffer 构造" << endl;
    }
    ~Buffer() { delete[] data_; cout << "  Buffer 析构" << endl; }

    Buffer(const Buffer& o)                        // 拷贝构造（深拷贝）
        : size_(o.size_), data_(o.size_ ? new char[o.size_] : nullptr) {
        if (data_) memcpy(data_, o.data_, size_);
        cout << "  Buffer 拷贝构造" << endl;
    }
    Buffer& operator=(const Buffer& o) {           // 拷贝赋值
        if (this != &o) {
            char* tmp = o.size_ ? new char[o.size_] : nullptr;
            if (tmp) memcpy(tmp, o.data_, o.size_);
            delete[] data_;
            data_ = tmp; size_ = o.size_;
        }
        cout << "  Buffer 拷贝赋值" << endl;
        return *this;
    }
    Buffer(Buffer&& o) noexcept                    // 移动构造
        : size_(o.size_), data_(o.data_) {
        o.size_ = 0; o.data_ = nullptr;
        cout << "  Buffer 移动构造" << endl;
    }
    Buffer& operator=(Buffer&& o) noexcept {       // 移动赋值
        if (this != &o) {
            delete[] data_;
            data_ = o.data_; size_ = o.size_;
            o.data_ = nullptr; o.size_ = 0;
        }
        cout << "  Buffer 移动赋值" << endl;
        return *this;
    }
};

// ===== 第5章：const 成员函数 & mutable =====
class Counter {
    int value_ = 0;
    mutable int cache_ = 0;   // mutable：即使 const 函数也能改
public:
    void add(int n) { value_ += n; }
    int get() const {         // const 成员函数：可被 const 对象调用
        cache_ = value_ * 2;  // 允许，因为 cache_ 是 mutable
        return value_;
    }
};

// ===== 第6章：static 成员 =====
class Car {
public:
    static int total;         // 静态成员变量（声明）
    string model;
    Car(const string& m) : model(m) { ++total; }
    ~Car() { --total; }

    static void showTotal() { // 静态成员函数：只能访问静态成员
        cout << "  total cars = " << total << endl;
    }
};
int Car::total = 0;           // 静态成员变量必须在类外定义（初始化）

// ===== 第7章：this 指针 & 链式调用 =====
class Chain {
    int v_;
public:
    Chain& set(int v) { v_ = v; return *this; }   // 返回 *this 实现链式
    Chain& add(int v) { v_ += v; return *this; }
    int value() const { return v_; }
};

// ===== 第8章：友元 =====
class Secret {
    int data_ = 42;
public:
    friend void showSecret(const Secret& s);   // 友元函数：能访问私有
};
void showSecret(const Secret& s) { cout << "  secret data = " << s.data_ << endl; }

// ===== 第9章：运算符重载 =====
class Vec {
public:
    int x, y;
    Vec(int x = 0, int y = 0) : x(x), y(y) {}
    Vec operator+(const Vec& o) const {   // 重载 +
        return Vec(x + o.x, y + o.y);
    }
    bool operator==(const Vec& o) const { return x == o.x && y == o.y; }
};

// ===== 第10章：继承（构造/析构顺序） =====
class Base {
public:
    Base() { cout << "  Base 构造" << endl; }
    virtual ~Base() { cout << "  Base 析构" << endl; }   // 虚析构！
    void common() { cout << "  Base::common()" << endl; }
};

class Derived : public Base {   // public 继承
public:
    Derived() { cout << "  Derived 构造" << endl; }
    ~Derived() override { cout << "  Derived 析构" << endl; }
};

// ===== 第11章：多态（虚函数/纯虚/override/final） =====
class Animal {
public:
    virtual void speak() const { cout << "  Animal speak" << endl; }  // 虚函数
    virtual ~Animal() {}
};

class Dog : public Animal {
public:
    void speak() const override { cout << "  Dog: 汪汪" << endl; }    // override 重写
};

class Cat final : public Animal {   // final：不能被继承
public:
    void speak() const override final { cout << "  Cat: 喵喵" << endl; }
};

class Shape {                       // 抽象类（含纯虚函数）
public:
    virtual double area() const = 0;   // 纯虚函数
    virtual ~Shape() = default;
};

class Circle : public Shape {
    double r_;
public:
    explicit Circle(double r) : r_(r) {}
    double area() const override { return 3.14159 * r_ * r_; }
};

// ===== 第12章：组合（has-a） vs 继承（is-a） =====
class Engine {
public:
    void start() const { cout << "  Engine started" << endl; }
};
class Car2 {
    Engine engine_;   // 组合：Car has-a Engine
public:
    void start() const { engine_.start(); cout << "  Car2 moving" << endl; }
};

// ===== 第13章：智能指针（unique / shared / weak）=====
struct Node {
    int val;
    shared_ptr<Node> next;      // 强引用：控制生命周期
    weak_ptr<Node>   prev;      // 弱引用：不增加计数，用来打破循环
    explicit Node(int v) : val(v) { cout << "  Node(" << v << ") 构造" << endl; }
    ~Node() { cout << "  Node(" << val << ") 析构" << endl; }
};

// ===== 第15章：LRU Cache（list + unordered_map）=====
class LRUCache {
public:
    explicit LRUCache(size_t capacity) : capacity_(capacity) {}

    int get(int key) {
        auto it = pos_.find(key);
        if (it == pos_.end()) return -1;      // 未命中
        touch(it->second);                    // 命中也是"使用"，必须挪到最前
        return it->second->second;            // map 迭代器 → list 迭代器 → value
    }

    void put(int key, int value) {
        auto it = pos_.find(key);
        if (it != pos_.end()) {               // key 已存在：只更新 value
            it->second->second = value;
            touch(it->second);
            return;
        }

        items_.push_front({key, value});      // 新 key：先插
        pos_[key] = items_.begin();

        if (items_.size() > capacity_) {      // 再淘汰（先插后淘汰，capacity==0 也安全）
            auto last = prev(items_.end());
            pos_.erase(last->first);          // 先删哈希表（要用它的 key）
            items_.pop_back();                // 再删链表节点
        }
    }

    void print() const {
        cout << "  cache: ";
        for (const auto& [k, v] : items_) cout << k << "=" << v << " ";
        cout << endl;
    }

private:
    using Item = pair<int, int>;
    using Iter = list<Item>::iterator;

    void touch(Iter it) {                     // 挪到链表头，O(1) 零拷贝
        items_.splice(items_.begin(), items_, it);
    }

    size_t capacity_;
    list<Item> items_;                        // 越靠前越新
    unordered_map<int, Iter> pos_;            // key → 节点迭代器
};

int main() {
    cout << "=== 第1章 基本语法 & 访问控制 ===" << endl;
    {
        Student s;
        s.setName("张三");
        s.setAge(20);
        s.print();
        // s.name_ = "x";   // ❌ private 外部不能访问
        // s.id_ = 1;       // ❌ protected 外部不能访问
        Point p{1, 2};      // struct 成员默认 public，可直接访问
        cout << "  Point: " << p.x << ", " << p.y << endl;
    }

    cout << "\n=== 第2章 构造函数 ===" << endl;
    {
        Box b1;                 // 默认构造
        Box b2(3, 4);           // 带参构造
        Box b3(5);              // 委托构造
        Money m(100);
        // Money m2 = 100;      // ❌ explicit 禁止隐式转换
    }

    cout << "\n=== 第3章 析构 + RAII ===" << endl;
    {
        Resource r(7);
        cout << "  value = " << r.get() << endl;
    }   // 出作用域自动析构

    cout << "\n=== 第4章 五法则 ===" << endl;
    {
        Buffer a(16);
        Buffer b = a;               // 拷贝构造
        Buffer c;
        c = a;                      // 拷贝赋值
        Buffer d = std::move(a);    // 移动构造
        Buffer e;
        e = std::move(b);           // 移动赋值
    }

    cout << "\n=== 第5章 const 成员 & mutable ===" << endl;
    {
        const Counter c;   // const 对象只能调用 const 成员函数
        cout << "  get() = " << c.get() << endl;   // get 是 const，能调
        // c.add(1);       // ❌ add 不是 const，不能调
    }

    cout << "\n=== 第6章 static 成员 ===" << endl;
    {
        Car c1("BMW"), c2("Audi");
        Car::showTotal();     // 通过类名调用，无需对象
    }

    cout << "\n=== 第7章 this 指针 ===" << endl;
    {
        Chain ch;
        ch.set(1).add(2).add(3);   // 链式调用
        cout << "  value = " << ch.value() << endl;
    }

    cout << "\n=== 第8章 友元 ===" << endl;
    {
        Secret s;
        showSecret(s);   // 友元函数访问私有成员
    }

    cout << "\n=== 第9章 运算符重载 ===" << endl;
    {
        Vec a(1, 2), b(3, 4);
        Vec c = a + b;
        cout << "  a+b = (" << c.x << ", " << c.y << ")" << endl;
        cout << "  a==b ? " << (a == b) << endl;
    }

    cout << "\n=== 第10章 继承 & 构造析构顺序 ===" << endl;
    {
        Derived d;   // 先构造 Base，再构造 Derived；析构反过来
    }

    cout << "\n=== 第11章 多态 ===" << endl;
    {
        Animal* a = new Dog;
        a->speak();       // 动态绑定，输出 Dog
        delete a;         // 虚析构保证正确释放

        Circle c(2.0);
        Shape* s = &c;
        cout << "  area = " << s->area() << endl;   // 纯虚函数多态
    }

    cout << "\n=== 第12章 组合 ===" << endl;
    {
        Car2 car;
        car.start();
    }

    cout << "\n=== 第13章 智能指针 ===" << endl;
    {
        auto up = make_unique<int>(42);
        cout << "  unique_ptr 的值 = " << *up << endl;
        auto up2 = std::move(up);          // 只能转移，不能拷贝
        cout << "  move 之后原指针为空? " << (up == nullptr) << endl;

        auto sp1 = make_shared<int>(7);
        cout << "  shared_ptr 计数 = " << sp1.use_count() << endl;
        {
            auto sp2 = sp1;                // 拷贝 → 计数 +1
            cout << "  拷贝后计数 = " << sp1.use_count() << endl;
        }
        cout << "  离开作用域后计数 = " << sp1.use_count() << endl;

        weak_ptr<int> wp = sp1;            // 弱引用：不增加计数
        cout << "  weak_ptr 不影响计数 = " << sp1.use_count() << endl;
        if (auto locked = wp.lock()) {     // 提升为 shared_ptr
            cout << "  lock() 成功，值 = " << *locked << endl;
        }

        cout << "  --- 用 weak_ptr 打破循环引用 ---" << endl;
        auto a = make_shared<Node>(1);
        auto b = make_shared<Node>(2);
        a->next = b;                       // 强引用
        b->prev = a;                       // 弱引用，不会形成环
        cout << "  b 的计数 = " << b.use_count()
             << "（局部变量 1 + a->next 1，weak 不计入）" << endl;
        cout << "  即将离开作用域（应该看到两次析构）..." << endl;
    }

    cout << "\n=== 第14章 STL 容器 ===" << endl;
    {
        vector<int> v{3, 1, 4, 1, 5};
        v.push_back(9);
        cout << "  vector: ";
        for (int x : v) cout << x << " ";
        cout << "(size=" << v.size() << ", capacity=" << v.capacity() << ")" << endl;

        sort(v.begin(), v.end());
        cout << "  sort 后: ";
        for (int x : v) cout << x << " ";
        cout << endl;

        // erase-remove 惯用法：remove 只搬不移除，erase 才真的删
        v.erase(remove_if(v.begin(), v.end(), [](int x) { return x % 2 == 0; }), v.end());
        cout << "  去掉偶数后: ";
        for (int x : v) cout << x << " ";
        cout << endl;

        list<int> l{1, 2, 3};
        l.push_front(0);
        auto it = next(l.begin(), 2);
        l.splice(l.begin(), l, it);        // O(1) 把节点搬到最前
        cout << "  list splice 后: ";
        for (int x : l) cout << x << " ";
        cout << endl;

        deque<int> d{2, 3};
        d.push_front(1);                   // deque 两头插入都是 O(1)
        d.push_back(4);
        cout << "  deque: ";
        for (int x : d) cout << x << " ";
        cout << endl;

        map<string, int> m;
        m["apple"]++;                      // ⚠️ key 不存在会先插入再自增
        m["apple"]++;
        if (m.find("banana") == m.end())
            cout << "  find(\"banana\") 未找到，且不会插入" << endl;
        cout << "  map size = " << m.size() << "，apple = " << m["apple"] << endl;

        unordered_map<string, int> um{{"a", 1}, {"b", 2}};
        cout << "  unordered_map[\"a\"] = " << um["a"] << endl;

        priority_queue<int> pq;
        for (int x : {3, 1, 4, 1, 5}) pq.push(x);
        cout << "  priority_queue 堆顶（最大值）= " << pq.top() << endl;

        queue<int> q;
        q.push(1);
        q.push(2);
        cout << "  queue 队头 = " << q.front();
        q.pop();
        cout << "，pop 之后队头 = " << q.front() << endl;

        stack<int> st;
        st.push(1);
        st.push(2);
        cout << "  stack 栈顶 = " << st.top() << endl;
    }

    cout << "\n=== 第15章 LRU Cache ===" << endl;
    {
        LRUCache c(2);
        c.put(1, 1);
        c.put(2, 2);
        cout << "  put(1,1), put(2,2)" << endl;
        c.print();

        cout << "  get(1) = " << c.get(1) << " → 1 变成最新" << endl;
        c.print();

        cout << "  put(3,3) → 容量满，淘汰最久未使用的 2" << endl;
        c.put(3, 3);
        c.print();

        cout << "  get(2) = " << c.get(2) << "（已被淘汰）" << endl;
    }

    cout << "\n=== 第16章 并发 ===" << endl;
    {
        mutex mtx;
        int counter = 0;
        vector<thread> pool;
        for (int i = 0; i < 4; ++i) {
            pool.emplace_back([&] {
                for (int k = 0; k < 1000; ++k) {
                    lock_guard<mutex> lk(mtx);   // RAII：出作用域自动解锁
                    ++counter;
                }
            });
        }
        for (auto& t : pool) t.join();
        cout << "  mutex 保护后 counter = " << counter << "（期望 4000）" << endl;

        atomic<int> ac{0};
        vector<thread> pool2;
        for (int i = 0; i < 4; ++i) {
            pool2.emplace_back([&] {
                for (int k = 0; k < 1000; ++k) ++ac;   // 原子自增，无需锁
            });
        }
        for (auto& t : pool2) t.join();
        cout << "  atomic counter = " << ac.load() << "（期望 4000）" << endl;

        cout << "  --- 条件变量：生产者-消费者 ---" << endl;
        mutex m2;
        condition_variable cv;
        queue<int> q2;
        bool done = false;

        thread producer([&] {
            for (int i = 0; i < 5; ++i) {
                {
                    lock_guard<mutex> lk(m2);
                    q2.push(i);
                }
                cv.notify_one();
            }
            {
                lock_guard<mutex> lk(m2);
                done = true;
            }
            cv.notify_one();
        });

        thread consumer([&] {
            for (;;) {
                unique_lock<mutex> lk(m2);
                cv.wait(lk, [&] { return !q2.empty() || done; });  // 带谓词，防虚假唤醒
                if (q2.empty()) break;
                int v = q2.front();
                q2.pop();
                lk.unlock();
                cout << "  消费 " << v << endl;
            }
        });

        producer.join();
        consumer.join();
    }

    return 0;
}
