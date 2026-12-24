// How an AI ped fights: once per frame CCombat_t_Update works out where the ped aims from and
// how far the target is, then runs the melee or the shooting half. Both end in "buttons" (fire or
// quick attack, hard attack, block) that the ped's animation code reads. At the end of the file:
// the constructor of the squad formation.
#include <float.h>

#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CFormationController.h"
#include "mh2/classes/CFormationPoint.h"
#include "mh2/classes/CMeleeTraits.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PedCondition_t.h"

enum NavPointType { NAVPOINT_PED = 0, NAVPOINT_NONE = 6 };

// CCombat_t::pendingAction and currentAction
enum MeleeAction { ACTION_NONE = 0, ACTION_QUICK = 1, ACTION_HARD = 2, ACTION_BLOCK = 3 };

// CPedTorsoAnim_t::m_state while attacking (?), and the first of that state's animations that count
static const int32_t TORSO_ATTACK = 0x14;
static const int32_t FIRST_ATTACK_ANIM = 0x17A;

static const int32_t ACT_DEAD = 0x1B;       // CAutoPed::actState
static const int32_t NAV_MODE_3 = 3;        // CNavTactics::mode, meaning unknown
static const int32_t HIT_ENTITY = 8;        // ColResult_t::hitKind
static const uint32_t CLASS_PED = 7;        // the low three bits of classFlags, all set for a ped
static const uint32_t CLASS_PLAYER = 0x20F;
static const int32_t BONE_446 = 0x446;
static const uint32_t LINE_ALL_BUT_40000 = 0xFFFBFFFF;
static const int32_t NUM_FORMATION_SLOTS = 8;

extern "C" {
extern uint8_t vt_CNavPoint_0063E214[];
extern uint8_t vt_CFormationPoint_0065932C[];
extern uint8_t vt_CFormationController_00659334[];

extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_GameState_006D3834;  // 1 while playing (?)
extern CPed* g_Player_00789490;
extern CMeleeTraits g_MeleeTraits_006E7B80[33];
extern float g_LastBurstEnd_006EAEC4;            // when the latest burst of any ped ends, seconds
extern int32_t g_UnloadedWorldResult_00704FF8;   // what a query answers outside the loaded world
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern int16_t g_MaterialTypes_0077E918[];              // material id to material type
extern uint8_t g_MaterialStopsFilteredLine_0066A7F8[];  // per material type
extern uint8_t g_MaterialSeeThrough_0066A840[];         // per material type

float GetGameTimeSeconds_00414DA0();
float RandomFloatInRange_0057DC70(float low, float high);
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);

void Vec3Normalise_0041A840(Vec4* self);
void Vec3_Negate_0060D8C0(Vec4* out, const Vec4* a);
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
float Vec3_Length_0060DA40(const Vec4* v);
Vec4* VectorScale_00430900(Vec4* out, const Vec4* a, float scale);
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
Vec4* Vec3AddAssign_00414C40(Vec4* self, const Vec4* a);

void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);

void MarkIgnoreEntity_004D1040(void* entity);
void PopIgnoreEntity_004D1030();
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
void ColLine_t_Set_00414D40(ColLine_t* self, const Vec4* start, const Vec4* end);
ColLine_t* CopyStruct48_00494630(ColLine_t* self, const ColLine_t* other);
int32_t ColLine_t_HitAll_00434A8C(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                  int32_t boundsOnly, uint8_t filterByMaterial);
int32_t ColLine_t_TestEntities_004D5F80(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                        int32_t boundsOnly);
void ColResult_t_Reset_00414C80(ColResult_t* self);
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);
ColResult_t* CopyStruct54_004945B0(ColResult_t* self, ColResult_t* other);

CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
CWeapon* CCharacter_GetCurrentWeapon_004F6700(CCharacter* self);
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
int32_t CAutoPed_IsBodyPlayingAnim11A_0051D240(CAutoPed* self);
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
Matrix* GetFrameMatrixAt230_007CF630(CCollectable* self);
void CWeapon_SetDirection_00603560(CWeapon* self, const float* direction);
void CAmmoWeapon_CreateMuzzleEffect_006045A0(CAmmoWeapon* self, float distance);

int32_t CPedAnim_t_IsInState0E_007ACDD0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsStandingState_004034F6(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsState9To12_0043E1F0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);

int32_t CPedPerception_t_HasAllAttackFlags_00417DA0(CPedPerception_t* self);
float PedCondition_t_GetNextAttackTime_0046E550(PedCondition_t* self);
void PedCondition_t_StampAttackTime_0046E520(PedCondition_t* self);
uint32_t CMeleeTraits_PickNextAttack_00473D90(CMeleeTraits* self, int32_t lastAction, int32_t noQuick, int32_t noHard,
                                              int32_t a4);
uint32_t CMeleeTraits_PickDefensiveAction_0046E770(CMeleeTraits* self);

void Sub_00476E20(CNavPoint* self, const Vec4* position);

word_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self);
int32_t CCombat_t_HasGun_00496070(CCombat_t* self);
void CCombat_t_ClearActions_00494B00(CCombat_t* self);
int32_t CCombat_t_ShouldBlockTargetAttack_00495EF0(CCombat_t* self);
int32_t CCombat_t_CanMeleeTarget_00496B80(CCombat_t* self);
int32_t CCombat_t_HasReachedWantedCombo_00494AC0(CCombat_t* self);
int32_t CCombat_t_UpdateComboInput_00494FF0(CCombat_t* self);
int32_t CCombat_t_UpdateBlockDecision_004958F0(CCombat_t* self);
int32_t CCombat_t_ClassifyTargetAction_007CF370(CCombat_t* self);
word_t CCombat_t_IsAttackDecisionActive_00494AF0(CCombat_t* self);
int32_t CCombat_t_EvaluateMeleeSituation_00495590(CCombat_t* self);
int32_t CCombat_t_IsTargetInWeaponRange_00495140(CCombat_t* self);
word_t CCombat_t_ClearField1D0_00494FE0(CCombat_t* self);
bool RequestAttackSlot_00494B70(CAutoPed* ped);
void CCombat_t_ApplyAimError_00495BA0(CCombat_t* self);
int32_t CCombat_t_IsClipNearlyEmpty_00494CB0(CCombat_t* self);
void CCombat_t_SetSpreadForDistance_00494E20(CCombat_t* self, float distance);
void CCombat_t_RandomizeFireDuration_00494F60(CCombat_t* self);
void CCombat_t_RandomizeBurstDelay_00494EA0(CCombat_t* self);
int32_t CCombat_t_CanTargetWithWeapon_007CF680(CCombat_t* self);
}
// @abi 0x00414DA0 st0()
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x0057DBB0 eax(s0,s1)
// @abi 0x0041A840 void(ecx)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060DA40 st0(s0)
// @abi 0x00430900 eax(s0,s1,s2)
// @abi 0x004308D0 eax(s0,s1,s2)
// @abi 0x00415CA0 eax(s0,s1,s2)
// @abi 0x00414C40 eax(ecx,s0)
// @abi 0x005C0880 void(ecx)
// @abi 0x0044FB40 eax(ecx)
// @abi 0x004D1040 void(s0)
// @abi 0x004D1030 void()
// @abi 0x00414A60 eax(ecx)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x00414D40 void(ecx,s0,s1)
// @abi 0x00494630 eax(ecx,s0)
// @abi 0x00434A8C eax(ecx,s0,s1,s2,s3,s4:b)
// @abi 0x004D5F80 eax(ecx,s0,s1,s2,s3)
// @abi 0x00414C80 void(ecx)
// @abi 0x004DEBD0 ax(ecx)
// @abi 0x004945B0 eax(ecx,s0)
// @abi 0x00421A6F eax(ecx)
// @abi 0x004F6700 eax(ecx)
// @abi 0x004F7E00 eax(ecx,s0)
// @abi 0x0051D240 eax(ecx)
// @abi 0x00526AA0 eax(ecx)
// @abi 0x007CF630 eax(ecx)
// @abi 0x00603560 void(ecx,s0)
// @abi 0x006045A0 void(ecx,s0)
// @abi 0x007ACDD0 eax(ecx)
// @abi 0x004034F6 eax(ecx)
// @abi 0x0043E1F0 eax(ecx)
// @abi 0x00420320 eax(ecx)
// @abi 0x00417DA0 eax(ecx)
// @abi 0x0046E550 st0(ecx)
// @abi 0x0046E520 void(ecx)
// @abi 0x00473D90 eax(ecx,s0,s1,s2,s3)
// @abi 0x0046E770 eax(ecx)
// @abi 0x00476E20 void(ecx,s0)
// @abi 0x00496050 eax(ecx)
// @abi 0x00496070 eax(ecx)
// @abi 0x00494B00 void(ecx)
// @abi 0x00495EF0 eax(ecx)
// @abi 0x00496B80 eax(ecx)
// @abi 0x00494AC0 eax(ecx)
// @abi 0x00494FF0 eax(ecx)
// @abi 0x004958F0 eax(ecx)
// @abi 0x007CF370 eax(ecx)
// @abi 0x00494AF0 eax(ecx)
// @abi 0x00495590 eax(ecx)
// @abi 0x00495140 eax(ecx)
// @abi 0x00494FE0 eax(ecx)
// @abi 0x00494B70 al(s0)
// @abi 0x00495BA0 void(ecx)
// @abi 0x00494CB0 eax(ecx)
// @abi 0x00494E20 void(ecx,s0)
// @abi 0x00494F60 void(ecx)
// @abi 0x00494EA0 void(ecx)
// @abi 0x007CF680 eax(ecx)

// ---- Parts of the objects, and helpers the original has inlined ----

// The game clock in seconds.
static float TimeSeconds()
{
    return (float)(g_GameTimeMs_006ECE6C / 1000.0);
}

static CAutoPed* PedOf(CCombat_t* self) { return (CAutoPed*)self->ped; }
static CPedPerception_t* PerceptionOf(CAutoPed* ped) { return (CPedPerception_t*)ped->perception; }
static PedCondition_t* ConditionOf(CAutoPed* ped) { return (PedCondition_t*)ped->aiTimers; }
static int32_t NavMode(CAutoPed* ped) { return ((CNavTactics*)ped->navigation)->mode; }
static CMeleeTraits* TraitsOf(CAutoPed* ped) { return &g_MeleeTraits_006E7B80[ConditionOf(ped)->meleeTraitIndex]; }

// The rows of an entity's own matrix.
static uint8_t* EntityFrame(CEntity* entity) { return *(uint8_t**)entity->clump; }
static Vec4* EntityRight(CEntity* entity) { return &AT(Vec4, EntityFrame(entity), 0x40); }
static Vec4* EntityForward(CEntity* entity) { return &AT(Vec4, EntityFrame(entity), 0x60); }
static Vec4* EntityPosition(CEntity* entity) { return &AT(Vec4, EntityFrame(entity), 0x70); }

// What the ped fights, the target the line of fire was last tested for, and the copy the ped's
// other parts look at.
static CNavPoint* Target(CCombat_t* self) { return &AT(CNavPoint, self, 0x00); }
static CNavPoint* TestedTarget(CCombat_t* self) { return &AT(CNavPoint, self, 0x1C); }
static CNavPoint* ShownTarget(CCombat_t* self) { return &AT(CNavPoint, self, 0x40); }
static Vec4* PointPosition(CNavPoint* point) { return point ? &AT(Vec4, &point->m_pos, 0) : nullptr; }

static Vec4* AimOrigin(CCombat_t* self) { return &AT(Vec4, self, 0x74); }
static Vec4* ToTarget(CCombat_t* self) { return &AT(Vec4, self, 0x84); }

// Whether something is in the line of fire, and the first such thing.
static int32_t& LineBlocked(CCombat_t* self) { return AT(int32_t, self, 0x98); }
static ColResult_t* LineHit(CCombat_t* self) { return &AT(ColResult_t, self, 0x168); }

static bool HoldsScopedWeapon(CCombat_t* self)
{
    return CCollectable_IsScopedWeapon_00526AA0(CCharacter_GetCurrentInventoryItem_00421A6F(PedOf(self))) != 0;
}

static bool HitPed(const ColResult_t* hit)
{
    return hit->hitKind == HIT_ENTITY && (hit->entity->classFlags & CLASS_PED) == CLASS_PED;
}

// The torso is in its attack state with one of the later animations (ids from 17A).
static bool IsAttackAnimPlaying(CAutoPed* ped)
{
    const CPedTorsoAnim_t* torso = ped->m_pTorsoAnim;
    return torso->m_state == TORSO_ATTACK && torso->stateAnim[TORSO_ATTACK] >= FIRST_ATTACK_ANIM;
}

// The numbers at 5C-6C, purpose unknown, always cleared together.
static void ClearShownExtras(CCombat_t* self)
{
    AT(float, self, 0x68) = 0.0f;
    AT(float, self, 0x64) = 0.0f;
    AT(float, self, 0x60) = 0.0f;
    AT(float, self, 0x5C) = 0.0f;
    AT(float, self, 0x6C) = 0.0f;
}

static void ClearShownTarget(CCombat_t* self)
{
    ShownTarget(self)->type = NAVPOINT_NONE;
    ShownTarget(self)->reference = nullptr;
    ClearShownExtras(self);
}

// ---- Aiming ----

// Moves the point the ped aims from along one of its axes.
static void MoveAimOrigin(CCombat_t* self, const Vec4* axis, float distance)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, axis, distance);
    Vec3_Add_0060D800(AimOrigin(self), AimOrigin(self), &offset);
}

// Where the ped aims from: just off the muzzle for a scoped weapon; otherwise 1.83 m up and to the
// side the ped leans to while it fires from cover (?); in both cases 0.2 m further ahead. A target seen in one of three
// special body states is aimed at where it stands, and dropped when it is within a metre.
// @fn 0x00496290 void(ecx)
extern "C" void CCombat_t_UpdateAimOrigin_00496290(CCombat_t* self)
{
    Vec4* origin = AimOrigin(self);
    *origin = *EntityPosition(PedOf(self));

    if (HoldsScopedWeapon(self)) {
        CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(PedOf(self));
        Frame_t* frame = AT(Frame_t*, item, 0x230);
        Vec4* muzzle = nullptr;  // the rows of the frame's world matrix
        if (frame) {
            if (frame->root->dirty) {
                Frame_t_UpdateIfDirty_005C0880(frame);
            }
            muzzle = &AT(Vec4, &frame->world, 0);
        }

        Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
        if (!(self->targetDistance < 7.0f) && self->hasTarget) {
            item = CCharacter_GetCurrentInventoryItem_00421A6F(PedOf(self));
            back = AT(Vec4, AT(CWeapon*, item, 0x204)->direction, 0);
            Vec3Normalise_0041A840(&back);
            Vec3_Negate_0060D8C0(&back, &back);
        } else {
            Vec3_Negate_0060D8C0(&back, muzzle);
        }
        Vec4 behindMuzzle = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&behindMuzzle, &muzzle[3], &back);
        *origin = behindMuzzle;
    } else {
        CAutoPed* ped = PedOf(self);
        int32_t state = ped->m_pBodyAnim->currentState;
        if (state >= 0x31 && state <= 0x37) {
            if (PerceptionOf(ped)->bodyFlags & 0x10) {
                MoveAimOrigin(self, EntityRight(ped), -0.23f);
                origin->y -= 0.6f;
            } else if (state < 0x32 || state > 0x35) {
                MoveAimOrigin(self, EntityRight(ped), -0.2f);
            } else if (ped->pedFlags & 0x10000) {
                Vec4 offset;
                Vec3AddAssign_00414C40(origin, VectorScale_00430900(&offset, EntityRight(ped), 0.23f));
            } else if (ped->pedFlags & 0x20000) {
                Vec4 offset;
                Vec3AddAssign_00414C40(origin, VectorScale_00430900(&offset, EntityRight(ped), -0.23f));
            }
        } else if (!CCombat_t_HasMeleeWeapon_00496050(self)) {
            MoveAimOrigin(self, EntityRight(ped), -0.05f);
        }
    }

    MoveAimOrigin(self, EntityForward(PedOf(self)), 0.2f);

    if (self->hasTarget && CCombat_t_HasGun_00496070(self) && Target(self)->type == NAVPOINT_PED) {
        CAutoPed* target = (CAutoPed*)Target(self)->reference;
        int32_t state = target->m_pBodyAnim->currentState;
        if (state == 0x0E || state == 0x2D || state == 0x2E) {
            if (self->targetDistance > 1.0f) {
                // Bug in the original: the target keeps the address of this local as its reference.
                Vec4 position = *EntityPosition(target);
                Sub_00476E20(Target(self), &position);
            } else {
                self->hasTarget = 0;
            }
        }
    }

    if (!HoldsScopedWeapon(self)) {
        origin->y += 1.83f;
    }
}

// Tests whether something is between the ped and its target, and returns 1 if so. The answer is
// kept for the frame and, while the target stays the same, for 1.5 seconds (up to 2 more when the
// line was clear).
// @fn 0x0041E223 eax(ecx)
extern "C" int32_t CCombat_t_UpdateLineOfFire_0041E223(CCombat_t* self)
{
    if (self->lineOfFireChecked) {
        return LineBlocked(self);
    }
    self->lineOfFireChecked = 1;

    float& nextTest = AT(float, self, 0x38);
    CNavPoint* target = Target(self);
    CNavPoint* tested = TestedTarget(self);
    if (tested->reference == target->reference) {
        if (TimeSeconds() < nextTest) {
            return LineBlocked(self);
        }
        if (!LineBlocked(self)) {
            float extra = RandomFloatInRange_0057DC70(0.0f, 2.0f);
            nextTest = (float)(GetGameTimeSeconds_00414DA0() + 1.5 + extra);
        } else {
            nextTest = (float)(GetGameTimeSeconds_00414DA0() + 1.5);
        }
    } else {
        tested->m_pos = target->m_pos;
        tested->type = target->type;
        tested->reference = target->reference;
        nextTest = (float)(TimeSeconds() + 1.5);
    }

    CAutoPed* ped = PedOf(self);
    MarkIgnoreEntity_004D1040(ped);
    if (target->type == NAVPOINT_PED) {
        MarkIgnoreEntity_004D1040(target->reference);
    }
    if (!(PedOf(self)->pedFlags & 0x10)) {
        MarkIgnoreEntity_004D1040(g_Player_00789490);
    }

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, AimOrigin(self), PointPosition(target));
    if (line.LengthSquared == 0.0f) {
        ColResult_t_Reset_00414C80(LineHit(self));
        LineBlocked(self) = 0;
        PopIgnoreEntity_004D1030();
        return 0;
    }
    ColResult_t_Reset_00414C80(LineHit(self));
    LineBlocked(self) = 0;

    int32_t unloadedWorldResult = g_UnloadedWorldResult_00704FF8 != 0;
    g_UnloadedWorldResult_00704FF8 = 1;
    if (PedOf(self)->classFlags == CLASS_PLAYER) {
        // The player's line runs from the target to the player.
        ColLine_t reversed;
        ColLine_t_ColLine_t_00414A60(&reversed);
        ColLine_t_Set_00414D40(&reversed, &AT(Vec4, &line.End, 0), &AT(Vec4, &line.Start, 0));
        CopyStruct48_00494630(&line, &reversed);
    }
    int32_t testShapes = CCombat_t_HasMeleeWeapon_00496050(self) ? 0 : 1;
    ColLine_t_HitAll_00434A8C(&line, 0x47000, 1, testShapes, 0, 0);
    g_UnloadedWorldResult_00704FF8 = unloadedWorldResult;

    int32_t& blockedByOther = AT(int32_t, self, 0x1F8);  // by the world, a thing, or a ped with perception flag 0x40
    blockedByOther = 0;
    for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
        ColResult_t* hit = g_QueryResults_00705268[i];
        if (hit->hitKind == HIT_ENTITY && (AT(uint8_t, hit->entity->typeData, 0xB0) & 0x10)) {
            continue;
        }
        int32_t material = g_MaterialTypes_0077E918[(int16_t)ColResult_t_GetMaterial_004DEBD0(hit)];
        if (!g_MaterialStopsFilteredLine_0066A7F8[material] && g_MaterialSeeThrough_0066A840[material]) {
            continue;
        }

        hit = g_QueryResults_00705268[i];
        bool isPed = HitPed(hit);
        CAutoPed* hitPed = isPed ? (CAutoPed*)hit->entity : nullptr;
        if (isPed && ((PerceptionOf(hitPed)->bodyFlags & 0x10) || hitPed->actState == ACT_DEAD)) {
            continue;
        }
        if (!isPed || (PerceptionOf(hitPed)->bodyFlags & 0x40)) {
            blockedByOther = 1;
        }
        if (!LineHit(self)->hitShape) {
            CopyStruct54_004945B0(LineHit(self), g_QueryResults_00705268[i]);
            LineBlocked(self) = 1;
        }
    }

    int32_t blocked = LineBlocked(self);
    PopIgnoreEntity_004D1030();
    return blocked;
}

// ---- Shooting ----

// Puts the next shot off, by 0.15 or by 0.4 to 0.9 seconds.
static void DelayNextShot(CCombat_t* self)
{
    if (RandomIntInRange_0057DBB0(0, 2) == 1) {
        self->nextFireTime = 0.15f;
    } else {
        self->nextFireTime = RandomFloatInRange_0057DC70(0.4f, 0.9f);
    }
    self->nextFireTime = (float)((double)GetGameTimeSeconds_00414DA0() + self->nextFireTime);
}

// Whether to pull the trigger now: the target may be shot at, the reaction time and the pause
// between bursts are over, the ped faces the target and nothing is in between.
// @fn 0x00496D70 eax(ecx)
extern "C" int32_t CCombat_t_CanFireAtTarget_00496D70(CCombat_t* self)
{
    if (!self->hasTarget || g_GameState_006D3834 != 1) {
        return 0;
    }
    CAutoPed* ped = PedOf(self);
    if (CAutoPed* enemy = ped->target) {
        const CPedBodyAnim_t* body = enemy->m_pBodyAnim;
        if (body->currentState == 0x30 && body->animIds[0x30] >= 0x6CB && body->animIds[0x30] < 0x79E) {
            return 0;
        }
        if (enemy->pedFlags & 0x80000) {
            return 0;
        }
    }
    if (!AT(int32_t, self, 0x13C)) {
        return 0;
    }
    if (TimeSeconds() < (double)ped->lastHitTime + self->reactionDelay) {
        return 0;
    }
    self->reactionDelay = RandomFloatInRange_0057DC70(0.5f, 0.9f);

    // With the target this close and the gun not ready the ped strikes with it instead (?).
    int32_t& closeAttack = AT(int32_t, self, 0x1F0);
    if (self->targetDistance < 1.1f
        && (self->needsReload || (PerceptionOf(PedOf(self))->bodyFlags & 0x8000000))
        && Target(self)->type == NAVPOINT_PED) {
        closeAttack = 1;
        self->needsReload = 0;
        return 1;
    }
    closeAttack = 0;

    const CPedBodyAnim_t* body = PedOf(self)->m_pBodyAnim;
    if (body->currentState == 0x31 || body->requestedState == 0x31 || body->requestedState == 0x32
        || body->requestedState == 0x33) {
        CCombat_t_ClearActions_00494B00(self);
        return 0;
    }
    if (self->targetDistance > 72.0f) {
        return 0;
    }

    // While the target hardly moves, peds take turns: not until the latest burst is over.
    Vec4 moved;
    Vec3Sub_00415CA0(&moved, PointPosition(Target(self)), PointPosition(ShownTarget(self)));
    if (Vec3_Length_0060DA40(&moved) < 0.52f) {
        float now = GetGameTimeSeconds_00414DA0();
        if (now < (double)g_LastBurstEnd_006EAEC4 + 0.1f
            && (double)self->fireDuration + self->fireStartTime + 1.5 > now) {
            return 0;
        }
    }
    double nextBurst = (double)self->fireDuration + self->fireStartTime + self->burstDelay;
    if (GetGameTimeSeconds_00414DA0() < nextBurst) {
        return 0;
    }

    ped = PedOf(self);
    int32_t act = ped->actState;
    if (AT(CNavPoint, ped->targetNavPoint, 0).type != NAVPOINT_PED && !AT(int32_t, self, 0x140)
        && act != 0x12 && act != 0x13 && act != 0x14) {
        DelayNextShot(self);
        return 0;
    }
    if (ped->target) {
        uint32_t enemyFlags = PerceptionOf(ped->target)->bodyFlags;
        if ((enemyFlags & 0x80000000) || (enemyFlags & 0x400000)) {
            return 0;
        }
    }
    if (self->needsReload) {
        return 0;
    }

    // The ped, or its bone 446 when entity flag 1 or 0x10 is set, must face the target within about 50 degrees.
    Vec4 direction = {ToTarget(self)->x, 0.0f, ToTarget(self)->z, ToTarget(self)->w};
    Vec3Normalise_0041A840(&direction);
    Vec4* facing;  // the rows of a matrix
    if (PedOf(self)->flags & 0x11) {
        Frame_t* bone = CPed_GetBoneNode_004F7E00(PedOf(self), BONE_446);
        facing = &AT(Vec4, GetSyncedMatrix_0044FB40(bone), 0);
    } else {
        facing = EntityRight(PedOf(self));
        Vec3_Negate_0060D8C0(&direction, &direction);
    }
    if (-Vec3_Dot_0060D8E0(&facing[2], &direction) < 0.64f) {
        return 0;
    }

    if (!self->lineOfFireChecked) {
        CCombat_t_UpdateLineOfFire_0041E223(self);
    }
    // Something other than a ped, not right in front of the gun, does not keep the ped from firing.
    const ColResult_t* hit = LineHit(self);
    if (hit->hitShape && (AT(int32_t, self, 0x164) || AT(int32_t, self, 0x140)) && hit->distance > 2.25f
        && !HitPed(hit)) {
        LineBlocked(self) = 0;
        self->nextFireTime = 0.0f;
    }
    if (LineBlocked(self)) {
        DelayNextShot(self);
        return 0;
    }
    double nextFire = self->nextFireTime;
    if (GetGameTimeSeconds_00414DA0() < nextFire) {
        return 0;
    }
    return 1;
}

// ---- Melee ----

static void StartAction(CCombat_t* self, int32_t action)
{
    CCombat_t_ClearActions_00494B00(self);
    self->pendingAction = ACTION_NONE;
    self->currentAction = action;
}

// Starts the action chosen by CCombat_t_UpdateMelee and carries on with the one under way.
// decisionActive (F8) stays set as long as the action lasts.
// @fn 0x00497190 void(ecx)
extern "C" void CCombat_t_UpdateMeleeAction_00497190(CCombat_t* self)
{
    CAutoPed* ped = PedOf(self);
    const CMeleeTraits* traits = TraitsOf(ped);
    int32_t pending = self->pendingAction;
    if (pending == ACTION_NONE && self->currentAction == ACTION_NONE) {
        self->decisionActive = 0;
        return;
    }

    self->decisionActive = 1;
    if (pending != ACTION_BLOCK && (PerceptionOf(ped)->bodyFlags & 0x10000) && !IsAttackAnimPlaying(ped)) {
        return;
    }

    switch (pending) {
    case ACTION_NONE:
        break;
    case ACTION_QUICK:
        if (!CCombat_t_CanMeleeTarget_00496B80(self)) {
            self->decisionActive = 0;
            return;
        }
        StartAction(self, ACTION_QUICK);
        self->fireStartTime = GetGameTimeSeconds_00414DA0();
        self->fireDuration = 0.25f;
        CCombat_t_UpdateComboInput_00494FF0(self);
        return;
    case ACTION_HARD:
        if (!CCombat_t_CanMeleeTarget_00496B80(self)) {
            self->decisionActive = 0;
            return;
        }
        StartAction(self, ACTION_HARD);
        self->hardStartTime = GetGameTimeSeconds_00414DA0();
        self->hardDuration = 0.25f;
        CCombat_t_UpdateComboInput_00494FF0(self);
        return;
    case ACTION_BLOCK:
        if (!CCombat_t_ShouldBlockTargetAttack_00495EF0(self)) {
            self->decisionActive = 0;
            return;
        }
        StartAction(self, ACTION_BLOCK);
        AT(float, self, 0xD0) = GetGameTimeSeconds_00414DA0();
        AT(float, self, 0xDC) = 0.0f;
        AT(float, self, 0xE0) = traits->rangeParams[4];
        return;
    default:
        return;
    }

    switch (self->currentAction) {
    case ACTION_QUICK:
        if (!CCombat_t_HasReachedWantedCombo_00494AC0(self) && CCombat_t_CanMeleeTarget_00496B80(self)
            && (Target(self)->type != NAVPOINT_PED
                || !CPedAnim_t_IsInState0E_007ACDD0(((CAutoPed*)Target(self)->reference)->m_pBodyAnim))
            && CCombat_t_UpdateComboInput_00494FF0(self)) {
            return;
        }
        CCombat_t_ClearActions_00494B00(self);
        self->nextQuickTime = (float)((double)TimeSeconds() + traits->rangeParams[2]);
        self->decisionActive = 0;
        return;
    case ACTION_HARD:
        if (!CCombat_t_HasReachedWantedCombo_00494AC0(self) && CCombat_t_CanMeleeTarget_00496B80(self)
            && CCombat_t_UpdateComboInput_00494FF0(self)) {
            return;
        }
        CCombat_t_ClearActions_00494B00(self);
        self->nextHardTime = (float)((double)TimeSeconds() + traits->rangeParams[3]);
        self->decisionActive = 0;
        return;
    case ACTION_BLOCK:
        if (TimeSeconds() > (double)AT(float, self, 0xE0) + AT(float, self, 0xD0)) {
            CCombat_t_ClearActions_00494B00(self);
        }
        if (CPedPerception_t_HasAllAttackFlags_00417DA0(PerceptionOf(PedOf(self)->target))) {
            self->decisionActive = 0;
        }
        return;
    }
}

// Turns the start times and durations into the buttons held down in this frame.
static void UpdateButtons(CCombat_t* self)
{
    if (TimeSeconds() < (double)self->fireDuration + self->fireStartTime) {
        self->fireOrQuickAttack = 1;
        self->hardAttack = 0;
    } else {
        self->fireOrQuickAttack = 0;
    }
    if (TimeSeconds() < (double)self->hardDuration + self->hardStartTime) {
        self->hardAttack = 1;
        self->fireOrQuickAttack = 0;
    } else {
        self->hardAttack = 0;
    }
    AT(int32_t, self, 0xB4) = TimeSeconds() < (double)AT(float, self, 0xDC) + AT(float, self, 0xCC);
    AT(int32_t, self, 0xBC) = 0;
    if (!CCombat_t_UpdateBlockDecision_004958F0(self)) {
        AT(int32_t, self, 0xB8) = TimeSeconds() < (double)AT(float, self, 0xE0) + AT(float, self, 0xD0);
    }
}

// Whether to think again although no action is under way: in navigation mode 3, with relative flag
// 0x10000, when the target does something new, or when the time for the next attack has come.
static bool ShouldDecide(CCombat_t* self, int32_t situation, int32_t targetAction)
{
    CAutoPed* ped = PedOf(self);
    if (NavMode(ped) == NAV_MODE_3 || (PerceptionOf(ped)->targetInfo.flags2 & 0x10000)) {
        return true;
    }
    if (targetAction != self->lastTargetAction && targetAction != 0) {
        return true;
    }
    if (situation == 10) {
        return true;
    }
    float nextAttack = PedCondition_t_GetNextAttackTime_0046E550(ConditionOf(ped));
    if (nextAttack < GetGameTimeSeconds_00414DA0()) {
        return true;
    }
    return targetAction == 3 && (situation == 5 || situation == 6);
}

// Chooses the next action from the situation, what the target does and the ped's melee traits.
static void DecideAction(CCombat_t* self, CMeleeTraits* traits, int32_t situation, int32_t targetAction)
{
    AT(int32_t, self, 0x104) = situation;
    self->lastTargetAction = targetAction;
    AT(int32_t, self, 0x108) = situation;

    int32_t inRange = CCombat_t_IsTargetInWeaponRange_00495140(self);
    int32_t noQuick = 1;
    if (NavMode(PedOf(self)) == NAV_MODE_3 || situation == 10 || situation == 9 || situation == 8) {
        noQuick = 0;
    } else if (inRange) {
        double nextQuick = self->nextQuickTime;
        if (GetGameTimeSeconds_00414DA0() > nextQuick) {
            noQuick = 0;
        }
    }
    float now = TimeSeconds();
    int32_t noHard = now < self->nextHardTime || !inRange;
    // The function called here always returns 0, so the last argument is always 1.
    int32_t noThird = AT(float, self, 0xF4) > now || !CCombat_t_ClearField1D0_00494FE0(self);

    // Navigation mode 3, or the target faces the ped within 45 degrees (?): strike at once.
    CAutoPed* ped = PedOf(self);
    const CPedPerception_t* perception = PerceptionOf(ped);
    bool strikeNow = false;
    if ((NavMode(ped) == NAV_MODE_3
         || ((perception->targetInfo.flags & 0x10000) && (perception->bodyFlags & 0x200)
             && __builtin_fabsf(perception->targetInfo.angleFromTarget) < 45.0f))
        && inRange && !noQuick && !noHard) {
        strikeNow = true;
        self->pendingAction = ACTION_QUICK;
    } else {
        self->pendingAction = (int32_t)CMeleeTraits_PickNextAttack_00473D90(traits, situation, noQuick, noHard, noThird);
    }
    if (situation == 9 || situation == 8 || situation == 7) {
        AT(int32_t, self, 0x104) = situation;
        AT(int32_t, self, 0x108) = situation;
    }

    self->currentAction = ACTION_NONE;
    if (self->pendingAction == ACTION_QUICK || self->pendingAction == ACTION_HARD) {
        if (!RequestAttackSlot_00494B70(PedOf(self)) || g_GameState_006D3834 != 1) {
            self->pendingAction = ACTION_NONE;
        }
    }
    switch (self->pendingAction) {
    case ACTION_NONE:
        PedCondition_t_StampAttackTime_0046E520(ConditionOf(PedOf(self)));
        break;
    case ACTION_QUICK:
        self->wantedCombo = strikeNow ? 1 : (int32_t)CMeleeTraits_PickDefensiveAction_0046E770(traits);
        break;
    case ACTION_HARD:
        self->wantedCombo = 2;
        break;
    }
}

// The melee half of the update.
// @fn 0x00497470 void(ecx)
extern "C" void CCombat_t_UpdateMelee_00497470(CCombat_t* self)
{
    ShownTarget(self)->m_pos = Target(self)->m_pos;
    ShownTarget(self)->type = Target(self)->type;
    ShownTarget(self)->reference = Target(self)->reference;
    ClearShownExtras(self);

    CAutoPed* enemy = PedOf(self)->target;
    if (!enemy) {
        return;
    }
    if (enemy->m_pBodyAnim->currentState == 0x27) {
        CCombat_t_ClearActions_00494B00(self);
        self->currentAction = ACTION_NONE;
        self->decisionActive = 1;
        self->fireOrQuickAttack = 0;
        self->hardAttack = 0;
    }

    // Perception flag 0x10000 has just come on: give up the action unless such an attack is playing.
    const CPedPerception_t* perception = PerceptionOf(PedOf(self));
    if ((perception->bodyFlags & 0x10000) && !(perception->previousBodyFlags & 0x10000)) {
        if (!IsAttackAnimPlaying(PedOf(self))) {
            CCombat_t_ClearActions_00494B00(self);
            self->decisionActive = 0;
        }
        if (IsAttackAnimPlaying(PedOf(self)) && CCombat_t_ClassifyTargetAction_007CF370(self) == 3) {
            CCombat_t_ClearActions_00494B00(self);
            self->decisionActive = 0;
        }
    }

    bool act = true;
    if (!CCombat_t_IsAttackDecisionActive_00494AF0(self)) {
        int32_t situation = CCombat_t_EvaluateMeleeSituation_00495590(self);
        int32_t targetAction = CCombat_t_ClassifyTargetAction_007CF370(self);
        CMeleeTraits* traits = TraitsOf(PedOf(self));
        act = ShouldDecide(self, situation, targetAction);
        if (act) {
            DecideAction(self, traits, situation, targetAction);
        }
    }
    if (act) {
        CCombat_t_UpdateMeleeAction_00497190(self);
    }
    UpdateButtons(self);
}

// Body states in which a scoped weapon counts as drawn.
static bool IsWeaponDrawnState(int32_t state)
{
    switch (state) {
    case 0x00:
    case 0x01:
    case 0x09:
    case 0x0A:
    case 0x0B:
    case 0x0C:
    case 0x1B:
    case 0x1C:
    case 0x32:
    case 0x33:
    case 0x46:
        return true;
    }
    return false;
}

// The shooting half of the update: aims, starts a burst when it is time to and ends it when it has
// lasted long enough. gunObstructed (1E4) tells that something is right in front of the gun.
// @fn 0x00497810 void(ecx)
extern "C" void CCombat_t_UpdateShooting_00497810(CCombat_t* self)
{
    int32_t& gunObstructed = AT(int32_t, self, 0x1E4);

    CCombat_t_ApplyAimError_00495BA0(self);

    uint32_t gunFlags = AT(uint32_t, self->gunPerception, 0x24);
    if (gunFlags & 0x80) {
        self->needsReload = 0;
    } else if ((gunFlags & 0x40) || CCombat_t_IsClipNearlyEmpty_00494CB0(self)) {
        self->needsReload = 1;
    }

    if (HoldsScopedWeapon(self)) {
        CAutoPed* ped = PedOf(self);
        self->weaponDrawn = IsWeaponDrawnState(ped->m_pBodyAnim->currentState) ? 1 : 0;
        float distance = self->targetDistance;
        CAmmoWeapon_CreateMuzzleEffect_006045A0((CAmmoWeapon*)CCharacter_GetCurrentWeapon_004F6700(ped), distance);
    }

    // Hold fire when anything is within 1.5 m ahead.
    Vec4 ahead = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&ahead, EntityForward(PedOf(self)), 1.5f);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, AimOrigin(self), &ahead);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, AimOrigin(self), &end);
    if ((PedOf(self)->flags & 0x11) && !self->fireOrQuickAttack
        && ColLine_t_TestEntities_004D5F80(&line, LINE_ALL_BUT_40000, 1, 1, 0) && !HoldsScopedWeapon(self)) {
        gunObstructed = 1;
        self->fireOrQuickAttack = 0;
        return;
    }

    if (CCombat_t_CanFireAtTarget_00496D70(self)) {
        gunObstructed = 0;
        CCombat_t_SetSpreadForDistance_00494E20(self, self->targetDistance);
        self->fireOrQuickAttack = 1;
        self->fireStartTime = TimeSeconds();
        CCombat_t_RandomizeFireDuration_00494F60(self);
        CCombat_t_RandomizeBurstDelay_00494EA0(self);
        g_LastBurstEnd_006EAEC4 = (float)((double)TimeSeconds() + self->fireDuration);
        return;
    }

    if (!AT(int32_t, self, 0x13C)) {
        self->fireOrQuickAttack = 0;
    }
    if (!self->lineOfFireChecked) {
        ColResult_t_Reset_00414C80(LineHit(self));
    }
    const ColResult_t* hit = LineHit(self);
    if (!self->fireOrQuickAttack && hit->hitShape && !HoldsScopedWeapon(self)
        && (hit->distance < 2.25f || HitPed(hit))) {
        gunObstructed = 1;
    } else {
        gunObstructed = 0;
    }
    if (TimeSeconds() > (double)self->fireDuration + self->fireStartTime) {
        self->fireOrQuickAttack = 0;
    }
}

// ---- The update ----

// @fn 0x00497AF0 void(ecx)
extern "C" void CCombat_t_Update_00497AF0(CCombat_t* self)
{
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(PedOf(self));
    if (!item || !AT(CWeapon*, item, 0x204)) {
        return;
    }
    CCombat_t_UpdateAimOrigin_00496290(self);

    if (self->hasTarget && !(PedOf(self)->autoPedFlags & 0x400)) {
        CNavPoint* target = Target(self);
        Vec4 difference;
        *ToTarget(self) = *Vec3Sub_00415CA0(&difference, PointPosition(target), AimOrigin(self));
        self->previousDistance = self->targetDistance;
        self->targetDistance = Vec3_Length_0060DA40(ToTarget(self));
        Vec4 flat = {ToTarget(self)->x, 0.0f, ToTarget(self)->z, ToTarget(self)->w};
        self->targetDistanceFlat = Vec3_Length_0060DA40(&flat);
        if (self->targetDistance > 0.0f) {
            Vec3Normalise_0041A840(ToTarget(self));
        }

        if (CAutoPed_IsBodyPlayingAnim11A_0051D240(PedOf(self))) {
            return;
        }
        if (target->type == NAVPOINT_PED) {
            // A dead hunter is no longer a target; the player is kept.
            CAutoPed* targetPed = (CAutoPed*)target->reference;
            if (targetPed->actState == ACT_DEAD && (targetPed->classFlags & CLASS_PLAYER) != CLASS_PLAYER) {
                target->type = NAVPOINT_NONE;
                target->reference = nullptr;
            }
        }
        if (target->type == NAVPOINT_NONE || !CCombat_t_CanTargetWithWeapon_007CF680(self)) {
            ClearShownTarget(self);
        } else if (CCombat_t_HasMeleeWeapon_00496050(self)) {
            CCombat_t_UpdateMelee_00497470(self);
        } else if (CCombat_t_HasGun_00496070(self)) {
            CCombat_t_UpdateShooting_00497810(self);
        }
        self->lineOfFireChecked = 0;
        return;
    }

    // No target: only keep the weapon in order.
    if (HoldsScopedWeapon(self)) {
        // Points the weapon along the muzzle.
        Matrix* muzzle = GetFrameMatrixAt230_007CF630(CCharacter_GetCurrentInventoryItem_00421A6F(PedOf(self)));
        CWeapon_SetDirection_00603560(CCharacter_GetCurrentWeapon_004F6700(PedOf(self)), (const float*)muzzle);
        CAutoPed* ped = PedOf(self);
        CPedBodyAnim_t* body = ped->m_pBodyAnim;
        if (CPedBodyAnim_t_IsStandingState_004034F6(body) || CPedBodyAnim_t_IsState9To12_0043E1F0(body)) {
            self->weaponDrawn = 1;
        } else {
            self->weaponDrawn = 0;
        }
        CAmmoWeapon_CreateMuzzleEffect_006045A0((CAmmoWeapon*)CCharacter_GetCurrentWeapon_004F6700(ped), 0.0f);
    } else if (CCombat_t_HasGun_00496070(self) && (PedOf(self)->flags & 0x11) && !self->fireOrQuickAttack
               && CPedBodyAnim_t_IsMoving_00420320(PedOf(self)->m_pBodyAnim)) {
        Vec4 ahead;
        Vec4 end;
        VectorAdd_004308D0(&end, AimOrigin(self), VectorScale_00430900(&ahead, EntityForward(PedOf(self)), 1.5f));
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, AimOrigin(self), &end);
        int32_t obstructed = ColLine_t_TestEntities_004D5F80(&line, LINE_ALL_BUT_40000, 1, 1, 1);
        self->fireOrQuickAttack = 0;
        AT(int32_t, self, 0x1E4) = obstructed ? 1 : 0;
    }
    ClearShownTarget(self);
    CCombat_t_ClearActions_00494B00(self);
    self->hasTarget = 0;
    self->lineOfFireChecked = 0;
}

// ---- Squad formations ----

static void InitNavPoint(CNavPoint* point)
{
    point->vtable = (void**)vt_CNavPoint_0063E214;
    point->m_pos = {0.0f, 0.0f, 0.0f};
    point->posW = 0.0f;
    point->type = NAVPOINT_NONE;
    point->reference = nullptr;
}

// @fn 0x004981D0 eax(ecx)
extern "C" CFormationController* CFormationController_CFormationController_004981D0(CFormationController* self)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};

    self->vtable = (void**)vt_CFormationController_00659334;
    InitNavPoint(&self->point4);
    InitNavPoint(&self->point20);
    for (int32_t i = 0; i < 18; i++) {
        (&AT(Vec4, self, 0x3C))[i] = zero;
    }
    for (int32_t i = 0; i < NUM_FORMATION_SLOTS; i++) {
        CFormationPoint* slot = &self->slots[i];
        slot->vtable = (void**)vt_CFormationPoint_0065932C;
        AT(Vec4, slot, 0x04) = zero;
        AT(Vec4, slot, 0x14) = zero;
    }

    self->formationType = 2;
    AT(int32_t, self, 0x3A0) = 0;
    AT(float, self, 0x3C8) = FLT_MAX;
    self->numColumns = 8;
    AT(float, self, 0x3D0) = FLT_MAX;
    self->numRows = 1;
    self->maxDepth = 0;
    AT(float, self, 0x3CC) = 0.0f;
    self->numPeds = 3;
    AT(float, self, 0x3D4) = 0.0f;
    AT(int32_t, self, 0x3B8) = 0;
    AT(float, self, 0x3D8) = 0.0f;
    self->leaderPed = nullptr;
    return self;
}
