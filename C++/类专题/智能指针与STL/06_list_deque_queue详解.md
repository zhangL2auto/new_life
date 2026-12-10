# 第 6 章：`std::list`、`std::deque` 与 `std::queue` 详解（零基础版）

> 本文所有代码块都能直接编译运行（`clang++ -std=c++17`），文中 `输出` 是实测结果，不是编造的。
>
> **一句话**：
> `list` = **散落的盒子用绳子串起来**，插删 O(1)，但寻址 O(n)；
> `deque` = **分段连续的数组 + 一个目录**，两头插删 O(1)，还支持随机访问；
> `queue` = **在 `deque` 上开两个口**，一头进一头出，只能看队头，不能遍历。

---

## 0. 先建立直觉：三种容器的内存长什么样

理解容器，本质是理解它**内存怎么摆**。摆法决定了它擅长什么、害怕什么。

### 0.1 `vector`：一排紧密排列的格子

```text
vector<int> v{1,2,3,4};

    0x1000  0x1004  0x1008  0x100c
   ┌───────┬───────┬───────┬───────┬─ ─ ─ ─ ┐
   │   1   │   2   │   3   │   4   │ 空余容量 │
   └───────┴───────┴───────┴───────┴─ ─ ─ ─ ┘
   ↑
   v.data()
```

- **优点**：地址连续 → `v[i]` 一条加法指令就到位；CPU 缓存预取高效
- **缺点**：**头部插入要整体搬家**（O(n)）；容量满了要重新分配整块内存

### 0.2 `list`：散落在堆上的盒子，用绳子串起来

```text
std::list<int> l{1, 2, 3};      // 三个节点各自 new，地址毫不相邻

       0x5f10            0x7a30            0x2c80
   ┌──────────┐      ┌──────────┐      ┌──────────┐
   │ prev=空  │ ←──→ │prev=0x5f │ ←──→ │prev=0x7a │
   │ data=1   │      │ data=2   │      │ data=3   │
   │ next=0x7a│ ───→ │next=0x2c │ ───→ │ next=空  │
   └──────────┘      └──────────┘      └──────────┘
      ↑
   l.begin()                                    l.end()
                                          （"末尾之后"的位置）
```

- **优点**：插入/删除**只改两根指针**，不搬任何元素
- **缺点**：`l[2]` 不存在——"第 2 个"在哪个地址根本算不出来，只能跟着 `next` 走两步（O(n)）；节点分散，缓存命中率差

### 0.3 `deque`：分段连续的数组 + 一个"中控目录"

```text
std::deque<int> d;      // 逻辑上是一条长数组，物理上是若干小块

        中控数组（map）
     ┌───────────────┐
     │  ptr ─────────┼──→ ┌────┬────┬────┬────┐   块 0（已用一半）
     │  ptr ─────────┼──→ ┌────┬────┬────┬────┐   块 1（满）
     │  ptr ─────────┼──→ ┌────┬────┬────┬────┐   块 2（已用一半）
     │  ptr ─────────┼──→ ...
     └───────────────┘
        ↑ 这块指针数组本身，也会在两端不够时"向外扩容"
```

关键洞察：**`deque` 不是"一整块连续内存"，而是"很多块连续内存 + 一层索引"**。

所以：
- 两头插入 → 往块的空位里塞，块用完了就新分配一块挂上去 → **O(1) 摊销**
- 随机访问 → 先算在哪一块，再算块内偏移 → **两次访存**，比 `vector` 慢一点，但仍是 O(1)
- 中间插入 → 还是要搬元素，而且搬得更麻烦 → **O(n)**，比 `vector` 还慢

---

## 1. `std::list`

### 1.1 它到底是什么

`std::list` 是**双向链表**：

- 每个元素是一个独立 `new` 出来的节点
- 节点里有 `prev`、`next` 两个指针和一份数据
- 头尾各有一个**哨兵节点**（sentinel），让"空链表"和"只有一个元素"不用特判

```text
带头哨兵的 list（libstdc++ 的实现思路）

  ┌──────────┐     ┌──────────┐     ┌──────────┐     ┌──────────┐
  │  哨兵    │ ←─→ │  data=1  │ ←─→ │  data=2  │ ←─→ │  哨兵    │
  │ (header) │     │          │     │          │     │ (header) │
  └──────────┘     └──────────┘     └──────────┘     └──────────┘
```

注意 `end()` **不是元素**，它是"最后一个元素之后"的位置，指向哨兵。这就是为什么 `prev(l.end())` 能拿到最后一个元素。

### 1.2 能力清单

| 能做（都是它的强项） | 不能做（别试） |
|---|---|
| `push_front` / `push_back`，O(1) | `l[i]` —— **没有 `operator[]`** |
| `insert` / `erase`（已有迭代器位置时）O(1) | `it + 3` —— 迭代器**没有 `+`**，只有 `++`/`--` |
| `splice` 搬运节点，O(1) | `std::sort` —— 要求随机访问迭代器 |
| 成员 `sort` / `merge` / `unique` / `remove` | `std::lower_bound` 二分 —— 同上 |
| 迭代器除被删者外**永不失效** | `data()` 取连续内存 |
| `front()` / `back()`，O(1) | 缓存友好的遍历（节点分散） |

记忆法：**`list` 只有"链"的能力，没有"数组"的能力**。凡是需要按下标、需要连续内存、需要二分的，一律不行。

### 1.3 迭代器稳定性：`list` 最大的卖点

`list` 的迭代器本质上是**节点地址**。节点从不被搬动（`splice` 也只改指针），所以地址恒定。

实测：

```cpp
#include <iostream>
#include <list>
using namespace std;

int main() {
    list<int> l{10, 20, 30, 40};

    auto it20 = next(l.begin(), 1);      // 指向 20
    cout << "保存时 *it20 = " << *it20 << "\n";

    l.push_front(0);                     // 头部插入
    l.push_back(50);                     // 尾部插入
    l.remove(30);                        // 删掉别的元素

    cout << "折腾之后 *it20 = " << *it20 << "\n";
}
```

输出：

```text
保存时 *it20 = 20
折腾之后 *it20 = 20
```

**`it20` 依然有效，依然指向 20。** 换成 `vector`，只要触发一次扩容，`it20` 立刻变成野指针。

> **这就是 LRU Cache 能把 `list` 迭代器长期存在哈希表里的根本原因**：后面无论怎么插入、怎么 `splice`，那个迭代器始终指着同一个节点。（详见 [05b_LRU详解.md](05b_LRU详解.md) 12.3 节）

### 1.4 例子 1：基本操作

```cpp
#include <iostream>
#include <list>
using namespace std;

int main() {
    list<int> l{1, 2, 3, 4, 5};

    l.push_front(0);          // 头插
    l.push_back(6);           // 尾插

    for (int x : l) cout << x << " ";
    cout << "\n";

    cout << "front=" << l.front()
         << " back="  << l.back()
         << " size="  << l.size() << "\n";
}
```

输出：

```text
0 1 2 3 4 5 6
front=0 back=6 size=7
```

注意：`l.front()` 和 `l.back()` 是**引用**，可以写 `l.front() = 99;` 直接改值。但 `l.begin()` 是迭代器，要写 `*l.begin() = 99;`。

### 1.5 例子 2：`splice` —— 三种形式（`list` 的独门武器）

`splice` = **拼接/绞接**：把节点从一处**摘下来**，挂到另一处。**不拷贝、不分配、不析构**，只改几根指针。

```cpp
#include <iostream>
#include <list>
using namespace std;

int main() {
    list<int> a{1, 2, 3, 4, 5};
    list<int> b{7, 8, 9};

    // ① 单个节点：把 a 里的 3 搬到 a 最前面
    auto it3 = next(a.begin(), 2);
    a.splice(a.begin(), a, it3);
    for (int x : a) cout << x << " ";   // 3 1 2 4 5
    cout << "\n";

    // ② 整条链：把 b 全部搬到 a 尾部（b 变空，节点没销毁，只是换了主人）
    a.splice(a.end(), b);
    for (int x : a) cout << x << " ";   // 3 1 2 4 5 7 8 9
    cout << "\nb.size=" << b.size() << "\n";

    // ③ 区间：把 a 中 [下标2, 下标4) 这段（即 2 4）搬到最前面
    auto first = next(a.begin(), 2);
    auto last  = next(a.begin(), 4);
    a.splice(a.begin(), a, first, last);
    for (int x : a) cout << x << " ";   // 2 4 3 1 5 7 8 9
    cout << "\n";
}
```

输出：

```text
3 1 2 4 5
3 1 2 4 5 7 8 9
b.size=0
2 4 3 1 5 7 8 9
```

**参数记忆法**：第一个参数永远是"**目标位置**"（插到它之前），和 `insert` 的签名习惯一致。

复杂度表：

| 形式 | 复杂度 |
|---|---|
| `splice(pos, other)` 整条 | **O(1)** |
| `splice(pos, other, it)` 单个 | **O(1)** |
| `splice(pos, other, first, last)` **跨容器** | **O(1)** |
| `splice(pos, other, first, last)` **同容器内** | O(区间长度) |

#### `splice` 为什么比 `erase + insert` 便宜

```cpp
// 做法 A：erase + insert
auto v = *it;
l.erase(it);              // 析构节点、释放内存
l.push_front(v);          // 分配新节点、拷贝构造

// 做法 B：splice
l.splice(l.begin(), l, it);   // 只改 4 根指针
```

| 做法 | 做了什么 | 代价 |
|---|---|---|
| `erase` + `push_front` | 析构 → 分配 → 拷贝构造 | 两次拷贝 + 一次分配释放，元素是 `string` 时非常贵 |
| `splice` | 只改指针，节点原地不动 | 零拷贝、零分配 |

#### 三个必须注意的点

1. **`pos == it` 是合法的 no-op**，标准明确保证。所以根本不用写 `if (it != l.begin())` 的特判。
2. **同容器区间版，`pos` 不能落在 `[first, last)` 内**，否则未定义行为。
3. 区间是**半开**的 `[first, last)`，`last` 本身不搬。

> **典型应用**：LRU Cache 的 `touch()` 函数就是一行
> ```cpp
> items_.splice(items_.begin(), items_, it);   // 把节点挪到最前 = 标记为"刚用过"
> ```

### 1.6 例子 3：`sort` / `merge` / `unique`（成员版，不是算法版）

```cpp
#include <iostream>
#include <list>
using namespace std;

void show(const char* tag, const list<int>& l) {
    cout << tag << ": ";
    for (int x : l) cout << x << " ";
    cout << "\n";
}

int main() {
    list<int> a{3, 1, 2};
    a.sort();                     // 成员 sort（链表归并排序）
    show("4a sort", a);

    list<int> b{5, 4};
    b.sort();
    a.merge(b);                   // 有序合并，同样是"搬节点"，不是拷贝
    show("4b merge", a);
    cout << "b.size=" << b.size() << "\n";

    list<int> c{1, 1, 2, 3, 3, 3};
    c.unique();                   // 去掉相邻重复
    show("4c unique", c);
}
```

输出：

```text
4a sort: 1 2 3
4b merge: 1 2 3 4 5
b.size=0
4c unique: 1 2 3
```

要点：

- **必须用成员 `sort`**，`std::sort(l.begin(), l.end())` 编译不过（需要随机访问迭代器）
- 成员 `sort` 是**归并排序**（依赖 `splice` 搬节点），O(n log n)，但常数比 `vector` 的 `sort` 大得多
- `merge` 也把 `b` 的**节点搬空**了，`b.size()` 变成 0

### 1.7 坑：`l.remove(2)` 和 `std::remove(...)` 完全不是一回事

```cpp
#include <iostream>
#include <list>
#include <algorithm>
using namespace std;

void show(const char* tag, const list<int>& l) {
    cout << tag << ": ";
    for (int x : l) cout << x << " ";
    cout << "\n";
}

int main() {
    list<int> a{1, 2, 3, 2, 1};
    a.remove(2);                          // 成员函数：真的删掉
    show("5a l.remove(2)", a);
    cout << "size=" << a.size() << "\n";  // 3

    list<int> b{1, 2, 3, 2, 1};
    auto ne = std::remove(b.begin(), b.end(), 2);   // 算法：只搬值，不删节点
    show("5b std::remove", b);
    cout << "size=" << b.size()
         << " 逻辑size=" << distance(b.begin(), ne) << "\n";

    b.erase(ne, b.end());                 // 补齐最后一步
    show("5c erase 之后", b);
}
```

实测输出（libc++）：

```text
5a l.remove(2): 1 3 1
size=3
5b std::remove: 1 3 1 2 1
size=5 逻辑size=3
5c erase 之后: 1 3 1
```

关键对比：

| | `l.remove(2)`（成员） | `std::remove(...)`（算法） |
|---|---|---|
| 怎么实现 | 遍历 + 逐个 `erase` | 把不匹配的**往前搬**，覆盖匹配的 |
| `size()` 变了吗 | **变了**（3） | **没变**（还是 5） |
| 尾部剩下的 | 无 | **残留垃圾值**（输出里的 `2 1` 是旧数据，内容未指定） |
| 要不要配合 `erase` | 不用 | **必须** `erase(newEnd, end())` |

> **根本原因**：`std::remove` 只拿到两个迭代器，**不知道容器是谁**，无法修改 `size`。而成员函数知道自己是 `list`，删完顺手就能摘节点、改 `size`。
>
> 顺带一提：对 `list` 来说 `std::remove` 反而更慢（元素要"搬值"），`l.remove()` 才是正解。erase-remove 惯用法是给 `vector` 用的。

### 1.8 什么时候**不该**用 `list`（最容易被忽略）

教科书常说"`list` 插入删除 O(1)，所以比 `vector` 快"——**这句话在真实硬件上是错的**。

| 代价 | 说明 |
|---|---|
| 每个节点一次独立 `malloc` | 分配开销 + 内存碎片，`vector` 是一次性大块分配 |
| 每个节点多两个指针 | 64 位下 `list<int>` 一个节点 24 字节，存 4 字节数据，**开销 500%** |
| 遍历时地址跳跃 | CPU 缓存行（64 字节）命中率极低，每次几乎都要访存 |
| 不支持随机访问 | 无法二分、无法批量处理 |

实测经验：**在一亿个 `int` 上顺序遍历，`vector` 通常比 `list` 快 5~20 倍**，即使 `list` 的"插入"是 O(1)。

**`list` 真正合理的场景**：

1. 元素**很大**（`string`、大结构体），搬家成本 >> 指针开销
2. 需要**迭代器长期有效**（LRU Cache 就是典型）
3. 持有中间位置迭代器，**频繁在中间插删**
4. 需要 `splice` 这种"搬节点不动内容"的能力

### 1.9 `list` 小结

| 操作 | 复杂度 |
|---|---|
| `push_front` / `push_back` / `pop_front` / `pop_back` | O(1) |
| `insert` / `erase`（已有迭代器） | O(1) |
| `splice` | O(1)（同容器区间版 O(k)） |
| `front` / `back` | O(1) |
| 查找 / `l[i]` | O(n)（**没有 `operator[]`**） |
| `sort` / `merge` | O(n log n) / O(n) |
| 空间 | 每元素 2 指针 + 数据 |

---

## 2. `std::deque`

### 2.1 它是什么：分段连续 + 中控目录

`deque` = **double-ended queue**（双端队列）。

它的设计目标是：**既要两头 O(1) 插删，又要支持随机访问**。单靠一块连续内存做不到（头部插入要整体搬家），所以它拆成了两层：

```text
第一层：中控数组（一段指针数组）
  ┌──────┬──────┬──────┬──────┬──────┐
  │ p0   │ p1   │ p2   │ p3   │ ...  │
  └──┬───┴──┬───┴──┬───┴──┬───┴──────┘
     ↓      ↓      ↓      ↓
第二层：每块都是固定大小的连续数组
  ┌────┬────┬────┐
  │ 1  │ 2  │ 3  │   ← 块 0
  └────┴────┴────┘
  ┌────┬────┬────┐
  │ 4  │ 5  │ 6  │   ← 块 1
  └────┴────┴────┘
```

- **块大小**是编译期固定的（libstdc++ 约 512 字节 / 块，libc++ 约 4096 字节 / 块），**元素越大，每块放的越少**
- 中控数组本身在两端的块用完后，会**整体重新分配并复制指针**（只复制指针，不复制元素，所以很便宜）
- 元素**从不搬家**——新元素只是被放进某块的某个空位

> 结论：**`deque` 的"连续"是逻辑连续，物理上分块**。这就是为什么它两头插删快，却又不能 `data()`。

### 2.2 和 `vector` 的核心差别

| 维度 | `vector` | `deque` |
|---|---|---|
| 内存布局 | **一整块**连续 | **分段连续** + 中控指针数组 |
| `push_back` | 摊销 O(1)，**扩容时要搬所有元素** | 摊销 O(1)，**只分配新块，不搬旧元素** |
| `push_front` | **O(n)**，整体后移 | **O(1)** ★ |
| `pop_front` | **O(n)** | **O(1)** ★ |
| 随机访问 `d[i]` | 一次访存（最快） | **两次访存**（先找块，再找块内偏移），稍慢 |
| `data()` | ✅ 有 | ❌ **没有**（不是一整块） |
| `reserve()` / `capacity()` | ✅ 有 | ❌ **没有**（分段结构，无此概念） |
| 中间 `insert`/`erase` | O(n)，但搬家连续、很快 | O(n)，且要跨块搬，**比 `vector` 还慢** |
| 迭代器失效（尾部插入） | 扩容时**全部失效** | **全部迭代器失效**，但**引用/指针有效** |
| 空间开销 | 几乎为 0（可能浪费尾部容量） | 每块可能有少量浪费 + 中控数组 |

一句话：**`vector` 是"一个仓库"，`deque` 是"一排小仓库 + 一个总目录"。**

### 2.3 失效规则（最容易记错，务必单独记）

这是 `deque` 最反直觉的地方：**引用有效，但迭代器全废**。

| 操作 | 迭代器 | 引用 / 指针 |
|---|---|---|
| `push_front` / `push_back` | **全部失效** | **仍有效** |
| 中间 `insert` | **全部失效** | 除了 `pos == begin()` 或 `pos == end()` 的情况外，也失效 |
| 中间 `erase` | **全部失效** | 删除首尾元素时，只有被删元素的引用失效 |
| `pop_front` / `pop_back` | 只有**被删元素**的迭代器失效 | 同上 |

**为什么引用还能有效？** 因为 `deque` 从头到尾**不搬元素**——插入只是往块的空位里塞，旧元素一直在原地址上。而迭代器内部记着"我属于哪个块、块内第几个"，中控数组一旦重新分配，旧迭代器的"块归属"就全乱了，只能全部作废。

> 对比 `vector`：扩容时元素**真的搬家了**，所以引用和迭代器**一起失效**。

这一点在面试里几乎必问，`vector` 和 `deque` 的失效规则**方向刚好相反**。

### 2.4 例子 1：两头操作

```cpp
#include <iostream>
#include <deque>
using namespace std;

int main() {
    deque<int> d{2, 3, 4};

    d.push_front(1);      // 头部插入 O(1) —— 这是 vector 做不到的
    d.push_back(5);       // 尾部插入 O(1)

    for (int x : d) cout << x << " ";
    cout << "\n";

    cout << "d[0]=" << d[0] << " back=" << d.back() << "\n";

    d.pop_front();
    d.pop_back();
    for (int x : d) cout << x << " ";
    cout << "\n";
}
```

输出：

```text
1 2 3 4 5
d[0]=1 back=5
2 3 4
```

### 2.5 例子 2：引用稳、迭代器不稳

```cpp
#include <iostream>
#include <deque>
using namespace std;

int main() {
    deque<int> d{0, 1, 2, 3, 4, 5, 6, 7};

    int& r  = d[5];       // 拿到第 5 个元素的引用
    int* p  = &d[5];      // 拿到它的地址

    d.push_front(-1);     // 头部插入

    cout << "r=" << r
         << "  d[6]=" << d[6]
         << "  地址相同=" << (p == &d[6]) << "\n";
}
```

输出：

```text
r=5  d[6]=5  地址相同=1
```

发生了什么：

```text
插入前：  d = [0 1 2 3 4 5 6 7]
                     ↑ 引用 r 和地址 p 指向这里（下标 5）

push_front(-1) 后：
          d = [-1 0 1 2 3 4 5 6 7]
                           ↑ 元素"5"还在原来的地址上，只是下标从 5 变成了 6

所以：r 依然读出 5，&d[6] 也依然是同一个地址 ✅
      但此时如果想用"插入前保存的迭代器"，行为是未定义的 ❌
```

**实践建议**：用 `deque` 时，**不要跨插入操作保存迭代器**，但如果只想引用某个元素，`deque` 比 `vector` 更安全（`vector` 扩容会把引用也弄失效）。

### 2.6 例子 3：滑动窗口最大值（`deque` 的经典用法）

这是 `deque` 最值得掌握的算法场景——**单调队列**。

```cpp
#include <iostream>
#include <deque>
#include <vector>
using namespace std;

int main() {
    vector<int> v{1, 3, -1, -3, 5, 3, 6, 7};
    int k = 3;

    deque<int> dq;        // 存"下标"，且下标对应的值从队头到队尾单调递减
    vector<int> res;

    for (int i = 0; i < (int)v.size(); ++i) {
        // ① 队头过期（已经滑出窗口）→ 弹出
        if (!dq.empty() && dq.front() <= i - k) dq.pop_front();

        // ② 队尾比我小 → 它永远不可能成为最大值了，扔掉（从尾部弹）
        while (!dq.empty() && v[dq.back()] <= v[i]) dq.pop_back();

        // ③ 当前元素入队尾
        dq.push_back(i);

        // ④ 窗口形成后，队头就是最大值
        if (i >= k - 1) res.push_back(v[dq.front()]);
    }

    for (int x : res) cout << x << " ";
    cout << "\n";
}
```

输出：

```text
3 3 5 5 6 7
```

**为什么必须用 `deque` 而不是 `vector` 或 `queue`？**

| 需要的能力 | 谁能提供 |
|---|---|
| 队头弹出（元素过期） | `pop_front` |
| 队尾弹出（干掉更小的） | `pop_back` |
| 队尾入队 | `push_back` |
| 访问队头最大值 | `front` |

`queue` 只能尾进头出，**没有 `pop_back`**，做不了第 ② 步。只有 `deque`（和 `list`）同时支持两头弹。而 `list` 又慢又费内存，所以 `deque` 是最优解。

这就是"单调队列"这种数据结构的教科书实现。

### 2.7 为什么 `queue` 默认底层是 `deque`，`stack` 也是

```cpp
template <class T, class Container = deque<T>> class queue;   // 默认 deque
template <class T, class Container = deque<T>> class stack;   // 默认 deque
```

| 适配器 | 需要的操作 | 为什么不用 `vector` |
|---|---|---|
| `queue` | `push_back` + `pop_front` | `vector` **没有 `pop_front`**，做不到 ❌ |
| `stack` | `push_back` + `pop_back` | `vector` 完全够用 ✅（`stack<T, vector<T>>` 是合法的） |
| `priority_queue` | 随机访问 + 堆调整 | 默认 `vector`（需要随机访问，`deque` 也行但没必要） |

所以：**`stack` 底层换成 `vector` 完全没问题，`queue` 底层绝不能是 `vector`**——这是面试爱考题。

> `queue` / `stack` / `priority_queue` 的完整用法与常见坑，见下一节（第 3 节）。

### 2.8 什么时候选 `deque`

| 场景 | 建议 |
|---|---|
| 需要在**头部频繁插入/删除** | ✅ `deque`（`vector` 是 O(n)） |
| 需要**随机访问** + 两端操作 | ✅ `deque` |
| **滑动窗口 / 单调队列** | ✅ `deque`（必须两头操作） |
| 元素**很大**、不想搬家 | ✅ `deque`（引用永不失效） |
| 只需要**尾部**插入 + 随机访问 | ❌ 用 `vector`（更快、更省内存、支持 `reserve`） |
| 需要传给 **C 接口**（要连续内存） | ❌ `deque` 没有 `data()` |
| 需要**中间**频繁插删 | ❌ 用 `list`（`deque` 中间操作最慢） |

---

## 3. `std::queue`（以及 `stack` / `priority_queue`）

### 3.1 它是什么：适配器，不是容器

`queue` 自己**不存数据**，它只是把某个底层容器"开了两个口"：

```text
             push_back
                ↓
   ┌────┬────┬────┬────┬────┐
   │ 1  │ 2  │ 3  │ 4  │ 5  │      底层容器（默认 deque）
   └────┴────┴────┴────┴────┘
                ↑
             pop_front
```

它对外只暴露 **6 个操作**：

| 操作 | 含义 | 复杂度 |
|---|---|---|
| `push(x)` / `emplace(...)` | 尾部入队 | O(1) |
| `pop()` | 弹出队头（**返回 void**） | O(1) |
| `front()` | 读队头 | O(1) |
| `back()` | 读队尾 | O(1) |
| `empty()` | 是否为空 | O(1) |
| `size()` | 元素个数 | O(1) |

**关键限制：`queue` 没有迭代器。**

```cpp
queue<int> q;
for (int x : q) {}                // ❌ 编译错误：没有 begin() / end()
q.begin();                        // ❌ 不存在
q[0];                             // ❌ 没有 operator[]
```

所以队列**只能从队头一个一个弹出来看**：不能遍历、不能随机访问、不能排序。

> 这也正是它的价值：**用类型表达意图**。看到 `queue`，别人立刻知道"先进先出、不需要随机访问"。

### 3.2 例子 1：基本用法（先看后用）

```cpp
#include <iostream>
#include <queue>
using namespace std;

int main() {
    queue<int> q;
    q.push(1);
    q.push(2);
    q.push(3);

    cout << "front=" << q.front() << " back=" << q.back()
         << " size=" << q.size() << "\n";

    while (!q.empty()) {
        cout << q.front() << " ";   // ① 先读
        q.pop();                    // ② 再弹
    }
    cout << "\n emptying 后 empty=" << q.empty() << "\n";
}
```

输出：

```text
front=1 back=3 size=3
1 2 3
 emptying 后 empty=1
```

### 3.3 坑 1：`pop()` 不返回被弹出的值

这是 `queue` 最经典的错误：

```cpp
int x = q.pop();      // ❌ 编译错误：pop() 的返回类型是 void
```

正确写法必须**两步**：

```cpp
int x = q.front();    // ① 取值
q.pop();              // ② 弹出
```

**为什么这么设计？** 因为 `pop()` 要做的是"把元素从容器里移走"。如果让它同时返回值，就得先拷贝再删除，遇到拷贝抛异常时会出现"元素已弹出、值却没拿到"的尴尬状态，强异常安全保证做不到。标准库选择了返回 `void`。

> 同样的问题在 `stack`（`top()` + `pop()`）和 `vector::pop_back()` 上一模一样，不是 `queue` 的特例。

### 3.4 例子 2：BFS 层序遍历（`queue` 的主场）

`queue` 存在的意义就是 **BFS（广度优先遍历）**：按"离起点近的先处理"的顺序展开。

```cpp
#include <iostream>
#include <queue>
using namespace std;

struct Node { int val; Node *l = nullptr, *r = nullptr; };

int main() {
    // 构造一棵树：
    //        1
    //       / \
    //      2   3
    //     / \ / \
    //    4  5 6  7
    Node a{1}, b{2}, c{3}, d{4}, e{5}, f{6}, g{7};
    a.l = &b; a.r = &c;
    b.l = &d; b.r = &e;
    c.l = &f; c.r = &g;

    queue<Node*> q;
    q.push(&a);

    while (!q.empty()) {
        int n = q.size();              // ★ 记下"这一层有几个"，是分层的诀窍
        for (int i = 0; i < n; ++i) {
            Node* p = q.front(); q.pop();
            cout << p->val << " ";
            if (p->l) q.push(p->l);
            if (p->r) q.push(p->r);
        }
        cout << "| ";                  // 一层结束
    }
    cout << "\n";
}
```

输出：

```text
1 | 2 3 | 4 5 6 7 |
```

**分层技巧**：每轮循环开始前用 `int n = q.size();` 记下当前层的元素个数，然后只弹 `n` 个——这样本轮新压进去的下一层元素不会被混着处理。这是所有"按层输出"BFS 题的固定套路。

### 3.5 坑 2：`queue` 没有 `clear()`，怎么清空？

`queue`、`stack`、`priority_queue` **都没有 `clear()`**（因为适配器不暴露底层容器）。两种写法：

```cpp
queue<int>().swap(q);   // 写法 1：和空队列交换（任何版本都有效）
q = {};                 // 写法 2：赋值空队列（C++11 起，更简洁）
```

实测：

```text
swap 后 size=0
= {} 后 size=0
```

> **为什么没有 `clear()`？** 清空需要操作底层容器，而适配器故意不暴露底层。这个理由有点学究，但标准就是这么定的。

### 3.6 坑 3：想遍历就别用 `queue`

如果既要 FIFO 顺序、又要遍历，直接用底层 `deque`：

```cpp
deque<int> d;
d.push_back(1);
d.push_back(2);
d.pop_front();        // 当 queue 用
for (int x : d) {}    // ✅ 还能遍历
d[0];                 // ✅ 还能随机访问
```

### 3.7 底层容器可以换（但有约束）

```cpp
#include <iostream>
#include <queue>
#include <stack>
#include <list>
#include <vector>
using namespace std;

int main() {
    queue<int, list<int>>   q1; q1.push(1);
    queue<int, deque<int>>  q2; q2.push(3);      // 默认就是这个
    stack<int, vector<int>> s1; s1.push(4);

    cout << "queue<list> front=" << q1.front()
         << "  queue<deque> size=" << q2.size()
         << "  stack<vector> top=" << s1.top() << "\n";
}
```

输出：

```text
queue<list> front=1  queue<deque> size=1  stack<vector> top=4
```

合法搭配表：

| 适配器 | 必须提供 | 合法底层 | 非法底层 |
|---|---|---|---|
| `queue` | `push_back` + `pop_front` + `front` + `back` | `deque`、`list` | ❌ **`vector`**（无 `pop_front`） |
| `stack` | `push_back` + `pop_back` + `back` | `deque`、`list`、**`vector`** | ❌ `forward_list` |
| `priority_queue` | 随机访问 + `push_back` + `pop_back` | `vector`、`deque` | ❌ `list`（无随机访问） |

注意：`queue<int, vector<int>> q;` 在**定义时不会报错**，直到你调用 `q.pop()` 才报错——这是模板的"延迟实例化"，很容易让人困惑。

### 3.8 `stack` 与 `priority_queue` 速查

三个适配器一起记：

| | `stack` | `queue` | `priority_queue` |
|---|---|---|---|
| 语义 | 后进先出 LIFO | 先进先出 FIFO | 堆（每次取最大/最小） |
| 入 | `push`（尾部） | `push`（尾部） | `push`（堆插入） |
| 出 | `pop()`（尾部） | `pop()`（头部） | `pop()`（堆顶） |
| 看 | `top()` | `front()` / `back()` | `top()` |
| 默认底层 | `deque` | `deque` | `vector` |
| 有迭代器 | ❌ | ❌ | ❌ |
| 复杂度 | 全部 O(1) | 全部 O(1) | `top` O(1)，`push`/`pop` **O(log n)** |

**`priority_queue` 两个易错点**：

```cpp
priority_queue<int> big;                                   // ① 默认大根堆，top 是最大值
priority_queue<int, vector<int>, greater<int>> small;      // ② 小根堆要写 3 个参数，别漏 greater
```

实测：

```text
大根堆出队: 9 6 5 4 3 2 1 1
小根堆出队: 1 1 2 3 4 5 6 9
```

### 3.9 例子 3：Top K 用 `priority_queue`

求"最大的 K 个"要**用小根堆**（反直觉但正确）：堆里始终只保留 K 个，新元素比堆顶大就替换掉堆顶。

```cpp
#include <iostream>
#include <queue>
#include <vector>
using namespace std;

int main() {
    vector<int> v{5, 1, 9, 3, 7, 8, 2, 6, 4};
    int k = 3;

    priority_queue<int, vector<int>, greater<int>> h;   // 小根堆

    for (int x : v) {
        h.push(x);
        if ((int)h.size() > k) h.pop();      // 超过 K 个，扔掉最小的（即堆顶）
    }

    cout << "Top" << k << ": ";
    while (!h.empty()) { cout << h.top() << " "; h.pop(); }
    cout << "\n";
}
```

输出：

```text
Top3: 7 8 9
```

记忆法：**求最大 K 个 → 小根堆**（堆顶是这 K 个里最弱的，正好方便淘汰）；**求最小 K 个 → 大根堆**。写反了结果全错。

复杂度 O(n log k)、空间 O(k)，比"全排序取前 K"的 O(n log n) 更适合海量数据。

### 3.10 `queue` 小结

| 操作 | 复杂度 |
|---|---|
| `push` / `emplace` | O(1) |
| `pop` | O(1) |
| `front` / `back` | O(1) |
| `empty` / `size` | O(1) |
| 遍历 / 随机访问 / 查找 | **不支持** |

三条铁律：

1. **`pop()` 不返回值**，必须 `front()` 再 `pop()`
2. **没有 `clear()`**，用 `queue<T>().swap(q)` 或 `q = {}`
3. **没有迭代器**，需要遍历就换 `deque`

---

## 4. 三个容器总对比（背这张表）

| 维度 | `vector` | `deque` | `list` |
|---|---|---|---|
| 底层结构 | 一整块连续数组 | 分段连续 + 中控数组 | 双向链表 |
| 随机访问 `c[i]` | ✅ **最快**（一次访存） | ✅ 两次访存 | ❌ 没有 |
| 头部插入 | ❌ O(n) | ✅ **O(1)** | ✅ O(1) |
| 尾部插入 | ✅ 摊销 O(1) | ✅ 摊销 O(1) | ✅ O(1) |
| 中间插入 | O(n)，搬家快 | O(n)，跨块搬，**最慢** | ✅ **O(1)**（有迭代器时） |
| 查找 | O(n) | O(n) | O(n) |
| `data()` 连续内存 | ✅ | ❌ | ❌ |
| `reserve` / `capacity` | ✅ | ❌ | ❌ |
| 扩容时元素是否搬家 | **搬**（全部） | **不搬**（只加新块） | 不搬 |
| 尾插后迭代器 | 扩容时**全部失效** | **全部失效** | **不受影响** |
| 尾插后引用/指针 | 扩容时**全部失效** | ✅ **仍有效** | ✅ 仍有效 |
| 每元素额外开销 | ~0 | 少量（块内空隙） | **2 个指针**（16 字节） |
| 缓存友好度 | ★★★★★ | ★★★☆ | ★☆ |
| `std::sort` 可用 | ✅ | ✅ | ❌ 只能用成员 `sort` |

**选型口诀**：

```text
默认选 vector —— 90% 的场景它最快
头部也要频繁操作 → deque
需要迭代器长期有效 / 频繁中间插删 / splice → list
```

---

## 5. 常见坑清单

| # | 坑 | 说明 |
|---|---|---|
| 1 | `l[2]` | `list` **没有** `operator[]`，编译报错。要第 n 个只能 `next(l.begin(), n)`，O(n) |
| 2 | `l.begin() + 3` | `list` 迭代器没有 `+`，只能 `++`/`--` |
| 3 | `std::sort(l.begin(), l.end())` | 编译不过，必须用 `l.sort()` |
| 4 | `l.remove(2)` 以为和 `std::remove` 一样 | 前者真删并改 `size`，后者只搬值不改 `size` |
| 5 | 以为 `list` 插入删除快所以整体更快 | **错**。缓存不友好，遍历比 `vector` 慢 5~20 倍 |
| 6 | `prev(l.end())` 用在**空链表**上 | **UB**。空链表时 `begin() == end()`，取前驱越界 |
| 7 | `std::remove` 后忘了 `erase` | 容器 `size` 不变，尾部留垃圾 |
| 8 | 用 `deque` 的 `data()` | **没有这个函数**，分段结构无法给连续指针 |
| 9 | `deque` 上调 `reserve()` | **没有这个函数**，它不分"容量/大小" |
| 10 | 保存 `deque` 迭代器后 `push_front` | 迭代器**全部失效**（引用才有效） |
| 11 | 以为 `deque` 中间插入比 `vector` 快 | **错**，跨块搬运更慢 |
| 12 | `deque` 元素顺序假设是物理连续 | 逻辑连续 ≠ 物理连续，块之间可以不相邻 |
| 13 | `int x = q.pop()` | **`pop()` 返回 `void`**，必须 `q.front()` 后再 `q.pop()` |
| 14 | `for (auto x : q)` | `queue` / `stack` / `priority_queue` **都没有迭代器**，编译不过 |
| 15 | `q.clear()` | **没有这个函数**，用 `queue<T>().swap(q)` 或 `q = {}` |
| 16 | `queue<int, vector<int>>` | 定义时不报错，调 `pop()` 才报错（模板延迟实例化） |
| 17 | 求 Top K 最大却用大根堆 | 反了。求最大 K 个要用**小根堆** |

---

## 6. 面试高频题

### Q1：`vector` 和 `list` 的区别？

底层结构（连续数组 vs 双向链表）→ 随机访问（O(1) vs O(n)）→ 插删（尾部摊销 O(1) vs 任意位置 O(1)）→ 迭代器失效规则 → 缓存局部性（`vector` 完胜）→ 空间开销（`list` 每元素多 2 指针）。

关键加分点：**说出"`list` 插入删除 O(1) 所以更快"这句话是错的**，并解释原因（缓存不友好 + 每节点一次 `malloc`）。

### Q2：为什么 `list` 的迭代器在插入/删除后仍然有效，而 `vector` 不行？

- `list`：迭代器 = **节点地址**，节点从不搬动，删除别的节点不影响它
- `vector`：迭代器 = **缓冲区内的偏移**，扩容时缓冲区换了，全部作废

同理，`deque` 的迭代器失效是因为它内部记着"属于哪一块"，中控数组重分配后就乱了；但元素本身没搬家，所以引用仍有效。

### Q3：`vector`、`deque`、`list` 的迭代器失效规则分别是什么？

| 容器 | 插入 | 删除 |
|---|---|---|
| `vector` | 扩容时**全部**失效（引用也失效） | 被删位置之后**全部**失效 |
| `deque` | **全部迭代器**失效，**引用有效** | 中间删除时全部失效；首尾删除只影响被删者 |
| `list` | **只影响被删者**，其余全有效 | 同左 |

### Q4：为什么 `queue` 的底层不能是 `vector`，而 `stack` 可以？

`queue` 需要 `pop_front()`，`vector` 没有（头部删除是 O(n) 的 `erase(begin())`，不是真正的 `pop_front`）。`stack` 只需要尾部操作，`vector` 完全胜任。

### Q5：`std::remove` 为什么不真的删除元素？

因为它只拿到**两个迭代器**，不知道容器是谁，改不了 `size()`。它只能把不匹配的元素往前搬，返回新的逻辑尾部，真正删除需要调用 `container.erase(newEnd, end())`。

### Q6：什么情况下应该用 `list`？

1. 元素很大，搬家成本远大于指针开销
2. 需要**迭代器长期有效**（LRU Cache 存迭代器在哈希表里）
3. 持有中间位置迭代器，频繁插删
4. 需要 `splice` 这种"零拷贝搬节点"的能力

### Q7：`splice` 为什么是 O(1)？

它只改几根指针：把节点从原链上摘下来，挂到新位置。**不拷贝元素、不分配内存、不析构**。节点地址不变，所以迭代器依然有效。（同容器区间版是 O(k)，因为要逐个搬。）

### Q8：`queue::pop()` 为什么不返回被弹出的元素？

因为 `pop()` 的职责是"把元素从容器移走"。如果同时返回值，实现上必须先拷贝再删除；一旦拷贝抛异常，元素已经弹出、值却没交到调用者手上，强异常安全就没了。标准库选择返回 `void`，让调用者用 `front()` + `pop()` 两步自己控制。

`stack` 的 `top()`/`pop()`、`vector::pop_back()` 都是同样的设计。

### Q9：`queue` 和 `deque` 是什么关系？

`queue` 是**容器适配器**，不是独立容器：它内部持有一个 `deque`（默认），只对外暴露 `push_back` + `pop_front` 这组操作，屏蔽掉迭代器、`operator[]`、`insert` 等。

所以 `deque` 是"能随机访问的双端队列"，`queue` 是"只剩 FIFO 语义的受限接口"。`queue` 底层换成 `list` 也完全等价（`queue<int, list<int>>`），只是 `deque` 更快。

---

## 7. 自测清单

看完这一章，闭卷回答：

- [ ] `list` 的节点里有什么？`end()` 是什么？
- [ ] 为什么 `list` 没有 `operator[]`？取第 n 个元素要多久？
- [ ] `list` 迭代器为什么永不失稳？和 `vector` 差在哪？
- [ ] `l.remove(2)` 和 `std::remove` 的区别？谁改了 `size`？
- [ ] `std::sort` 为什么不能用在 `list` 上？成员 `sort` 是什么算法？
- [ ] `splice` 三种形式的复杂度和参数含义？
- [ ] 什么场景下 `list` 反而比 `vector` 慢？为什么？
- [ ] `deque` 的物理内存长什么样？为什么要分块？
- [ ] `deque` 为什么没有 `data()` 和 `reserve()`？
- [ ] `deque` 插入后，为什么引用有效但迭代器失效？
- [ ] 滑动窗口最大值为什么必须用 `deque`？
- [ ] `queue` 是容器还是适配器？它内部持有什么？
- [ ] `queue` 为什么不能遍历？需要遍历时该换什么？
- [ ] `queue::pop()` 为什么不返回值？正确写法是什么？
- [ ] `queue` 没有 `clear()`，两种清空写法各是什么？
- [ ] `queue` 为什么不能用 `vector` 做底层，而 `stack` 可以？
- [ ] BFS 分层输出的那个 `int n = q.size();` 是干什么的？
- [ ] 求"最大 K 个"为什么用小根堆？
- [ ] `priority_queue` 是 O(1) 还是 O(log n)？哪个操作是哪个？

---

## 8. 相关章节

- [`05b_LRU详解.md`](05b_LRU详解.md) —— `list` + `unordered_map` 实现 O(1) LRU，`splice` 的实战用法
- [`03_STL基础.md`](03_STL基础.md) / [`03b_STL基础详解.md`](03b_STL基础详解.md) —— `vector`、`map`、`unordered_map` 基础
