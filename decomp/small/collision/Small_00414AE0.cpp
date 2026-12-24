// Small straight-line functions of the collision code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CCharColData.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColCylinder_t.h"
#include "mh2/classes/ColLineList_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/MaterialManager_t.h"
#include "mh2/classes/MaterialMapper.h"
#include "mh2/classes/MaterialType_t.h"

extern "C" {
void ShutdownLineContacts_004DB310();
void ShutdownSphereContacts_004DBA70();
void ShutdownMeshContacts_004DD4D0();
void ShutdownQueryResults_004DD840();
void NullStub_004E1150();
void CColData_Destructor_004D11C0(void*);
void ClearQueryResults_004DD7B0();
word_t ColLine_t_TestAll_004D63A0(void*, word_t, word_t, word_t, word_t, uint8_t);
float Vec3_Dot_0060D8E0(void*, word_t);
word_t SweptSphere_HitTriangle_004D97F0(word_t, word_t, word_t);
void Segment_ClosestPoint_004DA250(word_t, word_t, word_t, void*);
void CSphere_t_operatorAssign_004A17C0(void*, void*);
void CopyStruct54_004945B0(void*, word_t);
void MaterialMapper_MapMaterial_005D1220(void*, word_t);
void MaterialMapper_FreeTable_005D11F0(void*);
void LineTriangleRange_Callback_0060EC20();
uint8_t WorldSector_t_ForAllTrianglesOnLine_005CFB90(void*, word_t, word_t, void*);
void ColLine_t_ColLine_t_00414A60(void*);
void StaticDtorGraphScratchColLine_00635770();
extern uint8_t g_0063BC60[];
extern uint8_t vt_CColData_0065B750[];
extern uint8_t vt_CCharColData_0065B760[];
extern uint8_t g_0066A240[];
extern uint8_t g_0066A244[];
extern uint8_t g_0066A468[];
extern uint8_t g_0066A580[];
extern uint8_t g_0066A698[];
extern uint8_t g_0066A6E0[];
extern uint8_t g_0066A8D0[];
extern uint8_t g_0066A918[];
extern uint8_t g_0066A960[];
extern uint8_t g_0066A9A8[];
extern uint8_t g_0066AAC0[];
extern uint8_t vt_MaterialMapper_0066BCE4[];
extern uint8_t g_006D2B2C[];
extern uint8_t g_006DDD50[];
extern uint8_t g_LineContactCount_0070513C[];
extern uint8_t g_ScratchResultA_00706420[];
extern uint8_t g_00706424[];
extern uint8_t g_00706428[];
extern uint8_t g_0070642C[];
extern uint8_t g_00706430[];
extern uint8_t g_00706434[];
extern uint8_t g_00706438[];
extern uint8_t g_0070643C[];
extern uint8_t g_00706440[];
extern uint8_t g_00706444[];
extern uint8_t g_00706448[];
extern uint8_t g_0070644C[];
extern uint8_t g_00706450[];
extern uint8_t g_00706454[];
extern uint8_t g_00706458[];
extern uint8_t g_0070645C[];
extern uint8_t g_00706460[];
extern uint8_t g_00706464[];
extern uint8_t g_00706468[];
extern uint8_t g_00706470[];
extern uint8_t g_QueryId_00706510[];
}
// @abi 0x004DB310 void()
// @abi 0x004DBA70 void()
// @abi 0x004DD4D0 void()
// @abi 0x004DD840 void()
// @abi 0x004E1150 void()
// @abi 0x004D11C0 void(ecx)
// @abi 0x004DD7B0 void()
// @abi 0x004D63A0 eax(ecx,s0,s1,s2,s3,s4:b)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x004D97F0 eax(s0,s1,s2)
// @abi 0x004DA250 void(s0,s1,s2,s3)
// @abi 0x004A17C0 eax(ecx,s0)
// @abi 0x004945B0 eax(ecx,s0)
// @abi 0x005D1220 eax(ecx,s0)
// @abi 0x005D11F0 void(ecx)
// @abi 0x0060EC20 eax(s0,s1,s2)
// @abi 0x005CFB90 al(ecx,s0,s1,s2)
// @abi 0x00414A60 eax(ecx)
// @abi 0x00635770 void()

// @fn 0x00414AE0 eax(ecx)
extern "C" void* ColSphere_t_Constructor_00414AE0(void* self)
{
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x0) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    return self;
}

// @fn 0x00414C80 void(ecx)
extern "C" void ColResult_t_Reset_00414C80(ColResult_t* self)
{
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x0) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    float v1 = AT(float, g_0063BC60, 0);
    self->queryShape = nullptr;
    self->distance = v1;
    self->hitShape = nullptr;
    self->entity = nullptr;
    self->queryShapeType = 0;
    self->hitShapeType = 0;
    self->hitKind = 0;
    self->noResponse = 0;
    self->worldSector = nullptr;
    self->triangleIndex = -1;
    self->worldAtomic = nullptr;
    self->blocked = 0;
}

// @fn 0x004A1860 eax(ecx,s0)
extern "C" void* CopyStruct28_004A1860(void* self, uint8_t* a1)
{
    AT(word_t, self, 0x0) = AT(word_t, a1, 0x0);
    AT(word_t, self, 0x4) = AT(word_t, a1, 0x4);
    AT(word_t, self, 0x8) = AT(word_t, a1, 0x8);
    AT(word_t, self, 0xC) = AT(word_t, a1, 0xC);
    AT(word_t, self, 0x10) = AT(word_t, a1, 0x10);
    AT(float, self, 0x14) = AT(float, a1, 0x14);
    AT(float, self, 0x18) = AT(float, a1, 0x18);
    AT(float, self, 0x1C) = AT(float, a1, 0x1C);
    AT(float, self, 0x20) = AT(float, a1, 0x20);
    AT(float, self, 0x24) = AT(float, a1, 0x24);
    return self;
}

// @fn 0x004D0990 void(ecx,s0)
extern "C" void ColArchetype_t_SetLines_004D0990(ColArchetype_t* self, word_t a1)
{
    self->lines = (ColLineList_t*)(a1);
}

// @fn 0x004D0E30 void()
extern "C" void ShutdownContactPools_004D0E30()
{
    ShutdownLineContacts_004DB310();
    ShutdownSphereContacts_004DBA70();
    ShutdownMeshContacts_004DD4D0();
    ShutdownQueryResults_004DD840();
    NullStub_004E1150();
}

// @fn 0x004D0EF0 void(ecx)
extern "C" void CColData_IgnoreNonPedEntities_004D0EF0(CColData* self)
{
    self->ignoreEntities = 1;
}

// @fn 0x004D0F00 void(ecx)
extern "C" void CColData_CollideAllEntities_004D0F00(CColData* self)
{
    self->ignoreEntities = 0;
}

// @fn 0x004D1040 void(s0)
extern "C" void MarkIgnoreEntity_004D1040(uint8_t* a1)
{
    AT(word_t, a1, 0x64) = AT(word_t, g_QueryId_00706510, 0);
}

// @fn 0x004D1170 eax(ecx,s0)
extern "C" void* CColData_Constructor_004D1170(CColData* self, word_t a1)
{
    self->vtable = (void**)vt_CColData_0065B750;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    self->archetype = nullptr;
    self->instance = nullptr;
    AT(word_t, self, 0x20) = 0;
    AT(word_t, self, 0x24) = 0;
    AT(word_t, self, 0x28) = 0;
    self->useBoxTest = 0;
    AT(word_t, self, 0x30) = 0;
    AT(uint8_t, self, 0x34) = (uint8_t)0;
    AT(uint8_t, self, 0x35) = (uint8_t)0;
    self->disabled = (uint8_t)((uint8_t)0);
    self->ignoreEntities = 0;
    self->matrix = (Matrix*)(a1);
    return self;
}

// @fn 0x004D23D0 void(ecx)
extern "C" void CCharColData_Destructor_004D23D0(CCharColData* self)
{
    self->vtable = (void**)vt_CCharColData_0065B760;
    CColData_Destructor_004D11C0(self);
}

// @fn 0x004D6730 eax(ecx,s0)
extern "C" word_t ColLine_t_TestLineClear_004D6730(ColLine_t* self, word_t a1)
{
    ClearQueryResults_004DD7B0();
    return ColLine_t_TestAll_004D63A0(self, a1, 1, 1, 0, (uint8_t)0);
}

// @fn 0x004D6990 st0(s0,s1)
extern "C" float Triangle_PlaneDistance_004D6990(word_t a1, uint8_t* a2)
{
    float v1 = Vec3_Dot_0060D8E0((a2 + 0x10), a1);
    return (float)(v1 - AT(float, a2, 0x1C));
}

// @fn 0x004D9AF0 eax(s0,s1,s2)
extern "C" word_t SweptSphere_HitTriangleThunk_004D9AF0(word_t a1, word_t a2, word_t a3)
{
    return SweptSphere_HitTriangle_004D97F0(a1, a2, a3);
}

// @fn 0x004DA3D0 void(s0,s1,s2)
extern "C" void Triangle_ClosestPointsOnEdges_004DA3D0(uint8_t* a1, word_t a2, uint8_t* a3)
{
    Segment_ClosestPoint_004DA250(a2, AT(word_t, a1, 0x4), AT(word_t, a1, 0x0), a3);
    Segment_ClosestPoint_004DA250(a2, AT(word_t, a1, 0x8), AT(word_t, a1, 0x4), (a3 + 0x10));
    Segment_ClosestPoint_004DA250(a2, AT(word_t, a1, 0x0), AT(word_t, a1, 0x8), (a3 + 0x20));
}

// @fn 0x004DB020 eax(ecx,s0)
extern "C" word_t ColLineList_t_GetLine_004DB020(ColLineList_t* self, word_t a1)
{
    return ((word_t)self->lines) + ((a1 + (a1 * 8)) * 8);
}

// @fn 0x004DB040 void()
extern "C" void IncLineContactCount_004DB040()
{
    AT(word_t, g_LineContactCount_0070513C, 0) = (AT(word_t, g_LineContactCount_0070513C, 0) + 1);
}

// @fn 0x004DB640 eax(ecx,s0)
extern "C" word_t ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, word_t a1)
{
    return ((word_t)self->spheres) + ((a1 + (a1 * 4)) * 8);
}

// @fn 0x004DE9F0 eax(ecx)
extern "C" void* ColTriangle_t_Constructor_004DE9F0(ColTriangle_t* self)
{
    self->v0 = nullptr;
    self->v1 = nullptr;
    self->v2 = nullptr;
    self->dominantAxis = (uint8_t)((uint8_t)0);
    self->planeD = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    return self;
}

// @fn 0x004DEB00 eax(ecx)
extern "C" word_t ColResult_t_GetWorldTriangle_004DEB00(ColResult_t* self)
{
    return AT(word_t, ((uint8_t*)self->worldSector), 0x40) + (((word_t)self->triangleIndex) * 8);
}

// @fn 0x004DEB10 eax(ecx)
extern "C" void* ColResult_t_Constructor_004DEB10(ColResult_t* self)
{
    AT(float, self, 0x0) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    float v1 = AT(float, g_0063BC60, 0);
    self->queryShape = nullptr;
    self->distance = v1;
    self->queryShapeType = 0;
    self->hitShape = nullptr;
    self->hitShapeType = 0;
    self->entity = nullptr;
    self->hitKind = 0;
    self->noResponse = 0;
    self->triangleIndex = -1;
    self->blocked = 0;
    AT(uint8_t, self, 0x4C) = (uint8_t)0;
    self->worldAtomic = nullptr;
    return self;
}

// @fn 0x004DEC20 void(ecx)
extern "C" void ColResult_t_SetBlocked_004DEC20(ColResult_t* self)
{
    self->entity = nullptr;
    self->hitKind = 10;
    self->worldSector = nullptr;
    self->triangleIndex = -1;
    self->worldAtomic = nullptr;
    self->blocked = 1;
}

// @fn 0x004DEF00 eax(ecx)
extern "C" void* ColCylinder_t_Constructor_004DEF00(ColCylinder_t* self)
{
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x60) = 0.0f;
    AT(float, self, 0x5C) = 0.0f;
    AT(float, self, 0x58) = 0.0f;
    AT(float, self, 0x54) = 0.0f;
    self->boundRadius = 0.0f;
    self->boundRadiusSq = 0.0f;
    AT(float, self, 0x48) = 0.0f;
    AT(float, self, 0x44) = 0.0f;
    AT(float, self, 0x40) = 0.0f;
    AT(float, self, 0x3C) = 0.0f;
    AT(float, self, 0x60) = 0.0f;
    AT(float, self, 0x5C) = 0.0f;
    AT(float, self, 0x58) = 0.0f;
    AT(float, self, 0x54) = 0.0f;
    AT(float, self, 0x0) = 0.0f;
    AT(float, self, 0x4) = 1.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    return self;
}

// @fn 0x004E8A80 eax(ecx,s0)
extern "C" void* CopyBounds_004E8A80(void* self, uint8_t* a1)
{
    AT(float, self, 0x0) = AT(float, a1, 0x0);
    AT(float, self, 0x4) = AT(float, (a1 + 0x3C), -0x38);
    AT(float, self, 0x8) = AT(float, (a1 + 0x3C), -0x34);
    AT(float, self, 0xC) = AT(float, (a1 + 0x3C), -0x30);
    AT(float, self, 0x10) = AT(float, (a1 + 0x3C), -0x2C);
    AT(float, self, 0x14) = AT(float, (a1 + 0x3C), -0x28);
    AT(float, self, 0x18) = AT(float, (a1 + 0x3C), -0x24);
    AT(float, self, 0x1C) = AT(float, (a1 + 0x3C), -0x20);
    AT(float, self, 0x20) = AT(float, (a1 + 0x3C), -0x1C);
    AT(float, self, 0x24) = AT(float, (a1 + 0x3C), -0x18);
    AT(float, self, 0x28) = AT(float, (a1 + 0x3C), -0x14);
    AT(float, self, 0x2C) = AT(float, (a1 + 0x3C), -0x10);
    AT(float, self, 0x30) = AT(float, (a1 + 0x3C), -0xC);
    AT(float, self, 0x34) = AT(float, (a1 + 0x3C), -0x8);
    AT(float, self, 0x38) = AT(float, (a1 + 0x3C), -0x4);
    CSphere_t_operatorAssign_004A17C0(((uint8_t*)self + 0x3C), (a1 + 0x3C));
    return self;
}

// @fn 0x004F60E0 void()
extern "C" void ResetScratchCollisionHit_004F60E0()
{
    AT(float, g_0070642C, 0) = 0.0f;
    AT(word_t, g_00706444, 0) = 0;
    AT(float, g_00706428, 0) = 0.0f;
    AT(word_t, g_0070644C, 0) = 0;
    AT(float, g_00706424, 0) = 0.0f;
    AT(word_t, g_00706454, 0) = 0;
    AT(float, g_ScratchResultA_00706420, 0) = 0.0f;
    AT(word_t, g_00706448, 0) = 0;
    AT(float, g_0070643C, 0) = 0.0f;
    AT(word_t, g_00706450, 0) = 0;
    AT(float, g_00706438, 0) = 0.0f;
    AT(word_t, g_00706458, 0) = 0;
    AT(float, g_00706434, 0) = 0.0f;
    AT(word_t, g_0070645C, 0) = 0;
    AT(float, g_00706430, 0) = 0.0f;
    AT(word_t, g_00706460, 0) = 0;
    float v1 = AT(float, g_0063BC60, 0);
    AT(word_t, g_00706464, 0) = -1;
    AT(float, g_00706440, 0) = v1;
    AT(word_t, g_00706470, 0) = 0;
    AT(word_t, g_00706468, 0) = 0;
}

// @fn 0x005180F0 void(ecx,s0)
extern "C" void CObstacleProbe_t_SetPed_005180F0(CObstacleProbe_t* self, word_t a1)
{
    self->ped = (CPed*)(a1);
}

// @fn 0x005182B0 void(ecx,s0)
extern "C" void CObstacleProbe_t_SetHit_005182B0(CObstacleProbe_t* self, word_t a1)
{
    CopyStruct54_004945B0(((uint8_t*)self + 0x124), a1);
    self->hit = 1;
}

// @fn 0x005182D0 al(ecx)
extern "C" uint8_t Sub_005182D0(CObstacleProbe_t* self)
{
    return (uint8_t)self->climbingOn;
}

// @fn 0x005BC540 st0(ecx)
extern "C" float Sub_005BC540(MaterialType_t* self)
{
    return AT(float, (g_0066A240 + ((int32_t)(int16_t)(AT(uint16_t, self, 0x0)) * 8)), 0x0);
}

// @fn 0x005BC550 st0(ecx)
extern "C" float Sub_005BC550(MaterialType_t* self)
{
    return AT(float, (g_0066A244 + ((int32_t)(int16_t)(AT(uint16_t, self, 0x0)) * 8)), 0x0);
}

// @fn 0x005BC560 st0(ecx)
extern "C" float Sub_005BC560(MaterialType_t* self)
{
    return AT(float, (g_0066A468 + ((int32_t)(int16_t)(AT(uint16_t, self, 0x0)) * 4)), 0x0);
}

// @fn 0x005BC570 al(ecx)
extern "C" uint8_t Sub_005BC570(MaterialType_t* self)
{
    return AT(uint8_t, (g_0066A698 + (int32_t)(int16_t)(AT(uint16_t, self, 0x0))), 0x0);
}

// @fn 0x005BC580 al(ecx)
extern "C" uint8_t Sub_005BC580(MaterialType_t* self)
{
    return AT(uint8_t, (g_0066A8D0 + (int32_t)(int16_t)(AT(uint16_t, self, 0x0))), 0x0);
}

// @fn 0x005BC590 al(ecx)
extern "C" uint8_t Sub_005BC590(MaterialType_t* self)
{
    return AT(uint8_t, (g_0066A918 + (int32_t)(int16_t)(AT(uint16_t, self, 0x0))), 0x0);
}

// @fn 0x005BC5A0 al(ecx)
extern "C" uint8_t MaterialType_t_ReceivesShadow_005BC5A0(MaterialType_t* self)
{
    return AT(uint8_t, (g_0066A960 + (int32_t)(int16_t)(AT(uint16_t, self, 0x0))), 0x0);
}

// @fn 0x005BC5B0 st0(ecx)
extern "C" float Sub_005BC5B0(MaterialType_t* self)
{
    return AT(float, (g_0066A6E0 + ((int32_t)(int16_t)(AT(uint16_t, self, 0x0)) * 4)), 0x0);
}

// @fn 0x005BC5C0 eax(ecx)
extern "C" word_t Sub_005BC5C0(MaterialType_t* self)
{
    return AT(word_t, (g_0066A9A8 + ((int32_t)(int16_t)(AT(uint16_t, self, 0x0)) * 4)), 0x0);
}

// @fn 0x005BC5D0 eax(ecx)
extern "C" word_t Sub_005BC5D0(MaterialType_t* self)
{
    return AT(word_t, (g_0066AAC0 + ((int32_t)(int16_t)(AT(uint16_t, self, 0x0)) * 4)), 0x0);
}

// @fn 0x005BC5E0 st0(ecx)
extern "C" float Sub_005BC5E0(MaterialType_t* self)
{
    return AT(float, (g_0066A580 + ((int32_t)(int16_t)(AT(uint16_t, self, 0x0)) * 4)), 0x0);
}

// @fn 0x005BC750 void(ecx,s0:w)
extern "C" void MaterialManager_t_InitId_005BC750(MaterialManager_t* self, uint16_t a1)
{
    AT(uint16_t, ((uint8_t*)self + ((int32_t)(int16_t)((uint16_t)((uint16_t)a1)) * 2)), 0x0) = (uint16_t)((uint16_t)a1);
}

// @fn 0x005BC7D0 eax(s0:w)
extern "C" word_t MaterialManager_t_GetNameById_005BC7D0(uint16_t a1)
{
    return AT(word_t, (g_006D2B2C + ((int32_t)(int16_t)((uint16_t)a1) * 4)), 0x0);
}

// @fn 0x005D11D0 eax(ecx)
extern "C" void* MaterialMapper_Construct_005D11D0(MaterialMapper* self)
{
    self->vtable = (void**)vt_MaterialMapper_0066BCE4;
    self->world = nullptr;
    self->table = nullptr;
    self->count = (int16_t)((uint16_t)0);
    self->current = (int16_t)((uint16_t)0);
    self->numUnmapped = (int16_t)((uint16_t)0);
    return self;
}

// @fn 0x005D1210 ax(ecx,s0)
extern "C" uint16_t MaterialMapper_GetMaterial_005D1210(MaterialMapper* self, word_t a1)
{
    return AT(uint16_t, (((uint8_t*)self->table) + (a1 * 2)), 0x0);
}

// @fn 0x005D12C0 void(s0,s1)
extern "C" void MaterialMapper_CountMaterialCB_005D12C0(word_t a1, uint8_t* a2)
{
    AT(uint16_t, a2, 0xC) = (AT(uint16_t, a2, 0xC) + 1);
}

// @fn 0x005D12D0 al(s0,s1)
extern "C" uint8_t MaterialMapper_MapMaterialCB_005D12D0(word_t a1, uint8_t* a2)
{
    MaterialMapper_MapMaterial_005D1220(a2, a1);
    return 1;
}

// @fn 0x005D12F0 void(ecx)
extern "C" void MaterialMapper_Destruct_005D12F0(MaterialMapper* self)
{
    self->vtable = (void**)vt_MaterialMapper_0066BCE4;
    MaterialMapper_FreeTable_005D11F0(self);
}

// @fn 0x0060ED70 al(s0,s1,s2)
extern "C" uint8_t LineSector_Callback_0060ED70(word_t a1, uint8_t* a2, uint8_t* a3)
{
    AT(uint8_t*, a3, 0x4) = a2;
    return WorldSector_t_ForAllTrianglesOnLine_005CFB90(a2, a1, (word_t)&LineTriangleRange_Callback_0060EC20, a3);
}

// @fn 0x00632560 eax()
extern "C" word_t StaticInit_6DDD50_00632560()
{
    ColLine_t_ColLine_t_00414A60(g_006DDD50);
    word_t v2 = (word_t)atexit(StaticDtorGraphScratchColLine_00635770);
    return v2;
}

// @fn 0x00635730 void()
extern "C" void Sub_00635730() {}

// @fn 0x00635B80 void()
extern "C" void Sub_00635B80() {}

// @fn 0x00635B90 void()
extern "C" void Sub_00635B90() {}

// @fn 0x00635BA0 void()
extern "C" void Sub_00635BA0() {}

// @fn 0x00635BE0 void()
extern "C" void StaticDtorLineHitTriangle_00635BE0() {}

// @fn 0x00635BF0 void()
extern "C" void Sub_00635BF0() {}

// @fn 0x00635C00 void()
extern "C" void Sub_00635C00() {}

// @fn 0x00635C10 void()
extern "C" void StaticDtorSphereHitTriangle_00635C10() {}

// @fn 0x00635C20 void()
extern "C" void Sub_00635C20() {}

// @fn 0x00635C30 void()
extern "C" void Sub_00635C30() {}

// @fn 0x00635C40 void()
extern "C" void Sub_00635C40() {}

// @fn 0x00635C50 void()
extern "C" void Sub_00635C50() {}

// @fn 0x00635C60 void()
extern "C" void StaticDtorAveragedSphereResult_00635C60() {}
