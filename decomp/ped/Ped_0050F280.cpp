// Ped body states: the per-frame handlers for falling, climbing, crouching, crawling and diving, the
// helpers that enter and leave those states, and a few lookups on hit and fall animations.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableResponder.h"
#include "mh2/classes/CCollectableResponderInterface.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PlayerCamera_t.h"

extern "C" {
// Animation finish callbacks
void OnFallGetupEnd_0050DD00(void* anim, CPed* ped);
void OnWallPeekEnd_0050DDE0(void* anim, CPed* ped);
void OnTorsoDamageEnd_0050E140(void* anim, CPed* ped);
void OnDieEnd_00510DF0(void* anim, CPed* ped);
void OnFallLandEnd_00512120(void* anim, CPed* ped);
void OnFallLandWithPlayerEnd_004F7E60(void* anim, CPed* ped);
void OnClimbTopMountEnd_00514A50(void* anim, CPed* ped);
void OnClimbFenceOverEnd_00514C40(void* anim, CPed* ped);
void OnClimbTopDismountEnd_00514D50(void* anim, CPed* ped);
void OnClimbBaseDismountEnd_00514EE0(void* anim, CPed* ped);
void OnCrouchDownEnd_005162F0(void* anim, CPed* ped);

void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t a2);

CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
void CPedBodyAnim_t_SetStateMove1_0048CA20(CPedBodyAnim_t* self, int32_t animId);
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
bool AreBothAnimsPlaying_00515340(CPed* ped);

void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
void CPed_SetPedState_004F84F0(CPed* self, int32_t state);
void CPed_ResetPedState_004F8500(CPed* self);
void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape);
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t a1);
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t a1);
void CPed_LeaveWallCover_00505360(CPed* self, int32_t a1, int32_t a2);
bool CPed_IsTransitionShapeBlocked_004F91C0(CPed* self, int32_t shape);
bool CPed_IsTransitionShapeBlockedByWorld_004F9220(CPed* self, int32_t shape);
bool CPed_IsTransitionShapeBlockedAtNoFilter_004F92E0(CPed* self, int32_t shape, const Matrix* at);
bool CPed_IsCrouching_004F8D70(CPed* self);
bool CPed_TakeWeaponFlagNote_004F94B0(CPed* self);
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
int32_t CPed_IsHoldingRealItem_004F8A80(CPed* self);
int32_t CPed_IsHoldingItemType6_004F8AA0(CPed* self);
int32_t CPed_HasFirearm_004F89A0(CPed* self);
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
void CCollectable_EnableLightCone_005271F0(CCollectable* self);
bool HasRoomToStand_00515240(CPed* ped);

void CPlayer_TryEndCrouch_00599140(CPlayer* self);
void CPlayer_ReleaseWeaponSwitch_00599D80(CPlayer* self, int32_t animate);
void CPlayer_FreeHands_005A6200(CPlayer* self, int32_t a1);  // a1 = 1: puts the weapon away and holds inventory switches
void SetSneakNoise_005162B0(CPed* ped, bool sneaking);

void CColData_CollideAllEntities_004D0F00(CColData* self);
void CColData_ComputeLocalBox_004D1700(CColData* self);
void CColData_UpdateFromMatrix_004D1FE0(CColData* self);
void CCharacterPhysics_ClearHitHistory_0058B910(CCharacterPhysics* self);

void PlayerCamera_t_StartShake_00590F60(PlayerCamera_t* self, int32_t frames, float amplitude);
void StartDefaultCameraShake_00411CDB();
word_t cDMAudio_PlayOneShot_004C5400(word_t entityId, word_t sound, float a3);
uint8_t ReturnFalse_005D13C0();

void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* other);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);

extern CPlayer* g_Player_00789490;
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_CrawlSoundCountdown_0069ADA0;
extern float g_CrawlShakeFrames_0076E9D4;
extern float g_CrawlShakeAmplitude_0076E9D8;
extern uint8_t g_PlayerCamera_0076F240[];  // PlayerCamera_t
extern float g_CrouchCameraHeight_0076F854;
}
// @abi 0x004AADD0 void(ecx,s0,s1)
// @abi 0x004AABA0 void(ecx,s0,s1)
// @abi 0x004179DD eax(ecx)
// @abi 0x0048C950 void(ecx,s0,s1)
// @abi 0x0048CA20 void(ecx,s0)
// @abi 0x0048E970 void(ecx,s0)
// @abi 0x00515340 al(s0)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x004F84F0 void(ecx,s0)
// @abi 0x004F8500 void(ecx)
// @abi 0x004F9130 void(ecx,s0)
// @abi 0x004FE010 void(ecx,s0)
// @abi 0x00503280 void(ecx,s0)
// @abi 0x00505360 void(ecx,s0,s1)
// @abi 0x004F91C0 al(ecx,s0)
// @abi 0x004F9220 al(ecx,s0)
// @abi 0x004F92E0 al(ecx,s0,s1)
// @abi 0x004F8D70 al(ecx)
// @abi 0x004F94B0 al(ecx)
// @abi 0x004F8A20 eax(ecx)
// @abi 0x004F8A80 eax(ecx)
// @abi 0x004F8AA0 eax(ecx)
// @abi 0x004F89A0 eax(ecx)
// @abi 0x004F7E00 eax(ecx,s0)
// @abi 0x00421A6F eax(ecx)
// @abi 0x005271F0 void(ecx)
// @abi 0x00515240 al(s0)
// @abi 0x00599140 void(ecx)
// @abi 0x00599D80 void(ecx,s0)
// @abi 0x005A6200 void(ecx,s0)
// @abi 0x005162B0 void(s0,s1:b)
// @abi 0x004D0F00 void(ecx)
// @abi 0x004D1700 void(ecx)
// @abi 0x004D1FE0 void(ecx)
// @abi 0x0058B910 void(ecx)
// @abi 0x00590F60 void(ecx,s0,s1)
// @abi 0x00411CDB void()
// @abi 0x004C5400 eax(s0,s1,s2)
// @abi 0x005D13C0 al()
// @abi 0x005C0880 void(ecx)
// @abi 0x004ADEE0 eax(ecx,s0)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)

enum {
    CLASS_PLAYER = 0x20F,

    PED_STATE_NONE = 0,
    PED_STATE_CRAWL = 5,
    PED_STATE_CROUCH = 6,
    PED_STATE_DIVE = 8,  // (?)

    COLLISION_SHAPE_STAND = 0,
    COLLISION_SHAPE_CRAWL = 1,
    COLLISION_SHAPE_CROUCH = 2,

    // indexes of CPed::transitionShapes
    TRANSITION_SHAPE_CRAWL = 0,         // (?)
    TRANSITION_SHAPE_CROUCH_STAND = 6,  // (?)

    BODY_STATE_STAND = 0x00,
    BODY_STATE_MOVE1 = 0x06,
    BODY_STATE_CLIMB_IDLE = 0x17,  // (?)
    BODY_STATE_CLIMB_MOVE = 0x18,
    BODY_STATE_GRAB = 0x22,
    BODY_STATE_DIVE_41 = 0x41,
    BODY_STATE_DIVE_42 = 0x42,
    BODY_STATE_CROUCH = 0x44,
    BODY_STATE_CRAWL = 0x45,
    BODY_STATE_CROUCH_IDLE = 0x46,
    BODY_STATE_CROUCH_TURN = 0x47,
    BODY_STATE_CROUCH_TURN_180 = 0x48,
    BODY_STATE_CROUCH_SIDESTEP = 0x49,
    BODY_STATE_CROUCH_UP = 0x4A,  // (?)

    ANIM_CLIMB_IDLE = 0x488,
    ANIM_CLIMB_492 = 0x492,
    ANIM_CLIMB_TOP_DISMOUNT_493 = 0x493,
    ANIM_FALL_LAND_588 = 0x588,
    ANIM_CRAWL_7F2 = 0x7F2,
    ANIM_DIVE_TO_CROUCH = 0x7F4,
    ANIM_CRAWL_7FB = 0x7FB,
    ANIM_CROUCH_AFTER_DIVE = 0x7FE,
    ANIM_CROUCH_SIDESTEP = 0x801,
    ANIM_NONE = 0x820,

    PLAYER_FLAG_100 = 0x100,
    PLAYER_FLAG_WEAPON_SWITCH_HELD = 0x20000000,

    BONE_3E9 = 0x3E9,  // (?) head
};

// Inlined CPedBodyAnim_t::GetActiveAnim: current animation, else the first one blending, else the previous.
static inline CAnimBlendAssociation* GetActiveAnim(CPedBodyAnim_t* bodyAnim)
{
    if (bodyAnim->m_pCurAnim != nullptr) {
        return (CAnimBlendAssociation*)bodyAnim->m_pCurAnim;
    }
    for (int i = 0; i < 4; i++) {
        if (bodyAnim->m_pBlendAnims[i] != nullptr) {
            return (CAnimBlendAssociation*)bodyAnim->m_pBlendAnims[i];
        }
    }
    return (CAnimBlendAssociation*)bodyAnim->m_pPrevAnim;
}

typedef void (*AnimFinishCallback)(void* anim, CPed* ped);

static inline void CallWhenBodyAnimEnds(CPed* ped, AnimFinishCallback callback)
{
    CAnimBlendAssociation_SetFinishCallback_004AADD0(GetActiveAnim(ped->m_pBodyAnim), (word_t)callback, (word_t)ped);
}

// Animation id of the body state the ped is in.
static inline int32_t CurrentBodyAnimId(const CPed* ped)
{
    return ped->m_pBodyAnim->animIds[ped->m_pBodyAnim->currentState];
}

static inline CColData* Collision(CPed* ped)
{
    return (CColData*)ped->collisionObject;
}

static inline CCharacterPhysics* Physics(CPed* ped)
{
    return (CCharacterPhysics*)ped->physics;
}

static inline void Physics_Wake(CCharacterPhysics* physics)
{
    CallThis<void>(VFUNC(physics, 0x3C), physics);
}

static inline void Physics_ZeroVelocity(CCharacterPhysics* physics)
{
    CallThis<void>(VFUNC(physics, 0x44), physics);
}

static inline void FinishWeaponSwitch(CPed* ped)
{
    CallThis<void>(VFUNC(ped, 0x1C4), ped);
}

// Makes the ped solid again after a state that turned its collision off.
static inline void RestoreCollision(CPed* ped)
{
    Collision(ped)->disabled &= 0xFE;
    Collision(ped)->ignoreEntities = 0;
    CColData_CollideAllEntities_004D0F00(Collision(ped));
    AT(int32_t, ped, 0xF38) = 0;  // "collide with peds only", see CPed_SetCollisionShape
}

// Inlined PlayerCamera_t::StartShake, with the kind of shake as an extra argument.
static inline void StartCameraShake(int32_t kind, int32_t frames, float amplitude)
{
    PlayerCamera_t* camera = (PlayerCamera_t*)g_PlayerCamera_0076F240;
    if (camera->shaking == 0 && AT(uint8_t, camera, 0x2E5) == 0) {
        AT(float, camera, 0x18) = 0.0f;
    }
    camera->shaking = kind;
    camera->shakeFramesLeft = frames;
    camera->shakeFramesTotal = (float)frames;
    camera->shakeAmplitude = amplitude;
}

// Body state "getting up after a fall": wakes the physics and makes the ped solid again. Within the last
// half second of the animation the fall itself is over.
// @fn 0x0050F280 void(ecx)
extern "C" void CPed_UpdateBodyFallGetup_0050F280(CPed* self)
{
    CAnimBlendAssociation* anim = GetActiveAnim(self->m_pBodyAnim);
    CAnimBlendAssociation_SetFinishCallback_004AADD0(anim, (word_t)&OnFallGetupEnd_0050DD00, (word_t)self);
    CPed_SetPedFlag_004F95C0(self, 0x400, 0);
    Physics_Wake(Physics(self));
    RestoreCollision(self);
    self->flags &= ~1u;

    float totalTime = ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
    if ((double)totalTime - 0.5 <= (double)anim->currentTime) {
        AT(int32_t, self, 0xF00) = 0;
        AT(float, self, 0x43C) = 0.0f;
        AT(float, self, 0x448) = 0.0f;
    }
}

// Body state "peeking from wall cover": pulling the stick back leaves the wall.
// @fn 0x0050F440 void(ecx)
extern "C" void CPed_UpdateBodyWallPeek_0050F440(CPed* self)
{
    CallWhenBodyAnimEnds(self, &OnWallPeekEnd_0050DDE0);
    CPed_StopTorsoAction_004FE010(self, 0);
    if (self->moveY < -0.9f) {
        CPed_LeaveWallCover_00505360(self, 1, 0);
    }
}

// Torso state "damage".
// @fn 0x00510DA0 void(ecx)
extern "C" void CPed_UpdateTorsoDamage_00510DA0(CPed* self)
{
    CAnimBlendAssociation_SetFinishCallback_004AADD0((CAnimBlendAssociation*)self->m_pTorsoAnim->m_pCurAnim,
                                                     (word_t)&OnTorsoDamageEnd_0050E140, (word_t)self);
    if (CPed_IsHoldingThrowable_004F8A20(self)) {
        // The hit interrupts a throw: CThrowable's slot 5C (005B6CE0) sets its state back to 0.
        CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
        CCollectableResponder* throwable = ((CCollectableResponderInterface*)item)->responder;
        CallThis<void>(VFUNC(throwable, 0x5C), throwable);
    }
    self->flags308 &= ~0xC0u;
}

// Body state "falling, dying or damaged".
// @fn 0x00511EE0 void(ecx)
extern "C" void CPed_UpdateBodyFallDieDamage_00511EE0(CPed* self)
{
    CallWhenBodyAnimEnds(self, &OnDieEnd_00510DF0);
}

// Body state "landing after a fall": stops the horizontal movement.
// @fn 0x00512290 void(ecx)
extern "C" void CPed_UpdateBodyFallLand_00512290(CPed* self)
{
    bool withPlayer = AT(int32_t, self, 0xF34) != 0;
    CallWhenBodyAnimEnds(self, withPlayer ? &OnFallLandWithPlayerEnd_004F7E60 : &OnFallLandEnd_00512120);
    if (CurrentBodyAnimId(self) != ANIM_FALL_LAND_588) {
        CPed_StopTorsoAction_004FE010(self, 1);
    }
    Physics(self)->velocity[0] = 0.0f;
    Physics(self)->velocity[2] = 0.0f;
    self->flags |= 1;
    AT(uint8_t, self, 0x6A8) = 0;  // strength of the hit, set by CPed_ReactToHit
}

// Which kind of blow an attack animation is: 0 or 1 for the listed ones, 3 for all others.
// @fn 0x00512440 eax(s0)
extern "C" int32_t GetAttackKind_00512440(int32_t attackAnim)
{
    switch (attackAnim) {
    case 0x65:
    case 0x79:
    case 0x7A:
    case 0x7B:
    case 0x7C:
    case 0x7D:
    case 0x91:
    case 0x92:
    case 0xA6:
    case 0xB2:
        return 0;
    case 0x6F:
    case 0x87:
    case 0x9C:
        return 1;
    default:
        return 3;
    }
}

// Degrees to turn a ped by when it has landed, because the fall animation ends facing another way.
// @fn 0x00512710 st0(s0)
extern "C" float GetFallLandHeadingOffset_00512710(int32_t fallAnim)
{
    switch (fallAnim) {
    case 0x5AB:
    case 0x68C:
        return 10.0f;
    case 0x5AC:
    case 0x68F:
        return -165.0f;
    case 0x5AD:
    case 0x68E:
        return 130.0f;
    case 0x5AE:
    case 0x68D:
        return -25.0f;
    default:
        return 0.0f;
    }
}

// Strength of an attack: one byte per stage of the combo, 0 for other animations.
// @fn 0x00512880 al(s0,s1)
extern "C" uint8_t GetAttackStrength_00512880(const uint8_t* strengths, int32_t attackAnim)
{
    switch (attackAnim) {
    case 0x65:
    case 0x6F:
        return strengths[0];
    case 0x7D:
    case 0x87:
        return strengths[1];
    case 0x92:
    case 0x9C:
        return strengths[2];
    default:
        return 0;
    }
}

// True unless the first of a set of fall animations is one of these four.
// @fn 0x00512970 al(s0)
extern "C" bool IsOtherFallLaunch_00512970(const int32_t* fallAnims)
{
    int32_t launchAnim = fallAnims[0];
    bool isListed = launchAnim == 0x57A || launchAnim == 0x57E || launchAnim == 0x57D || launchAnim == 0x581;
    return !isListed;
}

// Shakes the camera, less strongly while the player is in animation 492.
// @fn 0x005141C0 void(s0)
extern "C" void ShakeCameraForPlayer_005141C0(PlayerCamera_t* camera)
{
    float amplitude = 0.1f;
    if (CurrentBodyAnimId(g_Player_00789490) == ANIM_CLIMB_492) {
        amplitude = 0.033f;
    }
    PlayerCamera_t_StartShake_00590F60(camera, 85, amplitude);
}

// Animation finish callback: on the ladder, no movement left.
// @fn 0x00514220 void(s0,s1)
extern "C" void OnClimbMountEnd_00514220(void* anim, CPed* ped)
{
    Physics_ZeroVelocity(Physics(ped));
}

// Leaves the climbing state: normal physics, collision and weapon again.
// @fn 0x00514240 void(esi)
extern "C" void StopClimbing_00514240(CPed* ped)
{
    CCharacterPhysics* physics = Physics(ped);
    physics->stepHeight = 0.0f;
    physics->targetHeight = physics->entityMatrix->m[3][1];
    AT(int32_t, physics, 0x88) = 0;  // climbing
    Physics_ZeroVelocity(physics);

    CPed_ResetPedState_004F8500(ped);
    CColData_CollideAllEntities_004D0F00(Collision(ped));
    CColData_CollideAllEntities_004D0F00(Collision(ped));  // twice in the original
    CColData* collision = Collision(ped);
    AT(int32_t, ped, 0xF38) = 0;
    CColData_UpdateFromMatrix_004D1FE0(collision);
    if (ped->classFlags == CLASS_PLAYER) {
        CPlayer_ReleaseWeaponSwitch_00599D80((CPlayer*)ped, 1);
    }
}

// Before climbing: a player with something in hand first puts it away, with the body animation stopped;
// StopClimbing takes it out again. With empty hands the animation runs at normal speed.
// @fn 0x005142B0 void(s0)
extern "C" void PrepareClimb_005142B0(CPed* ped)
{
    if (CPed_IsHoldingRealItem_004F8A80(ped)) {
        if (ped->classFlags == CLASS_PLAYER) {
            CPlayer* player = (CPlayer*)ped;
            player->playerFlags &= ~(uint32_t)PLAYER_FLAG_WEAPON_SWITCH_HELD;
            CPlayer_FreeHands_005A6200(player, 1);
            AT(float, player, 0x1230) = 0.0f;
            CAnimBlendAssociation_SetSpeed_004AABA0(CPedBodyAnim_t_GetCurrentAnim_004179DD(ped->m_pBodyAnim), 0.0f, 0);
            FinishWeaponSwitch(ped);
        }
        return;
    }
    CAnimBlendAssociation_SetSpeed_004AABA0(GetActiveAnim(ped->m_pBodyAnim), 1.0f, 0);
    CPed_StopTorsoAction_004FE010(ped, 0);
}

// The part both ways of getting on a ladder share.
static inline void MountLadder(CPed* ped, AnimFinishCallback callback)
{
    CallWhenBodyAnimEnds(ped, callback);
    CCharacterPhysics* physics = Physics(ped);
    void* zeroVelocity = VFUNC(physics, 0x44);
    AT(int32_t, physics, 0x88) = 1;  // climbing
    CallThis<void>(zeroVelocity, physics);
    CCharacterPhysics_ClearHitHistory_0058B910(physics);
    PrepareClimb_005142B0(ped);
}

// Body state "getting on a ladder at the bottom".
// @fn 0x00514360 void(s0)
extern "C" void UpdateClimbBaseMount_00514360(CPed* ped)
{
    MountLadder(ped, &OnClimbMountEnd_00514220);
}

// Goes from climbing to hanging still.
// @fn 0x005146D0 void(s0)
extern "C" void StopClimbMove_005146D0(CPed* ped)
{
    if (ped->m_pBodyAnim->currentState == BODY_STATE_CLIMB_MOVE) {
        CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BODY_STATE_CLIMB_IDLE, ANIM_CLIMB_IDLE);
    }
}

// Body state "getting off a ladder at the bottom".
// @fn 0x00515070 void(s0)
extern "C" void UpdateClimbBaseDismount_00515070(CPed* ped)
{
    CallWhenBodyAnimEnds(ped, &OnClimbBaseDismountEnd_00514EE0);
    Physics_ZeroVelocity(Physics(ped));
}

// Body state "getting on a ladder at the top".
// @fn 0x005150D0 void(s0)
extern "C" void UpdateClimbTopMount_005150D0(CPed* ped)
{
    MountLadder(ped, &OnClimbTopMountEnd_00514A50);
}

// Body state "getting off a ladder at the top".
// @fn 0x00515150 void(s0)
extern "C" void UpdateClimbTopDismount_00515150(CPed* ped)
{
    if (CurrentBodyAnimId(ped) == ANIM_CLIMB_TOP_DISMOUNT_493) {
        CallWhenBodyAnimEnds(ped, &OnClimbFenceOverEnd_00514C40);
    } else {
        CallWhenBodyAnimEnds(ped, &OnClimbTopDismountEnd_00514D50);
    }
    Physics_ZeroVelocity(Physics(ped));
}

// Animation finish callback: standing up from a crouch is done.
// @fn 0x00515200 void(s0,s1)
extern "C" void OnCrouchUpEnd_00515200(void* anim, CPed* ped)
{
    ped->m_pBodyAnim->m_blendDone = 1;
    ped->m_pBodyAnim->m_skipBlend = 0;
    FinishWeaponSwitch(ped);
    CPed_SetPedState_004F84F0(ped, PED_STATE_NONE);
}

// In ped state 8 but already crawling: the crawl that follows a dive.
// @fn 0x00515260 al(s0)
extern "C" bool IsCrawlingAfterDive_00515260(CPed* ped)
{
    return ped->pedState == PED_STATE_DIVE && ped->m_pBodyAnim->currentState == BODY_STATE_CRAWL;
}

// Puts a crawling ped back on its feet.
// @fn 0x005152B0 void(s0)
extern "C" void StandUp_005152B0(CPed* ped)
{
    CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BODY_STATE_STAND, ANIM_NONE);
    CPedBodyAnim_t_ChangeState_0048E970(ped->m_pBodyAnim, 0);
    CPed_SetCollisionShape_004F9130(ped, COLLISION_SHAPE_STAND);
    RestoreCollision(ped);
    CColData_ComputeLocalBox_004D1700(Collision(ped));
    CPed_SetPedState_004F84F0(ped, PED_STATE_NONE);
    AT(uint8_t, ped, 0x728) = 0;  // the two crawl flags, see UpdateCrawl
    AT(uint8_t, ped, 0x729) = 0;
    if (ped->classFlags == CLASS_PLAYER && ReturnFalse_005D13C0()) {
        ((CPlayer*)ped)->playerFlags |= 0x8000040;
    }
    StartDefaultCameraShake_00411CDB();
}

// Body state "crawl". While one of the crawl flags is set the player makes a sound every 10 updates.
// @fn 0x00515380 void(s0)
extern "C" void UpdateCrawl_00515380(CPed* ped)
{
    CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    if (bodyAnim->animIds[bodyAnim->m_prevState] == ANIM_CRAWL_7F2) {
        bodyAnim->m_blendDone = 1;
    }
    if (ped->classFlags != CLASS_PLAYER) {
        return;
    }
    if (AT(uint8_t, ped, 0x729) != 0 || AT(uint8_t, ped, 0x728) != 0) {
        g_CrawlSoundCountdown_0069ADA0--;
        if (g_CrawlSoundCountdown_0069ADA0 <= 0) {
            cDMAudio_PlayOneShot_004C5400(ped->soundEntityId, 0x14, 0.0f);
            g_CrawlSoundCountdown_0069ADA0 = 10;
        }
    }
}

// Body state "standing up from a crouch".
// @fn 0x00515400 void(s0)
extern "C" void UpdateCrouchUp_00515400(CPed* ped)
{
    CallWhenBodyAnimEnds(ped, &OnCrouchUpEnd_00515200);
}

// Shakes the camera as the player goes down to crawl. Does nothing and returns true if he crawls already.
// @fn 0x005157D0 al()
extern "C" bool ShakeCameraForCrawl_005157D0()
{
    CPed* player = g_Player_00789490;
    if (player->pedState == PED_STATE_CRAWL || IsCrawlingAfterDive_00515260(player)) {
        return true;
    }
    StartCameraShake(1, (int32_t)g_CrawlShakeFrames_0076E9D4, g_CrawlShakeAmplitude_0076E9D8);
    return false;
}

// Tests the crawl shape against the world, and then shape 6 one step ahead of the ped. The answer is true
// when the second one IS blocked: there has to be something low to crawl under.
// @fn 0x00515840 al(s0)
extern "C" bool CanFitCrawl_00515840(CPed* ped)
{
    if (CPed_IsTransitionShapeBlockedByWorld_004F9220(ped, TRANSITION_SHAPE_CRAWL)) {
        return false;
    }
    Matrix ahead = {};
    ahead.m[3][3] = 1.0f;
    Matrix_t_operatorAssign_004ADEE0(&ahead, &((Clump_t*)ped->clump)->rootFrame->local);
    Vec3_Add_0060D800(ahead.m[3], ahead.m[3], ahead.m[2]);
    return CPed_IsTransitionShapeBlockedAtNoFilter_004F92E0(ped, TRANSITION_SHAPE_CROUCH_STAND, &ahead);
}

// @fn 0x00516330 al(s0)
extern "C" bool IsCrouchingNotGrabbing_00516330(CPed* ped)
{
    const CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    bool grabbing = bodyAnim->currentState == BODY_STATE_GRAB || bodyAnim->nextState == BODY_STATE_GRAB;
    return ped->pedState == PED_STATE_CROUCH && !grabbing;
}

// The camera shake that goes with starting to crouch.
// @fn 0x005163B0 void()
extern "C" void ShakeCameraForCrouch_005163B0()
{
    StartCameraShake(3, 50, 0.2f);
}

// Starts turning on the spot while crouching, unless a blend is still going on.
// @fn 0x00516400 void(s0)
extern "C" void StartCrouchTurn_00516400(CPed* ped)
{
    if (AreBothAnimsPlaying_00515340(ped)) {
        return;
    }
    AT(uint32_t, ped, 0x3B0) = g_GameTimeMs_006ECE6C;  // when it began to move
    if (CPed_IsCrouching_004F8D70(ped)) {
        CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BODY_STATE_CROUCH_TURN, ANIM_NONE);
    }
}

// Body state "going down to a crouch".
// @fn 0x00516440 void(s0)
extern "C" void UpdateCrouchDown_00516440(CPed* ped)
{
    if (ped->pedState != PED_STATE_CROUCH) {
        return;
    }
    FinishWeaponSwitch(ped);
    if (!CPed_HasFirearm_004F89A0(ped)) {
        CPlayer_FreeHands_005A6200(g_Player_00789490, 1);  // always the player, whoever crouches
    }
    CallWhenBodyAnimEnds(ped, &OnCrouchDownEnd_005162F0);
    CPed_SetCombatStanceTimer_00503280(ped, 0);
}

// Body state "crouching still": asks for the idle state unless a state that may follow is requested.
// @fn 0x005164C0 void(s0)
extern "C" void UpdateCrouchIdle_005164C0(CPed* ped)
{
    FinishWeaponSwitch(ped);
    switch (ped->m_pBodyAnim->requestedState) {
    case BODY_STATE_STAND:
    case BODY_STATE_MOVE1:
    case BODY_STATE_CROUCH:
    case BODY_STATE_CRAWL:
    case BODY_STATE_CROUCH_TURN:
    case BODY_STATE_CROUCH_TURN_180:
    case BODY_STATE_CROUCH_SIDESTEP:
    case BODY_STATE_CROUCH_UP:
        break;
    default:
        CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BODY_STATE_CROUCH_IDLE, ANIM_NONE);
        break;
    }
    SetSneakNoise_005162B0(ped, false);
}

// Body state "turning while crouched".
// @fn 0x00516520 void(s0)
extern "C" void UpdateCrouchTurn_00516520(CPed* ped)
{
    FinishWeaponSwitch(ped);
    CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BODY_STATE_CROUCH_TURN, ANIM_NONE);
    Vec2 move = {ped->moveX, ped->moveY};
    ped->m_pBodyAnim->m_wantedDirX = move.x;
    ped->m_pBodyAnim->m_wantedDirZ = move.y;
    SetSneakNoise_005162B0(ped, false);
}

// Body state "turning around while crouched".
// @fn 0x00516590 void(s0)
extern "C" void UpdateCrouchTurn180_00516590(CPed* ped)
{
    FinishWeaponSwitch(ped);
    CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BODY_STATE_CROUCH_TURN_180, ANIM_NONE);
    SetSneakNoise_005162B0(ped, false);
}

// Body state "stepping sideways while crouched". Unlike the others it reads the stick before the state is set.
// @fn 0x005165C0 void(s0)
extern "C" void UpdateCrouchSidestep_005165C0(CPed* ped)
{
    FinishWeaponSwitch(ped);
    Vec2 move = {ped->moveX, ped->moveY};
    CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BODY_STATE_CROUCH_SIDESTEP, ANIM_CROUCH_SIDESTEP);
    ped->m_pBodyAnim->m_wantedDirX = move.x;
    ped->m_pBodyAnim->m_wantedDirZ = move.y;
    SetSneakNoise_005162B0(ped, true);
}

// Body state "walking crouched".
// @fn 0x00516630 void(s0)
extern "C" void UpdateCrouch_00516630(CPed* ped)
{
    FinishWeaponSwitch(ped);
    CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BODY_STATE_CROUCH, ANIM_NONE);
    Vec2 move = {ped->moveX, ped->moveY};
    ped->m_pBodyAnim->m_wantedDirX = move.x;
    ped->m_pBodyAnim->m_wantedDirZ = move.y;
    SetSneakNoise_005162B0(ped, true);
}

// Ends the crouch at once if there is room to stand. False if there is none.
// @fn 0x00516850 al(s0)
extern "C" bool EndCrouch_00516850(CPedBodyAnim_t* bodyAnim)
{
    CPed* ped = bodyAnim->m_pPed;
    bool blocked = CPed_IsTransitionShapeBlocked_004F91C0(ped, TRANSITION_SHAPE_CROUCH_STAND);
    AT(uint8_t, ped, 0x225) = 1;  // the camera then uses GetCrawlHeight
    if (blocked) {
        return false;
    }
    bodyAnim->m_blendDone = 1;
    CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BODY_STATE_STAND, ANIM_NONE);
    CPedBodyAnim_t_ChangeState_0048E970(ped->m_pBodyAnim, 0);
    CPed_SetPedState_004F84F0(ped, PED_STATE_NONE);
    CPed_SetCollisionShape_004F9130(ped, COLLISION_SHAPE_STAND);
    return true;
}

// Camera height above a crawling ped: follows a bone during animation 7FB, else a fixed height.
// @fn 0x005168C0 st0(s0)
extern "C" float GetCrawlHeight_005168C0(CPed* ped)
{
    float height;
    if (CurrentBodyAnimId(ped) == ANIM_CRAWL_7FB) {
        Frame_t* root = ((Clump_t*)ped->clump)->rootFrame;
        Frame_t* bone = CPed_GetBoneNode_004F7E00(ped, BONE_3E9);
        if (bone->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(bone);
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, bone->world.m[3], root->local.m[3]);
        height = offset.y;
    } else {
        height = 0.833f;
    }
    return g_CrouchCameraHeight_0076F854 + height;
}

// Stands a crawling ped up if there is room, and switches the light of a type 6 item back on when it was
// on before.
// @fn 0x00516D00 void(s0)
extern "C" void TryStandUp_00516D00(CPed* ped)
{
    if (ped->pedState == PED_STATE_CROUCH) {
        return;
    }
    if (ped->pedState != PED_STATE_CRAWL && !IsCrawlingAfterDive_00515260(ped)) {
        return;
    }
    if (CurrentBodyAnimId(ped) == ANIM_CRAWL_7FB && ped->m_pBodyAnim->m_blendDone == 0) {
        return;
    }
    if (!HasRoomToStand_00515240(ped)) {
        return;
    }
    StandUp_005152B0(ped);
    bool holdsType6 = CPed_IsHoldingItemType6_004F8AA0(ped) != 0;
    bool lightWasOn = CPed_TakeWeaponFlagNote_004F94B0(ped);  // cleared in both cases
    if (holdsType6 && lightWasOn) {
        CCollectable_EnableLightCone_005271F0(CCharacter_GetCurrentInventoryItem_00421A6F(ped));
    }
}

// Ends a dive, in a crouch or on the feet depending on the animation.
// @fn 0x00516F90 void(s0)
extern "C" void FinishDive_00516F90(CPed* ped)
{
    FinishWeaponSwitch(ped);
    if (ped->classFlags == CLASS_PLAYER && (((CPlayer*)ped)->playerFlags & PLAYER_FLAG_100) != 0) {
        CPlayer_TryEndCrouch_00599140((CPlayer*)ped);
    }
    if (CurrentBodyAnimId(ped) == ANIM_DIVE_TO_CROUCH) {
        CPed_SetCollisionShape_004F9130(ped, COLLISION_SHAPE_CROUCH);
        CPed_SetPedState_004F84F0(ped, PED_STATE_CROUCH);
        CPedBodyAnim_t_SetBodyState_0048C950(ped->m_pBodyAnim, BODY_STATE_CROUCH_IDLE, ANIM_CROUCH_AFTER_DIVE);
    } else {
        CPed_ResetPedState_004F8500(ped);
        CPedBodyAnim_t_SetStateMove1_0048CA20(ped->m_pBodyAnim, ANIM_NONE);
    }
    StartDefaultCameraShake_00411CDB();
}

// One of the player camera's heights (?), used by GetCameraParams.
// @fn 0x005170C0 st0()
extern "C" float GetPlayerCameraHeight618_005170C0()
{
    return AT(float, g_PlayerCamera_0076F240, 0x618);
}

// After a dive: carries on crawling, or finishes the dive when no dive state is left.
// @fn 0x005170D0 void(s0)
extern "C" void ProcessDiveEnd_005170D0(CPed* ped)
{
    const CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    if (bodyAnim->currentState == BODY_STATE_CRAWL) {
        CPed_SetPedState_004F84F0(ped, PED_STATE_CRAWL);
        CPed_SetCollisionShape_004F9130(ped, COLLISION_SHAPE_CRAWL);
    } else if (bodyAnim->currentState != BODY_STATE_DIVE_41 && bodyAnim->currentState != BODY_STATE_DIVE_42 &&
               bodyAnim->requestedState != BODY_STATE_DIVE_41 && bodyAnim->requestedState != BODY_STATE_DIVE_42) {
        FinishDive_00516F90(ped);
    }
    if (ped->classFlags == CLASS_PLAYER && ReturnFalse_005D13C0()) {
        ((CPlayer*)ped)->playerFlags |= 0x8000040;
    }
}
