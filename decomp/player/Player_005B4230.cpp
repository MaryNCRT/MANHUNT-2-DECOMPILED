// Player torso state handlers (reload, throw, block, melee), and the execution timing data:
// button prompts, rumble and blood events per weapon and execution level.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/BloodEvent_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/ExecutionData_t.h"
#include "mh2/classes/ExecutionPrompt_t.h"
#include "mh2/classes/HudManager_t.h"

extern "C" {
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x005100F0 void(ecx)
void CPed_UpdateTorsoMeleeAttack_005100F0(CPed* self);
// @abi 0x0050D6F0 void(ecx)
void CPed_UpdateTorsoGrab_0050D6F0(CPed* self);
// @abi 0x0050D560 void(ecx)
void CPed_UpdateTorsoFireCharge_0050D560(CPed* self);
// @abi 0x0050DB50 void(ecx)
void CPed_UpdateTorsoBlock_0050DB50(CPed* self);
// @abi 0x00510870 void(ecx)
void CPed_UpdateTorsoReload_00510870(CPed* self);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x00435386 void(ecx,s0,s1,s2,s3,s4,s5)
void CPlayer_SelectTarget_00435386(CPlayer* self, int32_t a1, float a2, float a3, float a4, float a5, float a6);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
// @abi 0x00526AA0 eax(ecx)
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
void ShowScopeOverlay_0053E0A0();
void SetScopeOverlayType_0053E100(uint8_t type);
// @abi 0x0053E040 void(s0,s1:b)
void SetCrosshairVisible_0053E040(int32_t visible, bool a2);
// @abi 0x0041CD6C eax()
HudManager_t* HudManager_t_GetInstance_0041CD6C();
// @abi 0x0055A210 void(ecx,s0)
void HudManager_t_HideExecutionButton_0055A210(HudManager_t* self, uint32_t button);
// @abi 0x0055A220 void(ecx)
void HudManager_t_ResetExecutionButtons_0055A220(HudManager_t* self);

// Lock-on limits handed to CPlayer_SelectTarget (?)
extern float g_006D0230;
extern float g_006D0260;
extern int32_t g_LockTurnTime_006D0248;
extern float g_GrappleReach_006991D4;
extern float g_GrappleMaxAimAngle_006991DC;
}

enum {
    kExecutionWeapons = 86,
    kExecutionLevels = 4,
    kPromptsPerExecution = 12,
    kRumblesPerExecution = 15,
    kBloodEventsPerExecution = 25,
};

static CAnimBlendAssociation* CurrentTorsoAnim(CPed* ped)
{
    return (CAnimBlendAssociation*)ped->m_pTorsoAnim->m_pCurAnim;
}

// Half way through torso animation 0x197 or 0x198, flips flag 0x20 of the ped being acted on,
// tells its script, and lets go of it.
// @fn 0x005B4230 void(ecx)
extern "C" void CPlayer_UpdateTorsoToggleFlag20_005B4230(CPlayer* self)
{
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    CPed* other = AT(CPed*, self, 0x1188);
    if ((torso->stateAnim[26] == 0x197 || torso->stateAnim[26] == 0x198) && other != nullptr) {
        CAnimBlendAssociation* anim = CurrentTorsoAnim(self);
        double halfTime = ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime * 0.5;
        if (halfTime <= anim->currentTime) {
            CPed_SetPedFlag_004F95C0(other, 0x20, (other->pedFlags & 0x20) == 0);
            other = AT(CPed*, self, 0x1188);
            TriggerEntityEvent_005DFCC0(other, (other->pedFlags & 0x20) != 0 ? 0x51 : 0x52);
            AT(CPed*, self, 0x1188) = nullptr;
        }
    }
    NullStub_004E1150();
}

// Melee attack: early in the swing, picks the target to turn to.
// @fn 0x005B42C0 void(ecx)
extern "C" void CPlayer_UpdateTorsoMeleeAttack_005B42C0(CPlayer* self)
{
    CPed_UpdateTorsoMeleeAttack_005100F0(self);
    if ((self->playerFlags & 1) == 0 && CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) == 0 &&
        AT(float, self, 0x4B8) == 0.0f && CurrentTorsoAnim(self)->currentTime < 0.2f) {
        CPlayer_SelectTarget_00435386(self, 1, g_006D0230, g_006D0260, (float)g_LockTurnTime_006D0248, 0.0f, -1.0f);
    }
}

// Grab: early in the move, picks the target, within slightly wider limits than the grab itself.
// @fn 0x005B4350 void(ecx)
extern "C" void CPlayer_UpdateTorsoGrab_005B4350(CPlayer* self)
{
    CPed_UpdateTorsoGrab_0050D6F0(self);
    if ((self->playerFlags & 1) == 0 && CurrentTorsoAnim(self)->currentTime < 0.2f) {
        CPlayer_SelectTarget_00435386(self, 1, (float)(g_GrappleReach_006991D4 + 1.0), (float)(g_GrappleMaxAimAngle_006991DC + 20.0),
                                      (float)g_LockTurnTime_006D0248, 0.0f, -1.0f);
    }
}

// Charging a throw: holds the animation until it is blended in, then plays it so that it
// lasts exactly the player's throw charge time.
// @fn 0x005B43E0 void(ecx)
extern "C" void CPlayer_UpdateTorsoFireCharge_005B43E0(CPlayer* self)
{
    CPed_UpdateTorsoFireCharge_0050D560(self);
    if (CPed_IsHoldingThrowable_004F8A20(self) == 0) {
        return;
    }
    CPlayerTypeData* typeData = (CPlayerTypeData*)self->typeData;
    CAnimBlendAssociation* anim = CurrentTorsoAnim(self);
    CCharacter_GetCurrentInventoryItem_00421A6F(self);  // result unused
    if (anim->blendAmount < 0.99f) {
        CAnimBlendAssociation_SetSpeed_004AABA0(anim, 0.0f, 0);
    } else {
        float totalTime = ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
        CAnimBlendAssociation_SetSpeed_004AABA0(anim, totalTime / typeData->throwChargeTime, 0);
    }
}

// Block: early in the move, picks the target to turn to.
// @fn 0x005B4460 void(ecx)
extern "C" void CPlayer_UpdateTorsoBlock_005B4460(CPlayer* self)
{
    CPed_UpdateTorsoBlock_0050DB50(self);
    if ((self->playerFlags & 1) == 0 && CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) == 0 &&
        AT(float, self, 0x4B8) == 0.0f && CurrentTorsoAnim(self)->currentTime < 0.2f) {
        CPlayer_SelectTarget_00435386(self, 1, g_006D0230, g_006D0260, (float)g_LockTurnTime_006D0248, 0.0f, -1.0f);
    }
}

// Reload: keeps the scope overlay or the crosshair right while the player aims, then reloads.
// @fn 0x005B4720 void(ecx)
extern "C" void CPlayer_UpdateTorsoReload_005B4720(CPlayer* self)
{
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    if ((self->pedFlags & 0x200) != 0 && (torso->m_state == 0x12 || torso->m_state == 0x13) &&
        torso->stateAnim[torso->m_state] >= 0x160) {
        CCollectable* weapon = CCharacter_GetCurrentInventoryItem_00421A6F(self);
        if (CCollectable_IsScopedWeapon_00526AA0(weapon) != 0 && self->executionState != 4 &&
            self->executionState != 3 && self->executionState != 5) {
            ShowScopeOverlay_0053E0A0();
            weapon = CCharacter_GetCurrentInventoryItem_00421A6F(self);
            if (CCollectable_GetType_00526960(weapon) == 0x83) {
                SetScopeOverlayType_0053E100(1);
            }
        } else {
            SetCrosshairVisible_0053E040(1, true);
        }
    } else {
        SetCrosshairVisible_0053E040(0, true);
    }
    CPed_UpdateTorsoReload_00510870(self);
}

// Adds a rumble period (seconds, not below 0) to one weapon's execution at one level.
// Rumbles have the same layout as prompts.
// @fn 0x005B58C0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void ExecutionData_t_AddRumble_005B58C0(ExecutionData_t* self, int32_t weapon, int32_t level,
                                                   int32_t gesture, float start, float end)
{
    if (start < 0.0f) {
        start = 0.0f;
    }
    if (end < 0.0f) {
        end = 0.0f;
    }
    int32_t execution = level + weapon * kExecutionLevels;
    ExecutionPrompt_t* rumbles = &AT(ExecutionPrompt_t, self, 0x10764);
    ExecutionPrompt_t* rumble = &rumbles[execution * kRumblesPerExecution + self->rumbleCount[execution]];
    AT(float, rumble, 0x0) = start;
    AT(int32_t, rumble, 0x8) = gesture;
    AT(bool, rumble, 0xC) = true;
    AT(float, rumble, 0x4) = end;
    self->rumbleCount[execution]++;
}

// Every execution starts with one empty prompt, no rumble and no fail states. The blood event
// counts are not cleared here.
// @fn 0x005B5AD0 eax(ecx)
extern "C" ExecutionData_t* ExecutionData_t_Ctor_005B5AD0(ExecutionData_t* self)
{
    int32_t* lastPromptIndex = &AT(int32_t, self, 0xB0084);  // one per execution
    for (int32_t weapon = 0; weapon < kExecutionWeapons; weapon++) {
        for (int32_t level = 0; level < kExecutionLevels; level++) {
            int32_t execution = level + weapon * kExecutionLevels;
            ExecutionPrompt_t* prompt = &self->prompts[execution * kPromptsPerExecution];
            self->promptCount[execution] = 1;
            AT(float, prompt, 0x0) = 0.0f;
            AT(float, prompt, 0x4) = 0.0f;
            AT(int32_t, prompt, 0x8) = 0;
            AT(bool, prompt, 0xC) = true;
            self->rumbleCount[execution] = 0;
            lastPromptIndex[execution] = 0;
            memset(&self->failStates[execution * kPromptsPerExecution], 0,
                   kPromptsPerExecution * sizeof(int32_t));
        }
    }
    return self;
}

// Takes all execution buttons off the screen.
// @fn 0x005B5BC0 void(ecx)
extern "C" void ExecutionData_t_HidePrompts_005B5BC0(ExecutionData_t* self)
{
    for (uint32_t button = 0; button < 15; button++) {
        HudManager_t_HideExecutionButton_0055A210(HudManager_t_GetInstance_0041CD6C(), button);
        HudManager_t_ResetExecutionButtons_0055A220(HudManager_t_GetInstance_0041CD6C());
    }
    self->started = false;
}

// The gesture the player has to make for this prompt, from the script's gesture number.
// @fn 0x005B5BF0 eax(ecx)
extern "C" int32_t ExecutionPrompt_t_GetGesture_005B5BF0(ExecutionPrompt_t* self)
{
    const int32_t gestures[10] = {0, 3, 2, 4, 5, 7, 6, 8, 9, 1};
    return gestures[AT(int32_t, self, 0x8)];
}

// Fills in a blood event. The name is copied without a length check (room for 20 bytes).
// @fn 0x005B5C50 void(ecx,s0,s1,s2,s3)
extern "C" void BloodEvent_t_Set_005B5C50(BloodEvent_t* self, float time, const char* name, float a3, float a4)
{
    AT(float, self, 0x0) = time;
    char* out = &AT(char, self, 0x4);
    char c;
    do {
        c = *name++;
        *out++ = c;
    } while (c != '\0');
    AT(float, self, 0x18) = a3;
    AT(float, self, 0x1C) = a4;
}

// Adds a blood event to one weapon's execution at one level, in the splat list or the normal one.
// @fn 0x005B5C80 void(ecx,s0,s1,s2,s3,s4,s5,s6:b)
extern "C" void ExecutionData_t_AddBloodEvent_005B5C80(ExecutionData_t* self, int32_t weapon, int32_t level,
                                                       float time, const char* name, float a5, float a6,
                                                       bool isSplat)
{
    int32_t execution = level + weapon * kExecutionLevels;
    int32_t first = execution * kBloodEventsPerExecution;
    if (isSplat) {
        BloodEvent_t_Set_005B5C50(&self->splatEvents[first + self->splatEventCount[execution]], time, name, a5, a6);
        self->splatEventCount[execution]++;
    } else {
        BloodEvent_t_Set_005B5C50(&self->bloodEvents[first + self->bloodEventCount[execution]], time, name, a5, a6);
        self->bloodEventCount[execution]++;
    }
}
