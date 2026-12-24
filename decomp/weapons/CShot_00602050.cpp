// CShot: which peds a shot hits, in which order, and what happens to them.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BloodSplatConfig_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CShotTypeData.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/SearchSphere_t.h"

extern "C" {
extern LinkedListNode_t* g_PedList_00758838;
extern LinkedListNode_t* g_PedListCursor_00758840;  // next node of the walk in progress
extern CPlayer* g_Player_00789490;
extern BloodSplatConfig_t* g_BloodSplatConfig_0076DFBC;
extern CPed* g_PlayerMeleeVictim_0076E5DC;  // first ped of the player's last melee hit, null after a miss

// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00494630 eax(ecx,s0)
ColLine_t* CopyStruct48_00494630(ColLine_t* self, const ColLine_t* other);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004A17C0 eax(ecx,s0)
CSphere_t* CSphere_t_operatorAssign_004A17C0(CSphere_t* self, CSphere_t* other);

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);

// @abi 0x005FE480 eax(ecx,s0)
Vec4* CShot_GetOrigin_005FE480(CShot* self, Vec4* out);
// Shortens *distance and fills *boneId when it hits.
// @abi 0x00421A86 eax(ecx,s0,s1,s2,s3)
int32_t CShot_TestEntityHit_00421A86(CShot* self, CPed* ped, const void* shape, float* distance, int32_t* boneId);
// @abi 0x0042B0B6 al(ecx,s0,s1,s2)
bool CShot_ProcessPedHit_0042B0B6(CShot* self, CPed* ped, int32_t boneId, const void* shape);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x007AEAE0 eax(ecx)
int32_t CWeaponData_t_IsMeleeType_007AEAE0(CWeapon* self);
// @abi 0x005272E0 eax(ecx)
int32_t CWeaponCollectable_GetAmmoCategory_005272E0(CWeaponCollectable* self);
// @abi 0x00484A40 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttack2Hard_00484A40(CPedTorsoAnim_t* self);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x0048BF40 eax(ecx)
void* BloodSplatConfig_t_BloodSplatConfig_t_0048BF40(BloodSplatConfig_t* self);
// @abi 0x007CD9C0 eax()
BloodSplatConfig_t* BloodSplatConfig_t_GetSingleton_007CD9C0();
// @abi 0x00595E70 void(ecx,s0,s1,s2,s3)
void BloodSplatConfig_t_TraceHitOnBody_00595E70(BloodSplatConfig_t* self, CPed* ped, int32_t boneId,
                                                const Vec4* origin, const float* direction);
}

namespace {

enum : uint32_t {
    CLASS_PLAYER = 0x20F,
    PED_FLAG_10 = 0x10,       // the player's side (?): its shots hit the peds without this flag
    PED_FLAG308_1 = 1,
    PED_FLAG308_20 = 0x20,    // its shots hit every ped in the list
};

enum { SHAPE_LINE = 0, SHAPE_SPHERE = 1 };
enum { SHOT_CLASS_3 = 3 };    // always tested with a sphere
enum { WEAPON_CLASS_0 = 0, WEAPON_CLASS_1 = 1, WEAPON_CLASS_AMMO = 3 };

const int32_t MAX_HITS = 4;
const float MAX_DISTANCE = 10000.0f;
const float EPSILON = 1e-5f;

struct PedHit {
    CPed* ped;
    int32_t boneId;
    float distance;
};

// The next ped of the walk whose cursor is g_PedListCursor, null at the end.
CPed* NextPed()
{
    LinkedListNode_t* node = g_PedListCursor_00758840;
    if (!node) {
        return nullptr;
    }
    CPed* ped = (CPed*)node->data;
    g_PedListCursor_00758840 = node->next;
    return ped;
}

CPed* FirstPed()
{
    g_PedListCursor_00758840 = g_PedList_00758838;
    return NextPed();
}

const Matrix& PedMatrix(const CPed* ped)
{
    return ((Clump_t*)ped->clump)->rootFrame->local;
}

// How squarely the shooter faces the ped: 1 is straight ahead (height ignored).
float FacingDot(const CPed* shooter, const CPed* ped)
{
    Vec4 delta = {};
    Vec3_Sub_0060D830(&delta, PedMatrix(ped).m[3], PedMatrix(shooter).m[3]);
    Vec4 direction = { delta.x, 0.0f, delta.z, delta.w };
    // written so that a NaN is normalised too, as in the original
    if (!(fabs(direction.x) <= EPSILON) || !(fabs(direction.z) <= EPSILON)) {
        Vec3_Scale_0060D860(&direction, &direction, (float)(1.0 / Vec3_Length_0060DA40(&direction)));
    }
    return Vec3_Dot_0060D8E0(&direction, PedMatrix(shooter).m[2]);
}

// Puts a hit at the index and moves the later ones down; the last one drops out.
void InsertHit(PedHit* hits, int32_t index, const PedHit& hit)
{
    for (int32_t i = MAX_HITS - 1; i > index; i--) {
        hits[i] = hits[i - 1];
    }
    hits[index] = hit;
}

// Sorts a hit into the list: by distance for an ammo weapon, by how squarely the shooter faces
// the ped for weapon classes 0 and 1, where the player's target also goes before the ped it is compared with.
// For other weapon classes the hit just takes the first free place.
void AddHit(CShot* self, PedHit* hits, const PedHit& hit)
{
    for (int32_t i = 0; i < MAX_HITS; i++) {
        CPed* other = hits[i].ped;
        if (!other) {
            hits[i] = hit;
            return;
        }
        if (CWeapon_GetClass_00603490(self->weapon) == WEAPON_CLASS_AMMO) {
            if (hits[i].distance > hit.distance) {
                InsertHit(hits, i, hit);
                return;
            }
            continue;
        }
        CWeapon* weapon = self->weapon;
        if (CWeapon_GetClass_00603490(weapon) != WEAPON_CLASS_0 && CWeapon_GetClass_00603490(weapon) != WEAPON_CLASS_1) {
            continue;
        }
        const CPed* shooter = (const CPed*)self->weapon->ped;
        float otherDot = FacingDot(shooter, other);
        float dot = FacingDot(shooter, hit.ped);
        const CPed* target = nullptr;
        if (shooter->classFlags == CLASS_PLAYER) {
            target = ((const CPlayer*)shooter)->target;
        }
        if (otherDot < dot || hit.ped == target) {
            InsertHit(hits, i, hit);
            return;
        }
    }
}

// BloodSplatConfig_t_GetSingleton_007CD9C0, which the original inlined in one of its two uses here.
BloodSplatConfig_t* GetBloodSplatConfig()
{
    if (!g_BloodSplatConfig_0076DFBC) {
        void* memory = Mem_Alloc_00580ED0(sizeof(BloodSplatConfig_t));
        g_BloodSplatConfig_0076DFBC = memory
            ? (BloodSplatConfig_t*)BloodSplatConfig_t_BloodSplatConfig_t_0048BF40((BloodSplatConfig_t*)memory)
            : nullptr;
    }
    return g_BloodSplatConfig_0076DFBC;
}

// Only bullets (a line shot from an ammo weapon) leave a blood mark on the body.
bool LeavesBloodMark(const CShot* self)
{
    return self->weapon && CWeapon_GetClass_00603490(self->weapon) == WEAPON_CLASS_AMMO &&
           self->typeData->testShape == SHAPE_LINE;
}

bool InRange(int32_t value, int32_t first, int32_t end)
{
    return value >= first && value < end;
}

// Whether the melee attack being played hits every ped in its way instead of only the first.
bool AttackHitsSeveral(CWeapon* weapon, const CPedBodyAnim_t* bodyAnim, CPedTorsoAnim_t* torsoAnim)
{
    int32_t ammoCategory = CWeaponCollectable_GetAmmoCategory_005272E0((CWeaponCollectable*)weapon->collectable);
    int32_t state = bodyAnim->currentState;
    int32_t anim = bodyAnim->animIds[state];
    bool attackState = state == 0x1D || state == 0x1E;

    if (ammoCategory == 2 && ((attackState && InRange(anim, 0x4B4, 0x4B9)) || anim == 0x4C8)) {
        return true;
    }
    if ((attackState && InRange(anim, 0x4C9, 0x4CE)) || anim == 0x4DD ||
        (attackState && InRange(anim, 0x4A6, 0x4AB)) || (attackState && InRange(anim, 0x4BE, 0x4C3))) {
        return true;
    }
    int32_t torsoState = torsoAnim->m_state;
    if ((torsoState == 7 && torsoAnim->stateAnim[7] < 0x87) || (torsoState == 8 && torsoAnim->stateAnim[8] < 0x9C) ||
        (torsoState == 6 && torsoAnim->stateAnim[6] >= 0x6F)) {
        return true;
    }
    return CPedTorsoAnim_t_IsMeleeAttack2Hard_00484A40(torsoAnim) != 0;
}

}  // namespace

// Finds the peds the shot hits within the range and deals the hits out. *hitCount gets the number
// of peds hit, *distance goes in as the furthest distance and comes out as that of the last hit.
// Shots of the player's side look for hunters; all others look for the player, then the player's friends.
// Returns 1 if anyone was hit.
// @fn 0x00602050 eax(ecx,s0,s1,s2)
extern "C" int32_t CShot_FindEntitiesHit_00602050(CShot* self, int32_t* hitCount, float range, float* distance)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    CSphere_t sphere = {};
    Vec4 origin;
    CShot_GetOrigin_005FE480(self, &origin);

    if (*distance > MAX_DISTANCE) {
        *distance = MAX_DISTANCE;
    }

    const void* shape = nullptr;  // left unset by the original for a testShape other than 0 and 1
    if (self->typeData->testShape == SHAPE_SPHERE || self->typeData->shotClass == SHOT_CLASS_3) {
        SearchSphere_t area;
        CSphere_t_operatorAssign_004A17C0(
            &sphere, (CSphere_t*)SearchSphere_t_Constructor_0043EA00(&area, &origin, self->typeData->size));
        shape = &sphere;
    } else if (self->typeData->testShape == SHAPE_LINE) {
        Vec4 path = {};
        Vec3_Scale_0060D860(&path, self->direction, range);
        Vec4 end = {};
        Vec3_Add_0060D800(&end, &origin, &path);
        ColLine_t view;
        CopyStruct48_00494630(&line, ColLine_t_ColLine_t_00415CF0(&view, &origin, &end));
        shape = &line;
    }

    *hitCount = 0;
    int32_t anyHit = 0;
    int32_t boneId;
    CPed* shooter = (CPed*)self->weapon->ped;

    // body states 0x31 to 0x36 hit nobody
    if (shooter && InRange(shooter->m_pBodyAnim->currentState, 0x31, 0x37)) {
        return 0;
    }

    if (shooter && (shooter->classFlags == CLASS_PLAYER || (shooter->pedFlags & PED_FLAG_10))) {
        PedHit hits[MAX_HITS];
        for (PedHit& hit : hits) {
            hit.ped = nullptr;
        }
        for (CPed* ped = FirstPed(); ped; ped = NextPed()) {
            if ((ped->flags & 0x11) && !(ped->pedFlags & PED_FLAG_10) && !(ped->flags308 & PED_FLAG308_1) &&
                CShot_TestEntityHit_00421A86(self, ped, shape, distance, &boneId)) {
                AddHit(self, hits, PedHit{ ped, boneId, *distance });
            }
        }

        CWeapon* weapon = self->weapon;
        if (CWeapon_GetClass_00603490(weapon) != WEAPON_CLASS_0 && CWeapon_GetClass_00603490(weapon) != WEAPON_CLASS_1) {
            for (const PedHit& hit : hits) {
                if (!hit.ped) {
                    continue;
                }
                if (LeavesBloodMark(self)) {
                    BloodSplatConfig_t_TraceHitOnBody_00595E70(GetBloodSplatConfig(), hit.ped, hit.boneId, &origin,
                                                               self->direction);
                }
                if (CShot_ProcessPedHit_0042B0B6(self, hit.ped, hit.boneId, shape)) {
                    *hitCount += 1;
                    *distance = hit.distance;
                    anyHit = 1;
                    if (CWeapon_GetClass_00603490(self->weapon) == WEAPON_CLASS_AMMO &&
                        *hitCount >= self->typeData->bodiesHit) {
                        return anyHit;
                    }
                }
            }
            return anyHit;
        }

        shooter = (CPed*)self->weapon->ped;
        const CPedBodyAnim_t* bodyAnim = shooter->m_pBodyAnim;
        if (AttackHitsSeveral(self->weapon, bodyAnim, shooter->m_pTorsoAnim)) {
            for (const PedHit& hit : hits) {
                if (!hit.ped) {
                    break;
                }
                if (CShot_ProcessPedHit_0042B0B6(self, hit.ped, hit.boneId, nullptr)) {
                    *hitCount = 1;  // not counted up, however many are hit
                    *distance = hit.distance;
                    anyHit = 1;
                }
            }
        } else if (hits[0].ped && CShot_ProcessPedHit_0042B0B6(self, hits[0].ped, hits[0].boneId, nullptr)) {
            *hitCount = 1;
            *distance = hits[0].distance;
            anyHit = 1;
        }
        g_PlayerMeleeVictim_0076E5DC = anyHit && bodyAnim->m_pPed == g_Player_00789490 ? hits[0].ped : nullptr;
        return anyHit;
    }

    if (CShot_TestEntityHit_00421A86(self, g_Player_00789490, shape, distance, &boneId)) {
        if (LeavesBloodMark(self)) {
            BloodSplatConfig_t_TraceHitOnBody_00595E70(BloodSplatConfig_t_GetSingleton_007CD9C0(), g_Player_00789490,
                                                       boneId, &origin, self->direction);
        }
        if (CShot_ProcessPedHit_0042B0B6(self, g_Player_00789490, boneId, shape)) {
            *hitCount = 1;
            if (CWeaponData_t_IsMeleeType_007AEAE0(self->weapon)) {
                return 1;
            }
            anyHit = 1;
        }
    }

    for (CPed* ped = FirstPed(); ped; ped = NextPed()) {
        shooter = (CPed*)self->weapon->ped;
        bool hitsEveryone = shooter && (shooter->flags308 & PED_FLAG308_20);
        if (!(ped->pedFlags & PED_FLAG_10) && !(ped->flags308 & PED_FLAG308_1) && !hitsEveryone) {
            continue;
        }
        if (hitsEveryone && ped == shooter) {
            continue;
        }
        if (CShot_TestEntityHit_00421A86(self, ped, shape, distance, &boneId) &&
            CShot_ProcessPedHit_0042B0B6(self, ped, boneId, nullptr)) {
            *hitCount += 1;
            anyHit = 1;
        }
    }
    return anyHit;
}
