// Animation updates: the climb-over body state, the melee input of the torso, the movement and
// blending of a clump's root bone, the blend of the collected bone rotations, and the step that
// plays an entity's animations and turns their root movement into velocity.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CAnimBlendFrameData_t.h"
#include "mh2/classes/CAnimBlendNode_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/LinkedListNode_t.h"

namespace {

// Body states; the names are the game's own BT_ strings.
enum BodyState : int32_t {
    BT_MOVE1 = 0x06,
    BT_MOVE2 = 0x07,
    BT_DAMAGE = 0x0D,
    BT_COMBAT_STANCE_FIRE2 = 0x1E,
    BT_JUMP_CLIMBOVER = 0x4C,
};

// Body animation ids, named after the table at 00689E78
constexpr int32_t BAT_FIRE_MELEE_QUICK1_FISTS = 0x49C;  // first of one per melee weapon type
constexpr int32_t BAT_PUNCH_COUNTER = 0x4B0;
constexpr int32_t BAT_JUMP_OVER_OBS_RUN = 0x808;
constexpr int32_t BAT_NONE = 0x820;

// Torso states; the names are the game's own TT_ strings.
enum TorsoState : int32_t {
    TT_DEFAULT = 0,
    TT_MELEE_ATTACK1 = 6,
    TT_MELEE_ATTACK2 = 7,
    TT_MELEE_ATTACK3 = 8,
    TT_DROP = 15,
    TT_HOLSTER = 16,
    TT_SELECT = 17,
    TT_BLOCK = 21,
};

// Torso animations, named after the table at 00690DE0. The QUICK and HARD ones are the first of one
// per melee weapon type.
enum TorsoAnim : int32_t {
    TAT_MELEE_ATTACK1_QUICK = 0x65,
    TAT_MELEE_ATTACK1_HARD = 0x6F,
    TAT_PUNCH_COUNTER = 0x79,
    TAT_PUNCH_R_FROMBLOCK = 0x7B,
    TAT_MELEE_ATTACK1_QUICK_START_LEFT = 0x7C,
    TAT_MELEE_ATTACK2_QUICK = 0x7D,
    TAT_MELEE_ATTACK2_HARD = 0x87,
    TAT_MELEE_ATTACK3_QUICK = 0x92,
    TAT_MELEE_ATTACK3_HARD = 0x9C,
};

// CPedTorsoAnim_t::comboStep: odd steps are the quick attacks, even ones the hard attacks.
enum ComboStep : int32_t {
    COMBO_NONE = 0,
    COMBO_ATTACK1_QUICK = 1,
    COMBO_ATTACK1_HARD = 2,
    COMBO_ATTACK2_QUICK = 3,
    COMBO_ATTACK2_HARD = 4,
    COMBO_ATTACK3_QUICK = 5,
    COMBO_ATTACK3_HARD = 6,
    COMBO_NOT_ALLOWED = 7,
};

constexpr uint8_t INPUT_HARD_ATTACK = 2;  // picks the first column of the combo table, which holds the hard attacks

// CAnimBlendAssociation::flags: which part of the root movement moves the entity
enum MovementFlags : uint16_t {
    ANIM_MOVE_XZ = 0x080,
    ANIM_MOVE_Y = 0x100,
};

constexpr uint8_t NODE_HAS_TRANSLATION = 0x02;

// CAnimBlendFrameData_t::flags
constexpr uint32_t FRAME_KEEP_ROTATION = 0x02;
constexpr uint32_t FRAME_KEEP_TRANSLATION = 0x04;

// Flags for the bone updates; the two lowest tell SetBoneTransform what to write.
enum UpdateFlags : uint32_t {
    UPDATE_TRANSLATION = 0x01,
    UPDATE_ROTATION = 0x02,
    UPDATE_ALL_BONES = 0x04,
};

constexpr uint32_t CLASS_CHARACTER = 0x3;
constexpr uint32_t CLASS_PED = 0x7;
constexpr uint32_t CLASS_PLAYER = 0x20F;

constexpr int32_t ACT_STATE_DEAD = 0x1B;       // CAutoPed::actState
constexpr int32_t PROBE_CLIMB_OVER_HIGH = 6;   // CObstacleProbe_t+D0
constexpr int32_t GAME_PLAYING = 1;            // g_GameState (?)

constexpr float NEAR_ZERO = 1e-05f;

// Times of one melee weapon type, for the three blows of a combo.
struct MeleeTiming {
    float unk_00[36];
    float comboExpires[4];     // a new combo may start after this time in the animation
    float queuedBlendTime[4];
    float blendTime[4];
};
MH2_OFFSET(MeleeTiming, comboExpires, 0x90);
MH2_OFFSET(MeleeTiming, queuedBlendTime, 0xA0);
MH2_OFFSET(MeleeTiming, blendTime, 0xB0);
MH2_SIZE(MeleeTiming, 0xC0);

}  // namespace

// Which of the six bare-handed punches the player threw last; part of CPedTorsoAnim_t, at 104.
struct PlayerPunchCombo {
    CPed* ped;
    int32_t lastPunch;  // 1 to 6, 0 none
    int32_t nextPunch;
};
MH2_SIZE(PlayerPunchCombo, 0xC);

extern "C" {
extern int32_t g_GameState_006D3834;
extern float g_FrameTime_006ECE68;  // seconds
extern CPlayer* g_Player_00789490;
extern LinkedListNode_t* g_PedList_00758838;
extern int32_t g_ObstacleSpotKnown_00758800;
extern Vec4 g_ObstacleSpot_00758804;
extern uint8_t g_AiSoundManager_006E4B28[];
extern MeleeTiming g_MeleeTimings_0076E610[];
extern int32_t g_NextComboStep_00659258[][2];  // by the step before and the input
extern Quat g_QuatIdentity_0076CAB0;
extern int32_t g_NumBlendQuats_006EB48C;
extern Quat g_BlendQuats_006EB490[];
extern float g_BlendWeights_006EB468[];

// @abi 0x00489F50 void(ecx,s0,s1)
void CPedBodyAnim_t_UpdateBlend_00489F50(CPedBodyAnim_t* self, int32_t waitForEnd, int32_t instant);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested);
// @abi 0x004AAE50 eax(ecx)
int32_t CAnimBlendAssociation_HasFinished_004AAE50(CAnimBlendAssociation* self);
// @abi 0x004D0EF0 void(ecx)
void CColData_IgnoreNonPedEntities_004D0EF0(CColData* self);
// @abi 0x004D0F00 void(ecx)
void CColData_CollideAllEntities_004D0F00(CColData* self);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004F9410 eax(ecx)
CObstacleProbe_t* CPed_GetObstacleProbe_004F9410(CPed* self);
// @abi 0x005190B0 al(ecx)
bool CObstacleProbe_t_HasPassedObstacle_005190B0(CObstacleProbe_t* self);
// @abi 0x00519060 void(ecx)
void CObstacleProbe_t_Reset_00519060(CObstacleProbe_t* self);
// @abi 0x00518F20 st0(ecx)
float CObstacleProbe_t_GetFloorHeight_00518F20(CObstacleProbe_t* self);
// @abi 0x004F9130 void(ecx,s0)
void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F93A0 eax(ecx)
word_t Sub_004F93A0(CPed* self);
// @abi 0x004F84F0 void(ecx,s0)
void CPed_SetPedState_004F84F0(CPed* self, word_t state);
// @abi 0x004F93D0 al(ecx)
uint8_t Sub_004F93D0(CPed* self);
// @abi 0x004F7020 void(ecx,s0:b)
void CCharacter_UpdateLightingFromGround_004F7020(CPed* self, bool force);
// @abi 0x004F6300 eax(ecx)
word_t Sub_004F6300(CEntity* self);
// @abi 0x00520390 void(ecx,s0,s1)
void CAutoPed_SetPositionPushPeds_00520390(CPed* self, const Vec4* position, int32_t resetPhysics);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005BB930 void(ecx,s0,s1,s2)
void Hierarchy_t_SetBoneTransform_005BB930(Clump_t* clump, int32_t boneId, const Quat* rotation, const Vec4* translation);
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x0058B470 void(ecx,s0)
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);
// @abi 0x0058BC80 void(ecx,s0)
void CPointMassPhysics_ApplyImpulse_0058BC80(CPointMassPhysics* self, const Vec4* impulse);
// @abi 0x004AF8B0 void(ecx,s0)
void SetVectorAt98_004AF8B0(CPointMassPhysics* self, const Vec4* v);
// @abi 0x004C5400 eax(s0,s1,s2)
word_t cDMAudio_PlayOneShot_004C5400(word_t soundEntity, word_t sound, float volume);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CEntity* source, int32_t tag,
                                              int32_t updatePlayerVolume);

// @abi 0x004904E0 void(ecx,s0)
void CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(CPedTorsoAnim_t* self, int32_t resetCC);
// @abi 0x007CE700 eax(ecx)
int32_t CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(CPedTorsoAnim_t* self);
// @abi 0x00490600 eax(ecx)
CWeapon* CPedTorsoAnim_t_GetCurrentWeapon_00490600(CPedTorsoAnim_t* self);
// @abi 0x00491370 eax(ecx)
int32_t CPedTorsoAnim_t_IsInAttackChainWindow_00491370(CPedTorsoAnim_t* self);
// @abi 0x004919C0 eax(ecx,s0,s1,s2)
int32_t CPedTorsoAnim_t_RequestState_004919C0(CPedTorsoAnim_t* self, int32_t state, int32_t anim, int32_t skipBlend);
// @abi 0x00493740 eax(ecx,s0)
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x0048FC80 al()
bool IsLeftMouseButtonUp_0048FC80();
// @abi 0x0042E11D al(ecx)
bool CPed_IsCrawling_0042E11D(CPed* self);
// @abi 0x007CE4D0 al(ecx)
bool PlayerPunchCombo_CanPunch_007CE4D0(PlayerPunchCombo* self);
// @abi 0x00491230 eax(ecx)
int32_t CPedTorsoAnim_t_PickPunchType_00491230(PlayerPunchCombo* self);
// @abi 0x0048FCB0 eax(s0)
int32_t GetPunchAnim_0048FCB0(int32_t punch);
// @abi 0x0048FD10 al(s0,s1)
bool IsPunchAnimOfComboStep_0048FD10(int32_t anim, int32_t comboStep);
// @abi 0x00489320 eax(s0)
int32_t RandomInt_00489320(int32_t limit);
// @abi 0x0048FDE0 st0(ecx)
float CPlayer_GetTargetDistance_0048FDE0(CPlayer* self);
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);

// @abi 0x004AC860 void(ecx,s0,s1,s2)
void CAnimBlendClumpData_t_UpdateAnims_004AC860(CAnimBlendClumpData_t* self, Hierarchy_t* hierarchy, float timeStep,
                                                int32_t updateBones);
// @abi 0x004AD410 void(ecx,s0,s1,s2)
void CAnimBlendNode_t_Evaluate_004AD410(CAnimBlendNode_t* self, Vec4* translation, Quat* rotation, float weight);
// @abi 0x004AD780 al(ecx)
bool CAnimBlendNode_t_NextKeyFrame_004AD780(CAnimBlendNode_t* self);
// @abi 0x004AD220 void(ecx,s0,s1)
void CAnimBlendNode_t_GetEndTranslation_004AD220(CAnimBlendNode_t* self, Vec4* out, float weight);
// Reads the float at +10 of whatever it is given.
// @abi 0x004AB5C0 st0(ecx)
float CAnimBlendHierarchy_t_GetTotalTime_004AB5C0(void* self);
// @abi 0x007D12E0 void(s0,s1,s2:b,s3,s4)
void SetBoneTransform_007D12E0(int32_t boneIndex, Hierarchy_t* hierarchy, uint8_t writeFlags, const Quat* rotation,
                               const Vec4* position);

// @abi 0x0057F720 void(ecx,s0,s1,s2,s3)
void Quat_Set_0057F720(Quat* self, float x, float y, float z, float w);
// @abi 0x0057F740 eax(ecx,s0)
void* Quat_Subtract_0057F740(Quat* self, const Quat* other);
// @abi 0x004AB740 void(ecx)
void Quat_t_Normalize_004AB740(Quat* self);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const Vec4* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x00414BF0 eax(ecx,s0)
Vec4* Vec4_t_Set_00414BF0(Vec4* self, const Vec4* v);
// @abi 0x00414C60 eax(ecx,s0)
Vec4* Vec3ScaleAssign_00414C60(Vec4* self, float scale);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const Vec4* v, float scale);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x004AFA00 eax(s0,s1,s2)
Vec4* VectorDivide_004AFA00(Vec4* out, const Vec4* v, float divisor);
// @abi 0x00489170 st0(ecx)
float Vec2Length_00489170(const Vec2* self);
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(Matrix* self);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
}

// ---- Helpers the compiler inlined ----

static inline Frame_t* RootFrame(const CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame;
}

// One row of a frame's own matrix: 2 the forward direction, 3 the position.
static inline const Vec4* LocalRow(const Frame_t* frame, int32_t row)
{
    return &AT(const Vec4, frame, 0x40 + row * 0x10);
}

// The position of a frame in the world, brought up to date first when needed.
static inline const Vec4* WorldPosition(Frame_t* frame)
{
    if (AT(bool, frame->root, 0x38)) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &AT(const Vec4, frame, 0xB0);
}

static inline CPointMassPhysics* PhysicsOf(const CEntity* entity)
{
    return (CPointMassPhysics*)entity->physics;
}

static inline CColData* CollisionOf(const CEntity* entity)
{
    return (CColData*)entity->collisionObject;
}

static inline bool ExceedsNearZero(float v)
{
    return !(__builtin_fabsf(v) <= NEAR_ZERO);  // also true for NaN, as in the original
}

// Makes a vector one unit long, unless it is practically zero.
static inline void NormalizeSafe(Vec4* v)
{
    if (ExceedsNearZero(v->x) || ExceedsNearZero(v->y) || ExceedsNearZero(v->z)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
        Vec3_Scale_0060D860(v, v, scale);
    }
}

static inline float FrameDelta()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

static inline CAnimBlendAssociation* Next(const CAnimBlendAssociation* anim)
{
    return (CAnimBlendAssociation*)anim->next;
}

static inline CAnimBlendNode_t* NodeOf(const CAnimBlendAssociation* anim, int32_t frame)
{
    return (CAnimBlendNode_t*)anim->nodes + frame;
}

// ---- Climbing over an obstacle ----

// Pushes everybody near the spot behind the obstacle out of the way, mostly in the climbing
// direction. Returns whether there was anybody. (005193C0; the original jumps into it.)
static bool PushPedsFromObstacleSpot(CObstacleProbe_t* probe)
{
    bool pushed = false;
    if (g_ObstacleSpotKnown_00758800 == 0) {
        return pushed;
    }
    for (LinkedListNode_t* node = g_PedList_00758838; node; node = node->next) {
        CAutoPed* ped = (CAutoPed*)node->data;
        if (ped->actState == ACT_STATE_DEAD || probe->ped == ped) {
            continue;
        }

        Vec4 push = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&push, LocalRow(RootFrame(ped), 3), &g_ObstacleSpot_00758804);
        push.y = 0.0f;
        if (!(Vec3_Length_0060DA40(&push) < 3.0f)) {
            continue;
        }

        Vec4 climbDirection = AT(Vec4, probe, 0xF4);
        climbDirection.y = 0.0f;
        NormalizeSafe(&climbDirection);
        climbDirection.x *= 4.0f;
        climbDirection.z *= 4.0f;
        Vec3_Add_0060D800(&push, &push, &climbDirection);
        NormalizeSafe(&push);
        Vec3_Scale_0060D860(&push, &push, 80.0f);
        push.y = 0.0f;

        if (ped->physics) {
            CEntity_SetDynamic_004E60D0(ped);
            CallThis<void>(VFUNC(ped->physics, 0x3C), ped->physics);
            CPointMassPhysics* physics = PhysicsOf(ped);
            int32_t physicsType = AT(int32_t, physics->typeData, 0x4);
            if (physicsType == 0 || physicsType == 3) {
                CPointMassPhysics_ApplyImpulse_0058BC80(physics, &push);
            }
        }
        pushed = true;
    }
    return pushed;
}

// Lets the ped collide as usual again after a climb.
static inline void RestoreCollision(CPedBodyAnim_t* self, CColData* collision)
{
    CPed_SetCollisionShape_004F9130(self->m_pPed, 0);
    collision->disabled &= 0xFE;
    collision->ignoreEntities = 0;
    CPed* ped = self->m_pPed;
    CColData_CollideAllEntities_004D0F00(CollisionOf(ped));
    ped->ledgeShapeForced = 0;
    CColData_UpdateFromMatrix_004D1FE0(collision);
}

// The animation that plays now: the current one, else the first one being blended, else the last.
static inline CAnimBlendAssociation* PlayingAnim(const CPedBodyAnim_t* self)
{
    if (self->m_pCurAnim) {
        return (CAnimBlendAssociation*)self->m_pCurAnim;
    }
    for (int32_t i = 0; i < 4; i++) {
        if (self->m_pBlendAnims[i]) {
            return (CAnimBlendAssociation*)self->m_pBlendAnims[i];
        }
    }
    return (CAnimBlendAssociation*)self->m_pPrevAnim;
}

// Body state JUMP_CLIMBOVER: ignores collisions while the animation runs, and at its end puts the
// ped on its feet (or lets it fall) on the other side, back in the state it had before.
// @fn 0x0048E150 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateJumpClimbover_0048E150(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 0);
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_JUMP_CLIMBOVER, BAT_NONE);

    CPointMassPhysics* physics = PhysicsOf(self->m_pPed);
    CColData* collision = CollisionOf(self->m_pPed);
    // Move by the animation sideways, but not up and down. The original looks for a missing
    // current animation only after this.
    ((CAnimBlendAssociation*)self->m_pCurAnim)->flags |= ANIM_MOVE_XZ;
    ((CAnimBlendAssociation*)self->m_pCurAnim)->flags &= (uint16_t)~ANIM_MOVE_Y;
    ((CEntityAnim*)self->m_pPed->entityAnim)->applyMovement = true;

    // Only the low byte of the result counts here.
    if ((uint8_t)CAnimBlendAssociation_HasFinished_004AAE50(PlayingAnim(self)) == 0) {
        CColData_IgnoreNonPedEntities_004D0EF0(collision);
        CPed* ped = self->m_pPed;
        CColData_IgnoreNonPedEntities_004D0EF0(CollisionOf(ped));
        ped->ledgeShapeForced = 1;
        if (self->animIds[BT_JUMP_CLIMBOVER] == BAT_JUMP_OVER_OBS_RUN  // collides again before the end
            && CObstacleProbe_t_HasPassedObstacle_005190B0(CPed_GetObstacleProbe_004F9410(self->m_pPed))) {
            RestoreCollision(self, collision);
        }
    } else {
        RestoreCollision(self, collision);
        AT(uint8_t, self->m_pPed, 0x2A9) = 0;
        AT(int32_t, self->m_pPed, 0x2AC) = 0x3FD;
        AT(uint8_t, physics, 0x94) = 0;
        CPed_SetPedFlag_004F95C0(self->m_pPed, 0x400, 0);
        CPed_SetPedFlag_004F95C0(self->m_pPed, 0x800, 0);
        CPed_SetPedFlag_004F95C0(self->m_pPed, 0x4000, 0);
        AT(int32_t, self->m_pPed, 0x3D4) = 0;
        CallThis<void>(VFUNC(self->m_pPed, 0x1C4), self->m_pPed);

        if (AT(int32_t, CPed_GetObstacleProbe_004F9410(self->m_pPed), 0xD0) == PROBE_CLIMB_OVER_HIGH) {
            // Stand where the lower foot (?) is.
            Vec4 position = *LocalRow(RootFrame(self->m_pPed), 3);
            Frame_t* footA = CPed_GetBoneNode_004F7E00(self->m_pPed, 0x431);
            const Vec4* footPositionA = WorldPosition(footA);
            Frame_t* footB = CPed_GetBoneNode_004F7E00(self->m_pPed, 0x3FB);
            const Vec4* footPositionB = WorldPosition(footB);
            float lowest = footPositionA->y > footPositionB->y ? footPositionB->y : footPositionA->y;
            position.y = lowest - 0.25f;
            CAutoPed_SetPositionPushPeds_00520390(self->m_pPed, &position, 1);

            Vec4 rootOffset = {0.0f, 0.94f, 0.0f, 0.0f};
            Hierarchy_t_SetBoneTransform_005BB930((Clump_t*)self->m_pPed->clump, 1000, nullptr, &rootOffset);
            CallThis<void>(VFUNC(self->m_pPed, 0x50), self->m_pPed, (int32_t)0);
            word_t stateBefore = Sub_004F93A0(self->m_pPed);
            CPed_SetPedState_004F84F0(self->m_pPed, stateBefore);
            CPedBodyAnim_t_SetStateStand1_0048DC10(self, 0);
            self->m_skipBlend = 1;
            self->m_blendDone = 1;
            CPedBodyAnim_t_ChangeState_0048E970(self, 0);
        } else {
            if (0.3f < AT(float, CPed_GetObstacleProbe_004F9410(self->m_pPed), 0x120)) {
                Vec4 position = *LocalRow(RootFrame(self->m_pPed), 3);
                position.y = (float)((double)position.y - 0.2f);
                CAutoPed_SetPositionPushPeds_00520390(self->m_pPed, &position, 1);
            }
            word_t stateBefore = Sub_004F93A0(self->m_pPed);
            CPed_SetPedState_004F84F0(self->m_pPed, stateBefore);
        }

        Vec4 velocity = AT(Vec4, physics, 0x2C);
        velocity.y = -2.5f;
        CPointMassPhysics_SetVelocity_0058B470(physics, &velocity);
        CObstacleProbe_t_Reset_00519060(CPed_GetObstacleProbe_004F9410(self->m_pPed));
        CCharacter_UpdateLightingFromGround_004F7020(self->m_pPed, true);
        AT(int32_t, physics, 0xBC) = 1;
        if (Sub_004F93D0(self->m_pPed)) {
            CallThis<void>(VFUNC(self->m_pPed, 0x58), self->m_pPed, (int32_t)0);
        }
        if (CObstacleProbe_t_GetFloorHeight_00518F20(CPed_GetObstacleProbe_004F9410(self->m_pPed)) < 0.8f) {
            cDMAudio_PlayOneShot_004C5400((word_t)self->m_pPed->soundEntityId, 0x13, 0.0f);
            cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 6, self->m_pPed, 1, 1);
        }
    }

    if (CObstacleProbe_t_HasPassedObstacle_005190B0(CPed_GetObstacleProbe_004F9410(self->m_pPed))) {
        PushPedsFromObstacleSpot(CPed_GetObstacleProbe_004F9410(self->m_pPed));
    }
}

// ---- Melee input ----

static inline bool IsMeleeAttack(int32_t torsoState)
{
    return torsoState >= TT_MELEE_ATTACK1 && torsoState <= TT_MELEE_ATTACK3;
}

// Sometimes makes the player's target, when it holds a melee weapon and faces the player from
// close by, strike back at the same moment.
static inline void MaybeTriggerTargetReaction(CPedTorsoAnim_t* self)
{
    CPed* target = g_Player_00789490->CAutoPed::target;  // at F60; CPlayer has another target
    if (!target || !(CPlayer_GetTargetDistance_0048FDE0(g_Player_00789490) < 2.0f)
        || !CPed_IsHoldingMeleeWeapon_004FDFC0(target) || (target->pedFlags & 0x400)) {
        return;
    }
    CPedTorsoAnim_t* torso = target->m_pTorsoAnim;
    CPedBodyAnim_t* body = target->m_pBodyAnim;
    // Never true: the original asks for an attack state that is the block state as well.
    if (IsMeleeAttack(torso->m_state) && torso->m_state == TT_BLOCK && body->currentState == BT_DAMAGE
        && body->animIds[BT_DAMAGE] == BAT_PUNCH_COUNTER) {
        return;
    }
    if (torso->previousState == TT_BLOCK) {
        return;
    }
    if (!(Vec3_Dot_0060D8E0(LocalRow(RootFrame(self->ped), 2), LocalRow(RootFrame(target), 2)) < 0.0f)) {
        return;
    }

    int32_t bodyAnim;
    if (CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(torso) != 0) {
        int32_t torsoAnim = CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(torso) + TAT_MELEE_ATTACK1_QUICK;
        CPedTorsoAnim_t_RequestState_004919C0(torso, TT_MELEE_ATTACK1, torsoAnim, 1);
        bodyAnim = CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(torso) + BAT_FIRE_MELEE_QUICK1_FISTS;
    } else {
        CPedTorsoAnim_t_RequestState_004919C0(torso, TT_MELEE_ATTACK1, TAT_PUNCH_COUNTER, 1);
        bodyAnim = BAT_PUNCH_COUNTER;
    }
    CPedBodyAnim_t_SetBodyState_0048C950(body, BT_COMBAT_STANCE_FIRE2, bodyAnim);
    AT(uint8_t, self->ped, 0x1042) = 1;
}

// Takes a melee attack input: picks the next step of the combo and starts its animation, or queues
// it when it follows a hard attack. Returns 0 when the input does nothing.
// @fn 0x004938E0 eax(ecx,s0:b)
extern "C" int32_t CPedTorsoAnim_t_HandleMeleeInput_004938E0(CPedTorsoAnim_t* self, uint8_t input)
{
    const bool isPlayer = self->ped->classFlags == CLASS_PLAYER;
    PlayerPunchCombo* punches = &AT(PlayerPunchCombo, self, 0x104);

    if (self->ped->pedFlags & 0x400) {
        CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(self, 1);
        punches->lastPunch = 0;
        return 0;
    }
    if (isPlayer) {
        if (AT(uint8_t, self->ped, 0xF7C) & 0x10) {
            CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(self, 1);
            punches->lastPunch = 0;
            return 0;
        }
        if (CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(self) != 0 && IsMeleeAttack(self->m_state)
            && IsLeftMouseButtonUp_0048FC80()) {
            return 0;
        }
        if (punches->lastPunch == 1 && CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(self) != 0
            && IsMeleeAttack(self->m_state)) {
            CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(self, 1);
            return 0;
        }
    }
    if (CPed_IsCrawling_0042E11D(self->ped)) {
        return 0;
    }
    if (isPlayer
        && (g_Player_00789490->m_pBodyAnim->currentState == BT_DAMAGE
            || AT(int32_t, self->ped, 0x12E8) != -1)) {  // executing somebody
        CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(self, 1);
        return 0;
    }
    if (!IsMeleeAttack(self->m_state)) {
        punches->lastPunch = 0;
        CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(self, 1);
    }
    if (self->disabled) {
        return 0;
    }
    if (self->m_state == TT_HOLSTER || self->m_state == TT_SELECT || self->m_state == TT_DROP) {
        return 0;
    }

    CWeapon* weapon = CPedTorsoAnim_t_GetCurrentWeapon_00490600(self);
    const MeleeTiming* timing = &g_MeleeTimings_0076E610[AT(int32_t, weapon->typeData, 0x28)];
    const int32_t lastStep = self->comboStep;
    float comboExpires = 3.4028235e+38f;
    switch (lastStep) {
    case COMBO_ATTACK1_QUICK:
    case COMBO_ATTACK1_HARD:
        comboExpires = timing->comboExpires[0];
        break;
    case COMBO_ATTACK2_QUICK:
    case COMBO_ATTACK2_HARD:
        comboExpires = timing->comboExpires[1];
        break;
    case COMBO_ATTACK3_QUICK:
    case COMBO_ATTACK3_HARD:
        comboExpires = timing->comboExpires[2];
        break;
    }

    const int32_t inputColumn = input != INPUT_HARD_ATTACK ? 1 : 0;
    int32_t step = g_NextComboStep_00659258[lastStep][inputColumn];
    // A quick attack that repeats the blow of the hard attack before it waits for its turn.
    const bool queue = (lastStep == COMBO_ATTACK1_HARD && step == COMBO_ATTACK1_QUICK)
                    || (lastStep == COMBO_ATTACK2_HARD && step == COMBO_ATTACK2_QUICK)
                    || (lastStep == COMBO_ATTACK3_HARD && step == COMBO_ATTACK3_QUICK);

    if (lastStep == COMBO_NONE || queue || CPedTorsoAnim_t_IsInAttackChainWindow_00491370(self)) {
        if (step == COMBO_NOT_ALLOWED) {
            return 0;
        }
    } else {
        if (!(comboExpires < ((CAnimBlendAssociation*)self->m_pCurAnim)->currentTime)) {
            return 0;
        }
        CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(self, 1);
        // Too late for the combo: start a new one. The original swaps the two attacks here: the hard
        // input starts the quick attack and the other way round, unlike the table.
        step = inputColumn + COMBO_ATTACK1_QUICK;
    }

    const int32_t weaponType = CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(self);
    int32_t punchAnim = 0;
    if (isPlayer && (weaponType == 0 || step == COMBO_ATTACK1_QUICK)) {
        if (!PlayerPunchCombo_CanPunch_007CE4D0(punches)) {
            return 0;
        }
        int32_t punch = CPedTorsoAnim_t_PickPunchType_00491230(punches);
        if (punch == 0) {
            return 0;
        }
        punchAnim = GetPunchAnim_0048FCB0(punch);
        if (!IsPunchAnimOfComboStep_0048FD10(punchAnim, step)) {
            CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(self, 1);
            punches->lastPunch = 0;
            return 0;
        }
        punches->lastPunch = punches->nextPunch;
    }
    self->comboStep = step;

    if (weaponType != -1) {
        const bool bareHanded = isPlayer && weaponType == 0;
        int32_t state = TT_DEFAULT;
        int32_t anim = 0;
        int32_t skipBlend = 0;

        if (bareHanded && (self->previousState == TT_BLOCK || self->m_state == TT_BLOCK)) {
            if (step != COMBO_ATTACK1_QUICK) {
                return 0;
            }
            state = TT_MELEE_ATTACK1;
            anim = TAT_PUNCH_R_FROMBLOCK;
            punches->lastPunch = 0;
            CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(self, 1);
        } else {
            if (self->m_state == TT_BLOCK) {
                return 0;
            }
            switch (step) {
            case COMBO_ATTACK1_QUICK:
                state = TT_MELEE_ATTACK1;
                anim = weaponType + TAT_MELEE_ATTACK1_QUICK;
                if (bareHanded) {
                    anim = punchAnim;
                } else if (isPlayer && punchAnim == TAT_MELEE_ATTACK1_QUICK_START_LEFT) {
                    anim = TAT_MELEE_ATTACK1_QUICK_START_LEFT;
                    CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(self, 1);
                }
                break;
            case COMBO_ATTACK1_HARD:
                state = TT_MELEE_ATTACK1;
                anim = weaponType + TAT_MELEE_ATTACK1_HARD;
                skipBlend = 1;
                break;
            case COMBO_ATTACK2_QUICK:
                state = TT_MELEE_ATTACK2;
                anim = bareHanded ? punchAnim : weaponType + TAT_MELEE_ATTACK2_QUICK;
                break;
            case COMBO_ATTACK2_HARD:
                state = TT_MELEE_ATTACK2;
                anim = weaponType + TAT_MELEE_ATTACK2_HARD;
                skipBlend = 1;
                break;
            case COMBO_ATTACK3_QUICK:
                state = TT_MELEE_ATTACK3;
                anim = bareHanded ? punchAnim : weaponType + TAT_MELEE_ATTACK3_QUICK;
                break;
            case COMBO_ATTACK3_HARD:
                state = TT_MELEE_ATTACK3;
                anim = weaponType + TAT_MELEE_ATTACK3_HARD;
                skipBlend = 1;
                break;
            }
        }

        uint32_t chance = (uint32_t)RandomInt_00489320(100);
        if (isPlayer && self->m_state != TT_BLOCK && chance > 60) {
            MaybeTriggerTargetReaction(self);
        }

        const int32_t blow = state - TT_MELEE_ATTACK1;
        if (queue) {
            self->queuedAttackAnim = anim;
            self->queuedBlendTime = timing->queuedBlendTime[blow];
        } else {
            CPedTorsoAnim_t_RequestState_004919C0(self, state, anim, skipBlend);
            if (state == TT_MELEE_ATTACK1) {
                CPedTorsoAnim_t_ForceStateChange_00493740(self, 1);
            } else {
                self->blendTime = timing->blendTime[blow];
            }
            self->queuedAttackAnim = 0;
        }
    }

    // Remember the input and clear the oldest one.
    self->inputIndex = (self->inputIndex + 1) % 3;
    self->inputQueue[self->inputIndex] = input;
    self->inputQueue[(self->inputIndex + 1) % 3] = 0;
    return 1;
}

// ---- Blending ----

// Blends the root bone from all playing animations. The movement of animations that move their
// entity is taken out of the bone and stored in the clump data instead, for CEntityAnim_Update.
// @fn 0x004AB840 void(ecx,s0,s1,s2)
extern "C" void CAnimBlendClumpData_t_UpdateRootFrame_004AB840(CAnimBlendClumpData_t* self, int32_t frame,
                                                               Hierarchy_t* hierarchy, uint32_t flags)
{
    const uint32_t frameFlags = (uint32_t)(int32_t)(int8_t)((CAnimBlendFrameData_t*)self->frames)[frame].flags;
    Vec4 oldMovement = {0.0f, 0.0f, 0.0f, 0.0f};  // moving animations only, before this step
    Vec4 newMovement = {0.0f, 0.0f, 0.0f, 0.0f};  // the same after it
    Vec4 passedKeys = {0.0f, 0.0f, 0.0f, 0.0f};   // what to add for those that went on to a new key
    Vec4 translation = {0.0f, 0.0f, 0.0f, 0.0f};
    Quat rotation = g_QuatIdentity_0076CAB0;
    bool movesXZ = false;
    bool movesY = false;
    Vec4 part;

    // The original does not check for an empty list here.
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->firstAssociation;
    do {
        if (anim->flags & (ANIM_MOVE_XZ | ANIM_MOVE_Y)) {
            CAnimBlendNode_t* node = NodeOf(anim, frame);
            if (node->sequence && (node->flags & NODE_HAS_TRANSLATION)) {
                CAnimBlendNode_t_Evaluate_004AD410(node, &part, nullptr, anim->blendAmount);
                Vec3_Add_0060D800(&oldMovement, &oldMovement, &part);
                if (anim->flags & ANIM_MOVE_XZ) {
                    movesXZ = true;
                }
                if (anim->flags & ANIM_MOVE_Y) {
                    movesY = true;
                }
            }
        }
        anim = Next(anim);
    } while (anim);

    float totalWeight = 0.0f;
    Quat blended;
    g_NumBlendQuats_006EB48C = 0;
    Quat_Set_0057F720(&blended, 0.0f, 0.0f, 0.0f, 1e-08f);

    for (anim = (CAnimBlendAssociation*)self->firstAssociation; anim; anim = Next(anim)) {
        CAnimBlendNode_t* node = NodeOf(anim, frame);
        if (!node->sequence) {
            continue;
        }
        const float weight = anim->blendAmount;
        totalWeight = weight + totalWeight;

        bool newKey = false;
        node->remainingTime = node->remainingTime - __builtin_fabsf(anim->timeStep);
        if (node->remainingTime <= 0.0f) {
            newKey = CAnimBlendNode_t_NextKeyFrame_004AD780(node);
        }

        if (flags & UPDATE_ALL_BONES) {
            Quat q;
            CAnimBlendNode_t_Evaluate_004AD410(node, &part, &q, weight);
            float dot = (float)((double)q.x * blended.x + (double)q.y * blended.y + (double)q.z * blended.z
                                + (double)q.w * blended.w);
            Quat weighted = {q.x * weight, q.y * weight, q.z * weight, q.w * weight};
            if (0.0f < dot) {
                blended.x = weighted.x + blended.x;
                blended.y = weighted.y + blended.y;
                blended.z = weighted.z + blended.z;
                blended.w = weighted.w + blended.w;
            } else {
                Quat_Subtract_0057F740(&blended, &weighted);
            }
        } else {
            CAnimBlendNode_t_Evaluate_004AD410(node, &part, nullptr, weight);
        }

        if (node->flags & NODE_HAS_TRANSLATION) {
            Vec3_Add_0060D800(&translation, &translation, &part);
            if (anim->flags & (ANIM_MOVE_XZ | ANIM_MOVE_Y)) {
                Vec3_Add_0060D800(&newMovement, &newMovement, &part);
                if (newKey) {
                    CAnimBlendNode_t_GetEndTranslation_004AD220(node, &part, weight);
                    Vec3_Add_0060D800(&passedKeys, &passedKeys, &part);
                }
            }
        }
    }

    if (!(frameFlags & FRAME_KEEP_TRANSLATION)) {
        Vec4* movement = AT(Vec4*, self, 0x8);
        if (movesXZ) {
            Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&difference, &newMovement, &oldMovement);
            Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&step, &difference, &passedKeys);
            *movement = step;
            if (movesY) {
                translation.x = translation.x - newMovement.x;
                // The getter is shared: this is the clump data's own float at +10 (root height?).
                double height = (double)newMovement.y - CAnimBlendHierarchy_t_GetTotalTime_004AB5C0(self);
                translation.y = (float)(translation.y - height);
                translation.z = translation.z - newMovement.z;
            } else {
                movement->y = 0.0f;
                translation.x = translation.x - newMovement.x;
                translation.z = translation.z - newMovement.z;
            }
        } else if (movesY) {
            movement->x = 0.0f;
            movement->y = (float)((double)newMovement.y - oldMovement.y + passedKeys.y);
            movement->z = 0.0f;
            translation.y = translation.y - newMovement.y;
        }
        if (totalWeight > 1e-06f) {
            Vec3_Scale_0060D860(&translation, &translation, (float)(1.0 / totalWeight));
        }
        flags |= UPDATE_TRANSLATION;
    }

    if ((flags & UPDATE_ALL_BONES) && !(frameFlags & FRAME_KEEP_ROTATION)) {
        Quat_t_Normalize_004AB740(&blended);
        rotation = blended;
        flags |= UPDATE_ROTATION;
    }
    SetBoneTransform_007D12E0(frame, hierarchy, (uint8_t)flags, &rotation, &translation);
}

// Blends the rotations AddBlendQuat collected: their weighted sum, made one unit long. Those on the
// other half of the sphere than the first are turned around (in the list itself).
// @fn 0x004ABF00 void(s0)
extern "C" void BlendQuats_004ABF00(Quat* out)
{
    const int32_t count = g_NumBlendQuats_006EB48C;
    if (count <= 0) {
        return;
    }

    const Quat* first = &g_BlendQuats_006EB490[0];
    const float firstWeight = g_BlendWeights_006EB468[0];
    Quat sum = {firstWeight * first->x, firstWeight * first->y, firstWeight * first->z, firstWeight * first->w};
    *out = sum;

    for (int32_t i = 1; i < count; i++) {  // unrolled four times in the original
        Quat* q = &g_BlendQuats_006EB490[i];
        float dot = (float)((double)q->x * first->x + (double)q->y * first->y + (double)q->z * first->z
                            + (double)q->w * first->w);
        if (dot < 0.0f) {
            q->x = -q->x;
            q->y = -q->y;
            q->z = -q->z;
            q->w = -q->w;
        }
        const float weight = g_BlendWeights_006EB468[i];
        Quat weighted = {q->x * weight, q->y * weight, q->z * weight, q->w * weight};
        out->x += weighted.x;
        out->y += weighted.y;
        out->z += weighted.z;
        out->w += weighted.w;
    }

    float lengthSquared = (float)((double)out->x * out->x + (double)out->y * out->y + (double)out->z * out->z
                                  + (double)out->w * out->w);
    float length = (float)sqrt(lengthSquared);
    float scale = (float)(1.0 / length);
    out->x *= scale;
    out->y *= scale;
    out->z *= scale;
    out->w *= scale;
}

// ---- Entity animation ----

// Whether the ped is in one of the body states whose animation movement is smoothed.
static inline bool HasSmoothedMovement(const CEntity* entity)
{
    if ((entity->classFlags & CLASS_PED) != CLASS_PED) {
        return false;
    }
    int32_t state = ((const CPed*)entity)->m_pBodyAnim->currentState;
    return (state >= 0x13 && state <= 0x15) || state == 0x41 || state == 0x42;
}

// Plays an entity's animations for one frame and gives the movement of the root bone to its physics
// as a velocity.
// @fn 0x004033CC void(ecx,s0)
extern "C" void CEntityAnim_Update_004033CC(CEntityAnim* self, CEntity* entity)
{
    if (g_GameState_006D3834 != GAME_PLAYING) {
        return;
    }

    Vec4* movement = &AT(Vec4, self, 0x4);
    Vec4* lastMovement = &AT(Vec4, self, 0x24);
    Vec4* extraVelocity = &AT(Vec4, self, 0x14);  // used up by one update
    *lastMovement = *movement;

    int32_t updateBones = (entity->flags & 0x11) ? 1 : 0;
    Clump_t* clump = (Clump_t*)self->clump;
    CAnimBlendClumpData_t_UpdateAnims_004AC860((CAnimBlendClumpData_t*)clump->extraData, clump->hierarchy, FrameDelta(),
                                               updateBones);

    if (HasSmoothedMovement(entity) && self->applyMovement) {
        if (__builtin_fabsf(movement->x) < NEAR_ZERO && __builtin_fabsf(movement->y) < NEAR_ZERO
            && __builtin_fabsf(movement->z) < NEAR_ZERO) {
            Vec4_t_Set_00414BF0(movement, lastMovement);
        } else {
            Vec4 change;
            Vec4 part;
            Vec4 smoothed;
            Vec3Sub_00415CA0(&change, movement, lastMovement);
            const Vec4* scaled = VectorScale_00430900(&part, &change, 0.2f);
            *movement = *VectorAdd_004308D0(&smoothed, lastMovement, scaled);
        }
    }

    // Keep a given bone in place: move by what the pose change moved it, up to a metre.
    if (self->moveRelativeToEntity) {
        const Vec4* bone = WorldPosition((Frame_t*)self->relativeEntity);
        float oldX = bone->x;
        float oldZ = bone->z;
        CallThis<void>(VFUNC(entity, 0x50), entity, (int32_t)0);
        bone = WorldPosition((Frame_t*)self->relativeEntity);
        float moveX = oldX - bone->x;
        float moveZ = oldZ - bone->z;
        if (!(1.0f < __builtin_fabsf(moveX)) && !(__builtin_fabsf(moveZ) > 1.0f)) {
            movement->x = moveX;
            movement->z = moveZ;
        } else {
            self->moveRelativeToEntity = false;
        }
    }

    if (!self->applyMovement && !self->moveRelativeToEntity) {
        return;
    }
    if (FrameDelta() == 0.0f) {
        return;
    }

    Vec4 localVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 worldVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    char message[200];  // written, but shown nowhere
    if ((entity->classFlags & CLASS_CHARACTER) == CLASS_CHARACTER && Sub_004F6300(entity) != 0) {
        worldVelocity.x = 0.0f;
        worldVelocity.y = (float)((double)movement->y / GetFrameDelta_004892F0());
        worldVelocity.z = 0.0f;
    } else {
        float timeStep = GetFrameDelta_004892F0();
        if (self->moveRelativeToEntity) {
            worldVelocity.x = movement->x / timeStep;
            worldVelocity.y = 0.0f;
            worldVelocity.z = movement->z / timeStep;
            Matrix toLocal;
            Sub_00476DE0(&toLocal);
            Matrix_Invert_0057F450(&toLocal, &AT(const Matrix, RootFrame(entity), 0x40), false);
            Vec3_RotateBy_00580390(&localVelocity, &worldVelocity, &toLocal);
            self->moveRelativeToEntity = false;
            float worldSpeed = Vec3_LengthSquared_0060DA30(&worldVelocity);
            if (Vec3_LengthSquared_0060DA30(&localVelocity) + 10.0 < worldSpeed) {
                sprintf(message, "EntityAnim.cpp (2): %s has a buggered matrix\n", entity->name);
            }
        } else {
            Vec4 quotient;
            localVelocity = *VectorDivide_004AFA00(&quotient, movement, timeStep);
            Vec3_RotateBy_00580390(&worldVelocity, &localVelocity, &AT(const Matrix, RootFrame(entity), 0x40));
            float worldSpeed = Vec3_LengthSquared_0060DA30(&worldVelocity);
            if (Vec3_LengthSquared_0060DA30(&localVelocity) + 10.0 < worldSpeed) {
                sprintf(message, "EntityAnim.cpp: %s has a buggered matrix\n", entity->name);
            }
        }
    }

    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&velocity, &worldVelocity, extraVelocity);
    if (Vec3_Length_0060DA40(&velocity) > 0.0f && (entity->classFlags & CLASS_CHARACTER) == CLASS_CHARACTER) {
        CPedBodyAnim_t* body = ((CPed*)entity)->m_pBodyAnim;
        if (body->currentState == BT_MOVE1 || body->currentState == BT_MOVE2) {
            float scale = (float)(1.0 / Vec2Length_00489170(&AT(const Vec2, body, 0x17C)));
            Vec3ScaleAssign_00414C60(&velocity, scale);
        }
        CEntity_SetDynamic_004E60D0(entity);

        // Leave falling to the physics, unless the animation is in charge of the height as well.
        bool keepFallSpeed = true;
        if ((entity->classFlags & CLASS_CHARACTER) == CLASS_CHARACTER) {
            bool animatedHeight = Sub_004F6300(entity) != 0;
            keepFallSpeed = AT(uint8_t, entity->physics, 0x94) == 0 && !animatedHeight;
        }
        if (keepFallSpeed) {
            velocity.y = AT(float, entity->physics, 0x30);
        }
        CPointMassPhysics_SetVelocity_0058B470(PhysicsOf(entity), &velocity);
        SetVectorAt98_004AF8B0(PhysicsOf(entity), &localVelocity);
    } else {
        CPointMassPhysics_SetVelocity_0058B470(PhysicsOf(entity), &velocity);
    }
    extraVelocity->x = 0.0f;
    extraVelocity->y = 0.0f;
    extraVelocity->z = 0.0f;
    extraVelocity->w = 0.0f;
}
