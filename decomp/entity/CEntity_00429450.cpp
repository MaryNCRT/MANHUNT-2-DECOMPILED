// Basic CEntity operations (flags, health, contacts, physics, animation, linked waypoints),
// entity creation by name, and the constructors and destructors of a few type data classes.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHeadTypeData.h"
#include "mh2/classes/CPedSoundData.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CShotEntity.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextureAnim_t.h"
#include "mh2/classes/World_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/neo_EntityFadeController.h"

extern "C" {
extern uint8_t vt_CPedHeadTypeData_0065BBD8[];
extern int32_t g_GameState_006D3834;  // 1 while playing (?)
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern float g_FrameTime_006ECE68;
extern CPlayer* g_Player_00789490;
extern int32_t g_SphereContactsAveraged_00705148;  // the average is worked out once per set of contacts
extern Vec4 g_AverageContactNormal_007051C0;
extern float g_GridMinX_007064F8;
extern float g_GridMinZ_007064FC;
extern float g_GridCellsPerUnitZ_00706500;
extern float g_GridCellsPerUnitX_00706504;

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void* String_t_String_t_005FDA60(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);

// @abi 0x004ED3A0 void(ecx,s0)
void CTypeData_Constructor_004ED3A0(CTypeData* self, int32_t classId);
// @abi 0x004F28C0 void(ecx)
void CTypeData_Destructor_004F28C0(void* self);
void CCollectableTypeData_Destructor_004E07B0(CCollectableTypeData* self);
// @abi 0x0052FB40 void(ecx)
void CShotEntity_Destructor_0052FB40(CShotEntity* self);
void* CPedSoundData_Constructor_004F26D0(CPedSoundData* self, word_t classId);

word_t cDMAudio_CreateEntity_004C53D0(word_t kind, word_t entity);
word_t cDMAudio_SetEntityStatus_004C53F0(word_t soundEntity, word_t status);

// @abi 0x00410435 eax(s0)
CTypeData* FindTypeData_00410435(const char* name);
// @abi 0x004E12A0 eax(s0)
CEntity* CreateEntity_004E12A0(CTypeData* typeData);
void CEntity_SetName_004E1D10(CEntity* self, const char* name);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(void* entity, int32_t event);

word_t FxSystem_t_Kill_0057D780(FxSystem_t* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
void Frame_t_MarkDirty_005C0820(Frame_t* self);

// @abi 0x004D0DF0 void(ecx,s0)
void CColData_SetMatrix_004D0DF0(CColData* self, Matrix* matrix);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004DB590 eax()
int32_t HasSphereContacts_004DB590();
// @abi 0x004DBAC0 void()
void AverageSphereContacts_004DBAC0();

word_t cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, void* entity);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);

// @abi 0x004AC860 void(ecx,s0,s1,s2)
void CAnimBlendClumpData_t_UpdateAnims_004AC860(void* self, Hierarchy_t* hierarchy, float timeStep, int32_t a3);
// @abi 0x004CD580 void(ecx)
void CAnimBlendClumpData_t_UnlinkAll_004CD580(void* self);
// @abi 0x004AAEF0 eax(ecx,s0,s1,s2,s3)
int32_t CAnimBlendAssociation_ProcessEvents_004AAEF0(void* self, CEntity* entity, int32_t a2, int32_t a3, int32_t a4);
// @abi 0x007D1270 void(s0)
void QueueAnimDelete_007D1270(void* association);

// @abi 0x005216F0 void()
void UpdateAllHuntersNav_005216F0();
// @abi 0x0041E8E0 eax(s0,s1,s2,s3)
int32_t Graph_ConnectNodes_0041E8E0(GraphNode_t* from, GraphNode_t* to, int32_t flags, int32_t bothWays);
// @abi 0x004171E0 eax(s0)
GraphNode_t* Graph_FindNodeByName_004171E0(const char* name);

void* EntityFadeController_EntityFadeController_00584040(neo_EntityFadeController* self, word_t entity);
}

static const uint32_t kPlayerClass = 0x20F;
static const int32_t kHitShapeIgnored = 0xC;
static const int32_t kHitEntity = 8;

// The two graph nodes whose connection an entity (a door, say) can switch on and off.
struct LinkedWaypoints {
    GraphNode_t* first;
    GraphNode_t* second;
};

// Destroys an array of strings, last one first.
static void DestroyStrings(String_t* strings, int32_t count)
{
    for (int32_t i = count - 1; i >= 0; i--) {
        String_t_Dtor_005FDB40(&strings[i]);
    }
}

// Sets or clears the given bits of the entity's flags.
// @fn 0x00429450 void(ecx,s0,s1)
extern "C" void CEntity_SetFlags74_00429450(CEntity* self, uint32_t mask, int32_t set)
{
    if (set != 0) {
        self->flags |= mask;
    } else {
        self->flags &= ~mask;
    }
}

// True in the body states 22 to 26.
// @fn 0x00402680 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsInState22To26_00402680(CPedBodyAnim_t* self)
{
    return self->currentState >= 22 && self->currentState <= 26;
}

// True in body state 13 when its animation is one of 0x366 to 0x369.
// @fn 0x0042B750 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsState13Anim366To369_0042B750(CPedBodyAnim_t* self)
{
    return self->currentState == 13 && self->animIds[13] >= 0x366 && self->animIds[13] <= 0x369;
}

// True in body state 13 when its animation is 0x36A or 0x36B.
// @fn 0x007B9F60 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsState13Anim36ATo36B_007B9F60(CPedBodyAnim_t* self)
{
    return self->currentState == 13 && self->animIds[13] >= 0x36A && self->animIds[13] <= 0x36B;
}

// The frame's world matrix, brought up to date first if its hierarchy has changed.
// @fn 0x0044FB40 eax(ecx)
extern "C" Matrix* GetSyncedMatrix_0044FB40(Frame_t* self)
{
    if (self->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(self);
    }
    return &self->world;
}

// @fn 0x004DFC80 void(ecx)
extern "C" void CPedTypeData_Destructor_004DFC80(CPedTypeData* self)
{
    DestroyStrings(&AT(String_t, self, 0x13C4), 3);
    DestroyStrings(&AT(String_t, self, 0x1AC), 0x23C);
    String_t_Dtor_005FDB40((String_t*)&self->head);
    String_t_Dtor_005FDB40((String_t*)&self->lowLodModel);
    String_t_Dtor_005FDB40((String_t*)&self->voice);
    CTypeData_Destructor_004F28C0(self);
}

// @fn 0x004DFCF0 void(ecx)
extern "C" void CUseableTypeData_Destructor_004DFCF0(CUseableTypeData* self)
{
    String_t_Dtor_005FDB40((String_t*)&self->collectableAnim);
    String_t_Dtor_005FDB40((String_t*)&self->useableOffAnim);
    String_t_Dtor_005FDB40((String_t*)&self->useableAnim);
    DestroyStrings(&AT(String_t, self, 0x198), 3);
    CTypeData_Destructor_004F28C0(self);
}

// Allocates an empty texture animation; null when out of memory.
// @fn 0x004DFEA0 eax()
extern "C" TextureAnim_t* TextureAnim_t_Create_004DFEA0()
{
    TextureAnim_t* anim = (TextureAnim_t*)Mem_Alloc_00580ED0(0x1C);
    if (anim == nullptr) {
        return nullptr;
    }
    String_t_String_t_005FDA60((String_t*)&anim->name);
    anim->delay = 0.0f;
    anim->pingpong = 0;
    anim->stepX = 0.0f;
    anim->randomOffset = 0;
    anim->stepY = 0.0f;
    return anim;
}

// Creates the sound data for an entity class name; only hunters and peds have any.
// @fn 0x004DFEE0 eax(s0)
extern "C" void* CreateEntitySoundData_004DFEE0(String_t* className)
{
    if (String_t_Equals_005FDA80(className, "EC_HUNTER") || String_t_Equals_005FDA80(className, "EC_PED")) {
        CPedSoundData* soundData = (CPedSoundData*)Mem_Alloc_00580ED0(0x10);
        if (soundData == nullptr) {
            return nullptr;
        }
        return CPedSoundData_Constructor_004F26D0(soundData, 7);
    }
    // The message is built but never shown.
    char message[80];
    sprintf(message, "Unrecognised entity sound data class : %s \n", className->text);
    return nullptr;
}

// Gives the entity an entry in the audio system and switches it on.
// @fn 0x004E0450 void(s0)
extern "C" void RegisterEntitySound_004E0450(CEntity* entity)
{
    int32_t soundEntity = (int32_t)cDMAudio_CreateEntity_004C53D0(1, (word_t)entity);
    entity->soundEntityId = soundEntity;
    if (soundEntity >= 0) {
        cDMAudio_SetEntityStatus_004C53F0(soundEntity, 1);
    }
}

// @fn 0x004E0480 eax(ecx,s0:b)
extern "C" void* CTypeData_DeletingDtor_004E0480(CTypeData* self, uint8_t deleteFlags)
{
    CTypeData_Destructor_004F28C0(self);
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x004E04A0 eax(ecx,s0)
extern "C" void* CPedHeadTypeData_Constructor_004E04A0(CPedHeadTypeData* self, int32_t classId)
{
    CTypeData_Constructor_004ED3A0(self, classId);
    self->vtable = (void**)vt_CPedHeadTypeData_0065BBD8;
    String_t_String_t_005FDA60((String_t*)&self->lowLodModel);
    String_t_String_t_005FDA60((String_t*)&self->mask);
    self->maskSelection = 0;
    self->explodeable = 0;
    String_t_String_t_005FDA60((String_t*)&self->explodeBitModel1);
    String_t_String_t_005FDA60((String_t*)&self->explodeBitModel2);
    String_t_String_t_005FDA60((String_t*)&self->explodeBitModel3);
    String_t_String_t_005FDA60((String_t*)&self->explodeBitModel4);
    String_t* strings = &AT(String_t, self, 0x1B4);
    for (int32_t i = 0; i < 3; i++) {
        String_t_String_t_005FDA60(&strings[i]);
    }
    AT(int32_t, self, 0x1DC) = 1;
    return self;
}

// @fn 0x004E0540 void(ecx)
extern "C" void CPedHeadTypeData_Destructor_004E0540(CPedHeadTypeData* self)
{
    DestroyStrings(&AT(String_t, self, 0x1B4), 3);
    String_t_Dtor_005FDB40((String_t*)&self->explodeBitModel4);
    String_t_Dtor_005FDB40((String_t*)&self->explodeBitModel3);
    String_t_Dtor_005FDB40((String_t*)&self->explodeBitModel2);
    String_t_Dtor_005FDB40((String_t*)&self->explodeBitModel1);
    String_t_Dtor_005FDB40((String_t*)&self->mask);
    String_t_Dtor_005FDB40((String_t*)&self->lowLodModel);
    CTypeData_Destructor_004F28C0(self);
}

// @fn 0x004E05B0 eax(ecx,s0:b)
extern "C" void* CPedHeadTypeData_DeletingDtor_004E05B0(CPedHeadTypeData* self, uint8_t deleteFlags)
{
    CPedHeadTypeData_Destructor_004E0540(self);
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x004E0800 eax(ecx,s0:b)
extern "C" void* CCollectableTypeData_DeletingDtor_004E0800(CCollectableTypeData* self, uint8_t deleteFlags)
{
    CCollectableTypeData_Destructor_004E07B0(self);
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x004E08E0 eax(ecx,s0:b)
extern "C" void* CShotEntity_DeletingDtor_004E08E0(CShotEntity* self, uint8_t deleteFlags)
{
    CShotEntity_Destructor_0052FB40(self);
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Creates an entity of the named type and gives it a name. Null if the type is unknown.
// @fn 0x004E18E0 eax(s0,s1)
extern "C" CEntity* CreateEntityByName_004E18E0(const char* name, const char* typeName)
{
    if (typeName == nullptr) {
        return nullptr;
    }
    CTypeData* typeData = FindTypeData_00410435(typeName);
    if (typeData == nullptr) {
        return nullptr;
    }
    CEntity* entity = CreateEntity_004E12A0(typeData);
    if (entity != nullptr) {
        CEntity_SetName_004E1D10(entity, name);
    }
    return entity;
}

// Creates a named entity and places it at the given matrix.
// @fn 0x004E1920 eax(s0,s1,s2)
extern "C" CEntity* CreateEntityAt_004E1920(const char* name, const char* typeName, Matrix* matrix)
{
    CEntity* entity = CreateEntityByName_004E18E0(name, typeName);
    if (entity != nullptr) {
        CallThis<void>(VFUNC(entity, 0x44), entity, matrix, 0);
    }
    return entity;
}

// Name of the type to spawn when the entity is damaged, or null if there is none.
// @fn 0x004E1950 eax(ecx)
extern "C" char* CTypeData_GetDamageSpawnName_004E1950(CTypeData* self)
{
    return self->damageSpawnLen != 0 ? self->damageSpawn : nullptr;
}

// Clears the given flag bits if all of them are set, otherwise sets them all.
// @fn 0x004E1990 void(ecx,s0)
extern "C" void CEntity_ToggleFlags_004E1990(CEntity* self, uint32_t mask)
{
    if ((self->flags & mask) != mask) {
        self->flags |= mask;
    } else {
        self->flags &= ~mask;
    }
}

// Forgets an effect attached to the entity, without stopping it.
// @fn 0x004E1A10 void(ecx,s0)
extern "C" void CEntity_RemoveDecal_004E1A10(CEntity* self, void* decal)
{
    for (int32_t i = 0; i < 16; i++) {
        if (self->decals[i] == decal) {
            self->decals[i] = nullptr;
        }
    }
}

// Kills every effect attached to the entity.
// @fn 0x004E1A40 void(ecx)
extern "C" void CEntity_RemoveAllDecals_004E1A40(CEntity* self)
{
    for (int32_t i = 0; i < 16; i++) {
        if (self->decals[i] != nullptr) {
            FxSystem_t_Kill_0057D780((FxSystem_t*)self->decals[i]);
            self->decals[i] = nullptr;
        }
    }
}

// Points the collision data, the physics and the entity at the matrix of the current clump.
// @fn 0x004E1C80 void(ecx)
extern "C" void CEntity_RefreshMatrixPointers_004E1C80(CEntity* self)
{
    Clump_t* clump = (Clump_t*)self->clump;
    if (self->collisionObject != nullptr) {
        CColData_SetMatrix_004D0DF0((CColData*)self->collisionObject, &clump->rootFrame->local);
    }
    if (self->physics != nullptr) {
        ((CPointMassPhysics*)self->physics)->entityMatrix = &clump->rootFrame->local;
    }
    if (clump != nullptr) {
        self->matrix = &clump->rootFrame->local;
        Frame_t_MarkDirty_005C0820(clump->rootFrame);
    } else {
        self->matrix = nullptr;
    }
}

// Forces the entity visible (which also drops clump flag bits 0 and 1), or stops forcing it.
// @fn 0x004E1CE0 void(ecx,s0:b)
extern "C" void CEntity_SetForceVisible_004E1CE0(CEntity* self, bool force)
{
    if (force) {
        self->clumpFlags = (self->clumpFlags & 0xFC) | 4;
    } else {
        self->clumpFlags &= 0xFB;
    }
}

// Changes the health of an entity that is not dead yet; (almost) zero kills it.
// @fn 0x004E1D20 void(ecx,s0)
extern "C" void CEntity_SetHealth_004E1D20(CEntity* self, float health)
{
    if (self->health < 0.0f) {
        return;  // already dead
    }
    if ((self->classFlags & 0x1F) == 0x1F && health != self->health) {
        word_t aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, self);
        if (aiEntity != 0) {
            AT(int32_t, aiEntity, 0x298) = 1;
        }
    }
    if (!(health <= 0.0001f)) {
        self->health = health;
        return;
    }
    self->health = -1.0f;
    if (self->classFlags == kPlayerClass && AT(uint8_t, self, 0x1120) != 0) {
        return;
    }
    CallThis<void>(VFUNC(self, 0x58), self, 0);
}

// Marks a contact as ignored when either side wants to ignore the other, or when their
// type and entity flags rule out a collision.
// @fn 0x004E1DE0 void(ecx,s0)
extern "C" void CEntity_FilterContact_004E1DE0(CEntity* self, ColResult_t* contact)
{
    if (contact->hitShapeType == kHitShapeIgnored) {
        return;
    }
    if (contact->hitKind != kHitEntity) {
        if (CallThis<int32_t>(VFUNC(self, 0x68), self, contact, (CEntity*)nullptr) != 0) {
            contact->hitShapeType = kHitShapeIgnored;
        }
        return;
    }

    CEntity* other = contact->entity;
    if (CallThis<int32_t>(VFUNC(self, 0x68), self, contact, other) != 0 ||
        CallThis<int32_t>(VFUNC(other, 0x68), other, contact, self) != 0) {
        contact->hitShapeType = kHitShapeIgnored;
    }

    bool selfFlagged = (((CTypeData*)self->typeData)->flags & 0x10000) != 0;
    bool otherFlagged = (((CTypeData*)other->typeData)->flags & 0x10000) != 0;
    if ((selfFlagged && (other->flags & 0x1800000) != 0) ||
        (otherFlagged && (self->flags & 0x1800000) != 0) ||
        (selfFlagged && otherFlagged)) {
        contact->hitShapeType = kHitShapeIgnored;
    }
}

// Counts the times the entity could not move. From the 8th on it counts as stuck (returns 1),
// and the third stuck time stops its physics. Rigid bodies are also handed the average contact
// normal (vtable +10), but that method is an empty stub in every physics class.
// @fn 0x004E2020 eax(ecx)
extern "C" int32_t CEntity_OnPhysicsStuck_004E2020(CEntity* self)
{
    self->blockedCount++;
    if (self->blockedCount < 8) {
        return 0;
    }
    self->flags |= 0x1000;
    self->stuckCount++;

    if (HasSphereContacts_004DB590() != 0) {
        CPointMassPhysics* physics = (CPointMassPhysics*)self->physics;
        int32_t physicsClass = AT(int32_t, physics->typeData, 4);
        if (physicsClass == 1 || physicsClass == 2 || physicsClass == 4 || physicsClass == 5) {
            if (g_SphereContactsAveraged_00705148 == 0) {
                AverageSphereContacts_004DBAC0();
                g_SphereContactsAveraged_00705148 = 1;
            }
            CallThis<void>(VFUNC(self->physics, 0x10), self->physics, &g_AverageContactNormal_007051C0);
        }
    }
    if (self->stuckCount >= 3) {
        CallThis<void>(VFUNC(self->physics, 0x44), self->physics);
        self->flags &= ~0x1000u;
        self->stuckCount = 0;
    }
    return 1;
}

// Advances the entity's current animation by one frame and handles its events.
// @fn 0x004E20E0 void(ecx)
extern "C" void CEntity_UpdateAnimation_004E20E0(CEntity* self)
{
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->currentAnim;
    if (anim == nullptr || (anim->flags & 1) == 0 || (self->flags & 0x11) == 0) {
        return;
    }
    float timeStep = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    Clump_t* clump = (Clump_t*)self->clump;
    CAnimBlendClumpData_t_UpdateAnims_004AC860(clump->extraData, clump->hierarchy, timeStep, 1);
    CAnimBlendAssociation_ProcessEvents_004AAEF0(self->currentAnim, self, 1, 1, 0);
}

// Index of the first free slot for an attached effect, or -1.
// @fn 0x004E2150 eax(ecx)
extern "C" int32_t CEntity_FindFreeDecalSlot_004E2150(CEntity* self)
{
    for (int32_t i = 0; i < 16; i++) {
        if (self->decals[i] == nullptr) {
            return i;
        }
    }
    return -1;
}

// Moves the physics body on, then collides the entity and lets it respond (vtable +70).
// Returns that response, or 1 when there was nothing to do.
// @fn 0x004E2170 eax(ecx,s0)
extern "C" int32_t CEntity_UpdatePhysics_004E2170(CEntity* self, word_t a1)
{
    if (g_GameState_006D3834 != 1 || AT(uint8_t, g_Player_00789490, 0x1040) != 0) {
        return 1;
    }
    CPointMassPhysics* physics = (CPointMassPhysics*)self->physics;
    if (physics == nullptr || physics->isAwake == 0) {
        return 1;
    }
    CallThis<void>(VFUNC(physics, 0x20), physics);

    // The step may have put the body to sleep.
    if (self->collisionObject == nullptr || ((CPointMassPhysics*)self->physics)->isAwake == 0) {
        return 1;
    }
    CColData_UpdateFromMatrix_004D1FE0((CColData*)self->collisionObject);
    if (self->classFlags == 0x100001) {
        AT(uint8_t, self->collisionObject, 0x34) = 1;
    }
    CallThis<void>(VFUNC(self->collisionObject, 4), self->collisionObject, self, 0);
    return CallThis<int32_t>(VFUNC(self, 0x70), self, a1);
}

// Whether a contact with another entity should be ignored: types with flag 0x10000 pass
// through peds that have fallen or are dying. Types with flag 0x400000 mark the contact noResponse.
// @fn 0x004E2200 eax(ecx,s0,s1)
extern "C" int32_t CEntity_ShouldIgnoreContact_004E2200(CEntity* self, ColResult_t* contact, CEntity* other)
{
    if (other == nullptr) {
        return 0;
    }
    if (((CTypeData*)self->typeData)->flags & 0x400000) {
        contact->noResponse = 1;
    }
    if ((((CTypeData*)self->typeData)->flags & 0x10000) != 0 && (other->classFlags & 7) == 7 &&
        CPedBodyAnim_t_IsFallenOrDying_00427261((CPedBodyAnim_t*)((CPed*)other)->m_pBodyAnim) != 0) {
        return 1;
    }
    return 0;
}

// Puts the entity in a level sector and links its clump to that sector's world.
// @fn 0x004E2260 void(ecx,s0)
extern "C" void CEntity_SetSector_004E2260(CEntity* self, StreamedLevelSector* sector)
{
    self->sectorId = sector->sectorIndex;
    Clump_t* clump = (Clump_t*)self->clump;
    void* world = sector->secondWorld;
    if (clump->rootFrame != nullptr) {
        AT(void*, clump, 4) = world;
    }
}

// Selects the damage state, unless it is locked (flag 0x40). Returns whether it was set.
// @fn 0x004E22A0 eax(ecx,s0)
extern "C" int32_t CEntity_SetDamageState_004E22A0(CEntity* self, int32_t state)
{
    if (self->flags & 0x40) {
        return 0;
    }
    self->useLowDetail = state;
    return 1;
}

// Remembers the two graph nodes this entity connects; only the first call counts.
// @fn 0x004E22D0 void(ecx,s0,s1)
extern "C" void CEntity_SetLinkedWaypoints_004E22D0(CEntity* self, GraphNode_t* first, GraphNode_t* second)
{
    if (self->linkedWaypoints == nullptr) {
        LinkedWaypoints* link = (LinkedWaypoints*)Mem_Alloc_00580ED0(sizeof(LinkedWaypoints));
        self->linkedWaypoints = link;
        link->first = first;
        link->second = second;
    }
}

// Switches the connection between the entity's two graph nodes: both ways without a name,
// or only the way that starts at the named node.
// @fn 0x004E2310 eax(ecx,s0,s1)
extern "C" int32_t CEntity_SwitchLinkedWaypoints_004E2310(CEntity* self, int32_t flags, const char* fromName)
{
    if (self->linkedWaypoints == nullptr) {
        return 0;
    }
    UpdateAllHuntersNav_005216F0();

    GraphNode_t* from;
    GraphNode_t* to;
    int32_t bothWays;
    if (fromName == nullptr) {
        LinkedWaypoints* link = (LinkedWaypoints*)self->linkedWaypoints;
        from = link->first;
        to = link->second;
        bothWays = 1;
    } else {
        GraphNode_t* node = Graph_FindNodeByName_004171E0(fromName);
        if (node == nullptr) {
            return 0;
        }
        LinkedWaypoints* link = (LinkedWaypoints*)self->linkedWaypoints;
        if (node == link->first) {
            from = link->first;
            to = link->second;
        } else if (node == link->second) {
            from = link->second;
            to = link->first;
        } else {
            return 0;
        }
        bothWays = 0;
    }
    int32_t result = Graph_ConnectNodes_0041E8E0(from, to, flags, bothWays);
    UpdateAllHuntersNav_005216F0();
    return result;
}

// Sets or clears flag 0x10000; the script hears event 0x10 when it becomes set.
// @fn 0x004E23A0 void(ecx,s0)
extern "C" void CEntity_SetScriptFlag10000_004E23A0(CEntity* self, int32_t set)
{
    if (set != 0) {
        if ((self->flags & 0x10000) == 0) {
            TriggerEntityEvent_005DFCC0(self, 0x10);
        }
        self->flags |= 0x10000;
    } else {
        self->flags &= ~0x10000u;
    }
}

// Sets or clears flag 0x40000; the script hears event 0x13 when it becomes set.
// @fn 0x004E23E0 void(ecx,s0)
extern "C" void CEntity_SetScriptFlag40000_004E23E0(CEntity* self, int32_t set)
{
    if (set != 0) {
        if ((self->flags & 0x40000) == 0) {
            TriggerEntityEvent_005DFCC0(self, 0x13);
        }
        self->flags |= 0x40000;
    } else {
        self->flags &= ~0x40000u;
    }
}

// Unlinks all animations from the clump. The current one becomes the previous one, and the
// old previous one is queued for deletion.
// @fn 0x004E2420 void(ecx)
extern "C" void CEntity_StopAnimation_004E2420(CEntity* self)
{
    CAnimBlendClumpData_t_UnlinkAll_004CD580(((Clump_t*)self->clump)->extraData);
    if (self->currentAnim != nullptr) {
        if (self->previousAnim != nullptr) {
            QueueAnimDelete_007D1270(self->previousAnim);
        }
        self->previousAnim = self->currentAnim;
    }
}

// Gives the entity a fade controller if it has none.
// @fn 0x004E2470 void(ecx)
extern "C" void CEntity_CreateFadeController_004E2470(CEntity* self)
{
    if (self->fadeController != nullptr) {
        return;
    }
    neo_EntityFadeController* controller = (neo_EntityFadeController*)Mem_Alloc_00580ED0(0x1C);
    if (controller != nullptr) {
        controller = (neo_EntityFadeController*)EntityFadeController_EntityFadeController_00584040(controller, (word_t)self);
    }
    self->fadeController = controller;
}

// Fits the 32 by 32 entity grid to the world's bounding box.
// @fn 0x004E26F0 void(s0)
extern "C" void Grid_SetBounds_004E26F0(World_t* world)
{
    g_GridCellsPerUnitX_00706504 = (float)(32.0 / ((double)world->boxMax[0] - world->boxMin[0]));
    g_GridCellsPerUnitZ_00706500 = (float)(32.0 / ((double)world->boxMax[2] - world->boxMin[2]));
    g_GridMinX_007064F8 = world->boxMin[0];
    g_GridMinZ_007064FC = world->boxMin[2];
}
