// Physics bodies: the point mass every body is built on (velocity, drag, friction, falling asleep
// and waking), the rigid body's rotation, and the small state changes of characters, doors and
// hanging objects. Also the look-up of physics type data by name and the cylinder test.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CDoorPhysTypeData.h"
#include "mh2/classes/CDoorPhysics.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CHangingPhysics.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CRigidBodyPhysics.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SleepHistory_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/neo_Cylinder.h"

enum {
    REST_SAMPLE_COUNT = 10,  // samples averaged before deciding that a body is at rest
    HIT_HISTORY_SIZE = 5,

    // Byte offsets in the vtable of CPointMassPhysics and the classes derived from it.
    VT_APPLY_FRICTION = 0x04,
    VT_GET_ENERGY = 0x14,
    VT_SLEEP = 0x38,
    VT_WAKE = 0x3C,
    VT_STOP = 0x44,  // ZeroVelocity, or Stop for a rigid body
};

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_FrameTime_006ECE68;  // seconds
extern PtrList_t g_PhysicsTypeDataList_00757614;

extern float g_PointSleepEnergy_006CDA64;
extern float g_MaxSleepTime_006CDA6C;
extern float g_StillSpeedFactor_006CDA74;
extern float g_RigidSleepEnergy_006CDA80;
extern float g_MaxSleepAngularDamping_006CDA84;
extern float g_AngularEnergyFactor_006CDA88;
extern float g_StillAngularSpeedFactor_006CDA8C;
extern float g_CharacterSpeedDamping_006CDAD0;
extern float g_HangingRestSpeedSq_006CDAD4;

extern uint8_t vt_CPointMassPhysics_00668834[];
extern uint8_t vt_CRigidBodyPhysics_00668894[];

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x004E1150 void()
void NullStub_004E1150();

// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// The vector helpers work on x, y and z only.
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(void* self, const void* v, const Matrix* matrix);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);

// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x0058B410 st0(ecx)
float CPointMassPhysics_GetMotionEnergy_0058B410(CPointMassPhysics* self);
// @abi 0x0058FEF0 eax(ecx,s0)
int32_t SleepHistory_t_CountSince_0058FEF0(SleepHistory_t* self, float time);
// @abi 0x00590690 al(ecx)
bool SleepHistory_t_IsAtRest_00590690(SleepHistory_t* self);
// @abi 0x00590810 eax(ecx)
void* SleepHistory_t_Ctor_00590810(SleepHistory_t* self);
}

static CPhysicsTypeData* TypeOf(const CPointMassPhysics* self) { return (CPhysicsTypeData*)self->typeData; }

// Length of this frame in seconds, never zero.
static float FrameTime()
{
    float seconds = g_FrameTime_006ECE68;
    return seconds > 0.0f ? seconds : 0.0001f;
}

static float GameTimeSeconds() { return (float)((double)g_GameTimeMs_006ECE6C / 1000.0); }

// @fn 0x004E1970 al(ecx)
extern "C" bool CPhysicsTypeData_IsRigidBody_004E1970(CPhysicsTypeData* self)
{
    int32_t physicsClass = self->physicsClass;
    return physicsClass == 1 || physicsClass == 2 || physicsClass == 4 || physicsClass == 5;
}

// Finds the physics type data with this name; null when there is none.
// @fn 0x00421D36 eax(s0)
extern "C" CPhysicsTypeData* FindPhysicsTypeData_00421D36(const char* name)
{
    PtrList_t* list = &g_PhysicsTypeDataList_00757614;
    list->cursor = list->head;
    while (list->cursor != nullptr) {
        PtrListNode_t* node = list->cursor;
        CPhysicsTypeData* typeData = (CPhysicsTypeData*)node->data;
        list->cursor = node->next;
        if (typeData == nullptr) {
            break;
        }
        if (String_t_Equals_005FDA80((String_t*)&typeData->name, name)) {
            return typeData;
        }
    }
    return nullptr;
}

// Marks the character's body as jumping, with the time the jump began, or as no longer jumping.
// @fn 0x00517530 void(s0,s1)
extern "C" void SetPhysicsJumping_00517530(CCharacterPhysics* physics, int32_t jumping)
{
    physics->jumpStartTime = jumping != 0 ? GameTimeSeconds() : 0.0f;
    physics->jumping = jumping != 0;
}

// The door is closed when it is, and last was, within a hundredth of its rest angle.
// @fn 0x0052B660 al(ecx)
extern "C" bool CDoorPhysics_IsClosed_0052B660(CDoorPhysics* self)
{
    return fabs(self->angle) < 0.01f && fabs(self->previousAngle) < 0.01f;
}

// Is the point inside the upright cylinder?
// @fn 0x00584330 al(ecx,s0)
extern "C" bool Cylinder_ContainsPoint_00584330(neo_Cylinder* self, const Vec3* point)
{
    float heightOffset = (float)fabs(point->y - self->centre[1]);
    float halfHeight = (float)(self->height * 0.5);
    if (halfHeight < heightOffset) {
        return false;
    }
    float dx = point->x - self->centre[0];
    float dz = point->z - self->centre[2];
    float distanceSq = (float)((double)dz * dz + (double)dx * dx);
    float radiusSq = self->radius * self->radius;
    return !(radiusSq < distanceSq);
}

// @fn 0x0058B3E0 eax(ecx,s0:b)
extern "C" void* CPointMassPhysics_ScalarDeletingDtor_0058B3E0(CPointMassPhysics* self, uint8_t flags)
{
    self->vtable = (void**)vt_CPointMassPhysics_00668834;
    if ((flags & 1) != 0) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x0058B400 void(ecx)
extern "C" void CPointMassPhysics_CalcInvMass_0058B400(CPointMassPhysics* self)
{
    self->invMass = (float)(1.0 / TypeOf(self)->mass);
}

// Sets the velocity of a body that is awake; a tiny one becomes zero. A moving body makes its
// entity dynamic.
// @fn 0x0058B470 void(ecx,s0)
extern "C" void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity)
{
    if (self->isAwake == 0) {
        return;
    }
    if (Vec3_LengthSquared_0060DA30(velocity) < 1e-5f) {
        self->velocity[0] = 0.0f;
        self->velocity[1] = 0.0f;
        self->velocity[2] = 0.0f;
        self->velocity[3] = 0.0f;
        return;
    }
    self->velocity[0] = velocity->x;
    self->velocity[1] = velocity->y;
    self->velocity[2] = velocity->z;
    self->velocity[3] = velocity->w;
    if (Vec3_LengthSquared_0060DA30(self->velocity) > 0.0f) {
        CEntity_SetDynamic_004E60D0((CEntity*)self->entity);
    }
}

// @fn 0x0058B4F0 void(ecx)
extern "C" void CPointMassPhysics_Sleep_0058B4F0(CPointMassPhysics* self)
{
    if (self->isAwake != 0) {
        void* stop = VFUNC(self, VT_STOP);
        self->isAwake = 0;
        CallThis<void>(stop, self);
    }
}

// Wakes the body with no velocity and restarts its rest detection. Some kinds of entity get a
// time before they may sleep again.
// @fn 0x0058B510 void(ecx)
extern "C" void CPointMassPhysics_Wake_0058B510(CPointMassPhysics* self)
{
    if (self->isAwake != 0) {
        return;
    }
    CEntity* entity = (CEntity*)self->entity;
    self->energySum = 0.0f;
    self->isAwake = 1;
    self->sampleCount = 0;
    uint32_t classFlags = entity->classFlags;
    if ((classFlags & 3) == 3) {
        self->sleepTimer = 1.0f;
    } else if ((classFlags & 0x1001) == 0x1001) {
        self->sleepTimer = 2.0f;
    }
    CallThis<void>(VFUNC(self, VT_STOP), self);
}

// @fn 0x0058B560 void(ecx)
extern "C" void CPointMassPhysics_ZeroVelocity_0058B560(CPointMassPhysics* self)
{
    Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    CPointMassPhysics_SetVelocity_0058B470(self, &zero);
}

// The less energy is left below the threshold, the longer the sleep time.
// @fn 0x0058B5D0 void(ecx)
extern "C" void CPointMassPhysics_CalcSleepTime_0058B5D0(CPointMassPhysics* self)
{
    float energy = CallThis<float>(VFUNC(self, VT_GET_ENERGY), self);
    if (g_PointSleepEnergy_006CDA64 >= energy) {
        float calm = (float)(1.0 - (double)energy / g_PointSleepEnergy_006CDA64);
        float calmSq = calm * calm;
        self->sleepTime = calmSq * g_MaxSleepTime_006CDA6C;
    }
}

// Wakes the rigid body, with a history from which to tell later that it has come to rest.
// @fn 0x0058B620 void(ecx)
extern "C" void CRigidBodyPhysics_CreateSleepHistory_0058B620(CRigidBodyPhysics* self)
{
    if (self->contacts == nullptr) {
        void* memory = Mem_Alloc_00580ED0(sizeof(SleepHistory_t));
        self->contacts = memory != nullptr ? SleepHistory_t_Ctor_00590810((SleepHistory_t*)memory) : nullptr;
    }
    CPointMassPhysics_Wake_0058B510(self);
}

// Puts the rigid body to sleep and frees its history.
// @fn 0x0058B670 void(ecx)
extern "C" void CRigidBodyPhysics_DestroySleepHistory_0058B670(CRigidBodyPhysics* self)
{
    CPointMassPhysics_Sleep_0058B4F0(self);
    void* history = self->contacts;
    if (history != nullptr) {
        NullStub_004E1150();  // empty destructor
        Mem_Free_00580EF0(history);
    }
    self->contacts = nullptr;
}

// Energy of the turning and, to a quarter, of the linear motion.
// @fn 0x0058B6A0 st0(ecx)
extern "C" float CRigidBodyPhysics_GetEnergy_0058B6A0(CRigidBodyPhysics* self)
{
    float turning = Vec3_Dot_0060D8E0(&self->angularMomentum, &self->angularVelocity);
    double linear = CPointMassPhysics_GetMotionEnergy_0058B410(self) * 0.25;
    return (float)(self->invMass * 0.75 * g_AngularEnergyFactor_006CDA88 * turning + linear);
}

// Only bodies that bounce well keep their velocity.
// @fn 0x0058B6F0 void(ecx)
extern "C" void CRigidBodyPhysics_SaveVelocity_0058B6F0(CRigidBodyPhysics* self)
{
    if (TypeOf(self)->bounce > 0.5f) {
        for (int i = 0; i < 4; i++) {
            self->savedVelocity[i] = self->velocity[i];
        }
    }
}

// @fn 0x0058B720 void(ecx)
extern "C" void CRigidBodyPhysics_RestoreVelocity_0058B720(CRigidBodyPhysics* self)
{
    if (TypeOf(self)->bounce > 0.5f) {
        for (int i = 0; i < 4; i++) {
            self->velocity[i] = self->savedVelocity[i];
        }
    }
}

// As CPointMassPhysics_CalcSleepTime, and damps the turning the more the calmer the body is.
// @fn 0x0058B7D0 void(ecx)
extern "C" void CRigidBodyPhysics_UpdateSleepDamping_0058B7D0(CRigidBodyPhysics* self)
{
    float energy = CallThis<float>(VFUNC(self, VT_GET_ENERGY), self);
    if (g_RigidSleepEnergy_006CDA80 >= energy) {
        float calm = (float)(1.0 - (double)energy / g_RigidSleepEnergy_006CDA80);
        float calmSq = calm * calm;
        self->sleepTime = calmSq * g_MaxSleepTime_006CDA6C;
        self->angularDamping = calmSq * g_MaxSleepAngularDamping_006CDA84;
    }
}

// @fn 0x0058B830 eax(ecx)
extern "C" int32_t CRigidBodyPhysics_HasComeToRest_0058B830(CRigidBodyPhysics* self)
{
    if (self->contacts == nullptr) {
        CallThis<void>(VFUNC(self, VT_WAKE), self);  // creates the history
    }
    return SleepHistory_t_IsAtRest_00590690((SleepHistory_t*)self->contacts);
}

// Slows a character standing on the ground by the friction of its feet, as if on level ground.
// @fn 0x0058B860 void(ecx)
extern "C" void CCharacterPhysics_ApplyFeetFriction_0058B860(CCharacterPhysics* self)
{
    // feetFrictionEnabled (?): the constructor sets it to 1.
    if (self->feetFrictionEnabled != 0 && self->feetFriction > 0.0f) {
        Vec4 contactPoint = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec4 normal = {0.0f, 1.0f, 0.0f, 0.0f};
        CallThis<void>(VFUNC(self, VT_APPLY_FRICTION), self, &contactPoint, &normal, 1, self->feetFriction);
    }
}

// Slows the sideways movement of a character in the air.
// @fn 0x0058B8D0 void(ecx)
extern "C" void CCharacterPhysics_DampHorizontalVelocity_0058B8D0(CCharacterPhysics* self)
{
    if (self->hasGroundContact == 0) {
        Vec4 velocity;
        velocity.x = g_CharacterSpeedDamping_006CDAD0 * self->velocity[0];
        velocity.y = self->velocity[1];
        velocity.z = g_CharacterSpeedDamping_006CDAD0 * self->velocity[2];
        velocity.w = 0.0f;
        CPointMassPhysics_SetVelocity_0058B470(self, &velocity);
    }
}

// Moves on to the next entry of the hit history and clears it. The character has ground contact
// while any of the last entries is a hit.
// @fn 0x0058B960 void(ecx)
extern "C" void CCharacterPhysics_UpdateHitHistory_0058B960(CCharacterPhysics* self)
{
    self->hitIndex = (uint8_t)((self->hitIndex + 1) % HIT_HISTORY_SIZE);
    self->hitHistory[self->hitIndex] = 0;
    self->hasGroundContact = 0;
    for (int i = 0; i < HIT_HISTORY_SIZE; i++) {
        if (self->hitHistory[i] != 0) {
            self->hasGroundContact = 1;
            return;
        }
    }
    self->stepHeight = 0.0f;
}

// A swing door goes to sleep when its angle averages below 0.1 over ten samples.
// The angle is summed with its sign, so a door open the other way counts as at rest too.
// @fn 0x0058BA20 eax(ecx)
extern "C" int32_t CDoorPhysics_HasComeToRest_0058BA20(CDoorPhysics* self)
{
    if (((CDoorPhysTypeData*)self->typeData)->swingDoor == 0) {
        return 0;
    }
    self->sampleCount++;
    self->energySum = self->angle + self->energySum;
    if (self->sampleCount != REST_SAMPLE_COUNT) {
        return 0;
    }
    self->energySum = (float)(self->energySum / 10.0);
    if (self->energySum < 0.1f) {
        CallThis<void>(VFUNC(self, VT_SLEEP), self);
        return 1;
    }
    self->sampleCount = 0;
    self->energySum = 0.0f;
    return 0;
}

// A hanging object goes to sleep when it has turned slowly enough over ten samples.
// @fn 0x0058BA90 eax(ecx)
extern "C" int32_t CHangingPhysics_HasComeToRest_0058BA90(CHangingPhysics* self)
{
    float angularSpeedSq = Vec3_LengthSquared_0060DA30(&self->angularVelocity);
    self->sampleCount++;
    self->energySum = self->energySum + angularSpeedSq;
    if (self->sampleCount != REST_SAMPLE_COUNT) {
        return 0;
    }
    // Unlike the door's, this average is not stored back in energySum.
    float average = (float)(self->energySum / 10.0);
    if (g_HangingRestSpeedSq_006CDAD4 > average) {
        CallThis<void>(VFUNC(self, VT_SLEEP), self);
        return 1;
    }
    self->sampleCount = 0;
    self->energySum = 0.0f;
    return 0;
}

// No collisions in the last two seconds?
// @fn 0x0058BB10 al(ecx)
extern "C" bool CRigidBodyPhysics_HasNoRecentCollisions_0058BB10(CRigidBodyPhysics* self)
{
    float since = (float)(GameTimeSeconds() - 2.0);
    return SleepHistory_t_CountSince_0058FEF0((SleepHistory_t*)self->contacts, since) <= 0;
}

// Sets up the body of an entity at the entity's position, awake if its type data says so.
// @fn 0x0058BB60 eax(ecx,s0)
extern "C" void* CPointMassPhysics_Ctor_0058BB60(CPointMassPhysics* self, CEntity* entity)
{
    self->entity = entity;
    self->vtable = (void**)vt_CPointMassPhysics_00668834;
    for (int i = 0; i < 4; i++) {
        self->position[i] = 0.0f;
    }
    self->typeData = ((CTypeData*)entity->typeData)->physicsTypeData;
    for (int i = 0; i < 4; i++) {
        self->velocity[i] = 0.0f;
    }
    self->isAwake = 0;
    self->energySum = 0.0f;
    self->sampleCount = 0;
    self->sleepTimer = 0.0f;
    self->sleepTime = 0.0f;
    self->isCollidable = (entity->classFlags & 3) != 3;
    for (int i = 0; i < 4; i++) {
        self->savedVelocity[i] = 0.0f;
    }

    self->entityMatrix = &((Clump_t*)entity->clump)->rootFrame->local;
    for (int i = 0; i < 4; i++) {
        self->position[i] = self->entityMatrix->m[3][i];
    }
    if (TypeOf(self)->turnedOn != 0) {
        CPointMassPhysics_Wake_0058B510(self);
    }
    CPointMassPhysics_CalcInvMass_0058B400(self);
    return self;
}

// @fn 0x0058BC10 void(ecx)
extern "C" void CPointMassPhysics_ApplyLinearDrag_0058BC10(CPointMassPhysics* self)
{
    CPhysicsTypeData* type = TypeOf(self);
    if (type->immovable == 0 && type->airResistance > 0.0f) {
        Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&velocity, self->velocity, (float)(1.0 - type->airResistance));
        CPointMassPhysics_SetVelocity_0058B470(self, &velocity);
    }
}

// @fn 0x0058BC80 void(ecx,s0)
extern "C" void CPointMassPhysics_ApplyImpulse_0058BC80(CPointMassPhysics* self, const Vec4* impulse)
{
    if (TypeOf(self)->immovable == 0 && self->isAwake != 0) {
        Vec4 change = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&change, impulse, self->invMass);
        Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&velocity, self->velocity, &change);
        CPointMassPhysics_SetVelocity_0058B470(self, &velocity);
    }
}

// Is the speed below a limit that grows with the length of the frame?
// @fn 0x0058BD00 al(ecx)
extern "C" bool CPointMassPhysics_IsNearlyStill_0058BD00(CPointMassPhysics* self)
{
    float limit = (float)(FrameTime() * 25.0);
    float speedSq = Vec3_LengthSquared_0060DA30(self->velocity);
    return (double)g_StillSpeedFactor_006CDA74 * limit * limit > speedSq;
}

// @fn 0x0058BD70 void(ecx,s0)
extern "C" void CPointMassPhysics_MoveByVelocity_0058BD70(CPointMassPhysics* self, float seconds)
{
    Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&step, self->velocity, seconds);
    float* position = self->entityMatrix->m[3];
    Vec3_Add_0060D800(position, position, &step);
}

// Moves an awake body by its velocity for one frame.
// @fn 0x0058BDC0 void(ecx)
extern "C" void CPointMassPhysics_IntegratePosition_0058BDC0(CPointMassPhysics* self)
{
    if (self->isAwake != 0) {
        Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&step, self->velocity, FrameTime());
        float* position = self->entityMatrix->m[3];
        Vec3_Add_0060D800(position, position, &step);
    }
}

// @fn 0x0058C720 void(ecx)
extern "C" void CRigidBodyPhysics_Dtor_0058C720(CRigidBodyPhysics* self)
{
    self->vtable = (void**)vt_CRigidBodyPhysics_00668894;
    if (self->savedMatrix != nullptr) {
        Mem_Free_00580EF0(self->savedMatrix);
    }
    if (self->inverseWorldMatrix != nullptr) {
        Mem_Free_00580EF0(self->inverseWorldMatrix);
    }
    if (self->inverseInertia != nullptr) {
        Mem_Free_00580EF0(self->inverseInertia);
    }
    void* history = self->contacts;
    if (history != nullptr) {
        NullStub_004E1150();  // empty destructor
        Mem_Free_00580EF0(history);
    }
    self->vtable = (void**)vt_CPointMassPhysics_00668834;
}

// Air resistance on the movement, spin resistance on the turning.
// @fn 0x0058C780 void(ecx)
extern "C" void CRigidBodyPhysics_ApplyDrag_0058C780(CRigidBodyPhysics* self)
{
    CPointMassPhysics_ApplyLinearDrag_0058BC10(self);
    CPhysicsTypeData* type = TypeOf(self);
    if (type->spinResistance > 0.0f) {
        Vec3_Scale_0060D860(&self->angularMomentum, &self->angularMomentum, (float)(1.0 - type->spinResistance));
        Vec3_RotateBy_00580390(&self->angularVelocity, &self->angularMomentum, self->inverseInertia);
    }
}

// Turns the body by an impulse at a point, both in local space. Unless the point is already
// relative to the centre of mass it is made so, in the caller's vector.
// @fn 0x0058C7D0 void(ecx,s0,s1,s2)
extern "C" void CRigidBodyPhysics_ApplyAngularImpulse_0058C7D0(CRigidBodyPhysics* self, const Vec4* impulse,
                                                               Vec4* point, int32_t fromCentreOfMass)
{
    CPhysicsTypeData* type = TypeOf(self);
    if (type->immovable != 0) {
        return;
    }
    if (fromCentreOfMass == 0) {
        Vec3_Sub_0060D830(point, point, &type->centreOfMass);
    }
    Vec4 change = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&change, impulse, point);
    Vec3_Sub_0060D830(&self->angularMomentum, &self->angularMomentum, &change);
    Vec3_RotateBy_00580390(&self->angularVelocity, &self->angularMomentum, self->inverseInertia);
}

// Velocity that the turning gives a local point, in local space.
// @fn 0x0058C920 void(ecx,s0,s1,s2)
extern "C" void CRigidBodyPhysics_GetLocalRotationalVelocity_0058C920(CRigidBodyPhysics* self, const Vec4* point,
                                                                      Vec4* out, int32_t fromCentreOfMass)
{
    if (fromCentreOfMass == 0) {
        Vec4 lever = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&lever, point, &TypeOf(self)->centreOfMass);
        Vec3_Cross_0060D910(out, &self->angularVelocity, &lever);
    } else {
        Vec3_Cross_0060D910(out, &self->angularVelocity, point);
    }
}

// The same in world space.
// @fn 0x0058C9A0 void(ecx,s0,s1,s2)
extern "C" void CRigidBodyPhysics_GetRotationalVelocity_0058C9A0(CRigidBodyPhysics* self, const Vec4* point, Vec4* out,
                                                                 int32_t fromCentreOfMass)
{
    Vec4 local = {0.0f, 0.0f, 0.0f, 0.0f};
    CRigidBodyPhysics_GetLocalRotationalVelocity_0058C920(self, point, &local, fromCentreOfMass);
    Vec3_RotateBy_00580390(out, &local, self->entityMatrix);
}

// Neither turning nor moving by more than a limit that grows with the length of the frame?
// @fn 0x0058CA00 al(ecx)
extern "C" bool CRigidBodyPhysics_IsNearlyStill_0058CA00(CRigidBodyPhysics* self)
{
    float limit = (float)(FrameTime() * 25.0);
    float angularSpeedSq = Vec3_LengthSquared_0060DA30(&self->angularVelocity);
    return (double)g_StillAngularSpeedFactor_006CDA8C * limit * limit > angularSpeedSq
        && CPointMassPhysics_IsNearlyStill_0058BD00(self);
}

// World velocity of a local point of the body, from its movement and its turning.
// @fn 0x0058CA80 void(ecx,s0,s1,s2)
extern "C" void CRigidBodyPhysics_GetPointVelocity_0058CA80(CRigidBodyPhysics* self, const Vec4* point, Vec4* out,
                                                            int32_t fromCentreOfMass)
{
    Vec4 rotational = {0.0f, 0.0f, 0.0f, 0.0f};
    CRigidBodyPhysics_GetRotationalVelocity_0058C9A0(self, point, &rotational, fromCentreOfMass);
    Vec4 total = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&total, self->velocity, &rotational);
    *out = total;
}

// The same for a point given along the world's axes. The last argument is not used.
// @fn 0x0058CB00 void(ecx,s0,s1,s2)
extern "C" void CRigidBodyPhysics_GetWorldPointVelocity_0058CB00(CRigidBodyPhysics* self, const Vec4* point, Vec4* out,
                                                                 word_t /*unused*/)
{
    Vec4 local = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&local, point, self->inverseWorldMatrix);
    CRigidBodyPhysics_GetPointVelocity_0058CA80(self, &local, out, 0);
}

// Sets the angular velocity and the angular momentum that belongs to it.
// @fn 0x0058CB50 void(ecx,s0)
extern "C" void CRigidBodyPhysics_SetAngularVelocity_0058CB50(CRigidBodyPhysics* self, const Vec4* angularVelocity)
{
    Matrix* inertia = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (inertia != nullptr) {
        *inertia = Matrix{};
        inertia->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(inertia);
    Matrix_Invert_0057F450(inertia, self->inverseInertia, false);
    Vec3_RotateBy_00580390(&self->angularMomentum, angularVelocity, inertia);
    self->angularVelocity.x = angularVelocity->x;
    self->angularVelocity.y = angularVelocity->y;
    self->angularVelocity.z = angularVelocity->z;
    AT(float, self, 0x94) = angularVelocity->w;
    if (inertia != nullptr) {
        Mem_Free_00580EF0(inertia);
    }
}
