#pragma once
#include "common.h"

// 每个线程独享一个ThreadCache
class ThreadCache
{
public:
    // 申请空间
    void* allocate(size_t size);


    // 释放空间
    // 根据size确定这块内存在哪个哈希桶上
    void deAllocate(void* ptr, size_t size);
    // 从中心缓存获取对象
    void* fetchFromCenterCache(size_t index, size_t size);
private:
    FreeList _freeList[N_FREELIST]; // 哈希桶
};

// TLS thread local storage
static thread_local ThreadCache* pTLSThreadCache = nullptr;