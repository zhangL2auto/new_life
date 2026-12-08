#include <iostream>
#include <list>
#include <string>
#include <unordered_map>
#include <utility>
using namespace std;

// ============================================================
// 第 5 章练习：用 list + unordered_map 实现 O(1) LRU Cache
//
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 05_lru_practice.cpp -o p5 && ./p5
//
// 写完运行，把 [FAIL] 变成 [PASS]。
// 参考文档：05_LRU.md（先自己设计，再对照 lru_cache.cpp）
//
// 要求：
//   1. get 命中要把节点移到最前（标记为最近使用）
//   2. put 已存在的 key 要更新值并移到最前
//   3. put 新 key 且满了，先淘汰最久未使用的（尾部）
//   4. get / put 都是 O(1)
// ============================================================

#define CHECK(...)                                                       \
    do {                                                              \
        cout << ((__VA_ARGS__) ? "[PASS] " : "[FAIL] ") << #__VA_ARGS__ \
             << "  (line " << __LINE__ << ")" << endl;                \
    } while (0)

class LRUCache {
public:
    explicit LRUCache(int capacity) : cap_(capacity) {}

    // 命中返回值并把节点移到链表头；未命中返回 -1
    int get(int key) {
        // TODO
        (void)key;
        return -1;
    }

    void put(int key, int value) {
        // TODO
        (void)key;
        (void)value;
    }

private:
    int cap_;
    // front = 最近使用，back = 最久未使用
    list<pair<int, int>> items_;  // (key, value)
    unordered_map<int, list<pair<int, int>>::iterator> index_;

    // 提示（需要就取消注释自己用）：
    // void move_to_front(int key) {
    //     items_.splice(items_.begin(), items_, index_[key]);
    // }
};

// ------------------------------------------------------------
// 附加题：只用 unordered_map + 一个自增时间戳行不行？
// 写下你的判断和理由（提示：淘汰时要找最小时间戳，复杂度是多少？）
// 答：
// ------------------------------------------------------------

int main() {
    cout << "===== 用例 1：LeetCode 146 标准用例 =====" << endl;
    {
        LRUCache cache(2);
        cache.put(1, 1);
        cache.put(2, 2);
        CHECK(cache.get(1) == 1);   // 1 变成最近使用
        cache.put(3, 3);            // 淘汰 2
        CHECK(cache.get(2) == -1);
        cache.put(4, 4);            // 淘汰 1
        CHECK(cache.get(1) == -1);
        CHECK(cache.get(3) == 3);
        CHECK(cache.get(4) == 4);
    }

    cout << "\n===== 用例 2：更新已存在的 key =====" << endl;
    {
        LRUCache cache(2);
        cache.put(1, 1);
        cache.put(2, 2);
        cache.put(1, 100);          // 更新值，不应淘汰 2
        CHECK(cache.get(1) == 100);
        CHECK(cache.get(2) == 2);
    }

    cout << "\n===== 用例 3：容量为 1 =====" << endl;
    {
        LRUCache cache(1);
        cache.put(1, 1);
        CHECK(cache.get(1) == 1);
        cache.put(2, 2);            // 淘汰 1
        CHECK(cache.get(1) == -1);
        CHECK(cache.get(2) == 2);
        CHECK(cache.get(3) == -1);  // 未命中不能影响已有元素
        CHECK(cache.get(2) == 2);
    }

    cout << "\n===== 用例 4：get 也要算作使用 =====" << endl;
    {
        LRUCache cache(2);
        cache.put(1, 1);
        cache.put(2, 2);
        cache.get(1);               // 1 最近使用，2 变成最久未使用
        cache.put(3, 3);            // 淘汰 2
        CHECK(cache.get(2) == -1);
        CHECK(cache.get(1) == 1);
        CHECK(cache.get(3) == 3);
    }

    return 0;
}
