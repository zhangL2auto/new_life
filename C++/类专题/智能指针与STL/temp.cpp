/*
 * @Author: ZhangL
 * @Date: 2026-12-08 17:03:53
 * @LastEditors: ZhangL
 * @LastEditTime: 2026-12-08 17:07:47
 * @FilePath: /突破/C++/类专题/智能指针与STL/temp.cpp
 */
#include <iostream>
#include <vector>

using namespace std;

int main(){
    vector<int> v = {1, 2, 3};
    v.push_back(5);

    std::cout << v.size() << std::endl;
    std::cout << v.capacity() << std::endl;

    for (int x : v){
        std::cout << x << std::endl;
    }

    v.resize(10);
    v.reserve(100);
    std::cout << v.size() << std::endl;
    std::cout << v.capacity() << std::endl;
}