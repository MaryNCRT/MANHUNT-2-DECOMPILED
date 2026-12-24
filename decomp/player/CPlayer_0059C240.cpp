// CPlayer: picking up a body or a gas can close by, deciding whether a hunter can be executed from here, and
// tilting the view on slopes.
#include <float.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/neo_Cylinder.h"

enum : uint32_t {
    // Bits of CPlayer::playerFlags
    PLAYER_PITCH_ON_SLOPE = 0x20,  // the pitch follows the ground
    PLAYER_FLAG_40 = 0x40,         // (?) the pitch is moving to targetPitch

    // Bits of CPed::pedFlags
    PED_FLAG_10 = 0x10,
    PED_FLAG_200 = 0x200,
    PED_FLAG_800 = 0x800,
    PED_FLAG_4000 = 0x4000,
    PED_FLAG_800000 = 0x800000,

    // Bits of CPed::flags308
    PED308_FLAG_1 = 0x1,
    PED308_FLAG_1000 = 0x1000,

    // Bits of CEntity::flags
    ENTITY_RENDERED_BITS = 0x11,
    ENTITY_FLAG_80 = 0x80,
    ENTITY_FLAG_100 = 0x100,

    // Bits of CEntity::classFlags
    CLASS_PED_BITS = 0x7,  // all three set: a character
    CLASS_4000001 = 0x4000001,

    TYPE_GAS_CAN = 0x400000,  // (?) CTypeData::flags, a thing carried like a body

    LINE_MASK_SIGHT = 0x201,
    LINE_MASK_EXECUTION = 0x5000,
    LINE_MASK_GROUND = 0xFBFFFFFE,
    LINE_MASK_ALL_BUT_1 = 0xFFFFFFFE,
};

enum : int32_t {
    BODYSTATE_0D = 0x0D,
    BODYSTATE_0F = 0x0F,
    BODYSTATE_11 = 0x11,
    BODYSTATE_12 = 0x12,
    BODYSTATE_1D = 0x1D,
    BODYSTATE_2D = 0x2D,
    BODYSTATE_USE = 0x30,

    PEDSTATE_6 = 6,
    INPUT_46 = 46,
    ANIM_NONE = 0x820,
    HIT_ENTITY = 8,  // ColResult_t::hitKind

    // Last argument of CPlayer_CanExecute
    EXECUTE_NORMAL = 0,
    EXECUTE_ENVIRONMENT = 1,
    EXECUTE_JUMP = 2,  // from above
};

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern const Vec4 g_AxisY_006B3228;
extern float g_MatrixBlendTime_00699180;                    // blend time
extern Vec4 g_CarryOffset_006D0C64;         // where the player stands to pick up a body, in the body's space
extern Vec4 g_CarryOffsetTurned_006D0C74;   // the same from the other side
extern float g_MinHeightAbovePed_006D0B40;  // for jump executions
extern float g_MaxHeightAbovePed_006D0B44;
extern float g_JumpExecutionAngle_006D0B4C;  // degrees
extern float g_SlopeProbeDistance_006D0280;
extern float g_MinSlopeStep_006D0288;

// @abi 0x007D8EA0 eax(ecx,s0)
CPed* CPedSpace_GetNearbyPed_007D8EA0(CPedSpace* self, uint32_t index);
// @abi 0x007CFD30 eax(ecx,s0)
CEntity* CPedSpace_GetNearbyEntity_007CFD30(CPedSpace* self, uint32_t index);
// @abi 0x007ACDD0 eax(ecx)
int32_t CPedAnim_t_IsInState0E_007ACDD0(CPedBodyAnim_t* self);
// @abi 0x004412D0 eax(ecx)
int32_t CPedBodyAnim_t_IsDeathAnimFinished_004412D0(CPedBodyAnim_t* self);
// @abi 0x004034F6 eax(ecx)
int32_t CPedBodyAnim_t_IsStandingState_004034F6(CPedBodyAnim_t* self);
// @abi 0x007CD180 eax(ecx)
int32_t CPedBodyAnim_t_IsStationaryState_007CD180(CPedBodyAnim_t* self);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x0043E1F0 eax(ecx)
int32_t CPedBodyAnim_t_IsState9To12_0043E1F0(CPedBodyAnim_t* self);
// @abi 0x0048D040 void(ecx,s0,s1)
void CPedBodyAnim_t_SetStateUseDeadbody1_0048D040(CPedBodyAnim_t* self, int32_t liesForwards, int32_t turned);
// @abi 0x0048D030 void(ecx)
void CPedBodyAnim_t_SetStateUseDeadbodyPickupGas_0048D030(CPedBodyAnim_t* self);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x00489CE0 void(ecx,s0)
void CPedBodyAnim_t_SetHoldTimer_00489CE0(CPedBodyAnim_t* self, float time);
// @abi 0x0041F061 eax(ecx,s0)
int32_t CPed_TestMatrixFits_0041F061(CPed* self, const Matrix* matrix);
// @abi 0x00506F50 void(ecx,s0,s1,s2,s3,s4)
void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow,
                                 int32_t skipFitTest, int32_t freeze);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004FF6D0 void(ecx)
void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);
// @abi 0x0059D690 void(ecx,s0)
void CPlayer_SetTargetPitch_0059D690(CPlayer* self, float pitch);
// @abi 0x004D0DF0 void(ecx,s0)
void CColData_SetMatrix_004D0DF0(CColData* self, Matrix* matrix);
// @abi 0x0058B470 void(ecx,s0)
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);
// @abi 0x00584330 al(ecx,s0)
bool Cylinder_ContainsPoint_00584330(neo_Cylinder* self, const Vec4* point);

// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00494630 eax(ecx,s0)
ColLine_t* CopyStruct48_00494630(ColLine_t* self, const ColLine_t* other);
// @abi 0x004DEB10 eax(ecx)
ColResult_t* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D6410 eax(ecx,s0,s1,s2)
int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance);
// @abi 0x004D6490 eax(ecx,s0,s1,s2,s3,s4,s5,s6:b)
int32_t ColLine_t_FindClosestHitEx_004D6490(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                            ColResult_t* result, float* distance, int32_t boundsOnly,
                                            uint8_t filterByMaterial);
// @abi 0x004D6680 eax(ecx,s0,s1)
int32_t ColLine_t_FindClosestHitDefault_004D6680(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004D6730 eax(ecx,s0)
word_t ColLine_t_TestLineClear_004D6730(ColLine_t* self, word_t mask);  // not 0 when something is in the way
// @abi 0x004D6660 eax(ecx)
int32_t ColLine_t_TestAnything_004D6660(ColLine_t* self);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();

// @abi 0x00476DE0 eax(ecx)
Matrix* Sub_00476DE0(Matrix* self);  // constructor: zero but for m[3][3]
// @abi 0x004ADEE0 eax(ecx,s0)
Matrix* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float angle);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00414BF0 eax(ecx,s0)
Vec4* Vec4_t_Set_00414BF0(Vec4* self, const Vec4* other);
// @abi 0x00414C40 eax(ecx,s0)
Vec4* Vec3AddAssign_00414C40(Vec4* self, const Vec4* other);
// @abi 0x00414C60 eax(ecx,s0)
Vec4* Vec3ScaleAssign_00414C60(Vec4* self, float scale);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const Vec4* a, float scale);
// @abi 0x0043E9D0 eax(s0,s1)
Vec4* Vec3Negate_0043E9D0(Vec4* out, const Vec4* a);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x004202B0 void(s0,s1,s2)
void ClampFloat_004202B0(float* value, float min, float max);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x0049AA50 st0(s0)
float ArcSin_0049AA50(float x);
}

static const double DEGREES_PER_HALF_TURN = 180.0;
static const double PI = 3.1415927410125732;

static inline Matrix* LocalMatrix(const CEntity* entity)
{
    return &((Clump_t*)entity->clump)->rootFrame->local;
}

// Row 0 is right, 1 up, 2 forward, 3 the position.
static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

static inline Vec4* Forward(const CEntity* entity)
{
    return Row(LocalMatrix(entity), 2);
}

static inline Vec4* Position(const CEntity* entity)
{
    return Row(LocalMatrix(entity), 3);
}

// The point (four floats) a collision test hit.
static inline Vec4* HitPoint(ColResult_t* result)
{
    return (Vec4*)&result->point;
}

static inline CColData* Collision(const CEntity* entity)
{
    return (CColData*)entity->collisionObject;
}

static inline CPointMassPhysics* Physics(const CEntity* entity)
{
    return (CPointMassPhysics*)entity->physics;
}

static inline bool IsPed(const CEntity* entity)
{
    return (entity->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS;
}

static inline Vec4 Add(const Vec4* a, const Vec4* b)
{
    Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sum, a, b);
    return sum;
}

// A point straight above (or below) another one.
static inline Vec4 Above(const Vec4* point, float height)
{
    Vec4 up = {0.0f, height, 0.0f, 0.0f};
    Vec4 sum;
    return *VectorAdd_004308D0(&sum, point, &up);
}

static inline Vec4 Below(const Vec4* point, float depth)
{
    Vec4 up = {0.0f, depth, 0.0f, 0.0f};
    Vec4 difference;
    return *Vec3Sub_00415CA0(&difference, point, &up);
}

static inline void SetLine(ColLine_t* line, const Vec4* start, const Vec4* end)
{
    ColLine_t newLine;
    CopyStruct48_00494630(line, ColLine_t_ColLine_t_00415CF0(&newLine, start, end));
}

// True when a line between points the same height above both entities meets nothing that blocks sight.
static bool CanSee(const CEntity* from, const CEntity* to, double height)
{
    Vec4 start = *Position(from);
    start.y = (float)(start.y + height);
    Vec4 end = *Position(to);
    end.y = (float)(end.y + height);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float distance = 1.0f;
    return ColLine_t_FindClosestHit_004D6410(&line, LINE_MASK_SIGHT, &result, &distance) == 0;
}

// Looks for a dead body (or, with wantGasCan, a gas can) within reach. With pickUp set, or once when byte 1101 is
// set, the player also starts to pick it up: it is stored as carriedEntity, the pick-up animation starts and the
// player is moved to the place the animation needs. Gives 1 when there is something to pick up, 0 when there is
// nothing or the animation could not start.
// @fn 0x0059C240 eax(ecx,s0,s1)
extern "C" int32_t CPlayer_PickUpBody_0059C240(CPlayer* self, int32_t wantGasCan, int32_t pickUp)
{
    float nearest = 1.3f;
    CPed* ped = nullptr;  // the ped looked at last
    bool onMovingEntity = false;
    CEntity* target = nullptr;

    if (CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)1) == 0 || self->tranqHits != 0) {
        return 0;
    }
    switch (self->m_pBodyAnim->currentState) {
    case 0x43:
    case 0x44:
    case 0x45:
    case 0x46:
    case 0x47:
    case 0x49:
    case 0x4A:
        return 0;
    default:
        break;
    }
    if (self->inputs[INPUT_46] != 0 || self->pedState == PEDSTATE_6) {
        return 0;
    }

    if (wantGasCan == 0) {
        for (uint32_t i = 0;; i++) {
            CPedSpace* space = self->pedSpace;
            if (space->pedsBegin == nullptr ||
                i >= (uint32_t)((CPed**)space->pedsEnd - (CPed**)space->pedsBegin)) {
                break;
            }
            ped = CPedSpace_GetNearbyPed_007D8EA0(space, i);
            if ((ped->flags & ENTITY_RENDERED_BITS) == 0) {
                continue;
            }
            if (Physics(ped)->isAwake != 0 && AT(int32_t, ped, 0x228) == 0) {
                continue;
            }
            CPedBodyAnim_t* anim = ped->m_pBodyAnim;
            if (!CPedAnim_t_IsInState0E_007ACDD0(anim)) {
                continue;
            }
            if (anim->currentState != BODYSTATE_2D && !CPedBodyAnim_t_IsDeathAnimFinished_004412D0(anim)) {
                continue;
            }
            if ((ped->pedFlags & PED_FLAG_10) || (ped->flags308 & PED308_FLAG_1) ||
                (ped->flags308 & PED308_FLAG_1000)) {
                continue;
            }
            if (IsPed(ped) && AT(uint8_t, ped, 0x1044) != 0) {
                continue;
            }

            Vec4 difference;
            Vec4 toPed = *Vec3Sub_00415CA0(&difference, Position(ped), Position(self));
            float distance = Vec3_Length_0060DA40(&toPed);
            if (nearest > distance && (pickUp == 0 || CanSee(self, ped, 0.5))) {
                nearest = distance;
                target = ped;
            }
        }
    } else {
        for (uint32_t i = 0;; i++) {
            CPedSpace* space = self->pedSpace;
            if (space->entitiesBegin == nullptr ||
                i >= (uint32_t)((CEntity**)space->entitiesEnd - (CEntity**)space->entitiesBegin)) {
                break;
            }
            CEntity* entity = CPedSpace_GetNearbyEntity_007CFD30(space, i);
            if (entity == nullptr || (entity->flags & ENTITY_RENDERED_BITS) == 0 ||
                (((CTypeData*)entity->typeData)->flags & TYPE_GAS_CAN) == 0 || Collision(entity)->disabled != 0) {
                continue;
            }

            Vec4 difference;
            Vec4 toEntity = *Vec3Sub_00415CA0(&difference, Position(entity), Position(self));
            if (!(Vec3_Length_0060DA40(&toEntity) < 1.0f)) {
                continue;
            }
            if (!(Vec3_Dot_0060D8E0(&toEntity, Forward(self)) > 0.0f) && !self->controlLocked) {
                continue;
            }
            if (CanSee(self, entity, 0.20000000298023224)) {
                target = entity;
                break;
            }
        }
    }
    if (target == nullptr) {
        return 0;
    }

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->currentState == BODYSTATE_0F || bodyAnim->m_prevState == BODYSTATE_0F) {
        return 0;
    }

    // Work out where the player has to stand.
    Matrix place;
    Sub_00476DE0(&place);
    bool turned = false;    // the player stands on the other side of the body
    bool noGround = false;  // there is no ground at that place
    if (IsPed(target)) {
        ped = (CPed*)target;
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        float facing = Vec3_Dot_0060D8E0(Forward(self), Forward(ped));
        turned = ped->m_pBodyAnim->m_liesForwards ? facing < 0.0f : facing > 0.0f;
        Vec4 offset = turned ? g_CarryOffsetTurned_006D0C74 : g_CarryOffset_006D0C64;
        if (ped->m_pBodyAnim->m_liesForwards) {
            Vec4 negated;
            offset = *Vec3Negate_0043E9D0(&negated, &offset);
        }
        Vec3_RotateBy_00580390(&position, &offset, LocalMatrix(ped));
        Vec3AddAssign_00414C40(&position, Position(ped));

        Matrix_t_operatorAssign_004ADEE0(&place, LocalMatrix(ped));
        if (ped->m_pBodyAnim->m_liesForwards == turned) {
            Matrix_Rotate_0057F6A0(&place, &g_AxisY_006B3228, 180.0f);
        }
        Row(&place, 2)->y = 0.0f;
        Vec3Normalise_0041A840(Row(&place, 2));
        Row(&place, 0)->y = 0.0f;
        Vec3Normalise_0041A840(Row(&place, 0));
        *Row(&place, 1) = g_AxisY_006B3228;
        *Row(&place, 3) = position;

        Vec4 up = {0.0f, 0.5f, 0.0f, 0.0f};
        Vec4 start;
        VectorAdd_004308D0(&start, &position, &up);
        Vec4 down = {0.0f, -0.5f, 0.0f, 0.0f};
        Vec4 end;
        VectorAdd_004308D0(&end, &position, &down);
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
        ColResult_t result;
        ColResult_t_Constructor_004DEB10(&result);
        float distance = FLT_MAX;
        if (ColLine_t_FindClosestHitEx_004D6490(&line, LINE_MASK_GROUND, 1, 1, &result, &distance, 0, 0)) {
            Row(&place, 3)->y = result.point.y;
            if (result.hitKind == HIT_ENTITY && (result.entity->classFlags & CLASS_4000001) == CLASS_4000001) {
                onMovingEntity = true;
            }
        } else {
            noGround = true;
        }
    } else {
        // Stay here and turn towards it.
        Vec4 forward;
        Vec3Sub_00415CA0(&forward, Position(target), Position(self));
        forward.y = 0.0f;
        Vec3Normalise_0041A840(&forward);
        Vec4 left = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Cross_0060D910(&left, &forward, &g_AxisY_006B3228);
        Vec4_t_Set_00414BF0(Row(&place, 1), &g_AxisY_006B3228);
        Vec4 negated;
        *Row(&place, 0) = *Vec3Negate_0043E9D0(&negated, &left);
        *Row(&place, 2) = forward;
        Vec4_t_Set_00414BF0(Row(&place, 3), Position(self));
    }

    if (pickUp == 0) {
        if (AT(uint8_t, self, 0x1101) == 0) {
            return 1;
        }
        AT(uint8_t, self, 0x1101) = 0;
    }

    // Start the animation; when the player does not get into it, go back to the state from before.
    bodyAnim = self->m_pBodyAnim;
    self->carriedEntity = target;
    int32_t oldState = bodyAnim->requestedState;
    if (IsPed(target)) {
        CPedBodyAnim_t_SetStateUseDeadbody1_0048D040(bodyAnim, ((CPed*)target)->m_pBodyAnim->m_liesForwards, turned);
    } else {
        if (bodyAnim->currentState == BODYSTATE_0F || bodyAnim->m_prevState == BODYSTATE_0F) {
            self->carriedEntity = nullptr;
            return 0;
        }
        CPedBodyAnim_t_SetStateUseDeadbodyPickupGas_0048D030(bodyAnim);
    }
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
    bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->currentState != BODYSTATE_USE) {
        self->carriedEntity = nullptr;
        CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, oldState, ANIM_NONE);
        return 0;
    }

    Vec4 velocity = *(Vec4*)Physics(self)->velocity;
    CColData_SetMatrix_004D0DF0(Collision(self), LocalMatrix(self));
    Physics(self)->entityMatrix = LocalMatrix(self);
    if (ped != nullptr && (noGround || !CPed_TestMatrixFits_0041F061(self, &place))) {
        // The right place is not free: stay here and turn towards the body.
        Vec4 toPed;
        Vec4* forward = Row(&place, 2);
        Vec4_t_Set_00414BF0(forward, Vec3Sub_00415CA0(&toPed, Position(ped), Position(self)));
        forward->y = 0.0f;
        Vec3Normalise_0041A840(forward);
        Vec3_Cross_0060D910(Row(&place, 0), Row(&place, 1), forward);
        Vec4_t_Set_00414BF0(Row(&place, 3), Position(self));
    }
    CPed_BlendToMatrix_00506F50(self, &place, g_MatrixBlendTime_00699180, 0, 0, 0);

    if (onMovingEntity) {
        AT(int32_t, Collision(self), 0x2C) = 0;
        CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);  // wake
        CPointMassPhysics_SetVelocity_0058B470(Physics(self), &velocity);
    }
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 1);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_4000, 1);
    self->flags |= ENTITY_FLAG_100;

    if (IsPed(target)) {
        CPed* body = (CPed*)target;
        CPedBodyAnim_t_SetHoldTimer_00489CE0(body->m_pBodyAnim, 10.0f);
        CPed_EndSeparateCollisionMatrix_004FF6D0(body);
        Collision(body)->disabled |= 1;
        CallThis<void>(VFUNC(body->physics, 0x44), body->physics);  // zero velocity
        CallThis<void>(VFUNC(body->physics, 0x38), body->physics);  // put to sleep (?)
        body->flags &= ~ENTITY_FLAG_80;
        AT(int32_t, body, 0x3D4) = 1;
        if (body->deathTimer < 0.0f) {
            body->deathTimer = 60.0f;
        }
    }
    return 1;
}

// Tests with a line from one point to another whether anything stands
// between the player and the victim.
static bool IsAnythingBetween(ColLine_t* line, CPlayer* self, CHunter* victim, const Vec4* start, const Vec4* end)
{
    SetLine(line, start, end);
    MarkIgnoreEntity_004D1040(self);
    MarkIgnoreEntity_004D1040(victim);
    bool blocked = ColLine_t_TestAnything_004D6660(line) != 0;
    PopIgnoreEntity_004D1030();
    return blocked;
}

// Looks for the ground from 1.5 above a place to 1.5 below it.
static bool FindGround(ColLine_t* line, CPlayer* self, CHunter* victim, const Vec4* place, ColResult_t* result,
                       float* distance)
{
    Vec4 start = Above(place, 1.5f);
    Vec4 end = Below(&start, 3.0f);
    SetLine(line, &start, &end);
    MarkIgnoreEntity_004D1040(self);
    MarkIgnoreEntity_004D1040(victim);
    bool found = ColLine_t_FindClosestHitEx_004D6490(line, LINE_MASK_GROUND, 1, 0, result, distance, 0, 0) != 0;
    PopIgnoreEntity_004D1030();
    return found;
}

static bool TestFits(CPlayer* self, CHunter* victim, CPed* ped, const Matrix* matrix)
{
    MarkIgnoreEntity_004D1040(self);
    MarkIgnoreEntity_004D1040(victim);
    bool fits = CPed_TestMatrixFits_0041F061(ped, matrix) != 0;
    PopIgnoreEntity_004D1030();
    return fits;
}

// Angle between two unit vectors in degrees.
static double AngleBetween(const Vec4* a, const Vec4* b)
{
    float cosine = Vec3_Dot_0060D8E0(a, b);
    ClampFloat_004202B0(&cosine, -1.0f, 1.0f);
    return ACos_004226E0(cosine) * DEGREES_PER_HALF_TURN / PI;
}

// Whether the player can execute this victim from where he is: the victim is unaware or stunned, near enough,
// turned away, in view, and there is room behind him. A victim that is already the locked target gets wider limits.
// kind is one of EXECUTE_NORMAL, EXECUTE_ENVIRONMENT and EXECUTE_JUMP. *noRoom becomes 1 when the execution is
// possible but the player does not fit at the place behind the victim, 0 when he does; jump executions need the
// room and give 0 without it.
// @fn 0x00434C42 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CPlayer_CanExecute_00434C42(CPlayer* self, CHunter* victim, int32_t isLockedTarget,
                                               int32_t* noRoom, int32_t kind)
{
    Vec4 selfForward = *Forward(self);
    Vec4 victimForward = *Forward(victim);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float hitDistance = FLT_MAX;
    int32_t victimState = victim->m_pBodyAnim->currentState;

    // A victim that has been after the player for a quarter of a second is not surprised any more.
    if (victim->target == self && victim->tranqHits == 0 && victimState != BODYSTATE_11 &&
        g_GameTimeMs_006ECE6C - victim->targetingStateTime > 250) {
        return 0;
    }
    if ((victim->pedFlags & PED_FLAG_10) || (victim->flags308 & PED308_FLAG_1) ||
        (victim->pedFlags & PED_FLAG_800000) || victim->health <= 0.0f) {
        return 0;
    }

    Vec4 difference;
    Vec4 offset = *Vec3Sub_00415CA0(&difference, Position(victim), Position(self));
    float range;
    if (kind == EXECUTE_JUMP) {
        if (-g_MinHeightAbovePed_006D0B40 < offset.y || -g_MaxHeightAbovePed_006D0B44 > offset.y) {
            return 0;
        }
        range = 8.0f;
    } else {
        if (fabs(offset.y) > 2.0f) {
            return 0;
        }
        range = 2.5f;
    }
    offset.y = 0.0f;
    if (isLockedTarget) {
        range = (float)(range + 0.5);
    }

    if (range < Vec3_Length_0060DA40(&offset)) {
        // Farther away is fine when both stand in the area of an environmental execution.
        if (victim->envExecution == nullptr ||
            !CallThis<bool>(VFUNC(victim->envExecution, 0x74), victim->envExecution)) {
            return 0;
        }
        neo_Cylinder* area = &AT(neo_Cylinder, victim->envExecution, 0x1C8);
        bool victimInside = Cylinder_ContainsPoint_00584330(area, Position(victim));
        bool selfInside = Cylinder_ContainsPoint_00584330(area, Position(self));
        if (!victimInside || !selfInside) {
            return 0;
        }
    }

    *noRoom = 1;
    CPedBodyAnim_t* victimAnim = victim->m_pBodyAnim;
    bool suitableState =
        CPedBodyAnim_t_IsStandingState_004034F6(victimAnim) || CPedBodyAnim_t_IsStationaryState_007CD180(victimAnim) ||
        (CPedBodyAnim_t_IsMoving_00420320(victim->m_pBodyAnim) &&
         !CPedBodyAnim_t_IsRunning_004757C0(victim->m_pBodyAnim)) ||
        CPedBodyAnim_t_IsState9To12_0043E1F0(victim->m_pBodyAnim) || victimState == BODYSTATE_USE ||
        victimState == BODYSTATE_11 || victimState == BODYSTATE_0D ||
        ((victimState == BODYSTATE_1D || victimState == BODYSTATE_12) && victim->target != self);
    if (!suitableState) {
        return 0;
    }
    if (victim->envExecution != nullptr &&
        CallThis<bool>(VFUNC(victim->envExecution, 0x74), victim->envExecution)) {
        *noRoom = 0;
        return 1;
    }

    // The player must be behind the victim (not when jumping) and look at him.
    Vec4 toVictim;
    Vec3Sub_00415CA0(&toVictim, Position(victim), Position(self));
    toVictim.y = 0.0f;
    Vec3Normalise_0041A840(&toVictim);
    float maxAngle;
    if (kind == EXECUTE_JUMP) {
        maxAngle = g_JumpExecutionAngle_006D0B4C;
    } else {
        float angle = (float)AngleBetween(&victimForward, &toVictim);
        maxAngle = 95.0f;
        if (isLockedTarget) {
            maxAngle = 100.0f;
        }
        if (!(maxAngle > angle)) {
            return 0;
        }
        maxAngle = 60.0f;
    }
    // The original adds the tolerance between the clamp and the arc cosine.
    double lookAngle = AngleBetween(&selfForward, &toVictim);
    if (isLockedTarget) {
        maxAngle = (float)(maxAngle + 5.0);
    }
    if (!(maxAngle > lookAngle)) {
        return 0;
    }

    // Nothing may be between them: at head height, for a normal execution at waist height too, for a jump only at
    // waist height.
    Vec4 up = {0.0f, 1.8f, 0.0f, 0.0f};
    Vec4 start;
    VectorAdd_004308D0(&start, Position(victim), &up);
    Vec4 end;
    VectorAdd_004308D0(&end, Position(self), &up);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    MarkIgnoreEntity_004D1040(self);
    MarkIgnoreEntity_004D1040(victim);
    bool blocked = ColLine_t_TestLineClear_004D6730(&line, LINE_MASK_EXECUTION) != 0;
    if ((!blocked && kind == EXECUTE_NORMAL) || kind == EXECUTE_JUMP) {
        MarkIgnoreEntity_004D1040(self);
        MarkIgnoreEntity_004D1040(victim);
        start = Above(Position(victim), 0.8f);
        end = Above(Position(self), 0.8f);
        SetLine(&line, &start, &end);
        blocked = ColLine_t_TestLineClear_004D6730(&line, LINE_MASK_EXECUTION) != 0;
        PopIgnoreEntity_004D1030();
    }
    PopIgnoreEntity_004D1030();
    if (blocked) {
        return 0;
    }

    // Does the player fit one unit behind the victim (jumping: one unit short of him)?
    Matrix place;
    Matrix_t_operatorAssign_004ADEE0(&place, LocalMatrix(victim));
    Vec4* placePosition = Row(&place, 3);
    Vec4 step;
    Vec4 sum;
    const Vec4* direction = kind == EXECUTE_JUMP ? Forward(self) : Forward(victim);
    Vec4_t_Set_00414BF0(placePosition,
                        Vec3Sub_00415CA0(&sum, Position(victim), VectorScale_00430900(&step, direction, 1.0f)));
    bool ground = FindGround(&line, self, victim, placePosition, &result, &hitDistance);
    Vec4 victimPosition = *Position(victim);
    bool fits = false;
    float groundStep = (float)fabs((float)(victimPosition.y - result.point.y));
    if (groundStep > 0.25f && kind == EXECUTE_JUMP) {
        return 0;
    }
    if (ground) {
        start = *VectorAdd_004308D0(&sum, &victimPosition, &g_AxisY_006B3228);
        end = *VectorAdd_004308D0(&sum, HitPoint(&result), &g_AxisY_006B3228);
        if (!IsAnythingBetween(&line, self, victim, &start, &end) && TestFits(self, victim, self, &place)) {
            fits = true;
            *noRoom = 0;
        }
    }
    if (kind != EXECUTE_JUMP) {
        return 1;
    }
    if (fits) {
        return 1;
    }

    // Jumping: the player may also take the victim's place when the victim fits one unit farther on.
    Matrix_t_operatorAssign_004ADEE0(&place, LocalMatrix(victim));
    if (!TestFits(self, victim, self, &place)) {
        return 0;
    }
    Vec4_t_Set_00414BF0(placePosition, VectorAdd_004308D0(&sum, Position(victim),
                                                          VectorScale_00430900(&step, Forward(self), 1.0f)));
    if (!FindGround(&line, self, victim, placePosition, &result, &hitDistance)) {
        return 0;
    }
    start = *VectorAdd_004308D0(&sum, &victimPosition, &g_AxisY_006B3228);
    end = *VectorAdd_004308D0(&sum, HitPoint(&result), &g_AxisY_006B3228);
    if (IsAnythingBetween(&line, self, victim, &start, &end)) {
        return 0;
    }
    return TestFits(self, victim, victim, &place) ? 1 : 0;
}

// Pitch in degrees of the line between two ground points, positive when the ground ahead is lower. `line` is that
// line in either direction, only its length counts.
static float SlopePitch(const Vec4* line, const Vec4* ground, const Vec4* ahead)
{
    float length = Vec3_Length_0060DA40(line);
    float sine = (float)(((double)ground->y - ahead->y) / length);
    return (float)(ArcSin_0049AA50(sine) * DEGREES_PER_HALF_TURN / PI);
}

// While the player moves, compares the height of the ground under him with the ground a little ahead. On a slope
// (checked half way too, so that a step or a ledge does not count) the view is pitched along it; once the ground
// is even again the pitch goes back to the default.
// @fn 0x005A0EB0 void(ecx)
extern "C" void CPlayer_UpdateSlopePitch_005A0EB0(CPlayer* self)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    ColLine_t middleLine;
    ColLine_t_ColLine_t_00414A60(&middleLine);
    ColResult_t aheadHit;
    ColResult_t_Constructor_004DEB10(&aheadHit);
    float distance = FLT_MAX;

    if (self->pedFlags & PED_FLAG_200) {
        return;
    }
    const float* velocity = Physics(self)->velocity;
    if (velocity[0] == 0.0f && velocity[2] == 0.0f && !(self->playerFlags & PLAYER_FLAG_40)) {
        return;
    }

    Vec4 forward = {0.0f, 0.0f, 1.0f, 0.0f};
    Vec3_Scale_0060D860(&forward, &forward, g_SlopeProbeDistance_006D0280);
    Vec4 ahead = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&ahead, &forward, LocalMatrix(self));

    // The ground under the player
    Vec4 up = {0.0f, 2.0f, 0.0f, 0.0f};
    Vec4 start = Add(Position(self), &up);
    Vec4 down = {0.0f, -2.5f, 0.0f, 0.0f};
    Vec4 end = Add(&start, &down);
    SetLine(&line, &start, &end);
    MarkIgnoreEntity_004D1040(self);
    ColLine_t_FindClosestHitDefault_004D6680(&line, &aheadHit, &distance);
    PopIgnoreEntity_004D1030();
    if (aheadHit.hitShape == nullptr) {
        return;
    }
    Vec4 ground = *HitPoint(&aheadHit);

    // The ground ahead; the result keeps what it held when this line hits nothing.
    Vec4 aheadPosition = Add(Position(self), &ahead);
    start = Add(&aheadPosition, &up);
    down.y = -10.0f;
    end = Add(&start, &down);
    SetLine(&line, &start, &end);
    MarkIgnoreEntity_004D1040(self);
    distance = FLT_MAX;
    ColLine_t_FindClosestHit_004D6410(&line, LINE_MASK_ALL_BUT_1, &aheadHit, &distance);
    PopIgnoreEntity_004D1030();

    bool onSlope = false;
    if (aheadHit.hitShape != nullptr) {
        float step = (float)fabs((float)(aheadHit.point.y - ground.y));
        if (step >= g_MinSlopeStep_006D0288) {
            if (self->playerFlags & PLAYER_PITCH_ON_SLOPE) {
                // Already following the slope
                Vec4 difference;
                Vec3Sub_00415CA0(&difference, &ground, HitPoint(&aheadHit));
                CPlayer_SetTargetPitch_0059D690(self, SlopePitch(&difference, &ground, HitPoint(&aheadHit)));
                return;
            }

            // The ground half way
            ColResult_t middleHit;
            ColResult_t_Constructor_004DEB10(&middleHit);
            Vec3ScaleAssign_00414C60(&ahead, 0.5f);
            Vec4 middlePosition;
            Vec4 sum;
            start = *VectorAdd_004308D0(&sum, VectorAdd_004308D0(&middlePosition, Position(self), &ahead), &up);
            end = Above(&start, -10.0f);
            SetLine(&middleLine, &start, &end);
            MarkIgnoreEntity_004D1040(self);
            distance = FLT_MAX;
            ColLine_t_FindClosestHit_004D6410(&middleLine, LINE_MASK_ALL_BUT_1, &middleHit, &distance);

            float middleHeight = (float)(ground.y + ((double)aheadHit.point.y - ground.y) * 0.5);
            float tolerance = (float)(0.5 * g_MinSlopeStep_006D0288);
            if (middleHit.hitShape != nullptr && (double)middleHeight - tolerance < middleHit.point.y &&
                (double)middleHeight + tolerance > middleHit.point.y) {
                // Both on the same entity, or neither on one
                bool aheadOnEntity = aheadHit.hitKind == HIT_ENTITY;
                bool middleOnEntity = middleHit.hitKind == HIT_ENTITY;
                if (aheadOnEntity == middleOnEntity && (!aheadOnEntity || aheadHit.entity == middleHit.entity)) {
                    Vec4 difference;
                    Vec3Sub_00415CA0(&difference, HitPoint(&aheadHit), &ground);
                    CPlayer_SetTargetPitch_0059D690(self, SlopePitch(&difference, &ground, HitPoint(&aheadHit)));
                    self->playerFlags |= PLAYER_PITCH_ON_SLOPE;
                    onSlope = true;
                }
            }
            PopIgnoreEntity_004D1030();
        }
    }
    if (!onSlope) {
        CPlayer_SetTargetPitch_0059D690(self, FLT_MAX);
        self->playerFlags &= ~PLAYER_PITCH_ON_SLOPE;
    }
}
