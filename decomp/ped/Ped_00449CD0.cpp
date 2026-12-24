// Ped flag helpers, ped condition timers, ini name parsers, and the act controller that starts ped acts.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedActCoverExit.h"
#include "mh2/classes/CPedActCoverSeek.h"
#include "mh2/classes/CPedActEvade.h"
#include "mh2/classes/CPedActGo.h"
#include "mh2/classes/CPedActGoto.h"
#include "mh2/classes/CPedActGunCoverCombat.h"
#include "mh2/classes/CPedActHide.h"
#include "mh2/classes/CPedActIntercept.h"
#include "mh2/classes/CPedActMeleeCombat.h"
#include "mh2/classes/CPedActOrbit.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/PedCondition_t.h"

extern "C" {
void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);

void CNavPoint_SetPosition_0049CF30(CNavPoint* self, const Vec3* position);
word_t CNavPoint_SetNode_0049D120(CNavPoint* self, word_t node);
word_t CNavPoint_SetPed_0049D140(CNavPoint* self, uint8_t* ped);
word_t CNavPoint_SetFormationPoint_0049D0D0(CNavPoint* self, uint8_t* point);

void* CPedAct_Ctor_00474350(CPedAct* self, word_t ped);
void CPedActGoto_Destruct_004760E0(CPedActGoto* self);
void CPedActGoto_Begin_0047A9B0(CPedActGoto* self);
CPedActMeleeCombat* CPedActMeleeCombat_CPedActMeleeCombat_004853C0(CPedActMeleeCombat* self, CAutoPed* ped);
CPedActGunCoverCombat* CPedActGunCoverCombat_CPedActGunCoverCombat_00481540(CPedActGunCoverCombat* self, CAutoPed* ped);
CPedActCoverSeek* CPedActCoverSeek_CPedActCoverSeek_0047E0E0(CPedActCoverSeek* self, CAutoPed* ped);
CPedActCoverExit* CPedActCoverExit_CPedActCoverExit_0047E4C0(CPedActCoverExit* self, CAutoPed* ped);
CPedActHide* CPedActHide_CPedActHide_0047ECC0(CPedActHide* self, CAutoPed* ped);
void* CPedActGoto_CPedActGoto_00477F40(CPedActGoto* self, word_t ped);
void* CPedActEvade_CPedActEvade_0047E650(CPedActEvade* self, word_t ped);
void* CPedActOrbit_CPedActOrbit_00451F40(CPedActOrbit* self, word_t ped);

extern uint32_t g_GameTimeMs_006ECE6C;
extern const char* g_MeleeTraitNames_00688A90[33];  // MTT_TRAINING ... MTT_HARD_ONLY, MTT_GRAPPLE_ONLY
extern const char* g_PedTypeNames_006884EC[6];      // PT_NORMAL ... PT_MONKEY; PT_PIGGSY follows but is not searched
extern const char* g_PedBodyTypeNames_00688584[3];  // PBT_SMALL, PBT_MEDIUM, PBT_BIG

extern uint8_t vt_CPedAct_0063E1F8[];
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CPedActIntercept_0063E21C[];
extern uint8_t vt_CPedActController_0063E250[];
extern uint8_t vt_CPedActGo_0063E2CC[];
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x0057DE70 al(s0,s1,s2)
// @abi 0x0049CF30 void(ecx,s0)
// @abi 0x0049D120 eax(ecx,s0)
// @abi 0x0049D140 eax(ecx,s0)
// @abi 0x0049D0D0 eax(ecx,s0)
// @abi 0x00474350 eax(ecx,s0)
// @abi 0x004760E0 void(ecx)
// @abi 0x0047A9B0 void(ecx)
// @abi 0x004853C0 eax(ecx,s0)
// @abi 0x00481540 eax(ecx,s0)
// @abi 0x0047E0E0 eax(ecx,s0)
// @abi 0x0047E4C0 eax(ecx,s0)
// @abi 0x0047ECC0 eax(ecx,s0)
// @abi 0x00477F40 eax(ecx,s0)
// @abi 0x0047E650 eax(ecx,s0)
// @abi 0x00451F40 eax(ecx,s0)

enum {
    AUTO_PED_FLAG_8 = 0x8,
    AUTO_PED_FLAG_10 = 0x10,
    AUTO_PED_FLAG_LOCKED = 0x1000,  // the two flags above may not be cleared (?)

    PED_FLAG_NO_TIMED_STATE = 0x10,
    PERCEPTION_FLAG_40000 = 0x40000,

    ACT_INTERCEPT = 4,
    ACT_GO = 5,
    ACT_NONE = 0x1C,
    ACT_CONTROLLER = 0x1D,

    NAV_POINT_PED = 0,
    NAV_POINT_NODE = 2,
    NAV_POINT_POSITION = 3,
    NAV_POINT_FORMATION = 5,
    NAV_POINT_NONE = 6,

    MELEE_TRAIT_DEFAULT = 0x1A,
};

static inline CPedActGunCoverCombat* CreateGunCoverCombat(CAutoPed* ped)
{
    void* memory = Mem_Alloc_00580ED0(sizeof(CPedActGunCoverCombat));
    return memory ? CPedActGunCoverCombat_CPedActGunCoverCombat_00481540((CPedActGunCoverCombat*)memory, ped) : nullptr;
}

static inline CPedActMeleeCombat* CreateMeleeCombat(CAutoPed* ped)
{
    void* memory = Mem_Alloc_00580ED0(sizeof(CPedActMeleeCombat));
    return memory ? CPedActMeleeCombat_CPedActMeleeCombat_004853C0((CPedActMeleeCombat*)memory, ped) : nullptr;
}

static inline CPedActGoto* CreateGoto(CAutoPed* ped)
{
    void* memory = Mem_Alloc_00580ED0(sizeof(CPedActGoto));
    return memory ? (CPedActGoto*)CPedActGoto_CPedActGoto_00477F40((CPedActGoto*)memory, (word_t)ped) : nullptr;
}

// Stops the act that is running, if any (act slot 2).
static inline void StopSubAct(CPedAct* self)
{
    if (self->subAct) {
        CallThis<void>(VFUNC(self->subAct, 0x8), self->subAct);
    }
}

static inline int32_t FindName(const char* const* names, int32_t count, const char* name, int32_t notFound)
{
    for (int32_t i = 0; i < count; i++) {
        if (strcmp(name, names[i]) == 0) {
            return i;
        }
    }
    return notFound;
}

// Sets or clears bits of the second ped flag word.
// @fn 0x00449CD0 void(ecx,s0,s1)
extern "C" void CPed_SetFlags308_00449CD0(CPed* self, uint32_t mask, int32_t on)
{
    if (on != 0) {
        self->flags308 |= mask;
    } else {
        self->flags308 &= ~mask;
    }
}

// Clears flags 8 and 10 when flag 8 is set, unless flag 1000 forbids it.
// @fn 0x0043097C void(ecx)
extern "C" void CAutoPed_ClearFlags18_0043097C(CAutoPed* self)
{
    uint32_t flags = self->autoPedFlags;
    if ((flags & AUTO_PED_FLAG_LOCKED) == 0 && (flags & AUTO_PED_FLAG_8) != 0) {
        self->autoPedFlags = flags & ~(uint32_t)(AUTO_PED_FLAG_8 | AUTO_PED_FLAG_10);
    }
}

// Clears flag 10, unless flag 1000 forbids it.
// @fn 0x0045BAA2 void(ecx)
extern "C" void CAutoPed_ClearFlag10_0045BAA2(CAutoPed* self)
{
    uint32_t flags = self->autoPedFlags;
    if ((flags & AUTO_PED_FLAG_LOCKED) == 0) {
        self->autoPedFlags = flags & ~(uint32_t)AUTO_PED_FLAG_10;
    }
}

// Whether the state word at +488 is one of the three crouching states.
// @fn 0x00430B41 eax(ecx)
extern "C" int32_t CPed_IsCrouching_00430B41(CPed* self)
{
    int32_t state = (int32_t)self->executionState;
    return state == 4 || state == 3 || state == 5;
}

// Whether the quick time event is active and its time has run out. Only used on the player.
// @fn 0x00428520 eax(ecx)
extern "C" int32_t CPed_IsTimer1354Set_00428520(CPlayer* self)
{
    return self->qteActive && self->qteTimeLeft <= 0.0f;
}

// Whether the body animation is in one of the states 27 to 2F.
// @fn 0x007C1630 eax(ecx)
extern "C" int32_t IsValue150InRange_007C1630(CPedBodyAnim_t* self)
{
    int32_t state = self->currentState;
    return state >= 0x27 && state <= 0x2F;
}

// Tests flag 40000 in the first word of the ped's perception; false without a ped.
// @fn 0x0044F1BC eax(s0)
extern "C" int32_t IsPlayerFlagSet_0044F1BC(CAutoPed* ped)
{
    if (!ped) {
        return 0;
    }
    return (AT(uint32_t, ped->perception, 0) & PERCEPTION_FLAG_40000) != 0;
}

// Reads the position again from the thing the point refers to, if that can move.
// @fn 0x004691FC void(ecx)
extern "C" void CNavPoint_RefreshPosition_004691FC(CNavPoint* self)
{
    if (self->type == NAV_POINT_PED) {
        CNavPoint_SetPed_0049D140(self, (uint8_t*)self->reference);
    } else if (self->type == NAV_POINT_FORMATION) {
        CNavPoint_SetFormationPoint_0049D0D0(self, (uint8_t*)self->reference);
    }
}

// Remembers now, in seconds, as the time of the last attack.
// @fn 0x0046E520 void(ecx)
extern "C" void PedCondition_t_StampAttackTime_0046E520(PedCondition_t* self)
{
    self->lastAttackTime = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
}

// Index of an MTT_ name; MTT_DEFAULT when unknown.
// @fn 0x00473E80 eax(s0)
extern "C" int32_t ParseMeleeTraitType_00473E80(const char* name)
{
    return FindName(g_MeleeTraitNames_00688A90, 33, name, MELEE_TRAIT_DEFAULT);
}

// Index of a PT_ name; PT_NORMAL when unknown (PT_PIGGSY is unknown here).
// @fn 0x00473EE0 eax(s0)
extern "C" int32_t ParsePedType_00473EE0(const char* name)
{
    return FindName(g_PedTypeNames_006884EC, 6, name, 0);
}

// Index of a PBT_ name; PBT_SMALL when unknown.
// @fn 0x00473F40 eax(s0)
extern "C" int32_t ParsePedBodyType_00473F40(const char* name)
{
    return FindName(g_PedBodyTypeNames_00688584, 3, name, 0);
}

// Sets how long the ped can run, refills its stamina and works out the one and two third marks.
// @fn 0x00473FA0 void(ecx,s0)
extern "C" void PedCondition_t_SetRunTime_00473FA0(PedCondition_t* self, float runTime)
{
    self->maxRunTime = runTime;
    self->stamina = runTime;
    self->staminaOneThird = (float)((double)runTime * (double)0.33333334f);
    self->staminaTwoThirds = (float)((double)runTime * (double)0.6666667f);
}

// Starts the timed state: it lasts ten seconds from now. Peds with flag 10 do not get it.
// @fn 0x00473FD0 void(ecx)
extern "C" void PedCondition_t_StartTimedState_00473FD0(PedCondition_t* self)
{
    if ((((CPed*)self->ped)->pedFlags & PED_FLAG_NO_TIMED_STATE) == 0) {
        float now = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
        self->timedStateEnd = (float)((double)now + 10.0);
    }
}

// Whether the timed state is on: never with +5C set, always with +58 set, else until its end.
// @fn 0x00474020 eax(ecx)
extern "C" int32_t PedCondition_t_IsTimedStateActive_00474020(PedCondition_t* self)
{
    if (AT(int32_t, self, 0x5C) != 0) {
        return 0;
    }
    if (AT(int32_t, self, 0x58) != 0) {
        return 1;
    }
    float now = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
    return now < self->timedStateEnd;
}

// Health of the ped in percent of its type's hit points, rounded towards zero.
// @fn 0x00474070 eax(ecx)
extern "C" int32_t PedCondition_t_GetHealthPercent_00474070(PedCondition_t* self)
{
    CPed* ped = (CPed*)self->ped;
    double hitPoints = (double)(uint32_t)((CTypeData*)ped->typeData)->hitPoints;
    return (int32_t)(int64_t)((double)ped->health / hitPoints * 100.0);
}

// Act slot 2 of the controller: stops the current act.
// @fn 0x004741E0 void(ecx)
extern "C" void CPedAct_End_004741E0(CPedAct* self)
{
    StopSubAct(self);
}

// @fn 0x00474230 eax(ecx,s0:b)
extern "C" CNavPoint* CNavPoint_ScalarDeletingDtor_00474230(CNavPoint* self, uint8_t flags)
{
    self->vtable = (void**)vt_CNavPoint_0063E214;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Walks to a node, then to a second position, and begins. Without a second position, or when it
// is the node's own, both points are the node. (A node starts with its position.)
// @fn 0x0047B950 void(ecx,s0,s1)
extern "C" void CPedActGoto_SetDestinations_0047B950(CPedActGoto* self, word_t node, const Vec4* finalPosition)
{
    CNavPoint* first = &AT(CNavPoint, self, 0x18);
    CNavPoint* second = &AT(CNavPoint, self, 0x34);

    CNavPoint_SetNode_0049D120(first, node);
    if (finalPosition && !Vec4NearlyEqual_0057DE70(finalPosition, (const Vec4*)node, 0.00001f)) {
        second->type = NAV_POINT_POSITION;
        second->reference = (void*)finalPosition;
        CNavPoint_SetPosition_0049CF30(second, (const Vec3*)finalPosition);
    } else {
        CNavPoint_SetNode_0049D120(second, node);
    }
    CPedActGoto_Begin_0047A9B0(self);
}

// @fn 0x00474280 eax(ecx,s0:b)
extern "C" CPedActIntercept* CPedActIntercept_ScalarDeletingDtor_00474280(CPedActIntercept* self, uint8_t flags)
{
    self->vtable = (void**)vt_CPedActIntercept_0063E21C;
    CPedActGoto_Destruct_004760E0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Stops the current act and forgets it.
// @fn 0x00474370 void(ecx)
extern "C" void CPedAct_EndSubAct_00474370(CPedAct* self)
{
    if (self->subAct) {
        CallThis<void>(VFUNC(self->subAct, 0x8), self->subAct);
        self->subAct = nullptr;
    }
}

// Act slot 1: updates the current act.
// @fn 0x00474390 void(ecx)
extern "C" void CPedAct_Update_00474390(CPedAct* self)
{
    if (self->subAct) {
        CallThis<void>(VFUNC(self->subAct, 0x4), self->subAct);
    }
}

// Every act is created the first time it is started.
// @fn 0x007CCD70 eax(ecx,s0)
extern "C" CPedActController* CPedActController_Ctor_007CCD70(CPedActController* self, word_t ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->patrol = nullptr;
    self->use = nullptr;
    self->meleeCombat = nullptr;
    self->blindMeleeCombat = nullptr;
    self->blindGunCombat = nullptr;
    self->hide = nullptr;
    self->coverSeek = nullptr;
    self->coverExit = nullptr;
    self->gunCoverCombat = nullptr;
    self->orbit = nullptr;
    self->evade = nullptr;
    self->actSlot3C = nullptr;
    self->m_goto = nullptr;
    self->intercept = nullptr;
    self->m_pIdle = nullptr;
    self->m_pLeader = nullptr;
    self->m_mimicActive = 0;
    self->vtable = (void**)vt_CPedActController_0063E250;
    self->typeId50 = ACT_NONE;
    self->m_type = ACT_CONTROLLER;
    return self;
}

// Fights a target in melee, attacking or defending; does nothing when that act already runs in the
// same mode. (Reads the act without a null test when neither it nor a current act exists.)
// @fn 0x00474540 void(ecx,s0,s1)
extern "C" void CPedActController_StartMeleeCombat_00474540(CPedActController* self, CAutoPed* target, int32_t attack)
{
    if (self->subAct == self->meleeCombat && attack == self->meleeCombat->m_isArmed) {
        return;
    }
    StopSubAct(self);
    if (!self->meleeCombat) {
        self->meleeCombat = CreateMeleeCombat(self->m_pPed);
    }
    CPedActMeleeCombat* act = self->meleeCombat;
    self->subAct = act;
    CallThis<void>(VFUNC(act, 0x18), act, target, attack);
}

// Fights with a gun from cover; does nothing when the act already runs against that ped.
// The act is given the ped's own target, not the argument.
// @fn 0x004745B0 void(ecx,s0,s1)
extern "C" void CPedActController_StartGunCoverCombat_004745B0(CPedActController* self, CAutoPed* target, int32_t mode)
{
    CPedActGunCoverCombat* running = self->gunCoverCombat;
    if (self->subAct == running && running->targetType == NAV_POINT_PED && running->targetPtr == target) {
        return;
    }
    StopSubAct(self);
    if (!self->gunCoverCombat) {
        self->gunCoverCombat = CreateGunCoverCombat(self->m_pPed);
    }
    CPedActGunCoverCombat* act = self->gunCoverCombat;
    self->subAct = act;
    CallThis<void>(VFUNC(act, 0x24), act, self->m_pPed->target, mode, (int32_t)0);
}

// Fights a target with a gun while staying within a distance of a node.
// @fn 0x00474630 void(ecx,s0,s1,s2)
extern "C" void CPedActController_StartGunCombatAtNode_00474630(CPedActController* self, CAutoPed* target, void* node, float maxDistance)
{
    CPedActGunCoverCombat* running = self->gunCoverCombat;
    if (self->subAct == running && running->targetType == NAV_POINT_NODE && running->targetPtr == node &&
        running->param9C == 0.0f && maxDistance == running->m_maxDist) {
        return;
    }
    StopSubAct(self);
    if (!self->gunCoverCombat) {
        self->gunCoverCombat = CreateGunCoverCombat(self->m_pPed);
    }
    CPedActGunCoverCombat* act = self->gunCoverCombat;
    self->subAct = act;
    CallThis<void>(VFUNC(act, 0x20), act, target, node, 0.0f, maxDistance, (int32_t)1, (int32_t)0);
}

// Fights a target with a gun while staying within a distance of another ped.
// @fn 0x004746D0 void(ecx,s0,s1,s2)
extern "C" void CPedActController_StartGunCombatAtPed_004746D0(CPedActController* self, CAutoPed* target, void* centrePed, float maxDistance)
{
    CPedActGunCoverCombat* running = self->gunCoverCombat;
    if (self->subAct == running && running->targetType == NAV_POINT_PED && running->targetPtr == centrePed &&
        running->param9C == 0.0f && maxDistance == running->m_maxDist) {
        return;
    }
    StopSubAct(self);
    if (!self->gunCoverCombat) {
        self->gunCoverCombat = CreateGunCoverCombat(self->m_pPed);
    }
    CPedActGunCoverCombat* act = self->gunCoverCombat;
    self->subAct = act;
    CallThis<void>(VFUNC(act, 0x1C), act, target, centrePed, 0.0f, maxDistance, (int32_t)1, (int32_t)0);
}

// The six starters below end in a jump to the act's start slot, which takes their stack arguments.

// Runs for cover from a target. The direction may be null.
// @fn 0x00474770 void(ecx,s0,s1,s2)
extern "C" void CPedActController_StartCoverSeek_00474770(CPedActController* self, CAutoPed* target, int32_t mode, const Vec4* direction)
{
    StopSubAct(self);
    if (!self->coverSeek) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CPedActCoverSeek));
        self->coverSeek = memory ? CPedActCoverSeek_CPedActCoverSeek_0047E0E0((CPedActCoverSeek*)memory, self->m_pPed) : nullptr;
    }
    CPedActCoverSeek* act = self->coverSeek;
    self->subAct = act;
    CallThis<void>(VFUNC(act, 0x24), act, target, mode, direction);
}

// Leaves cover. The direction may be null.
// @fn 0x004747C0 void(ecx,s0,s1,s2,s3)
extern "C" void CPedActController_StartCoverExit_004747C0(CPedActController* self, const CNavPoint* target, const CNavPoint* threat, int32_t mode, const Vec4* direction)
{
    StopSubAct(self);
    if (!self->coverExit) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CPedActCoverExit));
        self->coverExit = memory ? CPedActCoverExit_CPedActCoverExit_0047E4C0((CPedActCoverExit*)memory, self->m_pPed) : nullptr;
    }
    CPedActCoverExit* act = self->coverExit;
    self->subAct = act;
    CallThis<void>(VFUNC(act, 0x18), act, target, threat, mode, direction);
}

// Hides from a target.
// @fn 0x00474810 void(ecx,s0)
extern "C" void CPedActController_StartHide_00474810(CPedActController* self, CAutoPed* target)
{
    StopSubAct(self);
    if (!self->hide) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CPedActHide));
        self->hide = memory ? CPedActHide_CPedActHide_0047ECC0((CPedActHide*)memory, self->m_pPed) : nullptr;
    }
    CPedActHide* act = self->hide;
    self->subAct = act;
    CallThis<void>(VFUNC(act, 0x1C), act, target);
}

// Goes to a node, then to a final position (may be null).
// @fn 0x00474860 void(ecx,s0,s1)
extern "C" void CPedActController_StartGotoSlot7_00474860(CPedActController* self, void* node, const Vec4* finalPosition)
{
    StopSubAct(self);
    if (!self->m_goto) {
        self->m_goto = CreateGoto(self->m_pPed);
    }
    CPedActGoto* act = self->m_goto;
    self->subAct = act;
    CallThis<void>(VFUNC(act, 0x1C), act, node, finalPosition);
}

// Goes to a ped.
// @fn 0x004748B0 void(ecx,s0)
extern "C" void CPedActController_StartGoto_004748B0(CPedActController* self, CAutoPed* target)
{
    StopSubAct(self);
    if (!self->m_goto) {
        self->m_goto = CreateGoto(self->m_pPed);
    }
    CPedActGoto* act = self->m_goto;
    self->subAct = act;
    CallThis<void>(VFUNC(act, 0x18), act, target);
}

// Cuts off a ped. The intercept act is a goto act with its own vtable and type.
// @fn 0x00474900 void(ecx,s0)
extern "C" void CPedActController_StartIntercept_00474900(CPedActController* self, CAutoPed* target)
{
    StopSubAct(self);
    if (!self->intercept) {
        CPedActIntercept* created = (CPedActIntercept*)Mem_Alloc_00580ED0(sizeof(CPedActIntercept));
        if (created) {
            CPedActGoto_CPedActGoto_00477F40(created, (word_t)self->m_pPed);
            created->vtable = (void**)vt_CPedActIntercept_0063E21C;
            created->m_type = ACT_INTERCEPT;
        }
        self->intercept = created;
    }
    CPedActIntercept* act = self->intercept;
    self->subAct = act;
    CallThis<void>(VFUNC(act, 0x18), act, target);
}

// Gets away from a ped, up to a distance.
// @fn 0x00474960 void(ecx,s0,s1)
extern "C" void CPedActController_StartEvade_00474960(CPedActController* self, CAutoPed* threat, float distance)
{
    StopSubAct(self);
    if (!self->evade) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CPedActEvade));
        self->evade = memory ? (CPedActEvade*)CPedActEvade_CPedActEvade_0047E650((CPedActEvade*)memory, (word_t)self->m_pPed) : nullptr;
    }
    CPedActEvade* act = self->evade;
    self->subAct = act;
    CallThis<void>(VFUNC(act, 0x28), act, threat, distance);
}

// Circles around a target.
// @fn 0x004749C0 void(ecx,s0,s1,s2)
extern "C" void CPedActController_StartOrbit_004749C0(CPedActController* self, CAutoPed* target, float maxRadius, float minRadius)
{
    StopSubAct(self);
    if (!self->orbit) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CPedActOrbit));
        self->orbit = memory ? (CPedActOrbit*)CPedActOrbit_CPedActOrbit_00451F40((CPedActOrbit*)memory, (word_t)self->m_pPed) : nullptr;
    }
    CPedActOrbit* act = self->orbit;
    self->subAct = act;
    CallThis<void>(VFUNC(act, 0x18), act, target, maxRadius, minRadius, (int32_t)0);
}

// The melee combat act, created on first use.
// @fn 0x00474A30 eax(ecx)
extern "C" CPedActMeleeCombat* CPedActController_GetMeleeCombatAct_00474A30(CPedActController* self)
{
    if (!self->meleeCombat) {
        self->meleeCombat = CreateMeleeCombat(self->m_pPed);
    }
    return self->meleeCombat;
}

// The gun combat act, created on first use.
// @fn 0x00474A70 eax(ecx)
extern "C" CPedActGunCoverCombat* CPedActController_GetGunCoverCombatAct_00474A70(CPedActController* self)
{
    if (!self->gunCoverCombat) {
        self->gunCoverCombat = CreateGunCoverCombat(self->m_pPed);
    }
    return self->gunCoverCombat;
}

// @fn 0x00474B30 eax(ecx,s0:b)
extern "C" CPedAct* CPedAct_ScalarDeletingDtor_00474B30(CPedAct* self, uint8_t flags)
{
    self->vtable = (void**)vt_CPedAct_0063E1F8;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00474B60 eax(ecx,s0)
extern "C" CPedActGo* CPedActGo_Ctor_00474B60(CPedActGo* self, word_t ped)
{
    CPedAct_Ctor_00474350(self, ped);
    self->vtable = (void**)vt_CPedActGo_0063E2CC;

    CNavPoint* target = &AT(CNavPoint, self, 0x28);
    AT(Vec4, target, 0x4) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    target->vtable = (void**)vt_CNavPoint_0063E214;
    target->type = NAV_POINT_NONE;
    target->reference = nullptr;

    AT(Vec4, self, 0x44) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, self, 0x54) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};  // m_dir
    AT(Vec4, self, 0x64) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};  // m_usedDir
    self->m_type = ACT_GO;
    return self;
}

// @fn 0x00474BE0 eax(ecx,s0:b)
extern "C" CPedActGo* CPedActGo_ScalarDeletingDtor_00474BE0(CPedActGo* self, uint8_t flags)
{
    AT(CNavPoint, self, 0x28).vtable = (void**)vt_CNavPoint_0063E214;
    self->vtable = (void**)vt_CPedAct_0063E1F8;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}
