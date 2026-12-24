// Animation groups (the name tables, looking animations up, streamed animations, shutdown), the
// body states climb, dive and jump landing, key frame animations of the menus, which animations a
// level needs, and the face animation (lip sync and emotions).
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AnimNameFilter_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAnimGroup_t.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/FaceAnimSlot_t.h"
#include "mh2/classes/FaceAnim_t.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/KeyFrameAnimPlayer_t.h"
#include "mh2/classes/KeyFrameAnim_t.h"
#include "mh2/classes/KeyFrame_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/ScriptedStream_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cSpeechManager.h"

namespace {

constexpr int32_t NUM_BODY_ANIMS = 0x820;  // also the "no animation" id
constexpr int32_t NUM_TORSO_ANIMS = 0x1C0;
constexpr int32_t NUM_HASH_BUCKETS = 64;
constexpr int32_t ROOT_BONE_ID = 1000;
constexpr uint32_t EC_WEAPON_COLLECTABLE = 0x3001;
constexpr uint32_t BUTTON_40000000 = 0x40000000;  // which button is not known

// CAnimBlendAssociation::flags
enum AssociationFlags : uint16_t {
    ANIM_LINKED = 0x01,
    ANIM_LOOP = 0x04,
    ANIM_FLAG_80 = 0x80,
    ANIM_FLAG_100 = 0x100,
};

// Body states; the names are the game's own BT_ strings.
enum BodyState : int32_t {
    BT_MOVE1 = 0x06,
    BT_MOVE2 = 0x07,
    BT_JUMP_LAUNCH = 0x13,
    BT_JUMP_GLIDE = 0x14,
    BT_CLIMABLE_TOP_MOUNT = 0x19,
    BT_CLIMABLE_TOP_DISMOUNT = 0x1A,
};

enum BodyAnim : int32_t {
    ANIM_DIVE_UP_STAND = 0x7F3,
    ANIM_DIVE_UP_CROUCH = 0x7F4,
};

// Arguments of CPed_SetCollisionShape.
enum CollisionShape : int32_t {
    SHAPE_STAND = 0,
    SHAPE_CROUCH = 2,
    SHAPE_CROUCH_TO_STAND = 6,  // only for the "is there room" test
};

// Face expressions, in the order of g_ExpressionNames.
constexpr uint32_t NUM_EXPRESSIONS = 14;
constexpr int32_t EAT_DEFAULT = 11;

constexpr uint32_t PHONEME_NONE = 0xFF;
constexpr uint32_t FIRST_SPEECH_CONTEXT = 0x27;
constexpr uint32_t NUM_SPEECH_CONTEXTS = 60;

// One bucket of a group's name table: a std::vector of entries.
struct HashEntry {
    void* value;
    const char* name;
};

struct HashBucket {
    word_t allocator;
    HashEntry* begin;
    HashEntry* end;
    HashEntry* capacityEnd;
};
MH2_SIZE(HashBucket, 0x10);

// Entry of a group's second table: body animation id by hierarchy name.
struct AnimIdEntry {
    word_t animId;
    const char* name;
};
MH2_SIZE(AnimIdEntry, 0x8);

// One step of the lip sync data.
struct LipSyncKey {
    uint16_t endPosition;
    uint8_t phoneme;
    uint8_t unk_3;
};
MH2_SIZE(LipSyncKey, 0x4);

}  // namespace

extern "C" {
extern CAnimGroup_t* g_AnimGroups_006EB568;
extern int32_t g_NumAnimGroups_006EB56C;
extern CAnimGroup_t* g_PlayerAnimGroup_006EB570;
extern CAnimGroup_t* g_GenHunterAnimGroup_006EB574;
extern int32_t g_GameState_006D3834;
extern FixedPool_t g_AnimAssociationPool_006EB448;
extern Vec3 g_AimTwistSideAxis_00758784;  // set by the aim twist code; sideways (?)
extern Vec3 g_AimTwistUpAxis_00758774;    // 0, 1, 0
extern int32_t g_InputEnabled_006B17C4;
extern uint32_t g_ButtonsDown_0076BE8C;
extern CPlayer* g_Player_00789490;
extern LinkedListNode_t* g_TypeDataListHead_00757608;
extern LinkedListNode_t* g_TypeDataListIter_00757610;
extern LinkedListNode_t* g_EnvironmentalExecutionsHead_00759308;
extern const char* g_ExpressionNames_006D8E98[NUM_EXPRESSIONS];
extern float g_EmotionBlend_006D8E94;     // 0.99
extern float g_LipSyncBlendSpeed_006D8E24;  // 10 per second
extern float g_FrameTime_006ECE68;        // seconds

void _invalid_parameter_noinfo_00618954();
void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
char* _strupr_00631D23(char* text);
int32_t HashString_00537A40(const char* const* text);
void VectorPushBack8_007D21D0(HashBucket* self, const AnimIdEntry* value);

bool String_t_Equals_005FDA80(String_t* self, const char* other);
char* String_t_Find_005FDBB0(String_t* self, const char* what);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
void String_t_SetCharAt_005FDC50(String_t* self, int32_t index, char c);
void String_t_ToLower_005FDC10(String_t* self);
void String_t_Dtor_005FDB40(String_t* self);

void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
void Matrix_PreRotate_0057F620(Matrix* self, const Vec3* axis, float angle);
void Matrix_SetTransposed3x3_0057EEE0(Matrix* self, const Matrix* other);
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
int32_t Vec3IsZero_0041A300(const Vec3* self);
float Vec3_Length_0060DA40(const Vec3* v);
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);

const char* CPedBodyAnim_t_GetBodyAnimName_00489520(int32_t animId);
const char* CPedTorsoAnim_t_GetTorsoAnimName_0048FF60(int32_t anim);
CAnimGroup_t* FindAnimGroup_004A3F90(const char* name);
CAnimBlendHierarchy_t* CAnimGroup_t_FindHierarchyByName_007D1E80(const char* name, CAnimGroup_t* group);
void CAnimBlendHierarchy_t_Release_004ACAF0(CAnimBlendHierarchy_t* self);
void CAnimGroup_t_Destructor_CAnimGroup_004AED50(CAnimGroup_t* self);

CAnimBlendAssociation* CAnimBlendAssociation_CAnimBlendAssociation_004AA890(CAnimBlendAssociation* self,
    Clump_t* clump, CAnimBlendHierarchy_t* hierarchy);
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float time);
int32_t CAnimBlendAssociation_HasFinished_004AAE50(CAnimBlendAssociation* self);
void QueueAnimDelete_007D1270(CAnimBlendAssociation* anim);
// The linker merged every "set the float at +0x18"; here it sets blendAmount.
void TvGlitch_t_SetHeight_0054FEA0(CAnimBlendAssociation* self, float blendAmount);
CAnimBlendAssociation* CAnimBlendClumpData_t_AddAssociation_004AB7B0(CAnimBlendClumpData_t* self,
    CAnimBlendAssociation* association, uint16_t flags, float startTime, float blendAmount);
void CAnimBlendClumpData_t_RemoveAssociation_004AB660(CAnimBlendClumpData_t* self, CAnimBlendAssociation* association);
void CEntityAnim_RemoveNonPartialAnims_004AF960(CEntityAnim* self);
void CEntityAnim_StartAnimKeepFlags_004AFAE0(CEntityAnim* self, CAnimBlendAssociation* anim, float blend);
void Hierarchy_t_SetBoneTransform_005BB930(Clump_t* clump, int32_t boneId, const Quat* rotation, const float* translation);

void NullStub_004E1150();
void CPedBodyAnim_t_UpdateBlend_00489F50(CPedBodyAnim_t* self, int32_t waitForEnd, int32_t instant);
void CPedBodyAnim_t_SetStateMove1_0048CA20(CPedBodyAnim_t* self, int32_t animId);
void* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
bool HasRoomToStand_00515240(CPed* ped);
void StartCrawl_00515C60(CPed* ped, bool instant);
void SetDiveUpAnim_00517020(CPed* ped, word_t animId);
void OnDiveUpEnd_005171B0(CAnimBlendAssociation* anim, CPed* ped);
bool CPed_IsTransitionShapeBlocked_004F91C0(CPed* self, int32_t shape);
void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape);
void CPed_ResetPedState_004F8500(CPed* self);
CObstacleProbe_t* CPed_GetObstacleProbe_004F9410(CPed* self);
void CObstacleProbe_t_Reset_00519060(CObstacleProbe_t* self);

KeyFrame_t* KeyFrameAnim_t_GetKey_00551920(KeyFrameAnim_t* self, uint32_t index);
void KeyFrame_t_Lerp_005513C0(KeyFrame_t* self, const KeyFrame_t* from, const KeyFrame_t* to, float fraction);

// Returns the first word of any object: the face's ped, or the name of a scripted stream.
word_t FaceAnim_t_GetPed_005F8500(const void* self);
Clump_t* FaceAnim_t_GetFaceClump_005F8510(FaceAnim_t* self);
int32_t FaceAnim_t_GetBlendFlags_005F8530(FaceAnim_t* self);
uint8_t FaceAnim_t_EmotionToExpression_005F8690(int32_t emotion);
uint8_t FaceAnim_t_PhonemeToExpression_005F8460(int32_t phoneme);
void FaceAnim_t_StopAll_005F8650(FaceAnim_t* self, CAnimBlendClumpData_t* animData);
void FaceAnim_t_Stop_005F8800(FaceAnim_t* self);
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
ScriptedStream_t* cSpeechManager_GetScriptedStreamOf_004CB6F0(cSpeechManager* self, const void* entity);
int32_t cSpeechManager_CountCharactersWithPrefix_00459690(cSpeechManager* self, const char* prefix);
int32_t cSpeechManager_FindCharacter_007D6FE0(cSpeechManager* self, const char* name);
int32_t cSpeechManager_GetLastLinePlayed_004CB510(cSpeechManager* self, word_t character, word_t context);
bool cSpeechManager_GetLipsyncData_007D79A0(cSpeechManager* self, FaceAnimSlot_t* slot, const char* character,
    int32_t context, int32_t line);
}
// @abi 0x00618954 void()
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x005811B0 eax(ecx,s0)
// @abi 0x00631D23 eax(s0)
// @abi 0x00537A40 eax(s0)
// @abi 0x007D21D0 void(ecx,s0)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDBB0 eax(ecx,s0)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x005FDC50 void(ecx,s0,s1:b)
// @abi 0x005FDC10 void(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x0057E6F0 void(ecx,s0)
// @abi 0x0057F620 void(ecx,s0,s1)
// @abi 0x0057EEE0 void(ecx,s0)
// @abi 0x00403418 void(ecx,s0,s1)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x00489520 eax(s0)
// @abi 0x0048FF60 eax(s0)
// @abi 0x004A3F90 eax(s0)
// @abi 0x007D1E80 eax(s0,s1)
// @abi 0x004ACAF0 void(ecx)
// @abi 0x004AED50 void(ecx)
// @abi 0x004AA890 eax(ecx,s0,s1)
// @abi 0x004AAA10 void(ecx,s0)
// @abi 0x004AABA0 void(ecx,s0,s1)
// @abi 0x004AAB80 void(ecx,s0)
// @abi 0x004AAE50 eax(ecx)
// @abi 0x007D1270 void(s0)
// @abi 0x0054FEA0 void(ecx,s0)
// @abi 0x004AB7B0 eax(ecx,s0,s1:w,s2,s3)
// @abi 0x004AB660 void(ecx,s0)
// @abi 0x004AF960 void(ecx)
// @abi 0x004AFAE0 void(ecx,s0,s1)
// @abi 0x005BB930 void(ecx,s0,s1,s2)
// @abi 0x004E1150 void()
// @abi 0x00489F50 void(ecx,s0,s1)
// @abi 0x0048CA20 void(ecx,s0)
// @abi 0x004179DD eax(ecx)
// @abi 0x00515240 al(s0)
// @abi 0x00515C60 void(s0,s1:b)
// @abi 0x00517020 void(s0,s1)
// @abi 0x005171B0 void(s0,s1)
// @abi 0x004F91C0 al(ecx,s0)
// @abi 0x004F9130 void(ecx,s0)
// @abi 0x004F8500 void(ecx)
// @abi 0x004F9410 eax(ecx)
// @abi 0x00519060 void(ecx)
// @abi 0x00551920 eax(ecx,s0)
// @abi 0x005513C0 void(ecx,s0,s1,s2)
// @abi 0x005F8500 eax(ecx)
// @abi 0x005F8510 eax(ecx)
// @abi 0x005F8530 eax(ecx)
// @abi 0x005F8690 al(s0)
// @abi 0x005F8460 al(s0)
// @abi 0x005F8650 void(ecx,s0)
// @abi 0x005F8800 void(ecx)
// @abi 0x004CB2A0 eax()
// @abi 0x004CB6F0 eax(ecx,s0)
// @abi 0x00459690 eax(ecx,s0)
// @abi 0x007D6FE0 eax(ecx,s0)
// @abi 0x004CB510 eax(ecx,s0,s1)
// @abi 0x007D79A0 al(ecx,s0,s1,s2,s3)

// ---------------------------------------------------------------- animation groups

// True for the animations of carrying a dead body, except in the player's own group.
// @fn 0x007D1A50 al(s0,s1)
extern "C" bool IsDeadbodyAnim_007D1A50(String_t* groupName, String_t* animName)
{
    if (String_t_Equals_005FDA80(groupName, "PlayerAnims")) {
        return false;
    }
    return String_t_Equals_005FDA80(animName, "BAT_STAND_DEADBODY_ANIM")
        || String_t_Equals_005FDA80(animName, "BAT_TURN_DEADBODY_ANIM")
        || String_t_Equals_005FDA80(animName, "BAT_MOVE_DEADBODY_FORWARDS_ANIM")
        || String_t_Equals_005FDA80(animName, "BAT_MOVE_DEADBODY_BACKWARDS_ANIM")
        || String_t_Equals_005FDA80(animName, "BAT_MOVE_DEADBODY_LEFT_ANIM")
        || String_t_Equals_005FDA80(animName, "BAT_MOVE_DEADBODY_RIGHT_ANIM")
        || String_t_Equals_005FDA80(animName, "BAT_USE_DEADBODY_PICKUP_FWD_ANIM")
        || String_t_Equals_005FDA80(animName, "BAT_USE_DEADBODY_PICKUP_BKW_ANIM")
        || String_t_Equals_005FDA80(animName, "BAT_USE_DEADBODY_PICKUP_180_FWD_ANIM")
        || String_t_Equals_005FDA80(animName, "BAT_USE_DEADBODY_PICKUP_180_BKW_ANIM")
        || String_t_Equals_005FDA80(animName, "BAT_USE_DEADBODY_DROP_QUICK_ANIM");
}

static inline int32_t BucketIndex(int32_t hash)
{
    uint32_t magnitude = hash < 0 ? 0u - (uint32_t)hash : (uint32_t)hash;
    return (int32_t)(magnitude & (NUM_HASH_BUCKETS - 1));
}

// Looks a name up in a table of 64 buckets; null if it is not there.
// @fn 0x007D1D10 eax(ecx,s0)
extern "C" HashEntry* FindInHashBucket_007D1D10(HashBucket* table, const char* const* name)
{
    HashBucket* bucket = &table[BucketIndex(HashString_00537A40(name))];

    HashEntry* entry = bucket->begin;
    if (entry > bucket->end) {
        _invalid_parameter_noinfo_00618954();
    }
    HashEntry* last = bucket->end;
    if (bucket->begin > last) {
        _invalid_parameter_noinfo_00618954();
    }
    for (; entry != last; entry++) {
        if (entry >= bucket->end) {
            _invalid_parameter_noinfo_00618954();
        }
        bool same = strcmp(entry->name, *name) == 0;
        if (entry >= bucket->end) {
            _invalid_parameter_noinfo_00618954();
        }
        if (same) {
            return entry;
        }
    }
    return nullptr;
}

// Puts the animations of a group that has just been streamed in into the tables of all groups.
// @fn 0x004AE9D0 void(s0)
extern "C" void CAnimGroup_t_BindStreamedAnims_004AE9D0(CAnimGroup_t* streamed)
{
    for (int32_t anim = 0; anim < NUM_BODY_ANIMS; anim++) {
        const char* name = CPedBodyAnim_t_GetBodyAnimName_00489520(anim);
        if (name == nullptr) {
            continue;
        }
        CAnimBlendHierarchy_t* hierarchy = CAnimGroup_t_FindHierarchyByName_007D1E80(name, streamed);
        if (hierarchy != nullptr) {
            for (int32_t i = 0; i < g_NumAnimGroups_006EB56C; i++) {
                ((CAnimBlendHierarchy_t**)g_AnimGroups_006EB568[i].bodyTable)[anim] = hierarchy;
            }
        }
    }
    for (int32_t anim = 0; anim < NUM_TORSO_ANIMS; anim++) {
        const char* name = CPedTorsoAnim_t_GetTorsoAnimName_0048FF60(anim);
        if (name == nullptr) {
            continue;
        }
        CAnimBlendHierarchy_t* hierarchy = CAnimGroup_t_FindHierarchyByName_007D1E80(name, streamed);
        if (hierarchy != nullptr) {
            for (int32_t i = 0; i < g_NumAnimGroups_006EB56C; i++) {
                ((CAnimBlendHierarchy_t**)g_AnimGroups_006EB568[i].torsoTable)[anim] = hierarchy;
            }
        }
    }
}

// Takes the animations of a streamed group out of the tables again, before it is unloaded.
// @fn 0x004AEAA0 void(s0)
extern "C" void CAnimGroup_t_UnbindStreamedAnims_004AEAA0(CAnimGroup_t* streamed)
{
    for (int32_t anim = 0; anim < NUM_BODY_ANIMS; anim++) {
        const char* name = CPedBodyAnim_t_GetBodyAnimName_00489520(anim);
        if (name != nullptr && CAnimGroup_t_FindHierarchyByName_007D1E80(name, streamed) != nullptr) {
            for (int32_t i = 0; i < g_NumAnimGroups_006EB56C; i++) {
                ((CAnimBlendHierarchy_t**)g_AnimGroups_006EB568[i].bodyTable)[anim] = nullptr;
            }
        }
    }
    for (int32_t anim = 0; anim < NUM_TORSO_ANIMS; anim++) {
        const char* name = CPedTorsoAnim_t_GetTorsoAnimName_0048FF60(anim);
        if (name != nullptr && CAnimGroup_t_FindHierarchyByName_007D1E80(name, streamed) != nullptr) {
            for (int32_t i = 0; i < g_NumAnimGroups_006EB56C; i++) {
                ((CAnimBlendHierarchy_t**)g_AnimGroups_006EB568[i].torsoTable)[anim] = nullptr;
            }
        }
    }
}

// Finds an animation by group and name, whatever the name's case. If the group does not have it,
// searchAll looks through every group; otherwise, in level type 1 only, ped groups fall back on
// the general hunter's and the player's animations.
// The original builds an error text for a missing group in that level type, never shows it, and
// then goes on with the null group.
// @fn 0x00432931 eax(s0,s1,s2:b)
extern "C" CAnimBlendHierarchy_t* FindHierarchy_00432931(const char* name, const char* groupName, bool searchAll)
{
    CAnimGroup_t* group = FindAnimGroup_004A3F90(groupName);

    char upperName[128];
    char* out = upperName;
    const char* in = name;
    while ((*out++ = *in++) != '\0') {
    }
    _strupr_00631D23(upperName);

    if (g_GameState_006D3834 == 1 && group == nullptr) {
        char message[80];
        _snprintf(message, sizeof(message), "FindHierarchy: animation group '%s' not found", groupName);
    }
    if (g_GameState_006D3834 == 1 || group != nullptr) {
        const char* key = upperName;
        HashEntry* entry = FindInHashBucket_007D1D10(&AT(HashBucket, group, 0x18), &key);
        if (entry != nullptr) {
            return (CAnimBlendHierarchy_t*)entry->value;
        }
    }

    if (searchAll) {
        for (int32_t i = 0; i < g_NumAnimGroups_006EB56C; i++) {
            const char* otherGroup = (const char*)g_AnimGroups_006EB568[i].name;
            CAnimBlendHierarchy_t* hierarchy = FindHierarchy_00432931(name, otherGroup, false);
            if (hierarchy != nullptr) {
                return hierarchy;
            }
        }
        return nullptr;
    }

    if (g_GameState_006D3834 != 1) {
        return nullptr;
    }
    if (strcmp(groupName, "GenHunterAnims") == 0) {
        return CAnimGroup_t_FindHierarchyByName_007D1E80(name, g_PlayerAnimGroup_006EB570);
    }
    if (strcmp(groupName, "PlayerAnims") == 0 || strcmp(groupName, "EntityAnims") == 0
        || strcmp(groupName, "HeadAnims") == 0) {
        return nullptr;
    }
    CAnimBlendHierarchy_t* hierarchy = CAnimGroup_t_FindHierarchyByName_007D1E80(name, g_GenHunterAnimGroup_006EB574);
    if (hierarchy != nullptr) {
        return hierarchy;
    }
    return CAnimGroup_t_FindHierarchyByName_007D1E80(name, g_PlayerAnimGroup_006EB570);
}

// Deletes all animation groups at the end of a level.
// The original goes through the body table with the group's number of animations as the limit,
// not with the table's own size.
// @fn 0x007D1F60 void()
extern "C" void ShutdownAnimGroups_007D1F60()
{
    if (g_AnimGroups_006EB568 != nullptr) {
        for (int32_t i = 0; i < g_NumAnimGroups_006EB56C; i++) {
            CAnimGroup_t* group = &g_AnimGroups_006EB568[i];
            for (int32_t anim = 0; anim < group->numAnims; anim++) {
                CAnimBlendHierarchy_t* hierarchy = ((CAnimBlendHierarchy_t**)group->bodyTable)[anim];
                if (hierarchy != nullptr) {
                    while (hierarchy->refCount != 0) {
                        CAnimBlendHierarchy_t_Release_004ACAF0(hierarchy);
                    }
                }
            }
            if (g_AnimGroups_006EB568[i].bodyTable != nullptr) {
                Mem_Free_00580EF0(g_AnimGroups_006EB568[i].bodyTable);
                g_AnimGroups_006EB568[i].bodyTable = nullptr;
            }
            if (g_AnimGroups_006EB568[i].torsoTable != nullptr) {
                Mem_Free_00580EF0(g_AnimGroups_006EB568[i].torsoTable);
                g_AnimGroups_006EB568[i].torsoTable = nullptr;
            }
        }

        CAnimGroup_t* groups = g_AnimGroups_006EB568;
        if (groups != nullptr) {
            int32_t* allocation = (int32_t*)groups - 1;  // new[] keeps the count there
            for (int32_t i = *allocation - 1; i >= 0; i--) {
                CAnimGroup_t_Destructor_CAnimGroup_004AED50(&groups[i]);
            }
            Mem_Free_00580EF0(allocation);
        }
    }
    g_AnimGroups_006EB568 = nullptr;
    g_PlayerAnimGroup_006EB570 = nullptr;
    g_GenHunterAnimGroup_006EB574 = nullptr;
}

// Fills a group's tables from animation id to hierarchy (body and torso), and the table that
// finds a body animation's id by the hierarchy's name. Only in level type 1.
// @fn 0x007D22A0 void(s0)
extern "C" void CAnimGroup_t_BuildAnimTables_007D22A0(CAnimGroup_t* group)
{
    if (g_GameState_006D3834 != 1) {
        return;
    }
    constexpr uint32_t bodyTableSize = NUM_BODY_ANIMS * 4;
    constexpr uint32_t torsoTableSize = NUM_TORSO_ANIMS * 4;
    static_assert(sizeof(void*) != 4 || bodyTableSize == 0x2080, "body table size");
    constexpr uint32_t pointerScale = sizeof(void*) / 4;

    void* bodyTable = Mem_Alloc_00580ED0(bodyTableSize * pointerScale);
    group->bodyTable = bodyTable;
    memset(bodyTable, 0, bodyTableSize * pointerScale);
    void* torsoTable = Mem_Alloc_00580ED0(torsoTableSize * pointerScale);
    group->torsoTable = torsoTable;
    memset(torsoTable, 0, torsoTableSize * pointerScale);

    for (int32_t anim = 0; anim < NUM_BODY_ANIMS; anim++) {
        const char* name = CPedBodyAnim_t_GetBodyAnimName_00489520(anim);
        if (name == nullptr) {
            ((CAnimBlendHierarchy_t**)group->bodyTable)[anim] = nullptr;
            continue;
        }
        CAnimBlendHierarchy_t* hierarchy = FindHierarchy_00432931(name, (const char*)group->name, false);
        ((CAnimBlendHierarchy_t**)group->bodyTable)[anim] = hierarchy;
        if (hierarchy != nullptr) {
            const char* key = (const char*)hierarchy->name;
            int32_t bucket = BucketIndex(HashString_00537A40(&key));
            AnimIdEntry entry = {(word_t)anim, key};
            VectorPushBack8_007D21D0(&AT(HashBucket, group, 0x418) + bucket, &entry);
        }
    }
    for (int32_t anim = 0; anim < NUM_TORSO_ANIMS; anim++) {
        const char* name = CPedTorsoAnim_t_GetTorsoAnimName_0048FF60(anim);
        CAnimBlendHierarchy_t* hierarchy = nullptr;
        if (name != nullptr) {
            hierarchy = FindHierarchy_00432931(name, (const char*)group->name, false);
        }
        ((CAnimBlendHierarchy_t**)group->torsoTable)[anim] = hierarchy;
    }
}

// ---------------------------------------------------------------- ped animation

static inline void NormalizeAxis(Vec3* axis)
{
    if (Vec3IsZero_0041A300(axis) == 0) {
        float scale = (float)(1.0 / (double)Vec3_Length_0060DA40(axis));
        Vec3_Scale_0060D860(axis, axis, scale);
    }
}

// The matrix that turns a bone by two angles: rotated bone matrix times the bone's inverse
// rotation, with its three axes made unit length.
// @fn 0x005131B0 void(s0,s1:16,s17,s18)
extern "C" void CPedAimTwist_t_CalcBoneDirection_005131B0(Matrix* out, Matrix bone, float upAngle, float sideAngle)
{
    Matrix rotated = {};
    rotated.m[3][3] = 1.0f;
    Matrix_Assign_0057E6F0(&rotated, &bone);
    Matrix_PreRotate_0057F620(&rotated, &g_AimTwistSideAxis_00758784, sideAngle);
    Matrix_PreRotate_0057F620(&rotated, &g_AimTwistUpAxis_00758774, upAngle);

    Matrix inverse = {};
    inverse.m[3][3] = 1.0f;
    Matrix_SetTransposed3x3_0057EEE0(&inverse, &bone);
    Matrix_Multiply_00403418(out, &rotated, &inverse);

    NormalizeAxis((Vec3*)out->m[0]);
    NormalizeAxis((Vec3*)out->m[1]);
    NormalizeAxis((Vec3*)out->m[2]);
}

// Body state BT_CLIMABLE_MOVE: starts the climbing animation, then plays it at the speed the
// ped wants to move up or down.
// @fn 0x005145A0 void(s0)
extern "C" void AdvanceClimbMove_005145A0(CPedBodyAnim_t* self)
{
    CEntityAnim* entityAnim = (CEntityAnim*)self->m_pPed->entityAnim;
    NullStub_004E1150();

    float wantedX = self->m_wantedDirX;
    float wantedZ = self->m_wantedDirZ;
    self->m_moveDirX = wantedX;
    self->m_moveDirZ = wantedZ;

    float speed;
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->m_pCurAnim;
    if ((anim->flags & ANIM_LINKED) == 0) {
        CEntityAnim_RemoveNonPartialAnims_004AF960(entityAnim);
        CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, (CAnimBlendAssociation*)self->m_pCurAnim, 1.0f);
        if (self->m_prevState == BT_CLIMABLE_TOP_MOUNT || self->m_prevState == BT_CLIMABLE_TOP_DISMOUNT) {
            // coming from the top: start half way through
            anim = (CAnimBlendAssociation*)self->m_pCurAnim;
            const CAnimBlendHierarchy_t* hierarchy = (const CAnimBlendHierarchy_t*)anim->hierarchy;
            CAnimBlendAssociation_SetCurrentTime_004AAA10(anim, (float)(hierarchy->totalTime * 0.5));
        }
        speed = 0.0f;
    } else {
        float rootOffset[4] = {0.0f, 0.897f, 0.0f, 0.0f};
        Hierarchy_t_SetBoneTransform_005BB930((Clump_t*)self->m_pPed->clump, ROOT_BONE_ID, nullptr, rootOffset);
        speed = self->m_moveDirZ;
    }
    CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)self->m_pCurAnim, speed, 0);
    self->m_blendDone = 1;
}

// The animation that plays now: the current one, else the first being blended, else the previous.
static inline CAnimBlendAssociation* PlayingAnim(CPedBodyAnim_t* self)
{
    if (self->m_pCurAnim != nullptr) {
        return (CAnimBlendAssociation*)self->m_pCurAnim;
    }
    for (int32_t i = 0; i < 4; i++) {
        if (self->m_pBlendAnims[i] != nullptr) {
            return (CAnimBlendAssociation*)self->m_pBlendAnims[i];
        }
    }
    return (CAnimBlendAssociation*)self->m_pPrevAnim;
}

// End of the dive animation: crawl if there is no room to stand; otherwise get up, into a crouch
// unless the button is held and a standing ped fits.
// (0x00517040 in the original, which jumps there.)
static inline void EndDive(CPed* ped)
{
    if (!HasRoomToStand_00515240(ped)) {
        CallThis<void>(VFUNC(ped, 0x1C4), ped);
        StartCrawl_00515C60(ped, true);
        return;
    }
    int32_t anim = ANIM_DIVE_UP_CROUCH;
    int32_t shape = SHAPE_CROUCH;
    if (g_InputEnabled_006B17C4 != 0 && (g_ButtonsDown_0076BE8C & BUTTON_40000000) != 0
        && !CPed_IsTransitionShapeBlocked_004F91C0(ped, SHAPE_CROUCH_TO_STAND)) {
        anim = ANIM_DIVE_UP_STAND;
        shape = SHAPE_STAND;
    }
    CPed_SetCollisionShape_004F9130(ped, shape);
    SetDiveUpAnim_00517020(ped, (word_t)anim);
}

// Body state of the dive.
// @fn 0x00517140 void(s0)
extern "C" void AdvanceDive_00517140(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
    if ((uint8_t)CAnimBlendAssociation_HasFinished_004AAE50(PlayingAnim(self)) != 0) {
        EndDive(self->m_pPed);
    }
}

// Body state of getting up after a dive: gives control back 0.2 seconds before the end of the
// animation, when it is the one that ends standing. The original always uses the player, not
// the animation's own ped.
// @fn 0x005173E0 void(s0)
extern "C" void AdvanceDiveUp_005173E0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
    CPlayer* player = g_Player_00789490;
    if (self->animIds[self->currentState] != ANIM_DIVE_UP_STAND) {
        return;
    }
    float totalTime = ((CAnimBlendHierarchy_t*)PlayingAnim(self)->hierarchy)->totalTime;
    float timeLeft = (float)((double)totalTime - PlayingAnim(self)->currentTime);
    if (timeLeft < 0.2f) {
        self->m_blendDone = 1;
        self->m_skipBlend = 0;
        CPed_ResetPedState_004F8500((CPed*)player);
        CPedBodyAnim_t_SetStateMove1_0048CA20(self, NUM_BODY_ANIMS);
        OnDiveUpEnd_005171B0(nullptr, (CPed*)player);
    }
}

// Body state BT_JUMP_LAND: lets the ped go on to the requested state after a moment, sooner
// (0.1 instead of 0.25 seconds) when that is another jump.
// @fn 0x005175B0 void(s0)
extern "C" void AdvanceJumpLand_005175B0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 0);
    ((CAnimBlendAssociation*)self->m_pCurAnim)->flags |= ANIM_FLAG_80;
    ((CAnimBlendAssociation*)self->m_pCurAnim)->flags &= (uint16_t)~ANIM_FLAG_100;
    ((CEntityAnim*)self->m_pPed->entityAnim)->applyMovement = true;

    bool finished;
    int32_t requested = self->requestedState;
    if (requested == BT_MOVE1 || requested == BT_MOVE2) {
        finished = PlayingAnim(self)->currentTime > 0.25f;
    } else if (requested == BT_JUMP_LAUNCH || requested == BT_JUMP_GLIDE) {
        finished = ((CAnimBlendAssociation*)CPedBodyAnim_t_GetCurrentAnim_004179DD(self))->currentTime > 0.1f;
    } else {
        finished = ((CAnimBlendAssociation*)CPedBodyAnim_t_GetCurrentAnim_004179DD(self))->currentTime > 0.25f;
    }
    if (finished) {
        self->m_blendDone = 1;
        self->m_skipBlend = 0;
        CPed_SetCollisionShape_004F9130(self->m_pPed, SHAPE_STAND);
    }
    CObstacleProbe_t_Reset_00519060(CPed_GetObstacleProbe_004F9410(self->m_pPed));
}

// ---------------------------------------------------------------- key frame animations of the menus

// Index of the last key before the given time, -1 when the time is past the last key.
// @fn 0x00552160 eax(ecx,s0)
extern "C" int32_t KeyFrameAnim_t_FindKey_00552160(KeyFrameAnim_t* self, float time)
{
    KeyFrame_t* key = self->begin;
    if (key > self->end) {
        _invalid_parameter_noinfo_00618954();
    }
    KeyFrame_t* last = self->end;
    if (self->begin > last) {
        _invalid_parameter_noinfo_00618954();
    }
    while (key != last) {
        KeyFrame_t* next = key + 1;
        if (next > self->end || next < self->begin) {
            _invalid_parameter_noinfo_00618954();
        }
        if (next != last) {
            if (next >= self->end) {
                _invalid_parameter_noinfo_00618954();
            }
            if (time < next->time) {
                KeyFrame_t* first = self->begin;
                if (first > self->end) {
                    _invalid_parameter_noinfo_00618954();
                }
                return (int32_t)(key - first);
            }
        }
        if (key >= self->end) {
            _invalid_parameter_noinfo_00618954();
        }
        key = next;
    }
    return -1;
}

// Works out the key frame for the player's current time and returns it: between two keys, the
// last key when the animation is over, or no change at all without an animation.
// @fn 0x00552240 eax(ecx)
extern "C" KeyFrame_t* KeyFrameAnimPlayer_t_Evaluate_00552240(KeyFrameAnimPlayer_t* self)
{
    KeyFrame_t* result = (KeyFrame_t*)(&self->time + 1);  // the evaluated key follows the time
    if (self->anim == nullptr) {
        result->offsetX = 0.0f;
        result->offsetY = 0.0f;
        result->scaleX = 1.0f;
        result->scaleY = 1.0f;
        result->time = 0.0f;
        return result;
    }

    int32_t index = KeyFrameAnim_t_FindKey_00552160(self->anim, self->time);
    KeyFrameAnim_t* anim = self->anim;
    if (index == -1) {
        int32_t numKeys = anim->begin != nullptr ? (int32_t)(anim->end - anim->begin) : 0;
        *result = *KeyFrameAnim_t_GetKey_00551920(anim, (uint32_t)(numKeys - 1));
        return result;
    }

    const KeyFrame_t* from = KeyFrameAnim_t_GetKey_00551920(anim, (uint32_t)index);
    const KeyFrame_t* to = KeyFrameAnim_t_GetKey_00551920(self->anim, (uint32_t)(index + 1));
    float span = (float)((double)to->time - from->time);
    float fraction = 1.0f;
    if (span != 0.0f) {
        float elapsed = (float)((double)self->time - from->time);
        fraction = (float)((double)elapsed / span);
    }
    KeyFrame_t_Lerp_005513C0(result, from, to, fraction);
    return result;
}

// ---------------------------------------------------------------- which animations a level needs

// True if a weapon of the level uses this animation for one of its four executions, or if it is
// the gas can execution and the level has a gas can.
// @fn 0x00588D20 al(ecx)
extern "C" bool AnimNameFilter_t_IsUsedByLevelItems_00588D20(AnimNameFilter_t* self)
{
    g_TypeDataListIter_00757610 = g_TypeDataListHead_00757608;
    while (g_TypeDataListIter_00757610 != nullptr) {
        CTypeData* typeData = (CTypeData*)g_TypeDataListIter_00757610->data;
        if (typeData == nullptr) {
            break;
        }
        if (typeData->classId == EC_WEAPON_COLLECTABLE) {
            String_t* names = (String_t*)((CWeaponCollectableTypeData*)typeData)->executeTvp;
            for (int32_t i = 0; i < 4; i++) {
                if (String_t_Equals_005FDA80(&names[i], self->name->text)) {
                    return true;
                }
            }
        } else if (typeData->modelLen != 0 && typeData->model != nullptr && strcmp(typeData->model, "Gas_Can") == 0) {
            if (String_t_Equals_005FDA80(self->name, "ENVEXEC_GASCAN")) {
                return true;
            }
        }
        if (g_TypeDataListIter_00757610 != nullptr) {
            g_TypeDataListIter_00757610 = g_TypeDataListIter_00757610->next;
        }
    }
    return false;
}

// True for "..._<weapon>_JUMP_ANIM" if a weapon of the level has <weapon> in the name of its
// second execution.
// @fn 0x00588DD0 al(ecx)
extern "C" bool AnimNameFilter_t_IsWeaponJumpAnim_00588DD0(AnimNameFilter_t* self)
{
    const char* suffix = String_t_Find_005FDBB0(self->name, "JUMP_ANIM");
    const char* separator = String_t_Find_005FDBB0(self->name, "_");
    if (suffix == nullptr || separator == nullptr) {
        return false;
    }

    const char* rest = separator + 1;
    int32_t length = (int32_t)strlen(rest);
    String_t weapon;
    String_t_String_t_005FDE50(&weapon, rest);
    String_t_SetCharAt_005FDC50(&weapon, length - 10, '\0');  // cuts "_JUMP_ANIM" off

    for (LinkedListNode_t* node = g_TypeDataListHead_00757608; node != nullptr; node = node->next) {
        CTypeData* typeData = (CTypeData*)node->data;
        if (typeData != nullptr && typeData->classId == EC_WEAPON_COLLECTABLE) {
            String_t* names = (String_t*)((CWeaponCollectableTypeData*)typeData)->executeTvp;
            if (String_t_Find_005FDBB0(&names[1], weapon.text) != nullptr) {
                String_t_Dtor_005FDB40(&weapon);
                return true;
            }
        }
    }
    String_t_Dtor_005FDB40(&weapon);
    return false;
}

// True for "ENVEXEC_<object>" if the level has an object for that environmental execution: one
// with <object> in its name, or a known pair of different names. The object's name is in lower
// case by then and Find minds the case, so the pair with "Sor_Window_Exec" never fits.
// @fn 0x00588E80 al(ecx)
extern "C" bool AnimNameFilter_t_IsEnvExecutionNeeded_00588E80(AnimNameFilter_t* self)
{
    constexpr int32_t numPairs = 7;
    for (LinkedListNode_t* node = g_EnvironmentalExecutionsHead_00759308; node != nullptr; node = node->next) {
        const EnvironmentalExecution* placedObject = (const EnvironmentalExecution*)node->data;
        char prefix[] = "ENVEXEC_";
        const char* match = String_t_Find_005FDBB0(self->name, prefix);
        if (match == nullptr) {
            continue;
        }

        String_t wanted;
        String_t_String_t_005FDE50(&wanted, match + strlen(prefix));
        String_t_ToLower_005FDC10(&wanted);
        String_t placed;
        String_t_String_t_005FDE50(&placed, placedObject->executionObject);
        String_t_ToLower_005FDC10(&placed);

        bool found = String_t_Find_005FDBB0(&placed, wanted.text) != nullptr;
        if (!found) {
            const char* animObjects[numPairs] = {
                "picket", "fence_pole", "meathook", "nitrogen", "hangman_pole", "oilbarrel", "oilbarrel",
            };
            const char* placedObjects[numPairs] = {
                "fence_pole", "Sor_Window_Exec", "winch_exec_obj", "nitrogen_tank_open", "gallows", "oil_barrel",
                "winebarrel_exec",
            };
            for (int32_t i = 0; i < numPairs && !found; i++) {
                bool animFits = String_t_Find_005FDBB0(&wanted, animObjects[i]) != nullptr;
                bool placedFits = String_t_Find_005FDBB0(&placed, placedObjects[i]) != nullptr;
                found = animFits && placedFits;
            }
        }
        String_t_Dtor_005FDB40(&placed);
        String_t_Dtor_005FDB40(&wanted);
        if (found) {
            return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------- face animation

static inline CAnimBlendAssociation** Expressions(FaceAnim_t* self)
{
    return (CAnimBlendAssociation**)self->expressions;
}

// Makes the 14 expression animations for the face's clump, if that has not been done yet.
// A missing one is replaced by the first. False if the group or the first one is missing.
// When the first is null later on, the original deletes the failing slot again and again
// instead of the ones already made.
// @fn 0x005F8540 al(ecx,s0)
extern "C" bool FaceAnim_t_LoadExpressions_005F8540(FaceAnim_t* self, Clump_t* clump)
{
    if (self->expressions != nullptr) {
        return true;
    }
    CAnimGroup_t* group = FindAnimGroup_004A3F90("FaceExpressions");
    if (group == nullptr) {
        return false;
    }
    self->expressions = Mem_Alloc_00580ED0(NUM_EXPRESSIONS * sizeof(CAnimBlendAssociation*));
    for (uint32_t i = 0; i < NUM_EXPRESSIONS; i++) {
        Expressions(self)[i] = nullptr;
    }
    self->previousExpression = nullptr;

    for (uint32_t i = 0; i < NUM_EXPRESSIONS; i++) {
        CAnimBlendHierarchy_t* hierarchy =
            CAnimGroup_t_FindHierarchyByName_007D1E80(g_ExpressionNames_006D8E98[i], group);
        if (hierarchy == nullptr) {
            if (i == 0 || Expressions(self)[0] == nullptr) {
                for (uint32_t n = i; n > 0; n--) {
                    QueueAnimDelete_007D1270(Expressions(self)[i]);
                }
                Mem_Free_00580EF0(self->expressions);
                self->expressions = nullptr;
                return false;
            }
            hierarchy = (CAnimBlendHierarchy_t*)Expressions(self)[0]->hierarchy;
        }
        CAnimBlendAssociation* anim = (CAnimBlendAssociation*)FixedPool_t_Alloc_005811B0(
            &g_AnimAssociationPool_006EB448, sizeof(CAnimBlendAssociation));
        if (anim != nullptr) {
            anim = CAnimBlendAssociation_CAnimBlendAssociation_004AA890(anim, clump, hierarchy);
        }
        Expressions(self)[i] = anim;
        anim = Expressions(self)[i];
        anim->flags |= (uint16_t)FaceAnim_t_GetBlendFlags_005F8530(self);
    }
    return true;
}

// Blends the face towards the expression of the current emotion.
// @fn 0x005F86F0 void(ecx)
extern "C" void FaceAnim_t_ApplyEmotion_005F86F0(FaceAnim_t* self)
{
    Clump_t* clump = FaceAnim_t_GetFaceClump_005F8510(self);
    CAnimBlendClumpData_t* animData = (CAnimBlendClumpData_t*)clump->extraData;
    if (self->expressions == nullptr || self->emotion == 0 || animData == nullptr) {
        return;
    }
    CAnimBlendAssociation* target = Expressions(self)[FaceAnim_t_EmotionToExpression_005F8690(self->emotion)];

    bool isPlaying = false;
    for (CAnimBlendAssociation* anim = (CAnimBlendAssociation*)animData->firstAssociation; anim != nullptr;
         anim = (CAnimBlendAssociation*)anim->next) {
        if (anim == target) {
            isPlaying = true;
        } else {
            float blend = (float)((1.0 - g_EmotionBlend_006D8E94) * anim->blendAmount);
            TvGlitch_t_SetHeight_0054FEA0(anim, blend);
        }
    }
    if (isPlaying) {
        TvGlitch_t_SetHeight_0054FEA0(target, g_EmotionBlend_006D8E94);
    } else {
        uint16_t flags = (uint16_t)(FaceAnim_t_GetBlendFlags_005F8530(self) | ANIM_LOOP);
        CAnimBlendClumpData_t_AddAssociation_004AB7B0(animData, target, flags, 0.0f, g_EmotionBlend_006D8E94);
    }
}

// Shows the mouth shape for the current position of the speech, blending over from the last one.
// @fn 0x005F8890 void(ecx)
extern "C" void FaceAnim_t_UpdateLipSync_005F8890(FaceAnim_t* self)
{
    const LipSyncKey* keys = (const LipSyncKey*)self->slot.buffer;
    uint32_t phoneme = PHONEME_NONE;
    for (uint32_t i = 0; i < self->slot.size; i++) {
        if (keys[i].endPosition >= self->position) {
            phoneme = keys[i].phoneme;
            break;
        }
    }

    Clump_t* clump = FaceAnim_t_GetFaceClump_005F8510(self);
    CAnimBlendClumpData_t* animData = (CAnimBlendClumpData_t*)clump->extraData;
    if (self->phoneme != (int32_t)phoneme) {
        self->phoneme = (int32_t)phoneme;
        uint8_t expression = FaceAnim_t_PhonemeToExpression_005F8460((int32_t)phoneme);
        if (self->previousExpression != nullptr && self->previousExpression != self->currentExpression) {
            CAnimBlendClumpData_t_RemoveAssociation_004AB660(
                animData, (CAnimBlendAssociation*)self->previousExpression);
        }
        self->previousExpression = self->currentExpression;
        CAnimBlendAssociation* anim = Expressions(self)[expression];
        self->currentExpression = anim;
        float blend = anim == self->previousExpression ? 1.0f : 0.0f;
        uint16_t flags = (uint16_t)FaceAnim_t_GetBlendFlags_005F8530(self);
        CAnimBlendClumpData_t_AddAssociation_004AB7B0(animData, anim, flags, 0.0f, blend);
        CAnimBlendAssociation_Start_004AAB80((CAnimBlendAssociation*)self->currentExpression, 0.0f);
    }

    float frameTime = g_FrameTime_006ECE68;
    if (!(frameTime > 0.0f)) {
        frameTime = 0.0001f;
    }
    CAnimBlendAssociation* current = (CAnimBlendAssociation*)self->currentExpression;
    float blend = current->blendAmount;
    if (blend < 1.0f) {
        float step = (float)((double)g_LipSyncBlendSpeed_006D8E24 * frameTime);
        blend = (float)((double)blend + step);
        if (blend > 1.0f) {
            blend = 1.0f;
        }
    }
    TvGlitch_t_SetHeight_0054FEA0(current, blend);

    CAnimBlendAssociation* previous = (CAnimBlendAssociation*)self->previousExpression;
    if (previous != nullptr && previous != self->currentExpression) {
        float rest = (float)(1.0 - blend);
        if (rest > 0.0f) {
            TvGlitch_t_SetHeight_0054FEA0(previous, rest);
        } else {
            CAnimBlendClumpData_t_RemoveAssociation_004AB660(animData, previous);
            self->previousExpression = nullptr;
        }
    }
}

// Starts the lip sync for what the ped says now: its scripted stream, or the line last played in
// its speech context, spoken by "<voice>_<number>" or the generic character. Returns whether the
// face is playing.
// @fn 0x005F8A60 eax(ecx)
extern "C" int32_t FaceAnim_t_StartSpeech_005F8A60(FaceAnim_t* self)
{
    Clump_t* clump = FaceAnim_t_GetFaceClump_005F8510(self);
    CAnimBlendClumpData_t* animData = (CAnimBlendClumpData_t*)clump->extraData;
    if (animData == nullptr) {
        return 0;
    }

    cSpeechManager* speech = cSpeechManager_GetInstance_004CB2A0();
    char character[64] = "GENERIC";
    uint32_t context = 0;
    int32_t line = -1;
    ScriptedStream_t* stream =
        cSpeechManager_GetScriptedStreamOf_004CB6F0(speech, (const void*)FaceAnim_t_GetPed_005F8500(self));
    if (stream != nullptr) {
        line = 0;
        strncpy(character, (const char*)FaceAnim_t_GetPed_005F8500(stream), sizeof(character));  // stream->name
    } else {
        const CPed* ped = (const CPed*)FaceAnim_t_GetPed_005F8500(self);
        context = AT(uint16_t, ped, 0x244) - FIRST_SPEECH_CONTEXT;
        if (context < NUM_SPEECH_CONTEXTS) {
            // One more than the array has: the original's limit is 60 as well.
            const uint8_t* isPooled = &AT(uint8_t, speech, 0x339F);
            const uint8_t* isGeneric = &AT(uint8_t, speech, 0x3364);
            if (isPooled[context] != 0) {
                cSpeechManager_FindCharacter_007D6FE0(speech, character);  // result not used
            } else {
                if (isGeneric[context] == 0) {
                    ped = (const CPed*)FaceAnim_t_GetPed_005F8500(self);
                    const char* voice = ((const CPedTypeData*)ped->typeData)->voice;
                    int32_t numVoices = cSpeechManager_CountCharactersWithPrefix_00459690(speech, voice);
                    if (numVoices > 0) {
                        ped = (const CPed*)FaceAnim_t_GetPed_005F8500(self);
                        uint32_t number = AT(uint32_t, &ped->textureVariant, 0) % (uint32_t)numVoices + 1;
                        _snprintf(character, sizeof(character), "%s_%d", voice, number);
                    }
                }
                int32_t index = cSpeechManager_FindCharacter_007D6FE0(speech, character);
                line = cSpeechManager_GetLastLinePlayed_004CB510(speech, (word_t)index, context);
            }
        }
    }

    if (line != -1
        && cSpeechManager_GetLipsyncData_007D79A0(speech, &self->slot, character, (int32_t)(context + 1), line)) {
        self->position = 0;
        self->phoneme = 0;
        self->playing = 1;
    }

    if (self->playing != 0) {
        if (!FaceAnim_t_LoadExpressions_005F8540(self, clump)) {
            FaceAnim_t_Stop_005F8800(self);
            return 0;
        }
        FaceAnim_t_StopAll_005F8650(self, animData);
        CAnimBlendAssociation* anim = Expressions(self)[EAT_DEFAULT];
        self->currentExpression = anim;
        uint16_t flags = (uint16_t)FaceAnim_t_GetBlendFlags_005F8530(self);
        CAnimBlendClumpData_t_AddAssociation_004AB7B0(animData, anim, flags, 0.0f, 1.0f);
    }
    return self->playing;
}
