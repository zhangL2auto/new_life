#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>
#include <queue>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
using namespace std;

// ============================================================
// 第 4 章练习：算法 + lambda（sort / find_if / count_if /
// accumulate / remove_if / lower_bound / priority_queue）
//
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 04_stl_algorithms_practice.cpp -o p4 && ./p4
//
// 写完运行，把 [FAIL] 变成 [PASS]。
// 参考文档：04_STL练习.md、stl_practice.cpp（先别抄）
// ============================================================

#define CHECK(...)                                                       \
    do {                                                              \
        cout << ((__VA_ARGS__) ? "[PASS] " : "[FAIL] ") << #__VA_ARGS__ \
             << "  (line " << __LINE__ << ")" << endl;                \
    } while (0)

// ------------------------------------------------------------
// 题 1：按绝对值升序排序
// 例：{3,-1,4,-5,2} -> {1,2,3,4,-5}
// 注意：比较器必须满足严格弱序，只能写 <
// ------------------------------------------------------------
vector<int> sort_by_abs(vector<int> v) {
    // TODO
    return v;
}

// ------------------------------------------------------------
// 题 2：按分数降序排学生；分数相同时保持原来的顺序
// 要求：用 stable_sort（sort 不保证相同分数保持原序）
// 例：{{"a",90},{"b",80},{"c",90}} -> a, c, b
// ------------------------------------------------------------
vector<pair<string, int>> sort_students(const vector<pair<string, int>>& v) {
    vector<pair<string, int>> result = v;
    // TODO
    return result;
}

// ------------------------------------------------------------
// 题 3：返回第一个奇数的下标，没有返回 -1
// 要求：用 find_if + distance
// ------------------------------------------------------------
int first_odd_index(const vector<int>& v) {
    // TODO
    return -1;
}

// ------------------------------------------------------------
// 题 4：求平方和
// 要求：用 accumulate + lambda（初值写 0，注意类型）
// ------------------------------------------------------------
int sum_of_squares(const vector<int>& v) {
    // TODO
    return 0;
}

// ------------------------------------------------------------
// 题 5：统计元音字母个数（aeiou，不区分大小写）
// 要求：用 count_if + lambda
// ------------------------------------------------------------
int count_vowels(const string& s) {
    // TODO
    return 0;
}

// ------------------------------------------------------------
// 题 6：原地把所有 0 移到末尾，非 0 元素相对顺序不变
// 例：{0,1,0,3,12} -> {1,3,12,0,0}
// 提示：可以 remove 非 0？还是用双指针？至少写出一种能过的方案
// ------------------------------------------------------------
vector<int> move_zeros(vector<int> v) {
    // TODO
    return v;
}

// ------------------------------------------------------------
// 题 7：合并重叠区间
// 例：{{1,3},{2,6},{8,10},{15,18}} -> {{1,6},{8,10},{15,18}}
// ------------------------------------------------------------
vector<vector<int>> merge_intervals(vector<vector<int>> intervals) {
    // TODO
    return intervals;
}

// ------------------------------------------------------------
// 题 8：统计单词频率，返回出现次数最多的 k 个单词（按次数降序）
// 例："i love code i love stl i code", k=2 -> i(3), love(2)
// 要求：unordered_map 计数 + priority_queue（或 sort）
// ------------------------------------------------------------
vector<pair<string, int>> top_k_words(const string& text, int k) {
    // TODO
    return {};
}

// ------------------------------------------------------------
// 题 9：有序数组中，返回 [lo, hi] 范围内元素的左闭右开下标区间
// 要求：用 lower_bound / upper_bound，必须 O(log n)
// 例：v={1,3,3,5,7}, lo=3, hi=7 -> {1, 5}（v[1..4] 都在范围内）
// ------------------------------------------------------------
pair<int, int> range_index(const vector<int>& sorted_v, int lo, int hi) {
    // TODO
    return {0, 0};
}

int main() {
    cout << "===== 题 1：按绝对值排序 =====" << endl;
    CHECK(sort_by_abs({3, -1, 4, -5, 2}) == vector<int>({1, 2, 3, 4, -5}));
    CHECK(sort_by_abs({}) == vector<int>({}));

    cout << "\n===== 题 2：稳定排序 =====" << endl;
    vector<pair<string, int>> students = {{"a", 90}, {"b", 80}, {"c", 90}, {"d", 70}};
    CHECK(sort_students(students) ==
          vector<pair<string, int>>({{"a", 90}, {"c", 90}, {"b", 80}, {"d", 70}}));

    cout << "\n===== 题 3：第一个奇数 =====" << endl;
    CHECK(first_odd_index({2, 4, 5, 7}) == 2);
    CHECK(first_odd_index({2, 4, 6}) == -1);

    cout << "\n===== 题 4：平方和 =====" << endl;
    CHECK(sum_of_squares({1, 2, 3}) == 14);
    CHECK(sum_of_squares({}) == 0);

    cout << "\n===== 题 5：元音计数 =====" << endl;
    CHECK(count_vowels("Hello World") == 3);
    CHECK(count_vowels("AEIOU") == 5);
    CHECK(count_vowels("xyz") == 0);

    cout << "\n===== 题 6：移动零 =====" << endl;
    CHECK(move_zeros({0, 1, 0, 3, 12}) == vector<int>({1, 3, 12, 0, 0}));
    CHECK(move_zeros({0, 0}) == vector<int>({0, 0}));
    CHECK(move_zeros({1, 2, 3}) == vector<int>({1, 2, 3}));

    cout << "\n===== 题 7：合并区间 =====" << endl;
    CHECK(merge_intervals({{1, 3}, {2, 6}, {8, 10}, {15, 18}}) ==
          vector<vector<int>>({{1, 6}, {8, 10}, {15, 18}}));
    CHECK(merge_intervals({{1, 4}, {4, 5}}) == vector<vector<int>>({{1, 5}}));

    cout << "\n===== 题 8：Top K 单词 =====" << endl;
    auto top = top_k_words("i love code i love stl i code", 2);
    CHECK(top.size() == 2);
    CHECK(!top.empty() && top[0].first == "i" && top[0].second == 3);
    CHECK(top.size() == 2 && top[1].second == 2);

    cout << "\n===== 题 9：区间下标 =====" << endl;
    CHECK(range_index({1, 3, 3, 5, 7}, 3, 7) == pair<int, int>({1, 5}));
    CHECK(range_index({1, 3, 3, 5, 7}, 4, 6) == pair<int, int>({3, 4}));
    CHECK(range_index({1, 3, 3, 5, 7}, 10, 20) == pair<int, int>({5, 5}));

    return 0;
}
