// Ped cover acts, second part: hiding from a threat (CPedActHide), running to cover
// (CPedActCoverSeek), leaving it again (CPedActCoverExit), and the constructors and the
// cover-exit and peek states of gun fights from cover (CPedActGunCoverCombat).
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActCoverExit.h"
#include "mh2/classes/CPedActCoverSeek.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActHide.h"
#include "mh2/classes/CPedActPeek.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

enum PedActType {
    ACT_GUN_COVER_COMBAT = 0x14,
    ACT_COVER_SEEK = 0x17,
    ACT_PEEK = 0x1A,
};

enum NavPointType {
    NAVPOINT_PED = 0,
    NAVPOINT_NONE = 6,
};

enum HideState {
    HIDE_EVADE = 2,
    HIDE_STATE_4 = 4,
};

enum CoverSeekState {
    COVERSEEK_STATE_0 = 0,
    COVERSEEK_GO = 3,
};

enum CoverExitState {
    COVEREXIT_GO_TO_TARGET = 2,
    COVEREXIT_STATE_4 = 4,
    COVEREXIT_DONE = 6,
    COVEREXIT_FAILED = 7,
};

enum GunCoverState {
    GUNCOVER_COVER_EXIT = 3,
    GUNCOVER_COVER_EXIT_NEAR = 4,
    GUNCOVER_PEEK = 0x0B,
    GUNCOVER_NUM_STATES = 0x0F,
};

static const float RUN_SPEED = 0.75f;
static const int32_t MAX_BLOCKED_NODES = 8;
// CPedPerception_t::bodyFlags
static const uint32_t BODY_FLAG_200 = 0x200;

extern "C" {
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CPedActCoverSeek_0063E4B0[];
extern uint8_t vt_CPedActGunCoverCombat_0063E538[];
extern uint8_t vt_CPedActPeek_0063E564[];

extern uint32_t g_GameTimeMs_006ECE6C;

// Scratch copies of the blocked nodes that have not expired yet.
extern GraphNode_t* g_KeptBlockedNodes_006EAD40[MAX_BLOCKED_NODES];
extern float g_KeptBlockedUntil_006EAD60[MAX_BLOCKED_NODES];
extern uint32_t g_NumKeptBlocked_006EAD80;

// Connections closed while a hiding ped works out a path that avoids its threat.
extern PtrList_t g_EvadeBlockedConnections_006EAD84;
extern PtrList_t g_State4BlockedConnections_006EAD94;

extern uint32_t g_NumPedsInState_006EADA4[GUNCOVER_NUM_STATES];
extern PtrList_t g_OccupiedNavNodes_006EAF1C;

void* Mem_Alloc_00580ED0(uint32_t size);
void PtrList_t_Clear_00605A80(PtrList_t* self);
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);
PtrListNode_t* cLinkedList_t_Append_007B7970(PtrList_t* self, void* data);
void ListAppendAll_007CD120(PtrList_t* self, PtrList_t* other);

int32_t Vec3IsZero_0041A300(const Vec3* self);
void Vec3Normalise_0041A840(Vec3* self);
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3_Length_0060DA40(const Vec3* v);

void* CPedAct_Ctor_00474350(CPedAct* self, CAutoPed* ped);
CNavTactics* CPedAct_GetPedNavigation_004742D0(CPedAct* self);
CPedMotion* CPedAct_GetPedMotion_004742E0(CPedAct* self);
CCombat_t* CPedAct_GetPedMovement_00474300(CPedAct* self);
CPedPerception_t* CPedAct_GetPedPerception_00474320(CPedAct* self);
CPedActGo* CPedActGo_Ctor_00474B60(CPedActGo* self, CAutoPed* ped);
void CPedActGo_StartWithDir_0047B9F0(CPedActGo* self, const CNavPoint* target, float minDistance, float maxDistance, const Vec4* direction);
void CPedActGo_Restart_00476670(CPedActGo* self, int32_t option);
int32_t CPedActHide_IsLineToThreatBlocked_0047DEF0(CPedActHide* self, void* node);
void* CPedActCoverExit_FindExitNode_0047EFE0(CPedActCoverExit* self, int32_t mode, float distance);
void CPedActCoverExit_EnterMoveToNode_0047D9A0(CPedActCoverExit* self, void* node);
void CPedActCoverExit_EnterDone_0047DB60(CPedActCoverExit* self);
void CPedActCoverExit_EnterFailed_0047DBA0(CPedActCoverExit* self);
CPedActCoverExit* CPedActCoverExit_CPedActCoverExit_0047E4C0(CPedActCoverExit* self, CAutoPed* ped);
void CPedActGunCoverCombat_EnterWait_00481180(CPedActGunCoverCombat* self);
void CPedActGunCoverCombat_EnterFailed_00481230(CPedActGunCoverCombat* self);

void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t slack);
void CPedMotion_SetFollowMode_0049A7B0(CPedMotion* self, int32_t slack);

CNavPoint* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
void* CNavigation_GetFirstPathNode_004031F6(CNavigation* self);
void* CNavigation_GetSecondPathNode_0049B290(CNavigation* self);
void CNavTactics_GoToNode_0049D980(CNavTactics* self, void* node, const Vec3* position);
void* CNavTactics_FindNearestListedNode_0049E700(CNavTactics* self, CNavPoint* target, float distance, PtrList_t* excluded);
void CNavTactics_BackAwayFrom_0049FE30(CNavTactics* self, const Vec3* position, float distance);
void CNavTactics_MoveToPosition_004A0020(CNavTactics* self, const Vec4* position);

void CCombat_t_SetTarget_00496090(CCombat_t* self, const CNavPoint* point);
void CCombat_t_SetTargetPosition_00496B00(CCombat_t* self, Vec3* position);
void CCombat_t_ClearTarget_00494860(CCombat_t* self);
int32_t CCombat_t_UpdateLineOfFire_0041E223(CCombat_t* self);

GraphNode_t* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
float AngleFromPedToPoint_004A73E0(CAutoPed* ped, const Vec3* point);
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
void GraphNode_t_CollectDarkNeighbours_007AAA20(GraphNode_t* self, PtrList_t* nodes);
void GraphNode_t_BlockConnectionsInCone_0041B200(GraphNode_t* self, float distance, GraphNode_t* origin, const Vec4* direction, float minCosine, PtrList_t* blocked);
void Graph_UnblockConnections_004382C0(PtrList_t* connections);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const void* start, const void* end);
int32_t ColLine_t_TestWorld_004D5630(ColLine_t* self);
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x007B7970 eax(ecx,s0)
// @abi 0x007CD120 void(ecx,s0)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A840 void(ecx)
// @abi 0x00415CA0 eax(s0,s1,s2)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060DA40 st0(s0)
// @abi 0x00474350 eax(ecx,s0)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474320 eax(ecx)
// @abi 0x00474B60 eax(ecx,s0)
// @abi 0x0047B9F0 void(ecx,s0,s1,s2,s3)
// @abi 0x00476670 void(ecx,s0)
// @abi 0x0047DEF0 eax(ecx,s0)
// @abi 0x0047EFE0 eax(ecx,s0,s1)
// @abi 0x0047D9A0 void(ecx,s0)
// @abi 0x0047DB60 void(ecx)
// @abi 0x0047DBA0 void(ecx)
// @abi 0x0047E4C0 eax(ecx,s0)
// @abi 0x00481180 void(ecx)
// @abi 0x00481230 void(ecx)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x0049A7B0 void(ecx,s0)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x004031F6 eax(ecx)
// @abi 0x0049B290 eax(ecx)
// @abi 0x0049D980 void(ecx,s0,s1)
// @abi 0x0049E700 eax(ecx,s0,s1,s2)
// @abi 0x0049FE30 void(ecx,s0,s1)
// @abi 0x004A0020 void(ecx,s0)
// @abi 0x00496090 void(ecx,s0)
// @abi 0x00496B00 void(ecx,s0)
// @abi 0x00494860 void(ecx)
// @abi 0x0041E223 eax(ecx)
// @abi 0x0051D480 eax(ecx)
// @abi 0x004A73E0 st0(s0,s1)
// @abi 0x0041A3D0 eax(ecx)
// @abi 0x007AAA20 void(ecx,s0)
// @abi 0x0041B200 void(ecx,s0,s1,s2,s3,s4)
// @abi 0x004382C0 void(s0)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x004D5630 eax(ecx)

// ---- Helpers the original has inlined everywhere ----

// The AI clock in seconds.
static float AiTimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

static void StopSubAct(CPedAct* self)
{
    if (self->subAct) {
        CallThis<void>(VFUNC(self->subAct, 0x08), self->subAct);
    }
}

// Moves an act to a new state and drops its sub act. False when it is in that state already.
template <class Act> static bool ChangeState(Act* self, int32_t state)
{
    if (self->m_state == state) {
        return false;
    }
    self->m_state = state;
    StopSubAct(self);
    self->subAct = nullptr;
    return true;
}

// The gun fight also keeps count of how many peds are in each state.
static void ChangeGunCoverState(CPedActGunCoverCombat* self, int32_t state)
{
    g_NumPedsInState_006EADA4[self->m_state]--;
    self->m_state = state;
    g_NumPedsInState_006EADA4[state]++;
    StopSubAct(self);
}

static void ConstructNavPoint(CNavPoint* point)
{
    point->posW = 0.0f;
    point->m_pos.z = 0.0f;
    point->m_pos.y = 0.0f;
    point->m_pos.x = 0.0f;
    point->vtable = (void**)vt_CNavPoint_0063E214;
    point->type = NAVPOINT_NONE;
    point->reference = nullptr;
}

// Assignment of nav points; posW stays as it was.
static void CopyNavPoint(CNavPoint* to, const CNavPoint* from)
{
    to->m_pos.x = from->m_pos.x;
    to->m_pos.y = from->m_pos.y;
    to->m_pos.z = from->m_pos.z;
    to->type = from->type;
    to->reference = from->reference;
}

static void ClearVector(Vec4* v)
{
    v->w = 0.0f;
    v->z = 0.0f;
    v->y = 0.0f;
    v->x = 0.0f;
}

// Leaves a vector of no length alone.
static void Normalize(Vec3* v)
{
    const float epsilon = 1e-5f;
    if (__builtin_fabsf(v->x) <= epsilon && __builtin_fabsf(v->y) <= epsilon && __builtin_fabsf(v->z) <= epsilon) {
        return;
    }
    Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
}

static const Vec3* PedPosition(CPedAct* self)
{
    return &CPedAct_GetPedNavigation_004742D0(self)->m_posPos;
}

// The direction the ped moves in, or null when there is none.
static const Vec3* MoveDirection(CPedAct* self)
{
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    return navigation->m_moveDist > 0.0f ? &navigation->m_moveDir : nullptr;
}

static bool HasArrived(CPedAct* self)
{
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    return CallThis<int32_t>(VFUNC(navigation, 0x18), navigation) != 0;
}

// Type of the ped's last known target position; 0 while the target itself is known.
static int32_t LastTargetPosType(CAutoPed* ped) { return AT(CNavPoint, ped, 0xF90).type; }

// ---- Hiding ----

// Whether the threat can see the ped: it was hit a moment ago, or the threat is a ped that is
// near, faces it, and has a clear line to it.
// @fn 0x0047DF90 eax(ecx)
extern "C" int32_t CPedActHide_IsThreatSeeingUs_0047DF90(CPedActHide* self)
{
    if ((double)AiTimeSeconds() - self->m_pPed->lastHitTime < 0.20000000298023224) {
        return 1;
    }
    if (self->m_threatType != NAVPOINT_PED) {
        return 0;
    }

    const Vec3* position = PedPosition(self);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &self->m_threatPos, position);
    float distanceSquared = Vec3_LengthSquared_0060DA30(&offset);

    position = PedPosition(self);
    CAutoPed* threat = (CAutoPed*)self->m_threatPtr;
    float angle = __builtin_fabsf(AngleFromPedToPoint_004A73E0(threat, position));
    if (!(angle < 45.0f)) {
        return 0;
    }
    bool seesFurther = (((CPedPerception_t*)threat->perception)->bodyFlags & BODY_FLAG_200) != 0;
    if (!(seesFurther && distanceSquared < 64.0f) && !(distanceSquared < 36.0f)) {
        return 0;
    }

    CNavPoint pedPoint;
    CNavPoint_CNavPointPed_0049D060(&pedPoint, self->m_pPed);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &pedPoint.m_pos, &self->m_threatPos);
    return ColLine_t_TestWorld_004D5630(&line) == 0;
}

// ---- Seeking cover ----

// @fn 0x0047E0E0 eax(ecx,s0)
extern "C" CPedActCoverSeek* CPedActCoverSeek_CPedActCoverSeek_0047E0E0(CPedActCoverSeek* self, CAutoPed* ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->vtable = (void**)vt_CPedActCoverSeek_0063E4B0;
    ConstructNavPoint(&AT(CNavPoint, self, 0x24));
    ConstructNavPoint(&AT(CNavPoint, self, 0x40));
    ConstructNavPoint(&AT(CNavPoint, self, 0x5C));
    ClearVector(&AT(Vec4, self, 0x80));

    void* memory = Mem_Alloc_00580ED0(sizeof(CPedActGo));
    self->m_pGo = memory ? CPedActGo_Ctor_00474B60((CPedActGo*)memory, ped) : nullptr;
    self->m_type = ACT_COVER_SEEK;
    return self;
}

// Lets the go act keep its distance from the threat, in the wanted direction when Start got one.
// Else the direction is to the target (mode 0) or away from it (mode 1); other modes do nothing.
// @fn 0x0047E270 void(ecx)
extern "C" void CPedActCoverSeek_EnterGo_0047E270(CPedActCoverSeek* self)
{
    if (!ChangeState(self, COVERSEEK_GO)) {
        return;
    }
    AT(CNavNode*, self, 0x10) = CPedAct_GetPedNavigation_004742D0(self)->m_pCurrentNode;

    const CNavPoint* threat = &AT(CNavPoint, self, 0x24);
    if (!Vec3IsZero_0041A300(&self->m_dir)) {
        CPedActGo_StartWithDir_0047B9F0(self->m_pGo, threat, self->m_minDist, self->m_maxDist, &AT(Vec4, self, 0x80));
        CPedActGo_Restart_00476670(self->m_pGo, AT(int32_t, self, 0x7C));
        self->subAct = self->m_pGo;
        AT(int32_t, self, 0x94) = 0;
        return;
    }

    if (self->m_mode == 0 || self->m_mode == 1) {
        const Vec3* position = PedPosition(self);
        Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
        if (self->m_mode == 0) {
            Vec3_Sub_0060D830(&direction, &self->m_targetPos, position);
        } else {
            Vec3_Sub_0060D830(&direction, position, &self->m_targetPos);
        }
        Vec3Normalise_0041A840((Vec3*)&direction);
        self->subAct = self->m_pGo;
        CPedActGo_StartWithDir_0047B9F0(self->m_pGo, threat, self->m_minDist, self->m_maxDist, &direction);
        CPedActGo_Restart_00476670(self->m_pGo, AT(int32_t, self, 0x7C));
    }
    AT(int32_t, self, 0x94) = 0;
}

// Runs one move direction further on from where the ped is.
// @fn 0x0047E580 void(ecx)
extern "C" void CPedActCoverExit_EnterState4_0047E580(CPedActCoverExit* self)
{
    if (!ChangeState(self, COVEREXIT_STATE_4)) {
        return;
    }
    // Without a valid direction the original adds a null pointer.
    const Vec3* position = PedPosition(self);
    const Vec3* moveDirection = MoveDirection(self);
    Vec4 destination = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&destination, moveDirection, position);
    CNavTactics_MoveToPosition_004A0020(CPedAct_GetPedNavigation_004742D0(self), &destination);
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 2);
    CPedAct_GetPedMotion_004742E0(self)->m_speed = RUN_SPEED;
}

// Starts running to cover and aims at the target.
// @fn 0x0047E690 void(ecx,s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" void CPedActCoverSeek_Start_0047E690(CPedActCoverSeek* self, const CNavPoint* target, const CNavPoint* threat, int32_t mode,
                                                const Vec4* direction, float minCosine, float minDistance, float maxDistance, int32_t option)
{
    CNavPoint* ownTarget = &AT(CNavPoint, self, 0x40);
    CopyNavPoint(&AT(CNavPoint, self, 0x24), threat);
    CopyNavPoint(ownTarget, target);
    CopyNavPoint(&AT(CNavPoint, self, 0x5C), &AT(CNavPoint, CPedAct_GetPedNavigation_004742D0(self), 0x1B0));
    self->m_minCosine = minCosine;
    self->m_mode = mode;
    AT(int32_t, self, 0x7C) = option;
    AT(int32_t, self, 0x94) = 0;
    if (direction) {
        AT(Vec4, self, 0x80) = *direction;
    } else {
        ClearVector(&AT(Vec4, self, 0x80));
    }

    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 2);
    CPedMotion_SetFollowMode_0049A7B0(CPedAct_GetPedMotion_004742E0(self), 2);
    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    CPedAct_GetPedMotion_004742E0(self)->m_speed = RUN_SPEED;
    self->m_minDist = minDistance;
    self->m_maxDist = maxDistance;
    CCombat_t_SetTarget_00496090(CPedAct_GetPedMovement_00474300(self), ownTarget);
    self->m_state = COVERSEEK_STATE_0;
    CPedActCoverSeek_EnterGo_0047E270(self);
}

// ---- Hiding, continued ----

// Goes to a node. When the threat is a ped, the connections around it are closed while the path is made.
static void GoToHideNode(CPedActHide* self, GraphNode_t* node, PtrList_t* blockedConnections, float speed)
{
    if (self->m_threatType == NAVPOINT_PED) {
        PtrList_t_Clear_00605A80(blockedConnections);
        const Vec3* position = PedPosition(self);
        Vec4 toThreat = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toThreat, &self->m_threatPos, position);
        Normalize((Vec3*)&toThreat);
        GraphNode_t* threatNode = CAutoPed_GetCurrentNavNode_0051D480((CAutoPed*)self->m_threatPtr);
        GraphNode_t_BlockConnectionsInCone_0041B200(threatNode, 5.0f, threatNode, &toThreat, -0.175f, blockedConnections);
    }

    CNavTactics_GoToNode_0049D980(CPedAct_GetPedNavigation_004742D0(self), node, nullptr);
    CNavTactics* navigation = CPedAct_GetPedNavigation_004742D0(self);
    CallThis<void>(VFUNC(navigation, 0x04), navigation);
    if (self->m_threatType == NAVPOINT_PED) {
        Graph_UnblockConnections_004382C0(blockedConnections);
    }

    CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    CPedAct_GetPedMotion_004742E0(self)->m_speed = speed;
    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 2);
    CPedMotion_SetFollowMode_0049A7B0(CPedAct_GetPedMotion_004742E0(self), 2);
}

// Runs to a node to get away from the threat.
// @fn 0x0047E7E0 void(ecx,s0)
extern "C" void CPedActHide_EnterEvade_0047E7E0(CPedActHide* self, GraphNode_t* node)
{
    if (ChangeState(self, HIDE_EVADE)) {
        GoToHideNode(self, node, &g_EvadeBlockedConnections_006EAD84, RUN_SPEED);
    }
}

// Unblocks the nodes whose time has run out, by building the arrays and the list again.
// @fn 0x0047E990 void(ecx)
extern "C" void CPedActHide_ExpireBlockedNodes_0047E990(CPedActHide* self)
{
    g_NumKeptBlocked_006EAD80 = 0;
    if (self->m_numBlocked == 0) {
        return;
    }

    float now = AiTimeSeconds();
    bool anyExpired = false;
    uint32_t numKept = 0;
    for (uint32_t i = 0; i < (uint32_t)self->m_numBlocked; i++) {
        if (self->m_blockedUntil[i] > now) {
            g_KeptBlockedUntil_006EAD60[numKept] = self->m_blockedUntil[i];
            g_KeptBlockedNodes_006EAD40[numKept] = (GraphNode_t*)self->m_blockedNodes[i];
            numKept++;
        } else {
            anyExpired = true;
        }
    }
    g_NumKeptBlocked_006EAD80 = numKept;
    if (!anyExpired) {
        return;
    }

    self->m_numBlocked = numKept;
    PtrList_t* list = &self->m_blockedList;
    list->cursor = list->head;
    while (list->head) {
        LinkedList_t_Remove_004EBA80(list, list->head);
    }
    list->count = 0;
    list->head = nullptr;
    list->tail = nullptr;
    list->cursor = nullptr;
    for (uint32_t i = 0; i < g_NumKeptBlocked_006EAD80; i++) {
        self->m_blockedUntil[i] = g_KeptBlockedUntil_006EAD60[i];
        self->m_blockedNodes[i] = g_KeptBlockedNodes_006EAD40[i];
        PtrList_t_PushFront_00556F10(list, g_KeptBlockedNodes_006EAD40[i]);
    }
}

// The nearest node to hide at that is not blocked or taken and that the threat cannot see.
// Null when there is none, and when the threat is too close.
// @fn 0x0047ED90 eax(ecx)
extern "C" void* CPedActHide_FindHidePlace_0047ED90(CPedActHide* self)
{
    const Vec3* position = PedPosition(self);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &self->m_threatPos, position);
    if (Vec3_LengthSquared_0060DA30(&offset) < 3.0f) {
        return nullptr;
    }

    PtrList_t excluded = {0, nullptr, nullptr, nullptr};
    ListAppendAll_007CD120(&excluded, &self->m_blockedList);
    ListAppendAll_007CD120(&excluded, &g_OccupiedNavNodes_006EAF1C);
    void* node = CNavTactics_FindNearestListedNode_0049E700(CPedAct_GetPedNavigation_004742D0(self), &AT(CNavPoint, self, 0x18),
                                                            self->m_searchDist, &excluded);
    if (!CPedActHide_IsLineToThreatBlocked_0047DEF0(self, node)) {
        node = nullptr;
    }
    PtrList_t_Clear_00605A80(&excluded);
    return node;
}

// The data at the list's cursor, which moves on; null at the end.
static void* NextData(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    list->cursor = node->next;
    return node->data;
}

// Keeps the ped from hiding at a dark node, and at the dark nodes next to it.
// @fn 0x0047EE60 void(ecx,s0)
extern "C" void CPedActHide_BlockNode_0047EE60(CPedActHide* self, GraphNode_t* node)
{
    if (!GraphNode_t_IsDark_0041A3D0(node) || self->m_numBlocked == MAX_BLOCKED_NODES) {
        return;
    }
    for (uint32_t i = 0; i < (uint32_t)self->m_numBlocked; i++) {
        if (self->m_blockedNodes[i] == node) {
            return;
        }
    }

    self->m_blockedNodes[self->m_numBlocked] = node;
    self->m_blockedUntil[self->m_numBlocked] = (float)(AiTimeSeconds() + 60.0);
    cLinkedList_t_Append_007B7970(&self->m_blockedList, node);
    if (++self->m_numBlocked == MAX_BLOCKED_NODES) {
        return;
    }

    PtrList_t neighbours = {0, nullptr, nullptr, nullptr};
    GraphNode_t_CollectDarkNeighbours_007AAA20(node, &neighbours);
    neighbours.cursor = neighbours.head;
    while (void* neighbour = NextData(&neighbours)) {
        // Bug in the original: the 60 seconds are not added here, so these expire at once.
        self->m_blockedNodes[self->m_numBlocked] = neighbour;
        self->m_blockedUntil[self->m_numBlocked] = AiTimeSeconds();
        cLinkedList_t_Append_007B7970(&self->m_blockedList, neighbour);
        if (++self->m_numBlocked == MAX_BLOCKED_NODES) {
            break;
        }
    }
    PtrList_t_Clear_00605A80(&neighbours);
}

// Heads for a hiding place and blocks that node for later searches. The speed starts at 0: the update
// (0047FEA0) keeps the ped standing until m_stateEnd, 0.2 seconds from now, and only then lets it run.
// @fn 0x0047F210 void(ecx,s0)
extern "C" void CPedActHide_EnterState4_0047F210(CPedActHide* self, GraphNode_t* node)
{
    if (!ChangeState(self, HIDE_STATE_4)) {
        return;
    }
    GoToHideNode(self, node, &g_State4BlockedConnections_006EAD94, 0.0f);
    CPedActHide_BlockNode_0047EE60(self, node);
    self->m_stateEnd = (float)(AiTimeSeconds() + 0.20000000298023224);
}

// ---- Leaving cover ----

// Whether the ped is too far from the threat and still getting further away, or too near and
// getting nearer. Without a move direction the original passes a null pointer to the dot product.
static bool IsLeavingDistanceRange(CPedActCoverExit* self, const Vec4* toThreat, float distance)
{
    if (distance > AT(float, self, 0x20) && Vec3_Dot_0060D8E0((const Vec3*)toThreat, MoveDirection(self)) < 0.0f) {
        return true;
    }
    return distance < AT(float, self, 0x1C) && Vec3_Dot_0060D8E0((const Vec3*)toThreat, MoveDirection(self)) > 0.0f;
}

// Backing away from the target, until there is a node to go to.
// @fn 0x0047FB90 void(ecx)
extern "C" void CPedActCoverExit_UpdateState3_0047FB90(CPedActCoverExit* self)
{
    void* node = CPedActCoverExit_FindExitNode_0047EFE0(self, 1, -1.0f);
    if (node) {
        CPedActCoverExit_EnterMoveToNode_0047D9A0(self, node);
        return;
    }

    const Vec3* position = PedPosition(self);
    Vec4 toThreat = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toThreat, &self->m_threatPos, position);
    float distance = Vec3_Length_0060DA40((Vec3*)&toThreat);
    if (AT(int32_t, CPedAct_GetPedNavigation_004742D0(self), 0x448) != 0 || IsLeavingDistanceRange(self, &toThreat, distance)) {
        CPedActCoverExit_EnterFailed_0047DBA0(self);
        return;
    }
    if (HasArrived(self)) {
        CPedActCoverExit_EnterDone_0047DB60(self);
        return;
    }
    if (!CCombat_t_UpdateLineOfFire_0041E223(CPedAct_GetPedMovement_00474300(self))) {
        CPedActCoverExit_EnterState4_0047E580(self);
        return;
    }
    CNavTactics_BackAwayFrom_0049FE30(CPedAct_GetPedNavigation_004742D0(self), &self->m_targetPos, 5.0f);
}

// Running to the target, until there is a node to go to or the line of fire is lost.
// @fn 0x0047FD30 void(ecx)
extern "C" void CPedActCoverExit_UpdateState2_0047FD30(CPedActCoverExit* self)
{
    void* node = CPedActCoverExit_FindExitNode_0047EFE0(self, 1, -1.0f);

    const Vec3* position = PedPosition(self);
    Vec4 toThreat = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toThreat, &self->m_threatPos, position);
    float distance = Vec3_Length_0060DA40((Vec3*)&toThreat);
    if (node) {
        CPedActCoverExit_EnterMoveToNode_0047D9A0(self, node);
        return;
    }
    if (IsLeavingDistanceRange(self, &toThreat, distance)) {
        CPedActCoverExit_EnterFailed_0047DBA0(self);
        return;
    }
    if (!HasArrived(self)) {
        AT(float, CPedAct_GetPedMovement_00474300(self), 0x38) = 0.0f;
        if (CCombat_t_UpdateLineOfFire_0041E223(CPedAct_GetPedMovement_00474300(self))) {
            return;
        }
    }
    CPedActCoverExit_EnterDone_0047DB60(self);
}

// ---- Gun combat from cover ----

// Leaves cover towards the target's nav point while the target itself is known. When only a last
// position is known: towards the point at +3C, or the target ped when that point is unset.
// @fn 0x00480F00 void(ecx,s0,s1,s2)
extern "C" void CPedActGunCoverCombat_EnterCoverExit_00480F00(CPedActGunCoverCombat* self, int32_t mode, float dirCosine, const Vec4* direction)
{
    ChangeGunCoverState(self, GUNCOVER_COVER_EXIT);
    CPedActCoverExit* exit = self->m_pCoverExit;
    CAutoPed* ped = self->m_pPed;
    self->subAct = exit;

    CNavPoint* threat = &AT(CNavPoint, self, 0x20);
    CNavPoint* point = &AT(CNavPoint, self, 0x3C);
    if (LastTargetPosType(ped) == NAVPOINT_PED) {
        CallThis<void>(VFUNC(exit, 0x18), exit, &AT(CNavPoint, ped, 0xF90), threat, mode, direction);
    } else if (point->type == NAVPOINT_NONE) {
        CallThis<void>(VFUNC(exit, 0x1C), exit, ped->target, threat, mode, direction);
    } else {
        CallThis<void>(VFUNC(exit, 0x18), exit, point, threat, mode, direction);
    }

    AT(float, self->m_pCoverExit, 0x78) = dirCosine;
    AT(float, self->m_pCoverExit, 0x1C) = (float)((double)self->param9C + 1.0);
    AT(float, self->m_pCoverExit, 0x20) = (float)((double)self->m_maxDist - 1.0);
    self->m_stateEnd = (float)(AiTimeSeconds() + 0.5);
}

// Leaves cover, as close as 1.3 units: towards the cover point when only the target's last position
// is known, else towards the target's nav point. Crouches unless the target is far away.
// @fn 0x00481000 void(ecx,s0,s1,s2)
extern "C" void CPedActGunCoverCombat_EnterCoverExitNear_00481000(CPedActGunCoverCombat* self, int32_t mode, float dirCosine, const Vec4* direction)
{
    ChangeGunCoverState(self, GUNCOVER_COVER_EXIT_NEAR);
    CPedActCoverExit* exit = self->m_pCoverExit;
    CAutoPed* ped = self->m_pPed;
    self->subAct = exit;

    CNavPoint* threat = &AT(CNavPoint, self, 0x20);
    CNavPoint* cover = &AT(CNavPoint, self, 0x58);
    if (LastTargetPosType(ped) != NAVPOINT_PED && cover->type != NAVPOINT_NONE) {
        CallThis<void>(VFUNC(exit, 0x18), exit, cover, threat, mode, direction);
    } else {
        CallThis<void>(VFUNC(exit, 0x18), exit, &AT(CNavPoint, ped, 0xF90), threat, mode, direction);
    }

    AT(float, self->m_pCoverExit, 0x78) = dirCosine;
    AT(float, self->m_pCoverExit, 0x1C) = 1.3f;
    AT(float, self->m_pCoverExit, 0x20) = (float)((double)self->m_maxDist - 1.0);
    self->m_stateEnd = (float)(AiTimeSeconds() + 0.5);

    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 2);
    CPedMotion_SetFollowMode_0049A7B0(CPedAct_GetPedMotion_004742E0(self), 2);
    if (CPedAct_GetPedPerception_00474320(self)->targetInfo.distance > 18.0f) {
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 0;
    } else {
        CPedAct_GetPedMotion_004742E0(self)->m_crouch = 1;
    }
    CPedAct_GetPedMotion_004742E0(self)->m_speed = RUN_SPEED;
    // Replaces the end set above: this state has no minimum time.
    self->m_stateEnd = (float)(AiTimeSeconds() + 0.0);
}

// Two of these are embedded in the peek act (?): an eye position and a direction or end point.
struct PeekView {
    Vec4 position;
    float unknown10[2];
    Vec4 vector18;
};
MH2_SIZE(PeekView, 0x28);

static void ConstructPeekView(PeekView* view)
{
    ClearVector(&view->position);
    view->unknown10[0] = 0.0f;
    view->unknown10[1] = 0.0f;
    ClearVector(&view->vector18);
}

// @fn 0x004813E0 eax(ecx,s0)
extern "C" CPedActPeek* CPedActPeek_CPedActPeek_004813E0(CPedActPeek* self, CAutoPed* ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->vtable = (void**)vt_CPedActPeek_0063E564;
    ConstructNavPoint(&AT(CNavPoint, self, 0x14));
    ConstructNavPoint(&AT(CNavPoint, self, 0x30));
    ClearVector(&AT(Vec4, self, 0x4C));
    ClearVector(&AT(Vec4, self, 0x5C));
    ConstructPeekView(&AT(PeekView, self, 0x8C));
    ConstructPeekView(&AT(PeekView, self, 0xB4));
    self->m_type = ACT_PEEK;
    return self;
}

// @fn 0x00481540 eax(ecx,s0)
extern "C" CPedActGunCoverCombat* CPedActGunCoverCombat_CPedActGunCoverCombat_00481540(CPedActGunCoverCombat* self, CAutoPed* ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->vtable = (void**)vt_CPedActGunCoverCombat_0063E538;
    ConstructNavPoint(&AT(CNavPoint, self, 0x20));
    ConstructNavPoint(&AT(CNavPoint, self, 0x3C));
    ConstructNavPoint(&AT(CNavPoint, self, 0x58));
    ConstructNavPoint(&AT(CNavPoint, self, 0xB8));
    ConstructNavPoint(&AT(CNavPoint, self, 0xDC));

    void* memory = Mem_Alloc_00580ED0(sizeof(CPedActCoverSeek));
    self->m_pCoverSeek = memory ? CPedActCoverSeek_CPedActCoverSeek_0047E0E0((CPedActCoverSeek*)memory, ped) : nullptr;
    memory = Mem_Alloc_00580ED0(sizeof(CPedActCoverExit));
    self->m_pCoverExit = memory ? CPedActCoverExit_CPedActCoverExit_0047E4C0((CPedActCoverExit*)memory, ped) : nullptr;
    memory = Mem_Alloc_00580ED0(sizeof(CPedActPeek));
    self->m_pPeek = memory ? CPedActPeek_CPedActPeek_004813E0((CPedActPeek*)memory, ped) : nullptr;
    self->m_type = ACT_GUN_COVER_COMBAT;
    return self;
}

// Peeks out of cover at the ped's target, from a point found by a collision test.
// @fn 0x004816E0 void(ecx,s0,s1)
extern "C" void CPedActGunCoverCombat_EnterPeek_004816E0(CPedActGunCoverCombat* self, ColResult_t* peekPoint, const Vec4* direction)
{
    Vec4 peekDirection = *direction;
    ChangeGunCoverState(self, GUNCOVER_PEEK);
    self->subAct = self->m_pPeek;
    Normalize((Vec3*)&peekDirection);

    CNavPoint target;
    CNavPoint_CNavPointPed_0049D060(&target, self->m_pPed->target);
    CPedActPeek* peek = self->m_pPeek;
    CallThis<void>(VFUNC(peek, 0x18), peek, peekPoint, &AT(Vec4, peekPoint, 0x10), &peekDirection, &target);

    CPedMotion_SetArriveDistancesTight_0049A790(CPedAct_GetPedMotion_004742E0(self), 1);
    CPedMotion_SetFollowMode_0049A7B0(CPedAct_GetPedMotion_004742E0(self), 1);
    CPedAct_GetPedMotion_004742E0(self)->m_speed = RUN_SPEED;
    self->m_stateEnd = 0.0f;
}

// Waits for the cover-exit act to end. While it runs to a target whose place is not known, the ped
// aims at head height over the next node of its path, if that is in front of it.
// @fn 0x00481820 void(ecx)
extern "C" void CPedActGunCoverCombat_UpdateCoverExit_00481820(CPedActGunCoverCombat* self)
{
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 1;
    int32_t exitState = self->m_pCoverExit->m_state;
    if (exitState == COVEREXIT_DONE) {
        CPedActGunCoverCombat_EnterWait_00481180(self);
        return;
    }
    if (exitState == COVEREXIT_FAILED) {
        CPedActGunCoverCombat_EnterFailed_00481230(self);
        return;
    }
    if (exitState != COVEREXIT_GO_TO_TARGET || LastTargetPosType(self->m_pPed) == NAVPOINT_PED) {
        return;
    }
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x13C) = 0;

    // Close to the first node of the path already: look at the one after it.
    Vec4 aimPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    if (CPedAct_GetPedNavigation_004742D0(self)->m_moveDist < 2.3f) {
        if (CNavigation_GetSecondPathNode_0049B290(CPedAct_GetPedNavigation_004742D0(self))) {
            aimPosition = *(const Vec4*)CNavigation_GetSecondPathNode_0049B290(CPedAct_GetPedNavigation_004742D0(self));
        }
    } else if (CNavigation_GetFirstPathNode_004031F6(CPedAct_GetPedNavigation_004742D0(self))) {
        aimPosition = *(const Vec4*)CNavigation_GetFirstPathNode_004031F6(CPedAct_GetPedNavigation_004742D0(self));
    }
    if (Vec3IsZero_0041A300((Vec3*)&aimPosition)) {
        CCombat_t_ClearTarget_00494860(CPedAct_GetPedMovement_00474300(self));
        return;
    }

    Vec4 toNode;
    Vec3Sub_00415CA0(&toNode, &aimPosition, PedPosition(self));
    if (Vec3IsZero_0041A300((Vec3*)&toNode)) {
        return;
    }
    Vec3Normalise_0041A840((Vec3*)&toNode);
    uint8_t* frame = AT(uint8_t*, self->m_pPed->clump, 0x0);
    if (Vec3_Dot_0060D8E0((Vec3*)&toNode, &AT(Vec3, frame, 0x60)) > 0.5f) {
        aimPosition.y = (float)((double)aimPosition.y - 1.0 + 1.83f);
        CCombat_t_SetTargetPosition_00496B00(CPedAct_GetPedMovement_00474300(self), (Vec3*)&aimPosition);
    }
}
