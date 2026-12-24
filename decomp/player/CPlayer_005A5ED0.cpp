// CPlayer: the constructor, where a throw goes, finding, starting and ending an environment execution (one that uses
// an object of the level), and the names of the fail states in the execution script.
#include <float.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Bouquet_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/ExecutionData_t.h"
#include "mh2/classes/FaceAnim_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LinkedListIterator_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/PendingExecution_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/neo_Cylinder.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_FLAG_1000 = 0x1000,
    PLAYER_FLAG_2000 = 0x2000,
    PLAYER_FLAG_8000000 = 0x8000000,
    PLAYER_EXECUTION_RELEASED = 0x80000000,  // (?) the execute button was let go too early
};

// Bits of CPed::pedFlags
enum : uint32_t {
    PED_FLAG_200 = 0x200,
    PED_FLAG_400 = 0x400,
    PED_FLAG_800 = 0x800,
};

enum : uint32_t {
    ENTITY_FLAG_1 = 0x1,
    ENTITY_ON_SCREEN = 0x11,  // (?) either bit
    ENTITY_FLAG_100 = 0x100,
    AUTOPED_AI_MASK = 0x3,  // the AI runs when both are set
    TYPE_FLAG_400000 = 0x400000,
};

enum : int32_t {
    TORSO_DEFAULT = 0,
    TORSO_6 = 6,
    TORSO_7 = 7,
    TORSO_8 = 8,
    TORSO_19 = 0x19,

    BODY_DAMAGE = 0x0D,  // the victim's body state during an execution
    BODY_USE = 0x30,
    ANIM_NONE = 0x820,
    ANIM_ENVIRONMENT_FIRST = 0x29C,  // BAT_DAMAGE_EXECUTE_...: the victim's execution animations

    BONE_415 = 0x415,

    // Execution kinds: those of the environment follow those of the weapons.
    EXECUTE_ENVIRONMENT_FIRST = 0x2E,
    EXECUTE_KIND_38 = 0x38,
    EXECUTE_BURN = 0x44,  // sets the victim on fire
    EXECUTE_KIND_45 = 0x45,
    EXECUTE_KIND_48 = 0x48,

    EXECUTION_STATE_ENVIRONMENT = 4,
    EXECUTION_ENVIRONMENT = 1,  // for the target test, the execution type and its sounds
    EXECUTION_JUMP = 2,

    EVENT_ENVIRONMENT_EXECUTION = 0x54,
    CHEAT_20 = 0x20,
    HUD_ITEM_300 = 300,
    BLEND_MODE_2 = 2,
};

// What a victim or the player does when a stage of an execution fails.
enum ExecutionFailState : int32_t {
    FAIL_NO_ANIM_DEAD = 0,
    FAIL_NO_ANIM_RECOVER = 1,
    FAIL_WOUNDED_TO_RECOVER = 2,
    FAIL_ON_KNEES_TO_RECOVER = 3,
    FAIL_ON_KNEES_TURNED_TO_RECOVER = 4,
    FAIL_WOUNDED_TURNED_TO_RECOVER = 5,
    FAIL_WOUNDED_TO_DEAD = 6,
    FAIL_WOUNDED_TO_DEAD_TOWARDS_PLAYER = 7,
    FAIL_ON_BACK_TO_RECOVER = 8,
    FAIL_ON_BACK_TO_DIE = 9,
    FAIL_FACING_TOWARDS_PLAYER_TO_DIE = 10,
    FAIL_FACING_TOWARDS_PLAYER_TO_RECOVER = 11,
    FAIL_PUKE_TO_RECOVER = 12,
    FAIL_GET_UP_TO_RECOVER = 13,
    FAIL_STANDING_TO_DIE_FACE_DW = 14,
    FAIL_STANDING_TO_DIE_FACE_UP = 15,
};

extern "C" {
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float angle);
// @abi 0x004ADEE0 eax(ecx,s0)
Matrix* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// The constructor of a matrix: zero, with 1 in the last corner.
// @abi 0x00476DE0 eax(ecx)
Matrix* Sub_00476DE0(Matrix* self);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x00584330 al(ecx,s0)
bool Cylinder_ContainsPoint_00584330(neo_Cylinder* self, const Vec4* point);
// @abi 0x00421390 void(ecx)
void AdvanceIterator_00421390(LinkedListIterator_t* self);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();

// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x004DEB10 eax(ecx)
ColResult_t* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D6490 eax(ecx,s0,s1,s2,s3,s4,s5,s6:b)
int32_t ColLine_t_FindClosestHitEx_004D6490(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                            ColResult_t* result, float* distance, int32_t boundsOnly,
                                            uint8_t filterByMaterial);

// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x00402C00 eax(s0,s1)
int32_t CPedBodyAnim_t_GetExecuteAnimOffset_00402C00(int32_t kind, int32_t variant);
// @abi 0x00489520 eax(s0)
const char* CPedBodyAnim_t_GetBodyAnimName_00489520(int32_t animId);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048CAD0 void(ecx,s0,s1,s2,s3:b)
void CPedBodyAnim_t_SetStateDamageExecute_0048CAD0(CPedBodyAnim_t* self, word_t kind, word_t variant, float a3,
                                                   uint8_t a4);
// @abi 0x007CDC00 void(ecx,s0,s1)
void CPedBodyAnim_t_SetStateUseExecute_007CDC00(CPedBodyAnim_t* self, int32_t kind, int32_t variant);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x004F78C0 eax(ecx)
int32_t CPedTorsoAnim_t_IsHolding_004F78C0(CPedTorsoAnim_t* self);
// @abi 0x00402540 eax(ecx)
int32_t CPedTorsoAnim_t_IsAiming_00402540(CPedTorsoAnim_t* self);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);
// @abi 0x005F87C0 eax(ecx,s0)
FaceAnim_t* FaceAnim_t_FaceAnim_t_005F87C0(FaceAnim_t* self, CPed* ped);
// @abi 0x00586420 void(ecx,s0)
void StreamedAnimationManager_MarkFinished_00586420(Neo_StreamedAnimationManager* self, int32_t index);
// @abi 0x00586440 void(ecx,s0,s1)
void StreamedAnimationManager_AddUser_00586440(Neo_StreamedAnimationManager* self, int32_t index, void* ped);

// @abi 0x004E4A00 void(ecx)
void CEntity_OnRemoved_004E4A00(CEntity* self);
// @abi 0x00533880 eax(ecx,s0)
int32_t CUseable_TryAbortUse_00533880(CUseable* self, int32_t force);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x005E6760 void(s0,s1)
void SetClumpTextureColour_005E6760(void* clump, const word_t* dualTexture);
// @abi 0x00527140 void(ecx)
void CCollectable_StopAnim_00527140(CCollectable* self);
// @abi 0x00528CB0 void(ecx)
void CCollectable_UpdateBoneMatrices_00528CB0(CCollectable* self);
// @abi 0x00527DA0 eax(ecx,s0)
word_t CWeaponCollectable_HasStageClumpBone_00527DA0(CWeaponCollectable* self, word_t variant);
// @abi 0x00527E50 void(ecx)
void CWeaponCollectable_SwapOutStageClump_00527E50(CWeaponCollectable* self);

// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x004F7020 void(ecx,s0:b)
void CCharacter_UpdateLightingFromGround_004F7020(CCharacter* self, bool force);
// @abi 0x0041F061 eax(ecx,s0)
int32_t CPed_TestMatrixFits_0041F061(CPed* self, Matrix* matrix);
// @abi 0x0042E11D al(ecx)
bool CPed_IsCrawling_0042E11D(CPed* self);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004FF260 void(ecx,s0)
void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t blendBack);
// @abi 0x00501AA0 al(ecx,s0)
bool CPed_DropMatrixToGround_00501AA0(CPed* self, Matrix* matrix);
// @abi 0x00502FE0 void()
void CPed_RestoreAllHeads_00502FE0();
// @abi 0x00506BE0 eax(ecx,s0,s1)
int32_t CPed_SwitchToInventorySlot_00506BE0(CPed* self, int32_t slot, int32_t immediately);
// @abi 0x00506F50 void(ecx,s0,s1,s2,s3,s4)
void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow,
                                 int32_t skipFitTest, int32_t freeze);
// @abi 0x0051E860 eax(ecx,s0)
void* CAutoPed_CAutoPed_0051E860(CAutoPed* self, void* typeData);
// @abi 0x00520710 void(ecx)
void CHunter_StartHeadBurn_00520710(CHunter* self);
// @abi 0x00521C50 void(ecx,s0:b)
void CHunter_AlignToEnvExecution_00521C50(CHunter* self, bool finishNow);

// @abi 0x00429716 void(ecx,s0:b,s1)
void CPlayer_FreezeExecutionAnims_00429716(CPlayer* self, bool freeze, float time);
// Whether the player can execute the ped from where it stands. Stores what goes to CPlayer +1184.
// @abi 0x00434C42 eax(ecx,s0,s1,s2,s3)
int32_t CPlayer_CanExecute_00434C42(CPlayer* self, CPed* ped, int32_t wasTarget, int32_t* result, int32_t kind);
// @abi 0x005958F0 eax(ecx)
CameraShake_t* CameraShake_t_Ctor_005958F0(CameraShake_t* self);
// @abi 0x00596AE0 eax(ecx)
void* Bouquet_t_Ctor_00596AE0(Bouquet_t* self);
// @abi 0x00596B00 void(ecx,s0)
void Bouquet_t_Create_00596B00(Bouquet_t* self, void* owner);
// @abi 0x00598100 void(ecx,s0:b)
void Sub_00598100(CPlayer* self, uint8_t a1);
// @abi 0x005981A0 eax(ecx)
word_t CPlayer_IsExecutionPending_005981A0(CPlayer* self);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x005985C0 void(ecx)
void CPlayer_ResetHoldTimers_005985C0(CPlayer* self);
// @abi 0x00599140 void(ecx)
void CPlayer_TryEndCrouch_00599140(CPlayer* self);
// @abi 0x00599290 al(ecx)
bool CPlayer_IsFreeAiming_00599290(CPlayer* self);
// @abi 0x00599840 eax(ecx)
int32_t CPlayer_GetExecutionLevel_00599840(CPlayer* self);
// @abi 0x005998D0 void(ecx,s0,s1)
void CPlayer_AddExecutionHealth_005998D0(CPlayer* self, int32_t row, int32_t column);
// @abi 0x00599A60 eax(ecx)
word_t CPlayer_PrepareEnvironmentExecution_00599A60(CPlayer* self);
// @abi 0x00599EB0 void()
void CPlayer_EnableAllWeaponSlots_00599EB0();
// @abi 0x0059A500 eax(ecx)
void* PendingExecution_t_Clear_0059A500(PendingExecution_t* self);
// @abi 0x0059D690 void(ecx,s0)
void CPlayer_SetTargetPitch_0059D690(CPlayer* self, float pitch);
// @abi 0x005A3280 void(ecx,s0)
void CPlayer_CheckExecution_005A3280(CPlayer* self, int32_t start);
// @abi 0x005A3680 void(ecx)
void CPlayer_FaceTargetForExecution_005A3680(CPlayer* self);
// @abi 0x005A5E50 eax(ecx,s0)
int32_t CPlayer_GetAimPosition_005A5E50(CPlayer* self, Vec4* position);
// @abi 0x005A7150 void(ecx)
void CPlayer_ClearLockTarget_005A7150(CPlayer* self);

// @abi 0x005B37D0 void()
void OnExecution_005B37D0();
// Counts an environment execution (?).
// @abi 0x005B3810 void()
void Sub_005B3810();
// @abi 0x005B3890 void(s0)
void AddViolence_005B3890(uint32_t kind);
// @abi 0x005B5AD0 eax(ecx)
ExecutionData_t* ExecutionData_t_Ctor_005B5AD0(ExecutionData_t* self);
// @abi 0x005B5BC0 void(ecx)
void ExecutionData_t_HidePrompts_005B5BC0(ExecutionData_t* self);
// @abi 0x007B3B90 void(ecx,s0,s1:b)
void cAI_Manager_t_BeginExecution_007B3B90(void* self, CEntity* victim, bool environmental);
// @abi 0x007B3C60 void(ecx)
void cAI_Manager_t_EndExecution_007B3C60(void* self);

// @abi 0x004C5A00 void(ecx,s0,s1)
void cMusicManager_PlayExecutionAudio_004C5A00(cMusicManager* self, int32_t slot, int32_t kind);
// @abi 0x004C6B80 void(ecx)
void cMusicManager_ClearExecutionPending_004C6B80(cMusicManager* self);
// @abi 0x004C7850 void(ecx,s0,s1,s2)
void cMusicManager_PrepareExecutionAudio_004C7850(cMusicManager* self, const char* weapon, int32_t level, int32_t kind);
// @abi 0x005AEFC0 void()
void Sub_005AEFC0();
// @abi 0x005AEFE0 void()
void Sub_005AEFE0();
// @abi 0x005CAA40 void(ecx)
void FollowCamera_t_ResetBehindPlayer_005CAA40(Camera_t* camera);
// @abi 0x005CAE70 al(ecx,s0,s1,s2:b)
bool FollowCamera_t_SelectPreset_005CAE70(void* self, const char* name, float a2, bool a3);
// @abi 0x00606B80 void(s0,s1,s2,s3)
void CColourRamp_t_PushRamp_00606B80(int32_t level, const char* textureName, int32_t slice, float fadeTime);
// @abi 0x0041CD6C eax()
HudManager_t* HudManager_t_GetInstance_0041CD6C();
// @abi 0x00559DA0 void(ecx,s0,s1:b)
void HudManager_t_SetItemVisible_00559DA0(HudManager_t* self, int32_t id, uint8_t visible);

extern uint8_t vt_CPlayer_00668F3C[];
extern PtrList_t g_Hunters_00758834;
extern const Vec4 g_AxisX_006B3218;
extern const Vec4 g_AxisY_006B3228;
extern Camera_t* g_Camera_00789488;
extern cMusicManager g_MusicManager_006FC1B8;
extern uint8_t g_AiManager_006E5F78[];
extern Neo_StreamedAnimationManager* g_StreamedAnimationManager_00789470;
extern ExecutionData_t* g_ExecutionData_0077B4DC;
extern String_t g_ExecutionRampTexture_00797718;
extern int32_t g_ActiveCheats_0076BE40;
extern uint8_t g_Unknown_0076F4BC;
extern float g_EnvExecutionRangeSq_006D0C5C;  // squared distance to a hunter
extern float g_MatrixBlendTime_00699180;
extern float g_ViewScale_00788C4C;
extern uint32_t g_ExecutionStartMs_0076E5BC;
extern int32_t g_Saved7897FC_0076E5C0;  // 007897FC from before the environment execution
extern int8_t g_PresetTestMode_007897FC;               // (?) belongs to the camera; -1 while an environment execution runs
extern float g_BasePitch_006D029C;
extern uint8_t g_0076E5B1;  // start value of CPlayer +1120
extern float g_CameraFrameCount_0076F2B8;
extern float g_NextBreathTime_0076E5B8;
extern float g_NextHeartbeatTime_0076E5E0;
extern float g_QteLength_006D0C54;  // copies of the QTM_ values of the player's type
extern float g_QteBaseDifficulty_006D0C58;
extern float g_QteStaminaWeight_0076E5F4;
extern float g_QteWeightA_0076E5F8;
extern float g_QteWeightB_0076E5FC;
extern word_t g_PlayerDualTexture_0075C0A0;  // a texture laid over the player's model
}

// Rows of a matrix: 0 right, 1 up, 2 forward, 3 position.
static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

static inline Matrix* RootMatrix(const CEntity* entity)
{
    return &((Clump_t*)entity->clump)->rootFrame->local;
}

static inline Vec4* Position(const CEntity* entity)
{
    return Row(RootMatrix(entity), 3);
}

static inline CHunter* Victim(const CPlayer* self)
{
    return (CHunter*)self->executionTarget;
}

// The original sets whole four-float vectors, with the word after the Vec3 of a class.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline void ClearVector(void* v)
{
    *(Vec4*)v = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
}

static inline bool IsNearZero(const Vec4& v)
{
    return __builtin_fabsf(v.x) <= 1e-5f && __builtin_fabsf(v.y) <= 1e-5f && __builtin_fabsf(v.z) <= 1e-5f;
}

// The arms are free to begin an environment execution.
static inline bool IsTorsoReady(CPlayer* self)
{
    if (!g_Unknown_0076F4BC || !CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)0)) {
        return false;
    }
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    return CPedTorsoAnim_t_IsHolding_004F78C0(torso) || CPedTorsoAnim_t_IsAiming_00402540(torso)
        || torso->m_state == TORSO_DEFAULT || torso->m_state == TORSO_19;
}

static inline bool IsCarryingFlaggedEntity(const CPlayer* self)
{
    const CEntity* carried = (CEntity*)self->carriedEntity;
    return carried && (((CTypeData*)carried->typeData)->flags & TYPE_FLAG_400000);
}

// Each frame: looks for the nearest hunter that stands at a usable execution object and sets execution state 4 when
// there is one; otherwise goes on to look for an ordinary execution. With start set, prepares the environment
// execution of the target found before.
// @fn 0x005A5ED0 void(ecx,s0)
extern "C" void CPlayer_CheckEnvironmentExecution_005A5ED0(CPlayer* self, int32_t start)
{
    self->executionState = 0;
    if (CPlayer_IsExecuting_005981B0(self) || CPlayer_IsExecutionPending_005981A0(self)) {
        return;
    }
    if (self->tranqHits != 0 || CPlayer_IsFreeAiming_00599290(self)) {
        self->executionTarget = nullptr;
        return;
    }
    if ((uint8_t)CPed_IsCrouching_004F8D70(self) || CPed_IsCrawling_0042E11D(self)) {
        return;
    }
    if (start) {
        const CHunter* target = Victim(self);
        if (!target || target->health <= 0.0f || !target->envExecution) {
            self->executionTarget = nullptr;
            return;
        }
    }
    if (!IsTorsoReady(self) && !IsCarryingFlaggedEntity(self)) {
        return;
    }
    if (start) {
        CPlayer_PrepareEnvironmentExecution_00599A60(self);
        return;
    }

    const CHunter* oldTarget = Victim(self);
    self->executionTarget = nullptr;
    float nearest = FLT_MAX;
    int32_t result = 0;
    LinkedListIterator_t it;
    it.list = (LinkedList_t*)&g_Hunters_00758834;
    it.current = (LinkedListNode_t*)g_Hunters_00758834.head;
    it.prev = nullptr;
    it.next = nullptr;
    for (; it.current; AdvanceIterator_00421390(&it)) {
        CHunter* hunter = (CHunter*)it.current->data;
        EnvironmentalExecution* execution = hunter->envExecution;
        if (!execution || !(hunter->flags & ENTITY_ON_SCREEN)) {
            continue;
        }
        Vec4 toHunter;
        Vec3Sub_00415CA0(&toHunter, Position(hunter), Position(self));
        float distanceSq = Vec3_LengthSquared_0060DA30(&toHunter);
        bool inRange = g_EnvExecutionRangeSq_006D0C5C > distanceSq;
        bool inArea = false;
        if (CallThis<bool>(VFUNC(execution, 0x74), execution)) {
            inArea = Cylinder_ContainsPoint_00584330((neo_Cylinder*)execution->area, Position(self));
        }
        if (!inRange && !inArea) {
            continue;
        }
        // the locked hunter wins over nearer ones while the player stands in the object's area
        bool isLocked = inArea && self->target && self->target == hunter;
        if ((nearest > distanceSq || isLocked)
            && CPlayer_CanExecute_00434C42(self, hunter, hunter == oldTarget, &result, EXECUTION_ENVIRONMENT)) {
            nearest = distanceSq;
            self->executionTarget = hunter;
            AT(int32_t, self, 0x1184) = result;
        }
    }

    int32_t torsoState = self->m_pTorsoAnim->m_state;
    bool busy = torsoState == TORSO_6 || torsoState == TORSO_7 || torsoState == TORSO_8;
    const CHunter* target = Victim(self);
    if (target && AT(int32_t, target, 0x2C4) == 0 && AT(int32_t, target, 0x2D0) == 0 && !busy) {
        self->executionState = EXECUTION_STATE_ENVIRONMENT;
        int32_t kind = target->envExecution->executionType + EXECUTE_ENVIRONMENT_FIRST;
        int32_t offset = CPedBodyAnim_t_GetExecuteAnimOffset_00402C00(kind, 0);
        const char* animName = CPedBodyAnim_t_GetBodyAnimName_00489520(offset + ANIM_ENVIRONMENT_FIRST);
        // the sounds are named after the object, which follows this prefix
        const char* objectName = animName + (sizeof("BAT_DAMAGE_EXECUTE_ENVIRONMENTAL_") - 1);
        cMusicManager_PrepareExecutionAudio_004C7850(&g_MusicManager_006FC1B8, objectName, 0, EXECUTION_ENVIRONMENT);
        self->playerFlags &= ~PLAYER_EXECUTION_RELEASED;
        return;
    }
    cMusicManager_ClearExecutionPending_004C6B80(&g_MusicManager_006FC1B8);
    CPlayer_CheckExecution_005A3280(self, 0);
}

// The velocity of a thrown item: 99 percent of the way from the least to the greatest throw velocity of the player's
// type, turned to the aimed position and the player's view, plus the player's own velocity.
// @fn 0x005A6400 void(ecx,s0)
extern "C" void CPlayer_GetThrowVelocity_005A6400(CPlayer* self, Vec4* velocity)
{
    CPlayerTypeData* typeData = (CPlayerTypeData*)self->typeData;
    Vec4 range = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&range, &typeData->maxThrowVelocity, &typeData->minThrowVelocity);
    Vec4 part = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&part, &range, 0.99f);
    Vec4 localVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&localVelocity, &typeData->minThrowVelocity, &part);

    Vec4 aimPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    Matrix matrix;
    Matrix_t_operatorAssign_004ADEE0(&matrix, RootMatrix(self));
    if (CPlayer_GetAimPosition_005A5E50(self, &aimPosition)) {
        const CEntity* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
        Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&direction, &aimPosition, Position(item));
        direction.y = 0.0f;
        if (!IsNearZero(direction)) {
            Vec3_Scale_0060D860(&direction, &direction, (float)(1.0 / Vec3_Length_0060DA40(&direction)));
        }

        float cosine = Vec3_Dot_0060D8E0(&direction, Row(RootMatrix(self), 2));
        if (cosine < -1.0f) {
            cosine = -1.0f;
        } else if (cosine > 1.0f) {
            cosine = 1.0f;
        }
        float angle = (float)((double)ACos_004226E0(cosine) * 180.0 / (double)3.1415927f);
        if (Vec3_Dot_0060D8E0(&direction, Row(RootMatrix(self), 0)) < 0.0f) {
            angle = -angle;
        }
        Matrix_Rotate_0057F6A0(&matrix, &g_AxisY_006B3228, (float)((double)angle - 2.0));
    }
    Matrix_Rotate_0057F6A0(&matrix, &g_AxisX_006B3218, AT(float, self, 0x330));

    Vec3_RotateBy_00580390(velocity, &localVelocity, &matrix);
    Vec3_Add_0060D800(velocity, velocity, ((CPointMassPhysics*)self->physics)->velocity);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_200, 0);
    self->playerFlags = (self->playerFlags & ~PLAYER_FLAG_2000) | PLAYER_FLAG_8000000;
    CPlayer_SetTargetPitch_0059D690(self, FLT_MAX);
}

// Starts the pending environment execution: both peds change to their execution animations, the victim and the player
// are put in their places at the object, and the camera takes the preset named after the object. When one of the peds
// cannot change its state, both go back to the states they were in.
// @fn 0x005A7970 void(ecx)
extern "C" void CPlayer_StartEnvironmentExecution_005A7970(CPlayer* self)
{
    CHunter* victim = (CHunter*)self->pendingTarget;
    self->executionTarget = victim;
    AT(int32_t, self, 0x1184) = AT(uint8_t, self, 0x12E5);
    AT(uint8_t, self, 0x102C) = 0;
    AT(Vec4, victim, 0xF24) = *Position(victim);
    AT(Vec4, self, 0xF24) = *Position(self);
    self->executionType = EXECUTION_ENVIRONMENT;
    victim->envExecution = (EnvironmentalExecution*)self->environmentObject;
    EnvironmentalExecution* execution = victim->envExecution;
    int32_t kind = execution->executionType + EXECUTE_ENVIRONMENT_FIRST;

    if (g_ActiveCheats_0076BE40 != CHEAT_20) {
        CColourRamp_t_PushRamp_00606B80(3, g_ExecutionRampTexture_00797718.text, 3, 0.5f);
    }

    int32_t ownState = self->m_pBodyAnim->currentState;
    int32_t victimState = Victim(self)->m_pBodyAnim->currentState;
    Neo_StreamedAnimationManager* animations = g_StreamedAnimationManager_00789470;
    StreamedAnimationManager_AddUser_00586440(animations, self->executionAnimHandle, self);
    StreamedAnimationManager_AddUser_00586440(animations, self->executionAnimHandle, self->executionTarget);
    CPedBodyAnim_t_SetStateUseExecute_007CDC00(self->m_pBodyAnim, kind, 0);
    CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
    cMusicManager_PlayExecutionAudio_004C5A00(&g_MusicManager_006FC1B8, 0, EXECUTION_ENVIRONMENT);
    g_ExecutionStartMs_0076E5BC = Clock_t_GetElapsedMs_004B1840();

    bool isBurning = kind == EXECUTE_BURN;
    if (isBurning) {
        AT(uint8_t, self, 0x1105) = 1;  // the fire is still to be started
    }
    if (self->m_pBodyAnim->currentState != BODY_USE) {
        CPedBodyAnim_t_SetBodyState_0048C950(self->m_pBodyAnim, ownState, ANIM_NONE);
        return;
    }
    CPedBodyAnim_t_SetStateDamageExecute_0048CAD0(Victim(self)->m_pBodyAnim, kind, 0, 0.0f, 0);
    CPedBodyAnim_t_TryChangeState_0048F5D0(Victim(self)->m_pBodyAnim, 1);
    if (Victim(self)->m_pBodyAnim->currentState != BODY_DAMAGE) {
        CPedBodyAnim_t_SetBodyState_0048C950(self->m_pBodyAnim, ownState, ANIM_NONE);
        CPedBodyAnim_t_SetBodyState_0048C950(Victim(self)->m_pBodyAnim, victimState, ANIM_NONE);
        return;
    }

    if (!isBurning) {
        if (AT(int16_t, execution, 0x258) > 1) {  // length of the animation name
            CEntity* object = (CEntity*)execution->objectEntity;
            const char* animation = execution->objectAnimation;
            StreamedAnimationManager_AddUser_00586440(animations, self->executionAnimHandle, object);
            // plays the animation (?)
            CallThis<void>(VFUNC(object, 0x60), object, animation, (int32_t)0, (int32_t)1, (int32_t)1);
        }
        AT(CPlayer*, self->executionTarget, 0x32C) = self;
        CPlayer_ClearLockTarget_005A7150(self);

        Matrix matrix;
        Sub_00476DE0(&matrix);
        CHunter_AlignToEnvExecution_00521C50(Victim(self), true);
        *Row(&matrix, 3) = AT(Vec4, execution, 0x224);
        *Row(&matrix, 2) = AT(Vec4, execution, 0x234);
        *Row(&matrix, 1) = g_AxisY_006B3228;
        Vec3_Cross_0060D910(Row(&matrix, 0), Row(&matrix, 1), Row(&matrix, 2));
        CPed_DropMatrixToGround_00501AA0(self, &matrix);
        Matrix_t_operatorAssign_004ADEE0(RootMatrix(self), &matrix);
        CPed_BlendToMatrix_00506F50(self, &matrix, g_MatrixBlendTime_00699180, 1, 0, 1);
    } else {
        AT(CPlayer*, self->executionTarget, 0x32C) = self;
        CPlayer_ClearLockTarget_005A7150(self);
    }

    AT(int32_t, self->executionTarget, 0x3D4) = 1;
    Victim(self)->autoPedFlags |= 2;
    AT(int32_t, Victim(self)->collisionObject, 0x2C) = 1;  // collision off
    CallThis<void>(VFUNC(Victim(self)->physics, 0x44), Victim(self)->physics);
    CallThis<void>(VFUNC(Victim(self)->physics, 0x38), Victim(self)->physics);
    Victim(self)->flags |= ENTITY_FLAG_100;
    CPed_SetPedFlag_004F95C0(Victim(self), PED_FLAG_800, 1);
    if (isBurning) {
        CPlayer_FaceTargetForExecution_005A3680(self);
    }
    Victim(self)->flags |= ENTITY_FLAG_1;
    CUseable* useable = (CUseable*)Victim(self)->useable;
    if (useable && useable->user == self->executionTarget) {
        CUseable_TryAbortUse_00533880(useable, 1);
    }

    CAnimBlendAssociation_SetCurrentTime_004AAA10(CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim), 0.0f);
    CAnimBlendAssociation_SetCurrentTime_004AAA10(
        CPedBodyAnim_t_GetCurrentAnim_004179DD(Victim(self)->m_pBodyAnim), 0.0f);
    CPed_SwitchToInventorySlot_00506BE0(self, 0, 1);
    Sub_005AEFE0();

    // The camera preset has the name of the animation without its prefix, except for two objects.
    char text[64] = "BAT_DAMAGE_EXECUTE_ENVIRONMENTAL_";
    size_t prefixLength = strlen(text);
    int32_t offset = CPedBodyAnim_t_GetExecuteAnimOffset_00402C00(kind, 0);
    const char* objectName =
        CPedBodyAnim_t_GetBodyAnimName_00489520(offset + ANIM_ENVIRONMENT_FIRST) + prefixLength;
    if (strcmp(objectName, "FIREEXT") == 0) {
        objectName = "FIRE_EXT_EE";
    } else if (strcmp(objectName, "CHAIR") == 0) {
        objectName = "CHAIR_EE";
    }
    _snprintf(text, 30, "ENVEXEC_%s", objectName);

    g_Saved7897FC_0076E5C0 = g_PresetTestMode_007897FC;
    if (!isBurning) {
        g_PresetTestMode_007897FC = -1;
    }
    FollowCamera_t_SelectPreset_005CAE70(g_Camera_00789488, text, 0.0f, true);
    Sub_005AEFC0();
    self->flags |= ENTITY_FLAG_100;
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 1);
    cAI_Manager_t_BeginExecution_007B3B90(g_AiManager_006E5F78, Victim(self), true);
    TriggerEntityEvent_005DFCC0(execution, EVENT_ENVIRONMENT_EXECUTION);
    CPlayer_AddExecutionHealth_005998D0(self, 1, CPlayer_GetExecutionLevel_00599840(self));
    g_ViewScale_00788C4C = 1.0f;
    self->executing = 1;
}

static ExecutionData_t* GetExecutionData()
{
    if (!g_ExecutionData_0077B4DC) {
        ExecutionData_t* data = (ExecutionData_t*)Mem_Alloc_00580ED0(sizeof(ExecutionData_t));
        g_ExecutionData_0077B4DC = data ? ExecutionData_t_Ctor_005B5AD0(data) : nullptr;
    }
    return g_ExecutionData_0077B4DC;
}

// Constructor of ColLine_t, inlined.
static inline void InitLine(ColLine_t* line, const Vec4& start, const Vec4& end)
{
    ClearVector(&line->Delta);
    ClearVector(&line->Direction);
    Whole(line->Start) = start;
    Whole(line->End) = end;
    Vec3_Sub_0060D830(&line->Delta, &line->End, &line->Start);
    line->LengthSquared = Vec3_LengthSquared_0060DA30(&line->Delta);
    line->Length = (float)sqrt((double)line->LengthSquared);
    if (line->Length > 0.0f) {
        Vec3_Scale_0060D860(&line->Direction, &line->Delta, (float)(1.0 / line->Length));
    }
}

// After an execution the player's root is still where it began: puts the player on the ground below where the
// animation has carried the body, or, after a jump execution without room there, where the victim is.
static inline void MoveToAnimatedPosition(CPlayer* self)
{
    Frame_t* bone = CPed_GetBoneNode_004F7E00(self, BONE_415);
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    Vec4 start = *Row(&bone->world, 3);
    Vec4 drop = {0.0f, 2.0f, 0.0f, 0.0f};
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&end, &start, &drop);

    ColResult_t ground;
    ColResult_t_Constructor_004DEB10(&ground);
    float distance = FLT_MAX;
    ColLine_t line;
    InitLine(&line, start, end);
    MarkIgnoreEntity_004D1040(self);
    int32_t hit = ColLine_t_FindClosestHitEx_004D6490(&line, 0xFBFFFFFE, 1, 0, &ground, &distance, 0, 0);
    PopIgnoreEntity_004D1030();
    if (!hit) {
        return;
    }

    Matrix matrix = *RootMatrix(self);
    *Row(&matrix, 3) = Whole(ground.point);
    MarkIgnoreEntity_004D1040(Victim(self));
    const Vec4* position = nullptr;
    if (CPed_TestMatrixFits_0041F061(self, &matrix)) {
        position = Row(&matrix, 3);
    } else if (self->pendingExecutionType == EXECUTION_JUMP) {
        position = Position(Victim(self));
    }
    if (position) {
        CallThis<void>(VFUNC(self, 0x1B8), self, position, (int32_t)1);  // SetPosition
    }
    PopIgnoreEntity_004D1030();
}

// Ends an execution of any type: counts it, puts away the execution weapon and the prompts, moves the player to where
// the animation ended and forgets the target. The argument is not used.
// @fn 0x005A8600 void(ecx,s0)
extern "C" void CPlayer_EndExecution_005A8600(CPlayer* self, word_t)
{
    CPlayer_FreezeExecutionAnims_00429716(self, false, 0.0f);

    EnvironmentalExecution* execution = (EnvironmentalExecution*)self->environmentObject;
    if (execution) {
        int32_t kind = execution->executionType + EXECUTE_ENVIRONMENT_FIRST;
        if (kind == EXECUTE_BURN) {
            CEntity_OnRemoved_004E4A00(execution);
            Victim(self)->envExecution = nullptr;
            CHunter_StartHeadBurn_00520710(Victim(self));
        } else if (kind != EXECUTE_KIND_45 && kind != EXECUTE_KIND_38 && kind != EXECUTE_KIND_48
                   && kind != EXECUTE_ENVIRONMENT_FIRST) {
            AT(uint8_t, self->executionTarget, 0x1044) = 1;
        }
        g_PresetTestMode_007897FC = (int8_t)g_Saved7897FC_0076E5C0;
        self->environmentObject = nullptr;
    }
    if (AT(uint8_t, self, 0x102C) == 0) {
        int32_t violence;
        if (execution) {
            Sub_005B3810();
            violence = 5;
        } else {
            OnExecution_005B37D0();
            violence = self->executionType == EXECUTION_JUMP ? 6 : CPlayer_GetExecutionLevel_00599840(self) + 1;
        }
        AddViolence_005B3890(violence);
    }

    self->flags &= ~ENTITY_FLAG_100;
    self->executionState = 0;
    cAI_Manager_t_EndExecution_007B3C60(g_AiManager_006E5F78);
    CWeaponCollectable* weapon = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    AT(int32_t, self, 0x1017) = 0;
    AT(int32_t, self, 0x101B) = 0;
    AT(int32_t, self, 0x1020) = 0;
    CPed_RestoreAllHeads_00502FE0();
    if (!CWeaponCollectable_HasStageClumpBone_00527DA0(weapon, self->m_pBodyAnim->m_executeVariant)) {
        CCollectable_StopAnim_00527140(weapon);
        CWeaponCollectable_SwapOutStageClump_00527E50(weapon);
    }
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item) {
        CCollectable_UpdateBoneMatrices_00528CB0(item);
    }
    CallThis<void>(VFUNC(self, 0x1C0), self, self->executionHeading, (int32_t)1);  // SetHeading
    CPed_EndMatrixBlend_004FF260(self, 1);

    MoveToAnimatedPosition(self);

    CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
    CPedBodyAnim_t_Update_00410BA9(self->m_pBodyAnim);
    CEntityAnim_Update_004033CC(self->entityAnim, self);
    CCharacter_UpdateLightingFromGround_004F7020(self, true);
    if (Victim(self)->health > 0.0f) {
        Victim(self)->flags &= ~ENTITY_FLAG_1;
    }
    self->executionHoldTime = 0.0f;
    self->executionTarget = nullptr;
    FollowCamera_t_ResetBehindPlayer_005CAA40(g_Camera_00789488);
    self->executing = 0;
    self->executionType = 0;
    StreamedAnimationManager_MarkFinished_00586420(g_StreamedAnimationManager_00789470, self->executionAnimHandle);
    self->executionAnimHandle = -1;
    CPlayer_TryEndCrouch_00599140(self);
    ExecutionData_t_HidePrompts_005B5BC0(GetExecutionData());
    self->executionHoldStarted = 0;
    AT(int32_t, self, 0x114C) = 0;
    AT(int32_t, self, 0x1150) = 0;
    AT(int32_t, self, 0x1154) = 0;
    self->gestureStarted = false;
    self->gestureMatched = false;
    self->gestureLevel = 0;
    CPlayer_ClearLockTarget_005A7150(self);
}

static inline Matrix* NewMatrix()
{
    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (matrix) {
        *matrix = Matrix{};
        matrix->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(matrix);
    return matrix;
}

// Constructor.
// @fn 0x005A8BB0 eax(ecx,s0)
extern "C" CPlayer* CPlayer_Ctor_005A8BB0(CPlayer* self, CPlayerTypeData* typeData)
{
    CAutoPed_CAutoPed_0051E860(self, typeData);
    self->crosshairSpread = 0.0f;
    self->vtable = (void**)vt_CPlayer_00668F3C;
    AT(float, self, 0x100C) = 0.0f;
    self->executionsAllowed = true;
    AT(int32_t, self, 0x1010) = 0;
    AT(uint8_t, self, 0x1014) = 0;
    self->controlLocked = false;
    AT(uint8_t, self, 0x1024) = 0;
    AT(uint8_t, self, 0x1025) = 0;
    AT(uint8_t, self, 0x102C) = 0;
    AT(uint8_t, self, 0x1042) = 0;
    ClearVector(&AT(Vec4, self, 0x1044));
    ClearVector(&AT(Vec4, self, 0x1054));
    ClearVector(&AT(Vec4, self, 0x1064));
    ClearVector(&AT(Vec4, self, 0x1078));
    ClearVector(&AT(Vec4, self, 0x1088));
    self->freeLookActive = false;
    self->lookYaw = 0.0f;
    self->keepHeading = false;
    self->lookPitch = 0.0f;
    self->yawSpeed = 0.0f;
    self->lookPitchSpeed = 0.0f;
    self->minPitch = 0.0f;
    self->maxPitch = 0.0f;
    self->leanX = 0.0f;
    self->leanY = 0.0f;
    CameraShake_t_Ctor_005958F0(self->cameraShake);

    self->lastRepeatActionTime = 0;
    AT(int32_t, self, 0x10F4) = 0;
    AT(int32_t, self, 0x10F8) = 0;
    AT(int32_t, self, 0x10FC) = 0;
    AT(uint8_t, self, 0x1101) = 0;
    AT(uint8_t, self, 0x1102) = 0;
    AT(uint8_t, self, 0x1103) = 0;
    AT(uint8_t, self, 0x1105) = 0;
    AT(float, self, 0x1108) = 0.0f;
    AT(float, self, 0x110C) = 0.0f;
    AT(uint8_t, self, 0x1118) = 0;
    AT(uint8_t, self, 0x1119) = 0;
    self->playerFlags = 0;
    self->stamina = 1.0f;
    AT(uint8_t, self, 0x1120) = g_0076E5B1;
    self->camera = nullptr;
    self->pitch = g_BasePitch_006D029C;
    AT(int32_t, self, 0x1134) = 0;
    self->nearbyPickup = nullptr;
    AT(float, self, 0x1138) = 0.0f;
    self->carriedEntity = nullptr;
    self->executionTarget = nullptr;
    Bouquet_t_Ctor_00596AE0((Bouquet_t*)self->bouquetItems);

    self->executionHeading = 0.0f;
    self->executionType = 0;
    self->executing = 0;
    self->aimSpread = 1.0f;
    AT(int32_t, self, 0x1180) = 0;
    self->toggledPed = nullptr;
    self->lockCandidates.count = 0;
    self->lockCandidates.head = nullptr;
    self->lockCandidates.tail = nullptr;
    self->lockCandidates.cursor = nullptr;
    self->target = nullptr;
    self->lastLockTarget = nullptr;
    self->aimPosition = Vec3{0.0f, 0.0f, 0.0f};
    self->aimPositionW = 0.0f;
    self->lockTurnTime = 0;
    self->lockStartHeading = 0.0f;
    AT(int32_t, self, 0x11D8) = 0;
    self->lockStartPitch = 0.0f;
    self->selectedWeaponSlot = 14;
    AT(float, self, 0x11DC) = 0.0f;
    AT(int32_t, self, 0x1254) = 0;
    self->targetPitch = 0.0f;
    self->pitchSpeed = 0.0f;
    AT(float, self, 0x11E8) = 0.0f;
    AT(float, self, 0x11EC) = 0.0f;
    AT(float, self, 0x11F0) = 0.1f;
    AT(float, self, 0x1208) = 0.0f;
    AT(float, self, 0x120C) = 0.0f;
    self->staminaDelay = 0.0f;
    AT(float, self, 0x1218) = 0.0f;
    AT(float, self, 0x121C) = 0.0f;
    AT(float, self, 0x1224) = 0.0f;
    AT(float, self, 0x1228) = 0.0f;
    AT(float, self, 0x122C) = 0.0f;
    AT(float, self, 0x1230) = 0.0f;
    AT(float, self, 0x1248) = 0.0f;
    AT(float, self, 0x1258) = 1.0f;
    AT(float, self, 0x125C) = 0.0f;
    self->recoilTimer = 0.0f;
    self->recoilDuration = 0.0f;
    self->recoilKick = Vec2{0.0f, 0.0f};
    self->scopeStartStick = Vec2{0.0f, 0.0f};
    ClearVector(&AT(Vec4, self, 0x1288));
    ClearVector(&AT(Vec4, self, 0x12A8));
    AT(int32_t, self, 0x12B8) = 0;
    AT(float, self, 0x12BC) = 0.0f;
    AT(int32_t, self, 0x12C0) = 0;
    PendingExecution_t_Clear_0059A500((PendingExecution_t*)&self->executionPosition);

    AT(float, self, 0x12F0) = 0.0f;
    self->startExecution = false;
    AT(uint8_t, self, 0x12ED) = 1;
    AT(uint8_t, self, 0x12EE) = 0;
    AT(uint8_t, self, 0x12F4) = 0;
    self->cameraMatrix = nullptr;
    self->executionAnimHandle = -1;
    ClearVector(&self->placePosition);
    ClearVector(&self->placeDirection);
    self->warpPending = false;
    ClearVector(&self->warpPosition);
    self->sneakQteCount = 2;
    self->lookAtEntity = nullptr;
    ClearVector(&self->lookAtPosition);
    self->getupCountActive = false;
    self->getupPressCount = 0;
    AT(uint8_t, self, 0x139C) = 0;
    self->executionLightLevel = -1;
    self->faceAnim = nullptr;
    g_CameraFrameCount_0076F2B8 = 0.0f;
    g_NextBreathTime_0076E5B8 = 0.0f;
    Sub_00598100(self, 0);
    self->playerFlags |= PLAYER_FLAG_1000;
    self->autoPedFlags &= ~AUTOPED_AI_MASK;
    g_NextHeartbeatTime_0076E5E0 = 0.0f;

    if (!self->cameraMatrix) {
        self->cameraMatrix = NewMatrix();
        Matrix_SetIdentity_0057E390(self->cameraMatrix);
    }
    CPlayer_ResetHoldTimers_005985C0(self);
    AT(int32_t, self, 0x124C) = 0;
    AT(uint8_t, self, 0x1250) = 0;
    AT(int32_t, self, 0x1017) = 0;
    AT(int32_t, self, 0x101B) = 0;
    AT(int32_t, self, 0x1020) = 0;
    CPlayer_EnableAllWeaponSlots_00599EB0();
    HudManager_t_SetItemVisible_00559DA0(HudManager_t_GetInstance_0041CD6C(), HUD_ITEM_300, 1);

    g_QteLength_006D0C54 = typeData->qtmLength;
    g_QteBaseDifficulty_006D0C58 = typeData->qtmProbabilityBase;
    g_QteStaminaWeight_0076E5F4 = typeData->qtmProbabilityStaminaModifier;
    g_QteWeightA_0076E5F8 = typeData->qtmProbabilityDeadBodyModifier;
    g_QteWeightB_0076E5FC = typeData->qtmProbabilitySoundModifier;
    self->qteActive = false;
    self->lookAtEntityActive = false;

    // (?) settings for drawing the model: a flag and two vectors, perhaps for the texture laid over it below
    AT(uint32_t, self, 0xFC) |= 8;
    AT(float, self, 0x110) = 1.0f;
    AT(float, self, 0x114) = 0.0f;
    AT(float, self, 0x11C) = 0.0f;
    AT(float, self, 0x118) = 1.0f;
    AT(float, self, 0x100) = 0.0f;
    AT(float, self, 0x104) = 0.0f;
    AT(float, self, 0x108) = 0.0f;
    AT(float, self, 0x10C) = 1.0f;
    const word_t dualTexture[3] = {BLEND_MODE_2, BLEND_MODE_2, g_PlayerDualTexture_0075C0A0};
    SetClumpTextureColour_005E6760(self->clump, dualTexture);

    FaceAnim_t* faceAnim = (FaceAnim_t*)Mem_Alloc_00580ED0(sizeof(FaceAnim_t));
    self->faceAnim = faceAnim ? FaceAnim_t_FaceAnim_t_005F87C0(faceAnim, self) : nullptr;
    self->gestureStarted = false;
    self->gestureMatched = false;
    self->gestureLevel = 0;
    if (g_ActiveCheats_0076BE40 == CHEAT_20) {
        Bouquet_t_Create_00596B00((Bouquet_t*)self->bouquetItems, self);
    }
    CColourRamp_t_PushRamp_00606B80(2, nullptr, 0, 0.0f);
    return self;
}

// The number of a fail state from its name in the execution script. An unknown name counts as NO_ANIM_DEAD.
// @fn 0x005B5930 eax(s0)
extern "C" int32_t ExecutionData_t_ParseFailState_005B5930(const char* name)
{
    static const struct {
        const char* name;
        int32_t state;
    } failStates[] = {
        {"NO_ANIM_RECOVER", FAIL_NO_ANIM_RECOVER},
        {"WOUNDED_TO_RECOVER", FAIL_WOUNDED_TO_RECOVER},
        {"ON_KNEES_TO_RECOVER", FAIL_ON_KNEES_TO_RECOVER},
        {"WOUNDED_TURNED_TO_RECOVER", FAIL_WOUNDED_TURNED_TO_RECOVER},
        {"ON_KNEES_TURNED_TO_RECOVER", FAIL_ON_KNEES_TURNED_TO_RECOVER},
        {"WOUNDED_TO_DEAD", FAIL_WOUNDED_TO_DEAD},
        {"WOUNDED_TO_DEAD_TOWARDS_PLAYER", FAIL_WOUNDED_TO_DEAD_TOWARDS_PLAYER},
        {"NO_ANIM_DEAD", FAIL_NO_ANIM_DEAD},
        {"ON_BACK_TO_RECOVER", FAIL_ON_BACK_TO_RECOVER},
        {"ON_BACK_TO_DIE", FAIL_ON_BACK_TO_DIE},
        {"FACING_TOWARDS_PLAYER_TO_DIE", FAIL_FACING_TOWARDS_PLAYER_TO_DIE},
        {"FACING_TOWARDS_PLAYER_TO_RECOVER", FAIL_FACING_TOWARDS_PLAYER_TO_RECOVER},
        {"PUKE_TO_RECOVER", FAIL_PUKE_TO_RECOVER},
        {"GET_UP_TO_RECOVER", FAIL_GET_UP_TO_RECOVER},
        {"STANDING_TO_DIE_FACE_DW", FAIL_STANDING_TO_DIE_FACE_DW},
        {"STANDING_TO_DIE_FACE_UP", FAIL_STANDING_TO_DIE_FACE_UP},
    };
    for (const auto& entry : failStates) {
        if (strcmp(name, entry.name) == 0) {
            return entry.state;
        }
    }
    return FAIL_NO_ANIM_DEAD;
}
