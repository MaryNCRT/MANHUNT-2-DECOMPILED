// Lifts, moving platforms, sliding doors, triggers and useable objects: contacts, state changes and setup.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CInstanceData_t.h"
#include "mh2/classes/CLift.h"
#include "mh2/classes/CMover.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CSlideDoor.h"
#include "mh2/classes/CSlideDoorTypeData.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColBox_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColMesh_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchSphere_t.h"

extern "C" {
extern uint8_t vt_CSlideDoor_006612F4[];
extern ColResult_t** g_SphereContacts_00705140;
extern ColResult_t** g_MeshContacts_0070525C;
extern uint32_t g_MeshContactCount_00705260;
extern LinkedListNode_t* g_WorldEntityList_007575F0;
extern LinkedListNode_t* g_PedList_00758838;
extern LinkedListNode_t* g_PedListCursor_00758840;  // next node of the walk in progress
extern CEntity* g_Player_00789490;
extern uint8_t g_AnimAssociationPool_006EB448[];
extern uint8_t g_AudioManager_006EE908[];

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void* FixedPool_t_Alloc_005811B0(void* self, int32_t size);

void Vec3_Add_0060D800(float* out, const float* a, const float* b);
void Vec3_Sub_0060D830(float* out, const float* a, const float* b);
void Vec3_Scale_0060D860(float* out, const float* a, float scale);
float Vec3_LengthSquared_0060DA30(const float* v);
float Vec3_Length_0060DA40(const float* v);
int32_t Vec3IsZero_0041A300(const float* self);
void Vec3Normalise_0041A840(float* self);
void Matrix_SetIdentity_0057E390(Matrix* self);
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
void Matrix_PostMultiply_0057F590(Matrix* self, const Matrix* other);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

uint32_t GetSphereContactCount_00434A82();
int32_t HasAnyContacts_004D0E70();
void MarkIgnoreEntity_004D1040(CEntity* entity);
void PopIgnoreEntity_004D1030();
int32_t ColMesh_t_CollideCharacters_004DD5D0(ColMesh_t* self, ColSphere_t* bounds, const Matrix* matrix);
void* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const float* start, const float* end);
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
int32_t ColLine_t_FindEntityHitExClear_004D65C0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                                ColResult_t* result, float* distance, int32_t boundsOnly);
int32_t Sphere_IntersectsBox_004D67E0(const void* sphere, const void* box);
int32_t Line_TestSphere_004D7D00(void* line, void* sphere);
int32_t Sphere_TestSphere_004D8540(const void* a, const void* b);
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const float* centre, float radius);
void SortMinMax_005314D0(float* min, float* max);
void CColData_SavePreviousPosition_004D2FB0(CColData* self);
int32_t CColData_RestorePreviousPosition_004D3000(CColData* self);
void CPointMassPhysics_SetVelocity_0058B470(void* self, const float* velocity);

void* CEntity_Constructor_004E6750(CEntity* self, CTypeData* typeData);
void CEntity_PlaceInWorld_004E8350(CEntity* self, const Matrix* matrix);
word_t CEntity_Update_004E8890(CEntity* self);
int32_t CEntity_CollisionResponse_004E3000(CEntity* self, word_t a1);
void CEntity_ResolveMeshContacts_004E1F80(CEntity* self, int32_t* noResponseCount, int32_t* solidCount);
int32_t CEntity_OnPhysicsStuck_004E2020(CEntity* self);
void CEntity_SetDynamic_004E60D0(CEntity* self);
int32_t CEntity_GetClassId_004E1DB0(CEntity* self);
int32_t CEntity_LockDamageState_004E2280(CEntity* self, int32_t locked);
int32_t RestartEntityEvent_005DF960(CEntity* entity, int32_t event);
word_t cDMAudio_PlayOneShot_004C5400(int32_t entityId, int32_t sound, float a3);

bool CInstanceData_t_GetInt_00586DE0(CInstanceData_t* self, const char* name, int32_t* value);
bool CInstanceData_t_GetFloat_00586E80(CInstanceData_t* self, const char* name, float* value);
bool CInstanceData_t_GetBool_00586D50(CInstanceData_t* self, const char* name, bool* value);

void CLift_Toggle_0052EFB0(CLift* self);
int32_t CMover_HasReachedTarget_0052F570(CMover* self);
void CSlideDoor_ClearBlockFlags_00530650(CSlideDoor* self);

int32_t CTrigger_WasEntityInside_005D2AD0(CTrigger* self, CEntity* entity);
void CTrigger_Reset_00533170(CTrigger* self, int32_t volumeType);
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void PtrList_t_Clear_00605A80(PtrList_t* self);
void SetCrawlEnabled_00515490(bool enabled);

CAnimBlendHierarchy_t* FindHierarchy_00432931(const char* name, const char* group, bool a3);
void CAnimBlendClumpData_t_UnlinkAll_004CD580(CAnimBlendClumpData_t* self);
CAnimBlendAssociation* CAnimBlendClumpData_t_AddAssociation_004AB7B0(CAnimBlendClumpData_t* self,
    CAnimBlendAssociation* association, uint16_t flags, float startTime, float blendAmount);
void QueueAnimDelete_007D1270(CAnimBlendAssociation* association);
CAnimBlendAssociation* CAnimBlendAssociation_CAnimBlendAssociation_004AA890(CAnimBlendAssociation* self, Clump_t* clump,
    CAnimBlendHierarchy_t* hierarchy);
word_t CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float startTime);
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);

void cAudioManager_StopAnimSoundsOfEntity_004B3040(void* self, void* entity);
void StartCameraShake_00415471(float amplitude, float frames);
bool EndCrouch_00516850(CPedBodyAnim_t* bodyAnim);
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
void CCollectable_StopAnim_00527140(CCollectable* self);
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t blendBack);
void CPed_SetUseable_004F8B20(CPed* self, void* useable);
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x005811B0 eax(ecx,s0)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A840 void(ecx)
// @abi 0x0057E390 void(ecx)
// @abi 0x0057E6F0 void(ecx,s0)
// @abi 0x0057F450 void(ecx,s0,s1:b)
// @abi 0x0057F590 void(ecx,s0)
// @abi 0x005C0880 void(ecx)
// @abi 0x00434A82 eax()
// @abi 0x004D0E70 eax()
// @abi 0x004D1040 void(s0)
// @abi 0x004D1030 void()
// @abi 0x004DD5D0 eax(ecx,s0,s1)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x00414CD0 void(ecx)
// @abi 0x004DEB10 eax(ecx)
// @abi 0x004D65C0 eax(ecx,s0,s1,s2,s3,s4,s5)
// @abi 0x004D67E0 eax(s0,s1)
// @abi 0x004D7D00 eax(s0,s1)
// @abi 0x004D8540 eax(s0,s1)
// @abi 0x0043EA00 eax(ecx,s0,s1)
// @abi 0x005314D0 void(s0,s1)
// @abi 0x004D2FB0 void(ecx)
// @abi 0x004D3000 eax(ecx)
// @abi 0x0058B470 void(ecx,s0)
// @abi 0x004E6750 eax(ecx,s0)
// @abi 0x004E8350 void(ecx,s0)
// @abi 0x004E8890 eax(ecx)
// @abi 0x004E3000 eax(ecx,s0)
// @abi 0x004E1F80 void(ecx,s0,s1)
// @abi 0x004E2020 eax(ecx)
// @abi 0x004E60D0 void(ecx)
// @abi 0x004E1DB0 eax(ecx)
// @abi 0x004E2280 eax(ecx,s0)
// @abi 0x005DF960 eax(s0,s1)
// @abi 0x004C5400 eax(s0,s1,s2)
// @abi 0x00586DE0 al(ecx,s0,s1)
// @abi 0x00586E80 al(ecx,s0,s1)
// @abi 0x00586D50 al(ecx,s0,s1)
// @abi 0x0052EFB0 void(ecx)
// @abi 0x0052F570 eax(ecx)
// @abi 0x00530650 void(ecx)
// @abi 0x005D2AD0 eax(ecx,s0)
// @abi 0x00533170 void(ecx,s0)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x00515490 void(s0:b)
// @abi 0x00432931 eax(s0,s1,s2:b)
// @abi 0x004CD580 void(ecx)
// @abi 0x004AB7B0 eax(ecx,s0,s1:w,s2,s3)
// @abi 0x007D1270 void(s0)
// @abi 0x004AA890 eax(ecx,s0,s1)
// @abi 0x004AAB80 eax(ecx,s0)
// @abi 0x004AAA10 void(ecx,s0)
// @abi 0x004AABA0 void(ecx,s0,s1)
// @abi 0x004B3040 void(ecx,s0)
// @abi 0x00415471 void(s0,s1)
// @abi 0x00516850 al(s0)
// @abi 0x00421A6F eax(ecx)
// @abi 0x00527140 void(ecx)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x004FF260 void(ecx,s0)
// @abi 0x004F8B20 void(ecx,s0)
// @abi 0x0048DC10 void(ecx,s0)
// @abi 0x0048F5D0 eax(ecx,s0)

enum { SHAPE_TRIANGLE = 2, SHAPE_IGNORED = 12 };  // ColResult_t::hitShapeType
enum { HIT_ENTITY = 8 };                          // ColResult_t::hitKind

enum { MOVER_STOPPED = 0, MOVER_FORWARD = 1 };
enum { SLIDEDOOR_OPEN = 0, SLIDEDOOR_OPENING = 1, SLIDEDOOR_CLOSED = 2, SLIDEDOOR_CLOSING = 3 };
enum { TRIGGER_SPHERE = 1, TRIGGER_LINE = 2, TRIGGER_AXIS_BOX = 3, TRIGGER_CRAWL = 4 };

// The entity's root frame.
static inline Frame_t* EntityFrame(CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame;
}

// The entity's position: the last row of the root frame's matrix.
static inline float* EntityPosition(CEntity* entity)
{
    return EntityFrame(entity)->local.m[3];
}

// Whether the last mesh test left contacts that count; a single ignored one does not.
static inline bool HasMeshContacts()
{
    if (g_MeshContactCount_00705260 == 1)
        return g_MeshContacts_0070525C[0]->hitShapeType != SHAPE_IGNORED;
    return g_MeshContactCount_00705260 != 0;
}

// Allocates an identity matrix. As in the original, a failed allocation is not caught.
static inline Matrix* NewMatrix()
{
    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (matrix) {
        memset(matrix, 0, sizeof(Matrix));
        matrix->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(matrix);
    return matrix;
}

static inline PtrList_t* NewPtrList()
{
    PtrList_t* list = (PtrList_t*)Mem_Alloc_00580ED0(sizeof(PtrList_t));
    if (list) {
        list->count = 0;
        list->head = nullptr;
        list->tail = nullptr;
        list->cursor = nullptr;
    }
    return list;
}

// Walking a list of entities with the list's own cursor; both return null at the end.
static inline CEntity* FirstEntity(PtrList_t* list)
{
    list->cursor = list->head;
    return list->cursor ? (CEntity*)list->cursor->data : nullptr;
}

static inline CEntity* NextEntity(PtrList_t* list)
{
    if (list->cursor)
        list->cursor = list->cursor->next;
    return list->cursor ? (CEntity*)list->cursor->data : nullptr;
}

// Empties and frees one of a trigger's entity lists. The second clear comes from the list's destructor.
static inline void DeletePtrList(PtrList_t*& list)
{
    if (list) {
        PtrList_t_Clear_00605A80(list);
        PtrList_t* old = list;
        if (old) {
            PtrList_t_Clear_00605A80(old);
            Mem_Free_00580EF0(old);
        }
        list = nullptr;
    }
}

static inline void FreeAndClear(void*& memory)
{
    if (memory) {
        Mem_Free_00580EF0(memory);
        memory = nullptr;
    }
}

// Lift contact handling: standing on its trigger surface puts it at its upper height and starts it;
// characters touching its mesh are given the lift's speed on top of their own.
// @fn 0x0052F090 eax(ecx,s0)
extern "C" int32_t CLift_HandleContacts_0052F090(CLift* self, word_t a1)
{
    if (self->blockedCount == 0) {
        for (uint32_t i = 0; i < GetSphereContactCount_00434A82(); i++) {
            if (g_SphereContacts_00705140[i]->hitShapeType == SHAPE_TRIANGLE) {
                float* position = EntityPosition(self);
                position[1] = (float)(self->baseHeight + 2.0);
                CallThis<void>(VFUNC(self, 0x3C), self, position, 0);  // SetPosition
                CLift_Toggle_0052EFB0(self);
            }
        }
    }

    ColMesh_t* mesh = ((CColData*)self->collisionObject)->archetype->mesh;
    if (mesh) {
        MarkIgnoreEntity_004D1040(self);
        CColData* colData = (CColData*)self->collisionObject;
        ColMesh_t_CollideCharacters_004DD5D0(colData->archetype->mesh, colData->instance->boundSphere,
                                             &EntityFrame(self)->local);
        if (HasMeshContacts()) {
            for (uint32_t i = 0; i < g_MeshContactCount_00705260; i++) {
                ColResult_t* contact = g_MeshContacts_0070525C[i];
                // The original does not check for a hit that is not an entity.
                CEntity* entity = contact->hitKind == HIT_ENTITY ? contact->entity : nullptr;
                CPointMassPhysics* physics = (CPointMassPhysics*)entity->physics;
                float velocity[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                Vec3_Add_0060D800(velocity, ((CPointMassPhysics*)self->physics)->velocity, physics->velocity);
                CPointMassPhysics_SetVelocity_0058B470(physics, velocity);
            }
        }
        PopIgnoreEntity_004D1030();
    }
    return CEntity_CollisionResponse_004E3000(self, a1);
}

// Sets the mover's state. Stopping clears its velocity; otherwise the direction to the target is
// worked out again and the physics is woken.
// @fn 0x0052F490 void(ecx,s0)
extern "C" void CMover_SetState_0052F490(CMover* self, int32_t state)
{
    self->state = state;
    if (state == MOVER_STOPPED) {
        float velocity[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        CPointMassPhysics_SetVelocity_0058B470(self->physics, velocity);
        return;
    }

    float toTarget[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(toTarget, self->targetPosition, EntityPosition(self));
    for (int i = 0; i < 4; i++)
        self->direction[i] = toTarget[i];
    // The second test belongs to the normalise the compiler put inline here.
    if (!Vec3IsZero_0041A300(self->direction) && !Vec3IsZero_0041A300(self->direction)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(self->direction));
        Vec3_Scale_0060D860(self->direction, self->direction, scale);
    }
    CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);  // wake
}

// Whether the entity stands on something: tests a short vertical line through its position
// (half a unit up and down) and returns the point hit.
// @fn 0x0052F620 al(ecx,s0,s1)
extern "C" bool CMover_IsEntityOnTop_0052F620(CMover* /*self*/, CEntity* entity, Vec4* hitPoint)
{
    float up[4] = {0.0f, 0.5f, 0.0f, 0.0f};
    float start[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(start, EntityPosition(entity), up);
    float down[4] = {0.0f, -0.5f, 0.0f, 0.0f};
    float end[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(end, EntityPosition(entity), down);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, start, end);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float distance = 1.0f;
    if (!ColLine_t_FindEntityHitExClear_004D65C0(&line, 0xFBFFFFFF, 0, 1, &result, &distance, 0))
        return false;
    *hitPoint = AT(Vec4, &result, 0x0);
    return true;
}

// Finds the entities within the mover's bounding sphere that stand on it and puts them on its surface.
// @fn 0x0052F750 void(ecx)
extern "C" void CMover_CollectPassengers_0052F750(CMover* self)
{
    float radiusSq = ((CColData*)self->collisionObject)->instance->boundSphere->radiusSq;

    // How far the mover has moved from its physics position; the original never uses it.
    CPointMassPhysics* physics = (CPointMassPhysics*)self->physics;
    float physicsPosition[4];
    for (int i = 0; i < 4; i++)
        physicsPosition[i] = physics->position[i];
    float moved[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(moved, EntityPosition(self), physicsPosition);

    for (LinkedListNode_t* node = g_WorldEntityList_007575F0; node; node = node->next) {
        CEntity* entity = (CEntity*)node->data;
        if (!entity->physics || (entity->flags & 0x400) || entity->classFlags == 0x4000001)
            continue;
        float offset[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(offset, EntityPosition(entity), EntityPosition(self));
        if (radiusSq > Vec3_LengthSquared_0060DA30(offset)) {
            Vec4 surface = {0.0f, 0.0f, 0.0f, 0.0f};
            if (CMover_IsEntityOnTop_0052F620(self, entity, &surface))
                CallThis<void>(VFUNC(entity, 0x3C), entity, &surface, 1);  // SetPosition
        }
    }
}

// Per-frame update: carries riders along, stops at the target, otherwise sets the velocity along
// the direction and updates everything attached.
// @fn 0x0052F890 void(ecx)
extern "C" void CMover_Update_0052F890(CMover* self)
{
    if (self->state == MOVER_STOPPED) {
        CallThis<void>(VFUNC(self->physics, 0x38), self->physics);  // put to sleep (?)
        return;
    }

    CMover_CollectPassengers_0052F750(self);
    if (CMover_HasReachedTarget_0052F570(self)) {
        self->nextState = 3;
        CMover_SetState_0052F490(self, MOVER_STOPPED);
        return;
    }

    float speed = self->state == MOVER_FORWARD ? self->speed : -self->speed;
    if (self->slowing) {
        // Runs the other way until it is close to a point just short of the one at 0x1F0.
        float point[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(point, &AT(float, self, 0x1F0), self->direction);
        float offset[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(offset, point, EntityPosition(self));
        float distance = Vec3_Length_0060DA40(offset);
        if (distance > 0.2f)
            speed = -speed;
        else
            self->slowing = 0;
    }

    if (Vec3_Length_0060DA40(self->direction) > 1.0f)
        Vec3Normalise_0041A840(self->direction);
    float velocity[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(velocity, self->direction, speed);
    CPointMassPhysics_SetVelocity_0058B470(self->physics, velocity);
    CEntity_Update_004E8890(self);

    PtrList_t* passengers = (PtrList_t*)self->passengers;
    passengers->cursor = passengers->head;
    while (passengers->cursor) {
        CEntity* entity = (CEntity*)passengers->cursor->data;
        passengers->cursor = passengers->cursor->next;
        if (!entity)
            break;
        CallThis<void>(VFUNC(entity, 0x24), entity);  // Update
    }
}

// Reads the settings every entity has: health in percent, LOD distances and whether it can be climbed.
// @fn 0x004E1A70 void(ecx,s0)
extern "C" void CEntity_LoadSettings_004E1A70(CEntity* self, CInstanceData_t* settings)
{
    int32_t healthPercent = 0;
    CInstanceData_t_GetInt_00586DE0(settings, "HP%_", &healthPercent);

    if (CInstanceData_t_GetFloat_00586E80(settings, "LOD", &self->lodDistance)) {
        if (self->lodDistance != 0.0f)
            self->flags |= 0x2000;
        else
            self->flags &= ~0x2000u;
    }

    bool notClimbable = false;
    CInstanceData_t_GetBool_00586D50(settings, "Not Climbable", &notClimbable);
    if (notClimbable)
        self->flags |= 0x80000;
    else
        self->flags &= ~0x80000u;

    if (CInstanceData_t_GetFloat_00586E80(settings, "LODNear", &self->lodNearDistance)) {
        if (self->lodNearDistance != 0.0f)
            self->flags |= 0x4000;
        else
            self->flags &= ~0x4000u;
    }

    if (healthPercent != 0) {
        if (healthPercent < 0)  // only drops the top bit, and ignores the type's hit points
            self->health = (float)((healthPercent & 0x7FFFFFFF) / 100.0);
        else
            self->health = (float)((double)healthPercent * self->health / 100.0);
    }
}

// Sliding door contact handling: when something solid is in the way the door goes back to where it
// was, otherwise the move is accepted. Returns 1 when the door could move.
// @fn 0x00530740 eax(ecx,s0)
extern "C" int32_t CSlideDoor_HandleContacts_00530740(CSlideDoor* self, word_t /*a1*/)
{
    int32_t noResponseCount = 0;
    int32_t solidCount = 0;
    if (HasAnyContacts_004D0E70() || HasMeshContacts()) {
        if (HasMeshContacts()) {
            for (uint32_t i = 0; i < g_MeshContactCount_00705260; i++) {
                ColResult_t* contact = g_MeshContacts_0070525C[i];
                if (contact->hitShapeType == SHAPE_IGNORED)
                    continue;
                if (contact->noResponse)
                    noResponseCount++;
                else
                    solidCount++;
            }
        }
        // Takes the contacts it could resolve off the two counts.
        CEntity_ResolveMeshContacts_004E1F80(self, &noResponseCount, &solidCount);
        if (noResponseCount != 0 || solidCount != 0) {
            CallThis<void>(VFUNC(self->physics, 0x2C), self->physics);
            CColData_RestorePreviousPosition_004D3000((CColData*)self->collisionObject);
            return CEntity_OnPhysicsStuck_004E2020(self);
        }
    }

    CallThis<void>(VFUNC(self->physics, 0x28), self->physics);
    CColData_SavePreviousPosition_004D2FB0((CColData*)self->collisionObject);
    self->flags &= ~0x1000u;
    self->stuckCount = 0;
    return 1;
}

// Changes the door's state with the sounds for starting and finishing a move. Returns 0 when asked
// to open an open door or close a closed one.
// @fn 0x00530850 eax(ecx,s0)
extern "C" int32_t CSlideDoor_SetState_00530850(CSlideDoor* self, int32_t state)
{
    int32_t old = self->state;
    if (old == SLIDEDOOR_OPEN && state == SLIDEDOOR_OPENING)
        return 0;
    if (old == SLIDEDOOR_CLOSED && state == SLIDEDOOR_CLOSING)
        return 0;

    if ((old == SLIDEDOOR_CLOSED && state == SLIDEDOOR_OPENING) || (old == SLIDEDOOR_OPEN && state == SLIDEDOOR_CLOSING)) {
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0x23, 0.0f);
        CColData* colData = (CColData*)self->collisionObject;
        self->flags &= ~8u;
        if (colData)
            colData->useBoxTest = 0;
    } else if ((old == SLIDEDOOR_CLOSING && state == SLIDEDOOR_CLOSED) || (old == SLIDEDOOR_OPENING && state == SLIDEDOOR_OPEN)) {
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0x24, 0.0f);
    }
    self->state = state;
    CEntity_SetDynamic_004E60D0(self);
    return 1;
}

// Constructor: a closed door with nothing attached.
// @fn 0x00530920 eax(ecx,s0)
extern "C" CSlideDoor* CSlideDoor_CSlideDoor_00530920(CSlideDoor* self, CSlideDoorTypeData* typeData)
{
    CEntity_Constructor_004E6750(self, typeData);
    self->vtable = (void**)vt_CSlideDoor_006612F4;
    for (int i = 0; i < 4; i++) {
        self->closedPosition[i] = 0.0f;
        self->openPosition[i] = 0.0f;
        self->attachedOffset[i] = 0.0f;
    }
    self->state = SLIDEDOOR_CLOSED;
    self->speed = 1.0f;
    self->attachedEntity = nullptr;
    AT(float, self, 0x1E8) = 0.0f;
    self->slideDistance = typeData->openDistance;
    CSlideDoor_ClearBlockFlags_00530650(self);
    self->initialMatrix = NewMatrix();
    Matrix_SetIdentity_0057E390(self->initialMatrix);
    return self;
}

// Creates the trigger's three entity lists, and marks a save point trigger as ready.
// @fn 0x00531540 void(ecx)
extern "C" void CTrigger_AllocLists_00531540(CTrigger* self)
{
    self->enteredEntities = NewPtrList();
    self->stayingEntities = NewPtrList();
    self->previousEntities = NewPtrList();

    CTypeData* typeData = (CTypeData*)self->typeData;
    const char* name = typeData->nameLen != 0 ? typeData->name : nullptr;
    if (strcmp(name, "Gen_Save_Point") == 0)
        self->savePointState = 1;
    if (!typeData->hasModel)
        CallThis<void>(VFUNC(self, 0x64), self, 1);
}

// Whether an entity with this id is in the trigger, whether it stayed or has just entered.
// @fn 0x00531960 eax(ecx,s0)
extern "C" int32_t CTrigger_IsEntityIdInside_00531960(CTrigger* self, int32_t id)
{
    for (CEntity* entity = FirstEntity(self->stayingEntities); entity; entity = NextEntity(self->stayingEntities)) {
        if (CEntity_GetClassId_004E1DB0(entity) == id)
            return 1;
    }
    for (CEntity* entity = FirstEntity(self->enteredEntities); entity; entity = NextEntity(self->enteredEntities)) {
        if (CEntity_GetClassId_004E1DB0(entity) == id)
            return 1;
    }
    return 0;
}

// Counts the entities with this id in the trigger.
// @fn 0x00531AE0 eax(ecx,s0)
extern "C" int32_t CTrigger_CountEntitiesOfId_00531AE0(CTrigger* self, int32_t id)
{
    int32_t count = 0;
    for (CEntity* entity = FirstEntity(self->stayingEntities); entity; entity = NextEntity(self->stayingEntities)) {
        if (CEntity_GetClassId_004E1DB0(entity) == id)
            count++;
    }
    for (CEntity* entity = FirstEntity(self->enteredEntities); entity; entity = NextEntity(self->enteredEntities)) {
        if (CEntity_GetClassId_004E1DB0(entity) == id)
            count++;
    }
    return count;
}

// The name of the nth entity (from 1) with this id in the trigger, or null.
// @fn 0x00531BA0 eax(ecx,s0,s1)
extern "C" char* CTrigger_GetNthEntityOfId_00531BA0(CTrigger* self, int32_t id, int32_t n)
{
    int32_t count = 0;
    for (CEntity* entity = FirstEntity(self->stayingEntities); entity; entity = NextEntity(self->stayingEntities)) {
        if (CEntity_GetClassId_004E1DB0(entity) == id && ++count == n)
            return entity->name;
    }
    for (CEntity* entity = FirstEntity(self->enteredEntities); entity; entity = NextEntity(self->enteredEntities)) {
        if (CEntity_GetClassId_004E1DB0(entity) == id && ++count == n)
            return entity->name;
    }
    return nullptr;
}

// The next ped of the global walk, or null at the end.
static inline CAutoPed* NextPed()
{
    LinkedListNode_t* node = g_PedListCursor_00758840;
    if (!node)
        return nullptr;
    CAutoPed* ped = (CAutoPed*)node->data;
    g_PedListCursor_00758840 = node->next;
    return ped;
}

// Finds the dead hunters inside the trigger and sorts them into those that have just entered
// (which sends event 4) and those that were there before. A body the player is carrying
// (states 0x38 to 0x3C (?)) counts as being where the player is.
// @fn 0x004033B6 void(ecx)
extern "C" void CTrigger_CollectEntitiesInSphere_004033B6(CTrigger* self)
{
    g_PedListCursor_00758840 = g_PedList_00758838;
    for (CAutoPed* ped = NextPed(); ped; ped = NextPed()) {
        if (ped->actState != 0x1B)
            continue;

        CEntity* place = ped;
        CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)ped->m_pBodyAnim;
        if (bodyAnim && bodyAnim->currentState >= 0x38 && bodyAnim->currentState <= 0x3C)
            place = g_Player_00789490;
        const float* position = EntityPosition(place);

        SearchSphere_t sphere;
        sphere.radius = 1.0f;
        sphere.radiusSq = 1.0f;
        sphere.centre.x = sphere.centreCopy.x = position[0];
        sphere.centre.y = sphere.centreCopy.y = position[1];
        sphere.centre.z = sphere.centreCopy.z = position[2];
        sphere.centreW = sphere.centreCopyW = position[3];

        int32_t inside;
        if (self->volumeType == TRIGGER_SPHERE)
            inside = Sphere_TestSphere_004D8540(&sphere, self->sphere);
        else if (self->volumeType == TRIGGER_LINE)
            inside = Line_TestSphere_004D7D00(self->box, &sphere);
        else if (self->volumeType == TRIGGER_AXIS_BOX)
            inside = Sphere_IntersectsBox_004D67E0(&sphere, self->axisBox);
        else
            continue;
        if (!inside)
            continue;

        if (!CTrigger_WasEntityInside_005D2AD0(self, ped) && !(ped->flags & 6)) {
            PtrList_t_PushFront_00556F10(self->enteredEntities, ped);
            RestartEntityEvent_005DF960(self, 4);
        } else {
            PtrList_t_PushFront_00556F10(self->stayingEntities, ped);
        }
    }
}

// Frees the trigger's entity lists and its volume, and detaches it from its parent.
// @fn 0x00533060 void(ecx)
extern "C" void CTrigger_FreeLists_00533060(CTrigger* self)
{
    DeletePtrList(self->enteredEntities);
    DeletePtrList(self->stayingEntities);
    DeletePtrList(self->previousEntities);
    FreeAndClear(self->sphere);
    FreeAndClear(self->box);
    FreeAndClear(self->axisBox);
    self->parent = nullptr;
}

// Gives the trigger a line from start to end as its volume (type 2).
// @fn 0x00533250 void(ecx,s0,s1)
extern "C" void CTrigger_SetBox_00533250(CTrigger* self, const float* start, const float* end)
{
    for (int i = 0; i < 4; i++)
        self->boxMin[i] = start[i];
    for (int i = 0; i < 4; i++)
        self->boxMax[i] = end[i];

    if (self->volumeType == TRIGGER_LINE) {
        ColLine_t* line = (ColLine_t*)self->box;
        for (int i = 0; i < 4; i++)
            (&line->Start.x)[i] = start[i];
        for (int i = 0; i < 4; i++)
            (&line->End.x)[i] = end[i];
        ColLine_t_UpdateDirection_00414CD0(line);
        return;
    }

    CTrigger_Reset_00533170(self, TRIGGER_LINE);
    ColLine_t* line = (ColLine_t*)Mem_Alloc_00580ED0(sizeof(ColLine_t));
    self->box = line ? ColLine_t_ColLine_t_00415CF0(line, start, end) : nullptr;
}

// Gives the trigger an axis-aligned box as its volume (type 3). The corners are sorted in place.
// @fn 0x00533330 void(ecx,s0,s1)
extern "C" void CTrigger_SetAxisBox_00533330(CTrigger* self, float* min, float* max)
{
    SortMinMax_005314D0(min, max);
    for (int i = 0; i < 4; i++)
        self->boxMin[i] = min[i];
    for (int i = 0; i < 4; i++)
        self->boxMax[i] = max[i];

    if (self->volumeType != TRIGGER_AXIS_BOX) {
        CTrigger_Reset_00533170(self, TRIGGER_AXIS_BOX);
        self->axisBox = Mem_Alloc_00580ED0(sizeof(ColBox_t));
        if (!self->axisBox)
            return;
    }
    ColBox_t* box = (ColBox_t*)self->axisBox;
    for (int i = 0; i < 4; i++)
        (&box->min.x)[i] = min[i];
    for (int i = 0; i < 4; i++)
        (&box->max.x)[i] = max[i];
}

// Makes this a crawl trigger (type 4) between two points, with a sphere of radius 2 around the
// first, and switches crawling off (for the player to enable by entering it (?)).
// @fn 0x00533440 void(ecx,s0,s1)
extern "C" void CTrigger_SetLine_00533440(CTrigger* self, const float* start, const float* end)
{
    for (int i = 0; i < 4; i++)
        self->boxMin[i] = start[i];
    for (int i = 0; i < 4; i++)
        self->boxMax[i] = end[i];
    CTrigger_Reset_00533170(self, TRIGGER_CRAWL);

    SearchSphere_t* sphere = (SearchSphere_t*)self->sphere;
    if (sphere) {
        for (int i = 0; i < 4; i++)
            (&sphere->centre.x)[i] = self->boxMin[i];
        sphere->radius = 2.0f;
        sphere->radiusSq = 4.0f;
    } else {
        sphere = (SearchSphere_t*)Mem_Alloc_00580ED0(sizeof(SearchSphere_t));
        self->sphere = sphere ? SearchSphere_t_Constructor_0043EA00(sphere, self->boxMin, 2.0f) : nullptr;
    }
    self->size = 2.0f;
    SetCrawlEnabled_00515490(false);
}

// Plays the object's own animation for being used, or the "off" one when a two-state object is on.
// @fn 0x00533580 void(ecx,s0)
extern "C" void CUseable_PlayUseAnim_00533580(CUseable* self, float startTime)
{
    CUseableTypeData* typeData = (CUseableTypeData*)self->typeData;
    if (typeData->useableAnimLen == 0 || !typeData->useableAnim)
        return;
    const char* name = typeData->useableAnim;
    if (typeData->twoState && self->state == 1)
        name = typeData->useableOffAnimLen != 0 ? typeData->useableOffAnim : nullptr;

    CAnimBlendHierarchy_t* hierarchy = FindHierarchy_00432931(name, typeData->animationBlock, false);
    if (!hierarchy)
        return;
    CAnimBlendClumpData_t_UnlinkAll_004CD580((CAnimBlendClumpData_t*)((Clump_t*)self->clump)->extraData);
    if (self->animAssociation)
        QueueAnimDelete_007D1270((CAnimBlendAssociation*)self->animAssociation);

    CAnimBlendAssociation* anim =
        (CAnimBlendAssociation*)FixedPool_t_Alloc_005811B0(g_AnimAssociationPool_006EB448, sizeof(CAnimBlendAssociation));
    if (anim)
        anim = CAnimBlendAssociation_CAnimBlendAssociation_004AA890(anim, (Clump_t*)self->clump, hierarchy);
    self->animAssociation = anim;
    CAnimBlendClumpData_t_AddAssociation_004AB7B0((CAnimBlendClumpData_t*)((Clump_t*)self->clump)->extraData, anim, 0, 0.0f,
                                                  1.0f);
    ((CAnimBlendAssociation*)self->animAssociation)->flags |= 1;
    CAnimBlendAssociation_Start_004AAB80((CAnimBlendAssociation*)self->animAssociation, startTime);
    CEntity_SetDynamic_004E60D0(self);
    self->flags |= 1;
}

// Lets go of the ped using the object: stops the sounds, brings the ped's weapon back and, for
// objects that can be used again, resets the state.
// @fn 0x00533720 void(ecx)
extern "C" void CUseable_ReleaseUser_00533720(CUseable* self)
{
    CUseableTypeData* typeData = (CUseableTypeData*)self->typeData;
    if (self->user) {
        cAudioManager_StopAnimSoundsOfEntity_004B3040(g_AudioManager_006EE908, self->user);
        cAudioManager_StopAnimSoundsOfEntity_004B3040(g_AudioManager_006EE908, self);

        CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)((CPed*)self->user)->m_pBodyAnim;
        if (bodyAnim->animIds[bodyAnim->currentState] == 0x6BD) {
            StartCameraShake_00415471(0.1f, 30.0f);
            EndCrouch_00516850((CPedBodyAnim_t*)((CPed*)self->user)->m_pBodyAnim);
        }

        if (self->weaponHidden) {
            CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F((CPed*)self->user);
            CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)item->animAssociation, 0.0f);
            item = CCharacter_GetCurrentInventoryItem_00421A6F((CPed*)self->user);
            ((CAnimBlendAssociation*)item->animAssociation)->speed = 0.0f;
            item = CCharacter_GetCurrentInventoryItem_00421A6F((CPed*)self->user);
            CallThis<void>(VFUNC(item, 0x9C), item);
            item = CCharacter_GetCurrentInventoryItem_00421A6F((CPed*)self->user);
            CCollectable_StopAnim_00527140(item);
            self->weaponHidden = 0;
        }

        CPed_SetPedFlag_004F95C0((CPed*)self->user, 0x400, 0);
        CPed_EndMatrixBlend_004FF260((CPed*)self->user, 1);
        CPed_SetUseable_004F8B20((CPed*)self->user, nullptr);
        self->user = nullptr;
    }

    if (typeData->multiple && (!typeData->twoState || self->state == 2)) {
        self->state = 0;
        if (typeData->switchModel)
            CEntity_LockDamageState_004E2280(self, 0);
    }
}

// Breaks off using the object and winds its animation back. Unless forced, this is refused (0) once
// it has been used, when it cannot be interrupted, or when its animation has reached the use delay.
// @fn 0x00533880 eax(ecx,s0)
extern "C" int32_t CUseable_TryAbortUse_00533880(CUseable* self, int32_t force)
{
    CUseableTypeData* typeData = (CUseableTypeData*)self->typeData;
    if (!force) {
        if (self->state == 2 || !typeData->interuptable)
            return 0;
        CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->animAssociation;
        if (anim && typeData->useDelay <= anim->currentTime)
            return 0;
    }

    CPed_EndMatrixBlend_004FF260((CPed*)self->user, 1);
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->animAssociation;
    if (anim && (self->state == 0 || typeData->twoState)) {
        if (typeData->windUp) {
            // Winds back at three times the speed.
            CAnimBlendAssociation_SetSpeed_004AABA0(anim, (float)(-anim->speed * 3.0), 0);
        } else {
            float time = 0.0f;
            if (typeData->twoState && self->state == 1)
                time = ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
            CAnimBlendAssociation_SetCurrentTime_004AAA10(anim, time);
            ((CAnimBlendAssociation*)self->animAssociation)->speed = 0.0f;
        }
    }

    CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)((CPed*)self->user)->m_pBodyAnim;
    if (bodyAnim->requestedState == 0x30)
        CPedBodyAnim_t_SetStateStand1_0048DC10(bodyAnim, 0x820);
    CPedBodyAnim_t_TryChangeState_0048F5D0((CPedBodyAnim_t*)((CPed*)self->user)->m_pBodyAnim, 0);
    CUseable_ReleaseUser_00533720(self);
    return 1;
}

// The entity's root frame with its world matrix up to date.
static inline Frame_t* UpdatedFrame(CEntity* entity)
{
    Frame_t* frame = EntityFrame(entity);
    if (frame->root->dirty)
        Frame_t_UpdateIfDirty_005C0880(frame);
    return frame;
}

// Places the object in the world and, when its type gives hotspot distances, works out the point
// a ped has to stand at: in front of the object and below it.
// @fn 0x00533B10 void(ecx,s0)
extern "C" void CUseable_Spawn_00533B10(CUseable* self, const Matrix* matrix)
{
    CEntity_PlaceInWorld_004E8350(self, matrix);
    CUseableTypeData* typeData = (CUseableTypeData*)self->typeData;
    if (typeData->hotspotHorizDist != 0.0f || typeData->hotspotVertDist != 0.0f) {
        float* hotspot = self->computedHotspot;
        Frame_t* frame = UpdatedFrame(self);
        for (int i = 0; i < 4; i++)
            hotspot[i] = frame->world.m[3][i];

        frame = UpdatedFrame(self);
        float forward[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(forward, frame->world.m[2], typeData->hotspotHorizDist);
        Vec3_Add_0060D800(hotspot, hotspot, forward);

        frame = UpdatedFrame(self);
        float up[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(up, frame->world.m[1], typeData->hotspotVertDist);
        Vec3_Sub_0060D830(hotspot, hotspot, up);
        self->hotspot = (Vec3*)hotspot;
    }
    if (typeData->switchModel)
        CEntity_LockDamageState_004E2280(self, 0);
}

// Ties the object to another entity, keeping its present place relative to it.
// @fn 0x00533C70 void(ecx,s0)
extern "C" void CUseable_AttachToEntity_00533C70(CUseable* self, CEntity* parent)
{
    if (!parent)
        return;
    if (!self->parentOffset) {
        self->parentOffset = NewMatrix();
        Matrix_SetIdentity_0057E390(self->parentOffset);
    }
    self->parent = parent;

    Matrix inverse = {};
    inverse.m[3][3] = 1.0f;
    Matrix_Invert_0057F450(&inverse, &EntityFrame(parent)->local, false);
    Matrix_Assign_0057E6F0(self->parentOffset, &EntityFrame(self)->local);
    Matrix_PostMultiply_0057F590(self->parentOffset, &inverse);
    CEntity_SetDynamic_004E60D0(self);
}
