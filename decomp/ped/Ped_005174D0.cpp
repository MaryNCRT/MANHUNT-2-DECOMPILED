// Ped jumping (launch, glide, land and the physics impulses), the ped's head entity, and two small
// CPed input helpers.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCharacterPhysTypeData.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/FaceAnim_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/String_t.h"

extern "C" {
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t a1);
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t a1);
void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape);
void* CPed_GetObstacleProbe_004F9410(CPed* self);
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
void CPedBodyAnim_t_SetStateFallLand_0048CE80(CPedBodyAnim_t* self, int32_t animId);
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);

void OnDiveUpEnd_005171B0(void* anim, CPed* ped);
void SetPhysicsJumping_00517530(void* physics, int32_t jumping);
void StartJumpLaunch_005176B0(CPedBodyAnim_t* bodyAnim, int32_t animId);
void StartJumpLand_005176F0(CPedBodyAnim_t* bodyAnim, int32_t animId);
void ProcessJumpPhase_00517E80(CPed* ped, int32_t phase);

word_t ColLineList_t_GetLine_004DB020(ColLineList_t* self, word_t index);
word_t ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, word_t index);
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
void CColData_CollideAllEntities_004D0F00(CColData* self);
void ClearQueryResults_004DD7B0();
int32_t ColSphere_t_FindAllHits_004DE920(ColSphere_t* self, uint32_t flags, word_t ignore);

void CCharacterPhysics_SetMoveVelocity_0058E9B0(CCharacterPhysics* self, float side, float forward, float forwardSpeed,
                                                float sideSpeed);
void CPointMassPhysics_SetVelocity_0058B470(CCharacterPhysics* self, const Vec4* velocity);
void CCharacterPhysics_ClearHitHistory_0058B910(CCharacterPhysics* self);
void Sub_0058B930(CCharacterPhysics* self);

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* other);

word_t cDMAudio_PlayOneShot_004C5400(word_t entityId, word_t sound, float a3);
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CPed* source, int32_t a3, int32_t a4);

void CEntity_UpdateSector_004E35D0(CEntity* self);
void CEntity_Render_004E5D90(CEntity* self);
void CEntity_Destructor_004E79A0(CEntity* self);
void* CEntity_LeaveSector_004E7940(CEntity* self, int32_t a1);
void CEntity_SetSector_004E2260(CEntity* self, void* sector);
void Frame_t_MarkDirty_005C0820(Frame_t* self);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
Atomic_t* Clump_t_GetFirstAtomic_005BBFE0(void* self);
void Clump_t_Destroy_005BC140(void* clump);
Material_t* MaterialList_t_GetMaterial_005C2E30(void* self, uint32_t index);
void PushSetRenderState_00609600(word_t state, word_t value);
word_t PopRenderState_006095B0();

word_t Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
void* FaceAnim_t_FaceAnim_t_005F87C0(void* self, void* ped);
void FaceAnim_t_Update_005F8C30(void* self, int32_t a1);
void FaceAnim_t_SetEmotion_005F86B0(void* self, int32_t emotion);
void FaceAnim_t_Dtor_005F8A20(void* self);  // FaceAnim_t destructor

SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
void* CSphere_t_operatorAssign_004A17C0(CSphere_t* self, const void* other);

int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
String_t* String_t_AppendChar_005FE030(String_t* self, char c);

extern ColResult_t** g_QueryResults_00705268;
extern uint8_t g_AiSoundManager_006E4B28[];
extern float g_JumpForwardInput_0076BE80;
extern float g_MouthSphereRadius_0069D464;
extern uint8_t vt_CPedHead_0065F7D4[];
}
// @abi 0x004FE010 void(ecx,s0)
// @abi 0x00503280 void(ecx,s0)
// @abi 0x004F9130 void(ecx,s0)
// @abi 0x004F9410 eax(ecx)
// @abi 0x004AADD0 void(ecx,s0,s1)
// @abi 0x004179DD eax(ecx)
// @abi 0x0048E970 void(ecx,s0)
// @abi 0x0048CE80 void(ecx,s0)
// @abi 0x00410BA9 void(ecx)
// @abi 0x005171B0 void(s0,s1)
// @abi 0x00517530 void(s0,s1)
// @abi 0x005176B0 void(s0,s1)
// @abi 0x005176F0 void(s0,s1)
// @abi 0x00517E80 void(s0,s1)
// @abi 0x004DB020 eax(ecx,s0)
// @abi 0x004DB640 eax(ecx,s0)
// @abi 0x004D1FE0 eax(ecx)
// @abi 0x004D0F00 void(ecx)
// @abi 0x004DD7B0 void()
// @abi 0x004DE920 eax(ecx,s0,s1)
// @abi 0x0058E9B0 void(ecx,s0,s1,s2,s3)
// @abi 0x0058B470 void(ecx,s0)
// @abi 0x0058B910 void(ecx)
// @abi 0x0058B930 void(ecx)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x00580390 void(ecx,s0,s1)
// @abi 0x0057E6F0 void(ecx,s0)
// @abi 0x004ADEE0 eax(ecx,s0)
// @abi 0x004C5400 eax(s0,s1,s2)
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
// @abi 0x004E35D0 void(ecx)
// @abi 0x004E5D90 void(ecx)
// @abi 0x004E79A0 void(ecx)
// @abi 0x004E7940 eax(ecx,s0)
// @abi 0x004E2260 void(ecx,s0)
// @abi 0x005C0820 void(ecx)
// @abi 0x005C0880 void(ecx)
// @abi 0x005BBFE0 eax(ecx)
// @abi 0x005BC140 void(s0)
// @abi 0x005C2E30 eax(ecx,s0)
// @abi 0x00609600 void(s0,s1)
// @abi 0x006095B0 eax()
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x005F87C0 eax(ecx,s0)
// @abi 0x005F8C30 void(ecx,s0)
// @abi 0x005F86B0 void(ecx,s0)
// @abi 0x005F8A20 void(ecx)
// @abi 0x0043EA00 eax(ecx,s0,s1)
// @abi 0x004A17C0 eax(ecx,s0)
// @abi 0x0057DBB0 eax(s0,s1)
// @abi 0x005FDDF0 eax(ecx,s0)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x005FE030 eax(ecx,s0:b)

enum {
    CLASS_PLAYER = 0x20F,

    BODY_STATE_JUMP_LAUNCH = 0x13,
    BODY_STATE_JUMP_GLIDE = 0x14,

    ANIM_JUMP_FROM_STAND = 0x46F,
    ANIM_JUMP_FROM_RUN_LATE = 0x470,   // second half of the run cycle
    ANIM_JUMP_FROM_RUN_EARLY = 0x471,  // first half of the run cycle, and all other states
    ANIM_JUMP_472 = 0x472,
    ANIM_FALL_LAND_DEAD = 0x589,

    COLLISION_SHAPE_JUMP = 4,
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

static inline Frame_t* RootFrame(void* clump)
{
    return ((Clump_t*)clump)->rootFrame;
}

// Body state "dive up": stops the torso and waits for the animation to end.
// @fn 0x005174D0 void(s0)
extern "C" void UpdateDiveUp_005174D0(CPed* ped)
{
    CPed_StopTorsoAction_004FE010(ped, 1);
    CAnimBlendAssociation_SetFinishCallback_004AADD0(GetActiveAnim(ped->m_pBodyAnim), (word_t)&OnDiveUpEnd_005171B0,
                                                     (word_t)ped);
}

// Animation finish callback of the jump launch.
// @fn 0x00517710 void(s0,s1)
extern "C" void OnJumpLaunchEnd_00517710(void* anim, CPed* ped)
{
    CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    if (bodyAnim->currentState != 0x4C && bodyAnim->currentState != 0x4D &&
        bodyAnim->animIds[BODY_STATE_JUMP_LAUNCH] != ANIM_JUMP_472) {
        SetPhysicsJumping_00517530(ped->physics, 0);
        AT(int32_t, ped, 0x3CC) = 1;
    }
}

// Body state "jump launch".
// @fn 0x00517760 void(s0)
extern "C" void UpdateJumpLaunch_00517760(CPed* ped)
{
    CAnimBlendAssociation_SetFinishCallback_004AADD0(GetActiveAnim(ped->m_pBodyAnim),
                                                     (word_t)&OnJumpLaunchEnd_00517710, (word_t)ped);
    int32_t torsoState = ped->m_pTorsoAnim->m_state;
    if (torsoState != 0x12 && torsoState != 0x13 && torsoState != 0x10 && torsoState != 0x11) {
        CPed_StopTorsoAction_004FE010(ped, 1);
    }
    AT(int32_t, ped->physics, 0xBC) = 0;
    SetPhysicsJumping_00517530(ped->physics, 1);
    CPed_SetCombatStanceTimer_00503280(ped, 0);
}

// Switches to the jump collision shape and tests for something overhead (a surface facing down).
// If there is, the normal shape is restored and the ped may not jump.
// @fn 0x00517810 al(s0)
extern "C" bool CanJump_00517810(CPed* ped)
{
    CPed_SetCollisionShape_004F9130(ped, COLLISION_SHAPE_JUMP);
    if (ped->collisionShape != COLLISION_SHAPE_JUMP) {
        return true;
    }
    ColLine_t* line = (ColLine_t*)ColLineList_t_GetLine_004DB020(((CColData*)ped->collisionObject)->archetype->lines, 0);
    line->End.y = 0.6f;
    CColData_UpdateFromMatrix_004D1FE0((CColData*)ped->collisionObject);
    ColSphere_t* sphere =
        (ColSphere_t*)ColSphereList_t_GetSphere_004DB640(((CColData*)ped->collisionObject)->instance->spheres, 0);
    ClearQueryResults_004DD7B0();
    if (ColSphere_t_FindAllHits_004DE920(sphere, 0x8007210, 0) != 0) {
        ColResult_t* hit = g_QueryResults_00705268[0];
        if (hit != nullptr && hit->normal.y < -0.2f) {
            CPed_SetCollisionShape_004F9130(ped, 0);
            CColData_UpdateFromMatrix_004D1FE0((CColData*)ped->collisionObject);
            return false;
        }
    }
    return true;
}

// Player jump: sets the movement speed from the input and adds the upward jump velocity.
// @fn 0x005178B0 void(s0,s1,s2)
extern "C" void ApplyJumpImpulse_005178B0(CCharacterPhysics* physics, float side, float forward)
{
    CCharacterPhysTypeData* typeData = (CCharacterPhysTypeData*)physics->typeData;
    CallThis<void>(VFUNC(physics, 0x3C), physics);
    CCharacterPhysics_SetMoveVelocity_0058E9B0(physics, side, forward, typeData->jumpForwardVelocity,
                                               typeData->jumpSideVelocity);
    Vec4 impulse = {0.0f, (float)(typeData->jumpForce * 25.0), 0.0f, 0.0f};
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&velocity, physics->velocity, &impulse);
    CPointMassPhysics_SetVelocity_0058B470(physics, &velocity);
    CCharacterPhysics_ClearHitHistory_0058B910(physics);
}

// Jump of the other peds: velocity along the given direction plus the upward jump velocity.
// @fn 0x00517950 void(s0,s1)
extern "C" void ApplyJumpForwardImpulse_00517950(CCharacterPhysics* physics, const Vec4* direction)
{
    CallThis<void>(VFUNC(physics, 0x3C), physics);
    CCharacterPhysTypeData* typeData = (CCharacterPhysTypeData*)physics->typeData;
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    velocity.x = typeData->jumpSideVelocity * direction->x;
    velocity.z = typeData->jumpForwardVelocity * direction->z;
    velocity.y = (float)(typeData->jumpForce * 25.0 + physics->velocity[1]);
    CPointMassPhysics_SetVelocity_0058B470(physics, &velocity);
    CCharacterPhysics_ClearHitHistory_0058B910(physics);
}

// Starts the jump launch unless a jump is already going on or something is overhead. Always true.
// @fn 0x00517A10 al(s0,s1:b)
extern "C" bool StartJump_00517A10(CPed* ped, bool moving)
{
    int32_t bodyState = ped->m_pBodyAnim->currentState;
    if (bodyState == BODY_STATE_JUMP_LAUNCH || bodyState == BODY_STATE_JUMP_GLIDE) {
        return true;
    }
    CColData* collision = (CColData*)ped->collisionObject;
    collision->disabled &= 0xFE;
    collision->ignoreEntities = 0;
    CColData_CollideAllEntities_004D0F00((CColData*)ped->collisionObject);
    AT(int32_t, ped, 0xF38) = 0;
    if (!CanJump_00517810(ped)) {
        return true;
    }

    int32_t animId = ANIM_JUMP_FROM_STAND;
    if (moving) {
        animId = ANIM_JUMP_FROM_RUN_EARLY;
        CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
        if (bodyAnim->currentState == 6 || bodyAnim->currentState == 7) {
            // each half of the run cycle has its own jump, probably one per leading foot (?)
            CAnimBlendAssociation* anim = CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim);
            float progress = anim->currentTime / ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
            if (!(progress < 0.5f)) {
                animId = ANIM_JUMP_FROM_RUN_LATE;
            }
        }
    }
    StartJumpLaunch_005176B0(ped->m_pBodyAnim, animId);
    ped->m_pBodyAnim->m_blendDone = 1;
    CPedBodyAnim_t_ChangeState_0048E970(ped->m_pBodyAnim, 0);
    SetPhysicsJumping_00517530(ped->physics, 1);
    return true;
}

// Gives the ped its take-off velocity: the player's from the input, others' from their jump direction.
// @fn 0x00517B00 void(s0)
extern "C" void LaunchJump_00517B00(CPed* ped)
{
    if ((ped->classFlags & CLASS_PLAYER) == CLASS_PLAYER) {
        void* probe = CPed_GetObstacleProbe_004F9410(ped);
        float forward = 0.0f;
        if (AT(int32_t, probe, 0xD0) == 1 && g_JumpForwardInput_0076BE80 > 0.0f) {
            forward = g_JumpForwardInput_0076BE80;
        }
        ApplyJumpImpulse_005178B0((CCharacterPhysics*)ped->physics, 0.0f, forward);
        return;
    }
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&direction, &AT(Vec4, ped, 0xF80), 1.35f);
    ApplyJumpForwardImpulse_00517950((CCharacterPhysics*)ped->physics, &direction);
}

// Body state "jump glide": on touching the ground plays the landing sound and starts the landing,
// or the dead fall when the ped has no health left.
// @fn 0x00517FD0 void(s0)
extern "C" void UpdateJumpGlide_00517FD0(CPed* ped)
{
    CCharacterPhysics* physics = (CCharacterPhysics*)ped->physics;
    if (physics->hasGroundContact != 0) {
        cDMAudio_PlayOneShot_004C5400(ped->soundEntityId, 0x13, 0.0f);
        cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 6, ped, 1, 1);
        if (ped->health <= 0.0f) {
            CPedBodyAnim_t_SetStateFallLand_0048CE80(ped->m_pBodyAnim, ANIM_FALL_LAND_DEAD);
        } else {
            CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
            StartJumpLand_005176F0(bodyAnim, bodyAnim->animIds[BODY_STATE_JUMP_GLIDE] + 6);
            CPedBodyAnim_t_Update_00410BA9(ped->m_pBodyAnim);
        }
        CPedBodyAnim_t_ChangeState_0048E970(ped->m_pBodyAnim, 0);
    }
    AT(int32_t, physics, 0xBC) = 1;
    ProcessJumpPhase_00517E80(ped, 1);
}

// Body state "jump land".
// @fn 0x00518080 void(s0)
extern "C" void UpdateJumpLand_00518080(CPed* ped)
{
    Sub_0058B930((CCharacterPhysics*)ped->physics);
    CallThis<void>(VFUNC(ped, 0x1C4), ped);
    ProcessJumpPhase_00517E80(ped, 2);
}

// @fn 0x0051C590 eax(ecx)
extern "C" int32_t CPed_IsInCombatStance_0051C590(CPed* self)
{
    return self->combatStanceTimer > 0.0f ? 1 : 0;
}

// @fn 0x0051C5B0 void(ecx)
extern "C" void CPed_ClearInputs_0051C5B0(CPed* self)
{
    for (int i = 0; i < 54; i++) {
        self->prevInputs[i] = 0;
        self->inputs[i] = 0;
    }
}

// Moves the head to the given matrix and updates its face animation, creating it when needed.
// @fn 0x00522CA0 void(ecx,s0)
extern "C" void CPedHead_SyncToBody_00522CA0(CPedHead* self, const Matrix* matrix)
{
    if (AT(void*, self->clump, 0x4) == nullptr) {
        CEntity_UpdateSector_004E35D0(self);
    }
    Matrix_Assign_0057E6F0(&RootFrame(self->clump)->local, matrix);
    Frame_t_MarkDirty_005C0820(RootFrame(self->clump));
    if (self->ownerPed == nullptr) {
        return;
    }
    if (self->faceAnim == nullptr) {
        void* memory = (void*)Mem_Alloc_00580ED0(0x2C);
        self->faceAnim = memory != nullptr ? FaceAnim_t_FaceAnim_t_005F87C0(memory, self->ownerPed) : nullptr;
    }
    if (self->ownerPed != nullptr && self->faceAnim != nullptr) {
        FaceAnim_t_Update_005F8C30(self->faceAnim, 1);
    }
}

// Draws the head with the skin texture of its variant.
// @fn 0x00522D40 void(ecx)
extern "C" void CPedHead_Render_00522D40(CPedHead* self)
{
    // both the head and the body need more than one skin texture
    if (AT(uint32_t, self->typeData, 0x1DC) > 1 && AT(uint32_t, ((CPed*)self->ownerPed)->typeData, 0x13EC) > 1 &&
        AT(int32_t, self, 0x1C0) == 0) {
        Atomic_t* atomic = Clump_t_GetFirstAtomic_005BBFE0(self->clump);
        // the material list is the first member of the geometry
        Material_t* material = MaterialList_t_GetMaterial_005C2E30(atomic->geometry, 0);
        void** skinTextures = &AT(void*, self->typeData, 0x1CC);
        material->texture = self->skinVariant < 4 ? skinTextures[self->skinVariant] : skinTextures[0];
    }
    PushSetRenderState_00609600(2, 0);
    CEntity_Render_004E5D90(self);
    PopRenderState_006095B0();
}

// The argument is not used: the emotion is always 2. Returns 0 when there is no face animation.
// @fn 0x00522DE0 eax(ecx,s0)
extern "C" int32_t CPedHead_PlayFaceAnim2_00522DE0(CPedHead* self, word_t unused)
{
    if (self->faceAnim == nullptr) {
        return 0;
    }
    FaceAnim_t_SetEmotion_005F86B0(self->faceAnim, 2);
    return 1;
}

// @fn 0x00522E00 void(ecx,s0)
extern "C" void CPedHead_SetOwnerPed_00522E00(CPedHead* self, CPed* owner)
{
    self->ownerPed = owner;
}

// @fn 0x00522F20 void(ecx)
extern "C" void CPedHead_Destructor_00522F20(CPedHead* self)
{
    void* faceAnim = self->faceAnim;
    self->vtable = (void**)vt_CPedHead_0065F7D4;
    if (faceAnim != nullptr) {
        FaceAnim_t_Dtor_005F8A20(faceAnim);
        Mem_Free_00580EF0(faceAnim);
    }
    if (self->altClump != nullptr) {
        Clump_t_Destroy_005BC140(self->altClump);
        self->altClump = nullptr;
    }
    CEntity_Destructor_004E79A0(self);
}

// Swaps the high and low detail clumps, keeping the head's position and world sector.
// @fn 0x00522F70 eax(ecx,s0)
extern "C" int32_t CPedHead_SetLod_00522F70(CPedHead* self, int32_t useLowDetail)
{
    if (self->altClump == nullptr || useLowDetail == self->useLowDetail) {
        return 1;
    }
    void* oldClump = self->clump;
    void* sector = CEntity_LeaveSector_004E7940(self, 0);
    self->clump = self->altClump;
    self->altClump = oldClump;

    Frame_t* oldFrame = RootFrame(oldClump);
    if (oldFrame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(oldFrame);
    }
    Matrix_t_operatorAssign_004ADEE0(&RootFrame(self->clump)->local, &oldFrame->world);

    oldFrame = RootFrame(self->altClump);
    if (oldFrame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(oldFrame);
    }
    Frame_t* newFrame = RootFrame(self->clump);
    if (newFrame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(newFrame);
    }
    Matrix_t_operatorAssign_004ADEE0(&newFrame->world, &oldFrame->world);

    if (sector != nullptr) {
        CEntity_SetSector_004E2260(self, sector);
    }
    self->useLowDetail = useLowDetail;
    return 1;
}

// World position of the mouth.
// @fn 0x00523050 void(ecx,s0)
extern "C" void CPedHead_GetMouthPosition_00523050(CPedHead* self, Vec4* out)
{
    Vec4 offset = {0.137f, 0.0f, -0.07f, 0.0f};
    Vec3_RotateBy_00580390(out, &offset, &RootFrame(self->clump)->local);
    Vec3_Add_0060D800(out, out, RootFrame(self->clump)->local.m[3]);
}

// @fn 0x005230B0 void(ecx,s0)
extern "C" void CPedHead_GetMouthSphere_005230B0(CPedHead* self, CSphere_t* out)
{
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    CPedHead_GetMouthPosition_00523050(self, &position);
    SearchSphere_t sphere;
    CSphere_t_operatorAssign_004A17C0(
        out, SearchSphere_t_Constructor_0043EA00(&sphere, &position, g_MouthSphereRadius_0069D464));
}

// @fn 0x00523AD0 eax(ecx,s0:b)
extern "C" CPedHead* CPedHead_ScalarDeletingDtor_00523AD0(CPedHead* self, uint8_t flags)
{
    CPedHead_Destructor_00522F20(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Constructs `out` as the name followed by a random number from 1 to `count` (at most two digits).
// @fn 0x0053CD70 eax(s0,s1,s2)
extern "C" String_t* MakeRandomNumberedName_0053CD70(String_t* out, const String_t* name, int32_t count)
{
    int32_t number = RandomIntInRange_0057DBB0(1, count);
    String_t_String_t_005FDDF0(out, (word_t)(name->length + 3));
    String_t_AssignString_005FDD40(out, name);
    int32_t units = number;
    if (number >= 10) {
        float tensExact = (float)(number / 10.0);
        float tensFloor = (float)floor(tensExact);
        int32_t tens = (int32_t)tensFloor;
        String_t_AppendChar_005FE030(out, (char)(tens + '0'));
        units = number - tens * 10;
    }
    String_t_AppendChar_005FE030(out, (char)(units + '0'));
    String_t_AppendChar_005FE030(out, '\0');
    return out;
}
