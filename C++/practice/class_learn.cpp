/*
 * @Author: ZhangL
 * @Date: 2026-12-03 13:36:57
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2026-12-03 16:17:06
 * @Description: 
 */
#include <iostream>
using namespace std;

class Student {
public:
    string name;
    int age;
    string id;
private:
    string password;
public:
    void setName(const string& n){
        name = n;
    }
    void setAge(int a){
        age = a;
    }
protected:
    int id_ = 0;
};

struct Point {
    int x;
    int y;
};

// 构造
class Box{
    int w;
    int h;
public:
    // 默认构造函数
    Box() : w(0), h(0) {
        cout << "默认构造函数" << endl;
    }
    Box(int width, int height) : w(width), h(height) {
        cout << "带参数构造函数" << endl;
    }

    Box(int a) : Box(a, a) {
        cout << "单个参数构造函数" << endl;
    }

};
// 禁止隐式类型转换
class Yuan {
public:
    int yuan;
    explicit Yuan(int x) : yuan(x) {
        cout << "explicit 构造函数" << endl;
    }
};
// 析构函数
class Resource {
public:
    int* price;
    Resource(int p) : price(new int(p)){
        cout << "Resource 构造函数" << endl;
    }
    ~Resource(){
        delete price;
        cout << "Resource 析构函数" << endl;
    }
};

