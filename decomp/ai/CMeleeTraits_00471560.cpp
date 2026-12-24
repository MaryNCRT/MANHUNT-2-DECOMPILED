// The melee traits of the gangs on hard difficulty (one table entry per kind of fighter: how likely each
// attack, stance and defence is, the fighting distances and the delays), then parts of the peds' acts:
// copying the act of a leader, and the group navigation of the goto and intercept acts.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/CNavLine.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedActGoto.h"
#include "mh2/classes/CPedActGroupNav.h"
#include "mh2/classes/CPedActIntercept.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CRelativePerception_t.h"
#include "mh2/classes/CSquad.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"

// CPedAct::m_type
enum PedActType : int32_t {
    kActGoto = 1,
    kActIntercept = 4,
};

// CAutoPed::actState
enum PedActState : int32_t {
    kActStateFollow = 0x02,
    kActStateMeleeAttack = 0x0F,
    kActStateGunCover = 0x14,
};

// CNavPoint::type
enum NavPointType : int32_t {
    kNavPointPed = 0,
    kNavPointNode = 2,
};

// CEntity::classFlags, all bits set
static const uint32_t kClassHunter = 0x1F;
static const uint32_t kClassPlayer = 0x20F;

static const uint32_t kEntityFlag800 = 0x800;               // CEntity::flags; the ped starts no acts
static const uint32_t kBodyFlag80000000 = 0x80000000;       // CPedPerception_t::bodyFlags
static const uint32_t kTargetFlag10000 = 0x10000;           // CRelativePerception_t::flags
static const int32_t kEventFollowingLeader = 0x3C;          // script event (?)

extern "C" {
// @abi 0x0046E980 void(ecx,s0,s1,s2,s3,s4,s5,s6)
void CMeleeTraits_SetAttackWeights_0046E980(CMeleeTraits* self, int32_t lastAction, float weight0, float quick, float hard,
                                            float grapple, float block, float unused6);
// @abi 0x0046EB90 void(ecx,s0,s1,s2,s3)
void CMeleeTraits_SetStanceWeights_0046EB90(CMeleeTraits* self, float a1, float a2, float a3, float a4);
// @abi 0x0046EBC0 void(ecx,s0,s1,s2,s3,s4)
void CMeleeTraits_SetDefensiveWeights_0046EBC0(CMeleeTraits* self, float a1, float a2, float a3, float a4, float a5);
// @abi 0x0046EC00 void(ecx,s0,s1,s2,s3,s4,s5)
void CMeleeTraits_SetRangeParams_0046EC00(CMeleeTraits* self, float a1, float a2, float a3, float a4, float a5, float a6);
// @abi 0x0046EC40 void(ecx,s0,s1,s2)
void CMeleeTraits_SetDelayParams_0046EC40(CMeleeTraits* self, float a1, float a2, float a3);
// @abi 0x0046E570 eax(s0)
uint32_t CMeleeTraits_PickWeighted4_0046E570(const float* weights);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);

// @abi 0x004742D0 eax(ecx)
word_t CPedAct_GetPedNavigation_004742D0(CPedAct* self);
// @abi 0x004742E0 eax(ecx)
word_t CPedAct_GetPedMotion_004742E0(CPedAct* self);
// @abi 0x00474300 eax(ecx)
word_t CPedAct_GetPedMovement_00474300(CPedAct* self);
// @abi 0x00474320 eax(ecx)
word_t CPedAct_GetPedPerception_00474320(CPedAct* self);
// @abi 0x00474330 eax(ecx)
word_t Sub_00474330(CPedAct* self);  // the ped's current squad
// @abi 0x00474340 eax(ecx)
word_t Sub_00474340(CPedAct* self);  // the ped's squad controller
// @abi 0x00475D20 eax(ecx)
int32_t CPedActGroupNav_IsStarting_00475D20(CPedActGroupNav* self);
// @abi 0x0051D390 eax(s0,s1)
CPedAct* FindInList_0051D390(CPedAct* first, int32_t type);

// @abi 0x0051CD20 eax(ecx)
int32_t CAutoPed_StopAct_0051CD20(CAutoPed* self);
// @abi 0x0051CDC0 eax(ecx,s0)
int32_t CAutoPed_StartAct2_0051CDC0(CAutoPed* self, CAutoPed* target);  // follow the target
// @abi 0x0051D480 eax(ecx)
word_t CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
// @abi 0x0051EC10 void(ecx,s0)
void CAutoPed_SetTarget_0051EC10(CAutoPed* self, CAutoPed* target);
// @abi 0x0051F210 eax(ecx,s0)
int32_t CAutoPed_StartActMeleeAttack_0051F210(CAutoPed* self, CAutoPed* target);
// @abi 0x0051F460 eax(ecx,s0,s1,s2)
int32_t CAutoPed_StartActGunCoverCombatB_0051F460(CAutoPed* self, CAutoPed* target, void* ped, float maxDistance);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);

// @abi 0x004742B0 eax(ecx)
int32_t CPedMotion_IsNotCrouching_004742B0(CPedMotion* self);
// @abi 0x004269DC void(ecx,s0)
void CPedMotion_SetArriveDistancesDefault_004269DC(CPedMotion* self, int32_t shorter);
// @abi 0x00499D60 void(ecx,s0)
void CPedMotion_SetArriveRadius_00499D60(CPedMotion* self, float radius);
// @abi 0x007CF840 void(ecx,s0)
void CCombat_t_SetTargetPed_007CF840(CCombat_t* self, CAutoPed* target);
// @abi 0x00494860 void(ecx)
void CCombat_t_ClearTarget_00494860(CCombat_t* self);

// @abi 0x0049AEF0 void(ecx,s0)
void CNavigation_DelayRepath_0049AEF0(CNavigation* self, float seconds);
// @abi 0x0049D120 void(ecx,s0)
void CNavPoint_SetNode_0049D120(CNavPoint* self, word_t node);
// @abi 0x0049F730 st0(ecx,s0)
float CNavTactics_ChaseTarget_0049F730(CNavTactics* self, CAutoPed* target);
// @abi 0x00476DB0 eax(ecx,s0)
int32_t CNavigation_IsNodeInPath_00476DB0(PtrList_t* path, void* node);
// @abi 0x0041A3D0 eax(ecx)
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
// @abi 0x004378C0 eax(ecx)
void* CGraphPath_GetCurrentNode_004378C0(CGraphPath* self);
// @abi 0x007A99E0 void(ecx)
void CGraphPath_StepBackward_007A99E0(CGraphPath* self);

// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);

extern CMeleeTraits g_MeleeTraits_006E7B80[33];
extern PtrList_t g_OccupiedNavNodes_006EAF1C;
extern CAutoPed* g_Player_00789490;
}

// How often each kind of action may be repeated, and the factor its weight gets after that.
static inline void SetRepeatLimits(CMeleeTraits* traits, uint8_t maxA, uint8_t maxB, uint8_t maxC, uint8_t maxD,
                                   float scaleA, float scaleB, float scaleC, float scaleD)
{
    traits->maxRepeatA = maxA;
    traits->maxRepeatB = maxB;
    traits->maxRepeatC = maxC;
    traits->maxRepeatD = maxD;
    traits->repeatScaleA = scaleA;
    traits->repeatScaleB = scaleB;
    traits->repeatScaleC = scaleC;
    traits->repeatScaleD = scaleD;
}

// Fills a table entry with the fighting style of the Hood gang on hard difficulty.
// @fn 0x00471560 void(s0)
extern "C" void CMeleeTraits_InitHoodHard_00471560(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 45.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 60.0f, 0.0f, 20.0f, 20.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 60.0f, 40.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 90.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 80.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 80.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 70.0f, 0.0f, 0.0f, 0.0f, 30.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 70.0f, 10.0f, 0.0f, 0.0f, 20.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 70.0f, 10.0f, 0.0f, 0.0f, 20.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 80.0f, 20.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 20.0f, 40.0f, 0.0f, 0.0f, 10.0f, 40.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 50.0f, 30.0f, 5.0f, 10.0f, 5.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 3.5f, 2.7f, 3.5f, 700.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    SetRepeatLimits(traits, 3, 3, 1, 3, 2.0f, 3.0f, 3.0f, 1.5f);
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "hood (hard)");
}

// Fills a table entry with the fighting style of the Skinz on hard difficulty.
// @fn 0x00471900 void(s0)
extern "C" void CMeleeTraits_InitSkinHard_00471900(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 35.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 60.0f, 0.0f, 25.0f, 15.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 10.0f, 75.0f, 15.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 60.0f, 0.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 50.0f, 20.0f, 10.0f, 20.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 50.0f, 0.0f, 0.0f, 0.0f, 50.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 50.0f, 30.0f, 0.0f, 5.0f, 15.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 50.0f, 35.0f, 0.0f, 0.0f, 15.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 40.0f, 60.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 20.0f, 40.0f, 0.0f, 0.0f, 10.0f, 40.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 50.0f, 40.0f, 0.0f, 10.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 2.2f, 2.5f, 10.0f, 3.5f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    SetRepeatLimits(traits, 2, 3, 1, 3, 2.0f, 4.0f, 3.0f, 1.5f);
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "skin (hard)");
}

// Fills a table entry with the fighting style of the Innocentz on hard difficulty.
// @fn 0x00471CC0 void(s0)
extern "C" void CMeleeTraits_InitInnocentHard_00471CC0(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 25.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 10.0f, 10.0f, 30.0f, 50.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 80.0f, 0.0f, 20.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 20.0f, 0.0f, 0.0f, 0.0f, 80.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 60.0f, 20.0f, 10.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 50.0f, 0.0f, 0.0f, 0.0f, 50.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 50.0f, 25.0f, 0.0f, 20.0f, 5.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 50.0f, 25.0f, 0.0f, 20.0f, 5.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 50.0f, 35.0f, 0.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 20.0f, 10.0f, 0.0f, 0.0f, 0.0f, 70.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 10.0f, 25.0f, 30.0f, 20.0f, 15.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 1.5f, 1.5f, 7.0f, 4.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    SetRepeatLimits(traits, 2, 2, 1, 2, 2.0f, 5.0f, 3.0f, 1.5f);
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "innocent (hard)");
}

// Fills a table entry with the fighting style of the Wardogs on hard difficulty.
// @fn 0x00472080 void(s0)
extern "C" void CMeleeTraits_InitWardogHard_00472080(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 15.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 40.0f, 10.0f, 30.0f, 20.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 90.0f, 7.0f, 3.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 60.0f, 0.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 40.0f, 40.0f, 10.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 40.0f, 50.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 40.0f, 0.0f, 0.0f, 0.0f, 60.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 40.0f, 25.0f, 0.0f, 20.0f, 15.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 40.0f, 25.0f, 0.0f, 20.0f, 15.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 40.0f, 40.0f, 0.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 20.0f, 30.0f, 0.0f, 0.0f, 10.0f, 50.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 10.0f, 25.0f, 30.0f, 20.0f, 15.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 1.0f, 1.0f, 7.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    SetRepeatLimits(traits, 2, 5, 1, 2, 3.0f, 4.0f, 5.0f, 3.5f);
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "war dogs (hard)");
}

// Fills a table entry with the fighting style of the Smileys on hard difficulty.
// @fn 0x00472450 void(s0)
extern "C" void CMeleeTraits_InitSmileyHard_00472450(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 25.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 0.0f, 10.0f, 90.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 60.0f, 30.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 60.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 10.0f, 10.0f, 80.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 60.0f, 0.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 40.0f, 40.0f, 10.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 40.0f, 50.0f, 10.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 40.0f, 0.0f, 0.0f, 0.0f, 60.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 40.0f, 25.0f, 0.0f, 20.0f, 15.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 40.0f, 25.0f, 0.0f, 20.0f, 15.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 40.0f, 40.0f, 0.0f, 10.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 20.0f, 30.0f, 0.0f, 0.0f, 10.0f, 50.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 50.0f, 0.0f, 50.0f, 0.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 1.5f, 2.1f, 9.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    SetRepeatLimits(traits, 2, 2, 1, 2, 2.0f, 5.0f, 3.0f, 1.5f);
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "smiley (hard)");
}

// Fills a table entry with the fighting style of Piggsy on hard difficulty.
// @fn 0x00472800 void(s0)
extern "C" void CMeleeTraits_InitPiggsyHard_00472800(int32_t index)
{
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[index];
    traits->chance12C = 100.0f;
    traits->chance130 = 0.0f;
    CMeleeTraits_SetStanceWeights_0046EB90(traits, 0.0f, 0.0f, 30.0f, 20.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 0, 60.0f, 0.0f, 40.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 1, 60.0f, 0.0f, 40.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 2, 60.0f, 0.0f, 40.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 3, 20.0f, 0.0f, 80.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 4, 60.0f, 0.0f, 0.0f, 0.0f, 40.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 5, 50.0f, 0.0f, 50.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 6, 100.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 7, 40.0f, 0.0f, 0.0f, 0.0f, 60.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 8, 40.0f, 0.0f, 0.0f, 0.0f, 60.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 9, 40.0f, 0.0f, 0.0f, 0.0f, 60.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 10, 40.0f, 0.0f, 60.0f, 0.0f, 0.0f, 0.0f);
    CMeleeTraits_SetAttackWeights_0046E980(traits, 11, 20.0f, 30.0f, 0.0f, 0.0f, 10.0f, 50.0f);
    CMeleeTraits_SetDefensiveWeights_0046EBC0(traits, 50.0f, 0.0f, 50.0f, 0.0f, 0.0f);
    CMeleeTraits_SetRangeParams_0046EC00(traits, 1.0f, 4.5f, 0.0f, 1.7f, 9.0f, 2.0f);
    CMeleeTraits_SetDelayParams_0046EC40(traits, 0.0f, 0.0f, 1.5f);
    AT(float, traits, 0x104) = 0.0f;
    AT(float, traits, 0x108) = 50.0f;
    AT(float, traits, 0x10C) = 50.0f;
    SetRepeatLimits(traits, 2, 2, 1, 1, 2.0f, 3.0f, 3.0f, 1.5f);
    CStrId_t_SetString_005FDD60((String_t*)&traits->name, "piggsy (hard)");
}

// Picks the next attack from the weights that follow the given last one.
// @fn 0x00473C70 eax(ecx,s0)
extern "C" uint32_t CMeleeTraits_PickAttack_00473C70(CMeleeTraits* self, int32_t lastAction)
{
    return CMeleeTraits_PickWeighted4_0046E570(&self->attackWeights[lastAction * 4]);
}

// ---- Shared by the acts below ----

static bool HasClass(const CEntity* entity, uint32_t classMask)
{
    return (entity->classFlags & classMask) == classMask;
}

static CNavTactics* Navigation(CPedAct* act) { return (CNavTactics*)CPedAct_GetPedNavigation_004742D0(act); }
static CPedMotion* Motion(CPedAct* act) { return (CPedMotion*)CPedAct_GetPedMotion_004742E0(act); }
static CCombat_t* Combat(CPedAct* act) { return (CCombat_t*)CPedAct_GetPedMovement_00474300(act); }
static CSquad* Squad(CPedAct* act) { return (CSquad*)Sub_00474330(act); }

// The target of the ped of an act as its perception sees it.
static CRelativePerception_t* TargetInfo(CPedAct* act)
{
    return &AT(CRelativePerception_t, CPedAct_GetPedPerception_00474320(act), 0x108);
}

// Virtual functions of the acts, by vtable offset.
static void Act_Update(CPedAct* act) { CallThis<void>(VFUNC(act, 0x4), act); }
static int32_t Act_IsSameAs(CPedAct* act, CPedAct* other) { return CallThis<int32_t>(VFUNC(act, 0xC), act, other); }
static void Act_GiveTo(CPedAct* act, CAutoPed* ped) { CallThis<void>(VFUNC(act, 0x10), act, ped); }
static int32_t Act_HasArrived(CPedAct* act) { return CallThis<int32_t>(VFUNC(act, 0x20), act); }  // state 2
static void Act_Restart(CPedAct* act) { CallThis<void>(VFUNC(act, 0x28), act); }

// Virtual functions of the navigation.
static void StopMoving(CNavTactics* navigation) { CallThis<void>(VFUNC(navigation, 0x10), navigation, (int32_t)0); }
static int32_t HasArrived(CNavTactics* navigation) { return CallThis<int32_t>(VFUNC(navigation, 0x18), navigation); }
static int32_t IsWithinDistanceOfTarget(CNavTactics* navigation, float distance)
{
    return CallThis<int32_t>(VFUNC(navigation, 0x1C), navigation, distance);
}

// The two navigation points in a goto act: where to go, and the secondary point.
static CNavPoint* TargetPoint(CPedActGoto* act) { return &AT(CNavPoint, act, 0x18); }
static CNavPoint* SecondaryPoint(CPedActGoto* act) { return &AT(CNavPoint, act, 0x34); }

static void NavigateToTarget(CPedActGoto* act)
{
    CNavTactics* navigation = Navigation(act);
    CallThis<void>(VFUNC(navigation, 0xC), navigation, TargetPoint(act), SecondaryPoint(act), (int32_t)0);
}

// Whether the first member of the ped's current squad is the leader of the ped's own squad.
static bool LeadsSquad(CPedAct* act)
{
    CSquadController* controller = (CSquadController*)Sub_00474340(act);
    CSquad* ownSquad = (CSquad*)controller->ownSquad;
    CSquad* squad = (CSquad*)controller->squad;
    return (void*)squad->sortedMembers[0] == ownSquad->leader;
}

// Finds an act of the ped by type, from its controller on. The original also loads the squad's first
// member here, as an unused this pointer.
static CPedAct* FindOwnAct(CPedAct* act, PedActType type)
{
    CPedAct* acts = (CPedAct*)act->m_pPed->actController;
    Squad(act);
    return FindInList_0051D390(acts, type);
}

// ---- Following a leader ----

// Position of the ped as its navigation knows it.
static const Vec3* NavPosition(const void* navigation)
{
    return &((const CNavigation*)navigation)->m_posPos;
}

// Makes the ped do what its leader does: follows it when far away, copies the act of a hunter, and helps
// the player against the player's target.
// @fn 0x00475180 void(ecx)
extern "C" void CPedActController_UpdateFollowLeader_00475180(CPedActController* self)
{
    CAutoPed* leader = self->m_pLeader;
    if ((leader->flags & kEntityFlag800) || !leader->perception ||
        (((CPedPerception_t*)leader->perception)->bodyFlags & kBodyFlag80000000)) {
        CallThis<void>(VFUNC(self, 0x10), self, (CAutoPed*)nullptr);  // no leader any more
        return;
    }

    const Vec3* ownPosition = NavPosition(Navigation(self));
    Vec4 toLeader = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toLeader, NavPosition(leader->navigation), ownPosition);
    float distance = Vec3_Length_0060DA40((const Vec3*)&toLeader);

    CPedAct* leaderAct = self->m_pLeader->actController->subAct;
    if (leaderAct) {
        CallThis<float>(VFUNC(leaderAct, 0x14), leaderAct);  // the result is not used
    }

    self->m_mimicActive = 1;
    if (distance > 6.0f) {
        self->m_mimicActive = 0;
        CAutoPed* ped = self->m_pPed;
        if (ped->actState != kActStateFollow || Navigation(self)->finalPoint.type != kNavPointPed ||
            Navigation(self)->finalPoint.reference != self->m_pLeader) {
            CAutoPed_StartAct2_0051CDC0(ped, self->m_pLeader);
            CPedMotion_SetArriveDistancesDefault_004269DC(Motion(self), 0);
        }
    } else if (HasClass(self->m_pLeader, kClassHunter) &&
               (!self->subAct || !self->m_pLeader->actController->subAct ||
                !Act_IsSameAs(self->subAct, self->m_pLeader->actController->subAct))) {
        if (distance <= 4.0f) {
            leaderAct = self->m_pLeader->actController->subAct;
            if (leaderAct) {
                Act_GiveTo(leaderAct, self->m_pPed);
                CPedMotion* leaderMotion = self->m_pLeader->motion;
                Motion(self)->m_speed = leaderMotion->m_speed;
                CAutoPed_SetTarget_0051EC10(self->m_pPed, self->m_pLeader->target);
                if (CPedMotion_IsNotCrouching_004742B0(self->m_pLeader->motion)) {
                    Motion(self)->m_crouch = 0;
                } else {
                    Motion(self)->m_crouch = 1;
                }
            } else {
                CAutoPed_StopAct_0051CD20(self->m_pPed);
            }
        }
    } else if (HasClass(self->m_pLeader, kClassPlayer)) {
        leader = self->m_pLeader;
        CAutoPed* target = leader->target;
        bool targetIsNear = false;
        if (target) {
            Vec4 fromTarget;
            Vec3Sub_00415CA0(&fromTarget, NavPosition(leader->navigation), NavPosition(target->navigation));
            targetIsNear = Vec3_Length_0060DA40((const Vec3*)&fromTarget) < 4.0f;
        }

        leader = self->m_pLeader;
        CAutoPed* ped = self->m_pPed;
        if (targetIsNear && leader->target != ped) {
            uint32_t weapons = AT(uint32_t, ped->perception, 0x1C);  // 2 melee, 1 gun (?)
            if ((weapons & 2) && ped->actState != kActStateMeleeAttack) {
                CAutoPed_StartActMeleeAttack_0051F210(ped, leader->target);
            } else if ((weapons & 1) && ped->actState != kActStateGunCover) {
                CAutoPed_StartActGunCoverCombatB_0051F460(ped, leader->target, leader, 15.0f);
            }
        } else {
            // Follow the leader, unless the ped is already following someone else. Without a target of
            // the leader's the original starts to follow in any case.
            CPedActGoto* act = (CPedActGoto*)ped->actController->subAct;
            bool followsOther = target && act && ped->actState == kActStateFollow &&
                                (act->m_targetType != kNavPointPed || act->m_targetPtr != leader);
            if (!followsOther) {
                CAutoPed_StartAct2_0051CDC0(ped, leader);
            }
        }
    }

    if (self->m_mimicActive != 0) {
        TriggerEntityEvent_005DFCC0(self->m_pPed, kEventFollowingLeader);
    }
}

// ---- Group navigation of the goto and intercept acts ----

// A follower of the squad starts again when its goto act has not arrived.
static void RestartUnlessActArrived(CPedActGoto* self)
{
    if (!Act_HasArrived(FindOwnAct(self, kActGoto))) {
        Act_Restart(self);
    }
}

static void RestartUnlessArrived(CPedActGoto* self)
{
    if (!HasArrived(Navigation(self))) {
        Act_Restart(self);
    }
}

// Alone, at a fixed place: stop there.
static void UpdateAloneAtPlace(CPedActGoto* self)
{
    StopMoving(Navigation(self));
    RestartUnlessArrived(self);
}

// In a squad, at a fixed place: only the leader checks whether it is still there.
static void UpdateSquadAtPlace(CPedActGoto* self)
{
    if (!LeadsSquad(self)) {
        Motion(self)->speedOverride = 0.0f;
        return;
    }
    RestartUnlessArrived(self);
}

// Alone, going to a ped.
static void UpdateAloneToPed(CPedActGoto* self)
{
    if (self->m_targetType == kNavPointPed && Squad(self)->dirty == 1 &&
        Navigation(self)->targetPoint.type != kNavPointPed) {
        Act_Restart(self);
    }
    RestartUnlessArrived(self);
}

// In a squad, going to a ped: the leader navigates, the others follow.
static void UpdateSquadToPed(CPedActGoto* self)
{
    if (!LeadsSquad(self)) {
        RestartUnlessActArrived(self);
        return;
    }
    if (CPedActGroupNav_IsStarting_00475D20(self->m_pGroupNav) || AT(int32_t, self, 0x60) == 0) {
        NavigateToTarget(self);
    }
    CPedMotion_SetArriveDistancesDefault_004269DC(Motion(self), 1);
    RestartUnlessArrived(self);
}

// Updates a goto act that has arrived, alone or with the squad. CSquad::dirty is the number of sorted
// members here.
// @fn 0x004762A0 void(ecx)
extern "C" void CPedActGoto_UpdateGroup_004762A0(CPedActGoto* self)
{
    Act_Update(self->m_pGroupNav);
    if (self->m_targetType != kNavPointPed) {
        if ((uint32_t)Squad(self)->dirty > 1) {
            UpdateSquadAtPlace(self);
        } else {
            UpdateAloneAtPlace(self);
        }
    } else {
        if ((uint32_t)Squad(self)->dirty > 1) {
            UpdateSquadToPed(self);
        } else {
            UpdateAloneToPed(self);
        }
    }
}

// Whether a ped alone in its squad has to set its destination again.
static bool NeedsNewDestination(CPedActGoto* self)
{
    if (self->m_targetType == kNavPointPed) {
        return Navigation(self)->targetPoint.type != kNavPointPed;
    }
    return HasArrived(Navigation(self)) && Navigation(self)->targetPoint.reference != self->m_secondaryPtr;
}

// Chases the target: the leader of the squad by itself, the others with the group.
// @fn 0x004763C0 void(ecx)
extern "C" void CPedActIntercept_UpdateGroupNav_004763C0(CPedActIntercept* self)
{
    if (Squad(self)->dirty == 1 && NeedsNewDestination(self)) {
        NavigateToTarget(self);
    }
    Act_Update(self->m_pGroupNav);

    if (LeadsSquad(self)) {
        CNavLine* finalLine = &AT(CNavLine, Navigation(self), 0x21C);  // from the ped to the final point
        if (finalLine->blocked == 0) {
            CAutoPed* target = self->m_pPed->target;
            CCombat_t_SetTargetPed_007CF840(Combat(self), target);
        } else {
            CCombat_t_ClearTarget_00494860(Combat(self));
        }

        CAutoPed* target = self->m_pPed->target;
        float chase = CNavTactics_ChaseTarget_0049F730(Navigation(self), target);
        Combat(self)->chaseResult = chase;
        Motion(self)->speedOverride = -1.0f;

        if (TargetInfo(self)->flags & kTargetFlag10000) {
            CPedMotion_SetArriveRadius_00499D60(Motion(self), 0.9f);
            CPedMotion* motion = Motion(self);
            motion->runDistance = 0.95f;
            AT(float, motion, 0x54) = 1.95f;
            AT(float, Motion(self), 0x4C) = 1.05f;
            Motion(self)->departRadius = 0.95f;
            AT(float, Motion(self), 0x54) = 1.05f;
        } else {
            CPedMotion_SetArriveDistancesDefault_004269DC(Motion(self), 1);
        }

        if (HasArrived(Navigation(self))) {
            self->m_state = 2;
        }
        return;
    }

    if (Act_HasArrived(FindOwnAct(self, kActIntercept)) && HasArrived(Navigation(self))) {
        self->m_state = 2;
    }
    if (TargetInfo(self)->distance < 5.0f) {
        CAutoPed* target = self->m_pPed->target;
        CCombat_t_SetTargetPed_007CF840(Combat(self), target);
    }
}

// The way is blocked: goes to the last lit and free node of the path instead. With a path too short for
// that it counts as arrived when near enough, or else tries again in a second.
// @fn 0x004781D0 void(ecx)
extern "C" void CPedActGoto_FindAlternateNode_004781D0(CPedActGoto* self)
{
    if (self->m_targetType == kNavPointNode) {
        // A hunter going to the node the player is at keeps to it.
        void* node = self->m_targetPtr;
        if (HasClass(self->m_pPed, kClassHunter) &&
            ((void*)CAutoPed_GetCurrentNavNode_0051D480(g_Player_00789490) == node ||
             ((CNavigation*)g_Player_00789490->navigation)->occupiedNode == node)) {
            return;
        }
    }

    CNavTactics* navigation = Navigation(self);
    CGraphPath* path = &AT(CGraphPath, navigation, 0x2AC);
    PtrList_t* pathNodes = &AT(PtrList_t, path, 0x4);
    self->m_pNode = nullptr;

    if (pathNodes->count > 2) {
        pathNodes->cursor = pathNodes->tail;
        CGraphPath_StepBackward_007A99E0(path);
        void* node = pathNodes->cursor ? AT(void*, pathNodes->cursor, 0) : nullptr;
        while (node) {
            Navigation(self);  // the result is not used
            if (!CNavigation_IsNodeInPath_00476DB0(&g_OccupiedNavNodes_006EAF1C, node) &&
                !GraphNode_t_IsDark_0041A3D0((GraphNode_t*)node)) {
                self->m_pNode = (CNavNode*)node;
                break;
            }
            CGraphPath_StepBackward_007A99E0(path);
            node = CGraphPath_GetCurrentNode_004378C0(path);
        }
        if (self->m_pNode) {
            CNavPoint_SetNode_0049D120(TargetPoint(self), (word_t)self->m_pNode);
            CNavPoint_SetNode_0049D120(SecondaryPoint(self), (word_t)self->m_pNode);
            self->m_state = 7;
            Act_Restart(self);
        }
        return;
    }

    CPedAct* act = FindOwnAct(self, kActGoto);
    if ((LeadsSquad(self) && IsWithinDistanceOfTarget(Navigation(self), 3.0f)) ||
        (Act_HasArrived(act) && IsWithinDistanceOfTarget(Navigation(self), 3.0f))) {
        StopMoving(Navigation(self));
        const CNavPoint* reached = &Navigation(self)->targetPoint;
        self->m_secondaryPos.x = reached->m_pos.x;
        self->m_secondaryPos.y = reached->m_pos.y;
        self->m_secondaryPos.z = reached->m_pos.z;
        self->m_secondaryType = reached->type;
        self->m_secondaryPtr = reached->reference;
        self->m_state = 2;
        return;
    }
    self->m_state = 7;
    Act_Restart(self);
    CNavigation_DelayRepath_0049AEF0(Navigation(self), 1.0f);
}
