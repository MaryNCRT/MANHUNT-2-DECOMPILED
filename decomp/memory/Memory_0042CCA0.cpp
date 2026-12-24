// Small fixed pools (tGEN_SmallUsageMemory), the general memory module that owns them, and
// the lower half of the game's heap: its block lists, start-up and statistics.
// The heap's allocation and freeing are in HeapBin_t_PopBlock_00580970.cpp.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/HeapBin_t.h"
#include "mh2/classes/HeapBlock_t.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/aGEN_Memory.h"
#include "mh2/classes/cGEN_String.h"
#include "mh2/classes/modGEN_Memory.h"
#include "mh2/classes/tGEN_SmallUsageMemory_cDBG_DebugFile.h"
#include "mh2/classes/tGEN_SmallUsageMemory_cGEN_String.h"

namespace {
const uint32_t kBlockSizeMask = 0x3FFFFFFF;
const int32_t kHeaderBytes = sizeof(HeapBlock_t);  // 0x10 in the original
const int32_t kNumBins = 128;
const uint16_t kNoSlot = 0xFFFF;

typedef tGEN_SmallUsageMemory_cGEN_String StringPool;
typedef tGEN_SmallUsageMemory_cDBG_DebugFile DebugFilePool;

// Payload size, compared as a signed number everywhere in this file.
int32_t PayloadSize(const HeapBlock_t* block)
{
    return (int32_t)(block->sizeAndFlags & kBlockSizeMask);
}

// new[] keeps the element count in the 4 bytes before the first element.
int32_t* ArrayCookie(void* elements)
{
    return (int32_t*)elements - 1;
}

StringPool* Strings(modGEN_Memory* memory)
{
    return &AT(StringPool, memory, 0x4);
}

DebugFilePool* DebugFiles(modGEN_Memory* memory)
{
    return &AT(DebugFilePool, memory, 0x18);
}
}  // namespace

extern "C" {
uint16_t tGEN_SmallUsageMemory_cGEN_String_FindSlotOf_0042CCD0(StringPool* self, cGEN_String* item);
cGEN_String* tGEN_SmallUsageMemory_cGEN_String_Allocate_007B1FA0(StringPool* self);
void tGEN_SmallUsageMemory_cGEN_String_Dtor_00569D50(StringPool* self);
void tGEN_SmallUsageMemory_cDBG_DebugFile_Dtor_00569D60(DebugFilePool* self);
void tGEN_SmallUsageMemory_cGEN_String_ClearInUse_00569DC0(StringPool* self);
void tGEN_SmallUsageMemory_cGEN_String_Allocate_00569E50(StringPool* self, uint16_t count, int32_t a2, const char* typeName);
void tGEN_SmallUsageMemory_cDBG_DebugFile_Allocate_00569FF0(DebugFilePool* self, uint16_t count, int32_t a2, const char* typeName);
void tGEN_SmallUsageMemory_cGEN_String_Free_0056A220(StringPool* self);
void tGEN_SmallUsageMemory_cDBG_DebugFile_Free_0056A290(DebugFilePool* self);
void cGEN_String_Dtor_00569A10(cGEN_String* self);
void cGEN_String_Create_00569A30(cGEN_String* self, const char* text);
void modGEN_Memory_Dtor_00569DF0(modGEN_Memory* self);
void aGEN_Memory_Dtor_0056ABF0(aGEN_Memory* self);
void NullStub_004E1150();
void Mem_Free_00580EF0(void* memory);

void HeapBin_t_Init_005804F0(HeapBin_t* self, uint16_t capacity);
void HeapBlock_t_InsertAfter_00580520(HeapBlock_t* self, HeapBlock_t* block);
HeapBlock_t* HeapBlock_t_FindFirstNotSmaller_00580540(HeapBlock_t* listHead, int32_t size);
void Heap_t_ResetStats_005805C0(Heap_t* self);
void Heap_t_AllocArena_00580610(Heap_t* self, int32_t size);
void Heap_t_InitFirstBlock_00580640(Heap_t* self, int32_t size);
void Heap_t_InitEndBlock_00580670(Heap_t* self, int32_t size);
void Heap_t_InitFreeList_00580690(Heap_t* self);
void Heap_t_InitBins_005806D0(Heap_t* self);

extern StringPool g_StringPool_0075F728;     // the one inside the global modGEN_Memory at 0075F724
extern void* g_LinearRegions_0079E598[3];    // std::vector: begin, end, end of storage
}
// @abi 0x0042CCD0 ax(ecx,s0)
// @abi 0x007B1FA0 eax(ecx)
// @abi 0x00569E50 void(ecx,s0:w,s1,s2)
// @abi 0x00569FF0 void(ecx,s0:w,s1,s2)
// @abi 0x00569A10 void(ecx)
// @abi 0x00569A30 void(ecx,s0)
// @abi 0x00569DC0 void(ecx)
// @abi 0x0056A220 void(ecx)
// @abi 0x0056A290 void(ecx)
// @abi 0x004E1150 void()
// @abi 0x00580540 eax(ecx,s0)
// @abi 0x00580610 void(ecx,s0)
// @abi 0x005806D0 void(ecx)

// Index of the first unused slot, 0xFFFF when all are taken.
// @fn 0x0042CCA0 ax(ecx)
extern "C" uint16_t tGEN_SmallUsageMemory_cGEN_String_FindFreeSlot_0042CCA0(StringPool* self)
{
    for (uint16_t slot = 0; slot < self->capacity; slot++) {
        if (self->used[slot] == 0) {
            return slot;
        }
    }
    return kNoSlot;
}

// Index of the used slot that holds `item`, 0xFFFF when it is not one of the pool's.
// @fn 0x0042CCD0 ax(ecx,s0)
extern "C" uint16_t tGEN_SmallUsageMemory_cGEN_String_FindSlotOf_0042CCD0(StringPool* self, cGEN_String* item)
{
    for (uint16_t slot = 0; slot < self->capacity; slot++) {
        if (self->used[slot] != 0 && item == &self->items[slot]) {
            return slot;
        }
    }
    return kNoSlot;
}

// Gives a string back: frees its slot, or deletes it when it was allocated outside the
// full pool. A pooled string is not destroyed.
// @fn 0x0042C280 void(ecx,s0)
extern "C" void tGEN_SmallUsageMemory_cGEN_String_Free_0042C280(StringPool* self, cGEN_String* item)
{
    uint16_t slot = tGEN_SmallUsageMemory_cGEN_String_FindSlotOf_0042CCD0(self, item);
    if (slot != kNoSlot) {
        self->numUsed--;
        self->used[slot] = 0;
        return;
    }
    if (item != nullptr) {
        cGEN_String_Dtor_00569A10(item);
        Mem_Free_00580EF0(item);
    }
}

// Takes a string from the global pool and gives it its text.
// @fn 0x0045B400 eax(s0)
extern "C" cGEN_String* tGEN_SmallUsageMemory_cGEN_String_AllocateString_0045B400(const char* text)
{
    cGEN_String* string = tGEN_SmallUsageMemory_cGEN_String_Allocate_007B1FA0(&g_StringPool_0075F728);
    cGEN_String_Create_00569A30(string, text);
    return string;
}

// @fn 0x004A1CE0 void(s0)
extern "C" void DeletePointer_004A1CE0(void* memory)
{
    if (memory != nullptr) {
        Mem_Free_00580EF0(memory);
    }
}

// Frees the memory and always returns 1.
// @fn 0x005248B0 eax(s0)
extern "C" int32_t FreeThunk_005248B0(void* memory)
{
    Mem_Free_00580EF0(memory);
    return 1;
}

// Destroys the pool, and frees it when bit 0 of the flags is set.
// @fn 0x00569D70 eax(ecx,s0:b)
extern "C" StringPool* tGEN_SmallUsageMemory_cGEN_String_ScalarDeletingDtor_00569D70(StringPool* self, uint8_t flags)
{
    tGEN_SmallUsageMemory_cGEN_String_Dtor_00569D50(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destroys the pool, and frees it when bit 0 of the flags is set.
// @fn 0x00569D90 eax(ecx,s0:b)
extern "C" DebugFilePool* tGEN_SmallUsageMemory_cDBG_DebugFile_ScalarDeletingDtor_00569D90(DebugFilePool* self, uint8_t flags)
{
    tGEN_SmallUsageMemory_cDBG_DebugFile_Dtor_00569D60(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Marks every slot unused. Both kinds of pool share this code.
// @fn 0x00569DC0 void(ecx)
extern "C" void tGEN_SmallUsageMemory_cGEN_String_ClearInUse_00569DC0(StringPool* self)
{
    int32_t count = self->capacity;
    for (int32_t i = 0; i < count; i++) {
        self->used[i] = 0;
    }
}

// Destroys the module, and frees it when bit 0 of the flags is set.
// @fn 0x0056A1C0 eax(ecx,s0:b)
extern "C" modGEN_Memory* modGEN_Memory_ScalarDeletingDtor_0056A1C0(modGEN_Memory* self, uint8_t flags)
{
    modGEN_Memory_Dtor_00569DF0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Creates the pools, 32 strings and 2 debug files, unless that was already done.
// @fn 0x0056A1E0 void(ecx)
extern "C" void modGEN_Memory_Initialise_0056A1E0(modGEN_Memory* self)
{
    if (self->initialised != 0) {
        return;
    }
    NullStub_004E1150();
    // The pools never read their last two arguments.
    tGEN_SmallUsageMemory_cGEN_String_Allocate_00569E50(Strings(self), 32, 7, "cGEN_String");
    tGEN_SmallUsageMemory_cDBG_DebugFile_Allocate_00569FF0(DebugFiles(self), 2, 6, "cDBG_DebugFile");
    self->initialised = 1;
}

// Destroys the pool's strings, last one first, and frees both of its arrays.
// @fn 0x0056A220 void(ecx)
extern "C" void tGEN_SmallUsageMemory_cGEN_String_Free_0056A220(StringPool* self)
{
    cGEN_String* items = self->items;
    if (items != nullptr) {
        int32_t* cookie = ArrayCookie(items);
        for (int32_t i = *cookie - 1; i >= 0; i--) {
            cGEN_String_Dtor_00569A10(&items[i]);
        }
        Mem_Free_00580EF0(cookie);
    }
    self->items = nullptr;
    tGEN_SmallUsageMemory_cGEN_String_ClearInUse_00569DC0(self);
    if (self->used != nullptr) {
        Mem_Free_00580EF0(ArrayCookie(self->used));
    }
    self->used = nullptr;
    self->capacity = 0;
    self->numUsed = 0;
    self->allocated = 0;
}

// The same for the debug files: one byte each, with an empty destructor.
// @fn 0x0056A290 void(ecx)
extern "C" void tGEN_SmallUsageMemory_cDBG_DebugFile_Free_0056A290(DebugFilePool* self)
{
    StringPool* pool = (StringPool*)self;  // same layout, only the element type differs
    if (pool->items != nullptr) {
        int32_t* cookie = ArrayCookie(pool->items);
        for (int32_t i = *cookie - 1; i >= 0; i--) {
            NullStub_004E1150();
        }
        Mem_Free_00580EF0(cookie);
    }
    pool->items = nullptr;
    tGEN_SmallUsageMemory_cGEN_String_ClearInUse_00569DC0(pool);
    if (pool->used != nullptr) {
        Mem_Free_00580EF0(ArrayCookie(pool->used));
    }
    pool->used = nullptr;
    pool->capacity = 0;
    pool->numUsed = 0;
    pool->allocated = 0;
}

// Frees both pools if they were created.
// @fn 0x0056A300 void(ecx)
extern "C" void modGEN_Memory_Shutdown_0056A300(modGEN_Memory* self)
{
    if (self->initialised == 0) {
        return;
    }
    tGEN_SmallUsageMemory_cDBG_DebugFile_Free_0056A290(DebugFiles(self));
    tGEN_SmallUsageMemory_cGEN_String_Free_0056A220(Strings(self));
    NullStub_004E1150();
    self->initialised = 0;
}

// Destroys the object, and frees it when bit 0 of the flags is set.
// @fn 0x0056AC00 eax(ecx,s0:b)
extern "C" aGEN_Memory* aGEN_Memory_ScalarDeletingDtor_0056AC00(aGEN_Memory* self, uint8_t flags)
{
    aGEN_Memory_Dtor_0056ABF0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// First block after the list head with room for `size` bytes; null only when nothing follows
// the head. The free list's end sentinel has a huge size, so the walk always stops there.
// @fn 0x00580540 eax(ecx,s0)
extern "C" HeapBlock_t* HeapBlock_t_FindFirstNotSmaller_00580540(HeapBlock_t* listHead, int32_t size)
{
    HeapBlock_t* block = listHead->next;
    if (block == nullptr) {
        return nullptr;
    }
    while (PayloadSize(block) < size) {
        block = block->next;
    }
    return block;
}

// Puts a block into the free list, which is sorted from small to large.
// @fn 0x00580580 void(ecx,s0)
extern "C" void HeapBlock_t_InsertSorted_00580580(HeapBlock_t* listHead, HeapBlock_t* block)
{
    HeapBlock_t* larger = HeapBlock_t_FindFirstNotSmaller_00580540(listHead, PayloadSize(block));
    HeapBlock_t_InsertAfter_00580520(larger->prev, block);
}

// Takes the block out of its list. Its own links stay as they were.
// @fn 0x005805A0 void(ecx)
extern "C" void HeapBlock_t_Unlink_005805A0(HeapBlock_t* self)
{
    if (self->next != nullptr) {
        self->next->prev = self->prev;
    }
    if (self->prev != nullptr) {
        self->prev->next = self->next;
    }
}

// Gets the heap's memory from the C library and clears it. A failed malloc is not checked.
// @fn 0x00580610 void(ecx,s0)
extern "C" void Heap_t_AllocArena_00580610(Heap_t* self, int32_t size)
{
    void* arena = malloc((size_t)size);
    self->arena = arena;
    memset(arena, 0, (size_t)size);
}

// Empties all bins. Bins 1 to 9 (blocks of 16 to 159 bytes) may hold 32 blocks, the others none.
// @fn 0x005806D0 void(ecx)
extern "C" void Heap_t_InitBins_005806D0(Heap_t* self)
{
    for (int32_t i = 0; i < kNumBins; i++) {
        HeapBin_t_Init_005804F0(&self->bins[i], i >= 1 && i <= 9 ? 32 : 0);
    }
}

// Sets up the heap with `size` bytes from the C library, headers included.
// @fn 0x00580700 void(ecx,s0)
extern "C" void Heap_t_Init_00580700(Heap_t* self, int32_t size)
{
    self->heldBlock = nullptr;
    AT(uint8_t, self, 0x30) = 0;
    AT(int32_t, self, 0x34) = 0;
    Heap_t_ResetStats_005805C0(self);
    Heap_t_AllocArena_00580610(self, size);

    int32_t usableSize = size - kHeaderBytes;  // the end block's header takes the rest
    Heap_t_InitFirstBlock_00580640(self, usableSize);
    Heap_t_InitEndBlock_00580670(self, usableSize);
    Heap_t_InitFreeList_00580690(self);
    Heap_t_InitBins_005806D0(self);
    self->arenaBytes = usableSize;
}

// Counts the blocks in the free list, their bytes, and finds the largest.
// @fn 0x00580750 void(ecx,s0,s1,s2)
extern "C" void Heap_t_GetFreeListStats_00580750(Heap_t* self, int32_t* numBlocks, int32_t* totalBytes, int32_t* largest)
{
    *numBlocks = 0;
    *totalBytes = 0;
    *largest = 0;
    for (HeapBlock_t* block = self->freeListHead.next; block != &self->freeListEnd; block = block->next) {
        *numBlocks += 1;
        int32_t size = PayloadSize(block);
        *totalBytes += size;
        if (size > *largest) {
            *largest = size;
        }
    }
}

// Counts the blocks cached in the bins and their bytes, taking every block of a bin as
// 16 * index bytes, the smallest that goes there.
// @fn 0x005807A0 void(ecx,s0,s1)
extern "C" void Heap_t_GetBinStats_005807A0(Heap_t* self, int32_t* numBlocks, int32_t* totalBytes)
{
    *numBlocks = 0;
    *totalBytes = 0;
    for (int32_t i = 0; i < kNumBins; i++) {
        *numBlocks += self->bins[i].count;
        *totalBytes += self->bins[i].count * (i * 16);
    }
}

// Counts an allocation of `size` bytes; the byte totals include the block header.
// @fn 0x00580830 void(ecx,s0)
extern "C" void Heap_t_RecordAlloc_00580830(Heap_t* self, int32_t size)
{
    int32_t bytes = size + kHeaderBytes;
    self->totalAllocs++;
    self->liveAllocs++;
    if (size == 0) {
        self->numNullRequests++;
    }
    if (bytes > self->largestRequest) {
        self->largestRequest = bytes;
    }
    self->totalAllocatedBytes += bytes;
    self->currentBytes += bytes;
    if (self->currentBytes > self->peakBytes) {
        self->peakBytes = self->currentBytes;
    }
}

// Fills the block's payload with one byte value.
// @fn 0x005808D0 void(ecx,s0:b)
extern "C" void HeapBlock_t_Fill_005808D0(HeapBlock_t* self, uint8_t value)
{
    memset(self + 1, value, (size_t)PayloadSize(self));
}

// Runs at exit: destroys the vector of linear regions.
// @fn 0x00637430 void()
extern "C" void StaticDtorLinearRegions_00637430()
{
    if (g_LinearRegions_0079E598[0] != nullptr) {
        Mem_Free_00580EF0(g_LinearRegions_0079E598[0]);
    }
    g_LinearRegions_0079E598[0] = nullptr;
    g_LinearRegions_0079E598[1] = nullptr;
    g_LinearRegions_0079E598[2] = nullptr;
}
