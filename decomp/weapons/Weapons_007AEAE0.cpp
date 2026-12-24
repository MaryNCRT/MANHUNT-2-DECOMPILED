// Weapon, shot and weapon-collectable type data (constructors, destructors, ini parsing), the
// tables that turn attack animations into damage reactions, and the CCollectable basics:
// type tests, holding, animation, fading out and rendering.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/AttackAnimMap_t.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAreaShotTypeData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CMeleeWeaponTypeData.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CProjectileShotTypeData.h"
#include "mh2/classes/CShotTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/CWeaponTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/String_t.h"

// One entry of the attack animation map: which kind of attack an animation is.
struct AttackAnimEntry {
    int32_t attackType;
    int32_t animId;
};
MH2_SIZE(AttackAnimEntry, 8);

// The same pair as the static table stores it, the other way round.
struct AttackAnimTableRow {
    int32_t animId;
    int32_t attackType;
};
MH2_SIZE(AttackAnimTableRow, 8);

// The animations of one kind of fall.
struct FallAnims {
    int32_t anims[5];
};
MH2_SIZE(FallAnims, 0x14);

extern "C" {
extern uint8_t vt_CWeaponTypeData_0065C3F0[];
extern uint8_t vt_CAmmoWeaponTypeData_0065D13C[];
extern uint8_t vt_CShotTypeData_0065D3B4[];
extern uint8_t vt_CMeleeWeaponTypeData_0065E6F0[];

extern CIniFileHandler g_IniFileHandler_006ECD10;
extern float g_FrameTime_006ECE68;
extern AttackAnimTableRow g_AttackAnimTable_00699930[35];
extern int32_t g_LastFallVariant_00699A50;
extern int32_t g_DamageReactions_00699A58[];  // rows of three, in blocks
extern FallAnims g_GunFallAnims_00699C08[];

word_t CWeapon_GetClass_00603490(CWeapon* self);
void* String_t_String_t_005FDA60(void* self);
void String_t_Dtor_005FDB40(void* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void Mem_Free_00580EF0(void* memory);
void CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
void CShotTypeData_Destructor_004F12F0(CShotTypeData* self);
bool CShotTypeData_ParseField_004F1370(CShotTypeData* self, String_t* key);
void CUseableTypeData_InitParse_004EF750(CUseableTypeData* self);
void CAmmoWeaponTypeData_Destructor_004F0B50(CAmmoWeaponTypeData* self);
void CWeaponCollectableTypeData_Dtor_004F5A40(CWeaponCollectableTypeData* self);
void _invalid_parameter_noinfo_00618954();
void VectorPushBack8_007D21D0(void* vector, const void* item);
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
void CPedTorsoAnim_t_StartDrop_00492920(CPedTorsoAnim_t* self);
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t a1);
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
void CAnimBlendClumpData_t_UpdateAnims_004AC860(void* self, Hierarchy_t* hierarchy, float timeStep, int32_t a3);
void CEntity_OnRemoved_004E4A00(CEntity* self);
word_t COddEntity_Update_004ED2B0(COddEntity* self);
void COddEntity_RenderWithJitter_004ED2D0(COddEntity* self);
void CEntity_Render_004E5D90(CEntity* self);
Atomic_t* Clump_t_GetFirstAtomic_005BBFE0(void* clump);
Material_t* MaterialList_t_GetMaterial_005C2E30(void* self, uint32_t index);
void* CEntity_LeaveSector_004E7940(CEntity* self, int32_t a1);
void CEntity_SetSector_004E2260(CEntity* self, void* sector);
}

// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x0053B260 void(ecx,s0)
// @abi 0x004F1370 al(ecx,s0)
// @abi 0x004EF750 void(ecx)
// @abi 0x004F5A40 void(ecx)
// @abi 0x00618954 void()
// @abi 0x007D21D0 void(ecx,s0)
// @abi 0x0057DBB0 eax(s0,s1)
// @abi 0x00492920 void(ecx)
// @abi 0x004930C0 void(ecx,s0)
// @abi 0x00503280 void(ecx,s0)
// @abi 0x004AC860 void(ecx,s0,s1,s2)
// @abi 0x004E4A00 void(ecx)
// @abi 0x004ED2D0 void(ecx)
// @abi 0x004E5D90 void(ecx)
// @abi 0x005BBFE0 eax(ecx)
// @abi 0x005C2E30 eax(ecx,s0)
// @abi 0x004E7940 eax(ecx,s0)
// @abi 0x004E2260 void(ecx,s0)

// ---------------------------------------------------------------------------------------------
// Weapons and their type data

// Whether the weapon's class is 0 or 1, the two melee classes.
// @fn 0x007AEAE0 eax(ecx)
extern "C" int32_t CWeaponData_t_IsMeleeType_007AEAE0(CWeapon* self)
{
    if (CWeapon_GetClass_00603490(self) == 0 || CWeapon_GetClass_00603490(self) == 1) {
        return 1;
    }
    return 0;
}

// The body animation that is playing: the current one, else the first of the four blended
// ones, else the previous one.
// @fn 0x004179DD eax(ecx)
extern "C" void* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self)
{
    if (self->m_pCurAnim != nullptr) {
        return self->m_pCurAnim;
    }
    for (int i = 0; i < 4; i++) {
        if (self->m_pBlendAnims[i] != nullptr) {
            return self->m_pBlendAnims[i];
        }
    }
    return self->m_pPrevAnim;
}

// @fn 0x004A6310 eax(ecx)
extern "C" int32_t CAmmoWeapon_IsOutOfAmmo_004A6310(CAmmoWeapon* self)
{
    return self->reserveAmmo == 0 && self->clipAmmo == 0 ? 1 : 0;
}

// @fn 0x004F0A50 eax(ecx)
extern "C" CAmmoWeaponTypeData* CAmmoWeaponTypeData_Constructor_004F0A50(CAmmoWeaponTypeData* self)
{
    self->vtable = (void**)vt_CWeaponTypeData_0065C3F0;
    String_t_String_t_005FDA60(&self->name);
    String_t_String_t_005FDA60(&self->shotType1);
    String_t_String_t_005FDA60(&self->shotType2);
    String_t_String_t_005FDA60(&self->modelSpecialWeaponAnim);

    self->vtable = (void**)vt_CAmmoWeaponTypeData_0065D13C;
    String_t_String_t_005FDA60(&self->modelReloadAnim);
    String_t_String_t_005FDA60(&self->modelReloadCockAnim);
    String_t_String_t_005FDA60(&self->modelReloadZoomcockAnim);
    String_t_String_t_005FDA60(&self->modelReloadEmptyAnim);
    String_t_String_t_005FDA60(&self->modelFireEmptyAnim);

    self->lockonTargetRanges[0] = 0.0f;
    self->lockonTargetRanges[1] = 0.0f;
    self->shellReloadTime1 = 0.0f;
    self->maxShots = 1;
    self->shellReloadTime2 = 0.0f;
    self->recoilDist[0] = 0.0f;
    self->recoilDist[1] = 0.0f;
    self->recoilTime = 0.0f;
    self->droppedAmmo = 0;
    self->recoilVertAccumulator = 0.0f;
    self->maxRecoilVertDist = 1.0f;
    self->recoilReturnAccuracy = 1.0f;
    self->shotSpread = 0.0f;
    self->fireCycleTime = 0.0f;

    String_t_String_t_005FDA60(&self->smokeShellFx);
    self->reloadLoop = 0;
    self->reloadLoop_AC[0] = 0.0f;
    self->reloadLoop_AC[1] = 0.0f;
    self->numHeadShots = 1;
    self->torsoDamageMultiplier = 1.0f;
    self->smokeShellFxId = 0;
    self->armDamageMultiplier = 1.0f;
    self->legDamageMultiplier = 1.0f;
    self->maxPlayerShotgunDamage = 100.0f;
    return self;
}

// Leaves size, damage, playerDamage and damageClass unset, as the original does.
// @fn 0x004F1220 eax(ecx)
extern "C" CShotTypeData* CShotTypeData_Constructor_004F1220(CShotTypeData* self)
{
    self->vtable = (void**)vt_CShotTypeData_0065D3B4;
    String_t_String_t_005FDA60(&self->name);

    self->sideDamage = 0.0f;
    self->bodiesHit = 1;
    self->backDamage = 0.0f;
    self->aliveTime = 0.0f;
    self->shotForce = 0.0f;
    self->tranqTime = 0.0f;
    self->knockdownProbability = 0.0f;
    self->luckyHitDamage0 = 0.0f;
    self->luckyHitProbability0 = 0.0f;
    self->luckyHitDamage1 = 0.0f;
    self->luckyHitProbability1 = 0.0f;
    self->luckyHitDamage2 = 0.0f;
    self->luckyHitProbability2 = 0.0f;
    self->decalType = 0;

    String_t_String_t_005FDA60(&self->hardBspHitFx);
    String_t_String_t_005FDA60(&self->softBspHitFx);
    String_t_String_t_005FDA60(&self->characterHitFx);
    String_t_String_t_005FDA60(&self->playerHitFx);
    String_t_String_t_005FDA60(&self->smokeBspHitFx);
    String_t_String_t_005FDA60((&AT(uint8_t, self, 0x88)));
    String_t_String_t_005FDA60(&self->streakFx);
    String_t_String_t_005FDA60(&self->flashFx);

    self->hardBspHitFxId = 0;
    self->softBspHitFxId = 0;
    self->smokeBspHitFxId = 0;
    self->characterHitFxId = 0;
    self->playerHitFxId = 0;
    self->streakFxId = 0;
    self->flashFxId = 0;
    self->knockdownHit[0] = 0;
    self->knockdownHit[1] = 0;
    self->knockdownHit[2] = 0;
    return self;
}

// @fn 0x004F1350 eax(ecx,s0:b)
extern "C" CShotTypeData* CShotTypeData_DeletingDtor_004F1350(CShotTypeData* self, uint8_t flags)
{
    CShotTypeData_Destructor_004F12F0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Reads one ini field of a projectile shot; returns false when no class knows the key.
// @fn 0x004F1F80 al(ecx,s0)
extern "C" bool CProjectileShotTypeData_ParseField_004F1F80(CProjectileShotTypeData* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "LINEAR_VELOCITY")) {
        Vec3* v = &self->linearVelocity;
        CIniFileHandler_ReadVec3_0053B490(&g_IniFileHandler_006ECD10, &v->x, &v->y, &v->z);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "ANGULAR_VELOCITY")) {
        Vec3* v = &self->angularVelocity;
        CIniFileHandler_ReadVec3_0053B490(&g_IniFileHandler_006ECD10, &v->x, &v->y, &v->z);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "PROJECTILE")) {
        CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &self->projectile);
        return true;
    }
    return CShotTypeData_ParseField_004F1370(self, key);
}

// Reads one ini field of an area (explosion) shot; returns false when no class knows the key.
// @fn 0x004F2030 al(ecx,s0)
extern "C" bool CAreaShotTypeData_ParseField_004F2030(CAreaShotTypeData* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "INIT_RADIUS")) {
        CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, &self->initRadius);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "FINAL_RADIUS")) {
        CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, &self->finalRadius);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXPANSION_TIME")) {
        CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, &self->expansionTime);
        return true;
    }
    return CShotTypeData_ParseField_004F1370(self, key);
}

// Gets the type data ready for a new parse: drops the shell positions and resets the counters.
// @fn 0x004F4440 void(ecx)
extern "C" void CWeaponCollectableTypeData_InitParse_004F4440(CWeaponCollectableTypeData* self)
{
    CUseableTypeData_InitParse_004EF750(self);
    if (self->shellEjectPositions != nullptr) {
        // new[] keeps the element count in the word before the array
        Mem_Free_00580EF0((uint8_t*)self->shellEjectPositions - 4);
    }
    self->shellEjectPositions = nullptr;
    AT(int32_t, self, 0x668) = 0;
    self->shellPosCount = 0;
    self->numExecutions = 0;
}

// The float triples have a fourth, unused component that is cleared too.
// @fn 0x004F55A0 eax(ecx)
extern "C" CMeleeWeaponTypeData* CMeleeWeaponTypeData_Ctor_004F55A0(CMeleeWeaponTypeData* self)
{
    self->vtable = (void**)vt_CWeaponTypeData_0065C3F0;
    String_t_String_t_005FDA60(&self->name);
    String_t_String_t_005FDA60(&self->shotType1);
    String_t_String_t_005FDA60(&self->shotType2);
    String_t_String_t_005FDA60(&self->modelSpecialWeaponAnim);

    self->vtable = (void**)vt_CMeleeWeaponTypeData_0065E6F0;
    String_t* attackAnims = (String_t*)&self->weaponAttackQuick1Anim;  // three quick, three hard
    for (int i = 0; i < 6; i++) {
        String_t_String_t_005FDA60(&attackAnims[i]);
    }

    self->combatDelays[0] = 0.0f;
    self->combatDelays[1] = 0.0f;
    self->fireWindowStarts[0] = 0.0f;
    self->fireWindowStarts[1] = 0.0f;
    self->fireWindowLengths[0] = 0.0f;
    self->fireWindowLengths[1] = 0.0f;
    AT(float, self, 0x84) = 0.0f;
    self->comboPauses = Vec3{0.0f, 0.0f, 0.0f};
    AT(float, self, 0x9C) = 0.0f;
    self->blockDamage = Vec3{0.0f, 0.0f, 0.0f};
    AT(float, self, 0xB0) = 0.0f;
    self->grappleDamage = Vec3{0.0f, 0.0f, 0.0f};
    AT(float, self, 0xC0) = 0.0f;
    self->grappleDamagePlayer = Vec3{0.0f, 0.0f, 0.0f};
    AT(float, self, 0xD0) = 0.0f;
    self->grappleDamageTimes = Vec3{0.0f, 0.0f, 0.0f};
    self->grappleFireWindowStarts[0] = 0.0f;
    self->grappleFireWindowStarts[1] = 0.0f;
    self->grappleFireWindowLengths[0] = 0.0f;
    self->grappleFireWindowLengths[1] = 0.0f;
    self->chainPoints[0] = 0.0f;
    self->chainPoints[1] = 0.0f;
    return self;
}

// @fn 0x004F56A0 void(ecx)
extern "C" void CMeleeWeaponTypeData_Dtor_004F56A0(CMeleeWeaponTypeData* self)
{
    String_t* attackAnims = (String_t*)&self->weaponAttackQuick1Anim;
    for (int i = 5; i >= 0; i--) {
        String_t_Dtor_005FDB40(&attackAnims[i]);
    }

    self->vtable = (void**)vt_CWeaponTypeData_0065C3F0;
    String_t_Dtor_005FDB40(&self->modelSpecialWeaponAnim);
    String_t_Dtor_005FDB40(&self->shotType2);
    String_t_Dtor_005FDB40(&self->shotType1);
    String_t_Dtor_005FDB40(&self->name);
}

// @fn 0x004F56F0 eax(ecx,s0:b)
extern "C" CMeleeWeaponTypeData* CMeleeWeaponTypeData_ScalarDeletingDtor_004F56F0(CMeleeWeaponTypeData* self, uint8_t flags)
{
    CMeleeWeaponTypeData_Dtor_004F56A0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x004F5710 eax(ecx,s0:b)
extern "C" CAmmoWeaponTypeData* CAmmoWeaponTypeData_ScalarDeletingDtor_004F5710(CAmmoWeaponTypeData* self, uint8_t flags)
{
    CAmmoWeaponTypeData_Destructor_004F0B50(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x004F60C0 eax(ecx,s0:b)
extern "C" CWeaponCollectableTypeData* CWeaponCollectableTypeData_ScalarDeletingDtor_004F60C0(CWeaponCollectableTypeData* self,
                                                                                              uint8_t flags)
{
    CWeaponCollectableTypeData_Dtor_004F5A40(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---------------------------------------------------------------------------------------------
// Attack animations and the reactions to them

// Adds an animation and its attack type to the map.
// @fn 0x00512410 void(ecx,s0,s1)
extern "C" void AttackAnimMap_t_AddAttackAnim_00512410(AttackAnimMap_t* self, int32_t animId, int32_t attackType)
{
    AttackAnimEntry entry;
    entry.attackType = attackType;
    entry.animId = animId;
    VectorPushBack8_007D21D0(self, &entry);
}

// Fills the map from the static table of 35 attack animations.
// @fn 0x00512330 al(s0)
extern "C" bool RegisterAttackAnims_00512330(AttackAnimMap_t* map)
{
    for (int i = 0; i < 35; i++) {
        const AttackAnimTableRow* row = &g_AttackAnimTable_00699930[i];
        AttackAnimMap_t_AddAttackAnim_00512410(map, row->animId, row->attackType);
    }
    return true;
}

// The attack type of an animation, 4 when it is not in the map. The map is a checked
// std::vector, hence the range checks on every access.
// @fn 0x00512360 eax(ecx,s0)
extern "C" int32_t AttackAnimMap_t_FindAttackType_00512360(AttackAnimMap_t* self, int32_t animId)
{
    AttackAnimEntry*& first = AT(AttackAnimEntry*, self, 1 * sizeof(void*));
    AttackAnimEntry*& last = AT(AttackAnimEntry*, self, 2 * sizeof(void*));

    AttackAnimEntry* it = first;
    if (it > last) {
        _invalid_parameter_noinfo_00618954();
    }
    AttackAnimEntry* end = last;
    if (first > end) {
        _invalid_parameter_noinfo_00618954();
    }

    for (; it != end; it++) {
        if (it >= last) {
            _invalid_parameter_noinfo_00618954();
        }
        if (it->animId == animId) {
            if (it >= last) {
                _invalid_parameter_noinfo_00618954();
            }
            return it->attackType;
        }
        if (it >= last) {
            _invalid_parameter_noinfo_00618954();
        }
    }
    return 4;
}

// Which column of the damage reaction table an attack animation uses (0, 1 or 2; the step of
// the combo (?)), 4 for any other animation.
// @fn 0x005124D0 eax(s0)
extern "C" int32_t GetAttackIndexFromAnim_005124D0(int32_t animId)
{
    switch (animId) {
    case 0x65:
    case 0x6F:
    case 0x79:
    case 0x7A:
    case 0x7B:
    case 0x7C:
    case 0xB2:
        return 0;
    case 0x7D:
    case 0x87:
    case 0x91:
        return 1;
    case 0x92:
    case 0x9C:
    case 0xA6:
        return 2;
    default:
        return 4;
    }
}

// Looks up how strongly a ped reacts to a hit. The table has blocks of two rows, chosen by
// the melee class of the weapon (0 fists .. 4 second blade); any other class uses row 9.
// @fn 0x00512570 eax(s0,s1,s2)
extern "C" int32_t LookupDamageReaction_00512570(int32_t row, int32_t attackIndex, uint32_t meleeClass)
{
    switch (meleeClass) {
    case 0:
        break;
    case 1:
        row += 2;
        break;
    case 2:
        row += 6;
        break;
    case 3:
    case 4:
        row += 4;
        break;
    default:
        row = 9;
        break;
    }
    return g_DamageReactions_00699A58[attackIndex + row * 3];
}

// The next stronger reaction, 3 at most.
// @fn 0x00512620 eax(s0)
extern "C" int32_t NextDamageReaction_00512620(int32_t reaction)
{
    reaction++;
    return reaction < 4 ? reaction : 3;
}

// Sorts health into bands: 0 above 75, 1 above 50, 2 above 17, 3 when alive, 5 when dead.
// @fn 0x00512640 eax(s0)
extern "C" int32_t GetHealthBand_00512640(float health)
{
    if (health > 75.0f) {
        return 0;
    }
    if (health > 50.0f) {
        return 1;
    }
    if (health > 17.0f) {
        return 2;
    }
    return health > 0.0f ? 3 : 5;
}

// Keeps the same fall from playing twice in a row: when the wanted variant is the last one
// used, 1 and 2 become 0, and 0 becomes 1 or 2 at random. Other variants may repeat.
// @fn 0x00512930 eax(s0)
extern "C" int32_t AvoidRepeatedFallVariant_00512930(int32_t variant)
{
    if (variant == g_LastFallVariant_00699A50) {
        if (variant == 1 || variant == 2) {
            variant = 0;
        } else if (variant == 0) {
            variant = RandomIntInRange_0057DBB0(0, 1) != 0 ? 1 : 2;
        }
    }
    g_LastFallVariant_00699A50 = variant;
    return variant;
}

// How far into an attack animation the hit lands, in seconds (the animations run at 30 frames
// per second); FLT_MAX for an animation that is not an attack.
// @fn 0x00512B80 st0(s0)
extern "C" float GetAttackHitTime_00512B80(int32_t animId)
{
    float frame;
    switch (animId) {
    case 0x65:
    case 0x7D:
    case 0x7E:
        frame = 4.0f;
        break;
    case 0x66:
    case 0x67:
        frame = 5.0f;
        break;
    case 0x6F:
    case 0x87:
    case 0x9C:
        frame = 20.0f;
        break;
    case 0x70:
        frame = 17.0f;
        break;
    case 0x71:
        frame = 19.0f;
        break;
    case 0x7F:
    case 0x94:
        frame = 6.0f;
        break;
    case 0x88:
    case 0x9D:
        frame = 14.0f;
        break;
    case 0x89:
        frame = 16.0f;
        break;
    case 0x92:
    case 0x93:
        frame = 3.0f;
        break;
    case 0x9E:
        frame = 15.0f;
        break;
    default:
        return 3.4028234663852886e+38f;
    }
    return (float)(frame / 30.0);
}

// Copies out the animations for falling after a gunshot; returns the struct it filled.
// @fn 0x00512CA0 eax(s0,s1)
extern "C" FallAnims* GetGunFallAnims_00512CA0(FallAnims* out, int32_t variant)
{
    if (variant > 4) {
        variant = 4;
    }
    variant = AvoidRepeatedFallVariant_00512930(variant);
    *out = g_GunFallAnims_00699C08[variant];
    return out;
}

// ---------------------------------------------------------------------------------------------
// CCollectable

// @fn 0x00526960 eax(ecx)
extern "C" int32_t CCollectable_GetType_00526960(CCollectable* self)
{
    return ((CCollectableTypeData*)self->typeData)->collectableType;
}

// @fn 0x00526980 eax(ecx)
extern "C" int32_t CCollectable_IsOneHandedGun_00526980(CCollectable* self)
{
    switch (CCollectable_GetType_00526960(self)) {
    case 0x28:
    case 0x29:
    case 0x2C:
    case 0x2D:
    case 0x30:
    case 0x33:
    case 0x5B:
    case 0x7F:
        return 1;
    default:
        return 0;
    }
}

// @fn 0x00526A10 eax(ecx)
extern "C" int32_t CCollectable_IsTwoHandedGun_00526A10(CCollectable* self)
{
    switch (CCollectable_GetType_00526960(self)) {
    case 0x2E:
    case 0x2F:
    case 0x31:
    case 0x32:
    case 0x34:
    case 0x5F:
    case 0x82:
    case 0x83:
        return 1;
    default:
        return 0;
    }
}

// Sniper rifle, camera, crossbow and type 0x5F: everything that aims through a zoomed view.
// @fn 0x00526AA0 eax(ecx)
extern "C" int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self)
{
    switch (CCollectable_GetType_00526960(self)) {
    case 0x32:
    case 0x5F:
    case 0x82:
    case 0x83:
        return 1;
    default:
        return 0;
    }
}

// @fn 0x00526B20 eax(ecx)
extern "C" int32_t CCollectable_IsShotgun_00526B20(CCollectable* self)
{
    int32_t type = CCollectable_GetType_00526960(self);
    return (type >= 0x2E && type <= 0x2F) || type == 0x34 ? 1 : 0;
}

// @fn 0x00526B40 eax(ecx)
extern "C" int32_t CCollectable_IsAmmo_00526B40(CCollectable* self)
{
    switch (CCollectable_GetType_00526960(self)) {
    case 0x68:
    case 0x69:
    case 0x6A:
    case 0x6B:
    case 0x6C:
    case 0x6D:
    case 0x80:
    case 0x84:
    case 0x85:
        return 1;
    default:
        return 0;
    }
}

// @fn 0x00526B90 eax(ecx)
extern "C" int32_t CCollectable_IsPainkillersOrFirstAid_00526B90(CCollectable* self)
{
    int32_t type = CCollectable_GetType_00526960(self);
    return type == 8 || type == 9 ? 1 : 0;
}

// Collides only with entities whose class has all the bits of 0x60001 (doors); touching
// anything else ends the wake delay.
// @fn 0x00526BB0 eax(ecx,s0,s1)
extern "C" int32_t CCollectable_ShouldCollide_00526BB0(CCollectable* self, word_t /*unused*/, CEntity* other)
{
    if (other != nullptr && (other->classFlags & 0x60001) == 0x60001) {
        return 1;
    }
    self->wakeDelay = 0.0f;
    return 0;
}

// Plays the ped's drop animation; the fists (type 0x10) cannot be put away.
// @fn 0x00526C10 eax(ecx,s0)
extern "C" int32_t CCollectable_OnUnequip_00526C10(CCollectable* self, CPed* ped)
{
    if (CCollectable_GetType_00526960(self) == 0x10) {
        return 0;
    }
    CPedTorsoAnim_t* torsoAnim = (CPedTorsoAnim_t*)ped->m_pTorsoAnim;
    CPedTorsoAnim_t_StartDrop_00492920(torsoAnim);
    CPedTorsoAnim_t_AdvanceState_004930C0(torsoAnim, 0);
    return 1;
}

// Showing an item of type 6 also toggles its owner's combat stance: a running stance timer is
// stopped, one that has run out is started.
// @fn 0x00526C50 eax(ecx,s0:b)
extern "C" int32_t CCollectable_SetVisibleInHand_00526C50(CCollectable* self, uint8_t visible)
{
    self->visibleInHand = visible;
    if (visible == 1 && CCollectable_GetType_00526960(self) == 6) {
        CPed* ped = (CPed*)self->owner;
        bool timerRunning = ped->combatStanceTimer > 0.0f;
        CPed_SetCombatStanceTimer_00503280(ped, timerRunning ? 0 : 1);
    }
    return 1;
}

// The frame time, never zero or less.
static float PositiveFrameTime()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

// Moves the collectable's own animation on by one frame while one is linked.
// @fn 0x00526CA0 void(ecx)
extern "C" void CCollectable_UpdateAnimation_00526CA0(CCollectable* self)
{
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->animAssociation;
    if (anim == nullptr || !(anim->flags & 1)) {
        return;
    }
    float timeStep = PositiveFrameTime();
    Clump_t* clump = (Clump_t*)self->clump;
    CAnimBlendClumpData_t_UpdateAnims_004AC860(clump->extraData, clump->hierarchy, timeStep, 1);
}

// Counts the lifetime down. When it is over, a visible collectable fades out in steps of 8
// before it is removed; any other is removed at once. FLT_MIN means it lives forever.
// @fn 0x00526E50 void(ecx)
extern "C" void CCollectable_Update_00526E50(CCollectable* self)
{
    const float LIVES_FOREVER = 1.1754943508222875e-38f;
    if (self->lifetime != LIVES_FOREVER) {
        float timeStep = PositiveFrameTime();
        self->lifetime = self->lifetime - timeStep;
        if (self->lifetime <= 0.0f) {
            bool fading = false;
            if (self->flags & 0x11) {
                self->flags |= 0x80;
                if (self->fadeAlpha >= 8) {
                    self->fadeAlpha -= 8;
                    fading = true;
                } else {
                    self->fadeAlpha = 0;
                }
            }
            if (!fading) {
                CEntity_OnRemoved_004E4A00(self);
            }
        }
    }
    COddEntity_Update_004ED2B0(self);
}

// A severed head (type 0x67) gets the texture of the character it came from.
// @fn 0x00526EF0 void(ecx)
extern "C" void CCollectable_ApplyHeadTexture_00526EF0(CCollectable* self)
{
    if (((CCollectableTypeData*)self->typeData)->collectableType != 0x67) {
        return;
    }
    CallThis<void>(VFUNC(self, 0x10), self);
    if (self->headTexture != nullptr) {
        Atomic_t* atomic = Clump_t_GetFirstAtomic_005BBFE0(self->clump);
        // the material list is the first member of the geometry
        Material_t* material = MaterialList_t_GetMaterial_005C2E30(atomic->geometry, 0);
        material->texture = self->headTexture;
    }
}

// A dropped collectable that nobody holds is drawn with the jitter effect.
// @fn 0x00526FD0 void(ecx)
extern "C" void CCollectable_Render_00526FD0(CCollectable* self)
{
    CCollectable_ApplyHeadTexture_00526EF0(self);
    if (self->owner == nullptr && (self->collectableFlags & 2)) {
        COddEntity_RenderWithJitter_004ED2D0(self);
    } else {
        CEntity_Render_004E5D90(self);
    }
}

// Exchanges the collectable's clump with the given one, keeping it in the same world sector.
// @fn 0x00527000 void(ecx,s0)
extern "C" void CCollectable_SwapClump_00527000(CCollectable* self, void** otherClump)
{
    void* sector = CEntity_LeaveSector_004E7940(self, 0);
    void* oldClump = self->clump;
    self->clump = *otherClump;
    *otherClump = oldClump;
    if (sector != nullptr) {
        CEntity_SetSector_004E2260(self, sector);
    }
    self->collectableFlags |= 0x40;
}

// Copies the saved eight floats (0x1E8) back over the animation's key (0x1E4).
// @fn 0x00527040 void(ecx)
extern "C" void CCollectable_OnStreamIn_00527040(CCollectable* self)
{
    if (((Clump_t*)self->clump)->hierarchy == nullptr) {
        return;
    }
    float* key = AT(float*, self, 0x1E4);
    if (key != nullptr) {
        const float* saved = AT(float*, self, 0x1E8);
        for (int i = 0; i < 8; i++) {
            key[i] = saved[i];
        }
    }
}
