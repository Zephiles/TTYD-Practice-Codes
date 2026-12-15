#ifndef GC_OSCACHE_H
#define GC_OSCACHE_H

#include <cstdint>

extern "C"
{
    // DCEnable
    // DCInvalidateRange
    void DCFlushRange(const void *startAddr, uint32_t nBytes);
    void DCStoreRange(const void *startAddr, uint32_t nBytes);
    void DCFlushRangeNoSync(const void *startAddr, uint32_t nBytes);
    // DCStoreRangeNoSync
    // DCZeroRange
    void ICInvalidateRange(const void *startAddr, uint32_t nBytes);
    // ICFlashInvalidate
    // ICEnable
    // __LCEnable
    // LCEnable
    // LCDisable
    // LCStoreBlocks
    // LCStoreData
    // LCQueueWait
    // L2GlobalInvalidate
    // DMAErrorHandler
    // __OSCacheInit
}

#endif
