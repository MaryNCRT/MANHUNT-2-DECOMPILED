// Entity base class, second part: clump and LOD set-up, sector and grid membership, the static,
// dynamic, collectable and removed lists, damage, and the helpers that load the level's entities.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LinkedListIterator_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/String_t.h"

enum EntityFlags : uint32_t {
    kEntityRemoved = 0x2,
    kEntityForcedRender = 0x10,
    kEntityRemovalQueued = 0x20,  // (?)
    kEntityInvulnerable = 0x100,  // (?)
    kEntityDynamic = 0x400,
    kEntityGridExcluded = 0x800,
    kEntityKeepPhysics = 0x8000,  // (?)
    kEntityForceRenderRequested = 0x200000,
    kEntityKilled = 0x2000000,
    kEntityInCollectableList = 0x8000000,
    kEntityInRemovedList = 0x10000000,
};

enum { kGridSize = 32, kEntityInstBufferSize = 0x4B000 };

// One cell of the entity grid: a std::vector<CEntity*>.
struct EntityGridCell {
    uint32_t unk_0;
    CEntity** begin;
    CEntity** end;
    CEntity** capacityEnd;
    uint32_t unk_10[2];
};
MH2_SIZE(EntityGridCell, 0x18);

// A checked std::vector iterator.
struct EntityGridIterator {
    EntityGridCell* container;
    CEntity** position;
};
MH2_SIZE(EntityGridIterator, 0x8);

// What AtomicCb_FindByFrame looks for, and what it found.
struct AtomicSearch {
    Frame_t* frame;
    Atomic_t* atomic;
};
MH2_SIZE(AtomicSearch, 0x8);

typedef Atomic_t* (*AtomicCallback)(Atomic_t* atomic, void* data);

extern "C" {
extern int32_t g_FrameCounter_00697ED4;  // (?)
extern Frame_t** g_EntityLight_00788BEC;  // a light object; its first word is its frame
extern void* g_ActiveLightList_00706508;
extern int32_t g_ActiveLightsPresent_0070650C;
extern EntityGridCell g_EntityGrid_00706520[kGridSize * kGridSize];
extern uint8_t g_EntityInstBuffer_0070C520[kEntityInstBufferSize];
extern void* g_AttackAnimMap_00757550;
extern ModelList_t g_LevelModels_007575B4;
extern PtrList_t g_RemovedEntities_007575DC;
extern PtrList_t g_StaticEntities_007575EC;
extern PtrList_t g_TypeDataList_00757604;
extern PtrList_t g_DynamicEntities_00757624;
extern String_t g_PathBuffer_00758638;
extern PtrList_t g_Collectables_00758640;
extern String_t g_0075960C;
extern String_t g_0075965C;

// @abi 0x005C31C0 eax(s0:b)
void* GetWorld_005C31C0(bool mainWorld);
// @abi 0x005CEC40 al(ecx,s0,s1)
bool World_t_IsEntityVisible_005CEC40(void* self, uint32_t sectorMask, CEntity* entity);
// @abi 0x005C3BE0 eax(s0)
StreamedLevelSector* GetWorldSectorData_005C3BE0(int32_t sectorId);
// @abi 0x005CC310 void(s0)
void Sub_005CC310(Clump_t* clump);

// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec4* axis, float degrees);
// @abi 0x0057FAB0 void(ecx,s0)
void Quat_ToMatrix_0057FAB0(const Quat* self, Matrix* out);
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);

void* Clump_t_Clone_005BC110(Clump_t* self);
// @abi 0x005BC140 void(s0)
void Clump_t_Destroy_005BC140(Clump_t* clump);
// @abi 0x005BBC40 eax(ecx,s0,s1)
void* Clump_t_ForAllAtomics_005BBC40(Clump_t* self, AtomicCallback callback, void* data);
// @abi 0x005BBF90 void(ecx)
void Clump_t_ForAllAtomicsNoOp_005BBF90(Clump_t* clump);
// @abi 0x005B6EE0 void(ecx,s0)
void Atomic_t_SetFrame_005B6EE0(Atomic_t* self, Frame_t* frame);
void Frame_t_MarkDirty_005C0820(Frame_t* self);
void* Frame_t_GetName_005C07A0(Frame_t* self);
// @abi 0x005CA4C0 void(s0)
void TextureDictionary_t_SetCurrent_005CA4C0(TextureDictionary_t* dictionary);
// @abi 0x005BC3D0 void(ecx,s0,s1)
void ModelList_t_Load_005BC3D0(ModelList_t* self, const char* first, const char* second);
// Only stores its argument at +4; the original shares this body between many classes.
void cAI_Goal_t_SetField04_0045EB20(void* self, word_t value);

// @abi 0x004E1C80 void(ecx)
void CEntity_RefreshMatrixPointers_004E1C80(CEntity* self);
// @abi 0x004E1CE0 void(ecx,s0:b)
void CEntity_SetForceVisible_004E1CE0(CEntity* self, bool visible);
// @abi 0x004E1D20 void(ecx,s0)
void CEntity_SetHealth_004E1D20(CEntity* self, float health);
int32_t CEntity_GetClassId_004E1DB0(CEntity* self);
// @abi 0x004E2260 void(ecx,s0)
void CEntity_SetSector_004E2260(CEntity* self, StreamedLevelSector* sector);
// @abi 0x004E2460 void()
void ResetActiveLights_004E2460();
// @abi 0x004E24B0 void(s0,s1,s2,s3,s4)
void Grid_GetCellRange_004E24B0(const Vec3* sphere, int32_t* minX, int32_t* minZ, int32_t* maxX, int32_t* maxZ);
// @abi 0x004E34D0 eax(ecx)
StreamedLevelSector* CEntity_FindSector_004E34D0(CEntity* self);
// @abi 0x004E39A0 void(ecx,s0,s1)
void BuildSkinBoneBoxesThunk_004E39A0(CEntity* self, Clump_t* clump, int32_t a2);
// @abi 0x004E7110 void(ecx,s0:b)
void CEntity_UpdateLod_004E7110(CEntity* self, bool quiet);
// @abi 0x004E79A0 void(ecx)
void CEntity_Destructor_004E79A0(CEntity* self);
// @abi 0x004E8280 void(ecx)
void CEntity_UpdateSectorAndGrid_004E8280(CEntity* self);
uint8_t IsEntityRemovalEnabled_004E9090();
// @abi 0x004E9340 void(s0)
void SetupEntityLods_004E9340(CEntity* entity);
// @abi 0x004ED190 void(s0)
void UnregisterEntityName_004ED190(CEntity* entity);
// @abi 0x004EF430 void(ecx,s0)
void CPedTypeData_SetAttackAnimMap_004EF430(void* typeData, void* value);
// @abi 0x004D30A0 void(ecx,s0)
void CColData_ResetToMatrix_004D30A0(CColData* self, const Matrix* matrix);
// @abi 0x00521DD0 void(ecx)
void CHunter_JoinLeader_00521DD0(CEntity* self);
// @abi 0x00572590 eax(ecx,s0)
int32_t CInventory_ContainsItem_00572590(void* self, CEntity* item);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t event);

// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);
// @abi 0x004E60A0 void(ecx)
void LinkedListIterator_t_RemoveCurrent_004E60A0(LinkedListIterator_t* self);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x004E66C0 eax(s0,s1,s2,s3,s4,s5)
EntityGridIterator* Vector_Remove_004E66C0(EntityGridIterator* result, EntityGridCell* firstContainer,
                                           CEntity** first, EntityGridCell* lastContainer, CEntity** last,
                                           CEntity* const* value);
// @abi 0x005C2470 void(ecx,s0,s1,s2,s3,s4)
void VectorEraseRange_005C2470(EntityGridCell* self, EntityGridIterator* result, EntityGridCell* firstContainer,
                               CEntity** first, EntityGridCell* lastContainer, CEntity** last);
void Mem_Free_00580EF0(void* memory);

String_t* Paths_GetLevelFolder_0053CF10();
void* String_t_String_t_005FDA60(String_t* self);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0053BCC0 eax(s0,s1)
BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);

void CEntity_ActivateLights_004E46D0(CEntity* self);
}

static inline Clump_t* ClumpOf(const CEntity* entity)
{
    return (Clump_t*)entity->clump;
}

static inline Frame_t* RootFrame(const CEntity* entity)
{
    return ClumpOf(entity)->rootFrame;
}

static inline CTypeData* TypeDataOf(const CEntity* entity)
{
    return (CTypeData*)entity->typeData;
}

static inline CColData* CollisionOf(const CEntity* entity)
{
    return (CColData*)entity->collisionObject;
}

static inline Vec4* PositionOf(Frame_t* frame)
{
    return (Vec4*)frame->local.m[3];
}

// True when the entity is of the class (a set of bits that must all be there).
static inline bool IsClass(const CEntity* entity, uint32_t classBits)
{
    return (entity->classFlags & classBits) == classBits;
}

// Takes the item under the list's cursor and moves the cursor on; null at the end.
static inline void* TakeNext(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    void* data = node->data;
    list->cursor = node->next;
    return data;
}

static inline void* TakeFirst(PtrList_t* list)
{
    list->cursor = list->head;
    return TakeNext(list);
}

// Whether the world shows any of the sectors the entity is in. The header's `visibleSector` is really
// a bit mask of sectors (005CEC40 tests its bits), and an entity without any always counts as visible.
// @fn 0x004E2730 al(ecx)
extern "C" bool CEntity_IsInVisibleSector_004E2730(CEntity* self)
{
    uint32_t sectorMask = AT(uint32_t, self, 0x170);
    if (!sectorMask) {
        return true;
    }
    return World_t_IsEntityVisible_005CEC40(GetWorld_005C31C0(false), sectorMask, self);
}

// Turns forced rendering on (noting the current frame) or off.
// @fn 0x004E2900 void(ecx,s0)
extern "C" void CEntity_SetForcedRender_004E2900(CEntity* self, int32_t forced)
{
    if (forced) {
        self->flags |= kEntityForceRenderRequested;
        self->flags |= kEntityForcedRender;
        AT(int32_t, self, 0x90) = g_FrameCounter_00697ED4;
    } else {
        self->flags &= ~kEntityForceRenderRequested;
        self->flags &= ~kEntityForcedRender;
    }
}

// Swaps the placeholder clump for a full copy of the type's clump, at the same place and in the
// same world. Restarts the unload timer in any case.
// @fn 0x004E2B90 void(ecx)
extern "C" void CEntity_InstantiateClump_004E2B90(CEntity* self)
{
    if (self->clumpFlags & 1) {
        Matrix place = {};
        place.m[3][3] = 1.0f;
        Matrix_Assign_0057E6F0(&place, &RootFrame(self)->local);

        Clump_t* placeholder = ClumpOf(self);
        word_t world = AT(word_t, placeholder, 0x4);
        self->placeholderClump = placeholder;

        Clump_t* clump = (Clump_t*)Clump_t_Clone_005BC110((Clump_t*)TypeDataOf(self)->clump);
        self->clump = clump;
        clump->entity = self;
        SetupEntityLods_004E9340(self);
        Matrix_Assign_0057E6F0(&RootFrame(self)->local, &place);
        cAI_Goal_t_SetField04_0045EB20(self->clump, world);
        self->clumpFlags &= ~1;
        CEntity_RefreshMatrixPointers_004E1C80(self);
    }
    self->lodFadeTimer = 0x78;
}

// Moves the type's bounding centre to where the entity is now.
// @fn 0x004E3450 void(ecx)
extern "C" void CEntity_UpdateBoundingCentre_004E3450(CEntity* self)
{
    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&centre, (const Vec4*)&TypeDataOf(self)->boundCentre, &RootFrame(self)->local);
    Vec3_Add_0060D800(&centre, &centre, PositionOf(RootFrame(self)));
    *(Vec4*)&self->boundCentre = centre;
}

// @fn 0x004E35D0 void(ecx)
extern "C" void CEntity_UpdateSector_004E35D0(CEntity* self)
{
    StreamedLevelSector* sector = CEntity_FindSector_004E34D0(self);
    if (sector) {
        CEntity_SetSector_004E2260(self, sector);
    }
}

// Turns the light that shines on entities the way this entity wants it, or to the default angle.
// @fn 0x004E3AA0 void(ecx)
extern "C" void CEntity_ApplyLightMatrix_004E3AA0(CEntity* self)
{
    const Matrix* lightMatrix = self->lightMatrix;
    Frame_t* lightFrame = *g_EntityLight_00788BEC;
    if (!lightMatrix) {
        Vec4 axis = {0.99f, 0.0f, 0.1f, 0.0f};
        Matrix_SetRotateAxisAngle_0057E440(&lightFrame->local, &axis, 75.0f);
    } else {
        Matrix_Assign_0057E6F0(&lightFrame->local, lightMatrix);
    }
    Frame_t_MarkDirty_005C0820(lightFrame);
}

// Makes the entity's own light list the active one.
// @fn 0x004E46D0 void(ecx)
extern "C" void CEntity_ActivateLights_004E46D0(CEntity* self)
{
    ResetActiveLights_004E2460();
    g_ActiveLightList_00706508 = &self->lightList;
    g_ActiveLightsPresent_0070650C = self->hasLights;
}

// Marks the entity as removed, tells its script, and puts it on the removed list unless it is
// still on another one.
// @fn 0x004E4A00 void(ecx)
extern "C" void CEntity_OnRemoved_004E4A00(CEntity* self)
{
    if (self->flags & kEntityRemoved) {
        return;
    }
    self->flags |= kEntityRemoved;
    if (IsEntityRemovalEnabled_004E9090()) {
        self->flags |= kEntityRemovalQueued;
    }
    TriggerEntityEvent_005DFCC0(self, 1);
    UnregisterEntityName_004ED190(self);
    if (!self->listNode) {
        self->flags |= kEntityInRemovedList;
        self->listNode = PtrList_t_PushFront_00556F10(&g_RemovedEntities_007575DC, self);
    }
}

// Replaces the entity's clump by a copy of `source`.
// @fn 0x004E4A60 void(ecx,s0)
extern "C" void CEntity_RecreateClump_004E4A60(CEntity* self, Clump_t* source)
{
    if (self->clump) {
        Clump_t_Destroy_005BC140(ClumpOf(self));
    }
    Clump_t* clump = (Clump_t*)Clump_t_Clone_005BC110(source);
    self->clump = clump;
    clump->entity = self;
    CEntity_SetForceVisible_004E1CE0(self, true);
    SetupEntityLods_004E9340(self);
    BuildSkinBoneBoxesThunk_004E39A0(self, ClumpOf(self), 0);
    CEntity_RefreshMatrixPointers_004E1C80(self);
}

// Kills the entity, once. With `tryEvent55` its script gets event 0x55 first, and the usual
// event 0x1E only when it does not handle that. Classes with bits 3 are not removed.
// @fn 0x004E4AC0 void(ecx,s0:b)
extern "C" void CEntity_Kill_004E4AC0(CEntity* self, bool tryEvent55)
{
    if (self->flags & kEntityKilled) {
        return;
    }
    self->health = -1.0f;
    if (!tryEvent55 || TriggerEntityEvent_005DFCC0(self, 0x55) == 0) {
        TriggerEntityEvent_005DFCC0(self, 0x1E);
    }
    if (!IsClass(self, 3)) {
        CEntity_OnRemoved_004E4A00(self);
    }
    CallThis<void>(VFUNC(self, 0x18), self);
    self->flags |= kEntityKilled;
}

// Collects the entity's lights, the first time it has a clump.
// @fn 0x004E5350 void(ecx)
extern "C" void CEntity_SetupLights_004E5350(CEntity* self)
{
    if (self->lightsSetUp || !self->clump) {
        return;
    }
    CEntity_ActivateLights_004E46D0(self);
    Clump_t_ForAllAtomicsNoOp_005BBF90(ClumpOf(self));
    self->lightsSetUp = 1;
    self->hasLights = AT(int32_t, self, 0x94) > 0;  // the list starts with its count
    ResetActiveLights_004E2460();
}

// Moves the entity to the dynamic list and starts its physics. When it is dynamic already, only
// physics that are not running and whose collision follows the clump are started again.
// @fn 0x004E60D0 void(ecx)
extern "C" void CEntity_SetDynamic_004E60D0(CEntity* self)
{
    const CColData* collision = CollisionOf(self);
    if (self->flags & kEntityDynamic) {
        if (collision && !collision->disabled && collision->matrix == &RootFrame(self)->local && self->physics &&
            AT(int32_t, self->physics, 0x3C) == 0) {
            CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);
        }
        return;
    }
    if (self->physics && collision && !collision->disabled && !IsClass(self, 0x60001)) {
        CallThis<void>(VFUNC(self->physics, 0x38), self->physics);
        CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);
    }
    if (self->listNode) {
        LinkedList_t_Remove_004EBA80(&g_StaticEntities_007575EC, (PtrListNode_t*)self->listNode);
    }
    PtrListNode_t* node = PtrList_t_PushFront_00556F10(&g_DynamicEntities_00757624, self);
    self->flags |= kEntityDynamic;
    self->listNode = node;
}

// Stops the entity's physics and moves it from the dynamic to the static list. Characters
// (class bits 3) and class 0x1001 stay dynamic.
// @fn 0x004E6180 void(ecx)
extern "C" void CEntity_SetStatic_004E6180(CEntity* self)
{
    if (!(self->flags & kEntityDynamic)) {
        return;
    }
    if (self->physics && !IsClass(self, 0x20F) && !(self->flags & kEntityKeepPhysics)) {
        CallThis<void>(VFUNC(self->physics, 0x38), self->physics);
    }
    if (IsClass(self, 3) || IsClass(self, 0x1001)) {
        return;
    }
    CallThis<void>(VFUNC(self, 0x50), self, (int32_t)1);
    if (self->listNode) {
        LinkedList_t_Remove_004EBA80(&g_DynamicEntities_00757624, (PtrListNode_t*)self->listNode);
    }
    PtrListNode_t* node = PtrList_t_PushFront_00556F10(&g_StaticEntities_007575EC, self);
    self->flags &= ~(kEntityDynamic | 0x1000u);
    self->listNode = node;
}

// Takes the entity off the list its flags say it is on.
// @fn 0x004E6210 void(ecx)
extern "C" void CEntity_RemoveFromLists_004E6210(CEntity* self)
{
    PtrListNode_t* node = (PtrListNode_t*)self->listNode;
    if (!node) {
        return;
    }
    if (self->flags & kEntityInRemovedList) {
        LinkedList_t_Remove_004EBA80(&g_RemovedEntities_007575DC, node);
    } else if (self->flags & kEntityDynamic) {
        LinkedList_t_Remove_004EBA80(&g_DynamicEntities_00757624, node);
        self->flags &= ~kEntityDynamic;
    } else {
        bool isCollectable = (self->flags & kEntityInCollectableList) != 0;
        LinkedListIterator_t iterator;
        iterator.list = (LinkedList_t*)(isCollectable ? &g_Collectables_00758640 : &g_StaticEntities_007575EC);
        iterator.current = (LinkedListNode_t*)node;
        iterator.prev = nullptr;
        iterator.next = nullptr;
        LinkedListIterator_t_RemoveCurrent_004E60A0(&iterator);
        if (isCollectable) {
            self->flags &= ~kEntityInCollectableList;
        }
    }
    self->listNode = nullptr;
}

// Takes health off when the damage class beats the type's armour. Returns 1 when it did.
// The last two arguments are not used here.
// @fn 0x004E73E0 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CEntity_ApplyDamage_004E73E0(CEntity* self, float damage, int32_t damageClass, word_t, word_t)
{
    if ((self->flags & kEntityInvulnerable) || !(damage > 0.0f) || damageClass <= TypeDataOf(self)->armourClass) {
        return 0;
    }
    CEntity_SetHealth_004E1D20(self, self->health - damage);
    CEntity_UpdateLod_004E7110(self, false);
    TriggerEntityEvent_005DFCC0(self, 2);
    return 1;
}

// Checked std::vector access: the original tests this for each iterator it makes.
static inline void CheckCell(const EntityGridCell* cell)
{
    if (cell->begin > cell->end) {
        _invalid_parameter_noinfo_00618954();
    }
}

// Erases every entry of the entity from the cell.
// @fn 0x004E7450 void(ecx,s0)
extern "C" void GridCell_Remove_004E7450(EntityGridCell* self, CEntity* entity)
{
    if (!entity) {
        return;
    }
    CEntity** eraseEnd = self->end;
    CheckCell(self);
    CEntity** searchEnd = self->end;
    CheckCell(self);
    CEntity** searchBegin = self->begin;
    CheckCell(self);

    EntityGridIterator removed;
    EntityGridIterator unused;
    EntityGridIterator* newEnd = Vector_Remove_004E66C0(&removed, self, searchBegin, self, searchEnd, &entity);
    VectorEraseRange_005C2470(self, &unused, newEnd->container, newEnd->position, self, eraseEnd);
}

// Removes the entity from every grid cell its sphere touches.
// @fn 0x004E74C0 void(s0)
extern "C" void Grid_Remove_004E74C0(CEntity* entity)
{
    int32_t minX, minZ, maxX, maxZ;
    Grid_GetCellRange_004E24B0(&entity->gridSphereCentre, &minX, &minZ, &maxX, &maxZ);
    for (int32_t x = minX; x <= maxX; x++) {
        for (int32_t z = minZ; z <= maxZ; z++) {
            GridCell_Remove_004E7450(&g_EntityGrid_00706520[x * kGridSize + z], entity);
        }
    }
}

// Unlinks the clump from the sector's world, and the entity from the grid when asked to.
// The original also loads the sector's second world for the first call, which ignores it.
// @fn 0x004E7900 void(ecx,s0,s1:b)
extern "C" void CEntity_RemoveFromSector_004E7900(CEntity* self, StreamedLevelSector* /*sector*/, uint8_t removeFromGrid)
{
    Sub_005CC310(ClumpOf(self));
    if (removeFromGrid) {
        Grid_Remove_004E74C0(self);
    }
    self->sectorId = -1;
}

// Takes the entity out of the sector it is in. Returns that sector, or null when its clump is
// not in a world.
// @fn 0x004E7940 eax(ecx,s0)
extern "C" StreamedLevelSector* CEntity_LeaveSector_004E7940(CEntity* self, int32_t removeFromGrid)
{
    if (AT(word_t, self->clump, 0x4) == 0) {
        return nullptr;
    }
    StreamedLevelSector* sector = GetWorldSectorData_005C3BE0(self->sectorId);
    CEntity_RemoveFromSector_004E7900(self, sector, (uint8_t)removeFromGrid);
    return sector;
}

// @fn 0x004E7BE0 eax(ecx,s0:b)
extern "C" CEntity* CEntity_DeletingDtor_004E7BE0(CEntity* self, uint8_t flags)
{
    CEntity_Destructor_004E79A0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Puts the entity at a position and brings physics, collision, sector and grid up to date.
// @fn 0x004E8620 void(ecx,s0,s1)
extern "C" void CEntity_SetPosition_004E8620(CEntity* self, const Vec4* position, int32_t resetPhysics)
{
    Vec4* clumpPosition = PositionOf(RootFrame(self));
    clumpPosition->x = position->x;
    clumpPosition->y = position->y;
    clumpPosition->z = position->z;
    clumpPosition->w = position->w;

    if (self->physics) {
        CallThis<void>(VFUNC(self->physics, 0x38), self->physics);
        CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);
        if (resetPhysics) {
            CallThis<void>(VFUNC(self->physics, 0x28), self->physics);
        }
    }
    Frame_t_MarkDirty_005C0820(RootFrame(self));
    if (self->collisionObject) {
        CColData_ResetToMatrix_004D30A0(CollisionOf(self), &RootFrame(self)->local);
    }
    CEntity_UpdateBoundingCentre_004E3450(self);
    CEntity_UpdateSectorAndGrid_004E8280(self);
    if (!(self->flags & kEntityDynamic)) {
        CallThis<void>(VFUNC(self, 0x50), self, (int32_t)0);
    }
}

// Keeps the entity out of the grid and switches its collision off, or undoes both.
// @fn 0x004E86D0 void(ecx,s0)
extern "C" void CEntity_SetGridExcluded_004E86D0(CEntity* self, int32_t excluded)
{
    if (excluded) {
        self->flags |= kEntityGridExcluded;
        CColData* collision = CollisionOf(self);
        if (collision) {
            collision->disabled |= 1;
        }
    } else {
        self->flags &= ~kEntityGridExcluded;
        CEntity_UpdateSectorAndGrid_004E8280(self);
        CColData* collision = CollisionOf(self);
        if (collision) {
            collision->disabled &= ~1;
            collision->ignoreEntities = 0;
        }
    }
}

// Empties every grid cell and frees its storage.
// @fn 0x004E8820 void()
extern "C" void Grid_Clear_004E8820()
{
    for (int32_t i = 0; i < kGridSize * kGridSize; i++) {
        EntityGridCell* cell = &g_EntityGrid_00706520[i];
        CEntity** storage = cell->begin;
        cell->begin = nullptr;
        cell->end = nullptr;
        cell->capacityEnd = nullptr;
        if (storage) {
            Mem_Free_00580EF0(storage);
        }
    }
}

// Deletes the entity and clears the caller's pointer to it.
// @fn 0x004E89F0 void(s0)
extern "C" void DeleteEntity_004E89F0(CEntity** entity)
{
    if (*entity) {
        CallThis<void>(VFUNC(*entity, 0x0), *entity, (int32_t)1);
    }
    *entity = nullptr;
}

// What the player is carrying while in ped state 0x13, else null.
// @fn 0x004E8A10 eax(ecx)
extern "C" void* GetPedHeldObject_004E8A10(CPed* ped)
{
    if (ped->pedState == 0x13) {
        return ((CPlayer*)ped)->carriedEntity;
    }
    return nullptr;
}

// Gives a save point the rotation kept at +0x1D8; other entities are left alone.
// Like the original it would crash on a type without a name.
// @fn 0x004E8A30 void(ecx)
extern "C" void CEntity_RotateSavePoint_004E8A30(CEntity* self)
{
    const CTypeData* typeData = TypeDataOf(self);
    const char* name = typeData->nameLen ? typeData->name : nullptr;
    if (strcmp(name, "Gen_Save_Point") == 0) {
        Quat_ToMatrix_0057FAB0(&AT(Quat, self, 0x1D8), &RootFrame(self)->local);
    }
}

// Hands the global at 757550 to the type data of peds (classes 0x1F, 0x20F and 0x3F).
// @fn 0x004E8B00 void(s0)
extern "C" void CEntity_SetPedTypeGlobal_004E8B00(CEntity* entity)
{
    if (!entity) {
        return;
    }
    CTypeData* typeData = TypeDataOf(entity);
    if (typeData->classId == 0x1F || typeData->classId == 0x20F || typeData->classId == 0x3F) {
        CPedTypeData_SetAttackAnimMap_004EF430(typeData, g_AttackAnimMap_00757550);
    }
}

// False only for a weapon or responder that sits in its owner's inventory.
// @fn 0x004E8B30 al(s0)
extern "C" bool IsLooseCollectable_004E8B30(CEntity* entity)
{
    if (entity && (IsClass(entity, 0x3001) || IsClass(entity, 0x7001))) {
        CCharacter* owner = (CCharacter*)((CCollectable*)entity)->owner;
        if (owner && CInventory_ContainsItem_00572590(owner->inventory, entity)) {
            return false;
        }
    }
    return true;
}

// Clump callback: detaches the atomic when it hangs on the given frame.
// @fn 0x004E8B80 eax(s0,s1)
extern "C" Atomic_t* AtomicCb_DetachFrame_004E8B80(Atomic_t* atomic, void* frame)
{
    if (atomic->frame == frame) {
        Atomic_t_SetFrame_005B6EE0(atomic, nullptr);
    }
    return atomic;
}

// The LOD number in a frame name: the digit after "_L", or -1.
// @fn 0x004E8BA0 eax(s0)
extern "C" int32_t GetLodDigit_004E8BA0(Frame_t* frame)
{
    const char* name = (const char*)Frame_t_GetName_005C07A0(frame);
    for (uint32_t i = 0; name[i] != '\0'; i++) {
        if (i >= 2 && name[i - 2] == '_' && toupper((signed char)name[i - 1]) == 'L' && name[i] >= '0' &&
            name[i] <= '9') {
            return name[i] - '0';
        }
    }
    return -1;
}

// Searches the frame, its children and the frames after it for one with a LOD number above 0.
// Returns that frame's name, or null.
// @fn 0x004E8C00 eax(s0)
extern "C" void* FindLodFrame_004E8C00(Frame_t* frame)
{
    if (GetLodDigit_004E8BA0(frame) > 0) {
        return Frame_t_GetName_005C07A0(frame);
    }
    if (frame->child) {
        void* name = FindLodFrame_004E8C00(frame->child);
        if (name) {
            return name;
        }
    }
    if (frame->next) {
        return FindLodFrame_004E8C00(frame->next);
    }
    return nullptr;
}

// Clump callback: remembers the atomic that hangs on the wanted frame. The original leaves the
// atomic in eax, which keeps the walk going, so the last match wins.
// @fn 0x004E8C50 eax(s0,s1)
extern "C" Atomic_t* AtomicCb_FindByFrame_004E8C50(Atomic_t* atomic, void* data)
{
    AtomicSearch* search = (AtomicSearch*)data;
    if (atomic->frame == search->frame) {
        search->atomic = atomic;
    }
    return atomic;
}

// @fn 0x004E8C70 eax(s0,s1)
extern "C" Atomic_t* FindAtomicByFrame_004E8C70(Clump_t* clump, Frame_t* frame)
{
    AtomicSearch search = {frame, nullptr};
    Clump_t_ForAllAtomics_005BBC40(clump, AtomicCb_FindByFrame_004E8C50, &search);
    return search.atomic;
}

// Fills the entity's LOD table from the frame, its children and the frames after it.
// Returns how many LOD frames there were. Digits above 4 would write past the table (as in the
// original).
// @fn 0x004E8CA0 eax(s0,s1)
extern "C" int32_t CollectLodAtomics_004E8CA0(CEntity* entity, Frame_t* frame)
{
    int32_t count = 0;
    int32_t lod = GetLodDigit_004E8BA0(frame);
    if (lod >= 0) {
        void** lodAtomics = entity->lodAtomics;
        lodAtomics[lod] = FindAtomicByFrame_004E8C70(ClumpOf(entity), frame);
        count = 1;
    }
    if (frame->child) {
        count += CollectLodAtomics_004E8CA0(entity, frame->child);
    }
    if (frame->next) {
        count += CollectLodAtomics_004E8CA0(entity, frame->next);
    }
    return count;
}

// @fn 0x004E8D10 eax(s0)
extern "C" int32_t ClumpHasLods_004E8D10(Clump_t* clump)
{
    Frame_t* child = clump->rootFrame->child;
    if (!child) {
        return 0;
    }
    return FindLodFrame_004E8C00(child) != nullptr;
}

// Loads the level's models from two files in the level folder.
// @fn 0x004E8F80 void()
extern "C" void LoadLevelModels_004E8F80()
{
    String_t secondPath;
    String_t firstPath;
    String_t_String_t_005FDA60(&secondPath);
    String_t_String_t_005FDA60(&firstPath);
    String_t_AssignString_005FDD40(&firstPath, Paths_GetLevelFolder_0053CF10());
    String_t_AppendString_005FE050(&firstPath, &g_0075965C);
    String_t_AssignString_005FDD40(&secondPath, Paths_GetLevelFolder_0053CF10());
    String_t_AppendString_005FE050(&secondPath, &g_0075960C);
    ModelList_t_Load_005BC3D0(&g_LevelModels_007575B4, firstPath.text, secondPath.text);
    String_t_Dtor_005FDB40(&firstPath);
    String_t_Dtor_005FDB40(&secondPath);
}

// Reads an entity instance file of the level into the shared buffer. Returns 1 when all of it
// fitted; when it did not, the stream is never closed (as in the original).
// @fn 0x004E9000 eax(s0)
extern "C" int32_t ReadEntityInstFile_004E9000(const String_t* fileName)
{
    String_t_AssignString_005FDD40(&g_PathBuffer_00758638, Paths_GetLevelFolder_0053CF10());
    String_t_AppendString_005FE050(&g_PathBuffer_00758638, fileName);
    BufferedStream* stream = RawFile_Open_0053BCC0(g_PathBuffer_00758638.text, 1);
    if (!stream) {
        return 0;
    }
    CallThis<int32_t>(VFUNC(stream, 0x0C), stream, (void*)g_EntityInstBuffer_0070C520, (int32_t)kEntityInstBufferSize);
    if (!CallThis<bool>(VFUNC(stream, 0x04), stream)) {  // at the end of the file?
        return 0;
    }
    CallThis<void>(VFUNC(stream, 0x18), stream);  // close
    return 1;
}

// Makes the level models' textures the current dictionary (the name is a guess that does not fit).
// @fn 0x004E9080 void()
extern "C" void ReleaseModels_004E9080()
{
    TextureDictionary_t_SetCurrent_005CA4C0(g_LevelModels_007575B4.texDictionary);
}

// Lets every hunter in the level join its leader.
// @fn 0x004E90D0 void()
extern "C" void InitHunters_004E90D0()
{
    for (CEntity* entity = (CEntity*)TakeFirst(&g_DynamicEntities_00757624); entity;
         entity = (CEntity*)TakeNext(&g_DynamicEntities_00757624)) {
        if (CEntity_GetClassId_004E1DB0(entity) == 0x1F) {
            CHunter_JoinLeader_00521DD0(entity);
        }
    }
}

// Finds an entity type by its record name, ignoring case. Null when there is none.
// @fn 0x00410435 eax(s0)
extern "C" CTypeData* FindTypeData_00410435(const char* name)
{
    for (CTypeData* typeData = (CTypeData*)TakeFirst(&g_TypeDataList_00757604); typeData;
         typeData = (CTypeData*)TakeNext(&g_TypeDataList_00757604)) {
        if (_stricmp(typeData->name, name) == 0) {
            return typeData;
        }
    }
    return nullptr;
}
