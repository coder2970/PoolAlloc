#pragma once

#include "common.h"

// 设计成饿汉模式 保证每个进程只有一个centralcache
class CentralCache
{
public:
    static CentralCache* getInstance()
    {
        return &_sInstance;
    }
    // 从centralcache获取一定数量的对象返回给threadcache
    size_t fetchRangeObj(void*& start, void*& end, size_t batchNum, size_t size);
    // 获取一个非空的span
    Span* getOneSpan(SpanList& list, size_t size);
private:
    SpanList _spanlists[N_FREELIST]; // 同threadCache保持一致

private:
    CentralCache(){}
    CentralCache(const CentralCache&) = delete;
    static CentralCache _sInstance;
};