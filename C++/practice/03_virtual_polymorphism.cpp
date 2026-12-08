/*
 * @Author: ZhangL
 * @Date: 2026-12-03 12:38:57
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2026-12-04 14:46:55
 * @Description: 
 */
#include <iostream>
using namespace std;

// 主题3：虚函数、vtable、纯虚函数、虚析构、override/final
// 任务：
// 1. 定义基类 Animal，有虚函数 speak() 和虚析构
// 2. 派生类 Dog 用 override 重写 speak()
// 3. 用基类指针 new Dog，调用 speak() 观察动态绑定，delete 观察析构顺序
// 4. 定义含纯虚函数的抽象类 Shape，派生类 Circle 实现 area()
// 5. 尝试用 final 修饰类/函数，验证不可被继承/重写

int main() {
    // TODO: 在这里验证
    class Animal{
    public:
        virtual void speak(){
            cout<<"Animal speak"<<endl;
        }
    };

    class Dog: public Animal{
    public:
        virtual void speak() override{
            cout<<"Dog speak"<<endl;
        }
    };

    Animal* a = new Dog();
    a->speak();
    delete a;
    Dog* d = new Dog();
    d->speak();
    delete d;
    Animal* b = new Animal();
    b->speak();
    delete b;
    return 0;
}
