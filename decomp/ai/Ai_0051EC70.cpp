// The per-frame update of the peds the AI steers (CAutoPed): movement and combat inputs, moving a
// ped to a new position, and the turns in which hunters attack. Also the hunter's settings, its
// render light, and linking an environmental execution to its object.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CMobileNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedActMeleeCombat.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CSenses.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"

enum { GAME_STATE_PLAYING = 1 };

// CAutoPed::actState and CPedAct::m_type
enum {
    ACT_14 = 0x14,  // which act this is is not known
    ACT_MELEE_COMBAT = 0x1A,
    ACT_DEAD = 0x1B,
};

// CAutoPed::autoPedFlags
enum {
    AUTOPED_FLAG_1 = 0x1,
    AUTOPED_FLAG_2 = 0x2,  // the AI runs when 1 and 2 are both set
    AUTOPED_HAS_TARGET_POSITION = 0x4,
    AUTOPED_SCRIPTED = 0x8,
    AUTOPED_FLAG_10 = 0x10,
    AUTOPED_FLAG_40 = 0x40,  // the full AI update runs while it is set
    AUTOPED_FLAG_400 = 0x400,  // always run
    AUTOPED_KEEP_FLAG_10 = 0x1000,
    AUTOPED_POSITION_MOVED = 0x2000,
};

enum {
    CLASS_PLAYER = 0x20F,
    CLASS_HUNTER_MASK = 0x1F,
    CLASS_WEAPON = 0x3001,
};
enum { ENTITY_REMOVED_FLAGS = 0x6 };          // CEntity::flags
enum { PED_FLAG_400 = 0x400, PED_FLAG_4000 = 0x4000, PED_FLAG_1000000 = 0x1000000, PED_FLAG_4000000 = 0x4000000 };
enum { NAVPOINT_NONE = 6 };                   // CNavPoint::type
enum { MOVE_STAND = 0, MOVE_WALK = 1, MOVE_RUN = 2 };  // CPed::moveMode

// CPedBodyAnim_t states
enum {
    BT_REACT = 0x11,
    BT_WALL_TRANSITION = 0x31,
    BT_WALL_FIRE = 0x37,
};

// Collectable types
enum {
    CT_TORCH = 0x06,
    CT_KNIFE = 0x12,
    CT_PIPE = 0x17,
    CT_CLEAVER = 0x18,
    CT_CROWBAR = 0x1A,
    CT_SICKLE = 0x1B,
    CT_NIGHTSTICK = 0x1C,
    CT_AXE = 0x1E,
    CT_ICEPICK = 0x1F,
    CT_MACHETE = 0x20,
    CT_SMALL_BAT = 0x21,
    CT_PLIERS = 0x22,
    CT_BASEBALL_BAT = 0x23,
    CT_W_BASEBALL_BAT = 0x24,
    CT_FIRE_AXE = 0x25,
    CT_BASEBALL_BAT_BLADES = 0x27,
    CT_6SHOOTER = 0x28,
    CT_GLOCK = 0x29,
    CT_UZI = 0x2C,
    CT_UZI_TORCH = 0x2D,
    CT_SHOTGUN = 0x2E,
    CT_SHOTGUN_TORCH = 0x2F,
    CT_DESERT_EAGLE = 0x30,
    CT_COLT_COMMANDO = 0x31,
    CT_SNIPER_RIFLE = 0x32,
    CT_TRANQ_RIFLE = 0x33,
    CT_SAWNOFF = 0x34,
    CT_CHAINSAW = 0x5A,
    CT_NAILGUN = 0x5B,
    CT_5F = 0x5F,  // name unknown
    CT_SYRINGE = 0x71,
    CT_SHOVEL = 0x72,
    CT_SLEDGEHAMMER = 0x73,
    CT_STUNPROD = 0x74,
    CT_PEN = 0x75,
    CT_ACID_BOTTLE = 0x76,
    CT_1H_FIREARM = 0x77,
    CT_2H_FIREARM = 0x78,
    CT_CUT_THROAT_RAZOR = 0x79,
    CT_BLOWTORCH = 0x7A,
    CT_MACE = 0x7B,
    CT_HEDGE_TRIMMER = 0x7C,
    CT_METAL_HOOK = 0x7D,
    CT_CIRCULAR_SAW = 0x7E,
    CT_FLAREGUN = 0x7F,
    CT_CROSSBOW = 0x83,
    CT_NEWSPAPER = 0x86,
    CT_MILKBOTTLE = 0x87,
    CT_DILDO = 0x88,
    CT_KATANA = 0x89,
    CT_HACKSAW = 0x8A,
};

// Whose attack the combat turn is waiting for (g_CombatTurnStage).
enum {
    TURN_STAGE_START = 0,
    TURN_STAGE_NEXT_HUNTER = 1,
    TURN_STAGE_AIM = 2,
    TURN_STAGE_FINISH = 3,
};

extern "C" {
extern uint8_t vt_CMobileNavPoint_0065939C[];
extern uint8_t vt_CNavPoint_0063E214[];

extern int32_t g_GameState_006D3834;
extern int32_t g_CutsceneRunning_0078D584;
extern int32_t g_Paused_0078949C;
extern int32_t g_InputEnabled_006B17C4;
extern uint8_t g_ButtonsPrevious_0076BE98;
extern uint8_t g_ButtonsDown_0076BE8C;
extern LinkedListNode_t* g_PedList_00758838;
extern LinkedListNode_t* g_PedListCursor_00758840;
extern LinkedListNode_t* g_WorldEntityList_007575F0;
extern PtrList_t g_Hunters_00758834;
extern PtrList_t g_GunCombatPeds_006EAE20;
extern PtrList_t g_MeleePeds_006EAE70;
extern CHunter* g_TurnShooter_00758820;           // hunter whose turn it is to attack
extern uint32_t g_CombatTurnInterval_00758844;    // updates between two turns
extern uint32_t g_CombatTurnCounter_00758848;     // updates since the last turn
extern int32_t g_CombatTurnStage_0069C954;
extern float g_HitsTakenMemoryTime_0069C3CC;      // seconds
extern float g_HitsDealtMemoryTime_0069C44C;      // seconds
extern const Vec4 g_AxisY_006B3228;
extern Camera_t* g_Camera_00789488;
extern Light_t* g_EntityLight_00788BEC;
extern uint8_t g_AiIdentifierManager_006E5968[];
extern uint8_t g_AiSoundManager_006E4B28[];

void Vec3_Sub_0060D830(Vec3* out, const Vec3* a, const Vec3* b);
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
void Vec3_Cross_0060D910(Vec3* out, const Vec3* a, const Vec3* b);
float Vec3_Length_0060DA40(const Vec3* v);
int32_t Vec3IsZero_0041A300(const Vec3* self);
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec3* axis, float angle);
float RandomFloatInRange_0057DC70(float min, float max);
float GetGameTimeSeconds_00414DA0();
int32_t Sphere_TestSphere_004D8540(const ColSphere_t* a, const ColSphere_t* b);
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void PtrList_t_Clear_00605A80(PtrList_t* self);
void LinkedList_t_Remove_004EBA80(LinkedList_t* self, LinkedListNode_t* node);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void Frame_t_MarkDirty_005C0820(Frame_t* self);
Matrix* GetScreenMatrix_004E2940(Camera_t* self, Matrix* out);

GraphNode_t* Graph_FindNearestNode_00419B70(const void* position);
word_t GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
char* Graph_GetNodeName_007A9DC0(GraphNode_t* node);

CMobileNavPoint* CMobileNavPoint_CMobileNavPoint_0049D2B0(CMobileNavPoint* self, CAutoPed* ped);
void CMobileNavPoint_SetPedAndVelocity_0049D300(CMobileNavPoint* self, CAutoPed* ped);
void CNavigation_ComputePathLength_0049B3F0(CNavigation* self);
word_t CNavTactics_Update_0049D690(CNavTactics* self, CNavPoint* position);

int32_t CPedMotion_IsRunning_004755C0(CPedMotion* self);
int32_t CPedMotion_IsWalkRequested_00475600(CPedMotion* self);
int32_t CPedMotion_IsStopped_004755E0(CPedMotion* self);

int32_t CCombat_t_IsFiringFromCover_0045BC90(CCombat_t* self);
int32_t CCombat_t_HasGun_00496070(CCombat_t* self);
word_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self);
void CCombat_t_SetTargetPosition_00496B00(CCombat_t* self, Vec3* position);
void CCombat_t_SetTargetPed_007CF840(CCombat_t* self, CAutoPed* target);
void CCombat_t_Update_00497AF0(CCombat_t* self);
Vec4* CCombat_t_GetTargetPosition_0051C640(CCombat_t* self);
void CCombat_t_ClearTarget_00494860(CCombat_t* self);
int32_t PedCondition_t_IsTimedStateActive_00474020(PedCondition_t* self);
int32_t CPedPerception_t_Update_007D0C10(CPedPerception_t* self);
void CPedSpace_Update_004A5FB0(CPedSpace* self);
void CVision_t_SetLookPoint_0051DBA0(CVision_t* self, const Vec4* point);
word_t cAI_IdentifierManager_t_GetAiEntity_0042C190(void* self, CAutoPed* ped);

int32_t CPedBodyAnim_t_IsStandingState_004034F6(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsState9To12_0043E1F0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsExecuteDeath_0048BEC0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsExecuteDamage_007CD8D0(CPedBodyAnim_t* self);
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
int32_t CPedTorsoAnim_t_StartHold_00491F50(CPedTorsoAnim_t* self);
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t force);

void CEntity_LoadSettings_004E1A70(CEntity* self, CInstanceData_t* settings);
bool CInstanceData_t_GetInt_00586DE0(CInstanceData_t* self, const char* name, int32_t* value);
bool CInstanceData_t_GetBool_00586D50(CInstanceData_t* self, const char* name, bool* value);
void CCharacter_UpdateLighting_004F67B0(CCharacter* self);
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
word_t CWeapon_GetClass_00603490(CWeapon* self);
void CAmmoWeapon_SetTotalAmmo_006037C0(CAmmoWeapon* self, uint32_t ammo);
void CheckAutoSetupHunter_0043ABA3(void* hunter, word_t unused);

void CPed_Process_0050BEE0(CPed* self);
void CPed_SetPedState_004F84F0(CPed* self, word_t state);
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
void CPed_SetPosition_00506AE0(CPed* self, const Vec4* position, int32_t resetPhysics);
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
void CPed_UpdateTorsoState_004FE130(CPed* self);
void CPed_ClearInputs_0051C5B0(CPed* self);
void CPed_StartPushback_004F93E0(CPed* self, word_t direction, float speed, float time);
int32_t CPed_AddCollectable_0050C630(CPed* self, int32_t type, int32_t createIfMissing);

word_t CAutoPed_GetAction4C8_0051D840(CAutoPed* self);
void CAutoPed_ClearAction4C8_0051D830(CAutoPed* self);
void CAutoPed_ClearAction4E4_0051D7C0(CAutoPed* self);
void CAutoPed_ClearAction4E8_0051D7F0(CAutoPed* self);
void CAutoPed_ClearAction4F8_0051D750(CAutoPed* self);
word_t CAutoPed_GetAction538_0051D7A0(CAutoPed* self);
void CAutoPed_SetAction538_0051D780(CAutoPed* self);
void CAutoPed_ClearAction538_0051D790(CAutoPed* self);
void CAutoPed_SetAction544_0051D6D0(CAutoPed* self);
void CAutoPed_ClearAction544_0051D6E0(CAutoPed* self);
int32_t CAutoPed_IsActFinished_0051D300(CAutoPed* self);
int32_t CAutoPed_HasActiveAct_0051E770(CAutoPed* self, int32_t type);
int32_t CAutoPed_StopAct_0051CD20(CAutoPed* self);
void CAutoPed_SetTarget_0051EC10(CAutoPed* self, CAutoPed* target);
int32_t CAutoPed_CanActInState_0051DDD0(CAutoPed* self);
int32_t CAutoPed_CanFireNow_0051C6A0(CAutoPed* self);
void CAutoPed_UpdateRunStopAnim_0051E240(CAutoPed* self, float turn);
void CAutoPed_UpdateTurnInput_0051DF30(CAutoPed* self);
void CAutoPed_UpdateAimInput_0051DE30(CAutoPed* self);
void CAutoPed_UpdateAimPitch_0051C790(CAutoPed* self);
void CAutoPed_UpdateCombatInputs_0051DC60(CAutoPed* self);
void CAutoPed_UpdateLookAtTarget_0051C940(CAutoPed* self);
void CAutoPed_UpdateTargetNavPoint_0051E450(CAutoPed* self);
void CAutoPed_ReacquireNodeIfFar_0051E580(CAutoPed* self);
word_t CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
word_t CAutoPed_GetActGunCoverCombat_0051D410(CAutoPed* self);
word_t CAutoPed_GetMeleeCombatAct_0051D3F0(CAutoPed* self);
int32_t CAutoPed_SetHeldSlotParam_00520650(CAutoPed* self, uint32_t variant);

void CPedActGunCoverCombat_ExpireAttackTokens_00480A10();
int32_t CanTakeCombatTurn_00521840(CHunter* hunter);
int32_t CHunter_TryGunCoverShot_005207A0(CHunter* hunter);
int32_t UpdateShooterAim_00521A60(CHunter* hunter);
word_t ReturnZero_004E08D0();

cAI_SoundManager_t* cAI_SoundManager_t_Construct_00429E70(cAI_SoundManager_t* self);
void StaticDtorAiSoundManager_00635860();
}
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D910 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0041A300 eax(ecx)
// @abi 0x00403418 void(ecx,s0,s1)
// @abi 0x0057F6A0 void(ecx,s0,s1)
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x00414DA0 st0()
// @abi 0x004D8540 eax(s0,s1)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005C0820 void(ecx)
// @abi 0x004E2940 eax(ecx,s0)
// @abi 0x00419B70 eax(s0)
// @abi 0x0041A380 eax(ecx,s0)
// @abi 0x007A9DC0 eax(s0)
// @abi 0x0049D2B0 eax(ecx,s0)
// @abi 0x0049D300 void(ecx,s0)
// @abi 0x0049B3F0 void(ecx)
// @abi 0x0049D690 eax(ecx,s0)
// @abi 0x004755C0 eax(ecx)
// @abi 0x00475600 eax(ecx)
// @abi 0x004755E0 eax(ecx)
// @abi 0x0045BC90 eax(ecx)
// @abi 0x00496070 eax(ecx)
// @abi 0x00496050 eax(ecx)
// @abi 0x00496B00 void(ecx,s0)
// @abi 0x007CF840 void(ecx,s0)
// @abi 0x00497AF0 void(ecx)
// @abi 0x0051C640 eax(ecx)
// @abi 0x00494860 void(ecx)
// @abi 0x00474020 eax(ecx)
// @abi 0x007D0C10 eax(ecx)
// @abi 0x004A5FB0 void(ecx)
// @abi 0x0051DBA0 void(ecx,s0)
// @abi 0x0042C190 eax(ecx,s0)
// @abi 0x004034F6 eax(ecx)
// @abi 0x0043E1F0 eax(ecx)
// @abi 0x0048BEC0 eax(ecx)
// @abi 0x007CD8D0 eax(ecx)
// @abi 0x0041F300 eax(ecx,s0)
// @abi 0x00491F50 eax(ecx)
// @abi 0x004930C0 void(ecx,s0)
// @abi 0x004E1A70 void(ecx,s0)
// @abi 0x00586DE0 al(ecx,s0,s1)
// @abi 0x00586D50 al(ecx,s0,s1)
// @abi 0x004F67B0 void(ecx)
// @abi 0x00421A6F eax(ecx)
// @abi 0x00603490 eax(ecx)
// @abi 0x006037C0 void(ecx,s0)
// @abi 0x0043ABA3 void(s0,s1)
// @abi 0x0050BEE0 void(ecx)
// @abi 0x004F84F0 void(ecx,s0)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x00506AE0 void(ecx,s0,s1)
// @abi 0x00503280 void(ecx,s0)
// @abi 0x004FE130 void(ecx)
// @abi 0x0051C5B0 void(ecx)
// @abi 0x004F93E0 void(ecx,s0,s1,s2)
// @abi 0x0050C630 eax(ecx,s0,s1)
// @abi 0x0051D840 eax(ecx)
// @abi 0x0051D830 void(ecx)
// @abi 0x0051D7C0 void(ecx)
// @abi 0x0051D7F0 void(ecx)
// @abi 0x0051D750 void(ecx)
// @abi 0x0051D7A0 eax(ecx)
// @abi 0x0051D780 void(ecx)
// @abi 0x0051D790 void(ecx)
// @abi 0x0051D6D0 void(ecx)
// @abi 0x0051D6E0 void(ecx)
// @abi 0x0051D300 eax(ecx)
// @abi 0x0051E770 eax(ecx,s0)
// @abi 0x0051CD20 eax(ecx)
// @abi 0x0051EC10 void(ecx,s0)
// @abi 0x0051DDD0 eax(ecx)
// @abi 0x0051C6A0 eax(ecx)
// @abi 0x0051E240 void(ecx,s0)
// @abi 0x0051DF30 void(ecx)
// @abi 0x0051DE30 void(ecx)
// @abi 0x0051C790 void(ecx)
// @abi 0x0051DC60 void(ecx)
// @abi 0x0051C940 void(ecx)
// @abi 0x0051E450 void(ecx)
// @abi 0x0051E580 void(ecx)
// @abi 0x0051D480 eax(ecx)
// @abi 0x0051D410 eax(ecx)
// @abi 0x0051D3F0 eax(ecx)
// @abi 0x00520650 eax(ecx,s0)
// @abi 0x00480A10 void()
// @abi 0x00521840 eax(s0)
// @abi 0x005207A0 eax(s0)
// @abi 0x00521A60 eax(s0)
// @abi 0x004E08D0 eax()
// @abi 0x00429E70 eax(ecx)
// @abi 0x00635860 void()

// ---- Helpers ----

static inline CCombat_t* Combat(CAutoPed* ped) { return (CCombat_t*)ped->m_pAim; }
static inline PedCondition_t* Condition(CAutoPed* ped) { return (PedCondition_t*)ped->aiTimers; }
static inline CPedPerception_t* Perception(CAutoPed* ped) { return (CPedPerception_t*)ped->perception; }
static inline CNavTactics* Navigation(CAutoPed* ped) { return (CNavTactics*)ped->navigation; }
static inline Vec3* AsVec3(Vec4* v) { return (Vec3*)v; }

// The root frame of the entity's model.
static inline Frame_t* RootFrame(void* entity) { return *(Frame_t**)((CEntity*)entity)->clump; }

static inline Vec4* FramePosition(Frame_t* frame) { return (Vec4*)frame->local.m[3]; }

static inline bool IsPlayer(CPed* ped) { return (ped->classFlags & CLASS_PLAYER) == CLASS_PLAYER; }

static inline bool IsHunter(CPed* ped) { return (ped->classFlags & CLASS_HUNTER_MASK) == CLASS_HUNTER_MASK; }

static inline bool IsWallState(int32_t bodyState)
{
    return bodyState >= BT_WALL_TRANSITION && bodyState <= BT_WALL_FIRE;
}

// The embedded target of the combat object, null without a target.
static inline void* CombatTarget(CCombat_t* combat)
{
    return combat->hasTarget ? &AT(uint8_t, combat, 0x4) : nullptr;
}

static inline void SetMoveMode(CPed* ped, int32_t mode)
{
    ped->prevMoveMode = ped->moveMode;
    ped->moveMode = mode;
}

static inline bool IsTiny(float value) { return __builtin_fabsf(value) <= 1e-05f; }

static void NormaliseUnlessTiny(Vec4* v)
{
    if (!(IsTiny(v->x) && IsTiny(v->y) && IsTiny(v->z))) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(AsVec3(v)));
        Vec3_Scale_0060D860(AsVec3(v), AsVec3(v), scale);
    }
}

static inline void ClearMobileNavPoint(CMobileNavPoint* point)
{
    point->vtable = (void**)vt_CMobileNavPoint_0065939C;
    point->m_pos = {0.0f, 0.0f, 0.0f};
    point->posW = 0.0f;
    point->type = NAVPOINT_NONE;
    point->reference = nullptr;
    point->velocity = {0.0f, 0.0f, 0.0f};
    point->velocityW = 0.0f;
}

// Makes the navigation forget its node and look at the ped's new place.
static inline void RestartNavigation(CAutoPed* ped, CMobileNavPoint* place)
{
    CNavTactics* navigation = Navigation(ped);
    navigation->m_pCurrentNode = nullptr;
    CNavigation_ComputePathLength_0049B3F0(navigation);
    CNavTactics_Update_0049D690(navigation, place);
}

// The next ped of the global list, null at its end. Uses the list's shared cursor.
static inline CAutoPed* NextPed()
{
    LinkedListNode_t* node = g_PedListCursor_00758840;
    if (!node) {
        return nullptr;
    }
    CAutoPed* ped = (CAutoPed*)node->data;
    g_PedListCursor_00758840 = node->next;
    return ped;
}

// ---- Inputs of an AI ped ----

// Whether the ped holds itself ready for a fight (ped state 2) instead of standing normally
// (ped state 1), unless its motion forbids it.
static inline bool IsCombatReady(CAutoPed* self)
{
    if (self->motion->fieldA4 != 0) {
        return false;
    }
    return self->motion->fieldA0 != 0 || PedCondition_t_IsTimedStateActive_00474020(Condition(self)) ||
           CombatTarget(Combat(self)) || CCombat_t_IsFiringFromCover_0045BC90(Combat(self));
}

// Turns what the AI's motion wants (speed, crouching) into the ped's movement input and ped state.
// @fn 0x0051EC70 void(ecx)
extern "C" void CAutoPed_UpdateMoveInput_0051EC70(CAutoPed* self)
{
    if (CAutoPed_GetAction4C8_0051D840(self)) {
        return;
    }

    // Crouch state 2 leaves the choice to m_crouch.
    int32_t crouch = self->motion->crouchState;
    if (crouch == 2) {
        crouch = self->motion->m_crouch;
    }
    if (crouch == 1) {
        CAutoPed_SetAction538_0051D780(self);
    } else {
        CAutoPed_ClearAction538_0051D790(self);
    }

    bool moving = self->motion->m_speed_34 != 0.0f && AT(int32_t, Combat(self), 0xB8) == 0 &&
                  AT(int32_t, self->collisionObject, 0x2C) == 0;
    if (moving) {
        CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);
        self->moveX = AT(float, self->motion, 0x70);
        self->moveY = AT(float, self->motion, 0x74);
        if ((self->autoPedFlags & AUTOPED_FLAG_400) == 0 && !CPedMotion_IsRunning_004755C0(self->motion)) {
            SetMoveMode(self, MOVE_WALK);
        } else {
            SetMoveMode(self, MOVE_RUN);
        }
        if (IsPlayer(self)) {
            return;
        }

        if ((self->actState == ACT_14 || CPedMotion_IsWalkRequested_00475600(self->motion)) &&
            CCombat_t_IsFiringFromCover_0045BC90(Combat(self)) && CCombat_t_HasGun_00496070(Combat(self))) {
            CPed_SetPedState_004F84F0(self, 8);
        } else if (CAutoPed_GetAction538_0051D7A0(self)) {
            CPed_SetPedState_004F84F0(self, 3);
        } else if (IsCombatReady(self)) {
            CPed_SetPedState_004F84F0(self, 2);
        } else {
            CPed_SetPedState_004F84F0(self, 1);
        }
        return;
    }

    if (CAutoPed_IsActFinished_0051D300(self) && self->scriptedAnimCallback && !self->target) {
        CallC<void>(self->scriptedAnimCallback, self);
        if ((self->autoPedFlags & AUTOPED_KEEP_FLAG_10) == 0) {
            self->autoPedFlags &= ~AUTOPED_FLAG_10;
        }
        if (!CPedBodyAnim_t_IsStandingState_004034F6(self->m_pBodyAnim)) {
            CPedTorsoAnim_t_RequestDefault_0041F300(self->m_pTorsoAnim, 0);
        }
        return;
    }

    self->moveX = 0.0f;
    self->moveY = 0.0f;
    if (IsPlayer(self)) {
        return;
    }
    SetMoveMode(self, MOVE_STAND);
    if (CCombat_t_HasGun_00496070(Combat(self)) && CombatTarget(Combat(self))) {
        CPed_SetPedState_004F84F0(self, 8);
    } else if (CAutoPed_GetAction538_0051D7A0(self)) {
        CPed_SetPedState_004F84F0(self, 3);
    } else if (IsCombatReady(self)) {
        CPed_SetPedState_004F84F0(self, 2);
    } else {
        CPed_SetPedState_004F84F0(self, 1);
    }
    CAutoPed_UpdateRunStopAnim_0051E240(self, self->motion->turnAngle);
}

// True when the body's current animation has played to its end.
static inline bool IsBodyAnimFinished(CPedBodyAnim_t* bodyAnim)
{
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)bodyAnim->m_pCurAnim;
    return ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime <= anim->currentTime;
}

static inline void LeaveWall(CAutoPed* self)
{
    CAutoPed_ClearAction4C8_0051D830(self);
    self->moveY = 0.0f;
}

// The inputs of a ped in melee combat that stands at a wall: aim round the corner, or leave it.
static void UpdateWallMeleeInputs(CAutoPed* self)
{
    CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);
    CAutoPed_ClearAction538_0051D790(self);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_1000000, 0);
    AT(int32_t, Combat(self), 0x1E4) = 0;

    // The original also accepts the wall fire state here once its animation has finished, but that
    // state is already in the range, so the test never matters.
    int32_t bodyState = self->m_pBodyAnim->currentState;
    if (bodyState > BT_WALL_TRANSITION && bodyState <= BT_WALL_FIRE) {
        CCombat_t* combat = Combat(self);
        if (!CCombat_t_HasMeleeWeapon_00496050(combat) && combat->weaponDrawn) {
            if (self->m_pBodyAnim->currentState == BT_WALL_FIRE && IsBodyAnimFinished(self->m_pBodyAnim)) {
                CAutoPed_UpdateTurnInput_0051DF30(self);
                CAutoPed_UpdateAimInput_0051DE30(self);
                CAutoPed_UpdateAimPitch_0051C790(self);
            }
            CAutoPed_SetAction544_0051D6D0(self);
        } else {
            float& wallAngle = AT(float, self, 0x3A8);
            if (wallAngle == 0.0f) {
                float angle = Perception(self)->targetInfo.angleFromTarget;
                wallAngle = angle;
                if (angle < -180.0f) {
                    wallAngle = (float)(angle + 360.0);
                }
            }
            CAutoPed_ClearAction544_0051D6E0(self);
        }
    }

    if (!CAutoPed_GetAction4C8_0051D840(self) && self->moveY != -1.0f) {
        return;
    }
    CAutoPed_ClearAction544_0051D6E0(self);
    if (!(IsWallState(self->m_pBodyAnim->requestedState) && IsWallState(self->m_pBodyAnim->currentState))) {
        LeaveWall(self);
    }
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
}

// Sets the movement, turn and aim inputs of an AI ped for this frame.
// @fn 0x0051F860 void(ecx)
extern "C" void CAutoPed_UpdateControls_0051F860(CAutoPed* self)
{
    if (CAutoPed_HasActiveAct_0051E770(self, ACT_MELEE_COMBAT) &&
        (IsWallState(self->m_pBodyAnim->currentState) || self->m_pBodyAnim->requestedState == BT_WALL_TRANSITION)) {
        UpdateWallMeleeInputs(self);
        return;
    }

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (IsWallState(bodyAnim->currentState)) {
        if (IsWallState(bodyAnim->requestedState)) {
            // Step back from the wall.
            CAutoPed_ClearAction544_0051D6E0(self);
            self->moveY = -1.0f;
            CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
        } else {
            LeaveWall(self);
        }
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
        return;
    }

    if ((self->autoPedFlags & AUTOPED_SCRIPTED) == 0) {
        CAutoPed_UpdateMoveInput_0051EC70(self);
        CAutoPed_UpdateTurnInput_0051DF30(self);
    } else {
        bool mayTurn;
        if (self->target) {
            mayTurn = __builtin_fabsf(Perception(self)->targetInfo.angleFromTarget) < 90.0f ||
                      bodyAnim->currentState != BT_REACT;
        } else {
            mayTurn = CombatTarget(Combat(self)) != nullptr;
        }
        if (mayTurn) {
            CAutoPed_UpdateTurnInput_0051DF30(self);
        } else {
            self->turnAnimSpeed = 0.0f;
            AT(float, self, 0x4BC) = 0.0f;
        }
    }

    if ((self->autoPedFlags & AUTOPED_FLAG_10) == 0) {
        CAutoPed_UpdateAimInput_0051DE30(self);
        CAutoPed_UpdateAimPitch_0051C790(self);
        return;
    }
    CPed_ClearInputs_0051C5B0(self);
    if ((self->autoPedFlags & AUTOPED_SCRIPTED) != 0) {
        CPedTorsoAnim_t_RequestDefault_0041F300(self->m_pTorsoAnim, 0);
    }
    CPed_SetCombatStanceTimer_00503280(self, 0);
    if (CombatTarget(Combat(self))) {
        CAutoPed_UpdateAimPitch_0051C790(self);
    }
}

// ---- The update ----

// Picks this frame's torso animation of an AI ped.
static void UpdateTorso(CAutoPed* self)
{
    if (AT(int32_t, Combat(self), 0x1E4) != 0) {
        CPed_UpdateTorsoState_004FE130(self);
        return;
    }

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    bool useDefault = CPedBodyAnim_t_IsExecuteDeath_0048BEC0(bodyAnim) || CPedBodyAnim_t_IsExecuteDamage_007CD8D0(bodyAnim);
    if (!useDefault && self->scriptedAnimCallback) {
        bodyAnim = self->m_pBodyAnim;
        if ((!CPedBodyAnim_t_IsStandingState_004034F6(bodyAnim) || CPedBodyAnim_t_IsState9To12_0043E1F0(bodyAnim)) &&
            !self->target) {
            CPedMotion* motion = self->motion;
            useDefault = CPedMotion_IsStopped_004755E0(motion) && __builtin_fabsf(motion->turnAngle) < 10.0f &&
                         (Perception(self)->bodyFlags & 4) == 0;
        }
    }

    if (useDefault) {
        CPedTorsoAnim_t_RequestDefault_0041F300(self->m_pTorsoAnim, 0);
    } else if (CAutoPed_CanFireNow_0051C6A0(self)) {
        CPedTorsoAnim_t_StartHold_00491F50(self->m_pTorsoAnim);
        CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
    } else {
        CPed_UpdateTorsoState_004FE130(self);
    }
}

// Lets the alert level fade by 2 per update.
static inline void LowerAlertLevel(CAutoPed* self)
{
    if (self->alertLevel != 0) {
        self->alertLevel = self->alertLevel <= 2 ? 0 : self->alertLevel - 2;
    }
}

// The update of an AI ped while its AI is off or it is incapacitated: it only perceives.
static void UpdateWithoutAi(CAutoPed* self)
{
    if (self->actState == ACT_DEAD) {
        return;
    }
    CPedPerception_t_Update_007D0C10(Perception(self));
    if ((self->autoPedFlags & AUTOPED_FLAG_40) == 0 && (self->autoPedFlags & AUTOPED_FLAG_2) != 0) {
        CAutoPed_StopAct_0051CD20(self);
        self->moveX = 0.0f;
        self->moveY = 0.0f;
        SetMoveMode(self, MOVE_STAND);
    }
}

// The main update of every ped the AI steers.
// @fn 0x0051FBB0 void(ecx)
extern "C" void CAutoPed_Update_0051FBB0(CAutoPed* self)
{
    if (g_GameState_006D3834 != GAME_STATE_PLAYING) {
        CCharacter_UpdateLighting_004F67B0(self);
        CPedSpace_Update_004A5FB0(self->pedSpace);
        return;
    }

    // CAutoPed's own last attacker; CPed has another field of this name.
    CEntity* attacker = (CEntity*)self->lastAttacker;
    if (attacker && (attacker->flags & ENTITY_REMOVED_FLAGS) != 0) {
        self->lastAttacker = nullptr;
    }
    if ((self->pedFlags & PED_FLAG_4000000) != 0) {
        CPed_Process_0050BEE0(self);
        return;
    }
    if (self->health <= 0.0f && (!self->physics || AT(uint8_t, self->physics, 0x94) == 0)) {
        CallThis<void>(VFUNC(self, 0x58), self, (int32_t)0);
    }
    if (self->target && (self->target->flags & ENTITY_REMOVED_FLAGS) != 0) {
        CAutoPed_StopAct_0051CD20(self);
        CAutoPed_SetTarget_0051EC10(self, nullptr);
    }

    CAutoPed_UpdateLookAtTarget_0051C940(self);
    CPed_Process_0050BEE0(self);
    if (!Vec3IsZero_0041A300((Vec3*)self->moveVelocity)) {
        // Remember the last velocity that was not zero.
        for (int i = 0; i < 4; i++) {
            (&AT(float, self, 0xFF8))[i] = self->moveVelocity[i];
        }
    }

    if ((self->autoPedFlags & AUTOPED_FLAG_40) == 0) {
        UpdateWithoutAi(self);
        return;
    }
    if (self->actState == ACT_DEAD) {
        return;
    }
    if ((Perception(self)->bodyFlags & 0x400000) != 0) {
        UpdateWithoutAi(self);
        return;
    }

    Condition(self)->stamina = Condition(self)->maxRunTime;
    CAutoPed_UpdateTargetNavPoint_0051E450(self);
    CPedPerception_t_Update_007D0C10(Perception(self));
    if (IsHunter(self)) {
        CAutoPed_ClearAction4C8_0051D830(self);
    }
    CallThis<void>(VFUNC(self->actController, 0x4), self->actController);
    CMobileNavPoint place;
    CMobileNavPoint_CMobileNavPoint_0049D2B0(&place, self);
    CNavTactics_Update_0049D690(Navigation(self), &place);
    CPedSpace_Update_004A5FB0(self->pedSpace);

    if ((self->autoPedFlags & AUTOPED_FLAG_2) != 0 && (self->autoPedFlags & AUTOPED_FLAG_1) != 0) {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_4000, 1);
        if (!self->target && (self->autoPedFlags & AUTOPED_HAS_TARGET_POSITION) != 0) {
            CCombat_t_SetTargetPosition_00496B00(Combat(self), &AT(Vec3, self, 0xF68));
        } else if (CAutoPed_CanActInState_0051DDD0(self)) {
            CCombat_t_SetTargetPed_007CF840(Combat(self), self->target);
        }
        CCombat_t_Update_00497AF0(Combat(self));

        CPedMotion* motion = self->motion;
        void* updateMotion = VFUNC(motion, 0xC);
        CallThis<void>(updateMotion, motion, CCombat_t_GetTargetPosition_0051C640(Combat(self)));
        if (IsHunter(self)) {
            const Vec4* lookPoint = (const Vec4*)CombatTarget(Combat(self));
            CSenses* senses = (CSenses*)CallThis<word_t>(VFUNC(self, 0x5C), self);
            CVision_t_SetLookPoint_0051DBA0((CVision_t*)senses->vision, lookPoint);
        }
        CAutoPed_UpdateControls_0051F860(self);
        CCombat_t_ClearTarget_00494860(Combat(self));
        AT(int32_t, Navigation(self), 0x448) = 0;
        CAutoPed_UpdateCombatInputs_0051DC60(self);
    }

    // Hunters stop attacking during a cutscene.
    if (g_CutsceneRunning_0078D584 != 0 && IsHunter(self)) {
        word_t aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(g_AiIdentifierManager_006E5968, self);
        if (aiEntity && AT(int32_t, (void*)aiEntity, 0xE8) == 0) {
            if (self->m_pTorsoAnim->m_requestedState == 3) {
                CPedTorsoAnim_t_StartHold_00491F50(self->m_pTorsoAnim);
            }
            CAutoPed_ClearAction4E4_0051D7C0(self);
            CAutoPed_ClearAction4E8_0051D7F0(self);
            CAutoPed_ClearAction4F8_0051D750(self);
        }
    }

    if ((self->autoPedFlags & AUTOPED_FLAG_10) == 0) {
        UpdateTorso(self);
    }
    CallThis<void>(VFUNC(self, 0x208), self);

    // Hits are forgotten after a while.
    double forgetTime = (double)self->lastHitTime + g_HitsTakenMemoryTime_0069C3CC;
    if (GetGameTimeSeconds_00414DA0() > forgetTime) {
        self->timesHit = 0;
    }
    forgetTime = (double)self->lastHitDealtTime + g_HitsDealtMemoryTime_0069C44C;
    if (GetGameTimeSeconds_00414DA0() > forgetTime) {
        self->hitsDealt = 0;
    }
    CAutoPed_ReacquireNodeIfFar_0051E580(self);
    LowerAlertLevel(self);
}

// ---- Setting the position ----

// True when the sphere touches that of another living ped. Fills in the other sphere's centre.
static bool IsTouchingOtherPed(CAutoPed* self, const ColSphere_t* sphere, ColSphere_t* otherSphere)
{
    g_PedListCursor_00758840 = g_PedList_00758838;
    while (CAutoPed* other = NextPed()) {
        if (other == self || other->actState == ACT_DEAD) {
            continue;
        }
        AT(Vec4, otherSphere, 0) = *FramePosition(RootFrame(other));
        if (Sphere_TestSphere_004D8540(sphere, otherSphere)) {
            return true;
        }
    }
    return false;
}

static inline void InitPedSphere(ColSphere_t* sphere)
{
    memset(sphere, 0, sizeof(*sphere));
    sphere->radius = 0.6f;
    sphere->radiusSq = 0.36f;
}

// Moves the ped. During play, a place already taken by another ped is swapped for a free
// neighbouring navigation node (without a name), trying up to 25 times.
// @fn 0x0051FFF0 void(ecx,s0,s1)
extern "C" void CAutoPed_SetPosition_0051FFF0(CAutoPed* self, const Vec4* position, int32_t resetPhysics)
{
    Vec4 newPosition = *position;
    LinkedList_t visitedNodes = {0, nullptr, nullptr, nullptr};
    ColSphere_t sphere, otherSphere;
    InitPedSphere(&sphere);
    InitPedSphere(&otherSphere);

    if (g_GameState_006D3834 == GAME_STATE_PLAYING && g_CutsceneRunning_0078D584 == 0) {
        for (uint32_t attempt = 1;; attempt++) {
            if (attempt > 25) {
                newPosition = *position;  // give up
                break;
            }
            AT(Vec4, &sphere, 0) = newPosition;
            if (!IsTouchingOtherPed(self, &sphere, &otherSphere)) {
                break;
            }
            for (uint32_t i = 0; i < ((GraphNode_t*)CAutoPed_GetCurrentNavNode_0051D480(self))->NumConnections; i++) {
                GraphNode_t* current = (GraphNode_t*)CAutoPed_GetCurrentNavNode_0051D480(self);
                GraphNode_t* node = *(GraphNode_t**)GraphNode_t_GetConnection_0041A380(current, i);
                if (Graph_GetNodeName_007A9DC0(node) || node->Visited != 0) {
                    continue;
                }
                node->Visited = 1;
                PtrList_t_PushFront_00556F10((PtrList_t*)&visitedNodes, node);
                newPosition = AT(Vec4, node, 0);
                CPed_SetPosition_00506AE0(self, &newPosition, 1);

                CMobileNavPoint place;
                ClearMobileNavPoint(&place);
                CMobileNavPoint_SetPedAndVelocity_0049D300(&place, self);
                RestartNavigation(self, &place);
                break;
            }
            self->autoPedFlags |= AUTOPED_POSITION_MOVED;
        }
    }

    for (LinkedListNode_t* entry = visitedNodes.head; entry && entry->data; entry = entry->next) {
        ((GraphNode_t*)entry->data)->Visited = 0;
    }
    visitedNodes.iter = visitedNodes.head;
    while (visitedNodes.head) {
        LinkedList_t_Remove_004EBA80(&visitedNodes, visitedNodes.head);
    }

    CPed_SetPosition_00506AE0(self, &newPosition, resetPhysics);
    CMobileNavPoint place;
    ClearMobileNavPoint(&place);
    CMobileNavPoint_SetPedAndVelocity_0049D300(&place, self);
    self->autoPedFlags |= AUTOPED_FLAG_40;
    if (g_GameState_006D3834 == GAME_STATE_PLAYING) {
        RestartNavigation(self, &place);
    }
}

// Moves the ped and pushes away every other living ped within 0.8 of the new place.
// @fn 0x00520390 void(ecx,s0,s1)
extern "C" void CAutoPed_SetPositionPushPeds_00520390(CAutoPed* self, const Vec4* position, int32_t resetPhysics)
{
    Vec4 newPosition = *position;
    PtrList_t unusedList = {0, nullptr, nullptr, nullptr};

    CPed_SetPosition_00506AE0(self, &newPosition, resetPhysics);
    CMobileNavPoint place;
    ClearMobileNavPoint(&place);
    CMobileNavPoint_SetPedAndVelocity_0049D300(&place, self);
    self->autoPedFlags |= AUTOPED_FLAG_40;
    if (g_GameState_006D3834 == GAME_STATE_PLAYING) {
        RestartNavigation(self, &place);
    }

    g_PedListCursor_00758840 = g_PedList_00758838;
    while (CAutoPed* other = NextPed()) {
        if (other == self || other->actState == ACT_DEAD) {
            continue;
        }
        Vec4 away = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(AsVec3(&away), AsVec3(FramePosition(RootFrame(other))), AsVec3(&newPosition));
        away.y = 0.0f;
        float distance = Vec3_Length_0060DA40(AsVec3(&away));
        if (!(distance < 0.8f && distance > 1e-05f)) {
            continue;
        }
        Vec3_Scale_0060D860(AsVec3(&away), AsVec3(&away), (float)(1.0 / distance));

        // Not quite straight away.
        Vec4 direction = away;
        direction.x = (float)((double)RandomFloatInRange_0057DC70(-0.1f, 0.1f) + direction.x);
        direction.y = 0.0f;
        direction.z = (float)((double)RandomFloatInRange_0057DC70(-0.1f, 0.1f) + direction.z);
        NormaliseUnlessTiny(&direction);
        CPed_StartPushback_004F93E0(other, (word_t)&direction, 0.75f, 0.6f);
    }

    place.vtable = (void**)vt_CNavPoint_0063E214;
    PtrList_t_Clear_00605A80(&unusedList);
}

// ---- Hunters ----

// Points the entity light the way the camera looks (level, then tilted by 50 degrees).
// @fn 0x00521390 void()
extern "C" void CHunter_SetupRenderLight_00521390()
{
    Frame_t* frame = g_EntityLight_00788BEC->frame;
    Matrix screen;
    memset(&screen, 0, sizeof(screen));
    screen.m[3][3] = 1.0f;

    Vec4 at = *(Vec4*)GetScreenMatrix_004E2940(g_Camera_00789488, &screen)->m[2];
    at.y = 0.0f;
    NormaliseUnlessTiny(&at);

    Vec4 worldUp = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(AsVec3(&right), AsVec3(&worldUp), AsVec3(&at));
    NormaliseUnlessTiny(&right);

    Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(AsVec3(&up), AsVec3(&at), AsVec3(&right));
    NormaliseUnlessTiny(&up);

    *(Vec4*)frame->local.m[2] = at;
    *(Vec4*)frame->local.m[1] = up;
    *(Vec4*)frame->local.m[0] = right;

    Vec4 axisX = {1.0f, 0.0f, 0.0f, 0.0f};
    Matrix_Rotate_0057F6A0(&frame->local, AsVec3(&axisX), 50.0f);
    Frame_t_MarkDirty_005C0820(frame);
}

static inline CHunter* FirstPed()
{
    return g_PedList_00758838 ? (CHunter*)g_PedList_00758838->data : nullptr;
}

// Gives the turn to a hunter that directly follows `previous` in the ped list and can take it. When
// one cannot, the search goes on behind it. Leaves no hunter chosen when there is none.
static void PassCombatTurn(CHunter* previous)
{
    g_TurnShooter_00758820 = nullptr;
    g_PedListCursor_00758840 = g_PedList_00758838;
    CHunter* ped = (CHunter*)NextPed();
    while (ped) {
        if (previous == ped) {
            LinkedListNode_t* node = g_PedListCursor_00758840;
            CHunter* candidate = node ? (CHunter*)node->data : nullptr;
            if (CanTakeCombatTurn_00521840(candidate)) {
                node = g_PedListCursor_00758840;
                g_TurnShooter_00758820 = node ? (CHunter*)node->data : nullptr;
                g_CombatTurnStage_0069C954 = TURN_STAGE_START;
                return;
            }
            node = g_PedListCursor_00758840;
            if (!node) {
                return;
            }
            previous = (CHunter*)node->data;
        }
        ped = (CHunter*)NextPed();
    }
}

// Lets the hunters in combat attack one after the other, so that each gets a turn every six
// updates or so whatever their number.
static void UpdateCombatTurn()
{
    // While paused, only a press of button 0x40 lets one update through.
    if (g_Paused_0078949C != 0) {
        if (g_InputEnabled_006B17C4 == 0 || (g_ButtonsPrevious_0076BE98 & 0x40) != 0 ||
            (g_ButtonsDown_0076BE8C & 0x40) == 0) {
            return;
        }
    }
    if (g_Hunters_00758834.count == 0) {
        return;
    }
    uint32_t numFighters = (uint32_t)g_MeleePeds_006EAE70.count + (uint32_t)g_GunCombatPeds_006EAE20.count;
    if (numFighters == 0) {
        return;
    }
    g_CombatTurnCounter_00758848++;

    CHunter* hunter = g_TurnShooter_00758820;
    if (!hunter) {
        hunter = FirstPed();
        if (CanTakeCombatTurn_00521840(hunter)) {
            g_CombatTurnStage_0069C954 = TURN_STAGE_START;
            g_TurnShooter_00758820 = hunter;
        }
    }
    if (g_CombatTurnStage_0069C954 == TURN_STAGE_NEXT_HUNTER || !CanTakeCombatTurn_00521840(hunter)) {
        PassCombatTurn(hunter);
        if (!g_TurnShooter_00758820) {
            return;
        }
    }

    if (!CanTakeCombatTurn_00521840(g_TurnShooter_00758820)) {
        g_CombatTurnStage_0069C954 = TURN_STAGE_NEXT_HUNTER;
        return;
    }
    if (g_CombatTurnCounter_00758848 <= g_CombatTurnInterval_00758844) {
        return;
    }
    float interval = (float)(6.0 / (double)numFighters);
    hunter = g_TurnShooter_00758820;
    g_CombatTurnInterval_00758844 = (uint32_t)(int32_t)interval;
    if (!hunter) {
        return;
    }

    if (g_CombatTurnStage_0069C954 == TURN_STAGE_START) {
        bool attacked = false;
        int32_t nextStage;
        word_t act = (word_t)hunter->actController->subAct;
        if (act == CAutoPed_GetActGunCoverCombat_0051D410(hunter)) {
            attacked = CHunter_TryGunCoverShot_005207A0(hunter) != 0;
            nextStage = TURN_STAGE_AIM;
        } else {
            act = (word_t)hunter->actController->subAct;
            if (act == CAutoPed_GetMeleeCombatAct_0051D3F0(hunter)) {
                CPedActMeleeCombat* melee = (CPedActMeleeCombat*)CAutoPed_GetMeleeCombatAct_0051D3F0(hunter);
                attacked = melee->m_isArmed ? UpdateShooterAim_00521A60(hunter) != 0 : ReturnZero_004E08D0() != 0;
                g_CombatTurnCounter_00758848 = 0;
                nextStage = TURN_STAGE_NEXT_HUNTER;
            } else {
                nextStage = g_CombatTurnStage_0069C954;
            }
        }
        g_CombatTurnStage_0069C954 = nextStage;
        if (attacked) {
            return;
        }
    }

    if (g_CombatTurnStage_0069C954 == TURN_STAGE_AIM) {
        UpdateShooterAim_00521A60(hunter);
    } else if (g_CombatTurnStage_0069C954 != TURN_STAGE_FINISH) {
        return;
    }
    g_CombatTurnCounter_00758848 = 0;
    g_CombatTurnStage_0069C954 = TURN_STAGE_NEXT_HUNTER;
}

// Expires the attack permissions of gun combat, then runs the combat turns.
// @fn 0x005227A0 void()
extern "C" void UpdateCombatTurns_005227A0()
{
    CPedActGunCoverCombat_ExpireAttackTokens_00480A10();
    UpdateCombatTurn();
}

enum { NO_WEAPON = -1 };

// Collectable type for the "Weapon" setting.
static int32_t MeleeWeaponType(int32_t setting)
{
    static const int16_t types[] = {
        CT_PIPE, CT_CLEAVER, CT_W_BASEBALL_BAT, CT_KNIFE, CT_BASEBALL_BAT, CT_BASEBALL_BAT, NO_WEAPON, CT_CROWBAR,
        CT_SMALL_BAT, CT_NIGHTSTICK, CT_AXE, CT_ICEPICK, CT_MACHETE, CT_SICKLE, CT_BASEBALL_BAT, CT_BASEBALL_BAT_BLADES,
        CT_CHAINSAW, CT_SYRINGE, CT_SHOVEL, CT_SLEDGEHAMMER, CT_STUNPROD, CT_PEN, CT_ACID_BOTTLE, CT_1H_FIREARM,
        CT_2H_FIREARM, CT_CUT_THROAT_RAZOR, CT_BLOWTORCH, CT_MACE, CT_HEDGE_TRIMMER, CT_METAL_HOOK, CT_CIRCULAR_SAW, CT_PLIERS,
        CT_TORCH, CT_NEWSPAPER, CT_MILKBOTTLE, CT_DILDO, CT_KATANA, CT_HACKSAW, CT_FIRE_AXE,
    };
    return (uint32_t)setting < sizeof(types) / sizeof(types[0]) ? types[setting] : NO_WEAPON;
}

// Collectable type for the "Weapon2" setting.
static int32_t GunType(int32_t setting)
{
    static const int16_t types[] = {
        CT_GLOCK, CT_GLOCK, CT_DESERT_EAGLE, CT_SHOTGUN, CT_UZI, CT_COLT_COMMANDO, CT_SNIPER_RIFLE, NO_WEAPON,
        CT_NAILGUN, CT_6SHOOTER, CT_SAWNOFF, CT_TRANQ_RIFLE, CT_SHOTGUN_TORCH, CT_5F, CT_FLAREGUN, CT_CROSSBOW,
        CT_UZI_TORCH,
    };
    return (uint32_t)setting < sizeof(types) / sizeof(types[0]) ? types[setting] : NO_WEAPON;
}

// Reads the hunter's settings from the level: its weapons, AI type and dropped ammunition.
// @fn 0x00520860 void(ecx,s0)
extern "C" void CHunter_LoadSettings_00520860(CHunter* self, CInstanceData_t* settings)
{
    // The original does not initialise these: a missing weapon setting reads stack garbage, a
    // missing AI type reads the settings pointer (they share a stack slot).
    int32_t weapon;
    int32_t gun;
    int32_t aiType = (int32_t)(word_t)settings;

    CEntity_LoadSettings_004E1A70(self, settings);
    CInstanceData_t_GetInt_00586DE0(settings, "Weapon", &weapon);
    CInstanceData_t_GetInt_00586DE0(settings, "Weapon2", &gun);
    CInstanceData_t_GetInt_00586DE0(settings, "AI Type", &aiType);
    CInstanceData_t_GetInt_00586DE0(settings, "Drop_Ammo", &self->dropAmmo);
    CInstanceData_t_GetBool_00586D50(settings, "Use Default AI", &self->useDefaultAI);

    int32_t type = MeleeWeaponType(weapon);
    if (type != NO_WEAPON) {
        CPed_AddCollectable_0050C630(self, type, 1);
    }
    type = GunType(gun);
    if (type != NO_WEAPON) {
        CPed_AddCollectable_0050C630(self, type, 1);
    }

    if (g_GameState_006D3834 != GAME_STATE_PLAYING) {
        return;
    }
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self)->classFlags == CLASS_WEAPON) {
        CWeaponCollectable* item = (CWeaponCollectable*)CCharacter_GetCurrentInventoryItem_00421A6F(self);
        CWeapon* shot = (CWeapon*)item->primaryShot;
        if (CWeapon_GetClass_00603490(shot) == 3) {
            CAmmoWeapon_SetTotalAmmo_006037C0((CAmmoWeapon*)shot, 1000);
        }
    }
    if (aiType != 0) {
        uint32_t numVariants = AT(uint32_t, self->typeData, 0x13EC);
        CAutoPed_SetHeldSlotParam_00520650(self, ((uint32_t)aiType - 1) % numVariants);
    }
    if (self->useDefaultAI) {
        CheckAutoSetupHunter_0043ABA3(self, AT(word_t, self->typeData, 0x4));
    }
}

// ---- Environmental executions ----

// Moves a place and look direction given relative to the object into the world.
static void PlaceInWorld(const Vec4* position, const Vec4* look, const Matrix* objectMatrix, Vec4* worldPosition,
                         Vec4* worldLook)
{
    Matrix local;
    memset(&local, 0, sizeof(local));
    Vec4* right = (Vec4*)local.m[0];
    Vec4* up = (Vec4*)local.m[1];
    Vec4* at = (Vec4*)local.m[2];
    *(Vec4*)local.m[3] = *position;
    *up = g_AxisY_006B3228;
    *at = *look;
    Vec3_Cross_0060D910(AsVec3(right), AsVec3(up), AsVec3(at));
    NormaliseUnlessTiny(right);
    Vec3_Cross_0060D910(AsVec3(up), AsVec3(at), AsVec3(right));
    NormaliseUnlessTiny(up);

    Matrix world;
    memset(&world, 0, sizeof(world));
    world.m[3][3] = 1.0f;
    Matrix_Multiply_00403418(&world, &local, objectMatrix);
    *worldPosition = *(Vec4*)world.m[3];
    *worldLook = *(Vec4*)world.m[2];
}

// Finds the execution's object by name and the navigation node nearest to it, and works out where
// the hunter and the player stand and look in the world.
// @fn 0x00536A20 void(ecx)
extern "C" void EnvironmentalExecution_LinkObjectAndNode_00536A20(EnvironmentalExecution* self)
{
    for (LinkedListNode_t* node = g_WorldEntityList_007575F0; node; node = node->next) {
        CEntity* entity = (CEntity*)node->data;
        if (String_t_Equals_005FDA80((String_t*)&entity->name, self->executionObject)) {
            self->objectEntity = entity;
            break;
        }
    }

    self->navNode = Graph_FindNearestNode_00419B70(FramePosition(RootFrame(self)));

    const Matrix* objectMatrix = &RootFrame(self->objectEntity)->local;
    PlaceInWorld((Vec4*)self->hunterStart, (Vec4*)self->hunterLookWorld, objectMatrix, (Vec4*)self->hunterStartWorld,
                 (Vec4*)self->hunterLookWorld);
    // The player's place and look direction in the world are at 0x224 and 0x234.
    PlaceInWorld((Vec4*)self->playerStart, &AT(Vec4, self, 0x234), objectMatrix, &AT(Vec4, self, 0x224),
                 &AT(Vec4, self, 0x234));
}

// Static constructor of the AI sound manager.
// @fn 0x00632A60 eax()
extern "C" int32_t StaticInit_6E4B28_00632A60()
{
    cAI_SoundManager_t_Construct_00429E70((cAI_SoundManager_t*)g_AiSoundManager_006E4B28);
    return atexit(StaticDtorAiSoundManager_00635860);
}
