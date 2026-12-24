// The peds' acts, continued: updates and starts of the goto, intercept, use, patrol, go, evade, peek
// and cover exit acts, plus a few tests of a ped against its target used by the combat acts.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIContactInfo_t.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/CNavLine.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedActCoverExit.h"
#include "mh2/classes/CPedActEvade.h"
#include "mh2/classes/CPedActFindSpace.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGoto.h"
#include "mh2/classes/CPedActGroupNav.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActHide.h"
#include "mh2/classes/CPedActIntercept.h"
#include "mh2/classes/CPedActPatrol.h"
#include "mh2/classes/CPedActPeek.h"
#include "mh2/classes/CPedActUse.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CRelativePerception_t.h"
#include "mh2/classes/CSquad.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_LeaderMemoryManager_t.h"

// CPedAct::m_type
enum PedActType : int32_t {
    kActIntercept = 4,
    kActFindSpace = 9,
    kActHide = 0x19,
    kActPeek = 0x1A,
};

// CNavPoint::type and CNavigation::m_destType
enum NavPointType : int32_t {
    kNavPointPed = 0,
    kNavPointPosition = 3,
    kNavPointNone = 6,
};

enum {
    kPedFlag10000 = 0x10000,
    kPedFlag20000 = 0x20000,
    kSightLevelNone = 9,
    kActStateGunCover = 0x12,  // CAutoPed::actState
};

// One stop of a patrol path.
struct PatrolWaitPoint {
    void* node;
    uint8_t unk_4[0x14];
    int32_t forward;  // walking direction it counts for, as CPedActPatrol::m_direction
};
MH2_OFFSET(PatrolWaitPoint, forward, 0x18);

extern "C" {
void* CPedAct_Ctor_00474350(CPedAct* self, word_t ped);
void* CPedActGo_Ctor_00474B60(CPedActGo* self, word_t ped);
word_t CPedAct_GetPedNavigation_004742D0(CPedAct* self);
word_t CPedAct_GetPedMotion_004742E0(CPedAct* self);
word_t CPedAct_GetPedMovement_00474300(CPedAct* self);
word_t Sub_00474330(CPedAct* self);  // the ped's current squad
word_t Sub_00474340(CPedAct* self);  // the ped's squad controller
CPedActGunCoverCombat* CPedActController_GetGunCoverCombatAct_00474A70(CPedActController* self);
void CPedActGo_StartTowards_00476780(CPedActGo* self, const Vec3* direction, word_t a2);
void CPedActGoto_StopIfPassedTarget_004781A0(CPedActGoto* self);
int32_t CPedActHide_IsNearHidePlace_0047DE80(CPedActHide* self);
word_t Sub_004813D0();
CPedAct* FindInList_0051D390(CPedAct* first, int32_t type);

void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
word_t CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);

void CPedMotion_SetArriveRadius_00499D60(CPedMotion* self, float radius);
void CPedMotion_SetArriveDistances_00499DA0(CPedMotion* self, float radius, int32_t slack);
void CPedMotion_SetArriveDistancesDefault_004269DC(CPedMotion* self, int32_t shorter);
void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t slack);
void CPedMotion_SetFollowMode_0049A7B0(CPedMotion* self, int32_t slack);

word_t CNavigation_IsNodeInPath_0049AFF0(CNavigation* self, word_t node);
void* CNavigation_GetFirstPathNode_004031F6(CNavigation* self);
float CNavTactics_ChaseTarget_0049F730(CNavTactics* self, CAutoPed* target);
int32_t CNavTactics_GetSeparationOffset_004A0670(CNavTactics* self, float distance, Vec4* offset, CAutoPed** nearest,
                                                 PtrList_t* peds);
int32_t CSquad_RemoveMember_004A1560(CSquad* self, CAutoPed* member);
int32_t CPedSpace_IsLineBlockedByPed_004A2C70(CPedSpace* self, const Vec4* to, void* ignored);

void CCombat_t_ClearTarget_00494860(CCombat_t* self);
word_t CCombat_t_IsAttackDecisionActive_00494AF0(CCombat_t* self);
void CCombat_t_SetTarget_00496090(CCombat_t* self, const CNavPoint* point);
int32_t CCombat_t_UpdateLineOfFire_0041E223(CCombat_t* self);
int32_t CMeleeTraits_RollChance130_0046E930(CMeleeTraits* self);

word_t cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, CAutoPed* ped);
CEntity* cAI_IdentifierManager_t_GetEntity_0042C222(cAI_IdentifierManager_t* self, AIEntity_t* aiEntity);
word_t CEntity_GetAiIdentifier_00411442(CEntity* entity);
AIContactInfo_t* cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(cAI_LeaderMemoryManager_t* self, int32_t leaderId,
                                                                 int32_t enemyId, AIContactInfo_t* info);
void AIContactInfo_t_ClearValid_00427130(AIContactInfo_t* self);
void DeleteAIContactInfo_004AF830(AIContactInfo_t* info);
uint8_t AIEntity_t_GetPackMembers_00420C20(AIEntity_t* self, int32_t* ids);
int32_t AIEntity_t_GetSightLevel_00420CD0(AIEntity_t* self, int32_t targetId);

void GraphNode_t_BlockConnectionsInCone_0041B200(GraphNode_t* self, float distance, GraphNode_t* origin,
                                                 Vec3* direction, float minCosine, PtrList_t* blocked);
void Graph_UnblockConnections_004382C0(PtrList_t* connections);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const void* start, const void* end);
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
int32_t Line_TestSphere_004D7D00(ColLine_t* line, ColSphere_t* sphere);
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
int32_t ColSphere_t_FindEntityHits_004DE2E0(ColSphere_t* self, uint32_t skipClasses, int32_t boundsOnly);

word_t Mem_Alloc_00580ED0(word_t size);
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void PtrList_t_Clear_00605A80(PtrList_t* self);

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
void Vec3_Cross_0060D910(Vec3* out, const Vec3* a, const Vec3* b);
float Vec3_Length_0060DA40(const Vec3* v);
int32_t Vec3IsZero_0041A300(const Vec3* self);
void Vec3Normalise_0041A840(Vec3* self);
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
void* VectorScale_00430900(void* out, const void* v, float scale);
float AngleBetweenVectorsDeg_00422760(const Vec3* a, const Vec3* b);

void CPedActGo_ComputeDirection_00478C10(CPedActGo* self);
int32_t CPedActPeek_IsPositionTaken_0047A620(CPedActPeek* self, const Vec4* position);
int32_t CPedActPeek_IsLineBlockedByPeeker_0047A700(CPedActPeek* self, ColLine_t* line);

extern uint32_t g_GameTimeMs_006ECE6C;
extern const Vec4 g_AxisY_006B3228;
extern PtrList_t g_BlockedConnections_006EAD00;
extern PtrList_t g_PeekingPeds_006EAD10;
extern PtrList_t g_GotoPeds_006EAD30;
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern AIEntity_t* g_AiEntities_006E5B74[65];  // by AI id
extern AIContactInfo_t g_AiContactInfo_006E4AFC;
extern cAI_LeaderMemoryManager_t g_AiLeaderMemoryManager_006E6D80;
extern CMeleeTraits g_MeleeTraits_006E7B80[33];

extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CPedActFindSpace_0063E364[];
}
// @abi 0x00474350 eax(ecx,s0)
// @abi 0x00474B60 eax(ecx,s0)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474330 eax(ecx)
// @abi 0x00474340 eax(ecx)
// @abi 0x00474A70 eax(ecx)
// @abi 0x00476780 void(ecx,s0,s1)
// @abi 0x004781A0 void(ecx)
// @abi 0x0047DE80 eax(ecx)
// @abi 0x004813D0 eax()
// @abi 0x0051D390 eax(s0,s1)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x0051D480 eax(ecx)
// @abi 0x00499D60 void(ecx,s0)
// @abi 0x00499DA0 void(ecx,s0,s1)
// @abi 0x004269DC void(ecx,s0)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x0049A7B0 void(ecx,s0)
// @abi 0x0049AFF0 eax(ecx,s0)
// @abi 0x004031F6 eax(ecx)
// @abi 0x0049F730 st0(ecx,s0)
// @abi 0x004A0670 eax(ecx,s0,s1,s2,s3)
// @abi 0x004A1560 eax(ecx,s0)
// @abi 0x004A2C70 eax(ecx,s0,s1)
// @abi 0x00494860 void(ecx)
// @abi 0x00494AF0 eax(ecx)
// @abi 0x00496090 void(ecx,s0)
// @abi 0x0041E223 eax(ecx)
// @abi 0x0046E930 eax(ecx)
// @abi 0x0042C190 eax(ecx,s0)
// @abi 0x0042C222 eax(ecx,s0)
// @abi 0x00411442 eax(s0)
// @abi 0x00435160 eax(ecx,s0,s1,s2)
// @abi 0x00427130 void(ecx)
// @abi 0x004AF830 void(s0)
// @abi 0x00420C20 al(ecx,s0)
// @abi 0x00420CD0 eax(ecx,s0)
// @abi 0x0041B200 void(ecx,s0,s1,s2,s3,s4)
// @abi 0x004382C0 void(s0)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x00414CD0 void(ecx)
// @abi 0x004D7D00 eax(s0,s1)
// @abi 0x0043EA00 eax(ecx,s0,s1)
// @abi 0x004DE2E0 eax(ecx,s0,s1)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060D910 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A840 void(ecx)
// @abi 0x00580390 void(ecx,s0,s1)
// @abi 0x00430900 eax(s0,s1,s2)
// @abi 0x00422760 st0(ecx,s0)

// Virtual functions of the acts, by vtable offset.
static void Act_Update(CPedAct* act) { CallThis<void>(VFUNC(act, 0x4), act); }
static void Act_Restart(CPedAct* act) { CallThis<void>(VFUNC(act, 0x28), act); }
static void Act_UpdateGroupNav(CPedAct* act) { CallThis<void>(VFUNC(act, 0x2C), act); }

static CPedMotion* Motion(CPedAct* act)
{
    return (CPedMotion*)CPedAct_GetPedMotion_004742E0(act);
}

static CNavTactics* Navigation(CPedAct* act)
{
    return (CNavTactics*)CPedAct_GetPedNavigation_004742D0(act);
}

static CCombat_t* Combat(CPedAct* act)
{
    return (CCombat_t*)CPedAct_GetPedMovement_00474300(act);
}

// Whether the ped is within the arrive radius of where it is going.
static int32_t Navigation_HasArrived(CNavigation* navigation)
{
    return CallThis<int32_t>(VFUNC(navigation, 0x18), navigation);
}

static void* DestinationTarget(const CNavigation* navigation)
{
    return navigation->m_destType == kNavPointNone ? nullptr : navigation->m_pDestTarget;
}

// The point the ped itself is at.
static CNavPoint* OwnPoint(CNavigation* navigation)
{
    return &AT(CNavPoint, navigation, 0x1B0);
}

// Direction of the line the ped is moving along, null when it has no length.
static const Vec3* MoveDirection(CNavigation* navigation)
{
    CNavLine* line = &AT(CNavLine, navigation, 0x1DC);
    return line->length > 0.0f ? &line->direction : nullptr;
}

// Target of a CPedActGo; for the evade act the thing it runs from.
static CNavPoint* TargetPoint(CPedActGo* act)
{
    return &AT(CNavPoint, act, 0x28);
}

// Axes and position of an entity.
static const Vec4* FrameRow(const CEntity* entity, int32_t offset)
{
    return &AT(const Vec4, AT(uint8_t*, entity->clump, 0), offset);
}
static const Vec4* RightAxis(const CEntity* entity) { return FrameRow(entity, 0x40); }
static const Vec4* UpAxis(const CEntity* entity) { return FrameRow(entity, 0x50); }
static const Vec4* ForwardAxis(const CEntity* entity) { return FrameRow(entity, 0x60); }
static const Vec4* Position(const CEntity* entity) { return FrameRow(entity, 0x70); }

static CPedPerception_t* Perception(CAutoPed* ped)
{
    return (CPedPerception_t*)ped->perception;
}

// Stored as a float by the original before it is used.
static float GameTimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

static Vec3* AsVec3(Vec4* v)
{
    return (Vec3*)v;
}

static void ScaleToUnitLength(Vec4* v)
{
    float scale = (float)(1.0 / Vec3_Length_0060DA40(AsVec3(v)));
    Vec3_Scale_0060D860(AsVec3(v), AsVec3(v), scale);
}

static bool IsTiny(float value)
{
    return __builtin_fabsf(value) <= 1e-05f;
}

static void NormaliseUnlessTiny(Vec4* v)
{
    if (!(IsTiny(v->x) && IsTiny(v->y) && IsTiny(v->z))) {
        ScaleToUnitLength(v);
    }
}

// Walks a pointer list with its built-in cursor; null at the end.
static void* PtrList_Next(PtrList_t* list)
{
    PtrListNode_t* entry = list->cursor;
    if (!entry) {
        return nullptr;
    }
    void* data = entry->data;
    list->cursor = entry->next;
    return data;
}

static void* PtrList_First(PtrList_t* list)
{
    list->cursor = list->head;
    return PtrList_Next(list);
}

// An embedded nav point that leads nowhere.
static void InitNavPoint(CNavPoint* point)
{
    point->posW = 0.0f;
    point->m_pos.z = 0.0f;
    point->m_pos.y = 0.0f;
    point->m_pos.x = 0.0f;
    point->vtable = (void**)vt_CNavPoint_0063E214;
    point->type = kNavPointNone;
    point->reference = nullptr;
}

// Copies everything but posW, as the class's assignment does.
static void AssignNavPoint(CNavPoint* to, const CNavPoint* from)
{
    to->m_pos.x = from->m_pos.x;
    to->m_pos.y = from->m_pos.y;
    to->m_pos.z = from->m_pos.z;
    to->type = from->type;
    to->reference = from->reference;
}

// Works out where the ped's head is and where it will be when it has leaned out: above it when the
// value at +60 is 1, else to the side of the wall it is at.
// @fn 0x00477230 void(ecx)
extern "C" void CPedActPeek_ComputePeekEye_00477230(CPedActPeek* self)
{
    Vec4* eye = &AT(Vec4, self, 0x8C);
    *eye = *Position(self->m_pPed);
    eye->y += 1.2f;

    Vec4 peek = {0.0f, 0.0f, 0.0f, 0.0f};
    CAutoPed* ped = self->m_pPed;
    if (AT(float, self, 0x60) == 1.0f) {
        Vec3_Add_0060D800(&peek, Position(ped), UpAxis(ped));
    } else if (ped->pedFlags & kPedFlag10000) {
        CPed_SetPedFlag_004F95C0(ped, kPedFlag20000, 0);
        Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(AsVec3(&side), (const Vec3*)RightAxis(self->m_pPed), 0.7f);
        Vec3_Add_0060D800(&peek, Position(self->m_pPed), &side);
    } else {
        CPed_SetPedFlag_004F95C0(ped, kPedFlag10000, 0);
        Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(AsVec3(&side), (const Vec3*)RightAxis(self->m_pPed), 1.0f);
        Vec3_Sub_0060D830(&peek, Position(self->m_pPed), &side);
    }

    Vec4* peekEye = &AT(Vec4, self, 0xB4);
    peekEye->x = peek.x;
    AT(int32_t, self, 0xDC) = 1;
    peekEye->y = peek.y + 1.2f;
    peekEye->z = peek.z;
    peekEye->w = peek.w;
}

// @fn 0x00477420 eax(ecx,s0)
extern "C" CPedActFindSpace* CPedActFindSpace_CPedActFindSpace_00477420(CPedActFindSpace* self, word_t ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->vtable = (void**)vt_CPedActFindSpace_0063E364;
    InitNavPoint(&AT(CNavPoint, self, 0x20));
    InitNavPoint(&AT(CNavPoint, self, 0x3C));
    AT(float, self, 0x64) = 0.0f;
    AT(float, self, 0x60) = 0.0f;
    AT(float, self, 0x5C) = 0.0f;
    AT(float, self, 0x58) = 0.0f;
    InitNavPoint(&AT(CNavPoint, self, 0x6C));

    CPedActGo* go = (CPedActGo*)Mem_Alloc_00580ED0(sizeof(CPedActGo));
    self->m_pGo = go ? (CPedActGo*)CPedActGo_Ctor_00474B60(go, ped) : nullptr;
    self->m_type = kActFindSpace;
    return self;
}

// Whether the nearest ped within the distance is moving itself, is close by, and this ped is heading
// straight at it: its movement is opposite to the offset that would separate them.
// @fn 0x00478010 eax(ecx,s0)
extern "C" int32_t CPedActGoto_HasPassedTarget_00478010(CPedActGoto* self, float distance)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    CAutoPed* other = nullptr;
    if (!CNavTactics_GetSeparationOffset_004A0670(Navigation(self), distance, &offset, &other, nullptr)) {
        return 0;
    }
    if (other->motion->m_speed_34 == 0.0f) {
        return 0;
    }
    if (!MoveDirection(Navigation(self))) {
        return 0;
    }

    const Vec3* otherPosition = &OwnPoint((CNavigation*)other->navigation)->m_pos;
    Vec4 fromOther = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromOther, &OwnPoint(Navigation(self))->m_pos, otherPosition);
    float gap = Vec3_Length_0060DA40(AsVec3(&fromOther));

    Vec3Normalise_0041A840(AsVec3(&offset));
    float facing = Vec3_Dot_0060D8E0(AsVec3(&offset), MoveDirection(Navigation(self)));
    if (self->m_state == 5) {
        return gap < 2.5f && facing < -0.87f;
    }
    return gap < 1.7f && facing < -0.965f;
}

// @fn 0x004783C0 void(ecx)
extern "C" void CPedActIntercept_Update_004783C0(CPedActIntercept* self)
{
    if (Navigation(self)->m_isStuck != 0 && self->m_state != 3) {
        // Stuck: wait, longer when already at the node it is going to.
        self->m_state = 3;
        CNavigation* navigation = Navigation(self);
        void* node = navigation->m_nodePointType == kNavPointNone ? nullptr : navigation->m_nodePointPtr;
        if (node == DestinationTarget(Navigation(self))) {
            self->m_endTime = (float)(GameTimeSeconds() + 3.0);
        } else {
            self->m_endTime = (float)(GameTimeSeconds() + (double)0.01f);
        }
    }

    switch (self->m_state) {
    case 0:
        Act_UpdateGroupNav(self);
        break;

    case 2: {
        if (AT(int32_t, self, 0x64) != 0) {
            Act_Update((CPedAct*)self->m_pGroupNav);
        } else if ((uint32_t)((CSquad*)Sub_00474330(self))->dirty > 1) {  // the number of sorted members
            CAutoPed* ped = self->m_pPed;
            CSquad_RemoveMember_004A1560((CSquad*)Sub_00474330(self), ped);
        }

        CAutoPed* target = self->m_pPed->target;
        float chaseResult = CNavTactics_ChaseTarget_0049F730(Navigation(self), target);
        Combat(self)->chaseResult = chaseResult;

        // While its own squad's leader is the first of the squad, it sets off again until it has arrived.
        CSquadController* controller = (CSquadController*)Sub_00474340(self);
        if ((void*)((CSquad*)controller->squad)->sortedMembers[0] == (void*)((CSquad*)controller->ownSquad)->leader
            && Navigation_HasArrived(Navigation(self)) == 0) {
            Act_Restart(self);
            return;
        }

        // The original also loads the squad's first member here, as an unused this pointer.
        CPedAct* acts = (CPedAct*)self->m_pPed->actController;
        Sub_00474330(self);
        CPedAct* intercept = FindInList_0051D390(acts, kActIntercept);
        if (CallThis<int32_t>(VFUNC(intercept, 0x20), intercept) == 0) {
            Act_Restart(self);
        }
        break;
    }

    case 3:
        if (GameTimeSeconds() > self->m_endTime) {
            Act_Restart(self);
        }
        break;

    case 5:
        CPedActGoto_StopIfPassedTarget_004781A0(self);
        break;
    }
}

// Walks up to an entity to use it.
// @fn 0x00478660 void(ecx,s0)
extern "C" void CPedActUse_Start_00478660(CPedActUse* self, CEntity* target)
{
    CPedMotion_SetFollowMode_0049A7B0(Motion(self), 0);
    Motion(self)->m_speed = 0.5f;

    const Vec3* usePosition = CallThis<const Vec3*>(VFUNC(target, 0x80), target);
    CNavPoint destination;
    destination.vtable = (void**)vt_CNavPoint_0063E214;
    destination.reference = (void*)usePosition;
    destination.posW = 0.0f;
    destination.type = kNavPointPosition;
    destination.m_pos = *usePosition;

    if ((target->classFlags & 0xA0001) == 0xA0001) {
        CPedMotion_SetArriveDistances_00499DA0(Motion(self), 0.1f, 0);
        destination.m_pos.y += 1.0f;
    } else {
        CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 1);
    }

    Navigation(self)->m_isStuck = 0;
    CNavTactics* navigation = Navigation(self);
    CallThis<void>(VFUNC(navigation, 0x8), navigation, &destination);

    self->m_useDelay = 0.2f;
    self->m_state = 0;
    self->m_pTarget = target;
    Act_Update(self);
}

// Fields of the patrol act not in the header yet.
static PtrList_t*& WaitPoints(CPedActPatrol* self) { return AT(PtrList_t*, self, 0x3C); }
static PtrListNode_t*& CurrentWaitPoint(CPedActPatrol* self) { return AT(PtrListNode_t*, self, 0x40); }
static PtrListNode_t*& FirstWaitPoint(CPedActPatrol* self) { return AT(PtrListNode_t*, self, 0x44); }
static PtrListNode_t*& SecondWaitPoint(CPedActPatrol* self) { return AT(PtrListNode_t*, self, 0x48); }

static PatrolWaitPoint* WaitPointOf(PtrListNode_t* entry)
{
    return (PatrolWaitPoint*)entry->data;
}

// First and last node of the patrol path.
static PtrList_t* PathNodes(CPedActPatrol* self)
{
    return &AT(PtrList_t, self->m_pPath, 0x4);
}
static void* PathStart(CPedActPatrol* self)
{
    PtrListNode_t* entry = PathNodes(self)->head;
    return entry ? entry->data : nullptr;
}
static void* PathEnd(CPedActPatrol* self)
{
    PtrListNode_t* entry = PathNodes(self)->tail;
    return entry ? entry->data : nullptr;
}

// Sets the points the ped stops at along its patrol path, or removes them.
// @fn 0x007CCEB3 void(ecx,s0)
extern "C" void CPedActPatrol_SetWaitPoints_007CCEB3(CPedActPatrol* self, PtrList_t* points)
{
    if (!points) {
        WaitPoints(self) = nullptr;
        CurrentWaitPoint(self) = nullptr;
        return;
    }
    WaitPoints(self) = points;
    FirstWaitPoint(self) = points->head;

    // The first point for the way back; the old one stays when there is none.
    for (points->cursor = points->head; points->cursor && points->cursor->data;
         points->cursor = points->cursor->next) {
        if (WaitPointOf(points->cursor)->forward == 0) {
            SecondWaitPoint(self) = points->cursor;
            break;
        }
    }

    // Points at the very ends of the path belong to the direction that arrives there.
    if (FirstWaitPoint(self)) {
        void* pathStart = PathStart(self);
        PatrolWaitPoint* point = WaitPointOf(FirstWaitPoint(self));
        if (point->node == pathStart) {
            point->forward = 0;
        }
    }
    if (SecondWaitPoint(self)) {
        void* pathEnd = PathEnd(self);
        PatrolWaitPoint* point = WaitPointOf(SecondWaitPoint(self));
        if (point->node == pathEnd) {
            point->forward = 1;
        }
    }

    if (self->m_direction == 0 && SecondWaitPoint(self)) {
        CurrentWaitPoint(self) = SecondWaitPoint(self);
    } else {
        CurrentWaitPoint(self) = FirstWaitPoint(self);
    }
}

// Whether the ped is at (or going to) the point's node and the point counts for its direction.
// @fn 0x007CCFE0 eax(ecx,s0)
extern "C" int32_t CPedActPatrol_IsAtWaitPoint_007CCFE0(CPedActPatrol* self, const PatrolWaitPoint* point)
{
    if (point->node != (void*)Navigation(self)->m_pCurrentNode
        && point->node != DestinationTarget(Navigation(self))) {
        return 0;
    }

    void* node = point->node;
    if ((point->forward != 0) == (self->m_direction != 0)) {
        return 1;
    }
    // The ends of the path count for both directions.
    PtrListNode_t* first = FirstWaitPoint(self);
    if (first && node == WaitPointOf(first)->node && node == PathStart(self)) {
        return 1;
    }
    PtrListNode_t* second = SecondWaitPoint(self);
    if (second && node == WaitPointOf(second)->node && node == PathEnd(self)) {
        return 1;
    }
    return 0;
}

// Turns the wanted direction, given relative to the line from the ped to the target, into a world one.
// @fn 0x00478C10 void(ecx)
extern "C" void CPedActGo_ComputeDirection_00478C10(CPedActGo* self)
{
    // Rows: side, up, towards the target, no translation.
    Matrix facing = {{{0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}}};
    Vec4* side = (Vec4*)facing.m[0];
    Vec4* up = (Vec4*)facing.m[1];
    Vec4* forward = (Vec4*)facing.m[2];

    Vec3_Sub_0060D830(forward, &TargetPoint(self)->m_pos, Position(self->m_pPed));
    forward->y = 0.0f;
    if (!Vec3IsZero_0041A300(AsVec3(forward))) {
        ScaleToUnitLength(forward);
    }
    *up = g_AxisY_006B3228;
    Vec3_Cross_0060D910(AsVec3(side), AsVec3(forward), AsVec3(up));
    Vec3_RotateBy_00580390(&AT(Vec4, self, 0x54), &AT(const Vec4, self, 0x44), &facing);
}

// Decides whether the ped keeps aiming at what it runs from.
// @fn 0x00479200 void(ecx)
extern "C" void CPedActEvade_UpdateThreat_00479200(CPedActEvade* self)
{
    int32_t& hasThreatTarget = AT(int32_t, self, 0x80);
    const float& threatDistance = AT(float, self, 0x24);
    CNavPoint* threat = TargetPoint(self);

    Vec4 toThreat = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toThreat, &threat->m_pos, &OwnPoint(Navigation(self))->m_pos);
    NormaliseUnlessTiny(&toThreat);
    float angle = AngleBetweenVectorsDeg_00422760(AsVec3(&toThreat), (const Vec3*)ForwardAxis(self->m_pPed));

    bool lookAway = GameTimeSeconds() > self->m_startTime + 1.0;
    if (!lookAway) {
        if (self->m_state == 0 || (threatDistance < 3.0f && angle > 0.0f)
            || CallThis<int32_t>(VFUNC(self, 0x18), self) != 0) {
            CCombat_t_SetTarget_00496090(Combat(self), threat);
            hasThreatTarget = 1;
            return;
        }
        lookAway = threatDistance > 5.0f;
    }
    if (lookAway) {
        CCombat_t_ClearTarget_00494860(Combat(self));
        hasThreatTarget = 0;
    } else if (hasThreatTarget != 0) {
        CCombat_t_SetTarget_00496090(Combat(self), threat);
    }
}

// Whether running on makes no sense: the way leads through the threat's node, ends within 4 m of the
// threat, or goes towards it.
// @fn 0x004793B0 eax(ecx)
extern "C" int32_t CPedActEvade_IsCornered_004793B0(CPedActEvade* self)
{
    if (CallThis<int32_t>(VFUNC(self, 0x18), self) != 0) {
        return 1;
    }
    if (self->m_targetType != kNavPointPed) {
        return 0;
    }

    word_t threatNode = CAutoPed_GetCurrentNavNode_0051D480((CAutoPed*)self->m_targetPtr);
    if (Navigation_HasArrived(Navigation(self)) == 0
        && CNavigation_IsNodeInPath_0049AFF0(Navigation(self), threatNode) != 0
        && (word_t)CNavigation_GetFirstPathNode_004031F6(Navigation(self)) != threatNode) {
        return 1;
    }

    Vec4 threatToEnd = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&threatToEnd, &Navigation(self)->finalPoint.m_pos, &TargetPoint(self)->m_pos);
    float endDistance = Vec3_Length_0060DA40(AsVec3(&threatToEnd));
    if (endDistance < 4.0f) {
        return 1;
    }
    threatToEnd.y = 0.0f;

    const Vec3* ownPosition = &OwnPoint(Navigation(self))->m_pos;
    Vec4 pedToEnd = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&pedToEnd, &Navigation(self)->finalPoint.m_pos, ownPosition);
    pedToEnd.y = 0.0f;
    return Vec3_Dot_0060D8E0(AsVec3(&threatToEnd), AsVec3(&pedToEnd)) < 0.0f;
}

// Whether another peeking ped, further on in its act, is within 1.5 m of the position.
// @fn 0x0047A620 eax(ecx,s0)
extern "C" int32_t CPedActPeek_IsPositionTaken_0047A620(CPedActPeek* self, const Vec4* position)
{
    for (CAutoPed* ped = (CAutoPed*)PtrList_First(&g_PeekingPeds_006EAD10); ped;
         ped = (CAutoPed*)PtrList_Next(&g_PeekingPeds_006EAD10)) {
        if (ped == self->m_pPed) {
            continue;
        }
        CPedActPeek* other = (CPedActPeek*)FindInList_0051D390((CPedAct*)ped->actController, kActPeek);
        if (other->m_state == 5 || other->m_state == 6) {
            continue;
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &other->m_peekPosPos, position);
        if (Vec3_Length_0060DA40(AsVec3(&offset)) < 1.5f && (uint32_t)other->m_state > (uint32_t)self->m_state) {
            return 1;
        }
    }
    return 0;
}

// Whether another peeking ped's head, at the wall or leaned out, is on the line. Moves the line to the
// height of each head it tests.
// @fn 0x0047A700 eax(ecx,s0)
extern "C" int32_t CPedActPeek_IsLineBlockedByPeeker_0047A700(CPedActPeek* self, ColLine_t* line)
{
    for (CAutoPed* ped = (CAutoPed*)PtrList_First(&g_PeekingPeds_006EAD10); ped;
         ped = (CAutoPed*)PtrList_Next(&g_PeekingPeds_006EAD10)) {
        CPedActPeek* other = (CPedActPeek*)FindInList_0051D390((CPedAct*)ped->actController, kActPeek);
        if (other == self || AT(int32_t, other, 0xDC) == 0) {
            continue;
        }
        line->Start.y = other->m_eyePos.y;
        line->End.y = other->m_eyePos.y;
        ColLine_t_UpdateDirection_00414CD0(line);
        if (Line_TestSphere_004D7D00(line, &AT(ColSphere_t, other, 0x8C))
            || Line_TestSphere_004D7D00(line, &AT(ColSphere_t, other, 0xB4))) {
            return 1;
        }
    }
    return 0;
}

// Common end of all ways to start a goto; the destinations are set already.
// @fn 0x0047A9B0 void(ecx)
extern "C" void CPedActGoto_Begin_0047A9B0(CPedActGoto* self)
{
    PtrList_t_PushFront_00556F10(&g_GotoPeds_006EAD30, self->m_pPed);
    self->m_endTime = 0.0f;
    self->m_state = 7;
    AT(int32_t, self, 0x58) = 0;
    Motion(self)->m_speed = 0.75f;

    if (self->m_targetType == kNavPointPed) {
        CPedMotion_SetArriveDistancesDefault_004269DC(Motion(self), 1);
    } else if ((self->m_pPed->classFlags & 0x20F) == 0x20F) {
        CPedMotion_SetArriveRadius_00499D60(Motion(self), 0.4f);
        CPedMotion* motion = Motion(self);
        motion->runDistance = 0.4f;
        AT(float, motion, 0x54) = 1.4f;
        AT(float, Motion(self), 0x4C) = 0.4f;
    } else {
        CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 1);
    }

    CallThis<void>(VFUNC(self->m_pGroupNav, 0x18), self->m_pGroupNav, &g_GotoPeds_006EAD30);
    AT(int32_t, self, 0x60) = 1;
    Navigation(self)->m_isStuck = 0;
    AT(int32_t, self, 0x64) = 1;
    Act_Restart(self);
    Act_Update(self);
}

// Starts going with a target point and a range; the direction is set already or worked out here.
// @fn 0x0047B3C0 void(ecx,s0,s1,s2)
extern "C" void CPedActGo_StartInternal_0047B3C0(CPedActGo* self, const CNavPoint* target, float maxDist, float minDist)
{
    AssignNavPoint(TargetPoint(self), target);
    self->m_maxDist = maxDist;
    self->m_minDist = minDist;
    self->m_option = 10;
    AT(float, self, 0x20) = minDist;
    AT(float, self, 0x1C) = maxDist;
    if (self->m_useComputedDir != 0) {
        CPedActGo_ComputeDirection_00478C10(self);
    }

    Vec4* direction = &AT(Vec4, self, 0x54);
    AT(Vec4, self, 0x64) = *direction;
    CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 2);
    CPedMotion_SetFollowMode_0049A7B0(Motion(self), 2);
    Motion(self)->m_speed = 0.75f;
    self->m_state = 0;
    Navigation(self)->m_isStuck = 0;
    CallThis<void>(VFUNC(self, 0x20), self, direction, (int32_t)1);
}

// Whether the ped can peek from the position: the threat not too near, the direction not turned towards
// it, no other peeker in the way, and the place free.
// @fn 0x00429B23 eax(ecx,s0,s1,s2)
extern "C" int32_t CPedActPeek_CanPeekFrom_00429B23(CPedActPeek* self, const Vec3* threat, const Vec4* position,
                                                    const Vec4* direction)
{
    Vec4 toThreat = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toThreat, threat, position);
    if (Vec3_Length_0060DA40(AsVec3(&toThreat)) < 3.3f) {
        return 0;
    }
    toThreat.y = 0.0f;
    if (Vec3IsZero_0041A300(AsVec3(&toThreat))) {
        return 0;
    }
    NormaliseUnlessTiny(&toThreat);

    Vec4 flatDirection = {direction->x, 0.0f, direction->z, direction->w};
    if (!Vec3IsZero_0041A300(AsVec3(&flatDirection))) {
        Vec3Normalise_0041A840(AsVec3(&flatDirection));
        if (Vec3_Dot_0060D8E0(AsVec3(&toThreat), AsVec3(&flatDirection)) > -0.707f) {
            return 0;
        }
    }

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, Position(self->m_pPed), position);
    line.Start.y += 1.2f;
    ColLine_t_UpdateDirection_00414CD0(&line);
    if (CPedActPeek_IsLineBlockedByPeeker_0047A700(self, &line)) {
        return 0;
    }

    SearchSphere_t space;
    SearchSphere_t_Constructor_0043EA00(&space, position, 1.0f);
    if (ColSphere_t_FindEntityHits_004DE2E0((ColSphere_t*)&space, 0xFFFBFFFF, 1)) {
        return 0;
    }
    return CPedActPeek_IsPositionTaken_0047A620(self, position) == 0;
}

// Runs in a direction. While the way is searched, the graph connections beside and behind the threat, as
// seen from the ped, are blocked.
// @fn 0x0047C5A0 void(ecx,s0,s1)
extern "C" void CPedActEvade_StartTowards_0047C5A0(CPedActEvade* self, const Vec3* direction, word_t a2)
{
    PtrList_t_Clear_00605A80(&g_BlockedConnections_006EAD00);
    if (self->m_targetType == kNavPointPed) {
        Vec4 toThreat = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toThreat, &TargetPoint(self)->m_pos, &OwnPoint(Navigation(self))->m_pos);
        NormaliseUnlessTiny(&toThreat);
        GraphNode_t* threatNode = (GraphNode_t*)CAutoPed_GetCurrentNavNode_0051D480((CAutoPed*)self->m_targetPtr);
        GraphNode_t_BlockConnectionsInCone_0041B200(threatNode, 5.0f, threatNode, AsVec3(&toThreat), -0.175f,
                                                    &g_BlockedConnections_006EAD00);
    }
    CPedActGo_StartTowards_00476780(self, direction, a2);
    Navigation(self)->run = 0;
    if (self->m_targetType == kNavPointPed) {
        Graph_UnblockConnections_004382C0(&g_BlockedConnections_006EAD00);
    }
}

// Whether the ped's target is a danger to it: out of the ped's view, by a larger angle the further away it
// is (a near one straight ahead does not count), unless the target's body flags decide it.
// @fn 0x0047C910 eax(s0)
extern "C" int32_t IsTargetThreatening_0047C910(CAutoPed* ped)
{
    uint32_t targetFlags = Perception(ped->target)->bodyFlags;
    if ((targetFlags & 0x80000000) || (targetFlags & 0x400000)) {
        return 0;
    }
    if (targetFlags & 0x8000000) {
        return 1;
    }
    const CRelativePerception_t* info = &Perception(ped)->targetInfo;
    float distance = info->distance;
    float angle = __builtin_fabsf(info->angleToTarget);
    return (distance < 4.0f && angle > 40.0f) || (distance < 6.0f && angle > 60.0f)
        || (distance < 10.0f && angle > 80.0f) || angle > 100.0f;
}

// Whether the ped may know where its target is: its leader has fresh word of it, or a member of the
// pack sees it or hides near it.
// @fn 0x0047CBD0 eax(s0)
extern "C" int32_t IsTargetKnownToPack_0047CBD0(CAutoPed* ped)
{
    AIEntity_t* aiEntity =
        (AIEntity_t*)cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, ped);
    if (!ped->target) {
        return 0;
    }
    int32_t leaderId = aiEntity->leaderId;
    AIEntity_t* leader = g_AiEntities_006E5B74[leaderId];
    if (!leader) {
        return 0;
    }

    int32_t targetId = (int32_t)CEntity_GetAiIdentifier_00411442(ped->target);
    bool skipLeaderMemory = false;
    if (ped->actState == kActStateGunCover) {
        // The original has the act in ecx for this call; the function does not use it.
        CPedActController_GetGunCoverCombatAct_00474A70(ped->actController);
        skipLeaderMemory = Sub_004813D0() != 0;
    }
    if (!skipLeaderMemory) {
        AIContactInfo_t* contact = cAI_LeaderMemoryManager_t_GetEnemyInfo_00435160(
            &g_AiLeaderMemoryManager_006E6D80, leaderId, targetId, &g_AiContactInfo_006E4AFC);
        if (contact) {
            bool known = (contact->flags >> 2) & 1;
            AIContactInfo_t_ClearValid_00427130(contact);
            DeleteAIContactInfo_004AF830(contact);
            if (known) {
                return 1;
            }
        }
    }

    int32_t memberIds[32];
    uint32_t numMembers = AIEntity_t_GetPackMembers_00420C20(leader, memberIds);
    for (uint32_t i = 0; i < numMembers; i++) {
        AIEntity_t* member = g_AiEntities_006E5B74[memberIds[i]];
        if (AIEntity_t_GetSightLevel_00420CD0(member, targetId) != kSightLevelNone) {
            return 1;
        }
        if (AT(CAutoPed*, ped, 0xF64) == ped->target) {
            return 1;
        }
        CAutoPed* memberPed =
            (CAutoPed*)cAI_IdentifierManager_t_GetEntity_0042C222(&g_AiIdentifierManager_006E5968, member);
        CPedAct* hide = FindInList_0051D390((CPedAct*)memberPed->actController, kActHide);
        if (hide && CPedActHide_IsNearHidePlace_0047DE80((CPedActHide*)hide)) {
            return 1;
        }
    }
    return 0;
}

// Whether the ped should step back from its target: close to it, neither attacking, hits already
// exchanged, a die roll, and no ped behind it.
// @fn 0x0047CFD0 eax(s0)
extern "C" int32_t ShouldBackAway_0047CFD0(CAutoPed* ped)
{
    const CRelativePerception_t* info = &Perception(ped)->targetInfo;
    if ((info->flags & 0x10000) || (info->flags2 & 0x20000)) {
        return 0;
    }

    const CPedTorsoAnim_t* torso = (const CPedTorsoAnim_t*)ped->m_pTorsoAnim;
    int32_t requested = torso->m_requestedState;
    if (requested == 6 || requested == 7 || requested == 8) {
        return 0;
    }
    int32_t current = torso->m_state;
    if (current == 9 || current == 6 || current == 7 || current == 8) {
        return 0;
    }

    if (CCombat_t_IsAttackDecisionActive_00494AF0((CCombat_t*)ped->m_pAim)) {
        return 0;
    }
    if (info->distance > 1.8f) {
        return 0;
    }
    CMeleeTraits* traits = &g_MeleeTraits_006E7B80[AT(int32_t, ped->aiTimers, 0x44)];
    if ((uint32_t)ped->timesHit <= 2 && (uint32_t)ped->target->timesHit <= 3) {
        return 0;
    }
    if (Perception(ped)->attackFlags & 7) {
        return 0;
    }
    if (!CMeleeTraits_RollChance130_0046E930(traits)) {
        return 0;
    }

    Vec4 behind;
    VectorScale_00430900(&behind, &AT(Vec4, ped->perception, 0x144), -2.2f);
    return CPedSpace_IsLineBlockedByPed_004A2C70(ped->pedSpace, &behind, nullptr) == 0;
}

// Leaves cover, given a target point and a second one (the threat); the mode picks the distance range.
// @fn 0x0047D790 void(ecx,s0,s1,s2,s3)
extern "C" void CPedActCoverExit_Start_0047D790(CPedActCoverExit* self, const CNavPoint* target, const CNavPoint* threat,
                                                int32_t mode, const Vec4* direction)
{
    CNavPoint* ownTarget = &AT(CNavPoint, self, 0x40);
    AssignNavPoint(&AT(CNavPoint, self, 0x24), threat);
    AssignNavPoint(ownTarget, target);
    AssignNavPoint(&AT(CNavPoint, self, 0x5C), OwnPoint(Navigation(self)));

    self->m_mode = mode;
    AT(float, self, 0x78) = (float)cos((double)1.57079637f);  // of 90 degrees, so nearly 0

    Vec4* ownDirection = &AT(Vec4, self, 0x7C);
    if (direction) {
        ownDirection->x = direction->x;
        ownDirection->y = direction->y;
        ownDirection->z = direction->z;
        ownDirection->w = direction->w;
    } else {
        ownDirection->w = 0.0f;
        ownDirection->z = 0.0f;
        ownDirection->y = 0.0f;
        ownDirection->x = 0.0f;
    }

    CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 2);
    CPedMotion_SetFollowMode_0049A7B0(Motion(self), 2);
    Motion(self)->m_crouch = 0;
    Motion(self)->m_speed = 0.75f;

    float& minDistance = AT(float, self, 0x1C);
    float& maxDistance = AT(float, self, 0x20);
    switch (self->m_mode) {
    case 0:
        minDistance = 0.0f;
        maxDistance = 7.0f;
        break;
    case 1:
    case 3:
        minDistance = 0.0f;
        maxDistance = 15.0f;
        break;
    case 2:
        minDistance = 0.0f;
        maxDistance = 10.0f;
        break;
    }

    CCombat_t_SetTarget_00496090(Combat(self), ownTarget);
    self->m_state = 0;
    if (CCombat_t_UpdateLineOfFire_0041E223(Combat(self))) {
        self->m_pStartNode = nullptr;
    } else {
        self->m_pStartNode = Navigation(self)->m_pCurrentNode;
    }
}
