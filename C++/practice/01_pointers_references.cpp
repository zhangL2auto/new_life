/*
 * @Author: ZhangL
 * @Date: 2026-12-03 12:38:53
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2026-12-03 13:08:53
 * @Description: 
 */
#include <iostream>
using namespace std;

// 主题1：指针 vs 引用、const 位置、数组与指针
// 任务：
// 1. 定义 int a=10，分别用指针 p 和引用 r 指向它，打印 *p 和 r
// 2. 写出 const int* p1、int* const p2、const int* const p3 三种，并说明各自"谁不能改"
// 3. 定义数组 int arr[3]={1,2,3}，验证数组名退化为首元素指针，打印 *(pa+1)
//    并打印 sizeof(arr) 与 sizeof(pa)，观察区别
// 4. 写一个 struct（默认 public）和一个 class（默认 private），验证默认访问权限区别

int main() {
    // TODO: 在这里实现
    int a = 10;
    int* p = &a;
    int& r = a;
    cout << *p << " " << r << endl;

    const int* p1 = &a;
    int* const p2 = &a;
    const int* const p3 = &a;
    cout << "p1: " << *p1 << ", p2: " << *p2 << ", p3: " << *p3 << endl;

    int arr[3] = {1, 2, 3};
    int* pa = arr;
    cout << *(pa + 1) << endl;
    cout << "sizeof(arr): " << sizeof(arr) << ", sizeof(pa): " << sizeof(pa) << endl;

    struct MyStruct {
        int x;
    };

    class MyClass {
        int y;
    };
    MyStruct s{11};
    // MyClass c{12};
    cout << "s.x: " << s.x << ", c.y: " << &s << endl;

    return 0;
}

