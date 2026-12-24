// CAutoPed, the ped base class the AI steers: getters for its acts, target and alert state,
// hit bookkeeping, scripted animations and keeping its navigation node up to date.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CItemPerception.h"
#include "mh2/classes/CMobileNavPoint.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedActBlindGunCombat.h"
#include "mh2/classes/CPedActBlindMeleeCombat.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedActHide.h"
#include "mh2/classes/CPedActMeleeCombat.h"
#include "mh2/classes/CPedActPatrol.h"
#include "mh2/classes/CPedActUse.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CRelativePerception_t.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/CVision_t.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/Clump_t.h"

// CAutoPed::actState and CPedAct::m_type
enum {
    ACT_IDLE = 0x00,
    ACT_GOTO = 0x03,
    ACT_USE = 0x0A,
    ACT_PATROL = 0x0C,
    ACT_BLIND_MELEE_COMBAT = 0x11,
    ACT_BLIND_GUN_COMBAT = 0x15,
    ACT_COVER_SEEK = 0x17,
    ACT_HIDE = 0x19,
    ACT_MELEE_COMBAT = 0x1A,
    ACT_DEAD = 0x1B,
};

// CAutoPed::autoPedFlags
enum {
    AUTOPED_AI_RUN = 0x3,
    AUTOPED_SCRIPTED = 0x8,
    AUTOPED_FLAG_10 = 0x10,
    AUTOPED_FLAG_20 = 0x20,
    AUTOPED_SUSPENDED = 0x40,
    AUTOPED_SCRIPTED_ANIM = 0x1000,
    AUTOPED_FLAG_4000 = 0x4000,
};

enum { CLASS_PLAYER = 0x20F };
enum { ENTITY_GRID_EXCLUDED = 0x800 };  // CEntity::flags
enum { PED_FALLING = 0x8 };             // CPed::pedFlags, set when the ped loses the ground
enum { NAVPOINT_NONE = 6 };             // CNavPoint::type
enum { BODY_ANIM_STAND = 0x820 };

extern "C" {
extern uint8_t vt_CPedActPatrol_0063E26C[];
extern uint8_t vt_CPedActUse_0063E2AC[];
extern uint8_t vt_CMobileNavPoint_0065939C[];

extern uint32_t g_GameTimeMs_006ECE6C;
extern uint8_t g_PlayerCamera_0076F240[];  // player camera

void* Mem_Alloc_00580ED0(uint32_t size);
void Vec3_Sub_0060D830(Vec3* out, const Vec3* a, const Vec3* b);
float Vec3_Length_0060DA40(const Vec3* v);

void* CPedAct_Ctor_00474350(CPedAct* self, CAutoPed* ped);
CPedActBlindMeleeCombat* CPedActBlindMeleeCombat_Ctor_00474C10(CPedActBlindMeleeCombat* self, CAutoPed* ped);
CPedActBlindGunCombat* CPedActBlindGunCombat_Ctor_00474CB0(CPedActBlindGunCombat* self, CAutoPed* ped);
CPedActHide* CPedActHide_CPedActHide_0047ECC0(CPedActHide* self, CAutoPed* ped);
void CPedActHide_Restart_0047D310(CPedActHide* self, float distance);
void CPedActPatrol_SetWaitPoints_007CCEB3(CPedActPatrol* self, void* path);
CPedAct* FindInList_0051D390(CPedAct* first, int32_t type);

void CPedActController_StartIdle_00474FE0(CPedActController* self, void* direction);
void CPedActController_StartGoto_004748B0(CPedActController* self, CAutoPed* target);
void CPedActController_StartCoverSeek_00474770(CPedActController* self, CAutoPed* target, int32_t mode, int32_t arg);

int32_t CPed_TakeDamage_0050AAD0(CPed* self, CShot* shot, float damage, CAutoPed* attacker);
float CPed_LandFromFall_00504E20(CPed* self);  // lands a falling ped, returns the height it fell
void CPed_RemoveInventoryItem_004FDF30(CPed* self, CCollectable* item, int32_t drop);
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
void CPed_SetPosition_00506AE0(CPed* self, const Vec4* position, word_t arg);  // sets the position
void CEntity_SetGridExcluded_004E86D0(CEntity* self, int32_t excluded);
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t state);
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t state);
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
void CCombat_t_ClearTarget_00494860(void* self);
void CItemPerception_SetItem_007D0960(CItemPerception* self, void* item);
void CRelativePerception_t_ComputeAngles_004A6EA0(CRelativePerception_t* self);

CNavPoint* CNavPoint_CNavPointNode_0049D030(CNavPoint* self, void* node);
void CNavPoint_SetEntity_0049D0F0(CNavPoint* self, CAutoPed* entity);
CMobileNavPoint* CMobileNavPoint_CMobileNavPoint_0049D2B0(CMobileNavPoint* self, CAutoPed* ped);
void CMobileNavPoint_SetPedAndVelocity_0049D300(CMobileNavPoint* self, CAutoPed* ped);
void CNavigation_ComputePathLength_0049B3F0(CNavigation* self);
word_t CNavTactics_Update_0049D690(CNavTactics* self, CNavPoint* position);
void CPedMotion_SetArriveDistancesDefault_004269DC(CPedMotion* self, int32_t mode);
void CPedMotion_SetFollowMode_0049A7B0(CPedMotion* self, int32_t mode);

int32_t CAutoPed_StartIdle_0051CCE0(CAutoPed* self, void* direction);
word_t Sub_0051D430(CAutoPed* self);
void* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
word_t CAutoPed_GetAction4F4_0051D810(CAutoPed* self);
void CAutoPed_UpdateTargetNavPoint_0051E450(CAutoPed* self);
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x00474350 eax(ecx,s0)
// @abi 0x00474C10 eax(ecx,s0)
// @abi 0x00474CB0 eax(ecx,s0)
// @abi 0x0047ECC0 eax(ecx,s0)
// @abi 0x0047D310 void(ecx,s0)
// @abi 0x007CCEB3 void(ecx,s0)
// @abi 0x0051D390 eax(s0,s1)
// @abi 0x00474FE0 void(ecx,s0)
// @abi 0x004748B0 void(ecx,s0)
// @abi 0x00474770 void(ecx,s0,s1,s2)
// @abi 0x0050AAD0 eax(ecx,s0,s1,s2)
// @abi 0x00504E20 st0(ecx)
// @abi 0x004FDF30 void(ecx,s0,s1)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x00506AE0 void(ecx,s0,s1)
// @abi 0x004E86D0 void(ecx,s0)
// @abi 0x0048DC10 void(ecx,s0)
// @abi 0x0048F5D0 eax(ecx,s0)
// @abi 0x0041F300 eax(ecx,s0)
// @abi 0x00494860 void(ecx)
// @abi 0x007D0960 void(ecx,s0)
// @abi 0x004A6EA0 void(ecx)
// @abi 0x0049D030 eax(ecx,s0)
// @abi 0x0049D0F0 void(ecx,s0)
// @abi 0x0049D2B0 eax(ecx,s0)
// @abi 0x0049D300 void(ecx,s0)
// @abi 0x0049B3F0 void(ecx)
// @abi 0x0049D690 eax(ecx,s0)
// @abi 0x004269DC void(ecx,s0)
// @abi 0x0049A7B0 void(ecx,s0)
// @abi 0x0051CCE0 eax(ecx,s0)
// @abi 0x0051D430 eax(ecx)
// @abi 0x0051D480 eax(ecx)
// @abi 0x0051D810 eax(ecx)
// @abi 0x0051E450 void(ecx)

static CNavTactics* Navigation(CAutoPed* self)
{
    return (CNavTactics*)self->navigation;
}

static float GameTimeSeconds()
{
    return (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
}

// Drops the current navigation node and searches again from the given point.
static void ReacquireNavNode(CNavTactics* navigation, CNavPoint* position)
{
    navigation->m_pCurrentNode = nullptr;
    CNavigation_ComputePathLength_0049B3F0(navigation);
    CNavTactics_Update_0049D690(navigation, position);
}

// @fn 0x0051D2D0 eax(ecx)
extern "C" int32_t Sub_0051D2D0(CAutoPed* self)
{
    return AT(int32_t, self->aiTimers, 0x38) != 0 && AT(int32_t, self->aiTimers, 0x3C) == 0;
}

// Has the ped done what it was told? Movement acts are asked themselves, "use" looks at its own
// state, and everything else depends on the navigation.
// @fn 0x0051D300 eax(ecx)
extern "C" int32_t CAutoPed_IsActFinished_0051D300(CAutoPed* self)
{
    switch (self->actState) {
    case 0x01:
    case 0x02:
    case ACT_GOTO:
    case 0x0D: {
        CPedAct* act = self->actController->subAct;
        if (CallThis<int32_t>(VFUNC(act, 0x20), act) != 0) {
            return 1;
        }
        act = self->actController->subAct;
        return CallThis<int32_t>(VFUNC(act, 0x24), act) != 0;
    }
    case ACT_USE:
        return ((CPedActUse*)self->actController->subAct)->m_state == 3;
    default:
        return CallThis<int32_t>(VFUNC(self->navigation, 0x18), self->navigation);
    }
}

// The squad the ped is in.
// @fn 0x00428552 eax(ecx)
extern "C" void* CAutoPed_GetSquad_00428552(CAutoPed* self)
{
    return self->squadController->squad;
}

// The act getters below create the act the first time it is asked for.
// @fn 0x0051D3D0 eax(ecx)
extern "C" CPedActPatrol* CAutoPed_GetPatrolAct_0051D3D0(CAutoPed* self)
{
    CPedActController* controller = self->actController;
    if (!controller->patrol) {
        CPedActPatrol* act = (CPedActPatrol*)Mem_Alloc_00580ED0(0x4C);
        if (act) {
            CPedAct_Ctor_00474350(act, controller->m_pPed);
            act->vtable = (void**)vt_CPedActPatrol_0063E26C;
            AT(float, act, 0x30) = 0.0f;
            act->m_lookDir.z = 0.0f;
            act->m_lookDir.y = 0.0f;
            act->m_lookDir.x = 0.0f;
            act->m_type = ACT_PATROL;
        }
        controller->patrol = act;
    }
    return controller->patrol;
}

// @fn 0x0051D3E0 eax(ecx)
extern "C" CPedActUse* CAutoPed_GetUseAct_0051D3E0(CAutoPed* self)
{
    CPedActController* controller = self->actController;
    if (!controller->use) {
        CPedActUse* act = (CPedActUse*)Mem_Alloc_00580ED0(0x20);
        if (act) {
            CPedAct_Ctor_00474350(act, controller->m_pPed);
            act->vtable = (void**)vt_CPedActUse_0063E2AC;
            act->m_type = ACT_USE;
        }
        controller->use = act;
    }
    return controller->use;
}

// @fn 0x0051D400 eax(ecx)
extern "C" CPedActBlindMeleeCombat* CAutoPed_GetActBlindMeleeCombat_0051D400(CAutoPed* self)
{
    CPedActController* controller = self->actController;
    if (!controller->blindMeleeCombat) {
        CPedActBlindMeleeCombat* act = (CPedActBlindMeleeCombat*)Mem_Alloc_00580ED0(0x50);
        controller->blindMeleeCombat =
            act ? CPedActBlindMeleeCombat_Ctor_00474C10(act, controller->m_pPed) : nullptr;
    }
    return controller->blindMeleeCombat;
}

// @fn 0x0051D420 eax(ecx)
extern "C" CPedActBlindGunCombat* CAutoPed_GetActBlindGunCombat_0051D420(CAutoPed* self)
{
    CPedActController* controller = self->actController;
    if (!controller->blindGunCombat) {
        CPedActBlindGunCombat* act = (CPedActBlindGunCombat*)Mem_Alloc_00580ED0(0x7C);
        controller->blindGunCombat =
            act ? CPedActBlindGunCombat_Ctor_00474CB0(act, controller->m_pPed) : nullptr;
    }
    return controller->blindGunCombat;
}

// @fn 0x0051D440 eax(ecx)
extern "C" CPedActHide* CAutoPed_GetActHide_0051D440(CAutoPed* self)
{
    CPedActController* controller = self->actController;
    if (!controller->hide) {
        CPedActHide* act = (CPedActHide*)Mem_Alloc_00580ED0(0xA4);
        controller->hide = act ? CPedActHide_CPedActHide_0047ECC0(act, controller->m_pPed) : nullptr;
    }
    return controller->hide;
}

// Lets the AI run this ped; never the player.
// @fn 0x0051D490 void(ecx)
extern "C" void CAutoPed_SetAiRunFlags_0051D490(CAutoPed* self)
{
    if ((self->classFlags & CLASS_PLAYER) != CLASS_PLAYER) {
        self->autoPedFlags |= AUTOPED_AI_RUN;
    }
}

// Remembers who hit whom and when, then applies the damage. Without a given attacker it is the
// owner of the weapon.
// @fn 0x0051D620 eax(ecx,s0,s1,s2)
extern "C" int32_t CAutoPed_RegisterAttacker_0051D620(CAutoPed* self, CShot* shot, float damage, CAutoPed* attacker)
{
    if (!attacker) {
        attacker = (CAutoPed*)shot->weapon->ped;
    }
    if (attacker) {
        self->timesHit++;
        self->lastAttacker = attacker;
        self->lastHitTime = GameTimeSeconds();
        attacker->hitsDealt++;
        attacker->lastHitDealtTime = GameTimeSeconds();
    }
    return CPed_TakeDamage_0050AAD0(self, shot, damage, attacker);
}

// Despite its name, true when input 31 (0x544) or the first byte of the player camera is set.
// @fn 0x0051D6F0 eax(ecx)
extern "C" int32_t CAutoPed_IsAction544Allowed_0051D6F0(CAutoPed* self)
{
    return self->inputs[31] != 0 || g_PlayerCamera_0076F240[0] != 0;
}

// @fn 0x00434D06 void(ecx)
extern "C" void CAutoPed_SetAction4C8_00434D06(CAutoPed* self)
{
    self->inputs[0] = 1;
}

// The first alert always starts at 0xB4, whatever the level asked for; later ones only raise it.
// @fn 0x0051D850 void(ecx,s0:b)
extern "C" void CAutoPed_RaiseAlertLevelByte_0051D850(CAutoPed* self, uint8_t level)
{
    if (self->alertLevel == 0) {
        self->alertLevel = 0xB4;
    } else if (level > self->alertLevel) {
        self->alertLevel = level;
    }
}

// @fn 0x0051D880 al(ecx)
extern "C" uint8_t CAutoPed_GetAlertLevelPercent_0051D880(CAutoPed* self)
{
    return self->alertLevel > 100 ? 100 : self->alertLevel;
}

// Restarts the clock when going from state 0, 3 or 4 to 1 or 2.
// @fn 0x0051D890 void(ecx,s0)
extern "C" void CAutoPed_SetTargetingState_0051D890(CAutoPed* self, int32_t state)
{
    if (state == 1 || state == 2) {
        int32_t old = self->targetingState;
        if (old == 0 || old == 4 || old == 3) {
            self->targetingStateTime = g_GameTimeMs_006ECE6C;
        }
    }
    if (self->targetingState != state) {
        self->targetingState = state;
    }
}

// Handles a falling ped's landing; once it has landed, finds the navigation node again, as the
// ped is now elsewhere. Returns the height it fell.
// @fn 0x0051D8F0 st0(ecx)
extern "C" float CAutoPed_LandAndReacquireNode_0051D8F0(CAutoPed* self)
{
    bool wasFalling = (self->pedFlags & PED_FALLING) != 0;
    float result = CPed_LandFromFall_00504E20(self);
    if (wasFalling && (self->pedFlags & PED_FALLING) == 0) {
        CMobileNavPoint position;
        CMobileNavPoint_CMobileNavPoint_0049D2B0(&position, self);
        ReacquireNavNode(Navigation(self), &position);
    }
    return result;
}

// Removes an inventory item; when it is dropped, the perceived item is forgotten first.
// @fn 0x0051D960 void(ecx,s0,s1)
extern "C" void CAutoPed_RemoveInventoryItem_0051D960(CAutoPed* self, CCollectable* item, int32_t drop)
{
    if (drop) {
        CItemPerception_SetItem_007D0960(&AT(CItemPerception, self->perception, 0x18), nullptr);
    }
    CPed_RemoveInventoryItem_004FDF30(self, item, drop);
}

// Stands the ped still, facing the given way, so that a scripted animation can start.
// @fn 0x0051D990 void(ecx,s0)
extern "C" void CAutoPed_PrepareForScriptedAnim_0051D990(CAutoPed* self, float heading)
{
    CPedBodyAnim_t_SetStateStand1_0048DC10(self->m_pBodyAnim, BODY_ANIM_STAND);
    CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
    CCombat_t_ClearTarget_00494860(self->m_pAim);
    CallThis<void>(VFUNC(self, 0x1C0), self, heading, 1);  // sets the heading
    Frame_t* frame = ((Clump_t*)self->clump)->rootFrame;
    CAutoPed_StartIdle_0051CCE0(self, (uint8_t*)frame + 0x60);
}

// Callback at the end of a scripted animation: gives the ped back its normal behaviour.
// @fn 0x0051D9F0 void(s0,s1)
extern "C" void CAutoPed_OnScriptedAnimEndPlayer_0051D9F0(word_t unused, CAutoPed* ped)
{
    (void)unused;
    ped->autoPedFlags &= ~AUTOPED_SCRIPTED_ANIM;
    if ((ped->autoPedFlags & AUTOPED_SCRIPTED_ANIM) == 0 && (ped->autoPedFlags & AUTOPED_SCRIPTED) != 0) {
        ped->autoPedFlags &= ~(AUTOPED_SCRIPTED | AUTOPED_FLAG_10);
    }
    if ((ped->autoPedFlags & AUTOPED_SCRIPTED_ANIM) == 0) {
        ped->autoPedFlags &= ~AUTOPED_FLAG_10;
    }
    ped->autoPedFlags &= ~AUTOPED_FLAG_20;
    CPed_SetPedFlag_004F95C0(ped, 0x400, 0);
    CPedBodyAnim_t_SetStateStand1_0048DC10(ped->m_pBodyAnim, BODY_ANIM_STAND);
    CPedTorsoAnim_t_RequestDefault_0041F300(ped->m_pTorsoAnim, 0);
}

// Sets the point to look at; none clears it.
// @fn 0x0051DBA0 void(ecx,s0)
extern "C" void CVision_t_SetLookPoint_0051DBA0(CVision_t* self, const Vec4* point)
{
    if (!point) {
        AT(float, self, 0x6C) = 0.0f;
        self->lookPoint.z = 0.0f;
        self->lookPoint.y = 0.0f;
        self->lookPoint.x = 0.0f;
        return;
    }
    self->lookPoint.x = point->x;
    self->lookPoint.y = point->y;
    self->lookPoint.z = point->z;
    AT(float, self, 0x6C) = point->w;
}

// Goes back to idling, unless already idle.
// @fn 0x0051CD20 eax(ecx)
extern "C" int32_t CAutoPed_StopAct_0051CD20(CAutoPed* self)
{
    if (self->actState == ACT_IDLE) {
        return 1;
    }
    self->actState = ACT_IDLE;
    CPedActController_StartIdle_00474FE0(self->actController, nullptr);
    AT(int32_t, self->navigation, 0x2F8) = 1;
    return 1;
}

// @fn 0x0051DBF0 void(ecx)
extern "C" void CAutoPed_StopActIfAlive_0051DBF0(CAutoPed* self)
{
    if (self->actState != ACT_DEAD) {
        CAutoPed_StopAct_0051CD20(self);
    }
}

// Takes the ped out of the entity grid (excluded != 0) or puts it back, which also stops its act
// and suspends it. Being taken out ends the suspension.
// @fn 0x0051DC00 void(ecx,s0)
extern "C" void CAutoPed_SetActive_0051DC00(CAutoPed* self, int32_t excluded)
{
    bool wasExcluded = (self->flags & ENTITY_GRID_EXCLUDED) != 0;
    if (wasExcluded && !excluded) {
        CAutoPed_StopAct_0051CD20(self);
        self->autoPedFlags |= AUTOPED_SUSPENDED;
        CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);
    } else if (!wasExcluded && excluded) {
        self->autoPedFlags &= ~AUTOPED_SUSPENDED;
        CAutoPed_StopActIfAlive_0051DBF0(self);
    }
    CEntity_SetGridExcluded_004E86D0(self, excluded);
}

// Needs a target and an act that does not steer the ped by itself.
// @fn 0x0051DDD0 eax(ecx)
extern "C" int32_t CAutoPed_CanActInState_0051DDD0(CAutoPed* self)
{
    if (!self->target || CAutoPed_GetAction4F4_0051D810(self) != 0) {
        return 0;
    }
    switch (self->actState) {
    case 0x01:
    case 0x02:
    case ACT_GOTO:
    case 0x04:
    case 0x07:
    case 0x0F:
    case 0x10:
    case ACT_BLIND_MELEE_COMBAT:
    case 0x12:
    case 0x13:
    case 0x14:
    case ACT_BLIND_GUN_COMBAT:
    case ACT_COVER_SEEK:
    case ACT_HIDE:
        return 0;
    default:
        return 1;
    }
}

// @fn 0x0051E210 eax(ecx)
extern "C" int32_t CAutoPed_IsMeleeActReady_0051E210(CAutoPed* self)
{
    CPedAct* act = FindInList_0051D390(self->actController, ACT_MELEE_COMBAT);
    return act && AT(float, act, 0x60) == 1.0f;
}

// Finds the navigation node again when the ped is over 6 m away from the one it has.
// @fn 0x0051E580 void(ecx)
extern "C" void CAutoPed_ReacquireNodeIfFar_0051E580(CAutoPed* self)
{
    if (self->classFlags == 0x3F) {
        return;
    }
    CNavPoint nodePoint;
    CNavPoint_CNavPointNode_0049D030(&nodePoint, CAutoPed_GetCurrentNavNode_0051D480(self));
    CMobileNavPoint pedPoint;
    CMobileNavPoint_CMobileNavPoint_0049D2B0(&pedPoint, self);

    Vec3 offset = {0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &pedPoint.m_pos, &nodePoint.m_pos);
    if (Vec3_Length_0060DA40(&offset) > 6.0f) {
        ReacquireNavNode(Navigation(self), &pedPoint);
    } else if (self->autoPedFlags & AUTOPED_FLAG_4000) {
        self->autoPedFlags &= ~AUTOPED_FLAG_4000;
    }
}

// @fn 0x0051E630 eax(ecx)
extern "C" int32_t CAutoPed_IsHiding_0051E630(CAutoPed* self)
{
    CPedAct* act = FindInList_0051D390(self->actController, ACT_HIDE);
    return act && ((CPedActHide*)act)->m_state == 6;
}

// True when the ped's node is in another room than last time, or on the first call; remembers it.
// @fn 0x0051E660 eax(ecx)
extern "C" int32_t CAutoPed_HasChangedNavRoom_0051E660(CAutoPed* self)
{
    void* lastNode = self->lastNavNode;
    if (lastNode) {
        void* node = CAutoPed_GetCurrentNavNode_0051D480(self);
        if (AT(uint8_t, node, 0x1D) == AT(uint8_t, lastNode, 0x1D)) {
            return 0;
        }
    }
    self->lastNavNode = CAutoPed_GetCurrentNavNode_0051D480(self);
    return 1;
}

// @fn 0x0051E690 eax(ecx)
extern "C" int32_t CAutoPed_IsUseActPhase3_0051E690(CAutoPed* self)
{
    return CAutoPed_GetUseAct_0051D3E0(self)->m_state == 3;
}

// @fn 0x0051E6B0 eax(ecx)
extern "C" int32_t CAutoPed_IsBlindMeleePhase3_0051E6B0(CAutoPed* self)
{
    return CAutoPed_GetActBlindMeleeCombat_0051D400(self)->m_state == 3;
}

// @fn 0x0051E6F0 void(ecx,s0)
extern "C" void CAutoPed_SetHideActParam_0051E6F0(CAutoPed* self, float distance)
{
    CPedActHide_Restart_0047D310(CAutoPed_GetActHide_0051D440(self), distance);
}

// The ped this one hit while fighting blindly (see the setter below).
// @fn 0x0051E710 eax(ecx)
extern "C" void* CAutoPed_GetBlindCombatParam_0051E710(CAutoPed* self)
{
    if (self->actState == ACT_BLIND_MELEE_COMBAT) {
        return AT(void*, CAutoPed_GetActBlindMeleeCombat_0051D400(self), 0x4C);
    }
    if (self->actState == ACT_BLIND_GUN_COMBAT) {
        return AT(void*, CAutoPed_GetActBlindGunCombat_0051D420(self), 0x6C);
    }
    return nullptr;
}

// Called on the attacker when the player is hit, with the player.
// @fn 0x0051E740 void(ecx,s0)
extern "C" void CAutoPed_SetBlindCombatParam_0051E740(CAutoPed* self, void* hitPed)
{
    if (self->actState == ACT_BLIND_MELEE_COMBAT) {
        AT(void*, CAutoPed_GetActBlindMeleeCombat_0051D400(self), 0x4C) = hitPed;
    } else if (self->actState == ACT_BLIND_GUN_COMBAT) {
        AT(void*, CAutoPed_GetActBlindGunCombat_0051D420(self), 0x6C) = hitPed;
    }
}

// @fn 0x0051E770 eax(ecx,s0)
extern "C" int32_t CAutoPed_HasActiveAct_0051E770(CAutoPed* self, int32_t type)
{
    return FindInList_0051D390(self->actController, type) != nullptr;
}

// @fn 0x0051E790 void(ecx,s0)
extern "C" void CAutoPed_SetPatrolPath_0051E790(CAutoPed* self, void* path)
{
    CPedActPatrol_SetWaitPoints_007CCEB3(CAutoPed_GetPatrolAct_0051D3D0(self), path);
}

// Left over from an act getter that now always gives 0; does nothing.
// @fn 0x0051E7B0 void(ecx,s0)
extern "C" void Sub_0051E7B0(CAutoPed* self, word_t unused)
{
    (void)unused;
    Sub_0051D430(self);
}

// Moves the ped and finds the navigation node at the new place.
// @fn 0x0051E7D0 void(ecx,s0,s1)
extern "C" void CAutoPed_SetPositionReacquireNode_0051E7D0(CAutoPed* self, const Vec4* position, word_t arg)
{
    CPed_SetPosition_00506AE0(self, position, arg);

    CMobileNavPoint pedPoint = {};
    pedPoint.vtable = (void**)vt_CMobileNavPoint_0065939C;
    pedPoint.type = NAVPOINT_NONE;
    CMobileNavPoint_SetPedAndVelocity_0049D300(&pedPoint, self);

    self->autoPedFlags |= AUTOPED_SUSPENDED;
    ReacquireNavNode(Navigation(self), &pedPoint);
}

// Sets whom the ped goes for (may be none) and works out where that is from here.
// @fn 0x0051EC10 void(ecx,s0)
extern "C" void CAutoPed_SetTarget_0051EC10(CAutoPed* self, CAutoPed* target)
{
    self->target = target;
    CNavPoint* targetPoint = (CNavPoint*)self->targetNavPoint;
    if (target && targetPoint->type == NAVPOINT_NONE) {
        CNavPoint_SetEntity_0049D0F0(targetPoint, target);
    }
    CAutoPed_UpdateTargetNavPoint_0051E450(self);
    if (self->target) {
        CRelativePerception_t* relative = &AT(CRelativePerception_t, self->perception, 0x108);
        relative->target = self->target;
        CRelativePerception_t_ComputeAngles_004A6EA0(relative);
    }
}

// Runs to the target. Returns 0 when the ped is excluded from the grid.
// @fn 0x0051EF60 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartActGoto_0051EF60(CAutoPed* self, CAutoPed* target)
{
    if (self->flags & ENTITY_GRID_EXCLUDED) {
        return 0;
    }
    self->actState = ACT_GOTO;
    CPedMotion_SetArriveDistancesDefault_004269DC(self->motion, 2);
    CPedMotion_SetFollowMode_0049A7B0(self->motion, 2);
    self->motion->m_speed = 0.75f;
    AT(int32_t, self->navigation, 0x2F8) = 1;
    CAutoPed_SetTarget_0051EC10(self, target);
    CPedActController_StartGoto_004748B0(self->actController, self->target);
    return 1;
}

// Takes cover from the target. Returns 0 when the ped is excluded from the grid.
// @fn 0x0051F030 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartActCoverSeek0_0051F030(CAutoPed* self, CAutoPed* target)
{
    if (self->flags & ENTITY_GRID_EXCLUDED) {
        return 0;
    }
    self->actState = ACT_COVER_SEEK;
    CAutoPed_SetTarget_0051EC10(self, target);
    AT(int32_t, self->navigation, 0x2F8) = 1;
    CPedActController_StartCoverSeek_00474770(self->actController, target, 0, 0);
    return 1;
}
