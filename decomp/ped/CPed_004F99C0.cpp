// CPed: entries of the body and torso state tables, head and hit zone queries, inventory
// overrides, head swapping during executions, and a few body state updates.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAnimBlendSequence_t.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HitZone_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/String_t.h"

struct HitZoneBone {
    int32_t boneId;
    float radius;
};

extern "C" {
extern HitZoneBone g_HitZoneBones_006992D0[10];
extern LinkedListNode_t* g_PedList_00758838;
extern LinkedListNode_t* g_PedListCursor_00758840;  // next node of the walk in progress
extern bool g_HeadsSwapped_00758688;
extern CPlayer* g_Player_00789490;
extern int32_t g_0075868C;  // set while 004FC840 holds a ped on its ledge shape
extern int32_t g_GameState_006D3834;
extern float g_MarkerFadeInTime_00758700;
extern float g_MarkerFadeOutTime_00758704;

// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(Vec4* out, const Vec4* in);
// @abi 0x005FDE20 eax(ecx,s0)
String_t* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x004F7B80 void(ecx,s0,s1:b)
void CPed_SetHead_004F7B80(CPed* self, const char* name, bool a2);
// @abi 0x004F7B20 void(ecx)
void CPed_RestoreOriginalHead_004F7B20(CPed* self);
// @abi 0x004F8FA0 eax(ecx)
int32_t CPed_CanBeTranqed_004F8FA0(CPed* self);
// @abi 0x004F9130 void(ecx,s0)
void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape);
// @abi 0x004D0EF0 void(ecx)
void CColData_IgnoreNonPedEntities_004D0EF0(CColData* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x004F6730 void(ecx,s0,s1)
void CCharacter_RemoveInventoryItem_004F6730(CCharacter* self, CCollectable* item, int32_t drop);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x004FAD30 void(ecx)
void CPed_UpdateCombatStanceTimer_004FAD30(CPed* self);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x004F8AA0 eax(ecx)
int32_t CPed_IsHoldingItemType6_004F8AA0(CPed* self);
// @abi 0x004F8AC0 al(ecx)
bool CPed_IsHoldingResponder_004F8AC0(CPed* self);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x007D15F0 void(ecx)
void CAnimBlendHierarchy_t_AddRef_007D15F0(CAnimBlendHierarchy_t* self);
// @abi 0x004ACC90 eax(ecx,s0)
CAnimBlendSequence_t* CAnimBlendHierarchy_t_FindSequence_004ACC90(CAnimBlendHierarchy_t* self, int32_t boneId);
// @abi 0x004AD130 eax(ecx,s0)
const Vec4* CAnimBlendSequence_t_GetKeyFrame_004AD130(CAnimBlendSequence_t* self, int32_t frame);
// @abi 0x004ACAF0 void(ecx)
void CAnimBlendHierarchy_t_Release_004ACAF0(CAnimBlendHierarchy_t* self);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D6410 eax(ecx,s0,s1,s2)
int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance);
// @abi 0x004FE010 void(ecx,s0)
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t a1);
// @abi 0x0048BFC0 void(ecx,s0,s1)
void CPedBodyAnim_t_SetAnimForState_0048BFC0(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048CE50 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallLaunch_0048CE50(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t a1);
// @abi 0x0048BEC0 eax(ecx)
int32_t CPedBodyAnim_t_IsExecuteDeath_0048BEC0(CPedBodyAnim_t* self);
// @abi 0x007CD810 void(ecx,s0)
void CPedBodyAnim_t_RemoveAnimsUsing_007CD810(CPedBodyAnim_t* self, CAnimBlendHierarchy_t* hierarchy);
// @abi 0x007CDDF0 void(ecx)
void CPedBodyAnim_t_SetStateCombatStanceTransition_007CDDF0(CPedBodyAnim_t* self);
// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x004F8F50 void(ecx)
void CPed_ClearTranqEffect_004F8F50(CPed* self);
// @abi 0x00510DF0 void(s0,s1)
void OnDieEnd_00510DF0(CAnimBlendAssociation* anim, CPed* ped);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t a1);
// @abi 0x004FE130 void(ecx)
void CPed_UpdateTorsoState_004FE130(CPed* self);
// @abi 0x00435591 void(ecx,s0)
void CPed_DrawTargetMarker_00435591(CPed* self, float fraction);
// @abi 0x004FF260 void(ecx,s0)
void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t a1);
// @abi 0x004FF6D0 void(ecx)
void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);
// @abi 0x004F6310 void(ecx,s0)
void Sub_004F6310(CCharacter* self, const Matrix* matrix);
// @abi 0x005C3BE0 eax(s0)
StreamedLevelSector* GetWorldSectorData_005C3BE0(int32_t sectorId);
// @abi 0x004E2260 void(ecx,s0)
void CEntity_SetSector_004E2260(CEntity* self, StreamedLevelSector* sector);
// @abi 0x004E8620 void(ecx,s0,s1)
void CEntity_SetPosition_004E8620(CEntity* self, const Vec4* position, int32_t resetPhysics);
// @abi 0x004D30A0 void(ecx,s0)
void CColData_ResetToMatrix_004D30A0(CColData* self, const Matrix* matrix);
// @abi 0x004E8280 void(ecx)
void CEntity_UpdateSectorAndGrid_004E8280(CEntity* self);
// @abi 0x004F63B0 eax(ecx,s0,s1)
int32_t CCharacter_SelectInventorySlot_004F63B0(CCharacter* self, int32_t slot, int32_t a2);
// @abi 0x004F8500 void(ecx)
void CPed_ResetPedState_004F8500(CPed* self);
// @abi 0x00506BE0 eax(ecx,s0,s1)
int32_t CPed_SwitchToInventorySlot_00506BE0(CPed* self, int32_t slot, int32_t a2);
// @abi 0x00502B50 void(ecx)
void CPed_Dtor_00502B50(CPed* self);
void Mem_Free_00580EF0(void* memory);
// @abi 0x00572780 eax(ecx,s0)
int32_t CInventory_FindSlotByWeaponClass_00572780(CInventory* self, int32_t weaponClass);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t a2);
// @abi 0x00517760 void(s0)
void UpdateJumpLaunch_00517760(CPed* ped);
// @abi 0x00517FD0 void(s0)
void UpdateJumpGlide_00517FD0(CPed* ped);
}

static const uint32_t CLASS_PLAYER = 0x20F;
static const uint32_t CLASS_WEAPON = 0x3001;
static const int32_t BONE_HEAD = 0x3E9;

static CCharacterPhysics* Physics(CPed* ped)
{
    return (CCharacterPhysics*)ped->physics;
}

// The next ped of the walk whose cursor is g_PedListCursor, null at the end.
static CPed* NextPed()
{
    LinkedListNode_t* node = g_PedListCursor_00758840;
    if (node == nullptr) {
        return nullptr;
    }
    CPed* ped = (CPed*)node->data;
    g_PedListCursor_00758840 = node->next;
    return ped;
}

// First the entries of the state tables near 65EFBC: each calls the ped's virtual update for
// one body or torso state.

// @fn 0x004F99C0 void(ecx)
extern "C" void CallTorsoFire_004F99C0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x170), self);
}

// @fn 0x004F99D0 void(ecx)
extern "C" void CallBodyFallLaunch_004F99D0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xF4), self);
}

// @fn 0x004F99E0 void(ecx)
extern "C" void CallTorsoWallTap_004F99E0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x180), self);
}

// @fn 0x004F99F0 void(ecx)
extern "C" void CallBodyFallDamage_004F99F0(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x104), self);
}

// @fn 0x004F9A00 void(ecx)
extern "C" void CallBodyTurn_004F9A00(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x88), self);
}

// @fn 0x004F9A10 void(ecx)
extern "C" void CallTorsoHolster_004F9A10(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x190), self);
}

// @fn 0x004F9A20 void(ecx)
extern "C" void CallBodyWallTransition_004F9A20(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x114), self);
}

// @fn 0x004F9A30 void(ecx)
extern "C" void CallBodyIdle_004F9A30(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x98), self);
}

// @fn 0x004F9A40 void(ecx)
extern "C" void CallTorsoBlock_004F9A40(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x1A0), self);
}

// @fn 0x004F9A50 void(ecx)
extern "C" void CallBodyWallFire_004F9A50(CPed* self)
{
    CallThis<void>(VFUNC(self, 0x124), self);
}

// @fn 0x004F9A60 void(ecx)
extern "C" void CallBodyPeek_004F9A60(CPed* self)
{
    CallThis<void>(VFUNC(self, 0xA8), self);
}

// World position of the head bone.
// @fn 0x004F9A80 eax(ecx)
extern "C" const Vec4* CPed_GetHeadBonePosition_004F9A80(CPed* self)
{
    Frame_t* head = CPed_GetBoneNode_004F7E00(self, BONE_HEAD);
    if (head->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(head);
    }
    return (const Vec4*)head->world.m[3];
}

// The way the head faces: the head bone's third axis, reversed. Returns out.
// @fn 0x004F9AB0 eax(ecx,s0)
extern "C" Vec4* CPed_GetHeadDirection_004F9AB0(CPed* self, Vec4* out)
{
    Frame_t* head = CPed_GetBoneNode_004F7E00(self, BONE_HEAD);
    if (head->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(head);
    }
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&direction, (const Vec4*)head->world.m[2]);
    *out = direction;
    return out;
}

// Puts on the alternate head of the ped's type, if it has one, and remembers the current one.
// @fn 0x004F9B20 void(ecx)
extern "C" void CPed_SwapToAlternateHead_004F9B20(CPed* self)
{
    String_t headName;
    String_t_String_t_005FDE20(&headName, &AT(String_t, self->typeData, 0x1AC));
    if (headName.text[0] != '\0') {
        self->savedHead = self->head;
        CPed_SetHead_004F7B80(self, headName.text, false);
        self->headSwapped = true;
    }
    String_t_Dtor_005FDB40(&headName);
}

// The hit zone attached to a bone, moved to where the bone is now; null for other bones.
// @fn 0x004F9C00 eax(ecx,s0)
extern "C" HitZone_t* CPed_GetHitZoneData_004F9C00(CPed* self, int32_t boneId)
{
    for (int zone = 0; zone < 10; zone++) {
        if (g_HitZoneBones_006992D0[zone].boneId != boneId) {
            continue;
        }

        Frame_t* bone;
        if (self->useLowDetail != 0) {
            bone = ((Frame_t**)self->lowDetailBoneNodes)[self->hitZones[zone]->lowDetailBoneIndex];
        } else {
            bone = ((Frame_t**)self->boneNodes)[self->hitZones[zone]->boneIndex];
        }
        if (bone->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(bone);
        }
        *(Vec4*)self->hitZones[zone]->position = *(const Vec4*)bone->world.m[3];
        return self->hitZones[zone];
    }
    return nullptr;
}

// @fn 0x00421A60 eax(ecx)
extern "C" int32_t CPed_IsImmuneToTranq_00421A60(CPed* self)
{
    if ((self->pedFlags & 0x2000) != 0) {
        return 1;
    }
    return CPed_CanBeTranqed_004F8FA0(self) == 0;
}

// Whether the ledge collision shape may be forced now: no matrix blend running, a ped of class
// xF, with collision data.
static bool CanForceLedgeShape(CPed* self)
{
    return self->matrixBlendActive == 0 && self->matrixBlend < 1e-5f && (self->classFlags & 0xF) == 0xF &&
           self->collisionObject != nullptr;
}

// Before the physics step: while ledgeShapeForced is set, keeps the ped on collision shape 5 (grab
// ledge) and colliding with peds only. Returns 1 if it did.
// @fn 0x004FC840 eax(ecx)
extern "C" int32_t CPed_PreProcessLedgeShape_004FC840(CPed* self)
{
    if (!CanForceLedgeShape(self)) {
        return 0;
    }
    if (self->ledgeShapeForced != 0) {
        CPed_SetCollisionShape_004F9130(self, 5);
        CColData_IgnoreNonPedEntities_004D0EF0((CColData*)self->collisionObject);
        g_0075868C = 1;
        return 1;
    }
    if (g_0075868C != 0) {
        g_0075868C = 0;
    }
    return 0;
}

// The same from CPed_Process, without the global.
// @fn 0x004FC8B0 eax(ecx)
extern "C" int32_t CPed_ProcessLedgeShape_004FC8B0(CPed* self)
{
    if (!CanForceLedgeShape(self) || self->ledgeShapeForced == 0) {
        return 0;
    }
    CPed_SetCollisionShape_004F9130(self, 5);
    CColData_IgnoreNonPedEntities_004D0EF0((CColData*)self->collisionObject);
    return 1;
}

// All but the player also have an item at F20 that points back at them: dropping clears that link,
// otherwise the removed item becomes the linked one.
// @fn 0x004FDF30 void(ecx,s0,s1)
extern "C" void CPed_RemoveInventoryItem_004FDF30(CPed* self, CCollectable* item, int32_t drop)
{
    if (self->classFlags != CLASS_PLAYER && CCollectable_GetType_00526960(item) != 0x10) {
        CCollectable* linked = (CCollectable*)self->objectF20;
        if (linked != nullptr && linked->responderPed == self) {
            linked->responderPed = nullptr;
        }
        if (drop != 0) {
            if (item->responderPed == self) {
                item->responderPed = nullptr;
            }
            self->objectF20 = nullptr;
        } else {
            self->objectF20 = item;
            item->responderPed = self;
        }
    }

    CCharacter_RemoveInventoryItem_004F6730(self, item, drop);
    if (item == CCharacter_GetCurrentInventoryItem_00421A6F(self)) {
        CPed_UpdateCombatStanceTimer_004FAD30(self);
        self->executionState = 0;
    }
}

// A weapon of class 0 or 1, or an item of type 6.
// @fn 0x004FDFC0 eax(ecx)
extern "C" int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self)
{
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item != nullptr && (item->classFlags & CLASS_WEAPON) == CLASS_WEAPON) {
        CWeapon* weapon = (CWeapon*)((CWeaponCollectable*)item)->primaryShot;
        if (CWeapon_GetClass_00603490(weapon) == 0 || CWeapon_GetClass_00603490(weapon) == 1) {
            return 1;
        }
    }
    return CPed_IsHoldingItemType6_004F8AA0(self);
}

// Speed built into a movement animation: how far bone 1000 has moved at the last key frame,
// over the length of the animation. 1 outside the playing state.
// @fn 0x004FEAB0 st0(ecx)
extern "C" float CPed_GetMoveSpeedFromAnim_004FEAB0(CPed* self)
{
    if (g_GameState_006D3834 != 1) {
        return 1.0f;
    }

    CAnimBlendHierarchy_t* anim = ((CAnimBlendHierarchy_t**)self->m_pBodyAnim->m_pAnims)[0x3D];
    CAnimBlendHierarchy_t_AddRef_007D15F0(anim);
    CAnimBlendSequence_t* sequence = CAnimBlendHierarchy_t_FindSequence_004ACC90(anim, 1000);
    int32_t numFrames = (sequence->info >> 14) & 0x7FFF;
    if (numFrames == 1) {
        numFrames = 2;
    }
    Vec4 distance = *CAnimBlendSequence_t_GetKeyFrame_004AD130(sequence, numFrames - 1);
    CAnimBlendHierarchy_t_Release_004ACAF0(anim);
    return Vec3_Length_0060DA40(&distance) / anim->totalTime;
}

// Hunters need a melee weapon to block; the player may also use a responder or a firearm.
// @fn 0x00500D50 eax(ecx)
extern "C" int32_t CPed_IsBlockingWithWeapon_00500D50(CPed* self)
{
    bool canBlock;
    if (self->classFlags == CLASS_PLAYER) {
        canBlock = CPed_IsHoldingMeleeWeapon_004FDFC0(self) != 0 || CPed_IsHoldingResponder_004F8AC0(self) ||
                   CPed_HasFirearm_004F89A0(self) != 0;
    } else {
        canBlock = CPed_IsHoldingMeleeWeapon_004FDFC0(self) != 0;
    }
    if (!canBlock) {
        return 0;
    }
    int32_t state = self->m_pTorsoAnim->m_state;
    return state == 0x15 || state == 0x16 || state == 0x17;
}

// Tests a vertical line from 1 above the ped's origin to 1 below it. The caller gets the hit in
// result; returns 1 if it is an entity with class bits 4000001.
// @fn 0x00500DB0 eax(ecx,s0)
extern "C" int32_t CPed_IsStandingOnEntity_00500DB0(CPed* self, ColResult_t* result)
{
    const Frame_t* frame = *(Frame_t**)self->clump;
    Vec4 start = *(const Vec4*)frame->local.m[3];
    Vec4 end = *(const Vec4*)frame->local.m[3];
    start.y += 1.0f;
    end.y -= 1.0f;

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    float distance = 3.4028235e38f;
    if (ColLine_t_FindClosestHit_004D6410(&line, 0xFBFFFFFE, result, &distance) == 0) {
        return 0;
    }
    return result->hitKind == 8 && (result->entity->classFlags & 0x4000001) == 0x4000001;
}

// Script command: knocks the ped down with its own set of fall animations and keeps it down, or
// lets it get up in a second and ends the tranquilliser effect. Field 314 is the time in seconds
// left on the ground: 0050D020 counts it down and then starts the get-up.
// @fn 0x00500E80 void(ecx,s0:b)
extern "C" void CPed_ScriptKnockDown_00500E80(CPed* self, bool on)
{
    if (!on) {
        AT(float, self, 0x314) = 1.0f;
        CPed_ClearTranqEffect_004F8F50(self);
        return;
    }
    AT(float, self, 0x314) = 1e10f;
    CPed_StopTorsoAction_004FE010(self, 1);
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0x27, 0x562);
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0x2A, 0x58B);
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0x2B, 0x5B1);
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, 0x2F, 0x695);
    CPedBodyAnim_t_SetStateFallLaunch_0048CE50(self->m_pBodyAnim, 0x820);
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
}

// Drops the body animations that use a hierarchy about to go away. An execution death is
// finished at once first.
// @fn 0x00501CC0 void(ecx,s0)
extern "C" void CPed_RemoveAnimsUsing_00501CC0(CPed* self, CAnimBlendHierarchy_t* hierarchy)
{
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsExecuteDeath_0048BEC0(bodyAnim) != 0) {
        OnDieEnd_00510DF0((CAnimBlendAssociation*)bodyAnim->m_pCurAnim, self);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
    }
    CPedBodyAnim_t_RemoveAnimsUsing_007CD810(self->m_pBodyAnim, hierarchy);
}

// Gives every active hunter in the world its alternate head.
// @fn 0x0041ED96 void()
extern "C" void CPed_SwapAllHeads_0041ED96()
{
    CPed* player = g_Player_00789490;
    g_HeadsSwapped_00758688 = true;
    g_PedListCursor_00758840 = g_PedList_00758838;
    for (CPed* ped = NextPed(); ped != nullptr; ped = NextPed()) {
        if (ped->headSwapped || ped == player) {
            continue;
        }
        if ((ped->flags & (0x800 | 4 | 2)) != 0 || ped->sectorId == -1) {
            continue;
        }
        if ((ped->pedFlags & (0x4000000 | 0x10)) != 0 || (ped->flags308 & 1) != 0) {
            continue;
        }
        CPed_SwapToAlternateHead_004F9B20(ped);
        ped->headSwappedByAll = true;
    }
}

// Undoes CPed_SwapAllHeads.
// @fn 0x00502FE0 void()
extern "C" void CPed_RestoreAllHeads_00502FE0()
{
    g_HeadsSwapped_00758688 = false;
    g_PedListCursor_00758840 = g_PedList_00758838;
    for (CPed* ped = NextPed(); ped != nullptr; ped = NextPed()) {
        if (ped->headSwappedByAll) {
            CPed_RestoreOriginalHead_004F7B20(ped);
            ped->headSwappedByAll = false;
        }
    }
}

// Leaves the wall fire state (body state 37) once its animation has played to the end.
// @fn 0x00506400 void(ecx)
extern "C" void CPed_FinishWallFire_00506400(CPed* self)
{
    if (self->m_pBodyAnim->currentState != 0x37) {
        return;
    }
    const CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->m_pBodyAnim->m_pCurAnim;
    if (!(((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime <= anim->currentTime)) {
        return;
    }

    CPed_SetPedFlag_004F95C0(self, 0x400, 0);
    CPed_SetCombatStanceTimer_00503280(self, 0);
    int32_t requested = self->m_pTorsoAnim->m_requestedState;
    if (requested == 3 || requested == 1) {
        CPed_UpdateTorsoState_004FE130(self);
    }
    if (self->classFlags == CLASS_PLAYER) {
        ((CPlayer*)self)->playerFlags &= ~0x4000000u;
    }
}

// @fn 0x00506A40 void(ecx,s0)
extern "C" void CPed_FadeInTargetMarker_00506A40(CPed* self, int32_t time)
{
    CPed_DrawTargetMarker_00435591(self, (float)((double)time / g_MarkerFadeInTime_00758700));
}

// @fn 0x00506A60 void(ecx,s0)
extern "C" void CPed_FadeOutTargetMarker_00506A60(CPed* self, int32_t time)
{
    CPed_DrawTargetMarker_00435591(self, (float)((double)time / g_MarkerFadeOutTime_00758704));
}

// Virtual, slot 16 (the derived classes' Spawn calls it). Runs the CCharacter version, which places
// the ped in the world at the matrix, then brings the body animation up to date and puts the head
// in the ped's sector if it has none yet.
// @fn 0x00506A80 void(ecx,s0)
extern "C" void CPed_Spawn_00506A80(CPed* self, const Matrix* matrix)
{
    CPed_EndMatrixBlend_004FF260(self, 1);
    CPed_EndSeparateCollisionMatrix_004FF6D0(self);
    Sub_004F6310(self, matrix);
    CPedBodyAnim_t_Update_00410BA9(self->m_pBodyAnim);

    CEntity* head = (CEntity*)self->head;
    if (head != nullptr && self->sectorId >= 0 && head->sectorId < 0) {
        StreamedLevelSector* sector = GetWorldSectorData_005C3BE0(self->sectorId);
        CEntity_SetSector_004E2260((CEntity*)self->head, sector);
    }
}

// Moves the ped, ending any matrix blend and separate collision matrix first.
// @fn 0x00506AE0 void(ecx,s0,s1)
extern "C" void CPed_SetPosition_00506AE0(CPed* self, const Vec4* position, int32_t resetPhysics)
{
    CPed_EndSeparateCollisionMatrix_004FF6D0(self);
    CPed_EndMatrixBlend_004FF260(self, 1);
    CEntity_SetPosition_004E8620(self, position, resetPhysics);

    CColData* colData = (CColData*)self->collisionObject;
    if (colData != nullptr && colData->matrix == self->collisionMatrix) {
        CColData_ResetToMatrix_004D30A0(colData, self->collisionMatrix);
        CEntity_UpdateSectorAndGrid_004E8280(self);
    }

    CCharacterPhysics* physics = Physics(self);
    physics->stepHeight = 0.0f;
    physics->targetHeight = physics->entityMatrix->m[3][1];
}

// Returns 0 if the slot did not change. Leaves ped state 8 (firearm) or 9 (melee) when the new
// item does not suit it, and body state 1F when it is not a throwable.
// @fn 0x00506B40 eax(ecx,s0,s1)
extern "C" int32_t CPed_SelectInventorySlot_00506B40(CPed* self, int32_t slot, int32_t setWanted)
{
    if (CCharacter_SelectInventorySlot_004F63B0(self, slot, 1) == 0) {
        return 0;
    }
    if (setWanted != 0) {
        self->wantedSlot = slot;
    }
    if ((self->pedState == 8 && CPed_HasFirearm_004F89A0(self) == 0) ||
        (self->pedState == 9 && CPed_IsHoldingMeleeWeapon_004FDFC0(self) == 0)) {
        CPed_ResetPedState_004F8500(self);
    }
    if (self->m_pBodyAnim->currentState == 0x1F && CPed_IsHoldingThrowable_004F8A20(self) == 0) {
        CPedBodyAnim_t_SetStateCombatStanceTransition_007CDDF0(self->m_pBodyAnim);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 0);
    }
    return 1;
}

// Enables the torso again and switches to the wanted slot, unless the ped is tranquillised.
// @fn 0x00506DE0 void(ecx)
extern "C" void CPed_FinishWeaponSwitch_00506DE0(CPed* self)
{
    CPedTorsoAnim_t* torsoAnim = self->m_pTorsoAnim;
    if (torsoAnim->disabled == 0 || self->tranqHits != 0) {
        return;
    }
    torsoAnim->disabled = 0;
    CPed_SwitchToInventorySlot_00506BE0(self, self->wantedSlot, 0);
    if ((self->pedFlags & 4) != 0 && CCharacter_GetCurrentInventoryItem_00421A6F(self) == nullptr) {
        CPed_SetPedFlag_004F95C0(self, 4, 0);
    }
}

// @fn 0x00509540 eax(ecx,s0:b)
extern "C" CPed* CPed_ScalarDeletingDtor_00509540(CPed* self, uint8_t flags)
{
    CPed_Dtor_00502B50(self);
    if ((flags & 1) != 0) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Switches to a weapon of class 3 unless a firearm is already in hand. Returns 0 if there is none.
// @fn 0x0050C730 eax(ecx)
extern "C" int32_t CPed_SelectFirearm_0050C730(CPed* self)
{
    if (CPed_HasFirearm_004F89A0(self) != 0) {
        return 1;
    }
    int32_t slot = CInventory_FindSlotByWeaponClass_00572780((CInventory*)self->inventory, 3);
    if (self->currentSlot == slot) {
        return 1;
    }
    if (slot == -1) {
        return 0;
    }
    return CPed_SwitchToInventorySlot_00506BE0(self, slot, 0);
}

// The current body animation, or the first one still blending, or the previous one.
static CAnimBlendAssociation* ActiveBodyAnim(CPedBodyAnim_t* bodyAnim)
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

// Turning on the spot: stands still and plays the turn at turnAnimSpeed, if set.
// @fn 0x0050CB50 void(ecx)
extern "C" void CPed_UpdateBodyTurn_0050CB50(CPed* self)
{
    Physics(self)->velocity[0] = 0.0f;
    Physics(self)->velocity[2] = 0.0f;
    CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch

    if (self->turnAnimSpeed != 0.0f) {
        CAnimBlendAssociation* anim = ActiveBodyAnim(self->m_pBodyAnim);
        CAnimBlendAssociation_SetSpeed_004AABA0(anim, self->turnAnimSpeed, 0);
    }

    bool on = self->pedState >= 10 || (self->pedFlags & 0x200) != 0;
    CPed_SetPedFlag_004F95C0(self, 0x4000, on ? 1 : 0);
}

// @fn 0x0050CC40 void(ecx)
extern "C" void CPed_UpdateBodyReact_0050CC40(CPed* self)
{
    CPed_StopTorsoAction_004FE010(self, 1);
    Physics(self)->velocity[0] = 0.0f;
    Physics(self)->velocity[2] = 0.0f;
    CPed_SetPedFlag_004F95C0(self, 0x400, 0);
    CPed_SetPedFlag_004F95C0(self, 0x800, 0);
}

// @fn 0x0050CDD0 void(ecx)
extern "C" void CPed_UpdateBodyJumpLaunch_0050CDD0(CPed* self)
{
    UpdateJumpLaunch_00517760(self);
}

// @fn 0x0050CDE0 void(ecx)
extern "C" void CPed_UpdateBodyJumpGlide_0050CDE0(CPed* self)
{
    UpdateJumpGlide_00517FD0(self);
}
