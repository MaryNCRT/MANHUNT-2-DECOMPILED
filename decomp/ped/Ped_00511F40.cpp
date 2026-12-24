// Ped body states, second part: using objects, landing after a fall, pushback, climbing, crawling,
// crouching, diving and jumping. Most functions here are animation finish callbacks or the checks
// that start the next state.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedPushback_t.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColLineList_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"

extern "C" {
void OnUseEnd_005116B0(void* anim, CPed* ped);
void OnEnterCrawl_005154A0(void* anim, CPed* ped);

void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
void CEntityAnim_Update_004033CC(void* self, CPed* ped);

void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
void CPedBodyAnim_t_SetStateFallStun_0048CE90(CPedBodyAnim_t* self, int32_t animId);
void CPedBodyAnim_t_SetStateFallDie_0048CF40(CPedBodyAnim_t* self, int32_t animId);
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsJumping_00402500(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(CPedBodyAnim_t* self);
void SetCrouchIdleAnim_00516830(CPedBodyAnim_t* bodyAnim, int32_t animId);
bool EndCrouch_00516850(CPedBodyAnim_t* bodyAnim);

void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
void CPed_SetPedState_004F84F0(CPed* self, int32_t state);
void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape);
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t endBlends);
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
void CPed_TurnBy180_004F8020(CPed* self, int32_t a1);
void CPed_CalcGroundSlope_004FFA90(CPed* self);
void CPed_UpdateLiesForwards_005118E0(CPed* self);  // works out the slope under the body from three bones (?)
void CPed_SetPosition_00506AE0(CPed* self, const Vec4* position, int32_t resetPhysics);
int32_t CPed_IsCrouching_004F8D70(CPed* self);
bool CPed_IsTransitionShapeBlockedAt_004F9260(CPed* self, int32_t shape, const Matrix* at);
void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow, int32_t skipFitTest, int32_t freeze);
void CPed_UpdateMatrixBlend_004FEEF0(CPed* self);
int32_t CPed_LineTestBlocked_004FB210(CPed* self, const Vec4* start, const Vec4* end, ColResult_t* result, int32_t a4, bool a5);
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
void CAutoPed_SetPositionPushPeds_00520390(CPed* self, const Vec4* position, int32_t resetPhysics);
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
int32_t CCharacter_IsPlayerTouchingPed_004F65C0(CCharacter* self, const ColResult_t* contact);
void CCollectable_UpdateAnimation_00526CA0(CCollectable* self);
void CCollectable_StopAnim_00527140(CCollectable* self);
uint8_t CPlayer_IsWeaponSlotEnabled_00599EA0(word_t slot);
void CPlayer_ChooseAction_005A4080(CPlayer* self, int32_t a1);

float GetFallLandHeadingOffset_00512710(int32_t fallAnim);
void StartClimb_005146F0(const ColResult_t* wall, bool finishNow, CPed* ped);  // finishNow: skip the blend to the wall
void StopClimbing_00514240(CPed* ped);
bool IsPathBlocked_00516D90(CPed* ped, const Vec4* direction, float height, ColResult_t* result, int32_t backwards);
bool IsCrawlingAfterDive_00515260(CPed* ped);
bool ShakeCameraForCrawl_005157D0();
bool CanFitCrawl_00515840(CPed* ped);
void ShakeCameraForCrouch_005163B0();
void FinishDive_00516F90(CPed* ped);

ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
int32_t ColLine_t_HitAllDefault_004D6700(ColLine_t* self);
word_t ColLine_t_TestLineClear_004D6730(ColLine_t* self, word_t mask);
word_t ColLineList_t_GetLine_004DB020(ColLineList_t* self, word_t index);
ColResult_t* ColResult_t_Constructor_004DEB10(ColResult_t* self);
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
int32_t HasAnyContacts_004D0E70();
int32_t HasSphereContacts_004DB590();
uint32_t GetSphereContactCount_00434A82();
void CEntity_FilterContact_004E1DE0(CEntity* self, ColResult_t* contact);
void CEntity_ResolveSphereContacts_004E2D80(CEntity* self, const int32_t* silentCount, const int32_t* solidCount);

void Hierarchy_t_GetBoneTransform_005BB8C0(Clump_t* clump, int32_t boneId, Quat* rotation, float* translation);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* other);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
float Vec3_Length_0060DA40(const void* v);
void Vec3Normalise_0041A840(void* self);

int32_t cDMAudio_PlayEnvSoundAtPosition_00420776(const float* position, int32_t bank, const char* sample, int32_t volume, int32_t radius);
uint8_t ReturnFalse_005D13C0();
void NullStub_004E1150();

extern CPlayer* g_Player_00789490;
extern float g_FrameTime_006ECE68;
extern ColResult_t** g_SphereContacts_00705140;
extern Vec4 g_ClimbDismountFrom_007587CC;
extern Vec4 g_ClimbDismountTo_007587DC;
extern uint8_t g_CrawlingAllowed_007587ED;
extern float g_BodyBoneHeight_007587F0;
extern uint32_t g_BodyBoneHeightReady_007587F4;  // bit 0: g_BodyBoneHeight is set
extern uint8_t g_CrawlCameraEffects_0076E9D0;    // (?)
extern float g_BodyBoneHeightExtra_0076E9DC;
}
// @abi 0x004AADD0 void(ecx,s0,s1)
// @abi 0x004AAA10 void(ecx,s0)
// @abi 0x004AABA0 void(ecx,s0,s1)
// @abi 0x004033CC void(ecx,s0)
// @abi 0x005154A0 void(s0,s1)
// @abi 0x0048C950 void(ecx,s0,s1)
// @abi 0x0048CE90 void(ecx,s0)
// @abi 0x0048CF40 void(ecx,s0)
// @abi 0x0048DC10 void(ecx,s0)
// @abi 0x0048F5D0 eax(ecx,s0)
// @abi 0x0048E970 void(ecx,s0)
// @abi 0x00410BA9 void(ecx)
// @abi 0x00427261 eax(ecx)
// @abi 0x004891D0 eax(ecx)
// @abi 0x004757C0 eax(ecx)
// @abi 0x00402B00 eax(ecx)
// @abi 0x00402500 eax(ecx)
// @abi 0x004F7580 eax(ecx)
// @abi 0x00516830 void(s0,s1)
// @abi 0x00516850 al(s0)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x004F84F0 void(ecx,s0)
// @abi 0x004F9130 void(ecx,s0)
// @abi 0x004FE010 void(ecx,s0)
// @abi 0x00503280 void(ecx,s0)
// @abi 0x004F8020 void(ecx,s0)
// @abi 0x004FFA90 void(ecx)
// @abi 0x005118E0 void(ecx)
// @abi 0x00506AE0 void(ecx,s0,s1)
// @abi 0x004F8D70 eax(ecx)
// @abi 0x004F9260 al(ecx,s0,s1)
// @abi 0x00506F50 void(ecx,s0,s1,s2,s3,s4)
// @abi 0x004FEEF0 void(ecx)
// @abi 0x004FB210 eax(ecx,s0,s1,s2,s3,s4:b)
// @abi 0x004F7E00 eax(ecx,s0)
// @abi 0x00520390 void(ecx,s0,s1)
// @abi 0x00421A6F eax(ecx)
// @abi 0x004F65C0 eax(ecx,s0)
// @abi 0x00526CA0 void(ecx)
// @abi 0x00527140 void(ecx)
// @abi 0x00599EA0 al(s0)
// @abi 0x005A4080 void(ecx,s0)
// @abi 0x00512710 st0(s0)
// @abi 0x005146F0 void(eax,ebx:b,esi)
// @abi 0x00514240 void(esi)
// @abi 0x00515260 al(s0)
// @abi 0x005157D0 al()
// @abi 0x00515840 al(s0)
// @abi 0x005163B0 void()
// @abi 0x00516F90 void(s0)
// @abi 0x00414A60 eax(ecx)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x00414CD0 void(ecx)
// @abi 0x004D6700 eax(ecx)
// @abi 0x004D6730 eax(ecx,s0)
// @abi 0x004DB020 eax(ecx,s0)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x004D1FE0 eax(ecx)
// @abi 0x004D0E70 eax()
// @abi 0x004DB590 eax()
// @abi 0x00434A82 eax()
// @abi 0x004E1DE0 void(ecx,s0)
// @abi 0x004E2D80 void(ecx,s0,s1)
// @abi 0x005BB8C0 void(ecx,s0,s1,s2)
// @abi 0x005C0880 void(ecx)
// @abi 0x004ADEE0 eax(ecx,s0)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0041A840 void(ecx)
// @abi 0x00420776 eax(s0,s1,s2,s3,s4)
// @abi 0x005D13C0 al()
// @abi 0x004E1150 void()

enum {
    CLASS_PLAYER = 0x20F,

    PED_STATE_CRAWL = 5,
    PED_STATE_CROUCH = 6,
    PED_STATE_DIVE = 8,  // (?)

    COLLISION_SHAPE_CRAWL = 1,
    COLLISION_SHAPE_CROUCH = 2,
    COLLISION_SHAPE_JUMP = 4,

    TRANSITION_SHAPE_CROUCH_STAND = 6,  // (?)

    BODY_STATE_JUMP_FIRST = 0x16,  // (?)
    BODY_STATE_JUMP_LAST = 0x1A,   // (?)
    BODY_STATE_CLIMB_MOVE = 0x18,
    BODY_STATE_GRAPPLE_FIRST = 0x27,  // (?)
    BODY_STATE_GRAPPLE_LAST = 0x2F,   // (?)
    BODY_STATE_USE = 0x30,
    BODY_STATE_CRAWL = 0x45,
    BODY_STATE_CROUCH_IDLE = 0x46,

    ANIM_CLIMB_BASE_DISMOUNT_485 = 0x485,
    ANIM_CLIMB_BASE_DISMOUNT_487 = 0x487,
    ANIM_CLIMB_48C = 0x48C,
    ANIM_FALL_LAND_5A8 = 0x5A8,
    ANIM_FALL_LAND_5A9 = 0x5A9,
    ANIM_FALL_LAND_5AB = 0x5AB,
    ANIM_FALL_LAND_5AC = 0x5AC,
    ANIM_FALL_LAND_5AD = 0x5AD,
    ANIM_FALL_LAND_5AE = 0x5AE,
    ANIM_USE_FIRST_UNTIMED = 0x6CB,  // use animations from here on are not driven by the useable's delay (?)
    ANIM_CRAWL_7FB = 0x7FB,
    ANIM_NONE = 0x820,

    BONE_ROOT = 1000,
    BONE_BODY = 1001,  // (?)
    BONE_FOOT_A = 0x400,
    BONE_FOOT_B = 0x436,

    WEAPON_SLOT_CRAWL = 5,  // (?) the slot that must be enabled before the player may crawl

    HIT_SHAPE_IGNORED = 12,
    HIT_KIND_ENTITY = 8,
};

static CPedBodyAnim_t* BodyAnim(CPed* ped) { return ped->m_pBodyAnim; }
static CCharacterPhysics* Physics(CEntity* entity) { return (CCharacterPhysics*)entity->physics; }
static CColData* ColData(CEntity* entity) { return (CColData*)entity->collisionObject; }
static Clump_t* Clump(CEntity* entity) { return (Clump_t*)entity->clump; }
static const Matrix* RootMatrix(CEntity* entity) { return &Clump(entity)->rootFrame->local; }
static const Vec4* Row(const Matrix* m, int row) { return (const Vec4*)m->m[row]; }
static const Vec4* Right(CEntity* entity) { return Row(RootMatrix(entity), 0); }
static const Vec4* Up(CEntity* entity) { return Row(RootMatrix(entity), 1); }
static const Vec4* Forward(CEntity* entity) { return Row(RootMatrix(entity), 2); }
static const Vec4* Position(CEntity* entity) { return Row(RootMatrix(entity), 3); }
static int32_t CurrentAnimId(const CPedBodyAnim_t* bodyAnim) { return bodyAnim->animIds[bodyAnim->currentState]; }

// The playing body animation: the current one, else the first blending one, else the previous one.
static CAnimBlendAssociation* PlayingAnim(CPedBodyAnim_t* bodyAnim)
{
    if (bodyAnim->m_pCurAnim) {
        return (CAnimBlendAssociation*)bodyAnim->m_pCurAnim;
    }
    for (int i = 0; i < 4; i++) {
        if (bodyAnim->m_pBlendAnims[i]) {
            return (CAnimBlendAssociation*)bodyAnim->m_pBlendAnims[i];
        }
    }
    return (CAnimBlendAssociation*)bodyAnim->m_pPrevAnim;
}

static void SetHeading(CPed* ped, float degrees) { CallThis<void>(VFUNC(ped, 0x1C0), ped, degrees, (int32_t)1); }

// Brings the body animation and the skeleton up to date within this frame.
static void UpdateAnimNow(CPed* ped)
{
    CPedBodyAnim_t_Update_00410BA9(BodyAnim(ped));
    CEntityAnim_Update_004033CC(ped->entityAnim, ped);
}

static float DegreesToRadians(float degrees) { return (float)((double)degrees * (double)3.14159274f / 180.0); }

// Moves `position` over the ground by `distance` in the direction of `radians`.
static void MoveAlong(Vec4* position, float radians, float distance)
{
    float s = (float)sin(radians);
    position->x = (float)((double)s * distance + position->x);
    float c = (float)cos(radians);
    position->z = (float)((double)c * distance + position->z);
}

static void UpdateWorldMatrix(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
}

// The entity's matrix moved to `position`.
static void MatrixAt(Matrix* out, CEntity* entity, const Vec4* position)
{
    *out = Matrix{};
    out->m[3][3] = 1.0f;
    Matrix_t_operatorAssign_004ADEE0(out, RootMatrix(entity));
    *(Vec4*)out->m[3] = *position;
}

// Body state handler while the ped uses an object: keeps the object's and the held item's animations in
// step with the body and caps the object's use delay. Leaves the state when the object has no user.
// @fn 0x00511F40 void(ecx)
extern "C" void CPed_UpdateBodyUse_00511F40(CPed* self)
{
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    CAnimBlendAssociation* anim = PlayingAnim(BodyAnim(self));
    CAnimBlendAssociation_SetFinishCallback_004AADD0(anim, (word_t)OnUseEnd_005116B0, (word_t)self);

    CPedBodyAnim_t* bodyAnim = BodyAnim(self);
    CUseable* useable = (CUseable*)self->useable;
    if (bodyAnim->currentState == BODY_STATE_USE && bodyAnim->animIds[BODY_STATE_USE] < ANIM_USE_FIRST_UNTIMED && useable) {
        if (!useable->user) {
            CPedBodyAnim_t_SetStateStand1_0048DC10(bodyAnim, ANIM_NONE);
            CPedBodyAnim_t_TryChangeState_0048F5D0(BodyAnim(self), 0);
            if (item) {
                CCollectable_StopAnim_00527140(item);
            }
            return;
        }

        // The use takes effect at the latest one second before the animation ends.
        float duration = ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
        float* useDelay = &((CUseableTypeData*)useable->typeData)->useDelay;
        if (duration < *useDelay) {
            float latest = (float)(duration - 1.0);
            *useDelay = latest > 0.0f ? latest : 0.0f;
        }

        if (*useDelay <= anim->currentTime) {
            if (!(self->pedFlags & 1)) {
                CallThis<void>(VFUNC(self->useable, 0x7C), self->useable);
                CPed_SetPedFlag_004F95C0(self, 1, 1);
            }
        } else {
            CPed_SetPedFlag_004F95C0(self, 1, 0);
        }

        CAnimBlendAssociation* useableAnim = (CAnimBlendAssociation*)((CUseable*)self->useable)->animAssociation;
        if (useableAnim) {
            CAnimBlendAssociation_SetCurrentTime_004AAA10(useableAnim, anim->currentTime);
        }
    }

    if (item && item->animAssociation) {
        CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)item->animAssociation, anim->currentTime);
        CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)item->animAssociation, 0.0f, 0);
        CCollectable_UpdateAnimation_00526CA0(item);
    }
    if (self->classFlags != CLASS_PLAYER) {
        CPed_StopTorsoAction_004FE010(self, 1);
    }
    Physics(self)->velocity[0] = 0.0f;
    Physics(self)->velocity[2] = 0.0f;
    CPed_SetCombatStanceTimer_00503280(self, 0);
}

// The landing animation after a fall has ended: the ped stays down, dead or stunned depending on it.
// @fn 0x00512120 void(s0,s1)
extern "C" void OnFallLandEnd_00512120(void* anim, CPed* ped)
{
    (void)anim;
    CPed_SetPedFlag_004F95C0(ped, 0x100, 0);
    ped->flags &= ~1u;

    int32_t animId = CurrentAnimId(BodyAnim(ped));
    uint8_t alreadyTurned = AT(uint8_t, BodyAnim(ped), 0x1A5);

    if (animId == ANIM_FALL_LAND_5AD || animId == ANIM_FALL_LAND_5AC || animId == ANIM_FALL_LAND_5AB || animId == ANIM_FALL_LAND_5AE) {
        float offset = GetFallLandHeadingOffset_00512710(animId);
        SetHeading(ped, ped->heading + offset);
        CPed_CalcGroundSlope_004FFA90(ped);
        AT(float, ped, 0x440) = AT(float, ped, 0x43C);
        AT(float, ped, 0x44C) = AT(float, ped, 0x448);
        CPed_UpdateLiesForwards_005118E0(ped);
        CPedBodyAnim_t_SetStateFallDie_0048CF40(BodyAnim(ped), ANIM_NONE);
        CPedBodyAnim_t_TryChangeState_0048F5D0(BodyAnim(ped), 1);
        UpdateAnimNow(ped);
    }

    if (!alreadyTurned && (animId == ANIM_FALL_LAND_5A9 || animId == ANIM_FALL_LAND_5A8)) {
        CPed_TurnBy180_004F8020(ped, 1);
        CPed_CalcGroundSlope_004FFA90(ped);
        AT(float, ped, 0x440) = AT(float, ped, 0x43C);
        AT(float, ped, 0x44C) = AT(float, ped, 0x448);
        CPedBodyAnim_t_SetStateFallStun_0048CE90(BodyAnim(ped), ANIM_NONE);
        CPedBodyAnim_t_TryChangeState_0048F5D0(BodyAnim(ped), 1);
        UpdateAnimNow(ped);
        AT(uint8_t, BodyAnim(ped), 0x1A5) = 1;
    }
}

// Starts pushing the ped away from `from`, `distance` far within `duration` seconds. Does nothing while a
// push is running, or when the ped is down or in one of the body states 27 to 2F.
// @fn 0x00513F50 void(ecx,s0,s1,s2)
extern "C" void CPedPushback_t_Start_00513F50(CPedPushback_t* self, const Vec4* from, float duration, float distance)
{
    if (self->active) {
        return;
    }
    CPedBodyAnim_t* bodyAnim = BodyAnim(self->ped);
    int32_t isDown = CPedBodyAnim_t_IsFallenOrDying_00427261(bodyAnim);
    int32_t state = bodyAnim->currentState;
    if (isDown || (state >= BODY_STATE_GRAPPLE_FIRST && state <= BODY_STATE_GRAPPLE_LAST)) {
        return;
    }

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, Position(self->ped), from);
    direction.y = 0.0f;
    Vec3Normalise_0041A840(&direction);

    self->active = true;
    *(Vec4*)self->direction = direction;
    AT(float, self, 0x18) = duration;  // the time left
    self->speed = distance / duration;
}

// Moves a pushed ped one step, unless something stands in the way, and ends the push when its time is over.
// @fn 0x00514010 void(ecx)
extern "C" void CPedPushback_t_Update_00514010(CPedPushback_t* self)
{
    if (!self->active) {
        return;
    }
    float frameTime = g_FrameTime_006ECE68;
    if (!(frameTime > 0.0f)) {
        frameTime = 0.0001f;
    }

    Vec4 step;
    Vec4 target;
    Vec3_Scale_0060D860(&step, self->direction, self->speed * frameTime);
    Vec3_Add_0060D800(&target, Position(self->ped), &step);  // target.w stays unset, as in the original

    // Test a line at knee height from the old to the new position.
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    Vec4 kneeHeight = {0.0f, 0.6f, 0.0f, 0.0f};
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, Position(self->ped), &kneeHeight);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &target, &kneeHeight);
    AT(Vec4, &line, 0x00) = start;
    ColLine_t_UpdateDirection_00414CD0(&line);
    AT(Vec4, &line, 0x10) = end;
    ColLine_t_UpdateDirection_00414CD0(&line);
    if (!ColLine_t_TestLineClear_004D6730(&line, 0x210)) {
        CPed_SetPosition_00506AE0(self->ped, &target, 1);
        CColData_UpdateFromMatrix_004D1FE0(ColData(self->ped));
    }

    float timeLeft = AT(float, self, 0x18) - frameTime;
    AT(float, self, 0x18) = timeLeft;
    self->active = timeLeft >= 0.0f;
}

// Plays the wire mesh rattle whenever the climbing animation passes its middle or its end, forwards or backwards.
// @fn 0x005143E0 void(s0)
extern "C" void PlayClimbMeshSound_005143E0(CPed* ped)
{
    const float halfWay = 0.512741f;

    CPedBodyAnim_t* bodyAnim = BodyAnim(ped);
    CAnimBlendAssociation* anim = PlayingAnim(bodyAnim);
    if (!bodyAnim->m_blendDone) {
        return;
    }

    float totalTime = ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
    float now = anim->currentTime / totalTime;
    float before = anim->currentTime - anim->timeStep;
    before = before / totalTime;

    bool passed;
    if (before < now) {
        passed = (now >= 0.0f && before < 0.0f) || (now >= halfWay && before < halfWay);
    } else {
        passed = (now <= 1.0f && before > 1.0f) || (now <= halfWay && before > halfWay);
    }
    if (passed) {
        cDMAudio_PlayEnvSoundAtPosition_00420776(&Position(ped)->x, 3, "WIREMESH", -1, -1);
    }
}

// The ped has swung over the top of a fence: puts it where the animation left its root bone, turns it round
// and, if the fence is within reach, goes on climbing down it.
// @fn 0x00514A50 void(s0,s1)
extern "C" void OnClimbTopMountEnd_00514A50(void* anim, CPed* ped)
{
    (void)anim;
    CallThis<void>(VFUNC(ped->physics, 0x44), ped->physics);

    Vec4 bone = {0.0f, 0.0f, 0.0f, 0.0f};
    Hierarchy_t_GetBoneTransform_005BB8C0(Clump(ped), BONE_ROOT, nullptr, &bone.x);
    Vec4 position = *Position(ped);
    float heading = ped->heading;
    position.y = position.y + bone.y;
    bone.y = 0.0f;
    float distance = Vec3_Length_0060DA40(&bone);
    MoveAlong(&position, DegreesToRadians(heading), distance);
    CAutoPed_SetPositionPushPeds_00520390(ped, &position, 1);
    SetHeading(ped, (float)(heading + 180.0));

    CPedBodyAnim_t_SetBodyState_0048C950(BodyAnim(ped), BODY_STATE_CLIMB_MOVE, ANIM_CLIMB_48C);
    CPedBodyAnim_t_TryChangeState_0048F5D0(BodyAnim(ped), 1);
    UpdateAnimNow(ped);

    ColResult_t wall;
    ColResult_t_Constructor_004DEB10(&wall);
    Vec4 ahead = *Forward(ped);
    Vec3_Scale_0060D860(&ahead, &ahead, 0.5f);
    if (IsPathBlocked_00516D90(ped, &ahead, 0.9f, &wall, 0)) {
        StartClimb_005146F0(&wall, true, ped);
    }
}

// The ped has climbed over a fence: puts it 0.8 further on, turned round, and starts the climb down.
// @fn 0x00514C40 void(s0,s1)
extern "C" void OnClimbFenceOverEnd_00514C40(void* anim, CPed* ped)
{
    (void)anim;
    Vec4 position = *Position(ped);
    float heading = ped->heading;
    MoveAlong(&position, DegreesToRadians(heading), 0.8f);
    CAutoPed_SetPositionPushPeds_00520390(ped, &position, 1);
    SetHeading(ped, (float)(heading + 180.0));

    CPedBodyAnim_t_SetBodyState_0048C950(BodyAnim(ped), BODY_STATE_CLIMB_MOVE, ANIM_CLIMB_48C);
    CPedBodyAnim_t_TryChangeState_0048F5D0(BodyAnim(ped), 1);
    UpdateAnimNow(ped);
}

// The ped has climbed off at the top: puts it where the animation left its root bone and lets it stand.
// @fn 0x00514D50 void(s0,s1)
extern "C" void OnClimbTopDismountEnd_00514D50(void* anim, CPed* ped)
{
    (void)anim;
    Vec4 bone = {0.0f, 0.0f, 0.0f, 0.0f};
    Hierarchy_t_GetBoneTransform_005BB8C0(Clump(ped), BONE_ROOT, nullptr, &bone.x);
    Vec4 position = *Position(ped);
    g_ClimbDismountFrom_007587CC = position;
    float heading = ped->heading;
    float boneHeight = position.y + bone.y;
    position.y = (float)(boneHeight - (double)0.897f);  // from the root bone down to the feet
    bone.y = 0.0f;
    float distance = Vec3_Length_0060DA40(&bone);
    MoveAlong(&position, DegreesToRadians(heading), distance);
    CAutoPed_SetPositionPushPeds_00520390(ped, &position, 1);
    g_ClimbDismountTo_007587DC = position;
    NullStub_004E1150();  // a debug line from the old to the new position, compiled out

    CPedBodyAnim_t_SetStateStand1_0048DC10(BodyAnim(ped), ANIM_NONE);
    CPedBodyAnim_t_TryChangeState_0048F5D0(BodyAnim(ped), 1);
    UpdateAnimNow(ped);
    StopClimbing_00514240(ped);
}

// The ped has climbed off at the bottom and stands. Animation 487 ends turned round and away from the fence,
// so the ped is moved to its root bone first.
// @fn 0x00514EE0 void(s0,s1)
extern "C" void OnClimbBaseDismountEnd_00514EE0(void* anim, CPed* ped)
{
    (void)anim;
    float heading = ped->heading;
    bool turnsRound = CurrentAnimId(BodyAnim(ped)) == ANIM_CLIMB_BASE_DISMOUNT_487;
    if (turnsRound) {
        Vec4 position = *Position(ped);
        Vec4 bone = {0.0f, 0.0f, 0.0f, 0.0f};
        Hierarchy_t_GetBoneTransform_005BB8C0(Clump(ped), BONE_ROOT, nullptr, &bone.x);
        heading = (float)(heading + 180.0);
        float boneHeight = position.y + bone.y;
        position.y = (float)(boneHeight - (double)0.897f);  // from the root bone down to the feet
        bone.y = 0.0f;
        float distance = Vec3_Length_0060DA40(&bone);
        MoveAlong(&position, DegreesToRadians(heading), distance);
        CAutoPed_SetPositionPushPeds_00520390(ped, &position, 1);
        SetHeading(ped, heading);
    }

    if (CurrentAnimId(BodyAnim(ped)) != ANIM_CLIMB_BASE_DISMOUNT_485 && turnsRound) {
        CPedBodyAnim_t_SetStateStand1_0048DC10(BodyAnim(ped), ANIM_NONE);
        CPedBodyAnim_t_TryChangeState_0048F5D0(BodyAnim(ped), 1);
    } else {
        CPedBodyAnim_t_SetStateStand1_0048DC10(BodyAnim(ped), ANIM_NONE);
    }
    UpdateAnimNow(ped);
    StopClimbing_00514240(ped);
}

// Whether the ped may start to crawl here: on the ground, nothing low within 1.5 ahead, and room for the
// crawling shape. Callers also pass a direction, which is not used.
// @fn 0x005158F0 al(s0,s1)
extern "C" bool CanEnterCrawlSpace_005158F0(CPed* ped, const Vec4* direction)
{
    (void)direction;
    if (!g_CrawlingAllowed_007587ED) {
        return false;
    }
    if (!Physics(ped)->hasGroundContact) {
        return false;
    }

    Vec4 offset = {0.0f, 0.3f, 0.0f, 0.0f};
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, Position(ped), &offset);
    offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, Forward(ped), 1.5f);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &start, &offset);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    if (ColLine_t_HitAllDefault_004D6700(&line)) {
        return false;
    }
    return CanFitCrawl_00515840(ped);
}

// A point next to the ped's origin: 0.05 along its x axis, 0.2 up and 0.1 ahead. Returns `out`.
// Weapons eject their shells from here while the ped crawls.
// @fn 0x00515A00 eax(s0,s1)
extern "C" Vec4* GetCrawlProbe_00515A00(Vec4* out, CPed* ped)
{
    *out = *Position(ped);
    Vec4 right = *Right(ped);
    Vec4 up = *Up(ped);
    Vec4 forward = *Forward(ped);

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &right, 0.05f);
    Vec3_Add_0060D800(out, out, &offset);
    offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &forward, 0.1f);
    Vec3_Add_0060D800(out, out, &offset);
    offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &up, 0.2f);
    Vec3_Add_0060D800(out, out, &offset);
    return out;
}

// Height of the player's bone 1001 above the origin, measured once and then kept. While 0076E9D0 is set and
// the player's field 1010 is 1, an extra height is added, scaled by how far the player has faded.
// @fn 0x00515B80 st0()
extern "C" float GetPlayerBodyBoneHeight_00515B80()
{
    CPlayer* player = g_Player_00789490;
    if (!(g_BodyBoneHeightReady_007587F4 & 1)) {
        g_BodyBoneHeightReady_007587F4 |= 1;
        const Vec4* origin = Position(player);
        Frame_t* bone = CPed_GetBoneNode_004F7E00(player, BONE_BODY);
        UpdateWorldMatrix(bone);
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, Row(&bone->world, 3), origin);
        g_BodyBoneHeight_007587F0 = offset.y;
    }

    if (!g_CrawlCameraEffects_0076E9D0 || AT(int32_t, player, 0x1010) != 1) {
        return g_BodyBoneHeight_007587F0;
    }
    int32_t fade = AT(uint8_t, player, 0xF8);  // the low byte of fadeAlpha
    float scale = 1.0f;
    if (fade < 100) {
        scale = (float)(fade / 100.0);
    }
    return (float)((double)g_BodyBoneHeightExtra_0076E9DC * scale + g_BodyBoneHeight_007587F0);
}

// Puts the ped into the crawling state. `instant` skips the getting-down animation and its effects.
// @fn 0x00515C60 void(s0,s1:b)
extern "C" void StartCrawl_00515C60(CPed* ped, uint8_t instant)
{
    CPedBodyAnim_t_SetBodyState_0048C950(BodyAnim(ped), BODY_STATE_CRAWL, ANIM_NONE);
    CPedBodyAnim_t_TryChangeState_0048F5D0(BodyAnim(ped), 0);
    if (instant == 1) {
        BodyAnim(ped)->m_blendDone = 1;
        UpdateAnimNow(ped);
    }
    CPedBodyAnim_t_ChangeState_0048E970(BodyAnim(ped), 0);
    if (!instant) {
        CPedBodyAnim_t* bodyAnim = BodyAnim(ped);
        AT(uint8_t, ped, 0x224) = 1;  // getting down to crawl
        CAnimBlendAssociation_SetFinishCallback_004AADD0(PlayingAnim(bodyAnim), (word_t)OnEnterCrawl_005154A0, (word_t)ped);
        CPed_SetCollisionShape_004F9130(ped, COLLISION_SHAPE_CRAWL);
    }
    if (ped->classFlags == CLASS_PLAYER && ReturnFalse_005D13C0()) {
        AT(uint32_t, ped, 0x111C) |= 0x8000040;  // CPlayer::playerFlags
    }
    if (!instant) {
        if (g_CrawlCameraEffects_0076E9D0) {
            ShakeCameraForCrawl_005157D0();
        }
        CPed_StopTorsoAction_004FE010(ped, 0);
    }
    CallThis<void>(VFUNC(ped, 0x1B8), ped, Position(ped), (int32_t)1);
}

// The player asks to crawl: starts it if allowed here, or finishes getting down at once if already doing so.
// @fn 0x00516190 void(s0)
extern "C" void TryEnterCrawl_00516190(CPed* ped)
{
    if (!CPlayer_IsWeaponSlotEnabled_00599EA0(WEAPON_SLOT_CRAWL)) {
        return;
    }
    if (ped->classFlags != CLASS_PLAYER) {
        return;
    }
    CPedBodyAnim_t* bodyAnim = BodyAnim(ped);
    if (CurrentAnimId(bodyAnim) == ANIM_CRAWL_7FB && !bodyAnim->m_blendDone) {
        return;
    }
    if (AT(uint8_t, ped, 0x224)) {
        OnEnterCrawl_005154A0(bodyAnim->m_pCurAnim, ped);
        return;
    }

    Vec4 direction = *Forward(ped);
    Vec3_Scale_0060D860(&direction, &direction, 1.0f);
    if (ped->pedState != PED_STATE_CRAWL && !IsCrawlingAfterDive_00515260(ped) && CanEnterCrawlSpace_005158F0(ped, &direction)) {
        StartCrawl_00515C60(ped, 0);
        CPed_SetPedState_004F84F0(ped, PED_STATE_CROUCH);
    }
}

// Toggles crouching: gets up when crouched, else crouches unless the ped runs, jumps, hugs a wall, crawls or
// is pushing forwards or backwards.
// @fn 0x00516960 void(s0)
extern "C" void TryStartCrouch_00516960(CPed* ped)
{
    CPedBodyAnim_t* bodyAnim = BodyAnim(ped);
    int32_t state = bodyAnim->currentState;
    if (state == BODY_STATE_CRAWL || (state >= BODY_STATE_JUMP_FIRST && state <= BODY_STATE_JUMP_LAST)) {
        return;
    }

    if (ped->pedState == PED_STATE_CROUCH) {
        if (!CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(bodyAnim)) {
            return;
        }
    } else {
        if (CPedBodyAnim_t_IsSprinting_004891D0(bodyAnim) || CPedBodyAnim_t_IsRunning_004757C0(BodyAnim(ped))) {
            return;
        }
        bodyAnim = BodyAnim(ped);
        if (CPedBodyAnim_t_IsInWallState_00402B00(bodyAnim) || (ped->pedFlags & 8) || CPedBodyAnim_t_IsJumping_00402500(bodyAnim)) {
            return;
        }
        if (!(fabs(ped->moveY) < (double)0.8f)) {
            return;
        }
        ShakeCameraForCrouch_005163B0();
        if (!(uint8_t)CPed_IsCrouching_004F8D70(ped)) {
            SetCrouchIdleAnim_00516830(BodyAnim(ped), ANIM_NONE);
            CPedBodyAnim_t_ChangeState_0048E970(BodyAnim(ped), 0);
            CPed_SetCombatStanceTimer_00503280(ped, 0);
            if (ped->pedState == PED_STATE_DIVE) {
                CPedBodyAnim_t_SetBodyState_0048C950(BodyAnim(ped), BODY_STATE_CROUCH_IDLE, ANIM_NONE);
            }
            CPed_SetPedState_004F84F0(ped, PED_STATE_CROUCH);
            CPed_SetCollisionShape_004F9130(ped, COLLISION_SHAPE_CROUCH);
            return;
        }
        bodyAnim = BodyAnim(ped);
    }

    if (EndCrouch_00516850(bodyAnim)) {
        ShakeCameraForCrouch_005163B0();
    }
}

// Tests a line at `height` above the ped's origin, twice `direction` long. `backwards` = 1 tests it from the
// far end towards the ped. The hit goes to `result`.
// @fn 0x00516D90 al(s0,s1,s2,s3,s4)
extern "C" bool IsPathBlocked_00516D90(CPed* ped, const Vec4* direction, float height, ColResult_t* result, int32_t backwards)
{
    Vec4 position = *Position(ped);
    Vec4 up = {0.0f, height, 0.0f, 0.0f};
    Vec4 ahead = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&ahead, direction, 2.0f);
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, &position, &up);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &start, &ahead);
    if (backwards == 1) {
        Vec4 nearEnd = start;
        start = end;
        end = nearEnd;
    }
    return CPed_LineTestBlocked_004FB210(ped, &start, &end, result, 0, false) != 0;
}

// The getting-up animation after a dive has ended. With weapon slot 7 selected the ped is also moved a
// quarter unit ahead if the standing shape fits there.
// @fn 0x005171B0 void(s0,s1)
extern "C" void OnDiveUpEnd_005171B0(void* anim, CPed* ped)
{
    (void)anim;
    BodyAnim(ped)->m_blendDone = 1;
    BodyAnim(ped)->m_skipBlend = 0;
    FinishDive_00516F90(ped);

    CPlayer* player = g_Player_00789490;
    CPlayer_ChooseAction_005A4080(player, 0);
    if (player->selectedWeaponSlot != 7) {
        return;
    }

    Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&step, Forward(ped), 0.25f);
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&position, Position(ped), &step);

    Matrix testMatrix;
    MatrixAt(&testMatrix, ped, &position);
    if (!CPed_IsTransitionShapeBlockedAt_004F9260(ped, TRANSITION_SHAPE_CROUCH_STAND, &testMatrix)) {
        Matrix target;
        MatrixAt(&target, ped, &position);
        CPed_BlendToMatrix_00506F50(ped, &target, 0.0f, 0, 0, 1);
        CPed_UpdateMatrixBlend_004FEEF0(ped);
        CallThis<void>(VFUNC(ped->physics, 0x3C), ped->physics);
        ColData(ped)->useBoxTest = 0;
    }
    CPlayer_ChooseAction_005A4080(player, 1);
}

// Shortens the jumping shape's line so that it ends at the lower foot. Phase 0 is the start of the jump,
// 1 the glide, 2 the landing.
// @fn 0x00517E80 void(s0,s1)
extern "C" void ProcessJumpPhase_00517E80(CPed* ped, int32_t phase)
{
    if (ped->collisionShape != COLLISION_SHAPE_JUMP) {
        return;
    }
    ColLineList_t_GetLine_004DB020(ColData(ped)->instance->lines, 0);  // result unused
    CallThis<void>(VFUNC(ped, 0x50), ped, (int32_t)0);

    Frame_t* foot = CPed_GetBoneNode_004F7E00(ped, BONE_FOOT_A);
    Frame_t* otherFoot = CPed_GetBoneNode_004F7E00(ped, BONE_FOOT_B);
    UpdateWorldMatrix(foot);
    UpdateWorldMatrix(otherFoot);
    if (!(otherFoot->world.m[3][1] > foot->world.m[3][1])) {
        foot = otherFoot;
    }
    UpdateWorldMatrix(foot);
    float footHeight = foot->world.m[3][1];

    const ColLine_t* worldLine = (const ColLine_t*)ColLineList_t_GetLine_004DB020(ColData(ped)->instance->lines, 0);
    float length = worldLine->Start.y - footHeight;
    ColLine_t* line = (ColLine_t*)ColLineList_t_GetLine_004DB020(ColData(ped)->archetype->lines, 0);
    float endHeight = line->Start.y - length;

    if (phase == 0) {
        if (!(endHeight > 0.6f)) {
            return;
        }
        line->End.y = endHeight;
    } else if (phase == 1 || phase == 2) {
        line->End.y = line->End.y > 0.05f ? endHeight : 0.0f;
    } else {
        return;
    }
    CColData_UpdateFromMatrix_004D1FE0(ColData(ped));
}

// Handles this frame's collision contacts. Contacts that are filtered out are marked as ignored; the others
// are counted as solid or without response and resolved. Returns 0 when any contact counted, else 1.
// @fn 0x004F6EB0 eax(ecx,s0)
extern "C" int32_t CCharacter_HandleContacts_004F6EB0(CCharacter* self, word_t unused)
{
    (void)unused;
    int32_t silentCount = 0;
    int32_t solidCount = 0;
    bool touchesPed = false;
    // A crawling ped ignores floors and ceilings.
    bool isCrawling = (self->classFlags & 7) == 7 && AT(int32_t, self, 0x6EC) == COLLISION_SHAPE_CRAWL;

    if (HasAnyContacts_004D0E70()) {
        if (HasSphereContacts_004DB590()) {
            for (uint32_t i = 0; i < GetSphereContactCount_00434A82(); i++) {
                if (CCharacter_IsPlayerTouchingPed_004F65C0(self, g_SphereContacts_00705140[i])) {
                    touchesPed = true;
                }
            }
            for (uint32_t i = 0; i < GetSphereContactCount_00434A82(); i++) {
                ColResult_t* contact = g_SphereContacts_00705140[i];
                CEntity_FilterContact_004E1DE0(self, contact);
                if (isCrawling && (contact->normal.y > 0.5f || contact->normal.y < -0.8f)) {
                    contact->hitShapeType = HIT_SHAPE_IGNORED;
                }
                if (contact->hitShapeType == HIT_SHAPE_IGNORED) {
                    continue;
                }
                if (contact->hitKind == HIT_KIND_ENTITY) {
                    CCharacterPhysics* physics = Physics((CEntity*)contact->entity);
                    if (physics && ((CPhysicsTypeData*)physics->typeData)->immovable) {
                        contact->noResponse = 1;
                    }
                }
                if (contact->noResponse) {
                    silentCount++;
                } else {
                    solidCount++;
                }
            }
        }
        CEntity_ResolveSphereContacts_004E2D80(self, &silentCount, &solidCount);
        if (silentCount != 0 || solidCount != 0) {
            return 0;
        }
        if (touchesPed) {
            return 1;
        }
    }
    if (self->classFlags == CLASS_PLAYER) {
        AT(int32_t, self, 0x12FC) = 0;
    }
    return 1;
}
