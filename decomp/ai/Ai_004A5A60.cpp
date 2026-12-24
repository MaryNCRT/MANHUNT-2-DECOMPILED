// What an AI ped knows about its surroundings: the space around it (CPedSpace), what it holds and does
// and how it stands to its target (CPedPerception_t and its parts), and the set-up of its sight.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CGunPerception.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CItemPerception.h"
#include "mh2/classes/CMeleeCombatPerception.h"
#include "mh2/classes/CMeleeWeaponTypeData.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CRelativePerception_t.h"
#include "mh2/classes/CSenses.h"
#include "mh2/classes/CVision_t.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColMesh_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PedSpaceTriangle_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/String_t.h"

enum {
    HIT_ENTITY = 8,  // ColResult_t::hitKind

    // CEntity::classFlags; a class matches when all its bits are set
    CLASS_AUTO_PED = 0x1F,
    CLASS_PLAYER = 0x20F,
    CLASS_1001 = 0x1001,
    CLASS_WEAPON = 0x3001,
    CLASS_60001 = 0x60001,
    CLASS_200001 = 0x200001,

    // CEntity::flags
    ENTITY_REMOVED = 2,
    ENTITY_FLAG_4 = 4,  // also on its way out (?)
    ENTITY_GONE = ENTITY_REMOVED | ENTITY_FLAG_4,

    // CItemPerception::flags
    ITEM_GUN = 1,
    ITEM_MELEE = 2,
    ITEM_THROWN = 4,  // weapon class 2 (?)
    ITEM_NOT_A_WEAPON = 0x10000000,

    // CWeapon_GetClass
    WEAPON_CLASS_2 = 2,
    WEAPON_CLASS_GUN = 3,

    // CGunPerception, the ammunition flags at +0xC
    AMMO_NONE = 0x10,
    AMMO_NO_RESERVE = 0x20,
    AMMO_CLIP_EMPTY = 0x40,
    AMMO_CLIP_FULL = 0x80,

    // CMeleeCombatPerception::flags: how the last blow given and the last blow taken ended
    EXCHANGE_LANDED = 1,
    EXCHANGE_MISSED = 2,
    EXCHANGE_WAS_HIT = 0x100,
    EXCHANGE_WAS_MISSED = 0x200,

    // CMeleeCombatPerception_RecordAction
    ACTION_ATTACK_STARTED = 0,
    ACTION_ATTACK_ENDED = 1,
    ACTION_WAS_HIT = 2,
    ACTION_LANDED_HIT = 3,
    ACTION_MISSED = 5,

    // CRelativePerception_t: in flags the ped is the target's last attacker, in flags2 the reverse
    RELATIVE_LAST_ATTACKER = 0x400,
    // CRelativePerception_t::flags
    RELATIVE_TARGET_MOVING_TOWARDS = 0x8000,
    RELATIVE_TARGET_MOVING_AWAY = 0x10000,
    RELATIVE_PED_FACES_TARGET = 0x200000,
    // CRelativePerception_t::flags2
    RELATIVE2_PED_MOVING_TOWARDS = 0x10000,
    RELATIVE2_PED_MOVING_AWAY = 0x20000,
    RELATIVE2_TARGET_FACES_PED = 0x100000,

    // CPedTorsoAnim_t states and the first hard attack animation of each
    TORSO_ATTACK_1 = 6,
    TORSO_ATTACK_2 = 7,
    TORSO_ATTACK_3 = 8,
    ANIM_ATTACK_1_HARD = 0x6F,
    ANIM_ATTACK_2_HARD = 0x87,
    ANIM_ATTACK_3_HARD = 0x9C,

    // CPedPerception_t::attackFlags
    ATTACK_1 = 1,
    ATTACK_2 = 2,
    ATTACK_3 = 4,
    ATTACK_1_OVER = 0x100000,
    ATTACK_2_OVER = 0x400000,
    ATTACK_3_OVER = 0x2000000,

    SIGHT_NOT_SEEN = 9,  // CVision_t::result

    NUM_VISION_LEVELS = 5,
};

static const float SEARCH_RADIUS = 3.5f;
static const float NO_ANGLE = 720.0f;  // the ped or the target stands still
static const float FLOAT_MAX = 3.4028235e+38f;

// MSVC 2005 std::vector.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

// Checked iterator of the same library.
template <class T> struct StdVectorIterator {
    StdVector<T>* container;
    T* position;
};

// One "band" of the vision settings: a switch and five light levels (0..1).
struct VisionBand {
    int32_t enabled;
    float levels[NUM_VISION_LEVELS];
};
MH2_SIZE(VisionBand, 0x18);

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_GameState_006D3834;  // 1 while playing (?)
extern int32_t g_CutsceneRunning_0078D584;
extern CPlayer* g_Player_00789490;

extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern int32_t g_IncludeClass100001_00704F64;

extern float g_VisionViewDistance_0069386C;
extern float g_VisionSetting_00693870;
extern float g_VisionTooCloseDistance_00693874;
extern VisionBand g_VisionBand2_0069387C;
extern VisionBand g_VisionBand4_00693894;
extern VisionBand g_VisionBand3_006938AC;
extern VisionBand g_VisionBand1_006938C4;
extern float g_VisionNormalFov_006938DC;
extern float g_VisionAlertedFov_006938E0;
extern float g_VisionSearchingFov_006938E4;
extern float g_VisionFovY_006938E8;
extern int32_t g_VisionSettingsChanged_006EB038;  // (?) while set, frusta are compared with the settings

// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);
// @abi 0x00422760 st0(ecx,s0)
float AngleBetweenVectorsDeg_00422760(const Vec3* a, const Vec3* b);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);

// @abi 0x00580ED0 eax(s0)
word_t Mem_Alloc_00580ED0(word_t size);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x005C2470 eax(ecx,s0,s1,s2,s3,s4)
StdVectorIterator<word_t>* VectorEraseRange_005C2470(StdVector<word_t>* self, StdVectorIterator<word_t>* result,
                                                     void* firstContainer, word_t* first, void* lastContainer,
                                                     word_t* last);
// @abi 0x004ACA20 void(ecx,s0)
void VectorPushBack4_004ACA20(StdVector<word_t>* self, const word_t* value);
// @abi 0x007D07D0 void(ecx,s0)
void VectorPushBackPlane_007D07D0(StdVector<PedSpaceTriangle_t>* self, const PedSpaceTriangle_t* value);

// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x004DE2E0 eax(ecx,s0,s1)
int32_t ColSphere_t_FindEntityHits_004DE2E0(ColSphere_t* self, uint32_t skipClasses, int32_t boundsOnly);
// @abi 0x00414C80 void(ecx)
void ColResult_t_Reset_00414C80(ColResult_t* self);

// @abi 0x004A59B0 void(ecx,s0)
void CPedSpace_AddNearestSphere_004A59B0(CPedSpace* self, ColSphereList_t* spheres);
// @abi 0x004A5BA0 void(ecx)
void CPedSpace_AddPedCollisionTriangles_004A5BA0(CPedSpace* self);
// @abi 0x007D03C0 void(ecx)
void CPedSpace_ClearVectors_007D03C0(CPedSpace* self);
// @abi 0x004A4FD0 void(ecx)
void CPedSpace_UpdateNearbyPeds_004A4FD0(CPedSpace* self);

// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x007AEAE0 eax(ecx)
int32_t CWeaponData_t_IsMeleeType_007AEAE0(CWeapon* self);
// @abi 0x006038D0 eax(ecx)
word_t CAmmoWeapon_GetClipSize_006038D0(CAmmoWeapon* self);
// @abi 0x004F6700 eax(ecx)
void* CCharacter_GetCurrentWeapon_004F6700(CCharacter* self);

// @abi 0x00402B00 eax(ecx)
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
// @abi 0x007CD380 eax(ecx)
int32_t CPedBodyAnim_t_IsWallCrouchAnim_007CD380(CPedBodyAnim_t* self);
// @abi 0x00484A60 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack3Quick_00484A60(CPedTorsoAnim_t* self);
// @abi 0x00484A80 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack3Hard_00484A80(CPedTorsoAnim_t* self);

// @abi 0x004A6350 void(ecx,s0)
void CGunPerception_SetGun_004A6350(CGunPerception* self, word_t gun);
// @abi 0x004A6370 eax(ecx)
int32_t CGunPerception_GetAmmo_004A6370(CGunPerception* self);
// @abi 0x004A6380 eax(ecx)
word_t CGunPerception_GetClipSize_004A6380(CGunPerception* self);
// @abi 0x004A6740 void(ecx)
void CGunPerception_SetWeaponFlags_004A6740(CGunPerception* self);

// @abi 0x004A76B0 eax(ecx)
int32_t CPedPerception_t_HasStartedAttack_004A76B0(CPedPerception_t* self);
// @abi 0x004A76D0 eax(ecx)
int32_t CPedPerception_t_HasFinishedAttack_004A76D0(CPedPerception_t* self);
// @abi 0x004A6B30 eax(ecx)
int32_t CMeleeCombatPerception_GetLastAction_004A6B30(CMeleeCombatPerception* self);
// @abi 0x00426B9C void(ecx,s0)
void CMeleeCombatPerception_RecordAction_00426B9C(CMeleeCombatPerception* self, int32_t action);
// @abi 0x004A6B70 void(ecx)
void CMeleeCombatPerception_MarkExchange_004A6B70(CMeleeCombatPerception* self);
// @abi 0x004A6EA0 void(ecx)
void CRelativePerception_t_ComputeAngles_004A6EA0(CRelativePerception_t* self);

// @abi 0x004AA200 void(ecx)
void CVision_t_UpdateAlertState_004AA200(CVision_t* self);
// @abi 0x004A94E0 void(ecx)
void CVision_t_SetNormalFrustum_004A94E0(CVision_t* self);
// @abi 0x004A9100 void(ecx)
void CVision_t_UpdateFrustum_004A9100(CVision_t* self);

// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B6F0 void(ecx,s0)
void CIniFileHandler_ReadCString_0053B6F0(CIniFileHandler* self, char* text);
// @abi 0x0053B890 void(ecx,s0,s1)
void CIniFileHandler_ReadCStringFloat_0053B890(CIniFileHandler* self, char* text, float* value);
// @abi 0x004E2760 eax(s0,s1)
int32_t ParseLevelWord_004E2760(const char* word, int32_t* level);
}

static inline const Matrix* RootMatrix(const CEntity* entity)
{
    return &((Clump_t*)entity->clump)->rootFrame->local;
}

static inline Vec3* Row(Matrix* matrix, int32_t row)
{
    return (Vec3*)matrix->m[row];
}

static inline bool IsClass(const CEntity* entity, uint32_t classBits)
{
    return (entity->classFlags & classBits) == classBits;
}

static inline double GameSeconds()
{
    return g_GameTimeMs_006ECE6C / 1000.0;
}

// The entity of a collision result, null when it hit something else.
static inline CEntity* HitEntity(const ColResult_t* result)
{
    return result->hitKind == HIT_ENTITY ? result->entity : nullptr;
}

// Gives the vector length 1 unless it is practically zero.
static void Normalise(Vec3* v)
{
    const float tiny = 1e-05f;
    if (!(__builtin_fabsf(v->x) <= tiny) || !(__builtin_fabsf(v->y) <= tiny) || !(__builtin_fabsf(v->z) <= tiny)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
        Vec3_Scale_0060D860(v, v, scale);
    }
}

// ---- CPedSpace --------------------------------------------------------------------------------

static inline StdVector<PedSpaceTriangle_t>* WallTriangles(CPedSpace* self)
{
    return &AT(StdVector<PedSpaceTriangle_t>, self, 0x8);
}

static inline StdVector<PedSpaceTriangle_t>* FloorTriangles(CPedSpace* self)
{
    return &AT(StdVector<PedSpaceTriangle_t>, self, 0x28);
}

static inline StdVector<word_t>* NearbyEntities(CPedSpace* self)
{
    return &AT(StdVector<word_t>, self, 0x38);
}

// Takes in a collision triangle that faces the ped: floors only for the player, walls when they
// reach into the ped's height band.
// @fn 0x004A5A60 void(ecx,s0)
extern "C" void CPedSpace_AddTriangle_004A5A60(CPedSpace* self, const PedSpaceTriangle_t* triangle)
{
    float along = Vec3_Dot_0060D8E0(&self->centre, &triangle->normal);
    float distance = (float)((double)along - triangle->planeDistance);
    if (distance < 0.0f) {
        return;
    }

    float y0 = ((const Vec3*)triangle->v0)->y;
    float y1 = ((const Vec3*)triangle->v1)->y;
    float y2 = ((const Vec3*)triangle->v2)->y;
    bool inBand = true;
    if (self->minHeight > y0 && self->minHeight > y1 && self->minHeight > y2) {
        inBand = false;
    } else if (self->maxHeight < y0 && self->maxHeight < y1 && self->maxHeight < y2) {
        inBand = false;
    }

    float up = triangle->normal.y;
    if (up > 0.707f) {
        if (self->isPlayer) {
            VectorPushBackPlane_007D07D0(FloorTriangles(self), triangle);
        }
        return;
    }
    if (up < -0.707f) {
        return;  // a ceiling
    }
    if (inBand) {
        VectorPushBackPlane_007D07D0(WallTriangles(self), triangle);
    }
}

// Collects the entities around the ped again (classes in 0x210 are left out).
// @fn 0x004A5C30 void(ecx)
extern "C" void CPedSpace_GatherNearbyEntities_004A5C30(CPedSpace* self)
{
    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, (const Vec4*)&self->centre, SEARCH_RADIUS);

    StdVector<word_t>* entities = NearbyEntities(self);
    word_t* last = entities->last;
    if (entities->first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    word_t* first = entities->first;
    if (first > entities->last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<word_t> next;
    VectorEraseRange_005C2470(entities, &next, entities, first, entities, last);

    MarkIgnoreEntity_004D1040((CEntity*)self->ped);
    if (ColSphere_t_FindEntityHits_004DE2E0((ColSphere_t*)&sphere, 0x210, 1)) {
        for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
            CEntity* entity = HitEntity(g_QueryResults_00705268[i]);
            if (!(entity->flags & ENTITY_GONE)) {
                word_t value = (word_t)entity;
                VectorPushBack4_004ACA20(entities, &value);
            }
        }
    }
    PopIgnoreEntity_004D1030();
}

// Collects the entities around the ped and the collision shapes of those that can be in its way.
// @fn 0x004A5D00 void(ecx,s0)
extern "C" void CPedSpace_GatherObstacles_004A5D00(CPedSpace* self, CPed* ped)
{
    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, (const Vec4*)&self->centre, SEARCH_RADIUS);

    MarkIgnoreEntity_004D1040(ped);
    g_IncludeClass100001_00704F64 = 1;
    uint32_t skipClasses = ped->classFlags == CLASS_PLAYER ? 0x210 : 0x200;
    if (ColSphere_t_FindEntityHits_004DE2E0((ColSphere_t*)&sphere, skipClasses, 1)) {
        for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
            CEntity* entity = HitEntity(g_QueryResults_00705268[i]);
            if (entity->flags & ENTITY_GONE) {
                continue;
            }
            word_t value = (word_t)entity;
            VectorPushBack4_004ACA20(NearbyEntities(self), &value);
            if (IsClass(entity, CLASS_60001) || IsClass(entity, CLASS_200001) || IsClass(entity, CLASS_1001)) {
                continue;
            }

            ColArchetype_t* shape = ((CColData*)entity->collisionObject)->instance;
            if (shape->spheres) {
                CPedSpace_AddNearestSphere_004A59B0(self, shape->spheres);
            } else if (shape->mesh) {
                ColMesh_t* mesh = shape->mesh;
                for (uint32_t t = 0; t < mesh->triangleCount; t++) {
                    CPedSpace_AddTriangle_004A5A60(self, (const PedSpaceTriangle_t*)&mesh->triangles[t]);
                }
            }
        }
    }
    g_IncludeClass100001_00704F64 = 0;
    PopIgnoreEntity_004D1030();
}

// Works out the centre and height band of the ped's space and collects everything in it again,
// once each time the ped asks for it.
// @fn 0x004A5E90 void(ecx)
extern "C" void CPedSpace_UpdateGeometry_004A5E90(CPedSpace* self)
{
    CPed* ped = (CPed*)self->ped;
    uint8_t& spaceOutdated = AT(uint8_t, ped, 0x29C);
    if (!spaceOutdated) {
        return;
    }

    const double halfHeight = 0.55f;
    Vec4* centre = (Vec4*)&self->centre;
    bool found = false;
    if (g_GameState_006D3834 != 1 || g_CutsceneRunning_0078D584) {
        const Vec4* head = CallThis<const Vec4*>(VFUNC(ped, 0x74), ped, &found, 0);
        *centre = *head;
        centre->y = (float)(centre->y + halfHeight);
    }
    if (!found) {
        *centre = *(const Vec4*)RootMatrix((CPed*)self->ped)->m[3];
        centre->y = (float)(1.0 + halfHeight + centre->y);
    }
    self->maxHeight = (float)(centre->y + halfHeight);
    self->minHeight = (float)(centre->y - halfHeight);

    CPedSpace_ClearVectors_007D03C0(self);
    CPedSpace_AddPedCollisionTriangles_004A5BA0(self);
    CPedSpace_GatherObstacles_004A5D00(self, (CPed*)self->ped);
    spaceOutdated = 0;
}

// Follows the ped: position, and a matrix that looks where the ped moves (or wants to move).
// @fn 0x004A5FB0 void(ecx)
extern "C" void CPedSpace_Update_004A5FB0(CPedSpace* self)
{
    Vec4* position = (Vec4*)&self->position;
    *position = *(const Vec4*)RootMatrix((CPed*)self->ped)->m[3];
    position->y = self->centre.y;
    Matrix_Assign_0057E6F0((Matrix*)self->matrix, RootMatrix((CPed*)self->ped));

    Vec4 direction = *(const Vec4*)((CPed*)self->ped)->moveVelocity;
    if (Vec3_LengthSquared_0060DA30(&direction) > 0.0f) {
        Normalise((Vec3*)&direction);
    } else {
        CAutoPed* ped = (CAutoPed*)self->ped;
        const Vec4* wanted = (const Vec4*)Row((Matrix*)self->matrix, 2);
        if (IsClass(ped, CLASS_AUTO_PED)) {
            CNavigation* navigation = (CNavigation*)ped->navigation;
            if (navigation->m_moveDist > 0.0f) {
                wanted = (const Vec4*)&navigation->m_moveDir;
            }
        }
        direction = *wanted;
    }

    Matrix* matrix = (Matrix*)self->matrix;
    *(Vec4*)Row(matrix, 2) = direction;
    Vec3_Cross_0060D910(Row(matrix, 0), Row(matrix, 2), Row(matrix, 1));
    CPedSpace_UpdateGeometry_004A5E90(self);
}

// Clears a remembered collision when its entity is being deleted.
static void ResetIfEntityGone(ColResult_t* result)
{
    if (result->hitShape && (HitEntity(result)->flags & ENTITY_GONE)) {
        ColResult_t_Reset_00414C80(result);
    }
}

// Forgets entities that are being deleted, or whose collision was switched off.
// @fn 0x004A6190 void(ecx)
extern "C" void CPedSpace_RemoveDeletedEntities_004A6190(CPedSpace* self)
{
    StdVector<word_t>* entities = NearbyEntities(self);
    uint32_t i = 0;
    while (entities->first && i < (uint32_t)(entities->last - entities->first)) {
        CEntity* entity = (CEntity*)entities->first[i];
        bool gone = false;
        if (entity) {
            CColData* collision = (CColData*)entity->collisionObject;
            gone = (entity->flags & ENTITY_GONE) || (collision && collision->disabled);
        }
        if (!gone) {
            i++;
            continue;
        }

        // The last entity takes the free place.
        word_t* end = entities->last;
        if (entities->first > end) {
            _invalid_parameter_noinfo_00618954();
        }
        word_t* last = end - 1;
        if (last > entities->last || last < entities->first) {
            _invalid_parameter_noinfo_00618954();
        }
        if (last >= entities->last) {
            _invalid_parameter_noinfo_00618954();
        }
        entities->first[i] = *last;
        if (entities->first && entities->last != entities->first) {
            entities->last--;
        }
    }

    CPedSpace_UpdateNearbyPeds_004A4FD0(self);
    ResetIfEntityGone(&AT(ColResult_t, self, 0x1D8));
    ResetIfEntityGone(&AT(ColResult_t, self, 0x22C));
}

// ---- What the ped holds -----------------------------------------------------------------------

static inline CWeapon* WeaponOf(const void* collectable)
{
    return AT(CWeapon*, collectable, 0x204);
}

// The distances between which the held gun is fired.
// @fn 0x004A6390 void(ecx,s0,s1)
extern "C" void CGunPerception_GetFireRangeByWeapon_004A6390(CGunPerception* self, float* nearRange, float* farRange)
{
    switch (CCollectable_GetType_00526960((CCollectable*)self->gun)) {
    case 0x28:
    case 0x29:
    case 0x2B:
    case 0x30:
    case 0x5B:
    case 0x7F:
        *nearRange = 7.5f;
        *farRange = 10.0f;
        break;
    case 0x2E:
    case 0x2F:
    case 0x34:
        *nearRange = 7.5f;
        *farRange = 9.0f;
        break;
    case 0x31:
        *nearRange = 7.0f;
        *farRange = 20.0f;
        break;
    case 0x32:
    case 0x33:
    case 0x5F:
        *nearRange = 15.0f;
        *farRange = 60.0f;
        break;
    case 0x82:
    case 0x83:
        *nearRange = 7.0f;
        *farRange = 60.0f;
        break;
    case 0x2C:
    case 0x2D:
    default:
        *nearRange = 7.0f;
        *farRange = 15.0f;
        break;
    }
}

// Looks at a new item (null: empty hands) and works out what kind of weapon it is.
// @fn 0x007D0960 void(ecx,s0)
extern "C" void CItemPerception_SetItem_007D0960(CItemPerception* self, CCollectable* item)
{
    self->previousItemKind = self->itemKind;
    self->item = item;
    self->previousFlags = self->flags;
    self->flags = 0;
    if (!item) {
        self->itemKind = 0;
        return;
    }

    self->itemKind = CCollectable_GetType_00526960(item);
    if (!IsClass((const CEntity*)self->item, CLASS_WEAPON)) {
        self->flags |= ITEM_NOT_A_WEAPON;
        return;
    }
    CWeapon* weapon = WeaponOf(self->item);
    if (!weapon) {
        self->flags |= ITEM_NOT_A_WEAPON;
        return;
    }

    if (CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_GUN) {
        self->flags |= ITEM_GUN;
        // The gun part follows the item part in CPedPerception_t.
        CGunPerception_SetGun_004A6350(&AT(CGunPerception, self, 0x18), (word_t)self->item);
        return;
    }
    if (CWeaponData_t_IsMeleeType_007AEAE0(weapon)) {
        self->flags |= ITEM_MELEE;
        return;
    }
    if (CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_2) {
        // Not while the player leans on a wall.
        CPedBodyAnim_t* playerAnim = g_Player_00789490->m_pBodyAnim;
        if (!CPedBodyAnim_t_IsInWallState_00402B00(playerAnim) &&
            !(uint8_t)CPedBodyAnim_t_IsWallCrouchAnim_007CD380(playerAnim)) {
            self->flags |= ITEM_THROWN;
        }
    }
}

// Updates the ammunition flags of the held gun; true when any flag changed.
static int32_t UpdateGunFlags(CGunPerception* self)
{
    uint32_t& ammoFlags = AT(uint32_t, self, 0xC);
    uint32_t oldAmmoFlags = ammoFlags;
    CAmmoWeapon* weapon = (CAmmoWeapon*)WeaponOf(self->gun);
    CGunPerception_GetClipSize_004A6380(self);  // the result is not used
    AT(int32_t, self, 0x14) = 0;

    if (weapon->reserveAmmo == 0 && weapon->clipAmmo == 0) {
        ammoFlags |= AMMO_NONE;
    } else {
        ammoFlags &= ~AMMO_NONE;
    }
    if (weapon->reserveAmmo == 0) {
        ammoFlags |= AMMO_NO_RESERVE;
    } else {
        ammoFlags &= ~AMMO_NO_RESERVE;
    }

    if (CGunPerception_GetAmmo_004A6370(self) <= 0 && !(ammoFlags & AMMO_CLIP_EMPTY)) {
        ammoFlags |= AMMO_CLIP_EMPTY;
    } else if (CGunPerception_GetAmmo_004A6370(self) > 0) {
        ammoFlags &= ~AMMO_CLIP_EMPTY;
    }

    int32_t clipSize = (int32_t)CAmmoWeapon_GetClipSize_006038D0(weapon);
    if (CGunPerception_GetAmmo_004A6370(self) >= clipSize && !(ammoFlags & AMMO_CLIP_FULL)) {
        ammoFlags |= AMMO_CLIP_FULL;
    } else {
        clipSize = (int32_t)CAmmoWeapon_GetClipSize_006038D0(weapon);
        if (CGunPerception_GetAmmo_004A6370(self) < clipSize) {
            ammoFlags &= ~AMMO_CLIP_FULL;
        }
    }

    if (oldAmmoFlags != ammoFlags) {
        AT(uint32_t, self, 0x10) = oldAmmoFlags;
    }
    uint32_t oldWeaponFlags = self->weaponFlags;
    CGunPerception_SetWeaponFlags_004A6740(self);
    return oldAmmoFlags != ammoFlags || oldWeaponFlags != self->weaponFlags;
}

// Updates the gun part when the held item is a gun; true when something about the gun changed.
// @fn 0x004A6AB0 eax(ecx)
extern "C" int32_t CItemPerception_UpdateGun_004A6AB0(CItemPerception* self)
{
    if ((self->flags & ITEM_NOT_A_WEAPON) || (self->flags & ITEM_MELEE) || !(self->flags & ITEM_GUN)) {
        return 0;
    }
    return UpdateGunFlags(&AT(CGunPerception, self, 0x18));
}

// ---- Melee ------------------------------------------------------------------------------------

// Keeps the record of blows between the ped and its target (which must exist).
// @fn 0x004A6C20 void(ecx)
extern "C" void CMeleeCombatPerception_UpdateExchange_004A6C20(CMeleeCombatPerception* self)
{
    CPedPerception_t* perception = (CPedPerception_t*)((CAutoPed*)self->ped)->perception;
    CAutoPed* target = (CAutoPed*)perception->targetInfo.target;
    CMeleeCombatPerception* theirs = &((CPedPerception_t*)target->perception)->melee;

    if (CPedPerception_t_HasFinishedAttack_004A76D0(perception)) {
        if (CMeleeCombatPerception_GetLastAction_004A6B30(self) == ACTION_LANDED_HIT) {
            self->flags = (self->flags & ~EXCHANGE_MISSED) | EXCHANGE_LANDED;
            theirs->flags = (theirs->flags & ~EXCHANGE_WAS_MISSED) | EXCHANGE_WAS_HIT;
        } else {
            self->flags = (self->flags & ~EXCHANGE_LANDED) | EXCHANGE_MISSED;
            CMeleeCombatPerception_RecordAction_00426B9C(self, ACTION_MISSED);
            theirs->flags = (theirs->flags & ~EXCHANGE_WAS_HIT) | EXCHANGE_WAS_MISSED;
        }
        CMeleeCombatPerception_MarkExchange_004A6B70(theirs);
        self->attackTime = (float)GameSeconds();
        CMeleeCombatPerception_RecordAction_00426B9C(self, ACTION_ATTACK_ENDED);
    }
    if (CPedPerception_t_HasStartedAttack_004A76B0(perception)) {
        CMeleeCombatPerception_RecordAction_00426B9C(self, ACTION_ATTACK_STARTED);
    }
    if (perception->targetInfo.flags2 & RELATIVE_LAST_ATTACKER) {
        CMeleeCombatPerception_RecordAction_00426B9C(self, ACTION_WAS_HIT);
    }
    if (perception->targetInfo.flags & RELATIVE_LAST_ATTACKER) {
        CMeleeCombatPerception_RecordAction_00426B9C(self, ACTION_LANDED_HIT);
    }
}

// Updates the exchange with the target and drops results older than three seconds.
// @fn 0x004A6D30 void(ecx)
extern "C" void CMeleeCombatPerception_Update_004A6D30(CMeleeCombatPerception* self)
{
    CPedPerception_t* perception = (CPedPerception_t*)((CAutoPed*)self->ped)->perception;
    if (perception->targetInfo.target) {
        CMeleeCombatPerception_UpdateExchange_004A6C20(self);
    }

    const double keepSeconds = 3.0;
    float now = (float)GameSeconds();
    if (now > self->attackTime + keepSeconds) {
        if (self->flags & EXCHANGE_LANDED) {
            self->flags &= ~EXCHANGE_LANDED;
        } else if (self->flags & EXCHANGE_MISSED) {
            self->flags &= ~EXCHANGE_MISSED;
        }
    }
    if (now > self->exchangeTime + keepSeconds) {
        if (self->flags & EXCHANGE_WAS_HIT) {
            self->flags &= ~EXCHANGE_WAS_HIT;
        } else if (self->flags & EXCHANGE_WAS_MISSED) {
            self->flags &= ~EXCHANGE_WAS_MISSED;
        }
    }
}

// ---- The ped and its target -------------------------------------------------------------------

// Turns the angles between ped and target into flags. As 004A6EA0 computes them, angleToTarget and
// velocityAngle are the target's heading and movement against the direction to the ped;
// angleFromTarget and targetVelocityAngle are the ped's against the direction to the target.
// @fn 0x004A7320 void(ecx)
extern "C" void CRelativePerception_t_UpdateFlags_004A7320(CRelativePerception_t* self)
{
    CRelativePerception_t_ComputeAngles_004A6EA0(self);
    if (__builtin_fabsf(self->angleToTarget) < 90.0f) {
        self->flags2 |= RELATIVE2_TARGET_FACES_PED;
    }

    if (self->velocityAngle == NO_ANGLE) {
        self->flags &= ~(RELATIVE_TARGET_MOVING_TOWARDS | RELATIVE_TARGET_MOVING_AWAY);
    } else if (__builtin_fabsf(self->velocityAngle) < 90.0f) {
        self->flags |= RELATIVE_TARGET_MOVING_TOWARDS;
    } else {
        self->flags |= RELATIVE_TARGET_MOVING_AWAY;
    }

    if (__builtin_fabsf(self->angleFromTarget) < 90.0f) {
        self->flags |= RELATIVE_PED_FACES_TARGET;
    }

    if (self->targetVelocityAngle != NO_ANGLE) {
        if (__builtin_fabsf(self->targetVelocityAngle) < 90.0f) {
            self->flags2 |= RELATIVE2_PED_MOVING_TOWARDS;
        } else {
            self->flags2 |= RELATIVE2_PED_MOVING_AWAY;
        }
    }
}

// Angle in degrees from where the ped faces to a point, on the ground plane; the sign tells the side.
// @fn 0x004A73E0 st0(s0,s1)
extern "C" float AngleFromPedToPoint_004A73E0(CPed* ped, const Vec3* point)
{
    Vec4 position = *(const Vec4*)RootMatrix(ped)->m[3];
    position.y = point->y;
    Vec4 toPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3* direction = (Vec3*)&toPoint;
    Vec3_Sub_0060D830(&toPoint, point, &position);
    Normalise(direction);

    float angle = AngleBetweenVectorsDeg_00422760(direction, (const Vec3*)RootMatrix(ped)->m[2]);
    if (Vec3_Dot_0060D8E0(direction, (const Vec3*)RootMatrix(ped)->m[0]) < 0.0f) {
        angle = -angle;
    }
    return angle;
}

// Updates everything about the target (flags, angles, distance); true when a flag changed.
// @fn 0x004A7510 eax(ecx)
extern "C" int32_t CRelativePerception_t_Update_004A7510(CRelativePerception_t* self)
{
    uint32_t oldFlags = self->flags;
    uint32_t oldFlags2 = self->flags2;
    self->flags = 0;
    self->flags2 = 0;
    if (!self->target) {
        return oldFlags != 0 || oldFlags2 != 0;
    }

    CRelativePerception_t_UpdateFlags_004A7320(self);
    CPed* ped = (CPed*)self->ped;
    CPed* target = (CPed*)self->target;
    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toTarget, RootMatrix(target)->m[3], RootMatrix(ped)->m[3]);
    self->distanceSquared = Vec3_LengthSquared_0060DA30(&toTarget);
    self->distance = (float)sqrt(self->distanceSquared);

    if (ped->lastAttacker == target) {
        self->flags2 |= RELATIVE_LAST_ATTACKER;
    }
    if (target->lastAttacker == ped) {
        self->flags |= RELATIVE_LAST_ATTACKER;
    }
    return oldFlags != self->flags || oldFlags2 != self->flags2;
}

static inline float CurrentAnimTime(const CPedTorsoAnim_t* torso)
{
    return ((const CAnimBlendAssociation*)torso->m_pCurAnim)->currentTime;
}

// Works out which melee attack the ped is in and whether the time to strike in it is over; true when
// a flag changed.
// @fn 0x004A7B50 eax(ecx)
extern "C" int32_t CPedPerception_t_UpdateAttackState_004A7B50(CPedPerception_t* self)
{
    uint32_t oldFlags = self->attackFlags;
    CPed* ped = (CPed*)self->ped;
    self->attackFlags = 0;

    // The original also asks for quick or hard here, but does the same for both.
    CPedTorsoAnim_t* torso = ped->m_pTorsoAnim;
    if (torso->m_state == TORSO_ATTACK_1) {
        self->attackFlags = ATTACK_1;
    } else if (torso->m_state == TORSO_ATTACK_2) {
        self->attackFlags = ATTACK_2;
    } else if (CPedTorsoAnim_t_IsMeleeAttack3Quick_00484A60(torso) ||
               CPedTorsoAnim_t_IsMeleeAttack3Hard_00484A80(torso)) {
        self->attackFlags = ATTACK_3;
    }

    float attackEnd = FLOAT_MAX;
    if (self->items.flags & ITEM_MELEE) {
        CWeapon* weapon = (CWeapon*)CCharacter_GetCurrentWeapon_004F6700(ped);
        if (weapon) {
            const CMeleeWeaponTypeData* typeData = (const CMeleeWeaponTypeData*)weapon->typeData;
            int32_t state = torso->m_state;
            bool quick = (state == TORSO_ATTACK_1 && torso->stateAnim[TORSO_ATTACK_1] < ANIM_ATTACK_1_HARD) ||
                         (state == TORSO_ATTACK_2 && torso->stateAnim[TORSO_ATTACK_2] < ANIM_ATTACK_2_HARD) ||
                         (state == TORSO_ATTACK_3 && torso->stateAnim[TORSO_ATTACK_3] < ANIM_ATTACK_3_HARD);
            attackEnd = (float)(typeData->combatDelays[quick ? 0 : 1] + (double)0.1f);
        }
    }

    if (!(self->attackFlags & ATTACK_1) || CurrentAnimTime(torso) > attackEnd) {
        self->attackFlags |= ATTACK_1_OVER;
    }
    if (!(self->attackFlags & ATTACK_2) || CurrentAnimTime(torso) > attackEnd) {
        self->attackFlags |= ATTACK_2_OVER;
    }
    if (!(self->attackFlags & ATTACK_3) || CurrentAnimTime(torso) > attackEnd) {
        self->attackFlags |= ATTACK_3_OVER;
    }

    self->previousAttackFlags = oldFlags;
    return self->attackFlags != oldFlags;
}

// ---- Sight ------------------------------------------------------------------------------------

// Whether the view cone still has the size the settings ask for.
static bool FrustumMatchesSettings(const CVision_t* self)
{
    if (self->nearClip != g_VisionFovY_006938E8 || self->viewDistance != g_VisionViewDistance_0069386C) {
        return false;
    }
    if (self->normalActive) {
        return self->fov == g_VisionNormalFov_006938DC;
    }
    if (self->alertedActive) {
        return self->fov == g_VisionAlertedFov_006938E0;
    }
    if (self->searchingActive) {
        return self->fov == g_VisionSearchingFov_006938E4;
    }
    return false;
}

static void UpdateVision(CVision_t* self)
{
    int32_t& skipOnce = AT(int32_t, self, 0x44);
    if (skipOnce) {
        skipOnce = 0;
        return;
    }
    if (g_VisionSettingsChanged_006EB038) {
        if (FrustumMatchesSettings(self)) {
            g_VisionSettingsChanged_006EB038 = 0;
        } else {
            CVision_t_SetNormalFrustum_004A94E0(self);
        }
    }
    CVision_t_UpdateAlertState_004AA200(self);
    CVision_t_UpdateFrustum_004A9100(self);
}

// @fn 0x004A7D80 void(ecx)
extern "C" void CSenses_Update_004A7D80(CSenses* self)
{
    if (self->vision && self->enabled) {
        UpdateVision((CVision_t*)self->vision);
    }
}

static Matrix* NewIdentityMatrix()
{
    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (matrix) {
        for (int32_t i = 0; i < 16; i++) {
            matrix->m[i / 4][i % 4] = 0.0f;
        }
        matrix->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(matrix);
    return matrix;
}

// @fn 0x004A7DA0 eax(ecx,s0,s1)
extern "C" CVision_t* CVision_t_CVision_004A7DA0(CVision_t* self, CSenses* senses, void* frustum)
{
    self->seenPed = nullptr;
    self->senses = senses;
    self->frustum = frustum;
    self->lookPointW = 0.0f;
    self->lookPoint.z = 0.0f;
    self->lookPoint.y = 0.0f;
    self->lookPoint.x = 0.0f;
    AT(int32_t, self, 0x80) = 0;
    AT(int32_t, self, 0x84) = 0;
    self->result = SIGHT_NOT_SEEN;

    // Each matrix is made an identity twice.
    Matrix* matrix = NewIdentityMatrix();
    self->matrix = matrix;
    Matrix_SetIdentity_0057E390(matrix);
    matrix = NewIdentityMatrix();
    self->viewMatrix = matrix;
    Matrix_SetIdentity_0057E390(matrix);

    self->fov = 0.0f;
    self->nearClip = 0.0f;
    self->normalActive = 1;
    self->viewDistance = 0.0f;
    self->alertedActive = 0;
    self->searchingActive = 0;
    self->peripheralEnabled = 0;
    self->longRange = 0;
    self->maxDistance = g_VisionViewDistance_0069386C;
    AT(float, self, 0x78) = g_VisionSetting_00693870;
    self->tooCloseDistance = g_VisionTooCloseDistance_00693874;
    AT(int32_t, self, 0x44) = 1;
    return self;
}

// Reads one band: a key with "true" or "false", then five keys each with a level word (such as
// "very_low") and a percentage, the highest level first (?).
static void ParseVisionBand(CIniFileHandler* ini, VisionBand* band)
{
    String_t key;
    char flagText[260];
    char levelText[260];
    String_t_String_t_005FDDF0(&key, 0x100);

    CIniFileHandler_ReadKey_0053B190(ini, &key);
    CIniFileHandler_ReadCString_0053B6F0(ini, flagText);
    band->enabled = strcmp(flagText, "true") == 0;  // anything else counts as "false"

    for (int32_t i = 0; i < NUM_VISION_LEVELS; i++) {
        CIniFileHandler_ReadKey_0053B190(ini, &key);
        float percent = 0.0f;
        CIniFileHandler_ReadCStringFloat_0053B890(ini, levelText, &percent);
        int32_t level;  // parsed but not used: the order in the file decides
        ParseLevelWord_004E2760(levelText, &level);
        band->levels[i] = (float)(percent / 100.0);
    }
    String_t_Dtor_005FDB40(&key);
}

// @fn 0x004A82F0 void(s0)
extern "C" void ParseVisionBand1_004A82F0(CIniFileHandler* ini)
{
    ParseVisionBand(ini, &g_VisionBand1_006938C4);
}

// @fn 0x004A8470 void(s0)
extern "C" void ParseVisionBand2_004A8470(CIniFileHandler* ini)
{
    ParseVisionBand(ini, &g_VisionBand2_0069387C);
}

// @fn 0x004A85F0 void(s0)
extern "C" void ParseVisionBand3_004A85F0(CIniFileHandler* ini)
{
    ParseVisionBand(ini, &g_VisionBand3_006938AC);
}

// @fn 0x004A8770 void(s0)
extern "C" void ParseVisionBand4_004A8770(CIniFileHandler* ini)
{
    ParseVisionBand(ini, &g_VisionBand4_00693894);
}
