// Decisions of AI peds in a melee fight (CPedActMeleeCombat, CCombat_t), the layout of a squad's
// formation (CFormationController), turning (CPedMotion) and the straight-line shortcuts and
// path length of CNavigation.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CFormationController.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CNavLine.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActMeleeCombat.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

// CNavPoint::type: what the reference points at.
enum {
    NAVPOINT_PED = 0,
    NAVPOINT_NODE = 2,
    NAVPOINT_POSITION = 3,
    NAVPOINT_FORMATION = 5,
    NAVPOINT_NONE = 6,
};

enum { MAX_FORMATION_SLOTS = 8 };
enum { FORMATION_ROWS = 2 };  // CFormationController::formationType, the only one that is built

static const uint32_t CLASS_PLAYER = 0x20F;
static const int32_t NAVMODE_3 = 3;  // CNavTactics::mode, meaning not known

// CAutoPed::autoPedFlags
static const uint32_t AUTOPED_FLAG_8 = 0x8;
static const uint32_t AUTOPED_FLAG_10 = 0x10;
static const uint32_t AUTOPED_FLAG_1000 = 0x1000;  // keeps the two above from being cleared

// CPedPerception_t::bodyFlags
static const uint32_t BODY_FLAG_40 = 0x40;
static const uint32_t BODY_FLAG_200 = 0x200;
static const uint32_t BODY_FLAG_800000 = 0x800000;
// CPedPerception_t::items.flags and attackFlags
static const uint32_t ITEM_MELEE = 2;
static const uint32_t ATTACK_HARD = 2;

// One place in the formation. The shared CFormationPoint has the names at 18-2C shifted by 0xC
// and the slot link at 34 as a pointer, so the layout used here is spelled out.
struct FormationSlot {
    void** vtable;
    Vec4 position;
    uint8_t unk_14[0x10];
    uint32_t row;
    uint32_t column;
    float rearOffset;
    float lateralOffset;
    int32_t linkedSlot;  // the slot this one follows, -1 when unused
    int32_t depth;       // number of links to the leader
    float distanceSquared;
    CAutoPed* ped;
    int32_t occupied;
};
MH2_OFFSET(FormationSlot, row, 0x24);
MH2_OFFSET(FormationSlot, linkedSlot, 0x34);
MH2_SIZE(FormationSlot, 0x48);

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_FrameTime_006ECE68;  // seconds
extern uint32_t g_State0DRounds_006EAEA0;  // idle animations played in state 0D so far
extern uint32_t g_State0DIdle_006EAEA4;    // which of the four is playing
extern PtrList_t g_MeleePeds_006EAE70;
extern int32_t g_FormationLinks_006EAEFC[MAX_FORMATION_SLOTS];
extern int32_t g_CutsceneRunning_0078D584;
extern uint8_t vt_CNavPoint_0063E214[];

int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
float RandomFloatInRange_0057DC70(float low, float high);

void* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
void* VectorScale_00430900(void* out, const void* a, float scale);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
float Vec3_Length_0060DA40(const void* v);
float Vec3_LengthSquared_0060DA30(const void* v);
int32_t Vec3IsZero_0041A300(const void* self);
void Vec3Normalise_0041A840(void* self);
void* Vec3DivideScalar_0043DB80(void* self, float divisor);

ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec3* start, const Vec3* end);
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
void MarkIgnoreEntity_004D1040(void* entity);
void PopIgnoreEntity_004D1030();

Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
CWeapon* CCharacter_GetCurrentWeapon_004F6700(CPed* self);
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
float CWeapon_GetShotRange_00603720(CWeapon* self);

void CPedBodyAnim_t_SetStateIdle1_0048CAB0(CPedBodyAnim_t* self, int32_t animId);
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
int32_t CPedBodyAnim_t_IsInState22To26_00402680(CPedBodyAnim_t* self);
int32_t IsBlockState_0041B1D0(int32_t torsoState);
int32_t CPedTorsoAnim_t_HasPlayerHeldHardAttackLong_00490460(CPedTorsoAnim_t* self);

CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
CPedActMeleeCombat* CPedActController_GetMeleeCombatAct_00474A30(CPedActController* self);
CPedActGunCoverCombat* CPedActController_GetGunCoverCombatAct_00474A70(CPedActController* self);
int32_t CPedActPeek_IsLineBlockedByPeeker_0047A700(CPedActPeek* self, ColLine_t* line);
void CPedActMeleeCombat_EnterState0C_00486740(CPedActMeleeCombat* self);
float CPedPerception_t_GetCombatDelay_004A7CE0(CPedPerception_t* self);
void* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);

void CCombat_t_ClearTarget_00494860(CCombat_t* self);
void CCombat_t_ClearActions_00494B00(CCombat_t* self);
int32_t CCombat_t_HasGun_00496070(CCombat_t* self);
int32_t CCombat_t_UpdateLineOfFire_0041E223(CCombat_t* self);

void CNavPoint_operatorAssign_0049CF00(CNavPoint* self, const CNavPoint* other);
void* CNavPoint_Assign_00475530(CNavPoint* self, const CNavPoint* other);
CNavPoint* CNavPoint_CNavPointNode_0049D030(CNavPoint* self, void* node);
CNavPoint* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
void CNavPoint_SetFormationPoint_0049D0D0(CNavPoint* self, FormationSlot* slot);
void CNavPoint_SetNode_0049D120(CNavPoint* self, void* node);
void CNavPoint_SetPed_0049D140(CNavPoint* self, CAutoPed* ped);
void* CNavLine_CNavLine_00499EE0(CNavLine* self, CNavPoint* start, CNavPoint* end);
void CNavLine_Update_0049D340(CNavLine* self);
void CNavLine_UpdateBlocked_0049CFC0(CNavLine* self);
int32_t CNavLine_IsWithin_0049CF80(CNavLine* self, float radius);

void BuildRowLinks_00497EC0(int32_t numBefore, int32_t numAfter);
void CFormationController_SetLeaderPed_007CF890(CFormationController* self, CAutoPed* ped, uint32_t numPeds);
void CFormationController_MeasureSideSpace_00499020(CFormationController* self, CAutoPed* ped, uint32_t* numLeft,
                                                    uint32_t* numRight, float* spacing);
int32_t CFormationController_KeepPreviousSpread_004980F0(CFormationController* self, uint32_t* numLeft, uint32_t* numRight);
void CFormationController_SetupRearRows_00498040(CFormationController* self, uint32_t numLeft, uint32_t numRight, float spacing);
void CFormationController_ComputeSlotDepths_00497F10(CFormationController* self, uint32_t leaderSlot, uint32_t numPeds);
void CSquadController_SetFormationTargets_004A0E90(CSquadController* self, CNavPoint* a, CNavPoint* b, CNavPoint* c);

void CPedMotion_Stop_00499C70(CPedMotion* self);

int32_t IsDirectionClear_0042EB20(void* self, const Vec3* direction);
void* CNavigation_GetFirstPathNode_004031F6(CNavigation* self);
GraphNode_t* CGraphPath_GetNextLooped_00416490(CGraphPath* self);
GraphConnection_t* GraphNode_t_FindConnectionTo_0041A390(GraphNode_t* self, GraphNode_t* to);
}
// @abi 0x0057DBB0 eax(s0,s1)
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x00415CA0 eax(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x00430900 eax(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A840 void(ecx)
// @abi 0x0043DB80 eax(ecx,s0)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x004D1040 void(s0)
// @abi 0x004D1030 void()
// @abi 0x004F7E00 eax(ecx,s0)
// @abi 0x005C0880 void(ecx)
// @abi 0x0044FB40 eax(ecx)
// @abi 0x004F6700 eax(ecx)
// @abi 0x00421A6F eax(ecx)
// @abi 0x00526AA0 eax(ecx)
// @abi 0x00603720 st0(ecx)
// @abi 0x0048CAB0 void(ecx,s0)
// @abi 0x0048DC10 void(ecx,s0)
// @abi 0x00402680 eax(ecx)
// @abi 0x0041B1D0 eax(s0)
// @abi 0x00490460 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474A30 eax(ecx)
// @abi 0x00474A70 eax(ecx)
// @abi 0x0047A700 eax(ecx,s0)
// @abi 0x00486740 void(ecx)
// @abi 0x004A7CE0 st0(ecx)
// @abi 0x0051D480 eax(ecx)
// @abi 0x00494860 void(ecx)
// @abi 0x00494B00 void(ecx)
// @abi 0x00496070 eax(ecx)
// @abi 0x0041E223 eax(ecx)
// @abi 0x0049CF00 void(ecx,s0)
// @abi 0x00475530 eax(ecx,s0)
// @abi 0x0049D030 eax(ecx,s0)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x0049D0D0 void(ecx,s0)
// @abi 0x0049D120 void(ecx,s0)
// @abi 0x0049D140 void(ecx,s0)
// @abi 0x00499EE0 eax(ecx,s0,s1)
// @abi 0x0049D340 void(ecx)
// @abi 0x0049CFC0 void(ecx)
// @abi 0x0049CF80 eax(ecx,s0)
// @abi 0x00497EC0 void(s0,s1)
// @abi 0x007CF890 void(ecx,s0,s1)
// @abi 0x00499020 void(ecx,s0,s1,s2,s3)
// @abi 0x004980F0 eax(ecx,s0,s1)
// @abi 0x00498040 void(ecx,s0,s1,s2)
// @abi 0x00497F10 void(ecx,s0,s1)
// @abi 0x004A0E90 void(ecx,s0,s1,s2)
// @abi 0x00499C70 void(ecx)
// @abi 0x0042EB20 eax(ecx,s0)
// @abi 0x004031F6 eax(ecx)
// @abi 0x00416490 eax(ecx)
// @abi 0x0041A390 eax(ecx,s0)

static inline float GameTimeSeconds() { return (float)(g_GameTimeMs_006ECE6C / 1000.0); }

static inline CAutoPed* OwnPed(const CCombat_t* self) { return (CAutoPed*)self->ped; }
static inline CPedPerception_t* Perception(const CAutoPed* ped) { return (CPedPerception_t*)ped->perception; }
static inline int32_t NavMode(const CAutoPed* ped) { return ((const CNavTactics*)ped->navigation)->mode; }

// Rows of an entity's matrix.
static inline uint8_t* EntityFrame(const CEntity* entity) { return *(uint8_t**)entity->clump; }
static inline const Vec4* EntityRight(const CEntity* entity) { return &AT(const Vec4, EntityFrame(entity), 0x40); }
static inline const Vec4* EntityForward(const CEntity* entity) { return &AT(const Vec4, EntityFrame(entity), 0x60); }
static inline const Vec4* EntityPosition(const CEntity* entity) { return &AT(const Vec4, EntityFrame(entity), 0x70); }

static inline FormationSlot* Slots(CFormationController* self) { return &AT(FormationSlot, self, 0x15C); }

// The points and lines embedded in CNavigation.
static inline CNavPoint* GoalPoint(CNavigation* self) { return &AT(CNavPoint, self, 0xCC); }      // node to walk to
static inline CNavPoint* CurrentPoint(CNavigation* self) { return &AT(CNavPoint, self, 0x1B0); }
static inline CNavLine* FinalLine(CNavigation* self) { return &AT(CNavLine, self, 0x21C); }       // current point to finalPoint
static inline CGraphPath* Path(CNavigation* self) { return &AT(CGraphPath, self, 0x2AC); }
static inline PtrList_t* PathNodes(CNavigation* self) { return &AT(PtrList_t, self, 0x2B0); }

static inline const Vec3* PositionOf(const CNavPoint* point) { return point ? &point->m_pos : nullptr; }
static inline const Vec3* DirectionOf(const CNavLine* line) { return line->length > 0.0f ? &line->direction : nullptr; }

// Copies all but posW.
static inline void CopyPoint(CNavPoint* to, const CNavPoint* from)
{
    to->m_pos.x = from->m_pos.x;
    to->m_pos.y = from->m_pos.y;
    to->m_pos.z = from->m_pos.z;
    to->type = from->type;
    to->reference = from->reference;
}

static inline void InitPoint(CNavPoint* point)
{
    point->vtable = (void**)vt_CNavPoint_0063E214;
    point->m_pos = Vec3{0.0f, 0.0f, 0.0f};
    point->posW = 0.0f;
    point->type = NAVPOINT_NONE;
    point->reference = nullptr;
}

// State 0D of the melee act: plays up to three idle animations for a few seconds each, then lets
// the ped fight again and goes to state 0C.
// @fn 0x004888A0 eax(ecx)
extern "C" int32_t CPedActMeleeCombat_UpdateState0D_004888A0(CPedActMeleeCombat* self)
{
    enum { BODY_IDLE_FIRST = 0xB2, BODY_STAND_NONE = 0x820 };

    if (self->m_waitEnd != 0.0f) {
        if (GameTimeSeconds() < self->m_waitEnd) {
            self->m_pPed->autoPedFlags |= AUTOPED_FLAG_8 | AUTOPED_FLAG_10;
            self->m_pPed->autoPedFlags |= AUTOPED_FLAG_10;
            AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 0;
            AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x144) = 0;
            void* condition = self->m_pPed->aiTimers;
            AT(int32_t, condition, 0x38) = 1;
            AT(int32_t, condition, 0x3C) = 1;
            if (g_State0DIdle_006EAEA4 <= 3) {
                CPedBodyAnim_t_SetStateIdle1_0048CAB0(self->m_pPed->m_pBodyAnim,
                                                      (int32_t)(BODY_IDLE_FIRST + g_State0DIdle_006EAEA4));
            }
        } else {
            g_State0DRounds_006EAEA0++;
            g_State0DIdle_006EAEA4 = (uint32_t)RandomIntInRange_0057DBB0(0, 3);
            float now = GameTimeSeconds();
            self->m_waitEnd = RandomFloatInRange_0057DC70(4.0f, 7.0f) + now;
            CPedBodyAnim_t_SetStateStand1_0048DC10(self->m_pPed->m_pBodyAnim, BODY_STAND_NONE);
            AT(int32_t, self->m_pPed->aiTimers, 0x38) = 0;
        }
        if (g_State0DRounds_006EAEA0 <= 2) {
            return 0;
        }
        g_State0DRounds_006EAEA0 = 0;
    }

    CAutoPed* ped = self->m_pPed;
    if (!(ped->autoPedFlags & AUTOPED_FLAG_1000) && (ped->autoPedFlags & AUTOPED_FLAG_8)) {
        ped->autoPedFlags &= ~(AUTOPED_FLAG_8 | AUTOPED_FLAG_10);
    }
    if (!(ped->autoPedFlags & AUTOPED_FLAG_1000)) {
        ped->autoPedFlags &= ~AUTOPED_FLAG_10;
    }
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 1;
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x144) = 1;

    // Now and then the word at 1C is set, for one round only.
    int32_t& field1C = AT(int32_t, self, 0x1C);
    if (field1C != 0) {
        field1C = 0;
    } else if (RandomFloatInRange_0057DC70(0.0f, 100.0f) > 90.0f) {
        field1C = 1;
    }

    CPedActMeleeCombat_EnterState0C_00486740(self);
    float now = GameTimeSeconds();
    self->m_waitEnd = RandomFloatInRange_0057DC70(4.0f, 10.0f) + now;
    return 0;
}

// @fn 0x00495330 eax(ecx,s0)
extern "C" CCombat_t* CCombat_t_CCombat_00495330(CCombat_t* self, CAutoPed* ped)
{
    CNavPoint* target = &AT(CNavPoint, self, 0x0);
    InitPoint(target);
    InitPoint(&AT(CNavPoint, self, 0x1C));
    InitPoint(&AT(CNavPoint, self, 0x40));
    AT(Vec4, self, 0x5C) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, self, 0x74) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};  // aimOrigin
    AT(Vec4, self, 0x84) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};  // toTarget
    ColResult_t_Constructor_004DEB10(&AT(ColResult_t, self, 0x168));

    self->ped = ped;
    self->gunPerception = (uint8_t*)ped->perception + 0x18;
    target->type = NAVPOINT_NONE;
    target->reference = nullptr;
    CCombat_t_ClearActions_00494B00(self);

    self->burstDelay = 0.0f;
    AT(float, self, 0x138) = 0.0f;
    AT(int32_t, self, 0x13C) = 1;
    AT(float, self, 0x1DC) = 0.0f;
    AT(int32_t, self, 0x144) = 1;
    AT(float, self, 0x14C) = 0.0f;
    AT(int32_t, self, 0x154) = 0;
    AT(int32_t, self, 0x140) = 0;
    AT(int32_t, self, 0x148) = 0;
    AT(int32_t, self, 0x15C) = 0;
    AT(int32_t, self, 0x104) = 0xD;
    AT(int32_t, self, 0x108) = 0xD;
    self->lastTargetAction = 0;
    self->pendingAction = 0;
    self->currentAction = 0;
    self->needsReload = 0;
    self->nearDistance = 5.0f;
    self->nearSpread = 0.5f;
    self->midDistance = 10.0f;
    self->midSpread = 1.0f;
    self->farDistance = 20.0f;
    self->farSpread = 2.0f;
    self->hasTarget = 0;
    AT(int32_t, self, 0x98) = 0;
    self->lineOfFireChecked = 0;
    AT(int32_t, self, 0x164) = 0;
    AT(int32_t, self, 0xFC) = 0;
    self->reactionDelay = 0.0f;
    self->targetDistance = 3.402823466e+38f;
    self->targetDistanceFlat = 3.402823466e+38f;
    self->nextFireTime = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    self->blockStartTime = 0.0f;
    return self;
}

// True if the target is close enough to hit it with the weapon in hand.
// @fn 0x00495140 eax(ecx)
extern "C" int32_t CCombat_t_IsTargetInWeaponRange_00495140(CCombat_t* self)
{
    float range = 0.0f;
    CPedPerception_t* perception = Perception(OwnPed(self));
    if (CCharacter_GetCurrentWeapon_004F6700(OwnPed(self))) {
        CWeapon* weapon = CCharacter_GetCurrentWeapon_004F6700(OwnPed(self));
        range = (float)(CWeapon_GetShotRange_00603720(weapon) + (double)0.3f);
    }

    CAutoPed* ped = OwnPed(self);
    if (NavMode(ped) == NAVMODE_3 && (perception->targetInfo.flags & 0x8000) && !(self->targetDistance < range)) {
        float combatDelay = CPedPerception_t_GetCombatDelay_004A7CE0(Perception(ped));
        return self->chaseResult < combatDelay || range - (double)0.2f > self->targetDistance;
    }

    if (ped->actState == 0xF || ped->actState == 0x10) {
        const CPedAct* act = ped->actController->subAct;
        if (AT(int32_t, act, 0x5C) != 0) {
            int32_t state = AT(int32_t, act, 0x10);
            if (state == 0xE || state == 0xF || state == 0x10) {
                return 0;
            }
        }
    }
    return self->targetDistanceFlat < range;
}

// While the target holds back a hard attack within reach, the ped blocks for a random time.
// Returns 1 and queues one of two block actions while that time lasts.
// @fn 0x004958F0 eax(ecx)
extern "C" int32_t CCombat_t_UpdateBlockDecision_004958F0(CCombat_t* self)
{
    CAutoPed* target = OwnPed(self)->target;
    if (target && CPedTorsoAnim_t_HasPlayerHeldHardAttackLong_00490460(target->m_pTorsoAnim)) {
        if (!CCombat_t_IsTargetInWeaponRange_00495140(self)) {
            self->blockStartTime = 0.0f;
        } else if (self->blockStartTime == 0.0f) {
            self->blockStartTime = GameTimeSeconds();
            self->blockDelay = RandomFloatInRange_0057DC70(0.5f, 2.5f);
        }
    } else if (self->blockStartTime > 0.0f && GameTimeSeconds() > (double)self->blockDelay + self->blockStartTime) {
        self->blockStartTime = 0.0f;
    }

    if (!(GameTimeSeconds() < (double)self->blockDelay + self->blockStartTime)) {
        return 0;
    }
    int32_t action = RandomIntInRange_0057DBB0(1, 2) == 1 ? 2 : 3;
    self->fireOrQuickAttack = 0;
    self->hardAttack = 0;
    AT(int32_t, self, 0xB4) = 0;
    AT(int32_t, self, 0xBC) = 0;
    AT(int32_t, self, 0xB8) = action;
    return 1;
}

// True if the target ped is attacking with a melee weapon, is close enough and faces us.
// @fn 0x00495EF0 eax(ecx)
extern "C" int32_t CCombat_t_ShouldBlockTargetAttack_00495EF0(CCombat_t* self)
{
    const CNavPoint* targetPoint = &AT(CNavPoint, self, 0x0);
    if (targetPoint->type != NAVPOINT_PED) {
        return 0;
    }
    CAutoPed* target = (CAutoPed*)targetPoint->reference;
    const CPedPerception_t* perception = Perception(target);
    if (!(perception->bodyFlags & BODY_FLAG_800000) || !(perception->items.flags & ITEM_MELEE)) {
        return 0;
    }
    uint32_t attack = perception->attackFlags;
    if ((attack & 0x100000) && (attack & 0x400000) && (attack & 0x2000000)) {
        return 0;
    }

    Vec4 toSelf;
    Vec3Sub_00415CA0(&toSelf, EntityPosition(OwnPed(self)), EntityPosition(target));
    float distance = Vec3_Length_0060DA40(&toSelf);

    // The original asks whether our own ped holds a weapon, then takes the target's.
    float reach = 0.0f;
    if (CCharacter_GetCurrentWeapon_004F6700(OwnPed(self))) {
        CWeapon* weapon = CCharacter_GetCurrentWeapon_004F6700(target);
        reach = (float)(CWeapon_GetShotRange_00603720(weapon) + 0.5);
        perception = Perception(target);
        if ((perception->attackFlags & ATTACK_HARD) && (perception->bodyFlags & BODY_FLAG_40)) {
            reach = (float)(0.5 + reach);
        }
    }
    if (!(reach > distance)) {
        if (!(Perception(OwnPed(self))->targetInfo.flags2 & 0x10000) || !(distance < 3.5)) {
            return 0;
        }
    }

    toSelf.y = 0.0f;
    Vec3Normalise_0041A840(&toSelf);
    return Vec3_Dot_0060D8E0(EntityForward(target), &toSelf) > 0.707f;
}

// Takes over a point as the target to aim at. For a ped it aims at the chest or, when the player
// is in body state 45, at the middle between two bones. Guns aim a little to the right.
// @fn 0x00496090 void(ecx,s0)
extern "C" void CCombat_t_SetTarget_00496090(CCombat_t* self, const CNavPoint* point)
{
    enum { BONE_400 = 0x400, BONE_436 = 0x436, BONE_446 = 0x446, BONE_448 = 0x448 };

    CNavPoint* target = &AT(CNavPoint, self, 0x0);
    CCombat_t_ClearTarget_00494860(self);
    if (!point || point->type == NAVPOINT_NONE) {
        target->type = NAVPOINT_NONE;
        target->reference = nullptr;
        CCombat_t_ClearTarget_00494860(self);
        return;
    }

    CNavPoint_operatorAssign_0049CF00(target, point);
    if (target->type == NAVPOINT_PED) {
        CPed* ped = (CPed*)target->reference;
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Frame_t* bone;
        if ((ped->classFlags & CLASS_PLAYER) == CLASS_PLAYER && ped->m_pBodyAnim->currentState == 0x45) {
            bone = CPed_GetBoneNode_004F7E00(ped, BONE_400);
            if (bone->root->dirty) {
                Frame_t_UpdateIfDirty_005C0880(bone);
            }
            const float* first = bone->world.m[3];
            position.x = first[0];
            position.y = first[1];
            position.z = first[2];
            position.w = first[3];
            bone = CPed_GetBoneNode_004F7E00(ped, BONE_436);
            if (bone->root->dirty) {
                Frame_t_UpdateIfDirty_005C0880(bone);
            }
            Vec3_Add_0060D800(&position, &position, bone->world.m[3]);
            Vec3DivideScalar_0043DB80(&position, 2.0f);
        } else {
            bone = CPed_GetBoneNode_004F7E00(ped, ped->m_pBodyAnim->currentState == 0xF ? BONE_446 : BONE_448);
            const float* row = GetSyncedMatrix_0044FB40(bone)->m[3];
            position.x = row[0];
            position.y = row[1];
            position.z = row[2];
            position.w = row[3];
        }
        if (bone) {
            target->m_pos.x = position.x;
            target->m_pos.y = position.y;
            target->m_pos.z = position.z;
        }
        if (CCombat_t_HasGun_00496070(self)) {
            Vec4 offset;
            const void* scaled = VectorScale_00430900(&offset, EntityRight(OwnPed(self)), 0.2f);
            Vec3_Add_0060D800(&target->m_pos, &target->m_pos, scaled);
        }
    } else if (target->type == NAVPOINT_NODE) {
        target->m_pos.y = (float)(target->m_pos.y + (double)0.83f);
    }
    self->hasTarget = 1;
}

// Steps the list's cursor on and returns the ped it was at.
static inline CAutoPed* NextPed(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    list->cursor = node->next;
    return (CAutoPed*)node->data;
}

// True if another ped of the melee group is in the middle of an attack, so that this one waits.
// @fn 0x007CF750 eax(ecx)
extern "C" int32_t CCombat_t_IsOtherHunterAttacking_007CF750(CCombat_t* self)
{
    CAutoPed* own = OwnPed(self);
    if (NavMode(own) == NAVMODE_3 && (Perception(own)->bodyFlags & BODY_FLAG_200)) {
        return 0;
    }
    PtrList_t* peds = &g_MeleePeds_006EAE70;
    peds->cursor = peds->head;
    for (CAutoPed* ped = NextPed(peds); ped; ped = NextPed(peds)) {
        if (ped == OwnPed(self)) {
            continue;
        }
        CPedActController_GetMeleeCombatAct_00474A30(ped->actController);  // the result is not used
        int32_t bodyState = ped->m_pBodyAnim->currentState;
        if (bodyState == 0x1D || bodyState == 0x1E) {
            return 1;
        }
        int32_t torsoState = ped->m_pTorsoAnim->m_state;
        if (torsoState == 9 || torsoState == 6 || torsoState == 7 || torsoState == 8) {
            return 1;
        }
    }
    return 0;
}

// True if the ped may strike its target now: the target can be hit, is in front and in reach, no
// other hunter is attacking and nothing is in between. An attack already chosen goes on.
// @fn 0x00496B80 eax(ecx)
extern "C" int32_t CCombat_t_CanMeleeTarget_00496B80(CCombat_t* self)
{
    CAutoPed* ped = OwnPed(self);
    CAutoPed* target = ped->target;
    if (!target) {
        return 0;
    }
    CPedBodyAnim_t* body = target->m_pBodyAnim;
    if (body->currentState == 0x30 && body->animIds[0x30] >= 0x6CB && body->animIds[0x30] < 0x79E) {
        return 0;
    }
    if (AT(int32_t, self, 0x13C) == 0 || AT(int32_t, self, 0x144) == 0) {
        return 0;
    }
    if (CPedBodyAnim_t_IsInState22To26_00402680(body)) {
        return 0;
    }
    if (self->fireOrQuickAttack || self->hardAttack) {
        return 1;
    }
    if (body->currentState == 0x27) {
        return 0;
    }
    const CPedTorsoAnim_t* torso = target->m_pTorsoAnim;
    if (IsBlockState_0041B1D0(torso->previousState) && torso->m_state == 0 && torso->stateDone == 0) {
        return 0;
    }

    AT(int32_t, self, 0x1C0) = 0;
    AT(int32_t, self, 0x1C4) = 0;
    AT(int32_t, self, 0x1C8) = 0;
    AT(int32_t, self, 0x1CC) = 0;
    AT(int32_t, self, 0x1BC) = 0;

    if (Vec3_Dot_0060D8E0(&AT(Vec4, ped->perception, 0x134), ped->moveVelocity) < 0.0f &&
        (Perception(OwnPed(self))->bodyFlags & BODY_FLAG_200)) {
        return 0;
    }

    Vec4 toTarget;
    Vec3Sub_00415CA0(&toTarget, EntityPosition(OwnPed(self)->target), EntityPosition(OwnPed(self)));
    toTarget.y = 0.0f;
    Vec3Normalise_0041A840(&toTarget);
    if (Vec3_Dot_0060D8E0(&toTarget, EntityForward(OwnPed(self))) < (double)0.9848f) {
        return 0;
    }
    if (!CCombat_t_IsTargetInWeaponRange_00495140(self)) {
        return 0;
    }
    if (OwnPed(self)->target->pedFlags & 0x80000) {
        return 0;
    }
    if (CCombat_t_IsOtherHunterAttacking_007CF750(self)) {
        return 0;
    }
    if (self->fireOrQuickAttack || self->hardAttack) {
        return 1;
    }
    return CCombat_t_UpdateLineOfFire_0041E223(self) == 0;
}

// Lays out the leader's row: numLeft places on one side, the leader, numRight on the other.
// @fn 0x00497F80 void(ecx,s0,s1,s2,s3)
extern "C" void CFormationController_SetupFirstRow_00497F80(CFormationController* self, CAutoPed* leader, uint32_t numLeft,
                                                            uint32_t numRight, float spacing)
{
    uint32_t count = numRight + numLeft + 1;
    if (count > MAX_FORMATION_SLOTS) {
        count = MAX_FORMATION_SLOTS;
    }
    for (uint32_t i = 0; i < count; i++) {
        FormationSlot* slot = &Slots(self)[i];
        slot->rearOffset = 0.0f;
        slot->row = 0;
        slot->column = i;
        slot->linkedSlot = g_FormationLinks_006EAEFC[i];
        slot->occupied = 0;
        slot->ped = nullptr;
        if (i < numLeft) {
            slot->lateralOffset = spacing;
        } else if (i > numLeft) {
            slot->lateralOffset = -spacing;
        } else {
            slot->lateralOffset = 0.0f;
            CNavPoint point;
            CNavPoint_CNavPointPed_0049D060(&point, leader);
            slot->position.x = point.m_pos.x;
            slot->position.y = point.m_pos.y;
            slot->position.z = point.m_pos.z;
            slot->position.w = point.posW;
        }
    }
}

// Gives a place in the formation to a ped and tells its squad controller where to go and whom to
// follow.
// @fn 0x004989E0 void(ecx,s0,s1)
extern "C" void CFormationController_AssignSlotToPed_004989E0(CFormationController* self, FormationSlot* slot, CAutoPed* ped)
{
    CNavPoint formationPoint;
    InitPoint(&formationPoint);

    slot->ped = ped;
    slot->occupied = ped != nullptr;

    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, EntityPosition(ped), &slot->position);
    slot->distanceSquared = Vec3_LengthSquared_0060DA30(&delta);
    ped->squadController->inFormation = 1;
    CNavPoint_SetFormationPoint_0049D0D0(&formationPoint, slot);

    CAutoPed* followed = Slots(self)[slot->linkedSlot].ped;
    CNavPoint pedPoint;
    CNavPoint_CNavPointPed_0049D060(&pedPoint, followed);
    CNavPoint nodePoint;
    CNavPoint_CNavPointNode_0049D030(&nodePoint, CAutoPed_GetCurrentNavNode_0051D480(followed));
    CSquadController_SetFormationTargets_004A0E90(ped->squadController, &nodePoint, &pedPoint, &formationPoint);
}

// Limits the first row to the number of peds, sharing the places out between the two sides.
// The original divides the sides as integers, so the smaller side always gets nothing.
// @fn 0x007CF920 void(ecx,s0,s1)
extern "C" void CFormationController_FitRowToWidth_007CF920(CFormationController* self, uint32_t* numLeft, uint32_t* numRight)
{
    int32_t& extraOnLeft = AT(int32_t, self, 0x3B8);  // which side gets the odd place next time
    uint32_t maxColumns = (uint32_t)self->numPeds;
    self->numColumns = *numRight + *numLeft + 1;
    if (self->numColumns <= maxColumns) {
        return;
    }
    self->numColumns = maxColumns;
    if (maxColumns == 1) {
        *numLeft = 0;
        *numRight = 0;
        return;
    }

    if (*numLeft < *numRight) {
        if (!CFormationController_KeepPreviousSpread_004980F0(self, numLeft, numRight)) {
            uint32_t left = *numLeft / *numRight * (self->numColumns - 1);
            *numLeft = left;
            *numRight = self->numColumns - left - 1;
            extraOnLeft = 0;
        }
    } else if (*numLeft > *numRight) {
        if (!CFormationController_KeepPreviousSpread_004980F0(self, numLeft, numRight)) {
            uint32_t right = *numRight / *numLeft * (self->numColumns - 1);
            *numRight = right;
            *numLeft = self->numColumns - right - 1;
            extraOnLeft = 1;
        }
    } else if (*numLeft != 0) {
        if (!CFormationController_KeepPreviousSpread_004980F0(self, numLeft, numRight)) {
            uint32_t half = (self->numColumns - 1) >> 1;
            if (extraOnLeft) {
                *numRight = half;
                *numLeft = self->numColumns - half - 1;
            } else {
                *numLeft = half;
                *numRight = self->numColumns - half - 1;
            }
        }
    }
}

// Builds a formation of rows behind the leader, as wide as the surroundings allow.
// @fn 0x004997D0 void(ecx,s0,s1)
extern "C" void CFormationController_BuildFormation_004997D0(CFormationController* self, CAutoPed* leader, uint32_t numPeds)
{
    float spacing = 1.0f;
    uint32_t left = 10;
    uint32_t right = 10;
    CFormationController_SetLeaderPed_007CF890(self, leader, numPeds);
    CFormationController_MeasureSideSpace_00499020(self, leader, &left, &right, &spacing);
    CFormationController_FitRowToWidth_007CF920(self, &left, &right);

    uint32_t numLeft = left;
    uint32_t numRight = right;
    self->numLeft = numLeft;
    self->numRight = numRight;
    if (numPeds < self->numColumns) {
        if (numLeft > numPeds) {
            numLeft = numPeds;
        }
        if (numRight > numPeds) {
            numRight = numPeds;
        }
        self->numColumns = numLeft + numRight + 1;
    }

    uint32_t numRows = 0;
    if (numPeds > self->numColumns) {
        numRows = numPeds / self->numColumns;
        if (numPeds % self->numColumns != 0) {
            numRows++;
        }
    }
    self->numRows = numRows;

    for (int32_t i = 0; i < MAX_FORMATION_SLOTS; i++) {
        Slots(self)[i].linkedSlot = -1;
        Slots(self)[i].occupied = 0;
    }
    BuildRowLinks_00497EC0((int32_t)numLeft, (int32_t)numRight);
    CFormationController_SetupFirstRow_00497F80(self, leader, numLeft, numRight, spacing);
    if (self->numRows > 1) {
        CFormationController_SetupRearRows_00498040(self, numLeft, numRight, spacing);
    }
    CFormationController_ComputeSlotDepths_00497F10(self, numLeft, numPeds);
    self->leaderIndex = (int32_t)numLeft;
}

// Notes where the leader is and is heading for, and builds the formation around him.
// @fn 0x00499940 void(ecx,s0,s1)
extern "C" void CFormationController_Update_00499940(CFormationController* self, CAutoPed* leader, uint32_t numPeds)
{
    const CNavigation* navigation = (const CNavigation*)leader->navigation;
    bool hasDestination = navigation->m_destType != NAVPOINT_NONE && navigation->m_pDestTarget;
    CNavPoint_SetNode_0049D120(&self->point4, hasDestination ? navigation->m_pDestTarget : (void*)navigation->m_pCurrentNode);
    CNavPoint_SetPed_0049D140(&self->point20, leader);

    if (self->formationType == FORMATION_ROWS) {
        CFormationController_BuildFormation_004997D0(self, leader, numPeds);
    }

    Vec4* heading = &AT(Vec4, self, 0x3C);
    Vec4* sideways = &AT(Vec4, self, 0x4C);
    int32_t& headingChanged = AT(int32_t, self, 0x3DC);
    const CPedPerception_t* perception = Perception(leader);
    if ((perception->bodyFlags & BODY_FLAG_40) &&
        ((perception->previousBodyFlags & 0x300) || Vec3IsZero_0041A300(heading) || Vec3IsZero_0041A300(sideways))) {
        headingChanged = 1;
        const Vec4* forward = EntityForward(leader);
        heading->x = forward->x;
        heading->y = forward->y;
        heading->z = forward->z;
        heading->w = forward->w;
        const Vec4* right = EntityRight(leader);
        sideways->x = right->x;
        sideways->y = right->y;
        sideways->z = right->z;
        sideways->w = right->w;
    } else {
        headingChanged = 0;
    }
}

// How far to turn in this frame, in degrees, to come closer to the given angle.
// @fn 0x00499AB0 st0(ecx,s0)
extern "C" float CPedMotion_GetTurnSpeed_00499AB0(CPedMotion* self, float angle)
{
    float size = __builtin_fabsf(angle);
    if (2.1f > size) {
        return 0.0f;
    }

    // Degrees per second.
    float speed;
    if (self->m_speed_34 == 0.75f) {
        speed = 180.0f;
    } else if (self->m_speed_34 != 0.0f) {
        speed = 135.0f;
    } else {
        CAutoPed* ped = (CAutoPed*)self->ped;
        CCombat_t* combat = (CCombat_t*)ped->m_pAim;
        if (ped->target) {
            speed = CCombat_t_HasGun_00496070(combat) ? 750.0f : 300.0f;
        } else if (!CCombat_t_HasGun_00496070(combat)) {
            speed = 180.0f;
        } else {
            CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F((CAutoPed*)self->ped);
            bool scoped = CCollectable_IsScopedWeapon_00526AA0(item) && (((CAutoPed*)self->ped)->autoPedFlags & 4);
            speed = scoped ? 60.0f : 270.0f;
        }
    }

    if (size < 10.0f) {
        speed = (float)((double)size / 10.0 * speed);
    }
    if (angle < 0.0f) {
        speed = -speed;
    }
    float frameTime = g_FrameTime_006ECE68;
    if (!(frameTime > 0.0f)) {
        frameTime = 0.0001f;
    }
    float step = frameTime * speed;
    return __builtin_fabsf(step) > size ? angle : step;
}

// Starts turning on the spot when the ped has to turn too far to do it while walking, and ends it
// below 25 degrees.
// @fn 0x0049A660 void(ecx)
extern "C" void CPedMotion_UpdateTurnOnSpot_0049A660(CPedMotion* self)
{
    float angle = __builtin_fabsf(self->turnAngle);
    if (self->turnOnSpot) {
        if (angle < 25.0) {
            self->turnOnSpot = 0;
            self->turnStarted = 0;
            return;
        }
        CPedMotion_Stop_00499C70(self);
        return;
    }

    bool startsWalking = self->m_speed_34 == 0.0f && (self->wantedSpeed == 0.0f || self->wantedSpeed == 0.5f);
    if (!(startsWalking && angle > 25.0)) {
        const CAutoPed* ped = (const CAutoPed*)self->ped;
        const CCombat_t* combat = (const CCombat_t*)ped->m_pAim;
        bool mayStop = combat->hasTarget || self->m_speed_34 == 0.5f || g_CutsceneRunning_0078D584 != 0 || (ped->pedFlags & 0x10);
        if (!mayStop || !(angle > 100.0)) {
            return;
        }
    }
    self->turnOnSpot = 1;
    if (self->previousSpeed == 0.0f) {
        self->turnStarted = 1;
    }
    CPedMotion_Stop_00499C70(self);
}

// Sets the node to walk to, whom or what to go after, and the point where the walk ends. A target
// without a type is replaced by the goal, a missing final point by the target.
// @fn 0x0049AD00 void(ecx,s0,s1,s2)
extern "C" void CNavigation_SetDestination_0049AD00(CNavigation* self, const CNavPoint* goal, const CNavPoint* target,
                                                    const CNavPoint* finalPoint)
{
    CopyPoint(GoalPoint(self), goal);
    CopyPoint(&self->targetPoint, target->type == NAVPOINT_NONE ? goal : target);
    CopyPoint(&self->finalPoint, finalPoint ? finalPoint : &self->targetPoint);
    CNavLine_Update_0049D340(FinalLine(self));
}

// True if nothing is in the way along the line. Lines shorter than 1 m always count as clear.
// @fn 0x0049B0A0 eax(ecx,s0,s1)
extern "C" int32_t CNavigation_IsLineClear_0049B0A0(CNavigation* self, const CNavLine* line, void* /*goalNode*/)
{
    if (!DirectionOf(line) || 1.0f > line->length) {
        return 1;
    }

    ColLine_t ray;
    ColLine_t_ColLine_t_00415CF0(&ray, PositionOf((const CNavPoint*)line->start), PositionOf((const CNavPoint*)line->end));
    if (line->blocked) {
        return 0;
    }
    if (!IsDirectionClear_0042EB20((uint8_t*)self + 4, DirectionOf(line))) {
        return 0;
    }

    CAutoPed* ped = (CAutoPed*)((CNavTactics*)self)->ped;  // the object is always a CNavTactics
    MarkIgnoreEntity_004D1040(ped);
    CPedActPeek* peek = CPedActController_GetGunCoverCombatAct_00474A70(ped->actController)->m_pPeek;
    int32_t blocked = CPedActPeek_IsLineBlockedByPeeker_0047A700(peek, &ray);
    PopIgnoreEntity_004D1030();
    return blocked == 0;
}

// Tests a short step in the direction of the final point. True if it is clear or not needed.
// @fn 0x0049B2B0 eax(ecx)
extern "C" int32_t CNavigation_TryStepAhead_0049B2B0(CNavigation* self)
{
    const float STEP = 0.85f;

    CNavLine* line = FinalLine(self);
    if (!DirectionOf(line) || !CNavLine_IsWithin_0049CF80(line, STEP) || Vec3IsZero_0041A300(DirectionOf(line))) {
        return 1;
    }

    Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&step, DirectionOf(line), STEP);
    CNavPoint ahead;
    ahead.vtable = (void**)vt_CNavPoint_0063E214;
    ahead.m_pos.x = step.x;
    ahead.m_pos.y = step.y;
    ahead.m_pos.z = step.z;
    ahead.posW = 0.0f;
    ahead.type = NAVPOINT_POSITION;
    ahead.reference = &step;
    Vec3_Add_0060D800(&ahead.m_pos, &ahead.m_pos, PositionOf(CurrentPoint(self)));

    CNavLine lineAhead;
    CNavLine_CNavLine_00499EE0(&lineAhead, CurrentPoint(self), &ahead);
    CNavLine_UpdateBlocked_0049CFC0(&lineAhead);
    return CNavigation_IsLineClear_0049B0A0(self, &lineAhead, self->m_pDestTarget) != 0;
}

// Adds up the way to the first node, the links of the path and the distance to the target. Also
// notes whether a link has flag 2 but not flag 1.
// @fn 0x0049B3F0 void(ecx)
extern "C" void CNavigation_ComputePathLength_0049B3F0(CNavigation* self)
{
    int32_t& hasOneWayLink = AT(int32_t, self, 0x2DC);  // (?)
    PtrList_t* nodes = PathNodes(self);
    if (nodes->count <= 1) {
        self->pathLength = self->targetLine.length;
        return;
    }

    CNavPoint firstPoint;
    CNavPoint_CNavPointNode_0049D030(&firstPoint, CNavigation_GetFirstPathNode_004031F6(self));
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, &firstPoint.m_pos, PositionOf(CurrentPoint(self)));
    float distance = Vec3_Length_0060DA40(&delta);
    AT(float, self, 0x2F4) = distance;
    self->pathLength = distance;

    nodes->cursor = nodes->head;
    hasOneWayLink = 0;
    while (GraphNode_t* node = CGraphPath_GetNextLooped_00416490(Path(self))) {
        // The cursor is already at the node after this one.
        if (!nodes->cursor || !nodes->cursor->data) {
            continue;
        }
        const GraphConnection_t* link = GraphNode_t_FindConnectionTo_0041A390(node, (GraphNode_t*)nodes->cursor->data);
        self->pathLength = link->Distance + self->pathLength;
        GraphNode_t* next = nodes->cursor ? (GraphNode_t*)nodes->cursor->data : nullptr;
        uint8_t flags = GraphNode_t_FindConnectionTo_0041A390(node, next)->Flags;
        if ((flags & 2) && !(flags & 1)) {
            hasOneWayLink = 1;
        }
    }
    self->pathLength = self->targetLine.length + self->pathLength;
}

// Walks straight to a place in the formation if the way there is clear. Tests that every 0.123 s
// and answers with the last result in between.
// @fn 0x0049B530 eax(ecx)
extern "C" int32_t CNavigation_TryDirectFormationMove_0049B530(CNavigation* self)
{
    int32_t& formationMoveClear = AT(int32_t, self, 0x314);
    int32_t& field31C = AT(int32_t, self, 0x31C);

    float now = GameTimeSeconds();
    if (now < self->formationMoveTime) {
        if (formationMoveClear) {
            CopyPoint(&self->movePoint, &self->finalPoint);
            field31C = 0;
        }
        return formationMoveClear;
    }
    self->formationMoveTime = (float)(now + (double)0.123f);

    if (self->finalPoint.type == NAVPOINT_FORMATION) {
        CNavLine* line = FinalLine(self);
        CNavLine_Update_0049D340(line);
        CNavLine_UpdateBlocked_0049CFC0(line);
        if (CNavigation_IsLineClear_0049B0A0(self, line, self->m_pDestTarget) && CNavigation_TryStepAhead_0049B2B0(self)) {
            CNavPoint_Assign_00475530(&self->movePoint, &self->finalPoint);
            field31C = 0;
            formationMoveClear = 1;
            return 1;
        }
    }
    formationMoveClear = 0;
    return 0;
}
