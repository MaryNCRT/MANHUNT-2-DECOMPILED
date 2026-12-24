// CPed: small state queries and setters (crouching, tranquilliser, collision shapes, falls), and
// the CallBody.../CallTorso... trampolines of the ped's state tables.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/JitterEffect_t.h"

extern "C" {
extern CPed* g_DeadPeds_00758694[5];
extern uint32_t g_GameTimeMs_006ECE6C;

// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);  // body states 6, 7, 34, 35, 44, or the ped's byte 729 is set
// The current body animation, else the first one still blending, else the previous one.
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x004937C0 eax(ecx,s0,s1)
int32_t CPedTorsoAnim_t_PlayIdleAnim_004937C0(CPedTorsoAnim_t* self, int32_t animId, float* duration);
// @abi 0x0041D416 void(ecx)
void CPedTorsoAnim_t_UpdateCurrentState_0041D416(CPedTorsoAnim_t* self);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x0053E4C0 void(s0)
void SetDrugFilter_0053E4C0(int32_t enable);
word_t SetAllFlags_005AF060(word_t a1);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x004D0DF0 void(ecx,s0)
void CColData_SetMatrix_004D0DF0(CColData* self, Matrix* matrix);
void CColData_IgnoreNonPedEntities_004D0EF0(CColData* self);
void CColData_CollideAllEntities_004D0F00(CColData* self);
// @abi 0x004D1FE0 void(ecx)
void CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004D2FB0 void(ecx)
void CColData_SavePreviousPosition_004D2FB0(CColData* self);
// @abi 0x007D8DD0 eax(ecx,s0:b)
int32_t CColData_OverlapsWorld_007D8DD0(CColData* self, bool testLines);
// @abi 0x007D8E30 eax(ecx,s0)
int32_t CColData_OverlapsEntities_007D8E30(CColData* self, uint32_t classMask);
word_t Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
void* JitterEffect_t_JitterEffect_t_005F7E70(JitterEffect_t* self, word_t entity, word_t kind);
}

static const uint32_t CLASS_PLAYER = 0x20F;

// Plays a torso idle animation and returns 1 if it started; *duration gets its length.
// The twelve variants 1A9-1B4 are kept in step with the body: while the ped is moving they start
// only if the body animation has just begun, and continue from its time; otherwise nothing plays,
// but it still counts as started, with length 0.
// @fn 0x004F8C70 eax(ecx,s0,s1)
extern "C" int32_t CPed_PlayTorsoIdleAnim_004F8C70(CPed* self, int32_t animId, float* duration)
{
    if ((uint32_t)(animId - 0x1A9) > 0xB) {
        return CPedTorsoAnim_t_PlayIdleAnim_004937C0(self->m_pTorsoAnim, animId, duration);
    }
    if (CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) == 0) {
        *duration = 0.0f;
        return 1;
    }

    CAnimBlendAssociation* bodyAnim = CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim);
    if (bodyAnim->currentTime < 0.2f && CPedTorsoAnim_t_PlayIdleAnim_004937C0(self->m_pTorsoAnim, animId, duration) != 0) {
        CPedTorsoAnim_t_UpdateCurrentState_0041D416(self->m_pTorsoAnim);
        float time = bodyAnim->currentTime;
        CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)self->m_pTorsoAnim->m_pCurAnim, time);
        return 1;
    }
    return 0;
}

// Body states 38-3C are the ones that carry a corpse.
// @fn 0x004F8D50 eax(ecx)
extern "C" int32_t CPed_IsCarryingDeadBody_004F8D50(CPed* self)
{
    int32_t state = self->m_pBodyAnim->currentState;
    return state >= 0x38 && state <= 0x3C;
}

// @fn 0x004F8D70 eax(ecx)
extern "C" int32_t CPed_IsCrouching_004F8D70(CPed* self)
{
    switch (self->m_pBodyAnim->currentState) {
    case 0x44:
    case 0x46:
    case 0x47:
    case 0x48:
    case 0x49:
        return 1;
    default:
        return 0;
    }
}

// @fn 0x0042E11D al(ecx)
extern "C" bool CPed_IsCrawling_0042E11D(CPed* self)
{
    return self->m_pBodyAnim->currentState == 0x45;
}

// @fn 0x004F8F30 void(ecx)
extern "C" void CPed_RemoveFromDeadPedList_004F8F30(CPed* self)
{
    for (int i = 0; i < 5; i++) {
        if (g_DeadPeds_00758694[i] == self) {
            g_DeadPeds_00758694[i] = nullptr;
            return;
        }
    }
}

// Ends the tranquilliser effect: for the player the drugged screen filter is switched off,
// anyone else who is not down finishes the pending weapon switch.
// @fn 0x004F8F50 void(ecx)
extern "C" void CPed_ClearTranqEffect_004F8F50(CPed* self)
{
    self->tranqEndTime = 0.0f;
    self->tranqHits = 0;
    if (self->classFlags == CLASS_PLAYER) {
        SetDrugFilter_0053E4C0(0);
        SetAllFlags_005AF060(1);  // the camera's collision flags
    } else if (CPedBodyAnim_t_IsFallenOrDying_00427261(self->m_pBodyAnim) == 0) {
        CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch
    }
}

// @fn 0x004F8FA0 eax(ecx)
extern "C" int32_t CPed_CanBeTranqed_004F8FA0(CPed* self)
{
    return self->classFlags != CLASS_PLAYER && (self->pedFlags & 0x10) == 0 && (self->flags308 & 1) == 0 && self->tranqHits == 0;
}

// Forgets a footprint effect that is being destroyed.
// @fn 0x004F90E0 void(ecx,s0)
extern "C" void CPed_ClearFootprintFxRef_004F90E0(CPed* self, void* fx)
{
    for (int i = 0; i < 4; i++) {
        if (self->footprintFx[i] == fx) {
            self->footprintFx[i] = nullptr;
        }
    }
}

// Switches to one of the six collision shapes (6 and up mean standing), handing over the old
// shape's matrix and settings.
// @fn 0x004F9130 void(ecx,s0)
extern "C" void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape)
{
    CColData* previous = (CColData*)self->collisionObject;
    if (shape < 6) {
        self->collisionShape = shape;
        self->collisionObject = self->collisionShapes[shape];
    } else {
        self->collisionShape = 0;
        self->collisionObject = self->collisionShapes[0];
    }

    CColData* current = (CColData*)self->collisionObject;
    if (previous != current) {
        CColData_SetMatrix_004D0DF0(current, previous->matrix);
        ((CColData*)self->collisionObject)->useBoxTest = previous->useBoxTest;
        AT(uint32_t, self->collisionObject, 0x30) = AT(uint32_t, previous, 0x30);
    }

    if (AT(int32_t, self, 0xF38) != 0) {
        CColData_IgnoreNonPedEntities_004D0EF0((CColData*)self->collisionObject);
    } else {
        CColData_CollideAllEntities_004D0F00((CColData*)self->collisionObject);
    }
    CColData_UpdateFromMatrix_004D1FE0((CColData*)self->collisionObject);
    CColData_SavePreviousPosition_004D2FB0((CColData*)self->collisionObject);
}

// True if the given crouch/crawl transition shape would touch the world or another entity.
// @fn 0x004F91C0 al(ecx,s0)
extern "C" bool CPed_IsTransitionShapeBlocked_004F91C0(CPed* self, int32_t shape)
{
    CColData_UpdateFromMatrix_004D1FE0((CColData*)self->transitionShapes[shape]);
    CColData_SavePreviousPosition_004D2FB0((CColData*)self->transitionShapes[shape]);
    if (CColData_OverlapsWorld_007D8DD0((CColData*)self->transitionShapes[shape], true) != 0) {
        return true;
    }
    return CColData_OverlapsEntities_007D8E30((CColData*)self->transitionShapes[shape], 0x127210) != 0;
}

// Remembers the ped state to return to after climbing (state 14); ignored while climbing.
// @fn 0x004F93B0 void(ecx,s0)
extern "C" void CPed_SetStateBeforeClimb_004F93B0(CPed* self, int32_t state)
{
    if (self->pedState != 0x14) {
        AT(int32_t, self, 0x2A4) = state;
    }
}

// @fn 0x004F9420 void(ecx,s0:b,s1)
extern "C" void CPed_SetForcedStandAnim_004F9420(CPed* self, uint8_t enable, int32_t animId)
{
    self->forcedStandAnim = enable != 0 ? animId : 0x820;  // 820 = none
}

// Moves the execution to state 3, unless this is the player and his target has flag 400.
// @fn 0x004F9450 void(ecx)
extern "C" void CPed_SetExecutionState3_004F9450(CPed* self)
{
    if ((self->classFlags & CLASS_PLAYER) == CLASS_PLAYER) {
        CPed* target = (CPed*)((CPlayer*)self)->executionTarget;
        if (target != nullptr && (target->flags308 & 0x400) != 0) {
            return;
        }
    }
    self->executionState = 3;
}

// Crawling switches off the held weapon's light cone (map 796F90); this remembers whether it was
// on (1) or not (2) so that standing up can switch it on again. The first note stays until it is
// taken.
// @fn 0x004F9490 void(ecx,s0:b)
extern "C" void CPed_NoteWeaponFlag_004F9490(CPed* self, uint8_t isSet)
{
    if (AT(int32_t, self, 0xEF8) == 0) {
        AT(int32_t, self, 0xEF8) = isSet == 1 ? 1 : 2;
    }
}

// Takes the note above and says whether the light cone was on.
// @fn 0x004F94B0 al(ecx)
extern "C" bool CPed_TakeWeaponFlagNote_004F94B0(CPed* self)
{
    bool wasSet = AT(int32_t, self, 0xEF8) == 1;
    AT(int32_t, self, 0xEF8) = 0;
    return wasSet;
}

// @fn 0x004F94D0 void(ecx)
extern "C" void CPed_StampFallTime_004F94D0(CPed* self)
{
    self->fallTime = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
}

// More than eight seconds since the fall began.
// @fn 0x004F9500 al(ecx)
extern "C" bool CPed_IsFallTimedOut_004F9500(CPed* self)
{
    double limit = (double)self->fallTime + 8.0;
    float now = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
    return now > limit;
}

// Gives the ped a ghosting jitter effect, or frees it. An effect that is already there leaks
// when it is switched on twice, as in the original.
// @fn 0x004F9540 void(ecx,s0:b)
extern "C" void CPed_SetJitterEffect_004F9540(CPed* self, uint8_t enable)
{
    if (enable == 0) {
        Mem_Free_00580EF0(AT(void*, self, 0xF0C));
        AT(void*, self, 0xF0C) = nullptr;
        return;
    }

    word_t kind = self->classFlags == CLASS_PLAYER ? 2 : 1;
    void* effect = (void*)Mem_Alloc_00580ED0(0x1C);
    if (effect != nullptr) {
        effect = JitterEffect_t_JitterEffect_t_005F7E70((JitterEffect_t*)effect, (word_t)self, kind);
    }
    AT(void*, self, 0xF0C) = effect;
}

// @fn 0x004F95C0 void(ecx,s0,s1)
extern "C" void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on)
{
    if (on != 0) {
        self->pedFlags |= mask;
    } else {
        self->pedFlags &= ~mask;
    }
}

// The rest are the entries of the state tables near 65EFBC: each calls the ped's virtual
// update for one body or torso state.

// @fn 0x004F95E0 void(ecx)
extern "C" void CallBodyDodgeCenter_004F95E0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x134), self);
}

// @fn 0x004F95F0 void(ecx)
extern "C" void CallBodyJumpLaunch_004F95F0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xB8), self);
}

// @fn 0x004F9600 void(ecx)
extern "C" void CallBodyCrouchDown_004F9600(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x144), self);
}

// @fn 0x004F9610 void(ecx)
extern "C" void CallBodyClimbBaseDismount_004F9610(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xC8), self);
}

// @fn 0x004F9620 void(ecx)
extern "C" void CallBodyCrouchTurn_004F9620(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x154), self);
}

// @fn 0x004F9630 void(ecx)
extern "C" void CallBodyCombatStanceTransition_004F9630(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xD8), self);
}

// @fn 0x004F9640 void(ecx)
extern "C" void CallBodyAccelerate_004F9640(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x164), self);
}

// @fn 0x004F9650 void(ecx)
extern "C" void CallBodyCombatStanceFireCharge_004F9650(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xE8), self);
}

// @fn 0x004F9660 void(ecx)
extern "C" void CallTorsoFireCharge_004F9660(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x174), self);
}

// @fn 0x004F9670 void(ecx)
extern "C" void CallBodyFallFlail_004F9670(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xF8), self);
}

// @fn 0x004F9680 void(ecx)
extern "C" void CallTorsoHold_004F9680(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x184), self);
}

// @fn 0x004F9690 void(ecx)
extern "C" void CallBodyFallDieDamage_004F9690(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x108), self);
}

// @fn 0x004F96A0 void(ecx)
extern "C" void CallBodyTurnBig_004F96A0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x8C), self);
}

// @fn 0x004F96B0 void(ecx)
extern "C" void CallTorsoUnholster_004F96B0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x194), self);
}

// @fn 0x004F96C0 void(ecx)
extern "C" void CallBodyWallStand_004F96C0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x118), self);
}

// @fn 0x004F96D0 void(ecx)
extern "C" void CallBodyIdleLoop_004F96D0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x9C), self);
}

// @fn 0x004F96F0 void(ecx)
extern "C" void CallBodyDeadCarryDrop_004F96F0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x128), self);
}

// @fn 0x004F9700 void(ecx)
extern "C" void CallBodyPickup_004F9700(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xAC), self);
}

// @fn 0x004F9710 void(ecx)
extern "C" void CallBodyDodgeRight_004F9710(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x138), self);
}

// @fn 0x004F9720 void(ecx)
extern "C" void CallBodyJumpGlide_004F9720(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xBC), self);
}

// @fn 0x004F9730 void(ecx)
extern "C" void CallBodyCrouch_004F9730(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x148), self);
}
