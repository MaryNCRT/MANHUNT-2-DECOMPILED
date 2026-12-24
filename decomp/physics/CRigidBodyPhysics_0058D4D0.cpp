// How a rigid body answers collisions: with another entity, and with the world. The body's own part
// is worked out in its local space, around its centre of mass.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CRigidBodyPhysics.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/SleepHistory_t.h"

enum {
    PHYSICS_CHARACTER = 3,  // CPhysicsTypeData::physicsClass
    PHYSICS_DOOR = 4,
    PHYSICS_HANGING = 5,

    HIT_ENTITY = 8,  // ColResult_t::hitKind

    ENTITY_ACTS_AS_WORLD = 0x1000,  // CEntity::flags: collided with like a piece of the world

    CLASS_PED_BITS = 7,  // CEntity::classFlags
    CLASS_PLAYER = 0x20F,
    CLASS_DOOR = 0x60001,
    CLASS_CROPS = 0x100001,

    TYPE_HURTS_PEDS = 0x10000,  // CTypeData::flags: hitting a ped with it does damage (?)

    IMPACT_OBJECT = 5,  // impact types of CPed_ReactToImpact
    IMPACT_CRUSHING = 6,
    CRUSH_DAMAGE = 1000,

    // Byte offsets in the vtable of CPointMassPhysics and the classes derived from it.
    VT_RESOLVE_WORLD_COLLISION = 0x30,
    VT_WAKE = 0x3C,
    VT_APPLY_LOCAL_IMPULSE_AT = 0x50,  // impulse, point, is the point relative to the centre of mass
};

extern "C" {
extern float g_FrameTime_006ECE68;  // seconds
extern float g_StillSpeedFactor_006CDA78;
extern float g_HangingHitSpeedRatio_006CDA90;  // how much faster than the ped the object must move
extern float g_HangingHitPedSpeed_006CDA94;
extern float g_HangingHitMinDamage_006CDA98;
extern float g_ObjectHitMinDamage_006CDA9C;
extern float g_DoorStillSpeedFactor_006CDAA4;

// The vector helpers work on x, y and z only.
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(void* self, const void* v, const Matrix* matrix);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* a);
// @abi 0x0043E9D0 eax(s0,s1)
void* Vec3Negate_0043E9D0(void* out, const void* a);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00414C60 eax(ecx,s0)
void* Vec3ScaleAssign_00414C60(void* self, float scale);

// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x00503330 eax(ecx,s0,s1,s2,s3)
int32_t CPed_ReactToImpact_00503330(CPed* self, uint32_t damage, int32_t impactType, const Vec4* point,
                                    const Vec4* direction);
// @abi 0x004DEBD0 ax(ecx)
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);
// @abi 0x004C5570 void(s0,s1,s2,s3,s4,s5,s6)
void cDMAudio_ReportCollision_004C5570(const void* point, CEntity* entity, CEntity* other, int32_t material,
                                       int32_t otherMaterial, float impulse, float unknown);

// @abi 0x0058BC80 void(ecx,s0)
void CPointMassPhysics_ApplyImpulse_0058BC80(CPointMassPhysics* self, const Vec4* impulse);
// @abi 0x0058CA80 void(ecx,s0,s1,s2)
void CRigidBodyPhysics_GetPointVelocity_0058CA80(CRigidBodyPhysics* self, const Vec4* point, Vec4* out,
                                                 int32_t fromCentreOfMass);
// @abi 0x0058BB10 al(ecx)
bool CRigidBodyPhysics_HasNoRecentCollisions_0058BB10(CRigidBodyPhysics* self);
// @abi 0x0058FE50 void(ecx,s0,s1,s2)
void SleepHistory_t_AddCollision_0058FE50(SleepHistory_t* self, const void* position, const void* velocity,
                                          const void* angularVelocity);
}

static CPhysicsTypeData* TypeOf(const CPointMassPhysics* self) { return (CPhysicsTypeData*)self->typeData; }
static CEntity* EntityOf(const CPointMassPhysics* self) { return (CEntity*)self->entity; }
static CTypeData* EntityTypeOf(const CEntity* entity) { return (CTypeData*)entity->typeData; }
static bool IsPed(const CEntity* entity) { return (entity->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS; }

static Vec4 LoadVec4(const void* source) { return *(const Vec4*)source; }

// Length of this frame in seconds, never zero.
static float FrameTime()
{
    float seconds = g_FrameTime_006ECE68;
    return seconds > 0.0f ? seconds : 0.0001f;
}

static int32_t ResolveAsWorldCollision(CPointMassPhysics* body, ColResult_t* result)
{
    CallThis<int32_t>(VFUNC(body, VT_RESOLVE_WORLD_COLLISION), body, result, 1);
    return 1;
}

// Except for hanging objects, which turn about their pivot.
static void MakeRelativeToCentreOfMass(const CRigidBodyPhysics* body, Vec4* lever)
{
    CPhysicsTypeData* type = TypeOf(body);
    if (type->physicsClass != PHYSICS_HANGING) {
        Vec3_Sub_0060D830(lever, lever, &type->centreOfMass);
    }
}

// Velocity that a unit impulse along `normal` at `lever` gives the point by turning the body.
static void TurnResponse(const CRigidBodyPhysics* body, const Vec4* lever, const Vec4* normal, Vec4* response)
{
    Vec4 turn = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 spin = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&turn, lever, normal);
    Vec3_RotateBy_00580390(&spin, &turn, body->inverseInertia);
    Vec3_Cross_0060D910(response, &spin, lever);
}

// How much the relative speed has to change, given the bounciness of both bodies.
static float BounceSpeedChange(const CPointMassPhysics* self, const CPointMassPhysics* other, float speed)
{
    double bounce = ((double)TypeOf(other)->bounce + TypeOf(self)->bounce) * 0.5;
    return (float)-((bounce + 1.0) * speed);
}

static void RaiseMaxEntityImpulse(CPointMassPhysics* body, float strength)
{
    if (body->maxEntityImpulse < strength) {
        body->maxEntityImpulse = strength;
    }
}

static void ApplyLocalImpulse(CRigidBodyPhysics* body, Vec4* impulse, Vec4* lever)
{
    int32_t fromCentreOfMass = TypeOf(body)->physicsClass == PHYSICS_HANGING ? 0 : 1;
    CallThis<void>(VFUNC(body, VT_APPLY_LOCAL_IMPULSE_AT), body, impulse, lever, fromCentreOfMass);
}

static void ReportCollisionSound(const CPointMassPhysics* self, ColResult_t* result, const Vec4* point, CEntity* other,
                                 float strength)
{
    int32_t material = (uint16_t)EntityTypeOf(EntityOf(self))->material;
    CEntity* hitEntity = result->hitKind == HIT_ENTITY ? other : nullptr;
    int32_t otherMaterial = ColResult_t_GetMaterial_004DEBD0(result);
    cDMAudio_ReportCollision_004C5570(point, EntityOf(self), hitEntity, material, otherMaterial, strength, 0.0f);
}

// Collision of two rigid bodies: both move and turn.
static int32_t ResolveRigidCollision(CRigidBodyPhysics* self, ColResult_t* result, CEntity* other, const Vec4* point,
                                     const Vec4* normal)
{
    CRigidBodyPhysics* otherBody = (CRigidBodyPhysics*)other->physics;
    Vec4 worldLever = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 otherWorldLever = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 lever = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 otherLever = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 impulse = {0.0f, 0.0f, 0.0f, 0.0f};  // starts as the normal in local space
    Vec4 otherImpulse = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&worldLever, point, self->entityMatrix->m[3]);
    Vec3_Sub_0060D830(&otherWorldLever, point, otherBody->entityMatrix->m[3]);
    Vec3_RotateBy_00580390(&lever, &worldLever, self->inverseWorldMatrix);
    Vec3_RotateBy_00580390(&impulse, normal, self->inverseWorldMatrix);
    Vec3_RotateBy_00580390(&otherLever, &otherWorldLever, otherBody->inverseWorldMatrix);
    Vec3_RotateBy_00580390(&otherImpulse, normal, otherBody->inverseWorldMatrix);
    MakeRelativeToCentreOfMass(self, &lever);
    MakeRelativeToCentreOfMass(otherBody, &otherLever);

    Vec4 pointVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 otherVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 relativeVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    CRigidBodyPhysics_GetPointVelocity_0058CA80(self, &lever, &pointVelocity, 1);
    CRigidBodyPhysics_GetPointVelocity_0058CA80(otherBody, &otherLever, &otherVelocity, 1);
    Vec3_Sub_0060D830(&relativeVelocity, &pointVelocity, &otherVelocity);
    float separatingSpeed = Vec3_Dot_0060D8E0(&relativeVelocity, normal);
    if (separatingSpeed > 0.0f) {
        return ResolveAsWorldCollision(self, result);
    }

    float speedChange = BounceSpeedChange(self, otherBody, separatingSpeed);
    Vec4 response = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 otherResponse = {0.0f, 0.0f, 0.0f, 0.0f};
    TurnResponse(self, &lever, &impulse, &response);
    TurnResponse(otherBody, &otherLever, &otherImpulse, &otherResponse);
    float angularPart = Vec3_Dot_0060D8E0(&response, &impulse);
    angularPart = (float)((double)Vec3_Dot_0060D8E0(&otherResponse, &otherImpulse) + angularPart);
    float totalInvMass = (float)((double)otherBody->invMass + self->invMass);
    float strength = (float)(speedChange / ((double)totalInvMass + angularPart));
    RaiseMaxEntityImpulse(self, strength);
    RaiseMaxEntityImpulse(otherBody, strength);

    Vec3_Scale_0060D860(&impulse, &impulse, strength);
    ApplyLocalImpulse(self, &impulse, &lever);
    Vec3_Scale_0060D860(&otherImpulse, &otherImpulse, -strength);
    ApplyLocalImpulse(otherBody, &otherImpulse, &otherLever);

    if (EntityOf(self)->blockedCount == 0) {
        ReportCollisionSound(self, result, point, other, strength < 5.0f ? strength : 5.0f);
    }
    return 1;
}

// A hanging object swings into a ped: the object bounces off as from a wall and the ped is hurt.
static int32_t HitPedWithHangingObject(CRigidBodyPhysics* self, ColResult_t* result, CEntity* other, const Vec4* point,
                                       const Vec4* normal, float approachSpeed)
{
    ResolveAsWorldCollision(self, result);
    float damagePerSpeed = (float)(0.5 / self->invMass + 50.0);
    if (other->classFlags == CLASS_PLAYER) {
        damagePerSpeed = (float)(0.5 * damagePerSpeed);
    }
    if (EntityOf(self)->classFlags == CLASS_CROPS) {
        return 1;
    }
    double damage = (double)damagePerSpeed * approachSpeed;
    if (g_HangingHitMinDamage_006CDA98 < damage && IsPed(other)) {
        CPed_ReactToImpact_00503330((CPed*)other, (uint32_t)(int64_t)damage, IMPACT_OBJECT, point, normal);
    }
    return 1;
}

// Answers a hit on another entity. Another rigid body moves and turns too; a character or point mass
// only gets the opposite impulse, and may be hurt by the object. `mirrored` is set when the other
// body passed the collision on, with the normal turned to this body's side; if the two are moving
// apart (or the other counts as world) the normal is turned back and the other body handles it.
// @fn 0x0058D4D0 eax(ecx,s0,s1)
extern "C" int32_t CRigidBodyPhysics_ResolveEntityCollision_0058D4D0(CRigidBodyPhysics* self, ColResult_t* result,
                                                                     int32_t mirrored)
{
    CEntity* other = result->hitKind == HIT_ENTITY ? result->entity : nullptr;
    Vec4 normal = LoadVec4(&result->normal);
    Vec4 point = LoadVec4(&result->point);
    CEntity_SetDynamic_004E60D0(other);  // not checked for null, as in the original
    AT(int32_t, other->collisionObject, 0x28) = 0;
    CEntity_SetDynamic_004E60D0(EntityOf(self));
    AT(int32_t, EntityOf(self)->collisionObject, 0x28) = 0;

    if ((other->flags & ENTITY_ACTS_AS_WORLD) != 0) {
        if (mirrored == 0) {
            return ResolveAsWorldCollision(self, result);
        }
        Vec4 opposite = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&opposite, &result->normal);
        AT(Vec4, &result->normal, 0) = opposite;
        return ResolveAsWorldCollision((CPointMassPhysics*)other->physics, result);
    }

    int32_t otherClass = EntityTypeOf(other)->physicsTypeData->physicsClass;
    if (otherClass == 1 || otherClass == 2 || otherClass == PHYSICS_DOOR || otherClass == PHYSICS_HANGING) {
        return ResolveRigidCollision(self, result, other, &point, &normal);
    }

    CPointMassPhysics* otherBody = (CPointMassPhysics*)other->physics;
    Vec4 worldLever = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 lever = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 localImpulse = {0.0f, 0.0f, 0.0f, 0.0f};  // starts as the normal in local space
    Vec3_Sub_0060D830(&worldLever, &point, self->entityMatrix->m[3]);
    Vec3_RotateBy_00580390(&lever, &worldLever, self->inverseWorldMatrix);
    Vec3_RotateBy_00580390(&localImpulse, &normal, self->inverseWorldMatrix);
    MakeRelativeToCentreOfMass(self, &lever);

    Vec4 pointVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 relativeVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    CRigidBodyPhysics_GetPointVelocity_0058CA80(self, &lever, &pointVelocity, 1);
    Vec4 otherVelocity = LoadVec4(otherBody->velocity);
    Vec3_Sub_0060D830(&relativeVelocity, &pointVelocity, &otherVelocity);
    float separatingSpeed = Vec3_Dot_0060D8E0(&relativeVelocity, &normal);

    if (TypeOf(self)->physicsClass == PHYSICS_HANGING && TypeOf(otherBody)->physicsClass == PHYSICS_CHARACTER) {
        float approachSpeed = -Vec3_Dot_0060D8E0(&pointVelocity, &normal);
        float pedSpeed = Vec3_Dot_0060D8E0(&otherVelocity, &normal);
        if ((approachSpeed > 0.0f && (double)pedSpeed * g_HangingHitSpeedRatio_006CDA90 < approachSpeed)
            || g_HangingHitPedSpeed_006CDA94 > pedSpeed) {
            return HitPedWithHangingObject(self, result, other, &point, &normal, approachSpeed);
        }
    } else if (separatingSpeed > 0.0f) {
        if (mirrored == 0) {
            return ResolveAsWorldCollision(self, result);
        }
        Vec4 opposite;
        AT(Vec4, &result->normal, 0) = LoadVec4(Vec3Negate_0043E9D0(&opposite, &result->normal));
        return ResolveAsWorldCollision(otherBody, result);
    }

    float speedChange = BounceSpeedChange(self, otherBody, separatingSpeed);
    Vec4 response = {0.0f, 0.0f, 0.0f, 0.0f};
    TurnResponse(self, &lever, &localImpulse, &response);
    float angularPart = Vec3_Dot_0060D8E0(&response, &localImpulse);
    float totalInvMass = (float)((double)otherBody->invMass + self->invMass);
    float strength = (float)(speedChange / ((double)totalInvMass + angularPart));
    RaiseMaxEntityImpulse(self, strength);
    RaiseMaxEntityImpulse(otherBody, strength);

    // Crops are pushed aside twice as hard by peds and do not push back.
    Vec4 otherImpulse = normal;
    if (EntityOf(self)->classFlags == CLASS_CROPS && IsPed(other)) {
        Vec3ScaleAssign_00414C60(&localImpulse, strength + strength);
        otherImpulse = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    } else {
        Vec3_Scale_0060D860(&localImpulse, &localImpulse, strength);
        Vec3_Scale_0060D860(&otherImpulse, &otherImpulse, -strength);
    }
    ApplyLocalImpulse(self, &localImpulse, &lever);
    if (EntityOf(self)->classFlags != CLASS_CROPS || !IsPed(other)) {
        CPointMassPhysics_ApplyImpulse_0058BC80(otherBody, &otherImpulse);
    }
    if (TypeOf(otherBody)->physicsClass != PHYSICS_CHARACTER && EntityOf(self)->blockedCount == 0) {
        ReportCollisionSound(self, result, &point, other, strength);
    }

    if ((EntityTypeOf(EntityOf(self))->flags & TYPE_HURTS_PEDS) == 0
        || TypeOf(otherBody)->physicsClass != PHYSICS_CHARACTER) {
        return 1;
    }
    float impact = Vec3_Dot_0060D8E0(&pointVelocity, &result->normal);
    impact = (float)((double)TypeOf(self)->mass * -impact);
    if (!(g_ObjectHitMinDamage_006CDA9C < impact) || !IsPed(other) || other->classFlags == CLASS_PLAYER) {
        return 1;
    }
    uint32_t damage = (uint32_t)(int64_t)fabs(impact);
    // Falling mostly straight down on top of the ped: deadly.
    const float* velocity = self->velocity;
    if (velocity[1] < -1.0f && (fabs(velocity[2]) + fabs(velocity[0])) * -0.2f > velocity[1]
        && result->normal.y > 0.75f) {
        damage = CRUSH_DAMAGE;
        otherImpulse = Vec4{0.0f, -1.0f, 0.0f, 0.0f};
    }
    CPed_ReactToImpact_00503330((CPed*)other, damage, IMPACT_CRUSHING, &point, &otherImpulse);
    return 1;
}

// Answers a hit on the world, or on an entity treated like it. `contactCount` is the number of
// contacts that share the push while the body is nearly still; -1 has a meaning for doors only: always
// bounce. Returns 0 when a door is already moving away from the contact.
// @fn 0x0058E120 eax(ecx,s0,s1)
extern "C" int32_t CRigidBodyPhysics_ResolveWorldCollision_0058E120(CRigidBodyPhysics* self, ColResult_t* result,
                                                                    int32_t contactCount)
{
    if (self->contacts == nullptr) {
        CallThis<void>(VFUNC(self, VT_WAKE), self);  // creates the history
    }
    Vec4 normal = LoadVec4(&result->normal);
    Vec4 point = LoadVec4(&result->point);
    if (!(fabs(normal.x) <= 0.00001f) || !(fabs(normal.y) <= 0.00001f) || !(fabs(normal.z) <= 0.00001f)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(&normal));
        Vec3_Scale_0060D860(&normal, &normal, scale);
    }

    Vec4 worldLever = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 lever = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 localImpulse = {0.0f, 0.0f, 0.0f, 0.0f};  // starts as the normal in local space
    Vec4 pointVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&worldLever, &point, self->entityMatrix->m[3]);
    Vec3_RotateBy_00580390(&lever, &worldLever, self->inverseWorldMatrix);
    Vec3_RotateBy_00580390(&localImpulse, &normal, self->inverseWorldMatrix);
    MakeRelativeToCentreOfMass(self, &lever);
    CRigidBodyPhysics_GetPointVelocity_0058CA80(self, &lever, &pointVelocity, 1);
    float speed = Vec3_Dot_0060D8E0(&pointVelocity, &normal);
    if (speed > 0.1f) {
        // Moving away along the normal: the contact must be on the other side. The local normal is
        // not turned round with it.
        Vec4 opposite = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&opposite, &normal);
        normal = opposite;
        speed = -speed;
    }

    bool nearlyStill = false;
    bool isDoor = (EntityOf(self)->classFlags & CLASS_DOOR) == CLASS_DOOR;
    if (isDoor) {
        if (speed > 0.0f) {
            return 0;
        }
        if (contactCount != -1 && TypeOf(self)->physicsClass != PHYSICS_DOOR) {
            float limit = (float)(GetFrameDelta_004892F0() * 25.0);
            float speedSq = Vec3_LengthSquared_0060DA30(self->velocity);
            nearlyStill = (double)g_DoorStillSpeedFactor_006CDAA4 * limit * limit > speedSq;
        }
    } else {
        float limit = (float)(FrameTime() * 25.0);
        float speedSq = Vec3_LengthSquared_0060DA30(self->velocity);
        nearlyStill = (double)g_StillSpeedFactor_006CDA78 * limit * limit > speedSq;
    }
    float speedChange;
    if (nearlyStill) {
        speedChange = (float)(speed * -1.0);
    } else {
        speedChange = (float)-((TypeOf(self)->bounce + 1.0) * speed);
    }

    Vec4 response = {0.0f, 0.0f, 0.0f, 0.0f};
    TurnResponse(self, &lever, &localImpulse, &response);
    float angularPart = Vec3_Dot_0060D8E0(&response, &localImpulse);
    float strength = (float)(speedChange / ((double)self->invMass + angularPart));
    if (strength < 0.0f) {
        strength = -strength;
    }
    if (nearlyStill && contactCount > 0) {
        strength = (float)((double)strength / contactCount);
    }
    if (self->maxWorldImpulse < strength) {
        self->maxWorldImpulse = strength;
    }

    Vec3_Scale_0060D860(&localImpulse, &localImpulse, strength);
    if (TypeOf(self)->physicsClass == PHYSICS_HANGING || contactCount == 1 || !nearlyStill) {
        ApplyLocalImpulse(self, &localImpulse, &lever);
    } else {
        // One of several contacts of a resting body: collected, to be applied together.
        Vec4 push = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&push, &normal, strength);
        Vec3_Add_0060D800(&self->force, &self->force, &push);
        Vec4 turn = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Cross_0060D910(&turn, &localImpulse, &lever);
        Vec3_Add_0060D800(&self->torque, &self->torque, &turn);
    }

    if (EntityOf(self)->classFlags != CLASS_CROPS || CRigidBodyPhysics_HasNoRecentCollisions_0058BB10(self)) {
        float loudness = strength < 5.0f ? strength : 5.0f;
        if (!isDoor || (EntityOf(self)->blockedCount == 0 && !nearlyStill && contactCount > 0)) {
            ReportCollisionSound(self, result, &point, result->entity, loudness);
        }
    }
    SleepHistory_t_AddCollision_0058FE50((SleepHistory_t*)self->contacts, self->entityMatrix->m[3], self->velocity,
                                         &self->angularVelocity);
    return 1;
}
