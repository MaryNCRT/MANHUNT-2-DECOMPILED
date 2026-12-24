// The peds' act controller (starting blind gun combat, use, patrol, idle; following a leader) and
// the state changes, starts and stops of the acts themselves: peek, find space, group navigation,
// goto, intercept, patrol, evade, orbit.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActBlindGunCombat.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedActEvade.h"
#include "mh2/classes/CPedActFindSpace.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGoto.h"
#include "mh2/classes/CPedActGroupNav.h"
#include "mh2/classes/CPedActIdle.h"
#include "mh2/classes/CPedActIntercept.h"
#include "mh2/classes/CPedActOrbit.h"
#include "mh2/classes/CPedActPatrol.h"
#include "mh2/classes/CPedActPeek.h"
#include "mh2/classes/CPedActUse.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CSquad.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/PtrListNode_t.h"

// CPedAct::m_type
enum PedActType : int32_t {
    kActIdle = 0,
    kActUse = 0xA,
    kActPatrol = 0xC,
};

// CNavPoint::type and CNavigation::m_destType
enum NavPointType : int32_t {
    kNavPointPed = 0,
    kNavPointEntity = 1,
    kNavPointFormation = 5,
    kNavPointNone = 6,
};

extern "C" {
void* CPedAct_Ctor_00474350(CPedAct* self, word_t ped);
void CPedAct_Update_00474390(CPedAct* self);
word_t CPedAct_GetPedNavigation_004742D0(CPedAct* self);
word_t CPedAct_GetPedMotion_004742E0(CPedAct* self);
word_t Sub_004742F0(CPedAct* self);  // the ped's CPedSpace
word_t CPedAct_GetPedMovement_00474300(CPedAct* self);
word_t Sub_00474330(CPedAct* self);  // the squad in the ped's squad controller
word_t Sub_00474340(CPedAct* self);  // the ped's squad controller
CPedActBlindGunCombat* CPedActBlindGunCombat_Ctor_00474CB0(CPedActBlindGunCombat* self, word_t ped);
void CPedActController_UpdateFollowLeader_00475180(CPedActController* self);

void CPedMotion_SetArriveDistances_00499DA0(CPedMotion* self, float radius, int32_t spread);
void CPedMotion_SetFollowDistance_00499E60(CPedMotion* self, float distance, int32_t slack);
void CPedMotion_SetArriveDistancesTight_0049A790(CPedMotion* self, int32_t slack);
void CPedMotion_SetFollowMode_0049A7B0(CPedMotion* self, int32_t mode);

void CNavPoint_operatorAssign_0049CF00(CNavPoint* self, const CNavPoint* other);
CNavPoint* CNavPoint_CNavPointPed_0049D060(CNavPoint* self, CAutoPed* ped);
float CNavTactics_ChaseTarget_0049F730(CNavTactics* self, CAutoPed* target);
int32_t CNavTactics_SharesNodeWith_007CFB50(CNavTactics* self, CAutoPed* otherPed);
void CSquad_RemoveMember_004A1560(CSquad* self, CAutoPed* ped);
int32_t CPedSpace_IsLineBlocked_004A2C00(CPedSpace* self, const Vec3* end);
void CAutoPed_ClearAction4C8_0051D830(CAutoPed* self);
word_t Mem_Alloc_00580ED0(word_t size);

extern uint32_t g_GameTimeMs_006ECE6C;

extern uint8_t vt_CPedAct_0063E1F8[];
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CPedActPatrol_0063E26C[];
extern uint8_t vt_CPedActIdle_0063E28C[];
extern uint8_t vt_CPedActUse_0063E2AC[];
extern uint8_t vt_CPedActFindSpace_0063E364[];
extern uint8_t vt_CPedActGoto_0063E388[];
extern uint8_t vt_CPedActOrbit_0063E3CC[];
}
// @abi 0x00474350 eax(ecx,s0)
// @abi 0x00474390 void(ecx)
// @abi 0x004742D0 eax(ecx)
// @abi 0x004742E0 eax(ecx)
// @abi 0x004742F0 eax(ecx)
// @abi 0x00474300 eax(ecx)
// @abi 0x00474330 eax(ecx)
// @abi 0x00474340 eax(ecx)
// @abi 0x00474CB0 eax(ecx,s0)
// @abi 0x00475180 void(ecx)
// @abi 0x00499DA0 void(ecx,s0,s1)
// @abi 0x00499E60 void(ecx,s0,s1)
// @abi 0x0049A790 void(ecx,s0)
// @abi 0x0049A7B0 void(ecx,s0)
// @abi 0x0049CF00 void(ecx,s0)
// @abi 0x0049D060 eax(ecx,s0)
// @abi 0x0049F730 st0(ecx,s0)
// @abi 0x007CFB50 eax(ecx,s0)
// @abi 0x004A1560 void(ecx,s0)
// @abi 0x004A2C00 eax(ecx,s0)
// @abi 0x0051D830 void(ecx)
// @abi 0x00580ED0 eax(s0)

// Virtual functions of the acts, by vtable offset.
static void Act_Update(CPedAct* act) { CallThis<void>(VFUNC(act, 0x4), act); }
static void Act_Stop(CPedAct* act) { CallThis<void>(VFUNC(act, 0x8), act); }

// Deletes an object through the first entry of its vtable.
static void DeleteAct(CPedAct* act)
{
    if (act) {
        CallThis<void>(VFUNC(act, 0x0), act, 1);
    }
}

static void StopSubAct(CPedAct* act)
{
    if (act->subAct) {
        Act_Stop(act->subAct);
    }
}

static CPedMotion* Motion(CPedAct* act)
{
    return (CPedMotion*)CPedAct_GetPedMotion_004742E0(act);
}

static CNavTactics* Navigation(CPedAct* act)
{
    return (CNavTactics*)CPedAct_GetPedNavigation_004742D0(act);
}

static CSquad* Squad(CPedAct* act)
{
    return (CSquad*)Sub_00474330(act);
}

static float GameTimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

static word_t PedOf(CPedAct* act)
{
    return (word_t)act->m_pPed;
}

// Creates the controller's blind gun combat act on first use and makes it the current act.
static CPedActBlindGunCombat* SelectBlindGunCombat(CPedActController* self)
{
    StopSubAct(self);
    if (!self->blindGunCombat) {
        CPedActBlindGunCombat* act = (CPedActBlindGunCombat*)Mem_Alloc_00580ED0(sizeof(CPedActBlindGunCombat));
        self->blindGunCombat = act ? CPedActBlindGunCombat_Ctor_00474CB0(act, PedOf(self)) : nullptr;
    }
    self->subAct = self->blindGunCombat;
    return self->blindGunCombat;
}

// Starts blind gun combat through the act's start function 7.
// @fn 0x00474E50 void(ecx,s0,s1,s2,s3)
extern "C" void CPedActController_StartBlindGunCombatV7_00474E50(CPedActController* self, word_t a1, word_t a2, word_t a3, float distance)
{
    CPedActBlindGunCombat* act = SelectBlindGunCombat(self);
    CallThis<void>(VFUNC(act, 0x1C), act, a1, a2, a3, distance);
}

// Starts blind gun combat through the act's start function 6.
// @fn 0x00474EB0 void(ecx,s0,s1,s2,s3)
extern "C" void CPedActController_StartBlindGunCombat_00474EB0(CPedActController* self, word_t a1, word_t a2, word_t a3, float distance)
{
    CPedActBlindGunCombat* act = SelectBlindGunCombat(self);
    CallThis<void>(VFUNC(act, 0x18), act, a1, a2, a3, distance);
}

// Makes the ped use an entity. The argument goes on to the act's start function (a tail jump).
// @fn 0x00474F10 void(ecx,s0)
extern "C" void CPedActController_StartUse_00474F10(CPedActController* self, word_t target)
{
    StopSubAct(self);
    if (!self->use) {
        CPedActUse* act = (CPedActUse*)Mem_Alloc_00580ED0(sizeof(CPedActUse));
        if (act) {
            CPedAct_Ctor_00474350(act, PedOf(self));
            act->vtable = (void**)vt_CPedActUse_0063E2AC;
            act->m_type = kActUse;
        }
        self->use = act;
    }
    self->subAct = self->use;
    CallThis<void>(VFUNC(self->use, 0x18), self->use, target);
}

// Makes the ped walk a path. The arguments go on to the act's start function (a tail jump).
// @fn 0x00474F70 void(ecx,s0,s1)
extern "C" void CPedActController_StartPatrol_00474F70(CPedActController* self, word_t path, word_t forward)
{
    StopSubAct(self);
    if (!self->patrol) {
        CPedActPatrol* act = (CPedActPatrol*)Mem_Alloc_00580ED0(sizeof(CPedActPatrol));
        if (act) {
            CPedAct_Ctor_00474350(act, PedOf(self));
            act->vtable = (void**)vt_CPedActPatrol_0063E26C;
            AT(float, act, 0x30) = 0.0f;
            act->m_lookDir.z = 0.0f;
            act->m_lookDir.y = 0.0f;
            act->m_lookDir.x = 0.0f;
            act->m_type = kActPatrol;
        }
        self->patrol = act;
    }
    self->subAct = self->patrol;
    CallThis<void>(VFUNC(self->patrol, 0x18), self->patrol, path, forward);
}

// Makes the ped idle, facing a direction (may be null). The argument goes on to the act's start
// function (a tail jump).
// @fn 0x00474FE0 void(ecx,s0)
extern "C" void CPedActController_StartIdle_00474FE0(CPedActController* self, word_t direction)
{
    StopSubAct(self);
    if (!self->m_pIdle) {
        CPedActIdle* act = (CPedActIdle*)Mem_Alloc_00580ED0(sizeof(CPedActIdle));
        if (act) {
            CPedAct_Ctor_00474350(act, PedOf(self));
            act->vtable = (void**)vt_CPedActIdle_0063E28C;
            AT(float, act, 0x1C) = 0.0f;
            act->m_dir.z = 0.0f;
            act->m_dir.y = 0.0f;
            act->m_dir.x = 0.0f;
            act->m_type = kActIdle;
        }
        self->m_pIdle = act;
    }
    self->subAct = self->m_pIdle;
    CallThis<void>(VFUNC(self->m_pIdle, 0x18), self->m_pIdle, direction);
}

// @fn 0x00475490 void(ecx)
extern "C" void CPedActController_Update_00475490(CPedActController* self)
{
    if (self->m_pLeader) {
        CPedActController_UpdateFollowLeader_00475180(self);
    }
    CPedAct_Update_00474390(self);
}

// Sets the ped whose act is copied (null for none) and drops the current act.
// @fn 0x004754B0 void(ecx,s0)
extern "C" void CPedActController_SetLeader_004754B0(CPedActController* self, CAutoPed* leader)
{
    self->m_mimicActive = 0;
    self->m_pLeader = leader;
    if (leader) {
        StopSubAct(self);
        self->subAct = nullptr;
        self->typeId50 = leader->actState;
        CPedActController_UpdateFollowLeader_00475180(self);
    }
}

// Whether the point leads to something usable. An entity must not have flag 8.
// @fn 0x00469BE0 eax(ecx)
extern "C" int32_t CNavPoint_IsTargetValid_00469BE0(CNavPoint* self)
{
    if (self->type == kNavPointEntity) {
        return (((CEntity*)self->reference)->flags & 8) == 0;
    }
    return self->type == kNavPointPed || self->type == 4 || self->type == kNavPointFormation;
}

// The vector at 0C, if the distance that goes with it is positive.
// @fn 0x004755A0 eax(ecx)
extern "C" void* CNavigation_GetVectorIfValid_004755A0(void* self)
{
    return AT(float, self, 0x2C) > 0.0f ? &AT(uint8_t, self, 0xC) : nullptr;
}

// @fn 0x00475620 eax(ecx)
extern "C" Vec3* CNavigation_GetMoveDir_00475620(CNavigation* self)
{
    return self->m_moveDist > 0.0f ? &self->m_moveDir : nullptr;
}

// @fn 0x00475640 eax(ecx)
extern "C" Vec3* CNavigation_GetSecondaryDir_00475640(CNavigation* self)
{
    return self->m_secondaryDist > 0.0f ? &self->m_secondaryDir : nullptr;
}

// @fn 0x00475660 eax(ecx)
extern "C" void* CNavigation_GetDestTarget_00475660(CNavigation* self)
{
    return self->m_destType == kNavPointNone ? nullptr : self->m_pDestTarget;
}

// Whether either of the words at 254 and 258 is set.
// @fn 0x00475680 eax(ecx)
extern "C" int32_t CNavigation_HasField254Or258_00475680(CNavigation* self)
{
    return AT(int32_t, self, 0x258) != 0 || AT(int32_t, self, 0x254) != 0;
}

// Peek: move to the target.
// @fn 0x00475890 void(ecx)
extern "C" void CPedActPeek_EnterState0_00475890(CPedActPeek* self)
{
    if (self->m_state == 0) {
        return;
    }
    self->m_state = 0;
    StopSubAct(self);
    self->subAct = nullptr;
    CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 1);
    Motion(self)->m_speed = 0.75f;
    Motion(self)->m_crouch = 0;
}

// Peek: take the wall, for up to two seconds. The argument is not used.
// @fn 0x004758F0 void(ecx,s0)
extern "C" void CPedActPeek_EnterState1_004758F0(CPedActPeek* self, word_t a1)
{
    (void)a1;
    if (self->m_state == 1) {
        return;
    }
    self->m_state = 1;
    StopSubAct(self);
    self->subAct = nullptr;
    Motion(self)->m_speed = 0.75f;
    CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 1);
    self->m_state1End = (float)(GameTimeSeconds() + 2.0);
}

// Peek: wait on the wall for some seconds.
// @fn 0x00475970 void(ecx,s0)
extern "C" void CPedActPeek_EnterState2_00475970(CPedActPeek* self, float duration)
{
    if (self->m_state == 2) {
        return;
    }
    self->m_state = 2;
    StopSubAct(self);
    self->subAct = nullptr;
    Motion(self)->m_speed = 0.75f;
    self->m_state2End = (float)((double)GameTimeSeconds() + duration);
}

// Peek: finished, with a result.
// @fn 0x00475AC0 void(ecx,s0)
extern "C" void CPedActPeek_EnterState5_00475AC0(CPedActPeek* self, int32_t result)
{
    if (self->m_state == 5) {
        return;
    }
    self->m_state = 5;
    StopSubAct(self);
    self->subAct = nullptr;
    Motion(self)->m_speed = 0.75f;
    self->m_result = result;
}

// Peek: state 6, for some seconds; also clears the ped's action.
// @fn 0x00475B10 void(ecx,s0)
extern "C" void CPedActPeek_EnterState6_00475B10(CPedActPeek* self, float duration)
{
    if (self->m_state == 6) {
        return;
    }
    self->m_state = 6;
    StopSubAct(self);
    self->subAct = nullptr;
    self->m_state6End = (float)((double)GameTimeSeconds() + duration);
    CAutoPed_ClearAction4C8_0051D830(self->m_pPed);
    Motion(self)->m_speed = 0.75f;
}

// @fn 0x00475B80 void(ecx)
extern "C" void CPedActPeek_Abort_00475B80(CPedActPeek* self)
{
    CPedActPeek_EnterState5_00475AC0(self, 1);
}

// @fn 0x00475B90 eax(ecx)
extern "C" int32_t CPedActPeek_IsState6TimerDone_00475B90(CPedActPeek* self)
{
    return GameTimeSeconds() > self->m_state6End;
}

// @fn 0x00475BE0 void(ecx)
extern "C" void CPedActFindSpace_Destruct_00475BE0(CPedActFindSpace* self)
{
    self->vtable = (void**)vt_CPedActFindSpace_0063E364;
    DeleteAct(self->m_pGo);
    AT(CNavPoint, self, 0x6C).vtable = (void**)vt_CNavPoint_0063E214;
    AT(CNavPoint, self, 0x3C).vtable = (void**)vt_CNavPoint_0063E214;
    AT(CNavPoint, self, 0x20).vtable = (void**)vt_CNavPoint_0063E214;
    self->vtable = (void**)vt_CPedAct_0063E1F8;
}

// Starts looking for a free place around a point.
// @fn 0x00475C20 void(ecx,s0,s1,s2,s3,s4)
extern "C" void CPedActFindSpace_Start_00475C20(CPedActFindSpace* self, float a1, float a2, float a3, const CNavPoint* point, word_t a5)
{
    CNavPoint* from = &AT(CNavPoint, self, 0x20);
    CNavPoint* found = &AT(CNavPoint, self, 0x3C);

    self->field14 = a1;
    self->field1C = a2;
    self->field18 = a3;
    self->m_state = 3;
    self->field90 = (int32_t)a5;
    CNavPoint_operatorAssign_0049CF00(from, point);

    found->type = kNavPointNone;
    found->reference = nullptr;
    AT(float, self, 0x64) = 0.0f;
    AT(float, self, 0x60) = 0.0f;
    AT(float, self, 0x5C) = 0.0f;
    AT(float, self, 0x58) = 0.0f;
    self->m_lineBlocked = CPedSpace_IsLineBlocked_004A2C00((CPedSpace*)Sub_004742F0(self), &from->m_pos);

    CPedMotion_SetArriveDistancesTight_0049A790(Motion(self), 1);
    CPedMotion_SetFollowMode_0049A7B0(Motion(self), 1);
    Motion(self)->m_speed = 0.5f;
    Navigation(self)->m_isStuck = 0;
    Act_Update(self);
}

// @fn 0x00475CF0 void(ecx)
extern "C" void CPedActFindSpace_Stop_00475CF0(CPedActFindSpace* self)
{
    AT(int32_t, CPedAct_GetPedMovement_00474300(self), 0x1EC) = 0;
    StopSubAct(self);
}

// @fn 0x00475D20 eax(ecx)
extern "C" int32_t CPedActGroupNav_IsStarting_00475D20(CPedActGroupNav* self)
{
    return self->m_state == 0 && self->m_prevState == 1;
}

// Group navigation: state 0, in which the ped leaves its squad.
// @fn 0x00475D40 void(ecx)
extern "C" void CPedActGroupNav_EnterState0_00475D40(CPedActGroupNav* self)
{
    if (self->m_state == 0) {
        return;
    }
    self->m_prevState = self->m_state;
    self->m_state = 0;
    StopSubAct(self);
    self->subAct = nullptr;
    Motion(self)->speedOverride = -1.0f;
    CAutoPed* ped = self->m_pPed;
    CSquad_RemoveMember_004A1560(Squad(self), ped);
}

// @fn 0x00475D90 void(ecx)
extern "C" void CPedActGroupNav_EnterState1_00475D90(CPedActGroupNav* self)
{
    if (self->m_state == 1) {
        return;
    }
    self->m_prevState = self->m_state;
    self->m_state = 1;
    StopSubAct(self);
    self->subAct = nullptr;
    Motion(self)->speedOverride = -1.0f;
}

// Whether the ped shares its navigation node with the first member of its squad.
// @fn 0x007CCE40 eax(ecx)
extern "C" int32_t CPedActGroupNav_SharesNodeWithLeader_007CCE40(CPedActGroupNav* self)
{
    CAutoPed* first = (CAutoPed*)Squad(self)->sortedMembers[0];
    return CNavTactics_SharesNodeWith_007CFB50(Navigation(self), first) != 0;
}

// Stops moving with the group and leaves the squad.
// @fn 0x00476050 void(ecx)
extern "C" void CPedActGroupNav_Stop_00476050(CPedActGroupNav* self)
{
    CSquadController* controller = (CSquadController*)Sub_00474340(self);
    CSquad* ownSquad = (CSquad*)controller->ownSquad;
    CSquad* squad = (CSquad*)controller->squad;
    if ((void*)squad->sortedMembers[0] != ownSquad->leader) {
        CAutoPed* first = (CAutoPed*)Squad(self)->sortedMembers[0];
        first->motion->fieldA4 = 0;
    }
    CAutoPed* ped = self->m_pPed;
    CSquad_RemoveMember_004A1560(Squad(self), ped);
    Motion(self)->fieldA0 = 0;
    Motion(self)->fieldA4 = 0;
    Motion(self)->speedOverride = -1.0f;
    StopSubAct(self);
}

// @fn 0x004760E0 void(ecx)
extern "C" void CPedActGoto_Destruct_004760E0(CPedActGoto* self)
{
    self->vtable = (void**)vt_CPedActGoto_0063E388;
    DeleteAct(self->m_pGroupNav);
    AT(CNavPoint, self, 0x34).vtable = (void**)vt_CNavPoint_0063E214;
    AT(CNavPoint, self, 0x18).vtable = (void**)vt_CNavPoint_0063E214;
    self->vtable = (void**)vt_CPedAct_0063E1F8;
}

// Back to state 0: navigates to the target again.
// @fn 0x004762F0 void(ecx)
extern "C" void CPedActGoto_Restart_004762F0(CPedActGoto* self)
{
    if (self->m_state == 0) {
        return;
    }
    self->m_state = 0;
    StopSubAct(self);
    self->subAct = nullptr;
    CNavTactics* navigation = Navigation(self);
    CallThis<void>(VFUNC(navigation, 0xC), navigation, &AT(CNavPoint, self, 0x18), &AT(CNavPoint, self, 0x34), 0);
    Motion(self)->speedOverride = -1.0f;
}

// Back to state 0: chases the ped's target again.
// @fn 0x00476350 void(ecx)
extern "C" void CPedActIntercept_Restart_00476350(CPedActIntercept* self)
{
    if (self->m_state == 0) {
        return;
    }
    self->m_state = 0;
    StopSubAct(self);
    CAutoPed* ped = self->m_pPed;
    self->subAct = nullptr;
    CAutoPed* target = ped->target;
    float chase = CNavTactics_ChaseTarget_0049F730(Navigation(self), target);
    AT(float, CPedAct_GetPedMovement_00474300(self), 0x130) = chase;
    Motion(self)->speedOverride = -1.0f;
}

// Keeps the ped facing the idle direction.
// @fn 0x00476600 void(ecx)
extern "C" void CPedActIdle_Update_00476600(CPedActIdle* self)
{
    CNavTactics* navigation = Navigation(self);
    CallThis<void>(VFUNC(navigation, 0x10), navigation, &self->m_dir);
}

// @fn 0x00476620 void(ecx)
extern "C" void CPedActUse_Stop_00476620(CPedActUse* self)
{
    StopSubAct(self);
    CAutoPed_ClearAction4C8_0051D830(self->m_pPed);
}

// Steps to the neighbouring node of the path, turning round at either end.
// @fn 0x0042F200 void(ecx)
extern "C" void CPedActPatrol_AdvanceNode_0042F200(CPedActPatrol* self)
{
    PtrListNode_t* node = (PtrListNode_t*)self->m_pCurrentNode;
    PtrListNode_t* following;
    if (self->m_direction != 0) {
        following = node->next;
        if (!following) {
            following = node->prev;
            self->m_direction = 0;
        }
    } else {
        following = node->prev;
        if (!following) {
            following = node->next;
            self->m_direction = 1;
        }
    }
    self->m_pCurrentNode = following;
}

// Goes again in the direction already set, with another navigation option.
// @fn 0x00476670 void(ecx,s0)
extern "C" void CPedActGo_Restart_00476670(CPedActGo* self, int32_t option)
{
    void* setDirection = VFUNC(self, 0x20);
    self->m_option = option;
    self->m_state = 0;
    CallThis<void>(setDirection, self, &self->m_dir, 1);
    Act_Update(self);
}

// Gets away from a ped: wraps it as a nav point for the act's start function 9.
// @fn 0x00476850 void(ecx,s0,s1)
extern "C" void CPedActEvade_StartFromPed_00476850(CPedActEvade* self, CAutoPed* ped, float distance)
{
    CNavPoint point;
    CNavPoint_CNavPointPed_0049D060(&point, ped);
    CallThis<void>(VFUNC(self, 0x24), self, &point, distance);
}

// Sets the navigation's word at 2F8 (1 when most acts start) from the act's virtual function 7.
// @fn 0x00476890 void(ecx)
extern "C" void CPedActEvade_UpdateWalkFlag_00476890(CPedActEvade* self)
{
    int32_t result = CallThis<int32_t>(VFUNC(self, 0x1C), self);
    AT(int32_t, Navigation(self), 0x2F8) = result ? 0 : 1;
}

// Stops getting away and clears flags 8 and 10, unless flag 1000 locks them.
// @fn 0x00476950 void(ecx)
extern "C" void CPedActEvade_Stop_00476950(CPedActEvade* self)
{
    Motion(self)->speedOverride = -1.0f;
    CAutoPed* ped = self->m_pPed;
    if (!(ped->autoPedFlags & 0x1000) && (ped->autoPedFlags & 8)) {
        ped->autoPedFlags &= ~0x18u;
    }
    if (!(ped->autoPedFlags & 0x1000)) {
        ped->autoPedFlags &= ~0x10u;
    }
    StopSubAct(self);
}

// @fn 0x004769B0 void(ecx)
extern "C" void CPedActOrbit_Destruct_004769B0(CPedActOrbit* self)
{
    self->vtable = (void**)vt_CPedActOrbit_0063E3CC;
    DeleteAct(self->m_pEvade);
    DeleteAct(self->m_pGoto);
    self->vtable = (void**)vt_CPedAct_0063E1F8;
}

// Starts circling a target between two distances. Updates twice, as the original does.
// @fn 0x004769E0 void(ecx,s0,s1,s2,s3)
extern "C" void CPedActOrbit_Start_004769E0(CPedActOrbit* self, CEntity* target, float maxRadius, float minRadius, word_t a4)
{
    self->m_maxRadius = maxRadius;
    AT(int32_t, self, 0x20) = (int32_t)a4;
    self->m_minRadius = minRadius;
    self->m_state = 0;
    self->m_pTarget = target;
    Motion(self)->speedOverride = -1.0f;
    Motion(self)->m_speed = 0.75f;
    float arrive = (float)(self->m_minRadius - 0.5);
    CPedMotion_SetArriveDistances_00499DA0(Motion(self), arrive, 1);
    float follow = (float)(maxRadius + 0.5);
    CPedMotion_SetFollowDistance_00499E60(Motion(self), follow, 1);
    Navigation(self)->m_isStuck = 0;
    self->subAct = nullptr;
    Act_Update(self);
    Act_Update(self);
}
