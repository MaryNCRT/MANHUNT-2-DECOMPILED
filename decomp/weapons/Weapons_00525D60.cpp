// Weapon items: the name of the settings record for each type of collectable, and the empty
// cartridge a gun throws out after a shot.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CParticleEffect.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"

// First argument block of the CDebris_t constructor, which copies its two words to +30.
struct DebrisSource {
    bool isWeapon;
    bool ownerIsPlayer;
    bool flag2;
    uint8_t unk_3;
    int32_t soundEntityId;
};
MH2_SIZE(DebrisSource, 8);

struct BoundingSphere {
    Vec4 centre;
    float radius;
};
MH2_SIZE(BoundingSphere, 0x14);

extern "C" {
// @abi 0x00515260 al(s0)
bool IsCrawlingAfterDive_00515260(CPed* ped);
// @abi 0x00515A00 eax(s0,s1)
Vec4* GetCrawlProbe_00515A00(Vec4* out, CPed* ped);
// @abi 0x00526B20 eax(ecx)
int32_t CCollectable_IsShotgun_00526B20(CCollectable* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);

// @abi 0x00580ED0 eax(s0)
word_t Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x005ED660 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b)
CDebris_t* CDebris_t_CDebris_t_005ED660(CDebris_t* self, int32_t type, const DebrisSource* source, Clump_t* clump,
    const Vec4* position, const Matrix* matrix, const Vec4* velocity, const Vec4* spin, float radius, float a8, float a9,
    float restTime, float renderDelay, void* a12, bool visible);
// @abi 0x005ECCB0 void(ecx)
void CDebris_t_Destructor_005ECCB0(CDebris_t* self);
// @abi 0x005F4140 eax(s0)
int32_t CEffectManager_t_AddDebris_005F4140(CDebris_t* debris);
// @abi 0x005F3870 eax(s0)
CSpecialEffect* CEffectManager_t_CreateFromTemplate_005F3870(CSpecialEffect* effectTemplate);
// @abi 0x005EA620 void(ecx)
void CParticleEffect_Restart_005EA620(CParticleEffect* self);
// @abi 0x005B7730 eax(s0)
int32_t TestSphereFrustumPlanes_005B7730(const BoundingSphere* sphere);
}

// CEntity::classFlags: every class has the bits of its bases
enum : uint32_t { CLASS_PLAYER = 0x20F, CLASS_WEAPON = 0x3001 };
enum { PED_STATE_CRAWL = 5 };
enum { DEBRIS_SHELL = 0, DEBRIS_SHOTGUN_SHELL = 1 };

// Settings record of each collectable type, starting with type 1.
static const char* const kRecordNames[] = {
    "Tripwire_(CT)",  // 01
    "Gasoline_(CT)",  // 02
    "Water_Bottle_(CT)",  // 03
    "Lighter_(CT)",  // 04
    "Cash_(CT)",  // 05
    "Torch_(CT)",  // 06
    "N_Vision_(CT)",  // 07
    "Painkillers_(CT)",  // 08
    "G_First_Aid_(CT)",  // 09
    "Y_First_Aid_(CT)",  // 0A
    "Speed_Boost_(CT)",  // 0B
    "Strength_Boost_(CT)",  // 0C
    "Shooting_Boost_(CT)",  // 0D
    "Reflexes_Boost_(CT)",  // 0E
    "Health_Boost_(CT)",  // 0F
    "fists",  // 10
    "K_Dust_(CT)",  // 11
    "Hunt_Knife_(CT)",  // 12
    "Shard_(CT)",  // 13
    "Broken_Bottle_(CT)",  // 14
    "Jury_Blades_(CT)",  // 15
    "Bottle_(CT)",  // 16
    "Pipe_(CT)",  // 17
    "Cleaver_(CT)",  // 18
    "Wooden_Bar_(CT)",  // 19
    "Crowbar_(CT)",  // 1A
    "Sickle_(CT)",  // 1B
    "NightStick_(CT)",  // 1C
    "Cane_(CT)",  // 1D
    "Axe_(CT)",  // 1E
    "IcePick_(CT)",  // 1F
    "Machete_(CT)",  // 20
    "Small_Bat_(CT)",  // 21
    "Pliers_(CT)",  // 22
    "M_B_Bat_(CT)",  // 23
    "W_B_Bat_(CT)",  // 24
    "Fire_Axe_(CT)",  // 25
    "Hockey_Stick_(CT)",  // 26
    "W_B_Bat_Nails_(CT)",  // 27
    "6Shooter_(CT)",  // 28
    "Glock_(CT)",  // 29
    nullptr,  // 2A
    "Glock_Torch_(CT)",  // 2B
    "Uzi_(CT)",  // 2C
    "Uzi_Torch_(CT)",  // 2D
    "Shotgun_(CT)",  // 2E
    "Shotgun_Torch_(CT)",  // 2F
    "Desert_Eagle_(CT)",  // 30
    "C_Commando_(CT)",  // 31
    "Sniper_Rifle_(CT)",  // 32
    "Tranq_Rifle_(CT)",  // 33
    "SawnOff_Shotgun_(CT)",  // 34
    "Grenade_(CT)",  // 35
    "Molotov_(CT)",  // 36
    "Exp_Molotov_(CT)",  // 37
    "Tear_Gas_(CT)",  // 38
    "F_Grenade_(CT)",  // 39
    "Half_Brick_(CT)",  // 3A
    "Firecrackers_(CT)",  // 3B
    "Bag_(CT)",  // 3C
    "Rag_(CT)",  // 3D
    "Chlorine_(CT)",  // 3E
    "Meths_(CT)",  // 3F
    "HCC_(CT)",  // 40
    "D_Beer_Guy_(CT)",  // 41
    "D_Merc_Leader_(CT)",  // 42
    "D_Smiley_(CT)",  // 43
    "D_Huntlord_(CT)",  // 44
    "E_L_Sight_(CT)",  // 45
    "S_Silencer_(CT)",  // 46
    "Radio_(CT)",  // 47
    "Bar_Key_(CT)",  // 48
    "Syard_Comb_(CT)",  // 49
    "Camera_(CT)",  // 4A
    "Body_P1_(CT)",  // 4B
    "Body_P2_(CT)",  // 4C
    "Prec_Key_(CT)",  // 4D
    "Prec_Card_(CT)",  // 4E
    "Prec_Docs_(CT)",  // 4F
    "Pharm_Hand_(CT)",  // 50
    "Est_G_Key_(CT)",  // 51
    "Est_A_Key_(CT)",  // 52
    "Doll_(CT)",  // 53
    "Antidote_(CT)",  // 54
    "key",  // 55
    "swipe card",  // 56
    nullptr,  // 57
    nullptr,  // 58
    nullptr,  // 59
    "Chainsaw_(CT)",  // 5A
    "Nail_Gun_(CT)",  // 5B
    "Wire_(CT)",  // 5C
    "Can_(CT)",  // 5D
    "Wooden_Spike_(CT)",  // 5E
    "Sniper_Rifle_Silenced_(CT)",  // 5F
    "Shard_Piggsy_(CT)",  // 60
    "Wire_Piggsy_(CT)",  // 61
    "Wooden_Spike_Piggsy_(CT)",  // 62
    "Hammer_(CT)",  // 63
    "CJ_DOLL1_(CT)",  // 64
    "CJ_DOLL2_(CT)",  // 65
    "CJ_DOLL3_(CT)",  // 66
    "Severed_Head_(CT)",  // 67
    nullptr,  // 68
    nullptr,  // 69
    nullptr,  // 6A
    nullptr,  // 6B
    nullptr,  // 6C
    nullptr,  // 6D
    "Chainsaw_Player_(CT)",  // 6E
    "CJ_DVTAPE_(CT)",  // 6F
    "CJ_HANDYCAM_(CT)",  // 70
    "Syringe_(CT)",  // 71
    "Shovel_(CT)",  // 72
    "SledgeHammer_(CT)",  // 73
    "Stunprod_(CT)",  // 74
    "Pen_(CT)",  // 75
    "AcidBottle_(CT)",  // 76
    "1HFirearm_(CT)",  // 77
    "2HFirearm_(CT)",  // 78
    "CUT_THROAT_RAZOR_(CT)",  // 79
    "Blowtorch_(CT)",  // 7A
    "Mace_(CT)",  // 7B
    "Hedge_Trimmer_(CT)",  // 7C
    "MetalHook_(CT)",  // 7D
    "Circular_Saw_(CT)",  // 7E
    "FlareGun_(CT)",  // 7F
    nullptr,  // 80
    "Noose_(CT)",  // 81
    "Camera_(CT)",  // 82
    "Crossbow_(CT)",  // 83
    nullptr,  // 84
    nullptr,  // 85
    "newspaper(CT)",  // 86
    "milkbottle(CT)",  // 87
    "dildo(CT)",  // 88
    "katana(CT)",  // 89
    "hacksaw(CT)",  // 8A
    "GolfBall_(CT)",  // 8B
    "Cash_Bundle(CT)",  // 8C
    "Porn_(CT)",  // 8D
    "Matchbook_(CT)",  // 8E
};
MH2_SIZE(kRecordNames, 0x8E * sizeof(const char*));

// Writes the name of the settings record for a collectable type, or a complaint if it has none.
// @fn 0x00525D60 void(s0,s1)
extern "C" void Collectable_RecordNameFromType_00525D60(int32_t type, char* name)
{
    const uint32_t index = (uint32_t)type - 1;
    if (index < 0x8E && kRecordNames[index]) {
        sprintf(name, kRecordNames[index]);
    } else {
        sprintf(name, "Don't recognise type:%d", type);
    }
}

// The world matrix of the weapon's model, brought up to date first if something above it moved.
static const Matrix* UpdatedWorldMatrix(const CWeaponCollectable* self)
{
    Frame_t* frame = ((Clump_t*)self->clump)->rootFrame;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &frame->world;
}

// A random offset for one component of the ejection direction: half as wide where the direction
// itself is zero.
static float RandomSpread(float component, float spread, float halfSpread)
{
    const float range = component == 0.0f ? halfSpread : spread;
    return RandomFloatInRange_0057DC70(-range, range);
}

static bool IsAlmostZero(const Vec4& v)
{
    const float epsilon = 1e-05f;
    return (float)fabs(v.x) <= epsilon && (float)fabs(v.y) <= epsilon && (float)fabs(v.z) <= epsilon;
}

// Throws out one empty cartridge from the given eject position, in a slightly random direction,
// and starts the weapon's shell smoke effect there if it has one and the place is in view.
// @fn 0x00529510 void(ecx,s0)
extern "C" void CWeaponCollectable_EjectShell_00529510(CWeaponCollectable* self, int32_t index)
{
    if (!self->shellClump) {
        return;
    }
    CPed* owner = (CPed*)self->owner;
    const CWeaponCollectableTypeData* type = (const CWeaponCollectableTypeData*)self->typeData;
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};

    if (owner->pedState == PED_STATE_CRAWL || IsCrawlingAfterDive_00515260(owner)) {
        Vec4 probe;
        position = *GetCrawlProbe_00515A00(&probe, owner);
    } else {
        const Matrix* matrix = UpdatedWorldMatrix(self);
        Vec3_RotateBy_00580390(&position, (const Vec4*)type->shellEjectPositions + index, matrix);
        matrix = UpdatedWorldMatrix(self);
        Vec3_Add_0060D800(&position, &position, (const Vec4*)matrix->m[3]);
    }

    // Disturb the direction of the configured velocity, but keep its speed.
    const Vec4* shellVelocity = (const Vec4*)&type->shellVelocity;
    const float speed = Vec3_Length_0060DA40(shellVelocity);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&direction, shellVelocity, (float)(1.0 / speed));

    const float spread = type->shellVelRand;
    const float halfSpread = (float)(spread * 0.5);
    Vec4 offset;
    offset.x = RandomSpread(direction.x, spread, halfSpread);
    offset.y = RandomSpread(direction.y, spread, halfSpread);
    offset.z = RandomSpread(direction.z, spread, halfSpread);
    offset.w = 0.0f;
    Vec3_Add_0060D800(&direction, &direction, &offset);
    if (Vec3_Length_0060DA40(&direction) > 1.0f && !IsAlmostZero(direction)) {
        const float length = Vec3_Length_0060DA40(&direction);
        Vec3_Scale_0060D860(&direction, &direction, (float)(1.0 / length));
    }
    Vec3_Scale_0060D860(&direction, &direction, speed);

    Vec3_RotateBy_00580390(&velocity, &direction, UpdatedWorldMatrix(self));
    const CPointMassPhysics* physics = (const CPointMassPhysics*)owner->physics;
    Vec3_Add_0060D800(&velocity, &velocity, (const Vec4*)&physics->velocity);

    float renderDelay = 0.0f;
    if (type->shellRandDelay > 0.0f) {
        renderDelay = RandomFloatInRange_0057DC70(0.0f, type->shellRandDelay);
    }

    DebrisSource source = {};
    source.isWeapon = (self->classFlags & CLASS_WEAPON) == CLASS_WEAPON;
    const CEntity* user = (const CEntity*)((CWeapon*)self->primaryShot)->ped;
    source.ownerIsPlayer = (user->classFlags & CLASS_PLAYER) == CLASS_PLAYER;
    source.flag2 = false;
    source.soundEntityId = self->soundEntityId;

    const int32_t debrisType = CCollectable_IsShotgun_00526B20(self) ? DEBRIS_SHOTGUN_SHELL : DEBRIS_SHELL;
    CDebris_t* shell = (CDebris_t*)Mem_Alloc_00580ED0(0xEC);
    if (shell) {
        const Matrix* matrix = UpdatedWorldMatrix(self);
        shell = CDebris_t_CDebris_t_005ED660(shell, debrisType, &source, (Clump_t*)self->shellClump, &position, matrix,
            &velocity, (const Vec4*)&type->shellSpin, type->shellRadius, 0.25f, 3.0f, 0.0f, renderDelay, nullptr, true);
    }
    if (!CEffectManager_t_AddDebris_005F4140(shell) && shell) {
        CDebris_t_Destructor_005ECCB0(shell);
        Mem_Free_00580EF0(shell);
    }

    // CAmmoWeaponTypeData::smokeShellFxId, which holds an effect template and not a number.
    CWeaponTypeData* weaponType = ((CWeapon*)self->primaryShot)->typeData;
    CSpecialEffect* smokeTemplate = AT(CSpecialEffect*, weaponType, 0xC8);
    if (!smokeTemplate) {
        return;
    }
    const BoundingSphere sphere = {position, 0.0f};
    if (!TestSphereFrustumPlanes_005B7730(&sphere)) {
        return;
    }
    CParticleEffect* effect = (CParticleEffect*)CEffectManager_t_CreateFromTemplate_005F3870(smokeTemplate);
    *(Vec4*)effect->position = position;
    Vec3Normalise_0041A840(&velocity);
    *(Vec4*)effect->direction = velocity;
    CallThis<void>(VFUNC(effect, 0x10), effect);
    CParticleEffect_Restart_005EA620(effect);
}
