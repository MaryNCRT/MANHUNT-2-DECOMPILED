// Doors, movers, triggers and useable objects: the delayed push of a door pair, linking two doors,
// mover contacts, trigger volumes that follow an entity, and using an object.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CInstanceData_t.h"
#include "mh2/classes/CMover.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/String_t.h"

// One AI use of an object: which one, and the value it has in the level's settings.
struct AiUseFlag {
    uint8_t id;
    uint8_t value;
};

// MSVC 2005 std::vector and its checked iterator.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, never set here
    T* first;
    T* last;
    T* end;  // end of the storage
};
template <class T> struct StdVectorIterator {
    StdVector<T>* container;
    T* position;
};

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern ColResult_t** g_MeshContacts_0070525C;
extern uint32_t g_MeshContactCount_00705260;
extern const Vec4 g_AxisY_006B3228;
extern float g_MatrixBlendTime_00699180;  // seconds the user takes to move into place

void Mem_Free_00580EF0(void* memory);
void _invalid_parameter_noinfo_00618954();

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3_Length_0060DA40(const void* v);
int32_t Vec3IsZero_0041A300(const void* self);
void Vec3Normalise_0041A840(void* self);
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
float ACos_004226E0(float x);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);

int32_t HasAnyContacts_004D0E70();
void MarkIgnoreEntity_004D1040(CEntity* entity);
void PopIgnoreEntity_004D1030();
void CColData_SavePreviousPosition_004D2FB0(CColData* self);
int32_t CColData_RestorePreviousPosition_004D3000(CColData* self);
void CColData_SetMatrix_004D0DF0(CColData* self, Matrix* matrix);
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
void CPointMassPhysics_SetVelocity_0058B470(CPointMassPhysics* self, const Vec4* velocity);

void CEntity_LoadSettings_004E1A70(CEntity* self, CInstanceData_t* settings);
void CEntity_ResolveMeshContacts_004E1F80(CEntity* self, int32_t* hardContacts, int32_t* softContacts);
int32_t CEntity_OnPhysicsStuck_004E2020(CEntity* self);
void CDoor_ResetAutoOpen_0052B9E0(CDoor* self);

void CUseable_PreUpdate_00533E00(CUseable* self);
bool CUseable_IsWithinDistance2_00533D90(const float* a, const float* b, float distance);
Vec4* CUseable_GetStandPosition_005342F0(CUseable* self, Vec4* out);
Vec4* CUseable_GetUserTargetPosition_00534580(CUseable* self, Vec4* out);
void CUseable_PlayUseAnim_00533580(CUseable* self, float startTime);
char* CUseableTypeData_GetUserAnimName_00533540(CUseableTypeData* self, int32_t index);
char* CUseableTypeData_GetString1C4_00533560(CUseableTypeData* self);
void ReadAiUseFlag_005356C0(void* settings, const char* name, uint8_t id, void* flags);
StdVectorIterator<AiUseFlag>* vector_u16_t_Erase_00535100(StdVector<AiUseFlag>* self,
    StdVectorIterator<AiUseFlag>* result, StdVectorIterator<AiUseFlag> first, StdVectorIterator<AiUseFlag> last);
void vector_u16_t_Reserve_005354B0(StdVector<AiUseFlag>* self, uint32_t count);
void vector_u16_t_PushBack_00535640(StdVector<AiUseFlag>* self, const AiUseFlag* value);

void* GetPedHeldObject_004E8A10(CPed* ped);
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
CAnimBlendAssociation* CCollectable_PlayAnim_00528B90(CCollectable* self, CAnimBlendHierarchy_t* hierarchy,
                                                      int32_t play);
CAnimBlendHierarchy_t* FindHierarchy_00432931(const char* name, const char* groupName, bool searchAll);
int32_t CPed_TestMatrixFits_0041F061(CPed* self, Matrix* matrix);
void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow,
                                 int32_t skipFitTest, int32_t freeze);
void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);
void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t blendBack);
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
void CPedBodyAnim_t_SetStateUseOffSwitch_007CDBC0(CPedBodyAnim_t* self);
void CPedBodyAnim_t_SetStateUseSwitch_0048CFA0(CPedBodyAnim_t* self);
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
}
// @abi 0x00580EF0 void(s0)
// @abi 0x00618954 void()
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060D910 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A840 void(ecx)
// @abi 0x00580410 void(ecx,s0,s1)
// @abi 0x004226E0 st0(s0)
// @abi 0x005C0880 void(ecx)
// @abi 0x00414CD0 void(ecx)
// @abi 0x004D0E70 eax()
// @abi 0x004D1040 void(s0)
// @abi 0x004D1030 void()
// @abi 0x004D2FB0 void(ecx)
// @abi 0x004D3000 eax(ecx)
// @abi 0x004D0DF0 void(ecx,s0)
// @abi 0x004D1FE0 eax(ecx)
// @abi 0x0058B470 void(ecx,s0)
// @abi 0x004E1A70 void(ecx,s0)
// @abi 0x004E1F80 void(ecx,s0,s1)
// @abi 0x004E2020 eax(ecx)
// @abi 0x0052B9E0 void(ecx)
// @abi 0x00533E00 void(ecx)
// @abi 0x00533D90 al(s0,s1,s2)
// @abi 0x005342F0 eax(ecx,s0)
// @abi 0x00534580 eax(ecx,s0)
// @abi 0x00533580 void(ecx,s0)
// @abi 0x00533540 eax(ecx,s0)
// @abi 0x00533560 eax(ecx)
// @abi 0x005356C0 void(s0,s1,s2:b,s3)
// @abi 0x00535100 eax(ecx,s0,s1:2,s3:2)
// @abi 0x005354B0 void(ecx,s0)
// @abi 0x00535640 void(ecx,s0)
// @abi 0x004E8A10 eax(ecx)
// @abi 0x00421A6F eax(ecx)
// @abi 0x00528B90 eax(ecx,s0,s1)
// @abi 0x00432931 eax(s0,s1,s2:b)
// @abi 0x0041F061 eax(ecx,s0)
// @abi 0x00506F50 void(ecx,s0,s1,s2,s3,s4)
// @abi 0x004FF6D0 void(ecx)
// @abi 0x004FF260 void(ecx,s0)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x007CDBC0 void(ecx)
// @abi 0x0048CFA0 void(ecx)
// @abi 0x0048E970 void(ecx,s0)
// @abi 0x0048C950 void(ecx,s0,s1)

enum { SHAPE_LINE = 6, SHAPE_IGNORED = 12 };  // ColResult_t shape types
enum { HIT_ENTITY = 8 };                      // ColResult_t::hitKind
enum { TRIGGER_SPHERE = 1, TRIGGER_LINE = 2, TRIGGER_AXIS_BOX = 3 };
enum { BODY_STATE_USE = 0x30 };  // CPedBodyAnim_t::currentState
static const uint32_t CLASS_PLAYER = 0x20F;

static inline Frame_t* RootFrame(const CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame;
}

static inline Vec4* RowOf(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

// The entity's position: the last row of the root frame's matrix.
static inline Vec4* PositionOf(const CEntity* entity)
{
    return RowOf(&RootFrame(entity)->local, 3);
}

static inline bool IsClass(uint32_t flags, uint32_t mask)
{
    return (flags & mask) == mask;
}

// Where the object is used from, and the point the user looks at while using it.
static inline const Vec4* GetHotspot(CEntity* entity)
{
    return CallThis<const Vec4*>(VFUNC(entity, 0x80), entity);
}

static inline const Vec4* GetFocus(CEntity* entity)
{
    return CallThis<const Vec4*>(VFUNC(entity, 0x84), entity);
}

// Whether the last mesh test left contacts that count; a single ignored one does not.
static inline bool HasMeshContacts()
{
    if (g_MeshContactCount_00705260 == 1) {
        return g_MeshContacts_0070525C[0]->hitShapeType != SHAPE_IGNORED;
    }
    return g_MeshContactCount_00705260 != 0;
}

static inline CEntity* HitEntity(const ColResult_t* contact)
{
    return contact->hitKind == HIT_ENTITY ? contact->entity : nullptr;
}

// Pushes a door at its focus point, away from the side its hotspot is on.
static inline void PushDoor(CDoor* door, float strength)
{
    Vec4 pushPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&pushPoint, door->focusPos, PositionOf(door));

    const Vec4* hotspot = GetHotspot(door);
    Vec4 push = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&push, door->pairFocus, hotspot);
    push.y = 0.0f;
    Vec3Normalise_0041A840(&push);
    Vec3_Scale_0060D860(&push, &push, strength);

    void* physics = door->physics;
    CallThis<void>(VFUNC(physics, 0x3C), physics);  // Wake
    CallThis<void>(VFUNC(physics, 0x54), physics, &push, &pushPoint, (int32_t)0);  // ApplyWorldImpulse
}

// Before each update: pushes the door open once its delay has passed. Of a linked pair both doors
// get half of the push.
// @fn 0x0052C400 void(ecx)
extern "C" void CDoor_PreUpdate_0052C400(CDoor* self)
{
    CUseable_PreUpdate_00533E00(self);
    if (!self->autoOpenPending) {
        return;
    }
    float now = (float)(g_GameTimeMs_006ECE6C / 1000.0);
    double waited = (double)now - self->autoOpenTime;
    if (!(waited > self->autoOpenDelay)) {
        return;
    }

    CDoor_ResetAutoOpen_0052B9E0(self);
    if (self->adjacentDoor) {
        PushDoor(self->adjacentDoor, 40.0f);
        PushDoor(self, 40.0f);
    } else {
        PushDoor(self, 80.0f);
    }
}

// out = the point halfway between a and b.
static inline void MidPoint(Vec4* out, const Vec4* a, const Vec4* b)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, b, a);
    Vec4 half = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&half, &delta, 0.5f);
    *out = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(out, a, &half);
}

// Puts a hotspot in `front` or `back`, by the side of the doors' middle it is on.
static inline void SortHotspot(const Vec4* hotspot, const Vec4* middle, const Vec4* axis, Vec4* front, Vec4* back)
{
    Vec4 toMiddle = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toMiddle, middle, hotspot);
    if (Vec3_Dot_0060D8E0(axis, &toMiddle) > 0.0f) {
        *front = *hotspot;
    } else {
        *back = *hotspot;
    }
}

// Makes a pair of two doors: they share one focus point between them and, on each side, one
// hotspot halfway between their own. Does nothing when the door already has a partner.
// @fn 0x0052C830 void(ecx,s0)
extern "C" void CDoor_LinkAdjacentDoor_0052C830(CDoor* self, CDoor* other)
{
    if (self->adjacentDoor) {
        return;
    }
    self->adjacentDoor = other;
    other->adjacentDoor = self;

    const Vec4* ownFocus = GetFocus(self);
    const Vec4* otherFocus = GetFocus(other);
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, otherFocus, ownFocus);
    Vec4 half = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&half, &delta, 0.5f);
    ownFocus = GetFocus(self);
    Vec4 sharedFocus = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sharedFocus, ownFocus, &half);

    Vec4* middle = (Vec4*)self->focusPos;
    *middle = sharedFocus;
    *(Vec4*)other->focusPos = *middle;

    Vec4* ownHotspot = (Vec4*)self->hotspotPos;
    Vec4* ownMirror = (Vec4*)self->hotspotMirror;
    Vec4* otherHotspot = (Vec4*)other->hotspotPos;
    Vec4* otherMirror = (Vec4*)other->hotspotMirror;

    // From this door's hotspot through the door to the other side.
    Vec4 axis = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&axis, ownMirror, ownHotspot);

    Vec4 ownFront = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 ownBack = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 otherFront = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 otherBack = {0.0f, 0.0f, 0.0f, 0.0f};
    SortHotspot(ownHotspot, middle, &axis, &ownFront, &ownBack);
    SortHotspot(ownMirror, middle, &axis, &ownFront, &ownBack);
    SortHotspot(otherHotspot, middle, &axis, &otherFront, &otherBack);
    SortHotspot(otherMirror, middle, &axis, &otherFront, &otherBack);

    Vec4 sharedFront;
    MidPoint(&sharedFront, &ownFront, &otherFront);
    Vec4 sharedBack;
    MidPoint(&sharedBack, &ownBack, &otherBack);

    *otherHotspot = sharedFront;
    *ownHotspot = *otherHotspot;
    *otherMirror = sharedBack;
    *ownMirror = *otherMirror;
}

// Decides whether a mover may keep the position it just moved to. Entities whose own collision lines
// touch its mesh (a ped standing on it) are carried along; a character underneath it stops it.
// Returns 1 when all is handled.
// @fn 0x0052F210 eax(ecx,s0)
extern "C" int32_t CMover_HandleContacts_0052F210(CMover* self, word_t /*unused*/)
{
    int32_t hardContacts = 0;
    int32_t softContacts = 0;
    if (HasAnyContacts_004D0E70() || HasMeshContacts()) {
        for (uint32_t i = 0; i < g_MeshContactCount_00705260; i++) {
            ColResult_t* contact = g_MeshContacts_0070525C[i];
            if (contact->hitShapeType == SHAPE_IGNORED) {
                continue;
            }
            if (contact->queryShapeType == SHAPE_LINE) {
                // The original does not check for a hit that is not an entity.
                CPointMassPhysics* physics = (CPointMassPhysics*)HitEntity(contact)->physics;
                Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
                Vec3_Add_0060D800(&velocity, ((CPointMassPhysics*)self->physics)->velocity, physics->velocity);
                if (IsClass(HitEntity(contact)->classFlags, CLASS_PLAYER)) {
                    velocity.y = 0.0f;
                }
                CPointMassPhysics_SetVelocity_0058B470(physics, &velocity);
                contact->hitShapeType = SHAPE_IGNORED;
            } else if (contact->noResponse) {
                hardContacts++;
            } else {
                softContacts++;
            }
        }

        self->slowing = 0;
        if (softContacts != 0) {
            Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
            for (uint32_t i = 0; i < g_MeshContactCount_00705260; i++) {
                ColResult_t* contact = g_MeshContacts_0070525C[i];
                if (contact->hitKind != HIT_ENTITY || !IsClass(contact->entity->classFlags, 0xF)) {
                    continue;
                }
                if (!(Vec3_Dot_0060D8E0(&contact->normal, &up) > 0.866f)) {  // normal points from the character to the mover
                    continue;
                }
                Vec4 stopped = {0.0f, 0.0f, 0.0f, 0.0f};
                CPointMassPhysics_SetVelocity_0058B470((CPointMassPhysics*)self->physics, &stopped);
                CallThis<void>(VFUNC(self->physics, 0x2C), self->physics);  // back to the saved state
                CColData_RestorePreviousPosition_004D3000((CColData*)self->collisionObject);
                self->slowing = 1;
                AT(Vec4, self, 0x1F0) = *PositionOf(self);  // where it was blocked
                return 1;
            }
        }

        // Takes the contacts it could resolve off the two counts.
        CEntity_ResolveMeshContacts_004E1F80(self, &hardContacts, &softContacts);
        if (hardContacts != 0 || softContacts != 0) {
            CallThis<void>(VFUNC(self->physics, 0x2C), self->physics);
            CColData_RestorePreviousPosition_004D3000((CColData*)self->collisionObject);
            return CEntity_OnPhysicsStuck_004E2020(self);
        }
    }

    CallThis<void>(VFUNC(self->physics, 0x28), self->physics);  // keep the new state
    CColData_SavePreviousPosition_004D2FB0((CColData*)self->collisionObject);
    self->flags &= ~0x1000u;
    self->stuckCount = 0;
    return 1;
}

// Moves the trigger's volume along with the entity it is attached to.
// @fn 0x00531C80 void(ecx)
extern "C" void CTrigger_UpdateAttachedVolume_00531C80(CTrigger* self)
{
    const Vec4* boxMin = (const Vec4*)self->boxMin;
    const Vec4* boxMax = (const Vec4*)self->boxMax;

    switch (self->volumeType) {
    case TRIGGER_SPHERE: {
        Frame_t* frame = RootFrame((CEntity*)self->parent);
        float parentHeight = frame->local.m[3][1];
        Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
        if (frame->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(frame);
        }
        Vec3_TransformBy_00580410(&centre, boxMin, &frame->world);
        // The height ignores the parent's rotation.
        centre.y = boxMin->y + parentHeight;
        *(Vec4*)self->sphere = centre;
        break;
    }
    case TRIGGER_LINE: {
        // A line across the space in front of the parent, between opposite corners of the box.
        Matrix* matrix = &RootFrame((CEntity*)self->parent)->local;
        Vec4 origin = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&origin, RowOf(matrix, 3), RowOf(matrix, 2));
        float depth = boxMax->z - boxMin->z;
        float width = boxMax->x - boxMin->x;

        Vec4 forward = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&forward, RowOf(&RootFrame((CEntity*)self->parent)->local, 2), depth);
        Vec3_Scale_0060D860(&side, RowOf(&RootFrame((CEntity*)self->parent)->local, 0), width);

        Vec4 farPoint = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&farPoint, &origin, &forward);
        Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&start, &farPoint, &side);
        start.y = boxMin->y + origin.y;

        Vec4 nearPoint = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&nearPoint, &origin, &forward);
        Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&end, &nearPoint, &side);
        end.y = boxMax->y + origin.y;

        ColLine_t* line = (ColLine_t*)self->box;
        *(Vec4*)&line->Start = start;
        *(Vec4*)&line->End = end;
        ColLine_t_UpdateDirection_00414CD0(line);
        break;
    }
    case TRIGGER_AXIS_BOX: {
        // The original works out the box's centre here but never uses it.
        Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&sum, boxMin, boxMax);
        Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&centre, &sum, 0.5f);

        Vec4 worldMin = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec4 worldMax = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_TransformBy_00580410(&worldMin, boxMin, &RootFrame((CEntity*)self->parent)->local);
        Vec3_TransformBy_00580410(&worldMax, boxMax, &RootFrame((CEntity*)self->parent)->local);
        ((Vec4*)self->axisBox)[0] = worldMin;
        ((Vec4*)self->axisBox)[1] = worldMax;
        break;
    }
    }
}

// For an object its user must line up with: can the ped stand at the hotspot, turned to the focus?
// With `moveUser` set the ped is also blended to that place. `mirrored` uses the far side.
// @fn 0x00534690 eax(ecx,s0,s1,s2:b)
extern "C" int32_t CUseable_IsUserFacing_00534690(CUseable* self, CPed* user, int32_t moveUser, bool mirrored)
{
    Matrix place = {{{0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}}};
    if (!((CUseableTypeData*)self->typeData)->mustAlign) {
        return 1;
    }

    Vec4 position = *GetHotspot(self);
    Vec4 lookAt = *GetFocus(self);
    if (mirrored) {
        Vec4 storage;
        position = *CUseable_GetUserTargetPosition_00534580(self, &storage);
        lookAt = *CUseable_GetStandPosition_005342F0(self, &storage);
    }

    Vec4 toFocus = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toFocus, &lookAt, &position);
    Vec4* forward = RowOf(&place, 2);
    *forward = toFocus;
    forward->y = 0.0f;
    if (!Vec3IsZero_0041A300(forward)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(forward));
        Vec3_Scale_0060D860(forward, forward, scale);
    }
    *RowOf(&place, 1) = g_AxisY_006B3228;
    Vec3_Cross_0060D910(RowOf(&place, 0), RowOf(&place, 1), forward);
    *RowOf(&place, 3) = position;

    MarkIgnoreEntity_004D1040(self);
    int32_t fits = CPed_TestMatrixFits_0041F061(user, &place);
    PopIgnoreEntity_004D1030();
    if (!fits) {
        return 0;
    }
    if (moveUser) {
        CPed_BlendToMatrix_00506F50(user, &place, g_MatrixBlendTime_00699180, 0, 0, 1);
    }
    return 1;
}

// Whether the first item the object accepts is the petrol can. Peds that are busy may still use
// such an object.
static inline bool TakesGasCan(const CUseableTypeData* typeData)
{
    const String_t* item = &typeData->useItems[0];
    return item->length != 0 && item->text && strcmp(item->text, "Gas_Can") == 0;
}

// Starts using the object: puts the user in place, then plays the animations of the object, the
// user and what the user holds. Returns 1 when the use has begun.
// @fn 0x005348E0 eax(ecx,s0)
extern "C" int32_t CUseable_StartUse_005348E0(CUseable* self, CPed* user)
{
    CUseableTypeData* typeData = (CUseableTypeData*)self->typeData;
    if (!CallThis<int32_t>(VFUNC(user, 0x1D8), user, (int32_t)1, (int32_t)1) && !TakesGasCan(typeData)) {
        return 0;
    }
    if (self->user) {
        return 0;
    }
    if (IsClass(self->classFlags, 0x60001)) {
        self->user = user;
    }
    if (((CPedBodyAnim_t*)user->m_pBodyAnim)->currentState == BODY_STATE_USE) {
        return 0;
    }
    if (CallThis<int32_t>(VFUNC(self, 0x88), self) == 0x23) {  // use type: takes effect at once
        self->user = user;
        CallThis<void>(VFUNC(self, 0x7C), self);  // OnUsed
        self->user = nullptr;
        return 0;
    }

    const Vec4* userPosition = PositionOf(user);
    const Vec4* hotspot = GetHotspot(self);
    if (CUseable_IsWithinDistance2_00533D90(&userPosition->x, &hotspot->x, typeData->hotspotRadius)) {
        if (!CUseable_IsUserFacing_00534690(self, user, 1, false)) {
            return 0;
        }
    } else if (typeData->mirrorUseable) {
        Vec4 farSide;
        CUseable_GetUserTargetPosition_00534580(self, &farSide);
        if (CUseable_IsWithinDistance2_00533D90(&farSide.x, &PositionOf(user)->x, typeData->hotspotRadius) &&
            typeData->mirrorUseable && !CUseable_IsUserFacing_00534690(self, user, 1, true)) {
            return 0;
        }
    }

    CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)user->m_pBodyAnim;
    int32_t oldState = bodyAnim->requestedState;
    if (self->state == 1) {
        CPedBodyAnim_t_SetStateUseOffSwitch_007CDBC0(bodyAnim);
    } else {
        CPedBodyAnim_t_SetStateUseSwitch_0048CFA0(bodyAnim);
    }
    CPedBodyAnim_t_ChangeState_0048E970((CPedBodyAnim_t*)user->m_pBodyAnim, 0);
    if (((CPedBodyAnim_t*)user->m_pBodyAnim)->currentState != BODY_STATE_USE) {
        // The ped could not change to the use state: undo everything.
        CPed_EndSeparateCollisionMatrix_004FF6D0(user);
        CPed_EndMatrixBlend_004FF260(user, 1);
        CColData_SetMatrix_004D0DF0((CColData*)user->collisionObject, &RootFrame(user)->local);
        CColData_UpdateFromMatrix_004D1FE0((CColData*)user->collisionObject);
        CPedBodyAnim_t_SetBodyState_0048C950((CPedBodyAnim_t*)user->m_pBodyAnim, oldState, 0x820);
        return 0;
    }

    self->user = user;
    CPed_SetPedFlag_004F95C0(user, 0x400, 1);
    CPed_SetPedFlag_004F95C0(user, 0x800, 1);
    CUseable_PlayUseAnim_00533580(self, 0.0f);
    if (!CUseableTypeData_GetString1C4_00533560(typeData)) {
        return 1;
    }
    if (strcmp(CUseableTypeData_GetUserAnimName_00533540(typeData, 0), "Gas_Can") == 0) {
        // The petrol can is an entity the player carries, not an inventory item.
        CEntity* gasCan = (CEntity*)((CPlayer*)user)->carriedEntity;
        const char* animName = CUseableTypeData_GetString1C4_00533560(typeData);
        CallThis<void>(VFUNC(gasCan, 0x60), gasCan, animName, (int32_t)0, (int32_t)0, (int32_t)0);  // play it
        return 1;
    }
    const char* groupName = ((CUseableTypeData*)self->typeData)->animationBlock;
    CAnimBlendHierarchy_t* hierarchy =
        FindHierarchy_00432931(CUseableTypeData_GetString1C4_00533560(typeData), groupName, false);
    CCollectable* held = CCharacter_GetCurrentInventoryItem_00421A6F(user);
    AT(CAnimBlendHierarchy_t*, self, 0x1E8) = hierarchy;  // the held item's animation
    CCollectable_PlayAnim_00528B90(held, hierarchy, 1);
    return 1;
}

// Whether the ped holds something the object accepts under this name.
static inline bool HoldsUseItem(CPed* ped, const char* itemName)
{
    if (strcmp(itemName, "Gas_Can") == 0) {
        return ped->classFlags == CLASS_PLAYER && GetPedHeldObject_004E8A10(ped);
    }
    if (!CCharacter_GetCurrentInventoryItem_00421A6F(ped)) {
        return false;
    }
    CTypeData* heldType = (CTypeData*)CCharacter_GetCurrentInventoryItem_00421A6F(ped)->typeData;
    const char* heldName = heldType->nameLen ? heldType->name : nullptr;
    return strcmp(heldName, itemName) == 0;
}

// Whether the ped can use the object now: it is free and not used up, the ped holds an item it
// asks for (if any), stands near the hotspot, faces the object and fits there. `distanceSq` gets the
// squared distance from hotspot to focus when the ped faces it.
// @fn 0x00534BC0 eax(ecx,s0,s1)
extern "C" int32_t CUseable_CanBeUsed_00534BC0(CUseable* self, CPed* ped, float* distanceSq)
{
    CUseableTypeData* typeData = (CUseableTypeData*)self->typeData;
    float radius = typeData->hotspotRadius;
    float maxAngle = typeData->focusRadius;  // degrees
    if (self->user) {
        return 0;
    }
    if (!CallThis<int32_t>(VFUNC(ped, 0x1D8), ped, (int32_t)1, (int32_t)1) && !TakesGasCan(typeData)) {
        return 0;
    }
    if (!typeData->multiple && self->state != 0 && (!typeData->twoState || self->state != 1)) {
        return 0;
    }

    // An object that asks for items needs one of them in the ped's hands.
    int32_t item = 0;
    for (; item < typeData->numUseItems; item++) {
        const String_t* name = &typeData->useItems[item];
        if (HoldsUseItem(ped, name->length ? name->text : nullptr)) {
            break;
        }
    }
    if (item == typeData->numUseItems && item > 0) {
        return 0;
    }
    if (ped->classFlags == CLASS_PLAYER && (typeData->flags & 8)) {
        return 0;
    }

    // Messages of the debug version; nothing shows them any more.
    char message[80];
    if (!GetHotspot(self)) {
        sprintf(message, "Useable %s has no hotspot!", self->name);
    }
    if (!GetFocus(self)) {
        sprintf(message, "Useable %s has no focus spot!", self->name);
    }

    const Vec4* pedPosition = PositionOf(ped);
    if (!typeData->mustAlign) {
        // The original passes the squared radius to a function that squares it again.
        float radiusSq = (float)((double)radius * radius);
        return CUseable_IsWithinDistance2_00533D90(&pedPosition->x, &GetHotspot(self)->x, radiusSq) ? 1 : 0;
    }

    bool mirrored = false;
    if (!CUseable_IsWithinDistance2_00533D90(&pedPosition->x, &GetHotspot(self)->x, radius)) {
        if (!typeData->mirrorUseable) {
            return 0;
        }
        Vec4 farSide;
        CUseable_GetUserTargetPosition_00534580(self, &farSide);
        if (!CUseable_IsWithinDistance2_00533D90(&farSide.x, &PositionOf(ped)->x, radius)) {
            return 0;
        }
        mirrored = true;
    }

    // The way the ped faces, on the ground plane.
    const Vec4* forward = RowOf(&RootFrame(ped)->local, 2);
    float facingX = forward->x;
    float facingZ = forward->z;
    if (mirrored) {
        facingX = (float)(facingX * -1.0);
        facingZ = (float)(facingZ * -1.0);
    }
    float lengthSq = (float)((double)facingX * facingX + (double)facingZ * facingZ);
    float length = (float)sqrt(lengthSq);
    facingX = facingX / length;
    facingZ = facingZ / length;

    const Vec4* from;
    const Vec4* to;
    Vec4 standStorage;
    Vec4 targetStorage;
    if (mirrored) {
        from = CUseable_GetStandPosition_005342F0(self, &standStorage);
        to = CUseable_GetUserTargetPosition_00534580(self, &targetStorage);
    } else {
        from = GetHotspot(self);
        to = GetFocus(self);
    }
    Vec4 toFocus = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toFocus, to, from);

    lengthSq = (float)((double)toFocus.x * toFocus.x + (double)toFocus.z * toFocus.z);
    length = (float)sqrt(lengthSq);
    float focusX = toFocus.x / length;
    float focusZ = toFocus.z / length;
    float cosine = (float)((double)focusZ * facingZ + (double)focusX * facingX);
    if (cosine < -1.0f) {
        cosine = -1.0f;
    } else if (cosine > 1.0f) {
        cosine = 1.0f;
    }
    double angle = ACos_004226E0(cosine) * 180.0 / 3.1415927410125732;
    if (!(maxAngle >= angle)) {
        return 0;
    }
    *distanceSq = Vec3_LengthSquared_0060DA30(&toFocus);
    return CUseable_IsUserFacing_00534690(self, ped, 0, mirrored) != 0;
}

// Reads the object's level settings: the ways the AI may use it, and the sum of their values.
// @fn 0x00535700 void(ecx,s0)
extern "C" void CUseable_LoadSettings_00535700(CUseable* self, CInstanceData_t* settings)
{
    CEntity_LoadSettings_004E1A70(self, settings);

    StdVector<AiUseFlag> flags;
    flags.first = nullptr;
    flags.last = nullptr;
    flags.end = nullptr;
    ReadAiUseFlag_005356C0(settings, "AI_Smoke_Here", 2, &flags);
    ReadAiUseFlag_005356C0(settings, "AI_Piss_Here", 1, &flags);
    ReadAiUseFlag_005356C0(settings, "AI_Vending_Machine", 3, &flags);
    ReadAiUseFlag_005356C0(settings, "AI_Check_Crawlspace", 4, &flags);
    ReadAiUseFlag_005356C0(settings, "AI_No_Anim", 0, &flags);
    ReadAiUseFlag_005356C0(settings, "ASYLUM_DOOR", 5, &flags);
    ReadAiUseFlag_005356C0(settings, "ASYLUM_PEER_ANIM", 6, &flags);
    ReadAiUseFlag_005356C0(settings, "ASYLUM_SPEAK_ANIM", 7, &flags);
    ReadAiUseFlag_005356C0(settings, "ASYLUM_MONITOR_ANIM", 8, &flags);
    ReadAiUseFlag_005356C0(settings, "WATCHDOG_SMOKE_ANIM", 9, &flags);
    ReadAiUseFlag_005356C0(settings, "WATCHDOG_CHECK_CAM_ANIM", 10, &flags);
    ReadAiUseFlag_005356C0(settings, "WATCHDOG_WINDOW_ANIM", 11, &flags);
    ReadAiUseFlag_005356C0(settings, "LEGION_I_KNOW_ANIM", 12, &flags);
    ReadAiUseFlag_005356C0(settings, "LEGION_KICK_PROP_ANIM", 13, &flags);
    ReadAiUseFlag_005356C0(settings, "LEGION_TALK_PROP_ANIM", 14, &flags);
    ReadAiUseFlag_005356C0(settings, "FREAKS_PISS_ANIM", 15, &flags);
    ReadAiUseFlag_005356C0(settings, "FREAKS_VENDING_ANIM", 16, &flags);
    ReadAiUseFlag_005356C0(settings, "FREAKS_VOMIT_ANIM", 17, &flags);
    ReadAiUseFlag_005356C0(settings, "GENERIC_TALK_ANIM", 18, &flags);

    // Empty the object's own list. The library's iterator checks are part of the original.
    StdVector<AiUseFlag>* ownFlags = &AT(StdVector<AiUseFlag>, self, 0x1EC);
    AiUseFlag* last = ownFlags->last;
    if (ownFlags->first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    AiUseFlag* first = ownFlags->first;
    if (first > ownFlags->last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<AiUseFlag> afterErased;
    vector_u16_t_Erase_00535100(ownFlags, &afterErased, {ownFlags, first}, {ownFlags, last});

    int32_t* valueSum = &AT(int32_t, self, 0x1FC);
    *valueSum = 0;
    vector_u16_t_Reserve_005354B0(ownFlags, flags.first ? (uint32_t)(flags.last - flags.first) : 0);

    AiUseFlag* flag = flags.first;
    if (flag > flags.last) {
        _invalid_parameter_noinfo_00618954();
    }
    for (;; flag++) {
        AiUseFlag* end = flags.last;
        if (flags.first > end) {
            _invalid_parameter_noinfo_00618954();
        }
        if (flag == end) {
            break;
        }
        if (flag >= flags.last) {
            _invalid_parameter_noinfo_00618954();
        }
        *valueSum += flag->value;
        if (flag >= flags.last) {
            _invalid_parameter_noinfo_00618954();
        }
        vector_u16_t_PushBack_00535640(ownFlags, flag);
        if (flag >= flags.last) {
            _invalid_parameter_noinfo_00618954();
        }
    }
    if (flags.first) {
        Mem_Free_00580EF0(flags.first);
    }
}
