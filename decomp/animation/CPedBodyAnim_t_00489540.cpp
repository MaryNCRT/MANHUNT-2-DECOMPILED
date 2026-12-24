// CPedBodyAnim_t: names of the body states, blending the four directional animations of a moving ped,
// the change from one body state to the next, and the "UpdateState" functions for being hit and for
// climbing onto or over something. Also one update function of CPedTorsoAnim_t.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/DamageAnimInfo_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/String_t.h"

typedef DamageAnimInfo_t DamageAnimInfo;

namespace {

// Body states; the names are the game's own BT_ strings (all of them are in GetBodyStateName).
enum BodyState : int32_t {
    BT_MOVE1 = 0x06,
    BT_SKID = 0x08,
    BT_IDLE1 = 0x09,
    BT_IDLE2 = 0x0A,
    BT_IDLELOOP1 = 0x0B,
    BT_IDLELOOP2 = 0x0C,
    BT_DAMAGE = 0x0D,
    BT_REACT = 0x11,
    BT_KICK = 0x12,
    BT_JUMP_LAUNCH = 0x13,
    BT_JUMP_LAND = 0x15,
    BT_WEAPON_SPECIAL = 0x21,
    BT_GRAPPLE_ATTACK1 = 0x23,
    BT_GRAPPLE_BREAK = 0x26,
    BT_FALL_LAUNCH = 0x27,
    BT_FALL_LAND = 0x2A,
    BT_FALL_DIE = 0x2D,
    BT_FALL_GETUP = 0x2F,
    BT_JUMP_CLIMBON = 0x4D,
    BT_JUMP_CLIMBOVERFROMCOVER = 0x4E,
    NUM_BODY_STATES = 0x50,  // also "no state locked"
};

// Body animations; the names are the game's own BAT_ strings.
enum BodyAnim : int32_t {
    BAT_MOVE_RUN_FORWARDS = 0x3D,
    BAT_MOVE_SNEAK_WALK_FORWARDS = 0x45,
    BAT_MOVE_SNEAK_RUN_FORWARDS = 0x49,
    BAT_IDLE_PIGGSY_SNIFF = 0x80,
    BAT_ON_KNEES_TO_RECOVER = 0x105,  // first of nine recovering animations
    BAT_PUKE_TO_RECOVER = 0x10D,      // the last of them
    BAT_IDLELOOP_ATT_PIGGSY_COWER = 0x121,
    BAT_FALL_DIE_HOSTAGE_SLUMP = 0x5C6,
    BAT_JUMP_OVER_OBS_RUN = 0x808,
    ANIM_NONE = 0x820,  // keep the state's present animation
};

// The directional animations of a way of moving follow each other in this order.
enum MoveDirection : int32_t {
    MOVE_FORWARDS = 0,
    MOVE_BACKWARDS = 1,
    MOVE_LEFT = 2,  // direction.x < 0
    MOVE_RIGHT = 3,
};

const uint32_t CLASS_PLAYER = 0x20F;  // CEntity::classFlags
const int32_t BONE_ROOT = 1000;
const int32_t PED_STATE_3 = 3;
const int32_t OBSTACLE_KIND_6 = 6;
const int32_t INPUT_27 = 27;  // while held, move mode 2 plays the run (?)

// CAnimBlendAssociation::flags
const uint16_t ANIM_LINKED = 1;
const uint16_t ANIM_PLAYING = 2;
const uint16_t ANIM_FLAG_4 = 4;
const uint16_t ANIM_IN_STEP = 0x40;     // its speed is matched to the animations it is mixed with
const uint16_t ANIM_MOVES_BODY = 0x80;  // the root bone's movement is taken out and moves the ped
const uint16_t ANIM_FLAG_100 = 0x100;

// One entry per body state.
struct BodyStateInfo {
    int32_t firstAnim;  // lowest animation id allowed in the state
    float blendTime;
    int32_t interrupts;      // a request for it does not wait for the present state to finish
    int32_t blendsMovement;  // plays a mix of animations for different directions
    int32_t isAlternate;     // twin of the state before it
    uint16_t animFlags;
    uint16_t unk_16;
};
MH2_SIZE(BodyStateInfo, 0x18);

// One entry of the table of body animation names.
struct BodyAnimName {
    const char* name;
    int32_t unk_4;
    int32_t unk_8;
};

}  // namespace

extern "C" {
extern float g_FrameTime_006ECE68;  // seconds
extern const BodyStateInfo g_BodyStateInfo_00690008[];
extern BodyAnimName g_BodyAnimNames_00689E78[];
extern float g_BackwardsBlendExponent_00689E74;  // 1.25
extern const Vec3 g_AxisY_006B3228;
extern uint8_t g_AiSoundManager_006E4B28[];

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);

// @abi 0x004890D0 st0(s0,s1)
float Atan2Safe_004890D0(float y, float x);
// @abi 0x0048BE70 void(ecx)
void Vec2Normalise_0048BE70(Vec2* self);
// @abi 0x0057DF90 st0(s0)
float DirectionToDegrees_0057DF90(const Vec3* direction);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec3* axis, float degrees);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);

// Sets blendAmount: the linker merged this setter with the one of TvGlitch_t.
// @abi 0x0054FEA0 void(ecx,s0)
void TvGlitch_t_SetHeight_0054FEA0(CAnimBlendAssociation* self, float blendAmount);
// @abi 0x004AAB80 void(ecx,s0)
void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float time);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
// @abi 0x004AAE50 eax(ecx)
int32_t CAnimBlendAssociation_HasFinished_004AAE50(CAnimBlendAssociation* self);
// @abi 0x004AF950 void(ecx,s0)
void CEntityAnim_RemoveAssociation_004AF950(CEntityAnim* self, CAnimBlendAssociation* anim);
// @abi 0x004AF960 void(ecx)
void CEntityAnim_RemoveNonPartialAnims_004AF960(CEntityAnim* self);
// @abi 0x004AFAE0 void(ecx,s0,s1)
void CEntityAnim_StartAnimKeepFlags_004AFAE0(CEntityAnim* self, CAnimBlendAssociation* anim, float blend);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005BB8C0 void(ecx,s0,s1,s2)
void Hierarchy_t_GetBoneTransform_005BB8C0(Clump_t* clump, int32_t boneId, Quat* rotation, float* translation);
// @abi 0x005BB930 void(ecx,s0,s1,s2)
void Hierarchy_t_SetBoneTransform_005BB930(Clump_t* clump, int32_t boneId, const Quat* rotation, const float* translation);

// @abi 0x004D0EF0 void(ecx)
void CColData_IgnoreNonPedEntities_004D0EF0(CColData* self);
// @abi 0x004D0F00 void(ecx)
void CColData_CollideAllEntities_004D0F00(CColData* self);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004DB590 eax()
int32_t HasSphereContacts_004DB590();
// @abi 0x0058B470 void(ecx,s0)
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);
// @abi 0x00518F20 st0(ecx)
float CObstacleProbe_t_GetFloorHeight_00518F20(CObstacleProbe_t* self);
// @abi 0x00519060 void(ecx)
void CObstacleProbe_t_Reset_00519060(CObstacleProbe_t* self);
// @abi 0x005190B0 al(ecx)
bool CObstacleProbe_t_HasPassedObstacle_005190B0(CObstacleProbe_t* self);

// @abi 0x004F7020 void(ecx,s0:b)
void CCharacter_UpdateLightingFromGround_004F7020(CCharacter* self, bool force);
// @abi 0x004F7E00 eax(ecx,s0)
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F84F0 void(ecx,s0)
void CPed_SetPedState_004F84F0(CPed* self, word_t state);
// @abi 0x004F9130 void(ecx,s0)
void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape);
// @abi 0x004F93D0 al(ecx)
uint8_t Sub_004F93D0(CPed* self);
// @abi 0x004F9410 eax(ecx)
void* CPed_GetObstacleProbe_004F9410(CPed* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x00516960 void(s0)
void TryStartCrouch_00516960(CPed* ped);
// @abi 0x00520390 void(ecx,s0,s1)
void CAutoPed_SetPositionPushPeds_00520390(CPed* self, const Vec4* position, int32_t resetPhysics);

// @abi 0x004C5400 eax(s0,s1,s2)
word_t cDMAudio_PlayOneShot_004C5400(word_t entity, word_t sound, float volume);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CPed* source, int32_t a3, int32_t a4);

// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x00489DE0 void(ecx,s0)
void CPedBodyAnim_t_DeleteAnim_00489DE0(CPedBodyAnim_t* self, CAnimBlendAssociation** anim);
// @abi 0x00489F50 void(ecx,s0,s1)
void CPedBodyAnim_t_UpdateBlend_00489F50(CPedBodyAnim_t* self, int32_t waitForEnd, int32_t instant);
// @abi 0x0048A060 eax(ecx,s0,s1,s2)
CAnimBlendAssociation* CPedBodyAnim_t_SetBlendAnim_0048A060(
    CPedBodyAnim_t* self, int32_t state, int32_t animId, float blend);
// @abi 0x0048A7A0 eax(ecx,s0)
DamageAnimInfo* CPedBodyAnim_t_GetDamageAnimInfo_0048A7A0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048C140 void(ecx)
void CPedBodyAnim_t_ComputeNextState_0048C140(CPedBodyAnim_t* self);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048CA20 void(ecx,s0)
void CPedBodyAnim_t_SetStateMove1_0048CA20(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CAB0 void(ecx,s0)
void CPedBodyAnim_t_SetStateIdle1_0048CAB0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CAC0 void(ecx,s0)
void CPedBodyAnim_t_SetStateIdleloop1_0048CAC0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CBE0 void(ecx,s0)
void CPedBodyAnim_t_SetStateReact_0048CBE0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CF40 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallDie_0048CF40(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x007CD8D0 eax(ecx)
int32_t CPedBodyAnim_t_IsExecuteDamage_007CD8D0(CPedBodyAnim_t* self);

// @abi 0x004906D0 void(ecx)
void CPedTorsoAnim_t_CheckCurrentAnim_004906D0(CPedTorsoAnim_t* self);
// @abi 0x00490750 void(ecx,s0,s1)
void CPedTorsoAnim_t_UpdateBlendIn_00490750(CPedTorsoAnim_t* self, int32_t waitForEnd, int32_t snap);

void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested);
}

namespace {

CAnimBlendAssociation* CurrentAnim(const CPedBodyAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pCurAnim;
}

CEntityAnim* EntityAnim(const CPedBodyAnim_t* self)
{
    return (CEntityAnim*)self->m_pPed->entityAnim;
}

float TotalTime(const CAnimBlendAssociation* anim)
{
    return ((const CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
}

CColData* Collision(const CPed* ped)
{
    return (CColData*)ped->collisionObject;
}

CObstacleProbe_t* ObstacleProbe(CPed* ped)
{
    return (CObstacleProbe_t*)CPed_GetObstacleProbe_004F9410(ped);
}

const Vec4& Position(const CPed* ped)
{
    return *(const Vec4*)((const Clump_t*)ped->clump)->rootFrame->local.m[3];
}

// The direction the directional animations are mixed for, and the last one of a finished blend.
Vec2* BlendDirection(CPedBodyAnim_t* self)
{
    return &AT(Vec2, self, 0x17C);
}

Vec2* LastBlendDirection(CPedBodyAnim_t* self)
{
    return &AT(Vec2, self, 0x184);
}

float FrameTime()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

float LengthSquared(float x, float y)
{
    return (float)((double)x * x + (double)y * y);
}

// The state's own animation, else the first of the directional ones, else the previous state's.
CAnimBlendAssociation* AnyAnim(const CPedBodyAnim_t* self)
{
    if (self->m_pCurAnim != nullptr) {
        return CurrentAnim(self);
    }
    for (void* anim : self->m_pBlendAnims) {
        if (anim != nullptr) {
            return (CAnimBlendAssociation*)anim;
        }
    }
    return (CAnimBlendAssociation*)self->m_pPrevAnim;
}

void DeleteBlendAnims(CPedBodyAnim_t* self)
{
    for (void*& anim : self->m_pBlendAnims) {
        if (anim != nullptr) {
            CPedBodyAnim_t_DeleteAnim_00489DE0(self, (CAnimBlendAssociation**)&anim);
            anim = nullptr;
        }
    }
}

// A bone's frame with its world matrix up to date.
Frame_t* UpdatedBone(CPed* ped, int32_t boneId)
{
    Frame_t* bone = (Frame_t*)CPed_GetBoneNode_004F7E00(ped, boneId);
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    return bone;
}

// Which way the root bone faces, in degrees.
float RootBoneHeading(CPed* ped)
{
    return DirectionToDegrees_0057DF90((const Vec3*)UpdatedBone(ped, BONE_ROOT)->world.m[0]);
}

// Whether the animation's speed follows the others in the mix.
bool IsKeptInStep(const CAnimBlendAssociation* anim)
{
    return (anim->flags & ANIM_IN_STEP) != 0 && anim->speed > 0.0f;
}

void LetAnimMoveBody(CPedBodyAnim_t* self)
{
    CurrentAnim(self)->flags |= ANIM_MOVES_BODY;
    CurrentAnim(self)->flags &= (uint16_t)~ANIM_FLAG_100;
    EntityAnim(self)->applyMovement = true;
}

// Makes the ped solid again and gives it its standing shape.
void RestoreCollision(CPedBodyAnim_t* self, CColData* collision)
{
    CPed_SetCollisionShape_004F9130(self->m_pPed, 0);
    collision->disabled &= 0xFE;
    collision->ignoreEntities = 0;
    CPed* ped = self->m_pPed;
    CColData_CollideAllEntities_004D0F00(Collision(ped));
    AT(int32_t, ped, 0xF38) = 0;  // "collide with peds only", see CPed_SetCollisionShape
}

// Clears what the climb set on the ped.
void EndClimb(CPedBodyAnim_t* self, void* physics)
{
    AT(uint8_t, physics, 0x94) = 0;
    CPed_SetPedFlag_004F95C0(self->m_pPed, 0x400, 0);
    CPed_SetPedFlag_004F95C0(self->m_pPed, 0x800, 0);
    CPed_SetPedFlag_004F95C0(self->m_pPed, 0x4000, 0);
    AT(int32_t, self->m_pPed, 0x3D4) = 0;
    CPed* ped = self->m_pPed;
    CallThis<void>(VFUNC(ped, 0x1C4), ped);  // FinishWeaponSwitch
}

void StandAtOnce(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_SetStateStand1_0048DC10(self, 0);
    self->m_skipBlend = 1;
    self->m_blendDone = 1;
}

// Kills the ped if its death had to wait for the end of the climb (?)
void DieIfPending(CPedBodyAnim_t* self)
{
    if (Sub_004F93D0(self->m_pPed) != 0) {
        CPed* ped = self->m_pPed;
        CallThis<void>(VFUNC(ped, 0x58), ped, (int32_t)0);  // Die
    }
}

// 00519350, only reached from UpdateStateJumpClimbon: takes the part of the climb that the ped itself
// has already moved out of the root bone.
void TakeClimbOutOfRootBone(CObstacleProbe_t* probe)
{
    Vec4 translation = {0.0f, 0.0f, 0.0f, 0.0f};
    Hierarchy_t_GetBoneTransform_005BB8C0((Clump_t*)probe->ped->clump, BONE_ROOT, nullptr, &translation.x);
    translation.x = 0.0f;
    translation.y = translation.y - AT(float, probe, 0x17C);
    translation.z = 0.0f;
    Hierarchy_t_SetBoneTransform_005BB930((Clump_t*)probe->ped->clump, BONE_ROOT, nullptr, &translation.x);
}

}  // namespace

// Stores the name of a body state in "name"; leaves it alone for a number that is not a state.
// @fn 0x00489540 void(ecx,s0,s1)
extern "C" void CPedBodyAnim_t_GetBodyStateName_00489540(CPedBodyAnim_t* /*self*/, int32_t state, String_t* name)
{
    static const char* const stateNames[NUM_BODY_STATES] = {
        "BT_STAND1",
        "BT_STAND2",
        "BT_TURN1",
        "BT_TURN2",
        "BT_TURN_BIG",
        "BT_MOVE_START",
        "BT_MOVE1",
        "BT_MOVE2",
        "BT_SKID",
        "BT_IDLE1",
        "BT_IDLE2",
        "BT_IDLELOOP1",
        "BT_IDLELOOP2",
        "BT_DAMAGE",
        "BT_DIE",
        "BT_PEEK",
        "BT_PICKUP",
        "BT_REACT",
        "BT_KICK",
        "BT_JUMP_LAUNCH",
        "BT_JUMP_GLIDE",
        "BT_JUMP_LAND",
        "BT_CLIMABLE_BASE_MOUNT",
        "BT_CLIMABLE_BASE_DISMOUNT",
        "BT_CLIMABLE_MOVE",
        "BT_CLIMABLE_TOP_MOUNT",
        "BT_CLIMABLE_TOP_DISMOUNT",
        "BT_COMBAT_STANCE_TRANSITION",
        "BT_COMBAT_STANCE",
        "BT_COMBAT_STANCE_FIRE1",
        "BT_COMBAT_STANCE_FIRE2",
        "BT_COMBAT_STANCE_FIRE_CHARGE",
        "BT_COMBAT_STANCE_TURN",
        "BT_WEAPON_SPECIAL",
        "BT_GRAB",
        "BT_GRAPPLE_ATTACK1",
        "BT_GRAPPLE_ATTACK2",
        "BT_GRAPPLE_ATTACK3",
        "BT_GRAPPLE_BREAK",
        "BT_FALL_LAUNCH",
        "BT_FALL_FLAIL",
        "BT_FALL_FLAIL_DEATH",
        "BT_FALL_LAND",
        "BT_FALL_STUN",
        "BT_FALL_DAMAGE",
        "BT_FALL_DIE",
        "BT_FALL_DIE_DAMAGE",
        "BT_FALL_GETUP",
        "BT_USE",
        "BT_WALL_TRANSITION",
        "BT_WALL_STAND1",
        "BT_WALL_STAND2",
        "BT_WALL_MOVE1",
        "BT_WALL_MOVE2",
        "BT_WALL_PEEK",
        "BT_WALL_FIRE",
        "BT_DEADCARRY_PICKUP",
        "BT_DEADCARRY_STAND",
        "BT_DEADCARRY_TURN",
        "BT_DEADCARRY_MOVE",
        "BT_DEADCARRY_DROP",
        "BT_PUSH",
        "BT_DODGE_LEFT",
        "BT_DODGE_CENTER",
        "BT_DODGE_RIGHT",
        "BT_DIVE",
        "BT_DIVE_UP",
        "BT_CROUCH_DOWN",
        "BT_CROUCH",
        "BT_CRAWL",
        "BT_CROUCH_IDLE",
        "BT_CROUCH_TURN",
        "BT_CROUCH_TURN_180",
        "BT_CROUCH_SIDESTEP",
        "BT_CROUCH_UP",
        "BT_ACCELERATE",
        "BT_JUMP_CLIMBOVER",
        "BT_JUMP_CLIMBON",
        "BT_JUMP_CLIMBOVERFROMCOVER",
        "BT_TEST",
    };
    if ((uint32_t)state < NUM_BODY_STATES) {
        CStrId_t_SetString_005FDD60(name, stateNames[state]);
    }
}

// Mixes the forwards or backwards animation with the left or right one so that they suit the
// direction (x right, y forwards, |x| + |y| = 1). A direction that points backwards is bent first,
// which changes the caller's vector too. "animId" is the forwards animation of the set.
// @fn 0x0048A270 void(ecx,s0,s1,s2,s3,s4)
extern "C" void CPedBodyAnim_t_BlendDirectional_0048A270(CPedBodyAnim_t* self, Vec2* direction, int32_t state,
    int32_t animId, CAnimBlendAssociation** lengthAnim, CAnimBlendAssociation** sideAnim)
{
    bool forwards = direction->y > 0.0f;
    bool right = direction->x >= 0.0f;

    if (direction->y < 0.0f && __builtin_fabsf(direction->x) > 0.001f) {
        float angle = (float)((double)Atan2Safe_004890D0(direction->y, direction->x) * (double)57.29578f);
        float fromBackwards = (float)(-90.0 - angle);
        float share = __builtin_fabsf((float)(fromBackwards / 90.0));
        share = (float)pow(share, g_BackwardsBlendExponent_00689E74);
        float side = fromBackwards < 0.0f ? -1.0f : 1.0f;
        float bent = (float)(share * 90.0 * side);
        bent = (float)(-90.0 - bent);
        bent = (float)(bent * (double)0.017453f);
        float y = (float)sin(bent);
        if (!(y < 0.0f)) {
            y = 0.0f;
        }
        direction->y = y;
        direction->x = direction->x > 0.0f ? (float)(y + 1.0) : (float)(-1.0 - y);
    }

    CAnimBlendAssociation* anim = CPedBodyAnim_t_SetBlendAnim_0048A060(self, state,
        animId + (forwards ? MOVE_FORWARDS : MOVE_BACKWARDS), forwards ? direction->y : -direction->y);
    float sideBlend = right ? direction->x : -direction->x;  // read before the result is stored
    *lengthAnim = anim;
    *sideAnim = CPedBodyAnim_t_SetBlendAnim_0048A060(
        self, state, animId + (right ? MOVE_RIGHT : MOVE_LEFT), sideBlend);
}

// Keeps the mix of directional animations of a moving state going: m_moveBlend of the state's own set and,
// with "fadePrevious", the rest of the previous state's set. Drops the animations no longer in the mix and
// sets the speeds so that all the walk cycles take the same time.
// @fn 0x0048A480 void(ecx,s0,s1,s2,s3:b,s4:b)
extern "C" void CPedBodyAnim_t_UpdateDirectionalBlend_0048A480(
    CPedBodyAnim_t* self, Vec2* direction, int32_t state, int32_t animId, bool fadePrevious, bool previousKeepsDirection)
{
    float sum = (float)((double)__builtin_fabsf(direction->x) + __builtin_fabsf(direction->y));
    if (sum < 0.00001f) {
        direction->x = 0.0f;
        direction->y = 1.0f;
    } else if (sum != 1.0f) {
        float scale = (float)(1.0 / sum);
        direction->x = scale * direction->x;
        direction->y = scale * direction->y;
    }

    CAnimBlendAssociation* anims[4] = {nullptr, nullptr, nullptr, nullptr};
    CPedBodyAnim_t_BlendDirectional_0048A270(self, direction, state, animId, &anims[0], &anims[1]);
    if (self->m_moveBlend < 1.0f) {
        for (int i = 0; i < 2; i++) {
            if (anims[i] != nullptr) {
                TvGlitch_t_SetHeight_0054FEA0(anims[i], anims[i]->blendAmount * self->m_moveBlend);
            }
        }
        if (fadePrevious) {
            int32_t previousAnim = self->m_prevState == BT_DAMAGE && self->m_damageMoveBlend
                ? self->m_damageMoveAnim
                : self->animIds[self->m_prevState];
            CPedBodyAnim_t_BlendDirectional_0048A270(self, previousKeepsDirection ? LastBlendDirection(self) : direction,
                state, previousAnim, &anims[2], &anims[3]);
            for (int i = 2; i < 4; i++) {
                if (anims[i] != nullptr) {
                    TvGlitch_t_SetHeight_0054FEA0(anims[i], (float)((1.0 - self->m_moveBlend) * anims[i]->blendAmount));
                }
            }
        }
    }

    for (void*& old : self->m_pBlendAnims) {
        if (old != nullptr) {
            bool stillUsed = false;
            for (const CAnimBlendAssociation* anim : anims) {
                if (anim == old) {
                    stillUsed = true;
                    break;
                }
            }
            if (!stillUsed) {
                CPedBodyAnim_t_DeleteAnim_00489DE0(self, (CAnimBlendAssociation**)&old);
            }
            old = nullptr;
        }
    }

    // The length of the mixed cycle: the average of the lengths, weighted with the blend amounts.
    AT(CAnimBlendAssociation*, self, 0x1FC) = nullptr;
    float cycleTime = 0.0f;
    for (int i = 0; i < 4; i++) {
        CAnimBlendAssociation* anim = anims[i];
        self->m_pBlendAnims[i] = anim;
        if (anim != nullptr && IsKeptInStep(anim)) {
            cycleTime = (float)((double)TotalTime(anim) * anim->speed * anim->blendAmount + cycleTime);
        }
    }

    for (void* blendAnim : self->m_pBlendAnims) {
        if (blendAnim != nullptr) {
            CAnimBlendAssociation* anim = (CAnimBlendAssociation*)blendAnim;
            AT(CAnimBlendAssociation*, self, 0x1FC) = anim;
            if (IsKeptInStep(anim)) {
                CAnimBlendAssociation_SetSpeed_004AABA0(
                    anim, (float)((double)anim->speed * cycleTime / TotalTime(anim)), 0);
            }
        }
    }
}

// Turns the direction of movement towards the wanted one, faster for a running player.
// @fn 0x0048C1B0 void(ecx)
extern "C" void CPedBodyAnim_t_TurnMoveDir_0048C1B0(CPedBodyAnim_t* self)
{
    Vec2* wanted = (Vec2*)&self->m_wantedDirX;
    float wantedLengthSq = LengthSquared(wanted->x, wanted->y);
    if (wantedLengthSq != 1.0f && wantedLengthSq != 0.0f) {
        Vec2Normalise_0048BE70(wanted);
    }

    Vec2* move = (Vec2*)&self->m_moveDirX;
    if (!(LengthSquared(move->x, move->y) < 0.01f)) {
        Vec2 step = {wanted->x - move->x, wanted->y - move->y};
        float distance = (float)sqrt(LengthSquared(step.x, step.y));
        bool fast = self->m_pPed->classFlags == CLASS_PLAYER
            && (CPedBodyAnim_t_IsRunning_004757C0(self) != 0 || CPedBodyAnim_t_IsSprinting_004891D0(self) != 0);
        float stepLength = (float)((fast ? 10.0 : 5.0) * distance);
        stepLength = FrameTime() * stepLength;
        if (stepLength < distance) {
            Vec2Normalise_0048BE70(&step);
            step.x = stepLength * step.x;
            step.y = stepLength * step.y;
            move->x = move->x + step.x;
            move->y = move->y + step.y;
            if (LengthSquared(move->x, move->y) < 0.001f) {
                // Passing through zero on the way to the opposite direction.
                move->x = (float)(step.x * 0.5);
                move->y = (float)(step.y * 0.5);
            }
            Vec2Normalise_0048BE70(move);
            return;
        }
    }
    *move = *wanted;
}

// Update of body state 0D, being hit. Late enough in the animation a ped that wants to move is blended
// from the hit into its movement, corrected for how far the hit has turned the root bone.
// @fn 0x0048D530 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateDamage_0048D530(CPedBodyAnim_t* self)
{
    CEntityAnim* entityAnim = EntityAnim(self);
    const DamageAnimInfo* info = CPedBodyAnim_t_GetDamageAnimInfo_0048A7A0(self, self->animIds[self->currentState]);
    CPed* ped = self->m_pPed;
    float& startHeading = AT(float, self, 0x1C0);
    float& presentHeading = AT(float, self, 0x1C4);

    if (self->m_blendDone == 0 && (CurrentAnim(self)->flags & ANIM_LINKED) == 0) {
        CEntityAnim_RemoveNonPartialAnims_004AF960(entityAnim);
        CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, CurrentAnim(self), 1.0f);
        DeleteBlendAnims(self);
        startHeading = RootBoneHeading(ped);
        presentHeading = 0.0f;
        self->m_damageMoveBlend = false;
    }

    CAnimBlendAssociation* anim = CurrentAnim(self);
    if ((anim->flags & ANIM_FLAG_4) != 0) {
        self->m_blendDone = 1;
    }
    if (CPedBodyAnim_t_IsExecuteDamage_007CD8D0(self) != 0) {
        anim->flags &= (uint16_t)~ANIM_MOVES_BODY;
        EntityAnim(self)->applyMovement = false;
    }

    // The direction of movement stays as it is while the wanted one is a quarter turn or more away.
    bool turnsBack = false;
    if (LengthSquared(self->m_moveDirX, self->m_moveDirZ) > 0.0001f) {
        float dot = (float)((double)self->m_moveDirZ * self->m_wantedDirZ + (double)self->m_moveDirX * self->m_wantedDirX);
        turnsBack = dot <= 0.0f;
    }
    if (!turnsBack) {
        CPedBodyAnim_t_TurnMoveDir_0048C1B0(self);
    }

    Vec2* direction = BlendDirection(self);
    direction->x = self->m_moveDirX;
    direction->y = self->m_moveDirZ;
    float speed = (float)sqrt(LengthSquared(direction->x, direction->y));
    bool wantsToMove = speed > 0.05f;
    bool lateEnough = info->moveBlendTime < CurrentAnim(self)->currentTime;

    if (self->m_blendDone == 0 && (self->m_damageMoveBlend || (wantsToMove && lateEnough))) {
        self->m_damageMoveBlend = true;
        Matrix rotation = {};
        rotation.m[3][3] = 1.0f;
        Vec4 turned = {direction->x, 0.0f, direction->y, 0.0f};  // the original leaves w unset
        float heading = RootBoneHeading(ped);
        presentHeading = heading;
        Matrix_SetRotateAxisAngle_0057E440(&rotation, &g_AxisY_006B3228, startHeading - heading);
        Vec3_RotateBy_00580390(&turned, &turned, &rotation);

        if (self->m_moveBlend < 1.0f) {
            self->m_moveBlend = (float)(FrameTime() / (double)0.2f + self->m_moveBlend);
            if (self->m_moveBlend > 1.0f) {
                self->m_moveBlend = 1.0f;
            }
        }
        TvGlitch_t_SetHeight_0054FEA0(CurrentAnim(self), 1.0f - self->m_moveBlend);

        int32_t moveAnim = BAT_MOVE_SNEAK_RUN_FORWARDS;
        if (ped->moveMode == 1) {
            moveAnim = BAT_MOVE_SNEAK_WALK_FORWARDS;
        } else if (ped->moveMode == 2 && ped->inputs[INPUT_27] != 0) {
            moveAnim = BAT_MOVE_RUN_FORWARDS;
        }
        direction->x = turned.x;
        direction->y = turned.z;
        self->m_damageMoveAnim = moveAnim;
        CPedBodyAnim_t_UpdateDirectionalBlend_0048A480(self, direction, BT_MOVE1, moveAnim, false, turnsBack);

        if (self->m_moveBlend >= 1.0f) {
            self->m_moveBlend = 1.0f;
            TvGlitch_t_SetHeight_0054FEA0(CurrentAnim(self), 0.0f);
            *LastBlendDirection(self) = *direction;
            self->m_blendDone = 1;
        }
    }

    if (self->m_blendDone == 0 && (CurrentAnim(self)->flags & ANIM_PLAYING) != 0) {
        return;
    }
    self->m_blendDone = 1;
    if (self->m_damageMoveBlend) {
        self->m_moveBlend = 1.0f;
        TvGlitch_t_SetHeight_0054FEA0(CurrentAnim(self), 0.0f);
        CPedBodyAnim_t_SetStateMove1_0048CA20(self, self->m_damageMoveAnim);
    } else {
        self->m_moveBlend = 0.0f;
        TvGlitch_t_SetHeight_0054FEA0(CurrentAnim(self), 1.0f);
    }
    CPedBodyAnim_t_ChangeState_0048E970(self, 0);
}

// Update of body state 4D, climbing onto something. Only peds stop the climber; at the end it is put on
// top and stands, or crouches if there is no room to stand.
// @fn 0x0048E5E0 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateJumpClimbon_0048E5E0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_JUMP_CLIMBON, ANIM_NONE);
    LetAnimMoveBody(self);

    CColData* collision = Collision(self->m_pPed);
    if ((uint8_t)CAnimBlendAssociation_HasFinished_004AAE50(AnyAnim(self)) == 0) {
        CColData_IgnoreNonPedEntities_004D0EF0(collision);
        CPed* ped = self->m_pPed;
        CColData_IgnoreNonPedEntities_004D0EF0(Collision(ped));
        AT(int32_t, ped, 0xF38) = 1;  // "collide with peds only", see CPed_SetCollisionShape
        return;
    }

    CCharacterPhysics* physics = (CCharacterPhysics*)self->m_pPed->physics;
    if (AT(uint8_t, physics, 0x94) != 0) {
        RestoreCollision(self, collision);
        CPed_SetPedState_004F84F0(self->m_pPed, PED_STATE_3);
        EndClimb(self, physics);

        Vec4 position = Position(self->m_pPed);
        position.y = ObstacleProbe(self->m_pPed)->highestY;
        CAutoPed_SetPositionPushPeds_00520390(self->m_pPed, &position, 1);
        CObstacleProbe_t_Reset_00519060(ObstacleProbe(self->m_pPed));
        CPed* ped = self->m_pPed;
        CallThis<void>(VFUNC(ped, 0x1C), ped, (int32_t)0);

        if (HasSphereContacts_004DB590() != 0) {
            TryStartCrouch_00516960(self->m_pPed);
            CPedBodyAnim_t_ChangeState_0048E970(self, 1);
        } else {
            StandAtOnce(self);
            CPedBodyAnim_t_ChangeState_0048E970(self, 0);
        }
        physics->feetFrictionEnabled = 1;
        DieIfPending(self);
    }
    TakeClimbOutOfRootBone(ObstacleProbe(self->m_pPed));
}

// Goes from the current body state to the next one once the current one is done, or at once when the
// requested state interrupts others. "toRequested" goes straight to the requested state instead of
// asking for the state in between.
// @fn 0x0048E970 void(ecx,s0)
extern "C" void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested)
{
    const BodyStateInfo* info = g_BodyStateInfo_00690008;
    int32_t requested = self->requestedState;
    int32_t current = self->currentState;
    if (info[requested].interrupts != 0 && current != requested
        && (requested != BT_FALL_DIE || (CPedBodyAnim_t_IsFallenOrDying_00427261(self) != 0 && current != BT_FALL_LAND))
        && (requested != BT_WEAPON_SPECIAL || self->m_skipBlend != 0)
        && (requested != BT_REACT || info[current].interrupts == 0)) {
        AT(int32_t, self, 0x164) = 0;
        self->m_holdTimer = 0.0f;
        self->m_blendDone = 1;
    }

    CAnimBlendAssociation* previousAnim = (CAnimBlendAssociation*)self->m_pPrevAnim;
    if (previousAnim != nullptr && previousAnim->blendAmount < 0.01f && (previousAnim->flags & ANIM_LINKED) != 0) {
        CEntityAnim_RemoveAssociation_004AF950(EntityAnim(self), previousAnim);
    }

    if (self->m_blendDone == 0) {
        return;
    }
    current = self->currentState;
    if (current == self->requestedState && current == self->nextState) {
        return;
    }
    if (!(self->m_holdTimer < 0.01f)) {
        return;
    }

    if (info[self->m_prevState].blendsMovement != 0 && info[current].blendsMovement == 0) {
        DeleteBlendAnims(self);
    }
    if (toRequested != 0) {
        self->nextState = self->requestedState;
    } else {
        CPedBodyAnim_t_ComputeNextState_0048C140(self);
    }

    if (self->nextState == self->currentState) {
        // Left over from a debug message.
        String_t currentName;
        String_t requestedName;
        String_t_String_t_005FDA60(&currentName);
        String_t_String_t_005FDA60(&requestedName);
        CPedBodyAnim_t_GetBodyStateName_00489540(self, self->currentState, &currentName);
        CPedBodyAnim_t_GetBodyStateName_00489540(self, self->requestedState, &requestedName);
        String_t_Dtor_005FDB40(&requestedName);
        String_t_Dtor_005FDB40(&currentName);
    } else {
        current = self->currentState;
        if (info[current].isAlternate != 0 && self->nextState != current - 1) {
            self->animIds[current - 1] = self->animIds[current];
        }
        if (self->m_pPrevAnim != nullptr) {
            CPedBodyAnim_t_DeleteAnim_00489DE0(self, (CAnimBlendAssociation**)&self->m_pPrevAnim);
        }

        self->m_prevState = self->currentState;
        self->m_pPrevAnim = self->m_pCurAnim;
        self->m_pCurAnim = nullptr;
        int32_t state = self->nextState;
        self->currentState = state;
        self->m_blendDone = 0;
        if (state == self->m_lockedState) {
            self->m_lockedState = NUM_BODY_STATES;
        }

        bool jumping = state >= BT_JUMP_LAUNCH && state <= BT_JUMP_LAND;
        if (!jumping && (info[state].blendsMovement == 0 || self->m_prevState == BT_SKID)) {
            self->m_moveDirX = 0.0f;
            self->m_moveDirZ = 0.0f;
        }
        if (self->m_prevState != BT_DAMAGE || !self->m_damageMoveBlend) {
            self->m_moveBlend = 0.0f;
            self->m_speedScale = 1.0f;
        }

        uint8_t& eventState = AT(uint8_t, self->m_pPed, 0x12C);  // SetAnimForState does the same (?)
        if (eventState == 4) {
            eventState = 0;
        } else if (eventState != 0) {
            eventState = 3;
        }
        AT(float, self, 0x1B8) = 0.0f;
        CPed* ped = self->m_pPed;
        CallThis<void>(VFUNC(ped, 0x1B0), ped);
    }

    CPedBodyAnim_t_Update_00410BA9(self);
    self->m_skipBlend = 0;
}

// Update of body state 4E, vaulting over the cover the ped was behind. At the end the ped either stands
// where the animation left its feet, or drops down the other side.
// @fn 0x0048EC30 void(ecx)
extern "C" void CPedBodyAnim_t_UpdateStateJumpClimboverfromcover_0048EC30(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 0);
    CPedBodyAnim_t_SetBodyState_0048C950(self, BT_JUMP_CLIMBOVERFROMCOVER, ANIM_NONE);
    CCharacterPhysics* physics = (CCharacterPhysics*)self->m_pPed->physics;
    CColData* collision = Collision(self->m_pPed);
    LetAnimMoveBody(self);

    if (self->animIds[BT_JUMP_CLIMBOVERFROMCOVER] == BAT_JUMP_OVER_OBS_RUN
        && CObstacleProbe_t_HasPassedObstacle_005190B0(ObstacleProbe(self->m_pPed))) {
        RestoreCollision(self, collision);
        CColData_UpdateFromMatrix_004D1FE0(collision);
    }
    if ((uint8_t)CAnimBlendAssociation_HasFinished_004AAE50(AnyAnim(self)) == 0) {
        return;
    }

    RestoreCollision(self, collision);
    CColData_UpdateFromMatrix_004D1FE0(collision);
    CPed* ped = self->m_pPed;
    AT(uint8_t, ped, 0x2A9) = 0;
    AT(int32_t, ped, 0x2AC) = 0x3FD;
    EndClimb(self, physics);

    if (AT(int32_t, ObstacleProbe(self->m_pPed), 0xD0) == OBSTACLE_KIND_6) {
        // Down to the lower of the two bones (the feet (?)).
        Vec4 position = Position(self->m_pPed);
        const Frame_t* bone431 = UpdatedBone(self->m_pPed, 0x431);
        const Frame_t* bone3FB = UpdatedBone(self->m_pPed, 0x3FB);
        float lowest = bone3FB->world.m[3][1];
        float other = bone431->world.m[3][1];
        if (!(other > lowest)) {
            lowest = other;
        }
        position.y = (float)(lowest - 0.25);
        CAutoPed_SetPositionPushPeds_00520390(self->m_pPed, &position, 1);

        Vec4 rootTranslation = {0.0f, 0.94f, 0.0f, 0.0f};
        Hierarchy_t_SetBoneTransform_005BB930((Clump_t*)self->m_pPed->clump, BONE_ROOT, nullptr, &rootTranslation.x);
        ped = self->m_pPed;
        CallThis<void>(VFUNC(ped, 0x50), ped, (int32_t)0);
        CPed_SetPedState_004F84F0(self->m_pPed, PED_STATE_3);
        StandAtOnce(self);
        CPedBodyAnim_t_ChangeState_0048E970(self, 0);
    } else {
        if (AT(float, ObstacleProbe(self->m_pPed), 0x120) > 0.3f) {
            Vec4 position = Position(self->m_pPed);
            position.y = (float)(position.y - (double)0.2f);
            CAutoPed_SetPositionPushPeds_00520390(self->m_pPed, &position, 1);
        }
        CPed_SetPedState_004F84F0(self->m_pPed, PED_STATE_3);
    }

    Vec4 velocity = {physics->velocity[0], -2.5f, physics->velocity[2], physics->velocity[3]};
    CPointMassPhysics_SetVelocity_0058B470(physics, &velocity);
    CObstacleProbe_t_Reset_00519060(ObstacleProbe(self->m_pPed));
    CCharacter_UpdateLightingFromGround_004F7020(self->m_pPed, true);
    physics->feetFrictionEnabled = 1;
    DieIfPending(self);

    if (CObstacleProbe_t_GetFloorHeight_00518F20(ObstacleProbe(self->m_pPed)) < (double)0.8f) {
        cDMAudio_PlayOneShot_004C5400(self->m_pPed->soundEntityId, 0x13, 0.0f);
        cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 6, self->m_pPed, 1, 1);
    }
}

// Plays an idle, idle loop or reaction animation, or the hostage's slump, and stores the length of an
// idle, idle loop or reaction one in "length". Returns 0 if the ped could not start it. "force" also interrupts grappling and falling.
// @fn 0x0042CFC3 eax(ecx,s0,s1,s2)
extern "C" int32_t CPedBodyAnim_t_PlayIdleAnim_0042CFC3(CPedBodyAnim_t* self, int32_t animId, float* length, int32_t force)
{
    int32_t earlierRequest = self->requestedState;
    CAnimBlendHierarchy_t* const* anims = (CAnimBlendHierarchy_t* const*)self->m_pAnims;
    if (anims[animId] == nullptr) {
        // The message goes nowhere, and the code below reads the missing animation all the same.
        char message[152];
        sprintf(message, "Can't find hunter body idle anim %s (ped = %s)", g_BodyAnimNames_00689E78[animId].name,
            self->m_pPed->name);
    }

    int32_t current = self->currentState;
    if (force == 0
        && ((current >= BT_GRAPPLE_ATTACK1 && current <= BT_GRAPPLE_BREAK)
            || (current >= BT_FALL_LAUNCH && current <= BT_FALL_GETUP))) {
        return 0;
    }
    if (animId == BAT_FALL_DIE_HOSTAGE_SLUMP) {
        CPedBodyAnim_t_SetStateFallDie_0048CF40(self, animId);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self, 1);
        return 1;
    }
    if (current >= BT_JUMP_LAUNCH && current <= BT_JUMP_LAND) {
        self->m_blendDone = 1;
    }

    const BodyStateInfo* info = g_BodyStateInfo_00690008;
    bool isIdle = (animId >= info[BT_IDLE1].firstAnim && animId < info[BT_IDLELOOP1].firstAnim)
        || (animId >= BAT_ON_KNEES_TO_RECOVER && animId <= BAT_PUKE_TO_RECOVER);
    bool isIdleLoop = !isIdle && animId >= info[BT_IDLELOOP1].firstAnim && animId < info[BT_DAMAGE].firstAnim;

    if (isIdle || isIdleLoop) {
        *length = ((CAnimBlendHierarchy_t* const*)self->m_pAnims)[animId]->totalTime;
        int32_t blendedAnim;  // the one animation that is blended in even when forced
        int32_t state;
        if (isIdle) {
            CPedBodyAnim_t_SetStateIdle1_0048CAB0(self, animId);
            blendedAnim = BAT_IDLE_PIGGSY_SNIFF;
            state = BT_IDLE1;
        } else {
            CPedBodyAnim_t_SetStateIdleloop1_0048CAC0(self, animId);
            blendedAnim = BAT_IDLELOOP_ATT_PIGGSY_COWER;
            state = BT_IDLELOOP1;
        }
        if (force != 0) {
            CPedBodyAnim_t_TryChangeState_0048F5D0(self, animId != blendedAnim);
        } else {
            CPedBodyAnim_t_ChangeState_0048E970(self, 0);
        }

        int32_t twin = state + 1;
        current = self->currentState;
        if ((current != state && current != twin) || self->animIds[current] != animId) {
            self->requestedState = earlierRequest;
            return 0;
        }
        if (self->requestedState == state || self->requestedState == twin) {
            self->requestedState = current;
        }
    } else if (animId >= info[BT_REACT].firstAnim && animId < info[BT_KICK].firstAnim) {
        *length = ((CAnimBlendHierarchy_t* const*)self->m_pAnims)[animId]->totalTime;
        CPedBodyAnim_t_SetStateReact_0048CBE0(self, animId);
        CPedBodyAnim_t_ChangeState_0048E970(self, 0);
        if (self->currentState != BT_REACT) {
            self->requestedState = earlierRequest;
            return 0;
        }
    }
    CPedBodyAnim_t_Update_00410BA9(self);
    return 1;
}

// Update of torso state 25 (TT_READY): holds the first frame of the animation.
// @fn 0x00490DC0 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateStateReady_00490DC0(CPedTorsoAnim_t* self)
{
    CPedTorsoAnim_t_CheckCurrentAnim_004906D0(self);
    CAnimBlendAssociation_Start_004AAB80((CAnimBlendAssociation*)self->m_pCurAnim, 0.0f);
    CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)self->m_pCurAnim, 0.0f, 0);
    CPedTorsoAnim_t_UpdateBlendIn_00490750(self, 0, 0);
}
