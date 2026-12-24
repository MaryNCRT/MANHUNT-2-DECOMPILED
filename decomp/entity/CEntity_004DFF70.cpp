// Entity base class: construction and destruction, the class names of the type files, what an
// entity does about the contacts of a move, finding a free spot to put it down, levels of detail
// and damage, and smashing or blowing it up.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CCharColData.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/DamageLevel_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"

enum EntityFlags : uint32_t {
    kEntityVisible = 0x1,
    kEntityRemoved = 0x2,
    kEntityMeshCollision = 0x8,
    kEntityFullDetail = 0x40,  // always shown at the first level of detail (?)
    kEntityKeepFadeAlpha = 0x80,  // UpdateLod leaves fadeAlpha alone (?)
    kEntityInvulnerable = 0x100,  // (?)
    kEntityHasAttachment = 0x200,  // the type names an entity to attach (?)
    kEntityMustStop = 0x1000,  // cleared once a move had no contacts left (?)
    kEntityOwnLodDistance = 0x2000,  // fades at its own lodDistance
};

enum TypeFlags : uint32_t {
    kTypeLocked = 0x1,
    kTypeSmashable = 0x10,
    kTypeMeshGlass = 0x200,
    kTypeNoCollisionWhenDestroyed = 0x100000,
    kTypeVisible = 0x40000000,
};

// Sets of class bits, as CEntity::classFlags holds them.
enum EntityClass : uint32_t {
    kClassBasic = 0x1,
    kClassCharacter = 0x3,  // (?)
    kClassPed = 0x7,
    kClassHunter = 0x1F,
    kClassLeader = 0x3F,
    kClassShadowPlane = 0x81,
    kClassHelicopter = 0x181,
    kClassPlayer = 0x20F,
    kClassLight = 0x401,
    kClassCollectable = 0x1001,
    kClassWeapon = 0x3001,
    kClassResponder = 0x7001,
    kClassShot = 0x8001,
    kClassLift = 0x10001,
    kClassUseable = 0x20001,
    kClassDoor = 0x60001,
    kClassSwitch = 0xA0001,
    kClassCrops = 0x100001,
    kClassSlideDoor = 0x200001,
    kClassTrigger = 0x400001,
    kClassPedHead = 0x1000001,
    kClassConveyor = 0x2000001,
    kClassMover = 0x4000001,
    kClassCameraData = 0x20000001,
    kClassEntitySound = 0x40000001,
    kClassEnvironmentalExecution = 0x80000001,
};

// CPhysicsTypeData::physicsClass, the types CreatePhysics knows.
enum PhysicsClass { kPhysicsRigidBody = 1, kPhysicsRigidBody2 = 2, kPhysicsDoor = 4, kPhysicsHanging = 5 };

enum { kContactShapeIgnored = 0xC, kContactEntity = 8 };

enum { kNoSoundEntity = -5, kSafePositionTries = 15, kSafePositionSkipClasses = 0x3210 };

extern "C" {
extern uint8_t vt_CEntity_0065C074[];
extern Vec4 g_ZeroVector_0076CAC0;
extern Camera_t* g_Camera_00789488;
extern FxManager_t g_FxManager_0076BF38;

extern ColResult_t** g_LineContacts_00705138;
extern uint32_t g_LineContactCount_0070513C;
extern ColResult_t** g_SphereContacts_00705140;
extern int32_t g_SphereContactsAveraged_00705148;
extern ColResult_t g_AveragedSphereContact_007051B0;
extern ColResult_t** g_MeshContacts_0070525C;
extern uint32_t g_MeshContactCount_00705260;
extern ColResult_t** g_QueryResults_00705268;
extern int32_t g_QueryResultCount_0070526C;

extern CEntity* g_DeafZoneEntity_00706514;
extern CEntity* g_CameraBoneEntity_0077E714;
extern CEntity** g_EntityInstances_00757520;
extern uint32_t g_NumEntityInstances_00757524;
extern Neo_StreamedAnimationManager* g_StreamedAnimationManager_00789470;
extern cMusicManager g_MusicManager_006FC1B8;

// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00605A80 void(ecx)
void PtrList_t_Clear_00605A80(PtrList_t* self);

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);

// @abi 0x004D0E70 eax()
int32_t HasAnyContacts_004D0E70();
// @abi 0x004DB030 eax()
int32_t HasLineContacts_004DB030();
// @abi 0x004DB590 eax()
int32_t HasSphereContacts_004DB590();
// @abi 0x00434A82 eax()
uint32_t GetSphereContactCount_00434A82();
// @abi 0x004DBAC0 void()
void AverageSphereContacts_004DBAC0();
// @abi 0x004DD7B0 void()
void ClearQueryResults_004DD7B0();
// @abi 0x004DD7E0 void()
void SortQueryResults_004DD7E0();
// @abi 0x004DE150 eax(ecx)
int32_t ColSphere_t_FindWorldHits_004DE150(ColSphere_t* self);
// @abi 0x004DE2E0 eax(ecx,s0,s1)
int32_t ColSphere_t_FindEntityHits_004DE2E0(ColSphere_t* self, uint32_t skipClasses, int32_t boundsOnly);
// @abi 0x004DEB60 void(ecx,s0,s1)
void ColResult_t_GetPushOutVector_004DEB60(ColResult_t* self, ColSphere_t* sphere, void* out);

// @abi 0x004D0DF0 void(ecx,s0)
void CColData_SetMatrix_004D0DF0(CColData* self, Matrix* matrix);
// @abi 0x004D1170 eax(ecx,s0)
CColData* CColData_Constructor_004D1170(CColData* self, Matrix* matrix);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004D2210 eax(ecx,s0,s1,s2:b)
int32_t CColData_CollideWithMask_004D2210(CColData* self, CEntity* ignored, uint32_t mask, bool testLines);
// @abi 0x004D2FB0 void(ecx)
void CColData_SavePreviousPosition_004D2FB0(CColData* self);
// @abi 0x004D3000 eax(ecx)
int32_t CColData_RestorePreviousPosition_004D3000(CColData* self);
// @abi 0x007D8DA0 void(ecx,s0)
void CColData_SetArchetype_007D8DA0(CColData* self, ColArchetype_t* archetype);
// @abi 0x0042EAD0 eax(ecx,s0)
CCharColData* CCharColData_Constructor_0042EAD0(CCharColData* self, Matrix* matrix);

// @abi 0x004DFD60 eax(s0,s1)
void* CreatePhysics_004DFD60(int32_t physicsClass, CEntity* entity);
// @abi 0x0058F0C0 eax(ecx)
int32_t CDoorPhysics_CheckLimits_0058F0C0(CDoorPhysics* self);
// @abi 0x004F9410 eax(ecx)
CObstacleProbe_t* CPed_GetObstacleProbe_004F9410(CPed* self);
// @abi 0x005182B0 void(ecx,s0)
void CObstacleProbe_t_SetHit_005182B0(CObstacleProbe_t* self, ColResult_t* contact);

// @abi 0x005BB600 eax(ecx,s0)
Frame_t* FindFrame_005BB600(Clump_t* self, const char* name);
// @abi 0x005BB700 eax(ecx)
Hierarchy_t* Frame_t_FindHierarchy_005BB700(Clump_t* self);
// @abi 0x005BC090 eax(s0)
Clump_t* Clump_t_CreateWithFrame_005BC090(const void* position);
// @abi 0x005BC110 eax(ecx)
Clump_t* Clump_t_Clone_005BC110(Clump_t* self);
// @abi 0x005BC140 eax(s0)
int32_t Clump_t_Destroy_005BC140(Clump_t* clump);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005C0B70 void(s0)
void Frame_t_DestroyHierarchy_005C0B70(Frame_t* frame);
// @abi 0x004E39A0 void(ecx,s0,s1)
void BuildSkinBoneBoxesThunk_004E39A0(CEntity* self, Clump_t* clump, void* clumpData);
// @abi 0x004E9340 void(s0)
void SetupEntityLods_004E9340(CEntity* entity);
// @abi 0x004AFA40 eax(ecx,s0)
CEntityAnim* CEntityAnim_Constructor_004AFA40(CEntityAnim* self, void* clump);
// @abi 0x007D1270 void(s0)
void QueueAnimDelete_007D1270(CAnimBlendAssociation* anim);
// @abi 0x00586460 void(ecx,s0)
void StreamedAnimationManager_RemoveUser_00586460(Neo_StreamedAnimationManager* self, void* entity);

// @abi 0x0057A980 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystemFromBPAtPos_0057A980(FxManager_t* self, FxSystemBP_t* blueprint,
                                                           const void* position, Matrix* parentMatrix, word_t a4);
// @abi 0x0057C8C0 void(ecx)
void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self);
// @abi 0x005E3A10 void(s0,s1,s2,s3,s4,s5,s6)
void CGlass_t_BreakFlatGlass_005E3A10(CEntity* entity, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6, word_t a7);
// @abi 0x005E3A50 void(s0,s1,s2,s3,s4)
void CGlass_t_BreakMeshGlass_005E3A50(CEntity* entity, word_t a2, word_t a3, word_t a4, word_t a5);
// @abi 0x00605470 eax(s0,s1,s2)
int32_t CWeaponManager_t_CreateExplosion_00605470(const String_t* typeName, const Vec4* position, const Vec4* direction);

// @abi 0x004C53E0 void(s0)
void cDMAudio_DestroyEntity_004C53E0(word_t soundEntityId);
// @abi 0x004C53F0 void(s0,s1)
void cDMAudio_SetEntityStatus_004C53F0(word_t soundEntityId, word_t status);
// @abi 0x007D59B0 void(ecx,s0)
void cMusicManager_StopStreamsOfEntity_007D59B0(cMusicManager* self, void* entity);
// @abi 0x0054D370 void(s0)
void Map_RemoveMarker_0054D370(const CEntity* entity);
// @abi 0x005B8D00 eax()
CharDamage_t* CharDamage_t_GetInstance_005B8D00();
// @abi 0x005B9320 void(ecx,s0)
void CharDamage_t_FindEntry_005B9320(CharDamage_t* self, void* entity);
// @abi 0x0041A490 void(ecx,s0,s1)
void GraphNode_t_RemoveConnectionObject_0041A490(GraphNode_t* self, GraphNode_t* to, CEntity* object);
// @abi 0x004ED190 void(s0)
void UnregisterEntityName_004ED190(CEntity* entity);

// @abi 0x004EEB70 eax(ecx,s0)
DamageLevel_t* CTypeData_GetDamageLevel_004EEB70(CTypeData* self, word_t index);
// @abi 0x004E1A40 void(ecx)
void CEntity_RemoveAllDecals_004E1A40(CEntity* self);
// @abi 0x004E1D10 void(ecx,s0)
void CEntity_SetName_004E1D10(CEntity* self, const char* name);
// @abi 0x004E1DD0 void(ecx,s0)
void CEntity_SetTypeData_004E1DD0(CEntity* self, CTypeData* typeData);
// @abi 0x004E1DE0 void(ecx,s0)
void CEntity_FilterContact_004E1DE0(CEntity* self, ColResult_t* contact);
// @abi 0x004E1E80 void(ecx,s0,s1)
void CEntity_ResolveLineContacts_004E1E80(CEntity* self, int32_t* hardContacts, int32_t* softContacts);
// @abi 0x004E1F80 void(ecx,s0,s1)
void CEntity_ResolveMeshContacts_004E1F80(CEntity* self, int32_t* hardContacts, int32_t* softContacts);
// @abi 0x004E2020 eax(ecx)
int32_t CEntity_OnPhysicsStuck_004E2020(CEntity* self);
// @abi 0x004E6210 void(ecx)
void CEntity_RemoveFromLists_004E6210(CEntity* self);
// @abi 0x004E64D0 eax(ecx,s0,s1,s2)
CEntity* CEntity_SpawnDebris_004E64D0(CEntity* self, const char* typeName, const Vec4* position, const Vec4* velocity);
// @abi 0x004E6D70 eax(ecx,s0,s1)
CEntity* CEntity_SpawnSmashedEntity_004E6D70(CEntity* self, const char* typeName, const Vec4* offset);
// @abi 0x004E6F50 eax(ecx,s0)
int32_t CEntity_UpdateDamageState_004E6F50(CEntity* self, int32_t quiet);
// @abi 0x004E7980 void(ecx)
void Sub_004E7980(CEntity* self);
}

static inline CTypeData* TypeDataOf(const CEntity* entity)
{
    return (CTypeData*)entity->typeData;
}

static inline CPointMassPhysics* PhysicsOf(const CEntity* entity)
{
    return (CPointMassPhysics*)entity->physics;
}

static inline int32_t PhysicsClassOf(const CEntity* entity)
{
    return ((CPhysicsTypeData*)PhysicsOf(entity)->typeData)->physicsClass;
}

static inline CColData* CollisionOf(const CEntity* entity)
{
    return (CColData*)entity->collisionObject;
}

static inline Frame_t* RootFrameOf(const CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame;
}

// The translation row of a matrix.
static inline Vec4* TranslationOf(Matrix* matrix)
{
    return (Vec4*)matrix->m[3];
}

static inline Vec4* PositionOf(const CEntity* entity)
{
    return TranslationOf(&RootFrameOf(entity)->local);
}

// The world position of a frame, brought up to date first.
static inline Vec4 WorldPositionOf(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return *TranslationOf(&frame->world);
}

// Turns an EC_ name of a type file into its class bits; an unknown name counts as EC_BASIC.
// @fn 0x004DFF70 eax(s0)
extern "C" uint32_t ParseEntityClass_004DFF70(String_t* name)
{
    static const struct {
        const char* name;
        uint32_t classFlags;
    } kClasses[] = {
        {"EC_BASIC", kClassBasic},
        {"EC_PLAYER", kClassPlayer},
        {"EC_PED", kClassPed},
        {"EC_HUNTER", kClassHunter},
        {"EC_LEADER", kClassLeader},
        {"EC_ENTITYLIGHT", kClassLight},
        {"EC_COLLECTABLE", kClassCollectable},
        {"EC_WEAPON", kClassWeapon},
        {"EC_RESPONDER", kClassResponder},
        {"EC_SHOT", kClassShot},
        {"EC_LIFT", kClassLift},
        {"EC_DOOR", kClassDoor},
        {"EC_SLIDEDOOR", kClassSlideDoor},
        {"EC_SWITCH", kClassSwitch},
        {"EC_TRIGGER", kClassTrigger},
        {"EC_CAMERADATA", kClassCameraData},
        {"EC_PEDHEAD", kClassPedHead},
        {"EC_USEABLE", kClassUseable},
        {"EC_CONVEYOR", kClassConveyor},
        {"EC_MOVER", kClassMover},
        {"EC_ENTITYSOUND", kClassEntitySound},
        {"EC_ENVIRONMENTAL_EXECUTION", kClassEnvironmentalExecution},
        {"EC_SHADOWPLANE", kClassShadowPlane},
        {"EC_HELICOPTER", kClassHelicopter},
        {"EC_CROPS", kClassCrops},
    };
    for (const auto& entry : kClasses) {
        if (String_t_Equals_005FDA80(name, entry.name)) {
            return entry.classFlags;
        }
    }
    char message[80];  // a debug text nothing shows any more
    sprintf(message, "Unrecognised entity class name : %s \n", name->text);
    return kClassBasic;
}

// Makes sure the average of all sphere contacts is worked out and tells whether there is one.
// The player's obstacle probe hears about it.
static bool UseAverageSphereContact(CEntity* self)
{
    if (!g_SphereContactsAveraged_00705148) {
        AverageSphereContacts_004DBAC0();
        g_SphereContactsAveraged_00705148 = 1;
    }
    if (!g_AveragedSphereContact_007051B0.hitShape) {
        return false;
    }
    if (self->classFlags == kClassPlayer) {
        CObstacleProbe_t_SetHit_005182B0(CPed_GetObstacleProbe_004F9410((CPed*)self), &g_AveragedSphereContact_007051B0);
    }
    return true;
}

// Lets the physics respond to the sphere contacts of the last move. Players, and rigid bodies that
// are fast, touch something soft or must stop, answer the hard contacts once, with their average.
// Contacts the physics turns down are taken off the counts.
// @fn 0x004E2D80 void(ecx,s0,s1)
extern "C" void CEntity_ResolveSphereContacts_004E2D80(CEntity* self, int32_t* hardContacts, int32_t* softContacts)
{
    bool isDoor = (self->classFlags & kClassDoor) == kClassDoor;
    bool useAverage = self->classFlags == kClassPlayer;
    if (!HasSphereContacts_004DB590()) {
        return;
    }

    CPointMassPhysics* physics = PhysicsOf(self);
    int32_t physicsClass = PhysicsClassOf(self);
    if (!isDoor) {
        if (physicsClass == kPhysicsRigidBody || physicsClass == kPhysicsRigidBody2 || physicsClass == kPhysicsDoor ||
            physicsClass == kPhysicsHanging) {
            if ((self->flags & kEntityMustStop) || CallThis<float>(VFUNC(physics, 0x14), physics) > 50.0f ||
                *softContacts != 0) {
                useAverage = true;
            }
        }
        if (useAverage && UseAverageSphereContact(self)) {
            physics = PhysicsOf(self);
            CallThis<int32_t>(VFUNC(physics, 0x30), physics, &g_AveragedSphereContact_007051B0, 1);
            CallThis<void>(VFUNC(self, 0x6C), self, &g_AveragedSphereContact_007051B0, (CEntity*)nullptr);
        }
    } else {
        if (physicsClass == kPhysicsRigidBody || physicsClass == kPhysicsRigidBody2 || physicsClass == kPhysicsDoor) {
            if ((self->flags & kEntityMustStop) || *softContacts != 0) {
                useAverage = true;
            }
        }
        if (useAverage && UseAverageSphereContact(self)) {
            physics = PhysicsOf(self);
            if (CallThis<int32_t>(VFUNC(physics, 0x30), physics, &g_AveragedSphereContact_007051B0, -1)) {
                CallThis<void>(VFUNC(self, 0x6C), self, &g_AveragedSphereContact_007051B0, (CEntity*)nullptr);
            } else {
                *hardContacts = 0;
            }
        }
    }

    for (uint32_t i = 0; i < GetSphereContactCount_00434A82(); i++) {
        ColResult_t* contact = g_SphereContacts_00705140[i];
        if (contact->hitShapeType == kContactShapeIgnored) {
            continue;
        }
        if (contact->noResponse) {
            if (useAverage) {
                continue;
            }
            physics = PhysicsOf(self);
            if (CallThis<int32_t>(VFUNC(physics, 0x30), physics, contact, *hardContacts)) {
                CallThis<void>(VFUNC(self, 0x6C), self, contact, (CEntity*)nullptr);
            } else if (isDoor) {
                --*hardContacts;
            }
        } else if (contact->hitKind == kContactEntity) {
            CEntity* other = contact->entity;
            if (!other->physics) {
                String_t name;  // left over from a debug text
                String_t_String_t_005FDE20(&name, (String_t*)&other->name);
                String_t_Dtor_005FDB40(&name);
            }
            physics = PhysicsOf(self);
            if (CallThis<int32_t>(VFUNC(physics, 0x34), physics, contact, 0)) {
                CallThis<void>(VFUNC(self, 0x6C), self, contact, other);
                CallThis<void>(VFUNC(other, 0x6C), other, contact, self);
            } else {
                --*softContacts;
            }
        }
    }
}

enum ContactClass { kContactIgnored, kContactHard, kContactSoft };

// Filters one contact and sorts it: hard ones only stop the entity, soft ones push the other
// entity as well. Entities whose physics type is immovable are always hard.
static ContactClass ClassifyContact(CEntity* self, ColResult_t* contact)
{
    CEntity_FilterContact_004E1DE0(self, contact);
    if (contact->hitShapeType == kContactShapeIgnored) {
        return kContactIgnored;
    }
    if (contact->hitKind == kContactEntity && contact->entity->physics &&
        ((CPhysicsTypeData*)PhysicsOf(contact->entity)->typeData)->immovable) {
        contact->noResponse = 1;
    }
    return contact->noResponse ? kContactHard : kContactSoft;
}

// Deals with everything the entity touched in its last move. Returns 1 when the new position
// stands; otherwise the entity goes back to where it was.
// @fn 0x004E3000 eax(ecx,s0)
extern "C" int32_t CEntity_CollisionResponse_004E3000(CEntity* self, int32_t notifyPhysics)
{
    int32_t hardContacts = 0;
    int32_t softContacts = 0;
    int32_t hardSphereContacts = 0;

    bool atDoorLimit = PhysicsClassOf(self) == kPhysicsDoor &&
                       CDoorPhysics_CheckLimits_0058F0C0((CDoorPhysics*)self->physics) != 0;
    if (atDoorLimit) {
        hardContacts = 1;
    }
    if (atDoorLimit || HasAnyContacts_004D0E70()) {
        if (HasSphereContacts_004DB590()) {
            for (uint32_t i = 0; i < GetSphereContactCount_00434A82(); i++) {
                ContactClass kind = ClassifyContact(self, g_SphereContacts_00705140[i]);
                if (kind == kContactHard) {
                    hardContacts++;
                    hardSphereContacts++;
                } else if (kind == kContactSoft) {
                    softContacts++;
                }
            }
        }
        if (HasLineContacts_004DB030()) {
            for (uint32_t i = 0; i < g_LineContactCount_0070513C; i++) {
                ContactClass kind = ClassifyContact(self, g_LineContacts_00705138[i]);
                if (kind == kContactHard) {
                    hardContacts++;
                } else if (kind == kContactSoft) {
                    softContacts++;
                }
            }
        }
        uint32_t meshCount = g_MeshContactCount_00705260;
        bool hasMeshContacts =
            meshCount == 1 ? g_MeshContacts_0070525C[0]->hitShapeType != kContactShapeIgnored : meshCount != 0;
        if (hasMeshContacts) {
            for (uint32_t i = 0; i < g_MeshContactCount_00705260; i++) {
                ContactClass kind = ClassifyContact(self, g_MeshContacts_0070525C[i]);
                if (kind == kContactHard) {
                    hardContacts++;
                } else if (kind == kContactSoft) {
                    softContacts++;
                }
            }
        }

        CPointMassPhysics* physics = PhysicsOf(self);
        if ((hardContacts != 0 || softContacts != 0 || hardSphereContacts != 0) && notifyPhysics == 1) {
            CallThis<void>(VFUNC(physics, 0x4C), physics);
        }
        CEntity_ResolveSphereContacts_004E2D80(self, &hardContacts, &softContacts);
        CEntity_ResolveLineContacts_004E1E80(self, &hardContacts, &softContacts);
        CEntity_ResolveMeshContacts_004E1F80(self, &hardContacts, &softContacts);

        if (self->blockedCount == 0 && !(self->flags & kEntityMustStop) && PhysicsClassOf(self) != kPhysicsHanging &&
            hardSphereContacts != 0) {
            for (uint32_t i = 0; i < GetSphereContactCount_00434A82(); i++) {
                ColResult_t* contact = g_SphereContacts_00705140[i];
                if (contact->noResponse) {
                    // ApplyFriction
                    physics = PhysicsOf(self);
                    CallThis<void>(VFUNC(physics, 0x4), physics, contact, &contact->normal, hardSphereContacts, -1.0f);
                }
            }
        }

        if (hardContacts != 0 || softContacts != 0) {
            physics = PhysicsOf(self);
            CallThis<void>(VFUNC(physics, 0x2C), physics);
            CColData_RestorePreviousPosition_004D3000(CollisionOf(self));
            return CEntity_OnPhysicsStuck_004E2020(self);
        }
    }

    CPointMassPhysics* physics = PhysicsOf(self);
    CallThis<void>(VFUNC(physics, 0x28), physics);
    CColData_SavePreviousPosition_004D2FB0(CollisionOf(self));
    self->flags &= ~kEntityMustStop;
    self->stuckCount = 0;
    return 1;
}

// Moves the position in matrix until the entity no longer touches anything there, in at most 15
// steps. The search starts 1 m above nearEntity, or at the position itself when there is none.
// boundSphereOnly tests only the bounding sphere, not the whole collision shape.
// @fn 0x004E3B20 void(ecx,s0,s1,s2:b)
extern "C" void CEntity_FindSafePosition_004E3B20(CEntity* self, CEntity* nearEntity, Matrix* matrix, bool boundSphereOnly)
{
    CColData* collision = CollisionOf(self);
    if (!collision) {
        return;
    }
    Vec4* position = TranslationOf(matrix);
    Vec4 start;
    if (nearEntity) {
        start = *PositionOf(nearEntity);
        start.y = (float)(start.y + 1.0);
    } else {
        start = *position;
    }

    Vec4 pushOut = {0.0f, 0.0f, 0.0f, 0.0f};
    if (boundSphereOnly) {
        ColSphere_t sphere;
        sphere.radius = collision->instance->boundSphere->radius;
        sphere.radiusSq = sphere.radius * sphere.radius;
        *(Vec4*)&sphere.centre = *position;
        *(Vec4*)&sphere.prevCentre = start;
        for (int32_t tries = kSafePositionTries; tries != 0; tries--) {
            Vec4 push = {0.0f, 0.0f, 0.0f, 0.0f};
            int32_t hitCount = 0;
            ClearQueryResults_004DD7B0();
            bool hitEntity = ColSphere_t_FindEntityHits_004DE2E0(&sphere, kSafePositionSkipClasses, 0) != 0;
            if (hitEntity) {
                SortQueryResults_004DD7E0();
                ColResult_t_GetPushOutVector_004DEB60(g_QueryResults_00705268[0],
                                                      CollisionOf(self)->instance->boundSphere, &pushOut);
                Vec3_Add_0060D800(&push, &push, &pushOut);
                hitCount = g_QueryResultCount_0070526C;
            }
            ClearQueryResults_004DD7B0();
            bool hitWorld = ColSphere_t_FindWorldHits_004DE150(&sphere) != 0;
            if (!hitEntity && !hitWorld) {
                return;
            }
            // The original does this even when only entities were hit, so the first result is stale then.
            SortQueryResults_004DD7E0();
            ColResult_t_GetPushOutVector_004DEB60(g_QueryResults_00705268[0], CollisionOf(self)->instance->boundSphere,
                                                  &pushOut);
            Vec3_Add_0060D800(&push, &push, &pushOut);
            hitCount += g_QueryResultCount_0070526C;
            if (push.y < 0.0f) {
                push.y = 0.1f;  // never down into the floor
            }
            Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&step, &push, (float)(1.0 / hitCount));
            Vec3_Add_0060D800(position, position, &step);
            *(Vec4*)&sphere.centre = *position;
            if (!nearEntity) {
                *(Vec4*)&sphere.prevCentre = *position;
            }
        }
        return;
    }

    // Put the collision shape on the wanted matrix, coming from the start position.
    Matrix* ownMatrix = collision->matrix;
    Vec4 wanted = *position;
    CColData_SetMatrix_004D0DF0(collision, matrix);
    *position = start;
    CColData_UpdateFromMatrix_004D1FE0(CollisionOf(self));
    CColData_SavePreviousPosition_004D2FB0(CollisionOf(self));
    *position = wanted;
    for (int32_t tries = kSafePositionTries; tries != 0; tries--) {
        Vec4 push = {0.0f, 0.0f, 0.0f, 0.0f};
        CColData_UpdateFromMatrix_004D1FE0(CollisionOf(self));
        CColData_CollideWithMask_004D2210(CollisionOf(self), self, kSafePositionSkipClasses, true);
        if (!HasSphereContacts_004DB590()) {
            break;
        }
        ColResult_t* contact = g_SphereContacts_00705140[0];
        ColResult_t_GetPushOutVector_004DEB60(contact, (ColSphere_t*)contact->queryShape, &pushOut);
        Vec3_Add_0060D800(&push, &push, &pushOut);
        if (GetSphereContactCount_00434A82() == 0) {
            break;
        }
        if (push.y < 0.0f) {
            push.y = 0.1f;
        }
        Vec3_Add_0060D800(position, position, &push);
    }
    CColData_SetMatrix_004D0DF0(CollisionOf(self), ownMatrix);
}

// Sets up an entity of the given type: its own copy of the model, collision, physics and anims.
// @fn 0x004E6750 eax(ecx,s0)
extern "C" CEntity* CEntity_Constructor_004E6750(CEntity* self, CTypeData* typeData)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    self->vtable = (void**)vt_CEntity_0065C074;
    *(Vec4*)&self->lastPosition = zero;
    *(Vec4*)&self->boundCentre = zero;
    self->boundRadius = 0.0f;
    self->boundRadiusSq = 0.0f;
    AT(Vec4, self, 0x2C) = zero;
    *(Vec4*)&self->gridSphereCentre = zero;
    self->gridSphereRadius = 0.0f;
    self->gridSphereRadiusSq = 0.0f;
    AT(Vec4, self, 0x54) = zero;
    self->queryId = 0;
    AT(int32_t, self, 0x68) = 0;
    self->flags = 0;
    self->collisionObject = nullptr;
    self->defaultColData = nullptr;
    self->linkedWaypoints = nullptr;
    self->soundEntityId = kNoSoundEntity;
    PtrList_t* lights = (PtrList_t*)&self->lightList;
    lights->count = 0;
    lights->head = nullptr;
    lights->tail = nullptr;
    lights->cursor = nullptr;
    self->lightsSetUp = 0;
    self->hasLights = 0;
    String_t_String_t_005FDE50((String_t*)&self->name, "");

    AT(float, self, 0xCC) = 0.0f;
    self->placeholderClump = nullptr;
    self->physics = nullptr;
    self->entityAnim = nullptr;
    self->blockedCount = 0;
    self->stuckCount = 0;
    self->clumpFlags = 0;
    self->lodFadeTimer = 0;
    self->listNode = nullptr;
    self->lightMatrix = nullptr;
    self->smashed = false;
    self->numLods = 0;
    self->useLowDetail = 0;
    AT(int32_t, self, 0xF4) = 3;
    self->fadeAlpha = 255;
    AT(int32_t, self, 0xFC) = 0;
    AT(Vec4, self, 0x110) = g_ZeroVector_0076CAC0;
    AT(Vec4, self, 0x100) = zero;
    self->lodDistance = 0.0f;
    self->noiseRadius = 0;
    self->lodNearDistance = 0.0f;
    self->instanceIndex = -1;
    self->ambientColour.x = 0.0f;
    self->ambientColour.y = 0.0f;
    self->ambientColour.z = 0.0f;
    AT(float, self, 0xE0) = 1.0f;  // ambientColour's fourth component
    self->currentAnim = nullptr;
    self->previousAnim = nullptr;
    AT(int32_t, self, 0x13C) = 0;
    self->sectorId = -1;
    AT(int32_t, self, 0x148) = 0;
    AT(Frame_t*, self, 0x14C) = nullptr;
    self->attachParent = nullptr;
    self->attachFrame = nullptr;
    self->steadyNoiseRadius = 0;
    self->visibleSector = nullptr;
    self->aiIdentifier = 0;
    CEntity_SetTypeData_004E1DD0(self, typeData);
    if (!String_t_Equals_005FDA80((String_t*)&typeData->attachEntityName, "")) {
        self->flags |= kEntityHasAttachment;
    }
    for (void*& atomic : self->lodAtomics) {
        atomic = nullptr;
    }
    CEntity_SetName_004E1D10(self, typeData->name);

    // Only skinned models, lights and useable things show their model at once; other models are
    // streamed in later and get an empty clump until then.
    Clump_t* model = (Clump_t*)typeData->clump;
    if (model && (Frame_t_FindHierarchy_005BB700(model) || self->classFlags == kClassLight ||
                  (self->classFlags & kClassUseable) == kClassUseable)) {
        Clump_t* clump = Clump_t_Clone_005BC110((Clump_t*)typeData->clump);
        self->clump = clump;
        clump->entity = self;
        SetupEntityLods_004E9340(self);
        BuildSkinBoneBoxesThunk_004E39A0(self, (Clump_t*)self->clump, nullptr);
    } else {
        if (typeData->clump) {
            self->clumpFlags = 3;
        }
        // (the original also passes a second argument, 1.0, that is not used)
        Vec4 origin = {0.0f, 0.0f, 0.0f, 0.0f};
        Clump_t* clump = Clump_t_CreateWithFrame_005BC090(&origin);
        self->clump = clump;
        clump->entity = self;
    }

    self->health = (float)(uint32_t)TypeDataOf(self)->hitPoints;
    if (typeData->colArchetype) {
        CColData* collision = nullptr;
        if ((self->classFlags & kClassCharacter) == kClassCharacter) {
            void* memory = Mem_Alloc_00580ED0(sizeof(CCharColData));
            if (memory) {
                collision = CCharColData_Constructor_0042EAD0((CCharColData*)memory, &RootFrameOf(self)->local);
            }
        } else {
            void* memory = Mem_Alloc_00580ED0(sizeof(CColData));
            if (memory) {
                collision = CColData_Constructor_004D1170((CColData*)memory, &RootFrameOf(self)->local);
            }
        }
        CColData_SetArchetype_007D8DA0(collision, typeData->colArchetype);
        self->defaultColData = collision;
        self->collisionObject = collision;
    }

    CTypeData* type = TypeDataOf(self);
    if (type->flags & kTypeVisible) {
        self->flags |= kEntityVisible;
    }
    bool locked = (type->flags & kTypeLocked) != 0;
    if (locked) {
        self->flags |= kEntityMeshCollision;
    } else {
        self->flags &= ~kEntityMeshCollision;
    }
    if (self->collisionObject) {
        CollisionOf(self)->useBoxTest = locked;
    }
    if (self->clump && TypeDataOf(self)->physicsTypeData) {
        self->physics = CreatePhysics_004DFD60(TypeDataOf(self)->physicsTypeData->physicsClass, self);
    }
    if ((self->classFlags & kClassPed) == kClassPed) {
        void* memory = Mem_Alloc_00580ED0(sizeof(CEntityAnim));
        self->entityAnim = memory ? CEntityAnim_Constructor_004AFA40((CEntityAnim*)memory, self->clump) : nullptr;
    }

    self->animEventIndex = 0;
    self->randomSeed = (uint16_t)Random_00401000();
    for (void*& decal : self->decals) {
        decal = nullptr;
    }
    self->matrix = self->clump ? &RootFrameOf(self)->local : nullptr;
    self->fadeController = nullptr;
    return self;
}

// Picks the level of detail or damage the entity should show, from its health or its distance to
// the camera, and works out how far it has faded with distance.
// @fn 0x004E7110 void(ecx,s0:b)
extern "C" void CEntity_UpdateLod_004E7110(CEntity* self, bool quiet)
{
    float fadeDistanceSq = 1.0e9f;
    Vec4 fromCamera = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromCamera, PositionOf(self), TranslationOf(&((Frame_t*)g_Camera_00789488->frame)->local));
    float distanceSq = Vec3_LengthSquared_0060DA30(&fromCamera);

    DamageLevel_t* level = nullptr;
    if ((self->flags & kEntityFullDetail) || self->numLods == 1) {
        level = CTypeData_GetDamageLevel_004EEB70(TypeDataOf(self), 0);
        fadeDistanceSq = (float)(uint32_t)level->distance;
    } else if (self->numLods != 0) {
        if (CTypeData_GetDamageLevel_004EEB70(TypeDataOf(self), 0)->healthPercent > 0) {
            // Damage levels: the last one whose limit is not below the health left.
            float health = self->health > 0.0f ? self->health : 0.0f;
            uint32_t healthPercent = (uint32_t)(int64_t)(health * 100.0) / (uint32_t)TypeDataOf(self)->hitPoints;
            level = CTypeData_GetDamageLevel_004EEB70(TypeDataOf(self), 0);
            for (uint32_t i = 0; i < (uint32_t)TypeDataOf(self)->numDamageLevels; i++) {
                DamageLevel_t* candidate = CTypeData_GetDamageLevel_004EEB70(TypeDataOf(self), i);
                if (candidate->healthPercent < healthPercent) {
                    break;
                }
                level = candidate;
            }
        } else {
            // Levels of detail: the first one that reaches beyond the camera distance.
            uint32_t distance = (uint32_t)(int64_t)distanceSq;
            for (uint32_t i = 0; i < (uint32_t)TypeDataOf(self)->numDamageLevels; i++) {
                DamageLevel_t* candidate = CTypeData_GetDamageLevel_004EEB70(TypeDataOf(self), i);
                if ((uint32_t)candidate->distance > distance) {
                    level = candidate;
                    break;
                }
            }
        }
        DamageLevel_t* last =
            CTypeData_GetDamageLevel_004EEB70(TypeDataOf(self), (uint32_t)(TypeDataOf(self)->numDamageLevels - 1));
        fadeDistanceSq = (float)(uint32_t)last->distance;
        if (!level) {
            level = last;
        }

        if (self->useLowDetail != level->state) {
            CEntity_UpdateDamageState_004E6F50(self, quiet);
            CallThis<void>(VFUNC(self, 0x38), self, level->state);
            CTypeData* type = TypeDataOf(self);
            if (self->useLowDetail >= type->numDamageLevels - 1) {
                if ((type->flags & kTypeNoCollisionWhenDestroyed) && self->collisionObject) {
                    CollisionOf(self)->disabled |= 1;
                }
                self->flags |= kEntityInvulnerable;
            }
        }
    }

    if ((self->flags & kEntityKeepFadeAlpha) || AT(int32_t, self, 0xF4) == 4) {
        return;
    }
    if (!level) {
        self->fadeAlpha = 0;
        return;
    }
    if (self->flags & kEntityOwnLodDistance) {
        fadeDistanceSq = self->lodDistance * self->lodDistance;
    }
    if (!(fadeDistanceSq > 0.0f)) {
        self->fadeAlpha = 255;
        return;
    }
    // Solid up to the fade distance (squared), gone at one and a half times that.
    float fade = (float)((1.5 - (double)distanceSq / fadeDistanceSq) * 2.0);
    if (fade <= 0.0f) {
        self->fadeAlpha = 0;
    } else if (fade >= 1.0f) {
        self->fadeAlpha = 255;
    } else {
        self->fadeAlpha = (int32_t)(fade * 255.0);
    }
}

// Breaks the entity: glass shatters, the smashed version of the type appears, and types with
// explodeOnDeath burst into a wreck, its loose parts and a car explosion.
// @fn 0x004E7550 void(ecx)
extern "C" void CEntity_Smash_004E7550(CEntity* self)
{
    if (self->smashed) {
        return;
    }
    if (TypeDataOf(self)->flags & kTypeSmashable) {
        CGlass_t_BreakFlatGlass_005E3A10(self, 0, 4, 3, 0x40, 0x40, 0x40);
    }
    if (TypeDataOf(self)->flags & kTypeMeshGlass) {
        CGlass_t_BreakMeshGlass_005E3A50(self, 1, 0x1E, 0x1E, 0x1E);
    }
    CTypeData* type = TypeDataOf(self);
    if (type->spawnLen != 0 && type->spawn) {
        CEntity* spawned = CEntity_SpawnSmashedEntity_004E6D70(self, type->spawn, nullptr);
        if (spawned && (spawned->classFlags & kClassCollectable) == kClassCollectable) {
            ((CCollectable*)spawned)->wakeDelay = 1.0f;
        }
    }
    self->smashed = true;
    if (!TypeDataOf(self)->explodeOnDeath) {
        return;
    }

    if (TypeDataOf(self)->damageFx) {
        Vec4 fxPosition;
        Frame_t* fxFrame = FindFrame_005BB600((Clump_t*)self->clump, "damagefx");
        if (fxFrame) {
            fxPosition = WorldPositionOf(fxFrame);
        } else {
            fxPosition = *PositionOf(self);
        }
        FxSystem_t* fx = FxManager_t_CreateFxSystemFromBPAtPos_0057A980(
            &g_FxManager_0076BF38, AT(FxSystemBP_t*, TypeDataOf(self), 0xF8), &fxPosition, nullptr, 0);
        if (fx) {
            FxSystem_t_PlayAndKill2_0057C8C0(fx);
        }
    }

    // The wreck flies off with the type's velocity, a little off course.
    Vec4 velocity = *(Vec4*)&TypeDataOf(self)->explodeVelocity;
    float speed = Vec3_Length_0060DA40(&velocity);
    velocity.x = (float)((double)RandomFloatInRange_0057DC70(-0.2f, 0.2f) * speed + velocity.x);
    velocity.z = (float)((double)RandomFloatInRange_0057DC70(-0.2f, 0.2f) * speed + velocity.z);
    CEntity* wreck =
        CEntity_SpawnDebris_004E64D0(self, TypeDataOf(self)->explodedModel, PositionOf(self), &velocity);
    CallThis<void>(VFUNC(wreck, 0x10), wreck);

    // The parts start at the wreck's tyre frames and fly away from the centre.
    for (int32_t i = 0; i < TypeDataOf(self)->explodePartCount; i++) {
        char frameName[32];
        _snprintf(frameName, sizeof(frameName), "tyre%d", i + 1);
        Frame_t* frame = FindFrame_005BB600((Clump_t*)wreck->clump, frameName);
        if (!frame) {
            continue;
        }
        Vec4 partPosition = WorldPositionOf(frame);
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &partPosition, PositionOf(self));
        float scale = (float)((double)speed / Vec3_Length_0060DA40(&offset));
        Vec4 partVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&partVelocity, &offset, scale);
        CEntity_SpawnDebris_004E64D0(self, TypeDataOf(self)->explodePartModel, &partPosition, &partVelocity);
    }

    String_t explosionName;
    String_t_String_t_005FDE50(&explosionName, "explodingCar");
    CWeaponManager_t_CreateExplosion_00605470(&explosionName, PositionOf(self), nullptr);
    String_t_Dtor_005FDB40(&explosionName);
}

// Calls the deleting destructor (slot 0) of an object the entity owns.
static inline void DeleteOwned(void* object)
{
    CallThis<void>(VFUNC(object, 0x0), object, 1);
}

// Takes the entity out of everything that knows it and frees what it owns.
// @fn 0x004E79A0 void(ecx)
extern "C" void CEntity_Destructor_004E79A0(CEntity* self)
{
    self->vtable = (void**)vt_CEntity_0065C074;
    if (g_CameraBoneEntity_0077E714 == self) {
        g_CameraBoneEntity_0077E714 = nullptr;
    }
    if (g_DeafZoneEntity_00706514 == self) {
        g_DeafZoneEntity_00706514 = nullptr;
    }
    Map_RemoveMarker_0054D370(self);
    CharDamage_t_FindEntry_005B9320(CharDamage_t_GetInstance_005B8D00(), self);
    if (self->currentAnim) {
        QueueAnimDelete_007D1270((CAnimBlendAssociation*)self->currentAnim);
    }
    if (self->previousAnim) {
        QueueAnimDelete_007D1270((CAnimBlendAssociation*)self->previousAnim);
    }
    PtrList_t* lights = (PtrList_t*)&self->lightList;
    if (self->lightsSetUp) {
        self->lightsSetUp = 0;
        self->hasLights = 0;
        PtrList_t_Clear_00605A80(lights);
    }
    if (self->instanceIndex >= 0) {
        if ((uint32_t)self->instanceIndex < g_NumEntityInstances_00757524) {
            g_EntityInstances_00757520[self->instanceIndex] = nullptr;
        }
        self->instanceIndex = 0;
    }
    if (self->soundEntityId >= 0) {
        cDMAudio_SetEntityStatus_004C53F0(self->soundEntityId, 0);
        cDMAudio_DestroyEntity_004C53E0(self->soundEntityId);
        self->soundEntityId = kNoSoundEntity;
    }
    CEntity_RemoveAllDecals_004E1A40(self);

    if (self->placeholderClump && self->placeholderClump != self->clump) {
        Clump_t_Destroy_005BC140((Clump_t*)self->placeholderClump);
    }
    if (self->clump) {
        Sub_004E7980(self);
        Clump_t_Destroy_005BC140((Clump_t*)self->clump);
        self->clump = nullptr;
    } else {
        CEntity_RemoveFromLists_004E6210(self);
    }
    if (!(self->flags & kEntityRemoved)) {
        UnregisterEntityName_004ED190(self);
    }

    if (self->defaultColData) {
        DeleteOwned(self->defaultColData);
    }
    self->defaultColData = nullptr;
    if (self->physics) {
        DeleteOwned(self->physics);
        self->physics = nullptr;
    }
    if (self->entityAnim) {
        DeleteOwned(self->entityAnim);
        self->entityAnim = nullptr;
    }
    if (self->linkedWaypoints) {
        // The entity no longer blocks the way between its two waypoints.
        GraphNode_t** ends = (GraphNode_t**)self->linkedWaypoints;
        GraphNode_t* second = ends[1];
        GraphNode_t* first = ends[0];
        GraphNode_t_RemoveConnectionObject_0041A490(first, second, self);
        GraphNode_t_RemoveConnectionObject_0041A490(second, first, self);
        Mem_Free_00580EF0(self->linkedWaypoints);
        self->linkedWaypoints = nullptr;
    }
    if (self->lightMatrix) {
        Mem_Free_00580EF0(self->lightMatrix);
        self->lightMatrix = nullptr;
    }
    if (g_StreamedAnimationManager_00789470) {
        StreamedAnimationManager_RemoveUser_00586460(g_StreamedAnimationManager_00789470, self);
    }
    cMusicManager_StopStreamsOfEntity_007D59B0(&g_MusicManager_006FC1B8, self);

    Frame_t* frame = AT(Frame_t*, self, 0x14C);
    AT(int32_t, self, 0x148) = 0;
    if (frame) {
        Frame_t_DestroyHierarchy_005C0B70(frame);
        AT(Frame_t*, self, 0x14C) = nullptr;
    }
    if (self->fadeController) {
        DeleteOwned(self->fadeController);
    }
    String_t_Dtor_005FDB40((String_t*)&self->name);
    PtrList_t_Clear_00605A80(lights);
}
