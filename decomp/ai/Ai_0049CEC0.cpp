// AI navigation: destination points (CNavPoint, CMobileNavPoint), the line between two of them
// (CNavLine), the tactics layer that decides where a ped walks (CNavTactics), and squads
// (CSquad: a leader, a member list and a formation; CSquadController: a ped's membership).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CFormationController.h"
#include "mh2/classes/CFormationPoint.h"
#include "mh2/classes/CMobileNavPoint.h"
#include "mh2/classes/CNavLine.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSquad.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"

// CNavPoint::type: what the reference points at.
enum {
    NAVPOINT_PED = 0,
    NAVPOINT_ENTITY = 1,
    NAVPOINT_NODE = 2,
    NAVPOINT_POSITION = 3,
    NAVPOINT_FORMATION = 5,
    NAVPOINT_NONE = 6,
};

// CNavTactics::mode
enum { NAVMODE_STOPPED = 0, NAVMODE_GO = 1 };

enum { CLASS_PLAYER = 0x20F };

extern "C" {
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CMobileNavPoint_0065939C[];
extern uint8_t vt_CNavTactics_00659434[];
extern uint8_t vt_CSquadController_0065947C[];
extern uint8_t vt_CSquad_00659484[];

extern CPlayer* g_Player_00789490;
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern PtrList_t g_VisitedNavNodes_006EAFE8;

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);

void PtrList_t_Clear_00605A80(PtrList_t* self);
word_t PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);

void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
float Vec3_Length_0060DA40(const void* v);

void CNavPoint_operatorAssign_0049CF00(CNavPoint* self, const CNavPoint* other);
word_t CNavPoint_SetPed_0049D140(CNavPoint* self, CAutoPed* ped);

int32_t CPedSpace_IsLineBlocked_004A2C00(CPedSpace* self, const Vec3* end);
int32_t CPedSpace_IsLineBlockedByPed_004A2C70(CPedSpace* self, const Vec3* end, void* ignoredCollisionObject);

int32_t CNavigation_IsAtNode_0049ABC0(CNavigation* self);
int32_t CNavigation_MustFollowPath_0049AB60(CNavigation* self);
void CNavigation_SetDestination_0049AD00(CNavigation* self, CNavPoint* node, CNavPoint* target, CNavPoint* lookAt);
void CNavigation_SetDestinationPoint_0049AE30(CNavigation* self, CNavPoint* point);
int32_t CNavigation_IsWithinDistanceOfTarget_0049C200(CNavigation* self, float distance);
void CNavigation_StopMoving_0049CC30(CNavigation* self, const Vec4* direction);
void CNavigation_Update_0049CE30(CNavigation* self);
CNavNode* CNavigation_GetFirstPathNode_004031F6(CNavigation* self);
void CNavigation_Destructor_CNavigation_007CFA90(CNavigation* self);

CNavNode* CNavTactics_FindNodeInDirectionA_0049E180(CNavTactics* self, CNavPoint* from, CNavPoint* a2, float a3,
                                                    const Vec4* direction, void* a5);
CNavNode* CNavTactics_FindNodeInDirectionB_0049E440(CNavTactics* self, CNavPoint* from, CNavPoint* a2, float a3,
                                                    const Vec4* direction, void* a5);
int32_t CNavTactics_UpdateObstacleAvoidance_0049F800(CNavTactics* self);

AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, CEntity* entity);
int32_t AIEntity_t_IsInAlertState3_00421170(AIEntity_t* self);

void CFormationController_CFormationController_004981D0(CFormationController* self);
void CFormationController_Update_00499940(CFormationController* self, CPed* leader, int32_t numPeds);
void CFormationController_AssignPeds_00498D20(CFormationController* self, CPed** peds, int32_t numPeds);

void CSquad_Destructor_CSquad_004A1450(CSquad* self);
void CSquad_SortMembers_004A1080(CSquad* self);
void CSquad_RemoveMember_004A1560(CSquad* self, CAutoPed* ped);
int32_t CSquad_AddMember_007CFC60(CSquad* self, CAutoPed* ped);
}
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x0049AD00 void(ecx,s0,s1,s2)
// @abi 0x0049E180 eax(ecx,s0,s1,s2,s3,s4)
// @abi 0x0049E440 eax(ecx,s0,s1,s2,s3,s4)

// The clump's frame holds the entity's world matrix; its translation is at 70.
static inline const Vec3* EntityPosition(const CEntity* entity) { return &AT(const Vec3, *(uint8_t**)entity->clump, 0x70); }

static inline bool IsPlayerClass(const CEntity* entity) { return (entity->classFlags & CLASS_PLAYER) == CLASS_PLAYER; }

// The fourth float after the position, only ever cleared or copied along.
static inline float& PositionW(CNavPoint* point) { return AT(float, point, 0x10); }

static inline void ClearPosition(CNavPoint* point)
{
    PositionW(point) = 0.0f;
    point->m_pos.z = 0.0f;
    point->m_pos.y = 0.0f;
    point->m_pos.x = 0.0f;
}

static inline void InitEmptyPoint(CNavPoint* point)
{
    ClearPosition(point);
    point->vtable = (void**)vt_CNavPoint_0063E214;
    point->type = NAVPOINT_NONE;
    point->reference = nullptr;
}

static inline CNavPoint* PointAt(void* object, uint32_t offset) { return &AT(CNavPoint, object, offset); }

static inline PtrList_t* SquadSortedList(CSquad* squad) { return &AT(PtrList_t, squad, 0x424); }  // (?) emptied before sorting
static inline PtrList_t* SquadMembers(CSquad* squad) { return &AT(PtrList_t, squad, 0x434); }
static inline CFormationController* SquadFormation(CSquad* squad) { return &AT(CFormationController, squad, 0x18); }

// Iteration through the list's own cursor.
static inline void* ListNext(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    void* data = node->data;
    list->cursor = node->next;
    return data;
}

static inline void* ListFirst(PtrList_t* list)
{
    list->cursor = list->head;
    return ListNext(list);
}

// Takes over another point's position. If that point follows a ped or entity, this one follows
// it too (always as an entity).
// @fn 0x0049CEC0 void(ecx,s0)
extern "C" void CNavPoint_CopyPosition_0049CEC0(CNavPoint* self, const CNavPoint* other)
{
    if (other->type == NAVPOINT_ENTITY || other->type == NAVPOINT_PED) {
        self->type = NAVPOINT_ENTITY;
        self->reference = other->reference;
    }
    self->m_pos.x = other->m_pos.x;
    self->m_pos.y = other->m_pos.y;
    self->m_pos.z = other->m_pos.z;
}

// Stores the position; for peds and entities the point is 1.0 above it.
// @fn 0x0049CF30 void(ecx,s0)
extern "C" void CNavPoint_SetPosition_0049CF30(CNavPoint* self, const Vec3* position)
{
    self->m_pos.x = position->x;
    self->m_pos.y = position->y;
    self->m_pos.z = position->z;

    if (self->type == NAVPOINT_PED || self->type == NAVPOINT_ENTITY) {
        self->m_pos.y = (float)((double)self->m_pos.y + 1.0);
    } else if (self->type == NAVPOINT_NODE) {
        // Down to the ground and up again: no change apart from rounding.
        double ground = (double)self->m_pos.y - 1.0;
        self->m_pos.y = (float)(ground + 1.0);
    }
}

// True when the line's end is closer than radius on the ground and on about the same height.
// @fn 0x0049CF80 eax(ecx,s0)
extern "C" int32_t CNavLine_IsWithin_0049CF80(CNavLine* self, float radius)
{
    return fabs(self->heightDifference) < 1.3f && self->flatDistance < radius;
}

// Tests whether the world or another ped blocks the way to the end of the line. Only for lines
// that start at a ped; a ped at the end does not count as an obstacle.
// @fn 0x0049CFC0 void(ecx)
extern "C" void CNavLine_UpdateBlocked_0049CFC0(CNavLine* self)
{
    CNavPoint* start = (CNavPoint*)self->start;
    if (start->type != NAVPOINT_PED) {
        return;
    }

    CNavPoint* end = (CNavPoint*)self->end;
    self->blocked = CPedSpace_IsLineBlocked_004A2C00(((CAutoPed*)start->reference)->pedSpace, end ? &end->m_pos : nullptr);

    end = (CNavPoint*)self->end;
    void* targetCollision = nullptr;
    if (end->type == NAVPOINT_ENTITY || end->type == NAVPOINT_PED) {
        targetCollision = ((CEntity*)end->reference)->collisionObject;
    }
    start = (CNavPoint*)self->start;
    self->blockedByPed =
        CPedSpace_IsLineBlockedByPed_004A2C70(((CAutoPed*)start->reference)->pedSpace, &end->m_pos, targetCollision);
}

// A point at a navigation node (which starts with its position).
// @fn 0x0049D030 eax(ecx,s0)
extern "C" CNavPoint* CNavPoint_CNavPointNode_0049D030(CNavPoint* self, CNavNode* node)
{
    ClearPosition(self);
    self->vtable = (void**)vt_CNavPoint_0063E214;
    self->type = NAVPOINT_NODE;
    self->reference = node;
    CNavPoint_SetPosition_0049CF30(self, (const Vec3*)node);
    return self;
}

// A point at a ped.
// @fn 0x0049D060 eax(ecx,s0)
extern "C" CNavPoint* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped)
{
    ClearPosition(self);
    self->vtable = (void**)vt_CNavPoint_0063E214;
    self->type = NAVPOINT_PED;
    self->reference = ped;
    CNavPoint_SetPosition_0049CF30(self, EntityPosition(ped));
    return self;
}

// @fn 0x0049D0A0 eax(ecx,s0)
extern "C" CNavPoint* CNavPoint_CNavPointCopy_0049D0A0(CNavPoint* self, const CNavPoint* other)
{
    ClearPosition(self);
    self->vtable = (void**)vt_CNavPoint_0063E214;
    CNavPoint_operatorAssign_0049CF00(self, other);
    return self;
}

static inline void CopyPedVelocity(CMobileNavPoint* point, const CAutoPed* ped)
{
    point->velocity.x = ped->moveVelocity[0];
    point->velocity.y = ped->moveVelocity[1];
    point->velocity.z = ped->moveVelocity[2];
    AT(float, point, 0x28) = ped->moveVelocity[3];
}

// A point at a ped that also remembers how the ped was moving.
// @fn 0x0049D2B0 eax(ecx,s0)
extern "C" CMobileNavPoint* CMobileNavPoint_CMobileNavPoint_0049D2B0(CMobileNavPoint* self, CAutoPed* ped)
{
    CNavPoint_CNavPointPed_0049D060(self, ped);
    self->vtable = (void**)vt_CMobileNavPoint_0065939C;
    AT(float, self, 0x28) = 0.0f;
    self->velocity.z = 0.0f;
    self->velocity.y = 0.0f;
    self->velocity.x = 0.0f;
    CopyPedVelocity(self, ped);
    return self;
}

// @fn 0x0049D300 void(ecx,s0)
extern "C" void CMobileNavPoint_SetPedAndVelocity_0049D300(CMobileNavPoint* self, CAutoPed* ped)
{
    CNavPoint_SetPed_0049D140(self, ped);
    CopyPedVelocity(self, ped);
}

// @fn 0x0049D4D0 eax(ecx)
extern "C" int32_t CNavTactics_IsStopped_0049D4D0(CNavTactics* self)
{
    return self->m_isStuck != 0 || AT(int32_t, self, 0x44C) != 0 || self->avoidanceState == 5 ||
           AT(int32_t, self, 0x448) != 0;
}

// @fn 0x0049D670 eax(ecx)
extern "C" int32_t CNavTactics_IsPlayer_0049D670(CNavTactics* self)
{
    CAutoPed* ped = (CAutoPed*)self->ped;
    return ped && ped->classFlags == CLASS_PLAYER;
}

// Moves the start point (virtual 9) and, unless 438 is set, updates (virtual 10). Returns what
// virtual 9 returned.
// @fn 0x0049D690 eax(ecx,s0)
extern "C" word_t CNavTactics_Update_0049D690(CNavTactics* self, CNavPoint* position)
{
    word_t result = CallThis<word_t>(VFUNC(self, 0x24), self, position);
    if (AT(int32_t, self, 0x438) == 0) {
        CallThis<void>(VFUNC(self, 0x28), self);
    }
    return result;
}

// Peds outside every sector always follow the path, the player never does.
// @fn 0x0049D6C0 eax(ecx)
extern "C" int32_t CNavTactics_MustFollowPath_0049D6C0(CNavTactics* self)
{
    CAutoPed* ped = (CAutoPed*)self->ped;
    if (ped->sectorId == -1) {
        return 1;
    }
    if (IsPlayerClass(ped)) {
        return 0;
    }
    return CNavigation_MustFollowPath_0049AB60(self);
}

// If the first point is a ped, goes to that ped (virtual 2) and ignores the other two.
// @fn 0x0049D6F0 void(ecx,s0,s1,s2)
extern "C" void CNavTactics_SetDestination_0049D6F0(CNavTactics* self, CNavPoint* node, CNavPoint* target, CNavPoint* lookAt)
{
    if (node->type == NAVPOINT_PED) {
        CallThis<void>(VFUNC(self, 0x8), self, node);
        return;
    }
    self->mode = NAVMODE_GO;
    CNavigation_SetDestination_0049AD00(self, node, target, lookAt);
}

// Stops, facing the given direction (null keeps the last one). Does nothing while the body is in
// state 13 to 15 (hex).
// @fn 0x0049D720 void(ecx,s0)
extern "C" void CNavTactics_StopMoving_0049D720(CNavTactics* self, const Vec4* direction)
{
    int32_t bodyState = ((CAutoPed*)self->ped)->m_pBodyAnim->currentState;
    if (bodyState >= 0x13 && bodyState <= 0x15) {
        return;
    }
    self->mode = NAVMODE_STOPPED;
    CNavigation_StopMoving_0049CC30(self, direction);
}

// True if both peds have the same destination node, the same target (reference of the point at E8)
// or the same next path node.
// @fn 0x007CFB50 eax(ecx,s0)
extern "C" int32_t CNavTactics_SharesNodeWith_007CFB50(CNavTactics* self, CAutoPed* otherPed)
{
    CNavigation* other = (CNavigation*)otherPed->navigation;
    void* otherTarget = other->m_destType == NAVPOINT_NONE ? nullptr : other->m_pDestTarget;
    void* target = self->m_destType == NAVPOINT_NONE ? nullptr : self->m_pDestTarget;
    if (otherTarget == target) {
        return 1;
    }
    if (AT(void*, self, 0x100) == AT(void*, other, 0x100)) {
        return 1;
    }
    CNavNode* otherNext = CNavigation_GetFirstPathNode_004031F6(other);
    return CNavigation_GetFirstPathNode_004031F6(self) == otherNext;
}

// @fn 0x00401B20 eax(ecx)
extern "C" int32_t CNavTactics_IsDirectMoveMode_00401B20(CNavTactics* self)
{
    return self->mode == 5 || self->mode == 4 || self->mode == 6;
}

// At the node, or within 0.6 of it as measured from the position the ped space keeps at 1D8
// (valid while 204 is set).
// @fn 0x0049D8F0 eax(ecx)
extern "C" int32_t CNavTactics_IsAtNode_0049D8F0(CNavTactics* self)
{
    if (CNavigation_IsAtNode_0049ABC0(self)) {
        return 1;
    }
    CPedSpace* space = ((CAutoPed*)self->ped)->pedSpace;
    if (AT(int32_t, space, 0x204) == 0) {
        return 0;
    }
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, &AT(Vec3, space, 0x1D8), &PointAt(self, 0x120)->m_pos);
    return Vec3_Length_0060DA40(&delta) < 0.6f;
}

// Goes to a node, or to an exact position near that node.
// @fn 0x0049D980 void(ecx,s0,s1)
extern "C" void CNavTactics_GoToNode_0049D980(CNavTactics* self, CNavNode* node, const Vec3* position)
{
    CNavPoint nodePoint;
    self->mode = NAVMODE_GO;
    CNavPoint_CNavPointNode_0049D030(&nodePoint, node);
    if (!position) {
        CNavigation_SetDestinationPoint_0049AE30(self, &nodePoint);
        return;
    }

    CNavPoint target;
    PositionW(&target) = 0.0f;
    target.m_pos.x = position->x;
    target.m_pos.y = position->y;
    target.m_pos.z = position->z;
    target.vtable = (void**)vt_CNavPoint_0063E214;
    target.type = NAVPOINT_POSITION;
    target.reference = (void*)position;
    CNavigation_SetDestination_0049AD00(self, &nodePoint, &target, nullptr);
}

// Goes to a ped by way of the ped's current node. The third point is the given position, or the
// ped itself without one.
// @fn 0x0049DA10 void(ecx,s0,s1)
extern "C" void CNavTactics_GoToPed_0049DA10(CNavTactics* self, CAutoPed* ped, const Vec3* position)
{
    CNavPoint nodePoint;
    CNavPoint pedPoint;
    CNavPoint lookAt;

    self->mode = NAVMODE_GO;
    CNavPoint_CNavPointNode_0049D030(&nodePoint, ((CNavigation*)ped->navigation)->m_pCurrentNode);
    CNavPoint_CNavPointPed_0049D060(&pedPoint, ped);
    InitEmptyPoint(&lookAt);
    if (position) {
        lookAt.type = NAVPOINT_POSITION;
        lookAt.reference = (void*)position;
        CNavPoint_SetPosition_0049CF30(&lookAt, position);
    } else {
        CNavPoint_SetPed_0049D140(&lookAt, ped);
    }
    CNavigation_SetDestination_0049AD00(self, &nodePoint, &pedPoint, &lookAt);
}

// @fn 0x0049DAB0 eax(ecx,s0)
extern "C" CMobileNavPoint* CMobileNavPoint_CMobileNavPointCopy_0049DAB0(CMobileNavPoint* self, CMobileNavPoint* other)
{
    // A null `other` gives a null position (a compiler-made pointer cast), not address 4.
    const Vec4* position = other ? (const Vec4*)&other->m_pos : nullptr;
    self->m_pos.x = position->x;
    self->m_pos.y = position->y;
    self->m_pos.z = position->z;
    PositionW(self) = position->w;
    self->vtable = (void**)vt_CNavPoint_0063E214;
    self->type = other->type;
    self->reference = other->reference;
    self->vtable = (void**)vt_CMobileNavPoint_0065939C;
    self->velocity.x = other->velocity.x;
    self->velocity.y = other->velocity.y;
    self->velocity.z = other->velocity.z;
    AT(float, self, 0x28) = AT(float, other, 0x28);
    return self;
}

// Which nodes the path search may use: 3, plus 20 (hex) for a hunter that is at least 4.0 away
// from the player and is in alert state 3 or has the flag at A8 set.
// @fn 0x0049EBF0 eax(ecx)
extern "C" int32_t CNavTactics_GetNodeFlags_0049EBF0(CNavTactics* self)
{
    CAutoPed* ped = (CAutoPed*)self->ped;
    if (!ped) {
        return 3;
    }

    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, EntityPosition(g_Player_00789490), EntityPosition(ped));
    if (Vec3_Length_0060DA40(&delta) < 4.0f) {
        return 3;
    }

    AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, (CEntity*)self->ped);
    if (!aiEntity) {
        return 3;
    }
    if (AT(int32_t, aiEntity, 0xA8) != 0 || AIEntity_t_IsInAlertState3_00421170(aiEntity)) {
        return 0x23;
    }
    return 3;
}

// @fn 0x0049ECA0 void(ecx,s0)
extern "C" void CNavTactics_SetDestinationPoint_0049ECA0(CNavTactics* self, CNavPoint* point)
{
    self->mode = NAVMODE_GO;
    if (point->type == NAVPOINT_PED) {
        CNavTactics_GoToPed_0049DA10(self, (CAutoPed*)point->reference, nullptr);
        return;
    }
    CNavigation_SetDestinationPoint_0049AE30(self, point);
}

// The four functions below look for a node from a point, in the direction between that point and
// the navigation's own point at 1B0. "Toward" passes own minus point, "away" point minus own.

// @fn 0x0049F450 eax(ecx,s0,s1,s2,s3)
extern "C" CNavNode* CNavTactics_FindNodeTowardTargetA_0049F450(CNavTactics* self, CNavPoint* from, CNavPoint* a2, float a3, void* a4)
{
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    CNavPoint start;
    CNavPoint_CNavPointCopy_0049D0A0(&start, from);
    Vec3_Sub_0060D830(&direction, &self->m_posPos, &start.m_pos);
    return CNavTactics_FindNodeInDirectionA_0049E180(self, from, a2, a3, &direction, a4);
}

// @fn 0x0049F4D0 eax(ecx,s0,s1,s2,s3)
extern "C" CNavNode* CNavTactics_FindNodeAwayFromTargetA_0049F4D0(CNavTactics* self, CNavPoint* from, CNavPoint* a2, float a3, void* a4)
{
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    CNavPoint start;
    CNavPoint_CNavPointCopy_0049D0A0(&start, from);
    Vec3_Sub_0060D830(&direction, &start.m_pos, &self->m_posPos);
    return CNavTactics_FindNodeInDirectionA_0049E180(self, from, a2, a3, &direction, a4);
}

// @fn 0x0049F550 eax(ecx,s0,s1,s2,s3)
extern "C" CNavNode* CNavTactics_FindNodeTowardTargetB_0049F550(CNavTactics* self, CNavPoint* from, CNavPoint* a2, float a3, void* a4)
{
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    CNavPoint start;
    CNavPoint_CNavPointCopy_0049D0A0(&start, from);
    Vec3_Sub_0060D830(&direction, &self->m_posPos, &start.m_pos);
    return CNavTactics_FindNodeInDirectionB_0049E440(self, from, a2, a3, &direction, a4);
}

// @fn 0x0049F5D0 eax(ecx,s0,s1,s2,s3)
extern "C" CNavNode* CNavTactics_FindNodeAwayFromTargetB_0049F5D0(CNavTactics* self, CNavPoint* from, CNavPoint* a2, float a3, void* a4)
{
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    CNavPoint start;
    CNavPoint_CNavPointCopy_0049D0A0(&start, from);
    Vec3_Sub_0060D830(&direction, &start.m_pos, &self->m_posPos);
    return CNavTactics_FindNodeInDirectionB_0049E440(self, from, a2, a3, &direction, a4);
}

// Normal navigation, unless the ped is busy walking around an obstacle.
// @fn 0x0049FE00 void(ecx)
extern "C" void CNavTactics_UpdateVirtual_0049FE00(CNavTactics* self)
{
    if (self->m_pCurrentNode && CNavTactics_UpdateObstacleAvoidance_0049F800(self)) {
        return;
    }
    AT(int32_t, self, 0x44C) = 0;
    CNavigation_Update_0049CE30(self);
}

// @fn 0x004A0610 eax(ecx,s0)
extern "C" int32_t CNavTactics_IsWithinDistanceOfTarget_004A0610(CNavTactics* self, float distance)
{
    return CNavigation_IsWithinDistanceOfTarget_0049C200(self, distance);
}

// @fn 0x004A0620 eax(ecx,s0:b)
extern "C" CNavTactics* CNavTactics_ScalarDeletingDestructor_004A0620(CNavTactics* self, uint8_t flags)
{
    self->vtable = (void**)vt_CNavTactics_00659434;
    // Five moving points from 34C and a plain one at 330, destroyed last to first.
    PointAt(self, 0x3FC)->vtable = (void**)vt_CNavPoint_0063E214;
    PointAt(self, 0x3D0)->vtable = (void**)vt_CNavPoint_0063E214;
    PointAt(self, 0x3A4)->vtable = (void**)vt_CNavPoint_0063E214;
    PointAt(self, 0x378)->vtable = (void**)vt_CNavPoint_0063E214;
    PointAt(self, 0x34C)->vtable = (void**)vt_CNavPoint_0063E214;
    PointAt(self, 0x330)->vtable = (void**)vt_CNavPoint_0063E214;
    CNavigation_Destructor_CNavigation_007CFA90(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Clears the "visited" byte of every node the last search touched, and the list of them.
// @fn 0x004A0C30 void()
extern "C" void ClearVisitedNodes_004A0C30()
{
    PtrList_t* visited = &g_VisitedNavNodes_006EAFE8;
    for (void* node = ListFirst(visited); node; node = ListNext(visited)) {
        AT(uint8_t, node, 0x1E) = 0;
    }
    PtrList_t_Clear_00605A80(visited);
}

// @fn 0x004A0E50 void(ecx)
extern "C" void CSquadController_Destructor_CSquadController_004A0E50(CSquadController* self)
{
    void* ownSquad = self->ownSquad;
    self->vtable = (void**)vt_CSquadController_0065947C;
    if (ownSquad) {
        CallThis<void>(VFUNC(ownSquad, 0x0), ownSquad, (int32_t)1);
    }
    self->squad = nullptr;
    self->inFormation = 0;
    PointAt(self, 0x3C)->vtable = (void**)vt_CNavPoint_0063E214;
    PointAt(self, 0x20)->vtable = (void**)vt_CNavPoint_0063E214;
    PointAt(self, 0x4)->vtable = (void**)vt_CNavPoint_0063E214;
}

// The ped in the formation slot that this ped's slot is linked to, null when not in a formation.
// @fn 0x004A0F00 eax(ecx)
extern "C" CPed* CSquadController_GetLinkedSlotPed_004A0F00(CSquadController* self)
{
    CNavPoint* formationPoint = PointAt(self, 0x3C);
    if (formationPoint->type != NAVPOINT_FORMATION) {
        return nullptr;
    }
    int32_t slot = AT(int32_t, formationPoint->reference, 0x34);
    CFormationPoint* slots = &AT(CFormationPoint, SquadFormation((CSquad*)self->squad), 0x15C);
    return slots[slot].ped_40;
}

// @fn 0x004A0F20 eax(ecx,s0:b)
extern "C" CSquadController* CSquadController_ScalarDeletingDestructor_004A0F20(CSquadController* self, uint8_t flags)
{
    CSquadController_Destructor_CSquadController_004A0E50(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Adds the other squad's members, except its leader and others who are in their own squad.
// @fn 0x007CFBE0 void(ecx,s0)
extern "C" void CSquad_MergeSquad_007CFBE0(CSquad* self, CSquad* other)
{
    PtrList_t* members = SquadMembers(other);
    for (CAutoPed* ped = (CAutoPed*)ListFirst(members); ped; ped = (CAutoPed*)ListNext(members)) {
        CSquadController* controller = ped->squadController;
        if (controller->ownSquad != controller->squad) {
            CSquad_AddMember_007CFC60(self, ped);
        }
    }
}

static inline void InitEmptyList(PtrList_t* list)
{
    list->count = 0;
    list->head = nullptr;
    list->tail = nullptr;
    list->cursor = nullptr;
}

// A squad with only its leader in it.
// @fn 0x004A1350 eax(ecx,s0)
extern "C" CSquad* CSquad_CSquad_004A1350(CSquad* self, CAutoPed* leader)
{
    self->vtable = (void**)vt_CSquad_00659484;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    CFormationController_CFormationController_004981D0(SquadFormation(self));
    InitEmptyList(SquadSortedList(self));
    InitEmptyList(SquadMembers(self));
    InitEmptyPoint(PointAt(self, 0x444));

    self->leader = leader;
    PtrList_t_PushFront_00556F10(SquadMembers(self), leader);
    leader = (CAutoPed*)self->leader;
    self->sortedMembers[0] = leader;
    self->dirty = 1;  // the number of sorted members, despite the name
    self->maxMembers = 8;
    if (IsPlayerClass(leader)) {
        self->flags &= ~0xFu;
    } else {
        self->flags |= 0xF;
    }
    return self;
}

// Sorts the members again and gives them their places in the formation. While the first member
// stands still the old order is kept, unless forceSort is set.
// @fn 0x004A14B0 void(ecx,s0)
extern "C" void CSquad_Rebuild_004A14B0(CSquad* self, int32_t forceSort)
{
    PtrList_t* members = SquadMembers(self);
    if (members->count == 0) {
        self->dirty = 0;
        return;
    }

    if (members->count == 1) {
        PtrList_t_Clear_00605A80(SquadSortedList(self));
        CAutoPed* only = members->head ? (CAutoPed*)members->head->data : nullptr;
        self->sortedMembers[0] = only;
        only->squadController->inFormation = 1;
        self->dirty = 1;
        return;
    }

    if (forceSort || ((CAutoPed*)self->sortedMembers[0])->motion->m_speed_34 != 0.0f) {
        CSquad_SortMembers_004A1080(self);
    }
    CFormationController* formation = SquadFormation(self);
    CFormationController_Update_00499940(formation, self->sortedMembers[0], self->dirty);
    CFormationController_AssignPeds_00498D20(formation, self->sortedMembers, self->dirty);
}

// Moves a ped into this squad. One who is in the squad of his own brings its members along.
// Returns 0 for this squad's leader, who is always in it.
// @fn 0x007CFC60 eax(ecx,s0)
extern "C" int32_t CSquad_AddMember_007CFC60(CSquad* self, CAutoPed* ped)
{
    if (ped == self->leader) {
        return 0;
    }
    CSquadController* controller = ped->squadController;
    if (controller->ownSquad == controller->squad) {
        CSquad_MergeSquad_007CFBE0(self, (CSquad*)controller->ownSquad);
    }
    CSquad_RemoveMember_004A1560((CSquad*)ped->squadController->squad, ped);
    PtrList_t_PushFront_00556F10(SquadMembers(self), ped);
    ped->squadController->squad = self;
    CSquad_Rebuild_004A14B0(self, 1);
    return 1;
}

// Every ped starts out as the leader of a squad of his own.
// @fn 0x004A16E0 eax(ecx,s0)
extern "C" CSquadController* CSquadController_CSquadController_004A16E0(CSquadController* self, CAutoPed* ped)
{
    self->vtable = (void**)vt_CSquadController_0065947C;
    InitEmptyPoint(PointAt(self, 0x4));
    InitEmptyPoint(PointAt(self, 0x20));
    InitEmptyPoint(PointAt(self, 0x3C));

    CSquad* squad = (CSquad*)Mem_Alloc_00580ED0(0x468);
    if (squad) {
        squad = CSquad_CSquad_004A1350(squad, ped);
    }
    self->ownSquad = squad;
    self->squad = squad;
    self->inFormation = 1;
    AT(int32_t, self, 0x68) = 1;
    return self;
}

// @fn 0x004A17A0 eax(ecx,s0:b)
extern "C" CSquad* CSquad_ScalarDeletingDestructor_004A17A0(CSquad* self, uint8_t flags)
{
    CSquad_Destructor_CSquad_004A1450(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}
