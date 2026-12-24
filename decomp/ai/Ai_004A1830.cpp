// What an AI ped knows: the space around it (CPedSpace), the items, guns and melee moves it
// perceives (CPedPerception_t and its parts), and its senses and vision.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CGunPerception.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CItemPerception.h"
#include "mh2/classes/CMeleeCombatPerception.h"
#include "mh2/classes/CMeleeWeaponTypeData.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CRelativePerception_t.h"
#include "mh2/classes/CSenses.h"
#include "mh2/classes/CVision_t.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColPointList_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/String_t.h"

// A std::vector as MSVC 2005 lays it out; the first word is not used here.
struct RawVector {
    uint32_t unused;
    void* begin;
    void* end;
    void* capacityEnd;
};
MH2_SIZE(RawVector, 0x10);

// One remembered melee action; CMeleeCombatPerception keeps a ring of 20 of them at +8.
struct MeleeHistoryEntry {
    int32_t action;
    float time;  // seconds
};
MH2_SIZE(MeleeHistoryEntry, 8);

static const uint32_t MELEE_HISTORY_SIZE = 20;
static const int32_t MELEE_ACTION_NONE = 11;
static const float NO_LIMIT = 3.4028234663852886e+38f;

extern "C" {
extern uint8_t vt_CItemPerception_0063BDD0[];
extern uint8_t vt_CGunPerception_0063BDC8[];
extern uint8_t vt_CMeleeCombatPerception_006594EC[];
extern uint8_t vt_CSenses_006594FC[];

extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_GameState_006D3834;  // 1 while playing (?)

// Vision settings read from the vision data file.
extern float g_DarkLightThreshold_00693878;
extern float g_VisionViewDistance_0069386C;
extern float g_VisionLongRangeDistance_00693900;
extern float g_VisionSetting_00693870;
extern float g_VisionTooCloseDistance_00693874;

// The peds that can be seen, and their collision shapes: one local-space source and a
// world-space copy for each ped.
extern CEntity* g_VisionTargets_006EB01C[];
extern ColPointList_t* g_VisionTargetShape_006EB020;
extern ColPointList_t** g_VisionTargetWorldShapes_006EB024;
extern ColSphere_t* g_VisionTargetSphere_006EB028;
extern ColSphere_t** g_VisionTargetWorldSpheres_006EB02C;
extern uint32_t g_NumVisionTargets_006EB030;

void _invalid_parameter_noinfo_00618954();
void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
void VectorPushBack4_004ACA20(void* vector, const void* element);
void VectorPushBackSphere_007D0890(void* vector, const void* sphere);

void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
void Vec3_TransformBy_00580410(void* out, const void* v, const Matrix* matrix);

ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const void* start, const void* end);
int32_t ColLine_t_TestWorld_004D5630(ColLine_t* self);
int32_t ColLine_t_TestEntities_004D5F80(ColLine_t* self, uint32_t a1, int32_t a2, int32_t a3, int32_t a4);
void* ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, uint32_t index);
void* ColTriangle_t_Constructor_004DE9F0(ColTriangle_t* self);
void ColTriangle_t_ComputeNormal_004DEA80(ColTriangle_t* self);
void ColTriangle_t_ComputeDominantAxis_004DE980(ColTriangle_t* self);
void ColPointList_t_Transform_004DB360(ColPointList_t* self, const ColPointList_t* source, const Matrix* matrix);

void CPedSpace_Destructor_CPedSpace_007D0270(CPedSpace* self);
void CPedSpace_AddTriangle_004A5A60(CPedSpace* self, ColTriangle_t* triangle);

int32_t CCollectable_GetType_00526960(void* self);
int32_t CCollectable_IsLightConeEnabled_00527210(void* self);
void* CCharacter_GetCurrentInventoryItem_00421A6F(void* self);
void* CCharacter_GetCurrentWeapon_004F6700(void* self);

void CGunPerception_Clear_004A6330(void* self);
void CGunPerception_SetGun_004A6350(void* self, void* gun);
void CItemPerception_Clear_004A6950(void* self);
void CItemPerception_SetItem_007D0960(void* self, void* item);
int32_t CItemPerception_UpdateGun_004A6AB0(void* self);
void CMeleeCombatPerception_Update_004A6D30(void* self);
void CRelativePerception_t_Clear_004A6E30(CRelativePerception_t* self);
void CRelativePerception_t_Update_004A7510(void* self);
void CPedPerception_t_Clear_004A7610(CPedPerception_t* self);
int32_t CPedPerception_t_UpdateBodyState_004A77A0(CPedPerception_t* self);
int32_t CPedPerception_t_UpdateAttackState_004A7B50(CPedPerception_t* self);
// Shared "store a word at +4" body; here it sets the melee perception's ped.
void cAI_Goal_t_SetField04_0045EB20(void* self, void* value);

void* CVision_t_CVision_004A7DA0(void* self, CSenses* senses, int32_t a2);
void CVision_t_Destructor_CVision_004B8580(void* self);

void* String_t_String_t_005FDDF0(String_t* self, int32_t length);
void String_t_Dtor_005FDB40(String_t* self);
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
void CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
}
// @abi 0x00618954 void()
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x0057DBB0 eax(s0,s1)
// @abi 0x004ACA20 void(ecx,s0)
// @abi 0x007D0890 void(ecx,s0)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x00580410 void(ecx,s0,s1)
// @abi 0x00415CF0 eax(ecx,s0,s1)
// @abi 0x004D5630 eax(ecx)
// @abi 0x004D5F80 eax(ecx,s0,s1,s2,s3)
// @abi 0x004DB640 eax(ecx,s0)
// @abi 0x004DE9F0 eax(ecx)
// @abi 0x004DEA80 void(ecx)
// @abi 0x004DE980 void(ecx)
// @abi 0x004DB360 void(ecx,s0,s1)
// @abi 0x007D0270 void(ecx)
// @abi 0x004A5A60 void(ecx,s0)
// @abi 0x00526960 eax(ecx)
// @abi 0x00527210 eax(ecx)
// @abi 0x00421A6F eax(ecx)
// @abi 0x004F6700 eax(ecx)
// @abi 0x004A6330 void(ecx)
// @abi 0x004A6350 void(ecx,s0)
// @abi 0x004A6950 void(ecx)
// @abi 0x007D0960 void(ecx,s0)
// @abi 0x004A6AB0 eax(ecx)
// @abi 0x004A6D30 void(ecx)
// @abi 0x004A6E30 void(ecx)
// @abi 0x004A7510 void(ecx)
// @abi 0x004A7610 void(ecx)
// @abi 0x004A77A0 eax(ecx)
// @abi 0x004A7B50 eax(ecx)
// @abi 0x0045EB20 void(ecx,s0)
// @abi 0x004A7DA0 eax(ecx,s0,s1)
// @abi 0x004B8580 void(ecx)
// @abi 0x005FDDF0 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x0053B190 al(ecx,s0)
// @abi 0x0053B6D0 void(ecx,s0)
// @abi 0x0053B260 void(ecx,s0)

// The AI clock in seconds.
static inline float AiTimeSeconds()
{
    return (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
}

// vector::operator[] for a vector of words, with the library's range check.
template <class T> static inline T& CheckedAt(RawVector* vector, uint32_t index)
{
    T* begin = (T*)vector->begin;
    if (!begin || index >= (uint32_t)((T*)vector->end - begin)) {
        _invalid_parameter_noinfo_00618954();
    }
    return ((T*)vector->begin)[index];
}

// ---- CPedSpace ----

static inline RawVector* SphereVector(CPedSpace* self) { return &AT(RawVector, self, 0x18); }
static inline RawVector* EntityVector(CPedSpace* self) { return &AT(RawVector, self, 0x38); }
static inline RawVector* NodeListB(CPedSpace* self) { return &AT(RawVector, self, 0x64); }
static inline RawVector* NodeListA(CPedSpace* self) { return &AT(RawVector, self, 0x74); }

// The ped's navigation holds a table of nearby nodes at +0x44 and how many
// links each is away from the ped's own node at +0x84.
static inline void* NearbyNode(void* navigation, int32_t index)
{
    return ((void**)((uint8_t*)navigation + 0x44))[index];
}
static inline int32_t NearbyNodeDepth(void* navigation, int32_t index)
{
    return ((int32_t*)((uint8_t*)navigation + 0x84))[index];
}

// True when the node lists were made after the navigation last gathered its nearby nodes.
// Both values are times in seconds; nodeSearchDistance is a misnomer (004A5190 stores the AI clock there).
// @fn 0x004A1830 eax(ecx)
extern "C" int32_t CPedSpace_IsNodeSearchValid_004A1830(CPedSpace* self)
{
    void* navigation = ((CAutoPed*)self->ped)->navigation;
    if (self->nodeSearchDistance < AT(float, navigation, 0x3C)) {
        return 0;
    }
    return 1;
}

// @fn 0x007CFD30 eax(ecx,s0)
extern "C" void* CPedSpace_GetNearbyEntity_007CFD30(CPedSpace* self, uint32_t index)
{
    return CheckedAt<void*>(EntityVector(self), index);
}

// How many links the entry of node list A is away from the ped's own node.
// @fn 0x007CFDA0 eax(ecx,s0)
extern "C" int32_t CPedSpace_GetNodeDepthA_007CFDA0(CPedSpace* self, uint32_t index)
{
    void* navigation = ((CAutoPed*)self->ped)->navigation;
    return NearbyNodeDepth(navigation, CheckedAt<int32_t>(NodeListA(self), index));
}

// @fn 0x007CFE00 eax(ecx,s0)
extern "C" void* CPedSpace_GetNodeA_007CFE00(CPedSpace* self, uint32_t index)
{
    void* navigation = ((CAutoPed*)self->ped)->navigation;
    return NearbyNode(navigation, CheckedAt<int32_t>(NodeListA(self), index));
}

// How many links the entry of node list B is away from the ped's own node.
// @fn 0x007CFE60 eax(ecx,s0)
extern "C" int32_t CPedSpace_GetNodeDepthB_007CFE60(CPedSpace* self, uint32_t index)
{
    void* navigation = ((CAutoPed*)self->ped)->navigation;
    return NearbyNodeDepth(navigation, CheckedAt<int32_t>(NodeListB(self), index));
}

// @fn 0x00492BB0 eax(ecx,s0)
extern "C" void* CPedSpace_GetNodeB_00492BB0(CPedSpace* self, uint32_t index)
{
    void* navigation = ((CAutoPed*)self->ped)->navigation;
    return NearbyNode(navigation, CheckedAt<int32_t>(NodeListB(self), index));
}

// Does the world or an entity stand between the ped and the point?
// @fn 0x004A2C00 eax(ecx,s0)
extern "C" int32_t CPedSpace_IsLineBlocked_004A2C00(CPedSpace* self, const Vec3* point)
{
    uint8_t* frame = AT(uint8_t*, ((CAutoPed*)self->ped)->clump, 0);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, frame + 0x70, point);
    if (line.LengthSquared == 0.0f) {
        return 0;
    }
    if (ColLine_t_TestWorld_004D5630(&line)) {
        return 1;
    }
    return ColLine_t_TestEntities_004D5F80(&line, 0x43210, 1, 1, 0) != 0;
}

// @fn 0x004A4C60 eax(ecx,s0:b)
extern "C" void* CPedSpace_ScalarDeletingDestructor_004A4C60(CPedSpace* self, uint8_t flags)
{
    CPedSpace_Destructor_CPedSpace_007D0270(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Adds the sphere of the list whose centre is nearest to the ped. An empty list still
// pushes a null sphere, as the original does.
// @fn 0x004A59B0 void(ecx,s0)
extern "C" void CPedSpace_AddNearestSphere_004A59B0(CPedSpace* self, ColSphereList_t* spheres)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    void* nearest = nullptr;
    float nearestDistanceSq = NO_LIMIT;
    for (uint32_t i = 0; i < spheres->count; i++) {
        Vec3_Sub_0060D830(&offset, &self->centre, ColSphereList_t_GetSphere_004DB640(spheres, i));
        float distanceSq = Vec3_LengthSquared_0060DA30(&offset);
        if (nearestDistanceSq > distanceSq) {
            nearestDistanceSq = distanceSq;
            nearest = ColSphereList_t_GetSphere_004DB640(spheres, i);
        }
    }
    VectorPushBackSphere_007D0890(SphereVector(self), nearest);
}

// Adds the collision triangles the ped has cached: count at ped+0x298, vertices at
// ped+0x288, three 16-byte vertices to a triangle in reverse order.
// @fn 0x004A5BA0 void(ecx)
extern "C" void CPedSpace_AddPedCollisionTriangles_004A5BA0(CPedSpace* self)
{
    ColTriangle_t triangle;
    ColTriangle_t_Constructor_004DE9F0(&triangle);

    int32_t remaining = AT(int32_t, self->ped, 0x298);
    Vec4* vertices = AT(Vec4*, self->ped, 0x288);
    while (remaining != 0) {
        remaining--;
        triangle.v0 = (Vec3*)&vertices[2];
        triangle.v1 = (Vec3*)&vertices[1];
        triangle.v2 = (Vec3*)&vertices[0];
        ColTriangle_t_ComputeNormal_004DEA80(&triangle);
        triangle.planeD = Vec3_Dot_0060D8E0(&triangle.normal, triangle.v0);
        ColTriangle_t_ComputeDominantAxis_004DE980(&triangle);
        CPedSpace_AddTriangle_004A5A60(self, &triangle);
        vertices += 3;
    }
}

// @fn 0x004A5E80 void(ecx,s0)
extern "C" void CPedSpace_AddNearbyEntity_004A5E80(CPedSpace* self, void* entity)
{
    VectorPushBack4_004ACA20(EntityVector(self), &entity);
}

// ---- CGunPerception ----

// Rounds in the clip plus the count at +0x14, which every gun update (004A6840) sets to 0.
// @fn 0x004A6370 eax(ecx)
extern "C" int32_t CGunPerception_GetAmmo_004A6370(CGunPerception* self)
{
    CAmmoWeapon* weapon = (CAmmoWeapon*)((CWeaponCollectable*)self->gun)->primaryShot;
    return weapon->clipAmmo + AT(int32_t, self, 0x14);
}

// The shortest and longest time an AI holds the trigger, by the gun's collectable type.
// @fn 0x004A6510 void(ecx,s0,s1)
extern "C" void CGunPerception_GetBurstDurationByWeapon_004A6510(CGunPerception* self, float* shortest, float* longest)
{
    switch (CCollectable_GetType_00526960(self->gun)) {
    case 0x28:
    case 0x29:
    case 0x2B:
    case 0x30:
    case 0x5B:
        *shortest = 0.2f;
        *longest = 0.2f;
        return;
    case 0x2C:
    case 0x2D:
        *shortest = 0.6f;
        *longest = 1.0f;
        return;
    case 0x31:
        *shortest = 0.2f;
        *longest = 0.8f;
        return;
    case 0x32:
    case 0x33:
    case 0x5F:
        *shortest = 0.2f;
        *longest = 0.3f;
        return;
    case 0x2E:
    case 0x2F:
    case 0x34:
        *shortest = 0.5f;
        *longest = 1.0f;
        return;
    default:
        *shortest = 0.2f;
        *longest = 0.2f;
        return;
    }
}

// The shortest and longest pause between bursts, by the gun's collectable type.
// @fn 0x004A6610 void(ecx,s0,s1)
extern "C" void CGunPerception_GetBurstDelayByWeapon_004A6610(CGunPerception* self, float* shortest, float* longest)
{
    switch (CCollectable_GetType_00526960(self->gun)) {
    case 0x29:
    case 0x2B:
    case 0x30:
    case 0x5B:
        *shortest = 0.4f;
        *longest = 0.6f;
        return;
    case 0x28:
        *shortest = 0.4f;
        *longest = 0.7f;
        return;
    case 0x2C:
    case 0x2D:
        *shortest = 0.4f;
        *longest = 0.8f;
        return;
    case 0x31:
        *shortest = 0.2f;
        *longest = 0.9f;
        return;
    case 0x32:
    case 0x33:
    case 0x5F:
        *shortest = 2.0f;
        *longest = 4.0f;
        return;
    case 0x2E:
    case 0x2F:
    case 0x34:
        *shortest = 0.4f;
        *longest = 1.0f;
        return;
    default:
        *shortest = 1.5f;
        *longest = 2.5f;
        return;
    }
}

// Sets the gun's trait flags (at +4): 0x100 has a torch, 0x2000 the torch is on, the rest
// by collectable type.
// @fn 0x004A6740 void(ecx)
extern "C" void CGunPerception_SetWeaponFlags_004A6740(CGunPerception* self)
{
    uint32_t& flags = AT(uint32_t, self, 0x4);
    CCollectable* gun = (CCollectable*)self->gun;
    if (((CCollectableTypeData*)gun->typeData)->torchLight != 0) {
        flags |= 0x100;
        if (CCollectable_IsLightConeEnabled_00527210(gun)) {
            flags |= 0x2000;
        }
    }

    switch (CCollectable_GetType_00526960(self->gun)) {
    case 0x33:
        flags |= 0x200;
        flags |= 0xA;
        break;
    case 0x28:
    case 0x29:
    case 0x2B:
    case 0x30:
    case 0x5B:
        flags |= 0xA;
        break;
    case 0x2C:
    case 0x2D:
    case 0x6E:
        flags |= 0x14;
        break;
    case 0x31:
        flags |= 0x24;
        break;
    case 0x32:
    case 0x5F:
        flags |= 0xAA1;
        break;
    case 0x82:
        flags |= 0x8A1;
        break;
    case 0x2E:
    case 0x2F:
    case 0x34:
        flags |= 0x42;
        break;
    case 0x7F:
    case 0x83:
        flags |= 9;
        break;
    }
}

// ---- CItemPerception ----

// @fn 0x004A6970 eax(ecx)
extern "C" int32_t CItemPerception_IsItemRemoved_004A6970(CItemPerception* self)
{
    CEntity* item = (CEntity*)self->item;
    if (!item) {
        return 0;
    }
    return (item->flags & 2) == 2;
}

// ---- CMeleeCombatPerception ----

static inline MeleeHistoryEntry* MeleeHistory(CMeleeCombatPerception* self)
{
    return &AT(MeleeHistoryEntry, self, 0x8);
}

// The entry before the write position; the ring's last one when that is 0.
static inline const MeleeHistoryEntry* LastMeleeEntry(CMeleeCombatPerception* self)
{
    int32_t next = self->historyIndex;
    return &MeleeHistory(self)[next == 0 ? (int32_t)MELEE_HISTORY_SIZE - 1 : next - 1];
}

// Appends an action to the history, with the time.
// @fn 0x00426B9C void(ecx,s0)
extern "C" void CMeleeCombatPerception_RecordAction_00426B9C(CMeleeCombatPerception* self, int32_t action)
{
    MeleeHistoryEntry* entry = &MeleeHistory(self)[self->historyIndex];
    entry->action = action;
    entry->time = AiTimeSeconds();
    self->historyIndex = (int32_t)(((uint32_t)self->historyIndex + 1) % MELEE_HISTORY_SIZE);
}

// @fn 0x004A6B30 eax(ecx)
extern "C" int32_t CMeleeCombatPerception_GetLastAction_004A6B30(CMeleeCombatPerception* self)
{
    return LastMeleeEntry(self)->action;
}

// @fn 0x004A6B50 st0(ecx)
extern "C" float CMeleeCombatPerception_GetLastActionTime_004A6B50(CMeleeCombatPerception* self)
{
    return LastMeleeEntry(self)->time;
}

// @fn 0x004A6B70 void(ecx)
extern "C" void CMeleeCombatPerception_MarkExchange_004A6B70(CMeleeCombatPerception* self)
{
    self->exchangeTime = AiTimeSeconds();
}

// @fn 0x004A6BA0 eax(ecx)
extern "C" void* CMeleeCombatPerception_CMeleeCombatPerception_004A6BA0(CMeleeCombatPerception* self)
{
    self->vtable = (void**)vt_CMeleeCombatPerception_006594EC;
    self->ped = nullptr;
    for (uint32_t i = 0; i < MELEE_HISTORY_SIZE; i++) {
        MeleeHistory(self)[i].time = 0.0f;
        MeleeHistory(self)[i].action = MELEE_ACTION_NONE;
    }
    self->historyIndex = 0;
    self->flags = 0;
    int32_t coin = RandomIntInRange_0057DBB0(0, 1);
    self->attackTime = 0.0f;
    AT(int32_t, self, 0xB0) = coin;
    self->exchangeTime = 0.0f;
    return self;
}

// @fn 0x004A6C00 eax(ecx,s0:b)
extern "C" void* CMeleeCombatPerception_ScalarDeletingDestructor_004A6C00(CMeleeCombatPerception* self, uint8_t flags)
{
    self->vtable = (void**)vt_CMeleeCombatPerception_006594EC;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- CRelativePerception_t ----

// Zeroes the two vectors at +0x2C and +0x3C, then the rest.
static inline void ConstructRelativePerception(CRelativePerception_t* self)
{
    AT(Vec4, self, 0x2C) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, self, 0x3C) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    CRelativePerception_t_Clear_004A6E30(self);
}

// @fn 0x004A6E40 eax(ecx)
extern "C" void* CRelativePerception_t_CRelativePerception_004A6E40(CRelativePerception_t* self)
{
    ConstructRelativePerception(self);
    return self;
}

// @fn 0x004A6E70 eax(ecx,s0)
extern "C" void* CRelativePerception_t_CRelativePerceptionPed_004A6E70(CRelativePerception_t* self, void* ped)
{
    ConstructRelativePerception(self);
    self->ped = ped;
    return self;
}

// ---- CPedPerception_t ----

static inline CItemPerception* ItemPerception(CPedPerception_t* self) { return &AT(CItemPerception, self, 0x18); }
static inline CGunPerception* GunPerception(CPedPerception_t* self) { return &AT(CGunPerception, self, 0x30); }
static inline CMeleeCombatPerception* MeleePerception(CPedPerception_t* self) { return &AT(CMeleeCombatPerception, self, 0x4C); }
static inline CRelativePerception_t* TargetPerception(CPedPerception_t* self) { return &AT(CRelativePerception_t, self, 0x108); }

// Forgets an item that was removed, notices a new one in the ped's hand and follows the
// ped's target. Returns whether the word at +8 changed.
// @fn 0x007D0B30 eax(ecx)
extern "C" int32_t CPedPerception_t_UpdateItems_007D0B30(CPedPerception_t* self)
{
    int32_t before = AT(int32_t, self, 0x8);
    AT(int32_t, self, 0x8) = 0;

    CItemPerception* itemPerception = ItemPerception(self);
    if (CItemPerception_IsItemRemoved_004A6970(itemPerception)) {
        CItemPerception_SetItem_007D0960(itemPerception, nullptr);
        CGunPerception_SetGun_004A6350(GunPerception(self), nullptr);
    }

    if (g_GameState_006D3834 == 1) {
        CEntity* item = (CEntity*)CCharacter_GetCurrentInventoryItem_00421A6F(self->ped);
        if (item && (item->flags & 6) == 0 && item != itemPerception->item) {
            CItemPerception_SetItem_007D0960(itemPerception, item);
        }
    }

    void* target = ((CAutoPed*)self->ped)->target;
    if (target != TargetPerception(self)->target) {
        TargetPerception(self)->target = target;
    }
    return AT(int32_t, self, 0x8) != before;
}

// A quick (1) or hard (2) attack is on now and was not before.
// @fn 0x004A76B0 eax(ecx)
extern "C" int32_t CPedPerception_t_HasStartedAttack_004A76B0(CPedPerception_t* self)
{
    uint32_t now = self->attackFlags;
    uint32_t before = self->previousAttackFlags;
    return ((now & 1) && !(before & 1)) || ((now & 2) && !(before & 2));
}

// A quick (1) or hard (2) attack was on before and is not now.
// @fn 0x004A76D0 eax(ecx)
extern "C" int32_t CPedPerception_t_HasFinishedAttack_004A76D0(CPedPerception_t* self)
{
    uint32_t now = self->attackFlags;
    uint32_t before = self->previousAttackFlags;
    return (!(now & 1) && (before & 1)) || (!(now & 2) && (before & 2));
}

// @fn 0x004BE4F0 eax(ecx)
extern "C" void* CPedPerception_t_CPedPerception_004BE4F0(CPedPerception_t* self)
{
    ItemPerception(self)->vtable = (void**)vt_CItemPerception_0063BDD0;
    GunPerception(self)->vtable = (void**)vt_CGunPerception_0063BDC8;
    CGunPerception_Clear_004A6330(GunPerception(self));
    CItemPerception_Clear_004A6950(ItemPerception(self));
    CMeleeCombatPerception_CMeleeCombatPerception_004A6BA0(MeleePerception(self));
    CRelativePerception_t_CRelativePerception_004A6E40(TargetPerception(self));
    CPedPerception_t_Clear_004A7610(self);
    return self;
}

// @fn 0x004A7780 void(ecx,s0)
extern "C" void CPedPerception_t_Init_004A7780(CPedPerception_t* self, void* ped)
{
    CPedPerception_t_Clear_004A7610(self);
    self->ped = ped;
    TargetPerception(self)->ped = ped;
    cAI_Goal_t_SetField04_0045EB20(MeleePerception(self), ped);
}

// The melee weapon's COMBAT_DELAYS value for the current kind of attack, quick or hard;
// FLT_MAX when the item in hand is not a melee weapon.
// @fn 0x004A7CE0 st0(ecx)
extern "C" float CPedPerception_t_GetCombatDelay_004A7CE0(CPedPerception_t* self)
{
    if (!(ItemPerception(self)->flags & 2)) {
        return NO_LIMIT;
    }
    CWeapon* weapon = (CWeapon*)CCharacter_GetCurrentWeapon_004F6700(self->ped);
    CMeleeWeaponTypeData* typeData = (CMeleeWeaponTypeData*)weapon->typeData;
    if (self->attackFlags & 2) {
        return typeData->combatDelays[1];
    }
    return typeData->combatDelays[0];
}

// Updates every part; returns whether the items, body, attack or gun changed.
// @fn 0x007D0C10 eax(ecx)
extern "C" int32_t CPedPerception_t_Update_007D0C10(CPedPerception_t* self)
{
    int32_t itemsChanged = CPedPerception_t_UpdateItems_007D0B30(self);
    int32_t bodyChanged = CPedPerception_t_UpdateBodyState_004A77A0(self);
    int32_t attackChanged = CPedPerception_t_UpdateAttackState_004A7B50(self);
    int32_t gunChanged = CItemPerception_UpdateGun_004A6AB0(ItemPerception(self));
    CRelativePerception_t_Update_004A7510(TargetPerception(self));
    CMeleeCombatPerception_Update_004A6D30(MeleePerception(self));
    return itemsChanged || bodyChanged || attackChanged || gunChanged;
}

// ---- CSenses ----

// @fn 0x007D0CF0 eax(ecx,s0)
extern "C" void* CSenses_CSenses_007D0CF0(CSenses* self, void* ped)
{
    self->vtable = (void**)vt_CSenses_006594FC;
    self->vision = nullptr;
    self->ped = ped;
    void* memory = Mem_Alloc_00580ED0(0x8C);  // the size of a CVision_t
    self->vision = memory ? CVision_t_CVision_004A7DA0(memory, self, 0) : nullptr;
    self->enabled = 1;
    return self;
}

// @fn 0x0042E700 void(ecx)
extern "C" void CSenses_Destructor_CSenses_0042E700(CSenses* self)
{
    void* vision = self->vision;
    self->vtable = (void**)vt_CSenses_006594FC;
    if (vision) {
        CVision_t_Destructor_CVision_004B8580(vision);
        Mem_Free_00580EF0(vision);
    }
}

// @fn 0x004A7F60 eax(ecx,s0:b)
extern "C" void* CSenses_ScalarDeletingDestructor_004A7F60(CSenses* self, uint8_t flags)
{
    CSenses_Destructor_CSenses_0042E700(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- Vision ----

// Reads the light level below which a place counts as dark; the file has a percentage.
// @fn 0x004A7FA0 void(s0)
extern "C" void ParseVisionLightMin_004A7FA0(CIniFileHandler* file)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, 0x100);
    CIniFileHandler_ReadKey_0053B190(file, &key);
    int32_t percent = 0;
    CIniFileHandler_ReadInt_0053B6D0(file, &percent);
    g_DarkLightThreshold_00693878 = (float)((double)percent / 100.0);
    String_t_Dtor_005FDB40(&key);
}

// Reads two settings from two lines. If the second cannot be read it gets the first's value.
// @fn 0x004A8280 void(s0)
extern "C" void ParseVisionPair_004A8280(CIniFileHandler* file)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, 0x100);
    CIniFileHandler_ReadKey_0053B190(file, &key);
    float value = 0.0f;
    CIniFileHandler_ReadFloat_0053B260(file, &value);
    g_VisionSetting_00693870 = value;
    CIniFileHandler_ReadKey_0053B190(file, &key);
    CIniFileHandler_ReadFloat_0053B260(file, &value);
    g_VisionTooCloseDistance_00693874 = value;
    String_t_Dtor_005FDB40(&key);
}

// A third of the vision result while the ped seen is the player, else 0.
// @fn 0x004A88F0 st0(ecx)
extern "C" float CVision_t_GetPlayerDetection_004A88F0(CVision_t* self)
{
    const uint32_t CLASS_PLAYER = 0x20F;
    CEntity* seen = (CEntity*)self->seenPed;
    if (seen && seen->classFlags == CLASS_PLAYER) {
        return (float)((double)self->result / 3.0);
    }
    return 0.0f;
}

// Moves the collision sphere and shape of every vision target to where the ped is now.
// @fn 0x004A8940 void()
extern "C" void UpdateVisionTargets_004A8940()
{
    for (uint32_t i = 0; i < g_NumVisionTargets_006EB030; i++) {
        uint8_t* frame = AT(uint8_t*, g_VisionTargets_006EB01C[i]->clump, 0);
        const Matrix* matrix = (const Matrix*)(frame + 0x40);

        const ColSphere_t* sphere = g_VisionTargetSphere_006EB028;
        ColSphere_t* worldSphere = g_VisionTargetWorldSpheres_006EB02C[i];
        Vec3_TransformBy_00580410(worldSphere, sphere, matrix);
        worldSphere->radius = sphere->radius;

        AT(int32_t, g_VisionTargetWorldShapes_006EB024[i], 0x8) = 0;  // not transformed yet
        ColPointList_t_Transform_004DB360(g_VisionTargetWorldShapes_006EB024[i], g_VisionTargetShape_006EB020, matrix);
    }
}

// @fn 0x004A89C0 st0(ecx)
extern "C" float CVision_t_GetViewDistance_004A89C0(CVision_t* self)
{
    return self->longRange ? g_VisionLongRangeDistance_00693900 : g_VisionViewDistance_0069386C;
}

// Which of five limits the value exceeds, highest class first; 9 when it exceeds none.
// @fn 0x004A89E0 eax(s0,s1,s2,s3,s4,s5)
extern "C" int32_t ClassifyThreshold_004A89E0(float value, float limit4, float limit3, float limit2, float limit1, float limit0)
{
    if (limit4 < value) {
        return 4;
    }
    if (limit3 < value) {
        return 3;
    }
    if (limit2 < value) {
        return 2;
    }
    if (limit1 < value) {
        return 1;
    }
    if (limit0 < value) {
        return 0;
    }
    return 9;
}
