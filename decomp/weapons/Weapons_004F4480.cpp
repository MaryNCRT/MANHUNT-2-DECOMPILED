// Ini parsing of collectable weapons: the fields of CWeaponCollectableTypeData (models, execution
// timings, shells, muzzle flash, flares, gore) and the CT_ names of the collectable types.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/String_t.h"

enum {
    EXECUTE_SHOTS = 8,    // shot times per execution
    EXECUTE_RUBBLES = 5,  // rubble times per execution
    CT_UNKNOWN = 0x8F,    // no such name
};

struct CollectableName {
    const char* name;
    int32_t type;
};

extern "C" {
extern CIniFileHandler g_IniFileHandler_006ECD10;

bool String_t_Equals_005FDA80(String_t* self, const char* other);
void* String_t_String_t_005FDA60(String_t* self);
void String_t_Dtor_005FDB40(String_t* self);
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);
void* Mem_Alloc_00580ED0(uint32_t size);
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
void* Vec4Zero_00414A50(void* self);
int32_t Collectable_TypeFromName_005250F0(String_t* name);
bool CCollectableTypeData_ParseField_004F3B50(CCollectableTypeData* self, String_t* key);
}

// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x0053B8F0 void(ecx,s0)
// @abi 0x0053B260 eax(ecx,s0)
// @abi 0x0053B6D0 void(ecx,s0)
// @abi 0x0053B490 eax(ecx,s0,s1,s2)
// @abi 0x00580ED0 eax(s0)
// @abi 0x004149D0 void(s0,s1,s2,s3)
// @abi 0x00414A50 eax(ecx)
// @abi 0x004F3B50 al(ecx,s0)

// ---- Values of the current ini line ----

static inline void ReadString(void* string)
{
    CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, string);
}

static inline void ReadFloat(float* value)
{
    CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, value);
}

static inline void ReadInt(int32_t* value)
{
    CIniFileHandler_ReadInt_0053B6D0(&g_IniFileHandler_006ECD10, value);
}

static inline void ReadVec3(Vec3* v)
{
    CIniFileHandler_ReadVec3_0053B490(&g_IniFileHandler_006ECD10, &v->x, &v->y, &v->z);
}

// Reads a position written with z up and turns it into the game's y-up axes.
static inline Vec3 ReadModelPosition()
{
    Vec3 v = {0.0f, 0.0f, 0.0f};
    ReadVec3(&v);
    return Vec3{v.x, v.z, -v.y};
}

// Reads a time of the current execution. The original reads it into the stack slot of its own
// argument, so a line that is not a number leaves the bits of the key's address as the time.
static inline float ReadExecutionTime(String_t* key)
{
    float time;
    memcpy(&time, &key, sizeof(time));
    ReadFloat(&time);
    return time;
}

// One step of inserting a time into an ascending row: the smaller one stays in the slot,
// the larger one is carried on to the next.
static inline void InsertSorted(float* slot, float* carried)
{
    if (*slot > *carried) {
        float larger = *slot;
        *slot = *carried;
        *carried = larger;
    }
}

// new Vec4[count]: the count is kept in the word before the array.
static inline void* NewVec4Array(uint32_t count)
{
    uint64_t bytes = (uint64_t)count * sizeof(Vec4);
    uint32_t size = bytes > 0xFFFFFFFBu ? 0xFFFFFFFFu : (uint32_t)bytes + 4;
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(size);
    if (!block) {
        return nullptr;
    }
    *block = count;
    VectorConstructorIterator_004149D0(block + 1, sizeof(Vec4), (int32_t)count, (void*)&Vec4Zero_00414A50);
    return block + 1;
}

// ---- Type data ----

// Reads one ini field of a collectable weapon; returns false when no class knows the key.
// The EXECUTE_ fields belong to the current execution, which NEXT_EXECUTION advances.
// @fn 0x004F4480 al(ecx,s0)
extern "C" bool CWeaponCollectableTypeData_ParseField_004F4480(CWeaponCollectableTypeData* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "WEAPON")) {
        ReadString(&self->weapon);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "KICK_WEAPON")) {
        ReadString(&self->kickWeapon);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "OBSTRUCT_WEAPON")) {
        ReadString(&self->obstructWeapon);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "TORCH_MODEL")) {
        ReadString(&self->torchModel);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "FIRE_SPEED")) {
        ReadFloat(&self->fireSpeed);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "FIRE_DELAY")) {
        ReadFloat(&self->fireDelay);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "AIM_UP_ANG")) {
        ReadFloat(&self->aimUpAng);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "AIM_DOWN_ANG")) {
        ReadFloat(&self->aimDownAng);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "NEXT_EXECUTION")) {
        self->numExecutions++;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_DAMAGE")) {
        ReadFloat(&self->executeDamage);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_HUNTER_WEAPON_DROP_TIME")) {
        ReadFloat(&self->executeHunterWeaponDropTime[self->numExecutions]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_PLAYER_WEAPON_DESTROY_TIME")) {
        ReadFloat(&self->executePlayerWeaponDestroyTime[self->numExecutions]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_MODEL_ANIM")) {
        ReadString(&self->executeModelAnim[self->numExecutions * 2]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_MODEL")) {
        ReadString(&self->executeModel[self->numExecutions * 2]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_SHOT")) {
        float time = ReadExecutionTime(key);
        for (int i = 0; i < EXECUTE_SHOTS; i++) {
            InsertSorted(&self->executeShot[self->numExecutions * EXECUTE_SHOTS + i], &time);
        }
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_RUBBLE")) {
        float time = ReadExecutionTime(key);
        for (int i = 0; i < EXECUTE_RUBBLES; i++) {
            InsertSorted(&AT(float, self, 0x4FC + (self->numExecutions * EXECUTE_RUBBLES + i) * 4), &time);
        }
        int32_t& rubbleCount = AT(int32_t, self, 0x668);
        if (rubbleCount < EXECUTE_RUBBLES) {
            rubbleCount++;
        }
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_BONE")) {
        ReadInt(&self->executeBone[self->numExecutions]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_TVP")) {
        ReadString(&self->executeTvp[self->numExecutions * 2]);
        int32_t* count = &self->executeNumTvps[self->numExecutions];
        if (*count == 0) {
            *count = 1;
        }
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_NUM_TVPS")) {
        ReadInt(&self->executeNumTvps[self->numExecutions]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_START_TIME")) {
        ReadFloat(&self->executeStartTime[self->numExecutions]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_HEAD_SEVER_TIME")) {
        ReadFloat(&self->executeHeadSeverTime[self->numExecutions]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_HEAD_EXPLODE_TIME")) {
        ReadFloat(&self->executeHeadExplodeTime[self->numExecutions]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_HEAD_EXPLODE_TYPE")) {
        ReadFloat(&self->executeHeadExplodeType[self->numExecutions]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_HEAD_SWAP_TIME")) {
        ReadFloat(&self->executeHeadSwapTime[self->numExecutions]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_HEAD_SWAP_MODEL")) {
        ReadString(&self->executeHeadSwapModel[self->numExecutions * 2]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_DIE_POSE_ROTATION")) {
        ReadFloat(&self->executeDiePoseRotation[self->numExecutions]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_DIE_POSE_FACES_DOWN")) {
        self->executeDiePoseFacesDown[self->numExecutions] = 1;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTE_FACE_EXPRESSION_TIME")) {
        ReadFloat(&self->executeFaceExpressionTime[self->numExecutions]);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHELL_NUMBER")) {
        ReadInt(&self->shellNumber);
        self->shellEjectPositions = NewVec4Array((uint32_t)self->shellNumber);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHELL_EJECT_POS")) {
        Vec3 pos = ReadModelPosition();
        ((Vec4*)self->shellEjectPositions)[self->shellPosCount].x = pos.x;
        ((Vec4*)self->shellEjectPositions)[self->shellPosCount].y = pos.y;
        ((Vec4*)self->shellEjectPositions)[self->shellPosCount].z = pos.z;
        self->shellPosCount++;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHELLS_FIRED")) {
        self->shellsFired = 1;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHELL_EJECT_DELAY_FIRE")) {
        ReadFloat(&self->shellEjectDelayFire);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHELL_EJECT_DELAY_RELOAD")) {
        ReadFloat(&self->shellEjectDelayReload);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHELL_RAND_DELAY")) {
        ReadFloat(&self->shellRandDelay);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHELL_VELOCITY")) {
        ReadVec3(&self->shellVelocity);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHELL_VEL_RAND")) {
        ReadFloat(&self->shellVelRand);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHELL_SPIN")) {
        ReadVec3(&self->shellSpin);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHELL_MODEL")) {
        ReadString(&self->shellModel);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SHELL_RADIUS")) {
        ReadFloat(&self->shellRadius);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "FLASH_MODEL")) {
        ReadString(&self->flashModel);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "FLASH_POS")) {
        self->flashPos = ReadModelPosition();
        return true;
    }
    if (String_t_Equals_005FDA80(key, "BROKEN_COLLECTABLE")) {
        String_t name;
        String_t_String_t_005FDA60(&name);
        ReadString(&name);
        self->brokenCollectable = Collectable_TypeFromName_005250F0(&name);
        String_t_Dtor_005FDB40(&name);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "OBSTRUCT_POINT")) {
        ReadVec3(&self->obstructPoint);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "OBSTRUCT_POINT_ZOOM")) {
        ReadVec3(&self->obstructPointZoom);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "FLARE_LIFETIME")) {
        ReadFloat(&self->flareLifetime);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "FLARE_FADEOUT_TIME")) {
        ReadFloat(&self->flareFadeoutTime);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "FLARE_STICK_TIME")) {
        ReadFloat(&self->flareStickTime);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "FLARE_SHOT_FX")) {
        ReadString(&self->flareShotFx);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "FLARE_BURN_FX")) {
        ReadString(&self->flareBurnFx);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "FLARE_SPEED")) {
        ReadFloat(&self->flareSpeed);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GORE_EFFECT_EXEC_1_MODEL")) {
        ReadString(&self->goreEffectExec1Model);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GORE_EFFECT_EXEC_2_MODEL")) {
        ReadString(&self->goreEffectExec2Model);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GORE_EFFECT_EXEC_3_MODEL")) {
        ReadString(&self->goreEffectExec3Model);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GORE_EFFECT_EXEC_1_PHASE_1")) {
        ReadFloat(&self->goreEffectExec1Phase1);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GORE_EFFECT_EXEC_1_PHASE_2")) {
        ReadFloat(&self->goreEffectExec1Phase2);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GORE_EFFECT_EXEC_2_PHASE_1")) {
        ReadFloat(&self->goreEffectExec2Phase1);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GORE_EFFECT_EXEC_2_PHASE_2")) {
        ReadFloat(&self->goreEffectExec2Phase2);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GORE_EFFECT_EXEC_3_PHASE_1")) {
        ReadFloat(&self->goreEffectExec3Phase1);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GORE_EFFECT_EXEC_3_PHASE_2")) {
        ReadFloat(&self->goreEffectExec3Phase2);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "HEAD_CHOP_CORPSE")) {
        ReadInt(&self->headChopCorpse);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "DESTRUCT_AFTER_NUM_USES")) {
        ReadInt(&self->destructAfterNumUses);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "DESTRUCT_EFFECT")) {
        ReadString(&self->destructEffect);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "DESTRUCT_SOUND")) {
        ReadString(&self->destructSound);
        return true;
    }
    return CCollectableTypeData_ParseField_004F3B50(self, key);
}

// ---- Names of the collectable types ----

// In the order the original compares them.
static const CollectableName COLLECTABLE_NAMES[] = {
    {"CT_TORCH", 0x06},
    {"CT_KNIFE", 0x12},
    {"CT_SHARD", 0x13},
    {"CT_BROKEN_BOTTLE", 0x14},
    {"CT_BOTTLE", 0x16},
    {"CT_PIPE", 0x17},
    {"CT_CLEAVER", 0x18},
    {"CT_WOODEN_BAR", 0x19},
    {"CT_CROWBAR", 0x1A},
    {"CT_SICKLE", 0x1B},
    {"CT_AXE", 0x1E},
    {"CT_ICEPICK", 0x1F},
    {"CT_MACHETE", 0x20},
    {"CT_SMALL_BAT", 0x21},
    {"CT_PLIERS", 0x22},
    {"CT_BASEBALL_BAT", 0x23},
    {"CT_SHOVEL", 0x72},
    {"CT_W_BASEBALL_BAT", 0x24},
    {"CT_BASEBALL_BAT_BLADES", 0x27},
    {"CT_FIRE_AXE", 0x25},
    {"CT_CHAINSAW", 0x5A},
    {"CT_NAILGUN", 0x5B},
    {"CT_6SHOOTER", 0x28},
    {"CT_GLOCK", 0x29},
    {"CT_GLOCK_SILENCED", 0x2A},
    {"CT_GLOCK_TORCH", 0x2B},
    {"CT_UZI", 0x2C},
    {"CT_UZI_TORCH", 0x2D},
    {"CT_SHOTGUN", 0x2E},
    {"CT_SHOTGUN_TORCH", 0x2F},
    {"CT_DESERT_EAGLE", 0x30},
    {"CT_SNIPER_RIFLE", 0x32},
    {"CT_SNIPER_RIFLE_SILENCED", 0x32},
    {"CT_TRANQ_RIFLE", 0x33},
    {"CT_SAWNOFF", 0x34},
    {"CT_COLT_COMMANDO", 0x31},
    {"CT_GRENADE", 0x35},
    {"CT_TRIPWIRE", 0x01},
    {"CT_TEAR_GAS", 0x38},
    {"CT_FLASH", 0x39},
    {"CT_GASOLINE", 0x02},
    {"CT_WATER", 0x03},
    {"CT_LIGHTER", 0x04},
    {"CT_FISTS", 0x10},
    {"CT_MOLOTOV", 0x36},
    {"CT_EXPMOLOTOV", 0x37},
    {"CT_FIREWORK", 0x3B},
    {"CT_BRICK_HALF", 0x3A},
    {"CT_CAN", 0x5D},
    {"CT_RAG", 0x3D},
    {"CT_CHLORINE", 0x3E},
    {"CT_METHS", 0x3F},
    {"CT_HCC", 0x40},
    {"CT_CASH", 0x05},
    {"CT_D_BEER_GUY", 0x41},
    {"CT_D_MERC_LEADER", 0x42},
    {"CT_D_SMILEY", 0x43},
    {"CT_D_HUNTLORD", 0x44},
    {"CT_CANE", 0x1D},
    {"CT_NIGHTSTICK", 0x1C},
    {"CT_K_DUST", 0x11},
    {"CT_E_L_SIGHT", 0x45},
    {"CT_S_SILENCER", 0x46},
    {"CT_RADIO", 0x47},
    {"CT_BAR_KEY", 0x48},
    {"CT_SYARD_COMB", 0x49},
    {"CT_CAMERA", 0x4A},
    {"CT_BODY_P1", 0x4B},
    {"CT_BODY_P2", 0x4C},
    {"CT_PREC_KEY", 0x4D},
    {"CT_PREC_CARD", 0x4E},
    {"CT_PREC_DOCS", 0x4F},
    {"CT_PHARM_HAND", 0x50},
    {"CT_EST_G_KEY", 0x51},
    {"CT_EST_A_KEY", 0x52},
    {"CT_DOLL", 0x53},
    {"CT_N_VISION", 0x07},
    {"CT_PAINKILLERS", 0x08},
    {"CT_G_FIRST_AID", 0x09},
    {"CT_Y_FIRST_AID", 0x0A},
    {"CT_SPEED_BOOST", 0x0B},
    {"CT_STRENGTH_BOOST", 0x0C},
    {"CT_SHOOTING_BOOST", 0x0D},
    {"CT_REFLEXES_BOOST", 0x0E},
    {"CT_HEALTH_BOOST", 0x0F},
    {"CT_ANTIDOTE", 0x54},
    {"CT_JURYBLADES", 0x15},
    {"CT_HOCKEY_STICK", 0x26},
    {"CT_BAG", 0x3C},
    {"CT_WIRE", 0x5C},
    {"CT_WOODEN_SPIKE", 0x5E},
    {"CT_PIGSY_WIRE", 0x61},
    {"CT_PIGSY_SHARD", 0x60},
    {"CT_PIGSY_SPIKE", 0x62},
    {"CT_HAMMER", 0x63},
    {"CT_DOLL_1", 0x64},
    {"CT_DOLL_2", 0x65},
    {"CT_DOLL_3", 0x66},
    {"CT_HEAD", 0x67},
    {"CT_KEY", 0x55},
    {"CT_DVTAPE", 0x6F},
    {"CT_HANDYCAM", 0x70},
    {"CT_AMMO_NAILS", 0x68},
    {"CT_AMMO_SHOTGUN", 0x69},
    {"CT_AMMO_PISTOL", 0x6A},
    {"CT_AMMO_MGUN", 0x6B},
    {"CT_AMMO_TRANQ", 0x6C},
    {"CT_AMMO_SNIPER", 0x6D},
    {"CT_CHAINSAW_PLAYER", 0x6E},
    {"CT_SYRINGE", 0x71},
    {"CT_SLEDGEHAMMER", 0x73},
    {"CT_STUNPROD", 0x74},
    {"CT_PEN", 0x75},
    {"CT_ACID_BOTTLE", 0x76},
    {"CT_1H_FIREARM", 0x77},
    {"CT_2H_FIREARM", 0x78},
    {"CT_CUT_THROAT_RAZOR", 0x79},
    {"CT_BLOWTORCH", 0x7A},
    {"CT_MACE", 0x7B},
    {"CT_HEDGE_TRIMMER", 0x7C},
    {"CT_METAL_HOOK", 0x7D},
    {"CT_CIRCULAR_SAW", 0x7E},
    {"CT_CASH_BUNDLE", 0x8C},
    {"CT_MATCHBOOK", 0x8E},
    {"CT_NOOSE", 0x81},
    {"CT_CAMERA_WEAPON", 0x82},
    {"CT_PORN", 0x8D},
    {"CT_FLAREGUN", 0x7F},
    {"CT_AMMO_FLARES", 0x80},
    {"CT_CROSSBOW", 0x83},
    {"CT_AMMO_CROSSBOW", 0x84},
    {"CT_AMMO_ARROW", 0x85},
    {"CT_NEWSPAPER", 0x86},
    {"CT_MILKBOTTLE", 0x87},
    {"CT_DILDO", 0x88},
    {"CT_KATANA", 0x89},
    {"CT_HACKSAW", 0x8A},
    {"CT_GOLFBALL", 0x8B},
};

// Turns a CT_ name from an ini file into the collectable type; 0x8F when there is no such name.
// @fn 0x005250F0 eax(s0)
extern "C" int32_t Collectable_TypeFromName_005250F0(String_t* name)
{
    for (const CollectableName& entry : COLLECTABLE_NAMES) {
        if (String_t_Equals_005FDA80(name, entry.name)) {
            return entry.type;
        }
    }
    return CT_UNKNOWN;
}
