// 定长内存池
#pragma once
#include <time.h>
#include <iostream>
#include <string>
#include <list>
#include <vector>
template <class T>
class ObjectPool
{
public:
    // 针对T对象,开辟定长内存 类似于cpp中的new
    T *New()
    {
        T *obj = nullptr;
        // 0. 如果freeList不为空,那么优先从freeList中拿内存
        if (_freeList)
        {
            // 头删
            void *next = *((void **)_freeList);
            obj = (T*)_freeList;
            _freeList = next;
        }
        else
        {
            // 1. 初始: 全空, 先申请一块较大的内存 如果连一个T对象的空间都不足,就丢弃剩余空间,然后申请新的一块空间
            // if (_memory == nullptr)
            if (_remainBytes < sizeof(T))
            {
                _remainBytes = 128 * 1024;
                _memory = (char *)malloc(_remainBytes); // 每次申请128kb字节
                if (_memory == nullptr)
                {
                    throw std::bad_alloc();
                }
            }

            obj = (T *)_memory;
            size_t objSize = sizeof(T) < sizeof(void *) ? sizeof(void *) : sizeof(T);
            _memory += objSize;
            _remainBytes -= objSize;
        }

        // 定位new, 显示调用T的构造
        new (obj) T;
        return obj;
    }

    // 释放
    void Delete(T *obj)
    {
        obj->~T();
        // 头插 降低复杂度
        // 处理头部的4/8个字节,用于存储下一个指针的地址
        // *(int*)obj = nullptr;
        *(void **)obj = _freeList; // 适配 32 和 64 位系统
        _freeList = obj;
    }

private:
    char *_memory = nullptr;   // 当前大块内存中,下一个可分配位置
    void *_freeList = nullptr; // 自由链表, 用于回收内存
    size_t _remainBytes = 0;   // 剩余空间
};
struct TreeNode
{
    int _val;
    TreeNode *_left;
    TreeNode *_right;

    TreeNode()
        : _val(0), _left(nullptr), _right(nullptr)
    {
    }
};
void TestObjectPool()
{
    // 申请释放的轮次
    const size_t Rounds = 3;

    // 每轮申请释放多少次
    const size_t N = 100000;

    size_t begin1 = clock();
    std::vector<TreeNode *> v1;
    v1.reserve(N);

    for (size_t j = 0; j < Rounds; ++j)
    {
        for (int i = 0; i < N; ++i)
        {
            v1.push_back(new TreeNode);
        }
        for (int i = 0; i < N; ++i)
        {
            delete v1[i];
        }
        v1.clear();
    }

    size_t end1 = clock();

    ObjectPool<TreeNode> TNPool;
    size_t begin2 = clock();
    std::vector<TreeNode *> v2;
    v2.reserve(N);

    for (size_t j = 0; j < Rounds; ++j)
    {
        for (int i = 0; i < N; ++i)
        {
            v2.push_back(TNPool.New());
        }
        for (int i = 0; i < 100000; ++i)
        {
            TNPool.Delete(v2[i]);
        }
        v2.clear();
    }
    size_t end2 = clock();

    std::cout << "new cost time:" << end1 - begin1 << std::endl;
    std::cout << "object pool cost time:" << end2 - begin2 << std::endl;
}