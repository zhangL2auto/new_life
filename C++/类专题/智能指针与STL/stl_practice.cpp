#include <algorithm>
#include <functional>
#include <iostream>
#include <queue>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
using namespace std;

// ============================================================
// STL 三道练习题（完整参考实现）
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 stl_practice.cpp -o stl_practice && ./stl_practice
//
// 建议先自己写，再对照实现。
// ============================================================

// 题 1：统计单词频率，返回出现次数最多的 k 个单词
vector<pair<string, int>> top_k_words(const string& text, int k) {
    if (k <= 0) {
        return {};
    }

    unordered_map<string, int> freq;
    istringstream iss(text);
    string word;
    while (iss >> word) {
        ++freq[word];
    }

    // 小根堆里存 (次数, 单词)，堆顶是当前 k 个里次数最少的
    using Item = pair<int, string>;
    priority_queue<Item, vector<Item>, greater<Item>> pq;

    for (const auto& kv : freq) {
        pq.push({kv.second, kv.first});
        if (static_cast<int>(pq.size()) > k) {
            pq.pop();
        }
    }

    vector<pair<string, int>> result;
    while (!pq.empty()) {
        result.push_back({pq.top().second, pq.top().first});
        pq.pop();
    }

    reverse(result.begin(), result.end());
    return result;
}

// 题 2：合并重叠区间
vector<vector<int>> merge_intervals(vector<vector<int>> intervals) {
    if (intervals.empty()) {
        return {};
    }

    sort(intervals.begin(), intervals.end());

    vector<vector<int>> merged;
    merged.push_back(intervals[0]);

    for (size_t i = 1; i < intervals.size(); ++i) {
        if (intervals[i][0] <= merged.back()[1]) {
            merged.back()[1] = max(merged.back()[1], intervals[i][1]);
        } else {
            merged.push_back(intervals[i]);
        }
    }

    return merged;
}

// 题 3：数组去重，返回有序无重复数组
vector<int> dedupe(vector<int> nums) {
    sort(nums.begin(), nums.end());
    nums.erase(unique(nums.begin(), nums.end()), nums.end());
    return nums;
}

// 附加题：原地把 0 移到末尾，保持非 0 元素相对顺序
void move_zeroes(vector<int>& nums) {
    size_t write = 0;
    for (size_t read = 0; read < nums.size(); ++read) {
        if (nums[read] != 0) {
            nums[write++] = nums[read];
        }
    }

    while (write < nums.size()) {
        nums[write++] = 0;
    }
}

template <typename T>
void print_vec(const vector<T>& v) {
    for (const auto& x : v) {
        cout << x << " ";
    }
    cout << endl;
}

void print_intervals(const vector<vector<int>>& intervals) {
    for (const auto& interval : intervals) {
        cout << "[" << interval[0] << "," << interval[1] << "] ";
    }
    cout << endl;
}

int main() {
    cout << "===== 题 1：单词频率 Top K =====" << endl;
    string text = "the quick brown fox jumps over the lazy dog the fox";
    auto top = top_k_words(text, 2);
    for (const auto& [word, count] : top) {
        cout << word << "=" << count << " ";
    }
    cout << endl;

    cout << "\n===== 题 2：合并区间 =====" << endl;
    vector<vector<int>> intervals = {{1, 3}, {2, 6}, {8, 10}, {15, 18}};
    print_intervals(merge_intervals(intervals));

    cout << "\n===== 题 3：数组去重 =====" << endl;
    print_vec(dedupe({3, 1, 4, 1, 5, 9, 2, 6, 5}));

    cout << "\n===== 附加题：移动零 =====" << endl;
    vector<int> nums = {0, 1, 0, 3, 12};
    move_zeroes(nums);
    print_vec(nums);

    return 0;
}
