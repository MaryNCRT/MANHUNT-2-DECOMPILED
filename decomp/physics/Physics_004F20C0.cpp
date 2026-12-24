// Physics bodies in contact and in motion: how point masses and characters answer collisions with
// the world and with other entities, friction, inertia and integration of rigid and hanging bodies.
// Also the ini fields shared by every kind of physics type data.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CHangingPhysics.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CRigidBodyPhysics.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/CollisionSample_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/SleepHistory_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAI_SoundManager_t.h"

enum {
    PHYSICS_BOX = 1,  // 1 and 4 share the inertia of a box (?)
    PHYSICS_CHARACTER = 3,
    PHYSICS_DOOR = 4,
    PHYSICS_HANGING = 5,

    HIT_ENTITY = 8,                   // ColResult_t::hitKind
    ENTITY_ACTS_AS_WORLD = 0x1000,    // CEntity::flags: collided with like a piece of the world
    CLASS_PLAYER = 0x20F,             // CEntity::classFlags

    AI_SOUND_SCRAPE_LOUD = 0x19,
    AI_SOUND_SCRAPE_QUIET = 0x1B,
    MAX_SCRAPE_VOLUME = 40,

    HISTORY_SIZE = 50,  // the ring is filled from the last entry down to the first

    // Byte offsets in the vtable of CPointMassPhysics and the classes derived from it.
    VT_RESOLVE_WORLD_COLLISION = 0x30,
    VT_RESOLVE_ENTITY_COLLISION = 0x34,
    VT_APPLY_LOCAL_IMPULSE_AT = 0x50,  // impulse and point in local space
    VT_APPLY_IMPULSE_AT = 0x54,        // along the world's axes
};

struct CollisionEntry {
    CollisionSample_t sample;
    uint8_t used;
    uint8_t pad[3];
};
MH2_SIZE(CollisionEntry, 0x20);

extern "C" {
extern float g_FrameTime_006ECE68;  // seconds
extern int32_t g_FrameCounter_00697ED4;
extern float g_StillSpeedFactor_006CDA78;
extern float g_StepUpTime_006CDAA8;
extern Vec4 g_AxisY_006B3228;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern int16_t g_MaterialTypes_0077E918[];  // material id to material type
extern CPlayer* g_Player_00789490;
extern uint8_t g_AiSoundManager_006E4B28[];

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(const String_t* self, const char* other);

// @abi 0x0053B8F0 void(ecx,s0)
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
// @abi 0x0053B490 eax(ecx,s0,s1,s2)
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x004E0340 eax(s0)
int32_t ParsePhysicsClass_004E0340(String_t* name);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x0057EF20 void(ecx,s0)
void Matrix_Orthonormalise_0057EF20(Matrix* self, const Matrix* source);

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
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x00430900 eax(s0,s1,s2)
void* VectorScale_00430900(void* out, const void* a, float scale);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x00489140 st0(s0,s1)
float FloatMin_00489140(float a, float b);
// @abi 0x0041A2E0 eax(s0)
int32_t FloorToInt_0041A2E0(float x);

// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004DEBD0 ax(ecx)
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);
// @abi 0x005BC800 eax(ecx)
const char* MaterialType_t_GetName_005BC800(MaterialType_t* self);

// @abi 0x004C5570 void(s0,s1,s2,s3,s4,s5,s6)
void cDMAudio_ReportCollision_004C5570(const void* point, CEntity* entity, CEntity* other, int32_t material,
                                       int32_t otherMaterial, float impulse, float unknown);
// @abi 0x004C5840 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayEnvSoundFromEntity_004C5840(CEntity* entity, int32_t bank, const char* sample, int32_t volume,
                                                 int32_t radius);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CEntity* source, int32_t tag,
                                              int32_t updatePlayerVolume);

// @abi 0x0058B470 void(ecx,s0)
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);
// @abi 0x0058BC80 void(ecx,s0)
void CPointMassPhysics_ApplyImpulse_0058BC80(CPointMassPhysics* self, const Vec4* impulse);
// @abi 0x0058BDC0 void(ecx)
void CPointMassPhysics_IntegratePosition_0058BDC0(CPointMassPhysics* self);
// @abi 0x0058CB00 void(ecx,s0,s1,s2)
void CRigidBodyPhysics_GetWorldPointVelocity_0058CB00(CRigidBodyPhysics* self, const Vec4* point, Vec4* out,
                                                      word_t unused);
// @abi 0x0058FD80 eax(ecx)
int32_t SleepHistory_t_CountSamples_0058FD80(SleepHistory_t* self);
}

static CPhysicsTypeData* TypeOf(const CPointMassPhysics* self) { return (CPhysicsTypeData*)self->typeData; }
static CEntity* EntityOf(const CPointMassPhysics* self) { return (CEntity*)self->entity; }
static CTypeData* EntityTypeOf(const CEntity* entity) { return (CTypeData*)entity->typeData; }
static Frame_t* RootFrameOf(const CEntity* entity) { return ((Clump_t*)entity->clump)->rootFrame; }

static Vec4 LoadVec4(const void* source) { return *(const Vec4*)source; }

// Length of this frame in seconds, never zero.
static float FrameTime()
{
    float seconds = g_FrameTime_006ECE68;
    return seconds > 0.0f ? seconds : 0.0001f;
}

// The original builds the entity's name for a message that is no longer there, then goes on with
// the null pointer all the same.
static void ReportMissingPhysics(CEntity* entity)
{
    String_t name;
    String_t_String_t_005FDE20(&name, (String_t*)&entity->name);
    String_t_Dtor_005FDB40(&name);
}

static bool ReadCommonField(CPhysicsTypeData* self, const String_t* label, String_t* value)
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;
    if (String_t_Equals_005FDA80(label, "CLASS")) {
        CIniFileHandler_ReadString_0053B8F0(ini, value);
        ParsePhysicsClass_004E0340(value);  // the result is not used
    } else if (String_t_Equals_005FDA80(label, "DIMENSIONS")) {
        CIniFileHandler_ReadVec3_0053B490(ini, &self->dimensions.x, &self->dimensions.y, &self->dimensions.z);
    } else if (String_t_Equals_005FDA80(label, "CENTRE_OF_MASS")) {
        CIniFileHandler_ReadVec3_0053B490(ini, &self->centreOfMass.x, &self->centreOfMass.y, &self->centreOfMass.z);
    } else if (String_t_Equals_005FDA80(label, "MASS")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->mass);
    } else if (String_t_Equals_005FDA80(label, "FRICTION_TYPE")) {
        CIniFileHandler_ReadString_0053B8F0(ini, value);
        if (String_t_Equals_005FDA80(value, "SIMPLE_FRICTION")) {
            self->frictionType = 0;
        } else if (String_t_Equals_005FDA80(value, "PROPER_FRICTION")) {
            self->frictionType = 1;
        }
    } else if (String_t_Equals_005FDA80(label, "FRICTION")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->friction);
    } else if (String_t_Equals_005FDA80(label, "AIR_RESISTANCE")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->airResistance);
    } else if (String_t_Equals_005FDA80(label, "SPIN_RESISTANCE")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->spinResistance);
    } else if (String_t_Equals_005FDA80(label, "BOUNCE")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->bounce);
    } else if (String_t_Equals_005FDA80(label, "MAX_SPEED")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->maxSpeed);
    } else if (String_t_Equals_005FDA80(label, "TURNED_ON")) {
        self->turnedOn = 1;
    } else if (String_t_Equals_005FDA80(label, "NO_GRAVITY")) {
        self->noGravity = 1;
    } else if (String_t_Equals_005FDA80(label, "IMMOVABLE")) {
        self->immovable = 1;
    } else {
        // The original passes the whole string object by value, so its second word goes along unused.
        char message[80];
        sprintf(message, "Unrecognised type data .ini label : %s \n", label->text, AT(int32_t, &label->length, 0));
        return false;
    }
    return true;
}

// Reads the value of one ini label that every kind of physics type data has. False for an unknown label.
// @fn 0x004F20C0 al(ecx,s0)
extern "C" bool CPhysicsTypeData_ParseField_004F20C0(CPhysicsTypeData* self, const String_t* label)
{
    String_t value;
    String_t_String_t_005FDA60(&value);
    bool known = ReadCommonField(self, label, &value);
    String_t_Dtor_005FDB40(&value);
    return known;
}

// Answers a hit on another entity. Rigid bodies are left to handle it themselves, seen from their
// side; otherwise both bodies get opposite impulses along the contact normal. Returns whether the
// collision was dealt with.
// @fn 0x0058C090 eax(ecx,s0,s1)
extern "C" int32_t CPointMassPhysics_ResolveEntityCollision_0058C090(CPointMassPhysics* self, ColResult_t* result,
                                                                     int32_t /*contactCount*/)
{
    CEntity* other = result->hitKind == HIT_ENTITY ? result->entity : nullptr;
    CEntity_SetDynamic_004E60D0(other);  // not checked for null, as in the original
    AT(int32_t, other->collisionObject, 0x28) = 0;
    CEntity_SetDynamic_004E60D0(EntityOf(self));
    AT(int32_t, EntityOf(self)->collisionObject, 0x28) = 0;

    if ((other->flags & ENTITY_ACTS_AS_WORLD) != 0) {
        CallThis<int32_t>(VFUNC(self, VT_RESOLVE_WORLD_COLLISION), self, result, 1);
        return 1;
    }

    CPhysicsTypeData* otherType = EntityTypeOf(other)->physicsTypeData;
    if (otherType == nullptr) {
        ReportMissingPhysics(other);
    }
    int32_t otherClass = otherType->physicsClass;
    if (otherClass == 1 || otherClass == 2 || otherClass == 4 || otherClass == 5) {
        ColResult_t mirrored;
        ColResult_t_Constructor_004DEB10(&mirrored);
        AT(Vec4, &mirrored.point, 0) = LoadVec4(&result->point);
        Vec4 opposite = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&opposite, &result->normal);
        AT(Vec4, &mirrored.normal, 0) = opposite;
        mirrored.entity = EntityOf(self);
        mirrored.hitKind = HIT_ENTITY;
        mirrored.noResponse = 0;
        void* otherBody = other->physics;
        return CallThis<int32_t>(VFUNC(otherBody, VT_RESOLVE_ENTITY_COLLISION), otherBody, &mirrored, 1);
    }

    Vec4 relativeVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 point = LoadVec4(&result->point);
    Vec4 impulse = LoadVec4(&result->normal);
    CPointMassPhysics* otherPhysics = (CPointMassPhysics*)other->physics;
    if (otherPhysics == nullptr) {
        ReportMissingPhysics(other);
    }
    Vec3_Sub_0060D830(&relativeVelocity, self->velocity, otherPhysics->velocity);
    float separatingSpeed = Vec3_Dot_0060D8E0(&relativeVelocity, &impulse);
    if (separatingSpeed > 0.0f) {
        CallThis<int32_t>(VFUNC(self, VT_RESOLVE_WORLD_COLLISION), self, result, 1);
        return 1;
    }

    double bounce = ((double)TypeOf(otherPhysics)->bounce + TypeOf(self)->bounce) * 0.5;
    float speedChange = (float)-((bounce + 1.0) * separatingSpeed);
    float totalInvMass = (float)((double)otherPhysics->invMass + self->invMass);
    float strength = (float)((double)speedChange / totalInvMass);
    if (self->maxEntityImpulse < strength) {
        self->maxEntityImpulse = strength;
    }
    if (otherPhysics->maxEntityImpulse < strength) {
        otherPhysics->maxEntityImpulse = strength;
    }
    Vec3_Scale_0060D860(&impulse, &impulse, strength);
    CPointMassPhysics_ApplyImpulse_0058BC80(self, &impulse);
    Vec3_Scale_0060D860(&impulse, &impulse, -1.0f);
    CPointMassPhysics_ApplyImpulse_0058BC80(otherPhysics, &impulse);

    CEntity* entity = EntityOf(self);
    if (TypeOf(self)->physicsClass != PHYSICS_CHARACTER && entity->blockedCount == 0) {
        int32_t material = (uint16_t)EntityTypeOf(entity)->material;
        int32_t otherMaterial = ColResult_t_GetMaterial_004DEBD0(result);
        cDMAudio_ReportCollision_004C5570(&point, EntityOf(self), other, material, otherMaterial, strength, 0.0f);
    }
    return 1;
}

// Answers a hit on the world, or on an entity treated like it: an impulse along the contact normal,
// shared between the contacts. Returns 0 when no impulse was needed.
// @fn 0x0058C3A0 eax(ecx,s0,s1)
extern "C" int32_t CPointMassPhysics_ResolveWorldCollision_0058C3A0(CPointMassPhysics* self, ColResult_t* result,
                                                                    int32_t contactCount)
{
    if (contactCount == -1 && TypeOf(self)->physicsClass == PHYSICS_CHARACTER) {
        contactCount = 1;
    }
    Vec4 normal = LoadVec4(&result->normal);
    float speed = Vec3_Dot_0060D8E0(self->velocity, &normal);
    float stillLimit = (float)(FrameTime() * 25.0);

    bool nearlyStill = false;
    bool isCharacter = TypeOf(self)->physicsClass == PHYSICS_CHARACTER;
    if (!isCharacter) {
        float speedSq = Vec3_LengthSquared_0060DA30(self->velocity);
        nearlyStill = (double)g_StillSpeedFactor_006CDA78 * stillLimit * stillLimit > speedSq;
        if (speed > 0.1f) {
            // Moving away along the normal: the contact must be on the other side.
            Vec4 opposite = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Negate_0060D8C0(&opposite, &normal);
            normal = opposite;
            speed = -speed;
        }
    }
    if (nearlyStill) {
        speed = (float)(speed * -1.0);
    } else {
        speed = (float)-((TypeOf(self)->bounce + 1.0) * speed);
    }

    CPhysicsTypeData* type = TypeOf(self);
    float strength = (float)((double)type->mass * speed);
    if (!nearlyStill && !isCharacter) {
        strength = (float)((double)strength / contactCount);
    }
    if (strength < 0.0f) {
        if (nearlyStill) {
            return 0;
        }
        strength = isCharacter ? type->mass : (float)(strength * -1.0);
    }
    if (strength == 0.0f) {
        if (!isCharacter) {
            return 0;
        }
        strength = type->mass;
    }
    if (self->maxWorldImpulse < strength) {
        self->maxWorldImpulse = strength;
    }

    Vec4 impulse = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&impulse, &normal, strength);
    CPointMassPhysics_ApplyImpulse_0058BC80(self, &impulse);

    CEntity* entity = EntityOf(self);
    if (TypeOf(self)->physicsClass != PHYSICS_CHARACTER && entity->blockedCount == 0) {
        CEntity* other = result->hitKind == HIT_ENTITY ? result->entity : nullptr;
        int32_t material = (uint16_t)EntityTypeOf(entity)->material;
        int32_t otherMaterial = ColResult_t_GetMaterial_004DEBD0(result);
        cDMAudio_ReportCollision_004C5570(result, EntityOf(self), other, material, otherMaterial, strength, 0.0f);
    }
    return 1;
}

// Slows the sliding of a contact point along the surface. Simple friction pushes against the sliding
// velocity in proportion to it; proper friction works out the impulse for that point of the body,
// up to a limit. A negative `friction` means the type's own. Fast sliding makes a scraping sound that the hunters can hear.
// @fn 0x0058CC00 void(ecx,s0,s1,s2,s3)
extern "C" void CRigidBodyPhysics_ApplyFriction_0058CC00(CRigidBodyPhysics* self, const Vec4* point, const Vec4* normal,
                                                         uint32_t contactCount, float friction)
{
    if (self->isAwake == 0) {
        return;
    }
    Vec4 pointVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 impulse = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 lever = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&lever, point, self->entityMatrix->m[3]);
    CRigidBodyPhysics_GetWorldPointVelocity_0058CB00(self, &lever, &pointVelocity, 0);

    // Against the part of the velocity that lies in the surface.
    float normalSpeed = Vec3_Dot_0060D8E0(&pointVelocity, normal);
    Vec4 normalVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&normalVelocity, normal, normalSpeed);
    Vec3_Sub_0060D830(&impulse, &pointVelocity, &normalVelocity);
    Vec3_Scale_0060D860(&impulse, &impulse, -1.0f);

    CPhysicsTypeData* type = TypeOf(self);
    float coefficient = friction >= 0.0f ? friction : type->friction;
    float maxStrength = (float)((double)coefficient * type->mass);
    maxStrength = (float)((double)FrameTime() * maxStrength);
    if (!(maxStrength > 0.0f)) {
        return;
    }

    if (type->frictionType == 0) {
        float share = (float)(maxStrength / (double)contactCount);
        Vec3_Scale_0060D860(&impulse, &impulse, share);
        CallThis<void>(VFUNC(self, VT_APPLY_IMPULSE_AT), self, &impulse, &lever, 0);
        return;
    }

    Vec4 localImpulse = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 localLever = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 spin = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 turn = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 response = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&localImpulse, &impulse, self->inverseWorldMatrix);
    Vec3_RotateBy_00580390(&localLever, &lever, self->inverseWorldMatrix);
    Vec3_Sub_0060D830(&localLever, &localLever, &TypeOf(self)->centreOfMass);
    Vec3_Cross_0060D910(&turn, &localLever, &localImpulse);
    Vec3_RotateBy_00580390(&spin, &turn, self->inverseInertia);
    Vec3_Cross_0060D910(&response, &spin, &localLever);
    float angularPart = Vec3_Dot_0060D8E0(&response, &localImpulse);

    float strength = (float)(1.0 / ((double)self->invMass + angularPart));
    strength = (float)(strength / (double)contactCount);
    if (friction <= 0.0f && TypeOf(self)->friction > 50.0f) {
        float excess = (float)(TypeOf(self)->friction - 50.0);
        strength = (float)((double)FloatMin_00489140(excess, 5.0f) * strength);
    }
    if (maxStrength < strength) {
        strength = maxStrength;
    }
    Vec3_Scale_0060D860(&localImpulse, &localImpulse, strength);
    CallThis<void>(VFUNC(self, VT_APPLY_LOCAL_IMPULSE_AT), self, &localImpulse, &localLever, 0);

    // `impulse` still holds the sliding velocity, reversed. At most one sound every other frame.
    if (!(Vec3_Length_0060DA40(&impulse) > 3.0f)) {
        return;
    }
    int32_t& lastScrapeFrame = AT(int32_t, self, 0x6C);
    if (g_FrameCounter_00697ED4 <= lastScrapeFrame + 1) {
        return;
    }
    lastScrapeFrame = g_FrameCounter_00697ED4;
    int16_t* materialType = &g_MaterialTypes_0077E918[EntityTypeOf(EntityOf(self))->material];
    int32_t volume = FloorToInt_0041A2E0((float)(Vec3_Length_0060DA40(&impulse) * 40.0 / 6.0));
    if (volume > MAX_SCRAPE_VOLUME) {
        volume = MAX_SCRAPE_VOLUME;
    }
    const char* materialName = MaterialType_t_GetName_005BC800((MaterialType_t*)materialType);
    cDMAudio_PlayEnvSoundFromEntity_004C5840(EntityOf(self), 4, materialName, volume, -1);
    int32_t aiSound = volume > 30 ? AI_SOUND_SCRAPE_LOUD : AI_SOUND_SCRAPE_QUIET;
    cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, aiSound, (CEntity*)g_Player_00789490, 1, 1);
}

// Works out the inverse inertia of the body from its mass and size: a box, a box hanging off its
// centre, or a sphere.
// @fn 0x0058D060 void(ecx)
extern "C" void CRigidBodyPhysics_ComputeInertia_0058D060(CRigidBodyPhysics* self)
{
    Vec3 size = AT(Vec3, EntityOf(self)->typeData, 0x40);
    float mass = TypeOf(self)->mass;

    Matrix* inertia = (Matrix*)Mem_Alloc_00580ED0(0x40);
    if (inertia != nullptr) {
        *inertia = Matrix{};
        inertia->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(inertia);
    Matrix_SetIdentity_0057E390(inertia);

    CPhysicsTypeData* type = TypeOf(self);
    double xx = (double)size.x * size.x;
    double yy = (double)size.y * size.y;
    double zz = (double)size.z * size.z;
    if (type->physicsClass == PHYSICS_BOX || type->physicsClass == PHYSICS_DOOR) {
        inertia->m[0][0] = (float)((yy + zz) * mass / 12.0);
        inertia->m[1][1] = (float)((xx + zz) * mass / 12.0);
        inertia->m[2][2] = (float)((xx + yy) * mass / 12.0);
    } else if (type->physicsClass == PHYSICS_HANGING) {
        Vec3 centre = type->centreOfMass;
        double cxx = (double)centre.x * centre.x;
        double cyy = (double)centre.y * centre.y;
        double czz = (double)centre.z * centre.z;
        inertia->m[0][0] = (float)((yy + zz) * mass / 12.0 + (cyy + czz) * mass);
        inertia->m[1][1] = (float)((xx + zz) * mass / 12.0 + (cxx + czz) * mass);
        inertia->m[2][2] = (float)((xx + yy) * mass / 12.0 + (cxx + cyy) * mass);
    } else {
        // The original uses 4/3 where a solid sphere has 2/5.
        float radius = (float)(AT(Vec3, EntityOf(self)->typeData, 0x40).x * 0.5);
        float value = (float)(mass * (double)1.3333334f * radius * radius);
        inertia->m[2][2] = value;
        inertia->m[1][1] = value;
        inertia->m[0][0] = value;
    }
    Matrix_Invert_0057F450(self->inverseInertia, inertia, true);
    Mem_Free_00580EF0(inertia);
}

// Moves and turns an awake body for one frame by the force and torque gathered, then clears them.
// @fn 0x0058D240 void(ecx)
extern "C" void CRigidBodyPhysics_Integrate_0058D240(CRigidBodyPhysics* self)
{
    if (self->isAwake == 0) {
        return;
    }
    Vec4 velocityChange = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&velocityChange, &self->force, self->invMass);
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&velocity, self->velocity, &velocityChange);
    CPointMassPhysics_SetVelocity_0058B470(self, &velocity);
    Vec3_Sub_0060D830(&self->angularMomentum, &self->angularMomentum, &self->torque);

    float seconds = FrameTime();
    CPointMassPhysics_IntegratePosition_0058BDC0(self);
    Vec3_RotateBy_00580390(&self->angularVelocity, &self->angularMomentum, self->inverseInertia);

    // The small rotation as a matrix, multiplied into the axes and added to them.
    Vec4 angle = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&angle, &self->angularVelocity, seconds);
    Matrix turn = {{
        {0.0f, angle.z, -angle.y, 0.0f},
        {-angle.z, 0.0f, angle.x, 0.0f},
        {angle.y, -angle.x, 0.0f, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
    Matrix change = {};
    change.m[3][3] = 1.0f;
    Matrix_Multiply_00403418(&change, &turn, self->entityMatrix);
    Matrix* matrix = self->entityMatrix;
    for (int32_t axis = 0; axis < 3; axis++) {
        Vec3_Add_0060D800(matrix->m[axis], matrix->m[axis], change.m[axis]);
    }
    Matrix_Orthonormalise_0057EF20(self->entityMatrix, self->entityMatrix);
    Matrix_Invert_0057F450(self->inverseWorldMatrix, self->entityMatrix, false);

    AT(Vec4, &self->force, 0) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, &self->torque, 0) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
}

// Puts the character on the ground it touched: stops the fall, lifts it onto a step (smoothly when
// the step is higher than a centimetre), or lets it slide off a steep slope (returns 1 then).
// @fn 0x0058EA80 eax(ecx,s0)
extern "C" int32_t CCharacterPhysics_HandleGroundContact_0058EA80(CCharacterPhysics* self, ColResult_t* result)
{
    float groundHeight = result->point.y;
    self->hitHistory[self->hitIndex] = 1;

    float upward = Vec3_Dot_0060D8E0(&result->normal, &g_AxisY_006B3228);
    if (upward < -1.0f) {
        upward = -1.0f;
    } else if (upward > 1.0f) {
        upward = 1.0f;
    }
    float slopeDegrees = (float)(ACos_004226E0(upward) * 180.0 / (double)3.14159274f);

    // Standing on a moving body, the character takes over its vertical speed.
    Vec4 velocity = LoadVec4(self->velocity);
    bool onBody = result->hitKind == HIT_ENTITY && result->entity->physics != nullptr;
    float verticalSpeed = onBody ? ((CPointMassPhysics*)result->entity->physics)->velocity[1] : 0.0f;
    AT(Vec4, &self->groundNormal, 0) = LoadVec4(&result->normal);

    if (slopeDegrees > 55.0f && slopeDegrees < 85.0f
        && Vec3_Dot_0060D8E0(&result->normal, self->velocity) < 0.0f) {
        // Too steep to walk up: drop the part of the velocity that goes into the slope.
        Vec4 outward = {result->normal.x, 0.0f, result->normal.z, AT(float, &result->normal, 0xC)};
        if (Vec3_LengthSquared_0060DA30(&outward) > 0.0f) {
            Vec3Normalise_0041A840(&outward);
            float inwardSpeed = Vec3_Dot_0060D8E0(&outward, self->velocity);
            Vec4 scaled;
            void* inward = VectorScale_00430900(&scaled, &outward, inwardSpeed);
            Vec3_Sub_0060D830(&velocity, &velocity, inward);
            velocity.y = verticalSpeed;
            CPointMassPhysics_SetVelocity_0058B470(self, &velocity);
            return 1;
        }
    }

    velocity.y = verticalSpeed;
    CPointMassPhysics_SetVelocity_0058B470(self, &velocity);
    Matrix* matrix = self->entityMatrix;
    float step = (float)((double)groundHeight - matrix->m[3][1]);
    if (step >= 0.0f && (float)(self->targetHeight + (double)0.01f) < groundHeight && !onBody) {
        // A new step up: the slower the character, the longer it takes.
        self->targetHeight = groundHeight;
        self->stepHeight = step;
        AT(float, self, 0xB8) = 0.0f;
        float speed = Vec3_Length_0060DA40(self->velocity);
        self->stepTime = (float)(g_StepUpTime_006CDAA8 - g_StepUpTime_006CDAA8 / 10.0 * speed);
        if (self->stepTime < 0.001f) {
            self->stepTime = 0.001f;
        }
        if (self->stepHeight < 0.01f) {
            matrix->m[3][1] = self->targetHeight;
            self->stepHeight = 0.0f;
        }
        return 0;
    }

    if (onBody) {
        self->stepHeight = 0.0f;
        self->targetHeight = matrix->m[3][1];
    }
    bool playerInSpecialState = false;  // body animation states 0x13 to 0x15; meaning unknown (?)
    CPed* ped = (CPed*)self->entity;
    if (ped->classFlags == CLASS_PLAYER) {
        int32_t state = (int32_t)ped->m_pBodyAnim->currentState;
        playerInSpecialState = state >= 0x13 && state <= 0x15;
    }
    if (self->stepHeight == 0.0f || playerInSpecialState) {
        self->targetHeight = groundHeight;
        matrix->m[3][1] = groundHeight;
    }
    return 0;
}

// Pulls a hanging body along with the entity it hangs from, never more than two units away, and
// swings it by the opposite of the speed it gained. Then it moves like any rigid body.
// @fn 0x0058F4E0 void(ecx)
extern "C" void CHangingPhysics_Integrate_0058F4E0(CHangingPhysics* self)
{
    CEntity* anchor = (CEntity*)self->attachedEntity;
    if (anchor != nullptr) {
        // From the body to the point it hangs from.
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec4 oldVelocity = LoadVec4(self->velocity);
        Vec3_RotateBy_00580390(&offset, &self->attachOffset, &RootFrameOf(anchor)->local);
        Vec4 between = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&between, RootFrameOf(anchor)->local.m[3], RootFrameOf(EntityOf(self))->local.m[3]);
        Vec3_Add_0060D800(&offset, &offset, &between);

        if (Vec3_LengthSquared_0060DA30(&offset) > 4.0f) {
            float keep = (float)(2.0 / Vec3_Length_0060DA40(&offset));
            Vec4 excess = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&excess, &offset, (float)(1.0 - keep));
            float* position = self->entityMatrix->m[3];
            Vec3_Add_0060D800(position, position, &excess);
            Vec3_Scale_0060D860(&offset, &offset, keep);
        }

        // The velocity that covers the rest in one frame.
        Vec4 velocity = offset;
        Vec3_Scale_0060D860(&velocity, &velocity, (float)(1.0 / FrameTime()));
        CPointMassPhysics_SetVelocity_0058B470(self, &velocity);

        Vec4 change = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&change, self->velocity, &oldVelocity);
        Vec4 reaction = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&reaction, &change);
        Vec4 impulse = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&impulse, &reaction, (float)(1.0 / self->invMass));
        Vec4 point = LoadVec4(&TypeOf(self)->centreOfMass);
        Vec3_RotateBy_00580390(&point, &point, self->entityMatrix);
        CallThis<void>(VFUNC(self, VT_APPLY_IMPULSE_AT), self, &impulse, &point, 0);
    }
    CRigidBodyPhysics_Integrate_0058D240(self);
}

// The number of recorded collisions later than `since` (seconds), counted back from the newest.
// @fn 0x0058FEF0 eax(ecx,s0)
extern "C" int32_t SleepHistory_t_CountSince_0058FEF0(SleepHistory_t* self, float since)
{
    int32_t count = SleepHistory_t_CountSamples_0058FD80(self);
    const CollisionEntry* entries = &AT(const CollisionEntry, self, 4);
    int32_t age = 0;
    for (; age < count; age++) {
        int32_t index = self->head + 1 + age;
        if (index >= HISTORY_SIZE) {
            index %= HISTORY_SIZE;
        }
        // An unused entry gives null, which is not checked, as in the original.
        const CollisionSample_t* sample = entries[index].used != 0 ? &entries[index].sample : nullptr;
        if (!(sample->time > since)) {
            break;
        }
    }
    return age;
}
