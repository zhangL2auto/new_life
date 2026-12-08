#include <iostream>
using namespace std;

// 主题1：指针 vs 引用、const 位置、数组与指针
int main() {
    int a = 10;
    int* p = &a;   // 指针：可为空、可重新指向
    int& r = a;    // 引用：必须初始化、不能为空、不能重绑定（别名）

    cout << "*p=" << *p << "  r=" << r << endl;

    // const 位置含义
    const int* p1 = &a;        // 指向常量：不能改 *p1，可改 p1
    int* const p2 = &a;        // 常量指针：可改 *p2，不能改 p2
    const int* const p3 = &a;  // 都不能改
    cout << "p1=" << *p1 << " p2=" << *p2 << " p3=" << *p3 << endl;

    // 数组名退化为首元素指针
    int arr[3] = {1, 2, 3};
    int* pa = arr;             // 等价 int* pa = &arr[0]
    cout << "*(pa+1)=" << *(pa + 1) << endl;   // 2
    cout << "sizeof(arr)=" << sizeof(arr)
         << " sizeof(pa)=" << sizeof(pa) << endl; // 数组大小 vs 指针大小

    // struct 默认 public / class 默认 private
    struct S { int x; };       // 可直接访问
    S s{5};
    cout << "s.x=" << s.x << endl;

    return 0;
}
