// CPed: reactions to falls, moving objects and other impacts, peeking round and moving along
// a wall, stepping out from a wall to fire, and the end of an execution on the victim's side.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ExecutionData_t.h"
#include "mh2/classes/Frame_t.h"

extern "C" {
extern uint32_t g_HeavyImpactDamage_00699370;  // more damage than this throws a ped down (180)
extern uint8_t g_AiSoundManager_006E4B28[];
extern const Vec4 g_AxisY_006B3228;
extern uint8_t g_Unknown_0076F4BC;
extern uint8_t g_0076F860;  // the colour ramp is on
extern ExecutionData_t* g_ExecutionData_0077B4DC;
extern CPlayer* g_Player_00789490;
extern int32_t g_CutsceneRunning_0078D584;

// @abi 0x00500BD0 void(ecx,s0,s1)
void CPed_EndGrapple_00500BD0(CPed* self, int32_t returnToStand, int32_t changeStateArg);
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);  // does nothing
// @abi 0x00414B46 void(ecx,s0)
void CPlayer_PutDownBody_00414B46(CPlayer* self, int32_t quick);
// @abi 0x005A5D40 void(ecx,s0,s1,s2)
void CPlayer_DropCarried_005A5D40(CPlayer* self, int32_t quick, int32_t keepBodyAnim, int32_t bodyOnly);
// @abi 0x00598EB0 void(ecx)
void CPlayer_StopFreeLook_00598EB0(CPlayer* self);
// @abi 0x005AF950 void(ecx,s0,s1,s2)
void GetCameraParams_005AF950(CPlayer* self, Vec4* position, const Vec4* side, int32_t forRequestedState);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x004C5400 eax(s0,s1,s2)
word_t cDMAudio_PlayOneShot_004C5400(word_t soundEntity, word_t sound, float volume);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CEntity* source, int32_t tag,
                                              int32_t updatePlayerVolume);
// @abi 0x004E1D20 void(ecx,s0)
void CEntity_SetHealth_004E1D20(CEntity* self, float health);
// @abi 0x00434B3C eax(ecx)
Matrix* CEntity_GetWorldMatrix_00434B3C(CEntity* self);
// @abi 0x00411EE7 eax(ecx)
int32_t CCharacter_IsInShadow_00411EE7(CCharacter* self);
// @abi 0x005D13C0 al()
uint8_t ReturnFalse_005D13C0();
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x005B5AD0 eax(ecx)
ExecutionData_t* ExecutionData_t_Ctor_005B5AD0(ExecutionData_t* self);

// @abi 0x00492C60 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartIdle_00492C60(CPedTorsoAnim_t* self, int32_t anim);
// @abi 0x004930C0 void(ecx,s0)
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t force);
// @abi 0x0041F300 eax(ecx,s0)
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x00493740 eax(ecx,s0)
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);

// @abi 0x0048BFC0 void(ecx,s0,s1)
void CPedBodyAnim_t_SetAnimForState_0048BFC0(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048CF40 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallDie_0048CF40(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CE80 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallLand_0048CE80(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CE50 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallLaunch_0048CE50(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CBD0 void(ecx,s0)
void CPedBodyAnim_t_SetStatePeek_0048CBD0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048D130 void(ecx,s0)
void CPedBodyAnim_t_SetStateWallPeekLeft_0048D130(CPedBodyAnim_t* self, int32_t crouched);
// @abi 0x007CDC50 void(ecx,s0)
void CPedBodyAnim_t_SetStateWallPeekRight_007CDC50(CPedBodyAnim_t* self, int32_t crouched);
// @abi 0x004B2F90 void(ecx,s0)
void CPedBodyAnim_t_SetStateWallFireVariant_004B2F90(CPedBodyAnim_t* self, int32_t second);
// @abi 0x004CB790 void(ecx,s0)
void CPedBodyAnim_t_SetStateWallFireRight_004CB790(CPedBodyAnim_t* self, int32_t second);
// @abi 0x0048D250 void(ecx,s0)
void CPedBodyAnim_t_SetStateWallFireLeft_0048D250(CPedBodyAnim_t* self, int32_t second);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested);
// @abi 0x0048F290 void(ecx,s0,s1)
void CPedBodyAnim_t_SetDamage_0048F290(CPedBodyAnim_t* self, int32_t animId, float startTime);
// @abi 0x0042CFC3 eax(ecx,s0,s1,s2)
int32_t CPedBodyAnim_t_PlayIdleAnim_0042CFC3(CPedBodyAnim_t* self, int32_t animId, float* length, int32_t force);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x00402500 eax(ecx)
int32_t CPedBodyAnim_t_IsJumping_00402500(CPedBodyAnim_t* self);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x007C1630 eax(ecx)
int32_t IsValue150InRange_007C1630(CPedBodyAnim_t* self);
// @abi 0x007CD180 eax(ecx)
int32_t CPedBodyAnim_t_IsStationaryState_007CD180(CPedBodyAnim_t* self);
// @abi 0x004F7610 eax(ecx)
int32_t CPedBodyAnim_t_IsPeekingLeft_004F7610(CPedBodyAnim_t* self);
// @abi 0x004F7640 eax(ecx)
int32_t CPedBodyAnim_t_IsPeekingRight_004F7640(CPedBodyAnim_t* self);
// @abi 0x004F7780 eax(ecx)
int32_t CPedBodyAnim_t_IsFacingWallLeft_004F7780(CPedBodyAnim_t* self);
// @abi 0x004AACD0 eax(ecx,s0)
int32_t CAnimBlendAssociation_UpdateBlend_004AACD0(CAnimBlendAssociation* self, float timeStep);
// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);

// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004F84F0 void(ecx,s0)
void CPed_SetPedState_004F84F0(CPed* self, word_t state);
// @abi 0x004F8500 void(ecx)
void CPed_ResetPedState_004F8500(CPed* self);
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x004FE010 void(ecx,s0)
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t endBlends);
// @abi 0x004FB120 void(ecx)
void CPed_UpdateWallStandAnim_004FB120(CPed* self);
// @abi 0x004FB210 eax(ecx,s0,s1,s2,s3,s4:b)
int32_t CPed_LineTestBlocked_004FB210(CPed* self, const Vec4* start, const Vec4* end, ColResult_t* result,
                                      int32_t sightOnly, bool filterByMaterial);
// @abi 0x004FABD0 void(s0,s1)
void CPed_EndExecution_004FABD0(CAnimBlendAssociation* anim, CAutoPed* ped);
// @abi 0x004F7E60 void(s0,s1)
void OnFallLandWithPlayerEnd_004F7E60(void* anim, CPed* ped);

// @abi 0x004D0DA0 st0(s0,s1)
float Float_Max_004D0DA0(float a, float b);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const Vec4* a, float scale);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);

// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00494630 eax(ecx,s0)
ColLine_t* CopyStruct48_00494630(ColLine_t* self, const ColLine_t* other);
// @abi 0x004D6660 eax(ecx)
int32_t ColLine_t_TestAnything_004D6660(ColLine_t* self);
// @abi 0x004D6730 eax(ecx,s0)
int32_t ColLine_t_TestLineClear_004D6730(ColLine_t* self, uint32_t mask);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
}

enum {
    kClassPlayer = 0x20F,
    kNoAnim = 0x820,

    // CPedBodyAnim_t states
    kBodyDying = 0xD,          // D and E, see also CPed_EndExecution
    kBodyDead = 0xE,
    kBodyPeek = 0xF,
    kBodyFallLaunch = 0x27,
    kBodyFallLand = 0x2A,
    kBodyFallLie = 0x2B,
    kBodyFallDie = 0x2D,
    kBodyFallLast = 0x2F,
    kBodyWallFirst = 0x31,     // 31 to 37 are the states of a ped at a wall
    kBodyWallPeek = 0x36,
    kBodyWallFire = 0x37,

    // CPed::pedState
    kPedWallStand = 0xA,
    kPedWallMove = 0xD,
    kPedWallCrouch = 0xE,
    kPedWallCrouchMove = 0x11,

    // indexes of CPed::inputs
    kInputWallLeft = 0x15,
    kInputWallRight = 0x16,

    // CPed::pedFlags
    kPedWallEndLeft = 0x10000,
    kPedWallEndRight = 0x20000,
    kPedGrappling = 0x40000,
    kPedGrappled = 0x80000,
    kPedWallFacingLeft = 0x10000000,
    kPedWallFacingRight = 0x20000000,

    // what hit the ped, see CPed_ReactToImpact
    kImpactEffect = 2,         // fire, sent by FxManager_t_Update, always to the player
    kImpactFallLanding = 4,
    kImpactObject = 5,         // both sent by CRigidBodyPhysics_ResolveEntityCollision
    kImpactCrushing = 6,

    kBoneHeadFrame = 0x3E9,
    kBoneHeadAlternative = 0x415,
};

static inline Matrix* LocalMatrix(CEntity* entity) { return &((Clump_t*)entity->clump)->rootFrame->local; }
static inline Vec4* Row(CEntity* entity, int32_t row) { return (Vec4*)LocalMatrix(entity)->m[row]; }
static inline const Vec4* Side(CEntity* entity) { return Row(entity, 0); }
static inline const Vec4* Forward(CEntity* entity) { return Row(entity, 2); }
static inline const Vec4* Position(CEntity* entity) { return Row(entity, 3); }
static inline bool IsPlayer(const CEntity* entity) { return entity->classFlags == kClassPlayer; }
static inline bool HasPlayerClass(const CEntity* entity) { return (entity->classFlags & kClassPlayer) == kClassPlayer; }

static inline bool IsWallState(int32_t bodyState) { return bodyState >= kBodyWallFirst && bodyState <= kBodyWallFire; }

static void UpdateBoneFrame(CPed* self, int32_t bone)
{
    Frame_t* node = CPed_GetBoneNode_004F7E00(self, bone);
    if (node->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(node);
    }
}

static void SetFallAnims(CPed* self, int32_t launch, int32_t land, int32_t lie, int32_t last)
{
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLaunch, launch);
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLand, land);
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLie, lie);
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLast, last);
}

static void ApplyDamage(CPed* self, float damage, int32_t damageClass, int32_t a3, int32_t canStandUp)
{
    CallThis<void>(VFUNC(self, 0x54), self, damage, damageClass, a3, canStandUp);
}

// Something hit the ped, or it hit the ground. This first interrupts a grapple and makes the
// player drop what he carries; then the ped is damaged, thrown down, lands or dies.
// Returns 0 if the ped takes no notice. The third argument (the point of impact) is not used.
// @fn 0x00503330 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CPed_ReactToImpact_00503330(CPed* self, uint32_t damage, int32_t impactType, const Vec4* point,
                                               const Vec4* direction)
{
    (void)point;
    CPlayer* player = (CPlayer*)self;  // only used as such with the player's class

    if (self->pedFlags & kPedGrappling) {
        CPed_EndGrapple_00500BD0(self, 1, 0);
    }
    if (self->pedFlags & kPedGrappled) {
        CPed_EndGrapple_00500BD0(self->grapplePartner, 1, 0);
    }

    bool playerProtected = g_Unknown_0076F4BC == 0 || g_0076F860 != 0;
    if (impactType != kImpactFallLanding) {
        if ((IsPlayer(self) || (self->pedFlags & 0x10)) && playerProtected) {
            return 0;
        }
        int32_t bodyState = self->m_pBodyAnim->currentState;
        if (bodyState == kBodyFallLaunch || (self->flags & 0x100) || (bodyState >= 0x13 && bodyState <= 0x15)) {
            return 0;
        }
    }

    bool inState13 = self->pedState == 0x13;
    if (IsPlayer(self)) {
        if (!playerProtected) {
            float strength = (float)((double)damage / 5.0);
            aAI_EntityInterface_NullStub_ret4_004670B0(*(uint8_t*)&strength);  // was pad rumble (?)
        }
        if (player->playerFlags & 0x200000) {
            if (!inState13) {
                if (impactType != kImpactFallLanding) {
                    CPlayer_DropCarried_005A5D40(player, 1, 0, 0);
                    return 0;
                }
                CPlayer_DropCarried_005A5D40(player, 1, 0, 1);
            } else if (impactType != kImpactFallLanding) {
                CPlayer_PutDownBody_00414B46(player, 1);
            }
        }
        if (impactType != kImpactFallLanding && ((player->playerFlags & 8) || g_CutsceneRunning_0078D584 != 0)) {
            return 0;
        }
    }

    UpdateBoneFrame(self, kBoneHeadFrame);
    UpdateBoneFrame(self, kBoneHeadAlternative);

    int32_t bodyState = self->m_pBodyAnim->currentState;
    switch (impactType) {
    case kImpactEffect:
        if (IsPlayer(self)) {
            CPedTorsoAnim_t_StartIdle_00492C60(self->m_pTorsoAnim, 0x1B4);
            CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
            ApplyDamage(self, (float)damage, 2, 0, 1);
            self->events328 |= 2;
        }
        return 1;

    case kImpactFallLanding: {
        if (inState13) {
            return 1;
        }
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0x13, 0.0f);
        cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 6, self, 1, 1);

        int32_t landAnim = self->m_pBodyAnim->animIds[kBodyFallLand];
        if (landAnim == 0x589 || landAnim == 0x59F || landAnim == 0x5A0) {  // already landing dead
            if (!HasPlayerClass(self) || !(player->playerFlags & 8)) {
                CEntity_SetHealth_004E1D20(self, 0.0f);
            }
        }

        if (self->health <= 0.0f) {
            int32_t dieAnim;
            if (landAnim == 0x588) {
                CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLand, 0x589);
                dieAnim = 0x5BE;
            } else if (self->m_pBodyAnim->m_liesForwards) {
                CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLand, 0x59F);
                dieAnim = 0x5BE;
            } else {
                CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLand, 0x5A0);
                dieAnim = 0x5BF;
            }
            CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallDie, dieAnim);
            CPedBodyAnim_t_SetStateFallDie_0048CF40(self->m_pBodyAnim, kNoAnim);
            return 1;
        }

        if (CPedBodyAnim_t_IsJumping_00402500(self->m_pBodyAnim)) {
            return 0;
        }
        CPedBodyAnim_t_SetStateFallLand_0048CE80(self->m_pBodyAnim, kNoAnim);
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
        return 1;
    }

    case kImpactObject:
    case kImpactCrushing: {
        if (bodyState == kBodyFallLaunch || bodyState == kBodyFallLand || bodyState == kBodyFallLie ||
            bodyState == kBodyFallLast || bodyState == kBodyDying || bodyState == kBodyDead) {
            return 0;
        }
        float facing = Vec3_Dot_0060D8E0(direction, Forward(self));

        // Straight down with exactly 1000 damage: crushed.
        if (impactType == kImpactCrushing && direction->x == 0.0f && direction->y == -1.0f && direction->z == 0.0f &&
            damage == 1000) {
            AT(int32_t, self, 0x424) = 1;
            CEntity_SetHealth_004E1D20(self, 0.0f);
            CallThis<void>(VFUNC(self, 0x58), self, (int32_t)0);  // Die
            return 1;
        }

        if (damage > g_HeavyImpactDamage_00699370) {
            if (!CPedBodyAnim_t_IsFallenOrDying_00427261(self->m_pBodyAnim) &&
                !IsValue150InRange_007C1630(self->m_pBodyAnim)) {
                if (facing < 0.0f) {  // hit from the front
                    SetFallAnims(self, 0x578, 0x5A5, 0x5B3, 0x698);
                } else {
                    SetFallAnims(self, 0x579, 0x5A6, 0x5B3, 0x699);
                }
                CPedBodyAnim_t_SetStateFallLaunch_0048CE50(self->m_pBodyAnim, kNoAnim);
                CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
            }
            if (impactType == kImpactCrushing && !IsPlayer(self)) {
                ApplyDamage(self, Float_Max_004D0DA0(25.0f, (float)((double)damage / 40.0)), 3, 0, 0);
            } else {
                ApplyDamage(self, (float)(damage / 40), 3, 0, 0);
            }
            self->events328 |= 4;
            return 1;
        }

        CPedBodyAnim_t_SetDamage_0048F290(self->m_pBodyAnim, facing >= 0.0f ? 0x245 : 0x263, 0.0f);
        CPed_StopTorsoAction_004FE010(self, 1);
        CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
        ApplyDamage(self, (float)(damage / 40), 1, 0, 0);
        self->events328 |= 1;
        return 1;
    }

    default:
        return 1;
    }
}

// Starts or keeps up the peek of a ped that is not in a wall state. Returns true while the
// animation of the opposite peek still has to run back.
static bool PeekWithoutWall(CPed* self, bool peekingOtherWay, int32_t shadowAnim, int32_t lightAnim)
{
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (peekingOtherWay && CPedBodyAnim_t_GetCurrentAnim_004179DD(body)->currentTime > 0.0f) {
        body->m_wantedDirX = 0.0f;
        body->m_wantedDirZ = 0.0f;
        return true;
    }
    CPedBodyAnim_t_SetStatePeek_0048CBD0(body, kNoAnim);
    int32_t state = self->m_pBodyAnim->currentState;
    if (state != kBodyPeek && state != kBodyWallPeek) {
        int32_t anim = CCharacter_IsInShadow_00411EE7(self) ? shadowAnim : lightAnim;
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyPeek, anim);
    }
    return false;
}

// Whether the camera has no room for the peek: tests the line from its present position to the
// one it would get (worked out from wanted, the ped's position), carried on by 1; then a line of
// 0.4 in the same direction, from a point 1 lower and 0.2 further forward.
static bool PeekCameraBlocked(CPlayer* self, Vec4 current, Vec4 wanted)
{
    GetCameraParams_005AF950(self, &wanted, Side(self), 1);

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &wanted, &current);
    const float tiny = 0.00001f;
    if (!(fabs(direction.x) <= tiny && fabs(direction.y) <= tiny && fabs(direction.z) <= tiny)) {
        float scale = (float)(1.0 / (double)Vec3_Length_0060DA40(&direction));
        Vec3_Scale_0060D860(&direction, &direction, scale);
    }
    Vec3_Add_0060D800(&wanted, &wanted, &direction);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &current, &wanted);
    MarkIgnoreEntity_004D1040(self);
    int32_t hit = ColLine_t_TestAnything_004D6660(&line);
    PopIgnoreEntity_004D1030();
    if (hit) {
        return true;
    }

    Vec3_Sub_0060D830(&current, &current, &g_AxisY_006B3228);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, Forward(self), 0.2f);
    Vec3_Add_0060D800(&current, &current, &offset);
    offset = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &direction, 0.4f);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &current, &offset);

    ColLine_t secondLine;
    CopyStruct48_00494630(&line, ColLine_t_ColLine_t_00415CF0(&secondLine, &current, &end));
    MarkIgnoreEntity_004D1040(self);
    hit = ColLine_t_TestAnything_004D6660(&line);
    PopIgnoreEntity_004D1030();
    return hit != 0;
}

// Starts a peek to the side of the given wall input, or keeps it going. The player only peeks
// where neither the way out from the wall nor the camera is blocked.
// @fn 0x0042E0C6 void(ecx,s0)
extern "C" void CPed_StartWallPeekOrMove_0042E0C6(CPed* self, int32_t input)
{
    int32_t oldRequestedState = self->m_pBodyAnim->requestedState;
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float wantedDirX = 1.0f;

    int32_t bodyState = self->m_pBodyAnim->currentState;
    if (bodyState != kBodyPeek && bodyState != kBodyWallPeek) {
        if (IsWallState(bodyState)) {
            if (!CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)0, (int32_t)1)) {  // IsFreeToAct
                return;
            }
        } else {
            float stickX = AT(float, self, 0x498);
            float stickY = AT(float, self, 0x49C);
            float stickSquared = (float)((double)stickX * stickX + (double)stickY * stickY);
            bool stickMoved = stickSquared > 0.0f;
            if (IsPlayer(self) && ReturnFalse_005D13C0()) {
                stickMoved = false;
            }
            if (!CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)1)) {
                return;
            }
            if (CPedBodyAnim_t_IsStationaryState_007CD180(self->m_pBodyAnim) || stickMoved) {
                return;
            }
        }
    }

    bool playerStarts = false;  // the player, not peeking yet
    if (IsPlayer(self)) {
        int32_t state = self->m_pBodyAnim->currentState;
        playerStarts = state != kBodyPeek && state != kBodyWallPeek;
    }

    Vec4 startPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 cameraPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    if (playerStarts) {
        startPosition = *Position(self);
        cameraPosition = startPosition;
        GetCameraParams_005AF950((CPlayer*)self, &cameraPosition, Side(self), 0);

        if (IsWallState(self->m_pBodyAnim->currentState)) {
            // From a point beside the ped at head height, is the way forward free?
            float height = self->pedState == kPedWallCrouch ? 1.3f : 1.8f;
            Vec4 offset = {0.0f, height, 0.0f, 0.0f};
            Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&start, Position(self), &offset);
            const Vec4* sideStep = VectorScale_00430900(&offset, Side(self), 1.1f);
            if (input == kInputWallRight) {
                Vec3_Sub_0060D830(&start, &start, sideStep);
            } else {
                Vec3_Add_0060D800(&start, &start, sideStep);
            }
            offset = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&offset, Forward(self), 1.0f);
            Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&end, &start, &offset);
            if (CPed_LineTestBlocked_004FB210(self, &start, &end, &result, 1, true)) {
                CPed_UpdateWallStandAnim_004FB120(self);
                return;
            }
        }
    }

    if (input == kInputWallLeft || input == kInputWallRight) {
        bool right = input == kInputWallRight;
        CPedBodyAnim_t* body = self->m_pBodyAnim;
        if (IsWallState(body->currentState)) {
            bool crouched = self->pedState == kPedWallCrouch;
            if (right) {
                CPedBodyAnim_t_SetStateWallPeekRight_007CDC50(body, crouched);
            } else {
                CPedBodyAnim_t_SetStateWallPeekLeft_0048D130(body, crouched);
            }
            CPed_SetPedFlag_004F95C0(self, kPedWallFacingRight, right);
            CPed_SetPedFlag_004F95C0(self, kPedWallFacingLeft, !right);
            CPed_SetPedState_004F84F0(self, crouched ? kPedWallCrouchMove : kPedWallMove);
        } else if (right) {
            if (PeekWithoutWall(self, CPedBodyAnim_t_IsPeekingLeft_004F7610(body) != 0, 0x45E, 0x45C)) {
                wantedDirX = 0.0f;
            }
        } else {
            if (PeekWithoutWall(self, CPedBodyAnim_t_IsPeekingRight_004F7640(body) != 0, 0x45D, 0x45B)) {
                wantedDirX = 0.0f;
            }
        }
    }

    if (playerStarts) {
        CPlayer* player = (CPlayer*)self;
        if (PeekCameraBlocked(player, cameraPosition, startPosition)) {
            CPedBodyAnim_t* body = self->m_pBodyAnim;
            if (IsWallState(body->currentState)) {
                CPed_UpdateWallStandAnim_004FB120(self);
            } else {
                CPedBodyAnim_t_SetBodyState_0048C950(body, oldRequestedState, kNoAnim);
            }
            return;
        }
        if (IsPlayer(self) && (player->playerFlags & 0x40000)) {
            CPlayer_StopFreeLook_00598EB0(player);
        }
    }

    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (!IsWallState(body->currentState)) {
        body->m_wantedDirX = wantedDirX;
        body->m_wantedDirZ = 0.0f;
    }
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
}

// CPed and CPlayer fields without a name in the headers.
static inline int32_t& ExecutionFatal(CPed* ped) { return AT(int32_t, ped, 0x2C4); }
static inline Vec4* PlaceAfterExecution(CPed* ped) { return &AT(Vec4, ped, 0xF24); }

static void SetPosition(CPed* ped, const Vec4* position, int32_t a2)
{
    CallThis<void>(VFUNC(ped, 0x1B8), ped, position, a2);
}

static void SetVisible(CPed* ped, int32_t visible)
{
    CallThis<void>(VFUNC(ped, 0x50), ped, visible);
}

static void SetHeading(CPed* ped, float heading)
{
    CallThis<void>(VFUNC(ped, 0x1C0), ped, heading, (int32_t)1);
}

static void SetDeathAnim(CPed* ped, int32_t anim)  // (?) stores the number at F14
{
    CallThis<void>(VFUNC(ped, 0x1E4), ped, anim);
}

static void NotifyObjectF20(CAutoPed* self)
{
    CallThis<void>(VFUNC(self, 0x200), self);
}

// The victim is shown at its place, and the player hidden at his unless the
// shadow tint is on.
static void PutPedsInPlace(CAutoPed* self)
{
    SetPosition(self, PlaceAfterExecution(self), 0);
    SetVisible(self, 1);
    if (AT(uint8_t, g_Player_00789490, 0x139C) == 0) {  // shadowTintActive
        SetPosition(g_Player_00789490, PlaceAfterExecution(g_Player_00789490), 1);
        SetVisible(g_Player_00789490, 0);
    }
}

// Shared start of the two outcomes that throw the victim down alive.
static void LockPlayer()
{
    AT(int32_t, g_Player_00789490, 0x3D4) = 1;  // headingLocked
    AT(uint8_t, g_Player_00789490, 0x1040) = 1;
}

// Gives the victim of an execution the outcome set in the execution data for the player's
// present execution, weapon and level: it dies in one of several ways, is thrown down, or plays
// an animation at whose end CPed_EndExecution follows. Returns 0 for the fatal outcomes and for
// outcome 11, else 1.
// @fn 0x00504290 al(ecx,s0:b)
extern "C" uint8_t CPed_StartExecution_00504290(CAutoPed* self, bool restorePlaces)
{
    float animLength = 0.0f;
    uint8_t result = 1;

    self->autoPedFlags |= 0x38;
    CPed_SetPedFlag_004F95C0(self, 0x400, 1);
    CPedTorsoAnim_t_RequestDefault_0041F300(self->m_pTorsoAnim, 0);
    CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
    AT(int32_t, self, 0x2C8) = restorePlaces;
    CallThis<void>(VFUNC(self, 0x1F4), self, (int32_t)0);  // clears F1C

    CPlayer* player = g_Player_00789490;
    int32_t prompt = AT(int32_t, player, 0x1030);
    int32_t weapon = AT(int32_t, player, 0x1034);
    int32_t level = player->executionLevel;
    if (g_ExecutionData_0077B4DC == nullptr) {
        ExecutionData_t* data = (ExecutionData_t*)Mem_Alloc_00580ED0(0xB05E4);
        g_ExecutionData_0077B4DC = data ? ExecutionData_t_Ctor_005B5AD0(data) : nullptr;
    }

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    int32_t anim;
    int32_t outcome = g_ExecutionData_0077B4DC->failStates[prompt + 12 * (level + 4 * weapon)];
    switch (outcome) {
    case 14:
    case 15:
        SetDeathAnim(self, outcome == 14 ? 0x372 : 0x373);
        // fall through
    case 0:
        ExecutionFatal(self) = 1;
        CPed_EndExecution_004FABD0(nullptr, self);
        return 0;

    case 1:
        ExecutionFatal(self) = 0;
        NotifyObjectF20(self);
        if (restorePlaces) {
            CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->flags |= 0x800;
            CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->speed = 0.0f;
            CAnimBlendAssociation_UpdateBlend_004AACD0(CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim), 0.33f);
            PutPedsInPlace(self);
        }
        CPed_EndExecution_004FABD0(nullptr, self);
        return 1;

    case 2:
        ExecutionFatal(self) = 0;
        NotifyObjectF20(self);
        if (restorePlaces) {
            PutPedsInPlace(self);
        }
        anim = 0x107;
        break;

    case 3:
        ExecutionFatal(self) = 0;
        NotifyObjectF20(self);
        anim = 0x105;
        break;

    case 4:
        ExecutionFatal(self) = 0;
        NotifyObjectF20(self);
        anim = 0x106;
        break;

    case 5:
        ExecutionFatal(self) = 0;
        NotifyObjectF20(self);
        anim = 0x109;
        break;

    case 6:
        ExecutionFatal(self) = 1;
        CallThis<void>(VFUNC(self, 0x1E8), self, (int32_t)1);  // sets F18
        self->m_pBodyAnim->m_liesForwards = true;
        result = 0;
        anim = 0x108;
        break;

    case 7:  // dies in front of the player, turned round
        SetDeathAnim(self, 0x37E);
        ExecutionFatal(self) = 1;
        CPed_EndExecution_004FABD0(nullptr, self);
        CPed_SetPedFlag_004F95C0(self, 0x800, 0);
        offset.z = 0.8f;
        Vec3_TransformBy_00580410(&offset, &offset, CEntity_GetWorldMatrix_00434B3C(g_Player_00789490));
        SetPosition(self, &offset, 0);
        SetHeading(self, (float)((double)self->heading + 180.0));
        return 0;

    case 8:  // thrown down; OnFallLandWithPlayerEnd puts both back at the end
        NotifyObjectF20(self);
        AT(int32_t, self, 0xF34) = 1;
        LockPlayer();
        self->scale314 = 3.0f;
        ExecutionFatal(self) = 0;
        CPed_StopTorsoAction_004FE010(self, 1);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLaunch, 0x57A);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLie, 0x5B3);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLast, 0x695);
        CPedBodyAnim_t_SetStateFallLaunch_0048CE50(self->m_pBodyAnim, kNoAnim);
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
        CAnimBlendAssociation_SetFinishCallback_004AADD0(CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim),
                                                         (word_t)&OnFallLandWithPlayerEnd_004F7E60, (word_t)self);
        CPed_EndExecution_004FABD0(nullptr, self);
        CPed_SetPedFlag_004F95C0(self, 0x800, 0);
        SetPosition(self, PlaceAfterExecution(self), 0);
        SetPosition(g_Player_00789490, PlaceAfterExecution(g_Player_00789490), 1);
        SetVisible(g_Player_00789490, 0);
        SetHeading(self, (float)((double)self->heading + 160.0));
        return 1;

    case 9:
        ExecutionFatal(self) = 1;
        result = 0;
        anim = 0x10A;
        break;

    case 10:  // dies one step back from where it stands, hidden
        SetDeathAnim(self, 0x373);
        ExecutionFatal(self) = 1;
        CPed_EndExecution_004FABD0(nullptr, self);
        CPed_SetPedFlag_004F95C0(self, 0x800, 0);
        offset.z = -1.0f;
        // Unlike outcome 7 this takes the victim's own matrix, not the player's.
        Vec3_TransformBy_00580410(&offset, &offset, CEntity_GetWorldMatrix_00434B3C(self));
        SetPosition(self, &offset, 0);
        SetVisible(self, 0);
        SetHeading(self, (float)((double)self->heading + 180.0));
        return 0;

    case 11:
        ExecutionFatal(self) = 0;
        NotifyObjectF20(self);
        CPed_EndExecution_004FABD0(nullptr, self);
        CPed_SetPedFlag_004F95C0(self, 0x800, 0);
        SetHeading(self, (float)((double)self->heading + 180.0));
        return 0;

    case 12:
        ExecutionFatal(self) = 0;
        NotifyObjectF20(self);
        anim = 0x10D;
        break;

    case 13:  // thrown down
        LockPlayer();
        ExecutionFatal(self) = 0;
        NotifyObjectF20(self);
        self->scale314 = 3.0f;
        CPed_StopTorsoAction_004FE010(self, 1);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLand, 0x5AA);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLie, 0x5B2);
        CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, kBodyFallLast, 0x694);
        CPedBodyAnim_t_SetStateFallLaunch_0048CE50(self->m_pBodyAnim, kNoAnim);
        CPed_EndExecution_004FABD0(nullptr, self);
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
        return 1;

    default:
        return 1;
    }

    if (CPedBodyAnim_t_PlayIdleAnim_0042CFC3(self->m_pBodyAnim, anim, &animLength, 1)) {
        CPedTorsoAnim_t_RequestDefault_0041F300(self->m_pTorsoAnim, 0);
        CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
        CPedTorsoAnim_t_ForceStateChange_00493740(self->m_pTorsoAnim, 0);
    }
    AT(int32_t, self, 0x2CC) = 1;
    CAnimBlendAssociation_SetFinishCallback_004AADD0(CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim),
                                                     (word_t)&CPed_EndExecution_004FABD0, (word_t)self);
    self->autoPedFlags |= 0x1000;
    self->turnAnimSpeed = 0.0f;
    AT(float, self, 0x4BC) = 0.0f;
    AT(int32_t, self, 0x2D0) = 1;  // the end of the execution is running
    return result;
}

// Whether the torso plays one of the four weapon animations below, in state C or D.
static bool TorsoIsBusyFiring(const CPedTorsoAnim_t* torso)  // (?)
{
    if (torso->m_state != 0xC && torso->m_state != 0xD) {
        return false;
    }
    int32_t anim = torso->stateAnim[torso->m_state];
    return anim == 0x107 || anim == 0x108 || anim == 0x115 || anim == 0x116;
}

// Whether the ped could step out to this side of the wall and fire from there. The line at head
// height always counts, the low one to the side only when the torso is not busy.
static bool CanStepOut(CPed* self, bool right, bool torsoBusy, ColLine_t* line, ColResult_t* result)
{
    const Vec4* side = Side(self);
    Vec4 offset = {0.0f, 1.8f, 0.0f, 0.0f};
    Vec4 above = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&above, Position(self), &offset);
    Vec4 scaled;
    VectorScale_00430900(&scaled, side, 0.7f);
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    if (right) {
        Vec3_Sub_0060D830(&start, &above, &scaled);
    } else {
        Vec3_Add_0060D800(&start, &above, &scaled);
    }
    VectorScale_00430900(&scaled, Forward(self), 1.0f);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &start, &scaled);
    if (CPed_LineTestBlocked_004FB210(self, &start, &end, result, 0, true)) {
        return false;
    }
    if (torsoBusy) {
        return true;
    }

    offset = Vec4{0.0f, 0.7f, 0.0f, 0.0f};
    Vec4 sum;
    start = *VectorAdd_004308D0(&sum, Position(self), &offset);
    if (right) {
        end = *Vec3Sub_00415CA0(&sum, &start, Side(self));
    } else {
        end = *VectorAdd_004308D0(&sum, &start, Side(self));
    }
    ColLine_t newLine;
    CopyStruct48_00494630(line, ColLine_t_ColLine_t_00415CF0(&newLine, &start, &end));
    MarkIgnoreEntity_004D1040(self);
    int32_t hit = ColLine_t_TestLineClear_004D6730(line, 0x3000);
    PopIgnoreEntity_004D1030();
    return hit == 0;
}

// Whether there is ground to step on beside the ped: a line from one above to one below.
static bool GroundBeside(CPed* self, bool right, ColLine_t* line)
{
    Vec4 beside;
    if (right) {
        Vec3Sub_00415CA0(&beside, Position(self), Side(self));
    } else {
        VectorAdd_004308D0(&beside, Position(self), Side(self));
    }
    Vec4 sum;
    Vec4 start = *VectorAdd_004308D0(&sum, &beside, &g_AxisY_006B3228);
    Vec4 down = {0.0f, 2.0f, 0.0f, 0.0f};
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    if (right) {
        Vec3Sub_00415CA0(&end, &start, &down);
    } else {
        Vec3_Sub_0060D830(&end, &start, &down);
    }
    ColLine_t newLine;
    CopyStruct48_00494630(line, ColLine_t_ColLine_t_00415CF0(&newLine, &start, &end));
    return ColLine_t_TestLineClear_004D6730(line, 0xFBFFFFFE) != 0;
}

// Enters the wall fire state that was just requested.
static void ChangeToWallFire(CPed* self)
{
    self->m_pBodyAnim->m_wantedDirX = 1.0f;
    self->m_pBodyAnim->m_wantedDirZ = 0.0f;
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
    CPed_SetPedFlag_004F95C0(self, 0x400, 1);
    CPed_SetPedFlag_004F95C0(self, 0x800, 0);
}

// Remembers where the ped stood at the wall, for OnWallFireEnd.
static void RememberWallPlace(CPed* self)
{
    AT(Vec4, self, 0x384) = *Position(self);
    AT(float, self, 0x3A4) = self->heading;
    AT(int32_t, self, 0x3AC) = 1;
}

// Common part of stepping out to one side.
static void FinishStepOut(CPed* self, bool right, bool torsoBusy)
{
    ChangeToWallFire(self);
    CPed_SetPedFlag_004F95C0(self, kPedWallEndRight, right);
    CPed_SetPedFlag_004F95C0(self, kPedWallEndLeft, !right);
    CPed_SetPedFlag_004F95C0(self, kPedWallFacingRight, right);
    CPed_SetPedFlag_004F95C0(self, kPedWallFacingLeft, !right);
    RememberWallPlace(self);
    AT(Vec4, self, 0x394) = *Side(self);  // the step to take back
    if (torsoBusy) {
        CPed_ResetPedState_004F8500(self);
    }
}

// Makes a ped at a wall step out to fire: over the wall when it is crouched, else to whichever
// side is open. The player's sides are tested here, those of others come from the wall end flags.
// @fn 0x00505910 void(ecx)
extern "C" void CPed_UpdateWallCover_00505910(CPed* self)
{
    int32_t pedState = self->pedState;
    if (pedState != kPedWallStand && pedState != kPedWallCrouch && pedState != kPedWallMove &&
        pedState != kPedWallCrouchMove) {
        return;
    }
    if (self->m_pBodyAnim->currentState == kBodyWallFire) {
        return;
    }

    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    bool crouched = self->pedState == kPedWallCrouch;
    bool rightOpen = true;
    bool leftOpen = true;
    bool torsoBusy = TorsoIsBusyFiring(self->m_pTorsoAnim);

    if (HasPlayerClass(self) && !CPed_IsHoldingMeleeWeapon_004FDFC0(self)) {
        if (self->pedState == kPedWallCrouch && !torsoBusy) {
            Vec4 up = {0.0f, 1.8f, 0.0f, 0.0f};
            Vec4 sum;
            Vec4 start = *VectorAdd_004308D0(&sum, Position(self), &up);
            Vec4 ahead;
            VectorScale_00430900(&ahead, Forward(self), 1.0f);
            Vec4 end = *VectorAdd_004308D0(&sum, &start, &ahead);
            if (CPed_LineTestBlocked_004FB210(self, &start, &end, &result, 0, true)) {
                return;
            }
        } else {
            rightOpen = CanStepOut(self, true, torsoBusy, &line, &result);
            leftOpen = CanStepOut(self, false, torsoBusy, &line, &result);
        }
    } else {
        rightOpen = (self->pedFlags & kPedWallEndRight) != 0;
        leftOpen = (self->pedFlags & kPedWallEndLeft) != 0;
    }

    if (crouched && !torsoBusy) {
        CPedBodyAnim_t* body = self->m_pBodyAnim;
        CPedBodyAnim_t_SetStateWallFireVariant_004B2F90(body, body->animIds[body->currentState] == 0x7B4);
        ChangeToWallFire(self);
        RememberWallPlace(self);
        return;
    }

    if (rightOpen && (!leftOpen || !CPedBodyAnim_t_IsFacingWallLeft_004F7780(self->m_pBodyAnim))) {
        if (!HasPlayerClass(self) || GroundBeside(self, true, &line)) {
            CPedBodyAnim_t_SetStateWallFireRight_004CB790(self->m_pBodyAnim, crouched);
            FinishStepOut(self, true, torsoBusy);
            return;
        }
    }
    if (leftOpen && (!HasPlayerClass(self) || GroundBeside(self, false, &line))) {
        CPedBodyAnim_t_SetStateWallFireLeft_0048D250(self->m_pBodyAnim, crouched);
        FinishStepOut(self, false, torsoBusy);
    }
}
