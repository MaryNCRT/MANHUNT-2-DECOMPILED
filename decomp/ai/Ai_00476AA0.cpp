// The peds' acts (goto, intercept, patrol, evade, orbit, peek, hide): starting, stopping, comparing
// and copying them to another ped, plus the small target tests the melee and cover fights use.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActEvade.h"
#include "mh2/classes/CPedActFindSpace.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGoto.h"
#include "mh2/classes/CPedActGroupNav.h"
#include "mh2/classes/CPedActHide.h"
#include "mh2/classes/CPedActIdle.h"
#include "mh2/classes/CPedActIntercept.h"
#include "mh2/classes/CPedActOrbit.h"
#include "mh2/classes/CPedActPatrol.h"
#include "mh2/classes/CPedActPeek.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CRelativePerception_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

// CPedAct::m_type
enum PedActType : int32_t {
    kActGoto = 1,
    kActGroupNav = 6,
    kActEvade = 7,
    kActOrbit = 8,
};

// CNavPoint::type and CNavigation::m_destType
enum NavPointType : int32_t {
    kNavPointNode = 2,
    kNavPointNone = 6,
};

extern "C" {
void* CPedAct_Ctor_00474350(CPedAct* self, word_t ped);
word_t CPedAct_GetPedNavigation_004742D0(CPedAct* self);
word_t CPedAct_GetPedMotion_004742E0(CPedAct* self);
void* CPedActGo_Ctor_00474B60(CPedActGo* self, word_t ped);
void CPedActGo_StartAway_0047BA40(CPedActGo* self, word_t from, float distance);
void CPedActFindSpace_Destruct_00475BE0(CPedActFindSpace* self);
void CPedActGoto_Destruct_004760E0(CPedActGoto* self);
void CPedActEvade_Destruct_00476840(CPedActEvade* self);
void CPedActOrbit_Destruct_004769B0(CPedActOrbit* self);
void CPedActGroupNav_EnterState0_00475D40(CPedActGroupNav* self);
int32_t CPedActGoto_HasPassedTarget_00478010(CPedActGoto* self, float distance);
void CPedActPeek_EnterState5_00475AC0(CPedActPeek* self, int32_t a1);
void CPedActPeek_ReleaseWallState_00476F00(CPedActPeek* self);
void CPedActPeek_ComputePeekEye_00477230(CPedActPeek* self);
void CPedActController_StartIntercept_00474900(CPedActController* self, CAutoPed* target);

void CAutoPed_SetTarget_0051EC10(CAutoPed* self, CAutoPed* target);
int32_t CAutoPed_GotoPosition_0051CB50(CAutoPed* self, void* node, int32_t a2);
int32_t CAutoPed_GotoPositionActD_0051CC30(CAutoPed* self, void* node, int32_t a2);
void CAutoPed_ClearAction4C8_0051D830(CAutoPed* self);

void CPedMotion_SetArriveRadius_00499D60(CPedMotion* self, float radius);
void CPedMotion_SetArriveDistancesDefault_004269DC(CPedMotion* self, int32_t shorter);
void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t spread);
void CPedMotion_SetFollowMode_0049A7B0(CPedMotion* self, int32_t mode);

void* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CPed* ped);
word_t CNavPoint_SetPed_0049D140(void* self, void* ped);
CPedPerception_t* CPedPerception_t_GetTargetPerception_004A76F0(CPedPerception_t* self);

word_t Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void PtrList_t_RemoveData_005F4450(PtrList_t* self, void* data);
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
int32_t Vec3IsZero_0041A300(const Vec3* self);
float Vec3_Length_0060DA40(const Vec3* v);
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);

int32_t IsTargetAimingAtPed_0047CD20(CAutoPed* ped);
int32_t IsTargetInMidRange_0047CAF0(CAutoPed* ped);
void* CPedActGoto_CPedActGoto_00477F40(CPedActGoto* self, word_t ped);
void* CPedActEvade_CPedActEvade_0047E650(CPedActEvade* self, word_t ped);

extern uint32_t g_GameTimeMs_006ECE6C;
extern PtrList_t g_PeekingPeds_006EAD10;
extern PtrList_t g_InterceptingPeds_006EAD20;
extern PtrList_t g_GotoPeds_006EAD30;

extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CPedActGroupNav_0063E344[];
extern uint8_t vt_CPedActGoto_0063E388[];
extern uint8_t vt_CPedActOrbit_0063E3CC[];
extern uint8_t vt_CPedActEvade_0063E434[];
}
// @abi 0x00474350 eax(ecx,s0)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x00474B60 eax(ecx,s0)
// @abi 0x0047BA40 void(ecx,s0,s1)
// @abi 0x00475BE0 void(ecx)
// @abi 0x004760E0 void(ecx)
// @abi 0x00476840 void(ecx)
// @abi 0x004769B0 void(ecx)
// @abi 0x00475D40 void(ecx)
// @abi 0x00478010 eax(ecx,s0)
// @abi 0x00475AC0 void(ecx,s0)
// @abi 0x00476F00 void(ecx)
// @abi 0x00477230 void(ecx)
// @abi 0x00474900 void(ecx,s0)
// @abi 0x0051EC10 void(ecx,s0)
// @abi 0x0051CB50 eax(ecx,s0,s1)
// @abi 0x0051CC30 eax(ecx,s0,s1)
// @abi 0x0051D830 void(ecx)
// @abi 0x00499D60 void(ecx,s0)
// @abi 0x004269DC void(ecx,s0)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x0049A7B0 void(ecx,s0)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x0049D140 eax(ecx,s0)
// @abi 0x004A76F0 eax(ecx)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x005F4450 void(ecx,s0)
// @abi 0x0057DBB0 eax(s0,s1)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0047CD20 eax(s0)

// Virtual functions of the acts, by vtable offset.
static void Act_Update(CPedAct* act) { CallThis<void>(VFUNC(act, 0x4), act); }
static void Act_Stop(CPedAct* act) { CallThis<void>(VFUNC(act, 0x8), act); }
static void Act_Start(CPedAct* act, void* target) { CallThis<void>(VFUNC(act, 0x18), act, target); }
static void Act_Slot28(CPedAct* act) { CallThis<void>(VFUNC(act, 0x28), act); }

static CPedMotion* Motion(CPedAct* act)
{
    return (CPedMotion*)CPedAct_GetPedMotion_004742E0(act);
}

static CNavigation* Navigation(CPedAct* act)
{
    return (CNavigation*)CPedAct_GetPedNavigation_004742D0(act);
}

static void* DestinationTarget(const CNavigation* navigation)
{
    return navigation->m_destType == kNavPointNone ? nullptr : navigation->m_pDestTarget;
}

static double GameTimeSeconds()
{
    return g_GameTimeMs_006ECE6C / 1000.0;
}

// What the ped knows about its target relative to itself.
static CRelativePerception_t* TargetInfo(CAutoPed* ped)
{
    return &AT(CRelativePerception_t, ped->perception, 0x108);
}

static CPedPerception_t* Perception(CAutoPed* ped)
{
    return (CPedPerception_t*)ped->perception;
}

// Same act type and same target object.
// @fn 0x00476AA0 eax(ecx,s0)
extern "C" int32_t CPedActGoto_IsSameAs_00476AA0(CPedActGoto* self, CPedActGoto* other)
{
    return self->m_type == other->m_type && other->m_targetPtr == self->m_targetPtr;
}

// Same act type, and both peds have the same target.
// @fn 0x00476B90 eax(ecx,s0)
extern "C" int32_t CPedActIntercept_IsSameAs_00476B90(CPedActIntercept* self, CPedActIntercept* other)
{
    return self->m_type == other->m_type && other->m_pPed->target == self->m_pPed->target;
}

// Makes the ped intercept its own target, unless the ped is flagged 0x800. Does not use the act.
// @fn 0x00476BC0 eax(ecx,s0)
extern "C" int32_t CPedActIntercept_GiveTo_00476BC0(CPedActIntercept* self, CAutoPed* ped)
{
    (void)self;
    CAutoPed* target = ped->target;
    if (ped->flags & 0x800) {
        return 0;
    }
    ped->actState = 4;
    AT(int32_t, ped->navigation, 0x2F8) = 1;
    CAutoPed_SetTarget_0051EC10(ped, target);
    CPedActController_StartIntercept_00474900(ped->actController, target);
    return 1;
}

// Whether the other act is a goto to the node this patrol is heading for.
// @fn 0x00476BE0 eax(ecx,s0)
extern "C" int32_t CPedActPatrol_IsSameAs_00476BE0(CPedActPatrol* self, CPedActGoto* other)
{
    return other->m_type == kActGoto && other->m_targetType == kNavPointNode
        && other->m_targetPtr == ((PtrListNode_t*)self->m_pCurrentNode)->data;
}

// Sends the ped to the node this patrol is heading for.
// @fn 0x00476C10 eax(ecx,s0)
extern "C" int32_t CPedActPatrol_GiveTo_00476C10(CPedActPatrol* self, CAutoPed* ped)
{
    if (AT(int32_t, Navigation(self), 0x2F8) != 0) {
        return CAutoPed_GotoPosition_0051CB50(ped, ((PtrListNode_t*)self->m_pCurrentNode)->data, 0);
    }
    return CAutoPed_GotoPositionActD_0051CC30(ped, ((PtrListNode_t*)self->m_pCurrentNode)->data, 0);
}

// Whether the other act is a goto and both peds navigate to the same thing.
// @fn 0x00476C50 eax(ecx,s0)
extern "C" int32_t CPedActGo_IsSameAs_00476C50(CPedActGo* self, CPedAct* other)
{
    if (other->m_type != kActGoto) {
        return 0;
    }
    void* ownTarget = DestinationTarget(Navigation(self));
    return ownTarget == DestinationTarget((CNavigation*)other->m_pPed->navigation);
}

// Sends the ped to where this act's ped is navigating.
// @fn 0x00476CB0 eax(ecx,s0)
extern "C" int32_t CPedActGo_GiveTo_00476CB0(CPedActGo* self, CAutoPed* ped)
{
    return CAutoPed_GotoPosition_0051CB50(ped, DestinationTarget(Navigation(self)), 0);
}

// Same act type, same thing to get away from, same distance.
// @fn 0x00476CF0 eax(ecx,s0)
extern "C" int32_t CPedActEvade_IsSameAs_00476CF0(CPedActEvade* self, CPedActEvade* other)
{
    return self->m_type == other->m_type && self->m_targetPtr == other->m_targetPtr
        && other->m_distance == self->m_distance;
}

// Same act type, target and radius range.
// @fn 0x00476D50 eax(ecx,s0)
extern "C" int32_t CPedActOrbit_IsSameAs_00476D50(CPedActOrbit* self, CPedActOrbit* other)
{
    return self->m_type == other->m_type && other->m_pTarget == self->m_pTarget
        && self->m_maxRadius == other->m_maxRadius && self->m_minRadius == other->m_minRadius;
}

// Whether the list holds the node; a null node is never in it.
// @fn 0x00476DB0 eax(ecx,s0)
extern "C" int32_t CNavigation_IsNodeInPath_00476DB0(PtrList_t* path, void* node)
{
    if (!node) {
        return 0;
    }
    for (PtrListNode_t* entry = path->head; entry; entry = entry->next) {
        if (entry->data == node) {
            return 1;
        }
        if (entry == path->tail) {
            break;
        }
    }
    return 0;
}

// @fn 0x00477500 eax(ecx,s0:b)
extern "C" CPedActFindSpace* CPedActFindSpace_ScalarDeletingDtor_00477500(CPedActFindSpace* self, uint8_t flags)
{
    CPedActFindSpace_Destruct_00475BE0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Starts moving with a group towards the given target.
// @fn 0x00477B80 void(ecx,s0)
extern "C" void CPedActGroupNav_Start_00477B80(CPedActGroupNav* self, void* target)
{
    AT(float, self, 0x24) = 0.0f;
    self->m_pTarget = target;
    AT(float, self, 0x28) = 0.0f;
    AT(int32_t, self, 0x1C) = 0;
    AT(float, self, 0x2C) = 4.0f;
    AT(int32_t, self, 0x30) = 2;
    self->m_prevState = 3;
    self->m_state = 3;
    CPedActGroupNav_EnterState0_00475D40(self);
    Act_Update(self);
}

// An embedded nav point that leads nowhere.
static void InitNavPoint(CNavPoint* point)
{
    AT(float, point, 0x10) = 0.0f;
    point->m_pos.z = 0.0f;
    point->m_pos.y = 0.0f;
    point->m_pos.x = 0.0f;
    point->vtable = (void**)vt_CNavPoint_0063E214;
    point->type = kNavPointNone;
    point->reference = nullptr;
}

// @fn 0x00477F40 eax(ecx,s0)
extern "C" void* CPedActGoto_CPedActGoto_00477F40(CPedActGoto* self, word_t ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->vtable = (void**)vt_CPedActGoto_0063E388;
    InitNavPoint(&AT(CNavPoint, self, 0x18));
    InitNavPoint(&AT(CNavPoint, self, 0x34));

    CPedActGroupNav* groupNav = (CPedActGroupNav*)Mem_Alloc_00580ED0(sizeof(CPedActGroupNav));
    if (groupNav) {
        CPedAct_Ctor_00474350(groupNav, ped);
        groupNav->vtable = (void**)vt_CPedActGroupNav_0063E344;
        groupNav->m_type = kActGroupNav;
    }
    self->m_pGroupNav = groupNav;
    self->m_type = kActGoto;
    return self;
}

// @fn 0x00477FF0 eax(ecx,s0:b)
extern "C" CPedActGoto* CPedActGoto_ScalarDeletingDtor_00477FF0(CPedActGoto* self, uint8_t flags)
{
    CPedActGoto_Destruct_004760E0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Stops the ped once it has passed its target; until then runs the act's virtual function 10.
// @fn 0x004781A0 void(ecx)
extern "C" void CPedActGoto_StopIfPassedTarget_004781A0(CPedActGoto* self)
{
    if (!CPedActGoto_HasPassedTarget_00478010(self, 2.7f)) {
        Act_Slot28(self);
        return;
    }
    Motion(self)->speedOverride = 0.0f;
}

// Stands facing a direction, by default the one the ped is facing now.
// @fn 0x004785E0 void(ecx,s0)
extern "C" void CPedActIdle_Start_004785E0(CPedActIdle* self, const Vec4* direction)
{
    if (!direction) {
        uint8_t* frame = AT(uint8_t*, self->m_pPed->clump, 0);
        direction = (const Vec4*)(frame + 0x60);
    }
    self->m_dir.x = direction->x;
    self->m_dir.y = direction->y;
    self->m_dir.z = direction->z;
    AT(float, self, 0x1C) = direction->w;

    // Tested twice in the original too.
    if (!Vec3IsZero_0041A300(&self->m_dir) && !Vec3IsZero_0041A300(&self->m_dir)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(&self->m_dir));
        Vec3_Scale_0060D860(&self->m_dir, &self->m_dir, scale);
    }
    CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 1);
}

// Starts walking along a path, from its first node or, going backwards, from its last.
// @fn 0x004789F0 void(ecx,s0,s1)
extern "C" void CPedActPatrol_Start_004789F0(CPedActPatrol* self, void* path, int32_t forward)
{
    self->m_direction = forward;
    self->m_state = 0;
    self->m_pPath = path;
    CPedMotion_SetArriveRadius_00499D60(Motion(self), 0.65f);

    CPedMotion* motion = Motion(self);
    motion->runDistance = 1.0f;
    AT(float, motion, 0x54) = 2.0f;
    AT(float, Motion(self), 0x4C) = 1.6f;
    CPedMotion_SetFollowMode_0049A7B0(Motion(self), 0);
    Motion(self)->m_speed = 0.5f;
    Navigation(self)->m_isStuck = 0;
    AT(float, self, 0x18) = (float)(Motion(self)->arriveRadius + (double)0.3f);

    PtrList_t* nodes = &AT(PtrList_t, self->m_pPath, 0x4);
    self->m_pCurrentNode = self->m_direction ? nodes->head : nodes->tail;
}

// @fn 0x0047E650 eax(ecx,s0)
extern "C" void* CPedActEvade_CPedActEvade_0047E650(CPedActEvade* self, word_t ped)
{
    CPedActGo_Ctor_00474B60(self, ped);
    self->vtable = (void**)vt_CPedActEvade_0063E434;
    self->m_type = kActEvade;
    return self;
}

// @fn 0x004791C0 eax(ecx)
extern "C" int32_t CPedActEvade_IsRunningFree_004791C0(CPedActEvade* self)
{
    return self->m_evadeState == 0 && self->m_state == 4;
}

// @fn 0x004791E0 eax(ecx,s0:b)
extern "C" CPedActEvade* CPedActEvade_ScalarDeletingDtor_004791E0(CPedActEvade* self, uint8_t flags)
{
    CPedActEvade_Destruct_00476840(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Orbiting is done by a goto (when too far) and an evade (when too near), both made here.
// @fn 0x00451F40 eax(ecx,s0)
extern "C" void* CPedActOrbit_CPedActOrbit_00451F40(CPedActOrbit* self, word_t ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->vtable = (void**)vt_CPedActOrbit_0063E3CC;

    void* evade = (void*)Mem_Alloc_00580ED0(sizeof(CPedActEvade));
    if (evade) {
        evade = CPedActEvade_CPedActEvade_0047E650((CPedActEvade*)evade, ped);
    }
    self->m_pEvade = (CPedActEvade*)evade;

    void* gotoAct = (void*)Mem_Alloc_00580ED0(sizeof(CPedActGoto));
    if (gotoAct) {
        gotoAct = CPedActGoto_CPedActGoto_00477F40((CPedActGoto*)gotoAct, ped);
    }
    self->m_pGoto = (CPedActGoto*)gotoAct;
    self->m_type = kActOrbit;
    return self;
}

// @fn 0x00479580 eax(ecx,s0:b)
extern "C" CPedActOrbit* CPedActOrbit_ScalarDeletingDtor_00479580(CPedActOrbit* self, uint8_t flags)
{
    CPedActOrbit_Destruct_004769B0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Leans out for the given number of seconds.
// @fn 0x00479B10 void(ecx,s0)
extern "C" void CPedActPeek_EnterState3_00479B10(CPedActPeek* self, float duration)
{
    if (self->m_state == 3) {
        return;
    }
    CPedAct* subAct = self->subAct;
    self->m_state = 3;
    if (subAct) {
        Act_Stop(subAct);
    }
    self->subAct = nullptr;
    float now = (float)GameTimeSeconds();
    AT(float, self, 0x6C) = (float)((double)now + duration);  // end of the state
    Motion(self)->m_speed = 0.75f;
    if (AT(int32_t, self, 0xDC) == 0) {
        CPedActPeek_ComputePeekEye_00477230(self);
    }
}

// Runs to cut off the given ped.
// @fn 0x0047B120 void(ecx,s0)
extern "C" void CPedActIntercept_Start_0047B120(CPedActIntercept* self, CAutoPed* target)
{
    CNavPoint_SetPed_0049D140(&AT(CNavPoint, self, 0x18), target);
    CNavPoint_SetPed_0049D140(&AT(CNavPoint, self, 0x34), target);
    PtrList_t_PushFront_00556F10(&g_InterceptingPeds_006EAD20, self->m_pPed);
    self->m_endTime = 0.0f;
    self->m_state = 7;
    AT(int32_t, self, 0x58) = 0;
    Motion(self)->m_speed = 0.75f;
    CPedMotion_SetArriveDistancesDefault_004269DC(Motion(self), 1);
    Act_Start(self->m_pGroupNav, &g_InterceptingPeds_006EAD20);
    AT(float, self->m_pGroupNav, 0x24) = 1.9f;
    Navigation(self)->m_isStuck = 0;
    Act_Slot28(self);
    Act_Update(self);
}

// Starts running away from the target, unless already doing so.
// @fn 0x0047BA90 void(ecx)
extern "C" void CPedActEvade_EnterRun_0047BA90(CPedActEvade* self)
{
    if (self->m_evadeState == 0) {
        return;
    }
    CPedAct* subAct = self->subAct;
    self->m_evadeState = 0;
    if (subAct) {
        Act_Stop(subAct);
    }
    float distance = self->m_distance;
    self->subAct = nullptr;
    CPedActGo_StartAway_0047BA40(self, (word_t)&AT(CNavPoint, self, 0x28), distance);
    self->m_startTime = (float)GameTimeSeconds();
    Motion(self)->speedOverride = -1.0f;
}

// @fn 0x0047C800 void(ecx)
extern "C" void CPedActPeek_Stop_0047C800(CPedActPeek* self)
{
    CPedActPeek_EnterState5_00475AC0(self, 0);
    CPedActPeek_ReleaseWallState_00476F00(self);
    PtrList_t_RemoveData_005F4450(&g_PeekingPeds_006EAD10, self->m_pPed);
    CAutoPed_ClearAction4C8_0051D830(self->m_pPed);
    if (self->subAct) {
        Act_Stop(self->subAct);
    }
}

// @fn 0x0047C840 void(ecx)
extern "C" void CPedActGoto_Stop_0047C840(CPedActGoto* self)
{
    Motion(self)->speedOverride = -1.0f;
    PtrList_t_RemoveData_005F4450(&g_GotoPeds_006EAD30, self->m_pPed);
    Act_Stop(self->m_pGroupNav);
    if (self->subAct) {
        Act_Stop(self->subAct);
    }
}

// @fn 0x0047C880 void(ecx)
extern "C" void CPedActIntercept_Stop_0047C880(CPedActIntercept* self)
{
    PtrList_t_RemoveData_005F4450(&g_InterceptingPeds_006EAD20, self->m_pPed);
    Motion(self)->speedOverride = -1.0f;
    Act_Stop(self->m_pGroupNav);
    if (self->subAct) {
        Act_Stop(self->subAct);
    }
}

// Whether the target is getting away: too far off for its flags, or more than 90 degrees to the
// side. What the single flags mean is not known (?).
// @fn 0x0047C9F0 eax(s0)
extern "C" int32_t IsTargetGettingAway_0047C9F0(CAutoPed* ped)
{
    uint32_t targetFlags = Perception(ped->target)->bodyFlags;
    CRelativePerception_t* info = TargetInfo(ped);

    if ((targetFlags & 0x200) && (info->flags & 0x10000) && info->distance > 5.0f) {
        return 1;
    }
    if ((targetFlags & 0x100) && (info->flags & 0x10000) && __builtin_fabsf(info->angleToTarget) > 90.0f) {
        return 1;
    }
    if ((targetFlags & 0x200) && (info->flags & 0x8000) && info->distance > 2.0f) {
        return 1;
    }
    return 0;
}

// Whether the ped may back off to circle its target: the target is out of reach, or the ped has
// landed more than 3 hits without being hit itself.
// @fn 0x0047CA90 eax(s0)
extern "C" int32_t CanCircleTarget_0047CA90(CAutoPed* ped)
{
    CRelativePerception_t* info = TargetInfo(ped);
    if ((Perception(ped->target)->bodyFlags & 0x200) || (info->flags & 0x8000) || (info->flags2 & 0x10000)) {
        return 0;
    }
    return info->distance > 1.8f || ((uint32_t)ped->hitsDealt > 3 && ped->timesHit == 0);
}

// Target between 1.8 and 4.5 away, and without body flag 0x200.
// @fn 0x0047CAF0 eax(s0)
extern "C" int32_t IsTargetInMidRange_0047CAF0(CAutoPed* ped)
{
    float distance = TargetInfo(ped)->distance;
    if (distance > 1.8f && distance < 4.5f) {
        return !(CPedPerception_t_GetTargetPerception_004A76F0(Perception(ped))->bodyFlags & 0x200);
    }
    return 0;
}

// Which way to circle the target: 0 when it is at a positive angle, 1 at a negative one,
// random when it is straight ahead.
// @fn 0x0047CB50 eax(s0)
extern "C" int32_t PickCircleDirection_0047CB50(CAutoPed* ped)
{
    float angle = TargetInfo(ped)->angleToTarget;
    if (angle == 0.0f) {
        return RandomIntInRange_0057DBB0(0, 1);
    }
    return angle > 0.0f ? 0 : 1;
}

// @fn 0x0047CBA0 eax(s0)
extern "C" int32_t IsFacingTarget_0047CBA0(CAutoPed* ped)
{
    return __builtin_fabsf(TargetInfo(ped)->angleToTarget) < 60.0f;
}

// Whether the target is aiming at the ped and the time it noted at +678 is under half a second ago.
// @fn 0x0047CF70 eax(s0)
extern "C" int32_t IsTargetAimingRecently_0047CF70(CAutoPed* ped)
{
    if (!IsTargetAimingAtPed_0047CD20(ped)) {
        return 0;
    }
    float now = (float)GameTimeSeconds();
    return (double)now - AT(float, ped->target, 0x678) < 0.5;
}

// The mid range test, with its lower limit tested once more in front.
// @fn 0x0047D110 eax(s0)
extern "C" int32_t IsTargetInMidRangeChecked_0047D110(CAutoPed* ped)
{
    if (TargetInfo(ped)->distance > 1.8f) {
        return IsTargetInMidRange_0047CAF0(ped);
    }
    return 0;
}

// Whether the target aims at the ped, asked only when bit 0 at +1C of the target's perception is set
// and its body flag 0x8000000 is not.
// @fn 0x007CD0C0 eax(s0)
extern "C" int32_t IsGunTargetAiming_007CD0C0(CAutoPed* ped)
{
    CPedPerception_t* target = Perception(ped->target);
    if (!(AT(uint8_t, target, 0x1C) & 1) || (target->bodyFlags & 0x8000000)) {
        return 0;
    }
    return IsTargetAimingAtPed_0047CD20(ped) != 0;
}

// Takes the ped at the list's cursor and moves the cursor on; null at the end.
static CAutoPed* NextPed(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    CAutoPed* ped = (CAutoPed*)node->data;
    list->cursor = node->next;
    return ped;
}

// Whether at least `enough` peds of the list are after the same target and nearer to it than this ped.
// @fn 0x0047D190 eax(s0,s1,s2)
extern "C" int32_t AreEnoughAttackersCloser_0047D190(CAutoPed* ped, PtrList_t* attackers, uint32_t enough)
{
    float ownDistance = TargetInfo(ped)->distance;
    uint32_t closer = 0;

    attackers->cursor = attackers->head;
    CAutoPed* target = ped->target;
    while (CAutoPed* attacker = NextPed(attackers)) {
        if (attacker->target == target && TargetInfo(attacker)->distance < ownDistance) {
            closer++;
        }
    }
    return closer >= enough;
}

// @fn 0x004028C0 eax(ecx)
extern "C" int32_t CPedActEvade_IsNotRunning_004028C0(CPedActEvade* self)
{
    return self->m_evadeState == 1 || self->m_evadeState == 2;
}

// Hides from a ped.
// @fn 0x0047D240 void(ecx,s0)
extern "C" void CPedActHide_StartFromPed_0047D240(CPedActHide* self, CPed* threat)
{
    CNavPoint point;
    CNavPoint_CNavPointPed_0049D060(&point, threat);
    Act_Start(self, &point);
}

// Starts looking for a place to hide from the given point.
// @fn 0x0047D270 void(ecx,s0)
extern "C" void CPedActHide_Start_0047D270(CPedActHide* self, const CNavPoint* threat)
{
    self->m_threatPos.x = threat->m_pos.x;
    self->m_threatPos.y = threat->m_pos.y;
    self->m_threatPos.z = threat->m_pos.z;
    self->m_threatType = threat->type;
    self->m_threatPtr = threat->reference;
    AT(float, self, 0x34) = 0.0f;
    self->m_searchDist = 10.0f;
    AT(int32_t, self, 0x48) = 1;
    AT(float, self, 0x40) = 10.0f;
    self->m_hasEnteredHide = 0;
    CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 2);
    CPedMotion_SetFollowMode_0049A7B0(Motion(self), 2);
    Motion(self)->m_crouch = 0;
    Motion(self)->m_speed = 0.75f;
    self->m_numBlocked = 0;
    self->m_state = 0;
    Act_Update(self);
}
