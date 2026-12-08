#include <iostream>
using namespace std;

// 主题3：虚函数、vtable、纯虚函数、虚析构、override/final
class Animal {
public:
    virtual void speak() { cout << "Animal" << endl; }
    virtual ~Animal() { cout << "~Animal" << endl; }  // 基类析构必须 virtual
};

class Dog : public Animal {
public:
    void speak() override { cout << "Dog" << endl; }  // override：编译期检查
    ~Dog() override { cout << "~Dog" << endl; }
};

class Cat final : public Animal {   // final：不能被继承
public:
    void speak() override final { cout << "Cat" << endl; } // 不能再被重写
};

// 抽象类：含纯虚函数，不能实例化
class Shape {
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

int main() {
    Animal* a = new Dog;
    a->speak();    // Dog：动态绑定，通过 vtable
    delete a;      // 先 ~Dog 再 ~Animal（若析构非虚，则只调 ~Animal，Dog 资源泄漏）

    Circle c(2.0);
    Shape* s = &c;
    cout << "area=" << s->area() << endl;   // 多态

    return 0;
}
