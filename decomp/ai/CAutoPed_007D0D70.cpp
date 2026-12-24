// Hunter sight tests (CVision_t), and the CAutoPed updates that turn the AI's combat, aim and
// movement decisions into inputs; also its spawn and destructor.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CMobileNavPoint.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CSenses.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/CVision_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColPointList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

// CVision_t::result; 0 to 4 say how well something is seen, 4 best
enum {
    VISION_FLASHLIGHT_BEAM = 2,
    VISION_PERIPHERAL = 3,
    VISION_BEST = 4,
    VISION_NOT_SEEN = 9,
};

// CEntity::classFlags
enum {
    CLASS_CHARACTER = 0x7,
    CLASS_HUNTER = 0x1F,
    CLASS_LEADER = 0x3F,
    CLASS_PLAYER = 0x20F,
};

// CEntity::flags
enum {
    ENTITY_FLAGS_REMOVED = 0x6,
    ENTITY_GRID_EXCLUDED = 0x800,
};

// CPed::pedFlags
enum {
    PED_FLAG_400 = 0x400,  // set during a scripted animation
    PED_FLAG_1000000 = 0x1000000,
};

// CAutoPed::autoPedFlags
enum {
    AUTOPED_FLAG_10 = 0x10,
    AUTOPED_SCRIPTED_FLAGS = 0x38,
    AUTOPED_SCRIPTED_ANIM = 0x1000,
    AUTOPED_FLAG_2000 = 0x2000,
};

// CPed::inputs
enum {
    INPUT_4D4 = 3,
};

enum {
    BODY_STATE_FIRST_WALL = 0x31,
    BODY_STATE_LAST_WALL = 0x37,
};

enum {
    ANIM_IDLE_74 = 0x74,
    ANIM_IDLE_118 = 0x118,
    ANIM_IDLE_119 = 0x119,
};

enum { ACT_GOTO_POSITION = 1 };                         // CAutoPed::actState
enum { NAVPOINT_PED = 0, NAVPOINT_NONE = 6 };           // CNavPoint::type
enum { ITEM_GUN = 0x1 };                                // CItemPerception::flags
enum { MAX_LEVEL_WORD = 16 };

extern "C" {
extern uint8_t vt_CAutoPed_0065F2BC[];
extern uint8_t vt_CNavPoint_0063E214[];

// Vision settings read from the vision data file.
extern float g_VisionFlashlightLightLevel_006938B4;
extern float g_VisionPeripheralMinLight_006938B8;
extern float g_VisionPeripheralFovX_006938EC;
extern float g_VisionPeripheralFovY_006938F0;
extern float g_VisionPeripheralViewDistance_006938F4;
extern float g_VisionPeripheralMaxDistance_006938F8;
extern int32_t g_VisionSwitch_006938FC;  // off while the AI only tests visibility

// The peds that can be seen, their collision shapes, and world-space copies for each ped.
extern CEntity* g_VisionTargets_006EB01C[];
extern ColPointList_t* g_VisionTargetShape_006EB020;
extern ColPointList_t** g_VisionTargetWorldShapes_006EB024;
extern ColSphere_t* g_VisionTargetSphere_006EB028;
extern ColSphere_t** g_VisionTargetWorldSpheres_006EB02C;
extern uint32_t g_NumVisionTargets_006EB030;

extern float g_MinAimPitch_00699188;  // degrees
extern float g_MaxAimPitch_0069918C;
extern float g_AimPitchStep_006991A8;

extern uint8_t g_AiSoundManager_006E4B28[];
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_GameState_006D3834;
extern Vec2 g_MouseDelta_0076BE64;
extern uint32_t g_MouseButtons_0076BE6C;
extern InputState_t g_InputState_0076BE7C;

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void NullStub_004E1150();
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);

void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
void* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
float Vec3_Length_0060DA40(const Vec4* v);
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);
float ArcSin_0049AA50(float x);
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

void* ViewFrustum_t_Init_004D4700(ViewFrustum_t* self, void* matrix, float fovX, float fovY, float distance);
void ViewFrustum_t_UpdatePlanes_004D3740(ViewFrustum_t* self);
int32_t ViewFrustum_t_IsSphereVisible_004D4770(ViewFrustum_t* self, const ColSphere_t* sphere);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
int32_t ColLine_t_HitAllDefault_004D6700(ColLine_t* self);
int32_t ColLine_t_TestAnything_004D6660(ColLine_t* self);
void MarkIgnoreEntity_004D1040(CEntity* entity);
void PopIgnoreEntity_004D1030();

float GetPedLightLevel_004A9630(CPed* ped);
void CVision_t_SetNormalFrustum_004A94E0(CVision_t* self);
void CVision_t_SetLongRangeVision_004A9470(CVision_t* self, float distance);
float CVision_t_GetDistanceRatio_004A8EF0(CVision_t* self, float distance);
int32_t CVision_t_IsTooClose_004A8F20(CVision_t* self, int32_t visible, float distance);
int32_t CVision_t_ClassifyVisibility_004A8A50(CVision_t* self, float visibility, int32_t faceVisible, float light,
                                              float distanceRatio);
int32_t CVision_t_CanSeeFlashlightBeam_004A9BC0(CVision_t* self, CPed* ped);
void CVision_t_TestTargetVisible_004A9960(CVision_t* self, CEntity* viewer, uint32_t index, float* visibility,
                                          int32_t* visible, int32_t* faceVisible);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
word_t cGEN_Timer_t_GetTime_00569AA0();
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, void* source, int32_t a3, int32_t a4);

int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsMovingDeadBodyGas_0050C830(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsSneakWalking_007CCDE0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsSneakRunning_004903F0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsMovingGunForwards_0050C7D0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsMovingDeadBody_0050C890(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsStandingState_004034F6(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsState9To12_0043E1F0(CPedBodyAnim_t* self);
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
void CPedBodyAnim_t_SetStateIdle1_0048CAB0(CPedBodyAnim_t* self, int32_t animId);
void CPedBodyAnim_t_SetStateIdleloop1_0048CAC0(CPedBodyAnim_t* self, int32_t animId);
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t skipBlend);
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
int32_t CPedBodyAnim_t_PlayIdleAnim_0042CFC3(CPedBodyAnim_t* self, int32_t animId, float* length, int32_t force);
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t skipBlend);
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);
int32_t CPedTorsoAnim_t_StartHold_00491F50(CPedTorsoAnim_t* self);
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);

int32_t CCombat_t_HasGun_00496070(CCombat_t* self);
word_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self);
int32_t CCombat_t_GetQuickAttackInput_004950C0(CCombat_t* self);
int32_t CCombat_t_GetHardAttackInput_00495100(CCombat_t* self);
int32_t CCombat_t_IsFiringFromCover_0045BC90(CCombat_t* self);
word_t CItemPerception_IsType32_004A6990(CItemPerception* self);
word_t CItemPerception_IsType82_004A69B0(CItemPerception* self);
void CPedPerception_t_Destructor_CPedPerception_004A75F0(CPedPerception_t* self);
int32_t PedCondition_t_IsTimedStateActive_00474020(PedCondition_t* self);

CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
void CPed_Dtor_00502B50(CPed* self);
void CPed_Spawn_00506A80(CPed* self, const Matrix* matrix);
int32_t CPed_IsHoldingTwoHandedGun_004F8A00(CPed* self);
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
const Vec4* CPed_GetHeadBonePosition_004F9A80(CPed* self);
Vec4* CPed_GetHeadDirection_004F9AB0(CPed* self, Vec4* out);
void CPed_SetHeadingFromMatrix_004FAF20(CPed* self, const Matrix* matrix);
int32_t CPed_FindWallCover_004FB320(CPed* self, int32_t* a1, word_t a2);
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force);
int32_t CPed_IsInCombatStance_0051C590(CPed* self);
void CPed_SetVector0FD8_0044EED0(CPed* self, const Vec4* direction);
void InputState_t_ClearSticks_0056F380(InputState_t* self);

void CPedActController_StartGotoSlot7_00474860(CPedActController* self, void* node, const Vec4* finalPosition);
CPedActGunCoverCombat* CPedActController_GetGunCoverCombatAct_00474A70(CPedActController* self);
int32_t CPedActPeek_IsTargetInView_004770C0(CPedActPeek* self, const Vec4* target, const Vec4* position,
                                            const Vec4* wallDirection);
int32_t IsTargetKnownToPack_0047CBD0(CAutoPed* ped);

CMobileNavPoint* CMobileNavPoint_CMobileNavPoint_0049D2B0(CMobileNavPoint* self, CAutoPed* ped);
void CNavPoint_SetNode_0049D120(CNavPoint* self, void* node);
void CNavPoint_SetPed_0049D140(CNavPoint* self, CAutoPed* ped);
void CNavigation_ComputePathLength_0049B3F0(CNavigation* self);
word_t CNavTactics_Update_0049D690(CNavTactics* self, CNavPoint* position);

int32_t CAutoPed_StartIdle_0051CCE0(CAutoPed* self, const void* direction);
void CAutoPed_StopActIfAlive_0051DBF0(CAutoPed* self);
void CAutoPed_ResetTargetAndAct_0051F4C0(CAutoPed* self);
void CAutoPed_PrepareForScriptedAnim_0051D990(CAutoPed* self, float heading);
void CAutoPed_OnScriptedAnimEndPlayer_0051D9F0(word_t unused, CAutoPed* ped);
int32_t CAutoPed_IsMeleeActReady_0051E210(CAutoPed* self);
void* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
void CAutoPed_StopNavigation_0051D4B0(CAutoPed* self);
void CAutoPed_ClearMoveRequest_0051D500(CAutoPed* self);
void Sub_0051C5E0(CAutoPed* self, const Vec4* position);
word_t CAutoPed_GetAction4C8_0051D840(CAutoPed* self);
word_t CAutoPed_GetAction538_0051D7A0(CAutoPed* self);
int32_t CAutoPed_IsAction544Allowed_0051D6F0(CAutoPed* self);
void CAutoPed_SetAction4D4_0051D6B0(CAutoPed* self);
void CAutoPed_SetAction4E4_0051D7B0(CAutoPed* self);
void CAutoPed_ClearAction4E4_0051D7C0(CAutoPed* self);
void CAutoPed_SetAction4E8_0051D7E0(CAutoPed* self);
void CAutoPed_ClearAction4E8_0051D7F0(CAutoPed* self);
void CAutoPed_SetAction4F8_0051D740(CAutoPed* self);
void CAutoPed_ClearAction4F8_0051D750(CAutoPed* self);
void CAutoPed_SetAction4FC_0051D760(CAutoPed* self);
void CAutoPed_ClearAction4FC_0051D770(CAutoPed* self);
void CAutoPed_SetAction500_0051D710(CAutoPed* self);
void CAutoPed_ClearAction500_0051D720(CAutoPed* self);
void CAutoPed_SetAction544_0051D6D0(CAutoPed* self);
void CAutoPed_ClearAction544_0051D6E0(CAutoPed* self);
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x004E1150 void()
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x00415CA0 eax(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0057DE70 al(s0,s1,s2)
// @abi 0x0049AA50 st0(s0)
// @abi 0x0057E6F0 void(ecx,s0)
// @abi 0x005C0880 void(ecx)
// @abi 0x004D4700 eax(ecx,s0,s1,s2,s3)
// @abi 0x004D3740 void(ecx)
// @abi 0x004D4770 eax(ecx,s0)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x004D6700 eax(ecx)
// @abi 0x004D6660 eax(ecx)
// @abi 0x004D1040 void(s0)
// @abi 0x004D1030 void()
// @abi 0x004A9630 st0(s0)
// @abi 0x004A94E0 void(ecx)
// @abi 0x004A9470 void(ecx,s0)
// @abi 0x004A8EF0 st0(ecx,s0)
// @abi 0x004A8F20 eax(ecx,s0,s1)
// @abi 0x004A8A50 eax(ecx,s0,s1,s2,s3)
// @abi 0x004A9BC0 eax(ecx,s0)
// @abi 0x004A9960 void(ecx,s0,s1,s2,s3,s4)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569AB0 eax(s0)
// @abi 0x00569AA0 eax()
// @abi 0x00569B60 void(ecx)
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
// @abi 0x004891D0 eax(ecx)
// @abi 0x004757C0 eax(ecx)
// @abi 0x0050C830 eax(ecx)
// @abi 0x00420370 eax(ecx)
// @abi 0x007CCDE0 eax(ecx)
// @abi 0x004903F0 eax(ecx)
// @abi 0x0050C7D0 eax(ecx)
// @abi 0x0050C890 eax(ecx)
// @abi 0x004034F6 eax(ecx)
// @abi 0x0043E1F0 eax(ecx)
// @abi 0x0048DC10 void(ecx,s0)
// @abi 0x0048CAB0 void(ecx,s0)
// @abi 0x0048CAC0 void(ecx,s0)
// @abi 0x0048E970 void(ecx,s0)
// @abi 0x0048F5D0 eax(ecx,s0)
// @abi 0x0042CFC3 eax(ecx,s0,s1,s2)
// @abi 0x0041F300 eax(ecx,s0)
// @abi 0x004930C0 void(ecx,s0)
// @abi 0x00493740 eax(ecx,s0)
// @abi 0x00491F50 eax(ecx)
// @abi 0x004AADD0 void(ecx,s0,s1)
// @abi 0x00496070 eax(ecx)
// @abi 0x00496050 eax(ecx)
// @abi 0x004950C0 eax(ecx)
// @abi 0x00495100 eax(ecx)
// @abi 0x0045BC90 eax(ecx)
// @abi 0x004A6990 eax(ecx)
// @abi 0x004A69B0 eax(ecx)
// @abi 0x004A75F0 void(ecx)
// @abi 0x00474020 eax(ecx)
// @abi 0x00421A6F eax(ecx)
// @abi 0x00526AA0 eax(ecx)
// @abi 0x00502B50 void(ecx)
// @abi 0x00506A80 void(ecx,s0)
// @abi 0x004F8A00 eax(ecx)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x004F9A80 eax(ecx)
// @abi 0x004F9AB0 eax(ecx,s0)
// @abi 0x004FAF20 void(ecx,s0)
// @abi 0x004FB320 eax(ecx,s0,s1)
// @abi 0x00503280 void(ecx,s0)
// @abi 0x00505360 void(ecx,s0,s1)
// @abi 0x0051C590 eax(ecx)
// @abi 0x0044EED0 void(ecx,s0)
// @abi 0x0056F380 void(ecx)
// @abi 0x00474860 void(ecx,s0,s1)
// @abi 0x00474A70 eax(ecx)
// @abi 0x004770C0 eax(ecx,s0,s1,s2)
// @abi 0x0047CBD0 eax(s0)
// @abi 0x0049D2B0 eax(ecx,s0)
// @abi 0x0049D120 void(ecx,s0)
// @abi 0x0049D140 void(ecx,s0)
// @abi 0x0049B3F0 void(ecx)
// @abi 0x0049D690 eax(ecx,s0)
// @abi 0x0051CCE0 eax(ecx,s0)
// @abi 0x0051DBF0 void(ecx)
// @abi 0x0051F4C0 void(ecx)
// @abi 0x0051D990 void(ecx,s0)
// @abi 0x0051D9F0 void(s0,s1)
// @abi 0x0051E210 eax(ecx)
// @abi 0x0051D480 eax(ecx)
// @abi 0x0051D4B0 void(ecx)
// @abi 0x0051D500 void(ecx)
// @abi 0x0051C5E0 void(ecx,s0)
// @abi 0x0051D840 eax(ecx)
// @abi 0x0051D7A0 eax(ecx)
// @abi 0x0051D6F0 eax(ecx)
// @abi 0x0051D6B0 void(ecx)
// @abi 0x0051D7B0 void(ecx)
// @abi 0x0051D7C0 void(ecx)
// @abi 0x0051D7E0 void(ecx)
// @abi 0x0051D7F0 void(ecx)
// @abi 0x0051D740 void(ecx)
// @abi 0x0051D750 void(ecx)
// @abi 0x0051D760 void(ecx)
// @abi 0x0051D770 void(ecx)
// @abi 0x0051D710 void(ecx)
// @abi 0x0051D720 void(ecx)
// @abi 0x0051D6D0 void(ecx)
// @abi 0x0051D6E0 void(ecx)

static inline Frame_t* RootFrame(const CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame;
}

static inline const Vec4* Position(const CEntity* entity)
{
    return (const Vec4*)RootFrame(entity)->local.m[3];
}

// The ped whose eyes these are.
static inline CAutoPed* Viewer(const CVision_t* self)
{
    return (CAutoPed*)((CSenses*)self->senses)->ped;
}

static inline const Vec4* EyePosition(const CVision_t* self)
{
    return (const Vec4*)((ViewFrustum_t*)self->frustum)->matrix->m[3];
}

static float DistanceBetween(const CEntity* a, const CEntity* b)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, Position(a), Position(b));
    return Vec3_Length_0060DA40(&delta);
}

static inline CCombat_t* Combat(const CAutoPed* self)
{
    return (CCombat_t*)self->m_pAim;
}

static inline CPedPerception_t* Perception(const CAutoPed* self)
{
    return (CPedPerception_t*)self->perception;
}

// The original also tests the address of the target position (combat + 4), which is never null.
static inline bool HasCombatTarget(const CAutoPed* self)
{
    return Combat(self)->hasTarget != 0;
}

// Raises the script events of the ped that sees something, by how well it sees it.
// @fn 0x007D0D70 void(ecx)
extern "C" void CVision_t_RaiseAwareness_007D0D70(CVision_t* self)
{
    int32_t level = self->result;
    if (level == VISION_NOT_SEEN || g_VisionSwitch_006938FC == 0) {
        return;
    }
    switch (level) {
    case 4:
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x06);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x1C);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x1D);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x27);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x29);
        break;
    case 3:
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x07);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x1C);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x1D);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x27);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x29);
        break;
    case 2:
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x08);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x1D);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x27);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x29);
        break;
    case 1:
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x26);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x27);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x29);
        break;
    case 0:
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x28);
        TriggerEntityEvent_005DFCC0(Viewer(self), 0x29);
        break;
    }
}

// Makes a new, wide view frustum for what is seen in the corner of the eye, and puts it at eye
// height on the ped's body.
// @fn 0x004A95A0 void(ecx)
extern "C" void CVision_t_SetPeripheralFrustum_004A95A0(CVision_t* self)
{
    void* old = self->frustum;
    if (old) {
        NullStub_004E1150();  // the frustum's empty destructor
        Mem_Free_00580EF0(old);
    }

    void* frustum = Mem_Alloc_00580ED0(sizeof(ViewFrustum_t));
    if (frustum) {
        frustum = ViewFrustum_t_Init_004D4700((ViewFrustum_t*)frustum, self->viewMatrix, g_VisionPeripheralFovX_006938EC,
                                              g_VisionPeripheralFovY_006938F0, g_VisionPeripheralViewDistance_006938F4);
    }
    self->frustum = frustum;
    self->fov = g_VisionPeripheralFovX_006938EC;
    AT(float, self, 0x3C) = g_VisionPeripheralFovY_006938F0;
    self->viewDistance = g_VisionPeripheralViewDistance_006938F4;

    Frame_t* frame = RootFrame(Viewer(self));
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    Matrix_Assign_0057E6F0((Matrix*)self->viewMatrix, &frame->world);
    Matrix* view = (Matrix*)self->viewMatrix;
    view->m[3][1] = (float)((double)view->m[3][1] + 1.75);
    ViewFrustum_t_UpdatePlanes_004D3740((ViewFrustum_t*)self->frustum);
}

// Is the ped seen in the corner of the eye? It must be near, in the wide frustum, not hidden
// behind anything and well enough lit. The normal frustum is put back afterwards.
// @fn 0x004A9680 eax(ecx,s0,s1)
extern "C" int32_t CVision_t_TestPeripheral_004A9680(CVision_t* self, CPed* ped, const ColSphere_t* sphere)
{
    float distance = DistanceBetween(Viewer(self), ped);
    if (g_VisionPeripheralMaxDistance_006938F8 < distance) {
        return VISION_NOT_SEEN;
    }

    CVision_t_SetPeripheralFrustum_004A95A0(self);
    bool seen = false;
    if (ViewFrustum_t_IsSphereVisible_004D4770((ViewFrustum_t*)self->frustum, sphere)) {
        const Vec4* eye = EyePosition(self);
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, eye, CPed_GetHeadBonePosition_004F9A80(ped));
        if (!ColLine_t_HitAllDefault_004D6700(&line)) {
            seen = g_VisionPeripheralMinLight_006938B8 < GetPedLightLevel_004A9630(ped);
        }
    }
    CVision_t_SetNormalFrustum_004A94E0(self);
    return seen ? VISION_PERIPHERAL : VISION_NOT_SEEN;
}

// Looks along a line from the eye to just above the head of the entity. visibility becomes 0 when
// the line is blocked, 0.8 when it is free, and 1 when the entity also faces the viewer from nearby.
// Only works for characters: for anything else the original reads through a null pointer.
// @fn 0x004A9790 void(ecx,s0,s1,s2,s3,s4)
extern "C" void CVision_t_TestEntityVisible_004A9790(CVision_t* self, CEntity* viewer, CEntity* entity, float* visibility,
                                                     int32_t* visible, int32_t* faceVisible)
{
    *visibility = 0.0f;
    *faceVisible = 0;
    *visible = 0;

    const Vec4* eye = EyePosition(self);
    Vec4 headDirection = {0.0f, 0.0f, 0.0f, 0.0f};
    const Vec4* head = nullptr;
    if ((entity->classFlags & CLASS_CHARACTER) == CLASS_CHARACTER) {
        head = CPed_GetHeadBonePosition_004F9A80((CPed*)entity);
        CPed_GetHeadDirection_004F9AB0((CPed*)entity, &headDirection);
    }
    if (head->x == 0.0f || head->y == 0.0f || head->z == 0.0f) {
        return;
    }

    Vec4 target = *head;
    target.y = (float)((double)target.y + 0.1f);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, eye, &target);
    MarkIgnoreEntity_004D1040(viewer);
    MarkIgnoreEntity_004D1040(entity);
    if (!ColLine_t_TestAnything_004D6660(&line)) {
        *visibility = 0.8f;
        *visible = 1;
        Vec4 toTarget;
        Vec3Sub_00415CA0(&toTarget, &target, eye);
        if (Vec3_Dot_0060D8E0(&headDirection, &toTarget) < 0.0f) {
            if (AT(float, self, 0x78) > Vec3_Length_0060DA40(&toTarget)) {
                *visibility = 1.0f;
                *faceVisible = 1;
            }
        } else {
            *faceVisible = 0;
        }
    }
    PopIgnoreEntity_004D1030();
}

static void ClearSighting(CVision_t* self)
{
    AT(int32_t, self, 0x84) = 0;
    AT(int32_t, self, 0x80) = 0;
    self->seenPed = nullptr;
    self->result = VISION_NOT_SEEN;
}

static int32_t StoreSighting(CVision_t* self, CEntity* seen, int32_t visible, int32_t faceVisible, int32_t level)
{
    AT(int32_t, self, 0x84) = visible;
    self->seenPed = seen;
    AT(int32_t, self, 0x80) = faceVisible;
    self->result = level;
    CVision_t_RaiseAwareness_007D0D70(self);
    return self->result;
}

// How well one of the registered vision targets is seen, 0 to 4, or 9 when it is not. Out of view
// its flashlight beam can still give it away. Nearer than litDistance its light level does not count.
// @fn 0x004AA050 eax(ecx,s0:b,s1)
extern "C" int32_t CVision_t_SeeTargetPed_004AA050(CVision_t* self, uint8_t index, float litDistance)
{
    ClearSighting(self);
    CPed* ped = (CPed*)g_VisionTargets_006EB01C[index];
    if (!ViewFrustum_t_IsSphereVisible_004D4770((ViewFrustum_t*)self->frustum, g_VisionTargetWorldSpheres_006EB02C[index])) {
        return CVision_t_CanSeeFlashlightBeam_004A9BC0(self, ped) ? VISION_FLASHLIGHT_BEAM : VISION_NOT_SEEN;
    }

    float visibility;
    int32_t visible;
    int32_t faceVisible;
    CVision_t_TestTargetVisible_004A9960(self, Viewer(self), index, &visibility, &visible, &faceVisible);

    float distance = DistanceBetween(Viewer(self), ped);
    float distanceRatio = CVision_t_GetDistanceRatio_004A8EF0(self, distance);
    if (distanceRatio == 1.0f) {
        return VISION_NOT_SEEN;
    }

    float light;
    if (litDistance > distance) {
        light = g_VisionFlashlightLightLevel_006938B4;
    } else {
        light = GetPedLightLevel_004A9630(ped);
        if (light == 0.0f) {
            return VISION_NOT_SEEN;
        }
    }

    int32_t level = VISION_BEST;
    if (!CVision_t_IsTooClose_004A8F20(self, faceVisible, distance)) {
        level = CVision_t_ClassifyVisibility_004A8A50(self, visibility, faceVisible, light, distanceRatio);
        if (level == VISION_NOT_SEEN) {
            return VISION_NOT_SEEN;
        }
    }
    return StoreSighting(self, ped, visible, faceVisible, level);
}

// The same for any other character.
// @fn 0x004AA2A0 eax(ecx,s0)
extern "C" int32_t CVision_t_SeeEntity_004AA2A0(CVision_t* self, CEntity* entity)
{
    ClearSighting(self);
    ColSphere_t** worldSpheres = AT(ColSphere_t**, entity->collisionObject, 0x18);
    if (!ViewFrustum_t_IsSphereVisible_004D4770((ViewFrustum_t*)self->frustum, worldSpheres[0])) {
        return VISION_NOT_SEEN;
    }

    float visibility;
    int32_t visible;
    int32_t faceVisible;
    CVision_t_TestEntityVisible_004A9790(self, Viewer(self), entity, &visibility, &visible, &faceVisible);
    if (visibility == 0.0f) {
        return VISION_NOT_SEEN;
    }
    float light = GetPedLightLevel_004A9630((CPed*)entity);
    if (light == 0.0f) {
        return VISION_NOT_SEEN;
    }

    float distance = DistanceBetween(Viewer(self), entity);
    float distanceRatio = CVision_t_GetDistanceRatio_004A8EF0(self, distance);
    if (distanceRatio == 1.0f) {
        return VISION_NOT_SEEN;
    }

    int32_t level = VISION_BEST;
    if (!CVision_t_IsTooClose_004A8F20(self, faceVisible, distance)) {
        level = CVision_t_ClassifyVisibility_004A8A50(self, visibility, faceVisible, light, distanceRatio);
        if (level == VISION_NOT_SEEN) {
            return VISION_NOT_SEEN;
        }
    }
    return StoreSighting(self, entity, visible, faceVisible, level);
}

// Frees a point list; its points were made with new[], whose element count sits 4 bytes before them.
static void DeletePointList(ColPointList_t* list)
{
    if (list) {
        if (list->points) {
            Mem_Free_00580EF0((uint8_t*)list->points - 4);
        }
        Mem_Free_00580EF0(list);
    }
}

// Frees the collision shapes of the vision targets. The shared shape and sphere keep their
// dangling pointers.
// @fn 0x007D1060 void()
extern "C" void ShutdownVisionTargets_007D1060()
{
    DeletePointList(g_VisionTargetShape_006EB020);
    if (g_VisionTargetSphere_006EB028) {
        Mem_Free_00580EF0(g_VisionTargetSphere_006EB028);
    }
    for (uint32_t i = 0; i < g_NumVisionTargets_006EB030; i++) {
        DeletePointList(g_VisionTargetWorldShapes_006EB024[i]);
        if (g_VisionTargetWorldSpheres_006EB02C[i]) {
            Mem_Free_00580EF0(g_VisionTargetWorldSpheres_006EB02C[i]);
        }
    }
    Mem_Free_00580EF0(g_VisionTargetWorldShapes_006EB024);
    Mem_Free_00580EF0(g_VisionTargetWorldSpheres_006EB02C);
    g_VisionTargetWorldShapes_006EB024 = nullptr;
    g_VisionTargetWorldSpheres_006EB02C = nullptr;
    g_NumVisionTargets_006EB030 = 0;
}

// Reads a level word from a settings file, in any case. Returns 0 for anything else.
// @fn 0x004E2760 eax(s0,s1)
extern "C" int32_t ParseLevelWord_004E2760(const char* text, int32_t* level)
{
    if (!text) {
        return 0;
    }
    int32_t length = (int32_t)strlen(text);
    if (length == 0 || length >= MAX_LEVEL_WORD) {
        return 0;
    }

    char word[MAX_LEVEL_WORD];
    for (uint8_t i = 0; i < length; i++) {
        char c = text[i];
        word[i] = (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
    }
    word[length] = '\0';

    if (strcmp(word, "very_low") == 0) {
        *level = 0;
        return 1;
    }
    if (strcmp(word, "low") == 0) {
        *level = 1;
        return 1;
    }
    if (strcmp(word, "medium") == 0) {
        *level = 2;
        return 1;
    }
    if (strcmp(word, "high") == 0) {
        *level = 3;
        return 1;
    }
    if (strcmp(word, "very_high") == 0) {
        *level = 4;
        return 1;
    }
    return 0;
}

// Lets the AI hear the ped move: sound 4 for sprinting, 3 for running, 2 for walking and 1 for
// sneak running (sneak walking is silent). The walking sound only starts once the time at 6B4 has
// passed; that is set when the ped starts to move, and to the current time while it runs before then.
// @fn 0x0050E340 void(ecx)
extern "C" void CPed_TriggerMoveNoise_0050E340(CPed* self)
{
    bool sprinting = false;
    if (CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim)) {
        cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 4, self, 1, 1);
        sprinting = true;
    }
    bool running = false;
    if (!sprinting && CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim)) {
        cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 3, self, 1, 1);
        running = true;
    }
    bool draggingBody = false;
    if (!running && CPedBodyAnim_t_IsMovingDeadBodyGas_0050C830(self->m_pBodyAnim)) {
        cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 2, self, 1, 1);
        draggingBody = true;
    }

    bool moving = CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(self->m_pBodyAnim) || running || sprinting || draggingBody;
    if (moving && self->movingNoisily != 0) {
        cGEN_Timer_t timer;
        cGEN_Timer_t_Ctor_00569A90(&timer);
        if (cGEN_Timer_t_HasPassed_00569AB0(AT(uint32_t, self, 0x6B4))) {
            if (!running && !sprinting && !draggingBody) {
                cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 2, self, 1, 1);
            }
        } else if (running || sprinting) {
            AT(uint32_t, self, 0x6B4) = (uint32_t)cGEN_Timer_t_GetTime_00569AA0();
        }
        cGEN_Timer_t_Dtor_00569B60(&timer);
    }

    CPedBodyAnim_t* body = self->m_pBodyAnim;
    bool quiet;
    if (CPedBodyAnim_t_IsSneakWalking_007CCDE0(body) || CPedBodyAnim_t_IsSneakRunning_004903F0(body)) {
        quiet = CPedBodyAnim_t_IsSneakRunning_004903F0(self->m_pBodyAnim) != 0;
    } else {
        quiet = CPedBodyAnim_t_IsMovingGunForwards_0050C7D0(self->m_pBodyAnim) ||
                CPedBodyAnim_t_IsMovingDeadBody_0050C890(self->m_pBodyAnim);
    }
    if (quiet) {
        cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 1, self, 1, 1);
    }
}

// May an AI ped with a two-handed gun fire? Only while it stands, or turns sharply on the spot.
// @fn 0x0051C6A0 eax(ecx)
extern "C" int32_t CAutoPed_CanFireNow_0051C6A0(CAutoPed* self)
{
    if (!CPed_IsHoldingTwoHandedGun_004F8A00(self) || (self->classFlags & CLASS_PLAYER) == CLASS_PLAYER ||
        !CCombat_t_HasGun_00496070(Combat(self))) {
        return 0;
    }
    CCombat_t* combat = Combat(self);
    if (!CCombat_t_HasMeleeWeapon_00496050(combat) && combat->weaponDrawn != 0) {
        return 0;
    }

    CPedMotion* motion = self->motion;
    if (motion->m_speed_34 == 0.0f) {
        if ((float)fabs(motion->turnAngle) > 10.0f || (AT(uint8_t, self->perception, 0) & 4) != 0) {
            return 1;
        }
    }
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsStandingState_004034F6(body) || CPedBodyAnim_t_IsState9To12_0043E1F0(body)) {
        return 1;
    }
    return body->requestedState == 0 || body->requestedState == 1;
}

// Moves the pitch of the weapon (degrees) one step towards the target; level without one.
// @fn 0x0051C790 void(ecx)
extern "C" void CAutoPed_UpdateAimPitch_0051C790(CAutoPed* self)
{
    if (AT(int32_t, self->aiTimers, 0x60) == 0) {
        return;
    }
    if (!HasCombatTarget(self) || self->m_pTorsoAnim->disabled != 0) {
        AT(float, self, 0x334) = 0.0f;
        return;
    }

    CCombat_t* combat = Combat(self);
    if (-1.0f > combat->toTarget.y) {
        combat->toTarget.y = -1.0f;
    } else if (1.0f < combat->toTarget.y) {
        combat->toTarget.y = 1.0f;
    }
    float wanted = (float)-((double)ArcSin_0049AA50(combat->toTarget.y) * 180.0 / (double)3.1415927f);
    if (wanted < 0.1f && wanted > -0.1f) {
        wanted = 0.0f;
    }

    float step = g_AimPitchStep_006991A8;
    if (CCollectable_IsScopedWeapon_00526AA0(CCharacter_GetCurrentInventoryItem_00421A6F(self)) && !self->target) {
        step = 0.5f;
    }

    float pitch = AT(float, self, 0x330);
    if (pitch != wanted) {
        if ((double)step + wanted < pitch) {
            pitch = (float)((double)pitch - step);
        } else if ((double)wanted - step > pitch) {
            pitch = (float)((double)pitch + step);
        }
    }
    if (g_MinAimPitch_00699188 > pitch) {
        pitch = g_MinAimPitch_00699188;
    } else if (g_MaxAimPitch_0069918C < pitch) {
        pitch = g_MaxAimPitch_0069918C;
    }
    AT(float, self, 0x334) = pitch;
}

// Sends the ped running to a node, and then on to finalPosition when that is somewhere else.
// @fn 0x0051CB50 eax(ecx,s0,s1)
extern "C" int32_t CAutoPed_GotoPosition_0051CB50(CAutoPed* self, void* node, const Vec4* finalPosition)
{
    if ((self->flags & ENTITY_GRID_EXCLUDED) != 0) {
        return 0;
    }
    int32_t bodyState = self->m_pBodyAnim->currentState;
    if (bodyState >= BODY_STATE_FIRST_WALL && bodyState <= BODY_STATE_LAST_WALL) {
        CPed_LeaveWallCover_00505360(self, 1, 1);
        CPedBodyAnim_t_SetStateStand1_0048DC10(self->m_pBodyAnim, 0);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
    }

    self->actState = ACT_GOTO_POSITION;
    ((CNavTactics*)self->navigation)->run = 1;
    if (finalPosition && !Vec4NearlyEqual_0057DE70(finalPosition, (const Vec4*)node, 1e-5f)) {
        Vec4 raised = *finalPosition;
        raised.y = (float)(1.0 + raised.y);
        CPedActController_StartGotoSlot7_00474860(self->actController, node, &raised);
    } else {
        CPedActController_StartGotoSlot7_00474860(self->actController, node, nullptr);
    }
    return 1;
}

// The body animation being blended in, or else the previous one.
static CAnimBlendAssociation* GetActiveAnim(const CPedBodyAnim_t* body)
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

// Puts the ped at the given place, takes all its inputs away and plays a full body animation for a script.
// @fn 0x0051DA70 void(ecx,s0,s1,s2)
extern "C" void CAutoPed_PlayScriptedAnimPlayer_0051DA70(CAutoPed* self, const Vec4* position, float heading,
                                                          int32_t animId)
{
    CallThis<void>(VFUNC(self, 0x1B8), self, position, (int32_t)1);  // SetPosition
    CallThis<void>(VFUNC(self, 0x50), self, (int32_t)1);
    CAutoPed_PrepareForScriptedAnim_0051D990(self, heading);
    self->autoPedFlags |= AUTOPED_SCRIPTED_FLAGS;
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 1);
    CAutoPed_ClearMoveRequest_0051D500(self);
    CAutoPed_StopNavigation_0051D4B0(self);

    for (int32_t i = 0; i < 54; i++) {
        self->prevInputs[i] = 0;
        self->inputs[i] = 0;
    }
    InputState_t_ClearSticks_0056F380(&g_InputState_0076BE7C);
    g_MouseDelta_0076BE64.y = 0.0f;
    g_MouseDelta_0076BE64.x = 0.0f;
    g_MouseButtons_0076BE6C = 0;

    float length;  // not used, and unset before the call
    if (CPedBodyAnim_t_PlayIdleAnim_0042CFC3(self->m_pBodyAnim, animId, &length, 1)) {
        CPedTorsoAnim_t_RequestDefault_0041F300(self->m_pTorsoAnim, 0);
        CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
        CPedTorsoAnim_t_ForceStateChange_00493740(self->m_pTorsoAnim, 0);
    }
    CAnimBlendAssociation_SetFinishCallback_004AADD0(GetActiveAnim(self->m_pBodyAnim),
                                                     (word_t)&CAutoPed_OnScriptedAnimEndPlayer_0051D9F0, (word_t)self);
    self->autoPedFlags |= AUTOPED_SCRIPTED_ANIM;
}

static inline void ClearFlag10UnlessScripted(CAutoPed* self)
{
    if ((self->autoPedFlags & AUTOPED_SCRIPTED_ANIM) == 0) {
        self->autoPedFlags &= ~AUTOPED_FLAG_10;
    }
}

// Turns what the combat tactics want into the ped's action inputs.
// @fn 0x0051DC60 void(ecx)
extern "C" void CAutoPed_UpdateCombatInputs_0051DC60(CAutoPed* self)
{
    if (CCombat_t_GetQuickAttackInput_004950C0(Combat(self))) {
        ClearFlag10UnlessScripted(self);
        CPedBodyAnim_t* body = self->m_pBodyAnim;
        if (body->requestedState != BODY_STATE_FIRST_WALL && body->currentState != BODY_STATE_FIRST_WALL) {
            CAutoPed_SetAction4E4_0051D7B0(self);
        } else if (self->m_pTorsoAnim->m_requestedState == 3) {
            CPedTorsoAnim_t_StartHold_00491F50(self->m_pTorsoAnim);
        }
    } else {
        CAutoPed_ClearAction4E4_0051D7C0(self);
    }

    if (AT(int32_t, self->m_pAim, 0xB8) != 0) {
        CAutoPed_SetAction500_0051D710(self);
        ClearFlag10UnlessScripted(self);
    } else {
        CAutoPed_ClearAction500_0051D720(self);
    }

    if (CCombat_t_GetHardAttackInput_00495100(Combat(self))) {
        CAutoPed_SetAction4E8_0051D7E0(self);
        ClearFlag10UnlessScripted(self);
    } else {
        CAutoPed_ClearAction4E8_0051D7F0(self);
    }

    if (AT(int32_t, self->m_pAim, 0xB4) != 0) {
        CAutoPed_SetAction4F8_0051D740(self);
        ClearFlag10UnlessScripted(self);
    } else {
        CAutoPed_ClearAction4F8_0051D750(self);
    }

    if (AT(int32_t, self->m_pAim, 0xBC) != 0) {
        CAutoPed_SetAction4FC_0051D760(self);
        ClearFlag10UnlessScripted(self);
    } else {
        CAutoPed_ClearAction4FC_0051D770(self);
    }

    if (Combat(self)->needsReload != 0) {
        CAutoPed_SetAction4D4_0051D6B0(self);
        ClearFlag10UnlessScripted(self);
    } else {
        self->inputs[INPUT_4D4] = 0;
    }
}

// Decides whether the ped aims (input 0x544). A ped with an item of type 32 or 82 always does,
// and a hunter then also sees further.
// @fn 0x0051DE30 void(ecx)
extern "C" void CAutoPed_UpdateAimInput_0051DE30(CAutoPed* self)
{
    if (CAutoPed_GetAction4C8_0051D840(self)) {
        return;
    }
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_1000000, 0);
    if (!CCombat_t_GetQuickAttackInput_004950C0(Combat(self)) &&
        (AT(int32_t, self->m_pAim, 0x1F0) != 0 || AT(int32_t, self->m_pAim, 0x1E4) != 0)) {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_1000000, 1);
    }

    CCombat_t* combat = Combat(self);
    if (combat->needsReload == 0 && !CCombat_t_HasMeleeWeapon_00496050(combat) && combat->weaponDrawn != 0) {
        CAutoPed_SetAction544_0051D6D0(self);
    } else {
        CAutoPed_ClearAction544_0051D6E0(self);
    }

    if (CItemPerception_IsType32_004A6990(&Perception(self)->items) ||
        CItemPerception_IsType82_004A69B0(&Perception(self)->items)) {
        CAutoPed_SetAction544_0051D6D0(self);
        if ((self->classFlags & CLASS_HUNTER) == CLASS_HUNTER) {
            CSenses* senses = CallThis<CSenses*>(VFUNC(self, 0x5C), self);
            CVision_t_SetLongRangeVision_004A9470((CVision_t*)senses->vision, 0.0f);
        }
    }

    if (HasCombatTarget(self) && self->classFlags != CLASS_PLAYER) {
        CPed_SetCombatStanceTimer_00503280(self, 1);
    }
}

// Picks the idle animation of a ped that stands still: a waiting one (0x119) during the timed
// condition, else 0x74 once and 0x118 from then on. Not while aiming, fighting or turning.
// @fn 0x0051E240 void(ecx,s0)
extern "C" void CAutoPed_UpdateRunStopAnim_0051E240(CAutoPed* self, float turn)
{
    if ((float)fabs(turn) > 1.0f || self->tranqHits != 0 || CAutoPed_GetAction538_0051D7A0(self) ||
        CAutoPed_IsAction544Allowed_0051D6F0(self) || self->target || CCombat_t_IsFiringFromCover_0045BC90(Combat(self)) ||
        CPed_IsInCombatStance_0051C590(self) || HasCombatTarget(self)) {
        return;
    }

    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsStandingState_004034F6(body) || CPedBodyAnim_t_IsState9To12_0043E1F0(body)) {
        if (PedCondition_t_IsTimedStateActive_00474020((PedCondition_t*)self->aiTimers)) {
            CPedBodyAnim_t_SetStateIdleloop1_0048CAC0(self->m_pBodyAnim, ANIM_IDLE_119);
            AT(int32_t, self, 0xFB0) = 0;
        } else if (AT(int32_t, self, 0xFB0) == 0) {
            CPedBodyAnim_t_SetStateIdle1_0048CAB0(self->m_pBodyAnim, ANIM_IDLE_74);
            AT(int32_t, self, 0xFB0) = 1;
        } else {
            CPedBodyAnim_t_SetStateIdleloop1_0048CAC0(self->m_pBodyAnim, ANIM_IDLE_118);
        }
    }
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
}

// CPed's search for wall cover; a hunter with a target must also be able to see that target from
// the place that was found. *ready is set when its melee act is ready (?).
// @fn 0x0051E370 eax(ecx,s0,s1)
extern "C" int32_t CAutoPed_FindMeleeTargetMotion_0051E370(CAutoPed* self, int32_t* ready, word_t a2)
{
    if (!CPed_FindWallCover_004FB320(self, ready, a2)) {
        return 0;
    }
    if ((self->classFlags & CLASS_HUNTER) != CLASS_HUNTER || !self->target) {
        return 1;
    }
    if (ready && CAutoPed_IsMeleeActReady_0051E210(self)) {
        *ready = 1;
    }

    Vec4 targetHead = *Position(self->target);
    targetHead.y = (float)((double)targetHead.y + 1.7f);
    CPedActPeek* peek = CPedActController_GetGunCoverCombatAct_00474A70(self->actController)->m_pPeek;
    return CPedActPeek_IsTargetInView_004770C0(peek, &targetHead, &AT(Vec4, self, 0x374), &AT(Vec4, self, 0x364)) != 0;
}

// Keeps the navigation point on the target. An AI ped only knows the target's exact place for a
// short while after its last attack (1 s longer with a gun), when its pack knows it (0047CBD0), or
// nearer than 1.3 m when it has a gun itself. After that the point stays on the node the target was at.
// @fn 0x0051E450 void(ecx)
extern "C" void CAutoPed_UpdateTargetNavPoint_0051E450(CAutoPed* self)
{
    CNavPoint* point = (CNavPoint*)self->targetNavPoint;
    CAutoPed* target = self->target;
    if (!target || (self->classFlags == CLASS_PLAYER && (target->flags & ENTITY_FLAGS_REMOVED) != 0)) {
        point->type = NAVPOINT_NONE;
        point->reference = nullptr;
        return;
    }
    if (self->classFlags == CLASS_PLAYER) {
        CNavPoint_SetPed_0049D140(point, target);
        return;
    }

    float grace = 0.0f;
    CPedPerception_t* perception = Perception(self);
    if ((Perception(target)->items.flags & ITEM_GUN) != 0) {
        grace = 1.0f;
    }
    double knownUntil = (double)AT(float, target, 0x678) + grace;
    float now = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
    if (now < knownUntil || IsTargetKnownToPack_0047CBD0(self) ||
        ((perception->items.flags & ITEM_GUN) != 0 && 1.3f > perception->targetInfo.distance)) {
        CNavPoint_SetPed_0049D140(point, self->target);
        return;
    }
    if (point->type == NAVPOINT_PED) {
        CNavPoint_SetNode_0049D120(point, CAutoPed_GetCurrentNavNode_0051D480(self->target));
        CPed_SetVector0FD8_0044EED0(self, (const Vec4*)RootFrame(self)->local.m[2]);
        Sub_0051C5E0(self, Position(self));
    }
}

// Runs the deleting destructor of a component.
static inline void DeleteComponent(void* component)
{
    CallThis<void>(VFUNC(component, 0x0), component, (int32_t)1);
}

// @fn 0x0051EB10 void(ecx)
extern "C" void CAutoPed_Dtor_0051EB10(CAutoPed* self)
{
    self->vtable = (void**)vt_CAutoPed_0065F2BC;
    CAutoPed_StopActIfAlive_0051DBF0(self);

    if (self->pedSpace) {
        DeleteComponent(self->pedSpace);
        self->pedSpace = nullptr;
    }
    if (self->actController) {
        DeleteComponent(self->actController);
        self->actController = nullptr;
    }
    if (self->navigation) {
        DeleteComponent(self->navigation);
        self->navigation = nullptr;
    }
    if (self->motion) {
        DeleteComponent(self->motion);
        self->motion = nullptr;
    }
    CPedPerception_t* perception = Perception(self);
    if (perception) {
        CPedPerception_t_Destructor_CPedPerception_004A75F0(perception);
        Mem_Free_00580EF0(perception);
        self->perception = nullptr;
    }
    if (self->aiTimers) {
        Mem_Free_00580EF0(self->aiTimers);
        self->aiTimers = nullptr;
    }
    void* combat = self->m_pAim;
    if (combat) {
        // the destructors of its three navigation points
        AT(void**, combat, 0x40) = (void**)vt_CNavPoint_0063E214;
        AT(void**, combat, 0x1C) = (void**)vt_CNavPoint_0063E214;
        AT(void**, combat, 0x00) = (void**)vt_CNavPoint_0063E214;
        Mem_Free_00580EF0(combat);
        self->m_pAim = nullptr;
    }
    if (self->squadController) {
        DeleteComponent(self->squadController);
        self->squadController = nullptr;
    }
    ((CNavPoint*)self->targetNavPoint)->vtable = (void**)vt_CNavPoint_0063E214;
    CPed_Dtor_00502B50(self);
}

// Places the ped in the world. In a running game it also finds its navigation node and starts idling.
// @fn 0x0051F510 void(ecx,s0)
extern "C" void CAutoPed_Spawn_0051F510(CAutoPed* self, const Matrix* matrix)
{
    self->autoPedFlags &= ~AUTOPED_FLAG_2000;
    AT(CAutoPed*, self->collisionObject, 0x3C) = self;
    CPed_Spawn_00506A80(self, matrix);

    if (g_GameState_006D3834 == 1) {
        CMobileNavPoint position;
        CMobileNavPoint_CMobileNavPoint_0049D2B0(&position, self);
        CNavTactics* navigation = (CNavTactics*)self->navigation;
        navigation->m_pCurrentNode = nullptr;
        CNavigation_ComputePathLength_0049B3F0(navigation);
        if (!CNavTactics_Update_0049D690(navigation, &position) && (self->classFlags & CLASS_LEADER) != CLASS_LEADER) {
            // Left over from a debug build: nothing shows the message. The name is a two-word string
            // object passed by value, so its length and capacity follow the text.
            char message[120];
            sprintf(message, "%s is not within 10m of a node that he can navigate to - Deactivated.", self->name,
                    AT(int32_t, &self->nameLen, 0));
        }

        self->lastNavNode = nullptr;
        if (self->classFlags == CLASS_PLAYER) {
            CallThis<void>(VFUNC(self, 0x64), self, (int32_t)0);
            CAutoPed_StopNavigation_0051D4B0(self);
        } else {
            CAutoPed_StartIdle_0051CCE0(self, matrix->m[2]);
            CAutoPed_ResetTargetAndAct_0051F4C0(self);
        }
    }
    CPed_SetHeadingFromMatrix_004FAF20(self, nullptr);
    CallThis<void>(VFUNC(self, 0x3C), self, (const void*)matrix->m[3], (int32_t)1);
}
