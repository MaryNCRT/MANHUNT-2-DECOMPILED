// The reader of the player settings script (key bindings, melee timing, the execution zoom), and
// the search of the free aim for the peds the player's shot would hit.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FreeAim_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/PlayerConfig_t.h"

enum {
    kNumActions = 54,
    kNumWeaponClasses = 5,

    kWeaponMelee = 0,
    kWeaponMeleeKick = 1,
    kWeaponAmmo = 3,

    kClassPlayer = 0x20F,  // CEntity::classFlags
    kBoneHead = 1001,
    kMaxAimHits = 4,
    kMaxCountedAimHits = 3,
};

extern "C" {
extern PlayerConfig_t g_PlayerConfig_0076E608;
extern const char* g_ScriptCursor_0075B0E0;
extern char g_ScriptToken_0075A448[];
extern uint32_t g_KeyButtonBits_006B17D8[];  // 32 button bits, by key index

extern LinkedListNode_t* g_PedList_00758838;
extern LinkedListNode_t* g_PedListCursor_00758840;  // next node of the walk in progress
extern CPlayer* g_Player_00789490;
extern float g_HeadExplodeRange_006991C0;    // 10
extern float g_PlayerHeadRadius_006CE0E4;    // 0.14
extern float g_PlayerHeadOffset_006CE0E8;    // 0.1

void PlayerConfig_t_ClearBindings_00570000(PlayerConfig_t* self);
// @abi 0x0053F310 void()
void TextScript_SkipToken_0053F310();
int32_t PlayerConfig_t_ParseActionName_005700A0();
int32_t PlayerConfig_t_FindKeyByName_00570040(const char* name);
// @abi 0x0056FFE0 void(ecx,s0,s1,s2)
void PlayerConfig_t_BindAction_0056FFE0(PlayerConfig_t* self, word_t action, word_t buttons, word_t mode);
int32_t PlayerConfig_t_ParseWeaponClass_00570140(const char* name);
Vec4* VectorDivide_004AFA00(Vec4* out, const Vec4* v, float divisor);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(Vec4* self, const Vec4* other);

ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
ColLine_t* CopyStruct48_00494630(ColLine_t* self, const ColLine_t* other);
int32_t Line_TestSphere_004D7D00(ColLine_t* line, ColSphere_t* sphere);
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x00592F60 eax(ecx,s0,s1,s2,s3)
int32_t FreeAim_t_GetShotTarget_00592F60(FreeAim_t* self, CPed* ped, ColLine_t* line, float* distance,
                                         int32_t* boneId);
void FreeAim_t_SetPlayerFaded_0042D516(FreeAim_t* self, uint8_t faded);
word_t CWeapon_GetClass_00603490(CWeapon* self);
bool CPlayer_IsFreeAiming_00599290(CPlayer* self);
int32_t CPed_TestHitZones_004F9C30(CPed* self, int32_t shapeKind, void* shape, int32_t* hitBone,
                                   int32_t useAimSpread);
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
}

// ---------------------------------------------------------------------------------------------
// The player settings script

// Reads the next word of the script into `word` and moves on.
static inline void ReadWord(char* word)
{
    sscanf(g_ScriptCursor_0075B0E0, "%s", word);
    TextScript_SkipToken_0053F310();
}

static inline void ReadFloat(float* value)
{
    sscanf(g_ScriptCursor_0075B0E0, "%f", value);
    TextScript_SkipToken_0053F310();
}

static inline void ReadInt(int32_t* value)
{
    sscanf(g_ScriptCursor_0075B0E0, "%d", value);
    TextScript_SkipToken_0053F310();
}

static inline bool Is(const char* word, const char* name)
{
    return strcmp(word, name) == 0;
}

static inline float CosOfDegrees(float degrees)
{
    float radians = (float)((double)degrees * 3.1415927410125732 / 180.0);
    return (float)cos(radians);
}

// A setting that is just stored: its name and where it goes in PlayerConfig_t.
struct PlainSetting {
    const char* name;
    uint32_t offset;
};

static const PlainSetting kFloatSettings[] = {
    {"PUNCHTIMER", 0x0},
    {"CRAWL2CAM_DUR", 0x3CC},
    {"CRAWL2CAM_SMOOTH", 0x3D0},
    {"CRAWL2CAM_HEADOFF", 0x3D4},
    {"MELEE_ATTACK_HORIZ_ANG_PED", 0x3D8},
    {"MELEE_ATTACK_VERT_ANG_PED", 0x3DC},
    {"MELEE_FIST_START_TIME", 0x3E0},
    {"MELEE_BLADE1_START_TIME", 0x3E4},
    {"MELEE_BEATER1_START_TIME", 0x3E8},
    {"MELEE_BEATER2_START_TIME", 0x3EC},
    {"PLAYERCOMBO3FIST_STOP", 0x464},
    {"PLAYER_QUICK1_DAMAGE_MULT", 0x474},
    {"GROUND_ATTACK_MULT", 0x478},
    {"ZOOMHEAD_CAM_DIST", 0x480},
    {"ZOOMHEAD_CAM_ANGLE", 0x484},
    {"ZOOMHEAD_CAM_DURATION", 0x488},
    {"ZOOMHEAD_REPEAT_DUR", 0x500},
    {"ZOOMHEAD_SAFEZONE_DUR", 0x504},
    {"ZOOMHEAD_RAND_TRIG", 0x508},
    {"ZOOMHEAD_START_DELAY", 0x50C},
    {"SELECT_ROT_TIME", 0x53C},
    {"SELECT_ANIM_TIME", 0x540},
};

static const PlainSetting kIntSettings[] = {
    {"ZOOMHEAD_ENABLED", 0x47C},
    {"ZOOMHEAD_FLASH", 0x4D0},
    {"ZOOMHEAD_DRUGGED", 0x4D4},
    {"ZOOMHEAD_FISHEYE", 0x4D8},
    {"ZOOMHEAD_PAUSED", 0x4DC},
    {"ZOOMHEAD_CAM_ROT", 0x4E0},
    {"ZOOMHEAD_LIGHT", 0x4E4},
    {"ZOOMHEAD_RUMBLE", 0x4E8},
    {"ZOOMHEAD_ROT_NUM", 0x4EC},
    {"ZOOMHEAD_AUDIO_2", 0x510},
    {"SHOUT_THRESHOLD", 0x544},
};

// Settings of several floats in a row.
struct VectorSetting {
    const char* name;
    uint32_t offset;
    int32_t count;
};

static const VectorSetting kVectorSettings[] = {
    {"BLOCKFIST", 0x3F0, 4},  // rows of damageMultipliers; the fifth column is not in the script
    {"BLOCKBEAT1", 0x404, 4},
    {"BLOCKBEAT2", 0x418, 4},
    {"BLOCKBLADE1", 0x42C, 4},
    {"HOLSTER_BACK_QUAD", 0x52C, 4},
    {"HOLSTER_BACK_TRAN", 0x51C, 3},
};

// Melee timing of a weapon class: a class name, then 2 or 3 animation frames. They are stored as
// seconds, at `offset` in WeaponClassConfig_t.
static const VectorSetting kFrameSettings[] = {
    {"HardHitMinCharge", 0x20, 3},
    {"ComboWindowFrame", 0x40, 2},
    {"ComboWindowTime", 0x50, 2},
    {"ComboChainFrame", 0x60, 2},
    {"CollisionDelayQuick", 0x70, 3},
    {"CollisionDelayHard", 0x80, 3},
    {"RestartTime", 0x90, 3},
    {"QuickBlending", 0xA0, 3},
    {"ChainBlending", 0xB0, 3},
};

template <class Setting, size_t N>
static inline const Setting* FindSetting(const Setting (&settings)[N], const char* name)
{
    for (const Setting& setting : settings) {
        if (Is(name, setting.name)) {
            return &setting;
        }
    }
    return nullptr;
}

// Reads a weapon class name and `count` floats (the rest of `values` becomes 0).
// Returns the class, 5 when its name is unknown.
static inline int32_t ReadClassValues(Vec4* values, int32_t count)
{
    char className[64];
    ReadWord(className);
    *values = {0.0f, 0.0f, 0.0f, 0.0f};
    ReadFloat(&values->x);
    ReadFloat(&values->y);
    if (count == 3) {
        ReadFloat(&values->z);
    }
    return PlayerConfig_t_ParseWeaponClass_00570140(className);
}

// The four floats at `offset` in the settings of a weapon class.
static inline Vec4* ClassValues(PlayerConfig_t* self, int32_t weaponClass, uint32_t offset)
{
    return &AT(Vec4, self, 8 + weaponClass * 0xC0 + offset);
}

// Binds the key called `keyName` to an action. Unknown actions are ignored.
// Original bug: only the first 32 key indices have an entry in the table, but the index can be
// up to 255 (an unknown name); whatever lies behind the table is then used.
static inline void BindKey(PlayerConfig_t* self, int32_t action, const char* keyName, int32_t mode)
{
    if (action < kNumActions) {
        int32_t key = PlayerConfig_t_FindKeyByName_00570040(keyName);
        PlayerConfig_t_BindAction_0056FFE0(self, action, g_KeyButtonBits_006B17D8[key], mode);
    }
}

// KEY action 0 | key | key AND key AND key ... | key OR key OR key ...
static void ReadKeyBinding(PlayerConfig_t* self)
{
    char word[128];
    int32_t action = PlayerConfig_t_ParseActionName_005700A0();
    ReadWord(word);
    if (Is(word, "0")) {
        if (action < kNumActions) {
            PlayerConfig_t_BindAction_0056FFE0(self, action, 0, 0);
        }
        return;
    }
    BindKey(self, action, word, 0);

    // Look at the next word without moving on: it may belong to the next command.
    const char* joiner = "";
    int32_t mode = 0;
    sscanf(g_ScriptCursor_0075B0E0, "%s", word);
    if (Is(word, "AND")) {
        joiner = "AND";
        mode = 1;
    }
    if (Is(word, "OR")) {
        joiner = "OR";
        mode = 2;
    }
    while (Is(word, joiner)) {
        ReadWord(word);  // the joiner
        ReadWord(word);  // the key
        BindKey(self, action, word, mode);
        sscanf(g_ScriptCursor_0075B0E0, "%s", word);
    }
}

// Reads two animation speeds given as durations; anything not above 0 becomes speed 1.
static inline void ReadComboSpeeds(float* first, float* second)
{
    ReadFloat(first);
    ReadFloat(second);
    *first = 0.0f < *first ? (float)(1.0 / *first) : 1.0f;
    *second = 0.0f < *second ? (float)(1.0 / *second) : 1.0f;
}

// SET name value...
static void ReadSetting(PlayerConfig_t* self)
{
    char name[128];
    ReadWord(name);

    if (const PlainSetting* setting = FindSetting(kFloatSettings, name)) {
        ReadFloat(&AT(float, self, setting->offset));
    } else if (const PlainSetting* setting = FindSetting(kIntSettings, name)) {
        ReadInt(&AT(int32_t, self, setting->offset));
    } else if (const VectorSetting* setting = FindSetting(kVectorSettings, name)) {
        for (int32_t i = 0; i < setting->count; i++) {
            ReadFloat(&AT(float, self, setting->offset + i * 4));
        }
    } else if (const VectorSetting* setting = FindSetting(kFrameSettings, name)) {
        Vec4 frames;
        int32_t weaponClass = ReadClassValues(&frames, setting->count);
        if (weaponClass != kNumWeaponClasses) {
            Vec4 seconds;
            VectorDivide_004AFA00(&seconds, &frames, 30.0f);
            Vec4_t_Set_00414BF0(ClassValues(self, weaponClass, setting->offset), &seconds);
        }
    } else if (Is(name, "StartChargeFrame") || Is(name, "HardHitFrame")) {
        // As above, but the original copies the result in place, without the call.
        Vec4 frames;
        int32_t weaponClass = ReadClassValues(&frames, 3);
        if (weaponClass != kNumWeaponClasses) {
            Vec4 seconds;
            VectorDivide_004AFA00(&seconds, &frames, 30.0f);
            *ClassValues(self, weaponClass, Is(name, "StartChargeFrame") ? 0x30 : 0x10) = seconds;
        }
    } else if (Is(name, "HardHitTimer")) {
        Vec4 times;  // already in seconds
        int32_t weaponClass = ReadClassValues(&times, 3);
        if (weaponClass != kNumWeaponClasses) {
            *ClassValues(self, weaponClass, 0x0) = times;
        }
    } else if (Is(name, "PUNCHTIMEOUT____WHAT???")) {
        int32_t value = 0;
        ReadInt(&value);
        AT(bool, self, 0x3C8) = value != 0;
    } else if (Is(name, "PUNCHTIMEOUT")) {
        int32_t value = 0;
        ReadInt(&value);
        AT(bool, self, 0x4) = value != 0;
    } else if (Is(name, "ZOOMHEAD_CAM_SELECT_ANG")) {
        // The test is on the angle in degrees, although -0.98 looks meant for its cosine.
        float* angle = &self->zoomHeadCamSelectCos;
        ReadFloat(angle);
        *angle = *angle > -0.9800000190734863 ? CosOfDegrees(*angle) : -1.0f;
    } else if (Is(name, "ZOOMHEAD_SOUND")) {
        ReadWord(self->zoomHeadSound);
    } else if (Is(name, "ZOOMHEAD_CAM_SHAKE")) {
        ReadFloat(&self->zoomHeadShakeX);
        ReadFloat(&self->zoomHeadShakeY);
        ReadFloat(&self->zoomHeadShakeZ);
        if (self->zoomHeadShakeX == 0.0f && self->zoomHeadShakeY == 0.0f && self->zoomHeadShakeZ == 0.0f) {
            self->zoomHeadShakeX = 3.4028234663852886e+38f;  // no shake
        }
    } else if (Is(name, "BLOCK_RADIUS")) {
        float radius = 0.0f;
        ReadFloat(&radius);
        AT(float, self, 0x470) = (float)((double)radius * radius);
    } else if (Is(name, "BLOCK_ANGLE")) {
        float* angle = &AT(float, self, 0x468);
        ReadFloat(angle);
        AT(float, self, 0x46C) = CosOfDegrees(*angle);
    } else if (Is(name, "PLAYERCOMBO2")) {
        ReadComboSpeeds(&AT(float, self, 0x454), &AT(float, self, 0x458));
    } else if (Is(name, "PLAYERCOMBO3")) {
        ReadComboSpeeds(&AT(float, self, 0x45C), &AT(float, self, 0x460));
    }
}

// Reads the player settings from the script: KEY and SET commands up to <END>. Any other word is
// skipped.
// @fn 0x0053F220 void()
extern "C" void PlayerConfig_ReadScript_0053F220()
{
    PlayerConfig_t* config = &g_PlayerConfig_0076E608;
    PlayerConfig_t_ClearBindings_00570000(config);

    ReadWord(g_ScriptToken_0075A448);
    while (!Is(g_ScriptToken_0075A448, "<END>")) {
        if (Is(g_ScriptToken_0075A448, "KEY")) {
            ReadKeyBinding(config);
        } else if (Is(g_ScriptToken_0075A448, "SET")) {
            ReadSetting(config);
        }
        ReadWord(g_ScriptToken_0075A448);
    }
}

// ---------------------------------------------------------------------------------------------
// Free aim

struct AimHit {
    CPed* ped;
    int32_t boneId;
    float distance;
};

static inline CWeapon* AimWeapon(FreeAim_t* self)
{
    return AT(CWeapon*, self, 0x60);
}

static inline const Vec4* Row(const Matrix* matrix, int row)
{
    return (const Vec4*)matrix->m[row];
}

static inline const Matrix* MatrixOf(const void* entity)
{
    return &((Clump_t*)((const CEntity*)entity)->clump)->rootFrame->local;
}

static inline const Matrix* UpdatedWorldMatrix(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &frame->world;
}

// The next ped of the walk whose cursor is g_PedListCursor, null at the end.
static inline CPed* NextPed()
{
    LinkedListNode_t* node = g_PedListCursor_00758840;
    if (node == nullptr) {
        return nullptr;
    }
    CPed* ped = (CPed*)node->data;
    g_PedListCursor_00758840 = node->next;
    return ped;
}

// How directly the weapon's owner faces a ped: the cosine of the angle, ignoring height.
static inline float FacingCosine(FreeAim_t* self, const CPed* ped)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, Row(MatrixOf(ped), 3), Row(MatrixOf(AimWeapon(self)->ped), 3));
    Vec4 toPed = {offset.x, 0.0f, offset.z, offset.w};
    Vec3Normalise_0041A840(&toPed);
    return Vec3_Dot_0060D8E0(&toPed, Row(MatrixOf(AimWeapon(self)->ped), 2));
}

// Whether a newly hit ped goes before one already in the list: the nearer one for guns, for melee
// weapons the one faced more directly or the player's current target.
static inline bool GoesBefore(FreeAim_t* self, CPed* ped, float distance, const AimHit* other)
{
    if (CWeapon_GetClass_00603490(AimWeapon(self)) == kWeaponAmmo) {
        return other->distance > distance;
    }
    CWeapon* weapon = AimWeapon(self);
    if (CWeapon_GetClass_00603490(weapon) != kWeaponMelee && CWeapon_GetClass_00603490(weapon) != kWeaponMeleeKick) {
        return false;
    }
    float otherFacing = FacingCosine(self, other->ped);
    float facing = FacingCosine(self, ped);
    CEntity* owner = (CEntity*)AimWeapon(self)->ped;
    CPed* target = nullptr;
    if (owner->classFlags == kClassPlayer) {
        target = ((CPlayer*)owner)->target;
    }
    return otherFacing < facing || ped == target;
}

// Whether the aim passes through the player's own head, taken as a sphere just off the head bone.
static inline bool LineHitsPlayerHead(CPlayer* player, ColLine_t* line)
{
    const Matrix* head = UpdatedWorldMatrix(CPed_GetBoneNode_004F7E00((CPed*)player, kBoneHead));
    const Matrix* headAxes = UpdatedWorldMatrix(CPed_GetBoneNode_004F7E00((CPed*)player, kBoneHead));
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, Row(headAxes, 0), g_PlayerHeadOffset_006CE0E8);
    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&centre, &offset, Row(head, 3));

    ColSphere_t sphere;
    AT(Vec4, &sphere, 0x0) = centre;
    sphere.radius = g_PlayerHeadRadius_006CE0E4;
    sphere.radiusSq = (float)((double)g_PlayerHeadRadius_006CE0E4 * g_PlayerHeadRadius_006CE0E4);
    AT(Vec4, &sphere, 0x18) = centre;  // prevCentre
    return Line_TestSphere_004D7D00(line, &sphere) != 0;
}

// Follows the aim for `range` and finds the peds it hits, the best four in order. *count becomes
// their number (at most 3 for a gun) and *distance how far the last counted one is; on entry it is
// how far the shot gets. Notes a head within reach as the aim's target, and fades the player while
// his own body is in the way. Returns 1 when a ped was hit.
// @fn 0x005930D0 eax(ecx,s0,s1,s2)
extern "C" int32_t FreeAim_t_TraceTargets_005930D0(FreeAim_t* self, int32_t* count, float range, float* distance)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    Vec4 start = AT(Vec4, self, 0x64);
    if (10000.0f < *distance) {
        *distance = 10000.0f;
    }
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, (const Vec4*)&self->direction, range);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &start, &offset);
    ColLine_t aim;
    CopyStruct48_00494630(&line, ColLine_t_ColLine_t_00415CF0(&aim, &start, &end));

    *count = 0;
    int32_t found = 0;
    // The original clears only the peds; bone and distance of an empty first entry are left over
    // from `aim` and never pass the head test below.
    AimHit hits[kMaxAimHits] = {};

    g_PedListCursor_00758840 = g_PedList_00758838;
    for (CPed* ped = NextPed(); ped != nullptr; ped = NextPed()) {
        if ((((CEntity*)ped)->flags & 0x11) == 0) {
            continue;
        }
        if ((ped->pedFlags & 0x80000000u) != 0 || (ped->pedFlags & 0x10) != 0 || (ped->flags308 & 1) != 0) {
            continue;
        }
        if (!(0.0f <= ((CEntity*)ped)->health)) {
            continue;
        }
        int32_t boneId;
        if (FreeAim_t_GetShotTarget_00592F60(self, ped, &line, distance, &boneId) == 0) {
            continue;
        }

        for (int32_t i = 0; i < kMaxAimHits; i++) {
            if (hits[i].ped != nullptr) {
                if (!GoesBefore(self, ped, *distance, &hits[i])) {
                    continue;
                }
                for (int32_t j = kMaxAimHits - 1; j > i; j--) {
                    hits[j] = hits[j - 1];
                }
            }
            hits[i].boneId = boneId;
            hits[i].distance = *distance;
            hits[i].ped = ped;
            break;
        }
    }

    for (int32_t i = 0; i < kMaxAimHits; i++) {
        if (i == 0 && g_HeadExplodeRange_006991C0 > hits[0].distance && hits[0].boneId == kBoneHead &&
            0.0f < ((CEntity*)hits[0].ped)->health) {
            AT(bool, self, 0x78) = true;  // aims at a head
            self->target = hits[0].ped;
        }
        if (hits[i].ped != nullptr) {
            *count += 1;
            *distance = hits[i].distance;
            found = 1;
            if (CWeapon_GetClass_00603490(AimWeapon(self)) == kWeaponAmmo && *count >= kMaxCountedAimHits) {
                break;
            }
        }
    }

    CPlayer* player = g_Player_00789490;
    bool playerInTheWay = false;
    if (player != nullptr && CPlayer_IsFreeAiming_00599290(player)) {
        int32_t hitBone;
        playerInTheWay = CPed_TestHitZones_004F9C30((CPed*)player, 0, &line, &hitBone, 0) != 0 ||
                         LineHitsPlayerHead(player, &line);
    }
    FreeAim_t_SetPlayerFaded_0042D516(self, playerInTheWay);
    return found;
}
