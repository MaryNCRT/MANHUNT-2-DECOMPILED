// Entities coming and going: placing one in the world, building one from the level's instance
// file, deleting all of them; also the type data constructor, the .ini fields of peds and the
// lighting of characters (which decides whether the player is hidden in shadow).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AttackAnimMap_t.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CInstanceData_t.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/EntityNameHash_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextureAnim_t.h"

struct CCollectable;
struct CWeaponCollectable;

// Class ids: a class's bits contain those of its base classes.
enum : uint32_t {
    kClassEntity = 0x1,
    kClassMover = 0x3,  // (?) base of everything that moves
    kClassPed = 0xF,
    kClassHunter = 0x1F,
    kClassLeader = 0x3F,
    kClassPlayer = 0x20F,
    kClassWeapon = 0x3001,
    kClassDoor = 0x60001,
};

enum : uint32_t {
    kEntityOutOfWorld = 0x4,  // (?) set on an item taken out of its sector to be carried
    kEntityMeshCollision = 0x8,
    kEntityForcedRender = 0x10,
    kEntityInDynamicList = 0x400,
    kEntityPlaced = 0x100000,
};

enum : uint32_t { kTypeFindSafePosition = 0x20000 };
enum { kHitKindEntity = 8 };
enum { kGameStatePlaying = 1 };
enum { kRecordStringSize = 0x100 };
enum { kEventEnteredShadow = 0x43, kEventLeftShadow = 0x44 };
enum : uint32_t { kPedFlagStartsDead = 0x200000 };  // (?)

extern "C" {
extern uint8_t vt_CTypeData_0065C40C[];
extern Vec4 g_ZeroVector_0076CAC0;
extern int32_t g_FrameCounter_00697ED4;
extern int32_t g_GameState_006D3834;
extern int32_t g_CutsceneRunning_0078D584;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern uint8_t g_AiManager_006E5F78[];

extern float g_DarkLightThreshold_00693878;
extern int32_t g_InDangerTimeRunning_00698674;  // (?) set while a threat to the player is known

extern ColResult_t** g_MeshContacts_0070525C;
extern uint32_t g_MeshContactCount_00705260;

// Animation id ranges for peds that start the level dead.
extern int32_t g_DieAnimsBegin_00690158;
extern int32_t g_DieAnimsEnd_00690170;
extern int32_t g_FallDieAnimsBegin_00690440;
extern int32_t g_FallDieAnimsEnd_00690458;  // also where the "damage" ones begin
extern int32_t g_FallDieDamageAnimsEnd_00690470;

extern CEntity** g_EntityInstances_00757520;
extern uint32_t g_NumEntityInstances_00757524;
extern CEntity* g_PlayerEntity_0075752C;
extern CEntity* g_Hunter_00757530;
extern CEntity* g_Leader1_00757534;
extern CEntity* g_Leader2_00757538;
extern CEntity* g_Leader3_0075753C;
extern CEntity* g_Leader4_00757540;
extern CEntity* g_Skybox_00757544;
extern AttackAnimMap_t* g_AttackAnimMap_00757550;
extern int32_t g_NumEntityNames_00757554;
extern CEntity* g_Player_00789490;

extern String_t g_Leader1Name_007575D4;
extern String_t g_Leader2Name_007575FC;
extern String_t g_Leader3Name_0075759C;
extern String_t g_Leader4Name_00758660;

extern PtrList_t g_TextureAnims_0075758C;
extern ModelList_t g_PlayerModels_007575A4;
extern ModelList_t g_LevelModels_007575B4;
extern PtrList_t g_EntitySoundData_007575C4;
extern PtrList_t g_RemovedEntities_007575DC;
extern PtrList_t g_StaticEntities_007575EC;
extern PtrList_t g_TypeDataList_00757604;
extern PtrList_t g_PhysicsTypeDataList_00757614;
extern PtrList_t g_DynamicEntities_00757624;
extern EntityNameHash_t g_EntityNameHash_00757638;
extern PtrList_t g_CollisionArchetypes_00758650;

void Mem_Free_00580EF0(void* memory);

// @abi 0x005FDA60 eax(ecx)
String_t* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
void String_t_Dtor_005FDB40(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);

PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);

void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
float Vec3_Length_0060DA40(const Vec3* v);
void Frame_t_MarkDirty_005C0820(Frame_t* self);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
Frame_t* FindFrame_005BB600(Clump_t* self, const char* name);

// @abi 0x004E3B20 void(ecx,s0,s1,s2:b)
void CEntity_FindSafePosition_004E3B20(CEntity* self, CEntity* carrier, Matrix* matrix, bool useSphere);
void CEntity_UpdateBoundingCentre_004E3450(CEntity* self);
StreamedLevelSector* CEntity_FindSector_004E34D0(CEntity* self);
void CEntity_SetSector_004E2260(CEntity* self, StreamedLevelSector* sector);
void CEntity_UpdateAmbientLight_0041CDE6(CEntity* self);
// @abi 0x004E7110 void(ecx,s0:b)
void CEntity_UpdateLod_004E7110(CEntity* self, bool quiet);
void CEntity_OnRemoved_004E4A00(CEntity* self);
void CEntity_UpdateSectorAndGrid_004E8280(CEntity* self);
// @abi 0x004E1D10 void(ecx,s0)
void CEntity_SetName_004E1D10(CEntity* self, const char* name);
void CEntity_SetForceVisible_004E1CE0(CEntity* self, bool force);
void RegisterEntityName_004ED0D0(CEntity* entity);
void Grid_Add_004E80A0(CEntity* entity);
int32_t CreateEntityManager_005E04F0(CEntity* entity);
bool IsLooseCollectable_004E8B30(CEntity* entity);
void EntityNameHash_t_Clear_004ECA60(EntityNameHash_t* self);
void CUseable_ReleaseUser_00533720(CUseable* self);
void ModelList_t_Unload_005BC330(ModelList_t* self);
void ColArchetype_t_Destructor_004D0CA0(ColArchetype_t* self);

void CColData_ResetToMatrix_004D30A0(CColData* self, Matrix* matrix);
void ClearMeshContacts_004DCBC0();
void ClearSphereContacts_004DB490();
int32_t ColMesh_t_CollideEntities_004DD690(ColMesh_t* self, uint32_t skipClasses, ColSphere_t* bounds, Matrix* matrix);
int32_t ColSphereList_t_CollideEntitiesDefault_004DCB20(ColSphereList_t* self, uint32_t skipClasses, ColSphere_t* bounds);

CTypeData* FindTypeData_00410435(const char* name);
void CPedTypeData_SetAttackAnimMap_004EF430(CPedTypeData* self, AttackAnimMap_t* map);
bool StoreInstance_00523C50(const void* record, uint32_t size);
// @abi 0x004E12A0 eax(s0)
CEntity* CreateEntity_004E12A0(CTypeData* typeData);
CInstanceData_t* CInstanceData_t_CInstanceData_t_00587620(CInstanceData_t* self, void* buffer, int32_t size);
void CInstanceData_t_Dtor_005875E0(CInstanceData_t* self);

void CAutoPed_DropDeadStop_0051D600(CAutoPed* self);
// @abi 0x0048CF40 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallDie_0048CF40(CPedBodyAnim_t* self, int32_t animId);
void CPedBodyAnim_t_SetStateFallDieDamage_0048CF50(CPedBodyAnim_t* self, int32_t animId);
void CPedBodyAnim_t_SetStateDie_0046D780(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
void StopOnCreate_005DFA00(CEntity* entity);

void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x005250F0 eax(s0)
int32_t Collectable_TypeFromName_005250F0(String_t* name);
bool CCharacterTypeData_ParseField_004EED90(CCharacterTypeData* self, String_t* key);

int32_t CPedBodyAnim_t_IsStationaryState_007CD180(CPedBodyAnim_t* self);
// @abi 0x005C1160 eax(s0,s1,s2,s3,s4)
Vec4* GetLightColourAt_005C1160(Vec4* out, const void* position, void** outEntity, int32_t testEntities, float height);
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
int32_t CWeaponCollectable_IsMuzzleLightOn_00527B20(CWeaponCollectable* self);
// @abi 0x00527210 eax(ecx)
int32_t CCollectable_IsLightConeEnabled_00527210(CCollectable* self);
bool IsSeenByAnySearchLight_005F95C0(CEntity* entity, float heightOffset);
float GraphNode_t_GetLight_00414D80(GraphNode_t* self);
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
Vec3* cAI_Manager_t_GetNearestThreatPosition_0042F7D0(cAI_Manager_t* self);
void SetLastTime_005B3180();
void UpdateTime_005B3750();
void TriggerHealthBarState2_0053E110();
}

static inline Frame_t* RootFrame(CEntity* entity) { return ((Clump_t*)entity->clump)->rootFrame; }

// Whether the entity's physics is one of the four classes that are simulated as bodies.
static inline bool HasBodyPhysics(CEntity* entity)
{
    CPointMassPhysics* physics = (CPointMassPhysics*)entity->physics;
    if (!physics) {
        return false;
    }
    int32_t physicsClass = AT(int32_t, physics->typeData, 0x4);
    return physicsClass == 1 || physicsClass == 2 || physicsClass == 4 || physicsClass == 5;
}

// Puts a newly created entity into the world at the matrix: bounds, entity list, name table,
// sector, collision, light, grid and level script. Simulated bodies that would be stuck in a door are
// removed: the ones a new door touches, or the new body itself when it touches a door.
// @fn 0x004E8350 void(ecx,s0)
extern "C" void CEntity_PlaceInWorld_004E8350(CEntity* self, Matrix* matrix)
{
    self->flags |= kEntityForcedRender;
    self->forcedRenderFrame = g_FrameCounter_00697ED4;

    if (((CTypeData*)self->typeData)->flags & kTypeFindSafePosition) {
        CEntity_FindSafePosition_004E3B20(self, nullptr, matrix, true);
    }
    if (&RootFrame(self)->local != matrix) {
        Matrix_Assign_0057E6F0(&RootFrame(self)->local, matrix);
    }
    Frame_t_MarkDirty_005C0820(RootFrame(self));
    CEntity_UpdateBoundingCentre_004E3450(self);

    // The larger of the type's size vector and its bounding radius.
    float extent = Vec3_Length_0060DA40((const Vec3*)((uint8_t*)self->typeData + 0x40));
    float typeRadius = ((CTypeData*)self->typeData)->boundRadius;
    float radius = extent < typeRadius ? typeRadius : extent;
    self->boundRadius = radius;
    self->boundRadiusSq = (float)((double)radius * radius);

    bool isStatic = true;
    if (!(self->flags & kEntityMeshCollision)) {
        CPointMassPhysics* physics = (CPointMassPhysics*)self->physics;
        isStatic = (self->classFlags & kClassMover) != kClassMover && physics && AT(int32_t, physics, 0x3C) == 0;
    }
    if (isStatic) {
        PtrListNode_t* node = PtrList_t_PushFront_00556F10(&g_StaticEntities_007575EC, self);
        self->flags &= ~kEntityInDynamicList;
        self->listNode = node;
    } else {
        PtrListNode_t* node = PtrList_t_PushFront_00556F10(&g_DynamicEntities_00757624, self);
        self->flags |= kEntityInDynamicList;
        self->listNode = node;
    }
    RegisterEntityName_004ED0D0(self);
    CallThis<void>(VFUNC(self, 0x50), self, (int32_t)0);
    AT(Frame_t*, self, 0x148) = FindFrame_005BB600((Clump_t*)self->clump, "TESTPOS");

    bool isNew = false;
    StreamedLevelSector* sector = CEntity_FindSector_004E34D0(self);
    if (!((Clump_t*)self->clump)->world) {
        if (sector) {
            CEntity_SetSector_004E2260(self, sector);
        }
        isNew = true;
    }

    Frame_t_MarkDirty_005C0820(RootFrame(self));
    Frame_t* frame = RootFrame(self);
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    Matrix_Assign_0057E6F0(&frame->world, matrix);

    if (self->physics) {
        CallThis<void>(VFUNC(self->physics, 0x28), self->physics);
    }
    if (self->collisionObject) {
        CColData_ResetToMatrix_004D30A0((CColData*)self->collisionObject, &RootFrame(self)->local);
    }
    self->flags &= ~kEntityOutOfWorld;
    CEntity_UpdateAmbientLight_0041CDE6(self);
    Grid_Add_004E80A0(self);
    if (isNew) {
        CreateEntityManager_005E04F0(self);
    }
    self->flags |= kEntityPlaced;
    CEntity_UpdateLod_004E7110(self, true);

    if (HasBodyPhysics(self)) {
        CColData* collision;
        if ((self->classFlags & kClassDoor) == kClassDoor) {
            // A new door removes the plain entities with body physics that touch its mesh.
            ClearMeshContacts_004DCBC0();
            Matrix* local = &RootFrame(self)->local;
            collision = (CColData*)self->collisionObject;
            ColMesh_t_CollideEntities_004DD690(collision->archetype->mesh, 0xFFFFFFFE, collision->instance->boundSphere, local);
            for (uint32_t i = 0; i < g_MeshContactCount_00705260; i++) {
                ColResult_t* contact = g_MeshContacts_0070525C[i];
                // Like the original, this would crash on a contact that is not an entity.
                CEntity* other = contact->hitKind == kHitKindEntity ? contact->entity : nullptr;
                if (HasBodyPhysics(other)) {
                    CEntity_OnRemoved_004E4A00(other);
                }
            }
        } else {
            // Any other body is itself removed when it touches a door.
            ClearSphereContacts_004DB490();
            ColArchetype_t* shapes = ((CColData*)self->collisionObject)->instance;
            if (ColSphereList_t_CollideEntitiesDefault_004DCB20(shapes->spheres, 0xFFFBFFFF, shapes->boundSphere)) {
                CEntity_OnRemoved_004E4A00(self);
            }
        }
    }
    CEntity_UpdateSectorAndGrid_004E8280(self);
}

// Copies a string of the instance file (at most 256 bytes) and returns the index of its
// terminator, or 256 when it was cut off. The cursor ends up just behind the bytes copied.
static inline int32_t ReadRecordString(const char*& cursor, char* out)
{
    int32_t i = 0;
    do {
        char c = *cursor++;
        out[i] = c;
        if (c == '\0') {
            break;
        }
        i++;
    } while (i < kRecordStringSize);
    return i;
}

// Strings in the file are padded to a multiple of four bytes.
static inline void SkipPadding(const char*& cursor, int32_t bytesRead)
{
    int32_t rest = bytesRead % 4;
    if (rest != 0) {
        cursor += 4 - rest;
    }
}

// Creates one entity from its record in the level's instance file: type name, instance name,
// position, rotation, an optional attribute, then the class's own parameters. Returns null for
// a "NUL" record, an unknown type, or a hunter that was only stored to be spawned later.
// The player, "hunter", the four leaders and the skybox are also remembered in globals.
// @fn 0x004E9900 eax(s0,s1,s2:b)
extern "C" CEntity* ParseEntityInstance_004E9900(const char* record, int32_t size, bool store)
{
    char typeName[kRecordStringSize];
    char name[kRecordStringSize];
    char attributeTag[kRecordStringSize];
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    const char* cursor = record;

    int32_t length = ReadRecordString(cursor, typeName);
    SkipPadding(cursor, length + 1);
    if (strcmp(typeName, "NUL") == 0) {
        return nullptr;
    }

    length = ReadRecordString(cursor, name);
    SkipPadding(cursor, length + 1);
    // Cut white space off the end, but keep the first character. For an empty name the original
    // looks at the byte before the buffer, the last one of typeName, without using the result.
    int32_t last = length - 1;
    while (isspace(last >= 0 ? name[last] : typeName[kRecordStringSize - 1]) && last > 0) {
        name[last] = '\0';
        last--;
    }

    // The file has y and z the other way round.
    const float* values = (const float*)cursor;
    position.x = values[0];
    position.z = -values[1];
    position.y = values[2];
    Quat rotation = {values[3], values[4], values[5], values[6]};
    cursor += 7 * sizeof(float);

    // For a hunter the attribute is the animation it lies dead in.
    uint16_t attribute = 0;
    length = ReadRecordString(cursor, attributeTag);
    if (strcmp(attributeTag, "AtTrB") == 0) {
        attribute = AT(const uint16_t, cursor, 0);
        cursor += 2;
        length += 2;
    }
    SkipPadding(cursor, length + 1);

    CTypeData* typeData = FindTypeData_00410435(typeName);
    if (!typeData) {
        return nullptr;
    }
    if (typeData->classId == kClassHunter || typeData->classId == kClassPlayer) {
        CPedTypeData_SetAttackAnimMap_004EF430((CPedTypeData*)typeData, g_AttackAnimMap_00757550);
    }
    if (typeData->classId == kClassLeader) {
        CPedTypeData_SetAttackAnimMap_004EF430((CPedTypeData*)typeData, g_AttackAnimMap_00757550);
    }
    if (typeData->classId == kClassHunter && store && attribute == 0) {
        if (StoreInstance_00523C50(record, size)) {
            return nullptr;
        }
    }

    CEntity* entity = CreateEntity_004E12A0(typeData);
    CEntity_SetName_004E1D10(entity, name);

    CInstanceData_t parameters;
    CInstanceData_t_CInstanceData_t_00587620(&parameters, (void*)cursor, (int32_t)(record - cursor) + size);
    CallThis<void>(VFUNC(entity, 0x4), entity, &parameters);
    CInstanceData_t_Dtor_005875E0(&parameters);
    CallThis<void>(VFUNC(entity, 0x44), entity, &position, &rotation);

    if (entity->classFlags == kClassHunter && attribute != 0) {
        CAutoPed* ped = (CAutoPed*)entity;
        CallThis<void>(VFUNC(ped, 0x64), ped, (int32_t)0);
        ped->flags308 |= 0x800;
        AT(uint8_t, ped, 0x1044) = 1;
        AT(int32_t, ped, 0x21C) = 1;
        CAutoPed_DropDeadStop_0051D600(ped);
        AT(int32_t, ped, 0x21C) = 0;

        int32_t animId = attribute;
        CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)ped->m_pBodyAnim;
        if (animId >= g_DieAnimsBegin_00690158 && animId < g_DieAnimsEnd_00690170) {
            CPedBodyAnim_t_SetStateDie_0046D780(bodyAnim, animId);
        } else if (animId >= g_FallDieAnimsBegin_00690440 && animId < g_FallDieAnimsEnd_00690458) {
            CPedBodyAnim_t_SetStateFallDie_0048CF40(bodyAnim, animId);
        } else if (animId >= g_FallDieAnimsEnd_00690458 && animId < g_FallDieDamageAnimsEnd_00690470) {
            CPedBodyAnim_t_SetStateFallDieDamage_0048CF50(bodyAnim, animId);
        } else {
            CPedBodyAnim_t_SetStateDie_0046D780(bodyAnim, g_DieAnimsBegin_00690158);
        }
        CPedBodyAnim_t_ChangeState_0048E970((CPedBodyAnim_t*)ped->m_pBodyAnim, 1);
        CPed_SetPedFlag_004F95C0(ped, kPedFlagStartsDead, 1);
        StopOnCreate_005DFA00(ped);
    }

    if (strcmp(typeName, "player") == 0) {
        g_PlayerEntity_0075752C = entity;
        g_Player_00789490 = entity;
    } else if (strcmp(typeName, "hunter") == 0) {
        g_Hunter_00757530 = entity;
    } else if (String_t_Equals_005FDA80(&g_Leader1Name_007575D4, typeName)) {
        g_Leader1_00757534 = entity;
    } else if (String_t_Equals_005FDA80(&g_Leader2Name_007575FC, typeName)) {
        g_Leader2_00757538 = entity;
    } else if (String_t_Equals_005FDA80(&g_Leader3Name_0075759C, typeName)) {
        g_Leader3_0075753C = entity;
    } else if (String_t_Equals_005FDA80(&g_Leader4Name_00758660, typeName)) {
        g_Leader4_00757540 = entity;
    } else if (strncmp(typeName, "skybox", 6) == 0) {
        g_Skybox_00757544 = entity;
        CallThis<void>(VFUNC(entity, 0x48), entity);
        CallThis<void>(VFUNC(g_Skybox_00757544, 0x10), g_Skybox_00757544);
        CEntity_SetForceVisible_004E1CE0(g_Skybox_00757544, true);
    }
    return entity;
}

// Runs the scalar deleting destructor.
static inline void DeleteObject(void* object) { CallThis<void>(VFUNC(object, 0x0), object, (int32_t)1); }

// The lists keep their own iteration cursor, because deleting an entity moves it on.
static inline CEntity* CurrentEntity(PtrList_t* list)
{
    return list->cursor ? (CEntity*)list->cursor->data : nullptr;
}

static inline CEntity* NextEntity(PtrList_t* list)
{
    if (list->cursor) {
        list->cursor = list->cursor->next;
    }
    return CurrentEntity(list);
}

// Deletes the entities of a list, except items a character carries: those go with their owner.
static inline void DeleteListedEntities(PtrList_t* list)
{
    list->cursor = list->head;
    CEntity* entity = CurrentEntity(list);
    while (entity) {
        if (IsLooseCollectable_004E8B30(entity)) {
            DeleteObject(entity);
            entity = CurrentEntity(list);
        } else {
            entity = NextEntity(list);
        }
    }
}

// Deletes the skybox and every entity, after taking the peds off the objects they use.
static inline void DeleteAllEntities()
{
    if (g_Skybox_00757544) {
        DeleteObject(g_Skybox_00757544);
        g_Skybox_00757544 = nullptr;
    }

    PtrList_t* dynamicList = &g_DynamicEntities_00757624;
    dynamicList->cursor = dynamicList->head;
    while (dynamicList->cursor) {
        CEntity* entity = (CEntity*)dynamicList->cursor->data;
        dynamicList->cursor = dynamicList->cursor->next;
        if (!entity) {
            break;
        }
        if ((entity->classFlags & 7) == 7) {
            CUseable* useable = (CUseable*)((CPed*)entity)->useable;
            if (useable && (void*)useable->user == (void*)entity) {
                CUseable_ReleaseUser_00533720(useable);
            }
        }
    }

    DeleteListedEntities(dynamicList);
    DeleteListedEntities(&g_StaticEntities_007575EC);

    // Each destructor takes its entity off this list.
    PtrList_t* removedList = &g_RemovedEntities_007575DC;
    removedList->cursor = removedList->head;
    while (removedList->cursor && removedList->cursor->data) {
        DeleteObject(removedList->cursor->data);
    }
}

// Frees the instance table and forgets the special entities.
static inline void ClearEntityInstances()
{
    Mem_Free_00580EF0(g_EntityInstances_00757520);
    g_NumEntityInstances_00757524 = 0;
    g_PlayerEntity_0075752C = nullptr;
    g_Hunter_00757530 = nullptr;
    g_Leader1_00757534 = nullptr;
    g_Leader2_00757538 = nullptr;
    g_Leader3_0075753C = nullptr;
    g_Leader4_00757540 = nullptr;
}

// Frees the entity name table and the map of attack animations (a heap-allocated std::vector).
static inline void ClearNamesAndAttackAnims()
{
    EntityNameHash_t_Clear_004ECA60(&g_EntityNameHash_00757638);
    AttackAnimMap_t* map = g_AttackAnimMap_00757550;
    g_NumEntityNames_00757554 = 0;
    if (map) {
        if (map->first) {
            Mem_Free_00580EF0(map->first);
        }
        map->first = nullptr;
        map->last = nullptr;
        AT(void*, map, 3 * sizeof(void*)) = nullptr;  // end of the capacity
        Mem_Free_00580EF0(map);
        g_AttackAnimMap_00757550 = nullptr;
    }
}

// Deletes all entities of the level but keeps type data, models and collision shapes, so that
// the level can be started again.
// @fn 0x004ECBB0 void()
extern "C" void DestroyLevelEntities_004ECBB0()
{
    DeleteAllEntities();
    ClearEntityInstances();
    ClearNamesAndAttackAnims();
}

static inline void* RestartList(PtrList_t* list)
{
    list->cursor = list->head;
    return list->cursor ? list->cursor->data : nullptr;
}

// Unlinks the entry the cursor is on and returns the one the cursor moves to.
static inline void* RemoveCurrent(PtrList_t* list)
{
    LinkedList_t_Remove_004EBA80(list, list->cursor);
    return list->cursor ? list->cursor->data : nullptr;
}

// Deletes all entities and everything loaded for them: models, type data, physics types,
// texture animations, entity sounds and collision shapes.
// @fn 0x004ECD90 void()
extern "C" void ShutdownEntities_004ECD90()
{
    DeleteAllEntities();
    ModelList_t_Unload_005BC330(&g_LevelModels_007575B4);
    ModelList_t_Unload_005BC330(&g_PlayerModels_007575A4);

    void* typeData = RestartList(&g_TypeDataList_00757604);
    while (typeData) {
        DeleteObject(typeData);
        typeData = RemoveCurrent(&g_TypeDataList_00757604);
    }

    void* physicsType = RestartList(&g_PhysicsTypeDataList_00757614);
    while (physicsType) {
        String_t_Dtor_005FDB40((String_t*)&((CPhysicsTypeData*)physicsType)->name);
        Mem_Free_00580EF0(physicsType);
        physicsType = RemoveCurrent(&g_PhysicsTypeDataList_00757614);
    }

    void* textureAnim = RestartList(&g_TextureAnims_0075758C);
    while (textureAnim) {
        String_t_Dtor_005FDB40((String_t*)&((TextureAnim_t*)textureAnim)->name);
        Mem_Free_00580EF0(textureAnim);
        textureAnim = RemoveCurrent(&g_TextureAnims_0075758C);
    }

    void* soundData = RestartList(&g_EntitySoundData_007575C4);
    while (soundData) {
        DeleteObject(soundData);
        soundData = RemoveCurrent(&g_EntitySoundData_007575C4);
    }

    void* archetype = RestartList(&g_CollisionArchetypes_00758650);
    while (archetype) {
        ColArchetype_t_Destructor_004D0CA0((ColArchetype_t*)archetype);
        Mem_Free_00580EF0(archetype);
        archetype = RemoveCurrent(&g_CollisionArchetypes_00758650);
    }

    ClearEntityInstances();
    g_Skybox_00757544 = nullptr;
    ClearNamesAndAttackAnims();
}

// Sets the defaults of an entity type. The class decides the bit it has in collision masks and,
// for some, the sound material.
// @fn 0x004ED3A0 eax(ecx,s0)
extern "C" CTypeData* CTypeData_Constructor_004ED3A0(CTypeData* self, uint32_t classId)
{
    const Vec4* zero = &g_ZeroVector_0076CAC0;

    self->vtable = (void**)vt_CTypeData_0065C40C;
    self->classId = classId;
    self->collisionMask = 1;
    String_t_String_t_005FDA60((String_t*)&self->name);
    self->hasModel = false;
    String_t_String_t_005FDA60((String_t*)&self->model);
    self->clump = nullptr;
    self->hasCollisionData = false;
    String_t_String_t_005FDA60((String_t*)&self->collisionData);
    self->colArchetype = nullptr;
    String_t_String_t_005FDA60((String_t*)&self->animationBlock);
    self->physicsTypeData = nullptr;
    AT(Vec4, self, 0x40) = *zero;
    self->stateSounds = nullptr;
    self->material = 0;
    self->lodDistance = 0.0f;
    self->numDamageLevels = 0;
    self->impulseLimit = 0.0f;
    self->hitPoints = 1000000;
    self->armourClass = 0;
    self->flags = 0;
    *(Vec4*)&self->lightAnchor = *zero;
    String_t_String_t_005FDA60((String_t*)&self->spawn);
    String_t_String_t_005FDA60((String_t*)&self->damageSpawn);
    *(Vec4*)&self->spawnPosition = *zero;
    *(Vec4*)&self->spawnVelocity = *zero;
    self->damageFx = 0;
    self->bndSphBoost = 0.0f;
    *(Vec4*)&self->boundCentre = *zero;
    *(Vec4*)&self->boundHalfExtents = *zero;
    self->cameraCollidable = false;
    AT(int32_t, self, 0x12C) = -1;  // envExecuteHeadExplodeType, an integer
    self->boundRadius = 0.0f;
    self->explodeOnDeath = false;
    self->envExecuteHeadSeverTime = -1.0f;
    self->envExecuteHeadExplodeTime = -1.0f;
    self->envExecuteFaceExpressionTime = -1.0f;
    String_t_String_t_005FDA60((String_t*)&self->explodedModel);
    String_t_String_t_005FDE50((String_t*)&self->explodePartModel, "");
    self->explodePartCount = 0;
    Vec4 noVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    *(Vec4*)&self->explodeVelocity = noVelocity;
    self->gasCanCreationTimeOfEnvexecObj = 1.5f;
    self->gasPuddleIncrement = 0.03f;
    self->depthoffset = 0.0f;
    String_t_String_t_005FDE50((String_t*)&self->attachEntityName, "");
    String_t_String_t_005FDE50((String_t*)&self->attachEntityToHelper, "");
    self->bndSphBoost = 1.0f;
    self->textureAnims = nullptr;

    self->lodDistance = 100.0f;
    memcpy((uint8_t*)self + 0x56, "0000", 5);  // four digits as text (?)
    self->impulseLimit = 100.0f;
    self->damageLevels[0] = 0;
    self->damageLevels[1] = 100;
    self->damageLevels[2] = 0;
    self->damageLevels[3] = 0;
    self->armourClass = 0;
    self->flags = 0;
    Vec4 lightAnchor = {0.0f, -4.0f, 0.0f, 0.0f};
    *(Vec4*)&self->lightAnchor = lightAnchor;

    switch (self->classId) {
        case 0x1:
            self->collisionMask = 0x1;
            break;
        case 0x3:
            self->collisionMask = 0x2;
            self->material = 0x1B;
            break;
        case 0x7:
            self->collisionMask = 0x4;
            self->material = 0x1B;
            break;
        case 0xF:
            self->collisionMask = 0x8;
            self->material = 0x1B;
            break;
        case 0x1F:
            self->collisionMask = 0x10;
            self->material = 0x1B;
            break;
        case 0x3F:
            self->collisionMask = 0x20;
            self->material = 0x1B;
            break;
        case 0x7F:
            self->collisionMask = 0x40;
            self->material = 0x1B;
            break;
        case 0x81:
            self->collisionMask = 0x80;
            break;
        case 0x181:
            self->collisionMask = 0x100;
            self->material = 3;
            break;
        case 0x20F:
            self->collisionMask = 0x200;
            self->material = 0x1B;
            break;
        case 0x401:
            self->collisionMask = 0x400;
            break;
        case 0x1001:
            self->collisionMask = 0x1000;
            break;
        case 0x3001:  // weapons share the bit of the other collectables
            self->collisionMask = 0x1000;
            self->material = 0x1C;
            break;
        case 0x7001:
            self->collisionMask = 0x4000;
            break;
        case 0x8001:
            self->collisionMask = 0x8000;
            break;
        case 0x10001:
            self->collisionMask = 0x10000;
            self->material = 3;
            break;
        case 0x20001:
            self->collisionMask = 0x20000;
            break;
        case 0x60001:
            self->collisionMask = 0x40000;
            self->material = 2;
            break;
        case 0xA0001:
            self->collisionMask = 0x80000;
            self->material = 3;
            break;
        case 0x100001:
            self->collisionMask = 0x100000;
            break;
        case 0x200001:
            self->collisionMask = 0x200000;
            self->material = 3;
            break;
        case 0x400001:
            self->collisionMask = 0x400000;
            break;
        case 0x1000001:
            self->collisionMask = 0x1000000;
            self->material = 0x1B;
            break;
        case 0x2000001:
            self->collisionMask = 0x2000000;
            break;
        case 0x4000001:
            self->collisionMask = 0x4000000;
            break;
        case 0x8000001:
            self->collisionMask = 0x8000000;
            break;
        case 0x20000001:
            self->collisionMask = 0x10000000;
            break;
        case 0x40000001:
            self->collisionMask = 0x20000000;
            break;
        case 0x80000001:
            self->collisionMask = 0x40000000;
            break;
    }

    Vec4 noSpawnOffset = {0.0f, 0.0f, 0.0f, 0.0f};
    *(Vec4*)&self->spawnPosition = noSpawnOffset;
    *(Vec4*)&self->spawnVelocity = noSpawnOffset;
    return self;
}

// Reads a line "HEAD_EXECUTEn <weapon type> <model>": the head shown after an execution with
// that weapon. There are four per weapon type.
static inline void ReadExecutedHead(CPedTypeData* self, String_t* weaponName, int32_t stage)
{
    CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, weaponName);
    int32_t weaponType = Collectable_TypeFromName_005250F0(weaponName);
    CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &self->strings_1AC[weaponType * 4 + stage]);
}

// Reads one field of a ped type from the .ini file; false when the key is not known.
// @fn 0x004EEF20 al(ecx,s0)
extern "C" bool CPedTypeData_ParseField_004EEF20(CPedTypeData* self, String_t* key)
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;
    bool known = true;
    String_t weaponName;
    String_t_String_t_005FDA60(&weaponName);

    if (String_t_Equals_005FDA80(key, "LOW_LOD_MODEL")) {
        CIniFileHandler_ReadString_0053B8F0(ini, &self->lowLodModel);
    } else if (String_t_Equals_005FDA80(key, "HEAD")) {
        CIniFileHandler_ReadString_0053B8F0(ini, &self->head);
    } else if (String_t_Equals_005FDA80(key, "HEAD_EXECUTE1")) {
        ReadExecutedHead(self, &weaponName, 0);
    } else if (String_t_Equals_005FDA80(key, "HEAD_EXECUTE2")) {
        ReadExecutedHead(self, &weaponName, 1);
    } else if (String_t_Equals_005FDA80(key, "HEAD_EXECUTE3")) {
        ReadExecutedHead(self, &weaponName, 2);
    } else if (String_t_Equals_005FDA80(key, "HEAD_EXECUTE4")) {
        ReadExecutedHead(self, &weaponName, 3);
    } else if (String_t_Equals_005FDA80(key, "SCARABLE")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->scarable);
    } else if (String_t_Equals_005FDA80(key, "HEAD_SELECTION")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->headSelection);
    } else if (String_t_Equals_005FDA80(key, "KO_TIME")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->koTime);
    } else if (String_t_Equals_005FDA80(key, "STUN_TIME")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->stunTime);
    } else if (String_t_Equals_005FDA80(key, "SNEAK_WALK_SPEED")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->sneakWalkSpeed);
    } else if (String_t_Equals_005FDA80(key, "SNEAK_RUN_SPEED")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->sneakRunSpeed);
    } else if (String_t_Equals_005FDA80(key, "WALK_SPEED")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->walkSpeed);
    } else if (String_t_Equals_005FDA80(key, "RUN_SPEED")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->runSpeed);
    } else if (String_t_Equals_005FDA80(key, "SPRINT_SPEED")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->sprintSpeed);
    } else if (String_t_Equals_005FDA80(key, "RUN_TIME")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->runTime);
    } else if (String_t_Equals_005FDA80(key, "MAX_ARM_DAMAGE")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->maxArmDamage);
    } else if (String_t_Equals_005FDA80(key, "MAX_LEG_DAMAGE")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->maxLegDamage);
    } else if (String_t_Equals_005FDA80(key, "BLOCK_DAMAGE")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->blockDamage);
    } else if (String_t_Equals_005FDA80(key, "WALKCYCLE_RFOOT")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->walkcycleRfoot);
    } else if (String_t_Equals_005FDA80(key, "WALKCYCLE_LFOOT")) {
        CIniFileHandler_ReadFloat_0053B260(ini, &self->walkcycleLfoot);
    } else if (String_t_Equals_005FDA80(key, "SKIN_TEX")) {
        // accepted, but no longer used
    } else if (String_t_Equals_005FDA80(key, "DOWNED_HIT_MAX")) {
        CIniFileHandler_ReadInt_0053B6D0(ini, &self->downedHitMax);
    } else {
        known = CCharacterTypeData_ParseField_004EED90((CCharacterTypeData*)self, key);
    }

    String_t_Dtor_005FDB40(&weaponName);
    return known;
}

// Whether the player's body is in one of the states during which the light is not sampled.
static inline bool KeepsLastLight(CPedBodyAnim_t* bodyAnim)
{
    if (CPedBodyAnim_t_IsStationaryState_007CD180(bodyAnim)) {
        return true;
    }
    switch (bodyAnim->currentState) {
        case 0:
        case 1:
        case 0xF:
        case 0x1B:
        case 0x1C:
        case 0x32:
        case 0x33:
        case 0x36:
        case 0x46:
            return true;
    }
    return false;
}

// Moves one ambient colour component an eighth of the way to its target.
static inline void BlendAmbient(float& ambient, const float& target)
{
    float difference = (float)((double)target - ambient);
    difference = (float)fabs(difference);
    if (difference > 0.001f) {
        ambient = (float)(ambient - ((double)ambient - target) * 0.125);
    }
}

// Samples the light where the character stands, works out how well lit it is (its own torch or
// muzzle flash and search lights count as fully lit), sends the enter/leave shadow events and
// blends the ambient colour the character is drawn with.
// @fn 0x004F67B0 void(ecx)
extern "C" void CCharacter_UpdateLighting_004F67B0(CCharacter* self)
{
    AT(float, self, 0x1D0) = 0.0f;
    AT(int32_t, self, 0x1CC) = 0;
    bool isPlayer = self->classFlags == kClassPlayer;

    bool sample = true;
    if (g_GameState_006D3834 == kGameStatePlaying && g_CutsceneRunning_0078D584 == 0) {
        // The dead and those in the air keep the light they had.
        sample = 0.0f < self->health && AT(int32_t, self->physics, 0x84) != 0;
    }
    if (sample) {
        int32_t triangle = self->groundTriangle;
        void* entityBelow = nullptr;
        if (!isPlayer || !KeepsLastLight((CPedBodyAnim_t*)((CPed*)self)->m_pBodyAnim)) {
            void* mesh = self->groundMesh;
            // +8 is the number of triangles
            bool onLevelGround = mesh && triangle >= 0 && triangle < AT(int32_t, mesh, 0x8);
            void* headPosition = CallThis<void*>(VFUNC(self, 0x74), self, (void*)nullptr, (int32_t)0);
            Vec4 out;
            Vec4 colour = *GetLightColourAt_005C1160(&out, headPosition, &entityBelow, 1, 5.0f);
            *(Vec4*)self->targetAmbientColour = colour;
            AT(void*, self, 0x13C) = onLevelGround ? nullptr : entityBelow;
        }
    }

    float* target = self->targetAmbientColour;
    // A component above 1 means there was no light to sample (?): stay as we are.
    if (1.0f < target[0] || 1.0f < target[2] || 1.0f < target[1]) {
        *(Vec4*)target = *(const Vec4*)&self->ambientColour;
    }

    float average = (float)(((double)target[1] + target[0] + target[2]) / 3.0);
    float level = AT(float, self, 0x1D0);
    level = average < level ? level : average;
    AT(float, self, 0x1D0) = level;
    float minimum = AT(float, self, 0x1D8);
    self->lightLevel = minimum < level ? level : minimum;

    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item) {
        bool muzzleLight = (((CEntity*)item)->classFlags & kClassWeapon) == kClassWeapon &&
                           CWeaponCollectable_IsMuzzleLightOn_00527B20((CWeaponCollectable*)item) != 0;
        if (CCollectable_IsLightConeEnabled_00527210(item) || muzzleLight) {
            self->lightLevel = (float)(g_DarkLightThreshold_00693878 + 1.0);
        }
    }

    if (isPlayer && g_DarkLightThreshold_00693878 > self->lightLevel) {
        if (IsSeenByAnySearchLight_005F95C0(self, 0.0f) || IsSeenByAnySearchLight_005F95C0(self, 0.7f) ||
            IsSeenByAnySearchLight_005F95C0(self, 1.5f)) {
            self->lightLevel = (float)(g_DarkLightThreshold_00693878 + 1.0);
        } else {
            CNavigation* navigation = (CNavigation*)((CAutoPed*)self)->navigation;
            GraphNode_t* node = (GraphNode_t*)navigation->m_pCurrentNode;
            if (node && g_DarkLightThreshold_00693878 <= GraphNode_t_GetLight_00414D80(node)) {
                // The level marks this place as lit: just above the threshold.
                self->lightLevel = (float)(g_DarkLightThreshold_00693878 + (double)0.01f);
            }
        }
    }

    cAI_Manager_t* aiManager = (cAI_Manager_t*)g_AiManager_006E5F78;
    if (g_DarkLightThreshold_00693878 > self->lightLevel) {
        if (!self->isInShadow) {
            self->isInShadow = 1;
            TriggerEntityEvent_005DFCC0(self, kEventEnteredShadow);
        }
        if ((self->classFlags & kClassPlayer) == kClassPlayer) {
            if (!cAI_Manager_t_GetNearestThreatPosition_0042F7D0(aiManager) && g_InDangerTimeRunning_00698674) {
                SetLastTime_005B3180();
                g_InDangerTimeRunning_00698674 = 0;
            }
            TriggerHealthBarState2_0053E110();
        }
    } else if (self->isInShadow) {
        self->isInShadow = 0;
        TriggerEntityEvent_005DFCC0(self, kEventLeftShadow);
        if ((self->classFlags & kClassPlayer) == kClassPlayer && !g_InDangerTimeRunning_00698674) {
            g_InDangerTimeRunning_00698674 = 1;
            UpdateTime_005B3750();
        }
    }
    if (!g_InDangerTimeRunning_00698674 && cAI_Manager_t_GetNearestThreatPosition_0042F7D0(aiManager)) {
        g_InDangerTimeRunning_00698674 = 1;
        UpdateTime_005B3750();
    }

    BlendAmbient(self->ambientColour.x, target[0]);
    BlendAmbient(self->ambientColour.y, target[1]);
    BlendAmbient(self->ambientColour.z, target[2]);
}
