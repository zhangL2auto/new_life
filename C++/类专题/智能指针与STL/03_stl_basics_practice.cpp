#include <algorithm>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

// ============================================================
// 第 3 章练习：STL 基础（容器 + 迭代器 + 适配器）
//
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 03_stl_basics_practice.cpp -o p3 && ./p3
//
// 每道题先自己想，写完运行，把 [FAIL] 变成 [PASS]。
// 参考文档：03_STL基础.md
// ============================================================

#define CHECK(...)                                                       \
    do {                                                              \
        cout << ((__VA_ARGS__) ? "[PASS] " : "[FAIL] ") << #__VA_ARGS__ \
             << "  (line " << __LINE__ << ")" << endl;                \
    } while (0)

// ------------------------------------------------------------
// 题 1：size / capacity / reserve / resize
// 这段自己动手打印观察，并把结论写在注释里。
// ------------------------------------------------------------
void task_vector_basics() {
    vector<int> v;
    // TODO a：连续 push_back 6 次，每次都打印 size 和 capacity
    //         观察 capacity 的增长规律（本机一般是 1,2,4,8...）

    // TODO b：新建 vector，先 reserve(10) 再 push_back，打印 size / capacity
    //         回答问题：reserve 改变了 size 吗？

    // TODO c：新建 vector，resize(5)，打印 size / capacity / 元素值
    //         回答问题：resize 会构造元素吗？int 的默认值是多少？

    // 结论（自己写）：
    // reserve:
    // resize:
}

// ------------------------------------------------------------
// 题 2：正确删除偶数（迭代器版）
// 要求：用 erase 的返回值接住迭代器，不能 UB。
// 例：{1,2,3,4,5,6} -> {1,3,5}
// ------------------------------------------------------------
vector<int> erase_even(vector<int> v) {
    // TODO
    return v;
}

// ------------------------------------------------------------
// 题 3：erase-remove 惯用法，删除所有负数
// 例：{3,-1,4,-2,5} -> {3,4,5}
// ------------------------------------------------------------
vector<int> drop_negative(vector<int> v) {
    // TODO
    return v;
}

// ------------------------------------------------------------
// 题 4：统计词频，只保留出现次数 >= min_count 的单词
// 要求：用 map，结果按字典序输出（map 天然有序）
// 例："a b a c b a", min_count=2 -> {a:3, b:2}
// ------------------------------------------------------------
map<string, int> frequent_words(const string& text, int min_count) {
    map<string, int> result;
    // TODO：istringstream 分词 -> 计数 -> 过滤
    return result;
}

// ------------------------------------------------------------
// 题 5：判断 key 是否存在
// 要求：不许用 operator[]（它有插入副作用）
// ------------------------------------------------------------
bool contains(const map<string, int>& m, const string& key) {
    // TODO
    return false;
}

// ------------------------------------------------------------
// 题 6：去重并排序
// 要求：分别用 set 和 "sort + unique" 两种写法，再手动同步比较结果
// 例：{3,1,3,4,1} -> {1,3,4}
// ------------------------------------------------------------
vector<int> dedupe_sorted(const vector<int>& v) {
    // TODO
    return {};
}

// ------------------------------------------------------------
// 题 7：返回最大的 k 个元素（升序输出）
// 要求：用 priority_queue，大小为 k 的堆，O(n log k)
// 例：{5,1,9,3,7}, k=2 -> {7,9}
// ------------------------------------------------------------
vector<int> k_largest(const vector<int>& nums, int k) {
    // TODO：想清楚该用大根堆还是小根堆
    return {};
}

// ------------------------------------------------------------
// 题 8：维护一个"滑动窗口最大值"的候选结构
// 只需要回答下面三个问题（写在注释里）：
// 1) priority_queue 默认是大根堆还是小根堆？
// 2) 怎么改成另一种？写出声明。
// 3) Top K 问题为什么用小根堆保存当前 K 个？
// 答：
// ------------------------------------------------------------

int main() {
    cout << "===== 题 1：vector 基础 =====" << endl;
    task_vector_basics();

    cout << "\n===== 题 2：删除偶数 =====" << endl;
    CHECK(erase_even({1, 2, 3, 4, 5, 6}) == vector<int>({1, 3, 5}));
    CHECK(erase_even({}) == vector<int>({}));
    CHECK(erase_even({2, 4}) == vector<int>({}));

    cout << "\n===== 题 3：erase-remove =====" << endl;
    CHECK(drop_negative({3, -1, 4, -2, 5}) == vector<int>({3, 4, 5}));
    CHECK(drop_negative({-1, -2}) == vector<int>({}));

    cout << "\n===== 题 4：词频过滤 =====" << endl;
    auto freq = frequent_words("a b a c b a", 2);
    CHECK(freq.size() == 2);
    CHECK(freq["a"] == 3);
    CHECK(freq["b"] == 2);

    cout << "\n===== 题 5：contains =====" << endl;
    map<string, int> m = {{"apple", 1}};
    CHECK(contains(m, "apple"));
    CHECK(!contains(m, "durian"));
    CHECK(m.size() == 1);  // operator[] 误插会让这里变 2

    cout << "\n===== 题 6：去重排序 =====" << endl;
    CHECK(dedupe_sorted({3, 1, 3, 4, 1}) == vector<int>({1, 3, 4}));
    CHECK(dedupe_sorted({}) == vector<int>({}));

    cout << "\n===== 题 7：最大的 k 个 =====" << endl;
    CHECK(k_largest({5, 1, 9, 3, 7}, 2) == vector<int>({7, 9}));
    CHECK(k_largest({1, 2, 3}, 5) == vector<int>({1, 2, 3}));

    return 0;
}
