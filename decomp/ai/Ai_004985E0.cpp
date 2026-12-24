// Where each place of a squad's formation is and who gets it (CFormationController), how fast a
// ped walks and which way it faces (CPedMotion), and following the path node by node (CNavigation).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CFormationController.h"
#include "mh2/classes/CGraphPath.h"
#include "mh2/classes/CMobileNavPoint.h"
#include "mh2/classes/CNavLine.h"
#include "mh2/classes/CNavNodeFinder_t.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/String_t.h"

// CNavPoint::type: what the reference points at.
enum {
    NAVPOINT_PED = 0,
    NAVPOINT_NODE = 2,
    NAVPOINT_FORMATION = 5,
    NAVPOINT_NONE = 6,
};

enum { MAX_FORMATION_SLOTS = 8 };

enum { CLASS_HUNTER = 0x1F };  // CEntity::classFlags, all of these bits

// CNavTactics::mode
enum { NAVMODE_POSITION = 4, NAVMODE_BACK_AWAY = 5, NAVMODE_STRAFE = 6 };

// CPedPerception_t::bodyFlags; they decide how far ahead of a moving ped the formation is kept
static const uint32_t BODY_FLAG_100 = 0x100;
static const uint32_t BODY_FLAG_200 = 0x200;

static const uint32_t AUTOPED_FLAG_400 = 0x400;  // CAutoPed::autoPedFlags, go in the direction at F80
static const uint32_t PED_FLAG_10 = 0x10;        // CPed::pedFlags

// CPedMotion speeds
static const float SPEED_STOP = 0.0f;
static const float SPEED_WALK = 0.5f;
static const float SPEED_RUN = 0.75f;
static const float SPEED_NO_OVERRIDE = -1.0f;

static const float FLOAT_MAX = 3.4028234663852886e+38f;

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
extern const Vec4 g_AxisY_006B3228;
extern int32_t g_CutsceneRunning_0078D584;
extern uint8_t vt_CNavigation_006593C8[];
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CMobileNavPoint_0065939C[];
extern uint8_t vt_CNavLine_0065935C[];
extern uint8_t vt_CGraphPath_0063BC8C[];

float RandomFloatInRange_0057DC70(float low, float high);
float GetGameTimeSeconds_00414DA0();

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
float Vec3_Length_0060DA40(const void* v);
int32_t Vec3IsZero_0041A300(const void* self);
void Vec3ScaleTo_0041A350(void* out, const void* v, float scale);
void Vec3Normalise_0041A840(void* self);
float ACos_004226E0(float x);
float ArcSin_0049AA50(float x);
float AngleBetweenVectorsDeg_00422760(const void* a, const void* b);
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);

CNavPoint* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
void CNavPoint_SetPed_0049D140(CNavPoint* self, CAutoPed* ped);
void CNavPoint_SetNode_0049D120(CNavPoint* self, void* node);
void CNavPoint_operatorAssign_0049CF00(CNavPoint* self, const CNavPoint* other);
int32_t CNavPoint_IsTargetValid_00469BE0(const CNavPoint* self);
void CNavLine_SetPoints_0049D4B0(CNavLine* self, const CNavPoint* start, const CNavPoint* end);
void CNavLine_Update_0049D340(CNavLine* self);
void LinkedList_t_Remove_004EBA80(LinkedList_t* self, LinkedListNode_t* node);
void* String_t_String_t_005FDA60(String_t* self);
void* CNavNodeFinder_t_CNavNodeFinder_004A0900(CNavNodeFinder_t* self);

void CFormationController_SetLeader_00497E30(CFormationController* self, CAutoPed* leader);
void CFormationController_AssignSlotToPed_004989E0(CFormationController* self, FormationSlot* slot, CAutoPed* ped);

int32_t CPedMotion_IsStopped_004755E0(CPedMotion* self);
void CPedMotion_Stop_00499C70(CPedMotion* self);
void CPedMotion_SetSpeedWalk_00499C50(CPedMotion* self);
void CPedMotion_SetSpeedRun_00499C30(CPedMotion* self);
void CPedMotion_SetArriveDistances_00499DA0(CPedMotion* self, float radius, int32_t slack);
void CPedMotion_UpdateTurnOnSpot_0049A660(CPedMotion* self);
float CPedMotion_GetTurnSpeed_00499AB0(CPedMotion* self, float angle);
void CPedMotion_ScaleVelocity_0049A770(CPedMotion* self);

int32_t CPedSpace_AvoidObstacles_004A3AF0(CPedSpace* self, const Vec3* direction);

const Vec3* CNavigation_GetMoveDir_00475620(CNavigation* self);
int32_t CNavTactics_IsStopped_0049D4D0(CNavTactics* self);
int32_t CNavigation_IsLineClear_0049B0A0(CNavigation* self, const CNavLine* line, void* goalNode);
void CNavigation_UpdateCurrentNode_0049ABE0(CNavigation* self);
int32_t CNavigation_CheckPathBlocked_0049AC50(CNavigation* self);
int32_t CNavigation_TryDirectFormationMove_0049B530(CNavigation* self);
int32_t CNavigation_TryDirectMove_0049B890(CNavigation* self);
int32_t CNavigation_TryDirectToTarget_0049BAB0(CNavigation* self);
}
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x00414DA0 st0()
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060D910 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A350 void(ecx,s0,s1)
// @abi 0x0041A840 void(ecx)
// @abi 0x004226E0 st0(s0)
// @abi 0x0049AA50 st0(s0)
// @abi 0x00422760 st0(ecx,s0)
// @abi 0x0057F450 void(ecx,s0,s1:b)
// @abi 0x00580390 void(ecx,s0,s1)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x0049D140 void(ecx,s0)
// @abi 0x0049D120 void(ecx,s0)
// @abi 0x0049CF00 void(ecx,s0)
// @abi 0x00469BE0 eax(ecx)
// @abi 0x0049D4B0 void(ecx,s0,s1)
// @abi 0x0049D340 void(ecx)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x004A0900 eax(ecx)
// @abi 0x00497E30 void(ecx,s0)
// @abi 0x004989E0 void(ecx,s0,s1)
// @abi 0x004755E0 eax(ecx)
// @abi 0x00499C70 void(ecx)
// @abi 0x00499C50 void(ecx)
// @abi 0x00499C30 void(ecx)
// @abi 0x00499DA0 void(ecx,s0,s1)
// @abi 0x0049A660 void(ecx)
// @abi 0x00499AB0 st0(ecx,s0)
// @abi 0x0049A770 void(ecx)
// @abi 0x004A3AF0 eax(ecx,s0)
// @abi 0x00475620 eax(ecx)
// @abi 0x0049D4D0 eax(ecx)
// @abi 0x0049B0A0 eax(ecx,s0,s1)
// @abi 0x0049ABE0 void(ecx)
// @abi 0x0049AC50 eax(ecx)
// @abi 0x0049B530 eax(ecx)
// @abi 0x0049B890 eax(ecx)
// @abi 0x0049BAB0 eax(ecx)

static inline float GameTimeSeconds() { return (float)(g_GameTimeMs_006ECE6C / 1000.0); }

static inline float RadiansToDegrees(float radians) { return (float)(radians * 180.0 / 3.1415927410125732); }

// Limits a sine or cosine to -1..1.
static inline float ClampToUnit(float value)
{
    if (value < -1.0f) {
        return -1.0f;
    }
    if (value > 1.0f) {
        return 1.0f;
    }
    return value;
}

static inline bool IsNearlyZero(const Vec4* v)
{
    const float epsilon = 1e-05f;
    return __builtin_fabsf(v->x) <= epsilon && __builtin_fabsf(v->y) <= epsilon && __builtin_fabsf(v->z) <= epsilon;
}

static inline void ScaleToUnitLength(Vec4* v)
{
    float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
    Vec3_Scale_0060D860(v, v, scale);
}

static inline void CopyVector(Vec4* to, const Vec4* from)
{
    to->x = from->x;
    to->y = from->y;
    to->z = from->z;
    to->w = from->w;
}

// The clump's frame has the entity's world matrix at 40: right, up, at and position.
static inline uint8_t* EntityFrame(const CEntity* entity) { return *(uint8_t**)entity->clump; }
static inline const Vec4* EntityRight(const CEntity* entity) { return &AT(const Vec4, EntityFrame(entity), 0x40); }
static inline const Vec4* EntityForward(const CEntity* entity) { return &AT(const Vec4, EntityFrame(entity), 0x60); }
static inline const Vec4* EntityPosition(const CEntity* entity) { return &AT(const Vec4, EntityFrame(entity), 0x70); }

static inline CNavTactics* NavigationOf(const CAutoPed* ped) { return (CNavTactics*)ped->navigation; }
static inline CAutoPed* OwnPed(const CPedMotion* self) { return (CAutoPed*)self->ped; }
static inline const Vec4* MoveVelocity(const CAutoPed* ped) { return (const Vec4*)ped->moveVelocity; }

static inline FormationSlot* Slots(CFormationController* self) { return &AT(FormationSlot, self, 0x15C); }
static inline Vec4* Heading(CFormationController* self) { return &AT(Vec4, self, 0x3C); }
static inline Vec4* Sideways(CFormationController* self) { return &AT(Vec4, self, 0x4C); }

// The points and lines embedded in CNavigation.
static inline CMobileNavPoint* CurrentPoint(CNavigation* self) { return &AT(CMobileNavPoint, self, 0x1B0); }
static inline CNavLine* MoveLine(CNavigation* self) { return &AT(CNavLine, self, 0x1DC); }    // current point to movePoint
static inline CNavLine* FinalLine(CNavigation* self) { return &AT(CNavLine, self, 0x21C); }   // current point to finalPoint
static inline CNavLine* TargetLine(CNavigation* self) { return &AT(CNavLine, self, 0x25C); }  // current point to targetPoint
static inline CGraphPath* Path(CNavigation* self) { return &AT(CGraphPath, self, 0x2AC); }
static inline LinkedList_t* PathNodes(CNavigation* self) { return &AT(LinkedList_t, self, 0x2B0); }
static inline int32_t& PathCost(CNavigation* self) { return AT(int32_t, self, 0x2D0); }
static inline int32_t& TooSteep(CNavigation* self) { return AT(int32_t, self, 0x2E0); }

static inline const Vec3* PositionOf(const CNavPoint* point) { return point ? &point->m_pos : nullptr; }
static inline const Vec3* DirectionOf(const CNavLine* line) { return line->length > 0.0f ? &line->direction : nullptr; }

// Virtual functions of CNavigation, by vtable offset.
static inline void CalculatePath(CNavigation* self) { CallThis<void>(VFUNC(self, 0x4), self); }
static inline int32_t MustFollowPath(CNavigation* self) { return CallThis<int32_t>(VFUNC(self, 0x14), self); }
static inline int32_t HasArrived(CNavigation* self) { return CallThis<int32_t>(VFUNC(self, 0x18), self); }
static inline int32_t IsWithinDistanceOfTarget(CNavigation* self, float distance)
{
    return CallThis<int32_t>(VFUNC(self, 0x1C), self, distance);
}
static inline int32_t IsAtNode(CNavigation* self) { return CallThis<int32_t>(VFUNC(self, 0x20), self); }

static inline void InitPoint(CNavPoint* point, void* vtable)
{
    point->vtable = (void**)vtable;
    point->m_pos.x = 0.0f;
    point->m_pos.y = 0.0f;
    point->m_pos.z = 0.0f;
    point->posW = 0.0f;
    point->type = NAVPOINT_NONE;
    point->reference = nullptr;
}

// As in the original, the two blocked fields are not set.
static inline void InitLine(CNavLine* line, const CNavPoint* start, const CNavPoint* end)
{
    line->vtable = (void**)vt_CNavLine_0065935C;
    AT(Vec4, line, 0xC) = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, line, 0x1C) = {0.0f, 0.0f, 0.0f, 0.0f};
    CNavLine_SetPoints_0049D4B0(line, start, end);
}

// Works out where a place in the formation is: beside and behind the leader, and a little ahead
// of that when the ped it is linked to is moving. Places in the rear rows are where the leader
// is. Returns 0 if the place is unused or there is no leader.
// @fn 0x004985E0 eax(ecx,s0)
extern "C" int32_t CFormationController_ComputeSlotPosition_004985E0(CFormationController* self, FormationSlot* slot)
{
    int32_t linkedSlot = slot->linkedSlot;
    if (linkedSlot == -1) {
        return 0;
    }
    CAutoPed* leader = Slots(self)[self->leaderIndex].ped;
    float lateral = (float)((double)(int32_t)((uint32_t)self->leaderIndex - slot->column) * slot->lateralOffset);
    if (!leader) {
        return 0;
    }

    uint32_t bodyFlags = ((const CPedPerception_t*)leader->perception)->bodyFlags;
    float lead;
    if (bodyFlags & BODY_FLAG_100) {
        lead = 0.8f;
    } else if (bodyFlags & BODY_FLAG_200) {
        lead = 1.2f;
    } else {
        lead = 0.35f;
    }
    Vec4 velocity;
    CopyVector(&velocity, MoveVelocity(leader));

    if (slot->row > 0) {
        CNavPoint point;
        CNavPoint_CNavPointPed_0049D060(&point, leader);
        slot->position.x = point.m_pos.x;
        slot->position.y = point.m_pos.y;
        slot->position.z = point.m_pos.z;
        slot->position.w = point.posW;
        return 1;
    }

    Vec4 rearOffset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 sideOffset = {0.0f, 0.0f, 0.0f, 0.0f};
    bool isHunter = (leader->classFlags & CLASS_HUNTER) == CLASS_HUNTER;
    int32_t headingChanged = AT(int32_t, self, 0x3DC);
    if (!Vec3IsZero_0041A300(&velocity) && !headingChanged) {
        if (isHunter && CNavigation_GetMoveDir_00475620(NavigationOf(leader))) {
            Vec3ScaleTo_0041A350(&rearOffset, CNavigation_GetMoveDir_00475620(NavigationOf(leader)), slot->rearOffset);
            Vec4 side;
            Vec3_Cross_0060D910(&side, &g_AxisY_006B3228, CNavigation_GetMoveDir_00475620(NavigationOf(leader)));
            if (Vec3IsZero_0041A300(&side)) {
                side.x = 1.0f;  // straight up or down: any side will do
            }
            Vec3Normalise_0041A840(&side);
            Vec3_Scale_0060D860(&sideOffset, &side, lateral);
        } else if (Vec3_Dot_0060D8E0(&velocity, EntityForward(leader)) > 0.0f) {
            Vec3ScaleTo_0041A350(&rearOffset, EntityForward(leader), slot->rearOffset);
            Vec3ScaleTo_0041A350(&sideOffset, EntityRight(leader), lateral);
        } else {
            // Walking backwards.
            Vec3ScaleTo_0041A350(&rearOffset, EntityForward(leader), -slot->rearOffset);
            Vec3ScaleTo_0041A350(&sideOffset, EntityRight(leader), lateral);
        }
    } else if (isHunter && CNavigation_GetMoveDir_00475620(NavigationOf(leader)) &&
               !CPedMotion_IsStopped_004755E0(leader->motion)) {
        Vec3ScaleTo_0041A350(&rearOffset, CNavigation_GetMoveDir_00475620(NavigationOf(leader)), slot->rearOffset);
        Vec4 side;
        Vec3_Cross_0060D910(&side, &g_AxisY_006B3228, CNavigation_GetMoveDir_00475620(NavigationOf(leader)));
        Vec3_Scale_0060D860(&sideOffset, &side, lateral);
    } else {
        Vec3_Scale_0060D860(&rearOffset, Heading(self), slot->rearOffset);
        Vec3_Scale_0060D860(&sideOffset, Sideways(self), lateral);
    }

    CNavPoint leaderPoint;
    InitPoint(&leaderPoint, vt_CNavPoint_0063E214);
    Vec3_Add_0060D800(&slot->position, &rearOffset, &sideOffset);
    CNavPoint_SetPed_0049D140(&leaderPoint, leader);
    Vec3_Add_0060D800(&slot->position, &slot->position, &leaderPoint.m_pos);

    if (lead > 0.0f) {
        Vec4 ahead;
        CopyVector(&ahead, MoveVelocity(Slots(self)[linkedSlot].ped));
        if (!Vec3IsZero_0041A300(&ahead)) {
            Vec3Normalise_0041A840(&ahead);
            Vec3_Scale_0060D860(&ahead, &ahead, lead);
            Vec3_Add_0060D800(&slot->position, &slot->position, &ahead);
        }
    }
    return 1;
}

// Gives each free place to the ped without one that has to turn the least from the direction of
// the formation to get there; another ped has to be 5 degrees better to be preferred. Stops as
// soon as nobody is left.
// @fn 0x00498AD0 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void CFormationController_AssignPedsToSlots_00498AD0(CFormationController* self, CAutoPed** peds, uint32_t numPeds,
                                                                FormationSlot** slots, uint32_t numSlots,
                                                                const Vec4* /*centre*/, const Vec4* direction)
{
    Vec4 toSlot = {0.0f, 0.0f, 0.0f, 0.0f};
    uint32_t numAssigned = 0;
    for (uint32_t i = 0; i < numSlots; i++) {
        if (slots[i]->occupied) {
            continue;
        }
        CAutoPed* best = nullptr;
        float bestAngle = 720.0f;
        for (uint32_t j = 0; j < numPeds; j++) {
            CAutoPed* ped = peds[j];
            if (ped->squadController->inFormation) {
                continue;
            }
            Vec3_Sub_0060D830(&toSlot, &slots[i]->position, PositionOf(CurrentPoint(NavigationOf(ped))));
            float angle = 0.0f;
            if (!IsNearlyZero(&toSlot)) {
                ScaleToUnitLength(&toSlot);
                float cosine = ClampToUnit(Vec3_Dot_0060D8E0(&toSlot, direction));
                angle = RadiansToDegrees(ACos_004226E0(cosine));
            }
            if (bestAngle > angle + 5.0) {
                best = peds[j];
                bestAngle = angle;
            }
        }
        if (!best) {
            return;
        }
        CFormationController_AssignSlotToPed_004989E0(self, slots[i], best);
        numAssigned++;
        if (numAssigned == numSlots) {
            return;
        }
    }
}

// Puts the squad into the formation: the leader (the first ped) first, then the places next to
// him, then those next to these, and so on. The places of one depth are shared out together, by
// the average direction in which the peds they are linked to are going.
// @fn 0x00498D20 void(ecx,s0,s1)
extern "C" void CFormationController_AssignPeds_00498D20(CFormationController* self, CAutoPed** peds, uint32_t numPeds)
{
    for (uint32_t i = 1; i < numPeds; i++) {
        peds[i]->squadController->inFormation = 0;
    }
    CFormationController_SetLeader_00497E30(self, peds[0]);

    for (uint32_t depth = 1; depth <= self->maxDepth; depth++) {
        FormationSlot* freeSlots[MAX_FORMATION_SLOTS];
        uint32_t numFree = 0;
        for (int32_t i = 0; i < MAX_FORMATION_SLOTS; i++) {
            FormationSlot* slot = &Slots(self)[i];
            if ((uint32_t)slot->depth != depth) {
                continue;
            }
            if (!Slots(self)[slot->linkedSlot].ped) {
                return;
            }
            if (!slot->occupied) {
                freeSlots[numFree] = slot;
                CFormationController_ComputeSlotPosition_004985E0(self, slot);
                numFree++;
            }
        }

        Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
        for (uint32_t i = 0; i < numFree; i++) {
            CAutoPed* linkedPed = Slots(self)[freeSlots[i]->linkedSlot].ped;
            Vec3_Add_0060D800(&centre, &centre, &freeSlots[i]->position);
            const Vec3* moveDirection = DirectionOf(MoveLine(NavigationOf(linkedPed)));
            if (moveDirection) {
                Vec3_Add_0060D800(&direction, &direction, moveDirection);
            } else if (IsNearlyZero(Heading(self))) {
                CopyVector(&direction, EntityForward(linkedPed));  // replaces the sum so far, as in the original
            } else {
                Vec3_Add_0060D800(&direction, &direction, Heading(self));
            }
        }
        float count = (float)numFree;
        float scale = count == 0.0f ? 0.0f : (float)(1.0 / count);
        Vec3_Scale_0060D860(&centre, &centre, scale);
        Vec3_Scale_0060D860(&direction, &direction, scale);
        CFormationController_AssignPedsToSlots_00498AD0(self, peds, numPeds, freeSlots, numFree, &centre, &direction);
    }
}

// Chooses between standing, walking and running by the distance to the target, and returns the
// speed. The override and the walk-only limit apply to m_speed only while this runs, except that
// they stay when the tactics say the ped is stopped (as in the original).
// @fn 0x0049A030 st0(ecx,s0,s1)
extern "C" float CPedMotion_UpdateSpeed_0049A030(CPedMotion* self, const CNavPoint* current, const CNavPoint* target)
{
    if (self->stopped) {
        CPedMotion_Stop_00499C70(self);
        return 0.0f;
    }

    float savedSpeed = self->m_speed;
    if (self->speedOverride != SPEED_NO_OVERRIDE) {
        self->m_speed = self->speedOverride;
    }
    if (self->walkOnly && self->m_speed > SPEED_WALK) {
        self->m_speed = SPEED_WALK;
    }

    if (target->type == NAVPOINT_NONE) {
        CPedMotion_Stop_00499C70(self);
        self->m_speed = savedSpeed;
        return self->m_speed_34;
    }

    CNavLine line;  // not used any further
    InitLine(&line, current, target);

    CNavTactics* navigation = NavigationOf(OwnPed(self));
    if (CNavTactics_IsStopped_0049D4D0(navigation)) {
        CPedMotion_Stop_00499C70(self);
        return self->m_speed_34;
    }

    if (self->m_speed_34 == SPEED_STOP) {
        // Something that can move has to get further away before the ped sets off again.
        float startDistance = CNavPoint_IsTargetValid_00469BE0(target) ? self->departRadius : self->arriveRadius;
        if (!IsWithinDistanceOfTarget(navigation, startDistance)) {
            CPedMotion_SetSpeedWalk_00499C50(self);
        }
    }
    if (self->m_speed_34 == SPEED_WALK) {
        CNavPoint_IsTargetValid_00469BE0(target);  // the answer makes no difference here
        if (!IsWithinDistanceOfTarget(navigation, AT(float, self, 0x54))) {
            CPedMotion_SetSpeedRun_00499C30(self);
        } else if (IsWithinDistanceOfTarget(navigation, self->arriveRadius)) {
            CPedMotion_Stop_00499C70(self);
        } else {
            CPedMotion_SetSpeedWalk_00499C50(self);
        }
    }
    if (self->m_speed_34 == SPEED_RUN) {
        if (IsWithinDistanceOfTarget(navigation, self->arriveRadius)) {
            CPedMotion_Stop_00499C70(self);
        } else if (IsWithinDistanceOfTarget(navigation, self->runDistance)) {
            CPedMotion_SetSpeedWalk_00499C50(self);
        } else {
            CPedMotion_SetSpeedRun_00499C30(self);
        }
    }
    self->m_speed = savedSpeed;
    return self->m_speed_34;
}

// Copies a direction without its height and makes it one long. Uses the fallback when there is
// no direction or nothing is left of it.
static inline void SetFlatDirection(Vec4* out, const Vec4* direction, const Vec4* fallback)
{
    if (!direction) {
        CopyVector(out, fallback);
        return;
    }
    CopyVector(out, direction);
    out->y = 0.0f;
    if (Vec3IsZero_0041A300(out)) {
        CopyVector(out, fallback);
    } else if (!Vec3IsZero_0041A300(out)) {
        ScaleToUnitLength(out);
    }
}

// Sets the direction to move in (+14) and to face (+80), the movement as seen from the body
// (+70 sideways, +74 forwards) and the angle left to turn, negative to the other side.
// @fn 0x0049A210 void(ecx,s0,s1,s2)
extern "C" void CPedMotion_UpdateHeading_0049A210(CPedMotion* self, const Vec4* forward, const Vec4* lookDirection,
                                                  const Vec4* moveDirection)
{
    Vec4 flatForward = {forward->x, 0.0f, forward->z, forward->w};
    if (!IsNearlyZero(&flatForward)) {
        ScaleToUnitLength(&flatForward);
    }

    Vec4* move = &AT(Vec4, self, 0x14);
    Vec4* face = &AT(Vec4, self, 0x80);
    SetFlatDirection(move, moveDirection, &flatForward);
    SetFlatDirection(face, lookDirection, move);

    // A walking ped, and any ped in a cutscene, moves relative to where it is going to face, the
    // others relative to where they face now.
    Matrix body = {};
    body.m[3][3] = 1.0f;
    bool useNewFacing = self->m_speed_34 == SPEED_WALK || g_CutsceneRunning_0078D584 != 0 ||
                        (OwnPed(self)->pedFlags & PED_FLAG_10);
    const Vec4* bodyForward = useNewFacing ? face : forward;
    body.m[2][0] = bodyForward->x;
    body.m[2][1] = 0.0f;
    body.m[2][2] = bodyForward->z;
    body.m[2][3] = bodyForward->w;
    body.m[1][0] = g_AxisY_006B3228.x;
    body.m[1][1] = g_AxisY_006B3228.y;
    body.m[1][2] = g_AxisY_006B3228.z;
    body.m[1][3] = g_AxisY_006B3228.w;
    Vec3_Cross_0060D910(body.m[0], body.m[2], body.m[1]);

    Matrix toBody = {};
    toBody.m[3][3] = 1.0f;
    Matrix_Invert_0057F450(&toBody, &body, false);
    Vec4 localMove = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&localMove, move, &toBody);

    float& sideways = AT(float, self, 0x70);
    float& forwards = AT(float, self, 0x74);
    sideways = localMove.x;
    forwards = localMove.z;
    float lengthSquared = (float)((double)sideways * sideways + (double)forwards * forwards);
    float length = (float)sqrt(lengthSquared);
    sideways = sideways / length;
    forwards = forwards / length;

    float side = Vec3_Dot_0060D8E0(EntityRight(OwnPed(self)), face);
    float angle = AngleBetweenVectorsDeg_00422760(EntityForward(OwnPed(self)), face);
    float& turnDirection = AT(float, self, 0x78);
    self->turnAngle = angle;
    AT(float, self, 0x7C) = 0.0f;
    if (angle < 2.1f) {
        turnDirection = 0.0f;
        self->turnAngle = 0.0f;
        return;
    }
    if (side < 0.0f) {
        self->turnAngle = -angle;
    }
    turnDirection = AT(float, self, 0x94) < 0.0f ? -1.0f : 1.0f;  // by the turn speed of the last update
}

// Sets how close to the target the ped stops, with the usual small radius.
// @fn 0x0049A790 void(ecx,s0)
extern "C" void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t slack)
{
    CPedMotion_SetArriveDistances_00499DA0(self, 0.65f, slack);
}

// Works out speed, heading and turn speed for this frame from where the navigation wants to go.
// lookAt, if given, is a position to face while moving.
// @fn 0x0049A7F0 void(ecx,s0)
extern "C" void CPedMotion_Update_0049A7F0(CPedMotion* self, const Vec3* lookAt)
{
    self->previousSpeed = self->wantedSpeed;
    CPedSpace* pedSpace = OwnPed(self)->pedSpace;
    CNavTactics* navigation = NavigationOf(OwnPed(self));
    if (!DirectionOf(MoveLine(navigation))) {
        self->turnAngle = 0.0f;
        AT(float, self, 0x94) = 0.0f;
        self->wantedSpeed = 0.0f;
        self->m_speed_34 = 0.0f;
        return;
    }

    CNavPoint target;
    InitPoint(&target, vt_CNavPoint_0063E214);
    bool finalBlocked = FinalLine(NavigationOf(OwnPed(self)))->blocked != 0;
    CNavPoint_operatorAssign_0049CF00(&target, finalBlocked ? &navigation->targetPoint : &navigation->finalPoint);
    CallThis<float>(VFUNC(self, 0x4), self, CurrentPoint(navigation), &target);  // UpdateSpeed

    const void* direction = DirectionOf(MoveLine(navigation));
    CAutoPed* ped = OwnPed(self);
    const Vec4* forcedDirection = &AT(const Vec4, ped, 0xF80);
    if ((ped->autoPedFlags & AUTOPED_FLAG_400) && !Vec3IsZero_0041A300(forcedDirection)) {
        direction = forcedDirection;
    } else if (self->m_speed_34 != SPEED_STOP && !TooSteep(navigation) && navigation->mode != NAVMODE_BACK_AWAY &&
               navigation->mode != NAVMODE_POSITION && navigation->mode != NAVMODE_STRAFE) {
        CPedSpace_AvoidObstacles_004A3AF0(pedSpace, CNavigation_GetMoveDir_00475620(navigation));
        direction = &AT(const Vec4, pedSpace, 0x2AC);
    }

    // UpdateHeading
    if (lookAt) {
        Vec4 lookDirection = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&lookDirection, lookAt, EntityPosition(OwnPed(self)));
        if (!IsNearlyZero(&lookDirection)) {
            ScaleToUnitLength(&lookDirection);
        }
        CallThis<void>(VFUNC(self, 0x8), self, EntityForward(OwnPed(self)), &lookDirection, direction);
    } else {
        CallThis<void>(VFUNC(self, 0x8), self, EntityForward(OwnPed(self)), (const Vec4*)nullptr, direction);
    }
    CPedMotion_UpdateTurnOnSpot_0049A660(self);
    AT(float, self, 0x94) = CPedMotion_GetTurnSpeed_00499AB0(self, self->turnAngle);
    CPedMotion_ScaleVelocity_0049A770(self);
}

// Brings the line up to date and forgets that something was in the way. The original also stores
// blockedByPed back into itself.
static inline void RefreshLine(CNavLine* line)
{
    CNavLine_Update_0049D340(line);
    line->blocked = 0;
}

// Makes the target the end of the walk, looks for a new path, and leaves it alone for 3 seconds.
static inline void FindNewPath(CNavigation* self)
{
    CNavigation_UpdateCurrentNode_0049ABE0(self);
    CNavPoint_operatorAssign_0049CF00(&self->finalPoint, &self->targetPoint);
    CalculatePath(self);
    self->repathTime = (float)(GameTimeSeconds() + 3.0);
}

// Moves on to the next node of the path when the ped is at one, or to the target after the last,
// and looks for another path when the way is blocked. On a steep slope the point ahead is put at
// the ped's own height.
// @fn 0x0049B640 void(ecx,s0)
extern "C" void CNavigation_UpdatePathProgress_0049B640(CNavigation* self, float slope)
{
    AT(int32_t, self, 0x31C) = 0;
    if (self->movePoint.type == NAVPOINT_FORMATION) {
        RefreshLine(MoveLine(self));
        if (!CNavigation_IsLineClear_0049B0A0(self, MoveLine(self), nullptr)) {
            CNavPoint_operatorAssign_0049CF00(&self->movePoint, &self->targetPoint);
        }
    }

    RefreshLine(FinalLine(self));
    if (IsAtNode(self) || HasArrived(self)) {
        if (self->pathCount > 1) {
            LinkedListNode_t* head = (LinkedListNode_t*)self->pathHead;
            CNavPoint_SetNode_0049D120(&self->movePoint, head->next->data);
            LinkedList_t_Remove_004EBA80(PathNodes(self), (LinkedListNode_t*)self->pathHead);
            PathCost(self) = 0;
        } else {
            CNavPoint_operatorAssign_0049CF00(&self->movePoint, &self->targetPoint);
        }
    }

    if (GameTimeSeconds() > self->repathTime) {
        RefreshLine(MoveLine(self));
        if (!CNavigation_IsLineClear_0049B0A0(self, MoveLine(self), nullptr)) {
            FindNewPath(self);
        }
    }

    if (__builtin_fabsf(slope) > 65.0f) {
        if (!CNavigation_IsLineClear_0049B0A0(self, MoveLine(self), nullptr)) {
            FindNewPath(self);
            return;
        }
        float height = self->m_posPos.y;
        void* finalReference = self->finalPoint.reference;
        self->finalPoint.m_pos.y = height;
        if (self->targetPoint.reference == finalReference) {
            self->targetPoint.m_pos.y = height;
        }
        if (self->movePoint.reference == finalReference) {
            self->movePoint.m_pos.y = height;
        }
    }
}

// The fields at 190, 2DC, 2E0, 2F0, 31C and 320 and the blocked fields of the lines are left as they were.
// @fn 0x0049BDB0 eax(ecx)
extern "C" CNavigation* CNavigation_CNavigation_0049BDB0(CNavigation* self)
{
    self->vtable = (void**)vt_CNavigation_006593C8;
    CNavNodeFinder_t_CNavNodeFinder_004A0900(&AT(CNavNodeFinder_t, self, 0x4));

    InitPoint(&AT(CNavPoint, self, 0xCC), vt_CNavPoint_0063E214);  // the node to walk to
    InitPoint(&self->targetPoint, vt_CNavPoint_0063E214);
    InitPoint(&self->finalPoint, vt_CNavPoint_0063E214);
    InitPoint(&self->movePoint, vt_CNavPoint_0063E214);
    InitPoint(&self->pathGoalPoint, vt_CNavPoint_0063E214);
    InitPoint(&AT(CNavPoint, self, 0x158), vt_CNavPoint_0063E214);
    InitPoint(&AT(CNavPoint, self, 0x174), vt_CNavPoint_0063E214);
    InitPoint(&AT(CNavPoint, self, 0x194), vt_CNavPoint_0063E214);

    CMobileNavPoint* current = CurrentPoint(self);
    InitPoint(current, vt_CMobileNavPoint_0065939C);
    current->velocity.x = 0.0f;
    current->velocity.y = 0.0f;
    current->velocity.z = 0.0f;
    current->velocityW = 0.0f;

    InitLine(MoveLine(self), current, &self->movePoint);
    InitLine(FinalLine(self), current, &self->finalPoint);
    InitLine(TargetLine(self), current, &self->targetPoint);
    AT(Vec4, self, 0x29C) = {0.0f, 0.0f, 0.0f, 0.0f};  // where to look when standing (?)

    CGraphPath* path = Path(self);
    path->vtable = (void**)vt_CGraphPath_0063BC8C;
    LinkedList_t* nodes = PathNodes(self);
    nodes->count = 0;
    nodes->head = nullptr;
    nodes->tail = nullptr;
    nodes->iter = nullptr;
    String_t_String_t_005FDA60(&AT(String_t, self, 0x2C8));
    AT(int32_t, self, 0x2C4) = 0;  // CGraphPath::IsNamed
    PathCost(self) = 0;
    AT(int32_t, self, 0x2C0) = 1;  // CGraphPath::IsOpen

    self->pathLength = FLOAT_MAX;
    self->m_isStuck = 0;
    AT(float, self, 0x2E8) = 1.0f;  // how close to a node counts as being there
    AT(int32_t, self, 0x2E4) = 0;
    self->run = 1;
    self->arriveRadius = 0.4f;
    AT(int32_t, self, 0x2FC) = 1;
    AT(int32_t, self, 0x324) = 0;
    AT(float, self, 0x2F4) = 0.0f;
    AT(int32_t, self, 0x328) = 0;
    self->repathTime = 0.0f;
    AT(uint16_t, self, 0x32C) = 0xFFFF;
    AT(uint8_t, self, 0x32E) = 0;

    // Random first times, so that the peds do not all run their tests in the same frame.
    float now = GameTimeSeconds();
    AT(float, self, 0x304) = (float)((double)RandomFloatInRange_0057DC70(0.0f, 0.31f) + now);
    now = GameTimeSeconds();
    self->directMoveTime = (float)((double)RandomFloatInRange_0057DC70(0.0f, 0.72f) + now);
    now = GameTimeSeconds();
    self->formationMoveTime = (float)((double)RandomFloatInRange_0057DC70(0.0f, 0.63f) + now);
    now = GameTimeSeconds();
    float firstBlockedCheck = (float)((double)RandomFloatInRange_0057DC70(0.0f, 0.12f) + now);
    AT(int32_t, self, 0x30C) = 0;
    AT(int32_t, self, 0x314) = 0;
    self->blockedCheckTime = firstBlockedCheck;
    return self;
}

// Decides which point the ped walks to next: straight to the end of the walk when the way there
// is clear and not steep, otherwise the next node of the path. CNavigation::turnAngle is really
// the slope of the way to that point in degrees, positive when it goes up.
// @fn 0x0049C380 void(ecx)
extern "C" void CNavigation_UpdateMoveTarget_0049C380(CNavigation* self)
{
    CNavLine* moveLine = MoveLine(self);
    const Vec3* moveDirection = DirectionOf(moveLine);
    if (moveDirection) {
        self->turnAngle = moveDirection->y;
        self->turnAngle = ClampToUnit(self->turnAngle);
        float sine = self->turnAngle;
        float cosineSquared = (float)(1.0 - (double)sine * sine);
        float cosine = (float)sqrt(cosineSquared);
        self->turnAngle = RadiansToDegrees((float)atan2(sine, cosine));
    } else {
        self->turnAngle = 0.0f;
    }
    if (self->turnAngle > 25.0f) {
        TooSteep(self) = 1;
        self->repathTime = (float)(GameTimeSeconds() + 5.0);
        if (self->finalPoint.type != NAVPOINT_FORMATION && self->pathCount <= 1) {
            CalculatePath(self);
        }
    } else {
        TooSteep(self) = 0;
    }

    if (MustFollowPath(self)) {
        CNavigation_UpdatePathProgress_0049B640(self, self->turnAngle);
        return;
    }
    if (CNavigation_TryDirectFormationMove_0049B530(self)) {
        return;
    }

    float finalSlope = 0.0f;
    const Vec3* finalDirection = DirectionOf(FinalLine(self));
    if (finalDirection) {
        finalSlope = RadiansToDegrees(ArcSin_0049AA50(ClampToUnit(finalDirection->y)));
    }
    if (finalSlope < 25.0f &&
        (self->finalPoint.reference != self->targetPoint.reference || self->targetPoint.type == NAVPOINT_PED)) {
        if (CNavigation_TryDirectMove_0049B890(self)) {
            return;
        }
        if (AT(int32_t, self, 0x2DC) == 0 && CNavigation_TryDirectToTarget_0049BAB0(self)) {
            return;
        }
    }

    CNavigation_CheckPathBlocked_0049AC50(self);
    if (!CNavigation_IsLineClear_0049B0A0(self, moveLine, nullptr)) {
        CNavigation_UpdateCurrentNode_0049ABE0(self);
        CalculatePath(self);
        if (!CNavPoint_IsTargetValid_00469BE0(&self->targetPoint)) {
            self->repathTime = (float)(GetGameTimeSeconds_00414DA0() + 5.0);
        }
    }

    // Take the first node of the path, dropping those the ped is at already.
    for (;;) {
        LinkedListNode_t* head = (LinkedListNode_t*)self->pathHead;
        if (head && head->data) {
            CNavPoint_SetNode_0049D120(&self->movePoint, head->data);
        } else {
            self->movePoint.m_pos.x = self->targetPoint.m_pos.x;
            self->movePoint.m_pos.y = self->targetPoint.m_pos.y;
            self->movePoint.m_pos.z = self->targetPoint.m_pos.z;
            self->movePoint.type = self->targetPoint.type;
            self->movePoint.reference = self->targetPoint.reference;
        }
        CNavLine_Update_0049D340(moveLine);
        if (self->movePoint.reference == self->targetPoint.reference || !IsAtNode(self) || self->pathCount <= 0) {
            break;
        }
        LinkedList_t_Remove_004EBA80(PathNodes(self), (LinkedListNode_t*)self->pathHead);
        PathCost(self) = 0;
    }

    if (self->movePoint.type == NAVPOINT_NODE) {
        CNavigation_UpdatePathProgress_0049B640(self, self->turnAngle);
    }
    CNavLine_Update_0049D340(moveLine);
}
