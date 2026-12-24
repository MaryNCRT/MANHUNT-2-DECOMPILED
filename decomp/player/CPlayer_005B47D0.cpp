// CPlayer: what happens to the victim and the weapon at set times of an execution animation, and the "use" body state
// (executions, picking up, putting down and dropping a body).
#include <float.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/String_t.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_CARRYING_BODY = 0x200000,
    PLAYER_USE_EVENT_DONE = 0x800000,    // the timed event of the current use animation has happened
    PLAYER_BODY_REALIGNED = 0x2000000,  // (?) the picked up body has been moved to its place a second time
};

enum : uint32_t {
    PED_FLAG_400 = 0x400,
    PED_FLAG_4000000 = 0x4000000,
    ENTITY_FLAG_4 = 0x4,  // (?) CEntity::flags, set when a carried object leaves its sector
    CLASS_PED_BITS = 0x7,  // all three set in CEntity::classFlags: a character
    TYPE_FLAG_400000 = 0x400000,  // CTypeData::flags
};

enum : int32_t {
    BT_USE = 0x30,

    ANIM_USE_6A3 = 0x6A3,
    ANIM_EXECUTE_FIRST = 0x6CB,
    ANIM_EXECUTE_773 = 0x773,
    BAT_USE_DEADBODY_PICKUP_FWD = 0x79E,
    BAT_USE_DEADBODY_PICKUP_BKW = 0x79F,
    BAT_USE_DEADBODY_PICKUP_180_FWD = 0x7A0,
    BAT_USE_DEADBODY_PICKUP_180_BKW = 0x7A1,
    BAT_USE_DEADBODY_PICKUP_GAS = 0x7A2,
    BAT_USE_DEADBODY_DROP = 0x7A3,
    BAT_USE_DEADBODY_DROP_QUICK = 0x7A4,
    BAT_USE_DEADBODY_DROP_GAS = 0x7A5,
    BAT_USE_DEADBODY_DROP_GAS_QUICK = 0x7A6,

    PEDSTATE_CARRY_BODY = 0x12,
    PEDSTATE_CARRY_OBJECT = 0x13,

    BONE_NECK = 0x410,  // (?)
    BONE_HAND = 0x433,

    CT_PLASTIC_BAG = 0x3C,  // (?) leaves the head model Bag_Head on the victim
    NUM_HEAD_BLAST_GUNS = 11,
    NUM_SHOTS = 8,
    NUM_RUMBLES = 5,
    ALWAYS_SWAP_HEADS = -1,
};

extern "C" {
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x004F9B20 void(ecx)
void CPed_SwapToAlternateHead_004F9B20(CPed* self);
// @abi 0x0041ED96 void()
void CPed_SwapAllHeads_0041ED96();
// @abi 0x004F7B20 void(ecx)
void CPed_RestoreOriginalHead_004F7B20(CPed* self);
// @abi 0x00502FE0 void()
void CPed_RestoreAllHeads_00502FE0();
// @abi 0x00598190 eax(ecx)
word_t CPlayer_GetExecuting_00598190(CPlayer* self);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x00414C60 eax(ecx,s0)
void* Vec3ScaleAssign_00414C60(void* self, float scale);
// @abi 0x004F7C50 void(ecx,s0)
void CPed_CreateSeveredHead_004F7C50(CPed* self, const Vec4* velocity);
// @abi 0x00522DE0 eax(ecx,s0)
int32_t CPedHead_PlayFaceAnim2_00522DE0(CPedHead* self, word_t unused);
// @abi 0x00509520 eax(s0,s1,s2)
const int32_t* FindInt_00509520(const int32_t* first, const int32_t* last, const int32_t* value);
// @abi 0x00503050 void(ecx,s0,s1,s2)
void CPed_ExplodeHead_00503050(CPed* self, const Vec4* direction, int32_t headNumber, word_t fxArg);
// @abi 0x005FDB10 eax(ecx,s0)
int32_t String_t_Compare_005FDB10(String_t* self, const char* other);
// @abi 0x00496070 eax(ecx)
int32_t CCombat_t_HasGun_00496070(CCombat_t* self);
// @abi 0x00526B20 eax(ecx)
int32_t CCollectable_IsShotgun_00526B20(CCollectable* self);
// Does nothing here; called on the pad manager, so probably the rumble of the console versions.
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);
// @abi 0x00528E80 eax(ecx,s0)
int32_t CWeaponCollectable_StartAttack_00528E80(CWeaponCollectable* self, int32_t mode);
// @abi 0x004C5400 eax(s0,s1,s2)
word_t cDMAudio_PlayOneShot_004C5400(word_t entityId, word_t sound, float volume);
// @abi 0x00527DA0 eax(ecx,s0)
word_t CWeaponCollectable_HasStageClumpBone_00527DA0(CWeaponCollectable* self, word_t stage);
// @abi 0x004F8AE0 void(ecx)
void CPed_DropAllInventory_004F8AE0(CPed* self);
// @abi 0x0050C630 eax(ecx,s0,s1)
int32_t CPed_AddCollectable_0050C630(CPed* self, int32_t type, int32_t createIfMissing);
// @abi 0x00527DF0 void(ecx,s0)
void CWeaponCollectable_SwapInStageClump_00527DF0(CWeaponCollectable* self, int32_t stage);
// @abi 0x00528B90 eax(ecx,s0,s1)
CAnimBlendAssociation* CCollectable_PlayAnim_00528B90(CCollectable* self, CAnimBlendHierarchy_t* hierarchy,
                                                      int32_t play);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
// @abi 0x00526CA0 void(ecx)
void CCollectable_UpdateAnimation_00526CA0(CCollectable* self);
// @abi 0x004F7B80 void(ecx,s0,s1:b)
void CPed_SetHead_004F7B80(CPed* self, const char* name, bool deleteOldHead);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FE050 eax(ecx,s0)
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
// @abi 0x00410435 eax(s0)
CTypeData* FindTypeData_00410435(const char* name);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x00511F40 void(ecx)
void CPed_UpdateBodyUse_00511F40(CPed* self);
// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
// Ends the execution, the pick-up or the drop when its animation is over.
void OnPlayerUseAnimEnd_005B4F30(CAnimBlendAssociation* anim, CPlayer* player);
// @abi 0x00599840 eax(ecx)
int32_t CPlayer_GetExecutionLevel_00599840(CPlayer* self);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x004FE010 void(ecx,s0)
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t endBlends);
// @abi 0x004E20E0 void(ecx)
void CEntity_UpdateAnimation_004E20E0(CEntity* self);
// @abi 0x004F84F0 void(ecx,s0)
void CPed_SetPedState_004F84F0(CPed* self, word_t state);
// @abi 0x004FF370 void(ecx,s0)
void CPed_StartSeparateCollisionMatrix_004FF370(CPed* self, int32_t hold);
// @abi 0x007CDD10 void(ecx,s0)
void CPedBodyAnim_t_SetStateDeadcarryPickup_007CDD10(CPedBodyAnim_t* self, int32_t turned);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested);
// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float angle);
// @abi 0x0043E9D0 eax(s0,s1)
Vec4* Vec3Negate_0043E9D0(Vec4* result, const Vec4* v);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00414C40 eax(ecx,s0)
void* Vec3AddAssign_00414C40(Vec4* self, const Vec4* other);
// @abi 0x00506F50 void(ecx,s0,s1,s2,s3,s4)
void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow,
                                 int32_t skipFitTest, int32_t freeze);
// @abi 0x0048BFC0 void(ecx,s0,s1)
void CPedBodyAnim_t_SetAnimForState_0048BFC0(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x004E7940 eax(ecx,s0)
StreamedLevelSector* CEntity_LeaveSector_004E7940(CEntity* self, int32_t removeFromGrid);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CEntity* source, int32_t tag,
                                              int32_t updatePlayerVolume);
// @abi 0x00414B46 void(ecx,s0)
void CPlayer_PutDownBody_00414B46(CPlayer* self, int32_t atPlayer);
// @abi 0x004F8FD0 void(ecx,s0,s1)
void CPed_SyncAnimTimeWithPed_004F8FD0(CPed* self, CPed* other, float offset);
// @abi 0x004F8A80 eax(ecx)
int32_t CPed_IsHoldingRealItem_004F8A80(CPed* self);
// @abi 0x00533880 eax(ecx,s0)
int32_t CUseable_TryAbortUse_00533880(CUseable* self, int32_t force);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x005A6200 void(ecx,s0)
void CPlayer_FreeHands_005A6200(CPlayer* self, int32_t putAwayItem);

// Updates an execution lasts with the victim's other head before the original comes back; -1 swaps at once, 0 never.
// Nothing in the game writes it.
extern int32_t g_HeadSwapUpdates_0078959C;
// Item types (0x28 to 0x32, the guns) that blow a head off without an extra effect.
extern const int32_t g_HeadBlastGuns_006D183C[NUM_HEAD_BLAST_GUNS];
extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_CarryOffset_006D0C64;        // where a body is picked up, in the player's space
extern const Vec4 g_CarryOffsetTurned_006D0C74;  // the same for the animations that turn by 180 degrees
extern uint8_t g_AiSoundManager_006E4B28[];
}

static inline CHunter* Victim(const CPlayer* self)
{
    return (CHunter*)self->executionTarget;
}

static inline CPed* CarriedPed(const CPlayer* self)
{
    return (CPed*)self->carriedEntity;
}

static inline Matrix* LocalMatrix(const CEntity* entity)
{
    return &((Clump_t*)entity->clump)->rootFrame->local;
}

// Rows of a matrix: 0 right, 1 up, 2 forward, 3 position.
static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

// The body animation that is playing: the current one, else the first being blended, else the previous one.
static CAnimBlendAssociation* PlayingBodyAnim(const CPedBodyAnim_t* bodyAnim)
{
    if (bodyAnim->m_pCurAnim != nullptr) {
        return (CAnimBlendAssociation*)bodyAnim->m_pCurAnim;
    }
    for (void* anim : bodyAnim->m_pBlendAnims) {
        if (anim != nullptr) {
            return (CAnimBlendAssociation*)anim;
        }
    }
    return (CAnimBlendAssociation*)bodyAnim->m_pPrevAnim;
}

static inline bool HeadIsThere(const CPedHead* head)
{
    return head != nullptr && head->hidden == 0 && AT(int32_t, head, 0x1C0) == 0;
}

static inline void SwapHeads(CPed* victim)
{
    CPed_SwapToAlternateHead_004F9B20(victim);
    CPed_SwapAllHeads_0041ED96();
}

// Puts the head on that belongs to this stage: the victim's own head name with the weapon's text added.
static void SetExecutedHead(CPlayer* self, const String_t* suffix)
{
    String_t name;
    String_t_String_t_005FDA60(&name);
    CPed* victim = Victim(self);
    const CPedTypeData* victimType = (CPedTypeData*)victim->typeData;
    if ((uint32_t)victimType->headSelection <= 1) {
        CStrId_t_SetString_005FDD60(&name, victimType->headLen != 0 ? victimType->head : nullptr);
    } else {
        String_t_AssignString_005FDD40(&name, (const String_t*)&victim->head->name);
    }
    String_t_AppendString_005FE050(&name, suffix);
    if (FindTypeData_00410435(name.text) != nullptr) {
        CPed_SetHead_004F7B80(Victim(self), name.text, true);
    }
    String_t_Dtor_005FDB40(&name);
}

// Cuts off, blows up, swaps or changes the face of the victim's head once the animation reaches the set times.
static void UpdateVictimHead(CPlayer* self, const CWeaponCollectableTypeData* weaponType, int32_t itemType,
                             int32_t variant, float time, int32_t swapUpdates)
{
    float severTime;
    float explodeTime;
    float faceTime;
    int32_t explodeType;  // the type data hold a float; its bits are passed on as an integer
    bool haveTimes = true;

    if (CPlayer_GetExecuting_00598190(self) == 0) {
        severTime = weaponType->executeHeadSeverTime[variant];
        explodeType = AT(int32_t, &weaponType->executeHeadExplodeType[variant], 0);
        explodeTime = weaponType->executeHeadExplodeTime[variant];
        faceTime = weaponType->executeFaceExpressionTime[variant];
    } else if (Victim(self) != nullptr && Victim(self)->envExecution != nullptr &&
               Victim(self)->envExecution->objectEntity != nullptr) {
        const CTypeData* objectType = (CTypeData*)((CEntity*)Victim(self)->envExecution->objectEntity)->typeData;
        severTime = objectType->envExecuteHeadSeverTime;
        explodeType = AT(int32_t, &objectType->envExecuteHeadExplodeType, 0);
        explodeTime = objectType->envExecuteHeadExplodeTime;
        faceTime = objectType->envExecuteFaceExpressionTime;
    } else {
        haveTimes = false;
    }

    if (haveTimes) {
        // 102C: the player's execution was finished early
        if (severTime > 0.0f && time >= severTime && AT(uint8_t, self, 0x102C) == 0) {
            const Matrix* neck = GetSyncedMatrix_0044FB40(CPed_GetBoneNode_004F7E00(Victim(self), BONE_NECK));
            Vec4 velocity = *(const Vec4*)neck->m[0];
            Vec3Normalise_0041A840(&velocity);
            Vec3ScaleAssign_00414C60(&velocity, 3.0f);
            CPed_CreateSeveredHead_004F7C50(Victim(self), &velocity);
        }

        if (faceTime > 0.0f && time >= faceTime && AT(uint8_t, self, 0x102C) == 0) {
            CPedHead* head = Victim(self)->head;
            if (HeadIsThere(head)) {
                CPedHead_PlayFaceAnim2_00522DE0(head, 0);
            }
        }

        if (explodeTime > 0.0f && time >= explodeTime && AT(uint8_t, self, 0x102C) == 0) {
            Matrix* hand = GetSyncedMatrix_0044FB40(CPed_GetBoneNode_004F7E00(self, BONE_HAND));
            Vec4 position = *Row(hand, 3);
            const int32_t* gunsEnd = g_HeadBlastGuns_006D183C + NUM_HEAD_BLAST_GUNS;
            if (FindInt_00509520(g_HeadBlastGuns_006D183C, gunsEnd, &itemType) != gunsEnd) {
                CPed_ExplodeHead_00503050(Victim(self), &position, explodeType, 0);
                return;
            }
            word_t effect = 1;
            if (CPlayer_GetExecuting_00598190(self) != 0 && Victim(self) != nullptr &&
                Victim(self)->envExecution != nullptr &&
                String_t_Compare_005FDB10((String_t*)&Victim(self)->envExecution->executionObject,
                                          "nitrogen_tank_open") == 0) {
                effect = 2;
            }
            CPed_ExplodeHead_00503050(Victim(self), &position, explodeType, effect);
            return;
        }
    }

    if (swapUpdates != 0 && swapUpdates != ALWAYS_SWAP_HEADS && !Victim(self)->headSwapped && 0.5f < time) {
        SwapHeads(Victim(self));
        AT(int32_t, Victim(self), 0x69C) = 1;  // updates since the swap
    }
}

// Fires the gun at the times set for this stage of the execution.
static void UpdateExecutionShots(CPlayer* self, const CWeaponCollectableTypeData* weaponType, int32_t variant,
                                 float time)
{
    int32_t shot = AT(int32_t, self, 0x1020);  // shots so far
    if (shot >= NUM_SHOTS || (&AT(uint8_t, self, 0x1017))[shot] != 0) {
        return;
    }
    float shotTime = weaponType->executeShot[variant * NUM_SHOTS + shot];
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self) == nullptr) {
        return;
    }
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (CCombat_t_HasGun_00496070((CCombat_t*)self->m_pAim) == 0 || shotTime == FLT_MAX || !(time > shotTime)) {
        return;
    }

    if (AT(int32_t, self, 0x1180) == 0) {
        aAI_EntityInterface_NullStub_ret4_004670B0(CCollectable_IsShotgun_00526B20(item) != 0 ? 3 : 2);
    }
    CWeaponCollectable_StartAttack_00528E80((CWeaponCollectable*)item, 1);
    if (AT(int32_t, self, 0x1180) == 0) {
        cDMAudio_PlayOneShot_004C5400(item->soundEntityId, 0xB, 1.0f);
    }
    (&AT(uint8_t, self, 0x1017))[AT(int32_t, self, 0x1020)] = 1;
    AT(int32_t, self, 0x1020) += 1;
}

// Runs every update of an execution: compares the time of the player's animation with the times in the type data of the
// weapon (or of the object, in an environment execution) and does what is due: heads, shots, the weapon that stays in
// the victim, throwing the weapon away.
// @fn 0x005B47D0 void(ecx)
extern "C" void CPlayer_UpdateExecutionBlood_005B47D0(CPlayer* self)
{
    float time = PlayingBodyAnim(self->m_pBodyAnim)->currentTime;

    bool mayLeaveWeapon = true;
    if (self->m_pBodyAnim->currentState == BT_USE && self->m_pBodyAnim->animIds[BT_USE] == ANIM_EXECUTE_773 &&
        AT(void*, Victim(self), 0x32C) == nullptr) {  // the victim's executor
        mayLeaveWeapon = false;
    }

    const CWeaponCollectableTypeData* weaponType =
        (CWeaponCollectableTypeData*)CCharacter_GetCurrentInventoryItem_00421A6F(self)->typeData;
    const CPedHead* head = Victim(self)->head;
    int32_t itemType = CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self));
    int32_t swapUpdates = g_HeadSwapUpdates_0078959C;
    int32_t variant = self->m_pBodyAnim->m_executeVariant;
    int32_t updatesSinceSwap = AT(int32_t, Victim(self), 0x69C);

    if (swapUpdates == ALWAYS_SWAP_HEADS && !Victim(self)->headSwapped) {
        SwapHeads(Victim(self));
    }

    if (updatesSinceSwap != 0) {
        if (updatesSinceSwap > swapUpdates) {
            CPed_RestoreOriginalHead_004F7B20(Victim(self));
            CPed_RestoreAllHeads_00502FE0();
        } else {
            AT(int32_t, Victim(self), 0x69C) = updatesSinceSwap + 1;
        }
    } else if (HeadIsThere(head)) {
        UpdateVictimHead(self, weaponType, itemType, variant, time, swapUpdates);
    }

    UpdateExecutionShots(self, weaponType, variant, time);

    if (AT(int32_t, self, 0x1180) == 0) {
        // Up to five moments per stage, each 0.15 s long
        const float* rumbleTimes = &AT(const float, weaponType, 0x4FC) + variant * NUM_RUMBLES;
        for (int i = 0; i < NUM_RUMBLES; i++) {
            float start = rumbleTimes[i];
            if (start < time && (double)start + (double)0.15f > time) {
                aAI_EntityInterface_NullStub_ret4_004670B0(1);
                break;
            }
        }
    }

    // The victim gets the weapon, as the model that shows it stuck in him
    if (mayLeaveWeapon && weaponType->executeHunterWeaponDropTime[variant] <= time) {
        bool hasStageModel = CWeaponCollectable_HasStageClumpBone_00527DA0(
                                 (CWeaponCollectable*)CCharacter_GetCurrentInventoryItem_00421A6F(self), variant) != 0;
        if ((self->playerFlags & PLAYER_USE_EVENT_DONE) == 0) {
            CPed_DropAllInventory_004F8AE0(Victim(self));
            if (hasStageModel) {
                int32_t type = CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self));
                CPed_AddCollectable_0050C630(Victim(self), type, 1);
                CWeaponCollectable* stuck =
                    (CWeaponCollectable*)CCharacter_GetCurrentInventoryItem_00421A6F(Victim(self));
                CWeaponCollectable_SwapInStageClump_00527DF0(stuck, variant);
                CCollectable_PlayAnim_00528B90(stuck, (CAnimBlendHierarchy_t*)stuck->stageAnims[variant], 1);
            }
            self->playerFlags |= PLAYER_USE_EVENT_DONE;
        }
        if (hasStageModel) {
            CCollectable* stuck = CCharacter_GetCurrentInventoryItem_00421A6F(Victim(self));
            if (stuck != nullptr && AT(void*, stuck, 0x1EC) != nullptr) {  // CCollectable::animAssociation
                CAnimBlendAssociation_SetCurrentTime_004AAA10(AT(CAnimBlendAssociation*, stuck, 0x1EC), time);
                CAnimBlendAssociation_SetSpeed_004AABA0(AT(CAnimBlendAssociation*, stuck, 0x1EC), 0.0f, 0);
                CCollectable_UpdateAnimation_00526CA0(stuck);
            }
        }
    } else {
        self->playerFlags &= ~PLAYER_USE_EVENT_DONE;
    }

    // The player's weapon is used up
    float destroyTime = weaponType->executePlayerWeaponDestroyTime[variant];
    if (0.0f < destroyTime && destroyTime <= time) {
        if (CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self)) == CT_PLASTIC_BAG) {
            CPed_SetHead_004F7B80(Victim(self), "Bag_Head", true);
        }
        CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
        CallThis<void>(VFUNC(self, 0x80), self, item, (int32_t)1);  // DropItem
    }

    float headSwapTime = weaponType->executeHeadSwapTime[variant];
    if (0.0f < headSwapTime && headSwapTime <= time) {
        const String_t* suffix = &AT(const String_t, weaponType->executeHeadSwapModel, 0) + variant;
        if (suffix->length != 0) {
            SetExecutedHead(self, suffix);
        }
    }
}

// Moves the body to the player's place plus the carry offset, turned as the player is, in 0.4 s.
static void BlendBodyToPlayer(CPlayer* self, CPed* body, Matrix* target, const Vec4* offset)
{
    Vec3_RotateBy_00580390(Row(target, 3), offset, target);
    Vec3AddAssign_00414C40(Row(target, 3), Row(LocalMatrix(self), 3));
    CPed_BlendToMatrix_00506F50(body, target, 0.4f, 0, 0, 1);
}

// Starts carrying a dead ped: both peds go to their carry animations and the body is moved into place.
static void PickUpPed(CPlayer* self, CPed* body, int32_t animId, bool turned)
{
    body->carryPartner = self;
    CPedBodyAnim_t_SetStateDeadcarryPickup_007CDD10(body->m_pBodyAnim, turned);
    CPedBodyAnim_t_ChangeState_0048E970(body->m_pBodyAnim, 0);
    CPedBodyAnim_t_Update_00410BA9(body->m_pBodyAnim);
    CEntityAnim_Update_004033CC(body->entityAnim, body);
    CPed_SetPedFlag_004F95C0(body, PED_FLAG_4000000, 0);

    if (animId != BAT_USE_DEADBODY_PICKUP_FWD) {
        Vec4 offset = turned ? g_CarryOffsetTurned_006D0C74 : g_CarryOffset_006D0C64;
        Matrix target;
        Matrix_t_operatorAssign_004ADEE0(&target, LocalMatrix(self));
        if (body->m_pBodyAnim->m_liesForwards == turned) {
            Matrix_Rotate_0057F6A0(&target, &g_AxisY_006B3228, 180.0f);
        }
        if (!body->m_pBodyAnim->m_liesForwards) {
            Vec4 negated;
            offset = *Vec3Negate_0043E9D0(&negated, &offset);
        }
        BlendBodyToPlayer(self, body, &target, &offset);
    }

    CPed_SetPedState_004F84F0(self, PEDSTATE_CARRY_BODY);
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0, 8);
}

// Starts carrying an object (a gas can).
static void PickUpObject(CPlayer* self, CEntity* object)
{
    CEntity_LeaveSector_004E7940(object, 1);
    ((CEntity*)self->carriedEntity)->flags |= ENTITY_FLAG_4;
    self->playerFlags |= PLAYER_CARRYING_BODY;
    CPed_SetPedState_004F84F0(self, PEDSTATE_CARRY_OBJECT);
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0, 9);
    cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 0x1B, self, 1, 1);
}

// When the pick-up or drop takes hold in the animation. False for an animation without such a moment.
static bool GetCarryEventTime(CPlayer* self, const CAnimBlendAssociation* anim, int32_t animId, float* eventTime,
                              bool* pickingUp, bool* turned)
{
    switch (animId) {
    case ANIM_USE_6A3:
        CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)CarriedPed(self)->currentAnim,
                                                      anim->currentTime);
        CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)CarriedPed(self)->currentAnim, 0.0f, 0);
        CEntity_UpdateAnimation_004E20E0(CarriedPed(self));
        CPed_SetPedState_004F84F0(self, 0);
        *pickingUp = true;
        *eventTime = 0.5f;
        return true;
    case BAT_USE_DEADBODY_PICKUP_FWD:
        *pickingUp = true;
        *eventTime = 0.5f;
        return true;
    case BAT_USE_DEADBODY_PICKUP_BKW:
        *pickingUp = true;
        *eventTime = 0.6f;
        return true;
    case BAT_USE_DEADBODY_PICKUP_180_FWD:
    case BAT_USE_DEADBODY_PICKUP_180_BKW:
        *pickingUp = true;
        *turned = true;
        *eventTime = 0.8f;
        return true;
    case BAT_USE_DEADBODY_PICKUP_GAS:
        *pickingUp = true;
        *eventTime = 1.167f;
        return true;
    case BAT_USE_DEADBODY_DROP:
        if (1.1f < anim->currentTime) {
            CPed_StartSeparateCollisionMatrix_004FF370(self, 0);
        }
        *eventTime = ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
        return 0.0f < *eventTime;
    case BAT_USE_DEADBODY_DROP_GAS:
        *eventTime = 0.133f;
        return true;
    case BAT_USE_DEADBODY_DROP_GAS_QUICK:
        *eventTime = 0.1667f;
        return true;
    default:  // BAT_USE_DEADBODY_DROP_QUICK too
        return false;
    }
}

// Picks up or puts down what the player carries when the animation gets to that point. Returns whether this is one of
// the pick-up animations.
static bool UpdateCarrying(CPlayer* self, const CAnimBlendAssociation* anim, int32_t animId)
{
    bool pickingUp = false;
    bool turned = false;
    float eventTime = 0.0f;
    if (!GetCarryEventTime(self, anim, animId, &eventTime, &pickingUp, &turned) ||
        !(eventTime <= anim->currentTime)) {
        self->playerFlags &= ~PLAYER_USE_EVENT_DONE;
        return pickingUp;
    }

    if ((self->playerFlags & PLAYER_USE_EVENT_DONE) == 0) {
        if (!pickingUp) {
            CPlayer_PutDownBody_00414B46(self, 0);
        } else {
            CPed* carried = CarriedPed(self);
            if ((carried->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS) {
                PickUpPed(self, carried, animId, turned);
            } else if (((Clump_t*)carried->clump)->world != nullptr) {
                PickUpObject(self, carried);
            }
        }
        self->playerFlags |= PLAYER_USE_EVENT_DONE;
    } else if (animId == BAT_USE_DEADBODY_PICKUP_FWD) {
        // This animation moves the body only 1.867 s after the pick-up
        if ((double)eventTime + (double)1.867f <= anim->currentTime) {
            if ((self->playerFlags & PLAYER_BODY_REALIGNED) == 0) {
                CPed* body = CarriedPed(self);
                Matrix target;
                Matrix_t_operatorAssign_004ADEE0(&target, LocalMatrix(self));
                BlendBodyToPlayer(self, body, &target, &g_CarryOffset_006D0C64);
                self->playerFlags |= PLAYER_BODY_REALIGNED;
            }
        } else {
            self->playerFlags &= ~PLAYER_BODY_REALIGNED;
        }
    }

    if (self->pedState == PEDSTATE_CARRY_BODY && self->carriedEntity != nullptr) {
        CPed_SyncAnimTimeWithPed_004F8FD0(self, CarriedPed(self), -eventTime);
    }
    return pickingUp;
}

// The player's update of the body state BT_USE: executions, and picking up and dropping bodies and gas cans.
// @fn 0x005B50F0 void(ecx)
extern "C" void CPlayer_ProcessExecutionState_005B50F0(CPlayer* self)
{
    CPed_UpdateBodyUse_00511F40(self);
    CAnimBlendAssociation* anim = PlayingBodyAnim(self->m_pBodyAnim);
    CAnimBlendAssociation_SetFinishCallback_004AADD0(anim, (word_t)&OnPlayerUseAnimEnd_005B4F30, (word_t)self);
    int32_t animId = self->m_pBodyAnim->animIds[BT_USE];

    // Some hunters survive a first level execution (?) (CHunterTypeData::executionsFail)
    bool executionFails = false;
    if (Victim(self) != nullptr && AT(uint8_t, Victim(self)->typeData, 0x1418) != 0 &&
        CPlayer_GetExecutionLevel_00599840(self) < 2) {
        executionFails = true;
    }

    if (CPlayer_IsExecuting_005981B0(self) != 0 && !executionFails) {
        CPlayer_UpdateExecutionBlood_005B47D0(self);
    } else if (self->carriedEntity != nullptr) {
        if (UpdateCarrying(self, anim, animId)) {
            if (CPed_IsHoldingRealItem_004F8A80(self) == 0) {
                CAnimBlendAssociation_SetSpeed_004AABA0(CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim),
                                                        1.0f, 0);
                if (self->carriedEntity != nullptr &&
                    (((CTypeData*)CarriedPed(self)->typeData)->flags & TYPE_FLAG_400000) != 0) {
                    return;
                }
            } else if (animId >= BAT_USE_DEADBODY_PICKUP_FWD && animId <= BAT_USE_DEADBODY_PICKUP_GAS) {
                // Hold the animation until the hands are empty
                CAnimBlendAssociation_SetSpeed_004AABA0(CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim),
                                                        0.0f, 0);
                CPlayer_FreeHands_005A6200(self, 1);
                AT(float, self, 0x1230) = 0.0f;
                CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch
                return;
            }
            CPed_StopTorsoAction_004FE010(self, 0);
            return;
        }
    } else if (self->useable != nullptr) {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
        int32_t requestedState = self->m_pBodyAnim->requestedState;
        if ((requestedState == 6 || requestedState == 7) &&
            CUseable_TryAbortUse_00533880((CUseable*)self->useable, 0) != 0) {
            self->executionState = 0;
        }
    }

    int32_t useAnim = self->m_pBodyAnim->animIds[BT_USE];
    bool executing = self->m_pBodyAnim->currentState == BT_USE && useAnim >= ANIM_EXECUTE_FIRST &&
                     useAnim < BAT_USE_DEADBODY_PICKUP_FWD;
    bool dropping = animId == BAT_USE_DEADBODY_DROP || animId == BAT_USE_DEADBODY_DROP_QUICK;
    CPed_StopTorsoAction_004FE010(self, executing || dropping ? 1 : 0);
}
