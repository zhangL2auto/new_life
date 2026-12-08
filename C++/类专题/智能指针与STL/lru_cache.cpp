#include <iostream>
#include <list>
#include <unordered_map>
using namespace std;

// ============================================================
// LRU Cache 综合练习
// 编译运行（先 cd 到本目录）：
//   clang++ -std=c++17 lru_cache.cpp -o lru_cache && ./lru_cache
//
// 要求：
//   get(key)      -> 存在返回 value，并把这个 key 移到最前面
//   put(key,value)-> 存在则更新并移到最前面
//                    不存在则插入最前面；超容量就删除最后面
//   get / put 都是 O(1)
//
// 数据结构：
//   list<pair<int,int>>                 存 (key, value)，越靠前越新
//   unordered_map<int, list<...>::iterator>  快速定位节点
// ============================================================

class LRUCache {
public:
    explicit LRUCache(size_t capacity) : capacity_(capacity) {}

    int get(int key) {
        auto it = pos_.find(key);
        if (it == pos_.end()) {
            return -1;
        }

        touch(it->second);
        return it->second->second;
    }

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

    void print() const {
        cout << "cache: ";
        for (const auto& [k, v] : items_) {
            cout << k << "=" << v << " ";
        }
        cout << endl;
    }

private:
    using Item = pair<int, int>;
    using Iter = list<Item>::iterator;

    void touch(Iter it) {
        items_.splice(items_.begin(), items_, it);
    }

    size_t capacity_;
    list<Item> items_;
    unordered_map<int, Iter> pos_;
};

int main() {
    LRUCache cache(2);

    cout << "===== 1. 放入 1、2 =====" << endl;
    cache.put(1, 1);
    cache.put(2, 2);
    cache.print();

    cout << "\n===== 2. 访问 1，1 变成最新 =====" << endl;
    cout << "get(1) = " << cache.get(1) << endl;
    cache.print();

    cout << "\n===== 3. 放入 3，容量满，淘汰最久未使用的 2 =====" << endl;
    cache.put(3, 3);
    cache.print();
    cout << "get(2) = " << cache.get(2) << "（应为 -1）" << endl;

    cout << "\n===== 4. 放入 4，淘汰 1 =====" << endl;
    cache.put(4, 4);
    cache.print();
    cout << "get(1) = " << cache.get(1) << "（应为 -1）" << endl;
    cout << "get(3) = " << cache.get(3) << "（应为 3）" << endl;
    cout << "get(4) = " << cache.get(4) << "（应为 4）" << endl;

    return 0;
}
