# 第 3 章：STL 基础

> 看不懂这份先看详细版：[03b_STL基础详解.md](03b_STL基础详解.md)（配 `03b_stl_walkthrough.cpp`，每节都有真实输出）
>
> 配套脚本：[stl_tutorial.cpp](stl_tutorial.cpp)
>
> 一句话：STL = 容器 + 迭代器 + 算法；别自己造轮子，先会用标准组件。

---

## 1. STL 的组成

| 组件 | 作用 | 常见例子 |
|---|---|---|
| 容器 | 存数据 | `vector`、`map`、`unordered_map`、`set` |
| 迭代器 | 遍历容器 | `begin()`、`end()` |
| 算法 | 处理数据 | `sort`、`find`、`count_if` |
| 函数对象/lambda | 自定义规则 | `[](int a, int b) { ... }` |
| 适配器 | 改变接口 | `stack`、`queue`、`priority_queue` |

学习顺序：

```text
先容器，再迭代器，再算法，最后 lambda。
```

---

## 2. vector

### 2.1 核心特点

- 连续内存
- 随机访问 O(1)
- 尾部插入均摊 O(1)
- 中间插入/删除 O(n)
- 扩容会导致迭代器、指针、引用全部失效

### 2.2 基本用法

```cpp
std::vector<int> v = {3, 1, 4, 1, 5};
v.push_back(9);

std::cout << v.size() << std::endl;
std::cout << v.capacity() << std::endl;

for (int x : v) {
    std::cout << x << " ";
}
```

### 2.3 size 与 capacity

```text
size     = 当前元素个数
capacity = 当前已分配内存能容纳的元素个数
```

### 2.4 reserve 与 resize

```cpp
std::vector<int> v;

v.reserve(10);   // 只改 capacity，不改 size，不构造元素
v.resize(5);     // 改 size，新增元素默认构造
```

| 操作 | size | capacity | 是否构造元素 |
|---|---|---|---|
| `reserve(10)` | 不变 | 至少 10 | 否 |
| `resize(5)` | 变成 5 | 可能变化 | 是 |

### 2.5 push_back 与 emplace_back

```cpp
std::vector<std::string> v;
v.push_back("hello");     // 先构造临时对象，再移动/拷贝
v.emplace_back("hello");  // 原地构造
```

`emplace_back` 通常少一次临时对象，但不要为了“看起来高级”而强行使用。

### 2.6 扩容

容量不够时，`vector` 会：

1. 分配一块更大的新内存
2. 把旧元素移动/拷贝过去
3. 释放旧内存

所以扩容后：

```text
所有迭代器、指针、引用都失效
```

---

## 3. 迭代器失效

### 3.1 vector

| 操作 | 影响 |
|---|---|
| `push_back` 触发扩容 | 全部迭代器、指针、引用失效 |
| `insert` | 插入位置及之后的迭代器失效 |
| `erase` | 被删除位置及之后的迭代器失效 |

### 3.2 正确删除写法

错误：

```cpp
for (auto it = v.begin(); it != v.end(); ++it) {
    if (*it % 2 == 0) {
        v.erase(it);  // it 失效，再 ++it 是未定义行为
    }
}
```

正确：

```cpp
for (auto it = v.begin(); it != v.end(); ) {
    if (*it % 2 == 0) {
        it = v.erase(it);  // erase 返回下一个有效迭代器
    } else {
        ++it;
    }
}
```

### 3.3 erase-remove 惯用法

```cpp
v.erase(std::remove_if(v.begin(), v.end(), [](int x) {
    return x < 0;
}), v.end());
```

注意：`std::remove` 只是把要保留的元素往前挪，不会改变容器大小，必须再 `erase`。

### 3.4 map / set

删除某个元素只让该元素的迭代器失效，其他迭代器不受影响，因为红黑树节点不会移动。

```cpp
for (auto it = m.begin(); it != m.end(); ) {
    if (it->second == 0) {
        it = m.erase(it);
    } else {
        ++it;
    }
}
```

---

## 4. map 与 unordered_map

### 4.1 对比

| 特性 | `map` | `unordered_map` |
|---|---|---|
| 底层 | 红黑树 | 哈希表 |
| 是否有序 | 有序 | 无序 |
| 查找 | O(log n) | 平均 O(1)，最坏 O(n) |
| 迭代器稳定性 | 删除只影响当前元素 | rehash 可能导致迭代器失效 |
| 自定义规则 | 比较器 | 哈希函数 + 相等函数 |

### 4.2 基本用法

```cpp
std::map<std::string, int> m;
m["apple"] = 1;
m["banana"] = 2;

for (const auto& [key, value] : m) {
    std::cout << key << "=" << value << std::endl;
}
```

### 4.3 operator[] 的副作用

```cpp
std::map<std::string, int> m;
m["durian"];  // 如果不存在，会插入 durian=0
```

所以：

- 查存在用 `find`
- 访问已知键可以用 `at`
- 不要用 `operator[]` 做“只检查不插入”的操作

```cpp
if (m.find("durian") == m.end()) {
    // 不存在
}
```

### 4.4 set

```cpp
std::set<int> s = {3, 1, 4, 1, 5};
// 自动去重并排序：1 3 4 5
```

`set` 适合去重、判断存在、维护有序集合。

---

## 5. 算法与 lambda

### 5.1 常用算法

| 算法 | 作用 |
|---|---|
| `sort` | 排序 |
| `stable_sort` | 稳定排序 |
| `find` | 查找值 |
| `find_if` | 按条件查找 |
| `count_if` | 按条件计数 |
| `transform` | 转换 |
| `accumulate` | 累加/归约 |
| `remove_if` | 把满足条件的元素移到后面 |
| `lower_bound` | 第一个不小于 value 的位置 |
| `upper_bound` | 第一个大于 value 的位置 |

### 5.2 sort + lambda

```cpp
std::vector<int> v = {3, -1, 4, -1, 5};

std::sort(v.begin(), v.end(), [](int a, int b) {
    return std::abs(a) < std::abs(b);
});
```

比较器必须满足严格弱序：

```text
不能写 a <= b
应该写 a < b
```

### 5.3 find_if

```cpp
auto it = std::find_if(v.begin(), v.end(), [](int x) {
    return x > 0;
});

if (it != v.end()) {
    std::cout << *it << std::endl;
}
```

### 5.4 count_if 与 accumulate

```cpp
int even = std::count_if(v.begin(), v.end(), [](int x) {
    return x % 2 == 0;
});

int sum = std::accumulate(v.begin(), v.end(), 0);
```

### 5.5 lambda 捕获

```cpp
int limit = 10;

auto by_value = [limit](int x) { return x < limit; };
auto by_ref   = [&limit](int x) { return x < limit; };
auto all      = [=](int x) { return x < limit; };
auto all_ref  = [&](int x) { return x < limit; };
```

注意捕获引用时不要返回悬空 lambda，避免引用生命周期结束。

---

## 6. 容器适配器

### 6.1 stack / queue

```cpp
std::stack<int> st;
st.push(1);
st.pop();
st.top();

std::queue<int> q;
q.push(1);
q.pop();
q.front();
```

### 6.2 priority_queue

默认是大根堆：

```cpp
std::priority_queue<int> max_heap;
```

小根堆：

```cpp
std::priority_queue<int, std::vector<int>, std::greater<int>> min_heap;
```

求 Top K 时，用小根堆保存当前最大的 K 个：

```cpp
std::priority_queue<int, std::vector<int>, std::greater<int>> pq;

for (int x : nums) {
    pq.push(x);
    if (pq.size() > k) {
        pq.pop();
    }
}
```

---

## 7. 复杂度速查

| 容器 | 查找 | 插入 | 删除 | 是否有序 |
|---|---|---|---|---|
| `vector` | O(1) 随机访问 | 尾部均摊 O(1) | 中间 O(n) | 否 |
| `list` | O(n) | O(1) | O(1) | 否 |
| `map` | O(log n) | O(log n) | O(log n) | 是 |
| `unordered_map` | 平均 O(1) | 平均 O(1) | 平均 O(1) | 否 |
| `set` | O(log n) | O(log n) | O(log n) | 是 |

---

## 8. 常见坑

- `vector` 扩容后继续使用旧迭代器
- `erase` 后没有接住返回值
- `std::remove` 之后忘记 `erase`
- 用 `map::operator[]` 检查 key，导致误插入
- `sort` 比较器写成 `<=`，破坏严格弱序
- `unordered_map` rehash 后继续使用旧迭代器
- 范围 for 里用 `auto` 导致拷贝，忘记 `auto&` / `const auto&`
- `priority_queue` 默认是大根堆，求 Top K 时用错

---

## 9. 高频面试题

### 9.1 vector 扩容机制？

容量不够时按一定倍数（常见 1.5 或 2 倍）分配新内存，移动/拷贝旧元素，释放旧内存。扩容会使所有迭代器、指针、引用失效。

### 9.2 reserve 和 resize 区别？

`reserve` 只改容量，不构造元素；`resize` 改大小，新增元素会被默认构造。

### 9.3 迭代器失效场景？

- `vector`：插入/删除可能失效，扩容全部失效
- `map`/`set`：删除只影响当前元素
- `unordered_map`：rehash 可能使迭代器失效

### 9.4 map 和 unordered_map 区别？

`map` 是红黑树，有序，O(log n)；`unordered_map` 是哈希表，无序，平均 O(1)。

### 9.5 emplace_back 和 push_back 区别？

`emplace_back` 原地构造，`push_back` 先构造再拷贝/移动。多数场景 `emplace_back` 少一次临时对象。

### 9.6 std::remove 为什么不删除元素？

它只把要保留的元素往前移动，返回新的逻辑结尾，容器大小不变，必须配合 `erase`。

---

## 10. 自测

- [ ] 说清 `size` 与 `capacity`
- [ ] 说清 `reserve` 与 `resize`
- [ ] 写出正确的 erase 循环
- [ ] 写出 erase-remove
- [ ] 说清 `map` / `unordered_map` 的底层与复杂度
- [ ] 说清 `operator[]` 的副作用
- [ ] 用 `sort` + lambda 排序
- [ ] 用 `find_if` / `count_if` / `accumulate`
- [ ] 用 `priority_queue` 求 Top K
- [ ] 运行 `stl_tutorial.cpp` 并修改参数观察输出
