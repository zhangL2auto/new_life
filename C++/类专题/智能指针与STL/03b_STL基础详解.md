# STL 基础详解（重新学一遍版）

> 速查版：[03_STL基础.md](03_STL基础.md)
>
> 配套脚本：[03b_stl_walkthrough.cpp](03b_stl_walkthrough.cpp)（10 节，每节都有真实输出）
>
> 运行：
>
> ```bash
> cd "/Users/zhanglei/Desktop/突破/C++/类专题/智能指针与STL"
> clang++ -std=c++17 03b_stl_walkthrough.cpp -o w3b && ./w3b
> ```

这份文档和速查版的区别：**速查版告诉你结论，这份告诉你结论是怎么来的。** 每一节都能对应脚本里的一段输出，看不懂就回去跑一遍。

阅读顺序：第 1~2 节（理解 STL 和迭代器）→ 第 3 节 `vector` → 第 4 节 `map`/`set` → 第 5 节 算法 → 第 6 节 适配器 → 第 7~10 节 收口。

---

## 1. STL 到底是什么

一句话：**STL 把“装数据的结构”和“处理数据的动作”拆开了，中间用迭代器连接。**

类比图书馆：

| STL 部件 | 图书馆类比 | 例子 |
|---|---|---|
| 容器 container | 书架、抽屉 | `vector`、`map`、`set` |
| 迭代器 iterator | 书架上的编号夹 | `begin()`、`end()` |
| 算法 algorithm | 管理员的操作手法 | `sort`、`find_if`、`count_if` |
| 函数对象 / lambda | 你给管理员的口令 | `[](int x){ return x < 0; }` |
| 适配器 adaptor | 换个接口的转换头 | `stack`、`queue`、`priority_queue` |

为什么要拆开？因为这样 **M 个容器 × N 个算法 = M + N 段代码**，而不是 M × N 段。

```cpp
std::sort(v.begin(), v.end());       // vector 能排
std::sort(arr, arr + n);             // 数组也能排
std::sort(lst.begin(), lst.end());   // list 也能排（但很慢，见 3.6）
```

`sort` 并不知道自己被用在什么容器上，它只知道“我拿到一对迭代器，中间是一段元素”。

> 一句话：**容器负责存，迭代器负责指，算法负责动。**

---

## 2. 迭代器：半开区间 `[begin, end)`

这是 STL 里最容易含糊过去、但必须精确的概念。

```cpp
int a[5] = {10, 20, 30, 40, 50};
// 下标:      0    1    2    3    4
// 迭代器:  begin            end
//            ↑               ↑
//          第一个元素      最后一个元素的【下一个位置】
```

`end()` **不指向任何元素**，它指向“最后一个元素的后面一格”。

```text
[begin, end)  =  10, 20, 30, 40, 50
长度 = end - begin = 5
```

为什么这么设计？三个好处：

1. **空区间很好表示**：`begin == end` 就是空，不需要特殊判断
2. **循环条件统一**：`for (it = begin; it != end; ++it)`，永远不用写 `<=`
3. **切分区间不丢元素**：`[begin, mid)` 和 `[mid, end)` 正好拼成原区间

```cpp
std::vector<int> v = {10, 20, 30, 40};

for (auto it = v.begin(); it != v.end(); ++it) {
    std::cout << *it << " ";          // 用 * 取值，和指针一样
}

// end 不能解引用！
// std::cout << *v.end();   // 未定义行为
```

### 迭代器的本质

**迭代器是“泛化的指针”**：`*it` 取值、`++it` 前进、`it != end` 判断，这三件事和指针一模一样。

差别在于，指针靠 `++p` 走到下一个地址（连续内存），迭代器可以内部做任何事——`map` 的迭代器就是跳到红黑树的下一个节点，这靠 `++` 加地址是做不到的。

所以算法只依赖这四个操作：`*it`、`++it`、`==`、`!=`。任何满足这四点的东西都能喂给 `std::sort`。

### 三种遍历写法

```cpp
std::vector<int> v = {1, 2, 3};

// ① 下标（只有 vector / deque / string 支持）
for (size_t i = 0; i < v.size(); ++i) std::cout << v[i];

// ② 迭代器（通用，所有容器都行）
for (auto it = v.begin(); it != v.end(); ++it) std::cout << *it;

// ③ 范围 for（最常用，底层就是 ②）
for (const auto& x : v) std::cout << x;      // const& 避免拷贝
for (auto& x : v) x *= 2;                     // 要改元素必须加 &
```

范围 for 里 `auto` 不加 `&` 是**拷贝**，改不了原元素：

```cpp
for (auto x : v) x *= 2;        // 白改，v 不变
for (auto& x : v) x *= 2;       // 正确
```

---

## 3. vector：唯一需要吃透的容器

### 3.1 它是什么

**一段连续的堆内存 + 两个数字**：

```text
vector<int> v;

  size = 3        ← 现在有几个元素
  capacity = 4    ← 已经申请了几个位置

  堆内存：
  ┌────┬────┬────┬────┐
  │ 10 │ 20 │ 30 │    │   ← 第 4 格已分配、还没用
  └────┴────┴────┴────┘
   ↑
   data()
```

因为连续，所以：

- `v[i]` 是 O(1)（算地址即可）
- 遍历对 CPU 缓存友好（所以 `vector` 几乎总是最快的容器）
- 中间插入/删除要挪动后面所有元素，O(n)

### 3.2 size 与 capacity

脚本第 1 节的真实输出：

```text
  空 vector: size=0 capacity=0
  push_back(1) 后 size=1 capacity=1
  push_back(2) 后 size=2 capacity=2
  push_back(3) 后 size=3 capacity=4
  push_back(5) 后 size=5 capacity=8
  push_back(9) 后 size=9 capacity=16
```

规律：**容量满了就翻倍（本机 1→2→4→8→16）**，每次翻倍都要：

```text
1. 申请一块更大的新内存
2. 把旧元素搬过去
3. 释放旧内存
```

关键结论：

> **扩容后，所有指向旧内存的迭代器、指针、引用全部失效。**

```cpp
int& ref = v[0];
v.push_back(99);      // 可能触发扩容
std::cout << ref;     // 悬空引用，未定义行为
```

### 3.3 为什么 push_back 是"均摊 O(1)"

看起来每次扩容都要搬 n 个元素，很贵。但算总账：

```text
push n 次总拷贝次数 ≈ 1 + 2 + 4 + ... + n < 2n
平均每次 ≈ 2 次操作
```

所以叫**均摊（amortized）O(1)**：偶尔很贵，但长期平均下来是常数。

> 面试常问：“push_back 复杂度？” 答：“均摊 O(1)，单次最坏 O(n)。”

### 3.4 reserve 与 resize

两个函数名字很像，作用完全不同：

```cpp
std::vector<int> a;
a.reserve(10);      // 只申请空间，不改 size，不构造元素
a.resize(5);        // 改 size，新元素被默认构造
```

真实输出（脚本第 2 节）：

```text
  reserve(10) 后: size=0 capacity=10
  resize(5) 后:   size=5 capacity=10
  元素值（int 默认构造为 0）: [0, 0, 0, 0, 0]
  再 push_back(9): size=6 capacity=10（没超过 10 就不会扩容）
```

| 操作 | size | capacity | 构造元素 | 用途 |
|---|---|---|---|---|
| `reserve(n)` | 不变 | ≥ n | 否 | 已知大概数量，提前避免扩容 |
| `resize(n)` | 变成 n | 可能变大 | 是 | 需要真的有 n 个元素 |
| `shrink_to_fit()` | 不变 | 缩到 size | 否 | 释放多余内存（不保证生效） |

`reserve` 的实战价值：

```cpp
std::vector<int> v;
v.reserve(1000);              // 一次分配
for (int i = 0; i < 1000; ++i) v.push_back(i);   // 全程不扩容
```

少了十几次扩容和几千次元素搬运。

### 3.5 push_back 与 emplace_back

```cpp
std::vector<Item> v;
v.push_back(Item("a"));   // 先构造临时对象 → 再移动进 vector
v.emplace_back("b");      // 直接拿 "b" 在 vector 的内存里构造
```

真实输出（脚本第 3 节）：

```text
  push_back(Item("a")):
    构造 Item(a)
    移动 Item(a)
  emplace_back("b"):
    构造 Item(b)
```

差别就是那次**移动**。注意：

- 只在构造开销大时才有意义（比如 `std::string`、大对象）
- 对 `int` 这种没有区别
- 不要为了"看起来高级"硬用 `emplace_back`，它会绕过类型检查（比如 `v.emplace_back(3.14)` 可能被转成 `int` 而不是报错）

### 3.6 迭代器失效：三种情况

| 操作 | 失效范围 |
|---|---|
| `push_back` / `insert` 触发**扩容** | **全部**迭代器、指针、引用 |
| `insert` 未扩容 | 插入位置及之后的迭代器 |
| `erase` | 被删位置及之后的迭代器 |
| `clear` | 全部 |
| `reserve` 导致扩容 | 全部 |

**错误写法**（经典崩溃点）：

```cpp
for (auto it = v.begin(); it != v.end(); ++it) {
    if (*it % 2 == 0) {
        v.erase(it);       // it 失效，下一轮 ++it 是未定义行为
    }
}
```

**正确写法**：用 `erase` 的返回值接住下一个有效迭代器：

```cpp
for (auto it = v.begin(); it != v.end(); ) {
    if (*it % 2 == 0) {
        it = v.erase(it);   // erase 返回删除位置的下一个
    } else {
        ++it;               // 只有没删的时候才 ++
    }
}
```

真实输出：

```text
  迭代器写法删偶数: [1, 3, 5]
```

**erase-remove 惯用法**（条件删除更简洁）：

```cpp
v.erase(std::remove_if(v.begin(), v.end(), [](int x) { return x < 0; }), v.end());
```

为什么必须两段？因为 `std::remove_if` **不删元素，只把要保留的往前挪**，返回新的逻辑结尾：

```text
remove 前:  [3, -1, 4, -2, 5]
remove 后:  [3,  4, 5, -2, 5]     ← size 还是 5，尾部是残渣
                        ↑
                    new_end（真实长度 3）
```

脚本第 4 节的真实输出：

```text
  remove_if 之后、erase 之前: size=5 内容=[3, 4, 5, -2, 5]
      remove_if 返回的位置距离 begin = 3（这才是真实长度）
  erase 之后: [3, 4, 5]
```

`std::remove_if` 返回值必须配 `erase`，这就是"erase-remove 惯用法"的名字来源。

### 3.7 vector 的三个坑

```cpp
// 坑 1：在范围 for 里 push_back（扩容会让迭代器失效）
for (int x : v) {
    if (x < 0) v.push_back(0);   // 未定义行为
}

// 坑 2：保存了元素的引用/指针，后面又插入
int& r = v[0];
v.insert(v.begin(), 100);        // r 可能悬空

// 坑 3：vector<bool> 不是真正的 bool 数组（按位压缩）
std::vector<bool> vb = {true, false};
bool* p = &vb[0];                // 编译错误
auto&& x = vb[0];                // 拿到的是代理对象，不是 bool&
```

坑 1 的正确做法：先把要追加的收集到另一个容器，循环结束后再批量插入。

---

## 4. map / unordered_map / set

### 4.1 底层结构

```text
map（红黑树，有序）                    unordered_map（哈希表，无序）

          50                          ┌───┬───┬───┬───┬───┐
        /    \                        │ 0 │ 1 │ 2 │ 3 │ 4 │  ← 桶
      30      70                      └─┬─┴─┬─┴─┬─┴─┬─┴─┬─┘
     /  \    /  \                       │   │   │   │   │
   20   40  60   80                     ▼   ▼   ▼   ▼   ▼
                                     "a" "b"  …… 链表/链表
查找 O(log n)                          查找 平均 O(1)，最坏 O(n)
```

| 特性 | `map` | `unordered_map` |
|---|---|---|
| 底层 | 红黑树 | 哈希表 |
| 是否有序 | 有序（按 key 升序） | 无序 |
| 查找 / 插入 / 删除 | O(log n) | 平均 O(1)，最坏 O(n) |
| 迭代器稳定性 | 删除只影响当前元素 | rehash 可能全部失效 |
| 自定义规则 | 比较器 `std::less` / lambda | 哈希函数 + 相等函数 |
| 额外开销 | 每节点三个指针 | 桶数组 + 链表指针 |

真实输出（脚本第 6 节）：

```text
  map 遍历:           1 3 5 7 9 （按 key 升序）
  unordered_map 遍历: 7 1 9 3 5 （顺序由哈希决定，与插入顺序无关）
```

注意：`unordered_map` 的顺序**每次运行、每个实现都可能不同**，绝不能依赖它。

### 4.2 `operator[]` 的副作用（最高频坑）

```cpp
std::map<std::string, int> m = {{"apple", 1}, {"banana", 2}};
if (m["durian"]) {          // 不存在 → 直接插入 durian=0
    ...
}
```

真实输出：

```text
  初始 size=2
  用 operator[] 查过 durian 之后 size=3（多了一条）
  用 find 查 durian: 不存在，size 仍为 2
```

`operator[]` 的完整语义：**不存在就插入默认值，再返回引用**。它同时是"读"和"写"。

正确选择：

| 需求 | 写法 | 复杂度 / 副作用 |
|---|---|---|
| 判断是否存在 | `m.find(k) != m.end()` 或 `m.count(k)` | O(log n) / 平均 O(1)，无副作用 |
| 读取已知存在的 key | `m.at(k)` | 不存在抛 `out_of_range` |
| 读取并允许默认值 | `m[k]` | 会插入 |
| 只在不存在时插入 | `m.try_emplace(k, v)`（C++17） | 不会覆盖已有值 |

C++20 有 `m.contains(k)`，语义最清楚。

### 4.3 遍历时删除

`map` / `set` 的红黑树节点不会移动，删一个元素只让**该元素**的迭代器失效：

```cpp
for (auto it = m.begin(); it != m.end(); ) {
    if (it->second % 2 == 1) {
        it = m.erase(it);        // 同样要接住返回值
    } else {
        ++it;
    }
}
```

真实输出：

```text
  删掉奇数 key 之后: 2 4
```

C++11 之前的老写法是 `m.erase(it++)`，现在直接用返回值更安全。

### 4.4 自定义 key

`map` 的 key 必须有"严格弱序"（能用一个 `<` 决定顺序）：

```cpp
struct Point {
    int x, y;
};

struct PointCmp {
    bool operator()(const Point& a, const Point& b) const {
        return a.x != b.x ? a.x < b.x : a.y < b.y;   // 字典序
    }
};

std::map<Point, int, PointCmp> mp;
```

`unordered_map` 的 key 必须有 `==` 和可用的 `std::hash`：

```cpp
struct PointHash {
    std::size_t operator()(const Point& p) const {
        return std::hash<int>()(p.x) * 31 + std::hash<int>()(p.y);
    }
};

std::unordered_map<Point, int, PointHash> ump;
```

### 4.5 set：去重 + 有序

```cpp
std::set<int> s = {3, 1, 4, 1, 5};     // 自动去重并升序：1 3 4 5
s.insert(2);                           // 插入
s.erase(3);                            // 删除
if (s.count(4)) { }                    // 判断存在（0 或 1）
auto it = s.lower_bound(3);            // 第一个 >= 3
```

用途：去重、判断存在、维护有序集合、求前驱后继。

变体：

| 容器 | 特点 |
|---|---|
| `set` | 唯一 + 有序 |
| `multiset` | 可重复 + 有序 |
| `map` | key 唯一 + 有序 |
| `multimap` | key 可重复 + 有序（不支持 `operator[]`） |

`multimap` 没有 `operator[]`，因为它无法决定"重复 key 返回哪一个"；用 `equal_range` 取所有同 key 的元素。

### 4.6 选哪个（一句话）

```text
要按 key 有序遍历 / 要范围查询 → map / set
只按 key 查、不关心顺序、追求快 → unordered_map / unordered_set
元素极少（< 几十个）→ 其实 vector 线性查找更快（缓存友好）
```

---

## 5. 算法 + lambda

### 5.1 算法的统一长相

```cpp
std::算法名(起始迭代器, 结束迭代器, [额外参数]);
```

```cpp
std::sort(v.begin(), v.end());
std::find_if(v.begin(), v.end(), pred);
std::accumulate(v.begin(), v.end(), 0);
```

### 5.2 sort + lambda：必须满足严格弱序

```cpp
std::sort(v.begin(), v.end(), [](int a, int b) {
    return std::abs(a) < std::abs(b);      // ✔ 只用 <
});
```

什么叫**严格弱序**（strict weak ordering）：

```text
不能写 a <= b    // 等号会让 sort 的边界判断出错 → 未定义行为，可能崩溃
不能写 a >  b    // 反着写是"降序"，但通常要写成 b < a 才符合语义
必须保证：cmp(a,a) 为 false（自己不能比自己小）
```

降序的正确写法：

```cpp
std::sort(v.begin(), v.end(), [](int a, int b) { return a > b; });   // ✔ 这也可以
std::sort(v.begin(), v.end(), std::greater<int>());                  // ✔ 更清楚
```

真实输出（脚本第 8 节）：

```text
  按绝对值排序: [-1, 2, 3, 4, -5]
```

### 5.3 sort 与 stable_sort

`sort` 不保证相同 key 的相对顺序；`stable_sort` 保证。

真实输出：

```text
  sort（同分顺序不保证）:        amy(90) gil(90) cat(90) eve(90) dan(80) ...
  stable_sort（同分保持原序）:   amy(90) cat(90) eve(90) gil(90) bob(80) ...
```

代价：`stable_sort` 通常更慢、更占内存（需要额外缓冲）。只有"同分保持原顺序"是需求时才用。

### 5.4 查找与判断

```cpp
std::vector<int> v = {3, -1, 4, -5, 2};

// 找值
auto it = std::find(v.begin(), v.end(), 4);        // 找不到返回 end()

// 找条件
auto neg = std::find_if(v.begin(), v.end(), [](int x) { return x < 0; });
if (neg != v.end()) std::cout << *neg;             // 输出 -1

// 计数
int odds = std::count_if(v.begin(), v.end(), [](int x) { return x % 2 != 0; });   // 3

// 存在判断（找到就停，比 count 更省）
bool any_neg = std::any_of(v.begin(), v.end(), [](int x) { return x < 0; });      // true
bool all_pos = std::all_of(v.begin(), v.end(), [](int x) { return x > 0; });      // false
bool none_zero = std::none_of(v.begin(), v.end(), [](int x) { return x == 0; });  // true
```

关键：**所有"找"的算法都返回迭代器，找不到返回 `end()`**，永远用 `!= end()` 判断，不要和 `nullptr` 比。

### 5.5 accumulate：初值类型决定结果类型

```cpp
std::vector<int> scores = {1, 2, 3, 4};

int bad = std::accumulate(scores.begin(), scores.end(), 0) / 4;      // 2（整数除法）
double good = std::accumulate(scores.begin(), scores.end(), 0.0) / 4; // 2.5
```

真实输出：

```text
  平均值的坑（1+2+3+4）/4: int 版本=2，double 版本=2.5
```

原因：`accumulate` 的**累加变量类型由第三个参数决定**。初值写 `0` 就是 `int`，整个累加过程都在整数里进行。

其他坑：

```cpp
std::accumulate(v.begin(), v.end(), 0);        // 求和可能 int 溢出
std::accumulate(v.begin(), v.end(), 0LL);      // 用 long long 接
std::accumulate(words.begin(), words.end(), std::string{});  // 拼接字符串，初值不能写 ""
```

### 5.6 transform

```cpp
std::vector<int> squared;
squared.reserve(v.size());
std::transform(v.begin(), v.end(), std::back_inserter(squared), [](int x) { return x * x; });
```

真实输出：

```text
  transform 平方: [9, 1, 16, 25, 4]
```

注意必须用 `back_inserter`（它调用 `push_back`），不能直接传 `squared.begin()`——目标区间没有预留元素，会越界。

### 5.7 remove 与 erase 的分工

```text
remove / remove_if：把要保留的元素往前挪，返回新结尾，【不改 size】
erase：真正抹掉 [new_end, end) 这段，改变 size
```

所以永远成对出现：

```cpp
v.erase(std::remove(v.begin(), v.end(), 0), v.end());          // 删所有 0
v.erase(std::remove_if(v.begin(), v.end(), pred), v.end());     // 按条件删
```

### 5.8 lower_bound / upper_bound

前提：**区间必须已排序**。

```cpp
std::vector<int> s = {10, 20, 20, 30, 40};
//                        ↑lo(20) ↑hi(20)
auto lo = std::lower_bound(s.begin(), s.end(), 20);   // 第一个 >= 20
auto hi = std::upper_bound(s.begin(), s.end(), 20);   // 第一个 > 20
```

```text
lower_bound(20) → 下标 1
upper_bound(20) → 下标 3
20 出现的次数 = hi - lo = 2
```

真实输出与上表一致。

| 函数 | 含义 |
|---|---|
| `lower_bound(x)` | 第一个 **≥ x** 的位置 |
| `upper_bound(x)` | 第一个 **> x** 的位置 |
| `equal_range(x)` | 返回 `{lower, upper}` |
| `binary_search(x)` | 只回答"在不在" |

用途：在有序数组里找插入位置、统计某个值出现次数、找前驱后继。

---

## 6. 容器适配器：stack / queue / priority_queue

它们不是新容器，而是**在别的容器上包一层接口**（默认 `deque` 或 `vector`）。

```cpp
std::stack<int> st;
st.push(1); st.top(); st.pop();          // 后进先出，没有迭代器

std::queue<int> q;
q.push(1); q.front(); q.back(); q.pop(); // 先进先出，没有迭代器
```

**都没有迭代器**，也不能遍历。这是刻意的：适配器只暴露它该有的操作。

### priority_queue：默认大根堆

```cpp
std::priority_queue<int> max_heap;                                   // 大根堆，top 是最大值
std::priority_queue<int, std::vector<int>, std::greater<int>> min_heap;  // 小根堆
```

真实输出：

```text
  大根堆 top=5
  小根堆 top=1
```

### 为什么求 Top K 要用小根堆

需求：从 n 个数里找最大的 k 个。

```text
用小根堆维护"当前最大的 k 个"：

  堆里始终只有 k 个元素，堆顶是这 k 个里【最小】的
  新元素 > 堆顶 → 弹掉堆顶，放入新元素
  新元素 <= 堆顶 → 直接丢弃

  最后的堆里就是最大的 k 个
```

复杂度 O(n log k)，空间 O(k)。如果用大根堆存所有 n 个再弹 k 次，是 O(n log n) + O(n) 空间。

真实输出：

```text
  最大的 3 个: [9, 8, 7]
```

---

## 补充：其余容器速览

> 前面重点讲了 `vector` / `map` / `unordered_map` / `set` / 三个适配器。剩下这几个容器按 80/20 原则只记用途和复杂度，够用即可，不需要像 `vector` 那样吃透。

### deque：双端队列

```text
结构：多块连续内存拼接（不是一整块，也不是链表）
头部 push_front / pop_front → O(1)
尾部 push_back / pop_back  → O(1)
随机访问 v[i]              → O(1)（略慢于 vector）
中间插入删除               → O(n)
```

什么时候用：**需要头部也高效插入**时。`queue` / `stack` 的默认底层就是它。

```cpp
#include <deque>
std::deque<int> d;
d.push_back(1);
d.push_front(0);     // vector 做不到 O(1) 头插
std::cout << d[0] << " " << d[1];
```

### list：双向链表

```text
结构：每个节点独立分配，靠前后指针连起来
已知位置的插入/删除 → O(1)（迭代器不失效）
随机访问 / 下标      → 不支持（v[i] 不存在）
查找                 → O(n)
额外开销             → 每节点 2 个指针 + 分散内存（缓存不友好）
```

什么时候用：**频繁在中间插入删除，而且手里已经握着迭代器**。典型就是第 5 章 LRU 里用 `list` 维护"最近使用顺序"，`splice` 能做到 O(1) 搬节点。

```cpp
#include <list>
std::list<int> lst = {1, 2, 3};
auto it = lst.begin();
++it;
lst.insert(it, 9);      // O(1)，且不影响其他迭代器
lst.erase(it);          // O(1)
```

注意：`list` 也自带 `sort()` 成员函数（不能用 `std::sort`，因为它没有随机访问迭代器），但**很慢**，一般先把数据倒进 `vector` 排完再倒回来。

### forward_list：单向链表

只存 `next`，省掉一半指针，但只能从头插入、只能朝一个方向遍历。用得少，知道有它即可。

### std::array：定长数组

```text
大小在编译期就固定，不分配堆内存，和 C 数组一样快，但有标准接口
```

```cpp
#include <array>
std::array<int, 4> a = {1, 2, 3, 4};   // 大小必须写死
std::cout << a.size();                  // 4
// a.push_back(5);                      // 编译错误：没有 push_back
```

什么时候用：**大小编译期已知**、又想要 `vector` 那套接口（`size()`、迭代器、`at()`）时。放在栈上/对象里比 `vector` 少一次堆分配。

### string：就是"加强版 vector\<char\>"

底层和 `vector<char>` 一样是连续内存，但额外提供字符串 API：

```cpp
std::string s = "hello";
s += " world";               // 拼接
s.find("lo");                // 查找子串
s.substr(1, 3);              // 子串
s.c_str();                   // 转 C 风格 const char*（以 '\0' 结尾）
```

两个要点：

1. **SSO（小字符串优化）**：短字符串直接存在对象内部，不 new 内存
2. `c_str()` 返回的指针**不能在 `s` 被修改后继续使用**（可能指向旧内存）

```cpp
const char* p = s.c_str();
s += "……";                   // 可能触发重新分配
std::cout << p;              // 悬空
```

## 7. 复杂度速查

| 容器 | 随机访问 | 查找 | 插入 | 删除 | 有序 |
|---|---|---|---|---|---|
| `vector` | O(1) | O(n) | 尾部均摊 O(1)，中间 O(n) | 尾部 O(1)，中间 O(n) | 否 |
| `deque` | O(1) | O(n) | 头尾 O(1) | 头尾 O(1) | 否 |
| `list` | 不支持 | O(n) | O(1)（已有迭代器） | O(1)（已有迭代器） | 否 |
| `map` / `set` | 不支持 | O(log n) | O(log n) | O(log n) | 是 |
| `unordered_map` / `unordered_set` | 不支持 | 平均 O(1) | 平均 O(1) | 平均 O(1) | 否 |
| `stack` / `queue` | 不支持 | — | O(1) | O(1) | — |
| `priority_queue` | 不支持 | O(1) 看堆顶 | O(log n) | O(log n) | 半有序 |

### 选容器决策树

```text
需要按下标随机访问？
├─ 是 → vector（默认首选，缓存最友好）
└─ 否
   ├─ 需要按 key 快速查询？
   │   ├─ 要按 key 有序 → map / set
   │   └─ 只要快、不要顺序 → unordered_map / unordered_set
   ├─ 只在两端操作 → deque / queue / stack
   ├─ 要频繁在中间插入删除，且已持有迭代器 → list
   └─ 每次取最大/最小 → priority_queue
```

---

## 8. 十二个坑速查

| 坑 | 后果 | 正确做法 |
|---|---|---|
| `for (auto it = ...; ++it) v.erase(it);` | 未定义行为 | `it = v.erase(it)` |
| `std::remove` 后忘记 `erase` | 元素没删掉 | `v.erase(std::remove(...), v.end())` |
| `m[k]` 当"只检查"用 | 误插入新元素 | `find` / `count` / `at` |
| 循环里 `push_back` | 迭代器失效 / 死循环 | 先收集，循环后插入 |
| `sort` 里写 `<=` | 未定义行为，可能崩溃 | 只写 `<` |
| `accumulate` 初值写 `0` 求和 | int 溢出 / 丢小数 | `0LL`、`0.0` |
| 范围 for 用 `auto` 改元素 | 改的是副本 | `auto&` |
| 扩容后还用旧引用 | 悬空 | 扩容前先取用，或先 `reserve` |
| `unordered_map` 依赖遍历顺序 | 结果不稳定 | 需要顺序就用 `map` |
| `transform` 写到 `begin()` | 越界 | `back_inserter` |
| `lower_bound` 用未排序区间 | 结果错误（不报错） | 先 `sort` |
| `priority_queue` 求 Top K 用大根堆 | 复杂度/空间变差 | 小根堆存 k 个 |

---

## 9. 自测（先自己答，再看第 10 节）

1. `size` 和 `capacity` 分别是什么？
2. 为什么 `push_back` 是均摊 O(1)？
3. `reserve(10)` 之后 `size` 是多少？`resize(10)` 呢？
4. `v.push_back` 触发扩容后，哪些东西会失效？
5. 写出正确的"删除所有偶数"的循环。
6. `std::remove_if` 为什么不能单独完成删除？
7. `map` 和 `unordered_map` 的底层、复杂度、有序性各是什么？
8. `m[k]` 有什么副作用？想只检查不插入该用什么？
9. `sort` 的比较器为什么不能写 `<=`？
10. `accumulate` 的第三个参数为什么重要？
11. `lower_bound` 和 `upper_bound` 分别返回什么？怎么用它数出现次数？
12. 求 Top K 为什么用小根堆？复杂度是多少？

---

## 10. 参考答案

1. `size` 是元素个数；`capacity` 是已分配内存能容纳的元素个数，`capacity >= size`。
2. 扩容按倍数增长，n 次 push 的总搬运次数小于 2n，平均到每次是常数。
3. `reserve(10)` 后 `size == 0`（只改容量，不构造元素）；`resize(10)` 后 `size == 10`（新元素默认构造）。
4. 所有指向旧内存的**迭代器、指针、引用**全部失效。
5. `for (auto it = v.begin(); it != v.end();) { if (*it % 2 == 0) it = v.erase(it); else ++it; }`
6. 它只把保留的元素前移并返回新逻辑结尾，`size` 不变，尾部是残渣；必须再用 `erase(new_end, end())` 真正截断。
7. `map`：红黑树、O(log n)、有序；`unordered_map`：哈希表、平均 O(1) 最坏 O(n)、无序，rehash 会让迭代器失效。
8. 不存在就插入默认值（`int` 为 0）；应改用 `find`、`count`、`at` 或 `try_emplace`。
9. 严格弱序要求 cmp(a,a)==false，`<=` 会破坏这一条，导致 sort 内部判断失去一致性，行为未定义。
10. 累加变量的类型由第三个参数决定，写 `0` 就全程整数运算，会截断小数、可能溢出。
11. `lower_bound` 返回第一个 `>= x` 的位置；`upper_bound` 返回第一个 `> x` 的位置；两者相减即为 x 出现次数。
12. 小根堆堆顶是当前 k 个里最小的，新元素大于堆顶才替换，堆始终只存 k 个：时间 O(n log k)，空间 O(k)。

---

## 11. 一页记忆卡

```text
迭代器     半开区间 [begin, end)，end 不指向元素
vector     连续内存，size=已用，capacity=已申请；扩容让一切失效
reserve    只改容量，不构造元素
resize     改 size，构造/销毁元素
emplace   原地构造，省一次移动
erase     返回下一个迭代器；remove 只挪不删，必须配 erase
map        红黑树，有序，O(log n)，operator[] 会插入
unordered  哈希，无序，均摊 O(1)，别依赖遍历顺序
sort       比较器只写 <；要稳定用 stable_sort
accumulate 初值定类型，0 和 0.0 天差地别
lower/upper  第一个 >= x / 第一个 > x，前提是已排序
priority_queue 默认大根堆；Top K 用小根堆，O(n log k)
```
