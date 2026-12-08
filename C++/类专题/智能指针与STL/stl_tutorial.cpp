#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>
#include <numeric>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

// ============================================================
// STL 最简教程
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 stl_tutorial.cpp -o stl_tutorial && ./stl_tutorial
//
// 一句话：
//   vector        = 动态数组，连续内存，随机访问快
//   map           = 有序键值对，红黑树，O(log n)
//   unordered_map = 无序键值对，哈希表，平均 O(1)
//   set           = 有序去重集合
//   sort/lambda   = 算法 + 自定义比较规则
// ============================================================

void demo_vector() {
    cout << "\n===== 1. vector 基本操作 =====" << endl;

    vector<int> v = {3, 1, 4, 1, 5};
    v.push_back(9);

    cout << "size = " << v.size() << ", capacity = " << v.capacity() << endl;
    cout << "范围 for: ";
    for (int x : v) {
        cout << x << " ";
    }
    cout << endl;

    cout << "迭代器: ";
    for (auto it = v.begin(); it != v.end(); ++it) {
        cout << *it << " ";
    }
    cout << endl;

    vector<int> r;
    r.reserve(10);
    cout << "reserve(10) 后: size = " << r.size()
         << ", capacity = " << r.capacity() << endl;

    r.resize(5);
    cout << "resize(5) 后: size = " << r.size()
         << ", capacity = " << r.capacity() << endl;
}

void demo_erase() {
    cout << "\n===== 2. 迭代器失效与 erase =====" << endl;

    vector<int> v = {1, 2, 3, 4, 5, 6};
    cout << "删除偶数前: ";
    for (int x : v) {
        cout << x << " ";
    }
    cout << endl;

    // 错误写法：erase(it) 后 it 失效，再 ++it 是未定义行为
    // for (auto it = v.begin(); it != v.end(); ++it)
    //     if (*it % 2 == 0) v.erase(it);

    for (auto it = v.begin(); it != v.end(); ) {
        if (*it % 2 == 0) {
            it = v.erase(it);   // erase 返回下一个有效迭代器
        } else {
            ++it;
        }
    }

    cout << "删除偶数后: ";
    for (int x : v) {
        cout << x << " ";
    }
    cout << endl;

    vector<int> d = {3, 1, 4, 1, 5, 9, 2, 6, 5};
    sort(d.begin(), d.end());
    d.erase(unique(d.begin(), d.end()), d.end());

    cout << "sort + unique + erase 去重后: ";
    for (int x : d) {
        cout << x << " ";
    }
    cout << endl;
}

void demo_map() {
    cout << "\n===== 3. map 与 unordered_map =====" << endl;

    string text = "apple banana apple cherry banana apple";
    istringstream iss(text);
    string word;

    map<string, int> ordered;
    unordered_map<string, int> hashed;

    while (iss >> word) {
        ++ordered[word];
        ++hashed[word];
    }

    cout << "map（有序）: ";
    for (const auto& [k, v] : ordered) {
        cout << k << "=" << v << " ";
    }
    cout << endl;

    cout << "unordered_map（无序）: ";
    for (const auto& [k, v] : hashed) {
        cout << k << "=" << v << " ";
    }
    cout << endl;

    cout << "find(\"durian\") 是否存在: "
         << (ordered.find("durian") == ordered.end() ? "否" : "是") << endl;

    size_t before = ordered.size();
    cout << "ordered[\"durian\"] = " << ordered["durian"] << endl;
    cout << "operator[] 后 size: " << before << " -> " << ordered.size() << endl;

    set<int> s = {3, 1, 4, 1, 5};
    cout << "set 自动去重排序: ";
    for (int x : s) {
        cout << x << " ";
    }
    cout << endl;
}

void demo_algorithms() {
    cout << "\n===== 4. 算法与 lambda =====" << endl;

    vector<int> nums = {3, -1, 4, -1, 5, -9, 2, 6};

    sort(nums.begin(), nums.end(), [](int a, int b) {
        return std::abs(a) < std::abs(b);
    });

    cout << "按绝对值升序: ";
    for (int x : nums) {
        cout << x << " ";
    }
    cout << endl;

    int even_count = count_if(nums.begin(), nums.end(), [](int x) {
        return x % 2 == 0;
    });
    cout << "偶数个数: " << even_count << endl;

    int sum = accumulate(nums.begin(), nums.end(), 0);
    cout << "总和: " << sum << endl;

    auto it = find_if(nums.begin(), nums.end(), [](int x) {
        return x > 0;
    });
    if (it != nums.end()) {
        cout << "第一个正数: " << *it << endl;
    }

    vector<int> squares(nums.size());
    transform(nums.begin(), nums.end(), squares.begin(), [](int x) {
        return x * x;
    });

    cout << "平方: ";
    for (int x : squares) {
        cout << x << " ";
    }
    cout << endl;

    nums.erase(remove_if(nums.begin(), nums.end(), [](int x) {
        return x < 0;
    }), nums.end());

    cout << "remove_if + erase 删除负数后: ";
    for (int x : nums) {
        cout << x << " ";
    }
    cout << endl;
}

void demo_priority_queue() {
    cout << "\n===== 5. priority_queue 求 Top K =====" << endl;

    vector<int> nums = {3, 1, 4, 1, 5, 9, 2, 6};
    int k = 3;

    // 小根堆：堆顶是当前 K 个最大数里最小的那个
    priority_queue<int, vector<int>, greater<int>> pq;
    for (int x : nums) {
        pq.push(x);
        if (static_cast<int>(pq.size()) > k) {
            pq.pop();
        }
    }

    vector<int> top;
    while (!pq.empty()) {
        top.push_back(pq.top());
        pq.pop();
    }

    cout << "最大的 " << k << " 个数: ";
    for (int x : top) {
        cout << x << " ";
    }
    cout << endl;
}

int main() {
    demo_vector();
    demo_erase();
    demo_map();
    demo_algorithms();
    demo_priority_queue();
    return 0;
}
