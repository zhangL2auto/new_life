# 第 4 章：STL 练习

> 配套脚本：[stl_practice.cpp](stl_practice.cpp)
>
> 一句话：STL 不是背 API，而是“看到问题能立刻想到用哪个容器和算法”。

---

## 1. 练习方法

每题按这个顺序：

```text
1. 先只看题目，自己写
2. 编译运行，自己造测试数据
3. 对照参考实现
4. 记录没想到的 API
5. 闭卷重写一遍
```

---

## 2. 题 1：单词频率 Top K

### 2.1 题目

给定一段英文文本，返回出现次数最多的 k 个单词。

示例：

```text
输入：the quick brown fox jumps over the lazy dog the fox
k = 2
输出：the=3 fox=2
```

### 2.2 思路

1. 用 `unordered_map<string, int>` 统计频率
2. 用小根堆维护当前最大的 k 个
3. 堆里存 `(次数, 单词)`
4. 堆大小超过 k 就弹出堆顶
5. 最后倒序输出

### 2.3 关键代码

```cpp
unordered_map<string, int> freq;
istringstream iss(text);
string word;

while (iss >> word) {
    ++freq[word];
}

using Item = pair<int, string>;
priority_queue<Item, vector<Item>, greater<Item>> pq;

for (const auto& kv : freq) {
    pq.push({kv.second, kv.first});
    if (static_cast<int>(pq.size()) > k) {
        pq.pop();
    }
}
```

### 2.4 复杂度

- 统计频率：O(n)
- 堆操作：O(m log k)，m 是不同单词数
- 总时间：O(n + m log k)
- 空间：O(m)

### 2.5 常见坑

- `priority_queue` 默认是大根堆，求 Top K 要用小根堆
- 堆里存 `pair<int, string>` 时，默认先比次数
- `k <= 0` 要单独处理
- 输出前要 `reverse`，否则是小根堆顺序

---

## 3. 题 2：合并区间

### 3.1 题目

给定若干区间，合并所有重叠区间。

```text
输入：[[1,3],[2,6],[8,10],[15,18]]
输出：[[1,6],[8,10],[15,18]]
```

### 3.2 思路

1. 按区间起点排序
2. 第一个区间放入结果
3. 遍历后续区间：
   - 如果当前起点 <= 结果最后一个区间的终点，合并
   - 否则直接加入结果

### 3.3 关键代码

```cpp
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
```

### 3.4 复杂度

- 排序：O(n log n)
- 合并：O(n)
- 总时间：O(n log n)
- 空间：O(n)

### 3.5 常见坑

- 忘记按起点排序
- 合并时只取当前终点，忘记 `max`
- 区间为空时要直接返回
- 判断重叠用 `<=`，不是 `<`

---

## 4. 题 3：数组去重

### 4.1 题目

给一个数组，去重并保持有序。

```text
输入：{3, 1, 4, 1, 5, 9, 2, 6, 5}
输出：{1, 2, 3, 4, 5, 6, 9}
```

### 4.2 思路

```text
sort -> unique -> erase
```

### 4.3 关键代码

```cpp
sort(nums.begin(), nums.end());
nums.erase(unique(nums.begin(), nums.end()), nums.end());
```

### 4.4 复杂度

- 排序：O(n log n)
- `unique`：O(n)
- `erase`：O(n)
- 总时间：O(n log n)

### 4.5 常见坑

- 只写 `unique`，忘记 `erase`
- 以为 `unique` 会改变容器大小
- 要求保持原顺序时不能用 `sort + unique`，要用 `set` 或哈希

---

## 5. 附加题：原地移动零

### 5.1 题目

把数组中的 0 移到末尾，保持非 0 元素相对顺序。

```text
输入：{0, 1, 0, 3, 12}
输出：{1, 3, 12, 0, 0}
```

### 5.2 思路

双指针：

- `read` 遍历数组
- `write` 指向下一个非 0 元素要放的位置
- 遇到非 0 就写到 `write`，然后 `write++`
- 最后把 `write` 之后全部补 0

### 5.3 关键代码

```cpp
size_t write = 0;

for (size_t read = 0; read < nums.size(); ++read) {
    if (nums[read] != 0) {
        nums[write++] = nums[read];
    }
}

while (write < nums.size()) {
    nums[write++] = 0;
}
```

### 5.4 复杂度

- 时间：O(n)
- 空间：O(1)

### 5.5 常见坑

- 用额外数组，空间 O(n)
- 交换时破坏非 0 元素相对顺序
- `write` 和 `read` 混用

---

## 6. 综合自测

闭卷完成：

- [ ] 词频统计 + Top K
- [ ] 合并区间
- [ ] 排序去重
- [ ] 移动零

每题都要能说出：

- 用了哪些 STL 组件
- 时间复杂度
- 空间复杂度
- 最容易写错的边界

---

## 7. 运行脚本

打开 `stl_practice.cpp`，按：

```text
Cmd + Shift + B
```

输出应为：

```text
===== 题 1：单词频率 Top K =====
the=3 fox=2

===== 题 2：合并区间 =====
[1,6] [8,10] [15,18]

===== 题 3：数组去重 =====
1 2 3 4 5 6 9

===== 附加题：移动零 =====
1 3 12 0 0
```
