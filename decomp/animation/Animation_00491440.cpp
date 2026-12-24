// Animation: the torso's melee combo, wall taps and state changes; the events of a playing
// animation (sounds, effects); blending one bone; loading animation groups and their key
// sequences; and the bone matrices of a skeleton.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CAnimBlendFrameData_t.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAnimBlendNode_t.h"
#include "mh2/classes/CAnimBlendSequence_t.h"
#include "mh2/classes/CAnimGroup_t.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HierarchyBone_t.h"
#include "mh2/classes/HierarchyKey_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/String_t.h"

namespace {

// Torso states; the names are the game's own TT_ strings.
enum TorsoState : int32_t {
    TT_DEFAULT = 0,
    TT_MELEE_ATTACK1 = 6,
    TT_MELEE_ATTACK3 = 8,
    TT_MELEE_HARD_HOLD = 9,
    TT_WALLTAP = 11,
    TORSO_STATE_COUNT = 32,  // as lockedState: not locked
};

// Torso animation ids, named after the table at 00690DE0.
enum TorsoAnim : int32_t {
    TAT_WALLTAP_ONEHANDED = 0xAA,
    TAT_WALLTAP_TWOHANDED = 0xAB,
    TAT_WALLTAP_ONEHANDED_C = 0xAC,  // _C: crouching
    TAT_WALLTAP_TWOHANDED_C = 0xAD,
    TAT_WALLTAP2_ONEHANDED = 0xAE,
    TAT_WALLTAP2_ONEHANDED_C = 0xB0,
    TAT_WALLTAP2_TWOHANDED_C = 0xB1,
    TAT_WALLTAP_OBSTRUCT_MELEE = 0xB2,
    TAT_WALLTAP_OBSTRUCT_ONEHANDED = 0xB3,
    TAT_WALLTAP_OBSTRUCT_TWOHANDED = 0xB4,
};

constexpr int32_t GUN_NONE = -1;
constexpr int32_t GUN_FIRST_TWOHANDED = 8;  // gun types 0-7 are one-handed

constexpr uint32_t CLASS_PLAYER = 0x20F;  // CEntity::classFlags
constexpr uint32_t PED_FLAG_2 = 2;
constexpr uint32_t MOUSE_LEFT = 1;
constexpr int32_t CHEAT_COMICAL_WEAPONS = 0x20;
constexpr int32_t SOUND_NONE = 0x21;

// Body states in which there is no wall tap, and the body animation that picks the second set of taps.
constexpr int32_t BODY_STATE_27 = 0x27;
constexpr int32_t BODY_STATE_2F = 0x2F;
constexpr int32_t BODY_ANIM_7B4 = 0x7B4;

// CAnimBlendAssociation::flags
enum AssociationFlags : uint16_t {
    ANIM_LINKED = 0x01,
    ANIM_PLAYING = 0x02,
    ANIM_PARTIAL = 0x20,  // moves only part of the body
};

constexpr uint8_t NODE_HAS_TRANSLATION = 0x02;  // CAnimBlendNode_t::flags

// CAnimBlendFrameData_t::flags
enum FrameFlags : uint8_t {
    FRAME_KEEP_ROTATION = 0x02,      // do not write the blended rotation
    FRAME_KEEP_POSITION = 0x04,      // do not write the blended position
    FRAME_FILL_FROM_POSE = 0x08,     // the stored pose makes up for missing full-body weight
    FRAME_FILL_PARTIAL = 0x10,       // the same for partial animations
};

// Flags for the bone updates; the lowest two become SetBoneTransform's writeFlags.
enum UpdateFlags : uint32_t {
    UPDATE_WRITE_POSITION = 0x01,
    UPDATE_WRITE_ROTATION = 0x02,
    UPDATE_HAS_PARTIAL = 0x10,
};

// CAnimBlendSequence_t::info
constexpr uint32_t BONE_ID_MASK = 0x3FFF;
constexpr uint32_t NUM_KEYS_MASK = 0x1FFFC000;
constexpr uint32_t SEQUENCE_HAS_TRANSLATION = 0x20000000;
constexpr uint32_t SEQUENCE_FIXED_TIME = 0x40000000;      // one time step, stored once at the start
constexpr uint32_t SEQUENCE_FIXED_ROTATION = 0x80000000;  // one rotation, stored once

constexpr uint32_t ROOT_BONE_ID = 1000;
constexpr uint32_t BONE_ID_3444 = 3444;  // the other bone whose keys are turned after loading
constexpr uint32_t TAG_SEQT = 0x54514553;  // "SEQT": the sequence's last time step is in the file

// HierarchyBone_t + 2: how the skeleton's tree is walked
enum BoneLink : uint16_t {
    BONE_HAS_CHILD = 0,
    BONE_LAST_CHILD = 1,           // go back to the parent on the stack
    BONE_HAS_CHILD_AND_SIBLING = 2,
};

enum AnimEventType : int32_t {
    EVENT_SOUND = 0,
    EVENT_EFFECT = 1,
    EVENT_AI_SOUND = 3,
};

struct AnimEvent {
    float time;
    int32_t volume;
    int32_t radius;
    char name[0x40];  // sound: "bank/sample" or "bank_sample"
    int32_t type;
    int32_t boneId;
    char effectName[0x24];
    Matrix* matrix;  // relative to the bone
    uint8_t unk_7C[0x24];
};
MH2_OFFSET(AnimEvent, type, 0x4C);
MH2_OFFSET(AnimEvent, effectName, 0x54);
MH2_OFFSET(AnimEvent, matrix, 0x78);
MH2_SIZE(AnimEvent, 0xA0);

// Header of a hierarchy's event list; the events follow it.
struct AnimEventHeader {
    int32_t unk_0[2];
    int32_t eventSize;
    int32_t numEvents;
};
MH2_SIZE(AnimEventHeader, 0x10);

struct TorsoStateInfo {
    int32_t firstAnim;
    float blendTime;
    int32_t interrupts;  // a request for this state does not wait for the present one to end
    int32_t unk_0C;
    int32_t isSecondHalf;  // second state of a pair such as TT_AIM1 / TT_AIM2
    int32_t unk_14;
};
MH2_SIZE(TorsoStateInfo, 0x18);

// Per melee weapon type, in seconds. The rows used here have one time per blow of the combo.
struct MeleeTiming {
    float attackEnd[4];
    float queueEnd[4];       // a queued blow is dropped from here on
    float chainStart[4];     // a queued blow starts after this
    float recoveryStart[4];
    float unk_40[8];
    float interruptStart[4];  // another state may take over from here on
    float unk_70[20];
};
MH2_OFFSET(MeleeTiming, interruptStart, 0x60);
MH2_SIZE(MeleeTiming, 0xC0);

struct ChunkHeader {
    uint32_t id;
    uint32_t size;
};

// One bucket of a group's name table: a std::vector of entries.
struct HashEntry {
    CAnimBlendHierarchy_t* hierarchy;
    char* name;
};

struct HashBucket {
    void* container;
    HashEntry* begin;
    HashEntry* end;
    HashEntry* capacityEnd;
};
constexpr int32_t NUM_HASH_BUCKETS = 64;

}  // namespace

extern "C" {
extern TorsoStateInfo g_TorsoStates_006922F0[32];
extern MeleeTiming g_MeleeTimings_0076E610[];
extern CPlayer* g_Player_00789490;
extern int32_t g_InputEnabled_006B17C4;
extern uint32_t g_MouseButtons_0076BE6C;  // bit 0 left button
extern int32_t g_ActiveCheats_0076BE40;
extern bool g_PlainBloodFx_006B26E5;
extern const char* g_FlashEffectName_00693EC0;  // "_flash_"
extern String_t g_ExecutionRampTexture_00797718;
extern float g_ExecutionRampFlashTimes_006D8F48;
extern float g_ExecutionFlashHoldTime_006D8F4C;
extern float g_ExecutionFlashRestoreTime_006D8F50;
extern uint8_t g_AiManager_006E5F78[];
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_FxManager_0076BF38[];
extern int32_t g_NumBlendQuats_006EB48C;
extern Quat g_QuatIdentity_0076CAB0;

void* Mem_Alloc_00580ED0(uint32_t size);
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
char* _strupr_00631D23(char* text);
void* String_t_String_t_005FDE50(String_t* self, const char* text);
void String_t_Dtor_005FDB40(String_t* self);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
int32_t HashString_00537A40(const char* const* text);
void VectorPushBack8_007D21D0(HashBucket* self, const HashEntry* value);

CWeapon* CPedTorsoAnim_t_GetCurrentWeapon_00490600(CPedTorsoAnim_t* self);
float CPedTorsoAnim_t_GetCurrentAttackEndTime_00491310(CPedTorsoAnim_t* self);
void CPedTorsoAnim_t_DestroyAnimAssociation_00490630(CPedTorsoAnim_t* self, CAnimBlendAssociation** anim);
CAnimBlendAssociation* CPedTorsoAnim_t_CreateAnimAssociation_007CE890(CPedTorsoAnim_t* self, int32_t state, int32_t anim);
int32_t CPedTorsoAnim_t_GetGunType_00431940(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(CPedTorsoAnim_t* self);
int32_t CPedTorsoAnim_t_RequestState_004919C0(CPedTorsoAnim_t* self, int32_t state, int32_t anim, int32_t skipBlend);
void CPedTorsoAnim_t_SelectTransition_00491920(CPedTorsoAnim_t* self);
void CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(CPedTorsoAnim_t* self, int32_t resetLastInput);
void CPedTorsoAnim_t_UpdateCurrentState_0041D416(CPedTorsoAnim_t* self);
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
void CCollectable_StopAnim_00527140(CCollectable* self);

void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
void CEntityAnim_StartAnimKeepFlags_004AFAE0(CEntityAnim* self, CAnimBlendAssociation* anim, float blend);
void CEntityAnim_RemoveAssociation_004AF950(CEntityAnim* self, CAnimBlendAssociation* anim);
// The linker merged every "set the float at +0x18"; here it sets blendAmount.
void TvGlitch_t_SetHeight_0054FEA0(CAnimBlendAssociation* self, float blendAmount);

int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
int32_t CEntity_FindFreeDecalSlot_004E2150(CEntity* self);
void cAI_Manager_t_StopOneSpeaker_0042F6E0(void* self);
int32_t ParseSoundType_007AF080(const String_t* name);
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, void* source, int32_t a3, int32_t a4);
const char* GetBankName_004C9DE0(int32_t bank);
int32_t cDMAudio_PlayAnimSoundFromEntity_004C5820(CEntity* entity, int32_t bank, const char* sample, int32_t volume,
                                                  int32_t radius, int32_t userData);
int32_t cDMAudio_PlayEnvSoundAtPosition_00420776(const float* position, int32_t bank, const char* sample,
                                                 int32_t volume, int32_t radius);
bool CColourRamp_t_FlashRamp_00605E20(const char* textureName, int32_t slice, float fadeTime, float holdTime,
                                      float restoreFadeTime);
void* FxManager_t_CreateFxSystem_0057A950(void* self, const char* name, const Matrix* matrix, const Matrix* parent,
                                          int32_t a4);
void FxSystem_t_PlayAndKill_0057C810(void* self);
void FxSystem_t_SetFlagBit1_0057CB50(void* self, int32_t on);

int32_t CAnimBlendHierarchy_t_GetNumEvents_004ACB90(CAnimBlendHierarchy_t* self);
AnimEvent* CAnimBlendHierarchy_t_GetEvent_004ACBA0(CAnimBlendHierarchy_t* self, int32_t index);
void CAnimBlendHierarchy_t_AllocSequences_007D1430(CAnimBlendHierarchy_t* self, int32_t count, uint32_t keyDataSize);
void CAnimBlendHierarchy_t_AllocCompressed_007D15A0(CAnimBlendHierarchy_t* self, int32_t compressedSize, int32_t size);
void CAnimBlendHierarchy_t_AllocEvents_0048F890(CAnimBlendHierarchy_t* self, const AnimEventHeader* header);
void CAnimBlendHierarchy_t_BuildEventMatrices_004ACCD0(CAnimBlendHierarchy_t* self);
void CAnimBlendHierarchy_t_AddRef_007D15F0(CAnimBlendHierarchy_t* self);
void CAnimBlendHierarchy_t_Release_004ACAF0(CAnimBlendHierarchy_t* self);
CAnimBlendSequence_t* CAnimBlendHierarchy_t_GetSequence_004ACC80(CAnimBlendHierarchy_t* self, int32_t index);
void* CAnimBlendHierarchy_t_CAnimBlendHierarchy_004AC9D0(CAnimBlendHierarchy_t* self);
// The linker merged every "get the word at +0x14"; here it gets keyFrameData.
uint8_t* AITask_t_GetTargetId_0041D300(CAnimBlendHierarchy_t* self);
int32_t CAnimBlendSequence_t_GetDataSize_004ADDB0(CAnimBlendSequence_t* self);
int32_t CAnimBlendSequence_t_GetNumFramesMinTwo_0048FDC0(CAnimBlendSequence_t* self);
int16_t* CAnimBlendSequence_t_GetKeyPointer_004ADE10(CAnimBlendSequence_t* self, int32_t index);
void CAnimBlendSequence_t_ComputeLastDeltaTime_004ADC80(CAnimBlendSequence_t* self, float totalTime);
bool IsDeadbodyAnim_007D1A50(String_t* groupName, String_t* animName);

bool CAnimBlendNode_t_NextKeyFrame_004AD780(CAnimBlendNode_t* self);
void CAnimBlendNode_t_Evaluate_004AD410(CAnimBlendNode_t* self, Vec4* translation, Quat* rotation, float weight);
void AddBlendQuat_004AB6F0(const Quat* rotation, float weight);
void BlendQuats_004ABF00(Quat* out);
int32_t Hierarchy_t_FindBoneIndexById_0042BB60(Hierarchy_t* self, int32_t boneId);
void SetBoneTransform_007D12E0(int32_t boneIndex, Hierarchy_t* hierarchy, uint8_t writeFlags, const Quat* rotation,
                               const Vec4* position);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* source);
void Matrix_Multiply_00403418(Matrix* out, const Matrix* a, const Matrix* b);
void Matrix_SetIdentity_0057E390(Matrix* self);
void Quat_ToMatrix_0057FAB0(const Quat* self, Matrix* out);

// further down in this file
void CAnimBlendHierarchy_t_LoadSequences_004ACDC0(CAnimBlendHierarchy_t* self, void* stream);
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x004149D0 void(s0,s1,s2,s3)
// @abi 0x00631D23 eax(s0)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x00537A40 eax(s0)
// @abi 0x007D21D0 void(ecx,s0)
// @abi 0x00490600 eax(ecx)
// @abi 0x00491310 st0(ecx)
// @abi 0x00490630 void(ecx,s0)
// @abi 0x007CE890 eax(ecx,s0,s1)
// @abi 0x00431940 eax(ecx)
// @abi 0x007CE700 eax(ecx)
// @abi 0x004919C0 eax(ecx,s0,s1,s2)
// @abi 0x00491920 void(ecx)
// @abi 0x004904E0 void(ecx,s0)
// @abi 0x0041D416 void(ecx)
// @abi 0x004179DD eax(ecx)
// @abi 0x00420320 eax(ecx)
// @abi 0x004F95C0 void(ecx,s0,s1)
// @abi 0x00421A6F eax(ecx)
// @abi 0x00527140 void(ecx)
// @abi 0x004AABA0 void(ecx,s0,s1)
// @abi 0x004AFAE0 void(ecx,s0,s1)
// @abi 0x004AF950 void(ecx,s0)
// @abi 0x0054FEA0 void(ecx,s0)
// @abi 0x005981B0 eax(ecx)
// @abi 0x004E2150 eax(ecx)
// @abi 0x0042F6E0 void(ecx)
// @abi 0x007AF080 eax(s0)
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
// @abi 0x004C9DE0 eax(s0)
// @abi 0x004C5820 eax(s0,s1,s2,s3,s4,s5)
// @abi 0x00420776 eax(s0,s1,s2,s3,s4)
// @abi 0x00605E20 al(s0,s1,s2,s3,s4)
// @abi 0x0057A950 eax(ecx,s0,s1,s2,s3)
// @abi 0x0057C810 void(ecx)
// @abi 0x0057CB50 void(ecx,s0)
// @abi 0x004ACB90 eax(ecx)
// @abi 0x004ACBA0 eax(ecx,s0)
// @abi 0x007D1430 void(ecx,s0,s1)
// @abi 0x007D15A0 void(ecx,s0,s1)
// @abi 0x0048F890 void(ecx,s0)
// @abi 0x004ACCD0 void(ecx)
// @abi 0x007D15F0 void(ecx)
// @abi 0x004ACAF0 void(ecx)
// @abi 0x004ACC80 eax(ecx,s0)
// @abi 0x004AC9D0 eax(ecx)
// @abi 0x0041D300 eax(ecx)
// @abi 0x004ADDB0 eax(ecx)
// @abi 0x0048FDC0 eax(ecx)
// @abi 0x004ADE10 eax(ecx,s0)
// @abi 0x004ADC80 void(ecx,s0)
// @abi 0x007D1A50 al(s0,s1)
// @abi 0x004AD780 al(ecx)
// @abi 0x004AD410 void(ecx,s0,s1,s2)
// @abi 0x004AB6F0 void(s0,s1)
// @abi 0x004ABF00 void(s0)
// @abi 0x0042BB60 eax(ecx,s0)
// @abi 0x007D12E0 void(s0,s1,s2:b,s3,s4)
// @abi 0x005C0880 void(ecx)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x004ADEE0 eax(ecx,s0)
// @abi 0x00403418 void(ecx,s0,s1)
// @abi 0x0057E390 void(ecx)
// @abi 0x0057FAB0 void(ecx,s0)

static inline CAnimBlendAssociation* CurAnim(const CPedTorsoAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pCurAnim;
}

static inline CAnimBlendAssociation* PrevAnim(const CPedTorsoAnim_t* self)
{
    return (CAnimBlendAssociation*)self->m_pPrevAnim;
}

static inline CEntityAnim* EntityAnim(const CPedTorsoAnim_t* self)
{
    return (CEntityAnim*)self->ped->entityAnim;
}

static inline CAnimBlendHierarchy_t* HierarchyOf(const CAnimBlendAssociation* anim)
{
    return (CAnimBlendHierarchy_t*)anim->hierarchy;
}

static inline bool IsMeleeAttackState(int32_t state)
{
    return state >= TT_MELEE_ATTACK1 && state <= TT_MELEE_ATTACK3;
}

static inline void DestroyPreviousAnim(CPedTorsoAnim_t* self)
{
    if (self->m_pPrevAnim) {
        CPedTorsoAnim_t_DestroyAnimAssociation_00490630(self, (CAnimBlendAssociation**)&self->m_pPrevAnim);
    }
}

// The first state of a pair (TT_AIM1 ...) takes over the animation its second state was playing.
static inline void CopyAnimToFirstHalf(CPedTorsoAnim_t* self)
{
    self->stateAnim[self->m_state - 1] = self->stateAnim[self->m_state];
}

// Reads from any stream object (vtable + 0C).
static inline void ReadStream(void* stream, void* buffer, int32_t size)
{
    CallThis<int32_t>(VFUNC(stream, 0x0C), stream, buffer, size);
}

static inline Matrix DefaultMatrix()
{
    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    return matrix;
}

// ---- Torso state machine ----

// Starts the state's animation at full weight; the one before it fades out over blendTime.
static inline void BlendToAttackAnim(CPedTorsoAnim_t* self, CEntityAnim* entityAnim, int32_t anim)
{
    float blendDelta = self->blendTime == 0.0f ? 0.0f : (float)(-1.0 / self->blendTime);
    PrevAnim(self)->blendTarget = 0.0f;
    PrevAnim(self)->blendDelta = blendDelta;

    CAnimBlendAssociation* next = CPedTorsoAnim_t_CreateAnimAssociation_007CE890(self, self->m_state, anim);
    CEntityAnim_StartAnimKeepFlags_004AFAE0(entityAnim, next, 1.0f);
    TvGlitch_t_SetHeight_0054FEA0(next, 0.0f);
    next->blendTarget = 1.0f;
    next->blendDelta = blendDelta;  // the original gives the new one the negative step, too
    self->m_pCurAnim = next;
}

// During a blow: starts the next blow of the combo when one is queued, or another requested state
// when the blow is far enough, and slows down or speeds up the recovery after it.
// @fn 0x00491440 void(ecx)
extern "C" void CPedTorsoAnim_t_UpdateMeleeAttack_00491440(CPedTorsoAnim_t* self)
{
    if (self->m_pCurAnim) {
        float time = CurAnim(self)->currentTime;
        CWeapon* weapon = CPedTorsoAnim_t_GetCurrentWeapon_00490600(self);
        int32_t meleeType = AT(int32_t, weapon->typeData, 0x28);
        float attackEnd = CPedTorsoAnim_t_GetCurrentAttackEndTime_00491310(self);

        const MeleeTiming* timing = &g_MeleeTimings_0076E610[meleeType];
        int32_t blow = self->m_state - TT_MELEE_ATTACK1;
        float queueEnd = timing->queueEnd[blow];
        float chainStart = timing->chainStart[blow];
        float recoveryStart = timing->recoveryStart[blow];

        if (self->m_requestedState == self->m_state || self->m_requestedState == TT_DEFAULT) {
            float speed = 1.0f;
            self->movedToRecovery = false;
            if (!(recoveryStart > time)) {
                if (!(queueEnd > time)) {
                    self->queuedAttackAnim = 0;
                } else if (self->queuedAttackAnim == 0) {
                    if (self->comboStep == 2 || self->comboStep == 4 || self->comboStep == 6) {
                        double recovery = (double)attackEnd - recoveryStart;
                        self->movedToRecovery = true;
                        speed = recovery > 0.0 ? (float)(((double)queueEnd - recoveryStart) / recovery) : 1.0f;
                    }
                } else if (chainStart < time) {
                    CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), 0.0f, 0);
                    DestroyPreviousAnim(self);
                    self->m_pPrevAnim = self->m_pCurAnim;
                    self->m_pCurAnim = nullptr;
                    self->previousState = self->m_state;
                    self->stateDone = 0;
                    BlendToAttackAnim(self, EntityAnim(self), self->queuedAttackAnim);
                    self->stateAnim[self->m_state] = self->queuedAttackAnim;
                    self->queuedAttackAnim = 0;
                    CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), 1.0f, 0);
                    self->movedToRecovery = false;
                    CPed_SetPedFlag_004F95C0(self->ped, PED_FLAG_2, 0);
                    self->activeBlendTime = self->queuedBlendTime;
                }
            }

            // A body that stands still keeps the same speed as the torso.
            CPedBodyAnim_t* body = self->ped->m_pBodyAnim;
            CAnimBlendAssociation* bodyAnim = CPedBodyAnim_t_GetCurrentAnim_004179DD(body);
            if (bodyAnim && !CPedBodyAnim_t_IsMoving_00420320(body)) {
                CAnimBlendAssociation_SetSpeed_004AABA0(bodyAnim, speed, 0);
            }
            CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), speed, 0);
        } else if (timing->interruptStart[blow] <= time) {
            CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), 1.0f, 0);
            DestroyPreviousAnim(self);
            self->previousState = self->m_state;
            self->m_state = self->m_requestedState;
            self->m_pPrevAnim = self->m_pCurAnim;
            self->m_pCurAnim = nullptr;
            self->stateDone = 0;
            self->m_requestedState = TT_DEFAULT;
            BlendToAttackAnim(self, EntityAnim(self), self->stateAnim[self->m_state]);
            CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), 1.0f, 0);
            self->movedToRecovery = false;
            CPed_SetPedFlag_004F95C0(self->ped, PED_FLAG_2, 0);
            self->activeBlendTime = self->blendTime;
        }
    }

    if (CCharacter_GetCurrentInventoryItem_00421A6F(self->ped)) {
        CCollectable_StopAnim_00527140(CCharacter_GetCurrentInventoryItem_00421A6F(self->ped));
    }
}

// Taps the wall with what the ped holds. `obstructed` asks for the taps for a blocked weapon.
// Returns 0 if there is no tap now.
// @fn 0x007CE9F0 eax(ecx,s0,s1)
extern "C" int32_t CPedTorsoAnim_t_StartWallTap_007CE9F0(CPedTorsoAnim_t* self, int32_t crouching, int32_t obstructed)
{
    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(self);
    if (self->ped->classFlags == CLASS_PLAYER && CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(self) != 0) {
        // With anything but bare fists the player has to hold the left mouse button.
        if (!g_InputEnabled_006B17C4 || !(g_MouseButtons_0076BE6C & MOUSE_LEFT)) {
            return 0;
        }
    }

    CPedBodyAnim_t* body = self->ped->m_pBodyAnim;
    int32_t bodyState = body->currentState;
    if (bodyState >= BODY_STATE_27 && bodyState <= BODY_STATE_2F) {
        return 0;
    }

    if (obstructed) {
        if (gunType == GUN_NONE) {
            return CPedTorsoAnim_t_RequestState_004919C0(self, TT_WALLTAP, TAT_WALLTAP_OBSTRUCT_MELEE, 0);
        }
        return CPedTorsoAnim_t_RequestState_004919C0(
            self, TT_WALLTAP, gunType < GUN_FIRST_TWOHANDED ? TAT_WALLTAP_OBSTRUCT_ONEHANDED : TAT_WALLTAP_OBSTRUCT_TWOHANDED, 0);
    }

    if (self->ped->classFlags != CLASS_PLAYER) {
        return 0;
    }
    bool secondSet = body->animIds[bodyState] == BODY_ANIM_7B4;
    int32_t anim;
    if (gunType >= GUN_FIRST_TWOHANDED) {
        if (!crouching) {
            anim = TAT_WALLTAP_TWOHANDED;
        } else {
            anim = secondSet ? TAT_WALLTAP2_TWOHANDED_C : TAT_WALLTAP_TWOHANDED_C;
        }
    } else if (crouching) {
        anim = secondSet ? TAT_WALLTAP2_ONEHANDED_C : TAT_WALLTAP_ONEHANDED_C;
    } else {
        anim = gunType == GUN_NONE ? TAT_WALLTAP_ONEHANDED : TAT_WALLTAP2_ONEHANDED;
    }
    return CPedTorsoAnim_t_RequestState_004919C0(self, TT_WALLTAP, anim, 0) != 0;
}

// Leaves the current state if it is done or the requested one may interrupt it. The state's selector
// picks what comes in between, unless `force` asks for the requested state at once.
// @fn 0x004930C0 void(ecx,s0)
extern "C" void CPedTorsoAnim_t_AdvanceState_004930C0(CPedTorsoAnim_t* self, int32_t force)
{
    // Outside of the blows everything goes back to normal speed after a combo.
    if (!IsMeleeAttackState(self->m_state) && self->movedToRecovery) {
        CAnimBlendAssociation* bodyAnim = CPedBodyAnim_t_GetCurrentAnim_004179DD(self->ped->m_pBodyAnim);
        if (self->m_pCurAnim) {
            CAnimBlendAssociation_SetSpeed_004AABA0(CurAnim(self), 1.0f, 0);
        }
        if (self->m_pPrevAnim) {
            CAnimBlendAssociation_SetSpeed_004AABA0(PrevAnim(self), 1.0f, 0);
        }
        if (bodyAnim) {
            CAnimBlendAssociation_SetSpeed_004AABA0(bodyAnim, 1.0f, 0);
        }
        self->movedToRecovery = true;  // sic: it stays set
    }

    if ((self->disabled && self->m_state != TT_DEFAULT) ||
        (g_TorsoStates_006922F0[self->m_requestedState].interrupts && self->m_state != self->m_requestedState)) {
        self->lockTimer = 0.0f;
        self->stateDone = 1;
        if (g_TorsoStates_006922F0[self->m_state].isSecondHalf) {
            CopyAnimToFirstHalf(self);
        }
    }

    // A held hard blow is let go into an attack or a wall tap without waiting.
    bool releasesHold = !self->stateDone && self->m_state == TT_MELEE_HARD_HOLD &&
        (IsMeleeAttackState(self->m_requestedState) || self->m_requestedState == TT_WALLTAP);
    if (!self->stateDone && !releasesHold) {
        return;
    }
    if (self->disabled && self->m_state == TT_DEFAULT) {
        return;
    }

    if (self->m_pPrevAnim && (PrevAnim(self)->flags & ANIM_LINKED)) {
        CEntityAnim_RemoveAssociation_004AF950(EntityAnim(self), PrevAnim(self));
    }
    if (self->m_state == self->m_requestedState && self->m_state == self->transition) {
        return;
    }
    if (!(self->lockTimer == 0.0f)) {
        return;
    }

    if (force) {
        self->transition = self->m_requestedState;
    } else {
        CPedTorsoAnim_t_SelectTransition_00491920(self);
    }

    if (self->transition != self->m_state) {
        if (g_TorsoStates_006922F0[self->m_state].isSecondHalf && self->transition != self->m_state - 1) {
            CopyAnimToFirstHalf(self);
        }
        DestroyPreviousAnim(self);
        self->previousState = self->m_state;
        self->m_pPrevAnim = self->m_pCurAnim;
        self->m_pCurAnim = nullptr;
        self->m_state = self->transition;
        self->stateDone = 0;
        if (self->transition == self->lockedState) {
            self->lockedState = TORSO_STATE_COUNT;
        }

        // (?) a small state of the ped: 4 ends it, any other running one goes to 3
        uint8_t& pedState12D = AT(uint8_t, self->ped, 0x12D);
        if (pedState12D == 4) {
            pedState12D = 0;
        } else if (pedState12D != 0) {
            pedState12D = 3;
        }

        AT(float, self, 0xD8) = 0.0f;
        if (!IsMeleeAttackState(self->m_state)) {
            CPedTorsoAnim_t_ResetMeleeInputQueue_004904E0(self, 1);
        }
        CallThis<void>(VFUNC(self->ped, 0x1B4), self->ped);
    }
    CPedTorsoAnim_t_UpdateCurrentState_0041D416(self);
    self->skipBlend = 0;
}

// ---- Events ----

// Plays a "bank/sample" or "bank_sample" sound at the entity. False if the name has no known bank.
static inline bool PlayEventSound(CEntity* entity, const AnimEvent* event)
{
    if (strncmp(event->name, "SFX_", 4) == 0) {
        return false;
    }
    const char* separator = strchr(event->name, '/');
    if (!separator) {
        separator = strchr(event->name, '_');
        if (!separator) {
            return false;
        }
    }

    char bankName[64];
    int32_t length = (int32_t)(separator - event->name);
    strncpy(bankName, event->name, (size_t)length);
    bankName[length] = '\0';
    for (int32_t bank = 0; bank < 9; bank++) {
        if (_stricmp(GetBankName_004C9DE0(bank), bankName) == 0) {
            cDMAudio_PlayAnimSoundFromEntity_004C5820(entity, bank, event->name + length + 1, event->volume,
                                                      event->radius, -1);
            return true;
        }
    }
    return false;
}

// Starts an effect on the event's bone. Blood goes into one of the entity's decal slots.
static inline void PlayEventEffect(CEntity* entity, const AnimEvent* event, bool flashAlways)
{
    Clump_t* clump = (Clump_t*)entity->clump;
    Hierarchy_t* hierarchy = clump->hierarchy;
    const Matrix* parent;
    int32_t bone = Hierarchy_t_FindBoneIndexById_0042BB60(hierarchy, event->boneId);
    if (bone != -1) {
        parent = &hierarchy->matrices[bone];
    } else {
        Frame_t* frame = ((Clump_t*)entity->clump)->rootFrame;
        if (frame->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(frame);
        }
        parent = &frame->world;
    }

    const char* name = event->effectName;
    bool isFlash = strcmp(name, g_FlashEffectName_00693EC0) == 0;
    if (isFlash || flashAlways) {
        if (g_Player_00789490 && CPlayer_IsExecuting_005981B0(g_Player_00789490)) {
            int32_t slice = rand() % 5 + 4;
            CColourRamp_t_FlashRamp_00605E20(g_ExecutionRampTexture_00797718.text, slice, g_ExecutionRampFlashTimes_006D8F48,
                                             g_ExecutionFlashHoldTime_006D8F4C, g_ExecutionFlashRestoreTime_006D8F50);
        }
    }
    if (isFlash) {
        return;
    }

    if (strncmp(name, "FXB", 3) != 0 && strncmp(name, "blood", 5) != 0 && strncmp(name, "lblood", 6) != 0 &&
        strncmp(name, "gas", 3) != 0) {
        void* fx = FxManager_t_CreateFxSystem_0057A950(g_FxManager_0076BF38, name, event->matrix, parent, 0);
        if (fx) {
            FxSystem_t_PlayAndKill_0057C810(fx);
        }
        return;
    }

    int32_t slot = CEntity_FindFreeDecalSlot_004E2150(entity);
    if (slot == -1) {
        return;
    }
    void* fx = FxManager_t_CreateFxSystem_0057A950(g_FxManager_0076BF38, name, event->matrix, parent, 0);
    if (!fx) {
        return;
    }
    entity->decals[slot] = fx;
    FxSystem_t_PlayAndKill_0057C810(fx);
    if (g_ActiveCheats_0076BE40 == CHEAT_COMICAL_WEAPONS && strncmp(name, "lblood", 5) == 0) {
        cDMAudio_PlayEnvSoundAtPosition_00420776(((Clump_t*)entity->clump)->rootFrame->local.m[3], 5, "LBLOOD8_X", 100, 20);
    }
    if (g_PlainBloodFx_006B26E5 &&
        (strncmp(name, "lblood", 6) == 0 || strncmp(name, "FXB", 3) == 0 || strncmp(name, "blood", 5) == 0)) {
        FxSystem_t_SetFlagBit1_0057CB50(entity->decals[slot], 1);
    }
}

// Runs the animation's events up to its current time: sounds, effects and noises the AI hears.
// Returns 1 if a sound was played or, with reportSoftHit, a COLL_SOFT event was reached.
// @fn 0x004AAEF0 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CAnimBlendAssociation_ProcessEvents_004AAEF0(CAnimBlendAssociation* self, CEntity* entity,
    int32_t playSounds, int32_t playEffects, int32_t reportSoftHit)
{
    int32_t handled = 0;

    // During an execution every effect flashes the screen, unless the animation has flash events of its own.
    bool flashAlways = true;
    if (g_Player_00789490 && CPlayer_IsExecuting_005981B0(g_Player_00789490) && HierarchyOf(self)->events) {
        for (int32_t i = 0; i < CAnimBlendHierarchy_t_GetNumEvents_004ACB90(HierarchyOf(self)); i++) {
            AnimEvent* event = CAnimBlendHierarchy_t_GetEvent_004ACBA0(HierarchyOf(self), i);
            if (event && event->type == EVENT_EFFECT && strcmp(event->effectName, g_FlashEffectName_00693EC0) == 0) {
                flashAlways = false;
                break;
            }
        }
    }

    while (HierarchyOf(self)->events) {
        int32_t index = self->nextEvent;
        if (index >= CAnimBlendHierarchy_t_GetNumEvents_004ACB90(HierarchyOf(self))) {
            break;
        }
        AnimEvent* event = CAnimBlendHierarchy_t_GetEvent_004ACBA0(HierarchyOf(self), index);
        if (!event || !(event->time <= self->currentTime)) {
            break;
        }

        if (event->type == EVENT_SOUND && playSounds) {
            if (strcmp(event->name, "SFX_EXECUTION_QUIT_TALKING") == 0) {
                cAI_Manager_t_StopOneSpeaker_0042F6E0(g_AiManager_006E5F78);
            } else if (reportSoftHit && strcmp(event->name, "COLL_SOFT") == 0) {
                handled = 1;
            } else if (PlayEventSound(entity, event)) {
                handled = 1;
            }
        } else if (event->type == EVENT_EFFECT && playEffects) {
            PlayEventEffect(entity, event, flashAlways);
        } else if (event->type == EVENT_AI_SOUND) {
            String_t name;
            String_t_String_t_005FDE50(&name, event->name);
            int32_t sound = ParseSoundType_007AF080(&name);
            if (sound != SOUND_NONE) {
                cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, sound, g_Player_00789490, 1, 1);
            }
            String_t_Dtor_005FDB40(&name);
        }
        self->nextEvent++;
    }
    return handled;
}

// ---- Blending ----

// Adds the bone's stored pose with the given weight to the blend.
static inline void AddStoredPosition(Vec4* position, const Vec4* storedPosition, float weight)
{
    Vec4 scaled = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&scaled, storedPosition, weight);
    Vec3_Add_0060D800(position, position, &scaled);
}

// Blends all playing animations for one bone, steps their keys on, and writes the bone's key.
// @fn 0x004AC450 void(ecx,s0,s1,s2)
extern "C" void CAnimBlendClumpData_t_UpdateFrame_004AC450(CAnimBlendClumpData_t* self, int32_t frame,
                                                           Hierarchy_t* hierarchy, uint32_t flags)
{
    CAnimBlendFrameData_t* frameData = (CAnimBlendFrameData_t*)self->frames + frame;
    const Vec4* storedPosition = &AT(Vec4, frameData, 0x0);
    const Quat* storedRotation = &AT(Quat, frameData, 0x10);
    uint8_t frameFlags = frameData->flags;

    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Quat rotation = g_QuatIdentity_0076CAB0;
    bool anyAnim = false;
    float partialTotal = 0.0f;   // blend amounts of the partial animations that move this bone
    float fullWeight = 0.0f;     // weights used so far, full-body and partial animations
    float partialWeight = 0.0f;

    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->firstAssociation;
    if (flags & UPDATE_HAS_PARTIAL) {
        for (CAnimBlendAssociation* a = anim; a; a = (CAnimBlendAssociation*)a->next) {
            if ((a->flags & ANIM_PARTIAL) && ((CAnimBlendNode_t*)a->nodes)[frame].sequence) {
                partialTotal = (float)((double)a->blendAmount + partialTotal);
            }
        }
    }

    g_NumBlendQuats_006EB48C = 0;
    CAnimBlendNode_t* node;
    do {
        uint16_t animFlags = anim->flags;
        bool isPartial = (animFlags & ANIM_PARTIAL) != 0;
        float weight = anim->blendAmount;
        if (!isPartial) {
            weight = (float)((1.0 - partialTotal) * weight);
        }
        if (weight < 0.0f) {
            weight = 0.0f;
        }

        node = (CAnimBlendNode_t*)anim->nodes + frame;
        if (node->sequence) {
            if (animFlags & ANIM_PLAYING) {
                float remaining = (float)(node->remainingTime - fabs(anim->timeStep));
                node->remainingTime = remaining;
                if (remaining <= 0.0f) {
                    CAnimBlendNode_t_NextKeyFrame_004AD780(node);
                }
            }

            Vec4 nodeTranslation;
            Quat nodeRotation;
            CAnimBlendNode_t_Evaluate_004AD410(node, &nodeTranslation, &nodeRotation, weight);
            AddBlendQuat_004AB6F0(&nodeRotation, weight);
            if (node->flags & NODE_HAS_TRANSLATION) {
                flags |= UPDATE_WRITE_POSITION;
                Vec3_Add_0060D800(&position, &position, &nodeTranslation);
            } else if (frameFlags & (isPartial ? FRAME_FILL_PARTIAL : FRAME_FILL_FROM_POSE)) {
                AddStoredPosition(&position, storedPosition, weight);
                flags |= UPDATE_WRITE_POSITION;
            }

            if (isPartial) {
                partialWeight = (float)((double)weight + partialWeight);
            } else {
                fullWeight = (float)((double)weight + fullWeight);
            }
            anyAnim = true;
        }
        anim = (CAnimBlendAssociation*)anim->next;
    } while (anim);

    // The bone's stored pose takes the weight that is missing.
    if ((frameFlags & FRAME_FILL_PARTIAL) && (partialWeight < partialTotal || fullWeight < 1.0f)) {
        float weight = fullWeight < 1.0f ? (float)(1.0 - ((double)fullWeight + partialWeight))
                                         : (float)((double)partialTotal - partialWeight);
        AddBlendQuat_004AB6F0(storedRotation, weight);
        AddStoredPosition(&position, storedPosition, weight);
        flags |= UPDATE_WRITE_POSITION;
    } else if ((frameFlags & FRAME_FILL_FROM_POSE) && fullWeight < 1.0f) {
        float weight = (float)(1.0 - fullWeight);
        AddBlendQuat_004AB6F0(storedRotation, weight);
        AddStoredPosition(&position, storedPosition, weight);
        flags |= UPDATE_WRITE_POSITION;
    } else {
        // `node` is the one of the last animation in the list
        if ((node->flags & NODE_HAS_TRANSLATION) && fullWeight > 0.0f) {
            Vec3_Scale_0060D860(&position, &position, (float)(1.0 / fullWeight));
        }
        if (!anyAnim) {
            return;
        }
    }

    if (!(frameFlags & FRAME_KEEP_ROTATION)) {
        BlendQuats_004ABF00(&rotation);
        flags |= UPDATE_WRITE_ROTATION;
    }
    if (frameFlags & FRAME_KEEP_POSITION) {
        flags &= ~(uint32_t)UPDATE_WRITE_POSITION;
    }
    SetBoneTransform_007D12E0(frame, hierarchy, (uint8_t)flags, &rotation, &position);
}

// ---- Loading ----

// Turns a packed key of the root bone (or bone 3444) from the file's axes to the game's.
static inline void ConvertKeyAxes(const CAnimBlendSequence_t* sequence, int32_t index, int16_t* key)
{
    uint32_t info = sequence->info;
    int16_t* rotation = nullptr;
    int16_t* translation = nullptr;
    if (index <= 0) {  // the first key is always complete: time, rotation, translation
        rotation = key + 1;
        translation = key + 5;
    } else {
        int16_t* data = (info & SEQUENCE_FIXED_TIME) ? key : key + 1;
        if (info & SEQUENCE_FIXED_ROTATION) {
            translation = data;
        } else {
            rotation = data;
            translation = data + 4;
        }
    }

    if (info & SEQUENCE_HAS_TRANSLATION) {
        int16_t x = translation[0];
        int16_t z = translation[2];
        translation[0] = (int16_t)-x;
        translation[2] = (int16_t)-z;
    }
    if (rotation) {
        int16_t x = rotation[0];
        int16_t y = rotation[1];
        int16_t z = rotation[2];
        int16_t w = rotation[3];
        if ((info & BONE_ID_MASK) == BONE_ID_3444) {
            rotation[0] = (int16_t)-y;
            rotation[1] = (int16_t)-x;
            rotation[2] = w;
            rotation[3] = z;
        } else {
            rotation[0] = (int16_t)-z;
            rotation[1] = w;
            rotation[2] = x;
            rotation[3] = (int16_t)-y;
        }
    }
}

// Reads an animation's key sequences, one per bone.
// @fn 0x004ACDC0 void(ecx,s0)
extern "C" void CAnimBlendHierarchy_t_LoadSequences_004ACDC0(CAnimBlendHierarchy_t* self, void* stream)
{
    uint32_t keyDataSize;
    float totalTime;
    ReadStream(stream, &keyDataSize, 4);
    ReadStream(stream, &totalTime, 4);
    self->totalTime = totalTime;
    CAnimBlendHierarchy_t_AllocSequences_007D1430(self, self->numSequences, keyDataSize);

    int32_t offset = 0;
    for (int32_t i = 0; i < self->numSequences; i++) {
        CAnimBlendSequence_t* sequence = CAnimBlendHierarchy_t_GetSequence_004ACC80(self, i);
        uint32_t tag;
        ReadStream(stream, &tag, 4);
        bool hasLastDeltaTime = tag == TAG_SEQT;

        uint16_t boneId;
        ReadStream(stream, &boneId, 2);
        sequence->info = (sequence->info & ~BONE_ID_MASK) | (boneId & BONE_ID_MASK);

        uint8_t keyType;
        int16_t numKeys;
        int16_t firstWord;  // the time step, if all keys have the same; otherwise 0
        ReadStream(stream, &keyType, 1);
        ReadStream(stream, &numKeys, 2);
        sequence->info = (sequence->info & ~NUM_KEYS_MASK) | (((uint32_t)(int32_t)numKeys << 14) & NUM_KEYS_MASK);
        ReadStream(stream, &firstWord, 2);
        if (firstWord != 0 && numKeys > 1) {
            sequence->info |= SEQUENCE_FIXED_TIME;
        }
        if (keyType == 2) {
            sequence->info |= SEQUENCE_HAS_TRANSLATION;
        } else if (keyType == 3) {
            sequence->info |= SEQUENCE_HAS_TRANSLATION | SEQUENCE_FIXED_ROTATION;
        }

        // The keys' first word is the one read above.
        sequence->keyFrames = AITask_t_GetTargetId_0041D300(self) + offset;
        offset += CAnimBlendSequence_t_GetDataSize_004ADDB0(sequence);
        int32_t restSize = CAnimBlendSequence_t_GetDataSize_004ADDB0(sequence) - 2;
        ReadStream(stream, (uint8_t*)sequence->keyFrames + 2, restSize);
        *(int16_t*)sequence->keyFrames = firstWord;

        // CAnimGroup_t_Load sets the byte at 1B for the dead body animations, whose keys stay as they are.
        uint32_t bone = sequence->info & BONE_ID_MASK;
        if (AT(uint8_t, self, 0x1B) != 1 && (bone == ROOT_BONE_ID || bone == BONE_ID_3444) &&
            (sequence->info & SEQUENCE_HAS_TRANSLATION)) {
            for (int32_t key = 0; key < CAnimBlendSequence_t_GetNumFramesMinTwo_0048FDC0(sequence); key++) {
                if (key < numKeys) {
                    ConvertKeyAxes(sequence, key, CAnimBlendSequence_t_GetKeyPointer_004ADE10(sequence, key));
                }
            }
        }

        if (hasLastDeltaTime) {
            float lastDeltaTime;
            ReadStream(stream, &lastDeltaTime, 4);
            sequence->lastDeltaTime = lastDeltaTime;
        } else {
            CAnimBlendSequence_t_ComputeLastDeltaTime_004ADC80(sequence, self->totalTime);
        }
    }
}

// Works out the matrix of every bone from its key and its parent's matrix, and passes it on to the
// frames attached to bones.
// @fn 0x0041CC06 void(ecx)
extern "C" void Hierarchy_t_UpdateMatrices_0041CC06(Hierarchy_t* self)
{
    // Where the skeleton stands: the matrix of its frame's parent.
    Matrix base = DefaultMatrix();
    Frame_t* ownFrame = AT(Frame_t*, self, 0x8);
    Frame_t* frame = ownFrame ? ownFrame->parent : nullptr;
    if (!frame) {
        Matrix_SetIdentity_0057E390(&base);
    } else if (!frame->root->dirty) {
        Matrix_t_operatorAssign_004ADEE0(&base, &frame->world);
    } else {
        Matrix_t_operatorAssign_004ADEE0(&base, &frame->local);
        for (frame = frame->parent; frame; frame = frame->parent) {
            Matrix soFar = DefaultMatrix();
            Matrix_t_operatorAssign_004ADEE0(&soFar, &base);
            Matrix_Multiply_00403418(&base, &soFar, &frame->local);
        }
    }

    const Matrix* parent = &base;
    const Matrix* stack[32];
    stack[0] = &base;  // popped after the very last bone; the original leaves it unset
    const Matrix** stackTop = stack + 1;
    HierarchyBone_t* bones = self->bones;
    const HierarchyKey_t* keys = self->keys;
    Matrix* matrices = self->matrices;
    for (int32_t i = 0; i < self->numBones; i++) {
        Matrix local = DefaultMatrix();
        Quat_ToMatrix_0057FAB0(&keys[i].rotation, &local);
        local.m[3][0] = keys[i].translation[0];
        local.m[3][1] = keys[i].translation[1];
        local.m[3][2] = keys[i].translation[2];
        local.m[3][3] = keys[i].translation[3];
        Matrix_Multiply_00403418(&matrices[i], &local, parent);

        Frame_t* attached = bones[i].attachedFrame;
        if (attached) {
            attached->local = local;
            if (AT(uint8_t, self, 0x4)) {
                if (attached->root->dirty) {
                    Frame_t_UpdateIfDirty_005C0880(attached);
                }
                Matrix_t_operatorAssign_004ADEE0(&attached->world, &matrices[i]);
            }
        }

        switch (AT(uint16_t, &bones[i], 0x2)) {
        case BONE_HAS_CHILD:
            parent = &matrices[i];
            break;
        case BONE_LAST_CHILD:
            parent = *--stackTop;
            break;
        case BONE_HAS_CHILD_AND_SIBLING:
            *stackTop++ = parent;
            parent = &matrices[i];
            break;
        }
    }
}

// new CAnimBlendHierarchy_t[count]: the count is kept in the word before the array.
static inline CAnimBlendHierarchy_t* NewHierarchies(uint32_t count)
{
    uint64_t size = (uint64_t)count * sizeof(CAnimBlendHierarchy_t) + 4;
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(size > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)size);
    if (!block) {
        return nullptr;
    }
    *block = count;
    VectorConstructorIterator_004149D0(block + 1, sizeof(CAnimBlendHierarchy_t), (int32_t)count,
                                       (void*)CAnimBlendHierarchy_t_CAnimBlendHierarchy_004AC9D0);
    return (CAnimBlendHierarchy_t*)(block + 1);
}

// Reads a group's animations and enters them in its name table. A negative number of sequences marks
// a compressed animation; those are unpacked and dropped again once, unless `skipUnpack` is set (?).
// @fn 0x004AF3C0 void(s0,s1,s2:b)
extern "C" void CAnimGroup_t_Load_004AF3C0(void* stream, CAnimGroup_t* group, bool skipUnpack)
{
    uint32_t groupTag;
    ReadStream(stream, &groupTag, 4);
    ReadStream(stream, &group->numAnims, 4);
    group->hierarchies = NewHierarchies((uint32_t)group->numAnims);

    for (int32_t i = 0; i < group->numAnims; i++) {
        CAnimBlendHierarchy_t* hierarchy = (CAnimBlendHierarchy_t*)group->hierarchies + i;

        ChunkHeader chunk = {};
        char name[100];
        ReadStream(stream, &chunk, 8);
        ReadStream(stream, name, (int32_t)chunk.size);
        _strupr_00631D23(name);
        CStrId_t_SetString_005FDD60((String_t*)hierarchy, name);

        char* key = ((String_t*)hierarchy)->text;
        int32_t hash = HashString_00537A40(&key);
        uint32_t bucket = (hash < 0 ? 0u - (uint32_t)hash : (uint32_t)hash) & (NUM_HASH_BUCKETS - 1);
        HashEntry entry = {hierarchy, key};
        VectorPushBack8_007D21D0(&AT(HashBucket, group, 0x18) + bucket, &entry);

        int32_t numSequences = 0;
        ReadStream(stream, &numSequences, 4);
        bool compressed = numSequences < 0;
        if (compressed) {
            int32_t compressedSize = 0;
            int32_t size = 0;
            ReadStream(stream, &compressedSize, 4);
            ReadStream(stream, &size, 4);
            CAnimBlendHierarchy_t_AllocCompressed_007D15A0(hierarchy, compressedSize, size);
            ReadStream(stream, hierarchy->compressedData, compressedSize);
            hierarchy->numSequences = (int16_t)-numSequences;
            AT(bool, hierarchy, 0x1B) = IsDeadbodyAnim_007D1A50((String_t*)group, (String_t*)hierarchy);
        } else {
            hierarchy->numSequences = (int16_t)numSequences;
            AT(bool, hierarchy, 0x1B) = IsDeadbodyAnim_007D1A50((String_t*)group, (String_t*)hierarchy);
            CAnimBlendHierarchy_t_LoadSequences_004ACDC0(hierarchy, stream);
        }

        AnimEventHeader events = {};
        ReadStream(stream, &events, sizeof(events));
        int32_t eventBytes = (int32_t)((uint32_t)events.eventSize * (uint32_t)events.numEvents);
        if (eventBytes != 0) {
            CAnimBlendHierarchy_t_AllocEvents_0048F890(hierarchy, &events);
            ReadStream(stream, hierarchy->events, eventBytes);
            CAnimBlendHierarchy_t_BuildEventMatrices_004ACCD0(hierarchy);
        }

        if (compressed && !skipUnpack) {
            CAnimBlendHierarchy_t_AddRef_007D15F0(hierarchy);
            CAnimBlendHierarchy_t_Release_004ACAF0(hierarchy);
        }
    }
}
