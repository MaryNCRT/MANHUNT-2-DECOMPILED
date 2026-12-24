// Animation helpers: advancing the crouch and jump body states, key frame animations of the
// menus, bone lookup in a skeleton, and the face animation (lip sync and emotions).
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AnimNameFilter_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/FaceAnimSlot_t.h"
#include "mh2/classes/FaceAnim_t.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/HierarchyBone_t.h"
#include "mh2/classes/HierarchyKey_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/KeyFrameAnim_t.h"
#include "mh2/classes/KeyFrame_t.h"
#include "mh2/classes/String_t.h"

namespace {

// Body states; the names are the game's own BT_ strings.
enum BodyState : int32_t {
    BT_MOVE1 = 0x06,
    BT_DAMAGE = 0x0D,
    BT_DIE = 0x0E,
    BT_JUMP_LAUNCH = 0x13,
    BT_JUMP_LAND = 0x15,
    BT_CLIMABLE_BASE_MOUNT = 0x16,
    BT_CLIMABLE_MOVE = 0x18,
    BT_CLIMABLE_TOP_DISMOUNT = 0x1A,
    BT_FALL_LAUNCH = 0x27,
    BT_FALL_FLAIL = 0x28,
    BT_FALL_FLAIL_DEATH = 0x29,
    BT_FALL_GETUP = 0x2F,
    BT_CROUCH = 0x44,
    BT_CRAWL = 0x45,
    BT_CROUCH_IDLE = 0x46,
    BT_CROUCH_TURN = 0x47,
    BT_CROUCH_TURN_180 = 0x48,
    BT_CROUCH_SIDESTEP = 0x49,
    BT_CROUCH_UP = 0x4A,
};

// Torso states; the names are the game's own TT_ strings.
enum TorsoState : int32_t {
    TT_AIM1 = 1,
    TT_AIM2 = 2,
    TT_FIRE = 3,
    TT_HOLSTER = 16,
    TT_SELECT = 17,
    TT_RELOAD1 = 18,
    TT_RELOAD2 = 19,
    TT_BLOCK = 21,
    TT_BLOCK_LEFT = 22,
    TT_BLOCK_RIGHT = 23,
};

const uint32_t NUM_EXPRESSIONS = 14;
const uint32_t NUM_SLIDE_KEYS = 7;
const int32_t NUM_LIP_SYNC_BUFFERS = 9;

// Indices into FaceAnim_t::expressions; the names are the animations'.
enum Expression : uint8_t {
    EAT_MBPX = 0,
    EAT_AAAOOW = 1,
    EAT_IHAEAHEYAY = 2,
    EAT_AW = 3,
    EAT_NNGCHJDHDGTKZ = 4,
    EAT_IYEHY = 5,
    EAT_UWUHOY = 6,
    EAT_FV = 7,
    EAT_LEL = 8,
    EAT_W = 9,
    EAT_RER = 10,
    EAT_DEFAULT = 11,
    EAT_ANGER = 12,
    EAT_EXEC = 13,
};

// One point of the menu slide curve, both as fractions of the whole.
struct SlideKey {
    float position;
    float time;
};

// A shared buffer for lip sync data.
struct LipSyncBuffer {
    bool inUse;
    uint32_t size;
    void* data;
};

}  // namespace

extern "C" {
extern SlideKey g_SlideCurve_006A5CE4[NUM_SLIDE_KEYS];
extern LipSyncBuffer g_LipSyncBuffers_006D8E28[NUM_LIP_SYNC_BUFFERS];
extern FixedPool_t g_AnimAssociationPool_006EB448;

void CPedBodyAnim_t_UpdateBlend_00489F50(CPedBodyAnim_t* self, int32_t waitForEnd, int32_t instant);
word_t StartJumpGlide_005176D0(CPedBodyAnim_t* self, int32_t animId);
void vector_KeyFrame_t_push_back_00552DA0(void* self, const KeyFrame_t* key);
void _invalid_parameter_noinfo_00618954();
void sort_KeyFrame_t_sort_00554890(KeyFrame_t* first, KeyFrame_t* last, int32_t count, uint8_t predicate);
void Mem_Free_00580EF0(void* memory);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
bool AnimNameFilter_t_IsUsedByLevelItems_00588D20(AnimNameFilter_t* self);
bool AnimNameFilter_t_IsWeaponJumpAnim_00588DD0(AnimNameFilter_t* self);
bool AnimNameFilter_t_IsEnvExecutionNeeded_00588E80(AnimNameFilter_t* self);
HierarchyKey_t* Hierarchy_t_GetBoneKey_005BB830(Clump_t* clump, int32_t index);
void Sub_004ADEA0(Hierarchy_t* self, bool a1);
void CAnimBlendClumpData_t_UnlinkAll_004CD580(CAnimBlendClumpData_t* self);
void CAnimBlendClumpData_t_RemoveAssociation_004AB660(CAnimBlendClumpData_t* self, CAnimBlendAssociation* association);
CAnimBlendAssociation* CAnimBlendClumpData_t_AddAssociation_004AB7B0(CAnimBlendClumpData_t* self,
    CAnimBlendAssociation* association, uint16_t flags, float startTime, float blendAmount);
void CAnimBlendClumpData_t_UpdateAnims_004AC860(CAnimBlendClumpData_t* self, Hierarchy_t* hierarchy, float timeStep, int32_t a3);
bool FaceAnim_t_LoadExpressions_005F8540(FaceAnim_t* self, Clump_t* clump);
int32_t aGEN_Array_IsAllocated_0056A9C0(FaceAnim_t* self);  // returns the word at +4, here "playing"
void QueueAnimDelete_007D1270(CAnimBlendAssociation* association);
}
// @abi 0x00489F50 void(ecx,s0,s1)
// @abi 0x005176D0 eax(s0,s1)
// @abi 0x00552DA0 void(ecx,s0)
// @abi 0x00618954 void()
// @abi 0x00554890 void(s0,s1,s2,s3:b)
// @abi 0x00588D20 al(ecx)
// @abi 0x00588DD0 al(ecx)
// @abi 0x00588E80 al(ecx)
// @abi 0x005BB830 eax(ecx,s0)
// @abi 0x004ADEA0 void(ecx,s0:b)
// @abi 0x004CD580 void(ecx)
// @abi 0x004AB660 void(ecx,s0)
// @abi 0x004AB7B0 eax(ecx,s0,s1:w,s2,s3)
// @abi 0x004AC860 void(ecx,s0,s1,s2)
// @abi 0x005F8540 al(ecx,s0)
// @abi 0x0056A9C0 eax(ecx)
// @abi 0x007D1270 void(s0)

// ---------------------------------------------------------------- body states

// Advances the crouched turn; some requested states may cut it short.
// @fn 0x00516760 void(s0)
extern "C" void AdvanceCrouchTurn_00516760(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 0);
    switch (self->requestedState) {
    case BT_CROUCH_UP:
    case BT_MOVE1:
    case BT_CRAWL:
    case BT_CROUCH:
    case BT_CROUCH_IDLE:
    case BT_CROUCH_SIDESTEP:
        self->m_blendDone = 1;
        break;
    }
}

// Advances the crouched half turn, which starts without a blend.
// @fn 0x005167A0 void(s0)
extern "C" void AdvanceCrouchTurn180_005167A0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
    switch (self->requestedState) {
    case BT_CROUCH_UP:
    case BT_MOVE1:
    case BT_CRAWL:
    case BT_CROUCH:
    case BT_CROUCH_IDLE:
    case BT_CROUCH_SIDESTEP:
        self->m_blendDone = 1;
        break;
    }
}

// Advances the crouched sidestep; some requested states may cut it short.
// @fn 0x005167E0 void(s0)
extern "C" void AdvanceCrouchSidestep_005167E0(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 0);
    switch (self->requestedState) {
    case BT_CROUCH_UP:
    case BT_CRAWL:
    case BT_MOVE1:
    case BT_CROUCH:
    case BT_CROUCH_IDLE:
    case BT_CROUCH_TURN_180:
    case BT_CROUCH_TURN:
        self->m_blendDone = 1;
        break;
    }
}

// Advances the glide of a jump, which lasts until a landing or a fall is requested.
// @fn 0x00517570 void(s0)
extern "C" void AdvanceJumpGlide_00517570(CPedBodyAnim_t* self)
{
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, 1);
    int32_t requested = self->requestedState;
    bool done = requested == BT_JUMP_LAND || requested == BT_FALL_FLAIL || requested == BT_FALL_FLAIL_DEATH;
    self->m_blendDone = done ? 1 : 0;
}

// Advances the launch of a jump and goes on to the matching glide animation.
// @fn 0x005179C0 void(s0)
extern "C" void AdvanceJumpLaunch_005179C0(CPedBodyAnim_t* self)
{
    int32_t launchAnim = self->animIds[BT_JUMP_LAUNCH];
    CPedBodyAnim_t_UpdateBlend_00489F50(self, 1, launchAnim != 0x470 ? 1 : 0);
    ((CEntityAnim*)self->m_pPed->entityAnim)->applyMovement = false;
    if (self->currentState == BT_JUMP_LAUNCH) {
        StartJumpGlide_005176D0(self, launchAnim + 6);
    }
}

// True unless the ped is being hurt, dying or falling.
// @fn 0x0051C610 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_CanTurn_0051C610(CPedBodyAnim_t* self)
{
    int32_t state = self->currentState;
    if (state == BT_DAMAGE || state == BT_DIE) {
        return 0;
    }
    return state < BT_FALL_LAUNCH || state > BT_FALL_GETUP;
}

// True while getting on or off something climbable, but not while climbing along it.
// @fn 0x00597F30 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsMountingClimbable_00597F30(CPedBodyAnim_t* self)
{
    int32_t state = self->currentState;
    return state >= BT_CLIMABLE_BASE_MOUNT && state <= BT_CLIMABLE_TOP_DISMOUNT && state != BT_CLIMABLE_MOVE;
}

// ---------------------------------------------------------------- torso states

// @fn 0x00597F80 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsBlockRequested_00597F80(CPedTorsoAnim_t* self)
{
    int32_t state = self->m_requestedState;
    return state == TT_BLOCK || state == TT_BLOCK_LEFT || state == TT_BLOCK_RIGHT;
}

// True while the ped puts a weapon away or takes one out.
// @fn 0x00597FA0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsSwitchingWeapon_00597FA0(CPedTorsoAnim_t* self)
{
    return self->m_state == TT_HOLSTER || self->m_state == TT_SELECT;
}

// @fn 0x00597FC0 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_IsWeaponSwitchRequested_00597FC0(CPedTorsoAnim_t* self)
{
    return self->m_requestedState == TT_HOLSTER || self->m_requestedState == TT_SELECT;
}

// True if the torso was aiming with an animation numbered 15 or higher.
// @fn 0x005B3900 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_WasAiming_005B3900(CPedTorsoAnim_t* self)
{
    int32_t state = self->previousState;
    return (state == TT_AIM1 || state == TT_AIM2) && self->stateAnim[state] >= 15;
}

// True if the torso was firing with an animation numbered 70 or higher.
// @fn 0x005B3920 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_WasFiring_005B3920(CPedTorsoAnim_t* self)
{
    return self->previousState == TT_FIRE && self->stateAnim[TT_FIRE] >= 70;
}

// True if the torso was reloading with one of four particular animations.
// @fn 0x005B3940 eax(ecx)
extern "C" int32_t CPedTorsoAnim_t_WasReloading_005B3940(CPedTorsoAnim_t* self)
{
    int32_t state = self->previousState;
    if (state != TT_RELOAD1 && state != TT_RELOAD2) {
        return 0;
    }
    int32_t anim = self->stateAnim[state];
    return anim == 0x161 || anim == 0x162 || anim == 0x164 || anim == 0x165;
}

// ---------------------------------------------------------------- key frame animations

// Sets offset and scale to the mix of two keys; the time is left alone.
// @fn 0x005513C0 void(ecx,s0,s1,s2)
extern "C" void KeyFrame_t_Lerp_005513C0(KeyFrame_t* self, const KeyFrame_t* from, const KeyFrame_t* to, float fraction)
{
    float deltaX = to->offsetX - from->offsetX;
    float deltaY = to->offsetY - from->offsetY;
    float stepX = deltaX * fraction;
    float stepY = deltaY * fraction;
    float x = from->offsetX + stepX;
    float y = from->offsetY + stepY;
    self->offsetX = x;
    self->offsetY = y;

    deltaX = to->scaleX - from->scaleX;
    deltaY = to->scaleY - from->scaleY;
    stepX = deltaX * fraction;
    stepY = deltaY * fraction;
    x = from->scaleX + stepX;
    y = from->scaleY + stepY;
    self->scaleX = x;
    self->scaleY = y;
}

// Sorts the keys by time.
// @fn 0x005549E0 void(ecx)
extern "C" void KeyFrameAnim_t_SortKeys_005549E0(KeyFrameAnim_t* self)
{
    KeyFrame_t* last = self->end;
    if (self->begin > last) {
        _invalid_parameter_noinfo_00618954();  // checked iterators
    }
    KeyFrame_t* first = self->begin;
    if (first > self->end) {
        _invalid_parameter_noinfo_00618954();
    }
    // divided in bytes, like the original: a pointer difference may assume there is no remainder
    int32_t count = (int32_t)((uintptr_t)last - (uintptr_t)first) / (int32_t)sizeof(KeyFrame_t);
    sort_KeyFrame_t_sort_00554890(first, last, count, 0);
    self->sorted = true;
}

// Adds a key and makes the animation at least as long as the key's time.
static inline void AddKey(KeyFrameAnim_t* anim, const KeyFrame_t* key)
{
    anim->duration = anim->duration > key->time ? anim->duration : key->time;
    vector_KeyFrame_t_push_back_00552DA0(anim->unk_8, key);
    KeyFrameAnim_t_SortKeys_005549E0(anim);
}

// @fn 0x00552ED0 void(ecx,s0)
extern "C" void KeyFrameAnim_t_AddKey_00552ED0(KeyFrameAnim_t* self, const KeyFrame_t* key)
{
    AddKey(self, key);
}

// Fills the animation with a slide from 0 to (to - from) along the slide curve.
// @fn 0x00552F10 void(s0,s1,s2,s3)
extern "C" void KeyFrameAnim_t_BuildSlideOut_00552F10(KeyFrameAnim_t* anim, float from, float to, float duration)
{
    KeyFrame_t key;
    key.scaleX = 1.0f;
    key.scaleY = 1.0f;
    float distance = to - from;
    for (uint32_t i = 0; i < NUM_SLIDE_KEYS; i++) {
        key.offsetX = g_SlideCurve_006A5CE4[i].position * distance;
        key.offsetY = 0.0f;
        key.time = g_SlideCurve_006A5CE4[i].time * duration;
        AddKey(anim, &key);
    }
    anim->duration = duration;
}

// Fills the animation with a slide from (from - to) to 0 along the slide curve.
// @fn 0x00552FB0 void(s0,s1,s2,s3)
extern "C" void KeyFrameAnim_t_BuildSlideIn_00552FB0(KeyFrameAnim_t* anim, float from, float to, float duration)
{
    KeyFrame_t key;
    key.scaleX = 1.0f;
    key.scaleY = 1.0f;
    float distance = from - to;
    for (uint32_t i = 0; i < NUM_SLIDE_KEYS; i++) {
        key.offsetX = (float)((1.0 - g_SlideCurve_006A5CE4[i].position) * distance);
        key.offsetY = 0.0f;
        key.time = g_SlideCurve_006A5CE4[i].time * duration;
        AddKey(anim, &key);
    }
    anim->duration = duration;
}

// Frees the keys.
// @fn 0x00554A50 void(ecx)
extern "C" void KeyFrameAnim_t_Dtor_00554A50(KeyFrameAnim_t* self)
{
    KeyFrame_t* keys = self->begin;
    self->begin = nullptr;
    self->end = nullptr;
    self->capacity = nullptr;
    if (keys != nullptr) {
        Mem_Free_00580EF0(keys);
    }
}

// ---------------------------------------------------------------- which animations a level needs

// True for the few animations every level needs.
// @fn 0x00588CB0 al(ecx)
extern "C" bool AnimNameFilter_t_IsAlwaysNeeded_00588CB0(AnimNameFilter_t* self)
{
    return String_t_Equals_005FDA80(AT(String_t*, self, 0), "AI_REACTTOCLIMBING01")
        || String_t_Equals_005FDA80(AT(String_t*, self, 0), "AI_CRAWL_FROM_BACK")
        || String_t_Equals_005FDA80(AT(String_t*, self, 0), "AI_CRAWL_FROM_FRONT")
        || String_t_Equals_005FDA80(AT(String_t*, self, 0), "EXEC_JUMP_ATTACK_ANIM")
        || String_t_Equals_005FDA80(AT(String_t*, self, 0), "EXECUTE_FAILED_ATTEMPT")
        || String_t_Equals_005FDA80(AT(String_t*, self, 0), "QTM_FAIL_01");
}

// @fn 0x00589060 eax(ecx)
extern "C" int32_t AnimNameFilter_t_IsNeeded_00589060(AnimNameFilter_t* self)
{
    return AnimNameFilter_t_IsUsedByLevelItems_00588D20(self)
        || AnimNameFilter_t_IsWeaponJumpAnim_00588DD0(self)
        || AnimNameFilter_t_IsAlwaysNeeded_00588CB0(self)
        || AnimNameFilter_t_IsEnvExecutionNeeded_00588E80(self);
}

// ---------------------------------------------------------------- bones of a clump

// Index of the bone with this id in the clump's skeleton, -1 if there is none.
// @fn 0x005BB800 eax(ecx,s0)
extern "C" int32_t Hierarchy_t_FindBoneIndex_005BB800(Clump_t* clump, int32_t boneId)
{
    const Hierarchy_t* hierarchy = clump->hierarchy;
    int32_t numBones = hierarchy->numBones;
    for (int32_t i = 0; i < numBones; i++) {
        if (hierarchy->bones[i].id == boneId) {
            return i;
        }
    }
    return -1;
}

// The current rotation and translation of a bone, null if there is no such bone.
// @fn 0x005BB840 eax(ecx,s0)
extern "C" HierarchyKey_t* Hierarchy_t_FindBoneKey_005BB840(Clump_t* clump, int32_t boneId)
{
    int32_t index = Hierarchy_t_FindBoneIndex_005BB800(clump, boneId);
    if (index == -1) {
        return nullptr;
    }
    return Hierarchy_t_GetBoneKey_005BB830(clump, index);
}

// Reads a bone key; either output may be null.
// @fn 0x005BB870 void(s0,s1,s2)
extern "C" void Hierarchy_t_UnpackBoneKey_005BB870(const HierarchyKey_t* key, Quat* rotation, float* translation)
{
    if (rotation != nullptr) {
        rotation->x = -key->rotation.x;
        rotation->y = -key->rotation.y;
        rotation->z = -key->rotation.z;
        rotation->w = key->rotation.w;
    }
    if (translation != nullptr) {
        translation[0] = key->translation[0];
        translation[1] = key->translation[1];
        translation[2] = key->translation[2];
        translation[3] = key->translation[3];
    }
}

// Does not check that the bone exists.
// @fn 0x005BB8C0 void(ecx,s0,s1,s2)
extern "C" void Hierarchy_t_GetBoneTransform_005BB8C0(Clump_t* clump, int32_t boneId, Quat* rotation, float* translation)
{
    Hierarchy_t_UnpackBoneKey_005BB870(Hierarchy_t_FindBoneKey_005BB840(clump, boneId), rotation, translation);
}

// Writes a bone key; a null input leaves that part alone.
// @fn 0x005BB8E0 void(s0,s1,s2)
extern "C" void Hierarchy_t_PackBoneKey_005BB8E0(HierarchyKey_t* key, const Quat* rotation, const float* translation)
{
    if (rotation != nullptr) {
        key->rotation.x = -rotation->x;
        key->rotation.y = -rotation->y;
        key->rotation.z = -rotation->z;
        key->rotation.w = rotation->w;
    }
    if (translation != nullptr) {
        key->translation[0] = translation[0];
        key->translation[1] = translation[1];
        key->translation[2] = translation[2];
        key->translation[3] = translation[3];
    }
}

// Does not check that the bone exists.
// @fn 0x005BB930 void(ecx,s0,s1,s2)
extern "C" void Hierarchy_t_SetBoneTransform_005BB930(Clump_t* clump, int32_t boneId, const Quat* rotation, const float* translation)
{
    Hierarchy_t_PackBoneKey_005BB8E0(Hierarchy_t_FindBoneKey_005BB840(clump, boneId), rotation, translation);
}

// Makes a frame follow a bone; an unknown bone counts as the first one.
// @fn 0x005BBA00 void(ecx,s0,s1)
extern "C" void Hierarchy_t_AttachFrameToBone_005BBA00(Clump_t* clump, Frame_t* frame, int32_t boneId)
{
    int32_t index = Hierarchy_t_FindBoneIndex_005BB800(clump, boneId);
    if (index == -1) {
        index = 0;
    }
    clump->hierarchy->bones[index].attachedFrame = frame;
    Sub_004ADEA0(clump->hierarchy, true);
}

// Lets go of the frame that follows a bone; an unknown bone counts as the first one.
// @fn 0x005BBA30 void(ecx,s0)
extern "C" void Hierarchy_t_DetachFrameFromBone_005BBA30(Clump_t* clump, int32_t boneId)
{
    int32_t index = Hierarchy_t_FindBoneIndex_005BB800(clump, boneId);
    if (index == -1) {
        index = 0;
    }
    clump->hierarchy->bones[index].attachedFrame = nullptr;
}

// ---------------------------------------------------------------- face animation

// Gives the lip sync buffer back.
// @fn 0x005F83D0 void(ecx)
extern "C" void FaceAnimSlot_t_Release_005F83D0(FaceAnimSlot_t* self)
{
    if (self->buffer != nullptr) {
        for (LipSyncBuffer& buffer : g_LipSyncBuffers_006D8E28) {
            if (buffer.data == self->buffer && buffer.inUse) {
                buffer.inUse = false;
            }
        }
    }
    self->buffer = nullptr;
    self->size = 0;
}

// Takes the first free lip sync buffer that is larger than size. Fails if the slot has one already.
// @fn 0x005F8400 al(ecx,s0)
extern "C" bool FaceAnimSlot_t_Acquire_005F8400(FaceAnimSlot_t* self, uint32_t size)
{
    if (self->buffer != nullptr) {
        return false;
    }
    for (LipSyncBuffer& buffer : g_LipSyncBuffers_006D8E28) {
        if (size < buffer.size && !buffer.inUse) {
            buffer.inUse = true;
            self->buffer = buffer.data;
            self->size = size;
            return true;
        }
    }
    return false;
}

// The mouth shape for a phoneme of the lip sync data.
// @fn 0x005F8460 al(s0)
extern "C" uint8_t FaceAnim_t_PhonemeToExpression_005F8460(int32_t phoneme)
{
    switch (phoneme) {
    case 0: case 15: case 17: case 32: case 37:
        return EAT_MBPX;
    case 10: case 13: case 35:
        return EAT_AAAOOW;
    case 11: case 12: case 16: case 23: case 26: case 27:
        return EAT_IHAEAHEYAY;
    case 14:
        return EAT_AW;
    case 18: case 19: case 20: case 25: case 29: case 30: case 33: case 34:
    case 39: case 40: case 41: case 42: case 48: case 49:
        return EAT_NNGCHJDHDGTKZ;
    case 21: case 28: case 47:
        return EAT_IYEHY;
    case 36: case 43: case 44:
        return EAT_UWUHOY;
    case 24: case 45:
        return EAT_FV;
    case 31:
        return EAT_LEL;
    case 46:
        return EAT_W;
    case 22: case 38:
        return EAT_RER;
    default:
        return EAT_DEFAULT;
    }
}

// The clump that carries the face: the player's own, or the separate head of other peds.
// Null if such a ped has no head.
// @fn 0x005F8510 eax(ecx)
extern "C" Clump_t* FaceAnim_t_GetFaceClump_005F8510(FaceAnim_t* self)
{
    CPed* ped = (CPed*)self->ped;
    if (self->isNotPlayer == 0) {
        return (Clump_t*)ped->clump;
    }
    CEntity* head = (CEntity*)ped->head;
    return head != nullptr ? (Clump_t*)head->clump : nullptr;
}

// Association flags for face animations: 0x20 (partial) on the player, whose face is part of the body.
// @fn 0x005F8530 eax(ecx)
extern "C" int32_t FaceAnim_t_GetBlendFlags_005F8530(FaceAnim_t* self)
{
    return self->isNotPlayer != 0 ? 0 : 0x20;
}

// Takes all face animations off the clump.
// @fn 0x005F8650 void(ecx,s0)
extern "C" void FaceAnim_t_StopAll_005F8650(FaceAnim_t* self, CAnimBlendClumpData_t* animData)
{
    if (self->isNotPlayer != 0) {
        CAnimBlendClumpData_t_UnlinkAll_004CD580(animData);
        return;
    }
    for (uint32_t i = 0; i < NUM_EXPRESSIONS; i++) {
        CAnimBlendClumpData_t_RemoveAssociation_004AB660(animData, ((CAnimBlendAssociation**)self->expressions)[i]);
    }
}

// @fn 0x005F8690 al(s0)
extern "C" uint8_t FaceAnim_t_EmotionToExpression_005F8690(int32_t emotion)
{
    switch (emotion) {
    case 1:
        return EAT_ANGER;
    case 2:
        return EAT_EXEC;
    default:
        return EAT_DEFAULT;
    }
}

// Sets the emotion, loading the expressions if needed. Returns 0 if they cannot be loaded.
// @fn 0x005F86B0 eax(ecx,s0)
extern "C" int32_t FaceAnim_t_SetEmotion_005F86B0(FaceAnim_t* self, int32_t emotion)
{
    if (self->emotion != emotion) {
        Clump_t* clump = FaceAnim_t_GetFaceClump_005F8510(self);
        if (clump->extraData != nullptr && !FaceAnim_t_LoadExpressions_005F8540(self, clump)) {
            return 0;
        }
        self->emotion = emotion;
    }
    return 1;
}

// Ends the speech: puts the face in its default pose and gives the lip sync buffer back.
// @fn 0x005F8800 void(ecx)
extern "C" void FaceAnim_t_Stop_005F8800(FaceAnim_t* self)
{
    if (aGEN_Array_IsAllocated_0056A9C0(self) == 0) {  // not playing
        return;
    }
    Clump_t* clump = FaceAnim_t_GetFaceClump_005F8510(self);
    CAnimBlendClumpData_t* animData = (CAnimBlendClumpData_t*)clump->extraData;
    if (animData != nullptr && self->expressions != nullptr) {
        FaceAnim_t_StopAll_005F8650(self, animData);
        uint16_t flags = (uint16_t)FaceAnim_t_GetBlendFlags_005F8530(self);
        CAnimBlendClumpData_t_AddAssociation_004AB7B0(
            animData, ((CAnimBlendAssociation**)self->expressions)[EAT_DEFAULT], flags, 0.0f, 1.0f);
        CAnimBlendClumpData_t_UpdateAnims_004AC860(animData, clump->hierarchy, 0.1f, 1);
        CAnimBlendClumpData_t_RemoveAssociation_004AB660(
            animData, ((CAnimBlendAssociation**)self->expressions)[EAT_DEFAULT]);
    }
    if (self->slot.buffer != nullptr) {
        FaceAnimSlot_t_Release_005F83D0(&self->slot);
    }
    self->playing = 0;
}

// Destructor: stops the speech and deletes the expressions.
// @fn 0x005F8A20 void(ecx)
extern "C" void FaceAnim_t_Dtor_005F8A20(FaceAnim_t* self)
{
    FaceAnim_t_Stop_005F8800(self);
    if (self->expressions != nullptr) {
        for (uint32_t i = 0; i < NUM_EXPRESSIONS; i++) {
            QueueAnimDelete_007D1270(((CAnimBlendAssociation**)self->expressions)[i]);
        }
        Mem_Free_00580EF0(self->expressions);
    }
}

// Runs at exit: destroys the pool that animation associations are allocated from.
// @fn 0x00635A60 void()
extern "C" void StaticDtorAnimAssociationPool_00635A60()
{
    if (!g_AnimAssociationPool_006EB448.externalStorage) {
        Mem_Free_00580EF0(g_AnimAssociationPool_006EB448.storage);
    }
}
