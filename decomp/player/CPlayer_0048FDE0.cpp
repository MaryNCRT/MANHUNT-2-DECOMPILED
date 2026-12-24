// CPlayer: small state tests and setters - aiming, scope, stamina, executions, crouching, inventory -
// with the bouquet (hand item models) and torso animation helpers that sit between them.
#include <float.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Bouquet_t.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/Neo_StreamedAnimationManager.h"
#include "mh2/classes/SavedSlot_t.h"
#include "mh2/classes/ScreenSplatPool_t.h"
#include "mh2/classes/cAI_Manager_t.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_AIMING = 0x1,  // (?) a lock mode at +1190 only counts while this is set
    PLAYER_RECOILING = 0x80,
    PLAYER_FROZEN = 0x200,
    PLAYER_SCOPE_CHANGED = 0x4000,  // (?) set when the scope overlay goes up or down
    PLAYER_FREE_LOOK_ENDED = 0x8000,  // (?)
    PLAYER_FREE_LOOK = 0x40000,
    PLAYER_CARRYING_BODY = 0x200000,
    PLAYER_FALLING = 0x10000000,
    PLAYER_WEAPON_SWITCH_HELD = 0x20000000,  // inventory switches only set wantedSlot
};

enum : uint32_t {
    PED_AIMING = 0x200,  // CPed::pedFlags (?)
    PED_FLAG_1000000 = 0x1000000,
    ENTITY_FLAG_FROZEN = 0x8,  // CEntity::flags
};

enum : int32_t {
    PEDSTATE_12 = 0x12,  // carriedEntity is only valid here
    PEDSTATE_13 = 0x13,
    SHAPE_CROUCH_TO_STAND = 6,
    NUM_SAVED_SLOTS = 6,
    NUM_STAMINA_BANDS = 10,
};

extern "C" {
// @abi 0x00526980 eax(ecx)
int32_t CCollectable_IsOneHandedGun_00526980(CCollectable* self);
// @abi 0x00526A10 eax(ecx)
int32_t CCollectable_IsTwoHandedGun_00526A10(CCollectable* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00527320 eax(ecx)
int32_t CWeaponCollectable_GetAnimGroup_00527320(CCollectable* self);
// @abi 0x004E4A00 void(ecx)
void CEntity_OnRemoved_004E4A00(CEntity* self);
// @abi 0x004E1D20 void(ecx,s0)
void CEntity_SetHealth_004E1D20(CEntity* self, float health);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);
// @abi 0x004F67B0 void(ecx)
void CCharacter_UpdateLighting_004F67B0(CCharacter* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x005727F0 eax(ecx)
int32_t CInventory_GetBestWeaponSlot_005727F0(void* self);

// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004F8A00 eax(ecx)
int32_t CPed_IsHoldingTwoHandedGun_004F8A00(CPed* self);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x004F7E00 eax(ecx,s0)
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F8050 void(ecx)
void CPed_UpdateHeading_004F8050(CPed* self);
// @abi 0x004F91C0 al(ecx,s0)
bool CPed_IsTransitionShapeBlocked_004F91C0(CPed* self, int32_t shape);
// @abi 0x004FE130 void(ecx)
void CPed_UpdateTorsoState_004FE130(CPed* self);
// @abi 0x004FF6D0 void(ecx)
void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t enable);
// @abi 0x00506BE0 eax(ecx,s0,s1)
int32_t CPed_SwitchToInventorySlot_00506BE0(CPed* self, int32_t slot, int32_t a2);
// @abi 0x00506DE0 void(ecx)
void CPed_FinishWeaponSwitch_00506DE0(CPed* self);
// @abi 0x0050B750 eax(ecx)
int32_t CPed_UpdateFalling_0050B750(CPed* self);
// @abi 0x004922B0 void(ecx)
void CPedTorsoAnim_t_StartHoldSneakRun_004922B0(CPedTorsoAnim_t* self);
// @abi 0x004930C0 void(ecx,s0)
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t a1);
// @abi 0x00516850 al(s0)
bool EndCrouch_00516850(CPedBodyAnim_t* bodyAnim);

// @abi 0x0051F510 void(ecx,s0)
void CAutoPed_Spawn_0051F510(CAutoPed* self, Matrix* matrix);
// @abi 0x0051E660 eax(ecx)
int32_t CAutoPed_HasChangedNavRoom_0051E660(CAutoPed* self);
// @abi 0x00598190 eax(ecx)
word_t CPlayer_GetExecuting_00598190(CPlayer* self);

// @abi 0x0041CD6C eax()
HudManager_t* HudManager_t_GetInstance_0041CD6C();
// @abi 0x00559EB0 al(ecx,s0)
bool HudManager_t_IsItemBlinking_00559EB0(HudManager_t* self, int32_t item);
// @abi 0x00427FF6 eax(ecx)
int32_t cAI_Manager_t_IsPlayerSpotted_00427FF6(cAI_Manager_t* self);
// @abi 0x005B73E0 void(ecx)
void ScreenSplatPool_t_Reset_005B73E0(ScreenSplatPool_t* self);
void ShowScopeOverlay_0053E0A0();
void HideScopeOverlay_0053E0B0();
// @abi 0x005AF710 void(ecx)
void StopFreeLook_005AF710(void* self);
// @abi 0x00547D20 eax()
word_t SaveProfile_t_GetAimSensitivity_00547D20();
// @abi 0x00547D10 eax()
word_t GetInvertAim_00547D10();
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec3* axis, float angle);
// @abi 0x0057E080 void(ecx,s0,s1,s2)
void Matrix_GetEulerAngles_0057E080(Matrix* self, float* a1, float* a2, float* a3);
// @abi 0x005864A0 eax(ecx,s0,s1)
int32_t StreamedAnimationManager_RequestAnimation_005864A0(Neo_StreamedAnimationManager* self, int32_t group, int32_t index);
// @abi 0x005C3BD0 eax(s0)
word_t SetPaused_005C3BD0(word_t paused);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x0054C1C0 void(s0)
void Inventory_RequestSlot_0054C1C0(word_t slot);

extern cAI_Manager_t g_AiManager_006E5F78;
extern ScreenSplatPool_t g_ScreenSplatPool_0077D788;
extern Neo_StreamedAnimationManager* g_StreamedAnimationManager_00789470;
extern void* g_Camera_00789488;
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_GameState_006D3834;  // 1 while playing (?)
extern int32_t g_Unknown_007894A4;

extern float g_MaxLookSensitivity_006D0C8C;
extern float g_ViewScale_00788C4C;  // back to 1 when the scope goes down; zoom factor (?)
extern float g_Unknown_0076E37C;
extern float g_Unknown_00789544;
extern bool g_Unknown_006D02CD;
extern float g_ThrowablePitch_0076E5C8;
extern float g_FirearmPitch_006D02A4;
extern float g_BasePitch_006D029C;
extern float g_PitchOffset_0076F4F8;

extern float g_MaxStress_006F901C;
extern float g_StaminaBands_006D0B78[NUM_STAMINA_BANDS];  // rising upper limits
extern float g_ExecutionHealth_006D0B1C[][3];  // health won, [first argument][second argument]

extern int32_t g_SavedPlayTime_0076E458;  // (?)
extern SavedSlot_t g_SavedInventory_0076E460[NUM_SAVED_SLOTS];
extern bool g_Unknown_0076E5B3;  // like g_Paused, stops the game clock
}

// Distance to the current target, or FLT_MAX without one.
// @fn 0x0048FDE0 st0(ecx)
extern "C" float CPlayer_GetTargetDistance_0048FDE0(CPlayer* self)
{
    if (self->CAutoPed::target != nullptr)
        return AT(float, self, 0x103C);
    return FLT_MAX;
}

// The entity the player carries, or null unless he is in the carrying state.
// @fn 0x004F74F0 eax(ecx)
extern "C" void* CPlayer_GetCarriedEntity_004F74F0(CPlayer* self)
{
    if (self->pedState == PEDSTATE_12)
        return self->carriedEntity;
    return nullptr;
}

// @fn 0x004F7510 eax(ecx)
extern "C" int32_t CPlayer_IsLockedOn_004F7510(CPlayer* self)
{
    return (self->playerFlags & PLAYER_AIMING) != 0 && AT(int32_t, self, 0x1190) == 1;
}

// Like CPlayer_IsLockedOn, for lock mode 0.
// @fn 0x004278F6 eax(ecx)
extern "C" int32_t CPlayer_IsTargetLockActive_004278F6(CPlayer* self)
{
    return (self->playerFlags & PLAYER_AIMING) != 0 && AT(int32_t, self, 0x1190) == 0;
}

// While input 31 is held, sets the spread the player's crosshair moves towards: the first
// CROSSHAIR_SIZES value when sneaking, else 0. Other peds are left alone.
// @fn 0x005162B0 void(s0,s1:b)
extern "C" void SetSneakNoise_005162B0(CPlayer* ped, uint8_t sneaking)
{
    if (ped->classFlags != 0x20F || ped->inputs[31] == 0)
        return;
    if (sneaking == 1)
        AT(float, ped, 0x1008) = ((CPlayerTypeData*)ped->typeData)->crosshairSizes.x;
    else
        AT(float, ped, 0x1008) = 0.0f;
}

// The bouquet item that matches the kind of entity: 1 throwable, 2 one-handed gun,
// 3 two-handed gun, 0 anything else. Null for no entity.
// @fn 0x00596C10 eax(ecx,s0)
extern "C" void* Bouquet_t_GetItemForEntity_00596C10(Bouquet_t* self, CEntity* entity)
{
    if (entity == nullptr)
        return nullptr;

    int index = 0;
    if ((entity->classFlags & 0x7001) == 0x7001) {
        index = 1;
    } else if ((entity->classFlags & 0x3001) == 0x3001) {
        CCollectable* weapon = (CCollectable*)entity;
        if (CCollectable_IsOneHandedGun_00526980(weapon) != 0)
            index = 2;
        else if (CCollectable_IsTwoHandedGun_00526A10(weapon) != 0)
            index = 3;
    }
    return self->items[index];
}

// Removes the four items.
// @fn 0x00596BD0 void(ecx)
extern "C" void Bouquet_t_Destroy_00596BD0(Bouquet_t* self)
{
    for (void*& item : self->items) {
        if (item != nullptr) {
            AT(int32_t, item, 0x1C0) = 0;
            CEntity_OnRemoved_004E4A00((CEntity*)item);
            item = nullptr;
        }
    }
    self->ready = false;
}

// Gives the character (a body being put down) an ambient colour to blend to and updates its lighting.
// @fn 0x00597DF0 void(ecx,s0:4)
extern "C" void CCharacter_SetTargetAmbientColour_00597DF0(CCharacter* self, Vec4 colour)
{
    self->targetAmbientColour[0] = colour.x;
    self->targetAmbientColour[1] = colour.y;
    self->targetAmbientColour[2] = colour.z;
    self->targetAmbientColour[3] = colour.w;
    CCharacter_UpdateLighting_004F67B0(self);
}

// @fn 0x00597E20 eax(ecx)
extern "C" int32_t CPlayer_IsAimingAtTarget_00597E20(CPlayer* self)
{
    return (self->playerFlags & PLAYER_AIMING) != 0 && CPed_HasFirearm_004F89A0(self) != 0;
}

// Like CPlayer_IsLockedOn, for lock mode 2.
// @fn 0x00597E40 eax(ecx)
extern "C" int32_t CPlayer_IsInLockMode2_00597E40(CPlayer* self)
{
    return (self->playerFlags & PLAYER_AIMING) != 0 && AT(int32_t, self, 0x1190) == 2;
}

// Copies a requested state that is not the current one to +94, which AdvanceState reads.
// @fn 0x00597F60 void(ecx)
extern "C" void CPedTorsoAnim_t_KeepRequestedState_00597F60(CPedTorsoAnim_t* self)
{
    if (self->m_requestedState != self->m_state)
        AT(int32_t, self, 0x94) = self->m_requestedState;
}

// Maps the profile's sensitivity setting (sixteenths) to 0.2 .. the maximum.
// @fn 0x00597FE0 st0()
extern "C" float CPlayer_GetLookSensitivity_00597FE0()
{
    float setting = (float)((int32_t)SaveProfile_t_GetAimSensitivity_00547D20() * 0.0625);
    return (float)(((double)g_MaxLookSensitivity_006D0C8C - 0.2f) * setting + 0.2f);
}

// True while HUD item 0 blinks or the AI has spotted the player.
// @fn 0x00598020 eax()
extern "C" int32_t IsPlayerSpottedOrHudBlinking_00598020()
{
    return HudManager_t_IsItemBlinking_00559EB0(HudManager_t_GetInstance_0041CD6C(), 0)
        || cAI_Manager_t_IsPlayerSpotted_00427FF6(&g_AiManager_006E5F78) != 0;
}

// Freezes or releases the player: flags, collision and physics.
// @fn 0x00598060 void(ecx,s0)
extern "C" void CPlayer_SetFrozen_00598060(CPlayer* self, int32_t frozen)
{
    if (frozen != 0) {
        self->playerFlags |= PLAYER_FROZEN;
        self->flags |= ENTITY_FLAG_FROZEN;
    } else {
        self->playerFlags &= ~PLAYER_FROZEN;
        self->flags &= ~ENTITY_FLAG_FROZEN;
    }

    if (self->collisionObject != nullptr)
        AT(int32_t, self->collisionObject, 0x2C) = frozen;  // disabled

    if (frozen != 0) {
        CallThis<int32_t>(VFUNC(self->physics, 0x44), self->physics);
        CallThis<int32_t>(VFUNC(self->physics, 0x38), self->physics);
    } else {
        CallThis<int32_t>(VFUNC(self->physics, 0x3C), self->physics);
    }
}

// Raises the scope: shows its overlay, clears the screen splats and remembers the stick position.
// @fn 0x005980C0 void(ecx,s0)
extern "C" void CPlayer_StartScope_005980C0(CPlayer* self, int32_t enable)
{
    if (enable == 0)
        return;
    ShowScopeOverlay_0053E0A0();
    ScreenSplatPool_t_Reset_005B73E0(&g_ScreenSplatPool_0077D788);
    self->playerFlags |= PLAYER_SCOPE_CHANGED;
    AT(float, self, 0x1270) = AT(float, self, 0x498);
    AT(float, self, 0x1274) = AT(float, self, 0x49C);
}

// Lowers the scope.
// @fn 0x00598110 void(ecx)
extern "C" void CPlayer_StopScope_00598110(CPlayer* self)
{
    HideScopeOverlay_0053E0B0();
    if ((self->pedFlags & PED_AIMING) != 0 && self->m_pTorsoAnim->m_state != 0x10)
        self->playerFlags |= PLAYER_SCOPE_CHANGED;
    AT(bool, self, 0x1102) = false;
    g_ViewScale_00788C4C = 1.0f;
}

// True at most once every 3.5 seconds, or always while the ped flag is set.
// @fn 0x00598160 al(ecx)
extern "C" bool CPlayer_CanRepeatAction_00598160(CPlayer* self)
{
    if ((self->pedFlags & PED_FLAG_1000000) == 0) {
        uint32_t& lastTime = AT(uint32_t, self, 0x10F0);
        if (g_GameTimeMs_006ECE6C <= lastTime + 3500)
            return false;
        lastTime = g_GameTimeMs_006ECE6C;
    }
    return true;
}

// True during an execution, also while body state 30 still plays one of the animations 6CB to 79D.
// @fn 0x005981B0 eax(ecx)
extern "C" int32_t CPlayer_IsExecuting_005981B0(CPlayer* self)
{
    if (CPlayer_GetExecuting_00598190(self) != 0)
        return 1;
    const CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->currentState != 0x30)
        return 0;
    int32_t anim = bodyAnim->animIds[0x30];
    return anim >= 0x6CB && anim < 0x79E;
}

// Empties the inventory carried between levels.
// @fn 0x00598370 void()
extern "C" void CPlayer_ClearSavedInventory_00598370()
{
    for (SavedSlot_t& slot : g_SavedInventory_0076E460) {
        slot.itemName[0] = '\0';
        slot.headName[0] = '\0';
        slot.ammo = -1;
        AT(uint8_t, &slot, 0x34) = 0;
    }
    g_SavedPlayTime_0076E458 = 0;
    g_Unknown_0076E5B3 = false;
}

// Starts a recoil kick unless one is running; it is weaker when not aiming.
// The y part is computed and then zeroed, as in the original. The third argument is not used.
// @fn 0x005983D0 void(ecx,s0,s1,s2)
extern "C" void CPlayer_StartRecoil_005983D0(CPlayer* self, const Vec2* kick, float duration, int32_t)
{
    if ((self->playerFlags & PLAYER_RECOILING) != 0)
        return;

    Vec2& recoil = AT(Vec2, self, 0x1268);
    recoil.x = kick->x;
    recoil.y = kick->y;
    if ((self->pedFlags & PED_AIMING) == 0) {
        recoil.x = (float)(recoil.x * (double)0.3f);
        recoil.y = (float)(recoil.y * (double)0.3f);
    }
    self->playerFlags |= PLAYER_RECOILING;
    recoil.y = 0.0f;
    AT(float, self, 0x1264) = duration;  // total and remaining time (?)
    AT(float, self, 0x1260) = duration;
}

// Raises the stress level, up to its maximum.
// @fn 0x00598960 void(ecx,s0)
extern "C" void CPlayer_AddStress_00598960(CPlayer* self, float amount)
{
    if (amount < 0.0f)
        return;
    float stress = (float)((double)amount + self->stress);
    self->stress = stress;
    if (g_MaxStress_006F901C < stress)
        self->stress = g_MaxStress_006F901C;
}

// Which of the ten stamina bands the player is in, 0 the most tired.
// @fn 0x005989B0 eax(ecx)
extern "C" int32_t CPlayer_GetStaminaBand_005989B0(CPlayer* self)
{
    for (int32_t band = 0; band < NUM_STAMINA_BANDS; band++) {
        if (g_StaminaBands_006D0B78[band] >= self->stamina)
            return band;
    }
    return NUM_STAMINA_BANDS - 1;
}

// With a two-handed gun, goes to the sneak-run hold when torso state C or D
// plays animation D9 or D1.
// @fn 0x00598B00 void(ecx)
extern "C" void CPlayer_TryHoldSneakRun_00598B00(CPlayer* self)
{
    const CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    auto playsHoldAnim = [torso](int32_t state) {
        return torso->m_state == state && (torso->stateAnim[state] == 0xD9 || torso->stateAnim[state] == 0xD1);
    };
    bool inStateC = playsHoldAnim(0xC);
    bool inStateD = playsHoldAnim(0xD);

    if (CPed_IsHoldingTwoHandedGun_004F8A00(self) != 0 && (inStateC || inStateD))
        CPedTorsoAnim_t_StartHoldSneakRun_004922B0(self->m_pTorsoAnim);
}

// Flips the vertical look input when the profile asks for it.
// @fn 0x00598B80 void(ecx)
extern "C" void CPlayer_ApplyInvertLook_00598B80(CPlayer* self)
{
    if (GetInvertAim_00547D10() != 0)
        AT(float, self, 0x4A4) = -AT(float, self, 0x4A4);
}

// Leaves free look: the body takes over the turn and the torso goes back to its normal state.
// @fn 0x00598EB0 void(ecx)
extern "C" void CPlayer_StopFreeLook_00598EB0(CPlayer* self)
{
    if ((self->playerFlags & PLAYER_FREE_LOOK) == 0)
        return;

    StopFreeLook_005AF710(self);
    self->playerFlags &= ~PLAYER_FREE_LOOK;

    int32_t bodyState = self->m_pBodyAnim->currentState;
    if (bodyState < 0x27 || bodyState > 0x2F)
        CPed_EndSeparateCollisionMatrix_004FF6D0(self);

    if (!self->keepHeading) {
        self->heading = (float)((double)self->turnDelta + self->heading);
        self->turnDelta = 0.0f;
    }
    CPed_UpdateHeading_004F8050(self);
    self->playerFlags |= PLAYER_FREE_LOOK_ENDED;

    int32_t torsoState = self->m_pTorsoAnim->m_state;
    if (torsoState == 0xC || torsoState == 0xD) {
        CPed_SetCombatStanceTimer_00503280(self, 0);
        CPed_UpdateTorsoState_004FE130(self);
        CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
        CEntityAnim_Update_004033CC(self->entityAnim, self);
    }
    g_Unknown_006D02CD = true;
    g_Unknown_00789544 = g_Unknown_0076E37C;
}

// Counts one get-up button press while that is active; enough of them clear the timer at +314 (?).
// @fn 0x00599110 void(ecx)
extern "C" void CPlayer_CountGetupPress_00599110(CPlayer* self)
{
    if (AT(uint8_t, self, 0x1394) == 0)
        return;
    int32_t& presses = AT(int32_t, self, 0x1398);
    presses++;
    if (presses >= ((CPlayerTypeData*)self->typeData)->getupButtonNumpress)
        AT(float, self, 0x314) = 0.0f;
}

// Stands the player up if there is room, unless he carries something or is in ped state 13.
// @fn 0x00599140 void(ecx)
extern "C" void CPlayer_TryEndCrouch_00599140(CPlayer* self)
{
    if (self->pedState == PEDSTATE_12 && self->carriedEntity != nullptr)
        return;
    if (!CPed_IsTransitionShapeBlocked_004F91C0(self, SHAPE_CROUCH_TO_STAND) && self->pedState != PEDSTATE_13)
        EndCrouch_00516850(self->m_pBodyAnim);
}

// Not while carrying a body.
// @fn 0x00599180 void(ecx)
extern "C" void CPlayer_FinishWeaponSwitch_00599180(CPlayer* self)
{
    if ((self->playerFlags & PLAYER_CARRYING_BODY) == 0)
        CPed_FinishWeaponSwitch_00506DE0(self);
}

// Sets the look pitch and turns bone 1001 by it.
// @fn 0x005991A0 void(ecx,s0)
extern "C" void CPlayer_SetPitch_005991A0(CPlayer* self, float pitch)
{
    self->pitch = pitch;
    Vec4 axis = {1.0f, 0.0f, 0.0f, 0.0f};
    void* bone = CPed_GetBoneNode_004F7E00(self, 1001);
    Matrix_Rotate_0057F6A0(&AT(Matrix, bone, 0x40), (const Vec3*)&axis, pitch);
}

// Places the player: spawns him there, attaches the camera and faces him along the matrix.
// @fn 0x005991F0 void(ecx,s0)
extern "C" void CPlayer_SetMatrix_005991F0(CPlayer* self, Matrix* matrix)
{
    CAutoPed_Spawn_0051F510(self, matrix);
    self->camera = g_Camera_00789488;

    float unused;  // the original passes one variable for both unwanted angles
    float angle;
    Matrix_GetEulerAngles_0057E080(matrix, &unused, &unused, &angle);
    float degrees = (float)((double)angle * 180.0 / (double)3.1415927f);
    CallThis<int32_t>(VFUNC(self, 0x1C0), self, degrees, 1);  // sets the heading
    AT(float, self, 0x1220) = 0.0f;
}

// @fn 0x00599260 eax(ecx)
extern "C" int32_t CPlayer_UpdateFalling_00599260(CPlayer* self)
{
    if (CPed_UpdateFalling_0050B750(self) == 0)
        return 0;
    self->playerFlags |= PLAYER_FALLING;
    return 1;
}

// True when the player aims freely with an item in hand, except item type 6E.
// The original leaves garbage in the upper bytes of eax on two of the "false" paths.
// @fn 0x00599290 al(ecx)
extern "C" bool CPlayer_IsFreeAiming_00599290(CPlayer* self)
{
    if (g_GameState_006D3834 != 1 || CCharacter_GetCurrentInventoryItem_00421A6F(self) == nullptr)
        return false;
    if ((self->pedFlags & PED_AIMING) == 0 || g_Unknown_007894A4 != 0)
        return false;
    return CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self)) != 0x6E;
}

// The pitch the view returns to, by the kind of item held.
// @fn 0x005994B0 st0(ecx)
extern "C" float CPlayer_GetDefaultPitch_005994B0(CPlayer* self)
{
    if (CPed_IsHoldingThrowable_004F8A20(self) != 0)
        return g_ThrowablePitch_0076E5C8;
    if (CPed_HasFirearm_004F89A0(self) != 0)
        return g_FirearmPitch_006D02A4;
    return (float)((double)g_PitchOffset_0076F4F8 + g_BasePitch_006D029C);
}

// True when the target is in act state F or 10 and less than 60 degrees off, as perception has it.
// @fn 0x005994F0 eax(ecx)
extern "C" int32_t CPlayer_IsTargetInActState15Or16Ahead_005994F0(CPlayer* self)
{
    const CAutoPed* target = self->CAutoPed::target;
    if (target == nullptr || (target->actState != 0x10 && target->actState != 0xF))
        return 0;
    return fabs(AT(float, self->perception, 0x11C)) < 60.0f;  // angle to the target, in degrees (?)
}

// Execution level, 0 to 2. From the gesture if one was made, else from how long the button was held;
// guns, execution types other than 0 and execution states 4 and 5 always give 2.
// @fn 0x00599840 eax(ecx)
extern "C" int32_t CPlayer_GetExecutionLevel_00599840(CPlayer* self)
{
    if (self->gestureMatched)
        return self->gestureLevel < 2 ? self->gestureLevel : 2;

    const CPlayerTypeData* typeData = (CPlayerTypeData*)self->typeData;
    // The original also tests for state 3 here, which can never be true at that point.
    if (self->executionState == 4 || self->executionState == 5)
        return 2;
    if (CPed_HasFirearm_004F89A0(self) != 0 || self->executionType != 0)
        return 2;
    if (typeData->executeStageTimes[0] > self->executionHoldTime)
        return 0;
    if (typeData->executeStageTimes[1] > self->executionHoldTime)
        return 1;
    return 2;
}

// Rewards an execution with health from the table, up to the type's hit points.
// @fn 0x005998D0 void(ecx,s0,s1)
extern "C" void CPlayer_AddExecutionHealth_005998D0(CPlayer* self, int32_t row, int32_t column)
{
    float health = (float)((double)g_ExecutionHealth_006D0B1C[row][column] + self->health);
    float maxHealth = (float)(uint32_t)((CTypeData*)self->typeData)->hitPoints;
    CEntity_SetHealth_004E1D20(self, maxHealth < health ? maxHealth : health);
}

// Requests the animation for a normal execution of executionTarget and pauses the game;
// the execution itself starts later.
// @fn 0x00599AE0 void(ecx)
extern "C" void CPlayer_PrepareExecution_00599AE0(CPlayer* self)
{
    AT(bool, self, 0x12E5) = AT(int32_t, self, 0x1184) != 0;  // copied back to +1184 at the start
    self->pendingTarget = self->executionTarget;
    self->pendingExecutionType = 0;
    AT(int32_t, self, 0x1180) = 0;
    self->environmentObject = nullptr;

    CCollectable* weapon = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    int32_t animGroup = CWeaponCollectable_GetAnimGroup_00527320(weapon);
    int32_t stage = CPlayer_GetExecutionLevel_00599840(self) + 1;

    const CEntity* victim = (CEntity*)self->executionTarget;
    if (AT(uint8_t, victim->typeData, 0x1418) != 0 && stage < 3)  // low byte of CHunterTypeData::executionsFail
        animGroup = 0x28;

    self->executionAnimHandle =
        StreamedAnimationManager_RequestAnimation_005864A0(g_StreamedAnimationManager_00789470, animGroup, stage);
    self->executionHeading = self->heading;
    self->startExecution = true;
    AT(bool, self, 0x102C) = false;
    SetPaused_005C3BD0(1);
}

// Fires entity event 10 when the player enters another nav room.
// @fn 0x00599B90 eax(ecx)
extern "C" int32_t CPlayer_HasChangedNavRoom_00599B90(CPlayer* self)
{
    int32_t changed = CAutoPed_HasChangedNavRoom_0051E660(self);
    if (changed != 0)
        TriggerEntityEvent_005DFCC0(self, 10);
    return changed;
}

// Takes the best weapon in hand and tells the inventory HUD.
// @fn 0x00599D50 void(ecx,s0)
extern "C" void CPlayer_SwitchToBestWeapon_00599D50(CPlayer* self, int32_t a1)
{
    if (self->inventory == nullptr)
        return;
    int32_t slot = CInventory_GetBestWeaponSlot_005727F0(self->inventory);
    CPed_SwitchToInventorySlot_00506BE0(self, slot, a1);
    Inventory_RequestSlot_0054C1C0(slot);
}

// Lets inventory switches through again and makes the one that was waiting.
// @fn 0x00599D80 void(ecx,s0)
extern "C" void CPlayer_ReleaseWeaponSwitch_00599D80(CPlayer* self, int32_t animate)
{
    self->playerFlags &= ~PLAYER_WEAPON_SWITCH_HELD;
    if (animate != 0)
        CPed_SwitchToInventorySlot_00506BE0(self, self->wantedSlot, 0);
    else
        CallThis<int32_t>(VFUNC(self, 0x78), self, self->wantedSlot, 1);
}
