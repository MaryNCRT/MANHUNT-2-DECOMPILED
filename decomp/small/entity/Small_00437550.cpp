// Small straight-line functions of the entity code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CConveyor.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLightTypeData.h"
#include "mh2/classes/CEntitySoundData.h"
#include "mh2/classes/CLeaderTypeData.h"
#include "mh2/classes/CLift.h"
#include "mh2/classes/CMover.h"
#include "mh2/classes/COddEntity.h"
#include "mh2/classes/CPedSoundData.h"
#include "mh2/classes/CShotEntity.h"
#include "mh2/classes/CShotEntityTypeData.h"
#include "mh2/classes/CSlideDoor.h"
#include "mh2/classes/CSlideDoorTypeData.h"
#include "mh2/classes/CSwitch.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/TextureAnimLink_t.h"

extern "C" {
void CTypeData_Constructor_004ED3A0(void*, word_t);
void CHunterTypeData_Ctor_004F5990(void*, word_t);
void String_t_Dtor_005FDB40(void*);
void CUseableTypeData_Destructor_004DFCF0(void*);
void CEntity_Constructor_004E6750(void*, word_t);
void CStrId_t_SetString_005FDD60(void*, word_t);
word_t PtrList_t_PushFront_00556F10(void*, void*);
void Mem_Free_00580EF0(word_t);
void CEntity_Destructor_004E79A0(void*);
void COddEntity_EnsureEffect_004ED230(void*);
void JitterEffect_t_Update_005F7EA0(void*);
word_t CEntity_Update_004E8890(void*);
void String_t_String_t_005FDE50(void*, word_t);
void String_t_String_t_005FDA60(void*);
void LoadModel_004135C0(void*, word_t);
word_t CTypeData_LoadModels_004F2A70(void*);
void CEntity_PlaceInWorld_004E8350(void*, word_t);
void CEntity_LeaveSector_004E7940(void*, word_t);
void Grid_Remove_004E74C0(void*);
void CEntity_RemoveFromLists_004E6210(void*);
void CEntity_SetDynamic_004E60D0(void*);
word_t CEntity_PreUpdate_004E4B20(void*);
void PtrList_t_Clear_00605A80(void*);
void CEntity_SetRotation_004E35F0(void*, word_t, word_t);
void Matrix_Assign_0057E6F0(void*, void*);
void CUseable_CUseable_00535980(void*, word_t);
void CUseable_Dtor_005351D0(void*);
word_t Quat_SetFromMatrix_0057F770(void*, void*);
void CTrigger_FreeLists_00533060(void*);
void CTrigger_AllocLists_00531540(void*);
extern uint8_t g_0063E5C0[];
extern uint8_t vt_CEntityLightTypeData_0065B95C[];
extern uint8_t vt_CSlideDoorTypeData_0065B974[];
extern uint8_t vt_CShotEntityTypeData_0065B98C[];
extern uint8_t vt_CLeaderTypeData_0065BBF0[];
extern uint8_t vt_CShotEntity_0065BC2C[];
extern uint8_t vt_COddEntity_0065C374[];
extern uint8_t vt_CEntitySoundData_0065C400[];
extern uint8_t vt_CPedSoundData_0065D89C[];
extern uint8_t vt_CConveyor_00660DB4[];
extern uint8_t vt_CLift_006611EC[];
extern uint8_t vt_CMover_00661274[];
extern uint8_t vt_CSwitch_00661374[];
extern uint8_t vt_CTrigger_00661414[];
extern uint8_t g_EntityRemovalEnabled_00757548[];
extern uint8_t g_AttackAnimMap_00757550[];
extern uint8_t g_Collectables_00758640[];
}
// @abi 0x004ED3A0 eax(ecx,s0)
// @abi 0x004F5990 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x004DFCF0 void(ecx)
// @abi 0x004E6750 eax(ecx,s0)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x004E79A0 eax(ecx)
// @abi 0x004ED230 void(ecx)
// @abi 0x005F7EA0 void(ecx)
// @abi 0x004E8890 eax(ecx)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x004135C0 void(s0,s1)
// @abi 0x004F2A70 eax(ecx)
// @abi 0x004E8350 eax(ecx,s0)
// @abi 0x004E7940 eax(ecx,s0)
// @abi 0x004E74C0 void(s0)
// @abi 0x004E6210 void(ecx)
// @abi 0x004E60D0 void(ecx)
// @abi 0x004E4B20 eax(ecx)
// @abi 0x00605A80 void(ecx)
// @abi 0x004E35F0 eax(ecx,s0,s1)
// @abi 0x0057E6F0 void(ecx,s0)
// @abi 0x00535980 eax(ecx,s0)
// @abi 0x005351D0 void(ecx)
// @abi 0x0057F770 eax(ecx,s0)
// @abi 0x00533060 eax(ecx)
// @abi 0x00531540 eax(ecx)

// @fn 0x00437550 void(ecx,s0)
extern "C" void CCharacter_SetLookAtPosition_00437550(CCharacter* self, uint8_t* a1)
{
    AT(word_t, self, 0xF7C) = (AT(word_t, self, 0xF7C) | 4);
    AT(float, self, 0xF68) = AT(float, a1, 0x0);
    AT(float, self, 0xF6C) = AT(float, a1, 0x4);
    AT(float, self, 0xF70) = AT(float, a1, 0x8);
    AT(float, self, 0xF74) = AT(float, a1, 0xC);
}

// @fn 0x004DFC00 eax(ecx)
extern "C" void* CEntityLightTypeData_Constructor_004DFC00(CEntityLightTypeData* self)
{
    CTypeData_Constructor_004ED3A0(self, 0x401);
    self->vtable = (void**)vt_CEntityLightTypeData_0065B95C;
    AT(float, self, 0x17C) = 0.0f;
    AT(float, self, 0x180) = 0.0f;
    AT(float, self, 0x184) = 0.0f;
    AT(float, self, 0x188) = 0.0f;
    AT(float, self, 0x18C) = 0.0f;
    AT(float, self, 0x190) = 0.0f;
    AT(float, self, 0x194) = 0.0f;
    AT(float, self, 0x198) = 0.0f;
    return self;
}

// @fn 0x004DFC50 eax(ecx)
extern "C" void* CSlideDoorTypeData_Constructor_004DFC50(CSlideDoorTypeData* self)
{
    CTypeData_Constructor_004ED3A0(self, 0x200001);
    self->openDistance = 1.0f;
    self->vtable = (void**)vt_CSlideDoorTypeData_0065B974;
    self->slideAxis = 0;
    return self;
}

// @fn 0x004DFD40 eax(ecx)
extern "C" void* CShotEntityTypeData_Constructor_004DFD40(CShotEntityTypeData* self)
{
    CTypeData_Constructor_004ED3A0(self, 0x8001);
    self->vtable = (void**)vt_CShotEntityTypeData_0065B98C;
    return self;
}

// @fn 0x004E05D0 eax(ecx,s0)
extern "C" void* CLeaderTypeData_Constructor_004E05D0(CLeaderTypeData* self, word_t a1)
{
    CHunterTypeData_Ctor_004F5990(self, a1);
    self->vtable = (void**)vt_CLeaderTypeData_0065BBF0;
    return self;
}

// @fn 0x004E07B0 void(ecx)
extern "C" void CCollectableTypeData_Destructor_004E07B0(CCollectableTypeData* self)
{
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x2E4));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x2B4));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x228));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x210));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x208));
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x1FC));
    CUseableTypeData_Destructor_004DFCF0(self);
}

// @fn 0x004E0870 eax(ecx,s0)
extern "C" void* CShotEntity_Constructor_004E0870(CShotEntity* self, word_t a1)
{
    CEntity_Constructor_004E6750(self, a1);
    self->vtable = (void**)vt_CShotEntity_0065BC2C;
    self->shot = nullptr;
    AT(word_t, self, 0x1BC) = 0;
    AT(float, self, 0x1CC) = 0.0f;
    AT(float, self, 0x1C8) = 0.0f;
    AT(float, self, 0x1C4) = 0.0f;
    AT(float, self, 0x1C0) = 0.0f;
    return self;
}

// @fn 0x004E08C0 void(ecx,s0)
extern "C" void CEntity_SetColData_004E08C0(CEntity* self, word_t a1)
{
    self->defaultColData = (CColData*)(a1);
    self->collisionObject = (void*)(a1);
}

// @fn 0x004E19C0 eax(ecx)
extern "C" word_t CEntity_IsEntityLight_004E19C0(CEntity* self)
{
    return (((word_t)self->classFlags) & 0x401) == 0x401;
}

// @fn 0x004E1D10 void(ecx,s0)
extern "C" void CEntity_SetName_004E1D10(CEntity* self, word_t a1)
{
    CStrId_t_SetString_005FDD60(((uint8_t*)self + 0xAC), a1);
}

// @fn 0x004E1DB0 eax(ecx)
extern "C" word_t CEntity_GetClassId_004E1DB0(CEntity* self)
{
    return AT(word_t, ((uint8_t*)self->typeData), 0x4);
}

// @fn 0x004E1DC0 eax(ecx)
extern "C" void* CEntity_GetTypeName_004E1DC0(CEntity* self)
{
    return ((uint8_t*)self->typeData) + 0xC;
}

// @fn 0x004E1DD0 void(ecx,s0)
extern "C" void CEntity_SetTypeData_004E1DD0(CEntity* self, uint8_t* a1)
{
    self->typeData = (void*)a1;
    self->classFlags = (uint32_t)(AT(word_t, a1, 0x4));
}

// @fn 0x004E2280 eax(ecx,s0)
extern "C" word_t CEntity_LockDamageState_004E2280(CEntity* self, word_t a1)
{
    self->flags = (uint32_t)((((word_t)self->flags) | 64));
    self->useLowDetail = a1;
    return 1;
}

// @fn 0x004E22C0 void(ecx,s0)
extern "C" void CEntity_SetNumLods_004E22C0(CEntity* self, word_t a1)
{
    self->numLods = a1;
}

// @fn 0x004E4D70 void(ecx)
extern "C" void CEntity_AddToCollectableList_004E4D70(CEntity* self)
{
    word_t v1 = PtrList_t_PushFront_00556F10(g_Collectables_00758640, self);
    self->flags = (uint32_t)((((word_t)self->flags) | 0x8000000));
    self->listNode = (void*)(v1);
}

// @fn 0x004E9070 eax()
extern "C" word_t Sub_004E9070()
{
    return AT(word_t, g_AttackAnimMap_00757550, 0);
}

// @fn 0x004E9090 al()
extern "C" uint8_t IsEntityRemovalEnabled_004E9090()
{
    return AT(uint8_t, g_EntityRemovalEnabled_00757548, 0);
}

// @fn 0x004E90A0 st0(s0)
extern "C" float Stream_ReadFloat_004E90A0(uint8_t* a1)
{
    uint8_t* v1 = AT(uint8_t*, a1, 0x0);
    float v2 = AT(float, v1, 0x0);
    AT(uint8_t*, a1, 0x0) = (v1 + 0x4);
    return v2;
}

// @fn 0x004E90C0 eax(s0)
extern "C" word_t Stream_ReadInt_004E90C0(uint8_t* a1)
{
    uint8_t* v1 = AT(uint8_t*, a1, 0x0);
    word_t v2 = AT(word_t, v1, 0x0);
    AT(uint8_t*, a1, 0x0) = (v1 + 0x4);
    return v2;
}

// @fn 0x004ED1E0 eax(ecx,s0)
extern "C" void* COddEntity_Constructor_004ED1E0(COddEntity* self, word_t a1)
{
    CEntity_Constructor_004E6750(self, a1);
    self->vtable = (void**)vt_COddEntity_0065C374;
    self->renderEffect = nullptr;
    return self;
}

// @fn 0x004ED210 void(ecx)
extern "C" void COddEntity_Destructor_004ED210(COddEntity* self)
{
    word_t v1 = ((word_t)self->renderEffect);
    self->vtable = (void**)vt_COddEntity_0065C374;
    Mem_Free_00580EF0(v1);
    CEntity_Destructor_004E79A0(self);
}

// @fn 0x004ED290 void(ecx)
extern "C" void COddEntity_PreRender_004ED290(COddEntity* self)
{
    COddEntity_EnsureEffect_004ED230(self);
    JitterEffect_t_Update_005F7EA0(((uint8_t*)self->renderEffect));
}

// @fn 0x004ED2B0 eax(ecx)
extern "C" word_t COddEntity_Update_004ED2B0(COddEntity* self)
{
    COddEntity_EnsureEffect_004ED230(self);
    JitterEffect_t_Update_005F7EA0(((uint8_t*)self->renderEffect));
    return CEntity_Update_004E8890(self);
}

// @fn 0x004ED330 al(s0)
extern "C" uint8_t CEntitySoundData_ParseField_004ED330(word_t a1)
{
    return 1;
}

// @fn 0x004ED370 eax(ecx,s0,s1,s2)
extern "C" void* TextureAnimLink_t_Constructor_004ED370(TextureAnimLink_t* self, word_t a1, word_t a2, word_t a3)
{
    self->next = (TextureAnimLink_t*)(a3);
    String_t_String_t_005FDE50(((uint8_t*)self + 0x4), a1);
    self->anim = (TextureAnim_t*)(a2);
    return self;
}

// @fn 0x004EEB70 eax(ecx,s0)
extern "C" word_t CTypeData_GetDamageLevel_004EEB70(CTypeData* self, word_t a1)
{
    return ((a1 << 4) + (word_t)self) + 100;
}

// @fn 0x004F26D0 eax(ecx,s0)
extern "C" void* CPedSoundData_Constructor_004F26D0(CPedSoundData* self, word_t a1)
{
    self->vtable = (void**)vt_CEntitySoundData_0065C400;
    self->classId = a1;
    String_t_String_t_005FDA60(((uint8_t*)self + 0x8));
    self->vtable = (void**)vt_CPedSoundData_0065D89C;
    return self;
}

// @fn 0x004F2700 void(ecx)
extern "C" void CEntitySoundData_Destructor_004F2700(CEntitySoundData* self)
{
    self->vtable = (void**)vt_CEntitySoundData_0065C400;
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x8));
}

// @fn 0x004F4400 eax(ecx)
extern "C" word_t CCollectableTypeData_LoadModels_004F4400(CCollectableTypeData* self)
{
    LoadModel_004135C0(((uint8_t*)self + 0x204), ((word_t)self->trapModel));
    LoadModel_004135C0(((uint8_t*)self + 0x2BC), ((word_t)self->holsterModel));
    return CTypeData_LoadModels_004F2A70(self);
}

// @fn 0x004F62E0 void(ecx)
extern "C" void CCharacter_ClearGroundContact_004F62E0(CCharacter* self)
{
    self->groundSector = nullptr;
    self->groundTriangle = -1;
    self->groundMesh = nullptr;
    *(uint8_t*)&self->onGroundMesh = (uint8_t)0;
}

// @fn 0x004F6300 eax(ecx)
extern "C" word_t Sub_004F6300(CCharacter* self)
{
    return AT(word_t, ((uint8_t*)self->physics), 0x88);
}

// @fn 0x004F6310 void(ecx,s0)
extern "C" void Sub_004F6310(CCharacter* self, word_t a1)
{
    CEntity_PlaceInWorld_004E8350(self, a1);
    AT(word_t, ((uint8_t*)self + 0x1DC), 0x0) = AT(word_t, self, 0xD4);
    AT(word_t, ((uint8_t*)self + 0x1DC), 0x4) = AT(word_t, ((uint8_t*)self + 0xD4), 0x4);
    word_t v5 = AT(word_t, ((uint8_t*)self + 0xD4), 0xC);
    AT(word_t, ((uint8_t*)self + 0x1DC), 0x8) = AT(word_t, ((uint8_t*)self + 0xD4), 0x8);
    AT(word_t, ((uint8_t*)self + 0x1DC), 0xC) = v5;
}

// @fn 0x004F6370 eax(ecx,s0)
extern "C" word_t Sub_004F6370(CCharacter* self, word_t a1)
{
    self->useLowDetail = a1;
    return 1;
}

// @fn 0x004E7980 void(ecx)
extern "C" void Sub_004E7980(CEntity* self)
{
    CEntity_LeaveSector_004E7940(self, 0);
    Grid_Remove_004E74C0(self);
    CEntity_RemoveFromLists_004E6210(self);
    self->flags = (uint32_t)((((word_t)self->flags) & -5));
}

// @fn 0x0052B440 eax(ecx,s0)
extern "C" void* CConveyor_CConveyor_0052B440(CConveyor* self, word_t a1)
{
    CEntity_Constructor_004E6750(self, a1);
    self->speed = AT(float, g_0063E5C0, 0);
    self->vtable = (void**)vt_CConveyor_00660DB4;
    self->state = 0;
    return self;
}

// @fn 0x0052B470 void(ecx)
extern "C" void Sub_0052B470(CConveyor* self)
{
    self->vtable = (void**)vt_CConveyor_00660DB4;
    CEntity_Destructor_004E79A0(self);
}

// @fn 0x0052B490 eax(ecx)
extern "C" word_t CConveyor_PreUpdate_0052B490(CConveyor* self)
{
    CEntity_SetDynamic_004E60D0(self);
    return CEntity_PreUpdate_004E4B20(self);
}

// @fn 0x0052B9E0 void(ecx)
extern "C" void CDoor_ResetAutoOpen_0052B9E0(CDoor* self)
{
    self->autoOpenPending = 0;
    self->autoOpenTime = 0.0f;
}

// @fn 0x0052BC70 st0(ecx)
extern "C" float CDoor_GetAngle_0052BC70(CDoor* self)
{
    return AT(float, ((uint8_t*)self->physics), 0xC8);
}

// @fn 0x0052BC80 st0(ecx)
extern "C" float CDoor_GetPrevAngle_0052BC80(CDoor* self)
{
    return self->previousAngle;
}

// @fn 0x0052BC90 void(ecx,s0)
extern "C" void CDoor_SetPrevAngle_0052BC90(CDoor* self, float a1)
{
    self->previousAngle = a1;
}

// @fn 0x0052BED0 void(ecx,s0)
extern "C" void CDoor_SetPhysicsTargetAngle_0052BED0(CDoor* self, float a1)
{
    uint8_t* v1 = ((uint8_t*)self->physics);
    AT(float, v1, 0x50) = a1;
    AT(word_t, v1, 0x54) = 1;
}

// @fn 0x0052BEF0 void(ecx)
extern "C" void CDoor_ClearPhysicsTargetAngle_0052BEF0(CDoor* self)
{
    uint8_t* v1 = ((uint8_t*)self->physics);
    AT(word_t, v1, 0x54) = 0;
    AT(word_t, v1, 0x3C) = 1;
}

// @fn 0x0052C0B0 eax(ecx)
extern "C" word_t CDoor_GetHotspot_0052C0B0(CDoor* self)
{
    return (word_t)self->hotspotPointer;
}

// @fn 0x0052C0C0 eax(ecx)
extern "C" void* CDoor_GetFocus_0052C0C0(CDoor* self)
{
    return (uint8_t*)self + 0x2A0;
}

// @fn 0x0052ED70 eax(ecx,s0)
extern "C" void* CLift_CLift_0052ED70(CLift* self, word_t a1)
{
    CEntity_Constructor_004E6750(self, a1);
    uint8_t* v3 = ((uint8_t*)self->clump);
    self->speed = AT(float, g_0063E5C0, 0);
    self->state = 0;
    self->moving = 0;
    self->vtable = (void**)vt_CLift_006611EC;
    self->baseHeight = AT(float, AT(uint8_t*, v3, 0x0), 0x74);
    return self;
}

// @fn 0x0052EDC0 void(ecx)
extern "C" void Sub_0052EDC0(CLift* self)
{
    self->vtable = (void**)vt_CLift_006611EC;
    CEntity_Destructor_004E79A0(self);
}

// @fn 0x0052FB00 void(ecx)
extern "C" void Sub_0052FB00(CMover* self)
{
    self->vtable = (void**)vt_CMover_00661274;
    PtrList_t_Clear_00605A80(((uint8_t*)self + 0x204));
    CEntity_Destructor_004E79A0(self);
}

// @fn 0x00530650 void(ecx)
extern "C" void CSlideDoor_ClearBlockFlags_00530650(CSlideDoor* self)
{
    *(uint8_t*)&self->blocked = (uint8_t)0;
    AT(uint8_t, self, 0x1BB) = (uint8_t)0;
    AT(uint8_t, self, 0x1BC) = (uint8_t)0;
}

// @fn 0x00530670 void(ecx,s0,s1)
extern "C" void CSlideDoor_SetMatrix_00530670(CSlideDoor* self, word_t a1, word_t a2)
{
    CEntity_SetRotation_004E35F0(self, a1, a2);
    Matrix_Assign_0057E6F0(((uint8_t*)self->initialMatrix), (AT(uint8_t*, ((uint8_t*)self->clump), 0x0) + 0x40));
    uint8_t* v7 = AT(uint8_t*, ((uint8_t*)self->clump), 0x0);
    AT(float, self, 0x1C0) = AT(float, v7, 0x70);
    AT(float, self, 0x1C4) = AT(float, (v7 + 0x70), 0x4);
    AT(float, self, 0x1C8) = AT(float, (v7 + 0x70), 0x8);
    AT(float, self, 0x1CC) = AT(float, (v7 + 0x70), 0xC);
}

// @fn 0x005306D0 void(ecx,s0)
extern "C" void CSlideDoor_Spawn_005306D0(CSlideDoor* self, word_t a1)
{
    CEntity_PlaceInWorld_004E8350(self, a1);
    Matrix_Assign_0057E6F0(((uint8_t*)self->initialMatrix), (AT(uint8_t*, ((uint8_t*)self->clump), 0x0) + 0x40));
    uint8_t* v7 = AT(uint8_t*, ((uint8_t*)self->clump), 0x0);
    AT(float, self, 0x1C0) = AT(float, v7, 0x70);
    AT(float, self, 0x1C4) = AT(float, (v7 + 0x70), 0x4);
    AT(float, self, 0x1C8) = AT(float, (v7 + 0x70), 0x8);
    AT(float, self, 0x1CC) = AT(float, (v7 + 0x70), 0xC);
}

// @fn 0x00531230 eax(ecx,s0)
extern "C" void* CSwitch_CSwitch_00531230(CSwitch* self, word_t a1)
{
    CUseable_CUseable_00535980(self, a1);
    self->vtable = (void**)vt_CSwitch_00661374;
    return self;
}

// @fn 0x00531250 eax(ecx)
extern "C" word_t CUseable_GetHotspot_00531250(CUseable* self)
{
    return (word_t)self->hotspot;
}

// @fn 0x00531260 eax(ecx)
extern "C" word_t CUseable_GetFocus_00531260(CUseable* self)
{
    return (word_t)self->focus;
}

// @fn 0x00531270 void(ecx)
extern "C" void Sub_00531270(CSwitch* self)
{
    self->vtable = (void**)vt_CSwitch_00661374;
    CUseable_Dtor_005351D0(self);
}

// @fn 0x005312B0 eax(ecx)
extern "C" word_t CSwitch_IsOn_005312B0(CSwitch* self)
{
    return ((word_t)self->state) == 1;
}

// @fn 0x00531430 eax(ecx,s0)
extern "C" word_t CTrigger_Spawn_00531430(CTrigger* self, word_t a1)
{
    CEntity_PlaceInWorld_004E8350(self, a1);
    uint8_t* v3 = AT(uint8_t*, ((uint8_t*)self->clump), 0x0);
    return Quat_SetFromMatrix_0057F770(((uint8_t*)self + 0x1D8), (v3 + 0x40));
}

// @fn 0x00533150 void(ecx)
extern "C" void Sub_00533150(CTrigger* self)
{
    self->vtable = (void**)vt_CTrigger_00661414;
    CTrigger_FreeLists_00533060(self);
    CEntity_Destructor_004E79A0(self);
}

// @fn 0x00533170 void(ecx,s0)
extern "C" void CTrigger_Reset_00533170(CTrigger* self, word_t a1)
{
    CTrigger_FreeLists_00533060(self);
    CTrigger_AllocLists_00531540(self);
    self->volumeType = a1;
}
