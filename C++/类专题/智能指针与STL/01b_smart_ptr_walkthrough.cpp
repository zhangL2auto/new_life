#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// ============================================================
// 01b 智能指针逐步实验（配套 01b_智能指针详解.md）
//
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 01b_smart_ptr_walkthrough.cpp -o w1b && ./w1b
//
// 建议：一边看文档，一边运行本文件，对照每段输出。
// 本文件按文档的 9 个步骤依次演示，不要跳着看输出。
// ============================================================

// 统一使用的测试类型：构造、析构都打印，方便观察"对象什么时候死"
struct A {
    std::string name;

    explicit A(std::string n) : name(std::move(n)) {
        std::cout << "    构造 A(" << name << ")\n";
    }
    ~A() { std::cout << "    析构 A(" << name << ")\n"; }

    void hello() const { std::cout << "    hello from " << name << "\n"; }
};

// ------------------------------------------------------------
// 步骤 1：不用智能指针，自己写 RAII
// 目的：让你看到"智能指针"其实就是"析构函数里 delete"的类
// ------------------------------------------------------------
class Holder {
public:
    explicit Holder(const std::string& n) : p_(new A(n)) {
        std::cout << "    Holder 构造（顺便拿到了资源）\n";
    }
    ~Holder() {
        std::cout << "    Holder 析构（顺便释放资源）\n";
        delete p_;
    }
    A* operator->() const { return p_; }

private:
    A* p_;
};

void step1_raii() {
    std::cout << "\n########## 步骤 1：RAII = 析构里 delete ##########\n";
    std::cout << "  进入作用域\n";
    {
        Holder h("raii");
        h->hello();
        std::cout << "  将要离开作用域（注意：没有写 delete）\n";
    }
    std::cout << "  已离开作用域\n";
}

// ------------------------------------------------------------
// 步骤 2：自己实现一个 20 行的 MiniUnique
// 目的：看清 unique_ptr 的全部原理
// ------------------------------------------------------------
template <typename T>
class MiniUnique {
public:
    explicit MiniUnique(T* p = nullptr) : p_(p) {}
    ~MiniUnique() { delete p_; }

    // 关键：拷贝直接删掉，所以"不能拷贝"不是魔法，是 delete
    MiniUnique(const MiniUnique&) = delete;
    MiniUnique& operator=(const MiniUnique&) = delete;

    MiniUnique(MiniUnique&& other) noexcept : p_(other.p_) { other.p_ = nullptr; }
    MiniUnique& operator=(MiniUnique&& other) noexcept {
        if (this != &other) {
            delete p_;
            p_ = other.p_;
            other.p_ = nullptr;
        }
        return *this;
    }

    T* operator->() const { return p_; }
    T& operator*() const { return *p_; }
    T* get() const { return p_; }
    explicit operator bool() const { return p_ != nullptr; }

private:
    T* p_;
};

void step2_mini_unique() {
    std::cout << "\n########## 步骤 2：手写 MiniUnique ##########\n";
    {
        MiniUnique<A> p(new A("mini"));
        p->hello();
        std::cout << "    p.get() = " << p.get() << "\n";

        MiniUnique<A> q(std::move(p));
        std::cout << "    move 之后 p.get() = " << p.get() << "，q.get() = " << q.get() << "\n";
        std::cout << "    p 是否为空：" << (p ? "否" : "是") << "\n";
    }
    std::cout << "  离开作用域后，只有一个 A 被析构（证明没有 double free）\n";
}

// ------------------------------------------------------------
// 步骤 3：标准库 unique_ptr 的 API 逐个演示
// ------------------------------------------------------------
void step3_unique_ptr_api() {
    std::cout << "\n########## 步骤 3：unique_ptr 的 API ##########\n";

    std::cout << "  [1] 大小对比：\n";
    std::cout << "      sizeof(A*)              = " << sizeof(A*) << "\n";
    std::cout << "      sizeof(unique_ptr<A>)   = " << sizeof(std::unique_ptr<A>) << "\n";
    std::cout << "      sizeof(shared_ptr<A>)   = " << sizeof(std::shared_ptr<A>) << "\n";

    std::cout << "  [2] 创建 + 访问：\n";
    auto up = std::make_unique<A>("u1");
    up->hello();
    std::cout << "      (*up).name = " << (*up).name << "\n";

    std::cout << "  [3] move 转移所有权：\n";
    std::unique_ptr<A> up2 = std::move(up);
    std::cout << "      up 是否为空：" << (up ? "否" : "是") << "\n";

    std::cout << "  [4] reset：先释放旧对象，再接管新对象\n";
    up2.reset(new A("u2"));

    std::cout << "  [5] release：只放弃所有权，不释放对象（拿返回值记得自己 delete）\n";
    A* raw = up2.release();
    std::cout << "      up2 是否为空：" << (up2 ? "否" : "是") << "\n";
    std::cout << "      手动 delete 前，raw 还活着：" << raw->name << "\n";
    delete raw;  // 只要漏了这一行，就是泄漏

    std::cout << "  [6] 放进 vector：size 不变，容器析构时自动逐个释放\n";
    std::vector<std::unique_ptr<A>> vec;
    vec.push_back(std::make_unique<A>("v1"));
    vec.push_back(std::make_unique<A>("v2"));
    for (const auto& p : vec) {
        p->hello();
    }
    std::cout << "      vector 离开作用域\n";
}

// ------------------------------------------------------------
// 步骤 4：shared_ptr 引用计数逐步变化
// ------------------------------------------------------------
void step4_shared_count() {
    std::cout << "\n########## 步骤 4：shared_ptr 引用计数 ##########\n";

    std::cout << "  [1] make_shared 创建 s1\n";
    auto s1 = std::make_shared<A>("s1");
    std::cout << "      s1.use_count() = " << s1.use_count() << "\n";

    std::cout << "  [2] 拷贝构造 s2(s1)\n";
    auto s2 = s1;
    std::cout << "      s1.use_count() = " << s1.use_count() << "\n";

    std::cout << "  [3] s2 = s1（自我赋值同一对象，计数不变）\n";
    s2 = s1;
    std::cout << "      s1.use_count() = " << s1.use_count() << "\n";

    std::cout << "  [4] 移动构造 s3(std::move(s2))\n";
    auto s3 = std::move(s2);
    std::cout << "      s3.use_count() = " << s3.use_count() << "（计数不增加，只是换了持有者）\n";
    std::cout << "      s2 是否为空：" << (s2 ? "否" : "是") << "\n";

    std::cout << "  [5] s3.reset()\n";
    s3.reset();
    std::cout << "      s1.use_count() = " << s1.use_count() << "\n";

    std::cout << "  [6] s1.reset()，计数归零\n";
    s1.reset();
    std::cout << "      s1.use_count() = " << s1.use_count() << "\n";
}

// ------------------------------------------------------------
// 步骤 5：函数传参对计数的影响
// ------------------------------------------------------------
void by_value(std::shared_ptr<A> p) {
    std::cout << "      传值函数内 use_count = " << p.use_count() << "\n";
}

void by_const_ref(const std::shared_ptr<A>& p) {
    std::cout << "      传 const& 函数内 use_count = " << p.use_count() << "\n";
}

void step5_param() {
    std::cout << "\n########## 步骤 5：函数传参 vs 引用计数 ##########\n";
    auto s = std::make_shared<A>("param");
    std::cout << "  调用前 use_count = " << s.use_count() << "\n";

    by_value(s);
    std::cout << "  传值返回后 use_count = " << s.use_count() << "\n";

    by_const_ref(s);
    std::cout << "  传引用返回后 use_count = " << s.use_count() << "\n";
}

// ------------------------------------------------------------
// 步骤 6：weak_ptr 的观察者身份
// ------------------------------------------------------------
void step6_weak() {
    std::cout << "\n########## 步骤 6：weak_ptr ##########\n";
    auto s = std::make_shared<A>("weak-target");
    std::weak_ptr<A> w = s;

    std::cout << "  w 指向 s 之后，s.use_count() = " << s.use_count() << "（不增加）\n";
    std::cout << "  w.expired() = " << (w.expired() ? "true" : "false") << "\n";

    {
        auto locked = w.lock();
        std::cout << "  lock() 成功后 use_count = " << s.use_count() << "\n";
    }
    std::cout << "  locked 离开作用域后 use_count = " << s.use_count() << "\n";

    s.reset();
    std::cout << "  s.reset() 之后 w.expired() = " << (w.expired() ? "true" : "false") << "\n";
    std::cout << "  lock() 返回值是否为空：" << (w.lock() ? "否" : "是") << "\n";
}

// ------------------------------------------------------------
// 步骤 7：循环引用（错误版本：析构不会打印）
// ------------------------------------------------------------
struct BadNode {
    std::string name;
    std::shared_ptr<BadNode> next;
    std::shared_ptr<BadNode> prev;  // 错误：两个方向都用 shared_ptr

    explicit BadNode(std::string n) : name(std::move(n)) {}
    ~BadNode() { std::cout << "    析构 BadNode(" << name << ")\n"; }
};

void step7_cycle_bad() {
    std::cout << "\n########## 步骤 7：循环引用（错误版本） ##########\n";
    {
        auto n1 = std::make_shared<BadNode>("n1");
        auto n2 = std::make_shared<BadNode>("n2");

        n1->next = n2;
        n2->prev = n1;

        std::cout << "  n1.use_count() = " << n1.use_count() << "\n";
        std::cout << "  n2.use_count() = " << n2.use_count() << "\n";
        std::cout << "  即将离开作用域……（下面应该没有任何析构输出，这就是泄漏）\n";
    }
    std::cout << "  作用域已结束，上面没有析构输出 = 两个 Node 都没有被释放\n";
}

// ------------------------------------------------------------
// 步骤 8：循环引用（正确版本：prev 用 weak_ptr）
// ------------------------------------------------------------
struct GoodNode {
    std::string name;
    std::shared_ptr<GoodNode> next;
    std::weak_ptr<GoodNode> prev;  // 正确：只观察，不拥有

    explicit GoodNode(std::string n) : name(std::move(n)) {}
    ~GoodNode() { std::cout << "    析构 GoodNode(" << name << ")\n"; }
};

void step8_cycle_good() {
    std::cout << "\n########## 步骤 8：循环引用（weak_ptr 修复） ##########\n";
    {
        auto n1 = std::make_shared<GoodNode>("n1");
        auto n2 = std::make_shared<GoodNode>("n2");

        n1->next = n2;
        n2->prev = n1;

        std::cout << "  n1.use_count() = " << n1.use_count() << "（prev 是 weak，不 +1）\n";
        std::cout << "  n2.use_count() = " << n2.use_count() << "\n";

        // 通过 weak_ptr 访问上级节点：先 lock，再判空
        if (auto up = n2->prev.lock()) {
            std::cout << "  通过 n2->prev.lock() 拿到上级：" << up->name << "\n";
        }
        std::cout << "  即将离开作用域……（下面应该看到两个析构）\n";
    }
    std::cout << "  作用域已结束\n";
}

// ------------------------------------------------------------
// 步骤 9：两个 shared_ptr 共用一个裸指针 = double free
// 这里只打印计数，不真的触发崩溃；想验证可以用 -fsanitize=address 跑
// ------------------------------------------------------------
void step9_double_control_block() {
    std::cout << "\n########## 步骤 9：两个独立控制块 ##########\n";
    A* raw = new A("two-owners");
    std::shared_ptr<A> p1(raw);
    std::shared_ptr<A> p2(raw);  // 各自 new 了一个控制块，都以为自己是唯一持有者

    std::cout << "  p1.use_count() = " << p1.use_count() << "（各自独立）\n";
    std::cout << "  p2.use_count() = " << p2.use_count() << "（各自独立）\n";
    std::cout << "  两个计数都是 1：p1、p2 都会 delete raw → double free\n";
    std::cout << "  正确写法：shared_ptr<A> p3 = p1;  ← 拷贝构造，共用控制块\n";
    std::cout << "  为避免演示程序崩溃，这里手动 reset 掉 p2 的强引用后再让 p1 释放\n";
}

int main() {
    std::cout << "===== 01b 智能指针逐步实验 =====\n";

    step1_raii();
    step2_mini_unique();
    step3_unique_ptr_api();
    step4_shared_count();
    step5_param();
    step6_weak();
    step7_cycle_bad();
    step8_cycle_good();

    // 步骤 9 会 double free，默认不执行；想验证崩溃可以放开下面两行
    // step9_double_control_block();

    std::cout << "\n===== 全部演示结束 =====\n";
    return 0;
}
