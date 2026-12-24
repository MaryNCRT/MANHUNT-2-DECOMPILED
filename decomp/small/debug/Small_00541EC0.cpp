// Small straight-line functions of the debug code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/cDBG_Debug.h"

extern "C" {
void CountAtomicTrianglesCB_0053E470();
void Clump_t_ForAllAtomics_005BBC40(void*, word_t, word_t);
extern uint8_t vt_cDBG_Debug_006672B8[];
extern uint8_t g_TriangleCount_0075B930[];
}
// @abi 0x0053E470 eax(s0)
// @abi 0x005BBC40 eax(ecx,s0,s1)

// @fn 0x00541EC0 eax(s0)
extern "C" word_t CountClumpTriangles_00541EC0(uint8_t* a1)
{
    AT(word_t, g_TriangleCount_0075B930, 0) = 0;
    Clump_t_ForAllAtomics_005BBC40(a1, (word_t)&CountAtomicTrianglesCB_0053E470, 0);
    return AT(word_t, g_TriangleCount_0075B930, 0);
}

// @fn 0x0056AB90 eax(ecx)
extern "C" void* cDBG_Debug_Ctor_0056AB90(cDBG_Debug* self)
{
    self->vtable = (void**)vt_cDBG_Debug_006672B8;
    return self;
}

// @fn 0x0056ABA0 void(ecx)
extern "C" void cDBG_Debug_Dtor_0056ABA0(cDBG_Debug* self)
{
    self->vtable = (void**)vt_cDBG_Debug_006672B8;
}
