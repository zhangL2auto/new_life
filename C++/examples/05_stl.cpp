#include <iostream>
#include <vector>
#include <map>
#include <unordered_map>
#include <algorithm>
using namespace std;

// 主题5：STL 容器、迭代器失效、reserve/resize、sort、lambda
int main() {
    // vector
    vector<int> v = {3, 1, 4, 1, 5};
    v.push_back(9);

    // reserve 只改容量不改大小；resize 改大小
    vector<int> v2;
    v2.reserve(100);
    cout << "cap=" << v2.capacity() << " size=" << v2.size() << endl;

    // 迭代器遍历
    for (auto it = v.begin(); it != v.end(); ++it)
        cout << *it << " ";
    cout << endl;

    // sort + lambda（降序）
    sort(v.begin(), v.end(), [](int a, int b) { return a > b; });
    for (int x : v) cout << x << " ";
    cout << endl;

    // map 有序（红黑树） vs unordered_map 无序（哈希）
    map<string, int> m;
    m["b"] = 2;
    m["a"] = 1;
    cout << "map: ";
    for (auto& [k, val] : m) cout << k << "=" << val << " ";  // 有序输出 a b
    cout << endl;

    unordered_map<string, int> um;
    um["b"] = 2;
    um["a"] = 1;
    cout << "unordered_map: ";
    for (auto& [k, val] : um) cout << k << "=" << val << " ";  // 无序
    cout << endl;

    // find 判断存在，避免 operator[] 插入默认值
    if (m.find("c") == m.end()) cout << "no key c" << endl;

    return 0;
}
