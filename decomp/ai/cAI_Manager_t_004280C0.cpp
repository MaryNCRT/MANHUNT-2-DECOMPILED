// Mixed AI code: the defaults of a task's data block, the hearing of sounds (cAI_SoundManager_t),
// and the parts of cAI_Manager_t that load the search settings, define the CoverSeek goal, hand out
// help requests and play the hunters' gestures.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/crt.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAI_GoalDefinition_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAI_SoundManager_t.h"

enum {
    PHRASE_NONE = 0x45,  // defaults in the task data
    ANIM_PURPOSE_NONE = 0x22,
    LEVEL_NONE = 9,

    VOLUME_NONE = 9,
    SOUNDS_PER_BUFFER = 32,
    MAX_DEAD_IDS = 32,
    MAX_HELP_REQUESTS = 8,

    PLAYER_ID = 2,
    FIRST_HUNTER_ID = 6,  // hunter index 0 is AI identifier 6

    GOAL_COVER_SEEK = 0x0F,
    SCRIPT_OK = 1,
    SCRIPT_FAILED = -1,

    GESTURE_ANIM_NONE = 0x820,
    GESTURE_IDLE = 9,  // CPedBodyAnim_t::currentState, two states that play a gesture
    GESTURE_IDLE_2 = 10,
    PED_FLAGS_NO_GESTURE = 0xC0000,  // CPed::pedFlags
    AUTO_PED_FLAG_800 = 0x800,       // CAutoPed::autoPedFlags

    MAX_STRING = 0x100,
    MAX_WORD = 268,
};

enum SoundType {
    SOUND_FIRE_BUTTON_TEST = 0x00,
    SOUND_SNEAKING = 0x01,
    SOUND_WALKING = 0x02,
    SOUND_RUNNING = 0x03,
    SOUND_SPRINTING = 0x04,
    SOUND_FALL_LAND = 0x05,
    SOUND_JUMP_LAND = 0x06,
    SOUND_GUN_SHOT = 0x07,
    SOUND_GUN_SHOT_SILENCED = 0x08,
    SOUND_ALARM = 0x09,
    SOUND_ALERT_OTHERS_VERY_HIGH = 0x0A,
    SOUND_ALERT_OTHERS_HIGH = 0x0B,
    SOUND_ALERT_OTHERS_MEDIUM = 0x0C,
    SOUND_ALERT_OTHERS_LOW = 0x0D,
    SOUND_ALERT_OTHERS_VERY_LOW = 0x0E,
    SOUND_ALERT_OTHERS_SILENT = 0x0F,
    SOUND_EXECUTION_MEDIUM = 0x10,
    SOUND_EXECUTION_LOW = 0x11,
    SOUND_EXECUTION_VERY_LOW = 0x12,
    SOUND_LURE_EXPLOSION = 0x13,
    SOUND_LURE_BREAK_WINDOW = 0x14,
    SOUND_LURE_SHOOTING_AT_ME = 0x15,
    SOUND_LURE_HIGH = 0x16,
    SOUND_LURE_MEDIUM = 0x17,
    SOUND_LURE_THROWN_MEDIUM = 0x18,
    SOUND_LURE_LOW = 0x19,
    SOUND_LURE_THROWN_LOW = 0x1A,
    SOUND_LURE_VERY_LOW = 0x1B,
    SOUND_DOOR_BANG = 0x1C,
    SOUND_MELEE_SWIPE = 0x1D,
    SOUND_SPEECH = 0x1E,
    SOUND_SLIDING_DOOR = 0x1F,
    SOUND_NONE = 0x21,
};

// What the AI does with one type of sound, from INTERESTING_SOUNDS.
struct InterestingSound {
    int32_t volume;       // VOLUME_NONE = not heard
    int32_t secondLevel;  // second level word of the settings line (?)
    int32_t flag;         // true or false in the settings line
};
MH2_SIZE(InterestingSound, 0xC);

// One sound that was made. There are two buffers of 32: one being read, one being filled.
struct SoundRecord {
    int32_t type;
    int32_t sourceId;  // AI id, 0 = only a position
    Vec4 position;
    int32_t isFriendly;  // for the leader last asked about: not made by an enemy
    int32_t isWeaponSound;
    int32_t tag;
    int32_t isType13To1B;    // (?)
    int32_t isType13_18_1A;  // (?)
    int32_t weaponTarget;    // weapon sounds only
};
MH2_SIZE(SoundRecord, 0x30);

struct SoundTypeName {
    const char* name;
    int32_t type;
};

extern "C" {
extern CAutoPed* g_AiPeds_006E5A70[];        // by AI id
extern AIEntity_t* g_AiEntities_006E5B74[];  // by AI id
extern AIEntity_t* g_PlayerAiEntity_006E5B7C;
extern uint8_t g_AiUniqueIdManager_006E7250[];
extern uint32_t g_AiFrameCounter_0075F71C;
extern float g_HelpRequestMaxDistSq_00687204;  // 2500 (50 units)
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern String_t g_GlobalDataFolder_0075961C;
extern String_t g_SoundVolumesFileName_007595C4;
extern int16_t g_006900F4;  // flags in the table entries of the body states 9 and 10 (?)
extern int16_t g_0069010C;

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const Vec4* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x00415C60 st0(ecx,s0)
float Vec3DistanceSquared_00415C60(const Vec4* self, const Vec4* other);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const Vec4* a, float scale);

// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00414D40 void(ecx,s0,s1)
void ColLine_t_Set_00414D40(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x0042DFF0 void(ecx,s0)
void ColLine_t_SetStart_0042DFF0(ColLine_t* self, const Vec4* start);
// @abi 0x0042E020 void(ecx,s0)
void ColLine_t_SetEnd_0042E020(ColLine_t* self, const Vec4* end);
// @abi 0x004D5630 eax(ecx)
int32_t ColLine_t_TestWorld_004D5630(ColLine_t* self);
// @abi 0x004D56C0 eax(ecx,s0,s1)
int32_t ColLine_t_HitWorldClosest_004D56C0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);

// @abi 0x005B6F40 eax(s0)
const String_t* ReturnArgument_005B6F40(const String_t* string);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(const String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FE050 eax(ecx,s0)
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);

// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x0053B6F0 void(ecx,s0)
void CIniFileHandler_ReadCString_0053B6F0(CIniFileHandler* self, char* text);
// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);

// @abi 0x007AF650 void(ecx)
void cAI_SoundManager_t_SwapSoundBuffers_007AF650(cAI_SoundManager_t* self);
// @abi 0x00429540 void(ecx)
void cAI_SoundManager_t_ResetHeardSound_00429540(cAI_SoundManager_t* self);
// @abi 0x00429590 eax(ecx,s0)
int32_t cAI_SoundManager_t_GetVolumeForDistance_00429590(cAI_SoundManager_t* self, float distance);
// @abi 0x004295D0 st0(ecx,s0,s1)
float cAI_SoundManager_t_GetVolumeRemaining_004295D0(cAI_SoundManager_t* self, int32_t volume, float distance);
// @abi 0x00429C60 eax(ecx,s0)
int32_t cAI_SoundManager_t_MarkNonEnemySounds_00429C60(cAI_SoundManager_t* self, AIEntity_t* listener);
// @abi 0x00429D50 st0(ecx,s0,s1)
float cAI_SoundManager_t_GetLoudestSoundVolume_00429D50(cAI_SoundManager_t* self, int32_t sourceId,
                                                        const Vec4* position);
// @abi 0x007AF80C eax(s0,s1)
int32_t CanSeeSoundSource_007AF80C(AIEntity_t* aiEntity, int32_t sourceId);

// @abi 0x00411442 eax(s0)
word_t CEntity_GetAiIdentifier_00411442(CEntity* entity);
// @abi 0x004F9A80 eax(ecx)
const Vec4* CPed_GetHeadBonePosition_004F9A80(CPed* self);
// @abi 0x0051D480 eax(ecx)
GraphNode_t* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);
// @abi 0x0051D850 void(ecx,s0:b)
void CAutoPed_RaiseAlertLevelByte_0051D850(CAutoPed* self, uint8_t level);
// @abi 0x0041A3D0 eax(ecx)
int32_t GraphNode_t_IsDark_0041A3D0(GraphNode_t* self);
// @abi 0x00474020 eax(ecx)
int32_t PedCondition_t_IsTimedStateActive_00474020(PedCondition_t* self);
// @abi 0x00420830 void(ecx,s0)
void AIEntity_t_SetGestureActive_00420830(AIEntity_t* self, int32_t active);
// @abi 0x00420880 void(ecx)
void AIEntity_t_KeepGestureAlive_00420880(AIEntity_t* self);
// @abi 0x00421170 eax(ecx)
word_t AIEntity_t_IsInAlertState3_00421170(AIEntity_t* self);
// @abi 0x007AD6F0 eax(ecx)
int32_t AIEntity_t_HasSightStateFlag_007AD6F0(AIEntity_t* self);

// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x0048CAB0 void(ecx,s0)
void CPedBodyAnim_t_SetStateIdle1_0048CAB0(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested);
// @abi 0x004AE400 eax(ecx,s0)
int32_t CPedBodyAnim_t_FindAnimIndexByName_004AE400(CPedBodyAnim_t* self, const char* name);

// @abi 0x00430260 eax(s0)
cAI_GoalDefinition_t* CreateGoalDefinition_00430260(int32_t sourceLine);
// @abi 0x00430280 eax(s0)
int32_t ScriptLevelToAiLevel_00430280(int32_t scriptLevel);
// @abi 0x00413520 void(ecx,s0)
void cAI_GoalDefinition_t_SetName_00413520(cAI_GoalDefinition_t* self, const char* name);
// @abi 0x005CA640 void(ecx,s0)
void Texture_t_SetD3DTexture_005CA640(cAI_GoalDefinition_t* self, word_t type);  // shared code, sets +2C
// @abi 0x0041CD90 void(ecx,s0)
void cAI_GoalDefinition_t_SetName30_0041CD90(cAI_GoalDefinition_t* self, const char* name);
// @abi 0x0043A970 void(ecx,s0)
void cAI_GoalDefinition_t_SetMemberName_0043A970(cAI_GoalDefinition_t* self, const char* name);
// @abi 0x007C6A70 void(ecx,s0)
void cAI_GoalDefinition_t_SetCommandContactLevel_007C6A70(cAI_GoalDefinition_t* self, int32_t level);
// @abi 0x007C6AC0 void(ecx,s0)
void cAI_GoalDefinition_t_SetCommandDuration_007C6AC0(cAI_GoalDefinition_t* self, int32_t duration);
// @abi 0x007C6B20 void(ecx,s0)
void cAI_GoalDefinition_t_SetCommandAreaId_007C6B20(cAI_GoalDefinition_t* self, int32_t areaId);

// @abi 0x00418130 eax(s0:b)
int32_t cAI_Manager_t_IsHunterHoldingTwoHandedGun_00418130(uint8_t hunterIndex);
// @abi 0x0042F610 al(ecx,s0)
uint8_t cAI_Manager_t_GetDeadEntityIds_0042F610(cAI_Manager_t* self, int32_t* ids);
// @abi 0x0042F890 void(ecx,s0)
void cAI_Manager_t_AddGoal_0042F890(cAI_Manager_t* self, cAI_GoalDefinition_t* goal);
// @abi 0x0042FC40 void(ecx,s0:b)
void cAI_Manager_t_ClearGesture_0042FC40(cAI_Manager_t* self, uint8_t index);
// @abi 0x0042FE00 void(ecx,s0:b)
void cAI_Manager_t_SetRequestClaimed_0042FE00(cAI_Manager_t* self, uint8_t index);
// @abi 0x0042FE30 void(ecx,s0)
void cAI_Manager_t_ClearHelperCandidate_0042FE30(cAI_Manager_t* self, int32_t helperId);
// @abi 0x004327A0 void(ecx,s0:b,s1)
void cAI_Manager_t_PlayGestureSpeech_004327A0(cAI_Manager_t* self, uint8_t gestureIndex, int32_t entityId);
// @abi 0x004A2E50 eax(ecx,s0:b,s1)
int32_t cAI_Manager_t_GetGestureAnim_004A2E50(cAI_Manager_t* self, uint8_t index, int32_t* noAnimFound);
// @abi 0x007B5040 eax(ecx,s0:b,s1)
int32_t cAI_Manager_t_AdvanceGesture_007B5040(cAI_Manager_t* self, uint8_t index, int32_t* noAnimFound);
// @abi 0x0045F600 void(ecx,s0)
void cAI_UniqueIdManager_t_ReportFinished_0045F600(void* self, int32_t id);
}

// The matrix of the entity's root frame: forward at +60, position at +70.
static uint8_t* EntityFrame(const CEntity* entity)
{
    return AT(uint8_t*, entity->clump, 0);
}

static const Vec4* EntityPosition(const CEntity* entity)
{
    return &AT(const Vec4, EntityFrame(entity), 0x70);
}

static InterestingSound* InterestingSounds(cAI_SoundManager_t* self)
{
    return &AT(InterestingSound, self, 0x28);
}

static SoundRecord* GetReadRecord(cAI_SoundManager_t* self, int32_t index)
{
    return &AT(SoundRecord, self, 0x1F0) + self->readBuffer * SOUNDS_PER_BUFFER + index;
}

// Like the original this does not check for VOLUME_NONE, which reads past the five distances (it
// gives the volume of the first interesting sound, taken as a float).
static float DistanceOfVolume(cAI_SoundManager_t* self, int32_t volume)
{
    return AT(float, self, 0x04 + volume * 4);
}

// ---- AITaskParams_t ----

// Fills the data block of a task with the defaults for its type.
// @fn 0x004280C0 void(ecx)
extern "C" void AITaskParams_t_ResetData_004280C0(AITaskParams_t* self)
{
    void* data = self->data;
    switch (self->type) {
    case 0x01:
    case 0x0B:
        AT(int32_t, data, 0x00) = 0;
        AT(int32_t, data, 0x04) = 0;
        break;
    case 0x03:
        AT(int32_t, data, 0x00) = 0;
        AT(int32_t, data, 0x04) = 1;
        AT(int32_t, data, 0x08) = 1;
        break;
    case 0x04:
        AT(int32_t, data, 0x00) = 0;
        AT(int32_t, data, 0x04) = 1;
        break;
    case 0x05:
        AT(int32_t, data, 0x00) = 0;
        AT(int32_t, data, 0x04) = 0;
        AT(int32_t, data, 0x08) = 1;
        AT(float, data, 0x0C) = 0.0f;
        break;
    case 0x06:
    case 0x07:
    case 0x09:
    case 0x11:
    case 0x17:
        AT(int32_t, data, 0x00) = 0;
        break;
    case 0x08:
        AT(int32_t, data, 0x00) = 0;
        AT(float, data, 0x04) = 0.0f;
        AT(int32_t, data, 0x08) = 0;
        break;
    case 0x0A:
        AT(int32_t, data, 0x00) = 0;
        AT(int32_t, data, 0x04) = 3;
        break;
    case 0x0C:
        AT(int32_t, data, 0x00) = 0;
        AT(int32_t, data, 0x04) = 0;
        AT(int32_t, data, 0x08) = 1;
        break;
    case 0x0D:
        AT(int32_t, data, 0x00) = 0;
        AT(int32_t, data, 0x04) = 0;
        AT(int32_t, data, 0x08) = 0;
        AT(int32_t, data, 0x0C) = 0;
        AT(float, data, 0x10) = 0.0f;
        AT(int32_t, data, 0x14) = 0;
        break;
    case 0x0E:  // animation
        AT(int32_t, data, 0x00) = ANIM_PURPOSE_NONE;
        AT(int32_t, data, 0x04) = 3;  // wait mode
        AT(int32_t, data, 0x08) = ANIM_PURPOSE_NONE;
        AT(int32_t, data, 0x0C) = 0;
        AT(int32_t, data, 0x10) = PHRASE_NONE;
        AT(int32_t, data, 0x14) = 0;  // animation data
        break;
    case 0x0F:  // phrase
        AT(int32_t, data, 0x00) = PHRASE_NONE;
        AT(int32_t, data, 0x04) = 3;
        AT(int32_t, data, 0x08) = 0;
        AT(int32_t, data, 0x0C) = LEVEL_NONE;
        AT(uint8_t, data, 0x10) = 0xFF;
        break;
    case 0x10:
        AT(int32_t, data, 0x00) = LEVEL_NONE;
        break;
    case 0x12:
        AT(int32_t, data, 0x00) = 0;
        AT(int32_t, data, 0x04) = 0;
        AT(int32_t, data, 0x08) = 0;
        AT(int32_t, data, 0x0C) = 0;
        AT(uint8_t, data, 0x10) = 0;
        AT(int32_t, data, 0x14) = LEVEL_NONE;
        AT(int32_t, data, 0x18) = 0;
        AT(float, data, 0x1C) = 0.0f;
        AT(int32_t, data, 0x24) = 1;
        AT(int32_t, data, 0x20) = 0;
        break;
    case 0x13:
        AT(int32_t, data, 0x00) = 0;
        AT(int32_t, data, 0x04) = 0;
        AT(int32_t, data, 0x08) = 1;
        AT(int32_t, data, 0x0C) = 0;
        break;
    case 0x14:
        AT(int32_t, data, 0x00) = 4;
        AT(int32_t, data, 0x04) = LEVEL_NONE;
        AT(int32_t, data, 0x08) = 0;
        AT(int32_t, data, 0x0C) = 0;
        AT(int32_t, data, 0x10) = 0;
        AT(int32_t, data, 0x14) = 0;
        AT(uint8_t, data, 0x18) = 0;
        break;
    case 0x15:  // leaves +18 as it is
        AT(int32_t, data, 0x00) = 0;
        AT(int32_t, data, 0x04) = 0;
        AT(int32_t, data, 0x08) = 0;
        AT(int32_t, data, 0x0C) = 0;
        AT(int32_t, data, 0x10) = 1;
        AT(uint8_t, data, 0x14) = 0;
        AT(int32_t, data, 0x1C) = 0;
        AT(int32_t, data, 0x20) = 0;
        AT(float, data, 0x24) = 0.0f;
        AT(int32_t, data, 0x28) = 0;
        AT(int32_t, data, 0x2C) = LEVEL_NONE;
        AT(int32_t, data, 0x30) = 0;
        break;
    case 0x16:
        AT(int32_t, data, 0x00) = 0;
        AT(int32_t, data, 0x04) = 0;
        AT(int32_t, data, 0x08) = 0;
        AT(int32_t, data, 0x0C) = 0;
        AT(int32_t, data, 0x10) = 1;
        AT(uint8_t, data, 0x14) = 0;
        AT(int32_t, data, 0x18) = 0;
        AT(int32_t, data, 0x1C) = 0;
        AT(float, data, 0x20) = 0.0f;
        AT(int32_t, data, 0x24) = 0;
        AT(int32_t, data, 0x28) = 0;
        AT(int32_t, data, 0x2C) = LEVEL_NONE;
        AT(int32_t, data, 0x30) = LEVEL_NONE;
        break;
    }
}

// ---- cAI_SoundManager_t ----

// The sound type with this name, SOUND_NONE for an unknown one.
// @fn 0x007AF080 eax(s0)
extern "C" int32_t ParseSoundType_007AF080(const String_t* name)
{
    static const SoundTypeName soundTypes[] = {
        {"FIRE_BUTTON_TEST", SOUND_FIRE_BUTTON_TEST},
        {"SNEAKING", SOUND_SNEAKING},
        {"WALKING", SOUND_WALKING},
        {"RUNNING", SOUND_RUNNING},
        {"SPRINTING", SOUND_SPRINTING},
        {"FALL_LAND", SOUND_FALL_LAND},
        {"JUMP_LAND", SOUND_JUMP_LAND},
        {"GUN_SHOT", SOUND_GUN_SHOT},
        {"GUN_SHOT_SILENCED", SOUND_GUN_SHOT_SILENCED},
        {"LURE_EXPLOSION", SOUND_LURE_EXPLOSION},
        {"LURE_BREAK_WINDOW", SOUND_LURE_BREAK_WINDOW},
        {"LURE_SHOOTING_AT_ME", SOUND_LURE_SHOOTING_AT_ME},
        {"ALARM", SOUND_ALARM},
        {"ALERT_OTHERS_VERY_HIGH", SOUND_ALERT_OTHERS_VERY_HIGH},
        {"ALERT_OTHERS_HIGH", SOUND_ALERT_OTHERS_HIGH},
        {"ALERT_OTHERS_MEDIUM", SOUND_ALERT_OTHERS_MEDIUM},
        {"ALERT_OTHERS_LOW", SOUND_ALERT_OTHERS_LOW},
        {"ALERT_OTHERS_VERY_LOW", SOUND_ALERT_OTHERS_VERY_LOW},
        {"ALERT_OTHERS_SILENT", SOUND_ALERT_OTHERS_SILENT},
        {"LURE_HIGH", SOUND_LURE_HIGH},
        {"LURE_MEDIUM", SOUND_LURE_MEDIUM},
        {"LURE_THROWN_MEDIUM", SOUND_LURE_THROWN_MEDIUM},
        {"LURE_LOW", SOUND_LURE_LOW},
        {"LURE_THROWN_LOW", SOUND_LURE_THROWN_LOW},
        {"LURE_VERY_LOW", SOUND_LURE_VERY_LOW},
        {"EXECUTION_MEDIUM", SOUND_EXECUTION_MEDIUM},
        {"EXECUTION_LOW", SOUND_EXECUTION_LOW},
        {"EXECUTION_VERY_LOW", SOUND_EXECUTION_VERY_LOW},
        {"DOOR_BANG", SOUND_DOOR_BANG},
        {"MELEE_SWIPE", SOUND_MELEE_SWIPE},
        {"SPEECH", SOUND_SPEECH},
        {"SLIDING_DOOR", SOUND_SLIDING_DOOR},
    };
    for (const SoundTypeName& entry : soundTypes) {
        if (String_t_Equals_005FDA80(name, entry.name)) {
            return entry.type;
        }
    }
    return SOUND_NONE;
}

// How well the player hears a sound at this distance, in percent of how far walking carries. The
// steps of others are heard as if they were 8 units nearer.
static uint8_t GetPlayerHearingPercent(cAI_SoundManager_t* self, const SoundRecord* record, int32_t volume,
                                       float distance)
{
    if (record->type < SOUND_SNEAKING || record->type > SOUND_SPRINTING) {
        return 100;
    }
    float nearer = distance - 8.0f;
    if (nearer < 0.0f) {
        nearer = 0.0f;
    }
    float remaining = cAI_SoundManager_t_GetVolumeRemaining_004295D0(self, volume, nearer);
    if (remaining == -1.0f) {
        return 0;
    }
    float walkDistance = DistanceOfVolume(self, InterestingSounds(self)[SOUND_WALKING].volume);
    if (!(walkDistance > remaining)) {
        return 100;
    }
    float part = remaining / walkDistance;
    if (part == 0.0f) {
        return 0;
    }
    return (uint8_t)(int32_t)((double)part * 100.0);
}

// Once a frame: makes the sounds of the last frame the ones to read, and raises the alert level of
// every character that made a sound the player can hear.
// @fn 0x00429EF0 void(ecx)
extern "C" void cAI_SoundManager_t_Update_00429EF0(cAI_SoundManager_t* self)
{
    cAI_SoundManager_t_SwapSoundBuffers_007AF650(self);
    self->playerVolume = VOLUME_NONE;

    if (self->readCount == 0 || !g_PlayerAiEntity_006E5B7C) {
        return;
    }
    CAutoPed* player = g_AiPeds_006E5A70[g_PlayerAiEntity_006E5B7C->id];
    const Vec4* playerPosition = player ? EntityPosition(player) : nullptr;

    for (int32_t i = 0; i < self->readCount; i++) {
        SoundRecord* record = GetReadRecord(self, i);
        int32_t sourceId = record->sourceId;
        if (sourceId == 0 || sourceId == PLAYER_ID || record->type == SOUND_SPEECH) {
            continue;
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &record->position, playerPosition);
        const InterestingSound* sound = &InterestingSounds(self)[record->type];
        float distance = Vec3_Length_0060DA40(&offset);

        // Out of reach, unless it is by less than 8 units.
        int32_t volume = sound->volume;
        if (cAI_SoundManager_t_GetVolumeRemaining_004295D0(self, volume, distance) == -1.0f) {
            float nearer = distance - 8.0f;
            if (DistanceOfVolume(self, volume) < nearer) {
                continue;
            }
        }
        CAutoPed* source = g_AiPeds_006E5A70[sourceId];
        if (source) {
            CAutoPed_RaiseAlertLevelByte_0051D850(source, GetPlayerHearingPercent(self, record, volume, distance));
        }
    }
}

// Finds the most important sound of the last frame that an AI entity hears and leaves it in the
// heard... fields. A sound is masked by the loudest friendly one, and weakened by walls when its
// source is not in sight. Returns whether there is one. `useMasking` is AiHearing_t +0C (?).
// @fn 0x00429F60 eax(ecx,s0,s1)
extern "C" int32_t cAI_SoundManager_t_QueryHeardSound_00429F60(cAI_SoundManager_t* self, int32_t listenerId,
                                                               int32_t useMasking)
{
    if (self->readCount == 0) {
        return 0;
    }
    AIEntity_t* listener = g_AiEntities_006E5B74[listenerId];
    if (!cAI_SoundManager_t_MarkNonEnemySounds_00429C60(self, listener)) {
        return 0;
    }
    AT(int32_t, self, 0xDF8) = useMasking;
    cAI_SoundManager_t_ResetHeardSound_00429540(self);

    int32_t bestLevel = VOLUME_NONE;
    CAutoPed* ped = g_AiPeds_006E5A70[listener->id];
    const Vec4* position = ped ? EntityPosition(ped) : nullptr;  // the original does not survive null either
    Vec4 ears = *position;
    ears.y += 1.7f;

    float masking = cAI_SoundManager_t_GetLoudestSoundVolume_00429D50(self, listenerId, position);
    if (masking != -1.0f && AT(int32_t, self, 0xDF8) != 0) {
        // Down to the reach of the volume below.
        int32_t level = cAI_SoundManager_t_GetVolumeForDistance_00429590(self, masking);
        if (level == VOLUME_NONE || level == 0) {
            masking = -1.0f;
        } else {
            masking = DistanceOfVolume(self, (uint8_t)(level - 1));
        }
    }

    for (int32_t i = 0; i < self->readCount; i++) {
        SoundRecord* record = GetReadRecord(self, i);
        if (record->isWeaponSound && record->sourceId == listenerId) {
            continue;
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &record->position, position);
        const InterestingSound* sound = &InterestingSounds(self)[record->type];
        float distance = Vec3_Length_0060DA40(&offset);
        if (record->isWeaponSound) {
            float nearer = self->bspVolumeFilter[3];
            if (record->type == SOUND_ALERT_OTHERS_SILENT) {
                nearer = 0.0f;
            }
            distance = nearer >= distance ? 0.1f : distance - nearer;
        }

        // How much further the sound carries.
        float remaining = cAI_SoundManager_t_GetVolumeRemaining_004295D0(self, sound->volume, distance);
        if (remaining == -1.0f) {
            continue;
        }
        if (record->type == SOUND_ALERT_OTHERS_SILENT && remaining > 2.5f) {
            continue;
        }
        if (record->isType13To1B && !record->isFriendly && record->type == SOUND_LURE_HIGH &&
            self->volumeDistances[2] >= remaining) {
            remaining = self->volumeDistances[0];
        }
        if (masking != -1.0f) {
            remaining -= masking;
            if (remaining <= 0.0f) {
                continue;
            }
        }
        if (!CanSeeSoundSource_007AF80C(listener, record->sourceId)) {
            Vec4 source = record->position;
            source.y += 1.7f;
            ColLine_t_Set_00414D40(&self->line, &ears, &source);
            if (ColLine_t_TestWorld_004D5630(&self->line)) {
                float loss = self->bspVolumeFilter[0];
                if (record->type == SOUND_EXECUTION_MEDIUM || record->type == SOUND_EXECUTION_LOW ||
                    record->type == SOUND_EXECUTION_VERY_LOW) {
                    loss = self->bspVolumeFilter[1];
                } else if (record->isType13To1B) {
                    loss = self->bspVolumeFilter[2];
                }
                remaining -= loss;
                if (remaining <= 0.0f) {
                    continue;
                }
            }
        }

        int32_t secondLevel = sound->secondLevel;
        if (secondLevel == VOLUME_NONE) {
            continue;
        }
        int32_t level = cAI_SoundManager_t_GetVolumeForDistance_00429590(self, remaining);
        if (bestLevel != VOLUME_NONE && level <= bestLevel &&
            (level != bestLevel || secondLevel <= self->heardVolume)) {
            continue;
        }
        if (AT(int32_t, self, 0xDF8) == 0 && sound->flag != 0 && secondLevel > 0) {
            // The second level drops by one for every level the sound has lost on its way.
            int32_t maxLevel = AT(int32_t, self, 0xDFC);
            for (int32_t step = level; step <= maxLevel; step++) {
                if (step == sound->volume || secondLevel <= 0) {
                    break;
                }
                secondLevel--;
            }
            if (bestLevel != VOLUME_NONE && level <= bestLevel &&
                (level != bestLevel ||
                 (self->heardVolume != VOLUME_NONE && secondLevel <= self->heardVolume))) {
                continue;
            }
        }

        self->heardVolume = secondLevel;
        AT(float, self, 0xE0C) = distance;
        AT(int32_t, self, 0xE04) = record->sourceId;
        AT(const Vec4*, self, 0xE08) = &record->position;
        self->heardSoundFromWeapon = record->isWeaponSound;
        self->heardWeapon = record->weaponTarget;
        AT(int32_t, self, 0xE18) = record->tag;
        AT(int32_t, self, 0xE1C) = record->isType13_18_1A;
        bestLevel = level;
    }
    return self->heardVolume != VOLUME_NONE;
}

// ---- cAI_Manager_t: search settings ----

// Reads a key and a word; anything but "true" counts as false.
static int32_t ReadBool(String_t* key)
{
    char word[MAX_WORD];
    CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, key);
    CIniFileHandler_ReadCString_0053B6F0(&g_IniFileHandler_006ECD10, word);
    return strcmp(word, "true") == 0 ? 1 : 0;
}

static float ReadFloat(String_t* key)
{
    CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, key);
    float value = 0.0f;
    CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, &value);
    return value;
}

static int32_t ReadInt(String_t* key)
{
    CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, key);
    int32_t value = 0;
    CIniFileHandler_ReadInt_0053B6D0(&g_IniFileHandler_006ECD10, &value);
    return value;
}

// Reads the section "search_parameters", if there is one. Its values are taken in the order of the
// file; the keys do not matter. The fields seem to match cAI_SearchDetails_t: radius, light (percent
// in the file), restrict to area, two percentages, a time and one more flag (?).
// @fn 0x00430360 void(ecx)
extern "C" void cAI_Manager_t_LoadSearchParameters_00430360(cAI_Manager_t* self)
{
    AT(float, self, 0x5C) = 0.0f;
    AT(float, self, 0x60) = 0.0f;
    self->searchParametersLoaded = 0;
    AT(int32_t, self, 0x64) = 0;
    AT(int32_t, self, 0x68) = 0;
    AT(int32_t, self, 0x6C) = 0;
    AT(int32_t, self, 0x70) = 0;
    AT(int32_t, self, 0x74) = 0;

    String_t path;
    String_t_String_t_005FDE20(&path, ReturnArgument_005B6F40(&g_GlobalDataFolder_0075961C));
    String_t_AppendString_005FE050(&path, &g_SoundVolumesFileName_007595C4);
    CIniFileHandler_Open_0053BDE0(&g_IniFileHandler_006ECD10, &path, 0);

    String_t section;
    String_t_String_t_005FDDF0(&section, MAX_STRING);
    bool found = false;
    while (!found && CIniFileHandler_ReadSectionHeader_0053B0A0(&g_IniFileHandler_006ECD10, &section)) {
        found = String_t_Equals_005FDA80(&section, "search_parameters");
    }
    if (found) {
        String_t key;
        String_t_String_t_005FDDF0(&key, MAX_STRING);
        AT(float, self, 0x5C) = ReadFloat(&key);
        AT(float, self, 0x60) = ReadFloat(&key) / 100.0f;
        AT(int32_t, self, 0x64) = ReadBool(&key);
        AT(int32_t, self, 0x68) = ReadInt(&key);
        AT(int32_t, self, 0x6C) = ReadInt(&key);
        AT(int32_t, self, 0x70) = ReadInt(&key);
        AT(int32_t, self, 0x74) = ReadBool(&key);
        self->searchParametersLoaded = 1;
        CIniFileHandler_Close_0053AFA0(&g_IniFileHandler_006ECD10);
        String_t_Dtor_005FDB40(&key);
    } else {
        CIniFileHandler_Close_0053AFA0(&g_IniFileHandler_006ECD10);
    }
    String_t_Dtor_005FDB40(&section);
    String_t_Dtor_005FDB40(&path);
}

// ---- cAI_Manager_t: goals ----

// Defines a goal that makes a named member, or `memberCount` hunters, seek cover. A name together
// with a count above one is an error.
// @fn 0x004C9F50 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t cAI_Manager_t_DefineGoalCoverSeek_004C9F50(cAI_Manager_t* self, const char* goalName,
                                                              const char* memberName, int32_t level,
                                                              const char* name30, int32_t memberCount,
                                                              int32_t duration)
{
    if (strlen(goalName) == 0 || strlen(name30) == 0) {
        return SCRIPT_FAILED;
    }
    if (strlen(memberName) != 0 && memberCount > 1) {
        return SCRIPT_FAILED;
    }
    int32_t aiLevel = ScriptLevelToAiLevel_00430280(level);
    if (aiLevel == 0) {
        return SCRIPT_FAILED;
    }

    cAI_GoalDefinition_t* goal = CreateGoalDefinition_00430260(3026);
    cAI_GoalDefinition_t_SetName_00413520(goal, goalName);
    Texture_t_SetD3DTexture_005CA640(goal, GOAL_COVER_SEEK);
    cAI_GoalDefinition_t_SetMemberName_0043A970(goal, memberName);
    cAI_GoalDefinition_t_SetCommandContactLevel_007C6A70(goal, aiLevel);
    cAI_GoalDefinition_t_SetName30_0041CD90(goal, name30);
    cAI_GoalDefinition_t_SetCommandAreaId_007C6B20(goal, memberCount);
    cAI_GoalDefinition_t_SetCommandDuration_007C6AC0(goal, duration);
    cAI_Manager_t_AddGoal_0042F890(self, goal);
    return SCRIPT_OK;
}

// ---- cAI_Manager_t: help requests ----

// A hunter at `position` offers to help. If it was the nearest candidate for an open request in this
// or the last frame, it gets that request and the result is 1. Otherwise it becomes the candidate of
// every open request within reach that has no nearer one, and has to ask again.
// @fn 0x00431E90 eax(ecx,s0,s1)
extern "C" int32_t cAI_Manager_t_OfferHelp_00431E90(cAI_Manager_t* self, int32_t entityId, const Vec4* position)
{
    uint8_t numRequests = self->numHelpRequests;
    if (numRequests == 0) {
        return 0;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity || AT(uint8_t, entity, 0x22C) != 0) {
        return 0;
    }
    uint32_t lastFrame = g_AiFrameCounter_0075F71C;
    if (lastFrame > 0) {
        lastFrame--;
    }

    uint8_t open[MAX_HELP_REQUESTS];
    uint8_t numOpen = 0;
    for (uint8_t i = 0; i < numRequests; i++) {
        cAI_HelpRequest_t* request = &self->helpRequests[i];
        if (request->ownerId == 0 || request->helperId != 0) {
            continue;
        }
        if (request->frame >= lastFrame && request->candidateId == entityId) {
            request->helperId = entityId;
            cAI_Manager_t_SetRequestClaimed_0042FE00(self, i);
            request->candidateDistSq = 0.0f;
            request->candidateId = 0;
            request->frame = 0;
            cAI_Manager_t_ClearHelperCandidate_0042FE30(self, entityId);
            return 1;
        }
        open[numOpen++] = i;
    }

    for (uint8_t i = 0; i < numOpen; i++) {
        if (open[i] >= self->numHelpRequests) {
            continue;
        }
        cAI_HelpRequest_t* request = &self->helpRequests[open[i]];
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, position, (const Vec4*)&request->position);
        float distSq = Vec3_LengthSquared_0060DA30(&offset);
        if (g_HelpRequestMaxDistSq_00687204 < distSq) {
            continue;
        }
        if (request->frame < lastFrame || request->candidateDistSq > distSq) {
            request->candidateDistSq = distSq;
            request->candidateId = entityId;
            request->frame = g_AiFrameCounter_0075F71C;
        }
    }
    return 0;
}

// ---- cAI_Manager_t: gestures ----

static int32_t RandomAnim(int32_t first, int32_t last)
{
    return first + (int32_t)((uint32_t)Random_00401000() % (uint32_t)(last - first + 1));
}

// Whether the ped stands within 0.75 of a dead body: of its root, or of the points half and one and a
// half times as far from the head as the root is.
static bool IsNearDeadBody(cAI_Manager_t* self, const CPed* ped)
{
    int32_t deadIds[MAX_DEAD_IDS];
    uint8_t numDead = cAI_Manager_t_GetDeadEntityIds_0042F610(self, deadIds);
    const Vec4* position = EntityPosition(ped);
    for (uint8_t i = 0; i < numDead; i++) {
        CAutoPed* body = g_AiPeds_006E5A70[deadIds[i]];
        if (!body) {
            continue;
        }
        const Vec4* bodyPosition = EntityPosition(body);
        const Vec4* head = CPed_GetHeadBonePosition_004F9A80(body);
        Vec4 headToBody = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&headToBody, bodyPosition, head);
        if (Vec3DistanceSquared_00415C60(position, bodyPosition) < 0.5625f) {
            return true;
        }
        Vec4 legs;
        Vec3_Scale_0060D860(&legs, &headToBody, 1.5f);
        Vec3_Add_0060D800(&legs, &legs, head);
        if (Vec3DistanceSquared_00415C60(position, &legs) < 0.5625f) {
            return true;
        }
        Vec4 chest;
        Vec3_Scale_0060D860(&chest, &headToBody, 0.5f);
        Vec3_Add_0060D800(&chest, &chest, head);
        if (Vec3DistanceSquared_00415C60(position, &chest) < 0.5625f) {
            return true;
        }
    }
    return false;
}

// The animation of a hunter that faces a wall (?): by how far away the world is in front of it at
// head height, none if there is nothing within 100 units.
static int32_t ChooseAnimByDistanceAhead(CAutoPed* ped)
{
    if ((ped->classFlags & 0xF) != 0xF) {
        return GESTURE_ANIM_NONE;
    }
    float distance = 100.0f;
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);

    Vec4 startHeight = {0.0f, 1.6f, 0.0f, 0.0f};
    Vec4 start;
    VectorAdd_004308D0(&start, EntityPosition(ped), &startHeight);
    ColLine_t_SetStart_0042DFF0(&line, &start);

    Vec4 endHeight = {0.0f, 1.6f, 0.0f, 0.0f};
    uint8_t* frame = EntityFrame(ped);
    Vec4 ahead;
    Vec4 groundEnd;
    Vec4 end;
    const Vec4* scaled = VectorScale_00430900(&ahead, &AT(const Vec4, frame, 0x60), distance);
    const Vec4* sum = VectorAdd_004308D0(&groundEnd, &AT(const Vec4, frame, 0x70), scaled);
    VectorAdd_004308D0(&end, sum, &endHeight);
    ColLine_t_SetEnd_0042E020(&line, &end);

    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    if (!ColLine_t_HitWorldClosest_004D56C0(&line, &result, &distance)) {
        return GESTURE_ANIM_NONE;
    }
    int32_t animId = 0x85;
    if (distance < 1.6707631349563599) {
        animId = 0x83;
    } else if (distance < 3.6024041175842285) {
        animId = 0x84;
    }
    g_006900F4 = 0x80;  // cleared again by OnIdleEnd 0050DBD0
    g_0069010C = 0x80;
    return animId;
}

// Picks an animation for a gesture of a hunter, by what it holds and its condition;
// GESTURE_ANIM_NONE if there is none.
// @fn 0x004322A0 eax(ecx,s0:b,s1)
extern "C" int32_t cAI_Manager_t_ChooseGestureAnim_004322A0(cAI_Manager_t* self, uint8_t index, int32_t type)
{
    int32_t entityId = index + FIRST_HUNTER_ID;
    CAutoPed* ped = g_AiPeds_006E5A70[entityId];
    if (!ped) {
        return GESTURE_ANIM_NONE;
    }
    bool twoHanded = cAI_Manager_t_IsHunterHoldingTwoHandedGun_00418130(index) != 0;
    bool timedState = false;
    if (ped->aiTimers) {
        timedState = PedCondition_t_IsTimedStateActive_00474020((PedCondition_t*)ped->aiTimers) != 0;
    }
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (!entity) {
        return GESTURE_ANIM_NONE;
    }

    if (type == 0) {
        if (AIEntity_t_IsInAlertState3_00421170(entity) || !ped->perception ||
            !(AT(uint32_t, ped->perception, 0x00) & 0x100)) {
            return GESTURE_ANIM_NONE;
        }
        if (timedState) {
            return twoHanded ? RandomAnim(0xA0, 0xA2) : RandomAnim(0x9C, 0x9E);
        }
        return twoHanded ? RandomAnim(0xAF, 0xB1) : RandomAnim(0xA3, 0xA6);
    }

    switch (type) {
    case 1:
        return twoHanded ? RandomAnim(0xA0, 0xA2) : RandomAnim(0x9C, 0x9E);
    case 2:
        return 0x6F;
    case 3:
        return twoHanded ? RandomAnim(0x7D, 0x7E) : RandomAnim(0x7A, 0x7C);
    case 4:
    case 7:
        return twoHanded ? RandomAnim(0x78, 0x79) : RandomAnim(0x76, 0x77);
    case 5: {
        int32_t hasSightFlag = AIEntity_t_HasSightStateFlag_007AD6F0(entity);
        int32_t nextAnim = AT(int32_t, entity, 0x2A8);  // an animation asked for, used once
        if (nextAnim != GESTURE_ANIM_NONE) {
            AT(int32_t, entity, 0x2A8) = GESTURE_ANIM_NONE;
            return nextAnim;
        }
        if (hasSightFlag) {
            return ChooseAnimByDistanceAhead(ped);
        }
        if (!twoHanded) {
            return RandomAnim(0xA7, 0xAA);
        }
        return timedState ? RandomAnim(0xAD, 0xAE) : RandomAnim(0xAB, 0xAC);
    }
    case 6:
        return IsNearDeadBody(self, ped) ? 0x75 : RandomAnim(0x76, 0x77);
    default:
        return GESTURE_ANIM_NONE;
    }
}

// The scripted animation callback of a hunter that makes a gesture: keeps the animation playing,
// speaks the line when it starts, and goes on to the next gesture or stops when it ends.
// @fn 0x00433790 void(ecx,s0)
extern "C" void cAI_Manager_t_UpdateGesture_00433790(cAI_Manager_t* self, CAutoPed* ped)
{
    int32_t entityId = (int32_t)CEntity_GetAiIdentifier_00411442(ped);
    if (entityId == 0) {
        ped->scriptedAnimCallback = nullptr;
        return;
    }
    uint8_t index = (uint8_t)(entityId - FIRST_HUNTER_ID);
    if (ped->pedFlags & PED_FLAGS_NO_GESTURE) {
        cAI_Manager_t_ClearGesture_0042FC40(self, index);
        ped->scriptedAnimCallback = nullptr;
        return;
    }

    int32_t noAnimFound = 0;
    int32_t animId = cAI_Manager_t_GetGestureAnim_004A2E50(self, index, &noAnimFound);
    if (animId == GESTURE_ANIM_NONE) {
        if (noAnimFound) {
            ped->scriptedAnimCallback = nullptr;
        }
        return;
    }

    ped->prevMoveMode = ped->moveMode;
    ped->moveMode = 0;
    CPedBodyAnim_t_SetStateIdle1_0048CAB0(ped->m_pBodyAnim, animId);
    CPedBodyAnim_t_ChangeState_0048E970(ped->m_pBodyAnim, 0);

    cAI_Gesture_t* gesture = &self->gestures[index];
    int32_t started = gesture->started;
    bool isPlaying = false;
    CPedBodyAnim_t* bodyAnim = ped->m_pBodyAnim;
    if (bodyAnim->currentState == GESTURE_IDLE || bodyAnim->currentState == GESTURE_IDLE_2) {
        CAnimBlendAssociation* anim = CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim);
        const char* name = (const char*)((CAnimBlendHierarchy_t*)anim->hierarchy)->name;
        isPlaying = CPedBodyAnim_t_FindAnimIndexByName_004AE400(ped->m_pBodyAnim, name) == animId;
    }

    if (!started) {
        if (!isPlaying) {
            return;
        }
        gesture->started = 1;
        cAI_Manager_t_PlayGestureSpeech_004327A0(self, index, entityId);

        bool flag800 = false;
        bool keepAim = true;
        switch (gesture->type) {
        case 0:
        case 1:
        case 2:
            flag800 = true;
            break;
        case 5:
            flag800 = GraphNode_t_IsDark_0041A3D0(CAutoPed_GetCurrentNavNode_0051D480(ped)) == 0;
            keepAim = false;
            break;
        case 6:
            flag800 = true;
            keepAim = false;
            break;
        }
        if (flag800) {
            ped->autoPedFlags |= AUTO_PED_FLAG_800;
        } else {
            ped->autoPedFlags &= ~(uint32_t)AUTO_PED_FLAG_800;
        }
        if (!keepAim) {
            AT(int32_t, ped->m_pAim, 0x1EC) = 0;
        }
        AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
        if (entity) {
            AIEntity_t_SetGestureActive_00420830(entity, 1);
        }
        return;
    }

    float currentTime = CPedBodyAnim_t_GetCurrentAnim_004179DD(ped->m_pBodyAnim)->currentTime;
    CAnimBlendAssociation* anim = CPedBodyAnim_t_GetCurrentAnim_004179DD(ped->m_pBodyAnim);
    if (((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime > currentTime && isPlaying) {
        AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
        if (entity) {
            AIEntity_t_KeepGestureAlive_00420880(entity);
        }
        return;
    }

    int32_t taskId = gesture->taskId;
    if (cAI_Manager_t_AdvanceGesture_007B5040(self, index, &noAnimFound)) {
        gesture->started = 0;
        return;
    }
    if (taskId != 0) {
        cAI_UniqueIdManager_t_ReportFinished_0045F600(g_AiUniqueIdManager_006E7250, taskId);
    }
    cAI_Manager_t_ClearGesture_0042FC40(self, index);
    ped->scriptedAnimCallback = nullptr;
    AIEntity_t* entity = g_AiEntities_006E5B74[entityId];
    if (entity) {
        AIEntity_t_SetGestureActive_00420830(entity, 0);
    }
}
