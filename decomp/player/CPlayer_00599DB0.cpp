// CPlayer: aiming and lock target, stress, sneak QTE settings, placing an execution target, starting and
// holding executions, death, and the player's overrides of the CPed body and torso state updates.
#include <float.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Bouquet_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColCylinderList_t.h"
#include "mh2/classes/ColCylinder_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/DataStreamManager.h"
#include "mh2/classes/ExecutionData_t.h"
#include "mh2/classes/FaceAnim_t.h"
#include "mh2/classes/MouseGesture_t.h"
#include "mh2/classes/Neo_StreamedAnimationManager.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_LOCKED_ON = 0x1,
    PLAYER_FLAG_40 = 0x40,
    PLAYER_FLAG_800 = 0x800,  // (?) the camera pitch is released when the lock ends
    PLAYER_FLAG_2000 = 0x2000,
    PLAYER_WALL_COVER_MOVING = 0x4000,  // (?) only set around the wall cover update
    PLAYER_FREE_LOOK = 0x40000,
    PLAYER_CARRYING_BODY = 0x200000,
    PLAYER_LEVEL_ENDED = 0x800000,
    PLAYER_FLAG_8000000 = 0x8000000,
    PLAYER_EXECUTION_RELEASED = 0x80000000,  // (?) the execute button was let go too early
};

enum : uint32_t {
    PED_FLAG_400 = 0x400,
    PED_FLAG_800 = 0x800,
    PED_FLAG_VISIBLE_TO_PLAYER = 0x8000000,  // (?) set on the locked ped
    ENTITY_FLAG_2000000 = 0x2000000,
    CLASS_PED_BITS = 0x7,  // all three set in CEntity::classFlags: a character
    ANIM_PLAYING = 0x2,
};

enum : int32_t {
    INPUT_7 = 7,
    INPUT_8 = 8,
    INPUT_SMALL_RADIUS = 27,    // (?) narrows the collision cylinder while held
    INPUT_HIDE_CROSSHAIR = 31,  // (?)
    INPUT_53 = 53,

    PEDSTATE_WALL_10 = 10,
    PEDSTATE_WALL_13 = 13,
    PEDSTATE_WALL_14 = 14,
    PEDSTATE_WALL_17 = 17,

    BODYSTATE_USE_SWITCH = 0xD,  // (?)
    BODYSTATE_12 = 0x12,
    BODYSTATE_30 = 0x30,
    BODYSTATE_36 = 0x36,
    BODYSTATE_37 = 0x37,

    EXECUTION_NORMAL = 0,
    EXECUTION_ENVIRONMENT = 1,
    EXECUTION_JUMP = 2,

    // What the action button would do now (005A4080 works it out)
    ACTION_USE_OBJECT = 5,
    ACTION_NONE = 14,
    NUM_WEAPON_SLOTS = 8,
    BONE_ROOT = 1000,
    KICK_4 = 4,
};

extern "C" {
// @abi 0x00599E90 void(s0,s1:b)
void CPlayer_SetWeaponSlotEnabled_00599E90(word_t slot, uint8_t enabled);
// @abi 0x00599EA0 al(s0)
uint8_t CPlayer_IsWeaponSlotEnabled_00599EA0(word_t slot);
// @abi 0x004DB640 eax(ecx,s0)
ColSphere_t* ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, uint32_t index);
// @abi 0x004D0FF0 void(ecx)
void CColData_InvalidateTransforms_004D0FF0(CColData* self);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004D31D0 void(ecx)
void CColData_FreeInstanceShapes_004D31D0(CColData* self);
// @abi 0x004D0CA0 void(ecx)
void ColArchetype_t_Destructor_004D0CA0(ColArchetype_t* self);
// @abi 0x005D13C0 al()
uint8_t ReturnFalse_005D13C0();
// @abi 0x00598EB0 void(ecx)
void CPlayer_StopFreeLook_00598EB0(CPlayer* self);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x00489CB0 eax(ecx)
int32_t CPedBodyAnim_t_GetUseAnimIndex_00489CB0(CPedBodyAnim_t* self);
// @abi 0x00434483 eax()
void* GetInstance_76DE20_00434483();
// @abi 0x00588C90 void(ecx,s0:b)
void SetFlag8_00588C90(void* self, uint8_t value);
// @abi 0x0045EB20 void(ecx,s0)
void cAI_Goal_t_SetField04_0045EB20(void* self, word_t value);
// @abi 0x00598760 void(ecx,s0)
void CPlayer_Render_00598760(CPlayer* self, int32_t a1);
// @abi 0x00599840 eax(ecx)
int32_t CPlayer_GetExecutionLevel_00599840(CPlayer* self);
// @abi 0x004F9A80 eax(ecx)
const Vec4* CPed_GetHeadBonePosition_004F9A80(CPed* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004DD7B0 void()
void ClearQueryResults_004DD7B0();
// @abi 0x004D59C0 eax(ecx)
int32_t ColLine_t_HitWorldAll_004D59C0(ColLine_t* self);
// @abi 0x0048BE70 void(ecx)
void Vec2Normalise_0048BE70(Vec2* self);
// @abi 0x00598150 eax()
int32_t IsScopeOverlayActive_00598150();
// @abi 0x00505910 void(ecx)
void CPed_UpdateWallCover_00505910(CPed* self);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x0059D8D0 eax(ecx,s0,s1,s2)
int32_t CPlayer_CanSeeTarget_0059D8D0(CPlayer* self, CPed* target, int32_t a2, float a3);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t a2);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);
// @abi 0x005BB8C0 void(ecx,s0,s1,s2)
void Hierarchy_t_GetBoneTransform_005BB8C0(void* clump, int32_t boneId, Quat* rotation, float* translation);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x0059F250 al(ecx)
bool CPlayer_FitFirstSphere_0059F250(CPlayer* self);
// @abi 0x0059F860 al(ecx)
bool CPlayer_FitOtherSpheres_0059F860(CPlayer* self);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t enable);
// @abi 0x0059C000 void(ecx)
void CPlayer_UpdateGunBlocked_0059C000(CPlayer* self);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x004F8840 eax(ecx,s0:b)
int32_t CPed_StartKick_004F8840(CPed* self, uint8_t kick);
// @abi 0x005A2660 void(ecx,s0,s1,s2)
void CPlayer_GetAimPoint_005A2660(CPlayer* self, CPed* target, Vec4* point, int32_t lockedWithFirearm);
// @abi 0x00605A80 void(ecx)
void PtrList_t_Clear_00605A80(PtrList_t* self);
// @abi 0x0059D690 void(ecx,s0)
void CPlayer_SetTargetPitch_0059D690(CPlayer* self, float pitch);
// @abi 0x005F8A20 void(ecx)
void FaceAnim_t_Dtor_005F8A20(FaceAnim_t* self);
// @abi 0x00596BD0 void(ecx)
void Bouquet_t_Destroy_00596BD0(Bouquet_t* self);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x0051EB10 void(ecx)
void CAutoPed_Dtor_0051EB10(CAutoPed* self);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x005981A0 eax(ecx)
word_t CPlayer_IsExecutionPending_005981A0(CPlayer* self);
// @abi 0x0053F5A0 void(s0:b)
void Sub_0053F5A0(uint8_t a1);
// @abi 0x005A5D40 void(ecx,s0,s1,s2)
void CPlayer_DropCarried_005A5D40(CPlayer* self, int32_t a1, int32_t a2, int32_t a3);
// @abi 0x005049E0 void(ecx,s0:b)
void CPed_Die_005049E0(CPed* self, bool tryEvent55);
// @abi 0x004230FF eax()
ExecutionData_t* GetExecutionData_004230FF();
// @abi 0x005B5BC0 void(ecx)
void ExecutionData_t_HidePrompts_005B5BC0(ExecutionData_t* self);
// @abi 0x00594420 eax()
MouseGesture_t* MouseGesture_t_GetInstance_00594420();
// @abi 0x005941B0 void(ecx,s0)
void MouseGesture_t_SetGesture_005941B0(MouseGesture_t* self, int32_t gesture);
// @abi 0x0059B9C0 void(ecx)
void CPlayer_UpdateExecutionHold_0059B9C0(CPlayer* self);
// @abi 0x00584A10 void(ecx)
void DataStreamManager_Update_00584A10(DataStreamManager* self);
// @abi 0x00586480 al(ecx,s0)
bool StreamedAnimationManager_IsLoaded_00586480(Neo_StreamedAnimationManager* self, int32_t index);
// @abi 0x005C3BD0 eax(s0)
word_t SetPaused_005C3BD0(word_t paused);
// @abi 0x005A72B0 void(ecx)
void CPlayer_StartJumpExecution_005A72B0(CPlayer* self);
// @abi 0x005A7970 void(ecx)
void CPlayer_StartEnvironmentExecution_005A7970(CPlayer* self);
// @abi 0x005A7F20 void(ecx)
void CPlayer_StartNormalExecution_005A7F20(CPlayer* self);
// @abi 0x005C2EC0 void(s0)
void EndLevel_005C2EC0(int32_t completed);
// @abi 0x005180B0 void(s0)
void StartRunJump_005180B0(CPed* ped);
// @abi 0x00517BB0 void(s0)
void UpdateAirControl_00517BB0(CPed* ped);
// @abi 0x004FE010 void(ecx,s0)
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t a1);
// @abi 0x0050C990 void(ecx)
void CPed_UpdateBodyStand_0050C990(CPed* self);
// @abi 0x0050CB50 void(ecx)
void CPed_UpdateBodyTurn_0050CB50(CPed* self);
// @abi 0x00511BF0 void(ecx)
void CPed_UpdateBodyDie_00511BF0(CPed* self);
// @abi 0x0050CE50 void(ecx)
void CPed_UpdateBodyCombatStance_0050CE50(CPed* self);
// @abi 0x0050CFC0 void(ecx)
void CPed_UpdateBodyFallFlail_0050CFC0(CPed* self);
// @abi 0x00511EE0 void(ecx)
void CPed_UpdateBodyFallDieDamage_00511EE0(CPed* self);
// @abi 0x0050D270 void(ecx)
void CPed_UpdateBodyWallStand_0050D270(CPed* self);
// @abi 0x0050D2C0 void(ecx)
void CPed_UpdateBodyWallMove_0050D2C0(CPed* self);
// @abi 0x0050DA90 void(ecx)
void CPed_UpdateTorsoHold_0050DA90(CPed* self);

extern uint8_t vt_CPlayer_00668F3C[];
extern CPlayer* g_Player_00789490;
extern int32_t g_Paused_0078949C;
extern DataStreamManager* g_DataStreamManager_0078946C;
extern Neo_StreamedAnimationManager* g_StreamedAnimationManager_00789470;
extern float g_FrameTime_006ECE68;

extern float g_AimSpreadPerSpeed_006D02C0;
extern float g_MaxAimSpread_006D02C8;

// Sneak QTE difficulty: base + stamina used + the two arguments, each times its weight
extern float g_QteBaseDifficulty_006D0C58;
extern float g_QteStaminaWeight_0076E5F4;
extern float g_QteWeightA_0076E5F8;
extern float g_QteWeightB_0076E5FC;

// Stress: added when badly hurt, and while holding an execution (base plus an amount per level)
extern float g_StressLowHealth_006F9028;  // fraction of full health
extern float g_StressWhenHurt_006F902C;
extern float g_StressExecution_006F9030;
extern float g_StressPerExecutionLevel_006F9034;

extern int32_t g_InputMode_0076E5EC;
extern uint8_t g_Unknown_0076E5B3;
extern uint8_t g_Unknown_0076E5D8;
extern uint8_t g_Unknown_0076E5E9;
extern uint8_t g_Unknown_0076E5EB;

// The marker drawn on the locked ped
extern void* g_MarkerTarget_00758708;
extern uint8_t g_Marker_00758714;
extern uint8_t g_Marker_00758724;
extern uint8_t g_Marker_00758725;
extern int32_t g_Marker_00758748;
}

static inline CPlayerTypeData* PlayerType(CPlayer* self)
{
    return (CPlayerTypeData*)self->typeData;
}

static inline PtrList_t* LockCandidates(CPlayer* self)
{
    return &AT(PtrList_t, self, 0x1194);
}

// The entry at the list's cursor, moving the cursor on; null at the end.
static inline void* NextEntry(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    void* entry = node->data;
    list->cursor = node->next;
    return entry;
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

// Sets the crosshair size for a player who stands still: the type's smallest, or none at all.
static inline void SetStillCrosshairSize(CPlayer* self)
{
    AT(float, self, 0x1008) = self->inputs[INPUT_HIDE_CROSSHAIR] != 0 ? 0.0f : PlayerType(self)->crosshairSizes.x;
}

// How long the player has been dead; the timer runs down from 10.
static inline double TimeSinceDeath(CPlayer* self)
{
    return 10.0 - AT(float, self, 0x310);
}

// Whether there is more stamina left than the fraction at which sprinting stops.
// @fn 0x00599DB0 eax(ecx)
extern "C" int32_t CPlayer_HasEnoughStamina_00599DB0(CPlayer* self)
{
    CPlayerTypeData* type = PlayerType(self);
    return (double)type->staminaNoSprintTime / type->staminaTotalSprintTime < self->stamina ? 1 : 0;
}

// How far shots stray: grows with how fast the aim turns (?), and only ever goes up here.
// @fn 0x00599DE0 st0(ecx)
extern "C" float CPlayer_GetAimSpread_00599DE0(CPlayer* self)
{
    if (AT(int32_t, self, 0x1134) == 0) {
        return 1.0f;
    }
    float turnX = AT(float, self, 0x4B8);
    float turnY = AT(float, self, 0x4BC);
    float speedSq = (float)((double)turnX * turnX + (double)turnY * turnY);
    float speed = (float)sqrt(speedSq);
    float spread = (float)((double)speed * g_AimSpreadPerSpeed_006D02C0 + 1.0);
    if (g_MaxAimSpread_006D02C8 < spread) {
        spread = g_MaxAimSpread_006D02C8;
    }
    float& aimSpread = AT(float, self, 0x118C);
    if (aimSpread < spread) {
        aimSpread = spread;
    }
    return aimSpread;
}

// @fn 0x00599EB0 void()
extern "C" void CPlayer_EnableAllWeaponSlots_00599EB0()
{
    for (int32_t slot = 0; slot < NUM_WEAPON_SLOTS; slot++) {
        CPlayer_SetWeaponSlotEnabled_00599E90(slot, 1);
    }
}

// Sizes the player's collision cylinder from the first sphere of the shared shape.
// @fn 0x00599FA0 void(ecx)
extern "C" void CPlayer_UpdateCollisionRadius_00599FA0(CPlayer* self)
{
    CColData* colData = (CColData*)self->collisionObject;
    ColArchetype_t* shapes = colData->archetype;
    if (!shapes->cylinders) {
        return;
    }
    float radius = ColSphereList_t_GetSphere_004DB640(shapes->spheres, 0)->radius;
    if (self->inputs[INPUT_SMALL_RADIUS] != 0) {
        shapes->cylinders->cylinders[0].radius = radius * 0.25f;
    } else {
        shapes->cylinders->cylinders[0].radius = (float)((double)radius * 0.7f);
    }
    CColData_InvalidateTransforms_004D0FF0((CColData*)self->collisionObject);
    CColData_UpdateFromMatrix_004D1FE0((CColData*)self->collisionObject);
}

// How hard the sneak QTE is, 0 to 100: harder the more stamina has been used.
// @fn 0x0059A020 st0(ecx,s0,s1)
extern "C" float CPlayer_GetSneakQteDifficulty_0059A020(CPlayer* self, int32_t a1, int32_t a2)
{
    float staminaUsed = (float)(1.0 - self->stamina);
    if (staminaUsed < 0.0f) {
        staminaUsed = 0.0f;
    }
    float difficulty = (float)((double)g_QteStaminaWeight_0076E5F4 * staminaUsed + g_QteBaseDifficulty_006D0C58);
    difficulty = (float)((double)a1 * g_QteWeightA_0076E5F8 + difficulty);
    difficulty = (float)((double)a2 * g_QteWeightB_0076E5FC + difficulty);
    if (difficulty < 0.0f) {
        return 0.0f;
    }
    if (difficulty > 100.0f) {
        return 100.0f;
    }
    return difficulty;
}

// Sets how many QTEs a sneak attack has; only 1 and 2 are accepted.
// @fn 0x0059A0D0 void(ecx,s0)
extern "C" void CPlayer_SetQteCount_0059A0D0(CPlayer* self, int32_t count)
{
    if (count == 1 || count == 2) {
        self->sneakQteCount = count;
    }
}

// Script setter for the weights GetSneakQteDifficulty uses.
// @fn 0x0059A0F0 void(s0,s1)
extern "C" void CPlayer_SetQteDifficultyParam_0059A0F0(float value, uint32_t param)
{
    switch (param) {
    case 0:
        g_QteBaseDifficulty_006D0C58 = value;
        break;
    case 1:
        g_QteWeightA_0076E5F8 = value;
        break;
    case 2:
        g_QteStaminaWeight_0076E5F4 = value;
        // The original also runs on into the next case: a missing break.
    case 3:
        g_QteWeightB_0076E5FC = value;
        break;
    }
}

// @fn 0x0059A530 void(ecx,s0)
extern "C" void CPlayer_SetInputMode_0059A530(CPlayer* self, int32_t mode)
{
    g_InputMode_0076E5EC = mode;
    if (ReturnFalse_005D13C0() && (self->playerFlags & PLAYER_FREE_LOOK)) {
        CPlayer_StopFreeLook_00598EB0(self);
    }
}

// Decides whether the action button would use the object in front of the player: action 5 when nobody is using
// it, or 14 (none). A more important action (below 5) is left alone. The object at 0076DE20 is told the
// result. Returns whether it decided.
// @fn 0x0059B500 al(ecx)
extern "C" bool CPlayer_ChooseUseAction_0059B500(CPlayer* self)
{
    int32_t& currentAction = AT(int32_t, self, 0x1238);
    int32_t action = currentAction;
    if (action < ACTION_USE_OBJECT) {
        return false;
    }
    // 1B8: the ped using the object
    if (self->useable && AT(void*, self->useable, 0x1B8) == nullptr && CPlayer_IsWeaponSlotEnabled_00599EA0(0)) {
        action = ACTION_USE_OBJECT;
        if (CPed_IsCrouching_004F8D70(self) && CPedBodyAnim_t_GetUseAnimIndex_00489CB0(self->m_pBodyAnim) != 14) {
            action = ACTION_NONE;
        }
    } else if (action == ACTION_USE_OBJECT) {
        action = ACTION_NONE;
    } else {
        return false;
    }
    currentAction = action;
    uint8_t enabled = CPlayer_IsWeaponSlotEnabled_00599EA0(0);
    SetFlag8_00588C90(GetInstance_76DE20_00434483(), enabled);
    int32_t shownAction = currentAction;
    cAI_Goal_t_SetField04_0045EB20(GetInstance_76DE20_00434483(), shownAction);
    return true;
}

// The virtual Render: the ordinary pass.
// @fn 0x0059B5B0 void(ecx)
extern "C" void CPlayer_RenderDefault_0059B5B0(CPlayer* self)
{
    CPlayer_Render_00598760(self, 0);
}

// How stressed the player is (drives the heartbeat): badly hurt, holding an execution, or the stored value
// if that is higher.
// @fn 0x0059B5C0 st0(ecx)
extern "C" float CPlayer_GetStressLevel_0059B5C0(CPlayer* self)
{
    float level = 0.0f;
    uint32_t fullHealth = (uint32_t)((CTypeData*)self->typeData)->hitPoints;
    float healthLeft = (float)((double)self->health / (double)fullHealth);
    if (g_StressLowHealth_006F9028 > healthLeft) {
        level = (float)(g_StressWhenHurt_006F902C + 0.0);
    }
    int32_t state = self->executionState;
    if (state == 4 || state == 3 || state == 5) {
        float base = g_StressExecution_006F9030;
        float perLevel = g_StressPerExecutionLevel_006F9034;
        level = (float)((double)CPlayer_GetExecutionLevel_00599840(self) * perLevel + base + level);
    }
    return level > self->stress ? level : self->stress;
}

// Whether nothing of the world is between the player's head and the other ped's.
// @fn 0x0059B980 al(ecx,s0)
extern "C" bool CPlayer_IsLineClear_0059B980(CPlayer* self, CPed* other)
{
    ColLine_t line;
    const Vec4* end = CPed_GetHeadBonePosition_004F9A80(other);
    const Vec4* start = CPed_GetHeadBonePosition_004F9A80(self);
    ColLine_t_ColLine_t_00415CF0(&line, start, end);
    ClearQueryResults_004DD7B0();
    return ColLine_t_HitWorldAll_004D59C0(&line) == 0;
}

// Whether the player is free to pick something up: alive, and not in the middle of an action.
// @fn 0x0059BC20 eax(ecx)
extern "C" int32_t CPlayer_CanPickUp_0059BC20(CPlayer* self)
{
    int32_t bodyState = self->m_pBodyAnim->currentState;
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    if (!self->carriedEntity && torso->disabled != 0 && bodyState != BODYSTATE_USE_SWITCH) {
        return 0;
    }
    if (self->health <= 0.0f) {
        return 0;
    }
    int32_t torsoState = torso->m_state;
    if ((torsoState == 0x12 || torsoState == 0x13) && torso->stateAnim[torsoState] < 0x160) {
        return 0;
    }
    return bodyState != BODYSTATE_30 ? 1 : 0;
}

// The player's wall cover update: remembers the stick direction, and levels the camera at a corner.
// @fn 0x0059D0F0 void(ecx)
extern "C" void CPlayer_UpdateWallCover_0059D0F0(CPlayer* self)
{
    int32_t state = self->pedState;
    if (state != PEDSTATE_WALL_10 && state != PEDSTATE_WALL_14 && state != PEDSTATE_WALL_13 && state != PEDSTATE_WALL_17) {
        return;
    }
    if (self->m_pBodyAnim->currentState != BODYSTATE_37) {
        float stickSq = (float)((double)self->moveX * self->moveX + (double)self->moveY * self->moveY);
        if (stickSq > 0.0f) {
            Vec2* direction = &AT(Vec2, self, 0x1270);
            self->playerFlags |= PLAYER_WALL_COVER_MOVING;
            direction->x = self->moveX;
            direction->y = self->moveY;
            Vec2Normalise_0048BE70(direction);
        }
    }
    if (self->pedState == PEDSTATE_WALL_14 && 0.0f < self->pitch && !IsScopeOverlayActive_00598150()) {
        self->playerFlags |= PLAYER_FLAG_8000000 | PLAYER_FLAG_40;
        self->targetPitch = 0.0f;
        self->pitchSpeed = 2000.0f;
    }
    CPed_UpdateWallCover_00505910(self);
    if (self->m_pBodyAnim->requestedState != BODYSTATE_37) {
        self->playerFlags &= ~PLAYER_WALL_COVER_MOVING;
    }
}

// Locks on to a ped; the view turns to it over the given number of milliseconds.
// @fn 0x0059DA00 void(ecx,s0,s1)
extern "C" void CPlayer_SetLockTarget_0059DA00(CPlayer* self, CPed* target, float turnTime)
{
    self->playerFlags |= PLAYER_LOCKED_ON;
    AT(float, self, 0x11C8) = self->heading;
    self->lastLockTarget = target;
    self->target = target;
    AT(float, self, 0x11CC) = self->pitch;
    int32_t milliseconds = (int32_t)turnTime;
    AT(int32_t, self, 0x11D4) = milliseconds;
    AT(int32_t, self, 0x11D0) = milliseconds;
    AT(float, self, 0x1228) = (float)(turnTime / 1000.0 + 0.0667f);
    if (CPed_HasFirearm_004F89A0(self)) {
        int32_t visible = CPlayer_CanSeeTarget_0059D8D0(self, self->target, 1, 0.0f);
        CPed_SetPedFlag_004F95C0(self->target, PED_FLAG_VISIBLE_TO_PLAYER, visible != 0 ? 1 : 0);
        self->playerFlags &= ~PLAYER_FLAG_2000;
    }
    AT(int32_t, self, 0x11C4) = 0;
}

// Where the victim's root bone is just before the end of its animation, ignoring height: how far the
// execution moves it. The last two arguments are not used.
// @fn 0x0059EBA0 eax(ecx,s0,s1,s2)
extern "C" Vec4* CPlayer_GetExecutionOffset_0059EBA0(CPlayer* self, Vec4* offset, word_t, word_t)
{
    offset->w = 0.0f;
    offset->z = 0.0f;
    offset->y = 0.0f;
    offset->x = 0.0f;
    CPed* victim = (CPed*)self->executionTarget;
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)victim->m_pBodyAnim->m_pCurAnim;
    float oldTime = anim->currentTime;
    float totalTime = ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
    CAnimBlendAssociation_SetCurrentTime_004AAA10(anim, (float)((double)totalTime - 0.1f));
    victim = (CPed*)self->executionTarget;
    CEntityAnim_Update_004033CC(victim->entityAnim, victim);
    victim = (CPed*)self->executionTarget;
    Hierarchy_t_GetBoneTransform_005BB8C0(victim->clump, BONE_ROOT, nullptr, &offset->x);
    CAnimBlendAssociation_SetCurrentTime_004AAA10(anim, oldTime);
    offset->y = 0.0f;
    return offset;
}

// Frees what CreatePlacementCollision made. The pointers are left as they are.
// @fn 0x0059EFA0 void(ecx)
extern "C" void CPlayer_DestroyPlacementCollision_0059EFA0(CPlayer* self)
{
    if (AT(void*, self, 0x1324)) {
        Mem_Free_00580EF0(AT(void*, self, 0x1324));
    }
    CColData_FreeInstanceShapes_004D31D0(AT(CColData*, self, 0x1328));
    ColArchetype_t* shapes = AT(ColArchetype_t*, self, 0x1330);
    if (shapes) {
        ColArchetype_t_Destructor_004D0CA0(shapes);
        Mem_Free_00580EF0(shapes);
    }
    CColData* colData = AT(CColData*, self, 0x1328);
    if (colData) {
        CallThis<void*>(VFUNC(colData, 0x0), colData, 1);  // scalar deleting destructor
    }
}

// @fn 0x0059F9A0 al(ecx)
extern "C" bool CPlayer_FitPlacement_0059F9A0(CPlayer* self)
{
    return CPlayer_FitFirstSphere_0059F250(self) && CPlayer_FitOtherSpheres_0059F860(self);
}

// The player's kick: refused while locked on to a ped that is still on its feet, except for kick 4.
// @fn 0x005A0D70 eax(ecx,s0:b)
extern "C" int32_t CPlayer_StartKick_005A0D70(CPlayer* self, uint8_t kick)
{
    CPed_SetCombatStanceTimer_00503280(self, 0);
    CPlayer_UpdateGunBlocked_0059C000(self);
    if (kick != KICK_4 && (self->playerFlags & PLAYER_LOCKED_ON) && self->target &&
        !CPedBodyAnim_t_IsFallenOrDying_00427261(self->target->m_pBodyAnim)) {
        return 0;
    }
    return CPed_StartKick_004F8840(self, kick);
}

// Gives the point being aimed at; returns whether the player is locked on.
// @fn 0x005A5E50 eax(ecx,s0)
extern "C" int32_t CPlayer_GetAimPosition_005A5E50(CPlayer* self, Vec4* position)
{
    if (self->target) {
        int32_t lockedWithFirearm = (self->playerFlags & PLAYER_LOCKED_ON) && CPed_HasFirearm_004F89A0(self) ? 1 : 0;
        CPlayer_GetAimPoint_005A2660(self, self->target, position, lockedWithFirearm);
    } else {
        position->x = self->aimPosition.x;
        position->y = self->aimPosition.y;
        position->z = self->aimPosition.z;
        position->w = AT(float, self, 0x11B8);
    }
    return self->playerFlags & PLAYER_LOCKED_ON;
}

// Ends the lock and forgets every candidate for it.
// @fn 0x005A7150 void(ecx)
extern "C" void CPlayer_ClearLockTarget_005A7150(CPlayer* self)
{
    PtrList_t* candidates = LockCandidates(self);
    self->playerFlags &= ~PLAYER_LOCKED_ON;
    AT(float, self, 0x11C0) = 0.0f;
    g_Unknown_0076E5E9 = 0;
    g_Unknown_0076E5EB = 0;
    candidates->cursor = candidates->head;
    while (void* ped = NextEntry(candidates)) {
        AT(float, ped, 0xFD4) = 0.0f;
    }
    PtrList_t_Clear_00605A80(candidates);
    self->playerFlags &= ~PLAYER_FLAG_2000;
    self->target = nullptr;
    self->lastLockTarget = nullptr;
    if (self->playerFlags & PLAYER_FLAG_800) {
        CPlayer_SetTargetPitch_0059D690(self, FLT_MAX);
    }
}

// Drops every reference to an entity that is being deleted, the lock marker's too.
// @fn 0x005A7200 void(ecx,s0)
extern "C" void CPlayer_OnEntityDeleted_005A7200(CPlayer* self, void* entity)
{
    CAutoPed*& autoPedTarget = self->CAutoPed::target;
    if (entity == autoPedTarget) {
        autoPedTarget = nullptr;
    } else if (entity == self->target) {
        PtrList_t_Clear_00605A80(LockCandidates(self));
        self->playerFlags &= ~PLAYER_FLAG_2000;
        AT(float, self, 0x1228) = 0.0f;
        self->target = nullptr;
        self->lastLockTarget = nullptr;
    } else if (entity == self->lastLockTarget) {
        self->lastLockTarget = nullptr;
    } else if (entity == self->carriedEntity) {
        self->carriedEntity = nullptr;
    } else if (entity == self->executionTarget) {
        self->executionTarget = nullptr;
    }
    if (g_MarkerTarget_00758708 == entity) {
        g_MarkerTarget_00758708 = nullptr;
        g_Marker_00758714 = 0;
        g_Marker_00758724 = 0;
        g_Marker_00758725 = 0;
        g_Marker_00758748 = 0;
    }
}

// Destructor. A carried object goes with the player; a carried body does not.
// @fn 0x005A91C0 void(ecx)
extern "C" void CPlayer_Dtor_005A91C0(CPlayer* self)
{
    FaceAnim_t* faceAnim = AT(FaceAnim_t*, self, 0x13A8);
    self->vtable = (void**)vt_CPlayer_00668F3C;
    if (faceAnim) {
        FaceAnim_t_Dtor_005F8A20(faceAnim);
        Mem_Free_00580EF0(faceAnim);
    }
    if (self->cameraMatrix) {
        Mem_Free_00580EF0(self->cameraMatrix);
    }
    CEntity* carried = (CEntity*)self->carriedEntity;
    if (carried && (carried->classFlags & CLASS_PED_BITS) != CLASS_PED_BITS) {
        CallThis<void*>(VFUNC(carried, 0x0), carried, 1);  // scalar deleting destructor
        self->carriedEntity = nullptr;
    }
    g_Player_00789490 = nullptr;
    PtrList_t_Clear_00605A80(LockCandidates(self));
    Bouquet_t_Destroy_00596BD0((Bouquet_t*)self->bouquetItems);
    NullStub_004E1150();  // destructor of cameraShake
    CAutoPed_Dtor_0051EB10(self);
}

// Kills the player, unless an execution or a pause is going on.
// @fn 0x005A9260 void(ecx,s0:b)
extern "C" void CPlayer_Die_005A9260(CPlayer* self, bool tryEvent55)
{
    if (CPlayer_IsExecuting_005981B0(self) || g_Paused_0078949C != 0) {
        if (g_Unknown_0076E5B3) {
            g_Unknown_0076E5D8 = 1;
        }
        return;
    }
    if (g_Unknown_0076E5B3) {
        g_Unknown_0076E5B3 = 0;
    }
    Sub_0053F5A0(0);
    if (self->flags & ENTITY_FLAG_2000000) {
        return;
    }
    if (self->playerFlags & PLAYER_CARRYING_BODY) {
        CEntity* carried = (CEntity*)self->carriedEntity;
        if (carried && (carried->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS) {
            CPlayer_DropCarried_005A5D40(self, 1, 0, 1);
        }
    }
    CPed_Die_005049E0(self, tryEvent55);
    AT(float, self, 0x310) = 10.0f;
    CPlayer_ClearLockTarget_005A7150(self);
    CPlayer_StopFreeLook_00598EB0(self);
}

// While the execute button is held, charges the execution; when it has been let go, tidies up.
// @fn 0x005A9300 void(ecx)
extern "C" void CPlayer_UpdateExecutionHoldState_005A9300(CPlayer* self)
{
    int32_t type = self->executionType;
    int32_t state = self->executionState;
    if ((type == EXECUTION_NORMAL && state == 3) || (type == EXECUTION_ENVIRONMENT && state == 4) ||
        (type == EXECUTION_JUMP && state == 5)) {
        CPlayer_UpdateExecutionHold_0059B9C0(self);
        return;
    }
    if (CPlayer_IsExecuting_005981B0(self) || CPlayer_IsExecutionPending_005981A0(self)) {
        return;
    }
    if (0.0f < self->executionHoldTime) {
        self->inputs[INPUT_7] = 0;
        self->inputs[INPUT_8] = 0;
        self->inputs[INPUT_53] = 0;
        self->playerFlags |= PLAYER_EXECUTION_RELEASED;
        ExecutionData_t_HidePrompts_005B5BC0(GetExecutionData_004230FF());
        AT(int32_t, self, 0x1148) = 0;
        MouseGesture_t_SetGesture_005941B0(MouseGesture_t_GetInstance_00594420(), 0);
        CPlayer_ClearLockTarget_005A7150(self);
    }
    self->executionHoldTime = 0.0f;
}

// Starts the waiting execution once its animation has been streamed in. Returns whether it is still waiting.
// @fn 0x005A93B0 al(ecx,s0:b)
extern "C" bool CPlayer_TryStartExecution_005A93B0(CPlayer* self, bool allowed)
{
    if (self->startExecution && allowed) {
        DataStreamManager_Update_00584A10(g_DataStreamManager_0078946C);
        if (StreamedAnimationManager_IsLoaded_00586480(g_StreamedAnimationManager_00789470, self->executionAnimHandle)) {
            SetPaused_005C3BD0(0);
            switch (self->pendingExecutionType) {
            case EXECUTION_NORMAL:
                CPlayer_StartNormalExecution_005A7F20(self);
                break;
            case EXECUTION_ENVIRONMENT:
                CPlayer_StartEnvironmentExecution_005A7970(self);
                break;
            case EXECUTION_JUMP:
                CPlayer_StartJumpExecution_005A72B0(self);
                break;
            }
            self->executionPending = false;
            self->startExecution = false;
        }
    }
    return self->startExecution;
}

// @fn 0x005AB120 eax(ecx,s0:b)
extern "C" CPlayer* CPlayer_ScalarDeletingDtor_005AB120(CPlayer* self, uint8_t flags)
{
    CPlayer_Dtor_005A91C0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Standing: keeps the torso animation of states 12 and 13 running.
// @fn 0x005B3980 void(ecx)
extern "C" void CPlayer_UpdateBodyStand_005B3980(CPlayer* self)
{
    CPed_UpdateBodyStand_0050C990(self);
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    if (torso->m_state == 0xC || torso->m_state == 0xD) {
        CAnimBlendAssociation* anim = (CAnimBlendAssociation*)torso->m_pCurAnim;
        if (anim && !(anim->flags & ANIM_PLAYING)) {
            anim->flags |= ANIM_PLAYING;
        }
    }
    SetStillCrosshairSize(self);
}

// Turning on the spot: the animation runs as fast as the player turns.
// @fn 0x005B39E0 void(ecx)
extern "C" void CPlayer_UpdateBodyTurn_005B39E0(CPlayer* self)
{
    CPed_UpdateBodyTurn_0050CB50(self);
    float speed = AT(float, self, 0x4B8);
    if (AT(int32_t, self, 0x1134) != 0) {
        speed = (float)((double)speed * 0.01f);
        if (1.5f < speed) {
            speed = 1.5f;
        }
    }
    CAnimBlendAssociation_SetSpeed_004AABA0(CurrentBodyAnim(self->m_pBodyAnim), speed, 0);
    SetStillCrosshairSize(self);
}

// Dying: ends the level after four seconds, once, with the camera looking down.
// @fn 0x005B3BE0 void(ecx)
extern "C" void CPlayer_UpdateBodyDie_005B3BE0(CPlayer* self)
{
    CPed_UpdateBodyDie_00511BF0(self);
    if (!(TimeSinceDeath(self) >= 4.0)) {
        self->playerFlags &= ~PLAYER_LEVEL_ENDED;
    } else if (!(self->playerFlags & PLAYER_LEVEL_ENDED)) {
        EndLevel_005C2EC0(0);
        self->playerFlags |= PLAYER_LEVEL_ENDED;
    }
    CPlayer_SetTargetPitch_0059D690(self, 60.0f);
}

// Peeking (body state 9), empty in CPed: ped flag 0x800 is set unless the animation runs backwards.
// @fn 0x005B3C60 void(ecx)
extern "C" void CPlayer_UpdateBodyPeek_005B3C60(CPlayer* self)
{
    CAnimBlendAssociation* anim = CurrentBodyAnim(self->m_pBodyAnim);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, anim->speed >= 0.0f ? 1 : 0);
    CPed_StopTorsoAction_004FE010(self, 1);
}

// @fn 0x005B3CF0 void(ecx)
extern "C" void CPlayer_UpdateBodyJumpLaunch_005B3CF0(CPlayer* self)
{
    StartRunJump_005180B0(self);
}

// Going into or out of the combat stance (body state 21), empty in CPed: finishes the weapon switch when it was entered from state 0x12.
// @fn 0x005B3D00 void(ecx)
extern "C" void CPlayer_UpdateBodyCombatStanceTransition_005B3D00(CPlayer* self)
{
    if (self->m_pBodyAnim->m_prevState == BODYSTATE_12) {
        CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch
    }
}

// @fn 0x005B3D20 void(ecx)
extern "C" void CPlayer_UpdateBodyCombatStance_005B3D20(CPlayer* self)
{
    CPed_UpdateBodyCombatStance_0050CE50(self);
    SetStillCrosshairSize(self);
}

// Falling with flailing arms: some control in the air, and the level ends as in UpdateBodyDie.
// @fn 0x005B3E30 void(ecx)
extern "C" void CPlayer_UpdateBodyFallFlail_005B3E30(CPlayer* self)
{
    CPed_UpdateBodyFallFlail_0050CFC0(self);
    UpdateAirControl_00517BB0(self);
    if (!(TimeSinceDeath(self) >= 4.0)) {
        self->playerFlags &= ~PLAYER_LEVEL_ENDED;
    } else if (!(self->playerFlags & PLAYER_LEVEL_ENDED)) {
        EndLevel_005C2EC0(0);
        self->playerFlags |= PLAYER_LEVEL_ENDED;
    }
}

// Dead after a fall: here the level end is asked for every frame.
// @fn 0x005B3EA0 void(ecx)
extern "C" void CPlayer_UpdateBodyFallDieDamage_005B3EA0(CPlayer* self)
{
    CPed_UpdateBodyFallDieDamage_00511EE0(self);
    if (TimeSinceDeath(self) >= 4.0) {
        EndLevel_005C2EC0(0);
    }
    CPlayer_SetTargetPitch_0059D690(self, 60.0f);
}

// Standing against a wall: no free look until the move to the wall has blended in, and no movement.
// @fn 0x005B3EE0 void(ecx)
extern "C" void CPlayer_UpdateBodyWallStand_005B3EE0(CPlayer* self)
{
    CPed_UpdateBodyWallStand_0050D270(self);
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (body->m_prevState == BODYSTATE_36 && CurrentBodyAnim(body)->blendAmount < 0.99f) {
        CPlayer_StopFreeLook_00598EB0(self);
    }
    float* velocity = ((CPointMassPhysics*)self->physics)->velocity;
    velocity[3] = 0.0f;
    velocity[2] = 0.0f;
    velocity[1] = 0.0f;
    velocity[0] = 0.0f;
}

// Moving along a wall: the camera looks down a little in ped states 14 and 17.
// @fn 0x005B3F60 void(ecx)
extern "C" void CPlayer_UpdateBodyWallMove_005B3F60(CPlayer* self)
{
    CPed_UpdateBodyWallMove_0050D2C0(self);
    if (self->pedState == PEDSTATE_WALL_14 || self->pedState == PEDSTATE_WALL_17) {
        CPlayer_SetTargetPitch_0059D690(self, 15.0f);
    } else {
        CPlayer_SetTargetPitch_0059D690(self, 0.0f);
    }
}

// Pushing (body state 42), empty in CPed: runs a timer down and then clears two ped flags.
// @fn 0x005B4170 void(ecx)
extern "C" void CPlayer_UpdateBodyPush_005B4170(CPlayer* self)
{
    CPed_StopTorsoAction_004FE010(self, 1);
    float frameTime = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    float& timer = AT(float, self, 0x121C);
    timer = timer - frameTime;
    if (timer <= 0.0f) {
        timer = 0.0f;
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 0);
    }
}

// @fn 0x005B41F0 void(ecx)
extern "C" void CPlayer_UpdateTorsoHold_005B41F0(CPlayer* self)
{
    CPed_UpdateTorsoHold_0050DA90(self);
    if (self->executionState == 1) {
        CPlayer_SetTargetPitch_0059D690(self, FLT_MAX);
    }
}
