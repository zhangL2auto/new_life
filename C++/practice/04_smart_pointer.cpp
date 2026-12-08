#include <iostream>
#include <memory>
using namespace std;

// 主题4：RAII、unique_ptr / shared_ptr / weak_ptr、循环引用
// 任务：
// 1. 用 unique_ptr 创建对象，验证"不能拷贝、只能 move"，move 后原指针为 null
// 2. 用 shared_ptr 共享对象，打印 use_count
// 3. 用 weak_ptr 观察 shared_ptr（lock() 转换），不增加计数
// 4. 构造双向链表 Node（next 用 shared_ptr、prev 用 weak_ptr），验证不会循环引用泄漏

int main() {
    // TODO: 在这里实现

    return 0;
}
