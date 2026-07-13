#pragma once
#include <iostream>
#include <list>
#include <vector>
#include <cassert>
#include <thread>
#include <mutex>

#ifdef _WIN64
typedef unsigned long long PAGE_ID;
#elif _WIN32
typedef size_t PAGE_ID;
#endif

static const size_t MAX_BYTES = 1024 * 256;
static const size_t N_FREELIST = 208;
static void *&nextObj(void *obj)
{
    return *((void **)obj);
}
// 管理切分好的小对象的自由链表
class FreeList
{
public:
    // 插入 - 头插
    void push(void *obj)
    {
        assert(obj);
        nextObj(obj) = _freeList;
        _freeList = obj;
    }
    void pushRange(void *start, void *end)
    {
        nextObj(end) = _freeList;
        _freeList = start;
    }

    // 删除
    void *pop()
    {
        assert(_freeList);
        void *obj = _freeList;
        _freeList = nextObj(obj);

        return obj;
    }
    bool empty()
    {
        return _freeList == nullptr;
    }

    size_t &maxSize()
    {
        return _maxSize;
    }

private:
    void *_freeList = nullptr;
    size_t _maxSize = 1;
};

// 计算对象大小的内存对齐映射规则
/*
 * 规则:
 * 字节大小                           对齐方式                      桶数量
 * [1, 128]                         --> 8byte对齐               freeList:[1, 16)
 * [128 + 1, 1024]                  --> 16byte对齐              freeList:[16, 72)
 * [1024 + 1, 8 * 1024]             --> 128byte对齐             freeList:[72, 128)
 * [8 * 1024 + 1, 64 * 1024]        --> 1024byte对齐            freeList:[128, 184)
 * [64 * 1024 + 1, 256 * 1024]      --> 8 * 1024对齐            freeList:[184, 208)
 */
class SizeClass
{
public:
    // 根据size确定对齐后的size,  7 -> 8   129 -> 144
    static inline size_t roundUp(size_t size)
    {
        if (size <= 128)
        {
            return _roundUp(size, 8);
        }
        else if (size <= 1024)
        {
            return _roundUp(size, 16);
        }
        else if (size <= 8 * 1024)
        {
            return _roundUp(size, 128);
        }
        else if (size <= 64 * 1024)
        {
            return _roundUp(size, 1024);
        }
        else if (size <= 256 * 1024)
        {
            return _roundUp(size, 8 * 1024);
        }
        else
        {
            assert(false);
            return -1;
        }
    }
    static inline size_t index(size_t bytes)
    {
        assert(bytes <= MAX_BYTES);
        static int group_array[4] = {16, 56, 56, 56};
        if (bytes <= 128)
        {
            return _index(bytes, 8);
        }
        else if (bytes <= 1024)
        {
            return _index(bytes - 128, 16) + group_array[0];
        }
        else if (bytes <= 8 * 1024)
        {
            return _index(bytes - 1024, 128) + group_array[0] + group_array[1];
        }
        else if (bytes <= 64 * 1024)
        {
            return _index(bytes - 1024 * 8, 1024) + group_array[0] + group_array[1] + group_array[2];
        }
        else if (bytes <= 256 * 1024)
        {
            return _index(bytes - 1024 * 64, 8 * 1024) + group_array[0] + group_array[1] + group_array[2] + group_array[3];
        }
        else
        {
            assert(false);
        }
        return -1;
    }

    // 一次threadcache从centralcache中获取对象数量
    static size_t numMoveSize(size_t size) // size: 单个对象大小
    {
        assert(size > 0);
        int num = MAX_BYTES / size;
        if (num < 2)
            num = 2;
        if (num > 512)
            num = 512;
        return num;
    }

private:
    // size, 对齐方式 size申请内存大小, alignNum对齐数
    static inline size_t _roundUp(size_t bytes, size_t alignNum)
    {
        size_t alignSize = 0; // 对齐之后的大小
        if (bytes % alignNum != 0)
        {
            alignSize = (bytes / alignNum + 1) * alignNum;
        }
        else
        {
            alignSize = bytes;
        }
        return alignSize;

        // return ((bytes + alignNum - 1) & ~(alignNum - 1));
    }
    static inline size_t _index(size_t bytes, int alignNum)
    {
        if (bytes % alignNum == 0)
        {
            return bytes / alignNum - 1;
        }
        else
        {
            return bytes / alignNum;
        }
    }
};

// 管理多个连续页大块内存跨度结构Span
struct Span
{
    PAGE_ID _pageId = 0;   // 大块内存起始页号
    size_t _n = 0;         // 页数量
    Span *_next = nullptr; // 双向链表
    Span *_prev = nullptr;

    size_t _useCount = 0;       // 切好的小块内存被分配的计数
    void *_freeLists = nullptr; // 切好的小块内存的自由链表
};

// 带头双向循环链表
class SpanList
{
public:
    SpanList()
    {
        _head = new Span;
        _head->_next = _head;
        _head->_prev = _head;
    }
    void insert(Span *pos, Span *newSpan)
    {
        assert(pos);
        assert(newSpan);
        Span *prev = pos->_prev;
        prev->_next = newSpan;
        newSpan->_prev = prev;
        newSpan->_next = pos;
        pos->_prev = newSpan;
    }
    void erase(Span *pos)
    {
        assert(pos);
        assert(pos != _head);
        Span *prev = pos->_prev;
        Span *next = pos->_next;

        prev->_next = next;
        next->_prev = prev;
    }
    
    std::mutex _mtx; // 桶锁,多线程访问同一个桶时就需要加锁了, 不访问同一个桶则不需要加锁

private:
    Span *_head = nullptr;
};