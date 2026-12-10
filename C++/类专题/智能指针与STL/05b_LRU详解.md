# 第 5 章：LRU Cache 详解（零基础版）

> 配套脚本：[lru_cache.cpp](lru_cache.cpp)（先跑一遍，看输出）
>
> **一句话**：LRU = 用「哈希表」做到 O(1) 找位置，用「双向链表」做到 O(1) 调顺序；两者互相记住对方，就凑成一个 O(1) 的缓存。

---

## 0. 先讲人话：LRU 是什么

### 0.1 一个生活场景

手机的「最近打开的应用」最多显示 4 个。你依次打开：微信 → 淘宝 → 知乎 → 抖音，四个位置满了。

这时你又打开了「支付宝」，安卓会**把最久没点过的那个踢掉**（微信），把支付宝放最前面：

```text
操作前：[ 抖音 ][ 知乎 ][ 淘宝 ][ 微信 ]     ← 微信在最右边，最久没碰
打开支付宝，踢掉微信：
操作后：[ 支付宝 ][ 抖音 ][ 知乎 ][ 淘宝 ]
```

如果你中途又点了一次「淘宝」，那淘宝会跳到最前面，**它的"最久未使用"身份被重置**：

```text
操作前：[ 抖音 ][ 知乎 ][ 淘宝 ][ 微信 ]
点一下淘宝：
操作后：[ 淘宝 ][ 抖音 ][ 知乎 ][ 微信 ]
```

这就是 **LRU = Least Recently Used，最近最少使用**。

### 0.2 核心规则（只有两条）

1. **谁被用过，谁就变成"最新"**（挪到最前面）；
2. **装不下了，就踢掉"最旧"的那个**（删掉最后面）。

注意「最旧」不是「最早插入」，而是「**最久没被访问过**」。这是初学者最常理解错的地方。

### 0.3 为什么要用它

缓存空间有限（内存贵），得把有限的空间留给**最可能再次被用到**的东西。LRU 的依据是时间局部性：**刚用过的东西，大概率马上还会用**。

浏览器缓存、CPU 缓存替换、MySQL 的 buffer pool、Redis 的 `allkeys-lru`、LeetCode 146 题，都是它。

---

## 1. 先手推一遍（不写代码）

**容量 capacity = 2**，按下面的顺序操作：

| 步骤 | 操作 | 结果（左边最新，右边最旧） | 说明 |
|---|---|---|---|
| 1 | `put(1,1)` | `[1]` | 新插入放最前 |
| 2 | `put(2,2)` | `[2, 1]` | |
| 3 | `get(1)` | `[1, 2]` | 命中！1 被使用 → 挪到最前 |
| 4 | `put(3,3)` | 先变 `[3,1,2]`，超了 → 踢掉尾巴 `2` → `[3, 1]` | 2 最旧 |
| 5 | `get(2)` | `[3, 1]`，返回 `-1` | 2 已经没了 |
| 6 | `put(4,4)` | 先变 `[4,3,1]`，超了 → 踢掉 `1` → `[4, 3]` | 1 最旧 |

第 3 步是重点：**`get` 也是"使用"**，光查询也要改顺序。忘了这一点是最常见的 bug。

第 4 步也很关键：被踢掉的是 `2`，**不是** `1`。因为 `1` 在第 3 步刚被访问过，它的"最旧"身份已经让给了 `2`。

---

## 2. 两个需求，两种数据结构

题目要求 `get` 和 `put` 都是 **O(1)**。拆开看，缓存要同时做到两件很难兼得的事：

| 需求 | 谁擅长 |
|---|---|
| ① 给一个 key，**立刻**找到 value | **哈希表** `unordered_map`：O(1) |
| ② 知道**谁最旧**，并能**把某个元素原地挪到最前** | **双向链表**：O(1) |

任何一个单独用都不行：

| 方案 | 查找 | 淘汰最旧 | 挪到最前 | 能不能用 |
|---|---|---|---|---|
| `vector<pair>` 线性搜 | O(n) | O(1)（有序） | **O(n)** 中间挪动要整体搬迁 | ❌ |
| 只用 `list` | **O(n)** 找不到 | O(1) | O(1) | ❌ |
| `map` 存 value + 时间戳 | O(1) | **O(n)** 得扫一遍找最小时间戳 | O(1) | ❌ |
| **哈希表 + 双向链表** | **O(1)** | **O(1)** | **O(1)** | ✅ |

为什么链表必须是**双向**的：要把一个节点从中间"摘下来"，必须能拿到它的**前驱**改指针。单向链表要找前驱就得从头走，O(n)；而且删尾节点也需要 `prev`。

> **前置提醒**：下面马上要用到 `std::list`、`std::deque`、`std::unordered_map`。如果对这三个容器还不熟——节点怎么放、`l[i]` 为什么不行、什么时候迭代器失效、`std::sort` 为什么用不了、`m["x"]` 为什么会插入元素——**先跳到第 12、13、14 节**读完再回来。

---

## 3. 两个容器怎么配合

### 3.1 分工

```cpp
std::list<std::pair<int,int>> items_;                  // 存 (key, value)，拿来"排顺序"
std::unordered_map<int, std::list<...>::iterator> pos_; // key → 该元素在链表里的位置
```

- **`items_`**：只管顺序。**越靠前 = 越新**。
- **`pos_`**：只管定位。`pos_[key]` 直接给出那个节点，一步就够，**不用遍历链表**。

### 3.2 画出来是这样

```text
items_ （双向链表，前 = 最新，后 = 最旧）
   ┌─────────────┐  ⇄  ┌─────────────┐  ⇄  ┌─────────────┐
   │ (1, 100)    │     │ (2, 200)    │     │ (3, 300)    │
   └─────────────┘     └─────────────┘     └─────────────┘
        ↑                                       ↑
   items_.begin()                        prev(items_.end())
   （最新）                                  （最旧，淘汰它）

pos_ （哈希表，存的是迭代器，不是值）
   ┌─────┬───────────────────────────┐
   │ key │ value                     │
   ├─────┼───────────────────────────┤
   │  1  │ → 指向 (1,100) 那个节点   │
   │  2  │ → 指向 (2,200) 那个节点   │
   │  3  │ → 指向 (3,300) 那个节点   │
   └─────┴───────────────────────────┘
```

### 3.3 为什么 `pos_` 里存**迭代器**，而不是 value 或指针

这是最容易被问倒的地方，答案是三个事实：

1. **`list` 没有下标**，不像 `vector` 能 `v[i]`。想 O(1) 指到某个节点，只能存迭代器/指针。
2. **`list` 的迭代器非常稳定**：插入、删除**别的**节点，都不会让已有的迭代器失效（只有被删的那个失效）。所以可以放心长期保存。
   - 对比 `vector`：一扩容全部失效，这就是第 3 章讲的迭代器失效。
3. **迭代器能"反过来读数据"**：`it->first` 拿到 key，`it->second` 拿到 value。存 value 的话，你还得再找一次节点，那就退化成 O(n) 了。

> 一句话：**哈希表负责"找到它"，链表负责"它排第几"，而迭代器就是两者之间的那根绳子。**

---

## 4. 完整代码（逐行注释）

```cpp
#include <list>
#include <unordered_map>

class LRUCache {
public:
    explicit LRUCache(size_t capacity) : capacity_(capacity) {}

    // ---------- 读 ----------
    int get(int key) {
        auto it = pos_.find(key);
        if (it == pos_.end()) {
            return -1;                    // 未命中
        }
        touch(it->second);                // ★ 命中也是一次"使用"，必须挪到最前
        return it->second->second;        // it->second 是链表的迭代器，再 ->second 才是 value
    }

    // ---------- 写 ----------
    void put(int key, int value) {
        auto it = pos_.find(key);

        if (it != pos_.end()) {           // 情况 A：key 已存在
            it->second->second = value;   // 只更新 value，不新增容量
            touch(it->second);            // ★ 写入也是一次"使用"
            return;
        }

        // 情况 B：新 key
        items_.push_front({key, value});  // 1. 挂到链表头（最新）
        pos_[key] = items_.begin();       // 2. 哈希表记住它的位置

        if (items_.size() > capacity_) {  // 3. 超容量就淘汰尾巴
            auto last = std::prev(items_.end());   // 尾节点（最旧）
            pos_.erase(last->first);               // ★ 先删哈希表（用它的 key）
            items_.pop_back();                     //   再删链表节点
        }
    }

private:
    using Item = std::pair<int, int>;
    using Iter = std::list<Item>::iterator;

    // 把某个节点挪到链表头，O(1)
    void touch(Iter it) {
        items_.splice(items_.begin(), items_, it);
    }

    size_t capacity_;
    std::list<Item> items_;
    std::unordered_map<int, Iter> pos_;
};
```

### 4.1 `get` 的三步

```text
① pos_.find(key)          → 哈希表 O(1) 定位节点
② touch(it->second)       → splice 把节点挪到最前 O(1)
③ 返回 it->second->second  → 读出 value
```

### 4.2 `put` 的两条分支

**分支 A：key 已存在** —— 千万别写错成"再插一个"。

```text
更新 value → 挪到最前 → 返回
```
如果偷懒只更新 value 不挪位置，缓存就会更早把这条热门数据淘汰掉，逻辑上就错了。

**分支 B：key 不存在**

```text
① push_front 挂头
② pos_[key] = items_.begin()   记住位置
③ 如果 size > capacity：删尾
```

### 4.3 为什么"先插后淘汰"而不是"先淘汰后插"

先插后淘汰的好处是：**`capacity == 0` 的情况自动正确**。

```text
capacity = 0：
push_front → size 变成 1 > 0 → 立刻删掉尾巴（就是刚插入的那个）→ 容器恢复为空
```

不需要为 0 容量写任何特殊判断。如果写成"先判断满了再淘汰"，`capacity == 0` 时链表是空的，`prev(items_.end())` 就是**对 begin() 取前驱**，直接崩溃。

---

## 5. `splice` 是什么，为什么 O(1)

```cpp
items_.splice(items_.begin(), items_, it);
//                目标位置      源链表  要搬的节点
```

它做的事：把这个节点从原位置**摘下来**，挂到 `items_.begin()` 前面。

### 5.1 它和 `erase + insert` 的区别

| 做法 | 做了什么 | 代价 |
|---|---|---|
| `erase(it)` 然后 `push_front(*it)` | 析构节点 → 拷贝构造新节点 | O(1) 但要**拷贝/重新分配**，元素是 `string` 时很贵 |
| `splice` | **只改三根指针**，节点本身不动 | O(1)，**零拷贝、零分配** |

```text
splice 前：  head ⇄ [A] ⇄ [B] ⇄ [C] ⇄ tail          想把 C 挪到最前
splice 后：  head ⇄ [C] ⇄ [A] ⇄ [B] ⇄ tail
             只动了 4 根指针，节点地址不变 → 迭代器依然有效
```

因为节点地址不变，所以 **`pos_` 里存的所有迭代器都不用更新**。这是整个设计能成立的前提。

### 5.2 一个小福利

如果节点已经在最前面，`splice` 的 `pos == it`，标准规定是 **no-op（什么都不做）**，不会出错。所以 `touch` 里**不需要**写 `if (it != items_.begin())` 的特判。

---

## 6. 跟着脚本走一遍

运行 `lru_cache.cpp`，输出：

```text
===== 1. 放入 1、2 =====
cache: 2=2 1=1

===== 2. 访问 1，1 变成最新 =====
get(1) = 1
cache: 1=1 2=2
```

对照着看：`print()` 从头到尾打印链表，所以**左边的就是最新的**。

第 1 步之后是 `2=2 1=1`，说明 `2` 在链表头（最新），`1` 在尾部（最旧）；
第 2 步 `get(1)` 之后变成 `1=1 2=2`，`1` 被挪到前面，`2` 沦为最旧。

```text
===== 3. 放入 3，容量满，淘汰最久未使用的 2 =====
cache: 3=3 1=1
get(2) = -1（应为 -1）
```

`put(3,3)` 后链表临时有 3 个，超容量，**尾巴 `2` 被踢**，所以 `get(2)` 返回 -1。

```text
===== 4. 放入 4，淘汰 1 =====
cache: 4=4 3=3
get(1) = -1（应为 -1）
get(3) = 3（应为 3）
get(4) = 4（应为 4）
```

`put(4,4)` 后踢掉尾巴 `1`。随后 `get(3)` 命中，链表实际变成 `3=3 4=4`；再 `get(4)` 命中，变成 `4=4 3=3`。脚本里 `print()` 在 `get` 之前调用，所以没打印出这个变化。

### 6.1 想看内部状态？加个探针

在 `LRUCache` 里加这个函数，就能看到"哈希表 → 节点"的对应关系：

```cpp
void dump() const {
    std::cout << "  list(front→back): ";
    for (const auto& [k, v] : items_) std::cout << k << "=" << v << " ";

    std::cout << "\n  map(key→node):     ";
    for (const auto& [k, it] : pos_)
        std::cout << k << "→(" << it->first << "," << it->second << ") ";
    std::cout << "\n";
}
```

在 `put(3,3)` 前后各调一次，就能亲眼看到"链表多了一个、哈希表多了一条、尾巴少了一个"。

---

## 7. 五个必踩的坑

### 7.1 删除顺序写反 → 未定义行为

```cpp
// ❌ 错：先 pop_back，last 指向的节点已经被析构了
auto last = prev(items_.end());
items_.pop_back();
pos_.erase(last->first);     // last 已失效，读它的 key 是 UB

// ✅ 对：先把 key 取出来或先删 map
auto last = prev(items_.end());
pos_.erase(last->first);
items_.pop_back();
```

或者先存一份再删，更保险：

```cpp
int victim = last->first;
items_.pop_back();
pos_.erase(victim);
```

### 7.2 `get` 忘记 `touch`

只看不挪，缓存顺序就退化成 FIFO（先进先出），命中率大幅下降。**`get` 命中、`put` 更新，都算"使用"。**

### 7.3 `put` 已有 key 时忘记 `touch`

和第 7.2 条同理，只是发生在写路径上。

### 7.4 只删链表不删哈希表（或反过来）

两个容器是**同一份数据的两种索引**，必须一一对应。任何一边出现多余的条目，都会导致：

- map 多 → 之后 `get` 命中一个已不存在的节点 → 读野迭代器；
- list 多 → 链表里有幽灵节点，永远淘汰不掉。

### 7.5 存 `<iterator>` 时类型写错

```cpp
unordered_map<int, list<pair<int,int>>::iterator> pos_;   // ✅ 迭代器
unordered_map<int, pair<int,int>*> pos_;                  // ❌ list 节点不是连续内存
unordered_map<int, size_t> pos_;                          // ❌ list 没有下标
```

`list` 的节点分散在堆上，**只有迭代器/指针能定位**，不存在"第几个"的概念。

---

## 8. 边界情况清单

| 情况 | 处理 |
|---|---|
| `capacity == 0` | 先插后淘汰的写法自动正确，绝不残留元素 |
| `get` 不存在的 key | 返回 `-1`（LeetCode 约定；真实业务里 value 本身可能是 -1，要换 `std::optional` 或无 `-1` 的值域） |
| `put` 已存在的 key | 只更新 value + 挪到最前，**不增加条目** |
| 链表为空时访问尾部 | `prev(items_.end())` 对空链表是 UB，所以必须在 `size > capacity` 判断内部做 |
| 容量刚好满 | 先插后淘汰，天然处理 |

---

## 9. 复杂度和空间

| 操作 | 复杂度 | 原因 |
|---|---|---|
| `get` | O(1) 平均 | 哈希查找 + splice |
| `put` 更新已有 | O(1) 平均 | 哈希查找 + splice |
| `put` 新插入 | O(1) 平均 | `push_front` + 哈希插入 |
| 淘汰最旧 | O(1) | 尾节点 + 哈希删除 |
| 空间 | O(capacity) | 每个条目在 list 和 map 里各存一份 |

严格说 `unordered_map` 是**平均** O(1)，最坏 O(n)（哈希冲突全堆在一个桶里）。

**真实内存开销**远大于"存两个 int"：

```text
list 每个节点：2 个指针 + pair → 约 24 字节（还有 malloc 头部开销）
map  每个条目：key + 迭代器 + 桶指针 → 约 32 字节
```

所以在嵌入式/高频场景里，常有人**手写双向链表**来省掉 `std::list` 的分配开销（见下节）。

---

## 10. 面试加分项

### 10.1 不用 `std::list`，自己写双向链表（面试高频要求）

面试官常说"不许用 `std::list`"，本质是考你会不会写双向链表 + 哨兵节点。

```cpp
struct Node {
    int key, value;
    Node* prev;
    Node* next;
};

class LRUCache {
public:
    explicit LRUCache(int capacity) : cap_(capacity) {
        head_ = new Node{-1, -1, nullptr, nullptr};   // 哨兵：永远在头，不是真数据
        tail_ = new Node{-1, -1, nullptr, nullptr};   // 哨兵：永远在尾
        head_->next = tail_;
        tail_->prev = head_;
    }
    ~LRUCache() {
        Node* p = head_;
        while (p) { Node* n = p->next; delete p; p = n; }
    }

    int get(int key) {
        auto it = pos_.find(key);
        if (it == pos_.end()) return -1;
        moveToFront(it->second);
        return it->second->value;
    }

    void put(int key, int value) {
        if (cap_ == 0) return;                         // 容量 0 直接忽略
        auto it = pos_.find(key);
        if (it != pos_.end()) {
            it->second->value = value;
            moveToFront(it->second);
            return;
        }

        Node* node = new Node{key, value, nullptr, nullptr};
        addToFront(node);
        pos_[key] = node;

        if (static_cast<int>(pos_.size()) > cap_) {
            Node* last = tail_->prev;                  // 真尾巴
            remove(last);
            pos_.erase(last->key);
            delete last;
        }
    }

private:
    void addToFront(Node* n) {
        n->prev = head_;
        n->next = head_->next;
        head_->next->prev = n;
        head_->next = n;
    }
    void remove(Node* n) {
        n->prev->next = n->next;
        n->next->prev = n->prev;
    }
    void moveToFront(Node* n) {
        if (n->prev == head_) return;                  // 已经在最前，避免无谓改指针
        remove(n);
        addToFront(n);
    }

    int cap_;
    Node* head_;
    Node* tail_;
    std::unordered_map<int, Node*> pos_;
};
```

**哨兵节点的好处**：头尾永远存在，`addToFront` / `remove` 里不用写 `if (node == head)`、`if (node == tail)` 这些边界判断，代码短一半，也不容易漏。

顺序建议：**先 `remove` 再 `addToFront`**，反过来会把自己弄进一个坏状态。

### 10.2 用智能指针管理节点？——注意循环引用

如果你把 `next` / `prev` 都写成 `std::shared_ptr`，两个节点会**互相持有一份强引用**，引用计数永远归不了零，整条链表泄漏。

```cpp
struct Node {
    int key, value;
    std::shared_ptr<Node> next;
    std::weak_ptr<Node>   prev;    // ★ 反向指针用 weak_ptr 打破环
};
```

这和第 1 章讲的**循环引用**是同一个问题：**一个方向用 `shared_ptr`，反向必须用 `weak_ptr`**。

### 10.3 线程安全版

最简单的做法是加一把 `std::mutex` 包住 `get` / `put`（粗粒度锁，简单但并发度低）。细粒度做法（分段锁 / 每个桶一把锁）属于工程实现，面试讲清"锁的粒度与一致性"即可。

### 10.4 LRU 的亲戚们

| 策略 | 淘汰谁 | 差别 |
|---|---|---|
| **LRU** | 最久未使用 | 只看"最近一次使用时间" |
| **LFU** | 使用次数最少的 | 要额外维护频次桶，实现更复杂 |
| **FIFO** | 最早进入的 | 不看访问，就是个队列 |
| **2Q / ARC** | LRU 的改良 | 把"只用一次"和"反复使用"分池，抵抗扫描型访问 |

面试常问："一次性遍历一个大文件，LRU 会怎样？" —— 答案：**缓存被冲干净**（所有热门数据都被一次性的冷数据挤出去了），这就是 LRU 的已知缺陷，也是 2Q / ARC 存在的理由。

---

## 11. 闭卷自测

先合上文档，逐条回答；答不出来的回去看对应小节。

- [ ] 用一句话说清 LRU 淘汰谁（0.2 节）
- [ ] 手推容量 2 的 6 步操作序列（第 1 节）
- [ ] 为什么不能只用 `vector`？为什么不能只用 `list`？（第 2 节）
- [ ] `pos_` 里存的为什么是**迭代器**而不是 value？（3.3 节）
- [ ] 为什么必须是**双向**链表？（第 2 节末）
- [ ] `splice` 为什么是 O(1)，和 `erase`+`insert` 差在哪？（第 5 节）
- [ ] 写出 `get` / `put` / `touch`（第 4 节）
- [ ] 淘汰时两个容器的**删除顺序**为什么不能反？（7.1 节）
- [ ] `capacity == 0` 为什么不用特判？（4.3 节）
- [ ] 手写带头尾哨兵的双向链表版本（10.1 节）
- [ ] 用 `shared_ptr` 写节点会出什么问题？（10.2 节）
- [ ] `list` 为什么不能用 `l[i]` 和 `std::sort`？它用自己的成员 `sort` 又是哪种排序？（12.2 / 12.4.1 节）
- [ ] `l.remove(2)` 和 `std::remove(l.begin(), l.end(), 2)` 有什么区别？谁真的改了 size？（12.4.2 节）
- [ ] 为什么 `list` 的迭代器在别处插删之后仍然有效，而 `vector` 的不行？（12.3 节）
- [ ] `deque` 在 `push_front` 之后，为什么**引用还有效、迭代器却失效**？（13.3 节）
- [ ] `queue` 的底层为什么不能用 `vector`，而 `stack` 可以？（13.4 例 2）
- [ ] 不看表格，说出 `vector` / `deque` / `list` 在"头部插入、随机访问、迭代器失效"上的差别（13.6 节）
- [ ] `m["x"]` 和 `m.find("x")` 有什么区别？哪个会改变 size？（14.5 坑 1）
- [ ] `insert` / `insert_or_assign` / `emplace` / `try_emplace` 四个写法的差别？（14.5 坑 2、坑 3）
- [ ] rehash 之后为什么**引用还有效、迭代器却全失效**？（14.3 节）
- [ ] `pos_` 在运行中 rehash，会不会让 LRU 里存的 `list` 迭代器失效？为什么？（14.8 节）
- [ ] 为什么哈希表最坏是 O(n)？`load_factor` 是什么？（14.2 / 14.3 节）
- [ ] 需要在遍历时同时保持"插入顺序"，`unordered_map` 能直接做到吗？（14.5 坑 4）

---

## 12. 补充：`std::list` 详解

### 12.1 它到底是什么：一堆"用绳子串起来的盒子"

`vector` 是一排**紧密排列**的格子（连续内存），`list` 则是一堆**散落在堆上各处**的盒子，每个盒子自己记着"我前面是谁、我后面是谁"：

```text
std::list<int> l{1, 2, 3};     // 三个节点各自 malloc，地址毫不相邻

       0x5f10            0x7a30            0x2c80
    ┌──────────┐      ┌──────────┐      ┌──────────┐
    │ prev=空  │ ←──→ │prev=0x5f │ ←──→ │prev=0x7a │
    │ data=1   │      │ data=2   │      │ data=3   │
    │ next=0x7a│ ───→ │next=0x2c │ ───→ │ next=空  │
    └──────────┘      └──────────┘      └──────────┘
      ↑
   l.begin()                                       l.end()（不是一个节点，
                                                    是"末尾之后"的位置）
```

由此直接推出两个结论：

1. **不能按下标访问**。`l[2]` 不存在，因为"第 2 个"在哪个地址根本算不出来，只能从头跟着 `next` 走 2 步 → **O(n)**。
2. **插入/删除极度便宜**。改两根指针就行，**没有任何元素搬家**。

### 12.2 能力清单

| 能做 | 不能做 |
|---|---|
| `push_front` / `push_back`（O(1)） | `l[i]`（没有 `operator[]`） |
| `insert` / `erase`（已有位置时 O(1)） | `it + 3`（迭代器没有 `+`） |
| `splice` 搬运节点（O(1)） | `std::sort`（要求随机访问迭代器） |
| 成员 `sort` / `merge` / `unique`（O(n log n)） | `std::lower_bound` 二分（同上） |
| 成员 `remove` / `remove_if`（**真的删**） | 取 `data()`、交给 C 接口 |
| 迭代器除被删者外**永不失效** | 缓存友好的遍历 |

```cpp
std::list<int> l{1, 2, 3};
auto it = l.begin();
std::advance(it, 2);        // ✅ 只能这样走，O(n)
// it += 2;                 // ❌ list 迭代器是"双向迭代器"，没有 +
// int x = l[2];            // ❌ 没有 operator[]
// l.begin() + 1            // ❌ 同上
```

`list` 的迭代器类型叫 **bidirectional_iterator**：能 `++`、能 `--`，但**不能跳跃**。
`vector` / `deque` 的是 **random_access_iterator**：能 `++`、`--`、`+n`、`-n`、比大小。

> 这一条决定了算法能不能用：`std::sort`、`std::lower_bound`、`std::nth_element` 都写着"要求 random_access_iterator"，所以**对 `list` 直接编译不过**。

### 12.3 迭代器稳定性：LRU 能成立的真正原因

这是 `list` 最值钱的特性，也是第 3.3 节"为什么 `pos_` 能存迭代器"的底层依据。

跑这个例子：

```cpp
#include <iostream>
#include <iterator>   // std::next / std::advance
#include <list>
#include <vector>

int main() {
    // ---------- list ----------
    std::list<int> l{1, 2, 3};
    auto lit = std::next(l.begin());          // 指向 2 的那个节点

    l.push_front(0);                          // 头部插入
    l.push_back(4);                           // 尾部插入
    l.insert(l.begin(), -1);                  // 中间插入

    std::cout << "list 里的 *lit = " << *lit << '\n';   // 仍然是 2

    // ---------- vector ----------
    std::vector<int> v{1, 2, 3};
    auto vit = v.begin() + 1;                 // 指向 2 的位置
    for (int i = 0; i < 100; ++i) v.push_back(i);       // 一定扩容
    // std::cout << *vit;                     // ❌ vit 已失效，读它是 UB
}
```

```text
list 里的 *lit = 2
```

同一个操作，两种命运：

| | `vector` | `list` |
|---|---|---|
| 往别处插了元素之后 | 迭代器可能**全部失效**（扩容就搬家） | **完全不受影响** |
| 往别处删了元素之后 | 删除点及之后的都失效 | **完全不受影响** |
| 自己被删/被擦除 | 失效 | 失效（只有它自己） |

**为什么**：`list` 的迭代器本质上是"节点的地址"，节点从来不会被搬动，所以地址恒定。而 `vector` 的迭代器是"缓冲区里的偏移"，缓冲区一换，全部作废。

这就是 LRU 里 `pos_[key]` 能长期保存一个迭代器的前提：**后面无论怎么插入、怎么 splice，那个迭代器都还指着同一个节点**。

### 12.4 三个"名字一样、含义相反"的成员函数

#### 12.4.1 `sort`：必须用成员版本

```cpp
#include <algorithm>
#include <functional>
#include <list>

std::list<int> l{3, 1, 2};

// std::sort(l.begin(), l.end());      // ❌ 编译错误
l.sort();                              // ✅ 升序
l.sort(std::greater<int>());           // ✅ 降序
```

编译器的报错大意是：

```text
error: no matching function for call to 'sort'
note: candidate template ignored: requirement
      'is_same<typename iterator_traits<...>::iterator_category,
               random_access_iterator_tag>' was not satisfied
```

`std::sort` 内部要做 `first + n/2` 这种**随机跳跃**（快排/内省排序都要折半），`list` 的迭代器做不到。所以 `list` 自带一个成员 `sort`，用的是**归并排序**：

- 复杂度 O(n log n)
- **稳定**（相等元素保持原顺序）
- 不需要随机访问，只需要"能合并两个有序链表"（改指针，O(1) 合并）

```cpp
std::list<int> a{1, 3, 5}, b{2, 4, 6};
a.merge(b);            // 把 b 按序合并进 a → a = 1 2 3 4 5 6，b 变空
```

顺带记住：`vector` 上的"稳定排序"是 `std::stable_sort`；`list` 的 `sort` **本来就稳定**，不需要再找 `stable_sort`。

#### 12.4.2 `remove`：成员版本**真的删**，算法版本**只挪**

这个坑和第 3 章的 erase-remove 惯用法是同一个知识点，只是名字撞车了：

```cpp
std::list<int> l{1, 2, 3, 2, 1};

l.remove(2);        // ✅ 成员函数：两个 2 被【真正删掉】 → size 变成 3
```

```cpp
std::list<int> l{1, 2, 3, 2, 1};

std::remove(l.begin(), l.end(), 2);   // ⚠️ 算法：只把要留的往前挪，size 还是 5！
```

对比记忆：

| 写法 | 是什么 | 会不会改 size | 之后还要不要 erase |
|---|---|---|---|
| `l.remove(v)` | `list` 的**成员函数** | 会，真删 | 不需要 |
| `std::remove(first, last, v)` | `<algorithm>` 的**算法** | 不会 | **需要**（`erase` 收尾） |
| `l.remove_if(pred)` | `list` 的成员函数 | 会 | 不需要 |
| `std::remove_if(first, last, pred)` | 算法 | 不会 | 需要 |

```cpp
// list 上的"删掉所有负数"——一行搞定
l.remove_if([](int x) { return x < 0; });

// vector 上同样的事——必须两段
v.erase(std::remove_if(v.begin(), v.end(), [](int x) { return x < 0; }), v.end());
```

> 为什么 `list` 能一行搞定？因为它**有迭代器、有容器本身**，删掉之后顺手就能把节点摘下来、改 size。而算法只拿到两个迭代器，不知道容器是谁，改不了 size。

#### 12.4.3 `splice`：三种形式，都是 O(1)（或 O(移动的个数)）

```cpp
std::list<int> a{1, 2, 3, 4, 5};
std::list<int> b{7, 8, 9};

// ① 单个节点：把 a 里的 3 挪到 a 的最前面
auto it3 = std::next(a.begin(), 2);
a.splice(a.begin(), a, it3);            // a = 3 1 2 4 5

// ② 整条链：把 b 的所有节点搬到 a 的尾部（b 变空，节点地址不变）
a.splice(a.end(), b);                   // a = 3 1 2 4 5 7 8 9，b = {}

// ③ 一段区间：把 a 里 [2, 4) 这段挪到最前面
auto first = std::next(a.begin(), 2);
auto last  = std::next(a.begin(), 4);
a.splice(a.begin(), a, first, last);     // a = 2 4 3 1 5 7 8 9
```

| 形式 | 复杂度 |
|---|---|
| `splice(pos, other)` 整条 | O(1) |
| `splice(pos, other, it)` 单个 | O(1) |
| `splice(pos, other, first, last)` 两个容器之间 | O(1) |
| `splice(pos, other, first, last)` **同一个容器内** | O(区间长度) |

这正是第 5 节 `touch()` 用的那一种：`items_.splice(items_.begin(), items_, it)`。

### 12.5 什么时候**不该**用 `list`（这是最容易被忽略的）

教科书常说"`list` 插入删除 O(1)，所以比 `vector` 快"，这句**在真实硬件上是错的**。原因：

1. **内存开销大**：`pair<int,int>` 只有 8 字节，但每个 `list` 节点要额外 2 个指针 → **24 字节**，再算上分配器头部开销，实际可能 32 字节以上。**膨胀 4 倍。**
2. **缓存不友好**：`vector` 顺序遍历是"一条线扫过去"，CPU 预取全命中；`list` 每走一步都跳到另一个地址，**几乎每步都 cache miss**，可能慢 10 倍以上。
3. **`vector` 的"O(n) 插入"其实很便宜**：所谓 O(n) 是一次 `memmove`，连续内存上几个 GB/s，搬 1 万个 `int` 只要几微秒。

所以排序/插入的"渐近复杂度"赢了，常数因子却输得很惨。经验结论：

```text
元素小（int / double / 小 struct）+ 数量大  → vector 几乎总是更快
需要"拿着位置之后插删永不失效"           → list 才有意义
元素很大（每个几 KB）+ 频繁中间插删       → list 可能划算
```

改动前请**实测**（`-O2` 下计时），不要凭复杂度推导。

### 12.6 `vector` vs `list` 总对比

| 维度 | `vector` | `list` |
|---|---|---|
| 底层 | 连续数组 | 双向链表（节点独立分配） |
| 随机访问 `v[i]` | O(1)，最快 | **不支持** |
| 遍历速度 | 极快（缓存友好） | 慢（cache miss） |
| 尾部插入 | 均摊 O(1)，偶尔搬家 | O(1) |
| 头部插入 | **O(n)** | O(1) |
| 中间插入/删除 | O(n)（memmove） | O(1)（已有位置） |
| 迭代器失效 | 扩容时全部失效 | 只有被删的那个失效 |
| 每个元素额外开销 | 通常 0 | 2 个指针（16 字节）+ 分配器开销 |
| 能否给 C 接口 / `data()` | 能 | 不能 |
| 排序 | `std::sort`（快排，不稳定） | 成员 `sort`（归并，稳定） |
| 典型用途 | 默认首选、栈、缓冲区 | 频繁中间增删、LRU、大对象池 |

---

## 13. 补充：`std::deque` 详解

### 13.1 它到底是什么：一堆"分段的连续数组" + 一个目录

`deque` = **d**ouble-**e**nded **que**ue（双端队列）。它的内存既不是"一整块"，也不是"一个元素一个节点"，而是**分段连续**：

```text
std::deque<int> dq;

                   中控数组（map，一个指针数组）
                ┌──────┬──────┬──────┬──────┬──────┐
                │ 空   │  ●   │  ●   │  ●   │ 空   │
                └──────┴──┬───┴──┬───┴──┬───┴──────┘
                          │      │      │
                          ▼      ▼      ▼
                     ┌────────┬────────┬────────┐
   每一块都是连续内存  │ 1  2  3│ 4  5  6│ 7  8  ?│   ← 块大小通常 512 字节
                     └────────┴────────┴────────┘
                      ↑                        ↑
                   push_front             push_back
                   往前面那块的空位写      往后面那块的空位写
```

三个关键点：

1. **每一块内部是连续的**，所以能像数组一样算下标 → **随机访问 O(1)**。
2. **块和块之间不连续**，中间隔着一个"指针目录"（中控数组），所以要**两次间接**才能到元素。
3. **扩容 = 再分配一块新的，或者扩大中控数组，不用搬已有元素** → 两端插入永远 O(1)（均摊）。

### 13.2 和 `vector` 的核心差别

| 维度 | `vector` | `deque` |
|---|---|---|
| 内存布局 | 一整块连续 | 分段连续 + 中控数组 |
| `push_back` | 均摊 O(1)，满了要**搬家** | 均摊 O(1)，**不搬家** |
| `push_front` | **O(n)** 整体右移 | **O(1)** |
| `pop_front` | **O(n)** 整体左移 | **O(1)** |
| 随机访问 `d[i]` | 一次间接，最快 | 两次间接，略慢 |
| 内存是否连续 | 是 | **否** |
| `data()` / 给 C 接口 | 能 | **不能** |
| `reserve` / `capacity` | 有 | **没有**（它不按"一块大内存"管理） |
| 中间插入/删除 | O(n) | O(n)（更慢） |

```cpp
std::deque<int> dq{1, 2, 3};
dq.push_front(0);          // ✅ O(1)  →  0 1 2 3
dq.push_front(-1);         // ✅ O(1)  → -1 0 1 2 3
int x = dq[3];             // ✅ O(1)  →  2

// dq.reserve(100);        // ❌ 没有 reserve
// int* p = dq.data();     // ❌ 没有 data
```

> 为什么没有 `reserve`？因为 `deque` 压根不需要"一次要一大块"——它按块增长。这也是它能做到"两端操作不搬家"的原因。

### 13.3 失效规则（最容易记错，务必单独记）

`deque` 的失效规则比 `vector` 复杂，因为**"迭代器"和"引用"的命运不一样**：

| 操作 | 迭代器 | 引用 / 指针 |
|---|---|---|
| `push_back` / `push_front` | **全部失效** | **仍然有效** |
| `pop_back` / `pop_front` | 只有被删元素的失效 | 只有被删元素的失效 |
| 中间 `insert` | 全部失效 | 全部失效 |
| 中间 `erase` | 全部失效 | 全部失效 |

**为什么两端插入后"迭代器废了、引用还活着"？** 因为中控数组可能重新分配（迭代器里存着指向中控的指针，所以全废），但**已有元素从来没有被搬动过**（引用指向的是元素本身，所以还活着）。

这个差异正好和第 3 章的"坑 2"呼应：

```cpp
std::deque<int> dq{1, 2, 3};
int& r = dq[1];              // 指向 2 的引用
auto it = dq.begin() + 1;    // 指向 2 的迭代器

dq.push_front(0);            // 中控数组扩了

std::cout << r;              // ✅ 仍然是 2
// std::cout << *it;         // ❌ 迭代器已失效，UB
```

同样的代码把 `deque` 换成 `vector`，`r` 在扩容后也会悬空。

> 一句话：**`deque` 保引用不保迭代器。**

### 13.4 三个日常例子

#### 例 1：两端来回操作（`vector` 干这个要 O(n)）

```cpp
#include <deque>
#include <iostream>

int main() {
    std::deque<int> dq;
    dq.push_back(3);
    dq.push_back(4);
    dq.push_front(2);
    dq.push_front(1);

    for (int x : dq) std::cout << x << ' ';     // 1 2 3 4
    std::cout << '\n';

    dq.pop_front();                              // 2 3 4
    dq.pop_back();                               // 2 3
    std::cout << dq[0] << dq[1] << '\n';         // 23（随机访问，O(1)）
}
```

同一个流程用 `vector`：

```cpp
std::vector<int> v;
for (int i = 1; i <= 4; ++i) v.insert(v.begin(), i);   // 每次 O(n) 整体右移
```

1 万次 `push_front`，`vector` 是 **O(n²)**（上亿次搬运），`deque` 是 **O(n)**。这就是"队列"必须用 `deque` 的原因。

#### 例 2：`stack` / `queue` 的默认底层容器就是 `deque`

```cpp
#include <queue>
#include <stack>
#include <vector>

std::queue<int> q;                          // 底层 = std::deque<int>
std::stack<int> s;                          // 底层 = std::deque<int>
std::stack<int, std::vector<int>> s2;       // 也可以换成 vector（只在一端操作，vector 足够）
```

- `queue` 要 `push_back` + `pop_front`：**必须用 `deque` 或 `list`**，用 `vector` 会因为 `pop_front` 是 O(n) 而变慢。
- `stack` 只在**一端**操作，所以 `vector` 也行，甚至更快（内存连续）。

这是面试常问的一句：**"`stack` 的底层容器能不能换？"→ 能，`vector` 就可以；"`queue` 呢？"→ 不行，`vector` 的 `pop_front` 是 O(n)。**

#### 例 3：滑动窗口 / 单调队列

求"滑动窗口最大值"的 O(n) 解法，核心就是一个 `deque` 存下标：

```cpp
std::deque<int> dq;                 // 存下标，对应值单调递减
for (int i = 0; i < n; ++i) {
    while (!dq.empty() && dq.front() <= i - k) dq.pop_front();   // 弹出窗口外的
    while (!dq.empty() && a[dq.back()] <= a[i]) dq.pop_back();   // 弹出比它小的
    dq.push_back(i);
    if (i >= k - 1) result.push_back(a[dq.front()]);              // 队首就是最大值
}
```

这里同时用到 `push_back`、`pop_back`、`pop_front` 三种操作，**`deque` 是唯一三个都 O(1) 的容器**（`vector` 没有 `pop_front`，`list` 不能随机访问）。

### 13.5 什么时候选 `deque`

| 场景 | 选择 |
|---|---|
| 主要在**尾部**增删，要连续内存 / 要给 C 接口 | `vector` |
| 主要在**两端**增删（队列、滑动窗口、缓冲区） | **`deque`** |
| 要按下标随机访问，又要头部插入 | **`deque`** |
| 要求"元素地址永不变化"、频繁中间插删 | `list` |
| 要按 key 查找 | `map` / `unordered_map` |
| 要判断"这一块内存连续吗" → 答案是否 | 别用 `deque` |

### 13.6 三个容器总对比（背这张表）

| 维度 | `vector` | `deque` | `list` |
|---|---|---|---|
| 内存布局 | 一整块连续 | 分段连续 | 节点分散 |
| 随机访问 `[]` | O(1) 最快 | O(1) 稍慢（两次间接） | **没有** |
| 尾部增删 | 均摊 O(1)（偶尔搬家） | O(1) | O(1) |
| 头部增删 | **O(n)** | **O(1)** | O(1) |
| 中间增删 | O(n) | O(n) | **O(1)**（已有位置） |
| 迭代器失效 | 扩容时全部 | 两端插入后**全部** | 只有被删者 |
| 引用失效 | 扩容时全部 | 两端插入后**不变** | 只有被删者 |
| 每元素额外开销 | 0 | 几乎没有 | 2 指针（16 B） |
| `reserve`/`capacity` | 有 | 无 | 无 |
| `data()` / C 接口 | 能 | 不能 | 不能 |
| 遍历速度 | 最快 | 较快 | 慢 |
| 默认用途 | 万能首选 | 队列 / 双端 / 滑动窗口 | LRU / 频繁中间增删 |

**选择决策树**：

```text
需要按下标随机访问吗？
├─ 是 → 主要在尾部增删？ → vector（默认）
│        └ 主要在两端增删？ → deque
└─ 否 → 需要"拿着位置随便插删都不失效"？ → list
         └ 需要按 key 查？ → unordered_map / map
```

---

## 14. 补充：`std::unordered_map` 详解

### 14.1 它到底是什么：桶数组 + 链表（拉链法）

`unordered_map` 是**哈希表**。结构只有两部分：一个**桶数组**（`bucket`），和挂在每个桶上的**链表**。

```text
std::unordered_map<std::string, int> m;
   m["apple"] = 1;  m["banana"] = 2;  m["cherry"] = 3;

   hash("apple")  % 7 = 3
   hash("banana") % 7 = 3      ← 撞到同一个桶 → 挂成链
   hash("cherry") % 7 = 6

              桶数组 bucket_count = 7
      ┌─────┬─────┬─────┬─────┬─────┬─────┬─────┐
      │  0  │  1  │  2  │  3  │  4  │  5  │  6  │
      └──┬──┴──┬──┴──┬──┴──┬──┴──┬──┴──┬──┴──┬──┘
         │     │     │     │     │     │     │
         ▼     ▼     ▼     ▼     ▼     ▼     ▼
       空    空    空   [apple]→[banana]  空   空   [cherry]
                            ↑
                     同一个桶的多个 key 串成链表
```

两个必须理解的点：

1. **一个 key 落在哪个桶，由 `hash(key) % bucket_count` 决定**。这决定了"O(1) 直接跳过去"。
2. **链表用来处理"撞车"**（不同 key 算出同一个桶号，叫哈希冲突）。所以查找时要在一个桶的链表里逐个比 `key ==`。

### 14.2 一次 `find` 到底做了四步

```cpp
auto it = m.find("banana");
```

```text
① 算哈希：  h = std::hash<std::string>{}("banana")
② 定位桶：  b = h % m.bucket_count()          ← 一步跳到第 b 个桶
③ 遍历桶：  在这个桶挂着的链表上依次比较
④ 确认：    key == "banana"？命中就返回，走到底没找到就返回 m.end()
```

所以：

- **平均 O(1)**：桶里的链表平均只有 0~1 个元素，第 ③ 步几乎不花时间；
- **最坏 O(n)**：所有 key 都撞进同一个桶，退化成一条长链表 → 和线性查找一样。

> 这就是"哈希表最坏 O(n)"的由来。恶意构造一堆同桶的 key 可以打垮服务器（HashDoS 攻击），这也是有些语言给哈希加随机种子的原因。

### 14.3 负载因子与 `rehash`（LRU 里最需要注意的机制）

```text
load_factor（负载因子） = size / bucket_count
```

例如 20 个元素、23 个桶 → `20 / 23 ≈ 0.87`。

规则：**插入后如果 `load_factor > max_load_factor`（默认 1.0），就 `rehash`** —— 桶数组换一个更大的（通常是质数），所有节点**重新计算桶号、重新挂链**。

实测（libstdc++，`clang++ -std=c++17`）：

```text
初始:              bucket_count=0    max_load_factor=1
插入第 1 个元素后 rehash: bucket_count 0  -> 2
插入第 3 个元素后 rehash: bucket_count 2  -> 5
插入第 6 个元素后 rehash: bucket_count 5  -> 11
插入第 12 个元素后 rehash: bucket_count 11 -> 23
结束:  size=20  bucket_count=23  load_factor=0.869565
```

注意 `bucket_count` 一开始是 **0**（`libstdc++` 的空表不分配桶），第一次插入才变成 2。**这些数字是实现细节**，标准只保证"负载因子超了会 rehash"。

#### rehash 的后果：迭代器全废，引用/指针全活

```text
rehash 前：  [1]→[2]  挂在桶 3
rehash 后：  [1] 挂在桶 15，[2] 挂在桶 7      ← 节点的地址没变，只是重新挂了链表
```

| 谁 | rehash 之后 |
|---|---|
| **迭代器**（`find` 返回的那种） | **全部失效** |
| **指向元素的引用 / 指针**（`int& r = m[k]`、`&m[k]`） | **仍然有效** |

验证一下（`for` 里插 1000 个元素，触发多次 rehash）：

```cpp
std::unordered_map<int, int> m{{1, 10}, {2, 20}, {3, 30}};
auto it = m.find(1);
int& r  = it->second;
int* p  = &it->second;

for (int i = 0; i < 1000; ++i) m[i * 7 + 100] = i;   // 多次 rehash

std::cout << r << ' ' << *p;    // 10 10  ← 引用和指针都还活着
// std::cout << *it;            // ❌ 迭代器已失效，UB
```

输出：

```text
rehash 后 r=10 *p=10 (expect 10 10), size=1003
```

**原因**：哈希表的节点是**各自独立 malloc 的**，rehash 只是把节点的 `next` 指针重新指一遍，**节点本身从不搬家**。所以"指向节点内容的引用"永远有效，而"记录了桶位置的迭代器"就废了。

> 这和 `deque` 的规则是同一类现象：**保引用、不保迭代器**。

### 14.4 五种容器的失效规则总表（建议背下来）

| 容器 | 什么操作 | 迭代器 | 引用/指针 |
|---|---|---|---|
| `vector` | 扩容（`push_back`/`insert`/`reserve`） | 全失效 | 全失效 |
| `vector` | `insert`/`erase` 中间 | 该位置及之后 | 该位置及之后 |
| `deque` | `push_front`/`push_back` | **全失效** | **仍有效** |
| `deque` | 中间插删 | 全失效 | 全失效 |
| `list` | 任何插删（非自身） | **不受影响** | **不受影响** |
| `unordered_map` | `rehash` | **全失效** | **仍有效** |
| `unordered_map` | `erase` | 只有被删者 | 只有被删者 |
| `map` | 插入/删除 | 只有被删者 | 只有被删者（节点永不移动） |

一句话记忆：

```text
连续内存的（vector）           → 搬家，引用和迭代器一起死
分段的（deque）/ 散列的（unordered_map） → 不搬家，引用活着，迭代器死
节点的（list / map）           → 都不动，谁都不死
```

### 14.5 六个必踩的坑

#### 坑 1：`operator[]` 会**插入**！

```cpp
std::unordered_map<std::string, int> m;

bool has = m.count("x") > 0;     // false，size 还是 0
int v = m["x"];                  // ⚠️ 悄悄插入了 ("x", 0)，size 变 1
```

实测：

```text
A count("x") 后: has=0 size=0
A m["x"] 后:     v=0   size=1
```

后果最典型的写法是"检查一下，然后什么都不做"：

```cpp
if (m["user"] == 0) { /* 以为没这个 key */ }   // ❌ 已经把它插进去了
```

正确做法（**只查不插**）：

| 写法 | 行为 |
|---|---|
| `m.find(k) != m.end()` | 不插入，最通用 |
| `m.count(k)` | 不插入，返回 0/1 |
| `m.contains(k)`（C++20） | 不插入，最直观 |
| `m.at(k)` | 不插入，**不存在会抛 `out_of_range`** |

#### 坑 2：`insert` **不会覆盖**已有 key

```cpp
std::unordered_map<int, int> m{{1, 10}};
m.insert({1, 99});              // 已存在 → 什么都不做，仍是 10
m.insert_or_assign(1, 99);      // C++17 → 覆盖，变成 99
```

实测：

```text
D insert 已存在: 10 (expect 10)
D insert_or_assign: 99 (expect 99)
```

想"有则改、无则插"，必须用 `insert_or_assign` 或 `m[k] = v`。

#### 坑 3：`emplace` 和 `insert` 语义一样，`try_emplace` 才真的省

```cpp
m.emplace(1, 99);          // 已存在 → 不插入，但参数可能已经构造出来了
m.try_emplace(1, 99);      // 已存在 → 连参数都不构造，直接返回
```

当 value 是 `std::string`、`std::vector` 这类大对象时，`try_emplace` 能省掉一次无谓的构造+析构。

#### 坑 4：遍历顺序**不可预测**，而且 rehash 后会变

```cpp
std::unordered_map<int, std::string> m;
m[3] = "c"; m[1] = "a"; m[2] = "b";      // 插入顺序 3,1,2

for (const auto& [k, v] : m) std::cout << k << ' ';
```

实测输出：

```text
2 1 3
```

**不是插入顺序，也不是 key 顺序**。所以：

- 要按 key 有序 → 用 `std::map`
- 要按插入顺序 → `unordered_map` 做不到，得**额外维护一个链表**——这正是 LRU 干的事

#### 坑 5：遍历时删除元素

```cpp
// ❌ 错：erase 后 it 失效，再 ++it 是 UB
for (auto it = m.begin(); it != m.end(); ++it)
    if (it->first % 2 == 0) m.erase(it);

// ✅ 对：用 erase 的返回值接住下一个迭代器
for (auto it = m.begin(); it != m.end(); ) {
    if (it->first % 2 == 0) it = m.erase(it);
    else                    ++it;
}
```

实测 `size=5`（10 个删掉 5 个偶数），正确。

> 注意：`unordered_map` 的 `erase(it)` 返回下一个迭代器是 C++11 起支持的。C++11 之前只能写 `m.erase(it++)`。

#### 坑 6：自定义 key 类型，必须提供"哈希"和"相等"

```cpp
struct Point { int x, y; };

// ① 相等判断：必须自己写
bool operator==(const Point& a, const Point& b) { return a.x == b.x && a.y == b.y; }

// ② 哈希函数：必须自己写（标准库不知道怎么算 Point 的哈希）
struct PointHash {
    std::size_t operator()(const Point& p) const {
        return std::hash<int>{}(p.x) ^ (std::hash<int>{}(p.y) << 1);
    }
};

std::unordered_map<Point, int, PointHash> grid;
grid[{1, 2}] = 100;
```

实测：

```text
E grid[{1,2}]=100 grid.at({3,4})=200 size=2
```

如果只写 `==` 不写哈希 → 编译错误；如果哈希函数写得太差（比如永远返回 0）→ 所有元素挤进一个桶，退化成 O(n)。

### 14.6 最经典的用法：词频统计

```cpp
std::vector<std::string> words{"a", "b", "a", "c", "a"};
std::unordered_map<std::string, int> freq;

for (const auto& w : words) ++freq[w];       // 不存在就插入 0，再 +1

std::cout << freq["a"];                       // 3
std::cout << freq.at("b");                    // 1
```

实测：`freq[a]=3  size=3`。

这一行 `++freq[w]` 就是 `operator[]` 的"插入副作用"被**正面利用**的写法——所以`operator[]` 不是坏东西，是**必须搞清楚它会不会插**。

### 14.7 `map` vs `unordered_map` 怎么选

| 维度 | `map` | `unordered_map` |
|---|---|---|
| 底层 | 红黑树 | 哈希表（桶 + 链表） |
| 查找/插入/删除 | **O(log n)** 稳定 | **平均 O(1)**，最坏 O(n) |
| 是否有序 | 有序（按 key 升序） | 无序，遍历顺序不可预测 |
| 能否范围查询（`lower_bound` 等） | 能 | **不能** |
| 迭代器失效 | 只有被删者 | rehash 时**全部**失效 |
| 引用失效 | 只有被删者 | 只有被删者 |
| 内存 | 每节点 3 指针，紧凑 | 桶数组 + 每节点 next 指针 |
| 典型用途 | 要有序输出、范围查找 | 纯查找、统计、去重、LRU |

```text
只要"按 key 查/插/删" → unordered_map（更快）
要"按 key 顺序遍历"或"找 >= x 的第一个" → map
```

### 14.8 它在 LRU 里的角色（一个容易被误解的点）

回顾第 3.3 节：`pos_` 的类型是

```cpp
std::unordered_map<int, std::list<Item>::iterator> pos_;
```

**value 里存的是 `list` 的迭代器，不是 `unordered_map` 自己的迭代器。**

于是有个关键结论：

> **`pos_` 中途 rehash，完全不影响 LRU 的正确性。**

因为 rehash 只是把 `pos_` 自己的节点重新挂桶，**value 里那个 `list::iterator` 是一个普通值**（记录 list 节点的地址），list 的节点从头到尾没动过，所以它照样有效。

真正需要注意的只有一处：**遍历 `pos_` 的时候不要插入新元素**。而 LRU 的 `get`/`put` 都是"`find` 一次就用完"，不存在跨 rehash 保存 map 迭代器的情况，所以天然安全。

#### 顺手一个优化：构造时 `reserve`

```cpp
explicit LRUCache(size_t capacity) : capacity_(capacity) {
    pos_.reserve(capacity + 1);      // 一次性把桶开够，避免运行中反复 rehash
}
```

`unordered_map` 靠 rehash 逐步长大，每次都伴随"重新挂链 + 迭代器失效"。容量已知时先 `reserve` 能省掉这些开销。

> 注意 `reserve(n)` 的作用是"让桶数至少能装下 n 个元素（按当前 `max_load_factor` 换算）"，**不是** `vector` 那种"预留一段连续内存"。

### 14.9 复杂度和内存

| 操作 | 平均 | 最坏 |
|---|---|---|
| `find` / `count` / `at` | O(1) | O(n) |
| `insert` / `emplace` | O(1) | O(n) |
| `erase(key)` | O(1) | O(n) |
| 遍历全部元素 | O(n) | O(n) |
| `rehash` | O(n)（一次，摊到每次插入上是 O(1)） | O(n) |

内存：每个节点 ≈ `key + value + next 指针`（`libstdc++` 还会缓存哈希值），外加**桶数组**（桶数 ≈ size / max_load_factor）。所以 `unordered_map` 通常比 `map` **更费内存、但更快**。

`size` 是元素数，`bucket_count` 是桶数，`load_factor = size / bucket_count`，三者是三个不同概念，别混。

### 14.10 三个面试追问

1. **"为什么哈希表最坏是 O(n)？"** → 所有 key 落在同一个桶，退化成单链表线性查找。平均 O(1) 的前提是"哈希分布均匀 + 负载因子有上界"。
2. **"`resize` 和 `rehash` 什么关系？"** → `rehash(n)` 直接指定桶数；`resize(n)` 是"让桶数至少能装下 n 个元素"（内部也是 rehash）。两者都会让**迭代器失效、引用不变**。
3. **"为什么不用红黑树（`map`）？"** → 不需要有序时，哈希的平均 O(1) 比树的 O(log n) 快，代码也更简单；代价是放弃有序性、最坏情况退化和更多内存。

---

## 15. 一句话收尾

> **`unordered_map` 负责"哪都能一步找到"，`list` 负责"顺序随时能改"。**
> 哈希表里存的不是数据，而是**链表的迭代器**——这根绳子把两个 O(1) 缝在一起，LRU 才是 O(1)。
> 记住三条铁律：**`get` 也算使用**、**两个容器必须同步删**、**先删 map 再删 list**。
