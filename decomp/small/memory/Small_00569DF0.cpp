// Small straight-line functions of the memory code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/aGEN_Memory.h"
#include "mh2/classes/modGEN_Memory.h"
#include "mh2/classes/tGEN_SmallUsageMemory_cDBG_DebugFile.h"
#include "mh2/classes/tGEN_SmallUsageMemory_cGEN_String.h"

extern "C" {
void tGEN_SmallUsageMemory_cDBG_DebugFile_Dtor_00569D60(void*);
void tGEN_SmallUsageMemory_cGEN_String_Dtor_00569D50(void*);
void aGEN_Memory_Dtor_0056ABF0(void*);
void tGEN_SmallUsageMemory_cGEN_String_ClearPointers_00569DB0(void*);
void HeapBlock_t_InsertAfter_00580520(void*, word_t);
void Heap_t_InitDefault_00580950();
word_t Heap_t_Alloc_00580C30(void*, word_t);
void FixedPool_t_InitWithHeapFallback_005811F0(void*, word_t, word_t);
void StaticDtorAnimAssociationPool_00635A60();
void modGEN_Memory_Ctor_0056A180(void*);
void StaticDtorGenMemory_00636910();
extern uint8_t g_0066719C[];
extern uint8_t g_006671A4[];
extern uint8_t vt_modGEN_Memory_006671AC[];
extern uint8_t vt_modGEN_Memory_006671B4[];
extern uint8_t vt_modGEN_Memory_006671BC[];
extern uint8_t vt_aGEN_Memory_006672C0[];
extern uint8_t g_AnimAssociationPool_006EB448[];
extern uint8_t g_GenMemory_0075F724[];
}
// @abi 0x00569D60 void(ecx)
// @abi 0x00569D50 void(ecx)
// @abi 0x0056ABF0 void(ecx)
// @abi 0x00569DB0 void(ecx)
// @abi 0x00580520 void(ecx,s0)
// @abi 0x00580950 void()
// @abi 0x00580C30 eax(ecx,s0)
// @abi 0x005811F0 eax(ecx,s0,s1)
// @abi 0x00635A60 void()
// @abi 0x0056A180 eax(ecx)
// @abi 0x00636910 eax()

// @fn 0x00569DF0 void(ecx)
extern "C" void modGEN_Memory_Dtor_00569DF0(modGEN_Memory* self)
{
    self->vtable = (void**)vt_modGEN_Memory_006671BC;
    AT(uint8_t*, ((uint8_t*)self + 0x4), 0x0) = vt_modGEN_Memory_006671B4;
    AT(uint8_t*, ((uint8_t*)self + 0x18), 0x0) = vt_modGEN_Memory_006671AC;
    tGEN_SmallUsageMemory_cDBG_DebugFile_Dtor_00569D60(((uint8_t*)self + 0x18));
    tGEN_SmallUsageMemory_cGEN_String_Dtor_00569D50(((uint8_t*)self + 0x4));
    aGEN_Memory_Dtor_0056ABF0(self);
}

// @fn 0x00569FD0 eax(ecx)
extern "C" void* tGEN_SmallUsageMemory_cGEN_String_Ctor_00569FD0(tGEN_SmallUsageMemory_cGEN_String* self)
{
    self->vtable = (void**)g_0066719C;
    self->allocated = 0;
    tGEN_SmallUsageMemory_cGEN_String_ClearPointers_00569DB0(self);
    return self;
}

// @fn 0x0056A160 eax(ecx)
extern "C" void* tGEN_SmallUsageMemory_cDBG_DebugFile_Ctor_0056A160(tGEN_SmallUsageMemory_cDBG_DebugFile* self)
{
    self->vtable = (void**)g_006671A4;
    self->allocated = 0;
    tGEN_SmallUsageMemory_cGEN_String_ClearPointers_00569DB0(self);
    return self;
}

// @fn 0x0056ABE0 eax(ecx)
extern "C" void* aGEN_Memory_Ctor_0056ABE0(aGEN_Memory* self)
{
    self->vtable = (void**)vt_aGEN_Memory_006672C0;
    return self;
}

// @fn 0x00580690 void(ecx)
extern "C" void Heap_t_InitFreeList_00580690(Heap_t* self)
{
    AT(uint8_t*, self, 0xC) = ((uint8_t*)self + 0x18);
    AT(uint8_t*, self, 0x20) = ((uint8_t*)self + 0x8);
    AT(word_t, ((uint8_t*)self + 0x8), 0xC) = (AT(word_t, ((uint8_t*)self + 0x8), 0xC) & 0xC0000000);
    AT(word_t, ((uint8_t*)self + 0x18), 0xC) = ((AT(word_t, ((uint8_t*)self + 0x18), 0xC) & 0xE0000000) | 0x20000000);
    HeapBlock_t_InsertAfter_00580520(((uint8_t*)self + 0x8), ((word_t)self->arena));
}

// @fn 0x00580E10 eax(ecx)
extern "C" void* Heap_t_Heap_t_00580E10(Heap_t* self)
{
    self->linearArena = nullptr;
    Heap_t_InitDefault_00580950();
    self->reserve = (void*)(Heap_t_Alloc_00580C30(self, 16));
    return self;
}

// @fn 0x00632D20 eax()
extern "C" word_t StaticInit_6EB448_00632D20()
{
    FixedPool_t_InitWithHeapFallback_005811F0(g_AnimAssociationPool_006EB448, 64, 0x100);
    word_t v2 = (word_t)atexit(StaticDtorAnimAssociationPool_00635A60);
    return v2;
}

// @fn 0x00634550 eax()
extern "C" word_t StaticInitGenMemory_00634550()
{
    modGEN_Memory_Ctor_0056A180(g_GenMemory_0075F724);
    word_t v2 = (word_t)atexit(StaticDtorGenMemory_00636910);
    return v2;
}

// @fn 0x00636920 void()
extern "C" void Sub_00636920() {}

// @fn 0x00636AB0 void()
extern "C" void Sub_00636AB0() {}

// @fn 0x00636AC0 void()
extern "C" void Sub_00636AC0() {}

// @fn 0x00636AD0 void()
extern "C" void Sub_00636AD0() {}

// @fn 0x00637410 void()
extern "C" void Sub_00637410() {}
