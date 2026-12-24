// Animation playback: the torso state machine's tick and shot, the head driver that turns a ped's
// head, one playing animation (CAnimBlendAssociation) with its time, speed and blend, the per-bone
// nodes that find and interpolate the keys, and the loading helpers for sequences and events.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAnimBlendNode_t.h"
#include "mh2/classes/CAnimBlendSequence_t.h"
#include "mh2/classes/CCompDriver.h"
#include "mh2/classes/CHeadDriver.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/HierarchyBone_t.h"
#include "mh2/classes/HierarchyKey_t.h"
#include "mh2/classes/Hierarchy_t.h"

namespace {

// Torso states; the names are the game's own TT_ strings.
enum TorsoState : int32_t {
    TT_DEFAULT = 0,
    TT_AIM1 = 1,
    TT_FIRE = 3,
    TT_MELEE_ATTACK1 = 6,
    TT_MELEE_ATTACK2 = 7,
    TT_MELEE_ATTACK3 = 8,
    TT_RELOAD1 = 18,
    TT_RELOAD2 = 19,
};

// Torso animation ids. Shots and reloads have one animation per gun type, in the same order.
enum TorsoAnim : int32_t {
    TAT_FIRE_FIRST = 0x38,
    TAT_FIRE_ZOOM_FIRST = 0x46,
    TAT_FIRE_ZOOM_CROUCH_FIRST = 0x53,
    TAT_RELOAD_FIRST = 0x151,
    TAT_RELOAD_SHOTGUN_COCK = 0x160,
    TAT_RELOAD_SHOTGUN_ZOOMCOCK = 0x161,
    TAT_RELOAD_SHOTGUN_ZOOMCOCK_C = 0x162,  // _C: crouching
};

enum GunType : int32_t {
    GUN_NONE = -1,
    GUN_SHOTGUN = 10,
};

// Body state, as GetBodyStateName calls it.
constexpr int32_t BT_TURN_BIG = 4;

// CAnimBlendAssociation::flags
enum AssociationFlags : uint16_t {
    ANIM_PLAYING = 0x02,
    ANIM_LOOP = 0x04,
    ANIM_DELETE_FADED = 0x08,  // unlink once it has blended out
    ANIM_PARTIAL = 0x20,       // moves only part of the body
    ANIM_MOVEMENT = 0x40,      // moves in step with the others that have this flag
    ANIM_REVERSED = 0x200,
};

// CAnimBlendNode_t::flags
enum NodeFlags : uint8_t {
    NODE_REVERSED = 0x01,
    NODE_HAS_TRANSLATION = 0x02,
    NODE_SKIP_SHORT_KEYS = 0x04,  // do not interpolate towards a key with hardly any time (?)
};

// Flags for the bone updates (004AB840, 004AC450)
enum UpdateFlags : uint32_t {
    UPDATE_ALL_BONES = 0x04,  // set when the caller wants more than the root bone moved
    UPDATE_HAS_PARTIAL = 0x10,
};

constexpr uint32_t SEQUENCE_HAS_TRANSLATION = 0x20000000;  // lowest key type bit of info
constexpr uint32_t NUM_KEYS_MASK = 0x1FFFC000;
constexpr int32_t MAX_BLENDED_ANIMS = 9;

// Offsets in an animation event (0xA0 bytes)
constexpr int32_t EVENT_TIME = 0x0;
constexpr int32_t EVENT_TYPE = 0x4C;  // 1 and 2 are effects
constexpr int32_t EVENT_POSITION = 0x5C;
constexpr int32_t EVENT_ROTATION = 0x68;
constexpr int32_t EVENT_MATRIX = 0x78;

// A key after decoding.
struct DecodedKey {
    Vec3 translation;
    uint8_t unk_C[0x4];
    Quat rotation;
    float deltaTime;
};
MH2_SIZE(DecodedKey, 0x24);

// What QuatSlerpSetup works out once per pair of keys; a node keeps it at 0x24.
struct SlerpSetup {
    float angle;
    float inverseSine;
    bool negate;
};
MH2_SIZE(SlerpSetup, 0xC);

}  // namespace

extern "C" {
extern float g_FrameTime_006ECE68;
extern void* g_KeyDecoders_00693ED4[8];
extern DecodedKey g_DecodedKey_006EB520;
extern Quat g_QuatIdentity_0076CAB0;
extern uint8_t vt_CAnimBlendAssociation_00659520[];

float GetFrameDelta_004892F0();
void CPedTorsoAnim_t_UpdateCurrentState_0041D416(CPedTorsoAnim_t* self);
void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t force);
int32_t CPedTorsoAnim_t_GetGunType_00431940(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_RequestState_004919C0(CPedTorsoAnim_t* self, int32_t state, int32_t anim, int32_t skipBlend);
int32_t CPedTorsoAnim_t_ForceStateChange_00493740(CPedTorsoAnim_t* self, int32_t skipBlend);
int32_t CPed_IsCrouching_004F8D70(CPed* self);

void Hierarchy_t_UnpackBoneKey_005BB870(const HierarchyKey_t* key, Quat* rotation, float* translation);
void Hierarchy_t_PackBoneKey_005BB8E0(HierarchyKey_t* key, const Quat* rotation, const float* translation);
int32_t Hierarchy_t_FindBoneIndex_005BB800(Clump_t* clump, int32_t boneId);
void CHeadDriver_SetTargetAngles_00494370(CHeadDriver* self, float yaw, float pitch);
void WrapAngle180_00494100(float* angle);

void Quat_t_SetAxisAngle_00494080(Quat* self, const Vec3* axis, float degrees);
void Quat_SetProduct_0057FBC0(Quat* self, const Quat* a, const Quat* b);
void Quat_Set_0057F720(Quat* self, float x, float y, float z, float w);
void Quat_ToMatrix_0057FAB0(const Quat* self, Matrix* out);
void QuatSlerpSetup_0057FC50(const Quat* from, const Quat* to, SlerpSetup* setup);
void Quat_SlerpFromSetup_0057FD10(Quat* self, const Quat* from, const Quat* to, const SlerpSetup* setup, float t);
void Matrix_SetIdentity_0057E390(Matrix* self);
void Vec3_Add_0060D800(Vec4* out, const void* a, const void* b);
void Vec3_Sub_0060D830(Vec4* out, const Vec3* a, const Vec3* b);
void Vec3_Scale_0060D860(Vec4* out, const void* a, float scale);
void Vec3_Negate_0060D8C0(Vec4* out, const Vec4* a);

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
Heap_t* GetHeap_00580E30();
void* Heap_t_Alloc_00580C30(Heap_t* self, uint32_t size);
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
void* CAnimBlendSequence_t_CAnimBlendSequence_004ADD90(CAnimBlendSequence_t* self);
void* Quat_t_SetIdentity_004AE020(void* self);
void* Sub_00476DE0(void* self);  // Matrix constructor: all zero but the last element, 1
HierarchyKey_t* MoveStructs20_007D1720(const HierarchyKey_t* first, const HierarchyKey_t* last, HierarchyKey_t* dest);
Matrix* MoveMatrices_007D16C0(const Matrix* first, const Matrix* last, Matrix* dest);

// The linker merged every "set the float at +0x18"; here it sets blendAmount.
void TvGlitch_t_SetHeight_0054FEA0(CAnimBlendAssociation* self, float blendAmount);
void CAnimBlendAssociation_Unlink_004AA9E0(CAnimBlendAssociation* self);
void CAnimBlendAssociation_SetReversedKeys_007D11F0(CAnimBlendAssociation* self, int32_t enable);
void CAnimBlendAssociation_UpdateFinished_004AAC40(CAnimBlendAssociation* self, int32_t numAnims, CAnimBlendAssociation** anims);
void CAnimBlendClumpData_t_UpdateRootFrame_004AB840(CAnimBlendClumpData_t* self, int32_t frame, Hierarchy_t* hierarchy, uint32_t flags);
void CAnimBlendClumpData_t_UpdateFrame_004AC450(CAnimBlendClumpData_t* self, int32_t frame, Hierarchy_t* hierarchy, uint32_t flags);
void CAnimBlendHierarchy_t_AddRef_007D15F0(CAnimBlendHierarchy_t* self);
CAnimBlendSequence_t* CAnimBlendHierarchy_t_GetSequence_004ACC80(CAnimBlendHierarchy_t* self, int32_t index);
int32_t CAnimBlendHierarchy_t_GetNumEvents_004ACB90(CAnimBlendHierarchy_t* self);
void* CAnimBlendHierarchy_t_GetEvent_004ACBA0(CAnimBlendHierarchy_t* self, int32_t index);
void CAnimBlendNode_t_SetSequence_004AD190(CAnimBlendNode_t* self, CAnimBlendSequence_t* sequence);
void CAnimBlendNode_t_SetReversed_004AD1D0(CAnimBlendNode_t* self, int32_t reversed);
DecodedKey* CAnimBlendSequence_t_GetKeyFrame_004AD130(CAnimBlendSequence_t* self, int32_t index);

// further down in this file
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
bool CAnimBlendNode_t_FindKeyFrame_004AD5A0(CAnimBlendNode_t* self);
void CAnimBlendNode_t_CalcDeltas_004AD310(CAnimBlendNode_t* self);
}
// @abi 0x004892F0 st0()
// @abi 0x0041D416 void(ecx)
// @abi 0x004930C0 void(ecx,s0)
// @abi 0x00431940 eax(ecx)
// @abi 0x004919C0 eax(ecx,s0,s1,s2)
// @abi 0x00493740 eax(ecx,s0)
// @abi 0x004F8D70 eax(ecx)
// @abi 0x005BB870 void(s0,s1,s2)
// @abi 0x005BB8E0 void(s0,s1,s2)
// @abi 0x005BB800 eax(ecx,s0)
// @abi 0x00494370 void(ecx,s0,s1)
// @abi 0x00494100 void(s0)
// @abi 0x00494080 void(ecx,s0,s1)
// @abi 0x0057FBC0 void(ecx,s0,s1)
// @abi 0x0057F720 void(ecx,s0,s1,s2,s3)
// @abi 0x0057FAB0 void(ecx,s0)
// @abi 0x0057FC50 void(s0,s1,s2)
// @abi 0x0057FD10 void(ecx,s0,s1,s2,s3)
// @abi 0x0057E390 void(ecx)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x00580E30 eax()
// @abi 0x00580C30 eax(ecx,s0)
// @abi 0x004149D0 void(s0,s1,s2,s3)
// @abi 0x007D1720 eax(s0,s1,s2)
// @abi 0x007D16C0 eax(s0,s1,s2)
// @abi 0x0054FEA0 void(ecx,s0)
// @abi 0x004AA9E0 void(ecx)
// @abi 0x007D11F0 void(ecx,s0)
// @abi 0x004AAC40 void(ecx,s0,s1)
// @abi 0x004AB840 void(ecx,s0,s1,s2)
// @abi 0x004AC450 void(ecx,s0,s1,s2)
// @abi 0x007D15F0 void(ecx)
// @abi 0x004ACC80 eax(ecx,s0)
// @abi 0x004ACB90 eax(ecx)
// @abi 0x004ACBA0 eax(ecx,s0)
// @abi 0x004AD190 void(ecx,s0)
// @abi 0x004AD1D0 void(ecx,s0)
// @abi 0x004AD130 eax(ecx,s0)

// Size of an array for operator new[]; all ones when it does not fit in 32 bits.
static inline uint32_t ArrayBytes(uint32_t count, uint32_t stride)
{
    uint64_t bytes = (uint64_t)count * stride;
    return bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes;
}

// new T[count] for a T with a destructor: the count is kept in the word before the array.
static inline void* NewArray(uint32_t count, uint32_t stride, void* constructor)
{
    uint32_t bytes = ArrayBytes(count, stride);
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(bytes > 0xFFFFFFFBu ? 0xFFFFFFFFu : bytes + 4);
    if (!block) {
        return nullptr;
    }
    *block = count;
    VectorConstructorIterator_004149D0(block + 1, stride, (int32_t)count, constructor);
    return block + 1;
}

static inline void DeleteArray(void* array)
{
    if (array) {
        Mem_Free_00580EF0((uint32_t*)array - 1);
    }
}

static inline CAnimBlendHierarchy_t* HierarchyOf(const CAnimBlendAssociation* anim)
{
    return (CAnimBlendHierarchy_t*)anim->hierarchy;
}

static inline CAnimBlendNode_t* NodeAt(const CAnimBlendAssociation* anim, int32_t index)
{
    return (CAnimBlendNode_t*)anim->nodes + index;
}

static inline CAnimBlendSequence_t* SequenceOf(const CAnimBlendNode_t* node)
{
    return (CAnimBlendSequence_t*)node->sequence;
}

static inline bool IsLooping(const CAnimBlendNode_t* node)
{
    return (((CAnimBlendAssociation*)node->association)->flags & ANIM_LOOP) != 0;
}

static inline int32_t NumKeys(const CAnimBlendSequence_t* sequence)
{
    return (sequence->info & NUM_KEYS_MASK) >> 14;
}

static inline void SetNumKeys(CAnimBlendSequence_t* sequence, int32_t count)
{
    sequence->info = (sequence->info & ~NUM_KEYS_MASK) | (((uint32_t)count << 14) & NUM_KEYS_MASK);
}

// A sequence with a single key is treated as if it had two (the decoder repeats the last one).
static inline int32_t NumPlayedKeys(const CAnimBlendSequence_t* sequence)
{
    int32_t count = NumKeys(sequence);
    return count == 1 ? 2 : count;
}

// Unpacks a key; from the last one on, the time step comes from the sequence.
static inline void DecodeKey(const CAnimBlendSequence_t* sequence, int32_t index, DecodedKey* out)
{
    int32_t last = NumKeys(sequence) - 1;
    CallC<void>(g_KeyDecoders_00693ED4[sequence->info >> 29], out, index > last ? last : index, sequence->keyFrames);
    if (index >= last) {
        out->deltaTime = sequence->lastDeltaTime;
    }
}

// Angle in radians; 0 for (0, 0).
static inline float Atan2OrZero(float y, float x)
{
    if (y == 0.0f && x == 0.0f) {
        return 0.0f;
    }
    return (float)atan2(y, x);
}

// ---- Torso state machine ----

// Per-frame tick: updates the current state, runs the two timers down and moves on to the next state.
// @fn 0x00493EC0 void(ecx)
extern "C" void CPedTorsoAnim_t_Update_00493EC0(CPedTorsoAnim_t* self)
{
    CPedTorsoAnim_t_UpdateCurrentState_0041D416(self);

    if (self->lockTimer > 0.0f) {
        float frameTime = g_FrameTime_006ECE68;
        if (!(frameTime > 0.0f)) {
            frameTime = 0.0001f;
        }
        self->lockTimer = self->lockTimer - frameTime;
        if (self->lockTimer < 0.0f) {
            self->lockTimer = 0.0f;
        }
    }

    int32_t state = self->m_state;
    if (self->timer > 0.0f && state != TT_MELEE_ATTACK1 && state != TT_MELEE_ATTACK2 && state != TT_MELEE_ATTACK3) {
        double timer = self->timer;
        self->timer = (float)(timer - GetFrameDelta_004892F0());
        if (self->timer < 0.0f) {
            self->timer = 0.0f;
        }
    }
    CPedTorsoAnim_t_AdvanceState_004930C0(self, 0);
}

// Plays the shot of the gun in hand. When it is already playing, rewinds and stops it; the state's
// update then starts it over. Returns 0 when the ped cannot fire now: no gun, a big
// turn, or a reload that may not be interrupted.
// @fn 0x00493F90 eax(ecx,s0)
extern "C" int32_t CPedTorsoAnim_t_StartFire_00493F90(CPedTorsoAnim_t* self, int32_t zoomed)
{
    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(self);
    if (gunType == GUN_NONE || self->ped->m_pBodyAnim->currentState == BT_TURN_BIG) {
        return 0;
    }

    // only the low byte counts
    bool crouching = (uint8_t)CPed_IsCrouching_004F8D70(self->ped) != 0;
    int32_t anim = gunType + (crouching ? TAT_FIRE_ZOOM_CROUCH_FIRST : TAT_FIRE_ZOOM_FIRST);
    if (!zoomed) {
        anim = gunType + TAT_FIRE_FIRST;
    }

    int32_t state = self->m_state;
    if (state == TT_FIRE) {
        CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)self->m_pCurAnim, 0.0f);
        ((CAnimBlendAssociation*)self->m_pCurAnim)->flags &= (uint16_t)~ANIM_PLAYING;
        return 1;
    }

    bool changeNow = false;
    if (state == TT_RELOAD1 || state == TT_RELOAD2) {
        int32_t reload = self->stateAnim[state];
        if (reload != TAT_RELOAD_FIRST + GUN_SHOTGUN && reload != TAT_RELOAD_FIRST + 1 && reload != TAT_RELOAD_SHOTGUN_COCK &&
            reload != TAT_RELOAD_SHOTGUN_ZOOMCOCK && reload != TAT_RELOAD_SHOTGUN_ZOOMCOCK_C) {
            return 0;
        }
    } else if (state == TT_AIM1 || state == TT_DEFAULT) {
        changeNow = true;
    }

    CPedTorsoAnim_t_RequestState_004919C0(self, TT_FIRE, anim, 0);
    if (changeNow) {
        CPedTorsoAnim_t_ForceStateChange_00493740(self, 1);
    }
    return 1;
}

// ---- Bone drivers ----

// Turns the driven bone by the driver's three angles, on top of its animated (or override) rotation.
// @fn 0x00494270 void(ecx)
extern "C" void CCompDriver_ApplyRotation_00494270(CCompDriver* self)
{
    Quat base;
    if (self->useOverrideQuat) {
        base = AT(Quat, self, 0x1C);
    } else {
        // the header calls this field boneIndex; SetBone stores the bone's key there
        Hierarchy_t_UnpackBoneKey_005BB870(AT(HierarchyKey_t*, self, 0x14), &base, nullptr);
    }

    Quat turn;
    Quat result;
    float angle = AT(float, self, 0xC);
    Quat_t_SetAxisAngle_00494080(&turn, CallThis<const Vec3*>(VFUNC(self, 0x8), self), angle);  // roll
    Quat_SetProduct_0057FBC0(&result, &base, &turn);

    angle = AT(float, self, 0x8);
    Quat_t_SetAxisAngle_00494080(&turn, CallThis<const Vec3*>(VFUNC(self, 0x4), self), angle);  // pitch
    Quat_SetProduct_0057FBC0(&base, &result, &turn);

    angle = AT(float, self, 0x4);
    Quat_t_SetAxisAngle_00494080(&turn, CallThis<const Vec3*>(VFUNC(self, 0x0), self), angle);  // yaw
    Quat_SetProduct_0057FBC0(&result, &base, &turn);

    Hierarchy_t_PackBoneKey_005BB8E0(AT(HierarchyKey_t*, self, 0x14), &result, nullptr);
}

// Aims the head at a point: the turn between the ped's facing and the direction to it, no pitch.
// @fn 0x004943A0 void(ecx,s0)
extern "C" void CHeadDriver_LookAt_004943A0(CHeadDriver* self, const Vec3* point)
{
    Vec4 toPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    const Frame_t* frame = ((Clump_t*)((CPed*)self->ped)->clump)->rootFrame;
    Vec3_Sub_0060D830(&toPoint, point, (const Vec3*)frame->local.m[3]);
    float pointAngle = Atan2OrZero(toPoint.z, toPoint.x);

    frame = ((Clump_t*)((CPed*)self->ped)->clump)->rootFrame;
    float facingAngle = Atan2OrZero(frame->local.m[2][2], frame->local.m[2][0]);

    float yaw = pointAngle - facingAngle;
    yaw = (float)(yaw * 180.0 / 3.1415927410125732);
    WrapAngle180_00494100(&yaw);
    CHeadDriver_SetTargetAngles_00494370(self, yaw, 0.0f);
}

// ---- One playing animation ----

// Starts out stopped and invisible, with a node for every bone of the clump; each bone the
// animation has keys for gets its sequence. finishCallback is left unset.
// @fn 0x004AA890 eax(ecx,s0,s1)
extern "C" CAnimBlendAssociation* CAnimBlendAssociation_CAnimBlendAssociation_004AA890(CAnimBlendAssociation* self,
    Clump_t* clump, CAnimBlendHierarchy_t* hierarchy)
{
    self->blendTarget = 0.0f;
    self->blendAmount = 0.0f;
    self->vtable = (void**)vt_CAnimBlendAssociation_00659520;
    self->blendDelta = 0.0f;
    self->flags = 0;
    self->currentTime = 0.0f;
    self->callbackArg = nullptr;
    self->nextEvent = 0;
    self->speed = 1.0f;
    self->next = nullptr;
    self->prev = nullptr;
    self->startDelay = 0.0f;

    self->numNodes = ((CAnimBlendClumpData_t*)clump->extraData)->numFrames;
    uint32_t bytes = (uint32_t)self->numNodes * (uint32_t)sizeof(CAnimBlendNode_t);
    self->nodes = Heap_t_Alloc_00580C30(GetHeap_00580E30(), bytes);
    for (int32_t i = 0; i < self->numNodes; i++) {
        NodeAt(self, i)->association = self;
        CAnimBlendNode_t_SetSequence_004AD190(NodeAt(self, i), nullptr);
    }

    CAnimBlendHierarchy_t_AddRef_007D15F0(hierarchy);
    for (int32_t i = 0; i < hierarchy->numSequences; i++) {
        CAnimBlendSequence_t* sequence = CAnimBlendHierarchy_t_GetSequence_004ACC80(hierarchy, i);
        if (NumKeys(sequence) == 0) {
            continue;
        }
        // The original also tests the bone id for -1, which 14 bits cannot hold.
        int32_t node = Hierarchy_t_FindBoneIndex_005BB800(clump, sequence->info & 0x3FFF);
        if (node != -1) {
            CAnimBlendNode_t_SetSequence_004AD190(NodeAt(self, node), sequence);
        }
    }
    self->hierarchy = hierarchy;
    return self;
}

// Jumps to a time in the animation (wrapped when it loops, else kept within it) and, for a jump of
// more than a tenth of a second, finds the event that comes next.
// @fn 0x004AAA10 void(ecx,s0)
extern "C" void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time)
{
    if (time < 0.0f) {
        char message[100];  // built but never shown
        sprintf(message, "Tried to set anim %s to an invalid time of %f", (const char*)HierarchyOf(self)->name, (double)time);
        time = 0.0f;
    }

    const CAnimBlendHierarchy_t* hierarchy = HierarchyOf(self);
    float change = time - self->currentTime;
    self->currentTime = time;
    while (self->currentTime >= hierarchy->totalTime) {
        if (!(self->flags & ANIM_LOOP)) {
            self->currentTime = hierarchy->totalTime;
            break;
        }
        self->nextEvent = 0;
        self->currentTime -= hierarchy->totalTime;
    }

    for (int32_t i = 0; i < self->numNodes; i++) {
        CAnimBlendNode_t* node = NodeAt(self, i);
        if (node->sequence) {
            CAnimBlendNode_t_FindKeyFrame_004AD5A0(node);
        }
    }

    if ((float)fabs(change) > 0.1f) {
        int32_t event = 0;
        while (event < CAnimBlendHierarchy_t_GetNumEvents_004ACB90(HierarchyOf(self))) {
            const void* data = CAnimBlendHierarchy_t_GetEvent_004ACBA0(HierarchyOf(self), event);
            if (self->currentTime <= AT(const float, data, EVENT_TIME)) {
                break;
            }
            event++;
        }
        self->nextEvent = event;
    }
}

// Sets the playing speed; a negative one plays backwards. When the sign changes the nodes are
// turned round, unless keepDirection is set.
// @fn 0x004AABA0 void(ecx,s0,s1)
extern "C" void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection)
{
    self->speed = speed;
    if (keepDirection) {
        return;
    }

    bool wasReversed = (self->flags & ANIM_REVERSED) != 0;
    int32_t reversed;
    if (wasReversed && speed > 0.0f) {
        reversed = 0;
    } else if (!wasReversed && speed < 0.0f) {
        reversed = 1;
    } else {
        return;
    }

    for (int32_t i = 0; i < self->numNodes; i++) {
        CAnimBlendNode_t* node = NodeAt(self, i);
        if (node->sequence) {
            CAnimBlendNode_t_SetReversed_004AD1D0(node, reversed);
        }
    }
    if (reversed) {
        self->flags |= ANIM_REVERSED;
    } else {
        self->flags &= (uint16_t)~ANIM_REVERSED;
    }
}

// Moves the blend amount towards its target. Returns 0 when the animation has faded out and was
// taken off the list, else 1.
// @fn 0x004AACD0 eax(ecx,s0)
extern "C" int32_t CAnimBlendAssociation_UpdateBlend_004AACD0(CAnimBlendAssociation* self, float timeStep)
{
    // make the blend go the right way
    if (self->blendAmount < self->blendTarget && self->blendDelta < 0.0f) {
        self->blendDelta = -self->blendDelta;
    } else if (self->blendAmount > self->blendTarget && self->blendDelta > 0.0f) {
        self->blendDelta = -self->blendDelta;
    }

    float step = self->blendDelta * timeStep;
    float amount = step + self->blendAmount;
    TvGlitch_t_SetHeight_0054FEA0(self, amount);

    const double tolerance = 0.009999999776482582;
    if ((self->blendAmount >= self->blendTarget - tolerance && self->blendDelta > 0.0f) ||
        (self->blendAmount <= self->blendTarget + tolerance && self->blendDelta < 0.0f)) {
        TvGlitch_t_SetHeight_0054FEA0(self, self->blendTarget);
        if (self->blendTarget == 0.0f && self->blendDelta < 0.0f && (self->flags & ANIM_DELETE_FADED)) {
            self->blendDelta = 0.0f;
            CAnimBlendAssociation_Unlink_004AA9E0(self);
            return 0;
        }
        self->blendDelta = 0.0f;
    }
    return 1;
}

// Advances the time of a playing animation. Movement animations are sped up or slowed down to last
// movementTime seconds, so that blended walks and runs stay in step.
// @fn 0x004AB420 void(ecx,s0,s1)
extern "C" void CAnimBlendAssociation_UpdateTime_004AB420(CAnimBlendAssociation* self, float timeStep, float movementTime)
{
    uint16_t flags = self->flags;
    if (!(flags & ANIM_PLAYING)) {
        return;
    }
    if (self->startDelay > 0.0f) {
        self->startDelay -= timeStep;
        self->timeStep = 0.0f;
        return;
    }

    float speed;
    if ((flags & ANIM_MOVEMENT) && movementTime > 0.0f) {
        speed = HierarchyOf(self)->totalTime / movementTime;
    } else {
        speed = self->speed;
    }
    float step = speed * timeStep;
    self->timeStep = step;
    self->currentTime = step + self->currentTime;

    const CAnimBlendHierarchy_t* hierarchy = HierarchyOf(self);
    if (!(flags & ANIM_LOOP)) {
        if (self->currentTime > hierarchy->totalTime) {
            self->currentTime = hierarchy->totalTime;
        }
        if (self->currentTime < 0.0f) {
            self->currentTime = 0.0f;
        }
    } else if (flags & ANIM_REVERSED) {
        while (self->currentTime < 0.0f) {
            self->currentTime = hierarchy->totalTime + self->currentTime;
        }
    } else {
        while (self->currentTime >= hierarchy->totalTime) {
            self->nextEvent = 0;
            self->currentTime -= hierarchy->totalTime;
        }
    }
}

// ---- All animations of a clump ----

// Per-frame update of a clump's animations: blends, times, then the bones, then the animations'
// ends and events. Without updateBones only the root bone moves.
// @fn 0x004AC860 void(ecx,s0,s1,s2)
extern "C" void CAnimBlendClumpData_t_UpdateAnims_004AC860(CAnimBlendClumpData_t* self, Hierarchy_t* hierarchy, float timeStep,
    int32_t updateBones)
{
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->firstAssociation;
    if (!anim) {
        return;
    }

    CAnimBlendAssociation* anims[MAX_BLENDED_ANIMS];  // the original does not check for more
    int32_t numAnims = 0;
    int32_t numMovementAnims = 0;
    float movementTime = 0.0f;  // weighted length of the movement animations
    bool hasFullBodyAnim = false;
    uint32_t flags = updateBones ? UPDATE_ALL_BONES : 0;

    for (; anim; anim = (CAnimBlendAssociation*)anim->next) {
        anims[numAnims++] = anim;
        if (CAnimBlendAssociation_UpdateBlend_004AACD0(anim, timeStep)) {
            if (anim->flags & ANIM_PARTIAL) {
                flags |= UPDATE_HAS_PARTIAL;
            } else if ((anim->flags & ANIM_MOVEMENT) && anim->blendAmount > 0.0f && anim->speed > 0.0f) {
                numMovementAnims++;
                movementTime = (float)((double)HierarchyOf(anim)->totalTime / anim->speed * anim->blendAmount + movementTime);
            }
        }
        if (!(anim->flags & ANIM_PARTIAL)) {
            hasFullBodyAnim = true;
        }
    }
    if (!hasFullBodyAnim) {
        return;
    }
    if (numMovementAnims == 1) {
        movementTime = 0.0f;  // nothing to keep in step with
    }

    // The original does not check that an animation is left in the list.
    anim = (CAnimBlendAssociation*)self->firstAssociation;
    do {
        CAnimBlendAssociation_UpdateTime_004AB420(anim, timeStep, movementTime);
        CAnimBlendAssociation_SetReversedKeys_007D11F0(anim, updateBones);
        anim = (CAnimBlendAssociation*)anim->next;
    } while (anim);

    // The root bone goes first, when somebody wants its movement.
    int32_t rootFrame = -1;
    if (AT(Vec3*, self, 0x8) && self->rootFrame != -1) {
        rootFrame = self->rootFrame;
        CAnimBlendClumpData_t_UpdateRootFrame_004AB840(self, rootFrame, hierarchy, flags);
    }
    if (updateBones) {
        for (int32_t i = 0; i < self->numFrames; i++) {
            if (i != rootFrame) {
                CAnimBlendClumpData_t_UpdateFrame_004AC450(self, i, hierarchy, flags);
            }
        }
    }

    for (int32_t i = 0; i < numAnims; i++) {
        CAnimBlendAssociation_UpdateFinished_004AAC40(anims[i], numAnims, anims);
    }
}

// ---- Animation data ----

// Makes room for an animation's sequences and their keys; the caller reads them in.
// @fn 0x007D1430 void(ecx,s0,s1)
extern "C" void CAnimBlendHierarchy_t_AllocSequences_007D1430(CAnimBlendHierarchy_t* self, int32_t count, uint32_t keyDataSize)
{
    if (count == 0) {
        char message[100];  // built but never shown
        sprintf(message, "Animation %s is fucked - no keyframes!\n", (const char*)self->name);
    }
    self->numSequences = (int16_t)count;
    self->keyFrameData = Heap_t_Alloc_00580C30(GetHeap_00580E30(), keyDataSize);

    void* sequences = Mem_Alloc_00580ED0(ArrayBytes((uint32_t)count, sizeof(CAnimBlendSequence_t)));
    if (sequences) {
        VectorConstructorIterator_004149D0(sequences, sizeof(CAnimBlendSequence_t), count,
            (void*)CAnimBlendSequence_t_CAnimBlendSequence_004ADD90);
    }
    self->sequences = sequences;
}

// Gives every effect event a matrix made from its rotation and position.
// @fn 0x004ACCD0 void(ecx)
extern "C" void CAnimBlendHierarchy_t_BuildEventMatrices_004ACCD0(CAnimBlendHierarchy_t* self)
{
    for (int32_t i = 0; i < CAnimBlendHierarchy_t_GetNumEvents_004ACB90(self); i++) {
        void* event = CAnimBlendHierarchy_t_GetEvent_004ACBA0(self, i);
        int32_t type = AT(int32_t, event, EVENT_TYPE);
        if (type != 1 && type != 2) {
            continue;
        }

        const Quat* eventRotation = &AT(Quat, event, EVENT_ROTATION);
        Quat rotation;
        Quat_Set_0057F720(&rotation, eventRotation->x, eventRotation->y, eventRotation->z, eventRotation->w);

        Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
        if (matrix) {
            *matrix = Matrix{};
            matrix->m[3][3] = 1.0f;
        }
        Matrix_SetIdentity_0057E390(matrix);
        AT(Matrix*, event, EVENT_MATRIX) = matrix;
        Quat_ToMatrix_0057FAB0(&rotation, matrix);

        const Vec3* position = &AT(Vec3, event, EVENT_POSITION);
        matrix->m[3][0] = position->x;
        matrix->m[3][1] = position->y;
        matrix->m[3][2] = position->z;
    }
}

// ---- Nodes: one bone in one playing animation ----

// The last key's translation times the weight, negated when playing backwards; zero when the
// animation has no translation or no weight.
// @fn 0x004AD220 void(ecx,s0,s1)
extern "C" void CAnimBlendNode_t_GetEndTranslation_004AD220(CAnimBlendNode_t* self, Vec4* out, float weight)
{
    *out = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    if (!(weight > 0.0f)) {
        return;
    }
    DecodedKey* key = CAnimBlendSequence_t_GetKeyFrame_004AD130(SequenceOf(self), NumPlayedKeys(SequenceOf(self)) - 1);
    if (!(SequenceOf(self)->info & SEQUENCE_HAS_TRANSLATION)) {
        return;
    }

    Vec4 scaled = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&scaled, &key->translation, weight);
    *out = scaled;
    if (self->flags & NODE_REVERSED) {
        Vec4 negated = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&negated, out);
        *out = negated;
    }
}

// Unpacks the two keys the node is between (B the earlier, A the later) and prepares the interpolation.
// @fn 0x004AD310 void(ecx)
extern "C" void CAnimBlendNode_t_CalcDeltas_004AD310(CAnimBlendNode_t* self)
{
    // The node's A fields hold key frameB and its B fields key frameA.
    DecodeKey(SequenceOf(self), self->frameB, (DecodedKey*)&self->translationA);
    DecodeKey(SequenceOf(self), self->frameA, (DecodedKey*)&self->translationB);

    QuatSlerpSetup_0057FC50(&self->rotationA, &self->rotationB, &AT(SlerpSetup, self, 0x24));

    Vec4 translationDelta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&translationDelta, &self->translationB, &self->translationA);
    AT(Vec4, self, 0x60) = translationDelta;

    if (self->deltaTimeB == 0.0f) {
        self->deltaTimeB = 1.0f;
    }
    AT(float, self, 0x54) = 1.0f / self->deltaTimeB;
}

// The bone's pose now: translation times the weight, and rotation. Either output may be null; with
// no weight they become zero and the identity.
// @fn 0x004AD410 void(ecx,s0,s1,s2)
extern "C" void CAnimBlendNode_t_Evaluate_004AD410(CAnimBlendNode_t* self, Vec4* translation, Quat* rotation, float weight)
{
    if (!(weight > 0.0f)) {
        if ((self->flags & NODE_HAS_TRANSLATION) && translation) {
            *translation = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
        }
        if (rotation) {
            *rotation = g_QuatIdentity_0076CAB0;
        }
        return;
    }

    uint8_t flags = self->flags;
    double elapsed = (flags & NODE_REVERSED) ? (double)self->remainingTime : (double)self->deltaTimeB - self->remainingTime;
    float t = (float)(elapsed * AT(float, self, 0x54));
    if (t > 1.0f) {
        t = 1.0f;
    }
    if ((flags & NODE_SKIP_SHORT_KEYS) && self->deltaTimeB < 0.01f) {
        t = 0.0f;
    }

    if ((flags & NODE_HAS_TRANSLATION) && translation) {
        Vec4 moved = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&moved, &AT(Vec4, self, 0x60), t);
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&position, &self->translationA, &moved);
        Vec4 weighted = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&weighted, &position, weight);
        *translation = weighted;
    }
    if (rotation) {
        Quat_SlerpFromSetup_0057FD10(rotation, &self->rotationA, &self->rotationB, &AT(SlerpSetup, self, 0x24), t);
    }
}

// Finds the keys around the animation's current time, from the start. Returns false when the time
// is past the end of an animation that does not loop.
// @fn 0x004AD5A0 al(ecx)
extern "C" bool CAnimBlendNode_t_FindKeyFrame_004AD5A0(CAnimBlendNode_t* self)
{
    float oldFrame = (float)self->frameA;
    self->frameA = 0;
    self->frameB = 0;
    float time = ((CAnimBlendAssociation*)self->association)->currentTime;

    bool severalKeys = NumKeys(SequenceOf(self)) > 2;
    self->frameA = 1;
    const DecodedKey* key = CAnimBlendSequence_t_GetKeyFrame_004AD130(SequenceOf(self), 1);
    while (severalKeys && key->deltaTime < time) {
        time -= key->deltaTime;
        self->frameB = self->frameA;
        self->frameA = (int16_t)(self->frameA + 1);

        CAnimBlendSequence_t* sequence = SequenceOf(self);
        if (self->frameA >= NumPlayedKeys(sequence)) {
            if (!IsLooping(self)) {
                self->frameA = (int16_t)(NumPlayedKeys(sequence) - 1);
                self->frameB = (int16_t)(self->frameA - 1);
                if (self->flags & NODE_REVERSED) {
                    self->remainingTime = CAnimBlendSequence_t_GetKeyFrame_004AD130(sequence, self->frameA)->deltaTime;
                } else {
                    self->remainingTime = 0.0f;
                }
                CAnimBlendNode_t_CalcDeltas_004AD310(self);
                return false;
            }
            self->frameB = 0;
            self->frameA = 0;
        }
        DecodeKey(sequence, self->frameA, &g_DecodedKey_006EB520);
        key = &g_DecodedKey_006EB520;
    }

    self->remainingTime = (self->flags & NODE_REVERSED) ? time : key->deltaTime - time;
    if (self->remainingTime < 0.0f) {
        self->remainingTime = 0.0f;
    }
    // The original's test for "still between the same keys".
    if ((float)self->frameA != oldFrame) {
        CAnimBlendNode_t_CalcDeltas_004AD310(self);
    }
    return true;
}

// Steps to the next key (the previous one when reversed) for as long as the time to it has run out.
// Returns whether the animation went round.
// @fn 0x004AD780 al(ecx)
extern "C" bool CAnimBlendNode_t_NextKeyFrame_004AD780(CAnimBlendNode_t* self)
{
    bool looped = false;
    bool reversed = (self->flags & NODE_REVERSED) != 0;
    self->frameB = self->frameA;

    while (self->remainingTime <= 0.0f) {
        CAnimBlendSequence_t* sequence = SequenceOf(self);
        if (reversed) {
            self->frameA = (int16_t)(self->frameA - 1);
            if (self->frameA <= 0) {
                if (!IsLooping(self)) {
                    self->remainingTime = 0.0f;
                    self->frameA = 1;
                    looped = false;
                    break;
                }
                self->frameA = (int16_t)(NumPlayedKeys(sequence) - 1);
                looped = true;
            }
        } else {
            self->frameA = (int16_t)(self->frameA + 1);
            if (self->frameA >= NumPlayedKeys(sequence)) {
                if (!IsLooping(self)) {
                    self->remainingTime = 0.0f;
                    self->frameA = (int16_t)(self->frameA - 1);
                    looped = false;
                    break;
                }
                self->frameA = 1;
                looped = true;
            }
        }
        DecodeKey(sequence, self->frameA, &g_DecodedKey_006EB520);
        self->remainingTime += g_DecodedKey_006EB520.deltaTime;
    }

    self->frameB = (int16_t)(self->frameA - 1);
    CAnimBlendNode_t_CalcDeltas_004AD310(self);
    return looped;
}

// Sets the last key's time step to what is left of the animation's length after the other keys.
// @fn 0x004ADC80 void(ecx,s0)
extern "C" void CAnimBlendSequence_t_ComputeLastDeltaTime_004ADC80(CAnimBlendSequence_t* self, float totalTime)
{
    // One key more for the moment, so that the real last one is unpacked with its own time.
    int32_t numKeys = NumKeys(self);
    SetNumKeys(self, numKeys + 1);

    float timeLeft = totalTime;
    for (int32_t i = 0; i < numKeys; i++) {
        DecodeKey(self, i, &g_DecodedKey_006EB520);
        timeLeft -= g_DecodedKey_006EB520.deltaTime;
    }
    DecodeKey(self, numKeys - 1, &g_DecodedKey_006EB520);
    timeLeft = g_DecodedKey_006EB520.deltaTime + timeLeft;

    self->lastDeltaTime = timeLeft;
    if (timeLeft <= 0.0f) {
        self->lastDeltaTime = 0.01f;
    }
    SetNumKeys(self, NumKeys(self) - 1);
}

// ---- Bone hierarchies ----

// Copies bones, keys and matrices into fresh arrays.
// @fn 0x007D1780 eax(ecx,s0)
extern "C" Hierarchy_t* Hierarchy_t_operatorAssign_007D1780(Hierarchy_t* self, const Hierarchy_t* other)
{
    Mem_Free_00580EF0(self->bones);
    DeleteArray(self->keys);
    DeleteArray(self->matrices);

    self->numBones = other->numBones;
    AT(uint8_t, self, 0x4) = AT(const uint8_t, other, 0x4);
    self->bones = (HierarchyBone_t*)Mem_Alloc_00580ED0(ArrayBytes((uint32_t)self->numBones, sizeof(HierarchyBone_t)));
    self->keys = (HierarchyKey_t*)NewArray((uint32_t)self->numBones, sizeof(HierarchyKey_t), (void*)Quat_t_SetIdentity_004AE020);
    self->matrices = (Matrix*)NewArray((uint32_t)self->numBones, sizeof(Matrix), (void*)Sub_00476DE0);

    HierarchyBone_t* bone = self->bones;
    const HierarchyBone_t* end = other->bones + self->numBones;
    for (const HierarchyBone_t* source = other->bones; source != end; source++) {
        *bone++ = *source;
    }
    if (other->keys) {
        MoveStructs20_007D1720(other->keys, other->keys + self->numBones, self->keys);
    }
    if (other->matrices) {
        MoveMatrices_007D16C0(other->matrices, other->matrices + self->numBones, self->matrices);
    }
    return self;
}
