// The sweep that finds what is in an AI ped's way (CPedSpace), and the hunter's per-frame update
// and saving of its settings (CHunter).
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CSenses.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cAI_Manager_t.h"

static const float NO_LIMIT = 3.4028234663852886e+38f;
static const float MAX_SWEEP = 2.45f;

enum { CLASS_PLAYER = 0x20F };
enum { SHAPE_SPHERE = 1, SHAPE_TRIANGLE = 2 };  // ColResult_t::hitShapeType
enum { HIT_ENTITY = 8 };                        // ColResult_t::hitKind
enum { PED_FLAG_200 = 0x200, PED_FLAG_400 = 0x400, PED_FLAG_4000000 = 0x4000000 };
enum { PED_STATE_CROUCH = 6, PED_STATE_CLIMBING = 0x14 };
enum { CONNECTION_CLIMB = 0x20 };  // GraphConnection_t::Flags
enum { PROBE_REJECTED = 1 };       // result of the obstacle probe

// CPedBodyAnim_t states
enum {
    BT_FALL_LAUNCH = 0x27,
    BT_FALL_LAND = 0x2A,
    BT_FALL_DIE = 0x2D,
    BT_FALL_GETUP = 0x2F,
    BT_JUMP_CLIMBOVER = 0x4C,
    BT_JUMP_CLIMBOVERFROMCOVER = 0x4E,
};

// Body animations
enum {
    ANIM_FALL_LAUNCH_KNOCKOVER_BKW = 0x579,
    ANIM_FALL_LAND_KNOCKOVER_BKW = 0x5A6,
    ANIM_FALL_DIE_5BF = 0x5BF,  // name unknown
    ANIM_JUMP_FIRST = 0x808,
    ANIM_JUMP_LAST = 0x81E,
    ANIM_NONE = 0x820,
};

// Collectable types
enum {
    CT_TORCH = 0x06,
    CT_KNIFE = 0x12,
    CT_15 = 0x15,  // name unknown
    CT_PIPE = 0x17,
    CT_CLEAVER = 0x18,
    CT_CROWBAR = 0x1A,
    CT_SICKLE = 0x1B,
    CT_NIGHTSTICK = 0x1C,
    CT_AXE = 0x1E,
    CT_ICEPICK = 0x1F,
    CT_MACHETE = 0x20,
    CT_SMALL_BAT = 0x21,
    CT_PLIERS = 0x22,
    CT_BASEBALL_BAT = 0x23,
    CT_W_BASEBALL_BAT = 0x24,
    CT_FIRE_AXE = 0x25,
    CT_26 = 0x26,  // name unknown
    CT_BASEBALL_BAT_BLADES = 0x27,
    CT_6SHOOTER = 0x28,
    CT_GLOCK = 0x29,
    CT_2B = 0x2B,  // name unknown
    CT_UZI = 0x2C,
    CT_UZI_TORCH = 0x2D,
    CT_SHOTGUN = 0x2E,
    CT_SHOTGUN_TORCH = 0x2F,
    CT_DESERT_EAGLE = 0x30,
    CT_COLT_COMMANDO = 0x31,
    CT_SNIPER_RIFLE = 0x32,
    CT_TRANQ_RIFLE = 0x33,
    CT_SAWNOFF = 0x34,
    CT_CHAINSAW = 0x5A,
    CT_NAILGUN = 0x5B,
    CT_5F = 0x5F,  // name unknown
    CT_SYRINGE = 0x71,
    CT_SHOVEL = 0x72,
    CT_SLEDGEHAMMER = 0x73,
    CT_STUNPROD = 0x74,
    CT_PEN = 0x75,
    CT_ACID_BOTTLE = 0x76,
    CT_1H_FIREARM = 0x77,
    CT_2H_FIREARM = 0x78,
    CT_CUT_THROAT_RAZOR = 0x79,
    CT_BLOWTORCH = 0x7A,
    CT_MACE = 0x7B,
    CT_HEDGE_TRIMMER = 0x7C,
    CT_METAL_HOOK = 0x7D,
    CT_CIRCULAR_SAW = 0x7E,
    CT_FLAREGUN = 0x7F,
    CT_CROSSBOW = 0x83,
    CT_NEWSPAPER = 0x86,
    CT_MILKBOTTLE = 0x87,
    CT_DILDO = 0x88,
    CT_KATANA = 0x89,
    CT_HACKSAW = 0x8A,
};

extern "C" {
extern const Vec4 g_AxisY_006B3228;
extern float g_FrameTime_006ECE68;  // seconds
extern CPed* g_Player_00789490;
extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern cAI_Manager_t g_AiManager_006E5F78;
extern FxManager_t g_FxManager_0076BF38;

void _invalid_parameter_noinfo_00618954();

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3_Length_0060DA40(const void* v);
float Vec3Distance_0041AFE0(const void* self, const void* other);
void Vec3Normalise_0041A840(void* self);
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
void* Vec3ScaleAssign_00414C60(void* self, float scale);

SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
void ColResult_t_Reset_00414C80(ColResult_t* self);
int32_t CPedSpace_SweepSphereVsTriangle_004A2980(const SearchSphere_t* sphere, const Vec4* movement,
                                                 const ColTriangle_t* triangle, float* fraction, Vec4* hitPoint,
                                                 int32_t* hitEdge);
int32_t CPedSpace_SweepSphereVsSphere_004A24B0(const SearchSphere_t* moving, const Vec4* movement, const SearchSphere_t* other,
                                               float* nearest, Vec4* hitPoint, Vec4* hitNormal);
int32_t CPedSpace_SweepVsPed_004A27A0(CPedSpace* self, const void* moving, const Vec4* movement, CAutoPed* other, void* nearest,
                                      void* hitPoint, void* hitNormal);

void CSenses_Update_004A7D80(CSenses* self);
void CAutoPed_Update_0051FBB0(CAutoPed* self);
String_t* String_t_String_t_005FDE20(String_t* self, const String_t* other);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);
AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, CEntity* entity);
int32_t AIEntity_t_IsIdleOrInactive_00421C10(AIEntity_t* self);
word_t cAI_Manager_t_IsExecutionActive_0042F6D0(cAI_Manager_t* self);
int32_t CWeaponManager_t_CreateExplosion_00605470(const String_t* typeName, const Vec4* position, const Vec4* direction);
FxSystemBP_t* FxManager_t_FindFxSystemBP_0057A3E0(FxManager_t* self, const char* name);
FxSystem_t* FxManager_t_CreateFxSystemFromBPAtPos_0057A980(FxManager_t* self, FxSystemBP_t* blueprint, const Vec3* position,
                                                         Matrix* parentMatrix, word_t a4);
void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self);
void CPedBodyAnim_t_SetAnimForState_0048BFC0(CPedBodyAnim_t* self, int32_t state, int32_t animId);
void CPedBodyAnim_t_SetStateFallLaunch_0048CE50(CPedBodyAnim_t* self, int32_t animId);
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested);
void CHunter_UpdateHeadBurn_005206B0(CHunter* self);
void CHunter_UpdateDoorwayFlag_00521750(CHunter* self);
GraphNode_t* CNavigation_GetNextNode_0049B250(CNavigation* self);
GraphConnection_t* GraphNode_t_GetConnection_0041A380(GraphNode_t* self, word_t index);
CObstacleProbe_t* CPed_GetObstacleProbe_004F9410(CPed* self);
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
void CObstacleProbe_t_ProbeForward_0051BFD0(CObstacleProbe_t* self, int32_t running);
void CObstacleProbe_t_StartClimbOver_00518940(CObstacleProbe_t* self, int32_t unused, bool fromCover);
void CObstacleProbe_t_FinishClimbOver_0051C430(CObstacleProbe_t* self);
word_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self);

void CEntity_SetHealth_004E1D20(CEntity* self, float health);
int32_t CEntity_SaveSettings_004E1B80(CEntity* self, void** cursor);
CInstanceDataWriter_t* CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(CInstanceDataWriter_t* self, void** cursor);
int32_t CInstanceDataWriter_t_WriteIntParam_005877A0(CInstanceDataWriter_t* self, const char* name, int32_t value);
int32_t CInstanceDataWriter_t_WriteBoolParam_00587820(CInstanceDataWriter_t* self, const char* name, bool value);
int32_t CInventory_FindSlotIndex_00572740(CInventory* self, int32_t type);
void NullStub_004E1150();
}
// @abi 0x00618954 void()
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060D910 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0041AFE0 st0(ecx,s0)
// @abi 0x0041A840 void(ecx)
// @abi 0x00415CA0 eax(s0,s1,s2)
// @abi 0x00414C60 eax(ecx,s0)
// @abi 0x0043EA00 eax(ecx,s0,s1)
// @abi 0x00414C80 void(ecx)
// @abi 0x004A2980 eax(s0,s1,s2,s3,s4,s5)
// @abi 0x004A24B0 eax(s0,s1,s2,s3,s4,s5)
// @abi 0x004A27A0 eax(ecx,s0,s1,s2,s3,s4,s5)
// @abi 0x004A7D80 void(ecx)
// @abi 0x0051FBB0 void(ecx)
// @abi 0x005FDE20 eax(ecx,s0)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x0042C190 eax(ecx,s0)
// @abi 0x00421C10 eax(ecx)
// @abi 0x0042F6D0 eax(ecx)
// @abi 0x00605470 eax(s0,s1,s2)
// @abi 0x0057A3E0 eax(ecx,s0)
// @abi 0x0057A980 eax(ecx,s0,s1,s2,s3)
// @abi 0x0057C8C0 void(ecx)
// @abi 0x0048BFC0 void(ecx,s0,s1)
// @abi 0x0048CE50 void(ecx,s0)
// @abi 0x0048E970 void(ecx,s0)
// @abi 0x005206B0 void(ecx)
// @abi 0x00521750 void(ecx)
// @abi 0x0049B250 eax(ecx)
// @abi 0x0041A380 eax(ecx,s0)
// @abi 0x004F9410 eax(ecx)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x0051BFD0 void(ecx,s0)
// @abi 0x00518940 void(ecx,s0,s1:b)
// @abi 0x0051C430 void(ecx)
// @abi 0x00496050 eax(ecx)
// @abi 0x004E1D20 void(ecx,s0)
// @abi 0x004E1B80 eax(ecx,s0)
// @abi 0x00588CA0 eax(ecx,s0)
// @abi 0x005877A0 eax(ecx,s0,s1)
// @abi 0x00587820 eax(ecx,s0,s1:b)
// @abi 0x00572740 eax(ecx,s0)
// @abi 0x004E1150 void()

// ---- CPedSpace: the sweep ----

// What the last sweep hit, one result for each kind of obstacle.
static inline ColResult_t* TriangleHit(CPedSpace* self) { return &AT(ColResult_t, self, 0x88); }
static inline ColResult_t* SphereHit(CPedSpace* self) { return &AT(ColResult_t, self, 0x130); }
static inline ColResult_t* PedHit(CPedSpace* self) { return &AT(ColResult_t, self, 0x1D8); }

// Point and normal with their fourth words.
static inline Vec4* HitPoint(ColResult_t* hit) { return &AT(Vec4, hit, 0x0); }
static inline Vec4* HitNormal(ColResult_t* hit) { return &AT(Vec4, hit, 0x10); }

static inline void ClearHit(ColResult_t* hit)
{
    *HitPoint(hit) = {0.0f, 0.0f, 0.0f, 0.0f};
    *HitNormal(hit) = {0.0f, 0.0f, 0.0f, 0.0f};
    hit->queryShape = nullptr;
    hit->distance = NO_LIMIT;
    hit->hitShape = nullptr;
    hit->entity = nullptr;
    hit->queryShapeType = 0;
    hit->hitShapeType = 0;
    hit->hitKind = 0;
    hit->noResponse = 0;
    hit->worldSector = nullptr;
    hit->triangleIndex = -1;
    hit->worldAtomic = nullptr;
    hit->blocked = 0;
}

// Number of elements of a std::vector.
template <class T> static inline uint32_t CountOf(T* first, T* last) { return first ? (uint32_t)(last - first) : 0; }

// The library's check of operator[].
template <class T> static inline void CheckIndex(uint32_t index, T* first, T* last)
{
    if (index >= CountOf(first, last)) {
        _invalid_parameter_noinfo_00618954();
    }
}

static inline float SweepReach(float distance, float margin)
{
    float reach = distance - margin;
    return reach > MAX_SWEEP ? MAX_SWEEP : reach;
}

// Prepares the narrower sphere and the movement for sweeps against spheres and peds.
static inline void SetUpNarrowSweep(SearchSphere_t* sphere, Vec4* movement, const Vec4* direction, float reach)
{
    sphere->radius = 0.5f;
    sphere->radiusSq = 0.25f;
    Vec4 scaled = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&scaled, direction, reach);
    *movement = scaled;
}

// Moves the ped's body, as a sphere, in the direction and keeps the nearest hit among the triangles,
// the spheres and the peds around it, one of each kind. The world's triangles and spheres only
// count for a ped that moves, or the player. Returns 1 if anything is hit; hitEdge tells whether
// it is an edge of the nearest triangle that is touched.
// @fn 0x004A2EA0 eax(ecx,s0,s1,s2)
extern "C" int32_t CPedSpace_SweepNearest_004A2EA0(CPedSpace* self, const Vec4* direction, float distance, int32_t* hitEdge)
{
    Vec4 side;  // not used
    Vec3_Cross_0060D910(&side, direction, &g_AxisY_006B3228);

    float reach = SweepReach(distance, 0.55f);
    if (reach < 0.0f) {
        return 0;
    }

    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, (const Vec4*)&self->position, 0.55f);
    Vec4 movement = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&movement, direction, reach);

    int32_t found = 0;
    void* hitShape = nullptr;
    CAutoPed* hitPed = nullptr;

    CAutoPed* ped = (CAutoPed*)self->ped;
    if (ped->motion->m_speed_34 != 0.0f || (ped->classFlags & CLASS_PLAYER) == CLASS_PLAYER) {
        ColResult_t* hit = TriangleHit(self);
        float fraction = NO_LIMIT;  // part of the movement done when it touches
        float nearestFraction = NO_LIMIT;
        int32_t nearestHitEdge = 0;
        const ColTriangle_t* nearestTriangle = nullptr;
        Vec4 hitPoint = {0.0f, 0.0f, 0.0f, 0.0f};
        ColResult_t_Reset_00414C80(hit);

        ColTriangle_t*& triangles = (ColTriangle_t*&)self->trianglesBegin;
        ColTriangle_t*& trianglesEnd = (ColTriangle_t*&)self->trianglesEnd;
        for (uint32_t i = 0; i < CountOf(triangles, trianglesEnd); i++) {
            fraction = NO_LIMIT;
            CheckIndex(i, triangles, trianglesEnd);
            if (CPedSpace_SweepSphereVsTriangle_004A2980(&sphere, &movement, &triangles[i], &fraction, &hitPoint, hitEdge) &&
                fraction < nearestFraction) {
                CheckIndex(i, triangles, trianglesEnd);
                nearestTriangle = &triangles[i];
                nearestFraction = fraction;
                nearestHitEdge = *hitEdge;
                *HitPoint(hit) = hitPoint;
            }
        }
        *hitEdge = 0;
        if (nearestTriangle) {
            *HitNormal(hit) = AT(Vec4, &nearestTriangle->normal, 0x0);  // with planeD as the fourth word
            found = 1;
            hit->hitShape = (void*)nearestTriangle;
            hit->hitShapeType = SHAPE_TRIANGLE;
            hit->queryShape = nullptr;
            hit->queryShapeType = 0;
            hit->entity = nullptr;
            // Bug in the original: the fraction of the last triangle tested, not of the nearest one.
            hit->distance = fraction * reach;
            hit->hitKind = 0;
            *hitEdge = nearestHitEdge;
        }

        reach = SweepReach(distance, 0.45f);
        if (reach > 0.0f) {
            SetUpNarrowSweep(&sphere, &movement, direction, reach);
            hit = SphereHit(self);
            ClearHit(hit);
            float nearestSq = NO_LIMIT;

            SearchSphere_t*& spheres = (SearchSphere_t*&)self->spheresBegin;
            SearchSphere_t*& spheresEnd = (SearchSphere_t*&)self->spheresEnd;
            for (uint32_t i = 0; i < CountOf(spheres, spheresEnd); i++) {
                CheckIndex(i, spheres, spheresEnd);
                if (CPedSpace_SweepSphereVsSphere_004A24B0(&sphere, &movement, &spheres[i], &nearestSq, HitPoint(hit),
                                                         HitNormal(hit))) {
                    CheckIndex(i, spheres, spheresEnd);
                    hitShape = &spheres[i];
                }
            }
            if (hitShape) {
                found = 1;
                hit->hitShape = hitShape;
                hit->hitShapeType = SHAPE_SPHERE;
                hit->queryShape = nullptr;
                hit->queryShapeType = 0;
                hit->entity = nullptr;
                hit->distance = (float)sqrt(nearestSq);
                hit->hitKind = 0;
                hitShape = nullptr;
            }
        }
    }

    reach = SweepReach(distance, 0.45f);
    if (!(reach > 0.0f)) {
        return found;
    }
    SetUpNarrowSweep(&sphere, &movement, direction, reach);
    ColResult_t* hit = PedHit(self);
    ClearHit(hit);
    float nearestSq = NO_LIMIT;

    CAutoPed**& peds = (CAutoPed**&)self->pedsBegin;
    CAutoPed**& pedsEnd = (CAutoPed**&)self->pedsEnd;
    for (uint32_t i = 0; i < CountOf(peds, pedsEnd); i++) {
        CheckIndex(i, peds, pedsEnd);
        if (CPedSpace_SweepVsPed_004A27A0(self, &sphere, &movement, peds[i], &nearestSq, HitPoint(hit), HitNormal(hit))) {
            CheckIndex(i, peds, pedsEnd);
            hitPed = peds[i];
            hitShape = AT(void*, ((CColData*)hitPed->collisionObject)->instance, 0x0);
        }
    }
    if (hitShape) {
        found = 1;
        hit->hitShape = hitShape;
        hit->hitShapeType = SHAPE_SPHERE;
        hit->queryShape = nullptr;
        hit->queryShapeType = 0;
        hit->entity = hitPed;
        hit->hitKind = HIT_ENTITY;
        hit->distance = (float)sqrt(nearestSq);
    }
    return found;
}

// ---- CHunter ----

static inline CNavigation* NavigationOf(CAutoPed* ped) { return (CNavigation*)ped->navigation; }

// Row of the root frame's matrix: 2 forward, 3 position.
static inline const Vec4* FrameRow(CEntity* entity, int row)
{
    return (const Vec4*)((Clump_t*)entity->clump)->rootFrame->local.m[row];
}

// The senses, which the class hands out through its vtable.
static inline CSenses* SensesOf(CHunter* self) { return CallThis<CSenses*>(VFUNC(self, 0x5C), self); }

static inline int32_t& HeadingLocked(CPed* ped) { return AT(int32_t, ped, 0x3D4); }

// The helium cheat: the hunter blows up, a little way along heliumDirection, or in front of
// itself without one.
static void ExplodeFromHelium(CHunter* self)
{
    String_t typeName;
    String_t_String_t_005FDE50(&typeName, "HeliumCheat");
    Vec4 position = *FrameRow(self, 3);
    position.y = position.y + 1.0f;

    Vec4 offset;
    if (Vec3_LengthSquared_0060DA30(self->heliumDirection) < 1e-4f) {
        const Vec4* forward = FrameRow(self, 2);
        offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&offset, forward, 0.1f);
    } else {
        offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&offset, self->heliumDirection, 0.1f);
    }
    Vec3_Add_0060D800(&position, &position, &offset);
    CWeaponManager_t_CreateExplosion_00605470(&typeName, &position, nullptr);

    FxSystemBP_t* blueprint = FxManager_t_FindFxSystemBP_0057A3E0(&g_FxManager_0076BF38, "Drum_Explode");
    if (blueprint) {
        FxSystem_t* effect = FxManager_t_CreateFxSystemFromBPAtPos_0057A980(&g_FxManager_0076BF38, blueprint,
                                                                         (const Vec3*)&position, nullptr, 0);
        if (effect) {
            FxSystem_t_PlayAndKill2_0057C8C0(effect);
        }
    }

    if (self->health > 0.0f) {
        int32_t state = self->m_pBodyAnim->currentState;
        if (state < BT_FALL_LAUNCH || state > BT_FALL_GETUP) {
            CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, BT_FALL_LAUNCH, ANIM_FALL_LAUNCH_KNOCKOVER_BKW);
            CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, BT_FALL_LAND, ANIM_FALL_LAND_KNOCKOVER_BKW);
            CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, BT_FALL_DIE, ANIM_FALL_DIE_5BF);
            CPedBodyAnim_t_SetStateFallLaunch_0048CE50(self->m_pBodyAnim, ANIM_NONE);
            CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
        }
        CallThis<void>(VFUNC(self, 0x58), self, (int32_t)0);  // Die
    }
    String_t_Dtor_005FDB40(&typeName);
}

// The first node behind a climb connection that lies ahead of the hunter, null if there is none.
static GraphNode_t* FindClimbNodeAhead(CHunter* self, GraphNode_t* node)
{
    Vec4 forward = *FrameRow(self, 2);
    Vec3Normalise_0041A840(&forward);
    const Vec4* frameForward = FrameRow(self, 2);
    const Vec4* position = FrameRow(self, 3);

    int32_t count = node->NumConnections;
    for (int32_t i = 0; i < count; i++) {
        GraphConnection_t* connection = GraphNode_t_GetConnection_0041A380(node, i);
        if (!(connection->Flags & CONNECTION_CLIMB)) {
            continue;
        }
        GraphNode_t* target = (GraphNode_t*)connection->Node;
        Vec4 toTarget;
        Vec3Sub_00415CA0(&toTarget, target, position);
        toTarget.y = 0.0f;
        float length = Vec3_Length_0060DA40(&toTarget);
        if (length < 1e-5f) {
            continue;
        }
        Vec3ScaleAssign_00414C60(&toTarget, (float)(1.0 / length));
        float facing = Vec3_Dot_0060D8E0(&toTarget, &forward);
        float frameFacing = Vec3_Dot_0060D8E0(&toTarget, frameForward);
        if (facing > 0.6f && frameFacing > 0.1f) {
            return target;
        }
    }
    return nullptr;
}

// Is the next node of the path the climb's node, or one connected to it?
static bool PathLeadsOver(GraphNode_t* climbNode, GraphNode_t* nextNode)
{
    if (nextNode == climbNode) {
        return true;
    }
    int32_t count = climbNode->NumConnections;
    for (int32_t i = 0; i < count; i++) {
        if (GraphNode_t_GetConnection_0041A380(climbNode, i)->Node == nextNode) {
            return true;
        }
    }
    return false;
}

// Starts climbing over an obstacle that lies on the hunter's path.
static void ClimbAlongPath(CHunter* self)
{
    GraphNode_t* currentNode = (GraphNode_t*)NavigationOf(self)->m_pCurrentNode;
    const Vec4* playerPosition = FrameRow(g_Player_00789490, 3);
    Vec4 toPlayer = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toPlayer, FrameRow(self, 3), playerPosition);
    toPlayer.y = 0.0f;

    AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, self);
    bool idle = aiEntity && AIEntity_t_IsIdleOrInactive_00421C10(aiEntity) && AT(int32_t, aiEntity, 0xA8) == 0;

    int32_t pathCount = NavigationOf(self)->pathCount;
    GraphNode_t* nextNode = CNavigation_GetNextNode_0049B250(NavigationOf(self));
    if (idle || pathCount <= 0 || (self->pedFlags & PED_FLAG_400) || !currentNode || self->moveMode == 0) {
        return;
    }
    if (self->pedState == PED_STATE_CLIMBING || self->pedState == PED_STATE_CROUCH || HeadingLocked(self) != 0 ||
        g_Player_00789490->pedState == PED_STATE_CLIMBING) {
        return;
    }
    // Not with the player close by, or close to where it would come down.
    if (!(Vec3_Length_0060DA40(&toPlayer) > 3.0f) || !(Vec3Distance_0041AFE0(nextNode, playerPosition) > 2.0f)) {
        return;
    }

    GraphNode_t* climbNode = FindClimbNodeAhead(self, currentNode);
    nextNode = CNavigation_GetNextNode_0049B250(NavigationOf(self));
    if (climbNode && PathLeadsOver(climbNode, nextNode)) {
        CObstacleProbe_t* probe = CPed_GetObstacleProbe_004F9410(self);
        CObstacleProbe_t_ProbeForward_0051BFD0(probe, 0);
        if (AT(int32_t, probe, 0xD0) != PROBE_REJECTED) {
            CObstacleProbe_t_StartClimbOver_00518940(probe, 0, false);
        }
    }
}

// Slot 9, once per frame: the senses, the update shared by all AI peds, the helium cheat's
// explosion, climbing along the path, and clearing states that were left behind.
// @fn 0x00521ED0 void(ecx)
extern "C" void CHunter_Update_00521ED0(CHunter* self)
{
    if (SensesOf(self) && !(self->pedFlags & PED_FLAG_4000000)) {
        CSenses_Update_004A7D80(SensesOf(self));
    }
    CAutoPed_Update_0051FBB0(self);

    if (self->envExecution) {
        String_t name;
        String_t_String_t_005FDE20(&name, (const String_t*)&self->name);
        if (String_t_Equals_005FDA80(&name, "gaspuddle")) {
            // Left over from something removed: the results are not used.
            cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, self);
            cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, self);
        }
        String_t_Dtor_005FDB40(&name);
    }

    // The most health the hunter has had.
    int16_t& maxHealth = AT(int16_t, self, 0x6A6);
    if ((float)maxHealth < self->health) {
        maxHealth = (int16_t)(int32_t)self->health;
    }

    if (self->heliumTimer > 0.0f) {
        float elapsed = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 1e-4f;
        self->heliumTimer = self->heliumTimer - elapsed;
        if (self->heliumTimer <= 0.0f) {
            ExplodeFromHelium(self);
        }
    }
    CHunter_UpdateHeadBurn_005206B0(self);
    CHunter_UpdateDoorwayFlag_00521750(self);
    ClimbAlongPath(self);

    CCombat_t* combat = (CCombat_t*)self->m_pAim;
    if (!CCombat_t_HasMeleeWeapon_00496050(combat) && combat->weaponDrawn != 0) {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_200, 1);
    }

    // Still climbing for the physics, but no longer in a jump or climb animation.
    int32_t anim = self->m_pBodyAnim->animIds[self->m_pBodyAnim->currentState];
    if (AT(uint8_t, self->physics, 0x94) != 0 && (anim < ANIM_JUMP_FIRST || anim > ANIM_JUMP_LAST)) {
        CObstacleProbe_t_FinishClimbOver_0051C430(&self->obstacleProbe);
    }

    if (HeadingLocked(self) != 0) {
        int32_t state = self->m_pBodyAnim->currentState;
        if ((state < BT_JUMP_CLIMBOVER || state > BT_JUMP_CLIMBOVERFROMCOVER) &&
            !cAI_Manager_t_IsExecutionActive_0042F6D0(&g_AiManager_006E5F78) && self->health > 0.0f) {
            HeadingLocked(self) = 0;
        }
    }
}

// Position in the list of the first type the inventory holds, or `none`.
template <int N> static int32_t FirstTypeHeld(CHunter* self, const int16_t (&types)[N], int32_t none)
{
    for (int32_t i = 0; i < N; i++) {
        if (types[i] >= 0 && CInventory_FindSlotIndex_00572740((CInventory*)self->inventory, types[i]) != -1) {
            return i;
        }
    }
    return none;
}

// Slot 2: writes the hunter's settings (see CHunter_LoadSettings_00520860), with its full health
// and not what is left of it. Returns the number of bytes.
// @fn 0x00520BD0 eax(ecx,s0)
extern "C" int32_t CHunter_SaveSettings_00520BD0(CHunter* self, void** cursor)
{
    // The place in the list is the value of the setting; -1 marks a value that is not used.
    static const int16_t meleeTypes[] = {
        CT_PIPE, CT_CLEAVER, CT_W_BASEBALL_BAT, CT_KNIFE, CT_26, CT_15, -1, CT_CROWBAR,
        CT_SMALL_BAT, CT_NIGHTSTICK, CT_AXE, CT_ICEPICK, CT_MACHETE, CT_SICKLE, CT_BASEBALL_BAT, CT_BASEBALL_BAT_BLADES,
        CT_CHAINSAW, CT_SYRINGE, CT_SHOVEL, CT_SLEDGEHAMMER, CT_STUNPROD, CT_PEN, CT_ACID_BOTTLE, CT_1H_FIREARM,
        CT_2H_FIREARM, CT_CUT_THROAT_RAZOR, CT_BLOWTORCH, CT_MACE, CT_HEDGE_TRIMMER, CT_METAL_HOOK, CT_CIRCULAR_SAW, CT_PLIERS,
        CT_TORCH, CT_NEWSPAPER, CT_MILKBOTTLE, CT_DILDO, CT_KATANA, CT_HACKSAW, CT_FIRE_AXE,
    };
    static const int16_t gunTypes[] = {
        CT_GLOCK, CT_2B, CT_DESERT_EAGLE, CT_SHOTGUN, CT_UZI, CT_COLT_COMMANDO, CT_SNIPER_RIFLE, -1,
        CT_NAILGUN, CT_6SHOOTER, CT_SAWNOFF, CT_TRANQ_RIFLE, CT_SHOTGUN_TORCH, CT_5F, CT_FLAREGUN, CT_CROSSBOW,
        CT_UZI_TORCH,
    };
    enum { NO_MELEE_WEAPON = 6, NO_GUN = 7, GUN_UZI = 4, GUN_UZI_TORCH = 16 };

    float health = self->health;
    int16_t maxHealth = AT(int16_t, self, 0x6A6);
    float fullHealth = maxHealth > 0 ? (float)maxHealth : (float)(uint32_t)((CTypeData*)self->typeData)->hitPoints;
    CEntity_SetHealth_004E1D20(self, fullHealth);
    int32_t bytes = CEntity_SaveSettings_004E1B80(self, cursor);
    CEntity_SetHealth_004E1D20(self, health);

    CInstanceDataWriter_t writer;
    CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(&writer, cursor);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Slot1", 0);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Slot2", 0);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Slot3", 0);

    int32_t weapon = FirstTypeHeld(self, meleeTypes, NO_MELEE_WEAPON);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Weapon", weapon);

    int32_t gun = FirstTypeHeld(self, gunTypes, NO_GUN);
    if (gun == GUN_UZI_TORCH) {
        gun = GUN_UZI;  // saved without its torch, although loading knows 16
    }
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Weapon2", gun);

    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "AI Type", AT(int32_t, self->aiTimers, 0x0));
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Drop_Ammo", self->dropAmmo);
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Use Default AI", false);
    NullStub_004E1150();
    return bytes;
}
