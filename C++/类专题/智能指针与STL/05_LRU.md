# 第 5 章：LRU Cache

> 配套脚本：[lru_cache.cpp](lru_cache.cpp)
>
> 一句话：LRU = 哈希表负责 O(1) 查找，双向链表负责 O(1) 调整新旧顺序。

---

## 1. 本章目标

实现一个 LRU Cache：

```cpp
LRUCache cache(capacity);
cache.put(key, value);
cache.get(key);
```

要求：

- `get` 和 `put` 都是 O(1)
- 容量满时淘汰最久未使用的 key
- `get` 命中也算一次使用，要把节点移到最前面

---

## 2. 为什么用 list + unordered_map

### 2.1 只用 vector 行不行？

不行。LRU 需要频繁把某个元素从中间移到头部，`vector` 中间移动是 O(n)。

### 2.2 只用 list 行不行？

`list` 删除/移动到头部是 O(1)，但查找是 O(n)。

### 2.3 组合

```text
list<pair<int,int>> items;
unordered_map<int, list<pair<int,int>>::iterator> pos;
```

- `list`：保存 `(key, value)`，越靠前越新
- `unordered_map`：key -> 链表节点迭代器，O(1) 定位

---

## 3. 数据结构

```cpp
class LRUCache {
    size_t capacity_;
    list<pair<int,int>> items_;
    unordered_map<int, list<pair<int,int>>::iterator> pos_;
};
```

链表布局：

```text
front（最新） -> ... -> back（最旧）
```

- 访问一个 key：把它 `splice` 到 `front`
- 插入新 key：放到 `front`
- 容量满：删除 `back`

---

## 4. get 流程

```cpp
int get(int key) {
    auto it = pos_.find(key);
    if (it == pos_.end()) {
        return -1;
    }

    touch(it->second);
    return it->second->second;
}
```

步骤：

1. 在 `unordered_map` 里找 key
2. 找不到返回 -1
3. 找到就把对应链表节点移到最前面
4. 返回 value

---

## 5. put 流程

```cpp
void put(int key, int value) {
    auto it = pos_.find(key);

    if (it != pos_.end()) {
        it->second->second = value;
        touch(it->second);
        return;
    }

    items_.push_front({key, value});
    pos_[key] = items_.begin();

    if (items_.size() > capacity_) {
        auto last = prev(items_.end());
        pos_.erase(last->first);
        items_.pop_back();
    }
}
```

分两种情况：

### 5.1 key 已存在

- 更新 value
- 移到最前面

### 5.2 key 不存在

- 插入到链表头
- 记录迭代器
- 如果超容量，删除链表尾
- 同时删除 `unordered_map` 里的记录

---

## 6. splice 是什么

```cpp
void touch(Iter it) {
    items_.splice(items_.begin(), items_, it);
}
```

`list::splice` 把某个节点从原位置“摘下来”挂到新位置，不拷贝、不析构，复杂度 O(1)。

这就是 LRU 能做到 O(1) 的关键。

---

## 7. 复杂度

| 操作 | 复杂度 |
|---|---|
| `get` | O(1) 平均 |
| `put` | O(1) 平均 |
| 淘汰尾部 | O(1) |
| 移动到头部 | O(1) |

空间：O(capacity)。

---

## 8. 边界情况

- `capacity == 0`：任何 `put` 都不应留下元素
- `get` 不存在的 key：返回 -1
- `put` 已存在的 key：只更新，不增加容量
- 容量刚好满：先插入再淘汰，还是先淘汰再插入？两种都可以，注意顺序
- 链表为空时不要访问 `back`
- `unordered_map` 和 `list` 必须同步删除

---

## 9. 常见错误

### 9.1 只在 get 时移动节点

`put` 更新已有 key 时也要移动到最前面。

### 9.2 忘记删除 map 中的旧 key

删除链表尾节点后，必须同时：

```cpp
pos_.erase(last->first);
items_.pop_back();
```

否则 `unordered_map` 里会留下无效迭代器。

### 9.3 用 vector 做中间移动

`vector` 中间插入/删除是 O(n)，不满足 O(1)。

### 9.4 把 list 迭代器存错

`pos_[key]` 必须存 `list` 的迭代器，不能存指针或索引。

---

## 10. 自测

闭卷完成：

- [ ] 写出 `LRUCache` 的成员变量
- [ ] 写出 `get`
- [ ] 写出 `put`
- [ ] 写出 `touch`
- [ ] 解释为什么用 `list` 而不是 `vector`
- [ ] 解释 `splice` 为什么是 O(1)
- [ ] 解释 `unordered_map` 存的是什么
- [ ] 处理 `capacity == 0`

运行 `lru_cache.cpp`，输出应为：

```text
===== 1. 放入 1、2 =====
cache: 2=2 1=1

===== 2. 访问 1，1 变成最新 =====
get(1) = 1
cache: 1=1 2=2

===== 3. 放入 3，容量满，淘汰最久未使用的 2 =====
cache: 3=3 1=1
get(2) = -1（应为 -1）

===== 4. 放入 4，淘汰 1 =====
cache: 4=4 3=3
get(1) = -1（应为 -1）
get(3) = 3（应为 3）
get(4) = 4（应为 4）
```
