// Blind combat acts, and small CPed helpers: held item tests, wall and crawl state, head and bones.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActBlindGunCombat.h"
#include "mh2/classes/CPedActBlindMeleeCombat.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CWeaponCollectable.h"

extern "C" {
void* CPedAct_Ctor_00474350(CPedAct* self, word_t ped);
word_t Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
void* ExecutionData_t_Ctor_005B5AD0(void* self);
void CPedTypeData_Destructor_004DFC80(CPedTypeData* self);

void CEntity_InstantiateClump_004E2B90(CEntity* self);
void CEntity_UpdateSector_004E35D0(CEntity* self);
void CEntity_SetStatic_004E6180(CEntity* self);
void CPedHead_SetOwnerPed_00522E00(CPedHead* self, CPed* owner);
void Clump_t_HideAllAtomics_005BBFD0(void* self);
int32_t Hierarchy_t_FindBoneIndex_005BB800(void* self, int32_t boneId);

CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
int32_t CCharacter_SelectInventoryItem_004F6430(CCharacter* self, int32_t itemType);
int32_t CCollectable_GetType_00526960(CCollectable* self);
int32_t CCollectable_IsTwoHandedGun_00526A10(CCollectable* self);
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
word_t CWeapon_GetClass_00603490(CWeapon* self);
word_t CAmmoWeapon_GetClipSize_006038D0(CAmmoWeapon* self);

void CPed_SetPedState_004F84F0(CPed* self, word_t state);
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t flag, int32_t on);
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
bool CPedBodyAnim_t_IsWallCrouchAnim_007CD380(CPedBodyAnim_t* self);
void CPedBodyAnim_t_SetStateKick_007CE1C0(CPedBodyAnim_t* self, int32_t kick, int32_t a2);
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t a1);

bool CanEnterCrawlSpace_005158F0(CPed* ped, const void* direction);
void TryEnterCrawl_00516190(CPed* ped);
void OnFallLandEnd_00512120(void* anim, CPed* ped);
void* GetInstance_76DE20_00434483();
void CObstacleProbe_t_SetPed_005180F0(CObstacleProbe_t* self, word_t useable);
void CObstacleProbe_t_ProbeForward_0051BFD0(CObstacleProbe_t* self, int32_t running);

extern uint8_t vt_CPedAct_0063E1F8[];
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CPedActBlindMeleeCombat_0063E2F4[];
extern uint8_t vt_CPedActBlindGunCombat_0063E314[];
extern void* g_ExecutionData_0077B4DC;
extern int32_t g_RenderCount_00789478;
extern CPlayer* g_Player_00789490;
}
// @abi 0x00474350 eax(ecx,s0)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x005B5AD0 eax(ecx)
// @abi 0x004DFC80 void(ecx)
// @abi 0x004E2B90 void(ecx)
// @abi 0x004E35D0 void(ecx)
// @abi 0x004E6180 void(ecx)
// @abi 0x00522E00 void(ecx,s0)
// @abi 0x005BBFD0 void(ecx)
// @abi 0x005BB800 eax(ecx,s0)
// @abi 0x00421A6F eax(ecx)
// @abi 0x004F6430 eax(ecx,s0)
// @abi 0x00526960 eax(ecx)
// @abi 0x00526A10 eax(ecx)
// @abi 0x00526AA0 eax(ecx)
// @abi 0x00603490 eax(ecx)
// @abi 0x006038D0 eax(ecx)
// @abi 0x004F84F0 void(ecx,s0)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x004757C0 eax(ecx)
// @abi 0x004891D0 eax(ecx)
// @abi 0x007CD380 al(ecx)
// @abi 0x007CE1C0 void(ecx,s0,s1)
// @abi 0x00410BA9 void(ecx)
// @abi 0x0048E970 void(ecx,s0)
// @abi 0x004930C0 void(ecx,s0)
// @abi 0x005158F0 al(s0,s1)
// @abi 0x00516190 void(s0)
// @abi 0x00512120 void(s0,s1)
// @abi 0x00434483 eax()
// @abi 0x005180F0 void(ecx,s0)
// @abi 0x0051BFD0 void(ecx,s0)

enum {
    CLASS_PLAYER = 0x20F,
    CLASS_WEAPON = 0x3001,
    CLASS_RESPONDER = 0x7001,  // throwables

    WEAPON_CLASS_THROWING = 2,
    WEAPON_CLASS_AMMO = 3,

    ACT_BLIND_MELEE_COMBAT = 0x11,
    ACT_BLIND_GUN_COMBAT = 0x15,

    NAV_POINT_NONE = 6,

    BODY_STATE_FIRST_WALL = 0x31,
    BODY_STATE_LAST_WALL = 0x37,
};

// Inlined CNavPoint constructor: position zero, no target.
static inline void ConstructNavPoint(CNavPoint* point)
{
    AT(float, point, 0x10) = 0.0f;
    point->m_pos.z = 0.0f;
    point->m_pos.y = 0.0f;
    point->m_pos.x = 0.0f;
    point->reference = nullptr;
    point->vtable = (void**)vt_CNavPoint_0063E214;
    point->type = NAV_POINT_NONE;
}

static inline bool IsWallState(int32_t bodyState)
{
    return bodyState >= BODY_STATE_FIRST_WALL && bodyState <= BODY_STATE_LAST_WALL;
}

// @fn 0x00474C10 eax(ecx,s0)
extern "C" CPedActBlindMeleeCombat* CPedActBlindMeleeCombat_Ctor_00474C10(CPedActBlindMeleeCombat* self, word_t ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->vtable = (void**)vt_CPedActBlindMeleeCombat_0063E2F4;
    ConstructNavPoint(&AT(CNavPoint, self, 0x14));
    ConstructNavPoint(&AT(CNavPoint, self, 0x30));
    AT(int32_t, self, 0x4C) = 0;
    self->m_type = ACT_BLIND_MELEE_COMBAT;
    return self;
}

// Shared with CPedActPeek, which has its nav points at the same offsets.
// @fn 0x00474C80 eax(ecx,s0:b)
extern "C" CPedActBlindMeleeCombat* CPedActBlindMeleeCombat_ScalarDeletingDtor_00474C80(CPedActBlindMeleeCombat* self, uint8_t flags)
{
    AT(CNavPoint, self, 0x30).vtable = (void**)vt_CNavPoint_0063E214;
    AT(CNavPoint, self, 0x14).vtable = (void**)vt_CNavPoint_0063E214;
    self->vtable = (void**)vt_CPedAct_0063E1F8;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00474CB0 eax(ecx,s0)
extern "C" CPedActBlindGunCombat* CPedActBlindGunCombat_Ctor_00474CB0(CPedActBlindGunCombat* self, word_t ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->vtable = (void**)vt_CPedActBlindGunCombat_0063E314;
    ConstructNavPoint(&AT(CNavPoint, self, 0x10));
    ConstructNavPoint(&AT(CNavPoint, self, 0x2C));
    ConstructNavPoint(&AT(CNavPoint, self, 0x48));
    AT(int32_t, self, 0x6C) = 0;
    self->m_startTime = 0.0f;
    self->m_type = ACT_BLIND_GUN_COMBAT;
    return self;
}

// @fn 0x004755C0 eax(ecx)
extern "C" int32_t CPedMotion_IsRunning_004755C0(CPedMotion* self)
{
    return self->m_speed_34 == 0.75f;
}

// @fn 0x004755E0 eax(ecx)
extern "C" int32_t CPedMotion_IsStopped_004755E0(CPedMotion* self)
{
    return self->m_speed_34 == 0.0f;
}

// @fn 0x00475600 eax(ecx)
extern "C" int32_t CPedMotion_IsWalkRequested_00475600(CPedMotion* self)
{
    return self->m_speed == 0.5f;
}

// Creates the ped's full clump, then the one of its head.
// @fn 0x004E1160 void(ecx)
extern "C" void CPed_InstantiateClump_004E1160(CPed* self)
{
    CEntity_InstantiateClump_004E2B90(self);
    if (self->head) {
        CallThis<void>(VFUNC(self->head, 0x10), self->head);
    }
}

// @fn 0x004E1190 void(ecx)
extern "C" void CPed_ClearPedFlag1_004E1190(CPed* self)
{
    CPed_SetPedFlag_004F95C0(self, 1, 0);
}

// Forgets the object at F20 when told that it is gone (argument 0).
// @fn 0x004E1230 void(ecx,s0)
extern "C" void CPed_ClearObjectF20_004E1230(CPed* self, word_t object)
{
    if (object == 0) {
        AT(void*, self, 0xF20) = nullptr;
    }
}

// @fn 0x004E1250 void(ecx)
extern "C" void CPed_NotifyObjectF20_004E1250(CPed* self)
{
    void* object = AT(void*, self, 0xF20);
    if (object) {
        CallThis<void>(VFUNC(object, 0x78), object, self, 1, 1, 0);
    }
}

// @fn 0x004F5970 eax(ecx,s0:b)
extern "C" CPedTypeData* CPedTypeData_ScalarDeletingDtor_004F5970(CPedTypeData* self, uint8_t flags)
{
    CPedTypeData_Destructor_004DFC80(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Whether the kind of a hit (word 4 of the damage record) is 1, 2 or 3.
// @fn 0x004F73C0 eax(ecx)
extern "C" int32_t Damage_IsKind1To3_004F73C0(void* self)
{
    int32_t kind = AT(int32_t, self, 4);
    return kind == 1 || kind == 3 || kind == 2;
}

// Picks one of the four head textures; anything else selects the first and fails.
// @fn 0x004F7400 eax(ecx,s0)
extern "C" int32_t CPedHead_SetHeadTextureVariant_004F7400(CPedHead* self, uint32_t variant)
{
    if (variant < 4) {
        self->skinVariant = variant;
        return 1;
    }
    self->skinVariant = 0;
    return 0;
}

// The clip is not full and there is ammo left to fill it.
// @fn 0x004F74D0 eax(ecx)
extern "C" int32_t CAmmoWeapon_CanReload_004F74D0(CAmmoWeapon* self)
{
    uint32_t clipSize = (uint32_t)CAmmoWeapon_GetClipSize_006038D0(self);
    return self->clipAmmo < clipSize && self->reserveAmmo > 0;
}

// The execution data, created on first use.
// @fn 0x004230FF eax()
extern "C" void* GetExecutionData_004230FF()
{
    if (!g_ExecutionData_0077B4DC) {
        void* memory = (void*)Mem_Alloc_00580ED0(0xB05E4);
        g_ExecutionData_0077B4DC = memory ? ExecutionData_t_Ctor_005B5AD0(memory) : nullptr;
    }
    return g_ExecutionData_0077B4DC;
}

// The clump in use: the low detail one when selected and present.
// @fn 0x004F7AF0 eax(ecx)
extern "C" void* CPed_GetClump_004F7AF0(CPed* self)
{
    if (self->useLowDetail && self->lowDetailClump) {
        return self->lowDetailClump;
    }
    return self->clump;
}

// @fn 0x004F7B10 void(ecx)
extern "C" void CPed_HideHead_004F7B10(CPed* self)
{
    CPedHead* head = self->head;
    Clump_t_HideAllAtomics_005BBFD0(head->clump);
    AT(int32_t, head, 0x1C4) = 1;  // hidden
}

// Deletes the replacement head and puts the saved original back.
// @fn 0x004F7B20 void(ecx)
extern "C" void CPed_RestoreOriginalHead_004F7B20(CPed* self)
{
    CPedHead* original = self->savedHead;
    if (!original) {
        return;
    }
    CPed_HideHead_004F7B10(self);
    CPedHead* replacement = self->head;
    if (replacement) {
        CallThis<void>(VFUNC(replacement, 0), replacement, 1);  // deleting destructor
    }
    self->head = original;
    CPedHead_SetOwnerPed_00522E00(original, self);
    CEntity_UpdateSector_004E35D0(self->head);
    AT(int32_t, self, 0x69C) = 0;
    self->headSwapped = false;
    self->savedHead = nullptr;
}

// The node of a bone id in the skeleton in use, null when there is no such bone.
// @fn 0x004F7E00 eax(ecx,s0)
extern "C" void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId)
{
    int32_t index = Hierarchy_t_FindBoneIndex_005BB800(self->clump, boneId);
    if (index < 0) {
        return nullptr;
    }
    void* nodes = self->useLowDetail ? self->lowDetailBoneNodes : self->boneNodes;
    return ((void**)nodes)[index];
}

// BAT_KICK_BEATER1 to OBSTRUCT
// @fn 0x004F7E40 al(s0)
extern "C" bool CPed_IsWeaponKickAnim_004F7E40(int32_t animId)
{
    return animId >= 0x469 && animId <= 0x46E;
}

// Animation callback set instead of OnFallLandEnd while F34 is set: also puts the ped
// and the player at the positions stored at their F24 (?), then clears F34.
// @fn 0x004F7E60 void(s0,s1)
extern "C" void OnFallLandWithPlayerEnd_004F7E60(void* anim, CPed* ped)
{
    OnFallLandEnd_00512120(anim, ped);
    CallThis<void>(VFUNC(ped, 0x1B8), ped, &AT(uint8_t, ped, 0xF24), 0);
    CPlayer* player = g_Player_00789490;
    CallThis<void>(VFUNC(player, 0x1B8), player, &AT(uint8_t, player, 0xF24), 1);
    player = g_Player_00789490;
    CallThis<void>(VFUNC(player, 0x50), player, 0);
    AT(int32_t, ped, 0xF34) = 0;
}

// (?) Name is a guess. False in ped state 4, and for the player in body state 0x30 with
// an animation from 0x79E up.
// @fn 0x004F7EC0 eax(ecx)
extern "C" int32_t CPed_CanMove_004F7EC0(CPed* self)
{
    if (self->pedState == 4) {
        return 0;
    }
    if (self->classFlags == CLASS_PLAYER) {
        CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
        if (bodyAnim->currentState == 0x30 && bodyAnim->animIds[0x30] >= 0x79E) {
            return 0;
        }
    }
    return 1;
}

// @fn 0x004F8020 void(ecx,s0)
extern "C" void CPed_TurnBy180_004F8020(CPed* self, int32_t a1)
{
    CallThis<void>(VFUNC(self, 0x1C0), self, (float)((double)self->heading + 180.0), a1);
}

// Chooses the ped state that fits the current body state.
// @fn 0x004F8500 void(ecx)
extern "C" void CPed_ResetPedState_004F8500(CPed* self)
{
    int32_t bodyState = self->m_pBodyAnim->currentState;
    if (bodyState == 0x45) {
        CPed_SetPedState_004F84F0(self, 5);
        return;
    }
    switch (bodyState) {
    case 0x43:
    case 0x44:
    case 0x46:
    case 0x47:
    case 0x49:
    case 0x4A:
        CPed_SetPedState_004F84F0(self, 6);
        return;
    }
    if (self->classFlags == CLASS_PLAYER && self->inputs[29] == 0) {
        CPed_SetPedState_004F84F0(self, 3);
    } else {
        CPed_SetPedState_004F84F0(self, 0);
    }
}

// Whether the ped can crawl into the space ahead; also starts it when asked to.
// @fn 0x004F8570 eax(ecx,s0)
extern "C" int32_t CPed_TryStartCrawl_004F8570(CPed* self, int32_t start)
{
    if (self->m_pBodyAnim->currentState != 0x42 && !CallThis<int32_t>(VFUNC(self, 0x1D8), self, 1, 0)) {
        return 0;
    }
    uint8_t* frame = *(uint8_t**)self->clump;
    if (!CanEnterCrawlSpace_005158F0(self, frame + 0x60)) {
        return 0;
    }
    if (start) {
        TryEnterCrawl_00516190(self);
    }
    return 1;
}

// Probes for obstacles ahead when the global switch has changed since the last
// probe, and tells whether the probe's result is anything but 1.
// @fn 0x004F85D0 eax(ecx)
extern "C" int32_t CPed_ProbeAhead_004F85D0(CPed* self)
{
    if (AT(uint8_t, self, 0xEF4) != g_RenderCount_00789478) {
        bool running = CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) || CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim);
        CObstacleProbe_t_ProbeForward_0051BFD0(&self->obstacleProbe, running);
        AT(uint8_t, self, 0xEF4) = g_RenderCount_00789478 != 0;
    }
    return AT(int32_t, self, 0x7FC) != 1;  // inside obstacleProbe
}

// 0 or 1 for the side while in wall cover, 2 when not at a wall.
// @fn 0x004F8640 eax(ecx)
extern "C" int32_t CPed_GetWallSide_004F8640(CPed* self)
{
    if (!IsWallState(self->m_pBodyAnim->currentState)) {
        return 2;
    }
    return (self->pedFlags & 0x30000) != 0;
}

// @fn 0x004F8690 void(ecx)
extern "C" void CPed_SetStatic_004F8690(CPed* self)
{
    if (!(self->pedFlags & 0x80)) {
        CEntity_SetStatic_004E6180(self);
    }
}

// Passes the request on to the held item if it is a weapon.
// @fn 0x004F86A0 eax(ecx,s0)
extern "C" word_t CPed_CallWeapon8C_004F86A0(CPed* self, word_t a1)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item && (item->classFlags & CLASS_WEAPON) == CLASS_WEAPON) {
        return CallThis<word_t>(VFUNC(item, 0x8C), item, a1, 0, 0);
    }
    return 0;
}

// Starts a kick unless one is already going on. Always returns 1.
// @fn 0x004F8840 eax(ecx,s0:b)
extern "C" int32_t CPed_StartKick_004F8840(CPed* self, uint8_t kick)
{
    if (self->m_pBodyAnim->currentState != 0x12) {
        int32_t special = (self->pedFlags & 0x1000000) && (self->flags308 & 4);
        CPedBodyAnim_t_SetStateKick_007CE1C0(self->m_pBodyAnim, kick, special);
        CPedBodyAnim_t_Update_00410BA9(self->m_pBodyAnim);
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
    }
    return 1;
}

// @fn 0x004F88B0 eax(ecx,s0)
extern "C" int32_t CPed_SelectInventoryItem_004F88B0(CPed* self, int32_t itemType)
{
    if (!CCharacter_SelectInventoryItem_004F6430(self, itemType)) {
        return 0;
    }
    CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
    return 1;
}

// @fn 0x004F89A0 eax(ecx)
extern "C" int32_t CPed_HasFirearm_004F89A0(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    return item && (item->classFlags & CLASS_WEAPON) == CLASS_WEAPON
        && (int32_t)CWeapon_GetClass_00603490((CWeapon*)item->primaryShot) == WEAPON_CLASS_AMMO;
}

// @fn 0x004F89E0 eax(ecx)
extern "C" int32_t CPed_IsHoldingScopedWeapon_004F89E0(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    return item && CCollectable_IsScopedWeapon_00526AA0(item);
}

// @fn 0x004F8A00 eax(ecx)
extern "C" int32_t CPed_IsHoldingTwoHandedGun_004F8A00(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    return item && CCollectable_IsTwoHandedGun_00526A10(item);
}

// Holding something to throw, while the player is not at a wall. The original
// looks at the player's body state here even when self is another ped.
// @fn 0x004F8A20 eax(ecx)
extern "C" int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (!item || (item->classFlags & CLASS_RESPONDER) != CLASS_RESPONDER) {
        return 0;
    }
    if ((int32_t)CWeapon_GetClass_00603490((CWeapon*)item->primaryShot) != WEAPON_CLASS_THROWING) {
        return 0;
    }
    CPedBodyAnim_t* playerAnim = g_Player_00789490->m_pBodyAnim;
    return !IsWallState(playerAnim->currentState) && !CPedBodyAnim_t_IsWallCrouchAnim_007CD380(playerAnim);
}

// Holding anything but the fists (item type 0x10).
// @fn 0x004F8A80 eax(ecx)
extern "C" int32_t CPed_IsHoldingRealItem_004F8A80(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    return item && CCollectable_GetType_00526960(item) != 0x10;
}

// @fn 0x004F8AA0 eax(ecx)
extern "C" int32_t CPed_IsHoldingItemType6_004F8AA0(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    return item && CCollectable_GetType_00526960(item) == 6;
}

// @fn 0x004F8AC0 eax(ecx)
extern "C" int32_t CPed_IsHoldingResponder_004F8AC0(CPed* self)
{
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    return item && item->classFlags == CLASS_RESPONDER;
}

// Drops everything in the six inventory slots; the player keeps his.
// @fn 0x004F8AE0 void(ecx)
extern "C" void CPed_DropAllInventory_004F8AE0(CPed* self)
{
    if (self->classFlags == CLASS_PLAYER) {
        return;
    }
    for (int32_t i = 0; i < 6; i++) {
        void* item = ((CInventory*)self->inventory)->slots[i];
        if (item) {
            CallThis<void>(VFUNC(item, 0x80), item);
        }
    }
}

// Sets the object the ped is using, or null; for the player it is also stored in
// the first word of the static object 0076DE20. That object is not an obstacle probe: the
// one-line setter is shared by several classes.
// @fn 0x004F8B20 void(ecx,s0)
extern "C" void CPed_SetUseable_004F8B20(CPed* self, void* useable)
{
    self->useable = useable;
    if (self->classFlags == CLASS_PLAYER) {
        CObstacleProbe_t_SetPed_005180F0((CObstacleProbe_t*)GetInstance_76DE20_00434483(), (word_t)useable);
    }
}
