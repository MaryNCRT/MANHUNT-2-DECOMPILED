// Reading the weapon settings file: each function takes the keyword at the start of a line and, when
// it knows it, reads the rest of the line into the type data. One for hand weapons, one for guns
// and one for the shots they fire.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/crt.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CMeleeWeaponTypeData.h"
#include "mh2/classes/CShotTypeData.h"
#include "mh2/classes/CSpecialEffect.h"
#include "mh2/classes/CWeaponTypeData.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSystemBP_t.h"
#include "mh2/classes/String_t.h"

extern "C" {
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern FxManager_t g_FxManager_0076BF38;

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDBD0 void(ecx)
void String_t_ToUpper_005FDBD0(String_t* self);

// @abi 0x0053B8F0 void(ecx,s0)
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B4C0 eax(ecx,s0,s1)
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);
// @abi 0x0053B610 void(ecx,s0,s1,s2)
void CIniFileHandler_ReadFloat3_0053B610(CIniFileHandler* self, float* a, float* b, float* c);
// @abi 0x0053B490 eax(ecx,s0,s1,s2)
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);
// @abi 0x0053B430 void(ecx,s0,s1,s2)
void CIniFileHandler_ReadBool3_0053B430(CIniFileHandler* self, bool* a, bool* b, bool* c);

// @abi 0x0043094C eax(s0)
CSpecialEffect* CEffectManager_t_FindTemplate_0043094C(const char* name);
// @abi 0x0057A3E0 eax(ecx,s0)
FxSystemBP_t* FxManager_t_FindFxSystemBP_0057A3E0(FxManager_t* self, const char* name);

// @abi 0x004F00D0 al(ecx,s0)
bool CWeaponTypeData_ParseField_004F00D0(CWeaponTypeData* self, String_t* key);
}

// CMeleeWeaponTypeData::meleeClass
enum { kMelee_Fists, kMelee_Beater1, kMelee_Beater2, kMelee_Blade1, kMelee_Blade2 };

// CMeleeWeaponTypeData::damageType
enum { kDamage_Light, kDamage_Medium, kDamage_Heavy };

// CShotTypeData::shotClass
enum {
    kShot_Basic,
    kShot_Melee,
    kShot_MeleeKick,
    kShot_MeleeObstruct,
    kShot_Instant,
    kShot_InstantMachinegun,
    kShot_Projectile,
    kShot_ProjectileWeapon,
    kShot_Area,
};

// CShotTypeData::testShape
enum { kShape_Line, kShape_Sphere };

// CShotTypeData::damageClass
enum { kArm_None, kArm_Light, kArm_Medium, kArm_Heavy, kArm_Invulnerable };

// CShotTypeData::decalType
enum {
    kDecal_None,
    kDecal_BluntLight,
    kDecal_BluntHard,
    kDecal_BladeLight,
    kDecal_BladeHard,
    kDecal_FistLight,
    kDecal_FistHard,
};

// The rest of the current line of the settings file, in the shape the keyword asks for.
static void ReadString(void* string)
{
    CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, string);
}

static void ReadInt(int32_t* value)
{
    CIniFileHandler_ReadInt_0053B6D0(&g_IniFileHandler_006ECD10, value);
}

static void ReadFloat(float* value)
{
    CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, value);
}

static void ReadPair(float* pair)
{
    CIniFileHandler_ReadFloat2_0053B4C0(&g_IniFileHandler_006ECD10, &pair[0], &pair[1]);
}

static void ReadVector(Vec3* v)
{
    CIniFileHandler_ReadVec3_0053B490(&g_IniFileHandler_006ECD10, &v->x, &v->y, &v->z);
}

// Reads the name of a shot's special effect and looks its template up.
static void ReadShotEffect(char** name, CSpecialEffect** effect)
{
    ReadString(name);
    *effect = CEffectManager_t_FindTemplate_0043094C(*name);
    if (*effect == nullptr) {
        char message[80];  // built but never shown
        sprintf(message, "Shot FX %s does not exist!", *name);
    }
}

// The same for the effects that are particle systems.
static void ReadShotParticles(char** name, FxSystemBP_t** blueprint)
{
    ReadString(name);
    *blueprint = FxManager_t_FindFxSystemBP_0057A3E0(&g_FxManager_0076BF38, *name);
    if (*blueprint == nullptr) {
        char message[80];  // built but never shown
        sprintf(message, "Shot FX %s does not exist!", *name);
    }
}

// Reads one line of a hand weapon's settings; keywords of any weapon go to the base class.
// Returns false when nobody knows the keyword.
// @fn 0x004F0310 al(ecx,s0)
extern "C" bool CMeleeWeaponTypeData_ParseField_004F0310(CMeleeWeaponTypeData* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "MELEE_CLASS")) {
        String_t value;
        String_t_String_t_005FDA60(&value);
        ReadString(&value);
        if (String_t_Equals_005FDA80(&value, "FISTS")) {
            self->meleeClass = kMelee_Fists;
        } else if (String_t_Equals_005FDA80(&value, "BEATER1")) {
            self->meleeClass = kMelee_Beater1;
        } else if (String_t_Equals_005FDA80(&value, "BEATER2")) {
            self->meleeClass = kMelee_Beater2;
        } else if (String_t_Equals_005FDA80(&value, "BLADE1")) {
            self->meleeClass = kMelee_Blade1;
        } else if (String_t_Equals_005FDA80(&value, "BLADE2")) {
            self->meleeClass = kMelee_Blade2;
        } else {
            char message[80];  // built but never shown
            sprintf(message, "Unrecognised weapon melee class %s", value.text);
        }
        String_t_Dtor_005FDB40(&value);
    } else if (String_t_Equals_005FDA80(key, "DAMAGE_TYPE")) {
        String_t value;
        String_t_String_t_005FDA60(&value);
        ReadString(&value);
        if (String_t_Equals_005FDA80(&value, "LIGHT")) {
            self->damageType = kDamage_Light;
        } else if (String_t_Equals_005FDA80(&value, "MEDIUM")) {
            self->damageType = kDamage_Medium;
        } else if (String_t_Equals_005FDA80(&value, "HEAVY")) {
            self->damageType = kDamage_Heavy;
        } else {
            char message[80];  // built but never shown
            sprintf(message, "Unrecognised weapon melee damage type %s", value.text);
        }
        String_t_Dtor_005FDB40(&value);
    } else if (String_t_Equals_005FDA80(key, "WEAPON_ATTACK_QUICK1_ANIM")) {
        ReadString(&self->weaponAttackQuick1Anim);
    } else if (String_t_Equals_005FDA80(key, "WEAPON_ATTACK_QUICK2_ANIM")) {
        ReadString(&self->weaponAttackQuick2Anim);
    } else if (String_t_Equals_005FDA80(key, "WEAPON_ATTACK_QUICK3_ANIM")) {
        ReadString(&self->weaponAttackQuick3Anim);
    } else if (String_t_Equals_005FDA80(key, "WEAPON_ATTACK_HARD1_ANIM")) {
        ReadString(&self->weaponAttackHard1Anim);
    } else if (String_t_Equals_005FDA80(key, "WEAPON_ATTACK_HARD2_ANIM")) {
        ReadString(&self->weaponAttackHard2Anim);
    } else if (String_t_Equals_005FDA80(key, "WEAPON_ATTACK_HARD3_ANIM")) {
        ReadString(&self->weaponAttackHard3Anim);
    } else if (String_t_Equals_005FDA80(key, "COMBAT_DELAYS")) {
        ReadPair(self->combatDelays);
    } else if (String_t_Equals_005FDA80(key, "FIRE_WINDOW_STARTS")) {
        ReadPair(self->fireWindowStarts);
    } else if (String_t_Equals_005FDA80(key, "FIRE_WINDOW_LENGTHS")) {
        ReadPair(self->fireWindowLengths);
    } else if (String_t_Equals_005FDA80(key, "COMBO_PAUSES")) {
        ReadVector(&self->comboPauses);
    } else if (String_t_Equals_005FDA80(key, "CHARGE_START_TIME")) {
        ReadFloat(&self->chargeStartTime);
    } else if (String_t_Equals_005FDA80(key, "BLOCK_SPEED")) {
        ReadFloat(&self->blockSpeed);
    } else if (String_t_Equals_005FDA80(key, "BLOCK_DAMAGE")) {
        ReadVector(&self->blockDamage);
    } else if (String_t_Equals_005FDA80(key, "GRAB_TIME")) {
        ReadFloat(&self->grabTime);
    } else if (String_t_Equals_005FDA80(key, "GRAPPLE_DAMAGE")) {
        ReadVector(&self->grappleDamage);
    } else if (String_t_Equals_005FDA80(key, "GRAPPLE_DAMAGE_PLAYER")) {
        ReadVector(&self->grappleDamagePlayer);
    } else if (String_t_Equals_005FDA80(key, "GRAPPLE_DAMAGE_TIMES")) {
        ReadVector(&self->grappleDamageTimes);
    } else if (String_t_Equals_005FDA80(key, "GRAPPLE_FIRE_WINDOW_STARTS")) {
        ReadPair(self->grappleFireWindowStarts);
    } else if (String_t_Equals_005FDA80(key, "GRAPPLE_FIRE_WINDOW_LENGTHS")) {
        ReadPair(self->grappleFireWindowLengths);
    } else if (String_t_Equals_005FDA80(key, "CHAIN_POINTS")) {
        ReadPair(self->chainPoints);
    } else {
        return CWeaponTypeData_ParseField_004F00D0(self, key);
    }
    return true;
}

// The same for a gun: animations, ammunition, ranges, recoil and damage multipliers.
// @fn 0x004F0BB0 al(ecx,s0)
extern "C" bool CAmmoWeaponTypeData_ParseField_004F0BB0(CAmmoWeaponTypeData* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "MODEL_RELOAD_ANIM")) {
        ReadString(&self->modelReloadAnim);
    } else if (String_t_Equals_005FDA80(key, "MODEL_RELOAD_COCK_ANIM")) {
        ReadString(&self->modelReloadCockAnim);
    } else if (String_t_Equals_005FDA80(key, "MODEL_RELOAD_ZOOMCOCK_ANIM")) {
        ReadString(&self->modelReloadZoomcockAnim);
    } else if (String_t_Equals_005FDA80(key, "MODEL_RELOAD_EMPTY_ANIM")) {
        ReadString(&self->modelReloadEmptyAnim);
    } else if (String_t_Equals_005FDA80(key, "MODEL_FIRE_EMPTY_ANIM")) {
        ReadString(&self->modelFireEmptyAnim);
    } else if (String_t_Equals_005FDA80(key, "MAX_CLIPS")) {
        ReadInt(&self->maxClips);
    } else if (String_t_Equals_005FDA80(key, "CLIP_AMMO")) {
        ReadInt(&self->clipAmmo);
    } else if (String_t_Equals_005FDA80(key, "MAX_SHOTS")) {
        ReadInt(&self->maxShots);
    } else if (String_t_Equals_005FDA80(key, "MIN_FIRE_RANGE")) {
        ReadFloat(&self->minFireRange);
    } else if (String_t_Equals_005FDA80(key, "MAX_FIRE_RANGE")) {
        ReadFloat(&self->maxFireRange);
    } else if (String_t_Equals_005FDA80(key, "MAX_FIRE_RANGE_HIT_PROBABILITY")) {
        ReadFloat(&self->maxFireRangeHitProbability);
    } else if (String_t_Equals_005FDA80(key, "LOCKON_TARGET_RANGES")) {
        ReadPair(self->lockonTargetRanges);
    } else if (String_t_Equals_005FDA80(key, "SHELL_RELOAD_TIME_1")) {
        ReadFloat(&self->shellReloadTime1);
    } else if (String_t_Equals_005FDA80(key, "SHELL_RELOAD_TIME_2")) {
        ReadFloat(&self->shellReloadTime2);
    } else if (String_t_Equals_005FDA80(key, "RECOIL_DIST")) {
        ReadPair(self->recoilDist);
    } else if (String_t_Equals_005FDA80(key, "RECOIL_TIME")) {
        ReadFloat(&self->recoilTime);
    } else if (String_t_Equals_005FDA80(key, "RECOIL_VERT_ACCUMULATOR")) {
        ReadFloat(&self->recoilVertAccumulator);
    } else if (String_t_Equals_005FDA80(key, "MAX_RECOIL_VERT_DIST")) {
        ReadFloat(&self->maxRecoilVertDist);
    } else if (String_t_Equals_005FDA80(key, "RECOIL_RETURN_ACCURACY")) {
        ReadFloat(&self->recoilReturnAccuracy);
    } else if (String_t_Equals_005FDA80(key, "SHOT_SPREAD")) {
        ReadFloat(&self->shotSpread);
    } else if (String_t_Equals_005FDA80(key, "DROPPED_AMMO")) {
        ReadInt(&self->droppedAmmo);
    } else if (String_t_Equals_005FDA80(key, "FIRE_CYCLE_TIME")) {
        ReadFloat(&self->fireCycleTime);
    } else if (String_t_Equals_005FDA80(key, "SMOKE_SHELL_FX")) {
        ReadString(&self->smokeShellFx);
        CSpecialEffect* effect = CEffectManager_t_FindTemplate_0043094C(self->smokeShellFx);
        AT(CSpecialEffect*, self, 0xC8) = effect;
        if (effect == nullptr) {
            char message[80];  // built but never shown
            sprintf(message, "Ammo weapon shell smoke FX %s does not exist!", self->smokeShellFx);
        }
    } else if (String_t_Equals_005FDA80(key, "RELOAD_LOOP")) {
        self->reloadLoop = 1;
        ReadPair(&AT(float, self, 0xAC));
    } else if (String_t_Equals_005FDA80(key, "NUM_HEAD_SHOTS")) {
        ReadInt(&self->numHeadShots);
    } else if (String_t_Equals_005FDA80(key, "TORSO_DAMAGE_MULTIPLIER")) {
        ReadFloat(&self->torsoDamageMultiplier);
    } else if (String_t_Equals_005FDA80(key, "ARM_DAMAGE_MULTIPLIER")) {
        ReadFloat(&self->armDamageMultiplier);
    } else if (String_t_Equals_005FDA80(key, "LEG_DAMAGE_MULTIPLIER")) {
        ReadFloat(&self->legDamageMultiplier);
    } else if (String_t_Equals_005FDA80(key, "MAX_PLAYER_SHOTGUN_DAMAGE")) {
        ReadFloat(&self->maxPlayerShotgunDamage);
    } else {
        return CWeaponTypeData_ParseField_004F00D0(self, key);
    }
    return true;
}

// Reads one line of a shot type's settings: what it does to whom it hits, and its effects.
// Returns false when the keyword is none of these.
// @fn 0x004F1370 al(ecx,s0)
extern "C" bool CShotTypeData_ParseField_004F1370(CShotTypeData* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "CLASS")) {
        String_t value;
        String_t_String_t_005FDA60(&value);
        ReadString(&value);
        if (String_t_Equals_005FDA80(&value, "SC_BASIC")) {
            self->shotClass = kShot_Basic;
        } else if (String_t_Equals_005FDA80(&value, "SC_INSTANT")) {
            self->shotClass = kShot_Instant;
        } else if (String_t_Equals_005FDA80(&value, "SC_INSTANT_MACHINEGUN")) {
            self->shotClass = kShot_InstantMachinegun;
        } else if (String_t_Equals_005FDA80(&value, "SC_MELEE")) {
            self->shotClass = kShot_Melee;
        } else if (String_t_Equals_005FDA80(&value, "SC_MELEE_KICK")) {
            self->shotClass = kShot_MeleeKick;
        } else if (String_t_Equals_005FDA80(&value, "SC_MELEE_OBSTRUCT")) {
            self->shotClass = kShot_MeleeObstruct;
        } else if (String_t_Equals_005FDA80(&value, "SC_PROJECTILE")) {
            self->shotClass = kShot_Projectile;
        } else if (String_t_Equals_005FDA80(&value, "SC_PROJECTILE_WEAPON")) {
            self->shotClass = kShot_ProjectileWeapon;
        } else if (String_t_Equals_005FDA80(&value, "SC_AREA")) {
            self->shotClass = kShot_Area;
        } else {
            char message[80];  // built but never shown
            sprintf(message, "Unrecognised shot class %s", value.text);
        }
        String_t_Dtor_005FDB40(&value);
    } else if (String_t_Equals_005FDA80(key, "PRIMITIVE")) {
        String_t value;
        String_t_String_t_005FDDF0(&value, 27);
        ReadString(&value);
        if (String_t_Equals_005FDA80(&value, "SP_LINE")) {
            self->testShape = kShape_Line;
        } else if (String_t_Equals_005FDA80(&value, "SP_SPHERE")) {
            self->testShape = kShape_Sphere;
        } else {
            char message[80];  // built but never shown
            sprintf(message, "Unrecognised shot primitive %s", value.text);
        }
        String_t_Dtor_005FDB40(&value);
    } else if (String_t_Equals_005FDA80(key, "SIZE")) {
        ReadFloat(&self->size);
    } else if (String_t_Equals_005FDA80(key, "DAMAGE")) {
        ReadFloat(&self->damage);
    } else if (String_t_Equals_005FDA80(key, "PLAYER_DAMAGE")) {
        ReadFloat(&self->playerDamage);
    } else if (String_t_Equals_005FDA80(key, "SIDE_DAMAGE")) {
        ReadFloat(&self->sideDamage);
    } else if (String_t_Equals_005FDA80(key, "BACK_DAMAGE")) {
        ReadFloat(&self->backDamage);
    } else if (String_t_Equals_005FDA80(key, "TRANQ_TIME")) {
        ReadFloat(&self->tranqTime);
    } else if (String_t_Equals_005FDA80(key, "BODIES_HIT")) {
        ReadInt(&self->bodiesHit);
    } else if (String_t_Equals_005FDA80(key, "DAMAGE_CLASS")) {
        String_t value;
        String_t_String_t_005FDA60(&value);
        ReadString(&value);
        if (String_t_Equals_005FDA80(&value, "ARM_NONE")) {
            self->damageClass = kArm_None;
        } else if (String_t_Equals_005FDA80(&value, "ARM_LIGHT")) {
            self->damageClass = kArm_Light;
        } else if (String_t_Equals_005FDA80(&value, "ARM_MEDIUM")) {
            self->damageClass = kArm_Medium;
        } else if (String_t_Equals_005FDA80(&value, "ARM_HEAVY")) {
            self->damageClass = kArm_Heavy;
        } else if (String_t_Equals_005FDA80(&value, "ARM_INVULNERABLE")) {
            self->damageClass = kArm_Invulnerable;
        } else {
            char message[80];  // built but never shown
            // The original passes the whole String_t by value; %s only uses its first word, the text.
            sprintf(message, "Unrecognised damage class %s", value.text);
        }
        String_t_Dtor_005FDB40(&value);
    } else if (String_t_Equals_005FDA80(key, "SHOT_FORCE")) {
        ReadFloat(&self->shotForce);
    } else if (String_t_Equals_005FDA80(key, "ALIVE_TIME")) {
        ReadFloat(&self->aliveTime);
    } else if (String_t_Equals_005FDA80(key, "HARD_BSP_HIT_FX")) {
        ReadShotEffect(&self->hardBspHitFx, &AT(CSpecialEffect*, self, 0xA0));
    } else if (String_t_Equals_005FDA80(key, "SOFT_BSP_HIT_FX")) {
        ReadShotEffect(&self->softBspHitFx, &AT(CSpecialEffect*, self, 0xA4));
    } else if (String_t_Equals_005FDA80(key, "CHARACTER_HIT_FX")) {
        ReadShotParticles(&self->characterHitFx, &AT(FxSystemBP_t*, self, 0xAC));
    } else if (String_t_Equals_005FDA80(key, "PLAYER_HIT_FX")) {
        ReadShotParticles(&self->playerHitFx, &AT(FxSystemBP_t*, self, 0xB0));
    } else if (String_t_Equals_005FDA80(key, "SMOKE_BSP_HIT_FX")) {
        ReadShotEffect(&self->smokeBspHitFx, &AT(CSpecialEffect*, self, 0xA8));
    } else if (String_t_Equals_005FDA80(key, "DECAL_TYPE")) {
        String_t value;
        String_t_String_t_005FDA60(&value);
        ReadString(&value);
        String_t_ToUpper_005FDBD0(&value);
        if (String_t_Equals_005FDA80(&value, "BLADE_LIGHT")) {
            self->decalType = kDecal_BladeLight;
        } else if (String_t_Equals_005FDA80(&value, "BLUNT_LIGHT")) {
            self->decalType = kDecal_BluntLight;
        } else if (String_t_Equals_005FDA80(&value, "FIST_LIGHT")) {
            self->decalType = kDecal_FistLight;
        } else if (String_t_Equals_005FDA80(&value, "BLADE_HARD")) {
            self->decalType = kDecal_BladeHard;
        } else if (String_t_Equals_005FDA80(&value, "BLUNT_HARD")) {
            self->decalType = kDecal_BluntHard;
        } else if (String_t_Equals_005FDA80(&value, "FIST_HARD")) {
            self->decalType = kDecal_FistHard;
        } else {
            self->decalType = kDecal_None;
        }
        String_t_Dtor_005FDB40(&value);
    } else if (String_t_Equals_005FDA80(key, "STREAK_FX")) {
        ReadShotEffect(&self->streakFx, &AT(CSpecialEffect*, self, 0xB4));
    } else if (String_t_Equals_005FDA80(key, "FLASH_FX")) {
        ReadShotParticles(&self->flashFx, &AT(FxSystemBP_t*, self, 0xB8));
    } else if (String_t_Equals_005FDA80(key, "KNOCKDOWN_PROBABILITY")) {
        ReadFloat(&self->knockdownProbability);
    } else if (String_t_Equals_005FDA80(key, "KNOCKDOWN_HIT")) {
        bool* hit = (bool*)self->knockdownHit;
        CIniFileHandler_ReadBool3_0053B430(&g_IniFileHandler_006ECD10, &hit[0], &hit[1], &hit[2]);
    } else if (String_t_Equals_005FDA80(key, "LUCKY_HIT_DAMAGE")) {
        float first, second, third;
        CIniFileHandler_ReadFloat3_0053B610(&g_IniFileHandler_006ECD10, &first, &second, &third);
        self->luckyHitDamage0 = first;
        self->luckyHitDamage1 = second;
        self->luckyHitDamage2 = third;
    } else if (String_t_Equals_005FDA80(key, "LUCKY_HIT_PROBABILITY")) {
        float first, second, third;
        CIniFileHandler_ReadFloat3_0053B610(&g_IniFileHandler_006ECD10, &first, &second, &third);
        self->luckyHitProbability0 = first;
        self->luckyHitProbability1 = second;
        self->luckyHitProbability2 = third;
    } else {
        return false;
    }
    return true;
}
