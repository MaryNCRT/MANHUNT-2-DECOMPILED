// Physics bodies and their type data: the factories that make them, loading PhysicsTypeData from its
// ini file, and the forces, friction and rest tests of point masses, rigid bodies, characters, doors
// and hanging objects. Also two questions asked of the ring of recent collisions (SleepHistory_t).
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CCharacterPhysTypeData.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CDoorPhysTypeData.h"
#include "mh2/classes/CDoorPhysics.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CHangingPhysTypeData.h"
#include "mh2/classes/CHangingPhysics.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CRigidBodyPhysics.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/CollisionSample_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/MaterialManager_t.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SleepHistory_t.h"
#include "mh2/classes/String_t.h"

enum PhysicsClass {
    PC_POINT_MASS = 0,
    PC_RIGID_CUBOID = 1,
    PC_RIGID_SPHERE = 2,
    PC_CHARACTER = 3,
    PC_DOOR = 4,
    PC_HANGING = 5,
};

enum {
    HISTORY_SIZE = 50,  // the ring is filled from the last entry down to the first

    CLASS_ID_DOOR = 0x60001,
    CLASS_PLAYER = 0x20F,        // CEntity::classFlags
    PLAYER_FLAG_20 = 0x20,       // CPlayer::playerFlags; steps are climbed at once (?)
    FRICTION_SIMPLE = 0,         // CPhysicsTypeData::frictionType
    MAX_IMPACT_VOLUME = 15,
    IMPACT_SOUND_BANK = 4,

    // Byte offsets in the vtable of CPointMassPhysics and the classes derived from it.
    VT_GET_ENERGY = 0x14,
    VT_SLEEP = 0x38,
    VT_APPLY_WORLD_IMPULSE = 0x54,
};

// What a CollisionSample_t holds, with the flag that follows it in the ring.
struct CollisionEntry {
    CollisionSample_t sample;
    uint8_t used;
    uint8_t pad[3];
};
MH2_SIZE(CollisionEntry, 0x20);

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_FrameTime_006ECE68;  // seconds
extern float g_MaxFallVelocity_006CDA68;
extern float g_PointRestEnergy_006CDA5C;
extern int32_t g_PointRestSampleCount_006CDA60;
extern float g_HangingGravityFactor_006CDAAC;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern String_t g_PathBuffer_00758638;
extern uint8_t g_GlobalDataFolder_0075961C[];
extern uint8_t g_PhysicsTypeDataFileName_00759694[];
extern PtrList_t g_PhysicsTypeDataList_00757614;
extern MaterialManager_t g_MaterialTypes_0077E918;
extern uint8_t vt_CRigidBodyPhysics_00668894[];

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);

// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, uint8_t* other);
// @abi 0x005FE050 eax(ecx,s0)
void* String_t_AppendString_005FE050(String_t* self, uint8_t* other);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x005B6F40 eax(s0)
word_t ReturnArgument_005B6F40(word_t value);
// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);

// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x0053AF20 void(ecx)
void CIniFileHandler_Rewind_0053AF20(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x0053B8F0 void(ecx,s0)
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);

// @abi 0x00421D36 eax(s0)
CPhysicsTypeData* FindPhysicsTypeData_00421D36(const char* name);
// @abi 0x004F20C0 al(ecx,s0)
bool CPhysicsTypeData_ParseField_004F20C0(CPhysicsTypeData* self, String_t* key);
// @abi 0x004E0820 eax(ecx,s0)
void* CPhysicsTypeData_Constructor_004E0820(CPhysicsTypeData* self, word_t physicsClass);
// @abi 0x004F5730 eax(ecx,s0)
void* CCharacterPhysTypeData_Ctor_004F5730(CCharacterPhysTypeData* self, word_t physicsClass);
// @abi 0x004F5790 eax(ecx,s0)
void* CDoorPhysTypeData_Ctor_004F5790(CDoorPhysTypeData* self, word_t physicsClass);
// @abi 0x004F5800 eax(ecx,s0)
void* CHangingPhysTypeData_Ctor_004F5800(CHangingPhysTypeData* self, word_t physicsClass);

// The vector helpers work on x, y and z only.
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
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
Vec3* Vec3DivideScalar_0043DB80(void* self, float divisor);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(void* self, const void* v, const Matrix* matrix);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);

// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004E1DB0 eax(ecx)
word_t CEntity_GetClassId_004E1DB0(CEntity* self);
// @abi 0x0052C7F0 void(ecx)
void CDoor_PlayMoveSoundOnce_0052C7F0(CDoor* self);
// @abi 0x0052C770 void(ecx)
void CDoor_PlayOpenSound_0052C770(CDoor* self);
// @abi 0x005BC800 eax(ecx)
const char* MaterialType_t_GetName_005BC800(MaterialType_t* self);
// The audio object the original passes in ecx is never used.
// @abi 0x004C5840 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayEnvSoundFromEntity_004C5840(CEntity* entity, int32_t bank, const char* sample, int32_t volume,
                                                 int32_t radius);

// @abi 0x0058BB60 eax(ecx,s0)
void* CPointMassPhysics_Ctor_0058BB60(CPointMassPhysics* self, CEntity* entity);
// @abi 0x0058E730 eax(ecx,s0)
void* CCharacterPhysics_Ctor_0058E730(CCharacterPhysics* self, CEntity* entity);
// @abi 0x0058FAE0 eax(ecx,s0)
void* CDoorPhysics_Ctor_0058FAE0(CDoorPhysics* self, CEntity* entity);
// @abi 0x0058FCD0 eax(ecx,s0)
void* CHangingPhysics_Ctor_0058FCD0(CHangingPhysics* self, CEntity* entity);
// @abi 0x0058B470 void(ecx,s0)
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);
// @abi 0x0058BC80 void(ecx,s0)
void CPointMassPhysics_ApplyImpulse_0058BC80(CPointMassPhysics* self, const Vec4* impulse);
// @abi 0x0058BDC0 void(ecx)
void CPointMassPhysics_IntegratePosition_0058BDC0(CPointMassPhysics* self);
// @abi 0x0058C780 void(ecx)
void CRigidBodyPhysics_ApplyDrag_0058C780(CRigidBodyPhysics* self);
// @abi 0x0058D060 void(ecx)
void CRigidBodyPhysics_ComputeInertia_0058D060(CRigidBodyPhysics* self);
// @abi 0x0058EEE0 st0(ecx)
float CDoorPhysics_GetAngle_0058EEE0(CDoorPhysics* self);
// @abi 0x0058FD80 eax(ecx)
int32_t SleepHistory_t_CountSamples_0058FD80(SleepHistory_t* self);

void* CRigidBodyPhysics_Ctor_0058F770(CRigidBodyPhysics* self, CEntity* entity);
}

static CPhysicsTypeData* TypeOf(const CPointMassPhysics* self) { return (CPhysicsTypeData*)self->typeData; }

// Length of this frame in seconds, never zero.
static float FrameTime()
{
    float seconds = g_FrameTime_006ECE68;
    return seconds > 0.0f ? seconds : 0.0001f;
}

static float DegreesToRadians(float degrees) { return (float)((double)degrees * 3.1415927410125732 / 180.0); }

// The collision recorded `age` samples before the newest one, or null if that entry is unused.
static const CollisionSample_t* SampleByAge(const SleepHistory_t* history, int32_t age)
{
    const CollisionEntry* entries = &AT(const CollisionEntry, history, 4);
    int32_t index = history->head + 1 + age;
    if (index >= HISTORY_SIZE) {
        index %= HISTORY_SIZE;
    }
    return entries[index].used != 0 ? &entries[index].sample : nullptr;
}

// Makes the physics body for an entity; null when out of memory or for an unknown class (the
// message about that is written but never shown).
// @fn 0x004DFD60 eax(s0,s1)
extern "C" void* CreatePhysics_004DFD60(int32_t physicsClass, CEntity* entity)
{
    switch (physicsClass) {
    case PC_POINT_MASS: {
        void* memory = Mem_Alloc_00580ED0(0x6C);
        return memory != nullptr ? CPointMassPhysics_Ctor_0058BB60((CPointMassPhysics*)memory, entity) : nullptr;
    }
    case PC_RIGID_CUBOID:
    case PC_RIGID_SPHERE: {
        void* memory = Mem_Alloc_00580ED0(0xC4);
        return memory != nullptr ? CRigidBodyPhysics_Ctor_0058F770((CRigidBodyPhysics*)memory, entity) : nullptr;
    }
    case PC_CHARACTER: {
        void* memory = Mem_Alloc_00580ED0(0xD8);
        return memory != nullptr ? CCharacterPhysics_Ctor_0058E730((CCharacterPhysics*)memory, entity) : nullptr;
    }
    case PC_DOOR: {
        void* memory = Mem_Alloc_00580ED0(0xD0);
        return memory != nullptr ? CDoorPhysics_Ctor_0058FAE0((CDoorPhysics*)memory, entity) : nullptr;
    }
    case PC_HANGING: {
        void* memory = Mem_Alloc_00580ED0(0xEC);
        return memory != nullptr ? CHangingPhysics_Ctor_0058FCD0((CHangingPhysics*)memory, entity) : nullptr;
    }
    default: {
        char message[80];
        sprintf(message, "Unrecognised physics type\n");
        return nullptr;
    }
    }
}

// The physics class with this name; an unknown name counts as a point mass.
// @fn 0x004E0340 eax(s0)
extern "C" int32_t ParsePhysicsClass_004E0340(String_t* name)
{
    if (String_t_Equals_005FDA80(name, "PC_POINT_MASS")) {
        return PC_POINT_MASS;
    }
    if (String_t_Equals_005FDA80(name, "PC_RIGID_CUBOID")) {
        return PC_RIGID_CUBOID;
    }
    if (String_t_Equals_005FDA80(name, "PC_RIGID_SPHERE")) {
        return PC_RIGID_SPHERE;
    }
    if (String_t_Equals_005FDA80(name, "PC_CHARACTER")) {
        return PC_CHARACTER;
    }
    if (String_t_Equals_005FDA80(name, "PC_DOOR")) {
        return PC_DOOR;
    }
    if (String_t_Equals_005FDA80(name, "PC_HANGING")) {
        return PC_HANGING;
    }
    char message[80];
    sprintf(message, "Unrecognised physics class : %s \n", name->text);
    return PC_POINT_MASS;
}

// Makes the type data object for the named physics class; null for an unknown name.
// @fn 0x004E0F70 eax(s0)
extern "C" CPhysicsTypeData* CreatePhysicsTypeData_004E0F70(String_t* className)
{
    void* memory;
    if (String_t_Equals_005FDA80(className, "PC_POINT_MASS")) {
        memory = Mem_Alloc_00580ED0(0x58);
        if (memory != nullptr) {
            return (CPhysicsTypeData*)CPhysicsTypeData_Constructor_004E0820((CPhysicsTypeData*)memory, PC_POINT_MASS);
        }
    } else if (String_t_Equals_005FDA80(className, "PC_RIGID_CUBOID")) {
        memory = Mem_Alloc_00580ED0(0x58);
        if (memory != nullptr) {
            return (CPhysicsTypeData*)CPhysicsTypeData_Constructor_004E0820((CPhysicsTypeData*)memory, PC_RIGID_CUBOID);
        }
    } else if (String_t_Equals_005FDA80(className, "PC_RIGID_SPHERE")) {
        memory = Mem_Alloc_00580ED0(0x58);
        if (memory != nullptr) {
            return (CPhysicsTypeData*)CPhysicsTypeData_Constructor_004E0820((CPhysicsTypeData*)memory, PC_RIGID_SPHERE);
        }
    } else if (String_t_Equals_005FDA80(className, "PC_CHARACTER")) {
        memory = Mem_Alloc_00580ED0(0x74);
        if (memory != nullptr) {
            return (CPhysicsTypeData*)CCharacterPhysTypeData_Ctor_004F5730((CCharacterPhysTypeData*)memory, PC_CHARACTER);
        }
    } else if (String_t_Equals_005FDA80(className, "PC_DOOR")) {
        memory = Mem_Alloc_00580ED0(0x74);
        if (memory != nullptr) {
            return (CPhysicsTypeData*)CDoorPhysTypeData_Ctor_004F5790((CDoorPhysTypeData*)memory, PC_DOOR);
        }
    } else if (String_t_Equals_005FDA80(className, "PC_HANGING")) {
        memory = Mem_Alloc_00580ED0(0x74);
        if (memory != nullptr) {
            return (CPhysicsTypeData*)CHangingPhysTypeData_Ctor_004F5800((CHangingPhysTypeData*)memory, PC_HANGING);
        }
    } else {
        char message[80];
        sprintf(message, "Unrecognised physics type data class : %s \n", className->text);
    }
    return nullptr;
}

// Second pass over the physics type data file: every section fills in the fields of the record of
// that name. A section without a record would crash, as in the original.
// @fn 0x004EB4F0 void(s0:b)
extern "C" void LoadPhysicsTypeDataFields_004EB4F0(bool alreadyOpen)
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;
    String_t section;
    String_t key;
    String_t_String_t_005FDDF0(&section, 0x100);
    String_t_String_t_005FDDF0(&key, 0x100);

    uint8_t* folder = (uint8_t*)ReturnArgument_005B6F40((word_t)g_GlobalDataFolder_0075961C);
    String_t_AssignString_005FDD40(&g_PathBuffer_00758638, folder);
    String_t_AppendString_005FE050(&g_PathBuffer_00758638, g_PhysicsTypeDataFileName_00759694);
    if (!alreadyOpen) {
        CIniFileHandler_Open_0053BDE0(ini, &g_PathBuffer_00758638, 0);
    }

    while (CIniFileHandler_ReadSectionHeader_0053B0A0(ini, &section)) {
        CPhysicsTypeData* typeData = FindPhysicsTypeData_00421D36(section.text);
        while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
            if (!CallThis<bool>(VFUNC(typeData, 0x00), typeData, &key)) {  // ParseField
                char message[80];
                sprintf(message, "Unrecognised field %s in PhysicsTypeData", key.text);
            }
        }
    }
    CIniFileHandler_Close_0053AFA0(ini);

    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
}

// Loads the physics type data file: the first pass makes a record per section, by the CLASS that has
// to be its first field; the second pass reads the fields.
// @fn 0x004EB610 void()
extern "C" void LoadPhysicsTypeData_004EB610()
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;
    String_t section;
    String_t key;
    String_t_String_t_005FDDF0(&section, 0x100);
    String_t_String_t_005FDDF0(&key, 0x100);

    uint8_t* folder = (uint8_t*)ReturnArgument_005B6F40((word_t)g_GlobalDataFolder_0075961C);
    String_t_AssignString_005FDD40(&g_PathBuffer_00758638, folder);
    String_t_AppendString_005FE050(&g_PathBuffer_00758638, g_PhysicsTypeDataFileName_00759694);
    CIniFileHandler_Open_0053BDE0(ini, &g_PathBuffer_00758638, 0);

    if (CIniFileHandler_ReadSectionHeader_0053B0A0(ini, &section)) {
        // Original bug: an invalid section renames the record before it and adds that again. For the very
        // first section the variable was not set at all; it shared its stack word with key.text.
        CPhysicsTypeData* typeData = (CPhysicsTypeData*)key.text;
        do {
            CIniFileHandler_ReadKey_0053B190(ini, &key);
            if (String_t_Equals_005FDA80(&key, "CLASS")) {
                CIniFileHandler_ReadString_0053B8F0(ini, &key);
                typeData = CreatePhysicsTypeData_004E0F70(&key);
            } else {
                char message[80];
                sprintf(message, "Invalid physics record : %s \n", section.text);
            }
            CStrId_t_SetString_005FDD60((String_t*)&typeData->name, section.text);
            PtrList_t_PushFront_00556F10(&g_PhysicsTypeDataList_00757614, typeData);
        } while (CIniFileHandler_ReadSectionHeader_0053B0A0(ini, &section));
    }
    CIniFileHandler_Rewind_0053AF20(ini);
    LoadPhysicsTypeDataFields_004EB4F0(true);

    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
}

// Reads the value of one ini field; false when the field is not known.
// @fn 0x004F2490 al(ecx,s0)
extern "C" bool CCharacterPhysTypeData_ParseField_004F2490(CCharacterPhysTypeData* self, String_t* key)
{
    float* value;
    if (String_t_Equals_005FDA80(key, "FEET_FRICTION")) {
        value = &self->feetFriction;
    } else if (String_t_Equals_005FDA80(key, "JUMP_FORCE")) {
        value = &self->jumpForce;
    } else if (String_t_Equals_005FDA80(key, "JUMP_FORWARD_VELOCITY")) {
        value = &self->jumpForwardVelocity;
    } else if (String_t_Equals_005FDA80(key, "JUMP_FORWARD_FROM_RUN_VELOCITY")) {
        value = &self->jumpForwardFromRunVelocity;
    } else if (String_t_Equals_005FDA80(key, "JUMP_SIDE_VELOCITY")) {
        value = &self->jumpSideVelocity;
    } else if (String_t_Equals_005FDA80(key, "SKID_FORWARD_VELOCITY")) {
        value = &self->skidForwardVelocity;
    } else if (String_t_Equals_005FDA80(key, "SKID_SIDE_VELOCITY")) {
        value = &self->skidSideVelocity;
    } else {
        return CPhysicsTypeData_ParseField_004F20C0(self, key);
    }
    CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, value);
    return true;
}

// The same for doors; the file gives the opening angles in degrees.
// @fn 0x004F25B0 al(ecx,s0)
extern "C" bool CDoorPhysTypeData_ParseField_004F25B0(CDoorPhysTypeData* self, String_t* key)
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;

    if (String_t_Equals_005FDA80(key, "MAX_OPEN_ANGLE_IN")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->maxOpenAngleIn);
        self->maxOpenAngleIn = DegreesToRadians(self->maxOpenAngleIn);
    } else if (String_t_Equals_005FDA80(key, "MAX_OPEN_ANGLE_OUT")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->maxOpenAngleOut);
        self->maxOpenAngleOut = DegreesToRadians(self->maxOpenAngleOut);
    } else if (String_t_Equals_005FDA80(key, "HINGE_BOUNCE")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->hingeBounce);
    } else if (String_t_Equals_005FDA80(key, "SWING_DOOR")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->swingDoor);
    } else if (String_t_Equals_005FDA80(key, "HANGER")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->hanger);
    } else if (String_t_Equals_005FDA80(key, "HINGE_SPRING_STRENGTH")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->hingeSpringStrength);
    } else if (String_t_Equals_005FDA80(key, "HINGE_SPRING_DAMP")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->hingeSpringDamp);
    } else {
        return CPhysicsTypeData_ParseField_004F20C0(self, key);
    }
    return true;
}

// Lets an awake body fall, up to a greatest speed, and forgets the impulses of the last collisions.
// @fn 0x0058BE30 void(ecx)
extern "C" void CPointMassPhysics_ApplyGravity_0058BE30(CPointMassPhysics* self)
{
    if (self->isAwake != 0 && TypeOf(self)->noGravity == 0 && TypeOf(self)->immovable == 0) {
        Vec4 fall = {0.0f, (float)((double)FrameTime() * -25.0), 0.0f, 0.0f};
        Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&velocity, self->velocity, &fall);
        CPointMassPhysics_SetVelocity_0058B470(self, &velocity);
        if (g_MaxFallVelocity_006CDA68 > self->velocity[1]) {  // both are negative
            self->velocity[1] = g_MaxFallVelocity_006CDA68;
        }
    }
    self->maxWorldImpulse = 0.0f;
    self->maxEntityImpulse = 0.0f;
}

// Slows the movement along a surface. A negative friction means the one of the body's type. Proper
// friction (as opposed to simple) never does more than stop the body, shared between its contacts.
// @fn 0x0058BF00 void(ecx,s0,s1,s2,s3)
extern "C" void CPointMassPhysics_ApplyFriction_0058BF00(CPointMassPhysics* self, const Vec4* /*contactPoint*/,
                                                         const Vec4* normal, uint32_t contactCount, float friction)
{
    Vec4 sliding = {0.0f, 0.0f, 0.0f, 0.0f};
    if (self->isAwake == 0) {
        return;
    }

    float normalSpeed = Vec3_Dot_0060D8E0(self->velocity, normal);
    Vec4 normalVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&normalVelocity, normal, normalSpeed);
    Vec3_Sub_0060D830(&sliding, self->velocity, &normalVelocity);

    float force = (friction >= 0.0f ? friction : TypeOf(self)->friction) * TypeOf(self)->mass;
    float impulse = FrameTime() * force;
    if (!(impulse > 0.0f)) {
        return;
    }

    if (TypeOf(self)->frictionType != FRICTION_SIMPLE) {
        float speed = Vec3_Length_0060DA40(&sliding);
        if (!(speed > 0.0f)) {
            return;
        }
        float stoppingImpulse = 0.0f;
        if (contactCount != 0) {
            float momentum = TypeOf(self)->mass * speed;
            stoppingImpulse = (float)((double)momentum / (double)contactCount);
        }
        if (!(impulse < stoppingImpulse)) {
            impulse = stoppingImpulse;
        }
        Vec3DivideScalar_0043DB80(&sliding, speed);
    }
    Vec3_Scale_0060D860(&sliding, &sliding, -impulse);
    CPointMassPhysics_ApplyImpulse_0058BC80(self, &sliding);
}

// Has the body come to rest? Decided from the average energy over a number of frames, but for
// entities of some classes from the energy now, once their sleep timer has run out.
// @fn 0x0058C630 eax(ecx)
extern "C" int32_t CPointMassPhysics_HasComeToRest_0058C630(CPointMassPhysics* self)
{
    float energy = CallThis<float>(VFUNC(self, VT_GET_ENERGY), self);
    uint32_t classFlags = ((CEntity*)self->entity)->classFlags;

    if ((classFlags & 3) == 3 || (classFlags & 0x1001) == 0x1001) {
        if (self->sleepTimer > 0.0f) {
            self->sleepTimer -= FrameTime();
        }
        return energy < 0.01f && self->sleepTimer <= 0.0001f;
    }

    self->sampleCount++;
    float energySum = self->energySum + energy;
    self->energySum = energySum;
    if ((uint8_t)self->sampleCount != g_PointRestSampleCount_006CDA60) {
        return 0;
    }
    float averageEnergy = (float)((double)energySum / (double)g_PointRestSampleCount_006CDA60);
    self->energySum = averageEnergy;
    if (g_PointRestEnergy_006CDA5C > averageEnergy) {
        return 1;
    }
    self->sampleCount = 0;
    self->energySum = 0.0f;
    return 0;
}

// Changes the spin by an impulse given in world space. The point counts from the object's origin,
// unless it is already given from the centre of mass.
// @fn 0x0058C850 void(ecx,s0,s1,s2)
extern "C" void CRigidBodyPhysics_ApplyWorldAngularImpulse_0058C850(CRigidBodyPhysics* self, const Vec4* impulse,
                                                                    const Vec4* point, int32_t fromCentreOfMass)
{
    Vec4 localImpulse = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 localPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    if (TypeOf(self)->immovable != 0) {
        return;
    }

    Vec3_RotateBy_00580390(&localImpulse, impulse, self->inverseWorldMatrix);
    Vec3_RotateBy_00580390(&localPoint, point, self->inverseWorldMatrix);
    if (fromCentreOfMass == 0) {
        Vec3_Sub_0060D830(&localPoint, &localPoint, &TypeOf(self)->centreOfMass);
    }

    Vec4 turn = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&turn, &localImpulse, &localPoint);
    Vec3_Sub_0060D830(&self->angularMomentum, &self->angularMomentum, &turn);
    Vec3_RotateBy_00580390(&self->angularVelocity, &self->angularMomentum, self->inverseInertia);
}

// Moves the character: ends a jump after a second, limits the velocity, keeps a climber on the
// ladder and lifts the character gradually onto a step.
// @fn 0x0058E800 void(ecx)
extern "C" void CCharacterPhysics_Integrate_0058E800(CCharacterPhysics* self)
{
    if (self->jumping != 0) {
        float now = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
        if (now > (double)self->jumpStartTime + 1.0) {
            self->jumping = 0;
        }
    }

    if (self->velocity[0] > 10.0f) {
        self->velocity[0] = 10.0f;
    } else if (self->velocity[0] < -10.0f) {
        self->velocity[0] = -10.0f;
    }
    if (self->velocity[1] > 10.0f) {
        self->velocity[1] = 10.0f;
    } else if (self->velocity[1] < -20.0f) {
        self->velocity[1] = -20.0f;
    }
    if (self->velocity[2] > 10.0f) {
        self->velocity[2] = 10.0f;
    } else if (self->velocity[2] < -10.0f) {
        self->velocity[2] = -10.0f;
    }

    if (self->climbing != 0) {
        Vec4 upwards = {0.0f, self->velocity[1], 0.0f, 0.0f};
        CPointMassPhysics_SetVelocity_0058B470(self, &upwards);
    }
    CPointMassPhysics_IntegratePosition_0058BDC0(self);

    // The byte at +0x94 is set while the character climbs over an obstacle (?).
    if (self->isAwake == 0 || !(self->stepHeight > 0.0f) || AT(uint8_t, self, 0x94) != 0) {
        return;
    }
    const CEntity* entity = (const CEntity*)self->entity;
    bool atOnce = entity->classFlags == CLASS_PLAYER && (((const CPlayer*)entity)->playerFlags & PLAYER_FLAG_20) != 0;
    float* position = self->entityMatrix->m[3];
    float height = (float)((double)FrameTime() / self->stepTime * self->stepHeight + position[1]);
    position[1] = height;
    if (atOnce || self->targetHeight < height) {
        position[1] = self->targetHeight;
        self->stepHeight = 0.0f;
        AT(float, self, 0xB8) = 0.0f;
    }
}

// Sets the velocity of a jump, given in the character's own space. `runBlend` (0 to 1) moves the
// forward speed towards that of a jump from a run; minSpeed is a lower limit, blended alike.
// @fn 0x0058E9B0 void(ecx,s0,s1,s2,s3)
extern "C" void CCharacterPhysics_SetMoveVelocity_0058E9B0(CCharacterPhysics* self, float side, float runBlend,
                                                           float forward, float sideSpeed)
{
    float runSpeed = ((CCharacterPhysTypeData*)self->typeData)->jumpForwardFromRunVelocity;
    float speed = (float)(((double)runSpeed - forward) * runBlend + forward);

    self->moveVelocity.x = -side * sideSpeed;
    self->moveVelocity.y = self->velocity[1];
    if (self->minSpeed > runSpeed) {
        speed = self->minSpeed;
    } else {
        float blendedMinimum = runBlend * self->minSpeed;
        if (speed < blendedMinimum) {
            speed = blendedMinimum;
        }
    }
    self->moveVelocity.z = speed;

    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&velocity, &self->moveVelocity, self->entityMatrix);
    CPointMassPhysics_SetVelocity_0058B470(self, &velocity);
}

// Turns a door towards its target angle, until it has got that far; a door without a target is driven
// by its hinge spring and damping.
// @fn 0x0058EF70 void(ecx)
extern "C" void CDoorPhysics_UpdateSwing_0058EF70(CDoorPhysics* self)
{
    const CDoorPhysTypeData* typeData = (const CDoorPhysTypeData*)self->typeData;
    float torque;

    if (self->hasTargetAngle != 0) {
        float target = DegreesToRadians(self->targetAngle);
        float angle = CDoorPhysics_GetAngle_0058EEE0(self);
        self->isAwake = 1;
        if (__builtin_fabsf(target) <= __builtin_fabsf(angle)) {
            self->angularVelocity.y = 0.0f;
            self->isAwake = 0;
            self->angularMomentum.y = 0.0f;
            self->hasTargetAngle = 0;
        }
        torque = (float)(((double)target - CDoorPhysics_GetAngle_0058EEE0(self)) * -2.5);
    } else {
        if (self->isAwake == 0) {
            return;
        }
        float spring = (float)((double)typeData->hingeSpringStrength * typeData->mass * self->angle);
        torque = (float)(spring - (double)self->angularVelocity.y * typeData->hingeSpringDamp);
    }

    float change = FrameTime() * torque;
    self->angularMomentum.y = change + self->angularMomentum.y;
    Vec3_RotateBy_00580390(&self->angularVelocity, &self->angularMomentum, self->inverseInertia);
}

// Bounces a door back when it has just reached one of its greatest angles (returns 1). A door that does
// not swing through is stopped and put exactly in its rest position when it gets there.
// @fn 0x0058F0C0 eax(ecx)
extern "C" int32_t CDoorPhysics_CheckLimits_0058F0C0(CDoorPhysics* self)
{
    const CDoorPhysTypeData* typeData = (const CDoorPhysTypeData*)self->typeData;
    ColResult_t unused;
    ColResult_t_Constructor_004DEB10(&unused);

    if (self->isAwake == 0 || CEntity_GetClassId_004E1DB0((CEntity*)self->entity) != CLASS_ID_DOOR) {
        return 0;
    }

    CDoor* door = (CDoor*)self->entity;
    if ((door->maxOpenAngleIn <= self->angle && door->maxOpenAngleIn > self->previousAngle)
        || (-door->maxOpenAngleOut >= self->angle && -door->maxOpenAngleOut < self->previousAngle)) {
        CDoor_PlayMoveSoundOnce_0052C7F0(door);

        Vec4 reversed = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&reversed, &self->angularMomentum);
        Vec4 bounced = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&bounced, &reversed, typeData->hingeBounce);
        AT(Vec4, &self->angularMomentum, 0) = bounced;
        Vec3_RotateBy_00580390(&self->angularVelocity, &self->angularMomentum, self->inverseInertia);
        return 1;
    }

    if (typeData->swingDoor == 0 && self->hasTargetAngle == 0
        && ((self->angle >= 0.0f && self->previousAngle < 0.0f)
            || (self->angle <= 0.0f && self->previousAngle > 0.0f))) {
        CDoor_PlayOpenSound_0052C770(door);
        self->angularVelocity.y = 0.0f;
        self->angularMomentum.y = 0.0f;
        Matrix_t_operatorAssign_004ADEE0(self->entityMatrix, self->restMatrix);
        self->previousAngle = 0.0f;
        self->angle = 0.0f;
        CallThis<void>(VFUNC(self, VT_SLEEP), self);
    }
    return 0;
}

// Lets gravity pull at the centre of mass of a hanging object, and plays the sound of its material
// at the moment its swing stops getting faster, louder the faster it turns.
// @fn 0x0058F360 void(ecx)
extern "C" void CHangingPhysics_ApplyForces_0058F360(CHangingPhysics* self)
{
    const CPhysicsTypeData* typeData = TypeOf(self);
    if (self->isAwake != 0 && typeData->immovable == 0) {
        float frameTime = FrameTime();
        Vec4 impulse = {0.0f, (float)(-(double)g_HangingGravityFactor_006CDAAC * 25.0 * frameTime / self->invMass), 0.0f, 0.0f};
        Vec4 point = AT(const Vec4, &typeData->centreOfMass, 0);
        Vec3_RotateBy_00580390(&point, &point, self->entityMatrix);
        CallThis<void>(VFUNC(self, VT_APPLY_WORLD_IMPULSE), self, &impulse, &point, (int32_t)0);
    }
    CRigidBodyPhysics_ApplyDrag_0058C780(self);

    int32_t speedingUp = 0;
    float speed = Vec3_Length_0060DA40(&self->angularVelocity);
    if (self->lastSpeed < speed) {
        speedingUp = 1;
    } else if (self->speedingUp != 0) {
        float first = Vec3_Length_0060DA40(&self->angularVelocity);
        float second = Vec3_Length_0060DA40(&self->angularVelocity);
        float loudness = (float)((double)first * 15.0 * second);
        int32_t volume = (int32_t)(float)floor(loudness);
        if (volume > MAX_IMPACT_VOLUME) {
            volume = MAX_IMPACT_VOLUME;
        }
        if (volume > 0) {
            int16_t material = (int16_t)((CTypeData*)((CEntity*)self->entity)->typeData)->material;
            MaterialType_t* type = (MaterialType_t*)&g_MaterialTypes_0077E918.ids[material];
            const char* sample = MaterialType_t_GetName_005BC800(type);
            cDMAudio_PlayEnvSoundFromEntity_004C5840((CEntity*)self->entity, IMPACT_SOUND_BANK, sample, volume, -1);
        }
    }
    self->lastSpeed = Vec3_Length_0060DA40(&self->angularVelocity);
    self->speedingUp = speedingUp;
}

// A new identity matrix. (Without memory, the original too goes on with a null pointer.)
static Matrix* NewMatrix()
{
    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(0x40);
    if (matrix != nullptr) {
        for (int32_t row = 0; row < 4; row++) {
            for (int32_t column = 0; column < 4; column++) {
                matrix->m[row][column] = 0.0f;
            }
        }
        matrix->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(matrix);
    return matrix;
}

// @fn 0x0058F770 eax(ecx,s0)
extern "C" void* CRigidBodyPhysics_Ctor_0058F770(CRigidBodyPhysics* self, CEntity* entity)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};

    CPointMassPhysics_Ctor_0058BB60(self, entity);
    self->vtable = (void**)vt_CRigidBodyPhysics_00668894;
    AT(Vec4, &self->angularMomentum, 0) = zero;
    AT(Vec4, &self->angularVelocity, 0) = zero;
    self->angularDamping = 0.0f;
    AT(Vec4, &self->force, 0) = zero;
    AT(Vec4, &self->torque, 0) = zero;
    self->contacts = nullptr;

    self->savedMatrix = NewMatrix();
    Matrix_SetIdentity_0057E390(self->savedMatrix);
    self->inverseInertia = NewMatrix();
    Matrix_SetIdentity_0057E390(self->inverseInertia);
    self->inverseWorldMatrix = NewMatrix();
    Matrix_SetIdentity_0057E390(self->inverseWorldMatrix);

    const Frame_t* frame = ((const Clump_t*)entity->clump)->rootFrame;
    Matrix_t_operatorAssign_004ADEE0(self->savedMatrix, &AT(const Matrix, frame, 0x40));  // its local matrix

    AT(Vec4, &self->angularMomentum, 0) = zero;
    AT(Vec4, &self->angularVelocity, 0) = zero;
    AT(int32_t, self, 0x6C) = 0;
    CRigidBodyPhysics_ComputeInertia_0058D060(self);
    return self;
}

// Really the average position of the collisions after `since`; returns `out`.
// @fn 0x00590100 eax(ecx,s0,s1)
extern "C" Vec4* SleepHistory_t_AverageNormal_00590100(SleepHistory_t* self, Vec4* out, float since)
{
    Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
    int32_t used = 0;
    int32_t count = SleepHistory_t_CountSamples_0058FD80(self);
    for (int32_t age = 0; age < count; age++) {
        const CollisionSample_t* sample = SampleByAge(self, age);
        if (!(since < sample->time)) {
            break;
        }
        Vec3_Add_0060D800(&sum, &sum, &sample->position);
        used++;
    }

    if (used == 0) {
        *out = sum;
        return out;
    }
    *out = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(out, &sum, (float)(1.0 / used));
    return out;
}

// Did all collisions after `since` happen within this distance of the centre?
// @fn 0x00590200 al(ecx,s0,s1,s2)
extern "C" bool SleepHistory_t_AllWithinDistance_00590200(SleepHistory_t* self, float since, const Vec4* centre,
                                                          float distance)
{
    float distanceSq = distance * distance;
    bool allWithin = true;
    int32_t count = SleepHistory_t_CountSamples_0058FD80(self);
    for (int32_t age = 0; age < count; age++) {
        const CollisionSample_t* sample = SampleByAge(self, age);
        if (!(since < sample->time)) {
            break;
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &sample->position, centre);
        if (distanceSq < Vec3_LengthSquared_0060DA30(&offset)) {
            allWithin = false;
        }
    }
    return allWithin;
}
