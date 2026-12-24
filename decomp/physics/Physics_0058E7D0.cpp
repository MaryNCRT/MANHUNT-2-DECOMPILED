// Physics bodies of characters, rigid objects, doors and hanging objects: impulses, collision
// responses, construction and destruction. Also the SleepHistory_t rings of recent collisions and
// positions, from which a rigid body decides that it has come to rest.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CDoorPhysTypeData.h"
#include "mh2/classes/CDoorPhysics.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CHangingPhysics.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CRigidBodyPhysics.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/CollisionSample_t.h"
#include "mh2/classes/PositionHistory_t.h"
#include "mh2/classes/SleepHistory_t.h"

enum {
    HISTORY_SIZE = 50,  // both rings are filled from the last entry down to the first

    CLASS_ID_DOOR = 0x60001,
    ENTITY_FLAG_LOCKED = 8,   // set on a locked door once it is closed
    QUERY_SHAPE_LINE = 6,     // ColResult_t::queryShapeType: the line that feels for the ground

    // CDoor + 0x244
    DOOR_SWINGING_OPEN = 1,
    DOOR_SWINGING_SHUT = 3,
};

// What a CollisionSample_t holds, with the flag that follows it in the ring.
struct CollisionEntry {
    Vec4 position;
    float speedSq;
    float angularSpeedSq;
    float time;  // seconds
    uint8_t used;
    uint8_t pad[3];
};
MH2_SIZE(CollisionEntry, 0x20);

struct PositionEntry {
    Vec4 position;
    uint8_t used;
    uint8_t pad[3];
};
MH2_SIZE(PositionEntry, 0x14);

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern uint8_t vt_CDoorPhysics_00668964[];

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec3* self);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const Vec3* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);

// @abi 0x004E1DB0 eax(ecx)
int32_t CEntity_GetClassId_004E1DB0(CEntity* self);
// @abi 0x0052BE20 void(ecx)
void CDoor_UpdateCreakSound_0052BE20(CDoor* self);
// @abi 0x0052BE30 void(ecx)
void CDoor_ArmSoundA_0052BE30(CDoor* self);
// @abi 0x0052BE50 void(ecx)
void CDoor_ArmSoundB_0052BE50(CDoor* self);
// @abi 0x0052C7B0 void(ecx)
void CDoor_PlayStopSound_0052C7B0(CDoor* self);

// @abi 0x0058B470 void(ecx,s0)
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);
// @abi 0x0058BC80 void(ecx,s0)
void CPointMassPhysics_ApplyImpulse_0058BC80(CPointMassPhysics* self, const Vec4* impulse);
// @abi 0x0058BE30 void(ecx)
void CPointMassPhysics_ApplyGravity_0058BE30(CPointMassPhysics* self);
// @abi 0x0058C090 eax(ecx,s0,s1)
int32_t CPointMassPhysics_ResolveEntityCollision_0058C090(CPointMassPhysics* self, ColResult_t* contact, word_t a2);
// @abi 0x0058C3A0 eax(ecx,s0,s1)
int32_t CPointMassPhysics_ResolveWorldCollision_0058C3A0(CPointMassPhysics* self, ColResult_t* contact, word_t a2);
// @abi 0x0058EA80 eax(ecx,s0)
int32_t CCharacterPhysics_HandleGroundContact_0058EA80(CCharacterPhysics* self, ColResult_t* contact);
// @abi 0x0058F770 eax(ecx,s0)
void* CRigidBodyPhysics_Ctor_0058F770(CRigidBodyPhysics* self, void* entity);
// @abi 0x0058C720 void(ecx)
void CRigidBodyPhysics_Dtor_0058C720(CRigidBodyPhysics* self);
// @abi 0x0058C7D0 void(ecx,s0,s1,s2)
void CRigidBodyPhysics_ApplyAngularImpulse_0058C7D0(CRigidBodyPhysics* self, const Vec4* impulse, Vec4* point,
                                                    int32_t fromCentreOfMass);
// @abi 0x0058D240 void(ecx)
void CRigidBodyPhysics_Integrate_0058D240(CRigidBodyPhysics* self);
// @abi 0x0058F2A0 void(ecx)
void CHangingPhysics_Dtor_0058F2A0(CHangingPhysics* self);
// @abi 0x0058FD40 eax(ecx,s0)
void* CollisionSample_t_Set_0058FD40(CollisionSample_t* self, const void* sample);
}

// The entries follow the head index in both rings.
static CollisionEntry* CollisionEntries(SleepHistory_t* self) { return &AT(CollisionEntry, self, 4); }
static PositionEntry* PositionEntries(PositionHistory_t* self) { return &AT(PositionEntry, self, 4); }

// Makes the vector unit length, unless it is zero.
static void NormaliseInPlace(Vec3* v)
{
    if (Vec3IsZero_0041A300(v) == 0) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

// Gravity only acts on a character that is not stepping up, not on a ladder (+0x88), not climbing over
// an obstacle (+0x94, cleared by 0051C430) and has +0x8C (?) clear.
// @fn 0x0058E7D0 void(ecx)
extern "C" void CCharacterPhysics_ApplyForces_0058E7D0(CCharacterPhysics* self)
{
    if (self->stepHeight == 0.0f && AT(int32_t, self, 0x88) == 0 && AT(int32_t, self, 0x8C) == 0
        && AT(uint8_t, self, 0x94) == 0) {
        CPointMassPhysics_ApplyGravity_0058BE30(self);
    }
}

// @fn 0x0058EE30 void(ecx)
extern "C" void CDoorPhysics_Dtor_0058EE30(CDoorPhysics* self)
{
    Matrix* restMatrix = self->restMatrix;
    self->vtable = (void**)vt_CDoorPhysics_00668964;
    if (restMatrix != nullptr) {
        Mem_Free_00580EF0(restMatrix);
    }
    CRigidBodyPhysics_Dtor_0058C720(self);
}

// Turns a world space impulse and its point into the door's own space and applies them there,
// unless the door is locked.
// @fn 0x0058EE60 void(ecx,s0,s1,s2)
extern "C" void CDoorPhysics_ApplyWorldImpulse_0058EE60(CDoorPhysics* self, const Vec4* impulse, const Vec4* point,
                                                        int32_t fromCentreOfMass)
{
    Vec4 localImpulse = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 localPoint = {0.0f, 0.0f, 0.0f, 0.0f};

    Vec3_RotateBy_00580390(&localImpulse, impulse, self->inverseWorldMatrix);
    Vec3_RotateBy_00580390(&localPoint, point, self->inverseWorldMatrix);
    if ((AT(uint8_t, self->entity, 0x74) & ENTITY_FLAG_LOCKED) == 0) {
        CallThis<void>(VFUNC(self, 0x50), self, &localImpulse, &localPoint, fromCentreOfMass);  // ApplyLocalImpulse
    }
}

// The angle in radians between the door and its rest position; the sign tells the side.
// @fn 0x0058EEE0 st0(ecx)
extern "C" float CDoorPhysics_GetAngle_0058EEE0(CDoorPhysics* self)
{
    const Vec3* right = (const Vec3*)self->entityMatrix->m[0];
    const Vec3* restRight = (const Vec3*)self->restMatrix->m[0];
    const Vec3* restAt = (const Vec3*)self->restMatrix->m[2];

    float cosine = Vec3_Dot_0060D8E0(right, restRight);
    if (cosine < -1.0f) {
        cosine = -1.0f;
    } else if (cosine > 1.0f) {
        cosine = 1.0f;
    }
    float angle = ACos_004226E0(cosine);
    if (Vec3_Dot_0060D8E0(right, restAt) < 0.0f) {
        angle = -angle;
    }
    return angle;
}

// A hanging object only turns: the impulse changes its angular momentum, its velocity stays.
// A point given from the centre of mass is moved to the object's origin, in the caller's vector.
// @fn 0x0058F2B0 void(ecx,s0,s1,s2)
extern "C" void CHangingPhysics_ApplyLocalImpulse_0058F2B0(CHangingPhysics* self, const Vec4* impulse, Vec4* point,
                                                           int32_t fromCentreOfMass)
{
    CPhysicsTypeData* typeData = (CPhysicsTypeData*)self->typeData;
    if (typeData->immovable != 0) {
        return;
    }

    Vec4 velocity = {self->velocity[0], self->velocity[1], self->velocity[2], self->velocity[3]};
    if (fromCentreOfMass != 0) {
        Vec3_Add_0060D800((Vec3*)point, (const Vec3*)point, &typeData->centreOfMass);
    }

    Vec4 turn = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910((Vec3*)&turn, (const Vec3*)impulse, (const Vec3*)point);
    Vec3_Sub_0060D830(&self->angularMomentum, &self->angularMomentum, (const Vec3*)&turn);
    Vec3_RotateBy_00580390((Vec4*)&self->angularVelocity, (const Vec4*)&self->angularMomentum, self->inverseInertia);
    CPointMassPhysics_SetVelocity_0058B470(self, &velocity);
}

// @fn 0x0058F970 eax(ecx,s0:b)
extern "C" void* CRigidBodyPhysics_ScalarDeletingDtor_0058F970(CRigidBodyPhysics* self, uint8_t flags)
{
    CRigidBodyPhysics_Dtor_0058C720(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Applies an impulse given in the body's own space, both to its velocity and to its spin.
// @fn 0x0058F990 void(ecx,s0,s1,s2)
extern "C" void CRigidBodyPhysics_ApplyLocalImpulse_0058F990(CRigidBodyPhysics* self, const Vec4* impulse, Vec4* point,
                                                             int32_t fromCentreOfMass)
{
    Vec4 worldImpulse = {0.0f, 0.0f, 0.0f, 0.0f};

    if (((CPhysicsTypeData*)self->typeData)->immovable == 0) {
        Vec3_RotateBy_00580390(&worldImpulse, impulse, self->entityMatrix);
        CPointMassPhysics_ApplyImpulse_0058BC80(self, &worldImpulse);
        CRigidBodyPhysics_ApplyAngularImpulse_0058C7D0(self, impulse, point, fromCentreOfMass);
    }
}

// What the ground line hits is handled on its own. Any other surface that is not nearly level counts as an upright
// wall: its normal is flattened first.
// @fn 0x0058FA20 eax(ecx,s0,s1)
extern "C" int32_t CCharacterPhysics_ResolveWorldCollision_0058FA20(CCharacterPhysics* self, ColResult_t* contact,
        word_t a2)
{
    if (contact->queryShapeType == QUERY_SHAPE_LINE) {
        return CCharacterPhysics_HandleGroundContact_0058EA80(self, contact);
    }

    Vec3* normal = &contact->normal;
    if (__builtin_fabsf(normal->x) > 0.01f || __builtin_fabsf(normal->z) > 0.01f) {
        normal->y = 0.0f;
        NormaliseInPlace(normal);
    }
    return CPointMassPhysics_ResolveWorldCollision_0058C3A0(self, contact, a2);
}

// The same for a collision with an entity; one with a purely vertical normal is ignored.
// @fn 0x0058FAC0 eax(ecx,s0,s1)
extern "C" int32_t CCharacterPhysics_ResolveEntityCollision_0058FAC0(CCharacterPhysics* self, ColResult_t* contact,
        word_t a2)
{
    if (contact->queryShapeType == QUERY_SHAPE_LINE) {
        return CCharacterPhysics_HandleGroundContact_0058EA80(self, contact);
    }

    Vec3* normal = &contact->normal;
    normal->y = 0.0f;
    if (Vec3_LengthSquared_0060DA30(normal) > 0.0f) {
        NormaliseInPlace(normal);
        return CPointMassPhysics_ResolveEntityCollision_0058C090(self, contact, a2);
    }
    return 1;
}

// @fn 0x0058FAE0 eax(ecx,s0)
extern "C" void* CDoorPhysics_Ctor_0058FAE0(CDoorPhysics* self, void* entity)
{
    CRigidBodyPhysics_Ctor_0058F770(self, entity);
    self->vtable = (void**)vt_CDoorPhysics_00668964;

    Matrix* restMatrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (restMatrix != nullptr) {
        for (int32_t row = 0; row < 4; row++) {
            for (int32_t column = 0; column < 4; column++) {
                restMatrix->m[row][column] = 0.0f;
            }
        }
        restMatrix->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(restMatrix);
    self->restMatrix = restMatrix;
    Matrix_SetIdentity_0057E390(restMatrix);

    self->targetAngle = 0.0f;
    self->hasTargetAngle = 0;
    return self;
}

// @fn 0x0058FB70 eax(ecx,s0:b)
extern "C" void* CDoorPhysics_ScalarDeletingDtor_0058FB70(CDoorPhysics* self, uint8_t flags)
{
    CDoorPhysics_Dtor_0058EE30(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Moves the door, then lets the CDoor entity know whether it swings open or shut (for its sounds).
// @fn 0x0058FB90 void(ecx)
extern "C" void CDoorPhysics_Integrate_0058FB90(CDoorPhysics* self)
{
    CRigidBodyPhysics_Integrate_0058D240(self);
    if (self->isAwake == 0 || CEntity_GetClassId_004E1DB0((CEntity*)self->entity) != CLASS_ID_DOOR) {
        return;
    }

    float angle = CDoorPhysics_GetAngle_0058EEE0(self);
    CDoor* door = (CDoor*)self->entity;
    if (__builtin_fabsf(self->angle) < __builtin_fabsf(angle)) {
        CDoor_UpdateCreakSound_0052BE20(door);
        CDoor_ArmSoundA_0052BE30((CDoor*)self->entity);
        AT(int32_t, self->entity, 0x244) = DOOR_SWINGING_OPEN;
    } else {
        CDoor_UpdateCreakSound_0052BE20(door);
        CDoor_ArmSoundB_0052BE50((CDoor*)self->entity);
        AT(int32_t, self->entity, 0x244) = DOOR_SWINGING_SHUT;
    }
    self->angle = angle;
}

// A door turns on its hinge but never travels, so the velocity is cleared again. Unless it is a
// hanger, the heights of the caller's impulse and point are dropped (in place).
// @fn 0x0058FC60 void(ecx,s0,s1,s2)
extern "C" void CDoorPhysics_ApplyLocalImpulse_0058FC60(CDoorPhysics* self, Vec4* impulse, Vec4* point,
                                                        int32_t fromCentreOfMass)
{
    if (((CDoorPhysTypeData*)self->typeData)->hanger == 0) {
        impulse->y = 0.0f;
        point->y = 0.0f;
    }
    CRigidBodyPhysics_ApplyLocalImpulse_0058F990(self, impulse, point, fromCentreOfMass);

    Vec4 noVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    CPointMassPhysics_SetVelocity_0058B470(self, &noVelocity);
    if (self->angle == 0.0f) {
        CDoor_PlayStopSound_0052C7B0((CDoor*)self->entity);
    }
}

// @fn 0x0058FD20 eax(ecx,s0:b)
extern "C" void* CHangingPhysics_ScalarDeletingDtor_0058FD20(CHangingPhysics* self, uint8_t flags)
{
    CHangingPhysics_Dtor_0058F2A0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// How many collisions the ring holds.
// @fn 0x0058FD80 eax(ecx)
extern "C" int32_t SleepHistory_t_CountSamples_0058FD80(SleepHistory_t* self)
{
    const CollisionEntry* entries = CollisionEntries(self);
    int32_t count = 0;
    for (int32_t i = 0; i < HISTORY_SIZE; i++) {
        if (entries[i].used != 0) {
            count++;
        }
    }
    return count;
}

// @fn 0x0058FDC0 void(ecx,s0)
extern "C" void PositionHistory_t_Add_0058FDC0(PositionHistory_t* self, const Vec4* position)
{
    PositionEntry* entry = &PositionEntries(self)[self->head];
    entry->position.x = position->x;
    entry->position.y = position->y;
    entry->position.z = position->z;
    entry->position.w = position->w;
    entry->used = 1;

    int32_t next = self->head - 1;
    self->head = next < 0 ? HISTORY_SIZE - 1 : next;
}

// How many positions the ring holds.
// @fn 0x0058FE10 eax(ecx)
extern "C" int32_t PositionHistory_t_Count_0058FE10(PositionHistory_t* self)
{
    const PositionEntry* entries = PositionEntries(self);
    int32_t count = 0;
    for (int32_t i = 0; i < HISTORY_SIZE; i++) {
        if (entries[i].used != 0) {
            count++;
        }
    }
    return count;
}

// Records where the body was, how fast it moved and spun, and when, at a collision.
// @fn 0x0058FE50 void(ecx,s0,s1,s2)
extern "C" void SleepHistory_t_AddCollision_0058FE50(SleepHistory_t* self, const Vec4* position, const Vec3* velocity,
                                                     const Vec3* angularVelocity)
{
    CollisionEntry sample = {};
    sample.position.x = position->x;
    sample.position.y = position->y;
    sample.position.z = position->z;
    sample.position.w = position->w;
    sample.speedSq = Vec3_LengthSquared_0060DA30(velocity);
    sample.angularSpeedSq = Vec3_LengthSquared_0060DA30(angularVelocity);
    sample.time = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);

    CollisionEntry* entries = CollisionEntries(self);
    CollisionSample_t_Set_0058FD40((CollisionSample_t*)&entries[self->head], &sample);
    entries[self->head].used = 1;

    int32_t next = self->head - 1;
    self->head = next < 0 ? HISTORY_SIZE - 1 : next;
}

// Empties both rings; the old values stay, only marked unused.
// @fn 0x00590640 void(ecx)
extern "C" void SleepHistory_t_Clear_00590640(SleepHistory_t* self)
{
    PositionHistory_t* positions = self->positions;
    for (int32_t i = 0; i < HISTORY_SIZE; i++) {
        PositionEntries(positions)[i].used = 0;
    }
    positions->head = HISTORY_SIZE - 1;

    for (int32_t i = 0; i < HISTORY_SIZE; i++) {
        CollisionEntries(self)[i].used = 0;
    }
    self->head = HISTORY_SIZE - 1;
}

// First set-up of the collision ring: only positions and flags are cleared, not speeds and times.
// @fn 0x00590790 void(ecx)
extern "C" void SleepHistory_t_ClearCollisions_00590790(SleepHistory_t* self)
{
    CollisionEntry* entries = CollisionEntries(self);
    for (int32_t i = 0; i < HISTORY_SIZE; i++) {
        entries[i].position = {0.0f, 0.0f, 0.0f, 0.0f};
    }
    self->head = HISTORY_SIZE - 1;
    for (int32_t i = 0; i < HISTORY_SIZE; i++) {
        entries[i].used = 0;
    }
}

// @fn 0x005907D0 void(ecx)
extern "C" void PositionHistory_t_Clear_005907D0(PositionHistory_t* self)
{
    PositionEntry* entries = PositionEntries(self);
    for (int32_t i = 0; i < HISTORY_SIZE; i++) {
        entries[i].position = {0.0f, 0.0f, 0.0f, 0.0f};
    }
    self->head = HISTORY_SIZE - 1;
    for (int32_t i = 0; i < HISTORY_SIZE; i++) {
        entries[i].used = 0;
    }
}
