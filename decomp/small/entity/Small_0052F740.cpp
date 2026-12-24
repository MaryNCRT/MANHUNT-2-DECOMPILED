// Small straight-line functions of the entity code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CMover.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/HeliDetector_t.h"
#include "mh2/classes/HeliPoint_t.h"
#include "mh2/classes/HeliSearchlight_t.h"
#include "mh2/classes/SearchLight_t.h"
#include "mh2/classes/neo_CHelicopter.h"

extern "C" {
word_t PtrList_t_PushFront_00556F10(void*, word_t);
word_t CEntity_Update_004E8890(void*);
void String_t_Dtor_005FDB40(void*);
void HeliSearchlight_t_Release_00537230(void*);
void CEntity_Destructor_004E79A0(void*);
void CEntity_PreUpdate_004E4B20(void*);
word_t CHelicopter_UpdateAll_0053A3E0(void*);
void CEntityLight_SetConeAngle_0052D100(void*, float);
void CEntityLight_SetRadius_0052D0E0(void*, float);
void CTypeData_Constructor_004ED3A0(void*, word_t);
void StaticDtorTypeData_759178_00635F50();
void StaticDtorTypeData_77B4E0_00636CC0();
void Sub_00636CD0();
void NullStub_004E1150();
void PtrList_t_Clear_00605A80(void*);
void StringHashMap_t_Dtor_005F96D0(void*);
extern uint8_t g_0063CE68[];
extern uint8_t vt_neo_CHelicopter_00661B34[];
extern uint8_t g_0069FE2C[];
extern uint8_t g_0069FE2D[];
extern uint8_t g_0069FE2E[];
extern uint8_t g_TextureAnims_0075758C[];
extern uint8_t g_Leader3Name_0075759C[];
extern uint8_t g_EntitySoundData_007575C4[];
extern uint8_t g_Leader1Name_007575D4[];
extern uint8_t g_RemovedEntities_007575DC[];
extern uint8_t g_StaticEntities_007575EC[];
extern uint8_t g_Leader2Name_007575FC[];
extern uint8_t g_TypeDataList_00757604[];
extern uint8_t g_DynamicEntities_00757624[];
extern uint8_t g_PathBuffer_00758638[];
extern uint8_t g_Collectables_00758640[];
extern uint8_t g_CollisionArchetypes_00758650[];
extern uint8_t g_Leader4Name_00758660[];
extern uint8_t g_00759178[];
extern uint8_t g_PlayerSpottedByHeli_00759318[];
extern uint8_t g_HeliPaths_00759420[];
extern uint8_t g_0077B4E0[];
extern uint8_t g_SearchLights_00796E88[];
}
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x004E8890 eax(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x00537230 void(ecx)
// @abi 0x004E79A0 eax(ecx)
// @abi 0x004E4B20 eax(ecx)
// @abi 0x0053A3E0 eax(ecx)
// @abi 0x0052D100 void(ecx,s0)
// @abi 0x0052D0E0 void(ecx,s0)
// @abi 0x004ED3A0 eax(ecx,s0)
// @abi 0x00635F50 eax()
// @abi 0x00636CC0 eax()
// @abi 0x00636CD0 eax()
// @abi 0x004E1150 void()
// @abi 0x00605A80 void(ecx)
// @abi 0x005F96D0 void(ecx)

// @fn 0x0052F740 eax(ecx,s0)
extern "C" word_t CMover_AddPassenger_0052F740(CMover* self, word_t a1)
{
    return PtrList_t_PushFront_00556F10(((uint8_t*)self + 0x204), a1);
}

// @fn 0x00533A30 eax(ecx)
extern "C" word_t CUseable_GetUseType_00533A30(CUseable* self)
{
    return AT(word_t, ((uint8_t*)self->typeData), 0x17C);
}

// @fn 0x00537260 void(ecx,s0,s1:b)
extern "C" void HeliSearchlight_t_SetTargetPosition_00537260(HeliSearchlight_t* self, uint8_t* a1, uint8_t a2)
{
    self->mode = (int32_t)(((((uint8_t)a2 != (uint8_t)0) + ((uint8_t)a2 != (uint8_t)0)) + 1));
    AT(float, self, 0x8) = AT(float, a1, 0x0);
    AT(float, self, 0xC) = AT(float, a1, 0x4);
    AT(float, self, 0x10) = AT(float, a1, 0x8);
    AT(float, self, 0x14) = AT(float, a1, 0xC);
    self->changed = 1;
}

// @fn 0x005373F0 eax(ecx)
extern "C" void* HeliDetector_t_ClearDetector_005373F0(HeliDetector_t* self)
{
    self->tolerance = 0.0f;
    self->target = nullptr;
    self->enabled = 0;
    return self;
}

// @fn 0x00537410 eax(ecx,s0,s1,s2)
extern "C" void* HeliDetector_t_SetDetector_00537410(HeliDetector_t* self, word_t a1, float a2, word_t a3)
{
    self->tolerance = a2;
    self->target = (void*)(a1);
    self->enabled = (bool)((uint8_t)(a3 != 0));
    return self;
}

// @fn 0x00537430 void(ecx,s0)
extern "C" void CHelicopter_SetHeading_00537430(neo_CHelicopter* self, float a1)
{
    self->heading = ((a1 * 3.1415927410125732f) / 180.0f);
}

// @fn 0x00537490 al()
extern "C" uint8_t IsPlayerSpotted_00537490()
{
    return AT(uint8_t, g_PlayerSpottedByHeli_00759318, 0);
}

// @fn 0x005377E0 eax(ecx)
extern "C" word_t CHelicopter_Update_005377E0(neo_CHelicopter* self)
{
    word_t v1 = CEntity_Update_004E8890(self);
    float v2 = AT(float, g_0063CE68, 0);
    AT(float, self, 0xDC) = v2;
    AT(float, self, 0xD8) = v2;
    AT(float, self, 0xD4) = v2;
    return v1;
}

// @fn 0x00537820 void(ecx,s0,s1:b,s2:b)
extern "C" void CHelicopter_FlyTo_00537820(neo_CHelicopter* self, uint8_t* a1, uint8_t a2, uint8_t a3)
{
    AT(float, self, 0x26C) = AT(float, a1, 0x0);
    AT(float, ((uint8_t*)self + 0x15B4), -0x1344) = AT(float, a1, 0x4);
    AT(float, ((uint8_t*)self + 0x15B4), -0x1340) = AT(float, a1, 0x8);
    AT(float, ((uint8_t*)self + 0x15B4), -0x133C) = AT(float, a1, 0xC);
    AT(uint8_t, ((uint8_t*)self + 0x15B4), -0x12E4) = 1;
    AT(uint8_t, ((uint8_t*)self + 0x15B4), -0x12E1) = (uint8_t)((uint8_t)a2);
    AT(uint8_t, ((uint8_t*)self + 0x15B4), -0x12E0) = (uint8_t)((uint8_t)a3);
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x15B4));
}

// @fn 0x00537950 void(s0:b,s1:b,s2:b)
extern "C" void SetLightColour_00537950(uint8_t a1, uint8_t a2, uint8_t a3)
{
    AT(uint8_t, g_0069FE2C, 0) = (uint8_t)((uint8_t)a1);
    AT(uint8_t, g_0069FE2D, 0) = (uint8_t)((uint8_t)a2);
    AT(uint8_t, g_0069FE2E, 0) = (uint8_t)((uint8_t)a3);
}

// @fn 0x00537970 st0(ecx)
extern "C" float CHelicopter_GetMaxSpeed_00537970(neo_CHelicopter* self)
{
    return (float)(self->speedSetting * 10.0f);
}

// @fn 0x00537A50 eax(ecx,s0,s1,s2,s3:b)
extern "C" void* HeliPoint_t_HeliPoint_t_00537A50(HeliPoint_t* self, float a1, float a2, float a3, uint8_t a4)
{
    AT(float, self, 0x0) = a1;
    self->flags = (uint8_t)((uint8_t)((uint8_t)a4));
    AT(float, self, 0x4) = a2;
    AT(float, self, 0x8) = a3;
    AT(float, self, 0xC) = 0.0f;
    return self;
}

// @fn 0x005386B0 void(ecx)
extern "C" void Sub_005386B0(neo_CHelicopter* self)
{
    self->vtable = (void**)vt_neo_CHelicopter_00661B34;
    AT(uint8_t, g_PlayerSpottedByHeli_00759318, 0) = 0;
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x15BC));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x15B4));
    HeliSearchlight_t_Release_00537230(((uint8_t*)self + 0x1C4));
    CEntity_Destructor_004E79A0(self);
}

// @fn 0x00539AB0 eax(ecx)
extern "C" void* Sub_00539AB0(void* self)
{
    AT(uint8_t, self, 0x0) = 0;
    AT(word_t, self, 0x4) = 0;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x44) = 0.0f;
    AT(float, self, 0x40) = 0.0f;
    AT(float, self, 0x3C) = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    AT(float, self, 0x30) = 0.0f;
    AT(float, self, 0x34) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x44) = 0.0f;
    AT(float, self, 0x40) = 0.0f;
    AT(float, self, 0x3C) = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    return self;
}

// @fn 0x0053A430 eax(ecx)
extern "C" word_t CHelicopter_PreUpdate_0053A430(neo_CHelicopter* self)
{
    CEntity_PreUpdate_004E4B20(self);
    return CHelicopter_UpdateAll_0053A3E0(self);
}

// @fn 0x005DA110 al(ecx,s0,s1,s2)
extern "C" uint8_t Sub_005DA110(void* self, float a1, float a2, float a3)
{
    AT(float, self, 0x214) = a1;
    AT(float, self, 0x218) = a2;
    AT(float, self, 0x21C) = a3;
    return 1;
}

// @fn 0x005DA140 al(ecx,s0)
extern "C" uint8_t SetLightConeAngle_005DA140(void* self, float a1)
{
    CEntityLight_SetConeAngle_0052D100(AT(uint8_t*, self, 0x204), a1);
    return 1;
}

// @fn 0x005DA160 al(ecx,s0)
extern "C" uint8_t SetLightRadius_005DA160(void* self, float a1)
{
    CEntityLight_SetRadius_0052D0E0(AT(uint8_t*, self, 0x204), a1);
    return 1;
}

// @fn 0x005F8FB0 void(ecx,s0)
extern "C" void SearchLight_t_SetTurnTime_005F8FB0(SearchLight_t* self, float a1)
{
    self->turnTime = a1;
}

// @fn 0x00633560 eax()
extern "C" word_t StaticInit_759178_00633560()
{
    CTypeData_Constructor_004ED3A0(g_00759178, 1);
    word_t v2 = (word_t)atexit(StaticDtorTypeData_759178_00635F50);
    return v2;
}

// @fn 0x00634BD0 eax()
extern "C" word_t StaticInitTypeData_77B4E0_00634BD0()
{
    CTypeData_Constructor_004ED3A0(g_0077B4E0, 1);
    word_t v2 = (word_t)atexit(StaticDtorTypeData_77B4E0_00636CC0);
    return v2;
}

// @fn 0x00634BF0 eax()
extern "C" word_t Sub_00634BF0()
{
    word_t v1 = (word_t)atexit(Sub_00636CD0);
    return v1;
}

// @fn 0x00635AA0 void()
extern "C" void StaticDtorGlobalModelSet_00635AA0()
{
    NullStub_004E1150();
}

// @fn 0x00635AC0 void()
extern "C" void Sub_00635AC0() {}

// @fn 0x00635D20 void()
extern "C" void StaticDtorLeader1Name_00635D20()
{
    String_t_Dtor_005FDB40(g_Leader1Name_007575D4);
}

// @fn 0x00635D30 void()
extern "C" void StaticDtorLeader2Name_00635D30()
{
    String_t_Dtor_005FDB40(g_Leader2Name_007575FC);
}

// @fn 0x00635D40 void()
extern "C" void StaticDtorLeader3Name_00635D40()
{
    String_t_Dtor_005FDB40(g_Leader3Name_0075759C);
}

// @fn 0x00635D50 void()
extern "C" void StaticDtorLeader4Name_00635D50()
{
    String_t_Dtor_005FDB40(g_Leader4Name_00758660);
}

// @fn 0x00635D60 void()
extern "C" void StaticDtorEntityLineBuffer_00635D60()
{
    String_t_Dtor_005FDB40(g_PathBuffer_00758638);
}

// @fn 0x00635D70 void()
extern "C" void StaticDtorLevelModelSet_00635D70()
{
    NullStub_004E1150();
}

// @fn 0x00635D80 void()
extern "C" void StaticDtorPlayerModelSet_00635D80()
{
    NullStub_004E1150();
}

// @fn 0x00635D90 void()
extern "C" void StaticDtorEntityTypeDataList_00635D90()
{
    PtrList_t_Clear_00605A80(g_TypeDataList_00757604);
}

// @fn 0x00635DB0 void()
extern "C" void StaticDtorTextureAnimList_00635DB0()
{
    PtrList_t_Clear_00605A80(g_TextureAnims_0075758C);
}

// @fn 0x00635DC0 void()
extern "C" void StaticDtorCollisionArchetypeList_00635DC0()
{
    PtrList_t_Clear_00605A80(g_CollisionArchetypes_00758650);
}

// @fn 0x00635DD0 void()
extern "C" void StaticDtorDynamicEntityList_00635DD0()
{
    PtrList_t_Clear_00605A80(g_DynamicEntities_00757624);
}

// @fn 0x00635DE0 void()
extern "C" void StaticDtorStaticEntityList_00635DE0()
{
    PtrList_t_Clear_00605A80(g_StaticEntities_007575EC);
}

// @fn 0x00635DF0 void()
extern "C" void StaticDtorRemovedEntityList_00635DF0()
{
    PtrList_t_Clear_00605A80(g_RemovedEntities_007575DC);
}

// @fn 0x00635E00 void()
extern "C" void StaticDtorCollectableEntityList_00635E00()
{
    PtrList_t_Clear_00605A80(g_Collectables_00758640);
}

// @fn 0x00635E10 void()
extern "C" void StaticDtorEntitySoundDataList_00635E10()
{
    PtrList_t_Clear_00605A80(g_EntitySoundData_007575C4);
}

// @fn 0x00635F80 void()
extern "C" void StaticDtorHeliPathMap_00635F80()
{
    StringHashMap_t_Dtor_005F96D0(g_HeliPaths_00759420);
}

// @fn 0x00637260 void()
extern "C" void StaticDtorSearchLightMap_00637260()
{
    StringHashMap_t_Dtor_005F96D0(g_SearchLights_00796E88);
}
