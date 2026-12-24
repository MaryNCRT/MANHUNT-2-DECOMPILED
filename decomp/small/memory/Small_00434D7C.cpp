// Small straight-line functions of the memory code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/HeapBin_t.h"
#include "mh2/classes/HeapBlock_t.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/aGEN_Memory.h"
#include "mh2/classes/modGEN_Memory.h"
#include "mh2/classes/tGEN_SmallUsageMemory_cDBG_DebugFile.h"
#include "mh2/classes/tGEN_SmallUsageMemory_cGEN_String.h"

extern "C" {
word_t modGEN_Memory_ScalarDeletingDtor_0056A1C0(void*, uint8_t);
void aGEN_Memory_Ctor_0056ABE0(void*);
void tGEN_SmallUsageMemory_cGEN_String_Ctor_00569FD0(void*);
void tGEN_SmallUsageMemory_cDBG_DebugFile_Ctor_0056A160(void*);
uint8_t* GetHeap_00580E30();
void Heap_t_Init_00580700(void*, word_t);
void HeapBlock_t_Unlink_005805A0(void*);
word_t Heap_t_Alloc_00580C30(void*, word_t);
void FixedPool_t_Init_00581110(void*, word_t, word_t, uint8_t, word_t);
void Sub_00636920();
void Sub_00636AB0();
void Sub_00636AC0();
void Sub_00636AD0();
void Sub_00637410();
void StaticDtorLinearRegions_00637430();
void modGEN_Memory_Dtor_00569DF0(void*);
extern uint8_t g_0066719C[];
extern uint8_t g_006671A4[];
extern uint8_t vt_modGEN_Memory_006671AC[];
extern uint8_t vt_modGEN_Memory_006671B4[];
extern uint8_t vt_modGEN_Memory_006671BC[];
extern uint8_t vt_aGEN_Memory_006672C0[];
extern uint8_t g_MemPhaseFlag_006B324C[];
extern uint8_t g_GenMemory_0075F724[];
extern uint8_t g_0076CAD0[];
extern uint8_t g_0076CED4[];
extern uint8_t g_MemPhase_0076CEDC[];
extern uint8_t g_0076CEF8[];
extern uint8_t g_SavedMemPhaseFlag_0076CEFC[];
}
// @abi 0x0056A1C0 eax(ecx,s0:b)
// @abi 0x0056ABE0 eax(ecx)
// @abi 0x00569FD0 eax(ecx)
// @abi 0x0056A160 eax(ecx)
// @abi 0x00580E30 eax()
// @abi 0x00580700 void(ecx,s0)
// @abi 0x005805A0 void(ecx)
// @abi 0x00580C30 eax(ecx,s0)
// @abi 0x00581110 void(ecx,s0,s1,s2:b,s3)
// @abi 0x00636920 void()
// @abi 0x00636AB0 void()
// @abi 0x00636AC0 void()
// @abi 0x00636AD0 void()
// @abi 0x00637410 void()
// @abi 0x00637430 void()
// @abi 0x00569DF0 void(ecx)

// @fn 0x00434D7C void(s0)
extern "C" void ZeroSixWords_00434D7C(uint8_t* a1)
{
    AT(word_t, a1, 0x0) = 0;
    AT(word_t, a1, 0x4) = 0;
    AT(word_t, a1, 0x8) = 0;
    AT(word_t, a1, 0xC) = 0;
    AT(word_t, a1, 0x10) = 0;
    AT(word_t, a1, 0x14) = 0;
}

// @fn 0x00569D50 void(ecx)
extern "C" void tGEN_SmallUsageMemory_cGEN_String_Dtor_00569D50(tGEN_SmallUsageMemory_cGEN_String* self)
{
    self->vtable = (void**)g_0066719C;
}

// @fn 0x00569D60 void(ecx)
extern "C" void tGEN_SmallUsageMemory_cDBG_DebugFile_Dtor_00569D60(tGEN_SmallUsageMemory_cDBG_DebugFile* self)
{
    self->vtable = (void**)g_006671A4;
}

// @fn 0x00569DB0 void(ecx)
extern "C" void tGEN_SmallUsageMemory_cGEN_String_ClearPointers_00569DB0(tGEN_SmallUsageMemory_cGEN_String* self)
{
    self->items = nullptr;
    self->used = nullptr;
}

// @fn 0x00569E30 eax(ecx,s0)
extern "C" word_t modGEN_Memory_ScalarDeletingDtorThunk4_00569E30(modGEN_Memory* self, word_t a1)
{
    return modGEN_Memory_ScalarDeletingDtor_0056A1C0((uint8_t*)((word_t)self - 4), (uint8_t)a1);
}

// @fn 0x00569E40 eax(ecx,s0)
extern "C" word_t modGEN_Memory_ScalarDeletingDtorThunk18_00569E40(modGEN_Memory* self, word_t a1)
{
    return modGEN_Memory_ScalarDeletingDtor_0056A1C0((uint8_t*)((word_t)self - 24), (uint8_t)a1);
}

// @fn 0x0056A180 eax(ecx)
extern "C" void* modGEN_Memory_Ctor_0056A180(modGEN_Memory* self)
{
    aGEN_Memory_Ctor_0056ABE0(self);
    tGEN_SmallUsageMemory_cGEN_String_Ctor_00569FD0(((uint8_t*)self + 0x4));
    tGEN_SmallUsageMemory_cDBG_DebugFile_Ctor_0056A160(((uint8_t*)self + 0x18));
    AT(uint8_t*, ((uint8_t*)self + 0x4), 0x0) = vt_modGEN_Memory_006671B4;
    self->initialised = 0;
    self->vtable = (void**)vt_modGEN_Memory_006671BC;
    AT(uint8_t*, ((uint8_t*)self + 0x18), 0x0) = vt_modGEN_Memory_006671AC;
    return self;
}

// @fn 0x0056ABF0 void(ecx)
extern "C" void aGEN_Memory_Dtor_0056ABF0(aGEN_Memory* self)
{
    self->vtable = (void**)vt_aGEN_Memory_006672C0;
}

// @fn 0x005804F0 void(ecx,s0:w)
extern "C" void HeapBin_t_Init_005804F0(HeapBin_t* self, uint16_t a1)
{
    AT(word_t, self, 0xC) = (AT(word_t, self, 0xC) & 0xC0000000);
    AT(uint8_t*, self, 0x4) = ((uint8_t*)self + 0x10);
    AT(void*, self, 0x18) = self;
    AT(word_t, ((uint8_t*)self + 0x10), 0xC) = (AT(word_t, ((uint8_t*)self + 0x10), 0xC) & 0xC0000000);
    self->count = 0;
    self->capacity = (int16_t)((uint16_t)((uint16_t)a1));
}

// @fn 0x00580520 void(ecx,s0)
extern "C" void HeapBlock_t_InsertAfter_00580520(HeapBlock_t* self, uint8_t* a1)
{
    AT(word_t, a1, 0x4) = ((word_t)self->next);
    AT(uint8_t*, ((uint8_t*)self->next), 0x8) = a1;
    AT(void*, a1, 0x8) = self;
    self->next = (HeapBlock_t*)a1;
}

// @fn 0x005805C0 void(ecx)
extern "C" void Heap_t_ResetStats_005805C0(Heap_t* self)
{
    self->numNullRequests = 0;
    self->largestRequest = 0;
    self->peakBytes = 0;
    self->limitBytes = 0x8000000;
    self->totalAllocatedBytes = 0;
    self->totalFreedBytes = 0;
    self->totalAllocs = 0;
    self->currentBytes = 0;
    self->liveAllocs = 0;
    AT(word_t, self, 0x1264) = 0;
}

// @fn 0x00580640 void(ecx,s0)
extern "C" void Heap_t_InitFirstBlock_00580640(Heap_t* self, uint8_t* a1)
{
    AT(word_t, ((uint8_t*)self->arena), 0x0) = 0;
    uint8_t* v2 = ((uint8_t*)self->arena);
    AT(word_t, v2, 0xC) = ((AT(word_t, v2, 0xC) & 0x40000000) | (word_t)(a1 - 0x10));
}

// @fn 0x00580670 void(ecx,s0)
extern "C" void Heap_t_InitEndBlock_00580670(Heap_t* self, word_t a1)
{
    word_t v1 = ((word_t)self->arena);
    self->endBlock = (void*)((v1 + a1));
    AT(word_t, (uint8_t*)(v1 + a1), 0xC) = 0x80000000;
}

// @fn 0x00580890 void(ecx,s0)
extern "C" void Heap_t_RecordFree_00580890(Heap_t* self, uint8_t* a1)
{
    self->liveAllocs = (int32_t)((((word_t)self->liveAllocs) + -1));
    self->currentBytes = (int32_t)((((word_t)self->currentBytes) + (-16 - (AT(word_t, a1, 0xC) & 0x3FFFFFFF))));
    self->totalFreedBytes = (int32_t)((((word_t)self->totalFreedBytes) + ((AT(word_t, a1, 0xC) & 0x3FFFFFFF) + 16)));
}

// @fn 0x005808F0 void(ecx)
extern "C" void Heap_t_BeginLevelPhase_005808F0(Heap_t* self)
{
    AT(word_t, g_0076CEF8, 0) = (AT(word_t, g_0076CEF8, 0) + 1);
    self->peakBytes = 0;
    self->limitBytes = 0x8000000;
    uint8_t v2 = AT(uint8_t, g_MemPhaseFlag_006B324C, 0);
    AT(uint16_t, g_MemPhase_0076CEDC, 0) = (uint16_t)1;
    AT(uint8_t, g_SavedMemPhaseFlag_0076CEFC, 0) = (uint8_t)v2;
    AT(uint8_t, g_MemPhaseFlag_006B324C, 0) = (uint8_t)0;
}

// @fn 0x00580930 void()
extern "C" void SetMemPhase1_00580930()
{
    uint8_t v1 = AT(uint8_t, g_MemPhaseFlag_006B324C, 0);
    AT(uint16_t, g_MemPhase_0076CEDC, 0) = 1;
    AT(uint8_t, g_SavedMemPhaseFlag_0076CEFC, 0) = (uint8_t)v1;
    AT(uint8_t, g_MemPhaseFlag_006B324C, 0) = 0;
}

// @fn 0x00580950 void()
extern "C" void Heap_t_InitDefault_00580950()
{
    Heap_t_Init_00580700(GetHeap_00580E30(), 0x8000000);
}

// @fn 0x00580A10 al(ecx,s0)
extern "C" uint8_t Heap_t_RemoveFromBin_00580A10(Heap_t* self, uint8_t* a1)
{
    HeapBlock_t_Unlink_005805A0(a1);
    word_t v2 = AT(word_t, a1, 0xC);
    AT(uint16_t, ((uint8_t*)self + ((((word_t)((int32_t)v2 >> 4) & 0x3FFFFFF) + (((word_t)((int32_t)v2 >> 4) & 0x3FFFFFF) * 8)) * 4)), 0x60) = (AT(uint16_t, ((uint8_t*)self + ((((word_t)((int32_t)v2 >> 4) & 0x3FFFFFF) + (((word_t)((int32_t)v2 >> 4) & 0x3FFFFFF) * 8)) * 4)), 0x60) + -1);
    AT(word_t, a1, 0xC) = (AT(word_t, a1, 0xC) & 0xBFFFFFFF);
    return 1;
}

// @fn 0x00580E80 void()
extern "C" void SetMemPhase2_00580E80()
{
    AT(uint16_t, g_MemPhase_0076CEDC, 0) = 2;
    uint8_t* v1 = GetHeap_00580E30();
    uint8_t v4 = AT(uint8_t, g_MemPhaseFlag_006B324C, 0);
    AT(word_t, g_0076CED4, 0) = (AT(word_t, v1, 0x1268) - AT(word_t, g_0076CAD0, 0));
    AT(uint8_t, g_SavedMemPhaseFlag_0076CEFC, 0) = (uint8_t)v4;
    AT(uint8_t, g_MemPhaseFlag_006B324C, 0) = 1;
}

// @fn 0x00580ED0 eax(s0)
extern "C" word_t Mem_Alloc_00580ED0(word_t a1)
{
    uint8_t* v1 = GetHeap_00580E30();
    return Heap_t_Alloc_00580C30(v1, a1);
}

// @fn 0x00581080 eax(ecx)
extern "C" void* FixedPool_t_FixedPool_t_00581080(FixedPool_t* self)
{
    self->blockSize = 0;
    self->numBlocks = 0;
    self->storage = nullptr;
    self->freeList = nullptr;
    *(uint8_t*)&self->externalStorage = (uint8_t)0;
    self->heapFallback = 1;
    return self;
}

// @fn 0x00581100 eax(s0)
extern "C" word_t AlignUp16_00581100(uint8_t* a1)
{
    return (word_t)(a1 + 0xF) & -16;
}

// @fn 0x005811F0 eax(ecx,s0,s1)
extern "C" void* FixedPool_t_InitWithHeapFallback_005811F0(FixedPool_t* self, word_t a1, word_t a2)
{
    FixedPool_t_Init_00581110(self, a1, a2, (uint8_t)1, 0);
    return self;
}

// @fn 0x00634570 eax()
extern "C" word_t Sub_00634570()
{
    word_t v1 = (word_t)atexit(Sub_00636920);
    return v1;
}

// @fn 0x00634870 eax()
extern "C" word_t Sub_00634870()
{
    word_t v1 = (word_t)atexit(Sub_00636AB0);
    return v1;
}

// @fn 0x00634880 eax()
extern "C" word_t Sub_00634880()
{
    word_t v1 = (word_t)atexit(Sub_00636AC0);
    return v1;
}

// @fn 0x00634890 void()
extern "C" void InitSavedMemPhaseFlag_00634890()
{
    AT(uint8_t, g_SavedMemPhaseFlag_0076CEFC, 0) = (uint8_t)(AT(uint8_t, g_MemPhaseFlag_006B324C, 0));
}

// @fn 0x006348A0 eax()
extern "C" word_t Sub_006348A0()
{
    word_t v1 = (word_t)atexit(Sub_00636AD0);
    return v1;
}

// @fn 0x00635670 eax()
extern "C" word_t Sub_00635670()
{
    word_t v1 = (word_t)atexit(Sub_00637410);
    return v1;
}

// @fn 0x00635680 eax()
extern "C" word_t StaticInitLinearRegions_00635680()
{
    word_t v1 = (word_t)atexit(StaticDtorLinearRegions_00637430);
    return v1;
}

// @fn 0x00636910 void()
extern "C" void StaticDtorGenMemory_00636910()
{
    modGEN_Memory_Dtor_00569DF0(g_GenMemory_0075F724);
}
