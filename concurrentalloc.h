#pragma once 
#include "common.h"
#include "threadcache.h"

// 通过tls,每个线程无锁获取自己的thradcache对象
static void* concurrentAlloc(size_t size)
{
    if (pTLSThreadCache == nullptr)
    {
        pTLSThreadCache = new ThreadCache;
    }
    // std::cout << std::this_thread::get_id() << ": " << pTLSThreadCache << std::endl;
    return pTLSThreadCache->allocate(size);
}

static void concurrentFree(void* ptr, size_t size)
{
    assert(pTLSThreadCache);
    pTLSThreadCache->deAllocate(ptr, size);
}
