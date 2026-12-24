// CPlayer: resetting what the player is doing, dropping what is carried, emptying the hands, switching weapons,
// the end of an execution, and the player's overrides of the CPed move and shooting state updates.
#include <float.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/ExecutionData_t.h"
#include "mh2/classes/ExecutionPrompt_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/MouseGesture_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/neo_ExecutionFrame.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_LOCKED_ON = 0x1,
    PLAYER_FLAG_2000 = 0x2000,
    PLAYER_WALL_COVER_MOVING = 0x4000,  // (?) the wall cover update sets it, but so do StartScope and StopScope
    PLAYER_CARRYING_BODY = 0x200000,
    PLAYER_FLAG_4000000 = 0x4000000,
    PLAYER_WEAPON_SWITCH_HELD = 0x20000000,  // inventory switches only set wantedSlot
};

// Bits of CPed::pedFlags
enum : uint32_t {
    PED_AIMING = 0x200,  // (?) the left stick moves the ped while it aims
    PED_FLAG_400 = 0x400,
    PED_FLAG_800 = 0x800,
    PED_LEADS_GRAPPLE = 0x40000,  // (?) the grapple is ended on this ped, not on its partner
    PED_FLAG_1000000 = 0x1000000,
};

enum : uint32_t {
    ENTITY_FLAG_1 = 0x1,
    ENTITY_FLAG_100 = 0x100,
    CLASS_PED_BITS = 0x7,  // all three set in CEntity::classFlags: a character
    CLASS_WEAPON = 0x3001,
    TYPE_FLAG_400000 = 0x400000,
    ANIM_FLAG_800 = 0x800,
};

enum : int32_t {
    BT_IDLE1 = 0x09,
    BT_IDLELOOP2 = 0x0C,
    BT_USE = 0x30,
    BT_WALL_TRANSITION = 0x31,
    BT_WALL_FIRE = 0x37,

    BAT_USE_DEADBODY_PICKUP_FWD = 0x79E,
    BAT_USE_DEADBODY_PICKUP_GAS = 0x7A2,

    TT_AIM1 = 1,
    TT_AIM2 = 2,
    TT_FIRE = 3,
    TT_FIRE_CHARGE1 = 4,
    TT_FIRE_CHARGE2 = 5,
    TORSO_ANIM_AIM_FIRST = 0x0F,   // (?) the aiming animations with a firearm start here
    TORSO_ANIM_FIRE_FIRST = 0x46,  // (?) the firing animations with a firearm start here

    PEDSTATE_5 = 5,
    PEDSTATE_12 = 0x12,  // carriedEntity is valid here
    PEDSTATE_13 = 0x13,

    // CPlayer::selectedWeaponSlot, what the action button would do
    ACTION_CARRYING = 1,  // (?)
    ACTION_NONE = 14,

    WEAPON_CLASS_FIREARM = 3,
    ITEM_CROSSBOW = 0x83,
    INVENTORY_SLOT_3 = 3,

    NUM_INPUTS = 54,
    INPUT_32 = 32,  // (?) lock on
    HUD_EXECUTION_FRAME = 12,
    MAX_PROMPT_BUTTONS = 15,
};

extern "C" {
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x004E1150 void()
void NullStub_004E1150();

// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AAB80 void(ecx,s0)
void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float time);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
// @abi 0x004AACD0 eax(ecx,s0)
int32_t CAnimBlendAssociation_UpdateBlend_004AACD0(CAnimBlendAssociation* self, float timeStep);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);

// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
// @abi 0x0048D0A0 void(ecx,s0,s1)
void CPedBodyAnim_t_SetStateUseDeadbody2_0048D0A0(CPedBodyAnim_t* self, int32_t quick, int32_t isGas);
// @abi 0x007CDDA0 void(ecx,s0)
void CPedBodyAnim_t_SetStateDeadcarryDrop_007CDDA0(CPedBodyAnim_t* self, int32_t quick);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x00420370 eax(ecx)
int32_t CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(CPedBodyAnim_t* self);

// @abi 0x00493740 eax(ecx,s0)
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x0041F300 eax(ecx,s0)
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x005B3900 eax(ecx)
int32_t CPedTorsoAnim_t_WasAiming_005B3900(CPedTorsoAnim_t* self);
// @abi 0x005B3920 eax(ecx)
int32_t CPedTorsoAnim_t_WasFiring_005B3920(CPedTorsoAnim_t* self);
// @abi 0x005B3940 eax(ecx)
int32_t CPedTorsoAnim_t_WasReloading_005B3940(CPedTorsoAnim_t* self);

// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00500BD0 void(ecx,s0,s1)
void CPed_EndGrapple_00500BD0(CPed* self, int32_t returnToStand, int32_t changeStateArg);
// @abi 0x004FF260 void(ecx,s0)
void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t blendBack);
// @abi 0x004F8F50 void(ecx)
void CPed_ClearTranqEffect_004F8F50(CPed* self);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
// @abi 0x004FAD30 void(ecx)
void CPed_UpdateCombatStanceTimer_004FAD30(CPed* self);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004F8AA0 eax(ecx)
int32_t CPed_IsHoldingItemType6_004F8AA0(CPed* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x00506BE0 eax(ecx,s0,s1)
int32_t CPed_SwitchToInventorySlot_00506BE0(CPed* self, int32_t slot, int32_t immediately);
// @abi 0x00506B40 eax(ecx,s0,s1)
int32_t CPed_SelectInventorySlot_00506B40(CPed* self, int32_t slot, int32_t setWanted);
// @abi 0x00505360 void(ecx,s0,s1)
void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force);
// @abi 0x00430B41 eax(ecx)
int32_t CPed_IsCrouching_00430B41(CPed* self);
// @abi 0x00515260 al(s0)
bool IsCrawlingAfterDive_00515260(CPed* ped);
// @abi 0x0050E780 void(ecx)
void CPed_UpdateBodyMove_0050E780(CPed* self);
// @abi 0x0050F4C0 void(ecx)
void CPed_UpdateBodyWallFire_0050F4C0(CPed* self);
// @abi 0x0050D510 void(ecx)
void CPed_UpdateTorsoAim_0050D510(CPed* self);
// @abi 0x0050FC90 void(ecx)
void CPed_UpdateTorsoFire_0050FC90(CPed* self);

// @abi 0x00528B90 eax(ecx,s0,s1)
CAnimBlendAssociation* CCollectable_PlayAnim_00528B90(CCollectable* self, int32_t animId, int32_t a2);
// @abi 0x00527140 void(ecx)
void CCollectable_StopAnim_00527140(CCollectable* self);
// @abi 0x00526970 eax(ecx)
word_t CCollectable_GetSlotClass_00526970(CCollectable* self);
// @abi 0x00526AA0 eax(ecx)
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526B20 eax(ecx)
int32_t CCollectable_IsShotgun_00526B20(CCollectable* self);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);

// @abi 0x00414B46 void(ecx,s0)
void CPlayer_PutDownBody_00414B46(CPlayer* self, int32_t quick);
// @abi 0x00598110 void(ecx)
void CPlayer_StopScope_00598110(CPlayer* self);
// @abi 0x005A7150 void(ecx)
void CPlayer_ClearLockTarget_005A7150(CPlayer* self);
// @abi 0x0041F091 void(ecx,s0)
void CPlayer_UpdateLockTarget_0041F091(CPlayer* self, int32_t a1);
// @abi 0x0059D690 void(ecx,s0)
void CPlayer_SetTargetPitch_0059D690(CPlayer* self, float pitch);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x005981A0 eax(ecx)
word_t CPlayer_IsExecutionPending_005981A0(CPlayer* self);
// Sets the time of the execution animations of both, or only stops them when setTime is not set.
// @abi 0x00429716 void(ecx,s0:b,s1)
void CPlayer_FreezeExecutionAnims_00429716(CPlayer* self, bool setTime, float time);
// Works from the hand bones and the inventory (?)
// @abi 0x00599640 void(ecx)
void CPlayer_UpdateHolsterStraps_00599640(CPlayer* self);
// @abi 0x005A0EB0 void(ecx)
void CPlayer_UpdateSlopePitch_005A0EB0(CPlayer* self);

// @abi 0x0053E4C0 void(s0)
void SetDrugFilter_0053E4C0(int32_t enable);
// @abi 0x0053E100 void(s0:b)
void SetScopeOverlayType_0053E100(uint8_t type);
// @abi 0x0053E0A0 void()
void ShowScopeOverlay_0053E0A0();
// @abi 0x0053E040 void(s0,s1:b)
void SetCrosshairVisible_0053E040(int32_t visible, bool a1);

// @abi 0x005B5AD0 eax(ecx)
ExecutionData_t* ExecutionData_t_Ctor_005B5AD0(ExecutionData_t* self);
// @abi 0x005B5BC0 void(ecx)
void ExecutionData_t_HidePrompts_005B5BC0(ExecutionData_t* self);
// @abi 0x005B5B60 eax(ecx,s0,s1,s2)
ExecutionPrompt_t* ExecutionData_t_GetPrompt_005B5B60(ExecutionData_t* self, word_t weapon, word_t level, word_t index);
// @abi 0x00594420 eax()
MouseGesture_t* MouseGesture_t_GetInstance_00594420();
// @abi 0x005941B0 void(ecx,s0)
void MouseGesture_t_SetGesture_005941B0(MouseGesture_t* self, int32_t gesture);
// @abi 0x004C5BF0 void(ecx,s0)
void cMusicManager_StopExecutionAudio_004C5BF0(cMusicManager* self, int32_t index);
// @abi 0x0041CD6C eax()
HudManager_t* HudManager_t_GetInstance_0041CD6C();
// @abi 0x00559EF0 eax(ecx,s0)
neo_ExecutionFrame* HudManager_t_GetItem_00559EF0(HudManager_t* self, word_t item);
// @abi 0x005580D0 al(ecx,s0)
bool ExecutionFrame_SetBoxCount_005580D0(neo_ExecutionFrame* self, uint32_t count);
// @abi 0x0055A200 al(ecx,s0,s1)
bool HudManager_t_ShowExecutionButton_0055A200(HudManager_t* self, int32_t index, int32_t button);
// @abi 0x0055A230 al(ecx,s0,s1)
bool HudManager_t_SetExecutionButtonState_0055A230(HudManager_t* self, int32_t index, int32_t state);

extern LinkedListNode_t* g_PedList_00758838;
extern ExecutionData_t* g_ExecutionData_0077B4DC;
extern bool g_ExecutionTimeValid_0076E5B2;
extern cMusicManager g_MusicManager_006FC1B8;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern uint32_t g_GameTimeMs_006ECE6C;

// How far above a ped the player counts as out of its reach: 2 to 6
extern float g_MinHeightAbovePed_006D0B40;
extern float g_MaxHeightAbovePed_006D0B44;
}

static inline CPlayerTypeData* PlayerType(CPlayer* self)
{
    return (CPlayerTypeData*)self->typeData;
}

// The position in the frame of the entity's clump.
static inline const Vec4* PositionOf(const CEntity* entity)
{
    return &AT(const Vec4, *(void**)entity->clump, 0x70);
}

// The body animation being played: the current one, else the first directional blend, else the previous one.
static inline CAnimBlendAssociation* CurrentBodyAnim(CPedBodyAnim_t* body)
{
    if (body->m_pCurAnim) {
        return (CAnimBlendAssociation*)body->m_pCurAnim;
    }
    for (int32_t i = 0; i < 4; i++) {
        if (body->m_pBlendAnims[i]) {
            return (CAnimBlendAssociation*)body->m_pBlendAnims[i];
        }
    }
    return (CAnimBlendAssociation*)body->m_pPrevAnim;
}

static inline float TotalTime(const CAnimBlendAssociation* anim)
{
    return ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
}

// Whether the body is in the wall fire state and that animation has reached its end.
static inline bool IsWallFireOver(const CPedBodyAnim_t* body)
{
    if (body->currentState != BT_WALL_FIRE) {
        return false;
    }
    const CAnimBlendAssociation* anim = (const CAnimBlendAssociation*)body->m_pCurAnim;
    return TotalTime(anim) <= anim->currentTime;
}

// The execution data, created on first use.
static inline ExecutionData_t* GetExecutionData()
{
    if (!g_ExecutionData_0077B4DC) {
        void* memory = Mem_Alloc_00580ED0(0xB05E4);
        g_ExecutionData_0077B4DC = memory ? ExecutionData_t_Ctor_005B5AD0((ExecutionData_t*)memory) : nullptr;
    }
    return g_ExecutionData_0077B4DC;
}

static inline bool IsPed(const CEntity* entity)
{
    return (entity->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS;
}

// How far the left stick is pushed, squared.
static inline float MoveInputSquared(const CPlayer* self)
{
    double x = self->moveX;
    double y = self->moveY;
    return (float)(x * x + y * y);
}

// Whether the player stands well above a ped within 15 m, while no ped that is not below him is within 10 m.
// @fn 0x005A3F80 al(ecx)
extern "C" bool CPlayer_IsAboveNearbyPeds_005A3F80(CPlayer* self)
{
    const Vec4* position = PositionOf(self);
    bool above = false;
    for (LinkedListNode_t* node = g_PedList_00758838; node; node = node->next) {
        const CPed* ped = (const CPed*)node->data;
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, position, PositionOf(ped));
        if (offset.y < g_MinHeightAbovePed_006D0B40 && Vec3_LengthSquared_0060DA30(&offset) < 100.0f) {
            return false;
        }
        if (Vec3_LengthSquared_0060DA30(&offset) < 225.0f && offset.y >= g_MinHeightAbovePed_006D0B40 &&
            offset.y <= g_MaxHeightAbovePed_006D0B44) {
            above = true;
        }
    }
    return above;
}

// Ends whatever the player is doing, before and after a cutscene: grapple, carrying, scope, inputs, effects.
// @fn 0x005A5BE0 void(ecx)
extern "C" void CPlayer_ResetActions_005A5BE0(CPlayer* self)
{
    if (self->grapplePartner) {
        CPed* leader = (self->pedFlags & PED_LEADS_GRAPPLE) ? self : self->grapplePartner;
        CPed_EndGrapple_00500BD0(leader, 1, 1);
    }

    CEntity* carried = (CEntity*)self->carriedEntity;
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (carried && body->currentState == BT_USE) {
        int32_t useAnim = body->animIds[BT_USE];
        if (useAnim >= BAT_USE_DEADBODY_PICKUP_FWD && useAnim <= BAT_USE_DEADBODY_PICKUP_GAS) {
            if (self->pedState == PEDSTATE_12 || self->pedState == PEDSTATE_13) {
                self->playerFlags |= PLAYER_CARRYING_BODY;
            } else {
                // Still reaching for it: leave it where it is.
                self->flags &= ~ENTITY_FLAG_100;
                self->playerFlags &= ~PLAYER_WEAPON_SWITCH_HELD;
                self->carriedEntity = nullptr;
                CPedBodyAnim_t_SetStateStand1_0048DC10(body, 0);
                CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
                CPed_EndMatrixBlend_004FF260(self, 1);
            }
        } else if (!(AT(uint32_t, carried->typeData, 0xB0) & TYPE_FLAG_400000)) {
            CPlayer_PutDownBody_00414B46(self, 1);
        }
    }
    if (self->selectedWeaponSlot == ACTION_CARRYING) {
        self->selectedWeaponSlot = ACTION_NONE;
    }

    if (self->wantedSlot != 0) {
        CallThis<void>(VFUNC(self, 0x1C4), self);
    }
    for (int32_t i = 0; i < NUM_INPUTS; i++) {
        self->prevInputs[i] = 0;
        self->inputs[i] = 0;
    }
    CPed_ClearTranqEffect_004F8F50(self);
    SetDrugFilter_0053E4C0(0);
    CPlayer_StopScope_00598110(self);
    CPed_SetCombatStanceTimer_00503280(self, 0);
    if (CPed_IsHoldingThrowable_004F8A20(self)) {
        void* throwObject = AT(void*, CCharacter_GetCurrentInventoryItem_00421A6F(self), 0x278);
        CallThis<void>(VFUNC(throwObject, 0x5C), throwObject);
    }
}

// Drops the carried body or thing. quick picks the quick animations and lets a body go at once; bodyOnly leaves
// out the player's own drop animation, and keepBodyAnim that of the body.
// @fn 0x005A5D40 void(ecx,s0,s1,s2)
extern "C" void CPlayer_DropCarried_005A5D40(CPlayer* self, int32_t quick, int32_t keepBodyAnim, int32_t bodyOnly)
{
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (body->currentState != BT_USE) {
        if (quick != 0 && !IsPed((CEntity*)self->carriedEntity)) {
            CPlayer_PutDownBody_00414B46(self, 0);
        } else {
            if (bodyOnly == 0) {
                int32_t isGas = IsPed((CEntity*)self->carriedEntity) ? 0 : 1;
                CPedBodyAnim_t_SetStateUseDeadbody2_0048D0A0(body, quick, isGas);
                CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
            }
            CPed* carried = (CPed*)self->carriedEntity;
            if (IsPed(carried)) {
                if (keepBodyAnim == 0) {
                    CPedBodyAnim_t_SetStateDeadcarryDrop_007CDDA0(carried->m_pBodyAnim, quick);
                    CPedBodyAnim_t_ChangeState_0048E970(carried->m_pBodyAnim, 0);
                }
                CPedBodyAnim_t_Update_00410BA9(carried->m_pBodyAnim);
                CEntityAnim_Update_004033CC(carried->entityAnim, carried);
                if (quick != 0) {
                    CPlayer_PutDownBody_00414B46(self, keepBodyAnim);
                } else {
                    self->flags |= ENTITY_FLAG_100;
                }
                CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 1);
                CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 1);
            }
        }
    }
    if (self->selectedWeaponSlot == ACTION_CARRYING) {
        self->selectedWeaponSlot = ACTION_NONE;
    }
}

// Frees the player's hands. With putAwayItem it only switches to slot 0 and holds weapon switches there;
// without, it stops the item's animation, drops what is carried and returns body and torso to standing.
// @fn 0x005A6200 void(ecx,s0)
extern "C" void CPlayer_FreeHands_005A6200(CPlayer* self, int32_t putAwayItem)
{
    if (self->playerFlags & PLAYER_WEAPON_SWITCH_HELD) {
        AT(float, self, 0x1230) = 1.0f;
    } else if (putAwayItem != 0) {
        CPed_SwitchToInventorySlot_00506BE0(self, 0, 0);
        CPedTorsoAnim_t_ForceStateChange_00493740(self->m_pTorsoAnim, 0);
        self->playerFlags |= PLAYER_WEAPON_SWITCH_HELD;
        AT(float, self, 0x1230) = 0.5f;
    } else {
        // The original asks for the current item again before every use.
        if (CCharacter_GetCurrentInventoryItem_00421A6F(self) &&
            AT(int32_t, CCharacter_GetCurrentInventoryItem_00421A6F(self), 0x1F4) != 0) {
            int32_t itemAnim = AT(int32_t, CCharacter_GetCurrentInventoryItem_00421A6F(self), 0x1F4);
            CCollectable_PlayAnim_00528B90(CCharacter_GetCurrentInventoryItem_00421A6F(self), itemAnim, 0);
            if (CCharacter_GetCurrentInventoryItem_00421A6F(self)->animAssociation) {
                // Puts the item in the first frame of the animation, then stops it.
                CCharacter_GetCurrentInventoryItem_00421A6F(self)->flags |= ENTITY_FLAG_1;
                CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
                CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)item->animAssociation, 0.0f);
                item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
                CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)item->animAssociation, 0.0f, 0);
                item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
                CallThis<void>(VFUNC(item, 0x9C), item);
                item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
                CallThis<void>(VFUNC(item, 0x50), item, 1);
                CCharacter_GetCurrentInventoryItem_00421A6F(self)->flags &= ~ENTITY_FLAG_1;
                CCollectable_StopAnim_00527140(CCharacter_GetCurrentInventoryItem_00421A6F(self));
            }
        }
        CallThis<void>(VFUNC(self, 0x78), self, 0, 1);
    }
    if (putAwayItem != 0) {
        return;
    }

    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (self->carriedEntity) {
        if (body->currentState == BT_USE) {
            CPlayer_PutDownBody_00414B46(self, 1);
        } else {
            CPlayer_DropCarried_005A5D40(self, 1, 1, 1);
        }
    } else if (body->currentState == BT_USE && body->animIds[BT_USE] >= BAT_USE_DEADBODY_PICKUP_FWD) {
        CPlayer_PutDownBody_00414B46(self, 0);
        CPed_EndMatrixBlend_004FF260(self, 1);
    }
    CPed_SetCombatStanceTimer_00503280(self, 0);

    body = self->m_pBodyAnim;
    bool isIdle = body->currentState >= BT_IDLE1 && body->currentState <= BT_IDLELOOP2;
    if (!isIdle) {
        CPedBodyAnim_t_SetStateStand1_0048DC10(body, 0);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
    }
    CPedTorsoAnim_t_RequestDefault_0041F300(self->m_pTorsoAnim, 0);
    CPedTorsoAnim_t_ForceStateChange_00493740(self->m_pTorsoAnim, 1);
}

// Ends the timed part of an execution: marks both animations, runs the object of an environmental execution to
// the end of its animation, and clears the prompts, the gesture and the execution audio.
// @fn 0x005A9440 void(ecx)
extern "C" void CPlayer_FinishExecutionAnim_005A9440(CPlayer* self)
{
    CurrentBodyAnim(self->m_pBodyAnim)->flags |= ANIM_FLAG_800;
    CPedBodyAnim_t_Update_00410BA9(self->m_pBodyAnim);
    CurrentBodyAnim(((CHunter*)self->executionTarget)->m_pBodyAnim)->flags |= ANIM_FLAG_800;
    CPedBodyAnim_t_Update_00410BA9(((CHunter*)self->executionTarget)->m_pBodyAnim);

    EnvironmentalExecution* environment = ((CHunter*)self->executionTarget)->envExecution;
    AT(uint8_t, self, 0x102C) = 1;
    AT(int32_t, self, 0x1030) = self->executionHoldStarted;
    AT(int32_t, self, 0x1034) = self->executionWeapon;
    if (environment && environment->objectEntity) {
        CEntity* object = (CEntity*)environment->objectEntity;
        CAnimBlendAssociation* anim = (CAnimBlendAssociation*)object->currentAnim;
        if (anim) {
            CPlayer_FreezeExecutionAnims_00429716(self, true, TotalTime(anim));
            CAnimBlendAssociation_SetSpeed_004AABA0(anim, 15.0f, 0);
            CAnimBlendAssociation_UpdateBlend_004AACD0(anim, 0.9f);
        }
        CallThis<void>(VFUNC(object, 0x50), object, 1);
    }

    g_ExecutionTimeValid_0076E5B2 = false;
    AT(float, self, 0x1158) = 0.0f;
    AT(float, self, 0x115C) = 0.0f;
    ExecutionData_t_HidePrompts_005B5BC0(GetExecutionData());
    self->executionHoldStarted = 0;
    AT(int32_t, self, 0x114C) = 0;
    AT(int32_t, self, 0x1150) = 0;
    AT(int32_t, self, 0x1154) = 0;
    NullStub_004E1150();
    CPlayer_ClearLockTarget_005A7150(self);
    MouseGesture_t_SetGesture_005941B0(MouseGesture_t_GetInstance_00594420(), 0);
    for (int32_t i = 0; i < 2; i++) {
        cMusicManager_StopExecutionAudio_004C5BF0(&g_MusicManager_006FC1B8, i);
    }

    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item && self->currentSlot == INVENTORY_SLOT_3) {
        CallThis<void>(VFUNC(self, 0x80), self, item, 1);
    }
}

// Switches to an inventory slot. Unless the new item is a firearm the aim is given up: flag, pitch and lock.
// Only slot 0 can be chosen while weapon switches are held. Returns whether the switch happened.
// @fn 0x005AAFE0 eax(ecx,s0,s1)
extern "C" int32_t CPlayer_SwitchWeapon_005AAFE0(CPlayer* self, int32_t slot, int32_t setWanted)
{
    if ((self->playerFlags & PLAYER_WEAPON_SWITCH_HELD) && slot != 0) {
        return 0;
    }

    int32_t oldSlotClass = 0;
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self) &&
        CCharacter_GetCurrentInventoryItem_00421A6F(self)->classFlags == CLASS_WEAPON) {
        oldSlotClass = (int32_t)CCollectable_GetSlotClass_00526970(CCharacter_GetCurrentInventoryItem_00421A6F(self));
        CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
        if (CWeapon_GetClass_00603490((CWeapon*)((CWeaponCollectable*)item)->primaryShot) != WEAPON_CLASS_FIREARM) {
            // The original asks a second time and ignores the answer.
            item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
            CWeapon_GetClass_00603490((CWeapon*)((CWeaponCollectable*)item)->primaryShot);
        }
    }

    int32_t switched = CPed_SelectInventorySlot_00506B40(self, slot, setWanted);
    CPed_UpdateCombatStanceTimer_004FAD30(self);
    if (switched != 0) {
        bool hasFirearm = false;
        if (CCharacter_GetCurrentInventoryItem_00421A6F(self) &&
            CCharacter_GetCurrentInventoryItem_00421A6F(self)->classFlags == CLASS_WEAPON) {
            CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
            hasFirearm =
                CWeapon_GetClass_00603490((CWeapon*)((CWeaponCollectable*)item)->primaryShot) == WEAPON_CLASS_FIREARM;
        }
        if (!hasFirearm) {
            CPed_SetPedFlag_004F95C0(self, PED_AIMING, 0);
            self->playerFlags &= ~PLAYER_FLAG_2000;
            CPlayer_SetTargetPitch_0059D690(self, FLT_MAX);
            self->playerFlags &= ~PLAYER_FLAG_4000000;
            CPlayer_ClearLockTarget_005A7150(self);
        }
    }

    if (slot == 1 || oldSlotClass == 1) {
        CPlayer_UpdateHolsterStraps_00599640(self);
    }
    if (CPlayer_IsExecuting_005981B0(self) == 0 && CPlayer_IsExecutionPending_005981A0(self) == 0 &&
        self->inputs[INPUT_32] != 0) {
        CPlayer_UpdateLockTarget_0041F091(self, 1);
    }
    return switched;
}

// Moving (body states 6 and 7): widens the crosshair with the speed, slows the animation to the stick while
// aiming, and holds stamina recovery back while sprinting.
// @fn 0x005B3AC0 void(ecx)
extern "C" void CPlayer_UpdateBodyMove_005B3AC0(CPlayer* self)
{
    CPed_UpdateBodyMove_0050E780(self);

    self->crosshairSpread = PlayerType(self)->crosshairSizes.x;
    if (CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) || CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim)) {
        self->crosshairSpread = PlayerType(self)->crosshairSizes.z;
    } else if (CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(self->m_pBodyAnim)) {
        self->crosshairSpread = PlayerType(self)->crosshairSizes.y;
    }

    if (self->pedFlags & PED_AIMING) {
        float stick = (float)sqrt(MoveInputSquared(self));
        float speedScale = (float)(stick * 0.75 + 0.25);
        if (speedScale > 1.0f) {
            speedScale = 1.0f;
        }
        self->m_pBodyAnim->m_speedScale = speedScale;
    }

    CPlayer_UpdateSlopePitch_005A0EB0(self);
    if (CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim)) {
        self->staminaDelay = PlayerType(self)->staminaRecoveryPause;
    }
}

// Drawing back to throw (body state 1F): the body animation waits until it has blended in, then runs so that it
// takes the type's throw charge time, and the torso's charge animation gives it its time.
// @fn 0x005B3D50 void(ecx)
extern "C" void CPlayer_UpdateBodyCombatStanceFireCharge_005B3D50(CPlayer* self)
{
    CAnimBlendAssociation* anim = CurrentBodyAnim(self->m_pBodyAnim);
    float speed;
    if (anim->blendAmount < 0.99f) {
        speed = 0.0f;
    } else {
        speed = TotalTime(anim) / PlayerType(self)->throwChargeTime;
    }
    CAnimBlendAssociation_SetSpeed_004AABA0(anim, speed, 0);

    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    if (torso->m_state == TT_FIRE_CHARGE1 || torso->m_state == TT_FIRE_CHARGE2) {
        float time = ((CAnimBlendAssociation*)torso->m_pCurAnim)->currentTime;
        if (TotalTime(anim) <= time) {
            time = TotalTime(anim);
        }
        CAnimBlendAssociation_SetCurrentTime_004AAA10(anim, time);
    }
    CPed_SetCombatStanceTimer_00503280(self, 1);
}

// Leaning out from a wall to shoot (body state 37). Once out: shows the scope or the crosshair, lets the stick
// leave the wall, and keeps the lock target up to date only while still leaning out.
// @fn 0x005B3FA0 void(ecx)
extern "C" void CPlayer_UpdateBodyWallFire_005B3FA0(CPlayer* self)
{
    CPed_UpdateBodyWallFire_0050F4C0(self);

    CPedBodyAnim_t* body = self->m_pBodyAnim;
    bool playsForwards = CurrentBodyAnim(body)->speed >= 0.0f;
    self->crosshairSpread = 0.0f;

    if (IsWallFireOver(body) && !(self->pedFlags & PED_FLAG_1000000)) {
        if (CCollectable_IsScopedWeapon_00526AA0(CCharacter_GetCurrentInventoryItem_00421A6F(self))) {
            int32_t type = CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self));
            SetScopeOverlayType_0053E100(type == ITEM_CROSSBOW ? 1 : 0);
            ShowScopeOverlay_0053E0A0();
        } else if (CPed_HasFirearm_004F89A0(self) || CPed_IsHoldingItemType6_004F8AA0(self)) {
            SetCrosshairVisible_0053E040(1, true);
        }
    }

    if (!(self->playerFlags & PLAYER_WALL_COVER_MOVING) && IsWallFireOver(self->m_pBodyAnim) &&
        (self->pedFlags & PED_AIMING) && MoveInputSquared(self) > 0.95f) {
        CPed_LeaveWallCover_00505360(self, 0, 0);
    }

    if (AT(int32_t, self, 0x1134) != 0 && (CPed_HasFirearm_004F89A0(self) || CPed_IsHoldingItemType6_004F8AA0(self))) {
        if (!playsForwards || IsWallFireOver(self->m_pBodyAnim)) {
            CPlayer_ClearLockTarget_005A7150(self);
        } else {
            CPlayer_UpdateLockTarget_0041F091(self, 1);
            if (self->playerFlags & PLAYER_LOCKED_ON) {
                AT(int32_t, self, 0x3AC) = 0;
            }
        }
    }
}

// Aiming (torso states 1 and 2): shows the scope or the crosshair once the weapon is up.
// @fn 0x005B44F0 void(ecx)
extern "C" void CPlayer_UpdateTorsoAim_005B44F0(CPlayer* self)
{
    CPed_UpdateTorsoAim_0050D510(self);
    AT(uint8_t, self, 0x1024) = 1;
    bool alwaysReady = IsCrawlingAfterDive_00515260(self) || self->pedState == PEDSTATE_5;

    if (!(self->pedFlags & PED_AIMING)) {
        return;
    }
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    if (torso->m_state != TT_AIM1 && torso->m_state != TT_AIM2) {
        return;
    }
    if (torso->stateAnim[torso->m_state] < TORSO_ANIM_AIM_FIRST) {
        return;
    }
    if (!alwaysReady && torso->stateDone == 0 && !CPedTorsoAnim_t_WasAiming_005B3900(torso) &&
        !CPedTorsoAnim_t_WasFiring_005B3920(torso) && !CPedTorsoAnim_t_WasReloading_005B3940(torso)) {
        return;
    }

    if (CCollectable_IsScopedWeapon_00526AA0(CCharacter_GetCurrentInventoryItem_00421A6F(self)) &&
        self->executionState != 4 && self->executionState != 3 && self->executionState != 5) {
        ShowScopeOverlay_0053E0A0();
        if (CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self)) == ITEM_CROSSBOW) {
            SetScopeOverlayType_0053E100(1);
        }
    } else if (CPed_HasFirearm_004F89A0(self)) {
        SetCrosshairVisible_0053E040(1, true);
    }
}

// Firing (torso state 3): plays the shotgun's own animation in time with the torso and keeps the scope or the
// crosshair up. Does nothing in the first two seconds of the game.
// @fn 0x005B45F0 void(ecx)
extern "C" void CPlayer_UpdateTorsoFire_005B45F0(CPlayer* self)
{
    if ((float)(g_GameTimeMs_006ECE6C / 1000.0) < 2.0f) {
        return;
    }
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self)) {
        CWeaponCollectable* item = (CWeaponCollectable*)CCharacter_GetCurrentInventoryItem_00421A6F(self);
        CWeapon* weapon = (CWeapon*)item->primaryShot;
        if (CCollectable_IsShotgun_00526B20(item) && item->animAssociation) {
            float time = ((CAnimBlendAssociation*)self->m_pTorsoAnim->m_pCurAnim)->currentTime;
            CAnimBlendAssociation_Start_004AAB80((CAnimBlendAssociation*)item->animAssociation, time);
        }
        if (CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_FIREARM) {
            CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
            if ((self->pedFlags & PED_AIMING) && torso->m_state == TT_FIRE &&
                torso->stateAnim[TT_FIRE] >= TORSO_ANIM_FIRE_FIRST) {
                if (CCollectable_IsScopedWeapon_00526AA0(item) && !CPed_IsCrouching_00430B41(self)) {
                    ShowScopeOverlay_0053E0A0();
                    if (CCollectable_GetType_00526960(item) == ITEM_CROSSBOW) {
                        SetScopeOverlayType_0053E100(1);
                    }
                } else {
                    SetCrosshairVisible_0053E040(1, true);
                }
            }
            int32_t bodyState = self->m_pBodyAnim->currentState;
            if (bodyState < BT_WALL_TRANSITION || bodyState > BT_WALL_FIRE) {
                CPed_SetCombatStanceTimer_00503280(self, 1);
            }
        }
    }
    CPed_UpdateTorsoFire_0050FC90(self);
}

// Puts the buttons of an execution on the HUD, one box per prompt; without a save profile exec type only the
// boxes are set up.
// @fn 0x005B5D60 void(ecx,s0,s1)
extern "C" void ExecutionData_t_ShowPrompts_005B5D60(ExecutionData_t* self, int32_t weapon, int32_t level)
{
    int32_t execution = level + weapon * 4;
    uint32_t boxCount = GetExecutionData()->promptCount[execution];
    ExecutionFrame_SetBoxCount_005580D0(
        HudManager_t_GetItem_00559EF0(HudManager_t_GetInstance_0041CD6C(), HUD_EXECUTION_FRAME), boxCount);

    if (g_SaveProfile_007604B0->execType != 0) {
        for (uint32_t i = 0; i < (uint32_t)GetExecutionData()->promptCount[execution]; i++) {
            if (i < MAX_PROMPT_BUTTONS) {
                int32_t button = ExecutionData_t_GetPrompt_005B5B60(GetExecutionData(), weapon, level, i)->gesture;
                HudManager_t_ShowExecutionButton_0055A200(HudManager_t_GetInstance_0041CD6C(), i, button);
            }
            HudManager_t_SetExecutionButtonState_0055A230(HudManager_t_GetInstance_0041CD6C(), i, 0);
        }
    }
    self->started = true;
}
