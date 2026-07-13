#include "centralcache.h"

CentralCache CentralCache::_sInstance;
Span* CentralCache::getOneSpan(SpanList& list, size_t size)
{
    return nullptr;
}
size_t CentralCache::fetchRangeObj(void*& start, void*& end, size_t batchNum, size_t size)
{
    size_t index = SizeClass::index(size);
    _spanlists[index]._mtx.lock();
    Span* span = getOneSpan(_spanlists[index], size);
    assert(span);
    assert(span->_freeLists);

    // 从span中获取batchnum个对象
    // 如果不够batchNum个, 有多少拿多少
    start = span->_freeLists;
    end = start;
    size_t i = 0;
    size_t actualNum = 1;
    while (i < batchNum - 1 && nextObj(end) != nullptr)
    {
        end = nextObj(end);
        ++i;
        ++actualNum;
    }
    span->_freeLists = nextObj(end);
    nextObj(end) = nullptr;
    _spanlists[index]._mtx.unlock();
    return actualNum;
}
