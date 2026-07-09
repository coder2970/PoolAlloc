#include "threadcache.h"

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

}

void* ThreadCache::fetchFromCenterCache(size_t index, size_t size)
{}