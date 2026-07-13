#include "threadcache.h"
#include "centralcache.h"

thread_local ThreadCache* pTLSThreadCache = nullptr;

void* ThreadCache::allocate(size_t size)
{
    assert(size <= MAX_BYTES);
    size_t alignSize = SizeClass::roundUp(size); // 对齐后的大小
    size_t index = SizeClass::index(size);// 桶的编号
    if (!_freeList[index].empty())
    {
        return _freeList[index].pop();
    }
    else
    {
        // freeList为空了, 向下一层去申请
        return fetchFromCenterCache(index, alignSize);
    }
}

void ThreadCache::deAllocate(void *ptr, size_t size)
{
    assert(ptr);
    assert(size <= MAX_BYTES);
    
    // 找出映射的自由链表桶,并插入
    size_t index = SizeClass::index(size);
    _freeList[index].push(ptr);
}

void* ThreadCache::fetchFromCenterCache(size_t index, size_t size)
{
    // 慢开始
    // 1. 最开始不会一次向centralcache申请太多,可能用不完会浪费
    // 2. 如果不断有size大小的内存需求,batchnum就会不断增长至上限 numMoveSize
    // 3. 对象很小, numMoveSize就很大(具体看numMoveSize)实现, 对象很大,numMoveSize上限就很小
    size_t batchNum = std::min(_freeList[index].maxSize(), SizeClass::numMoveSize(size));
    if (_freeList[index].maxSize() == batchNum)
    {
        _freeList[index].maxSize() += 1;
    }

    void* start = nullptr;
    void *end = nullptr;
    size_t actualNum = CentralCache::getInstance()->fetchRangeObj(start, end, batchNum, size);
    assert(actualNum > 1);
    if (actualNum == 1)
    {
        assert(start == end);
        return start;
    }
    else
    {
        // 申请到多个对象,将剩下的对象挂载到桶中
        _freeList[index].pushRange(nextObj(start), end);
        return start;
    }
}