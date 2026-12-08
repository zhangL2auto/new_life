#include <iostream>
#include <windows.h>
using namespace std;

// ============================================================
// 虚函数 / 多态 最简教程
// 编译运行（先 cd 到本目录）：
//   g++ -std=c++17 virtual_polymorphism_tutorial.cpp -o vp.exe && ./vp.exe
//
// 一句话：
//   虚函数   = 让「基类指针/引用」能调用到「派生类」的版本（动态绑定）。
//   虚析构   = 让 delete 基类指针时，能正确调用派生类析构（否则资源泄漏）。
//   纯虚函数 = 只声明不实现（= 0），让类变成「抽象类」（不能实例化）。
//   vtable   = 编译器为每个含虚函数的类生成一张「函数表」，运行时查表决定调谁。
// ============================================================

// ---------- 反面教材 1：不加 virtual，发生「静态绑定」 ----------
class Cat {
public:
    void speak() { cout << "  Cat::speak（基类版本，叫错了！）" << endl; }
};
class Lion : public Cat {
public:
    void speak() { cout << "  Lion::speak（派生类版本）" << endl; }
};

void demo_bad_binding() {
    cout << "===== 反面教材1：不加 virtual =====" << endl;
    Lion lion;
    Cat* p = &lion;      // 基类指针指向派生对象
    p->speak();          // 没有 virtual → 按「指针类型」调用 Cat::speak
    cout << "  想听狮子吼，却叫成了猫 → 静态绑定" << endl;
}

// ---------- 反面教材 2：没有虚析构 ----------
class Base {
public:
    Base()  { cout << "  Base 构造" << endl; }
    ~Base() { cout << "  Base 析构" << endl; }   // 非虚析构（危险）
};
class Derived : public Base {
public:
    int* data_;
    Derived() : data_(new int(10)) { cout << "  Derived 构造" << endl; }
    ~Derived() { delete data_; cout << "  Derived 析构" << endl; }
};

void demo_bad_destructor() {
    cout << "\n===== 反面教材2：没有虚析构 =====" << endl;
    Base* p = new Derived();
    delete p;   // 只调了 Base 析构，Derived 析构没被调 → data_ 泄漏！
    cout << "  注意：Derived 析构没执行，堆上的 int 泄漏了" << endl;
}

// ---------- 正确做法：虚函数 + 虚析构 ----------
class Animal {
public:
    virtual void speak() const { cout << "  Animal 发出声音" << endl; }
    virtual ~Animal() { cout << "  Animal 析构" << endl; }   // 虚析构
};

class Dog : public Animal {
public:
    void speak() const override { cout << "  Dog: 汪汪" << endl; }
    ~Dog() override { cout << "  Dog 析构" << endl; }
};

class Cat2 : public Animal {
public:
    void speak() const override { cout << "  Cat2: 喵喵" << endl; }
};

// ---------- 纯虚函数 + 抽象类 ----------
class Shape {                              // 抽象类：含纯虚函数
public:
    virtual double area() const = 0;       // 纯虚函数：= 0，不实现
    virtual ~Shape() = default;            // 虚析构
};

class Circle : public Shape {
    double r_;
public:
    Circle(double r) : r_(r) {}
    double area() const override { return 3.14159 * r_ * r_; }   // 必须实现
};

// ---------- final：禁止被继承 ----------
class FinalDog final : public Dog {        // final 类：不能再派生子类
};

int main() {
    SetConsoleOutputCP(CP_UTF8);

    demo_bad_binding();
    demo_bad_destructor();

    cout << "\n===== 正确做法：虚函数（动态绑定）=====" << endl;

    cout << "[1] 虚函数：基类指针调用派生类版本" << endl;
    Animal* a = new Dog();
    a->speak();          // 动态绑定 → 调用 Dog::speak
    delete a;            // 虚析构 → 先 Dog 析构，再 Animal 析构

    cout << "\n[2] 多态：同一个基类指针，调用不同对象的版本" << endl;
    Animal* arr[2];
    arr[0] = new Dog();
    arr[1] = new Cat2();
    arr[0]->speak();     // 汪汪
    arr[1]->speak();     // 喵喵
    delete arr[0];
    delete arr[1];

    cout << "\n[3] 纯虚函数 + 抽象类" << endl;
    // Shape s;          // ❌ 抽象类不能实例化（编译报错）
    Circle c(2.0);
    Shape* sp = &c;      // 用抽象类指针指向具体对象
    cout << "  圆面积 = " << sp->area() << "（应为 12.566）" << endl;

    cout << "\n[4] override / final 的作用" << endl;
    cout << "  Dog::speak 用 override：签名写错会编译报错（比如漏 const）" << endl;
    cout << "  FinalDog 是 final 类：不能被继承（再写 class X : FinalDog 会报错）" << endl;
    cout << "  函数也能 final：void f() const final; 禁止更深层重写" << endl;

    cout << "\n===== 作用域结束，依次析构 =====" << endl;
    return 0;
}
