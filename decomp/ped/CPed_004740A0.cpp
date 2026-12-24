// CPed: heading, head swapping, visibility, matrix blending, wall stands and the end of
// executions; plus the set-up of a ped's condition and type data and the act controller's destructor.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CHunterTypeData.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CThrowingWeapon.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HierarchyBone_t.h"
#include "mh2/classes/HierarchyKey_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/KeyEvent_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/String_t.h"

// Marker drawn over a targeted ped: its settings and state (one static object at 007586A8).
struct TargetMarker_t {
    float settings00[10];
    float settings28[3];
    float settings34[9];
    float fadeInTime;   // 00758700
    float fadeOutTime;  // 00758704
    void* ped;          // the marked ped
    float settings64[2];
    uint8_t active6C;
    float settings70[3];
    uint8_t flag7C;
    uint8_t flag7D;
    int32_t state80[11];
};
MH2_OFFSET(TargetMarker_t, fadeInTime, 0x58);
MH2_OFFSET(TargetMarker_t, ped, 0x60);
MH2_OFFSET(TargetMarker_t, active6C, 0x6C);
MH2_OFFSET(TargetMarker_t, flag7C, 0x7C);
MH2_OFFSET(TargetMarker_t, state80, 0x80);

extern "C" {
extern uint8_t vt_CPedAct_0063E1F8[];
extern uint8_t vt_CPedActController_0063E250[];
extern uint8_t vt_CCharacterTypeData_0065E728[];
extern uint8_t vt_CPedTypeData_0065E744[];
extern uint8_t g_MaterialStopsFilteredLine_0066A7F8[];  // per material type
extern uint8_t g_MaterialSeeThrough_0066A840[];         // per material type
extern int16_t g_MaterialTypes_0077E918[];              // material id to material type
extern int32_t g_FrameCounter_00697ED4;
extern float g_TurnStep_006991B0;      // degrees per update
extern float g_TurnStepFast_006991B4;  // the same while running or sprinting
extern const Vec3 g_AxisX_006B3218;
extern const Vec3 g_AxisY_006B3228;
extern const Vec3 g_AxisZ_006B3238;
extern int32_t g_InputEnabled_006B17C4;
extern float g_FrameTime_006ECE68;
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern CPed* g_DeadPeds_00758694[5];
extern uint8_t g_ButtonsDown_0076BE8C;      // low byte of the button mask
extern uint8_t g_ButtonsPrevious_0076BE98;  // the same, one frame earlier
extern KeyEvent_t g_KeyEvents_0076BEA0[10];
extern bool g_Unknown_0076E5B3;  // like g_Paused, stops the game clock
extern CPlayer* g_Player_00789490;
extern int32_t g_Paused_0078949C;

// @abi 0x00473FA0 void(ecx,s0)
void PedCondition_t_SetRunTime_00473FA0(PedCondition_t* self, float runTime);
// @abi 0x00474010 void(ecx)
void PedCondition_t_ClearTimedState_00474010(PedCondition_t* self);
// @abi 0x00547CC0 eax()
int32_t SaveProfile_t_GetDifficulty_00547CC0();
// @abi 0x004731E0 void(ecx)
void CMeleeTraits_InitAll_004731E0(void* self);
// @abi 0x004ED3A0 eax(ecx,s0)
CTypeData* CTypeData_Constructor_004ED3A0(CTypeData* self, word_t classId);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FE000 eax(ecx,s0)
String_t* String_t_AppendCString_005FE000(String_t* self, const char* text);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x00410435 eax(s0)
CTypeData* FindTypeData_00410435(const char* name);
// @abi 0x004E12A0 eax(s0)
CEntity* CreateEntity_004E12A0(CTypeData* typeData);
// @abi 0x004E7940 eax(ecx,s0)
StreamedLevelSector* CEntity_LeaveSector_004E7940(CEntity* self, int32_t removeFromGrid);
// @abi 0x004E4D70 void(ecx)
void CEntity_AddToCollectableList_004E4D70(CEntity* self);
// @abi 0x004E2260 void(ecx,s0)
void CEntity_SetSector_004E2260(CEntity* self, StreamedLevelSector* sector);
// @abi 0x004E80A0 void(s0)
void Grid_Add_004E80A0(CEntity* entity);
// @abi 0x004E1D10 void(ecx,s0)
void CEntity_SetName_004E1D10(CEntity* self, const char* name);
// @abi 0x004E20E0 void(ecx)
void CEntity_UpdateAnimation_004E20E0(CEntity* self);
// @abi 0x004E39C0 void(ecx,s0)
void CEntity_UpdateAttachment_004E39C0(CEntity* self, word_t a1);
// @abi 0x00522E00 void(ecx,s0)
void CPedHead_SetOwnerPed_00522E00(CPedHead* self, CPed* owner);
// @abi 0x00522CA0 void(ecx,s0)
void CPedHead_SyncToBody_00522CA0(CPedHead* self, const Matrix* matrix);
// @abi 0x00603530 void(ecx,s0)
void CWeapon_SetPosition_00603530(CWeapon* self, const Vec4* position);
// @abi 0x00603790 void(ecx,s0)
void CThrowingWeapon_SetLaunchVelocity_00603790(CThrowingWeapon* self, const Vec4* velocity);
// @abi 0x00603780 eax(ecx)
CEntity* CThrowingWeapon_GetShotEntity_00603780(CThrowingWeapon* self);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x007AEAE0 eax(ecx)
int32_t CWeaponData_t_IsMeleeType_007AEAE0(CWeapon* self);
// @abi 0x00528E80 eax(ecx,s0)
int32_t CWeaponCollectable_StartAttack_00528E80(CWeaponCollectable* self, int32_t mode);
// @abi 0x00529360 void(ecx,s0)
void CWeaponCollectable_AttackAtPosition_00529360(CWeaponCollectable* self, int32_t a1);
// @abi 0x0052A7B0 void(ecx)
void CWeaponCollectable_UpdateExecutionBloodFx_0052A7B0(CWeaponCollectable* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526CA0 void(ecx)
void CCollectable_UpdateAnimation_00526CA0(CCollectable* self);
// @abi 0x00527140 void(ecx)
void CCollectable_StopAnim_00527140(CCollectable* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x004F6700 eax(ecx)
CWeapon* CCharacter_GetCurrentWeapon_004F6700(CCharacter* self);
// @abi 0x00489120 st0(s0)
float Sign_00489120(float x);
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec3* axis, float degrees);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005BB830 eax(ecx,s0)
HierarchyKey_t* Hierarchy_t_GetBoneKey_005BB830(Clump_t* clump, int32_t index);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x00402E80 eax(ecx)
int32_t CPedBodyAnim_t_IsState15Or54_00402E80(CPedBodyAnim_t* self);
// @abi 0x00401FD0 eax(ecx)
int32_t CPedBodyAnim_t_IsInGrapple_00401FD0(CPedBodyAnim_t* self);
// @abi 0x00402680 eax(ecx)
int32_t CPedBodyAnim_t_IsInState22To26_00402680(CPedBodyAnim_t* self);
// @abi 0x007C1630 eax(ecx)
int32_t IsValue150InRange_007C1630(CPedBodyAnim_t* self);
// @abi 0x004034F6 eax(ecx)
int32_t CPedBodyAnim_t_IsStandingState_004034F6(CPedBodyAnim_t* self);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x0043E1F0 eax(ecx)
int32_t CPedBodyAnim_t_IsState9To12_0043E1F0(CPedBodyAnim_t* self);
// @abi 0x007CD180 eax(ecx)
int32_t CPedBodyAnim_t_IsStationaryState_007CD180(CPedBodyAnim_t* self);
// @abi 0x0048D110 void(ecx,s0)
void CPedBodyAnim_t_SetStateWallStand1_0048D110(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048BEC0 eax(ecx)
int32_t CPedBodyAnim_t_IsExecuteDeath_0048BEC0(CPedBodyAnim_t* self);
// @abi 0x00489CE0 void(ecx,s0)
void CPedBodyAnim_t_SetHoldTimer_00489CE0(CPedBodyAnim_t* self, float seconds);
// @abi 0x004F7890 eax(ecx)
int32_t CPedTorsoAnim_t_IsAnyIdleState_004F7890(CPedTorsoAnim_t* self);
// @abi 0x004F78E0 eax(ecx)
int32_t CPedTorsoAnim_t_IsHoldingExecute_004F78E0(CPedTorsoAnim_t* self);
// @abi 0x00493680 void(ecx,s0)
void CPedTorsoAnim_t_Disable_00493680(CPedTorsoAnim_t* self, int32_t endBlends);
// @abi 0x004F7B10 void(ecx)
void CPed_HideHead_004F7B10(CPed* self);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x0041F061 eax(ecx,s0)
int32_t CPed_TestMatrixFits_0041F061(CPed* self, Matrix* matrix);
// @abi 0x004FEEF0 void(ecx)
void CPed_UpdateMatrixBlend_004FEEF0(CPed* self);
// @abi 0x0051F4C0 void(ecx)
void CAutoPed_ResetTargetAndAct_0051F4C0(CAutoPed* self);
// @abi 0x0051F3A0 eax(ecx,s0)
int32_t CAutoPed_StartActGunCombat1_0051F3A0(CAutoPed* self, CAutoPed* target);
// @abi 0x0051F280 eax(ecx,s0)
int32_t CAutoPed_StartActMeleeDefend_0051F280(CAutoPed* self, CAutoPed* target);
// @abi 0x005B3820 void()
void OnKill_005B3820();
// @abi 0x005B3890 void(s0)
void AddViolence_005B3890(uint32_t kind);
// @abi 0x005F4030 void(s0,s1)
void CEffectManager_t_UpdateDebrisOfOwner_005F4030(CEntity* owner, float deltaTime);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00434A8C eax(ecx,s0,s1,s2,s3,s4:b)
int32_t ColLine_t_HitAll_00434A8C(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes, int32_t boundsOnly,
                                  uint8_t filterByMaterial);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x004DD7E0 void()
void SortQueryResults_004DD7E0();
// @abi 0x004DEBD0 ax(ecx)
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);
// @abi 0x004945B0 eax(ecx,s0)
ColResult_t* CopyStruct54_004945B0(ColResult_t* self, ColResult_t* other);
// @abi 0x004D0DF0 void(ecx,s0)
void CColData_SetMatrix_004D0DF0(CColData* self, Matrix* matrix);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004D2FB0 void(ecx)
void CColData_SavePreviousPosition_004D2FB0(CColData* self);
}

static const uint32_t CLASS_PLAYER = 0x20F;
static const uint32_t CLASS_HUNTER = 0x1F;
static const uint32_t CLASS_PED = 7;
static const uint32_t CLASS_WEAPON = 0x3001;
static const int32_t BONE_HEAD = 0x3E9;
static const float SMALLEST_FRAME_TIME = 0.0001f;

// CPed fields without a name in the header.
static int32_t& HeadingLocked(CPed* ped)  // heading and matrix are left alone while set
{
    return AT(int32_t, ped, 0x3D4);
}

static Frame_t* RootFrame(CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame;
}

static float FrameTimeAboveZero()
{
    float frameTime = g_FrameTime_006ECE68;
    return frameTime > 0.0f ? frameTime : SMALLEST_FRAME_TIME;
}

// Deletes the object through its first virtual function (scalar deleting destructor).
static void DeleteObject(void* object)
{
    CallThis<void>(VFUNC(object, 0), object, (int32_t)1);
}

// Fills in the condition of a new ped from its type data.
// @fn 0x004740A0 void(ecx,s0)
extern "C" void PedCondition_t_Init_004740A0(PedCondition_t* self, CAutoPed* ped)
{
    self->ped = ped;
    self->perception = ped->perception;
    AT(int32_t, self, 0x30) = 0;
    if ((ped->classFlags & CLASS_PLAYER) == CLASS_PLAYER) {
        self->maxRunTime = 1000.0f;
    } else {
        CEntity* perceivingPed = (CEntity*)((CPedPerception_t*)self->perception)->ped;
        CHunterTypeData* hunterType = (CHunterTypeData*)perceivingPed->typeData;
        self->maxRunTime = hunterType->runTime;
        self->aimSpread = hunterType->hitAccuracy;
        AT(float, self, 0x20) = hunterType->hitAccuracy;
        self->lowHealthPercent = (int32_t)(int64_t)hunterType->hideHealth;
        self->burstDelayMin = -1.0f;
        self->burstDelayMax = -1.0f;
        self->burstDurationMin = -1.0f;
        self->burstDurationMax = -1.0f;
    }

    self->timedStateEnd = 0.0f;
    PedCondition_t_SetRunTime_00473FA0(self, self->maxRunTime);
    self->stamina = self->maxRunTime;
    AT(int32_t, self, 0x18) = 0;
    AT(int32_t, self, 0x34) = 0;
    AT(int32_t, self, 0x58) = 0;
    AT(int32_t, self, 0x5C) = 0;
    AT(int32_t, self, 0x60) = 1;
    self->staminaOneThird = (float)((double)self->maxRunTime * (double)0.33333334f);
    self->staminaTwoThirds = (float)((double)self->maxRunTime * (double)0.6666667f);
    AT(float, self, 0x14) = 0.0f;

    // This also replaces the HIT_ACCURACY values stored above.
    float spread = SaveProfile_t_GetDifficulty_00547CC0() == 0 ? 40.0f : 45.0f;
    AT(float, self, 0x20) = spread;
    self->aimSpread = spread;

    CPedTypeData* typeData = (CPedTypeData*)((CEntity*)self->ped)->typeData;
    self->meleeTraitIndex = typeData->meleeType;
    AT(int32_t, self, 0x6C) = typeData->bodyType;
    AT(int32_t, self, 0x68) = typeData->traitType;
    PedCondition_t_ClearTimedState_00474010(self);
    CMeleeTraits_InitAll_004731E0(self);
}

template <class T> static void DeleteAct(T*& act)
{
    if (act != nullptr) {
        DeleteObject(act);
        act = nullptr;
    }
}

// Deletes every act that was created.
// @fn 0x00474410 void(ecx)
extern "C" void CPedActController_Dtor_00474410(CPedActController* self)
{
    AT(void*, self, 0) = vt_CPedActController_0063E250;
    DeleteAct(self->patrol);
    DeleteAct(self->use);
    DeleteAct(self->meleeCombat);
    DeleteAct(self->blindMeleeCombat);
    DeleteAct(self->blindGunCombat);
    DeleteAct(self->coverSeek);
    DeleteAct(self->coverExit);
    DeleteAct(self->hide);
    DeleteAct(self->gunCoverCombat);
    DeleteAct(self->actSlot3C);
    DeleteAct(self->m_goto);
    DeleteAct(self->evade);
    DeleteAct(self->orbit);
    DeleteAct(self->intercept);
    DeleteAct(self->m_pIdle);
    AT(void*, self, 0) = vt_CPedAct_0063E1F8;
}

// @fn 0x004F5840 eax(ecx,s0)
extern "C" CPedTypeData* CPedTypeData_Ctor_004F5840(CPedTypeData* self, word_t classId)
{
    CTypeData_Constructor_004ED3A0((CTypeData*)self, classId);

    // CCharacterTypeData part
    self->vtable = (void**)vt_CCharacterTypeData_0065E728;
    self->maxHealth = 100;
    String_t_String_t_005FDA60((String_t*)&self->voice);
    self->meleeType = 0;
    self->bodyType = 0;
    self->traitType = 0;

    self->vtable = (void**)vt_CPedTypeData_0065E744;
    String_t_String_t_005FDA60((String_t*)&self->lowLodModel);
    AT(int32_t, self, 0x19C) = 0;
    String_t_String_t_005FDA60((String_t*)&self->head);
    self->headSelection = 1;
    for (int i = 0; i < 572; i++) {
        String_t_String_t_005FDA60(&self->strings_1AC[i]);
    }
    self->scarable = 0;
    self->koTime = 2.0f;
    self->sneakWalkSpeed = 1.0f;
    self->sneakRunSpeed = 1.0f;
    self->walkSpeed = 1.0f;
    self->runSpeed = 1.0f;
    self->sprintSpeed = 1.0f;
    self->maxLegDamage = 100.0f;
    self->maxArmDamage = 100.0f;
    self->blockDamage = 0.2f;
    self->walkcycleRfoot = 0.07f;
    self->walkcycleLfoot = 0.57f;
    for (int i = 0; i < 3; i++) {
        String_t_String_t_005FDA60(&self->strings_13C4[i]);
    }
    self->global757550 = nullptr;
    AT(int32_t, self, 0x13EC) = 1;
    self->downedHitMax = 3;
    return self;
}

// Default settings of the target marker, with no ped marked.
// @fn 0x004F79F0 void(ecx)
extern "C" void TargetMarker_t_Ctor_004F79F0(TargetMarker_t* self)
{
    self->settings00[0] = 1.0f;
    self->settings00[1] = 0.13f;
    self->settings00[2] = 0.13f;
    self->settings00[3] = 0.8f;
    self->settings00[4] = 0.4f;
    self->settings00[5] = 0.0f;
    self->settings00[6] = 0.1f;
    self->settings00[7] = 0.0f;
    self->settings00[8] = 0.0f;
    self->settings00[9] = 0.0f;
    self->settings28[0] = 20.0f;
    self->settings28[1] = 0.5f;
    self->settings28[2] = 0.5f;
    self->settings34[0] = 0.0f;
    self->settings34[1] = 0.3f;
    self->settings34[2] = 10.0f;
    self->settings34[3] = 1.0f;
    self->settings34[4] = 0.0f;
    self->settings34[5] = 1.0f;
    self->settings34[6] = 10.0f;
    self->settings34[7] = 0.0f;
    self->settings34[8] = 30.0f;
    self->fadeInTime = 15.0f;
    self->fadeOutTime = 3.0f;
    self->ped = nullptr;
    self->settings64[0] = 15.0f;
    self->settings64[1] = 0.0f;
    self->active6C = 0;
    self->settings70[0] = 3.0f;
    self->settings70[1] = 0.25f;
    self->settings70[2] = 1.25f;
    self->flag7C = 0;
    self->flag7D = 0;
    for (int i = 0; i < 11; i++) {
        self->state80[i] = 0;
    }
}

// Gives the ped the head with this type name, unless it already has it. The old head is deleted
// only if asked.
// @fn 0x004F7B80 void(ecx,s0,s1:b)
extern "C" void CPed_SetHead_004F7B80(CPed* self, const char* name, bool deleteOldHead)
{
    String_t wanted;
    String_t_String_t_005FDE50(&wanted, name);
    if (String_t_Equals_005FDA80((String_t*)&self->head->name, wanted.text)) {
        String_t_Dtor_005FDB40(&wanted);
        return;
    }

    StreamedLevelSector* sector = CEntity_LeaveSector_004E7940(self->head, 1);
    if (deleteOldHead && self->head != nullptr) {
        DeleteObject(self->head);
    }
    CPedHead* head = (CPedHead*)CreateEntity_004E12A0(FindTypeData_00410435(name));
    self->head = head;
    CPedHead_SetOwnerPed_00522E00(head, self);
    CEntity_AddToCollectableList_004E4D70(self->head);
    if (sector != nullptr) {
        CEntity_SetSector_004E2260(self->head, sector);
    }
    Grid_Add_004E80A0(self->head);
    String_t_Dtor_005FDB40(&wanted);
}

// Cuts the ped's head off: hides it and throws a collectable copy from the ped with this velocity.
// @fn 0x004F7C50 void(ecx,s0)
extern "C" void CPed_CreateSeveredHead_004F7C50(CPed* self, const Vec4* velocity)
{
    CTypeData* typeData = FindTypeData_00410435("Severed_Head_(CT)");
    StreamedLevelSector* sector = CEntity_LeaveSector_004E7940(self->head, 1);
    CWeaponCollectable* severed = (CWeaponCollectable*)CreateEntity_004E12A0(typeData);
    CallThis<void>(VFUNC(severed, 0xC), severed, self->head->clump);

    // The skin textures of a head type start at 1CC.
    CPedHead* head = self->head;
    void** skinTextures = &AT(void*, head->typeData, 0x1CC);
    severed->headTexture = head->skinVariant < 4 ? skinTextures[head->skinVariant] : skinTextures[0];

    String_t name;
    String_t_String_t_005FDDF0(&name, strlen(self->name) + 2);
    String_t_AssignString_005FDD40(&name, (String_t*)&self->name);
    String_t_AppendCString_005FE000(&name, "_h");
    CEntity_SetName_004E1D10(severed, name.text);
    CEntity_AddToCollectableList_004E4D70(severed);
    if (sector != nullptr) {
        CEntity_SetSector_004E2260(severed, sector);
    }
    Grid_Add_004E80A0(severed);

    Vec4 launchVelocity = *velocity;
    Vec4 position = *(const Vec4*)RootFrame(self->head)->local.m[3];
    int32_t bodyState = self->m_pBodyAnim->currentState;
    if (bodyState == 0xE || bodyState == 0x2D || bodyState == 0x2E) {
        position.y = (float)((double)position.y + (double)0.1f);
    }
    CWeapon_SetPosition_00603530((CWeapon*)severed->primaryShot, &position);
    CThrowingWeapon_SetLaunchVelocity_00603790((CThrowingWeapon*)severed->primaryShot, &launchVelocity);
    CWeaponCollectable_StartAttack_00528E80(severed, 1);

    CEntity* shot = CThrowingWeapon_GetShotEntity_00603780((CThrowingWeapon*)severed->primaryShot);
    AT(int32_t, shot, 0x1DC) = 1;
    AT(CPed*, shot, 0x1BC) = self;
    CPed_HideHead_004F7B10(self);
    String_t_Dtor_005FDB40(&name);
}

// Turns the ped by the wanted amount, limited per update, and applies the heading to its matrix.
// @fn 0x004F8050 void(ecx)
extern "C" void CPed_UpdateHeading_004F8050(CPed* self)
{
    if (HeadingLocked(self) != 0 || self->matrixBlendActive != 0 || self->matrixBlend > 0.0f) {
        return;
    }

    if ((self->pedFlags & 0x800) != 0) {
        self->turnDelta = 0.0f;
    } else if (self->turnDelta != 0.0f && (float)fabs(self->turnAnimSpeed) < 0.2f) {
        float direction = Sign_00489120(self->turnDelta);
        float step = g_TurnStep_006991B0;
        if (CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) != 0 ||
            CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim) != 0) {
            step = g_TurnStepFast_006991B4;
        }

        if (step < (float)fabs(self->turnDelta)) {
            double turn = (double)step * direction;
            self->turnDelta = (float)(self->turnDelta - turn);
            self->heading = (float)(turn + self->heading);
        } else {
            self->heading = (float)((double)self->heading + self->turnDelta);
            self->turnDelta = 0.0f;
        }

        if (self->heading < 0.0f) {
            self->heading = (float)((double)self->heading + 360.0);
        } else if (self->heading >= 360.0f) {
            self->heading = (float)((double)self->heading - 360.0);
        }
    }

    if (HeadingLocked(self) != 0) {
        return;
    }
    Matrix* matrix = &RootFrame(self)->local;
    Vec4 position = *(const Vec4*)matrix->m[3];
    Matrix_SetRotateAxisAngle_0057E440(matrix, &g_AxisY_006B3228, self->heading);
    *(Vec4*)RootFrame(self)->local.m[3] = position;
    Frame_t_MarkDirty_005C0820(RootFrame(self));
}

// The player only: whether the melee weapon in hand would strike a ped that is lying or dying,
// from a state that allows it. With startAttack the matching body attack begins as well.
// @fn 0x004F86E0 eax(ecx,s0)
extern "C" int32_t CPed_TryAttackFallenPed_004F86E0(CPed* self, int32_t startAttack)
{
    if (self->classFlags != CLASS_PLAYER) {
        return 0;
    }

    int32_t torsoState = self->m_pTorsoAnim->m_state;
    bool attacking = torsoState == 0x15 || torsoState == 0x16 || torsoState == 0x17 || torsoState == 9 || torsoState == 6 ||
                     torsoState == 7 || torsoState == 8 || torsoState == 4 || torsoState == 5;
    if (!attacking) {
        int32_t bodyState = self->m_pBodyAnim->currentState;
        if (bodyState != 0x1D && bodyState != 0x1E &&
            CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)1) == 0) {
            return 0;
        }
    }
    if (self->pedState == 6) {
        return 0;
    }
    torsoState = self->m_pTorsoAnim->m_state;
    if (torsoState == 1 || torsoState == 2) {
        return 0;
    }

    CWeaponCollectable* item = (CWeaponCollectable*)CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item == nullptr || (item->classFlags & CLASS_WEAPON) != CLASS_WEAPON) {
        return 0;
    }
    if (AT(int32_t, item->typeData, 0x5DC) <= 0) {
        return 0;
    }
    if (CWeaponData_t_IsMeleeType_007AEAE0((CWeapon*)item->primaryShot) == 0) {
        return 0;
    }
    CWeapon* secondary = (CWeapon*)item->secondaryShot;
    if (secondary == nullptr) {
        return 0;
    }

    CWeaponCollectable_AttackAtPosition_00529360(item, 1);  // a test attack, only finds what it would hit
    CPed* victim = (CPed*)secondary->testHitEntity;
    if (victim == nullptr || (victim->classFlags & CLASS_PED) != CLASS_PED) {
        return 0;
    }
    if (victim->head->hidden != 0 || AT(int32_t, victim->head, 0x1C0) != 0) {
        return 0;
    }
    if (CPedBodyAnim_t_IsFallenOrDying_00427261(victim->m_pBodyAnim) == 0) {
        return 0;
    }
    if (startAttack != 0) {
        CPedBodyAnim_t_SetBodyState_0048C950(self->m_pBodyAnim, 0x12, 0x469);
    }
    return 1;
}

// Whether the ped's torso and body states leave it free to change weapon. The player always can
// while the game is paused.
// @fn 0x004F88E0 eax(ecx)
extern "C" int32_t CPed_CanChangeWeapon_004F88E0(CPed* self)
{
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    int32_t torsoState = torso->m_state;
    if (self->classFlags == CLASS_PLAYER && (g_Paused_0078949C != 0 || g_Unknown_0076E5B3)) {
        return 1;
    }

    if (torsoState != 0 && torsoState != 0xC && torsoState != 0xD && torsoState != 1 && torsoState != 2 &&
        torsoState != 0x14 && torsoState != 0x19 && CPedTorsoAnim_t_IsAnyIdleState_004F7890(torso) == 0) {
        return 0;
    }

    CPedBodyAnim_t* body = self->m_pBodyAnim;
    int32_t bodyState = body->currentState;
    if (self->pedState >= 0x12 || bodyState == 0x12 || bodyState == 0x30 || bodyState == 0x22) {
        return 0;
    }
    if (CPedBodyAnim_t_IsState15Or54_00402E80(body) != 0 || CPedBodyAnim_t_IsInGrapple_00401FD0(body) != 0 ||
        CPedBodyAnim_t_IsInState22To26_00402680(body) != 0 || IsValue150InRange_007C1630(body) != 0) {
        return 0;
    }
    return 1;
}

// Copies the pose of the clump that was in use to the one that will be shown now: from the full
// clump to the low detail one, or back when useLowDetail is already set.
// @fn 0x004F8B70 void(ecx)
extern "C" void CPed_SyncLowDetailSkeleton_004F8B70(CPed* self)
{
    if (self->lowDetailClump == nullptr) {
        return;
    }
    Clump_t* source = (Clump_t*)self->clump;
    Clump_t* target = (Clump_t*)self->lowDetailClump;
    if (self->useLowDetail != 0) {
        source = (Clump_t*)self->lowDetailClump;
        target = (Clump_t*)self->clump;
    }

    // The target's skeleton data: a count at 4 and entries of 0x24 bytes, whose byte at 21 is the
    // index of the matching bone in the other clump.
    void* skeleton = target->extraData;
    const uint8_t* entries = AT(const uint8_t*, skeleton, 0xC);
    int32_t numBones = AT(int16_t, skeleton, 4);
    for (int32_t i = 0; i < numBones; i++) {
        int32_t sourceBone = AT(const int8_t, entries, i * 0x24 + 0x21);
        HierarchyKey_t* from = Hierarchy_t_GetBoneKey_005BB830(source, sourceBone);
        if (from == nullptr) {
            continue;
        }
        HierarchyKey_t* to = Hierarchy_t_GetBoneKey_005BB830(target, i);
        to->rotation = from->rotation;

        uint16_t boneId = ((Clump_t*)self->lowDetailClump)->hierarchy->bones[i].id;
        if (boneId == 1000 || boneId == 0x415) {
            to->translation[0] = from->translation[0];
            to->translation[1] = from->translation[1];
            to->translation[2] = from->translation[2];
        }
    }
}

// Remembers a dead ped. When all five places are taken, it replaces the ped with the lowest
// deathTimer, whose timer is set to 5 seconds.
// @fn 0x004F8DE0 void(ecx)
extern "C" void CPed_AddToDeadPedList_004F8DE0(CPed* self)
{
    if ((self->pedFlags & 0x200000) != 0) {
        return;
    }
    for (int i = 0; i < 5; i++) {
        if (g_DeadPeds_00758694[i] == self) {
            return;
        }
    }
    for (int i = 0; i < 5; i++) {
        if (g_DeadPeds_00758694[i] == nullptr) {
            g_DeadPeds_00758694[i] = self;
            return;
        }
    }

    float lowest = 3.4028235e+38f;
    int32_t replaced = -1;  // never stays -1 with real timers; the original does not check
    for (int i = 0; i < 5; i++) {
        CPed* ped = g_DeadPeds_00758694[i];
        if (ped != nullptr && ped->deathTimer < lowest) {
            lowest = ped->deathTimer;
            replaced = i;
        }
    }
    g_DeadPeds_00758694[replaced]->deathTimer = 5.0f;
    g_DeadPeds_00758694[replaced] = self;
}

// The body animation in use: the current one, else the first blend, else the previous one.
static CAnimBlendAssociation* ActiveBodyAnim(CPedBodyAnim_t* body)
{
    if (body->m_pCurAnim != nullptr) {
        return (CAnimBlendAssociation*)body->m_pCurAnim;
    }
    for (int i = 0; i < 4; i++) {
        if (body->m_pBlendAnims[i] != nullptr) {
            return (CAnimBlendAssociation*)body->m_pBlendAnims[i];
        }
    }
    return (CAnimBlendAssociation*)body->m_pPrevAnim;
}

// Sets the other ped's body animation to the time of this one's plus an offset, and moves the
// object of its environmental execution along with it.
// @fn 0x004F8FD0 void(ecx,s0,s1)
extern "C" void CPed_SyncAnimTimeWithPed_004F8FD0(CPed* self, CPed* other, float offset)
{
    CAnimBlendAssociation* ownAnim = ActiveBodyAnim(self->m_pBodyAnim);
    CAnimBlendAssociation* otherAnim = ActiveBodyAnim(other->m_pBodyAnim);
    if (ownAnim == nullptr || otherAnim == nullptr) {
        return;
    }

    float time = (float)((double)ownAnim->currentTime + offset);
    CAnimBlendAssociation_SetCurrentTime_004AAA10(otherAnim, time);
    CEntityAnim_Update_004033CC(other->entityAnim, other);

    if ((other->classFlags & CLASS_HUNTER) != CLASS_HUNTER) {
        return;
    }
    EnvironmentalExecution* execution = ((CHunter*)other)->envExecution;
    if (execution == nullptr || execution->objectEntity == nullptr) {
        return;
    }
    CEntity* object = (CEntity*)execution->objectEntity;
    CAnimBlendAssociation* objectAnim = (CAnimBlendAssociation*)object->currentAnim;
    if (objectAnim != nullptr) {
        float objectTime = (float)((double)GetFrameDelta_004892F0() + time);
        CAnimBlendAssociation_SetCurrentTime_004AAA10(objectAnim, objectTime);
        CEntity_UpdateAnimation_004E20E0(object);
    }
}

// Ends the execution of this ped: it dies, or it survives and attacks the player. Also used as
// the finish callback of the execution animation, hence the unused first argument.
// @fn 0x004FABD0 void(s0,s1)
extern "C" void CPed_EndExecution_004FABD0(CAnimBlendAssociation* anim, CAutoPed* ped)
{
    (void)anim;
    ped->autoPedFlags &= ~0x1000u;
    if ((ped->autoPedFlags & 0x1000) == 0 && (ped->autoPedFlags & 8) != 0) {
        ped->autoPedFlags &= ~0x18u;
    }
    if ((ped->autoPedFlags & 0x1000) == 0) {
        ped->autoPedFlags &= ~0x10u;
    }
    ped->autoPedFlags &= ~0x20u;
    CPed_SetPedFlag_004F95C0(ped, 0x400, 0);
    ped->autoPedFlags |= 2;
    CAutoPed_ResetTargetAndAct_0051F4C0(ped);

    bool dies = AT(int32_t, ped, 0x2C4) != 0;  // set by CPed_StartExecution
    HeadingLocked(ped) = 0;
    if (dies) {
        CallThis<void>(VFUNC(ped, 0x58), ped, AT(int32_t, ped, 0x2C8) != 0);
        if (CallThis<int32_t>(VFUNC(ped, 0x1EC), ped) != 0) {
            ped->m_pBodyAnim->currentState = 0xE;
        }
        if (AT(uint8_t, g_Player_00789490, 0x102C) != 0) {
            OnKill_005B3820();
            AddViolence_005B3890(0);
        }
    } else {
        AT(void*, ped, 0x32C) = nullptr;
        CWeapon* weapon = CCharacter_GetCurrentWeapon_004F6700(ped);
        if (CWeapon_GetClass_00603490(weapon) == 3) {
            CAutoPed_StartActGunCombat1_0051F3A0(ped, (CAutoPed*)g_Player_00789490);
        } else {
            CAutoPed_StartActMeleeDefend_0051F280(ped, (CAutoPed*)g_Player_00789490);
        }
    }

    if (CallThis<int32_t>(VFUNC(ped, 0x1F0), ped) != 0) {
        CPed_SetPedFlag_004F95C0(ped, 0x800, 0);
        CallThis<void>(VFUNC(ped, 0x1C0), ped, (float)((double)ped->heading + 180.0), true);  // turn round
    }
    AT(int32_t, ped, 0x2D0) = 0;
    AT(uint8_t, g_Player_00789490, 0x102C) = 0;
}

// Counts the combat stance down and keeps the stance flags in step with it.
// @fn 0x004FAD30 void(ecx)
extern "C" void CPed_UpdateCombatStanceTimer_004FAD30(CPed* self)
{
    bool flag1000 = (self->pedFlags & 0x1000) == 0x1000;
    if (self->health > 0.0f && self->combatStanceTimer > 0.0f) {
        if (self->classFlags == CLASS_PLAYER) {
            bool armed = CPed_HasFirearm_004F89A0(self) != 0 || CPed_IsHoldingThrowable_004F8A20(self) != 0;
            CPed_SetPedFlag_004F95C0(self, 4, armed && (self->pedFlags & 0x100000) == 0 ? 1 : 0);
        }
        if (!flag1000) {
            CPed_SetPedFlag_004F95C0(self, 0x1000, 1);
        }
        self->combatStanceTimer = (float)((double)self->combatStanceTimer - FrameTimeAboveZero());
        return;
    }

    CPed_SetPedFlag_004F95C0(self, 4, 0);
    CPed_SetPedFlag_004F95C0(self, 0x200, 0);
    if (flag1000) {
        CPed_SetPedFlag_004F95C0(self, 0x1000, 0);
    }
}

// Sets the heading in degrees; with updateNow the ped's matrix follows at once. The separate
// collision matrix, if in use, always does.
// @fn 0x004FAE20 void(ecx,s0,s1:b)
extern "C" void CPed_SetHeading_004FAE20(CPed* self, float heading, bool updateNow)
{
    if (HeadingLocked(self) != 0 || self->matrixBlendActive != 0 || self->matrixBlend > 0.0f) {
        return;
    }
    if (heading < 0.0f) {
        heading = (float)((double)heading + 360.0);
    } else if (heading >= 360.0f) {
        heading = (float)((double)heading - 360.0);
    }
    self->heading = heading;
    if (updateNow) {
        CPed_UpdateHeading_004F8050(self);
    }

    if ((self->pedFlags & 0x80) != 0 && HeadingLocked(self) == 0) {
        Vec4 position = *(const Vec4*)self->collisionMatrix->m[3];
        Matrix_SetRotateAxisAngle_0057E440(self->collisionMatrix, &g_AxisY_006B3228, self->heading);
        *(Vec4*)self->collisionMatrix->m[3] = position;
    }
}

// Takes the heading from the forward axis of a matrix, or of the ped's own when null.
// @fn 0x004FAF20 void(ecx,s0)
extern "C" void CPed_SetHeadingFromMatrix_004FAF20(CPed* self, const Matrix* matrix)
{
    if (HeadingLocked(self) != 0) {
        return;
    }
    const Vec3* forward = matrix != nullptr ? (const Vec3*)matrix->m[2] : (const Vec3*)RootFrame(self)->local.m[2];

    float cosine = Vec3_Dot_0060D8E0(forward, &g_AxisZ_006B3238);
    if (cosine < -1.0f) {
        cosine = -1.0f;
    } else if (cosine > 1.0f) {
        cosine = 1.0f;
    }
    float degrees = (float)((double)ACos_004226E0(cosine) * 180.0 / (double)3.1415927f);
    if (Vec3_Dot_0060D8E0(forward, &g_AxisX_006B3218) < 0.0f) {
        degrees = (float)(360.0 - degrees);
    }
    CallThis<void>(VFUNC(self, 0x1C0), self, degrees, false);  // SetHeading
}

// Whether the torso (needTorso) and/or the body (needBody) are in a state that leaves them free;
// with both asked, both must be. Never while the torso is in state 4 or 5.
// @fn 0x004FAFF0 eax(ecx,s0,s1)
extern "C" int32_t CPed_IsFreeToAct_004FAFF0(CPed* self, int32_t needBody, int32_t needTorso)
{
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    int32_t torsoState = torso->m_state;
    if (torsoState == 4 || torsoState == 5) {
        return 0;
    }

    int32_t torsoFree = 0;
    if (needTorso != 0) {
        if (torsoState == 1 || torsoState == 2 ||
            ((torsoState == 0xC || torsoState == 0xD) && CPedTorsoAnim_t_IsHoldingExecute_004F78E0(torso) == 0) ||
            CPedTorsoAnim_t_IsAnyIdleState_004F7890(torso) != 0 || torso->m_state == 0 || torso->m_state == 0x19) {
            torsoFree = 1;
        }
    }
    if (needBody == 0) {
        return torsoFree;
    }

    int32_t bodyFree = 0;
    if (self->pedState < 10) {
        CPedBodyAnim_t* body = self->m_pBodyAnim;
        if (CPedBodyAnim_t_IsStandingState_004034F6(body) != 0 || CPed_IsCrouching_004F8D70(self) != 0 ||
            CPedBodyAnim_t_IsMoving_00420320(body) != 0 ||
            CPedBodyAnim_t_IsState9To12_0043E1F0(self->m_pBodyAnim) != 0 ||
            (CPedBodyAnim_t_IsStationaryState_007CD180(self->m_pBodyAnim) != 0 &&
             (self->classFlags != CLASS_PLAYER ||
              (self->m_pBodyAnim->currentState != 4 && self->m_pBodyAnim->requestedState != 4))) ||
            self->m_pBodyAnim->currentState == 8) {
            bodyFree = 1;
        }
    }
    if (needTorso == 0) {
        return bodyFree;
    }
    return torsoFree != 0 && bodyFree != 0 ? 1 : 0;
}

// Picks the animation for standing against a wall. pedFlags 20000000 and 10000000 choose between
// the variants of each set.
// @fn 0x004FB120 void(ecx)
extern "C" void CPed_UpdateWallStandAnim_004FB120(CPed* self)
{
    int32_t anim;
    if (self->pedState == 0xE || self->pedState == 0x11) {
        CPedBodyAnim_t* body = self->m_pBodyAnim;
        if ((body->currentState == 0x37 || body->m_prevState == 0x37) && CPedBodyAnim_t_IsMoving_00420320(body) == 0 &&
            CPed_HasFirearm_004F89A0(self) != 0) {
            anim = 0x7B4;
        } else if ((self->pedFlags & 0x20000000) != 0) {
            anim = 0x7B6;
        } else if ((self->pedFlags & 0x10000000) != 0) {
            anim = 0x7B5;
        } else {
            anim = 0x7B3;
        }
    } else if ((self->pedFlags & 0x20000000) != 0) {
        anim = 0x7B2;
    } else if ((self->pedFlags & 0x10000000) != 0) {
        anim = 0x7B1;
    } else {
        anim = 0x7B0;
    }
    CPedBodyAnim_t_SetStateWallStand1_0048D110(self->m_pBodyAnim, anim);
}

// Whether something blocks the line from start to end, the ped itself aside. The nearest blocking
// hit is copied to result if given. With sightOnly, materials that can be seen through do not
// count; otherwise smashable entities and those with type flag 200 do not, nor, with
// filterByMaterial, materials that let a filtered line pass.
// @fn 0x004FB210 eax(ecx,s0,s1,s2,s3,s4:b)
extern "C" int32_t CPed_LineTestBlocked_004FB210(CPed* self, const Vec4* start, const Vec4* end, ColResult_t* result,
                                                 int32_t sightOnly, bool filterByMaterial)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, start, end);
    MarkIgnoreEntity_004D1040(self);
    if (ColLine_t_HitAll_00434A8C(&line, 0xFBFDFFFE, 1, 1, 0, 0) != 0) {
        SortQueryResults_004DD7E0();
        for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
            ColResult_t* hit = g_QueryResults_00705268[i];
            // The original also checks the address of the table entry for null, which it never is.
            int16_t materialId = (int16_t)ColResult_t_GetMaterial_004DEBD0(hit);
            const int16_t* materialType = &g_MaterialTypes_0077E918[materialId];
            if (sightOnly != 0) {
                if (g_MaterialSeeThrough_0066A840[*materialType] != 0) {
                    continue;
                }
            } else {
                if (hit->hitKind == 8 && hit->entity != nullptr) {
                    uint32_t typeFlags = ((CTypeData*)hit->entity->typeData)->flags;
                    if ((typeFlags & 0x10) != 0 || (typeFlags & 0x200) != 0) {
                        continue;
                    }
                }
                if (filterByMaterial && g_MaterialStopsFilteredLine_0066A7F8[*materialType] == 0) {
                    continue;
                }
            }

            if (result != nullptr) {
                CopyStruct54_004945B0(result, hit);
            }
            PopIgnoreEntity_004D1030();
            return 1;
        }
    }
    PopIgnoreEntity_004D1030();
    return 0;
}

// Works out the ped's velocity from the direction its body animation moves in.
// @fn 0x004FC980 void(ecx)
extern "C" void CPed_UpdateMoveVelocity_004FC980(CPed* self)
{
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    Vec4 direction = {-body->m_moveDirX, 0.0f, body->m_moveDirZ, 0.0f};
    Vec3_RotateBy_00580390(&direction, &direction, &RootFrame(self)->local);

    float lengthSquared = (float)((double)body->m_moveDirX * body->m_moveDirX + (double)body->m_moveDirZ * body->m_moveDirZ);
    float length = (float)sqrt(lengthSquared);
    float speed = (float)((double)length * (double)6.2f);
    if (speed < 0.01f) {
        self->moveVelocity[3] = 0.0f;
        self->moveVelocity[2] = 0.0f;
        self->moveVelocity[1] = 0.0f;
        self->moveVelocity[0] = 0.0f;
        return;
    }
    Vec3_Scale_0060D860((Vec3*)self->moveVelocity, (const Vec3*)&direction, speed);
}

// Puts the animation of the item in hand at this time, shows it and stops the animation.
static void StopItemAnimAt(CPed* self, CAnimBlendAssociation* itemAnim, float time)
{
    CAnimBlendAssociation_SetCurrentTime_004AAA10(itemAnim, time);
    CCollectable_UpdateAnimation_00526CA0(CCharacter_GetCurrentInventoryItem_00421A6F(self));
    CCollectable_StopAnim_00527140(CCharacter_GetCurrentInventoryItem_00421A6F(self));
}

// Stops what the torso is doing. A weapon switch in progress (torso state 11) is completed.
// @fn 0x004FE010 void(ecx,s0)
extern "C" void CPed_StopTorsoAction_004FE010(CPed* self, int32_t endBlends)
{
    CAnimBlendAssociation* itemAnim = nullptr;
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self) != nullptr) {
        itemAnim = (CAnimBlendAssociation*)CCharacter_GetCurrentInventoryItem_00421A6F(self)->animAssociation;
    }

    if (self->m_pTorsoAnim->m_state == 0x11) {
        if (itemAnim != nullptr) {
            StopItemAnimAt(self, itemAnim, ((CAnimBlendHierarchy_t*)itemAnim->hierarchy)->totalTime);
        }
        CallThis<void>(VFUNC(self, 0x78), self, self->wantedSlot, (int32_t)1);
    } else {
        if (itemAnim != nullptr && self->m_pBodyAnim->currentState != 0x30 &&
            CPedBodyAnim_t_IsExecuteDeath_0048BEC0(self->m_pBodyAnim) == 0) {
            StopItemAnimAt(self, itemAnim, 0.0f);
        }
        if (self->m_pTorsoAnim->m_state == 0x11) {
            CallThis<void>(VFUNC(self, 0x78), self, (int32_t)0, (int32_t)0);
        }
    }

    if (self->m_pTorsoAnim->disabled == 0) {
        CPedTorsoAnim_t_Disable_00493680(self->m_pTorsoAnim, endBlends);
    }
    self->flags308 &= ~0xC0u;
    if (CPed_IsHoldingThrowable_004F8A20(self) != 0) {
        CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
        void* throwObject = AT(void*, item, 0x278);
        CallThis<void>(VFUNC(throwObject, 0x5C), throwObject);
    }
}

// Whether attached things may move now: always while the game runs; while it is paused only when
// the S key is in the key list or button 40 was just pressed.
static bool RunningOrStepped()
{
    if (g_Paused_0078949C == 0) {
        return true;
    }
    if (g_InputEnabled_006B17C4 == 0) {
        return false;
    }
    for (int i = 0; i < 10; i++) {
        int32_t scanCode = g_KeyEvents_0076BEA0[i].scanCode;
        if (scanCode == 0x1F) {
            return true;
        }
        if (scanCode == 0xFF) {
            break;
        }
    }
    return (g_ButtonsPrevious_0076BE98 & 0x40) == 0 && (g_ButtonsDown_0076BE8C & 0x40) != 0;
}

static void ForceRenderThisFrame(CEntity* entity)
{
    entity->flags |= 0x10;
    entity->forcedRenderFrame = g_FrameCounter_00697ED4;
}

// Passes the visibility on to the item in hand and the head, after moving both to where the body
// is, and marks them for rendering in this frame.
// @fn 0x004FE900 void(ecx,s0)
extern "C" void CPed_SetVisible_004FE900(CPed* self, int32_t visible)
{
    if (visible == 0 && (self->pedFlags & 0x4000000) != 0) {
        return;
    }
    if (self->useLowDetail != 0) {
        CPed_SyncLowDetailSkeleton_004F8B70(self);
    }
    CEntity_UpdateAttachment_004E39C0(self, (word_t)visible);

    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item != nullptr) {
        ForceRenderThisFrame(item);
        if (RunningOrStepped()) {
            CallThis<void>(VFUNC(item, 0x9C), item);
        }
        CallThis<void>(VFUNC(item, 0x50), item, visible);
        if (CCollectable_GetType_00526960(item) == 0x22 || CCollectable_GetType_00526960(item) == 0x74) {
            CWeaponCollectable_UpdateExecutionBloodFx_0052A7B0((CWeaponCollectable*)item);
        }
    }

    if (self->head != nullptr) {
        if (RunningOrStepped()) {
            Frame_t* headBone = CPed_GetBoneNode_004F7E00(self, BONE_HEAD);
            if (headBone->root->dirty) {
                Frame_t_UpdateIfDirty_005C0880(headBone);
            }
            CPedHead_SyncToBody_00522CA0(self->head, &headBone->world);
        }
        ForceRenderThisFrame(self->head);
        CallThis<void>(VFUNC(self->head, 0x50), self->head, visible);
    }
    CEffectManager_t_UpdateDebrisOfOwner_005F4030(self, FrameTimeAboveZero());
}

// Ends a blend to another matrix. If the ped fits where it is, its collision data and heading are
// taken from its matrix. Otherwise nothing more happens unless blendBack is set: then the blend
// goes on from its start without being active.
// @fn 0x004FF260 void(ecx,s0)
extern "C" void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t blendBack)
{
    if (self->matrixBlendActive != 0) {
        self->matrixBlendActive = 0;
        Matrix* matrix = &RootFrame(self)->local;
        if (((CColData*)self->collisionObject)->matrix == matrix || CPed_TestMatrixFits_0041F061(self, matrix) == 0) {
            if (blendBack != 0) {
                self->matrixBlend = 0.0001f;
                CPed_UpdateMatrixBlend_004FEEF0(self);
            }
            return;
        }

        CColData_SetMatrix_004D0DF0((CColData*)self->collisionObject, &RootFrame(self)->local);
        CColData_UpdateFromMatrix_004D1FE0((CColData*)self->collisionObject);
        CallThis<void>(VFUNC(self->physics, 0x28), self->physics);
        CColData_SavePreviousPosition_004D2FB0((CColData*)self->collisionObject);
        CPedBodyAnim_t_SetHoldTimer_00489CE0(self->m_pBodyAnim, 0.0f);
        self->matrixBlend = 0.0f;
        CPed_SetHeadingFromMatrix_004FAF20(self, nullptr);
        if (((CColData*)self->collisionObject)->disabled != 0) {
            return;
        }
    } else {
        if (self->matrixBlend > 0.0f) {
            if (blendBack != 0) {
                self->matrixBlend = 0.0001f;
                CPed_UpdateMatrixBlend_004FEEF0(self);
            }
            return;
        }
        if (((CColData*)self->collisionObject)->disabled != 0 || (self->flags308 & 1) != 0) {
            return;
        }
    }
    ((CColData*)self->collisionObject)->useBoxTest = 0;
    CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);
}
