#include <iostream>
#include <vector>
#include <map>
#include <unordered_map>
#include <algorithm>
#include <windows.h>
using namespace std;

// ============================================================
// STL 最简教程
// 编译运行（先 cd 到本目录）：
//   g++ -std=c++17 stl_tutorial.cpp -o stl.exe && ./stl.exe
//
// 一句话：STL = 标准模板库，提供现成的容器 + 算法，别自己造轮子。
//   vector        = 动态数组（连续内存，随机访问快）
//   map           = 有序键值对（红黑树，按键自动排序）
//   unordered_map = 无序键值对（哈希表，查找 O(1)）
//   sort/find     = 算法，配合容器和 lambda 使用
// ============================================================

int main() {
    SetConsoleOutputCP(CP_UTF8);

    // [1] vector 基本操作 + 两种遍历
    cout << "[1] vector 基本操作" << endl;
    vector<int> v = {3, 1, 4, 1, 5};
    v.push_back(9);                          // 尾部加元素
    cout << "  size = " << v.size() << endl;

    cout << "  范围for遍历: ";
    for (int x : v) cout << x << " ";
    cout << endl;

    cout << "  迭代器遍历: ";
    for (auto it = v.begin(); it != v.end(); ++it)
        cout << *it << " ";
    cout << endl;

    // [2] reserve vs resize
    cout << "\n[2] reserve vs resize 的区别" << endl;
    vector<int> r;
    r.reserve(10);   // 只改「容量」capacity，size 不变
    cout << "  reserve(10) 后: size=" << r.size()
         << ", capacity=" << r.capacity() << endl;
    r.resize(5);     // 改「大小」size，多出的位置默认填 0
    cout << "  resize(5) 后 : size=" << r.size()
         << ", capacity=" << r.capacity() << endl;

    // [3] sort + lambda 排序
    cout << "\n[3] sort + lambda 排序" << endl;
    vector<int> s = {3, 1, 4, 1, 5, 9, 2, 6};
    sort(s.begin(), s.end());                // 默认升序
    cout << "  升序: ";
    for (int x : s) cout << x << " ";
    cout << endl;

    sort(s.begin(), s.end(), [](int a, int b) { return a > b; });  // lambda 降序
    cout << "  降序: ";
    for (int x : s) cout << x << " ";
    cout << endl;

    // [4] map vs unordered_map：顺序对比
    cout << "\n[4] map vs unordered_map" << endl;
    map<string, int> m;
    m["banana"] = 2; m["apple"] = 1; m["cherry"] = 3;
    cout << "  map（有序，按键排序）: ";
    for (auto& kv : m) cout << kv.first << "=" << kv.second << " ";
    cout << endl;

    unordered_map<string, int> um;
    um["banana"] = 2; um["apple"] = 1; um["cherry"] = 3;
    cout << "  unordered_map（无序，哈希）: ";
    for (auto& kv : um) cout << kv.first << "=" << kv.second << " ";
    cout << endl;

    // [5] find 判断键是否存在（避免 operator[] 误插入）
    cout << "\n[5] find 判断键是否存在" << endl;
    cout << "  当前 map size = " << m.size() << endl;

    if (m.find("apple") != m.end()) {
        cout << "  apple 存在，值 = " << m["apple"] << endl;
    }
    if (m.find("durian") == m.end()) {
        cout << "  durian 不存在（find 不会插入任何东西）" << endl;
    }
    cout << "  用 find 检查后 size 仍 = " << m.size() << "（没被污染）" << endl;

    // 反面示范：operator[] 会「悄悄插入默认值」
    map<string, int> m2 = m;                 // 复制一份
    if (m2["durian"] == 0) {}                // 只是想检查，却插入了 durian=0
    cout << "  反面：用 m2[\"durian\"] 检查后，size 变成 "
         << m2.size() << "（被误插入）" << endl;

    return 0;
}
