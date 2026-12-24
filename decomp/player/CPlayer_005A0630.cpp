// CPlayer: lifting bodies, aiming at peds and choosing who can be targeted, starting ordinary and jump executions,
// making room for an environment execution, the failed sneak minigame and animations played by the level script.
#include <float.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/cMusicManager.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_FREE_LOOK = 0x40000,
    PLAYER_CARRYING_BODY = 0x200000,
    PLAYER_EXECUTION_RELEASED = 0x80000000,  // (?) the execute button was let go too early
};

// Bits of CPed::pedFlags
enum : uint32_t {
    PED_FLAG_10 = 0x10,  // dead (?): such a ped can be picked up and is no target
    PED_FLAG_20 = 0x20,  // picks the other pick-up animation
    PED_FLAG_400 = 0x400,
    PED_FLAG_800 = 0x800,
    PED_FLAG_4000000 = 0x4000000,
    PED_FLAG_VISIBLE_TO_PLAYER = 0x8000000,  // (?) set on the locked ped
    PED_FLAG_80000000 = 0x80000000,
};

enum : uint32_t {
    PED308_FLAG_1 = 0x1,
    ENTITY_ON_SCREEN = 0x11,  // (?) either bit: the bones are up to date
    CLASS_PED_BITS = 0x7,     // all three set in CEntity::classFlags: a character
    CLASS_1F = 0x1F,          // (?) a hunter, so the carried entity is a body
    ANIM_LINKED = 0x1,
    ANIM_FLAG_4 = 0x4,
    ANIM_FLAG_800 = 0x800,
};

enum : int32_t {
    BODY_STAND = 0,
    BODY_STAND_MOVE = 1,  // (?)
    BODY_IDLE1 = 0x09,
    BODY_IDLELOOP2 = 0x0C,
    BODY_0E = 0x0E,
    BODY_2D = 0x2D,
    BODY_2E = 0x2E,
    BODY_WALL_TRANSITION = 0x31,
    BODY_32 = 0x32,
    BODY_33 = 0x33,
    BODY_WALL_FIRE = 0x37,

    TORSO_DEFAULT = 0,
    TORSO_6 = 6,
    TORSO_7 = 7,
    TORSO_8 = 8,
    TORSO_19 = 0x19,
    TORSO_1A = 0x1A,

    TORSO_ANIM_PICK_UP = 0x197,
    TORSO_ANIM_PICK_UP_FLAG_20 = 0x198,
    ANIM_NONE = 0x820,

    BONE_SPINE = 0x448,  // (?)
    BONE_HEAD = 0x3E9,
    BONE_446 = 0x446,

    HIT_ENTITY = 8,
    WEAPON_CLASS_FIREARM = 3,
    LOCK_MODE_2 = 2,
    EXECUTION_STATE_JUMP = 5,
    EXECUTE_KIND_55 = 0x55,  // the animation pair of the failed sneak minigame

    ITEM_2C = 0x2C,
    ITEM_2D = 0x2D,
    ITEM_2E = 0x2E,
    ITEM_2F = 0x2F,
    ITEM_6E = 0x6E,  // allowed for executions although it is no melee weapon
    ITEM_77 = 0x77,
    ITEM_78 = 0x78,
    ANIM_GROUP_11 = 0x11,
    ANIM_GROUP_12 = 0x12,
    ANIM_GROUP_56 = 0x56,  // no execution with it

    EXECUTION_NORMAL = 0,  // last argument of the test whether a ped can be executed
    EXECUTION_JUMP = 2,
};

extern "C" {
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0043DB80 eax(ecx,s0)
Vec4* Vec3DivideScalar_0043DB80(Vec4* self, float divisor);
// @abi 0x0043E9D0 eax(s0,s1)
Vec4* Vec3Negate_0043E9D0(Vec4* out, const Vec4* v);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x00580050 st0(ecx,s0:4)
float Vec3_HorizontalAngleTo_00580050(const Vec4* self, Vec4 target);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec4* axis, float degrees);
// @abi 0x004202B0 void(s0,s1,s2)
void ClampFloat_004202B0(float* value, float min, float max);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x0049AA50 st0(s0)
float ArcSin_0049AA50(float x);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x0041AFC0 eax(ecx)
void* List_t_GetNext_0041AFC0(PtrList_t* self);

// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00494630 eax(ecx,s0)
ColLine_t* CopyStruct48_00494630(ColLine_t* self, const ColLine_t* other);
// @abi 0x004D6730 eax(ecx,s0)
int32_t ColLine_t_TestLineClear_004D6730(ColLine_t* self, uint32_t mask);
// @abi 0x00434A8C eax(ecx,s0,s1,s2,s3,s4:b)
int32_t ColLine_t_HitAll_00434A8C(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                  int32_t boundsOnly, uint8_t filterByMaterial);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x004DD7E0 void()
void SortQueryResults_004DD7E0();

// @abi 0x004AACD0 eax(ecx,s0)
int32_t CAnimBlendAssociation_UpdateBlend_004AACD0(CAnimBlendAssociation* self, float timeStep);
// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
// Stores the float at +18, which is the blend amount here; the linker folded several such setters together.
// @abi 0x0054FEA0 void(ecx,s0)
void TvGlitch_t_SetHeight_0054FEA0(CAnimBlendAssociation* self, float amount);
// @abi 0x005E09A0 void(s0,s1)
void OnScriptText_005E09A0(void* message, CEntity* entity);

// @abi 0x0048CAD0 void(ecx,s0,s1,s2,s3:b)
void CPedBodyAnim_t_SetStateDamageExecute_0048CAD0(CPedBodyAnim_t* self, word_t kind, word_t variant, float a3,
                                                   uint8_t a4);
// @abi 0x007CDC00 void(ecx,s0,s1)
void CPedBodyAnim_t_SetStateUseExecute_007CDC00(CPedBodyAnim_t* self, int32_t kind, int32_t variant);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x007CD8D0 eax(ecx)
int32_t CPedBodyAnim_t_IsExecuteDamage_007CD8D0(CPedBodyAnim_t* self);
// @abi 0x007C1630 eax(ecx)
int32_t IsValue150InRange_007C1630(CPedBodyAnim_t* self);
// @abi 0x004AE400 eax(ecx,s0)
int32_t CPedBodyAnim_t_FindAnimIndexByName_004AE400(CPedBodyAnim_t* self, const char* name);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x00489EB0 void(ecx,s0)
void CPedBodyAnim_t_FadeOutOldAnims_00489EB0(CPedBodyAnim_t* self, float time);

// @abi 0x00402040 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartUse_00402040(CPedTorsoAnim_t* self, int32_t anim);
// @abi 0x00597F60 void(ecx)
void CPedTorsoAnim_t_KeepRequestedState_00597F60(CPedTorsoAnim_t* self);
// @abi 0x004930C0 void(ecx,s0)
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x004F78C0 eax(ecx)
int32_t CPedTorsoAnim_t_IsHolding_004F78C0(CPedTorsoAnim_t* self);
// @abi 0x00402540 eax(ecx)
int32_t CPedTorsoAnim_t_IsAiming_00402540(CPedTorsoAnim_t* self);
// @abi 0x004919C0 eax(ecx,s0,s1,s2)
int32_t CPedTorsoAnim_t_RequestState_004919C0(CPedTorsoAnim_t* self, int32_t state, int32_t anim, int32_t skipBlend);
// @abi 0x00493740 eax(ecx,s0)
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);

// @abi 0x0046BAC0 eax(ecx)
word_t AiGoal_t_GetType_0046BAC0(void* self);
// @abi 0x0051CCE0 eax(ecx,s0)
int32_t CAutoPed_StartIdle_0051CCE0(CAutoPed* self, const Vec4* direction);
// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00527320 eax(ecx)
int32_t CWeaponCollectable_GetAnimGroup_00527320(CWeaponCollectable* self);
// @abi 0x00525D60 void(s0,s1)
void Collectable_RecordNameFromType_00525D60(int32_t type, char* name);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);

// @abi 0x0042E11D al(ecx)
bool CPed_IsCrawling_0042E11D(CPed* self);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x00523050 void(ecx,s0)
void CPedHead_GetMouthPosition_00523050(CPedHead* self, Vec4* out);
// @abi 0x004F84F0 void(ecx,s0)
void CPed_SetPedState_004F84F0(CPed* self, word_t state);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004F9450 void(ecx)
void CPed_SetExecutionState3_004F9450(CPed* self);
// @abi 0x004FE010 void(ecx,s0)
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t endBlends);
// @abi 0x00505360 void(ecx,s0,s1)
void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force);
// @abi 0x00506E40 eax(ecx,s0,s1,s2)
int32_t CPed_PlayFullBodyAnim_00506E40(CPed* self, word_t anim, float* length, int32_t force);
// @abi 0x00506F50 void(ecx,s0,s1,s2,s3,s4)
void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow,
                                 int32_t skipFitTest, int32_t freeze);
// @abi 0x004FEEF0 void(ecx)
void CPed_UpdateMatrixBlend_004FEEF0(CPed* self);

// @abi 0x00414B46 void(ecx,s0)
void CPlayer_PutDownBody_00414B46(CPlayer* self, int32_t quick);
// @abi 0x005981A0 eax(ecx)
word_t CPlayer_IsExecutionPending_005981A0(CPlayer* self);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x00598EB0 void(ecx)
void CPlayer_StopFreeLook_00598EB0(CPlayer* self);
// @abi 0x00599290 al(ecx)
bool CPlayer_IsFreeAiming_00599290(CPlayer* self);
// @abi 0x00599840 eax(ecx)
int32_t CPlayer_GetExecutionLevel_00599840(CPlayer* self);
// @abi 0x00599950 void(ecx)
void CPlayer_PrepareJumpExecution_00599950(CPlayer* self);
// @abi 0x00599AE0 void(ecx)
void CPlayer_PrepareExecution_00599AE0(CPlayer* self);
// @abi 0x004278F6 eax(ecx)
int32_t CPlayer_IsTargetLockActive_004278F6(CPlayer* self);
// @abi 0x0059D8D0 eax(ecx,s0,s1,s2)
int32_t CPlayer_CanSeeTarget_0059D8D0(CPlayer* self, CPed* target, int32_t useFirstRange, float margin);
// Whether the player can execute the ped from where he stands. noRoom becomes 1 when he does not fit behind it.
// @abi 0x00434C42 eax(ecx,s0,s1,s2,s3)
int32_t CPlayer_CanExecute_00434C42(CPlayer* self, CPed* ped, int32_t wasTarget, int32_t* noRoom, int32_t kind);
// @abi 0x0059EA10 al(ecx,s0,s1)
bool CPlayer_IsSpaceClear_0059EA10(CPlayer* self, const Vec4* position, const Vec4* direction);
// @abi 0x005A0030 al(s0,s1,s2,s3,s4,s5:b)
bool CPlayer_HasLineOfSight_005A0030(CPed* from, CPed* to, float startDistance, float endDistance, float maxHeight,
                                     bool closestHit);

// @abi 0x004C7850 void(ecx,s0,s1,s2)
void cMusicManager_PrepareExecutionAudio_004C7850(cMusicManager* self, const char* weapon, int32_t level, int32_t kind);
// @abi 0x005CAE70 al(ecx,s0,s1,s2:b)
bool FollowCamera_t_SelectPreset_005CAE70(void* self, const char* name, float a2, bool a3);
// @abi 0x005AEFC0 void()
void Sub_005AEFC0();
// @abi 0x005AEFE0 void()
void Sub_005AEFE0();

extern LinkedListNode_t* g_PedList_00758838;
extern LinkedListNode_t* g_PedListCursor_00758840;  // next node of the walk in progress
extern PtrList_t g_Hunters_00758834;                // the same list as a whole
extern const Vec4 g_AxisY_006B3228;
extern Camera_t* g_Camera_00789488;
extern cMusicManager g_MusicManager_006FC1B8;
extern uint8_t g_Unknown_0076F4BC;
extern uint16_t g_00690154;
extern int32_t g_UnloadedWorldResult_00704FF8;  // what a query answers outside the loaded world
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern float g_MaxHeightBelowPed_006D0244;
extern float g_MaxHeightAbovePed_006D0B44;
extern float g_MinAimPitch_00699188;  // degrees
extern float g_MaxAimPitch_0069918C;
}

// Rows of a matrix: 0 right, 1 up, 2 forward, 3 position.
static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

static inline Vec4* RowOf(const CEntity* entity, int row)
{
    return Row(&((Clump_t*)entity->clump)->rootFrame->local, row);
}

static inline Vec4* Forward(const CEntity* entity)
{
    return RowOf(entity, 2);
}

static inline Vec4* Position(const CEntity* entity)
{
    return RowOf(entity, 3);
}

static inline bool IsNearZero(const Vec4& v)
{
    return __builtin_fabsf(v.x) <= 1e-5f && __builtin_fabsf(v.y) <= 1e-5f && __builtin_fabsf(v.z) <= 1e-5f;
}

static inline void NormaliseUnlessZero(Vec4* v)
{
    if (!IsNearZero(*v)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

static inline float ToDegrees(float radians)
{
    return (float)((double)radians * 180.0 / (double)3.1415927f);
}

static inline float AngleFromCosine(float cosine)
{
    ClampFloat_004202B0(&cosine, -1.0f, 1.0f);
    return ToDegrees(ACos_004226E0(cosine));
}

static inline const Matrix* WorldMatrix(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &frame->world;
}

// The next ped of the walk whose cursor is g_PedListCursor, null at the end.
static inline CPed* NextPed()
{
    LinkedListNode_t* node = g_PedListCursor_00758840;
    if (!node) {
        return nullptr;
    }
    CPed* ped = (CPed*)node->data;
    g_PedListCursor_00758840 = node->next;
    return ped;
}

// Stops the physics of an entity that has just been placed.
static inline void ResetPhysics(CEntity* entity)
{
    CallThis<void>(VFUNC(entity->physics, 0x44), entity->physics);
    CallThis<void>(VFUNC(entity->physics, 0x38), entity->physics);
}

// The player lost the sneak minigame to this ped (?): when the ped is within 10 m, at most 0.25 higher or lower, and
// the first 3.95 m from the player towards it are free, puts the ped 2 m in front of the player, face to face, and
// starts the animations in which the ped attacks the player.
// @fn 0x005A0630 al(ecx,s0)
extern "C" bool CPlayer_StartQteFailExecution_005A0630(CPlayer* self, CAutoPed* ped)
{
    if (CPed_IsCrawling_0042E11D(self) || (self->playerFlags & PLAYER_CARRYING_BODY)) {
        return false;
    }
    if (!(ped->health > 0.0f) || (ped->pedFlags & PED_FLAG_4000000)) {
        return false;
    }

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, Position(ped), Position(self));
    float distance = Vec3_Length_0060DA40(&direction);
    if (distance > 10.0f) {
        return false;
    }
    // The end of the tested line is given as a distance before the ped; it lies 3.95 m from the player.
    float missing = (float)((double)3.95f - distance);
    if (!CPlayer_HasLineOfSight_005A0030(self, ped, 0.0f, -missing, 0.25f, false)) {
        return false;
    }
    Vec3DivideScalar_0043DB80(&direction, distance);

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &direction, 2.0f);
    Vec4 pedPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&pedPosition, Position(self), &offset);
    Vec4 pedDirection;
    Vec3Negate_0043E9D0(&pedDirection, &direction);
    Vec3_Scale_0060D860(&offset, &direction, 1.0f);
    Vec4 pointAhead = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&pointAhead, Position(self), &offset);

    Vec4 ownDirection = direction;
    if (self->playerFlags & PLAYER_FREE_LOOK) {
        CPlayer_StopFreeLook_00598EB0(self);
    }

    *Forward(self) = ownDirection;
    Vec4 axisZ = {0.0f, 0.0f, 1.0f, 0.0f};
    float heading = Vec3_HorizontalAngleTo_00580050(&ownDirection, axisZ);
    CallThis<void>(VFUNC(self, 0x1C0), self, heading, (int32_t)1);  // SetHeading

    CallThis<void>(VFUNC(ped, 0x3C), ped, &pedPosition, (int32_t)1);  // SetPosition
    *Forward(ped) = pedDirection;
    heading = (float)((double)heading + 180.0);
    CallThis<void>(VFUNC(ped, 0x1C0), ped, heading, (int32_t)1);  // SetHeading
    CAutoPed_StartIdle_0051CCE0(ped, &pedDirection);
    ((CColData*)ped->collisionObject)->useBoxTest = 1;
    ((CColData*)ped->collisionObject)->disabled |= 1;
    ResetPhysics(ped);
    CPed_SetPedFlag_004F95C0(ped, PED_FLAG_800, 1);

    CallThis<void>(VFUNC(self, 0x1B8), self, &pointAhead, (int32_t)1);  // (?) turns to the point
    CPed_SetPedState_004F84F0(self, 0);
    ((CColData*)self->collisionObject)->useBoxTest = 1;
    ResetPhysics(self);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 1);

    if (self->m_pBodyAnim) {
        g_00690154 = 0x80;
        CPedBodyAnim_t_SetStateDamageExecute_0048CAD0(self->m_pBodyAnim, EXECUTE_KIND_55, 0, 0.0f, 0);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
    }
    CPedBodyAnim_t* pedAnim = ped->m_pBodyAnim;
    if (pedAnim) {
        CPedBodyAnim_t_SetStateUseExecute_007CDC00(pedAnim, EXECUTE_KIND_55, 0);
        CPedBodyAnim_t_TryChangeState_0048F5D0(pedAnim, 1);
    }

    Sub_005AEFE0();
    FollowCamera_t_SelectPreset_005CAE70(g_Camera_00789488, "QTM_FAIL_01", 0.0f, false);
    Sub_005AEFC0();
    return true;
}

// Looks for a body within 10 m in front of the player that nothing blocks. Remembers it and, when asked to, starts
// the pick-up animation.
// @fn 0x005A1A80 eax(ecx,s0)
extern "C" int32_t CPlayer_TryPickUpBody_005A1A80(CPlayer* self, int32_t startAnim)
{
    if (!CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)1)) {
        return 0;
    }
    if (self->m_pTorsoAnim->disabled || self->m_pTorsoAnim->m_state == TORSO_1A) {
        return 0;
    }

    g_PedListCursor_00758840 = g_PedList_00758838;
    while (CPed* ped = NextPed()) {
        if (!(ped->pedFlags & PED_FLAG_10)) {
            continue;
        }
        Vec4 fromPed = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&fromPed, Position(self), Position(ped));
        float distance = Vec3_Length_0060DA40(&fromPed);
        fromPed.y = 0.0f;
        NormaliseUnlessZero(&fromPed);
        Vec4 forward = *Forward(self);
        if (!(distance < 10.0f) || !(Vec3_Dot_0060D8E0(&forward, &fromPed) < -0.55f)) {
            continue;
        }

        Vec4 ownHeight = {0.0f, 1.7f, 0.0f, 0.0f};
        Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&start, Position(self), &ownHeight);
        Vec4 pedHeight = {0.0f, 1.7f, 0.0f, 0.0f};
        Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&end, Position(ped), &pedHeight);
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
        if (ColLine_t_TestLineClear_004D6730(&line, 0xFFFFFFFE) != 0) {
            continue;
        }

        if (startAnim) {
            CPedTorsoAnim_t_StartUse_00402040(self->m_pTorsoAnim, (ped->pedFlags & PED_FLAG_20)
                                                                      ? TORSO_ANIM_PICK_UP_FLAG_20
                                                                      : TORSO_ANIM_PICK_UP);
            CPedTorsoAnim_t_KeepRequestedState_00597F60(self->m_pTorsoAnim);
            CPedTorsoAnim_t_AdvanceState_004930C0(self->m_pTorsoAnim, 0);
        }
        self->toggledPed = ped;
        return 1;
    }
    return 0;
}

// Where to aim at a ped: the head when it is locked on or the player's firearm reaches it, else the chest. For a ped
// without current bones (?) a height above its position, or the position itself when it lies down.
// @fn 0x005A2660 void(ecx,s0,s1,s2)
extern "C" void CPlayer_GetAimPoint_005A2660(CPlayer* self, CPed* target, Vec4* point, int32_t lockedWithFirearm)
{
    if (target->flags & ENTITY_ON_SCREEN) {
        if (lockedWithFirearm) {
            bool visible = (target->pedFlags & PED_FLAG_VISIBLE_TO_PLAYER) == PED_FLAG_VISIBLE_TO_PLAYER;
            bool inRange = CPed_HasFirearm_004F89A0(self) && !visible
                && CPlayer_CanSeeTarget_0059D8D0(self, target, 1, 0.0f) != 0;
            if (visible || inRange) {
                if (target->head) {
                    CPedHead_GetMouthPosition_00523050(target->head, point);
                    return;
                }
                Vec4 offset = {0.0f, 0.1f, 0.0f, 0.0f};
                Frame_t* head = CPed_GetBoneNode_004F7E00(target, BONE_HEAD);
                const Matrix* matrix = WorldMatrix(head);
                Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
                Vec3_Add_0060D800(&sum, matrix->m[3], &offset);
                *point = sum;
                return;
            }
        }
        Frame_t* spine = CPed_GetBoneNode_004F7E00(target, BONE_SPINE);
        *point = *(const Vec4*)WorldMatrix(spine)->m[3];
        point->y = (float)((double)point->y + (double)0.1f);
        return;
    }

    if (CPedBodyAnim_t_IsFallenOrDying_00427261(target->m_pBodyAnim)) {
        *point = *Position(target);
        return;
    }
    Vec4 offset = {0.0f, 1.5f, 0.0f, 0.0f};
    Vec4 sum;
    if (lockedWithFirearm) {
        if (target->pedFlags & PED_FLAG_VISIBLE_TO_PLAYER) {
            offset.y = 1.9f;
        }
        *point = *VectorAdd_004308D0(&sum, Position(target), &offset);
        return;
    }
    sum = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sum, Position(target), &offset);
    *point = sum;
}

// Whether the player can target the ped: alive, close enough, nothing but dead peds between the given point and
// where the player would aim, and within maxAngle degrees of the player's direction (and, without a melee weapon,
// within the range of the aim pitch).
// @fn 0x005A2910 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CPlayer_CanTargetPed_005A2910(CPlayer* self, CPed* target, float maxDistance, float maxAngle,
                                                const Vec4* viewPoint)
{
    int32_t bodyState = target->m_pBodyAnim->currentState;
    if (bodyState == BODY_0E || bodyState == BODY_2D || bodyState == BODY_2E
        || CPedBodyAnim_t_IsExecuteDamage_007CD8D0(target->m_pBodyAnim) || !(target->health > 0.0f)) {
        CPed_SetPedFlag_004F95C0(target, PED_FLAG_VISIBLE_TO_PLAYER, 0);
        return 0;
    }
    if ((target->pedFlags & PED_FLAG_10) || (target->flags308 & PED308_FLAG_1)
        || (target->pedFlags & PED_FLAG_80000000) || ((CColData*)target->collisionObject)->disabled != 0
        || AiGoal_t_GetType_0046BAC0(target->collisionObject) != 0) {  // not really a goal: a shared getter
        return 0;
    }

    Vec4 aimPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    CPlayer_GetAimPoint_005A2660(self, target, &aimPoint, CPed_IsHoldingMeleeWeapon_004FDFC0(self) == 0);
    Vec4 headHeight = {0.0f, 2.0f, 0.0f, 0.0f};
    Vec4 sum;
    Vec4 ownHead = *VectorAdd_004308D0(&sum, Position(self), &headHeight);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &ownHead, &aimPoint);
    // The original makes the same test a second time for peds without ENTITY_ON_SCREEN.
    if (maxDistance < line.Length) {
        return 0;
    }

    MarkIgnoreEntity_004D1040(target);
    MarkIgnoreEntity_004D1040(self);
    bool oldWorldResult = g_UnloadedWorldResult_00704FF8 != 0;
    g_UnloadedWorldResult_00704FF8 = 1;
    ColLine_t view;
    CopyStruct48_00494630(&line, ColLine_t_ColLine_t_00415CF0(&view, &aimPoint, viewPoint));
    if (ColLine_t_HitAll_00434A8C(&line, 0xFFFBFFEA, 1, 1, 0, 1)) {
        g_UnloadedWorldResult_00704FF8 = oldWorldResult;
        SortQueryResults_004DD7E0();
        uint32_t count = g_QueryResultCount_0070526C;
        for (uint32_t i = 0; i < count; i++) {
            const ColResult_t* hit = g_QueryResults_00705268[i];
            bool deadPed = hit->hitKind == HIT_ENTITY && (hit->entity->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS
                && (!(hit->entity->health > 0.0f) || IsValue150InRange_007C1630(((CPed*)hit->entity)->m_pBodyAnim));
            if (!deadPed) {
                PopIgnoreEntity_004D1030();
                return 0;
            }
        }
    }
    g_UnloadedWorldResult_00704FF8 = oldWorldResult;

    bool canTarget;
    if (CPed_IsHoldingMeleeWeapon_004FDFC0(self)) {
        CPed_SetPedFlag_004F95C0(target, PED_FLAG_VISIBLE_TO_PLAYER, 0);
        float heightAbove = 0.0f;
        bool allowed = !(self->lockMode == LOCK_MODE_2 && ((CAutoPed*)target)->target == (CAutoPed*)self);
        if (allowed) {
            heightAbove = Position(self)->y - Position(target)->y;
            allowed = !(-g_MaxHeightBelowPed_006D0244 > heightAbove) && !(g_MaxHeightAbovePed_006D0B44 < heightAbove);
        }
        if (!allowed) {
            canTarget = false;
        } else if (CPedBodyAnim_t_IsFallenOrDying_00427261(target->m_pBodyAnim)) {
            canTarget = true;
        } else {
            Vec4 toTarget;
            Vec3Sub_00415CA0(&toTarget, Position(target), Position(self));
            toTarget.y = 0.0f;
            Vec3Normalise_0041A840(&toTarget);
            float angle = AngleFromCosine(Vec3_Dot_0060D8E0(&toTarget, Forward(self)));
            canTarget = !(maxAngle < angle);
        }
    } else {
        GetSyncedMatrix_0044FB40((Frame_t*)g_Camera_00789488->frame);  // result unused
        int32_t ownState = self->m_pBodyAnim->currentState;
        if (ownState == BODY_32 || ownState == BODY_33) {
            canTarget = true;
        } else {
            Vec4 toTarget;
            Vec3Sub_00415CA0(&toTarget, &aimPoint, Position(self));
            toTarget.y = 0.0f;
            Vec3Normalise_0041A840(&toTarget);
            Vec4 forward = *Forward(self);
            forward.y = 0.0f;
            Vec3Normalise_0041A840(&forward);
            float angle = __builtin_fabsf(AngleFromCosine(Vec3_Dot_0060D8E0(&toTarget, &forward)));
            if (maxAngle < angle) {
                canTarget = false;
            } else {
                Matrix* bone = GetSyncedMatrix_0044FB40(CPed_GetBoneNode_004F7E00(self, BONE_446));
                toTarget = *Vec3Sub_00415CA0(&sum, &aimPoint, Row(bone, 3));
                Vec3Normalise_0041A840(&toTarget);
                float pitch = ToDegrees(ArcSin_0049AA50(toTarget.y));
                canTarget = !((double)g_MinAimPitch_00699188 - 8.0 > pitch)
                    && !((double)g_MaxAimPitch_0069918C - 8.0 < pitch);
            }
        }
    }
    PopIgnoreEntity_004D1030();
    return canTarget;
}

// Whether the player's body and arms are free for an execution.
static inline bool IsReadyToExecute(CPlayer* self)
{
    if (!CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)0)
        && !(uint8_t)CPed_IsCrouching_004F8D70(self)) {
        return false;
    }
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    return CPedTorsoAnim_t_IsHolding_004F78C0(torso) || CPedTorsoAnim_t_IsAiming_00402540(torso)
        || torso->m_state == TORSO_DEFAULT || torso->m_state == TORSO_19;
}

// Chooses the execution target again: the locked ped, or with no lock the nearest hunter that can be executed.
static inline void FindExecutionTarget(CPlayer* self, int32_t kind, bool lockedOnly)
{
    CPed* oldTarget = (CPed*)self->executionTarget;
    self->executionTarget = nullptr;
    int32_t noRoom = 0;  // not set in the original, but always written when the ped can be executed
    if (CPlayer_IsTargetLockActive_004278F6(self) || lockedOnly) {
        CPed* ped = self->target;
        if (ped && CPlayer_CanExecute_00434C42(self, ped, ped == oldTarget, &noRoom, kind)) {
            self->executionTarget = ped;
            AT(int32_t, self, 0x1184) = noRoom;
        }
        return;
    }

    float nearest = FLT_MAX;
    g_Hunters_00758834.cursor = g_Hunters_00758834.head;
    while (CPed* ped = (CPed*)List_t_GetNext_0041AFC0(&g_Hunters_00758834)) {
        Vec4 difference;
        Vec4 toPed = *Vec3Sub_00415CA0(&difference, Position(ped), Position(self));
        float distanceSq = Vec3_LengthSquared_0060DA30(&toPed);
        if ((ped->flags & ENTITY_ON_SCREEN) && nearest > distanceSq
            && CPlayer_CanExecute_00434C42(self, ped, ped == oldTarget, &noRoom, kind)) {
            nearest = distanceSq;
            self->executionTarget = ped;
            AT(int32_t, self, 0x1184) = noRoom;
        }
    }
}

// Whether there is a target that is not being executed already (?), and the player's arms are not in states 6 to 8.
static inline bool CanExecuteTarget(const CPlayer* self)
{
    int32_t torsoState = self->m_pTorsoAnim->m_state;
    bool busy = torsoState == TORSO_6 || torsoState == TORSO_7 || torsoState == TORSO_8;
    void* target = self->executionTarget;
    return target && AT(int32_t, target, 0x2C4) == 0 && AT(int32_t, target, 0x2D0) == 0 && !busy;
}

// Each frame: looks for a ped to jump on and sets execution state 5 when there is one. With start set, begins the
// jump execution of the target found before.
// @fn 0x005A2E80 void(ecx,s0)
extern "C" void CPlayer_CheckJumpExecution_005A2E80(CPlayer* self, int32_t start)
{
    self->executionState = 0;
    if (CPlayer_IsExecuting_005981B0(self) || CPlayer_IsExecutionPending_005981A0(self)) {
        return;
    }
    if (self->tranqHits != 0) {
        self->executionTarget = nullptr;
        return;
    }
    if (start) {
        const CPed* target = (CPed*)self->executionTarget;
        if (!target || !(target->health > 0.0f)) {
            self->executionTarget = nullptr;
            return;
        }
    }
    if (!g_Unknown_0076F4BC) {
        return;
    }

    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (CPed_HasFirearm_004F89A0(self) || !item) {
        return;
    }
    if (!CPed_IsHoldingMeleeWeapon_004FDFC0(self) && CCollectable_GetType_00526960(item) != ITEM_6E) {
        return;
    }
    if (CWeaponCollectable_GetAnimGroup_00527320(item) == ANIM_GROUP_56) {
        return;
    }
    if (!IsReadyToExecute(self)) {
        return;
    }
    if (start) {
        CPlayer_PrepareJumpExecution_00599950(self);
        return;
    }

    FindExecutionTarget(self, EXECUTION_JUMP, false);
    if (CanExecuteTarget(self)) {
        self->executionState = EXECUTION_STATE_JUMP;
        cMusicManager_PrepareExecutionAudio_004C7850(&g_MusicManager_006FC1B8, ((CTypeData*)item->typeData)->name, 0, 2);
        self->playerFlags &= ~PLAYER_EXECUTION_RELEASED;
    }
}

// Each frame: looks for a ped to execute from behind and sets execution state 3 when there is one. With start set,
// begins the execution of the target found before.
// @fn 0x005A3280 void(ecx,s0)
extern "C" void CPlayer_CheckExecution_005A3280(CPlayer* self, int32_t start)
{
    self->executionState = 0;
    if (CPlayer_IsExecuting_005981B0(self) || CPlayer_IsExecutionPending_005981A0(self)
        || (uint8_t)CPed_IsCrouching_004F8D70(self) || CPed_IsCrawling_0042E11D(self)
        || CPlayer_IsFreeAiming_00599290(self)) {
        return;
    }

    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (!item || self->tranqHits != 0) {
        self->executionTarget = nullptr;
        return;
    }
    if (!CPed_IsHoldingMeleeWeapon_004FDFC0(self) && CCollectable_GetType_00526960(item) != ITEM_6E) {
        // a firearm needs a round in the clip
        bool loaded = false;
        if (CPed_HasFirearm_004F89A0(self)) {
            CWeapon* weapon = (CWeapon*)item->primaryShot;
            loaded = CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_FIREARM
                && ((CAmmoWeapon*)weapon)->clipAmmo != 0;
        }
        if (!loaded) {
            self->executionTarget = nullptr;
            return;
        }
    }
    if (CWeaponCollectable_GetAnimGroup_00527320(item) == ANIM_GROUP_56) {
        self->executionTarget = nullptr;
        return;
    }
    if (start) {
        const CPed* target = (CPed*)self->executionTarget;
        if (!target || !(target->health > 0.0f)) {
            self->executionTarget = nullptr;
            return;
        }
    }
    if (!g_Unknown_0076F4BC) {
        return;
    }

    // Some weapons share the execution sounds of another one.
    char weaponName[64];
    int32_t animGroup = CWeaponCollectable_GetAnimGroup_00527320(item);
    if (animGroup == ANIM_GROUP_11) {
        Collectable_RecordNameFromType_00525D60(ITEM_77, weaponName);
    } else if (animGroup == ANIM_GROUP_12) {
        Collectable_RecordNameFromType_00525D60(ITEM_78, weaponName);
    } else if (CCollectable_GetType_00526960(item) == ITEM_2F) {
        Collectable_RecordNameFromType_00525D60(ITEM_2E, weaponName);
    } else if (CCollectable_GetType_00526960(item) == ITEM_2D) {
        Collectable_RecordNameFromType_00525D60(ITEM_2C, weaponName);
    } else {
        _snprintf(weaponName, sizeof(weaponName), ((CTypeData*)item->typeData)->name);
    }
    int32_t level = CPlayer_GetExecutionLevel_00599840(self);
    if (level == 0) {
        cMusicManager_PrepareExecutionAudio_004C7850(&g_MusicManager_006FC1B8, weaponName, 0, 0);
    }

    if (!IsReadyToExecute(self)) {
        return;
    }
    if (start) {
        CPlayer_PrepareExecution_00599AE0(self);
        return;
    }

    FindExecutionTarget(self, EXECUTION_NORMAL, AT(uint8_t, self, 0x1102) != 0);
    if (CanExecuteTarget(self)) {
        CPed_SetExecutionState3_004F9450(self);
        cMusicManager_PrepareExecutionAudio_004C7850(&g_MusicManager_006FC1B8, weaponName, level, 0);
        self->playerFlags &= ~PLAYER_EXECUTION_RELEASED;
    }
}

// Before an environment execution: when there is no room behind the player, tries places around the target in steps
// of 30 degrees, starting at the target's side that is turned to the player, and moves the player to the first free
// one, facing the target.
// @fn 0x005A3680 void(ecx)
extern "C" void CPlayer_FaceTargetForExecution_005A3680(CPlayer* self)
{
    Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&result, Forward(self));
    if (CPlayer_IsSpaceClear_0059EA10(self, Position(self), &result)) {
        return;
    }

    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toTarget, Position((CPed*)self->executionTarget), Position(self));
    Vec3_Length_0060DA40(&toTarget);  // result unused

    Vec4 startDirection;
    float side;
    if (Vec3_Dot_0060D8E0(RowOf((CPed*)self->executionTarget, 0), Forward(self)) < 0.0f) {
        startDirection = *RowOf((CPed*)self->executionTarget, 0);
        side = 1.0f;
    } else {
        result = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&result, RowOf((CPed*)self->executionTarget, 0));
        startDirection = result;
        side = -1.0f;
    }

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 position;
    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    for (float angle = 0.0f; __builtin_fabsf(angle) <= 360.0f; angle = (float)(side * 30.0 + angle)) {
        Matrix_SetIdentity_0057E390(&matrix);
        Matrix_SetRotateAxisAngle_0057E440(&matrix, &g_AxisY_006B3228, angle);
        Vec3_TransformBy_00580410(&direction, &startDirection, &matrix);
        NormaliseUnlessZero(&direction);
        result = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&result, Position((CPed*)self->executionTarget), &direction);
        position = result;
        if (!CPlayer_IsSpaceClear_0059EA10(self, &position, &direction)) {
            continue;
        }

        *Row(&matrix, 3) = position;
        result = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&result, &direction);
        *Row(&matrix, 2) = result;
        *Row(&matrix, 1) = g_AxisY_006B3228;
        result = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Cross_0060D910(&result, Row(&matrix, 1), Row(&matrix, 2));
        *Row(&matrix, 0) = result;
        CPed_BlendToMatrix_00506F50(self, &matrix, 0.3f, 1, 1, 1);
        CPed_UpdateMatrixBlend_004FEEF0(self);
        return;
    }
}

// Makes an animation end now: blends it for a third of a second in one go.
static inline void CutAnimShort(CAnimBlendAssociation* anim)
{
    CAnimBlendAssociation_UpdateBlend_004AACD0(anim, 0.33f);
}

// Plays the named animation on the whole body for the level script, after dropping a carried body, leaving wall
// cover and ending what body and arms are doing. Returns its length in ms, 0 when it could not start, -1 when there
// is no such animation and -2 without a name.
// @fn 0x005A3B00 eax(ecx,s0)
extern "C" int32_t CPlayer_PlayScriptedAnim_005A3B00(CPlayer* self, const char* name)
{
    if (!name || *name == '\0') {
        return -2;
    }
    float length = 0.0f;
    int32_t animId = CPedBodyAnim_t_FindAnimIndexByName_004AE400(self->m_pBodyAnim, name);
    if (animId == ANIM_NONE) {
        return -1;
    }

    const CEntity* carried = (CEntity*)self->carriedEntity;
    if (carried && (carried->classFlags & CLASS_1F) == CLASS_1F) {
        CPlayer_PutDownBody_00414B46(self, 1);
    }
    int32_t bodyState = self->m_pBodyAnim->currentState;
    if (bodyState >= BODY_WALL_TRANSITION && bodyState <= BODY_WALL_FIRE) {
        CPed_LeaveWallCover_00505360(self, 1, 1);
        CPedBodyAnim_t_SetStateStand1_0048DC10(self->m_pBodyAnim, 0);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
    }
    AT(float, self, 0x12F0) = 0.0f;
    AT(uint8_t, self, 0x12F4) = 0;

    bodyState = self->m_pBodyAnim->currentState;
    if (bodyState != BODY_STAND && !(bodyState >= BODY_IDLE1 && bodyState <= BODY_IDLELOOP2)) {
        CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->flags |= ANIM_FLAG_800;
        CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->speed = 0.0f;
        CutAnimShort(CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim));
        CPedBodyAnim_t_SetStateStand1_0048DC10(self->m_pBodyAnim, 0);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
        bodyState = self->m_pBodyAnim->currentState;
        if (bodyState != BODY_STAND && bodyState != BODY_STAND_MOVE) {
            return 0;
        }
    }
    if (self->m_pTorsoAnim->m_state != TORSO_DEFAULT && self->m_pTorsoAnim->m_pCurAnim) {
        ((CAnimBlendAssociation*)self->m_pTorsoAnim->m_pCurAnim)->flags |= ANIM_FLAG_800;
        ((CAnimBlendAssociation*)self->m_pTorsoAnim->m_pCurAnim)->speed = 0.0f;
        CutAnimShort((CAnimBlendAssociation*)self->m_pTorsoAnim->m_pCurAnim);
    }
    CPedTorsoAnim_t_RequestState_004919C0(self->m_pTorsoAnim, TORSO_DEFAULT, 0, 1);
    CPedTorsoAnim_t_ForceStateChange_00493740(self->m_pTorsoAnim, 1);
    if (self->m_pTorsoAnim->m_state != TORSO_DEFAULT) {
        return 0;
    }
    CPed_StopTorsoAction_004FE010(self, 1);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 1);
    if (!CPed_PlayFullBodyAnim_00506E40(self, animId, &length, 0)) {
        return 0;
    }

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    self->autoPedFlags |= 0x38;
    CAnimBlendAssociation* anim = CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim);
    CAnimBlendAssociation* oldAnim = (CAnimBlendAssociation*)bodyAnim->m_pPrevAnim;
    CPedBodyAnim_t_FadeOutOldAnims_00489EB0(bodyAnim, 0.01f);
    if (oldAnim && (oldAnim->flags & ANIM_LINKED)) {
        // cross-fade: the new animation takes half of what the old one leaves free, the old one gets the other half
        float amount = oldAnim->blendAmount;
        float rest = (float)(1.0 - amount);
        float newAmount = (float)(rest * 0.5);
        float oldAmount = (float)(rest * 0.5 + amount);
        TvGlitch_t_SetHeight_0054FEA0(oldAnim, oldAmount);
        oldAnim->blendTarget = 0.0f;
        oldAnim->blendDelta = (float)(-oldAmount / (double)0.13333334f);
        TvGlitch_t_SetHeight_0054FEA0(anim, newAmount);
        anim->blendTarget = 1.0f;
        anim->blendDelta = (float)((1.0 - newAmount) / (double)0.13333334f);
    } else {
        anim->blendTarget = 1.0f;
        anim->blendDelta = 1.0f;
        TvGlitch_t_SetHeight_0054FEA0(anim, 1.0f);
    }
    CAnimBlendAssociation_SetFinishCallback_004AADD0(anim, (word_t)&OnScriptText_005E09A0, (word_t)self);
    anim->flags &= (uint16_t)~ANIM_FLAG_4;
    return (int32_t)(length + 0.5) * 1000;
}
