#include <algorithm>
#include <cmath>
#include <iterator>
#include <iostream>
#include <map>
#include <numeric>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// ============================================================
// 03b STL 逐步实验（配套 03b_STL基础详解.md）
//
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 03b_stl_walkthrough.cpp -o w3b && ./w3b
//
// 每一节都对应文档的同名小节，边看输出边看代码。
// ============================================================

template <typename T>
void print(const std::vector<T>& v) {
    std::cout << "    [";
    for (size_t i = 0; i < v.size(); ++i) {
        std::cout << (i ? ", " : "") << v[i];
    }
    std::cout << "]\n";
}

// 用来观察"什么时候构造、什么时候拷贝、什么时候移动"
struct Item {
    std::string name;

    explicit Item(const char* n) : name(n) {
        std::cout << "    构造 Item(" << name << ")\n";
    }
    Item(const Item& o) : name(o.name) {
        std::cout << "    拷贝 Item(" << name << ")\n";
    }
    Item(Item&& o) noexcept : name(std::move(o.name)) {
        std::cout << "    移动 Item(" << name << ")\n";
    }
};

// ------------------------------------------------------------
// 1. size 与 capacity 的增长
// ------------------------------------------------------------
void sec1_growth() {
    std::cout << "\n########## 1. size 与 capacity ##########\n";
    std::vector<int> v;
    std::cout << "  空 vector: size=" << v.size() << " capacity=" << v.capacity() << "\n";
    for (int i = 1; i <= 9; ++i) {
        v.push_back(i);
        std::cout << "  push_back(" << i << ") 后 size=" << v.size()
                  << " capacity=" << v.capacity() << "\n";
    }
    std::cout << "  data() 地址在扩容时会变化，所以扩容后旧迭代器/指针/引用全部失效\n";
}

// ------------------------------------------------------------
// 2. reserve 与 resize
// ------------------------------------------------------------
void sec2_reserve_resize() {
    std::cout << "\n########## 2. reserve 与 resize ##########\n";

    std::vector<int> a;
    a.reserve(10);
    std::cout << "  reserve(10) 后: size=" << a.size() << " capacity=" << a.capacity() << "\n";

    a.resize(5);
    std::cout << "  resize(5) 后:   size=" << a.size() << " capacity=" << a.capacity() << "\n";
    std::cout << "  元素值（int 默认构造为 0）: ";
    print(a);

    a.push_back(9);
    std::cout << "  再 push_back(9): size=" << a.size() << " capacity=" << a.capacity()
              << "（没超过 10 就不会扩容）\n";
}

// ------------------------------------------------------------
// 3. push_back 与 emplace_back
// ------------------------------------------------------------
void sec3_emplace() {
    std::cout << "\n########## 3. push_back 与 emplace_back ##########\n";
    std::vector<Item> v;
    v.reserve(4);  // 先留好空间，排除扩容带来的移动干扰

    std::cout << "  push_back(Item(\"a\")):\n";
    v.push_back(Item("a"));  // 先构造临时对象，再移动进 vector

    std::cout << "  emplace_back(\"b\"):\n";
    v.emplace_back("b");  // 直接在 vector 的内存里构造，参数转发给构造函数

    std::cout << "  结论：push_back 多一次移动，emplace_back 省掉这一步\n";
}

// ------------------------------------------------------------
// 4. 删除元素：错误写法 vs 正确写法 vs erase-remove
// ------------------------------------------------------------
void sec4_erase() {
    std::cout << "\n########## 4. 删除元素 ##########\n";

    std::vector<int> v1 = {1, 2, 3, 4, 5, 6};
    // 正确写法：erase 返回下一个有效迭代器，用它继续循环
    for (auto it = v1.begin(); it != v1.end();) {
        if (*it % 2 == 0) {
            it = v1.erase(it);
        } else {
            ++it;
        }
    }
    std::cout << "  迭代器写法删偶数: ";
    print(v1);

    std::vector<int> v2 = {3, -1, 4, -2, 5};
    std::cout << "  remove_if 之后、erase 之前: ";
    // std::remove_if 只是把保留的元素往前挪，返回新的逻辑结尾，size 不变
    auto new_end = std::remove_if(v2.begin(), v2.end(), [](int x) { return x < 0; });
    std::cout << "size=" << v2.size() << " 内容=";
    print(v2);
    std::cout << "      remove_if 返回的位置距离 begin = "
              << std::distance(v2.begin(), new_end) << "（这才是真实长度）\n";

    v2.erase(new_end, v2.end());
    std::cout << "  erase 之后: ";
    print(v2);
}

// ------------------------------------------------------------
// 5. map 的 operator[] 副作用
// ------------------------------------------------------------
void sec5_map_operator() {
    std::cout << "\n########## 5. map::operator[] 的副作用 ##########\n";
    std::map<std::string, int> m = {{"apple", 1}, {"banana", 2}};
    std::cout << "  初始 size=" << m.size() << "\n";

    if (m["durian"]) {  // 危险：不存在会插入 durian=0
        std::cout << "  有 durian\n";
    }
    std::cout << "  用 operator[] 查过 durian 之后 size=" << m.size() << "（多了一条）\n";

    m.erase("durian");
    std::cout << "  erase 之后 size=" << m.size() << "\n";

    bool exists = m.find("durian") != m.end();
    std::cout << "  用 find 查 durian: " << (exists ? "存在" : "不存在")
              << "，size 仍为 " << m.size() << "\n";

    std::cout << "  用 at 访问不存在的 key 会抛 out_of_range，可以 try/catch 验证\n";
}

// ------------------------------------------------------------
// 6. map 有序 vs unordered_map 无序
// ------------------------------------------------------------
void sec6_order() {
    std::cout << "\n########## 6. map vs unordered_map 的遍历顺序 ##########\n";
    std::map<int, std::string> ordered;
    std::unordered_map<int, std::string> hashed;
    for (int key : {5, 3, 9, 1, 7}) {
        ordered[key] = "v";
        hashed[key] = "v";
    }

    std::cout << "  map 遍历:          ";
    for (const auto& [k, v] : ordered) {
        std::cout << k << " ";
    }
    std::cout << "（按 key 升序）\n";

    std::cout << "  unordered_map 遍历: ";
    for (const auto& [k, v] : hashed) {
        std::cout << k << " ";
    }
    std::cout << "（顺序由哈希决定，与插入顺序无关）\n";
}

// ------------------------------------------------------------
// 7. 遍历时删除（map / set 的正确写法）
// ------------------------------------------------------------
void sec7_erase_while_iter() {
    std::cout << "\n########## 7. 遍历中删除 map 元素 ##########\n";
    std::map<int, int> m = {{1, 1}, {2, 2}, {3, 3}, {4, 4}, {5, 5}};
    for (auto it = m.begin(); it != m.end();) {
        if (it->second % 2 == 1) {
            it = m.erase(it);  // map 的 erase 也返回下一个迭代器
        } else {
            ++it;
        }
    }
    std::cout << "  删掉奇数 key 之后: ";
    for (const auto& [k, v] : m) {
        std::cout << k << " ";
    }
    std::cout << "\n  map 删一个元素只让该元素自己的迭代器失效，其他迭代器仍然有效\n";
}

// ------------------------------------------------------------
// 8. sort 与 stable_sort
// ------------------------------------------------------------
void sec8_sort() {
    std::cout << "\n########## 8. sort 与 stable_sort ##########\n";
    std::vector<std::pair<std::string, int>> people = {
        {"amy", 90}, {"bob", 80}, {"cat", 90}, {"dan", 80},
        {"eve", 90}, {"fay", 80}, {"gil", 90}, {"hal", 80}};

    auto by_score_desc = [](const auto& a, const auto& b) { return a.second > b.second; };

    auto s1 = people;
    std::sort(s1.begin(), s1.end(), by_score_desc);
    std::cout << "  sort（同分顺序不保证）: ";
    for (const auto& p : s1) std::cout << p.first << "(" << p.second << ") ";
    std::cout << "\n";

    auto s2 = people;
    std::stable_sort(s2.begin(), s2.end(), by_score_desc);
    std::cout << "  stable_sort（同分保持原序）: ";
    for (const auto& p : s2) std::cout << p.first << "(" << p.second << ") ";
    std::cout << "\n";

    std::vector<int> nums = {3, -1, 4, -5, 2};
    std::sort(nums.begin(), nums.end(), [](int a, int b) { return std::abs(a) < std::abs(b); });
    std::cout << "  按绝对值排序: ";
    print(nums);
}

// ------------------------------------------------------------
// 9. 常用算法
// ------------------------------------------------------------
void sec9_algorithms() {
    std::cout << "\n########## 9. 常用算法 ##########\n";
    std::vector<int> v = {3, -1, 4, -5, 2};

    auto first_neg = std::find_if(v.begin(), v.end(), [](int x) { return x < 0; });
    std::cout << "  find_if 第一个负数: " << (first_neg != v.end() ? std::to_string(*first_neg) : "没有") << "\n";

    int odds = static_cast<int>(std::count_if(v.begin(), v.end(), [](int x) { return x % 2 != 0; }));
    std::cout << "  count_if 奇数个数: " << odds << "\n";

    bool any_neg = std::any_of(v.begin(), v.end(), [](int x) { return x < 0; });
    bool all_pos = std::all_of(v.begin(), v.end(), [](int x) { return x > 0; });
    std::cout << "  any_of 有负数: " << (any_neg ? "true" : "false")
              << "，all_of 全是正数: " << (all_pos ? "true" : "false") << "\n";

    int sum = std::accumulate(v.begin(), v.end(), 0);
    std::cout << "  accumulate 求和: " << sum << "\n";

    // 经典坑：初值写 0，整个累加过程都是 int，再除 size 会丢小数
    std::vector<int> scores = {1, 2, 3, 4};
    int bad_avg = std::accumulate(scores.begin(), scores.end(), 0) / static_cast<int>(scores.size());
    double good_avg = std::accumulate(scores.begin(), scores.end(), 0.0) / static_cast<double>(scores.size());
    std::cout << "  平均值的坑（1+2+3+4）/4: int 版本=" << bad_avg << "，double 版本=" << good_avg << "\n";

    std::vector<int> squared;
    squared.reserve(v.size());
    std::transform(v.begin(), v.end(), std::back_inserter(squared), [](int x) { return x * x; });
    std::cout << "  transform 平方: ";
    print(squared);

    std::vector<int> sorted = {10, 20, 20, 30, 40};
    auto lo = std::lower_bound(sorted.begin(), sorted.end(), 20);
    auto hi = std::upper_bound(sorted.begin(), sorted.end(), 20);
    std::cout << "  lower_bound(20) 下标=" << std::distance(sorted.begin(), lo)
              << "，upper_bound(20) 下标=" << std::distance(sorted.begin(), hi) << "\n";
    std::cout << "  20 出现的次数 = " << std::distance(lo, hi) << "\n";
}

// ------------------------------------------------------------
// 10. 容器适配器
// ------------------------------------------------------------
void sec10_adaptors() {
    std::cout << "\n########## 10. stack / queue / priority_queue ##########\n";

    std::priority_queue<int> max_heap;  // 默认大根堆
    for (int x : {3, 1, 4, 1, 5}) max_heap.push(x);
    std::cout << "  大根堆 top=" << max_heap.top() << "\n";

    std::priority_queue<int, std::vector<int>, std::greater<int>> min_heap;
    for (int x : {3, 1, 4, 1, 5}) min_heap.push(x);
    std::cout << "  小根堆 top=" << min_heap.top() << "\n";

    // Top K：用小根堆放当前最大的 K 个，堆顶是这 K 个里最小的
    const int k = 3;
    std::vector<int> nums = {5, 1, 9, 3, 7, 2, 8};
    std::priority_queue<int, std::vector<int>, std::greater<int>> pq;
    for (int x : nums) {
        pq.push(x);
        if (static_cast<int>(pq.size()) > k) pq.pop();
    }
    std::cout << "  最大的 " << k << " 个: ";
    std::vector<int> top;
    while (!pq.empty()) {
        top.push_back(pq.top());
        pq.pop();
    }
    std::sort(top.rbegin(), top.rend());
    print(top);
}

int main() {
    std::cout << "===== 03b STL 逐步实验 =====\n";
    sec1_growth();
    sec2_reserve_resize();
    sec3_emplace();
    sec4_erase();
    sec5_map_operator();
    sec6_order();
    sec7_erase_while_iter();
    sec8_sort();
    sec9_algorithms();
    sec10_adaptors();
    std::cout << "\n===== 全部演示结束 =====\n";
    return 0;
}
