/*
 * @Author: ZhangL
 * @Date: 2026-12-03 16:51:07
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2026-12-04 16:06:51
 * @Description: 
 */
#include <iostream>
#include <utility>
#include <windows.h>
using namespace std;

// ============================================================
// 五法则 练习：请你补全 4 个函数（拷贝构造 / 拷贝赋值 / 移动构造 / 移动赋值）
//
// 场景：Box 拥有一个堆上的 int（p_ 指向它）。
// 目标：让下面 4 个测试都输出正确数值，且程序不崩溃。
//
class Box 
{
    int* p_;
public:
// 构造函数
    Box(int v) : p_(new int(v)){
        cout << "  构造 *p_=" << *p_ << endl;
    }
    ~Box(){
        delete p_;
        cout << "  析构" << endl;
    }
// 拷贝构造
    Box(const Box& o) : p_(o.p_? new int(*o.p_) : nullptr) {
        cout << "  拷贝构造" << endl;
    }
// 拷贝赋值
    Box& operator=(const Box& o) {
        if(this != &o){
            delete p_;
            p_ = o.p_? new int(*o.p_) : nullptr;
        }
        return *this;


    }
// 移动构造
    Box(Box&& o) noexcept : p_(o.p_){
        o.p_ = nullptr;
    }
// 移动赋值
    Box& operator=(Box&& o) noexcept {
        if(this != &o){
            delete p_;
            p_ = o.p_;
            o.p_ = nullptr;
        }
        return *this;
    }
};
// 提示（每个函数只需 1~2 行）：
//   拷贝构造：p_ = new int(*o.p_);           // 另 new 一个，复制值
//   拷贝赋值：if(this!=&o){ delete p_; p_ = new int(*o.p_); }
//   移动构造：p_ = o.p_; o.p_ = nullptr;     // 拿指针 + 对方置空
//   移动赋值：if(this!=&o){ delete p_; p_ = o.p_; o.p_ = nullptr; }
//
// 当前是"空壳"（p_ 置 nullptr），所以直接运行会输出 -1 / 0（错误值），
// 填完后应输出正确数值。
// ===========================================================