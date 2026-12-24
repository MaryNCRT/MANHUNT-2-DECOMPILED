// Small straight-line functions of the rwlib code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Geometry_t.h"
#include "mh2/classes/World_t.h"

extern "C" {
void ReturnArgument_005B6F40();
void MaterialList_t_ForAllMaterials_005C0BB0(void*, word_t, word_t);
void Frame_t_SetRootCB_005C08D0();
uint8_t Frame_t_ForAllChildren_005C07F0(void*, word_t, void*);
void Matrix_Rotate_0057F6A0(void*, word_t, float);
void Frame_t_MarkDirty_005C0820(void*);
void Matrix_SetTranslate_0057E480(void*, word_t);
void Matrix_Translate_0057E4B0(void*, word_t);
void Sub_005BB950(void*);
void MaterialList_t_ResolveTextures_005C2E50(void*);
void World_t_InstanceSectorCB_005CC240();
void World_t_ForAllSectors_005CC4F0(void*, word_t, word_t, word_t);
}
// @abi 0x005B6F40 eax(s0)
// @abi 0x005C0BB0 eax(ecx,s0,s1)
// @abi 0x005C08D0 al(s0,s1)
// @abi 0x005C07F0 al(ecx,s0,s1)
// @abi 0x0057F6A0 void(ecx,s0,s1)
// @abi 0x005C0820 void(ecx)
// @abi 0x0057E480 void(ecx,s0)
// @abi 0x0057E4B0 eax(ecx,s0)
// @abi 0x005BB950 void(ecx)
// @abi 0x005C2E50 void(ecx)
// @abi 0x005CC240 al(s0)
// @abi 0x005CC4F0 eax(ecx,s0,s1,s2)

// @fn 0x005BC1A0 void(s0)
extern "C" void Clump_t_ForAllAtomicMaterialsCB_005BC1A0(uint8_t* a1)
{
    MaterialList_t_ForAllMaterials_005C0BB0(AT(uint8_t*, a1, 0xC), (word_t)&ReturnArgument_005B6F40, 0);
}

// @fn 0x005C08F0 void(ecx)
extern "C" void Frame_t_SetAsRoot_005C08F0(Frame_t* self)
{
    self->root = (Frame_t*)self;
    Frame_t_ForAllChildren_005C07F0(self, (word_t)&Frame_t_SetRootCB_005C08D0, self);
}

// @fn 0x005C0A30 void(ecx,s0,s1)
extern "C" void Frame_t_Rotate_005C0A30(Frame_t* self, word_t a1, float a2)
{
    Matrix_Rotate_0057F6A0(((uint8_t*)self + 0x40), a1, a2);
    Frame_t_MarkDirty_005C0820(self);
}

// @fn 0x005C0A60 void(ecx,s0)
extern "C" void Frame_t_SetPosition_005C0A60(Frame_t* self, word_t a1)
{
    Matrix_SetTranslate_0057E480(((uint8_t*)self + 0x40), a1);
    Frame_t_MarkDirty_005C0820(self);
}

// @fn 0x005C0A80 void(ecx,s0)
extern "C" void Frame_t_Translate_005C0A80(Frame_t* self, word_t a1)
{
    Matrix_Translate_0057E4B0(((uint8_t*)self + 0x40), a1);
    Frame_t_MarkDirty_005C0820(self);
}

// @fn 0x005C0BA0 eax(ecx)
extern "C" void* Geometry_t_GetMeshData_005C0BA0(Geometry_t* self)
{
    return (uint8_t*)self + 0x20;
}

// @fn 0x005CC310 void(s0)
extern "C" void Sub_005CC310(uint8_t* a1)
{
    Sub_005BB950(a1);
}

// @fn 0x005CD170 void(ecx)
extern "C" void World_t_Instance_005CD170(World_t* self)
{
    MaterialList_t_ResolveTextures_005C2E50(((uint8_t*)self + 0x30));
    World_t_ForAllSectors_005CC4F0(self, (word_t)&World_t_InstanceSectorCB_005CC240, 0, 0);
}
