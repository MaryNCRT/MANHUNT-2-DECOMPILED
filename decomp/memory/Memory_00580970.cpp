// The game's heap: size bins, the sorted free list, the fixed-size pools for small blocks,
// and the linear arenas. Mem_Alloc / Mem_Free end up here.
//
// Every heap allocation is preceded by a HeapBlock_t header. Its sizeAndFlags holds the
// payload size in the low 30 bits, "in use" in bit 31 and "sits in a bin" in bit 30.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/HeapBin_t.h"
#include "mh2/classes/HeapBlock_t.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/LinearArena_t.h"
#include "mh2/classes/SmallBlockPools_t.h"

namespace {
const uint32_t kBlockSizeMask = 0x3FFFFFFF;
const uint32_t kBlockFlagsMask = 0xC0000000;
const uint32_t kBlockBinned = 0x40000000;
const int32_t kHeaderBytes = sizeof(HeapBlock_t);  // 0x10 in the original
const int32_t kBinLimit = 0x800;                   // smaller blocks go to the bins, one per 16 bytes
const int32_t kNumSmallPools = 5;
const int32_t kMaxLinearArenas = 8;

struct SmallPoolConfig {
    int32_t blockSize;
    int32_t numBlocks;
};

uint32_t PayloadSize(const HeapBlock_t* block)
{
    return block->sizeAndFlags & kBlockSizeMask;
}

// The header `payloadBytes` after the end of this block's own header.
HeapBlock_t* BlockAfter(HeapBlock_t* block, uint32_t payloadBytes)
{
    return (HeapBlock_t*)((uint8_t*)block + payloadBytes + kHeaderBytes);
}
}  // namespace

extern "C" {
void HeapBlock_t_InsertAfter_00580520(HeapBlock_t* self, HeapBlock_t* block);
void HeapBlock_t_InsertSorted_00580580(HeapBlock_t* listHead, HeapBlock_t* block);
void HeapBlock_t_Unlink_005805A0(HeapBlock_t* self);
void Heap_t_RecordFree_00580890(Heap_t* self, HeapBlock_t* block);
HeapBlock_t* Heap_t_CoalesceBlock_00580A50(Heap_t* self, HeapBlock_t** block);
void* Heap_t_Heap_t_00580E10(Heap_t* self);
void* Mem_Alloc_00580ED0(int32_t size);
int32_t AlignUp16_00581100(int32_t size);
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t unused);

HeapBlock_t* HeapBin_t_PopBlock_00580970(HeapBin_t* self);
void HeapBin_t_PushBlock_005809A0(HeapBin_t* self, HeapBlock_t* block);
void Heap_t_SplitBlock_00580B10(Heap_t* self, HeapBlock_t* block, HeapBlock_t* following, uint32_t size);
void Heap_t_ReleaseBlock_00580D10(Heap_t* self, void* memory);
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
Heap_t* GetHeap_00580E30();
void Mem_Free_00580EF0(void* memory);
bool SmallBlockPools_t_Free_00580F10(SmallBlockPools_t* self, void* memory);
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
bool LinearArena_t_Contains_005842A0(LinearArena_t* self, void* memory);
LinearArena_t* FindLinearArena_005842C0(void* memory);

extern SmallPoolConfig g_SmallPoolConfigs_006B32B4[kNumSmallPools];
extern SmallBlockPools_t* g_SmallBlockPools_0076CEE8;
extern Heap_t* g_Heap_0076CF00;
extern bool g_0076CF2C;
extern LinearArena_t* g_LinearArenas_0076D8B4[kMaxLinearArenas];
extern int32_t g_NumLinearArenas_0076D8D4;
extern bool g_LinearArenasDisabled_0076D8D8;
extern uint8_t* g_GameApp_0079E700;
}
// @abi 0x00580520 void(ecx,s0)
// @abi 0x00580580 void(ecx,s0)
// @abi 0x005805A0 void(ecx)
// @abi 0x00580890 void(ecx,s0)
// @abi 0x00580A50 eax(ecx,s0)
// @abi 0x00580E10 eax(ecx)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00581100 eax(s0)
// @abi 0x004670B0 void(s0:b)

// Takes the first cached block out of the bin; null when the bin is empty.
// @fn 0x00580970 eax(ecx)
extern "C" HeapBlock_t* HeapBin_t_PopBlock_00580970(HeapBin_t* self)
{
    HeapBlock_t* block = self->head.next;
    if (block == &self->end) {
        return nullptr;
    }
    self->count--;
    HeapBlock_t_Unlink_005805A0(block);
    block->sizeAndFlags &= ~kBlockBinned;
    return block;
}

// Puts a free block at the front of the bin.
// @fn 0x005809A0 void(ecx,s0)
extern "C" void HeapBin_t_PushBlock_005809A0(HeapBin_t* self, HeapBlock_t* block)
{
    HeapBlock_t_InsertAfter_00580520(&self->head, block);
    block->sizeAndFlags |= kBlockBinned;
    self->count++;
}

// Cuts a block down to `size` bytes. What is left before `following` (the next header in
// memory) becomes a free block of its own, unless it is 16 bytes or less: then the block keeps it.
// @fn 0x00580B10 void(ecx,s0,s1,s2)
extern "C" void Heap_t_SplitBlock_00580B10(Heap_t* self, HeapBlock_t* block, HeapBlock_t* following, uint32_t size)
{
    uint32_t sizeAndFlags = (block->sizeAndFlags & kBlockFlagsMask) | size;
    HeapBlock_t* rest = BlockAfter(block, sizeAndFlags & kBlockSizeMask);
    int32_t restSize = (int32_t)((uint8_t*)following - (uint8_t*)rest) - kHeaderBytes;
    block->sizeAndFlags = sizeAndFlags;

    if (restSize <= 0x10) {
        uint32_t wholeSize = (uint32_t)((uint8_t*)following - (uint8_t*)block) - kHeaderBytes;
        block->sizeAndFlags = wholeSize | (sizeAndFlags & kBlockFlagsMask);
        return;
    }

    rest->physicalPrev = block;
    following->physicalPrev = rest;
    if (restSize < kBinLimit) {
        rest->sizeAndFlags = (uint32_t)restSize | kBlockBinned;
        HeapBin_t_PushBlock_005809A0(&self->bins[restSize >> 4], rest);
    } else {
        rest->sizeAndFlags = (uint32_t)restSize;
        HeapBlock_t_InsertSorted_00580580(&self->freeListHead, rest);
    }
}

// Small sizes: a cached block from the bin for that size, or null.
// @fn 0x00580BA0 eax(ecx,s0)
extern "C" HeapBlock_t* Heap_t_AllocFromBin_00580BA0(Heap_t* self, uint32_t size)
{
    if (size >= (uint32_t)kBinLimit) {
        return nullptr;
    }
    return HeapBin_t_PopBlock_00580970(&self->bins[size >> 4]);
}

// Takes the first block of the free list that is large enough and gives back what is too much.
// @fn 0x00580BD0 eax(ecx,s0)
extern "C" HeapBlock_t* Heap_t_AllocFromFreeList_00580BD0(Heap_t* self, int32_t size)
{
    for (HeapBlock_t* block = self->freeListHead.next; block != &self->freeListEnd; block = block->next) {
        if ((int32_t)PayloadSize(block) >= size) {
            HeapBlock_t_Unlink_005805A0(block);
            Heap_t_SplitBlock_00580B10(self, block, BlockAfter(block, PayloadSize(block)), (uint32_t)size);
            return block;
        }
    }
    return nullptr;
}

// Returns an allocation to the heap: merges it with free neighbours, then files the result
// in a bin or in the free list.
// @fn 0x00580D10 void(ecx,s0)
extern "C" void Heap_t_ReleaseBlock_00580D10(Heap_t* self, void* memory)
{
    HeapBlock_t* block = (HeapBlock_t*)((uint8_t*)memory - kHeaderBytes);
    AT(int32_t, self, 0x38) = -1;
    self->heldBlock = nullptr;
    Heap_t_CoalesceBlock_00580A50(self, &block);  // may move `block` to the previous header

    block->sizeAndFlags &= kBlockSizeMask;
    uint32_t size = PayloadSize(block);
    if (size < (uint32_t)kBinLimit) {
        HeapBin_t_PushBlock_005809A0(&self->bins[size >> 4], block);
    } else {
        HeapBlock_t_InsertSorted_00580580(&self->freeListHead, block);
    }
}

// Frees memory from any source: small-block pool, linear arena (nothing to do) or the heap.
// Does nothing while the game app's word at +0x20 (set by WinMain once the main loop has ended)
// or at +0x1C (purpose unknown) is set: memory is then left to the process exit.
// @fn 0x00580D80 void(ecx,s0)
extern "C" void Heap_t_Free_00580D80(Heap_t* self, void* memory)
{
    uint8_t* app = g_GameApp_0079E700;
    if (app && (AT(int32_t, app, 0x20) != 0 || AT(int32_t, app, 0x1C) != 0)) {
        return;
    }
    if (g_SmallBlockPools_0076CEE8 && SmallBlockPools_t_Free_00580F10(g_SmallBlockPools_0076CEE8, memory)) {
        return;
    }
    if (FindLinearArena_005842C0(memory)) {
        // The arena's own free is an empty function; the linker folded it with other empty ones.
        aAI_EntityInterface_NullStub_ret4_004670B0((uint8_t)(uintptr_t)memory);
        return;
    }
    Heap_t_RecordFree_00580890(self, (HeapBlock_t*)((uint8_t*)memory - kHeaderBytes));
    Heap_t_ReleaseBlock_00580D10(self, memory);
}

// The one heap, created on first use.
// @fn 0x00580E30 eax()
extern "C" Heap_t* GetHeap_00580E30()
{
    if (!g_Heap_0076CF00) {
        g_Heap_0076CF00 = (Heap_t*)calloc(1, sizeof(Heap_t));
        if (g_Heap_0076CF00) {
            Heap_t_Heap_t_00580E10(g_Heap_0076CF00);
        }
    }
    return g_Heap_0076CF00;
}

// Gives back the memory in the heap's heldBlock, if there is any (not the separate `reserve` field).
// @fn 0x00580EC0 void()
extern "C" void ReleaseHeapReserve_00580EC0()
{
    Heap_t* heap = GetHeap_00580E30();
    void* memory = heap->heldBlock;
    if (memory) {
        Heap_t_ReleaseBlock_00580D10(heap, memory);
        heap->heldBlock = nullptr;
        AT(int32_t, heap, 0x38) = -1;
    }
}

// The game's free(); null is allowed.
// @fn 0x00580EF0 void(s0)
extern "C" void Mem_Free_00580EF0(void* memory)
{
    if (memory) {
        Heap_t_Free_00580D80(GetHeap_00580E30(), memory);
    }
}

// Frees a block that came from one of the five pools; false when it did not.
// @fn 0x00580F10 al(ecx,s0)
extern "C" bool SmallBlockPools_t_Free_00580F10(SmallBlockPools_t* self, void* memory)
{
    if ((uintptr_t)memory < (uintptr_t)self->storageBegin || (uintptr_t)memory >= (uintptr_t)self->storageEnd) {
        return false;
    }
    for (int32_t i = 0; i < kNumSmallPools; i++) {
        if (FixedPool_t_Free_005810C0(&self->pools[i], memory)) {
            return true;
        }
    }
    return false;
}

// Allocates from the pool whose block size is exactly `size`; null when there is none.
// @fn 0x00581040 eax(ecx,s0)
extern "C" void* SmallBlockPools_t_Alloc_00581040(SmallBlockPools_t* self, int32_t size)
{
    if (g_0076CF2C) {
        g_0076CF2C = false;
    }
    for (int32_t i = 0; i < kNumSmallPools; i++) {
        if (g_SmallPoolConfigs_006B32B4[i].blockSize == size) {
            return FixedPool_t_Alloc_005811B0(&self->pools[i], size);
        }
    }
    return nullptr;
}

// Puts a block back on the pool's free list. Memory from elsewhere goes to Mem_Free if the
// pool may fall back on the heap; the result is false either way.
// @fn 0x005810C0 al(ecx,s0)
extern "C" bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory)
{
    uintptr_t begin = (uintptr_t)self->storage;
    if ((uintptr_t)memory >= begin && (uintptr_t)memory < begin + self->numBlocks * self->blockSize) {
        *(void**)memory = self->freeList;
        self->freeList = memory;
        return true;
    }
    if (self->heapFallback) {
        Mem_Free_00580EF0(memory);
    }
    return false;
}

// Takes a block from the pool. If it is empty or the size does not fit it exactly, the heap
// serves the request when that is allowed, otherwise the result is null.
// @fn 0x005811B0 eax(ecx,s0)
extern "C" void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size)
{
    int32_t alignedSize = AlignUp16_00581100(size);
    void* block = self->freeList;
    if (block && alignedSize == self->blockSize) {
        self->freeList = *(void**)block;
        return block;
    }
    if (self->heapFallback) {
        return Mem_Alloc_00580ED0(alignedSize);
    }
    return nullptr;
}

// Moves the arena's cursor past an aligned block; null when it does not fit.
// `alignment` must be a power of two.
// @fn 0x00584260 eax(ecx,s0,s1)
extern "C" void* LinearArena_t_Alloc_00584260(LinearArena_t* self, word_t size, word_t alignment)
{
    if (g_LinearArenasDisabled_0076D8D8) {
        return nullptr;
    }
    uintptr_t start = ((uintptr_t)self->cursor + alignment - 1) & ~(alignment - 1);
    uintptr_t newCursor = start + size;
    if (newCursor > (uintptr_t)self->end) {
        return nullptr;
    }
    self->cursor = (void*)newCursor;
    return (void*)start;
}

// @fn 0x005842A0 al(ecx,s0)
extern "C" bool LinearArena_t_Contains_005842A0(LinearArena_t* self, void* memory)
{
    return (uintptr_t)memory >= (uintptr_t)self->begin && (uintptr_t)memory < (uintptr_t)self->end;
}

// The linear arena that holds this address, or null.
// @fn 0x005842C0 eax(s0)
extern "C" LinearArena_t* FindLinearArena_005842C0(void* memory)
{
    int32_t count = g_NumLinearArenas_0076D8D4;
    for (int32_t i = 0; i < count; i++) {
        LinearArena_t* arena = g_LinearArenas_0076D8B4[i];
        if (arena && LinearArena_t_Contains_005842A0(arena, memory)) {
            return arena;
        }
    }
    return nullptr;
}
