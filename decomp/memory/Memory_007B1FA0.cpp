// Creating things in the memory code: the small fixed pools (tGEN_SmallUsageMemory), the heap's
// main allocation routine, its pools for small blocks, and the layout of the linear regions.
// The rest of the heap is in HeapBin_t_PopBlock_00580970.cpp and tGEN_SmallUsageMemory_cGEN_String_FindFreeSlot_0042CCA0.cpp.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/HeapBlock_t.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/LinearArena_t.h"
#include "mh2/classes/LinearRegionEntry_t.h"
#include "mh2/classes/SmallBlockPools_t.h"
#include "mh2/classes/cGEN_String.h"
#include "mh2/classes/tGEN_SmallUsageMemory_cDBG_DebugFile.h"
#include "mh2/classes/tGEN_SmallUsageMemory_cGEN_String.h"

namespace {
const uint32_t kBlockSizeMask = 0x3FFFFFFF;
const uint32_t kBlockFlagsMask = 0xC0000000;
const uint32_t kBlockInUse = 0x80000000;
const uint32_t kBlockBinned = 0x40000000;
const int32_t kHeaderBytes = sizeof(HeapBlock_t);  // 0x10 in the original
const int32_t kNumSmallPools = 5;
const uint32_t kRegionPlaced = 1;
const uint32_t kRegionCleared = 2;

typedef tGEN_SmallUsageMemory_cGEN_String StringPool;
typedef tGEN_SmallUsageMemory_cDBG_DebugFile DebugFilePool;

struct SmallPoolConfig {
    int32_t blockSize;
    int32_t numBlocks;
};

// The next header in memory after this block's payload.
HeapBlock_t* BlockAfter(HeapBlock_t* block)
{
    return (HeapBlock_t*)((uint8_t*)block + (block->sizeAndFlags & kBlockSizeMask) + kHeaderBytes);
}

bool IsFree(const HeapBlock_t* block)
{
    return (block->sizeAndFlags & kBlockInUse) == 0;
}
}  // namespace

extern "C" {
uint16_t tGEN_SmallUsageMemory_cGEN_String_FindFreeSlot_0042CCA0(StringPool* self);
void tGEN_SmallUsageMemory_cGEN_String_ClearPointers_00569DB0(StringPool* self);
void tGEN_SmallUsageMemory_cGEN_String_ClearInUse_00569DC0(StringPool* self);
void* cGEN_String_Ctor_00569980(cGEN_String* self);
void* AISystem_t_Ctor_00569BF0(void* self);  // an empty constructor, shared by the linker
void* ReturnThis_0056ABD0(void* self);       // likewise
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
// An empty function here; the callers in this file use it to report errors.
void cSampleManager_SetChannelLoopPoints_004C8D70(const char* file, int32_t line, const char* message);

void* Mem_Alloc_00580ED0(uint32_t size);
void HeapBlock_t_Unlink_005805A0(HeapBlock_t* self);
void HeapBlock_t_Fill_005808D0(HeapBlock_t* self, uint8_t value);
void Heap_t_RecordAlloc_00580830(Heap_t* self, int32_t size);
uint8_t Heap_t_RemoveFromBin_00580A10(Heap_t* self, HeapBlock_t* block);
HeapBlock_t* Heap_t_AllocFromBin_00580BA0(Heap_t* self, uint32_t size);
HeapBlock_t* Heap_t_AllocFromFreeList_00580BD0(Heap_t* self, int32_t size);
SmallBlockPools_t* SmallBlockPools_t_Init_00580F60(SmallBlockPools_t* self);
void* SmallBlockPools_t_Alloc_00581040(SmallBlockPools_t* self, int32_t size);
void* FixedPool_t_FixedPool_t_00581080(FixedPool_t* self);
int32_t AlignUp16_00581100(int32_t size);
void FixedPool_t_Init_00581110(FixedPool_t* self, int32_t blockSize, int32_t numBlocks, bool heapFallback, void* storage);
void* LinearArena_t_Alloc_00584260(LinearArena_t* self, word_t size, word_t alignment);
uint32_t AlignUp64_0060DA60(uint32_t value);
void _invalid_parameter_noinfo_00618954();

extern uint8_t g_MemPhaseFlag_006B324C;  // when set, new blocks are zeroed
extern SmallPoolConfig g_SmallPoolConfigs_006B32B4[kNumSmallPools];
extern SmallBlockPools_t* g_SmallBlockPools_0076CEE8;
extern bool g_CreatingSmallBlockPools_0076CEEC;
extern uint32_t g_LinearRegionBase_0079E588;
extern uint32_t g_LinearRegionSize_0079E58C;
extern uint32_t g_LinearRegionUsed_0079E590;
extern LinearRegionEntry_t** g_LinearRegions_0079E598[3];  // std::vector: begin, end, end of storage
}
// @abi 0x0042CCA0 ax(ecx)
// @abi 0x00569DB0 void(ecx)
// @abi 0x00569DC0 void(ecx)
// @abi 0x00569980 eax(ecx)
// @abi 0x00569BF0 eax(ecx)
// @abi 0x0056ABD0 eax(ecx)
// @abi 0x004149D0 void(s0,s1,s2,s3)
// @abi 0x004C8D70 void(s0,s1,s2)
// @abi 0x00580ED0 eax(s0)
// @abi 0x005805A0 void(ecx)
// @abi 0x005808D0 void(ecx,s0:b)
// @abi 0x00580830 void(ecx,s0)
// @abi 0x00580A10 al(ecx,s0)
// @abi 0x00580BA0 eax(ecx,s0)
// @abi 0x00580BD0 eax(ecx,s0)
// @abi 0x00581040 eax(ecx,s0)
// @abi 0x00581080 eax(ecx)
// @abi 0x00581100 eax(s0)
// @abi 0x00584260 eax(ecx,s0,s1)
// @abi 0x0060DA60 eax(s0)
// @abi 0x00618954 void()

namespace {
// Reports a failed allocation; `text` ends in an open bracket that is closed right away.
void ReportPoolError(int32_t line, const char* text)
{
    char message[256];
    size_t length = strlen(text);
    memcpy(message, text, length);
    message[length] = ']';
    message[length + 1] = '\0';
    cSampleManager_SetChannelLoopPoints_004C8D70("..\\code\\src\\general\\mem\\tGEN_SmallUsageMemory.h", line, message);
}

// new[]: the element count goes in the 4 bytes before the first element. The original also
// guards the size against overflow, which a 16-bit count cannot cause.
void* NewArray(uint16_t count, uint32_t stride, void* constructor)
{
    int32_t* cookie = (int32_t*)Mem_Alloc_00580ED0(count * stride + sizeof(int32_t));
    if (cookie == nullptr) {
        return nullptr;
    }
    *cookie = count;
    VectorConstructorIterator_004149D0(cookie + 1, stride, count, constructor);
    return cookie + 1;
}

// Creates a pool's element array and its in-use array. The pools differ only in the element type.
void AllocatePool(StringPool* pool, uint16_t count, uint32_t stride, void* constructor)
{
    tGEN_SmallUsageMemory_cGEN_String_ClearPointers_00569DB0(pool);
    pool->capacity = count;
    pool->numUsed = 0;
    pool->allocated = 1;

    pool->items = (cGEN_String*)NewArray(count, stride, constructor);
    if (pool->items == nullptr) {
        ReportPoolError(0x13E, "Failed to pre-allocate the necessary m_pElement memory [");
    }
    pool->used = (int32_t*)NewArray(count, sizeof(int32_t), (void*)AISystem_t_Ctor_00569BF0);
    if (pool->used == nullptr) {
        ReportPoolError(0x151, "Failed to pre-allocate the necessary m_pcElementInUse memory [");
    }
    // Writes through a null `used` if that allocation failed, as the original does.
    tGEN_SmallUsageMemory_cGEN_String_ClearInUse_00569DC0(pool);
}
}  // namespace

// Hands out a free string of the pool, or a newly allocated one when the pool is full.
// @fn 0x007B1FA0 eax(ecx)
extern "C" cGEN_String* tGEN_SmallUsageMemory_cGEN_String_Allocate_007B1FA0(StringPool* self)
{
    if (self->numUsed + 1 <= self->capacity) {
        uint16_t slot = tGEN_SmallUsageMemory_cGEN_String_FindFreeSlot_0042CCA0(self);
        self->used[slot] = 1;
        self->numUsed++;
        return &self->items[slot];
    }

    cGEN_String* string = (cGEN_String*)Mem_Alloc_00580ED0(sizeof(cGEN_String));
    if (string != nullptr) {
        string = (cGEN_String*)cGEN_String_Ctor_00569980(string);
    }
    if (string == nullptr) {
        ReportPoolError(0x211, "Failed to allocate new memory for overspill [");
    }
    return string;
}

// Creates the pool's `count` strings, all unused. The last two arguments are never read.
// @fn 0x00569E50 void(ecx,s0:w,s1,s2)
extern "C" void tGEN_SmallUsageMemory_cGEN_String_Allocate_00569E50(StringPool* self, uint16_t count, int32_t /*a2*/, const char* /*typeName*/)
{
    AllocatePool(self, count, sizeof(cGEN_String), (void*)cGEN_String_Ctor_00569980);
}

// The same for the debug files, which are one byte each.
// @fn 0x00569FF0 void(ecx,s0:w,s1,s2)
extern "C" void tGEN_SmallUsageMemory_cDBG_DebugFile_Allocate_00569FF0(DebugFilePool* self, uint16_t count, int32_t /*a2*/, const char* /*typeName*/)
{
    AllocatePool((StringPool*)self, count, sizeof(uint8_t), (void*)ReturnThis_0056ABD0);
}

// Merges a block that is being freed with its free neighbours in memory. *block moves back to the
// previous block if that one was merged. Returns the header after the merged block, or null when
// neither neighbour was free.
// @fn 0x00580A50 eax(ecx,s0)
extern "C" HeapBlock_t* Heap_t_CoalesceBlock_00580A50(Heap_t* self, HeapBlock_t** block)
{
    HeapBlock_t* previous = (*block)->physicalPrev;
    HeapBlock_t* following = BlockAfter(*block);

    bool mergeFollowing = following != nullptr && IsFree(following);
    if (mergeFollowing) {
        if (following->sizeAndFlags & kBlockBinned) {
            Heap_t_RemoveFromBin_00580A10(self, following);
        } else {
            HeapBlock_t_Unlink_005805A0(following);
        }
        following = BlockAfter(following);
    }

    bool mergePrevious = previous != nullptr && IsFree(previous);
    if (mergePrevious) {
        if (previous->sizeAndFlags & kBlockBinned) {
            Heap_t_RemoveFromBin_00580A10(self, previous);
        } else {
            HeapBlock_t_Unlink_005805A0(previous);
        }
        *block = previous;
    }

    if (!mergeFollowing && !mergePrevious) {
        return nullptr;
    }

    following->physicalPrev = *block;
    HeapBlock_t* merged = *block;
    uint32_t size = (uint32_t)((uint8_t*)following - (uint8_t*)merged) - kHeaderBytes;
    merged->sizeAndFlags = size | (merged->sizeAndFlags & kBlockFlagsMask);
    return following;
}

// Allocates `size` bytes: from the small-block pools (created on first use), then the heap's
// linear arena, then a bin, then the free list. Null when there is no room.
// @fn 0x00580C30 eax(ecx,s0)
extern "C" void* Heap_t_Alloc_00580C30(Heap_t* self, int32_t size)
{
    if (self->reserve != nullptr) {
        if (g_SmallBlockPools_0076CEE8 != nullptr) {
            void* memory = SmallBlockPools_t_Alloc_00581040(g_SmallBlockPools_0076CEE8, size);
            if (memory != nullptr) {
                return memory;
            }
        } else if (!g_CreatingSmallBlockPools_0076CEEC) {
            // Creating the pools allocates memory itself; the flag stops that from recursing.
            g_CreatingSmallBlockPools_0076CEEC = true;
            SmallBlockPools_t* pools = (SmallBlockPools_t*)Mem_Alloc_00580ED0(sizeof(SmallBlockPools_t));
            g_SmallBlockPools_0076CEE8 = pools != nullptr ? SmallBlockPools_t_Init_00580F60(pools) : nullptr;
            g_CreatingSmallBlockPools_0076CEEC = false;
        }
    }

    if (self->linearArena != nullptr) {
        void* memory = LinearArena_t_Alloc_00584260(self->linearArena, (word_t)size, 16);
        if (memory != nullptr) {
            return memory;
        }
    }

    uint32_t alignedSize = ((uint32_t)size + 15) & ~15u;
    Heap_t_RecordAlloc_00580830(self, (int32_t)alignedSize);
    HeapBlock_t* block = Heap_t_AllocFromBin_00580BA0(self, alignedSize);
    if (block == nullptr) {
        block = Heap_t_AllocFromFreeList_00580BD0(self, (int32_t)alignedSize);
        if (block == nullptr) {
            return nullptr;
        }
    }
    block->sizeAndFlags = (block->sizeAndFlags & kBlockSizeMask) | kBlockInUse;
    if (g_MemPhaseFlag_006B324C != 0) {
        HeapBlock_t_Fill_005808D0(block, 0);
    }
    return block + 1;
}

// Allocates one piece of storage for all the small-block pools and divides it between them.
// @fn 0x00580F60 eax(ecx)
extern "C" SmallBlockPools_t* SmallBlockPools_t_Init_00580F60(SmallBlockPools_t* self)
{
    int32_t totalBytes = 0;
    for (const SmallPoolConfig& config : g_SmallPoolConfigs_006B32B4) {
        totalBytes += config.blockSize * config.numBlocks;
    }
    uint8_t* storage = (uint8_t*)Mem_Alloc_00580ED0((uint32_t)totalBytes);
    self->storageBegin = storage;
    self->storageEnd = storage + totalBytes;

    // new FixedPool_t[5], with the count in front.
    FixedPool_t* pools = nullptr;
    int32_t* cookie = (int32_t*)Mem_Alloc_00580ED0(sizeof(int32_t) + kNumSmallPools * sizeof(FixedPool_t));
    if (cookie != nullptr) {
        *cookie = kNumSmallPools;
        pools = (FixedPool_t*)(cookie + 1);
        for (int32_t i = 0; i < kNumSmallPools; i++) {
            FixedPool_t_FixedPool_t_00581080(&pools[i]);
        }
    }
    self->pools = pools;

    for (int32_t i = 0; i < kNumSmallPools; i++) {
        const SmallPoolConfig& config = g_SmallPoolConfigs_006B32B4[i];
        FixedPool_t_Init_00581110(&self->pools[i], config.blockSize, config.numBlocks, false, storage);
        storage += config.numBlocks * config.blockSize;
    }
    return self;
}

// Sets up a pool of equal blocks, in `storage` or, when that is null, in memory of its own, and
// chains all the blocks into the free list: each free block starts with a pointer to the next.
// @fn 0x00581110 void(ecx,s0,s1,s2:b,s3)
extern "C" void FixedPool_t_Init_00581110(FixedPool_t* self, int32_t blockSize, int32_t numBlocks, bool heapFallback, void* storage)
{
    int32_t alignedSize = AlignUp16_00581100(blockSize);
    self->blockSize = alignedSize;
    self->numBlocks = numBlocks;
    self->externalStorage = storage != nullptr;
    self->heapFallback = heapFallback;
    if (storage != nullptr) {
        self->storage = storage;
    } else {
        self->storage = Mem_Alloc_00580ED0((uint32_t)(alignedSize * numBlocks));
    }

    for (int32_t i = 0; i < self->numBlocks; i++) {
        uint8_t* block = (uint8_t*)self->storage + i * self->blockSize;
        uint8_t* next = (uint8_t*)self->storage + (i + 1) * self->blockSize;
        if (i == self->numBlocks - 1) {
            next = nullptr;
        }
        *(void**)block = next;
    }
    self->freeList = self->numBlocks > 0 ? self->storage : nullptr;
}

// Places the registered linear regions one after the other, each on a 64-byte boundary, in the
// reserved memory; a region that does not fit gets address 0 but still takes up its room.
// With assign false it forgets the reserved memory and marks every region as not placed.
// The _invalid_parameter calls are the checks of MSVC's std::vector iterators.
// @fn 0x0060DA80 void(s0:b)
extern "C" void LinearRegion_AssignAll_0060DA80(bool assign)
{
    LinearRegionEntry_t**& begin = g_LinearRegions_0079E598[0];
    LinearRegionEntry_t**& end = g_LinearRegions_0079E598[1];

    uint32_t address = 0;
    uint32_t limit = 0;
    if (assign) {
        uint32_t oldBase = g_LinearRegionBase_0079E588;
        address = AlignUp64_0060DA60(oldBase);
        g_LinearRegionBase_0079E588 = address;
        g_LinearRegionSize_0079E58C += oldBase - address;
        limit = g_LinearRegionSize_0079E58C + address;
    } else {
        g_LinearRegionBase_0079E588 = 0;
        g_LinearRegionSize_0079E58C = 0;
    }
    g_LinearRegionUsed_0079E590 = 0;

    LinearRegionEntry_t** it = begin;
    if (it > end) {
        _invalid_parameter_noinfo_00618954();
    }
    for (;;) {
        LinearRegionEntry_t** last = end;
        if (begin > end) {
            _invalid_parameter_noinfo_00618954();
        }
        if (it == last) {
            break;
        }
        if (it >= end) {
            _invalid_parameter_noinfo_00618954();
        }

        LinearRegionEntry_t* region = *it;
        if (assign) {
            uint32_t regionEnd = region->size + address;
            if (regionEnd < limit) {
                region->address = address;
                region->flags = kRegionPlaced;
                g_LinearRegionUsed_0079E590 = regionEnd - g_LinearRegionBase_0079E588;
            } else {
                region->address = 0;
                region->flags = 0;
            }
            region->flags &= ~kRegionCleared;
            address += AlignUp64_0060DA60(region->size);
        } else {
            region->flags &= ~kRegionPlaced;
        }

        if (it >= end) {
            _invalid_parameter_noinfo_00618954();
        }
        it++;
    }
}
