// Small straight-line functions of the collision code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/MaterialMapper.h"

extern "C" {
void MaterialMapper_CountMaterialCB_005D12C0();
void World_t_ForAllMaterials_005CC5F0(void*, word_t, void*);
void ColResult_t_Constructor_004DEB10(void*);
void StaticDtorGraphScratchColResultA_006357A0();
void StaticDtorGraphScratchColResultB_00635740();
void StaticDtorGraphScratchColResultC_00635750();
void ColTriangle_t_Constructor_004DE9F0(void*);
void StaticDtorGraphScratchColTriangle_00635760();
void StaticDtorLineHitTriangle_00635BE0();
void StaticDtorSphereHitTriangle_00635C10();
void StaticDtorAveragedSphereResult_00635C60();
void Sub_00635C40();
void Sub_00635C50();
void StaticDtorSphereAllHitTriangle_00635C80();
void StaticDtorCylinderMeshResult_00635CA0();
void StaticDtorCylinderHighestHitA_00635CC0();
void StaticDtorCylinderHighestHitB_00635CB0();
extern uint8_t g_006DDCF8[];
extern uint8_t g_006DDD98[];
extern uint8_t g_006DDFE8[];
extern uint8_t g_006DE008[];
extern uint8_t g_LineHitTriangle_0070501C[];
extern uint8_t g_SphereHitTriangle_007050C0[];
extern uint8_t g_00705158[];
extern uint8_t g_AveragedSphereContact_007051B0[];
extern uint8_t g_00705208[];
extern uint8_t g_SphereWorldTriangle_00706394[];
extern uint8_t g_CylinderMeshResult_007063C8[];
extern uint8_t g_ScratchResultA_00706420[];
extern uint8_t g_ScratchResultB_00706478[];
}
// @abi 0x005D12C0 void(s0,s1)
// @abi 0x005CC5F0 void(ecx,s0,s1)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x006357A0 void()
// @abi 0x00635740 void()
// @abi 0x00635750 void()
// @abi 0x004DE9F0 eax(ecx)
// @abi 0x00635760 void()
// @abi 0x00635BE0 void()
// @abi 0x00635C10 void()
// @abi 0x00635C60 void()
// @abi 0x00635C40 void()
// @abi 0x00635C50 void()
// @abi 0x00635C80 void()
// @abi 0x00635CA0 void()
// @abi 0x00635CC0 void()
// @abi 0x00635CB0 void()

// @fn 0x005D1300 void(ecx)
extern "C" void MaterialMapper_CountMaterials_005D1300(MaterialMapper* self)
{
    self->count = 0;
    World_t_ForAllMaterials_005CC5F0(((uint8_t*)self->world), (word_t)&MaterialMapper_CountMaterialCB_005D12C0, self);
}

// @fn 0x006324E0 eax()
extern "C" word_t StaticInit_6DDD98_006324E0()
{
    ColResult_t_Constructor_004DEB10(g_006DDD98);
    word_t v2 = (word_t)atexit(StaticDtorGraphScratchColResultA_006357A0);
    return v2;
}

// @fn 0x00632500 eax()
extern "C" word_t StaticInit_6DDCF8_00632500()
{
    ColResult_t_Constructor_004DEB10(g_006DDCF8);
    word_t v2 = (word_t)atexit(StaticDtorGraphScratchColResultB_00635740);
    return v2;
}

// @fn 0x00632520 eax()
extern "C" word_t StaticInit_6DE008_00632520()
{
    ColResult_t_Constructor_004DEB10(g_006DE008);
    word_t v2 = (word_t)atexit(StaticDtorGraphScratchColResultC_00635750);
    return v2;
}

// @fn 0x00632540 eax()
extern "C" word_t StaticInit_6DDFE8_00632540()
{
    ColTriangle_t_Constructor_004DE9F0(g_006DDFE8);
    word_t v2 = (word_t)atexit(StaticDtorGraphScratchColTriangle_00635760);
    return v2;
}

// @fn 0x006330D0 eax()
extern "C" word_t StaticInit_70501C_006330D0()
{
    ColTriangle_t_Constructor_004DE9F0(g_LineHitTriangle_0070501C);
    word_t v2 = (word_t)atexit(StaticDtorLineHitTriangle_00635BE0);
    return v2;
}

// @fn 0x00633100 eax()
extern "C" word_t StaticInit_7050C0_00633100()
{
    ColTriangle_t_Constructor_004DE9F0(g_SphereHitTriangle_007050C0);
    word_t v2 = (word_t)atexit(StaticDtorSphereHitTriangle_00635C10);
    return v2;
}

// @fn 0x00633120 eax()
extern "C" word_t StaticInit_7051B0_00633120()
{
    ColResult_t_Constructor_004DEB10(g_AveragedSphereContact_007051B0);
    word_t v2 = (word_t)atexit(StaticDtorAveragedSphereResult_00635C60);
    return v2;
}

// @fn 0x00633140 eax()
extern "C" word_t StaticInit_705208_00633140()
{
    ColResult_t_Constructor_004DEB10(g_00705208);
    word_t v2 = (word_t)atexit(Sub_00635C40);
    return v2;
}

// @fn 0x00633160 eax()
extern "C" word_t StaticInit_705158_00633160()
{
    ColResult_t_Constructor_004DEB10(g_00705158);
    word_t v2 = (word_t)atexit(Sub_00635C50);
    return v2;
}

// @fn 0x00633190 eax()
extern "C" word_t StaticInit_706394_00633190()
{
    ColTriangle_t_Constructor_004DE9F0(g_SphereWorldTriangle_00706394);
    word_t v2 = (word_t)atexit(StaticDtorSphereAllHitTriangle_00635C80);
    return v2;
}

// @fn 0x006331C0 eax()
extern "C" word_t StaticInit_7063C8_006331C0()
{
    ColResult_t_Constructor_004DEB10(g_CylinderMeshResult_007063C8);
    word_t v2 = (word_t)atexit(StaticDtorCylinderMeshResult_00635CA0);
    return v2;
}

// @fn 0x006331E0 eax()
extern "C" word_t StaticInit_706420_006331E0()
{
    ColResult_t_Constructor_004DEB10(g_ScratchResultA_00706420);
    word_t v2 = (word_t)atexit(StaticDtorCylinderHighestHitA_00635CC0);
    return v2;
}

// @fn 0x00633200 eax()
extern "C" word_t StaticInit_706478_00633200()
{
    ColResult_t_Constructor_004DEB10(g_ScratchResultB_00706478);
    word_t v2 = (word_t)atexit(StaticDtorCylinderHighestHitB_00635CB0);
    return v2;
}

// @fn 0x00635C70 void()
extern "C" void Sub_00635C70() {}

// @fn 0x00635C90 void()
extern "C" void Sub_00635C90() {}

// @fn 0x00635E90 void()
extern "C" void Sub_00635E90() {}

// @fn 0x00635EA0 void()
extern "C" void Sub_00635EA0() {}

// @fn 0x00635EB0 void()
extern "C" void Sub_00635EB0() {}

// @fn 0x00635EC0 void()
extern "C" void Sub_00635EC0() {}

// @fn 0x00635ED0 void()
extern "C" void Sub_00635ED0() {}

// @fn 0x00636FC0 void()
extern "C" void StaticDtorBspTriangleCheck_00636FC0() {}
