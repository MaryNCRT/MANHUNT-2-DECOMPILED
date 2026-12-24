// Moving platforms, sliding doors, switches, triggers and useable objects, plus a few helicopter helpers.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/CMover.h"
#include "mh2/classes/CSlideDoor.h"
#include "mh2/classes/CSwitch.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HeliSearchlight_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/neo_CHelicopter.h"

// One "AI_..._Here" setting of a useable object, as stored in its vector of 16-bit items.
struct AiUseFlag {
    uint8_t id;
    uint8_t value;
};

extern "C" {
extern uint8_t vt_CMover_00661274[];
extern uint8_t vt_CSlideDoor_006612F4[];
extern uint8_t vt_CTrigger_00661414[];
extern uint8_t vt_CUseable_006614EC[];
extern void* g_Player_00789490;
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_FrameTime_006ECE68;       // seconds (?)
extern float g_HeliRotorAngle_00759520;  // degrees, never wrapped

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void NullStub_004E1150();

void Vec3_Add_0060D800(float* out, const float* a, const float* b);
void Vec3_Sub_0060D830(float* out, const float* a, const float* b);
void Vec3_Scale_0060D860(float* out, const float* a, float scale);
float Vec3_LengthSquared_0060DA30(const float* v);
float Vec3_Length_0060DA40(const float* v);
void Quat_SetFromMatrix_0057F770(Quat* self, const Matrix* matrix);
void Quat_SetFromEuler_0057F980(Quat* self, float x, float y, float z);
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const float* axis, float degrees);
void Frame_t_MarkDirty_005C0820(Frame_t* self);

void* CEntity_Constructor_004E6750(CEntity* self, word_t instanceData);
void CEntity_Destructor_004E79A0(CEntity* self);
void CEntity_SetDynamic_004E60D0(CEntity* self);
int32_t CEntity_GetClassId_004E1DB0(CEntity* self);
int32_t CEntity_LockDamageState_004E2280(CEntity* self, int32_t locked);
void CEntity_SetRotation_004E35F0(CEntity* self, Vec4* position, const Quat* rotation);
void CEntity_OnRemoved_004E4A00(CEntity* self);
void CEntity_Render_004E5D90(CEntity* self);
int32_t CEntity_ApplyDamage_004E73E0(CEntity* self, float damage, int32_t damageClass, word_t a3, word_t a4);
int32_t TriggerEntityEvent_005DFCC0(void* entity, int32_t event);
void RestartEntityEvent_005DF960(void* entity, int32_t event);

void CMover_SetState_0052F490(CMover* self, int32_t state);
word_t CMover_AddPassenger_0052F740(CMover* self, void* passenger);
void Sub_0052FB00(CMover* self);

int32_t CSwitch_IsOn_005312B0(CSwitch* self);
void Sub_00531270(CSwitch* self);

SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const float* centre, float radius);
void CTrigger_AllocLists_00531540(CTrigger* self);
int32_t CTrigger_WasEntityInside_005D2AD0(CTrigger* self, CEntity* entity);
void CTrigger_Reset_00533170(CTrigger* self, int32_t volumeType);
void Sub_00533150(CTrigger* self);
word_t PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);
void AddCorona_00541400(void* clump, Vec4 offset, float size, int32_t red, int32_t green, int32_t blue);

void CUseable_PlayUseAnim_00533580(CUseable* self, float startTime);
int32_t CUseable_TryAbortUse_00533880(CUseable* self, int32_t force);
void CUseable_OnUsed_00533680(CUseable* self);
void QueueAnimDelete_007D1270(void* association);

bool CInstanceData_t_GetInt_00586DE0(void* self, const char* name, int32_t* value);
bool CInstanceData_t_GetFloat_00586E80(void* self, const char* name, float* value);
void* CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(CInstanceDataWriter_t* self, void* cursor);
int32_t CInstanceDataWriter_t_WriteIntParam_005877A0(CInstanceDataWriter_t* self, const char* name, int32_t value);
int32_t CInstanceDataWriter_t_WriteFloatParam_005877E0(CInstanceDataWriter_t* self, const char* name, float value);
void vector_u16_t_PushBack_00535640(void* self, const AiUseFlag* item);
void String_t_Dtor_005FDB40(String_t* self);
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x004E1150 void()
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0057F770 void(ecx,s0)
// @abi 0x0057F980 void(ecx,s0,s1,s2)
// @abi 0x0057E440 void(ecx,s0,s1)
// @abi 0x005C0820 void(ecx)
// @abi 0x004E6750 eax(ecx,s0)
// @abi 0x004E79A0 void(ecx)
// @abi 0x004E60D0 void(ecx)
// @abi 0x004E1DB0 eax(ecx)
// @abi 0x004E2280 eax(ecx,s0)
// @abi 0x004E35F0 void(ecx,s0,s1)
// @abi 0x004E4A00 void(ecx)
// @abi 0x004E5D90 void(ecx)
// @abi 0x004E73E0 eax(ecx,s0,s1,s2,s3)
// @abi 0x005DFCC0 eax(s0,s1)
// @abi 0x005DF960 void(s0,s1)
// @abi 0x0052F490 void(ecx,s0)
// @abi 0x0052F740 eax(ecx,s0)
// @abi 0x0052FB00 void(ecx)
// @abi 0x005312B0 eax(ecx)
// @abi 0x00531270 void(ecx)
// @abi 0x0043EA00 eax(ecx,s0,s1)
// @abi 0x00531540 void(ecx)
// @abi 0x005D2AD0 eax(ecx,s0)
// @abi 0x00533170 void(ecx,s0)
// @abi 0x00533150 void(ecx)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x00541400 void(s0,s1:4,s5,s6,s7,s8)
// @abi 0x00533580 void(ecx,s0)
// @abi 0x00533880 eax(ecx,s0)
// @abi 0x007D1270 void(s0)
// @abi 0x00586DE0 al(ecx,s0,s1)
// @abi 0x00586E80 al(ecx,s0,s1)
// @abi 0x00588CA0 eax(ecx,s0)
// @abi 0x005877A0 eax(ecx,s0,s1)
// @abi 0x005877E0 eax(ecx,s0,s1)
// @abi 0x00535640 void(ecx,s0)
// @abi 0x005FDB40 void(ecx)

// The local matrix of the entity's root frame.
static inline Matrix* EntityMatrix(CEntity* entity)
{
    return &((Clump_t*)entity->clump)->rootFrame->local;
}

// The entity's position: the last row of that matrix.
static inline float* EntityPosition(CEntity* entity)
{
    return EntityMatrix(entity)->m[3];
}

// Walking a list with its own cursor; a null item ends the walk like the end of the list does.
static inline void* ListCurrent(PtrList_t* list)
{
    return list->cursor ? list->cursor->data : nullptr;
}

static inline void* ListFirst(PtrList_t* list)
{
    list->cursor = list->head;
    return ListCurrent(list);
}

static inline void* ListNext(PtrList_t* list)
{
    if (list->cursor)
        list->cursor = list->cursor->next;
    return ListCurrent(list);
}

// Moves the trigger's sphere to a new centre.
static inline void SetSphereCentre(CTrigger* trigger, const float* centre)
{
    Vec4* to = (Vec4*)&((SearchSphere_t*)trigger->sphere)->centre;
    to->x = centre[0];
    to->y = centre[1];
    to->z = centre[2];
    to->w = centre[3];
}

static inline void SetSphereRadius(CTrigger* trigger, float radius)
{
    SearchSphere_t* sphere = (SearchSphere_t*)trigger->sphere;
    sphere->radius = radius;
    sphere->radiusSq = radius * radius;
}

// Gives the trigger a new sphere (null when there is no memory).
static inline void CreateSphere(CTrigger* trigger, const float* centre, float radius)
{
    SearchSphere_t* sphere = (SearchSphere_t*)Mem_Alloc_00580ED0(0x28);
    if (sphere)
        sphere = SearchSphere_t_Constructor_0043EA00(sphere, centre, radius);
    trigger->sphere = sphere;
}

// Something touches the mover: both become dynamic, unless the other one has mesh collision.
// @fn 0x0052F1F0 void(ecx,s0,s1)
extern "C" void CMover_OnContact_0052F1F0(CMover* self, void* contact, CEntity* other)
{
    if (!other)
        return;
    CEntity_SetDynamic_004E60D0(self);
    if (!(other->flags & 8))
        CEntity_SetDynamic_004E60D0(other);
}

// True when the mover is closer to its target than the arrive distance.
// @fn 0x0052F570 eax(ecx)
extern "C" int32_t CMover_HasReachedTarget_0052F570(CMover* self)
{
    float delta[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(delta, self->targetPosition, EntityPosition(self));
    float distance = Vec3_Length_0060DA40(delta);
    return self->arriveDistance > distance ? 1 : 0;
}

// Sets the mover going. The test looks meant for a signed speed, but a length is never
// negative, so in practice it always goes forward (state 1).
// @fn 0x0052F5E0 void(ecx)
extern "C" void CMover_Start_0052F5E0(CMover* self)
{
    if (Vec3_Length_0060DA40(self->direction) < 0.0f)
        CMover_SetState_0052F490(self, 2);
    else
        CMover_SetState_0052F490(self, 1);
}

// Constructor.
// @fn 0x0052FA30 eax(ecx,s0)
extern "C" CMover* CMover_CMover_0052FA30(CMover* self, word_t instanceData)
{
    CEntity_Constructor_004E6750(self, instanceData);
    self->speed = 0.2f;
    self->vtable = (void**)vt_CMover_00661274;
    self->nextState = 3;
    self->state = 0;
    for (int i = 0; i < 4; i++)
        self->targetPosition[i] = 0.0f;
    AT(float, self, 0x1D4) = 0.0f;
    AT(float, self, 0x1D8) = 5.0f;
    self->direction[0] = 0.0f;
    self->direction[1] = 0.1f;
    self->direction[2] = 0.0f;
    self->direction[3] = 0.0f;
    // `slowing` is left as it was.
    for (int i = 0; i < 4; i++)
        AT(float, self, 0x1F0 + i * 4) = 0.0f;
    self->arriveDistance = 0.1f;
    PtrList_t* passengers = (PtrList_t*)self->passengers;
    passengers->count = 0;
    passengers->head = nullptr;
    passengers->tail = nullptr;
    passengers->cursor = nullptr;
    CMover_SetState_0052F490(self, 0);
    return self;
}

// Virtual destructor; bit 0 of the flags also frees the memory.
// @fn 0x0052FB20 eax(ecx,s0:b)
extern "C" CMover* CMover_ScalarDeletingDtor_0052FB20(CMover* self, uint8_t flags)
{
    Sub_0052FB00(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// Destructor: frees the saved matrix.
// @fn 0x00530A20 void(ecx)
extern "C" void CSlideDoor_Dtor_00530A20(CSlideDoor* self)
{
    self->vtable = (void**)vt_CSlideDoor_006612F4;
    if (self->initialMatrix)
        Mem_Free_00580EF0(self->initialMatrix);
    CEntity_Destructor_004E79A0(self);
}

// Ties an entity to the door, remembering where it is relative to the closed position.
// A mover also gets the door as a passenger.
// @fn 0x00530A50 void(ecx,s0)
extern "C" void CSlideDoor_AttachEntity_00530A50(CSlideDoor* self, CEntity* entity)
{
    if (!entity)
        return;
    self->attachedEntity = entity;
    float offset[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(offset, self->closedPosition, EntityPosition(entity));
    for (int i = 0; i < 4; i++)
        self->attachedOffset[i] = offset[i];

    CMover* mover = (CMover*)self->attachedEntity;
    if ((mover->classFlags & 0x4000001) == 0x4000001)
        CMover_AddPassenger_0052F740(mover, self);
}

// Virtual destructor; bit 0 of the flags also frees the memory.
// @fn 0x00531210 eax(ecx,s0:b)
extern "C" CSlideDoor* CSlideDoor_ScalarDeletingDtor_00531210(CSlideDoor* self, uint8_t flags)
{
    CSlideDoor_Dtor_00530A20(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// The switch was used: when it was the player, its script gets event 3.
// @fn 0x00531280 void(ecx)
extern "C" void CSwitch_OnUsed_00531280(CSwitch* self)
{
    CUseable_OnUsed_00533680(self);
    if (!self->canToggle && self->user == g_Player_00789490)
        TriggerEntityEvent_005DFCC0(self, 3);
}

// Virtual destructor; bit 0 of the flags also frees the memory.
// @fn 0x005312C0 eax(ecx,s0:b)
extern "C" CSwitch* CSwitch_ScalarDeletingDtor_005312C0(CSwitch* self, uint8_t flags)
{
    Sub_00531270(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// Turns the switch on (1) or off (0), with its animation when that changes something.
// @fn 0x005312E0 void(ecx,s0)
extern "C" void CSwitch_SetState_005312E0(CSwitch* self, int32_t on)
{
    CUseableTypeData* typeData = (CUseableTypeData*)self->typeData;
    if (on == 1) {
        if (CSwitch_IsOn_005312B0(self) != 1)
            CUseable_PlayUseAnim_00533580(self, 0.0f);
        self->state = 1;
    } else if (on == 0) {
        if (CSwitch_IsOn_005312B0(self) != 0)
            CUseable_PlayUseAnim_00533580(self, 0.0f);
        self->state = 2;
    }
    if (typeData->switchModel)
        CEntity_LockDamageState_004E2280(self, self->state == 1 ? 1 : 0);
}

// Reads the trigger's volume type and size.
// @fn 0x00531390 void(ecx,s0)
extern "C" void CTrigger_LoadSettings_00531390(CTrigger* self, void* settings)
{
    // Original bug: without a "Type" setting the variable is never set. It shares its place
    // with the argument, so the type becomes the settings pointer.
    word_t type = (word_t)settings;
    CInstanceData_t_GetInt_00586DE0(settings, "Type", (int32_t*)&type);
    CInstanceData_t_GetFloat_00586E80(settings, "Size", &self->size);
    self->volumeType = (int32_t)type;
}

// Writes the same two settings; returns the number of bytes written.
// @fn 0x005313D0 eax(ecx,s0)
extern "C" int32_t CTrigger_SaveSettings_005313D0(CTrigger* self, void* cursor)
{
    CInstanceDataWriter_t writer;
    CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(&writer, cursor);
    int32_t typeBytes = CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Type", self->volumeType);
    int32_t sizeBytes = CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "Size", self->size);
    NullStub_004E1150();  // the writer's empty destructor
    return sizeBytes + typeBytes;
}

// Draws the trigger. A save point glows, and is not drawn at all without flag 0x4000000.
// @fn 0x00531460 void(ecx)
extern "C" void CTrigger_Render_00531460(CTrigger* self)
{
    if (self->savePointState) {
        if (!(self->flags & 0x4000000))
            return;
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        AddCorona_00541400(self->clump, offset, 1.5f, 20, 80, 120);
    }
    CEntity_Render_004E5D90(self);
}

// Debug drawing, emptied in this build.
// @fn 0x005314B0 void(ecx)
extern "C" void CTrigger_RenderDebug_005314B0(CTrigger* self)
{
    if (self->savePointState && !(self->flags & 0x4000000))
        return;
    NullStub_004E1150();
}

// Gives the trigger's sphere this radius, centred on the entity; makes the sphere if needed.
// @fn 0x00531600 void(ecx,s0)
extern "C" void CTrigger_SetRadius_00531600(CTrigger* self, float radius)
{
    if (self->sphere) {
        SetSphereCentre(self, EntityPosition(self));
        SetSphereRadius(self, radius);
    } else {
        // Allocated first: the original reads the position only after that call.
        SearchSphere_t* sphere = (SearchSphere_t*)Mem_Alloc_00580ED0(0x28);
        if (sphere)
            sphere = SearchSphere_t_Constructor_0043EA00(sphere, EntityPosition(self), radius);
        self->sphere = sphere;
    }
}

// Moves and turns the trigger, and its sphere with it.
// @fn 0x00531690 void(ecx,s0,s1)
extern "C" void CTrigger_SetMatrix_00531690(CTrigger* self, Vec4* position, const Quat* rotation)
{
    CEntity_SetRotation_004E35F0(self, position, rotation);
    Quat_SetFromMatrix_0057F770(&AT(Quat, self, 0x1D8), EntityMatrix(self));
    if (self->volumeType != 1)
        return;
    if (self->sphere) {
        SetSphereCentre(self, &position->x);
        SetSphereRadius(self, ((SearchSphere_t*)self->sphere)->radius);
    } else {
        CreateSphere(self, &position->x, 1.0f);
    }
    CTrigger_SetRadius_00531600(self, self->size);
}

// Did an entity of this class come in this frame?
// @fn 0x005318F0 eax(ecx,s0)
extern "C" int32_t CTrigger_HasEntityIdEntered_005318F0(CTrigger* self, int32_t classId)
{
    for (void* entity = ListFirst(self->enteredEntities); entity; entity = ListNext(self->enteredEntities)) {
        if (CEntity_GetClassId_004E1DB0((CEntity*)entity) == classId)
            return 1;
    }
    return 0;
}

// Did this entity come in this frame?
// @fn 0x00531A20 eax(ecx,s0)
extern "C" int32_t CTrigger_HasEntityEntered_00531A20(CTrigger* self, CEntity* wanted)
{
    for (void* entity = ListFirst(self->enteredEntities); entity; entity = ListNext(self->enteredEntities)) {
        if (entity == wanted)
            return 1;
    }
    return 0;
}

// Is this entity inside, and was it already last frame?
// @fn 0x00531A80 eax(ecx,s0)
extern "C" int32_t CTrigger_IsEntityInside_00531A80(CTrigger* self, CEntity* wanted)
{
    for (void* entity = ListFirst(self->stayingEntities); entity; entity = ListNext(self->stayingEntities)) {
        if (entity == wanted)
            return 1;
    }
    return 0;
}

// Constructor. Leaves volumeType, size and savePointTime unset.
// @fn 0x00532100 eax(ecx,s0)
extern "C" CTrigger* CTrigger_CTrigger_00532100(CTrigger* self, word_t instanceData)
{
    CEntity_Constructor_004E6750(self, instanceData);
    self->vtable = (void**)vt_CTrigger_00661414;
    for (int i = 0; i < 4; i++) {
        self->boxMin[i] = 0.0f;
        self->boxMax[i] = 0.0f;
    }
    self->hasFocus = false;
    self->focusStart = true;
    AT(uint8_t, self, 0x1EA) = 0;
    self->sphere = nullptr;
    self->box = nullptr;
    self->axisBox = nullptr;
    self->enteredEntities = nullptr;
    self->stayingEntities = nullptr;
    self->previousEntities = nullptr;
    self->parent = nullptr;
    self->savePointState = 0;
    self->filterMask = 0x200;
    CTrigger_AllocLists_00531540(self);
    Quat_SetFromEuler_0057F980(&AT(Quat, self, 0x1D8), 0.0f, 0.0f, 1.0f);
    self->flags |= 0x4000000;
    return self;
}

// Files the entity of one collision hit as new in the trigger (its script gets event 4)
// or as staying inside.
// @fn 0x005321D0 void(ecx,s0)
extern "C" void CTrigger_AddContactEntity_005321D0(CTrigger* self, ColResult_t* hit)
{
    // Kind 8 is a hit on an entity. Any other kind leaves null here, which crashes below when
    // the trigger has a parent; the original does not check.
    CEntity* entity = hit->hitKind == 8 ? hit->entity : nullptr;
    if (self->parent == entity)
        return;
    if (!CTrigger_WasEntityInside_005D2AD0(self, entity) && !(entity->flags & 6)) {
        PtrList_t_PushFront_00556F10(self->enteredEntities, entity);
        RestartEntityEvent_005DF960(self, 4);
    } else {
        PtrList_t_PushFront_00556F10(self->stayingEntities, entity);
    }
}

// Forgets an entity that is going away.
// @fn 0x00532FF0 void(ecx,s0)
extern "C" void CTrigger_RemoveEntity_00532FF0(CTrigger* self, CEntity* removed)
{
    if (!self->stayingEntities)
        return;
    for (void* entity = ListFirst(self->stayingEntities); entity; entity = ListNext(self->stayingEntities)) {
        if (entity == removed)
            LinkedList_t_Remove_004EBA80(self->stayingEntities, self->stayingEntities->cursor);
    }
}

// Makes the trigger a sphere.
// @fn 0x00533190 void(ecx,s0:4,s4)
extern "C" void CTrigger_SetSphere_00533190(CTrigger* self, Vec4 centre, float radius)
{
    if (self->volumeType != 1)
        CTrigger_Reset_00533170(self, 1);
    if (self->sphere) {
        SetSphereCentre(self, &centre.x);
        SetSphereRadius(self, radius);
    } else {
        CreateSphere(self, &centre.x, radius);
    }
    self->size = radius;
    self->boxMin[0] = centre.x;
    self->boxMin[1] = centre.y;
    self->boxMin[2] = centre.z;
    self->boxMin[3] = centre.w;
}

// Virtual destructor; bit 0 of the flags also frees the memory.
// @fn 0x00533520 eax(ecx,s0:b)
extern "C" CTrigger* CTrigger_ScalarDeletingDtor_00533520(CTrigger* self, uint8_t flags)
{
    Sub_00533150(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// Name of the user's animation with this index, or null when it is empty.
// @fn 0x00533540 eax(ecx,s0)
extern "C" char* CUseableTypeData_GetUserAnimName_00533540(CUseableTypeData* self, int32_t index)
{
    String_t* names = &AT(String_t, self, 0x198);
    return names[index].length ? names[index].text : nullptr;
}

// Name of the animation for the held collectable, or null when it is empty.
// @fn 0x00533560 eax(ecx)
extern "C" char* CUseableTypeData_GetString1C4_00533560(CUseableTypeData* self)
{
    return self->collectableAnimLen ? self->collectableAnim : nullptr;
}

// The object was used: flips its state, collisions and model as its type says, then tells the
// script (event 0x46). With `canToggle` set it only sends event 0x63 (?).
// @fn 0x00533680 void(ecx)
extern "C" void CUseable_OnUsed_00533680(CUseable* self)
{
    if (self->canToggle) {
        TriggerEntityEvent_005DFCC0(self, 0x63);
        return;
    }
    CUseableTypeData* typeData = (CUseableTypeData*)self->typeData;
    self->state = typeData->twoState && self->state == 1 ? 2 : 1;
    if (typeData->turnOffCollisions && self->collisionObject)
        AT(uint8_t, self->collisionObject, 0x36) |= 1;
    if (typeData->switchModel)
        CEntity_LockDamageState_004E2280(self, self->state == 1 ? 1 : 0);
    TriggerEntityEvent_005DFCC0(self, 0x46);
}

// How far the object's animation is, from 0 to 1.
// @fn 0x00533990 st0(ecx)
extern "C" float CUseable_GetAnimProgress_00533990(CUseable* self)
{
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->animAssociation;
    if (!anim)
        return 0.0f;
    return anim->currentTime / ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
}

// Seconds until the object's animation ends, or -1 when none is running.
// @fn 0x005339C0 st0(ecx)
extern "C" float CUseable_GetAnimTimeLeft_005339C0(CUseable* self)
{
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->animAssociation;
    if (!anim || anim->speed == 0.0f)
        return -1.0f;
    if (anim->flags & 0x200) {  // playing backwards
        float left = anim->currentTime / anim->speed;
        return (float)fabs(left);
    }
    double remaining = (double)((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime - anim->currentTime;
    float left = (float)(remaining / anim->speed);
    return (float)fabs(left);
}

// Damage: an object with a destroy time plays its animation and counts as used; any other one
// takes the damage like a plain entity.
// @fn 0x00533A40 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CUseable_TakeDamage_00533A40(CUseable* self, float damage, int32_t damageClass, word_t a3, word_t a4)
{
    CUseableTypeData* typeData = (CUseableTypeData*)self->typeData;
    if (damageClass < typeData->armourClass)
        return 0;
    if (typeData->destroyTime > 0.0f) {
        CUseable_PlayUseAnim_00533580(self, typeData->destroyTime);
        CallThis<void>(VFUNC(self, 0x7C), self);  // OnUsed
        return 1;
    }
    return CEntity_ApplyDamage_004E73E0(self, damage, damageClass, a3, 0);
}

// Are the two points at most this far apart?
// @fn 0x00533D90 al(s0,s1,s2)
extern "C" bool CUseable_IsWithinDistance2_00533D90(const float* a, const float* b, float distance)
{
    float delta[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(delta, a, b);
    float lengthSq = Vec3_LengthSquared_0060DA30(delta);
    return distance * distance >= lengthSq;
}

// Where the user stands, near the focus point: the focus plus the scaled offset from the hotspot
// to the object, at the height of the focus.
// @fn 0x005342F0 eax(ecx,s0)
extern "C" Vec4* CUseable_GetStandPosition_005342F0(CUseable* self, Vec4* out)
{
    float scale = ((CUseableTypeData*)self->typeData)->mirrorUseableOffset;
    float fromHotspot[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(fromHotspot, EntityPosition(self), &self->hotspot->x);
    float scaled[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(scaled, fromHotspot, scale);

    *out = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&out->x, &self->focus->x, scaled);
    out->y = self->focus->y;
    return out;
}

// The stand position moved by the offset from the hotspot to the object, at hotspot height.
// @fn 0x00534580 eax(ecx,s0)
extern "C" Vec4* CUseable_GetUserTargetPosition_00534580(CUseable* self, Vec4* out)
{
    float fromHotspot[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(fromHotspot, EntityPosition(self), &self->hotspot->x);
    Vec4 storage;
    Vec4* stand = CUseable_GetStandPosition_005342F0(self, &storage);

    *out = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&out->x, &stand->x, fromHotspot);
    out->y = self->hotspot->y;
    return out;
}

// Destructor: throws the user off, then frees the animation, the parent offset and the AI flags.
// @fn 0x005351D0 void(ecx)
extern "C" void CUseable_Dtor_005351D0(CUseable* self)
{
    self->vtable = (void**)vt_CUseable_006614EC;
    if (self->user)
        CUseable_TryAbortUse_00533880(self, 1);
    if (self->animAssociation)
        QueueAnimDelete_007D1270(self->animAssociation);
    if (self->parentOffset)
        Mem_Free_00580EF0(self->parentOffset);

    // Begin, end and capacity of the vector of AiUseFlag (the vector itself starts at 0x1EC).
    if (AT(void*, self, 0x1F0))
        Mem_Free_00580EF0(AT(void*, self, 0x1F0));
    AT(void*, self, 0x1F0) = nullptr;
    AT(void*, self, 0x1F4) = nullptr;
    AT(void*, self, 0x1F8) = nullptr;
    CEntity_Destructor_004E79A0(self);
}

// Virtual destructor; bit 0 of the flags also frees the memory.
// @fn 0x00535250 eax(ecx,s0:b)
extern "C" CUseable* CUseable_ScalarDeletingDtor_00535250(CUseable* self, uint8_t flags)
{
    CUseable_Dtor_005351D0(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// Reads one AI use setting; when it is there and not zero, adds it to the list under this id.
// (A method of CUseable in the original, but it never uses the object.)
// @fn 0x005356C0 void(s0,s1,s2:b,s3)
extern "C" void ReadAiUseFlag_005356C0(void* settings, const char* name, uint8_t id, void* flags)
{
    int32_t value = 0;
    CInstanceData_t_GetInt_00586DE0(settings, name, &value);
    if (value) {
        AiUseFlag flag = {id, (uint8_t)value};
        vector_u16_t_PushBack_00535640(flags, &flag);
    }
}

// Removes the light from the world and frees the two names.
// @fn 0x00537230 void(ecx)
extern "C" void HeliSearchlight_t_Release_00537230(HeliSearchlight_t* self)
{
    if (self->light) {
        CEntity_OnRemoved_004E4A00((CEntity*)self->light);
        self->light = nullptr;
    }
    String_t_Dtor_005FDB40((String_t*)&self->lightName);
    String_t_Dtor_005FDB40((String_t*)&self->targetName);
}

// Height offset of a hovering helicopter: a sine of 0.6 that repeats every 8192 ms.
// @fn 0x00537450 st0()
extern "C" float GetBobOffset_00537450()
{
    int32_t phase = (int32_t)(g_GameTimeMs_006ECE6C & 0x1FFF);
    float angle = (float)(phase * 0.0007669904152862728);  // 2 pi / 8192
    float sine = (float)sin(angle);
    return (float)(sine * (double)0.6f);
}

// Turns the top rotor about its own axis, keeping its position, and advances the shared angle.
// @fn 0x00537710 void(ecx)
extern "C" void CHelicopter_SpinRotor_00537710(neo_CHelicopter* self)
{
    if (!self->topRotorBone)
        return;
    Frame_t* rotor = (Frame_t*)self->topRotorBone;
    Vec4 position = *(Vec4*)rotor->local.m[3];
    float axis[4] = {0.0f, 1.0f, 0.0f, 0.0f};
    Matrix_SetRotateAxisAngle_0057E440(&rotor->local, axis, g_HeliRotorAngle_00759520);

    rotor = (Frame_t*)self->topRotorBone;
    *(Vec4*)rotor->local.m[3] = position;
    Frame_t_MarkDirty_005C0820(rotor);

    float seconds = g_FrameTime_006ECE68;
    if (!(seconds > 0.0f))
        seconds = 0.0001f;
    g_HeliRotorAngle_00759520 = (float)(seconds * 360.0 * 15.0 + g_HeliRotorAngle_00759520);
}
