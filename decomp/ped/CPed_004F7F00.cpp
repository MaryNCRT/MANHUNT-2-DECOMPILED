// CPed: the sound of bumping into things, and the torso update while an item is drawn.
#include "mh2/call.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPhysicsTypeData.h"
#include "mh2/classes/CRigidBodyPhysics.h"
#include "mh2/classes/CWeaponCollectable.h"

extern "C" {
extern uint8_t g_AiSoundManager_006E4B28[];

// @abi 0x0058BB10 al(ecx)
bool CRigidBodyPhysics_HasNoRecentCollisions_0058BB10(CRigidBodyPhysics* self);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CPed* source, int32_t a3, int32_t a4);
// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
// @abi 0x005BB800 eax(ecx,s0)
int32_t Hierarchy_t_FindBoneIndex_005BB800(Clump_t* clump, int32_t boneId);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x0050E1C0 void(s0,s1)
void SelectWantedSlotOnAnimEnd_0050E1C0(CAnimBlendAssociation* anim, CPed* ped);
// @abi 0x00528B90 eax(ecx,s0,s1)
CAnimBlendAssociation* CCollectable_PlayAnim_00528B90(CCollectable* self, void* hierarchy, int32_t play);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t keepDirection);
}

enum : uint32_t {
    // CEntity::classFlags
    CLASS_PLAYER = 0x20F,
    CLASS_DOOR = 0x60001,
    CLASS_CROPS = 0x100001,
    // CPed::pedFlags
    PED_FLAG_ITEM_CHANGED = 0x2,  // the weapon switch has been done (?)
    PED_FLAG_10 = 0x10,
};

// AI sounds of a bump, from soft to hard (?)
enum : int32_t {
    SOUND_BUMP_SOFT = 0x1B,
    SOUND_BUMP_MEDIUM = 0x19,
    SOUND_BUMP_HARD = 0x17,
};

static void TriggerBumpSound(CPed* ped, int32_t sound)
{
    cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, sound, ped, 1, 1);
}

// Lets the AI hear the player, or a ped with flag 0x10, bump into a movable object; the sound
// depends on how hard the hit is. Crops make the soft one, unless they were touched in the last
// two seconds. Doors make none here. An impulse from 50 to 100 is silent.
// @fn 0x004F7F00 void(ecx,s0,s1)
extern "C" void CPed_OnCollision_004F7F00(CPed* self, word_t unused, CEntity* other)
{
    if (other == nullptr) {
        return;
    }
    CRigidBodyPhysics* otherPhysics = (CRigidBodyPhysics*)other->physics;
    int32_t physicsClass = ((CPhysicsTypeData*)otherPhysics->typeData)->physicsClass;
    if (physicsClass != 1 && physicsClass != 2 && physicsClass != 4 && physicsClass != 5) {
        return;
    }
    if ((self->classFlags & CLASS_PLAYER) != CLASS_PLAYER && (self->pedFlags & PED_FLAG_10) == 0) {
        return;
    }

    if (other->classFlags == CLASS_CROPS) {
        if (CRigidBodyPhysics_HasNoRecentCollisions_0058BB10(otherPhysics)) {
            TriggerBumpSound(self, SOUND_BUMP_SOFT);
        }
        return;
    }
    if ((other->classFlags & CLASS_DOOR) == CLASS_DOOR) {
        return;
    }
    float impulse = ((CPointMassPhysics*)self->physics)->maxEntityImpulse;
    if (impulse < 33.333332f) {
        TriggerBumpSound(self, SOUND_BUMP_SOFT);
    } else if (impulse < 50.0f) {
        TriggerBumpSound(self, SOUND_BUMP_MEDIUM);
    } else if (impulse > 100.0f) {
        TriggerBumpSound(self, SOUND_BUMP_HARD);
    }
}

// Drawing the wanted item: it appears in the hand once the torso animation has reached the time
// set in its type data, and from then on its own animation follows the torso's.
// @fn 0x00510760 void(ecx)
extern "C" void CPed_UpdateTorsoUnholster_00510760(CPed* self)
{
    CAnimBlendAssociation* torsoAnim = (CAnimBlendAssociation*)((CPedTorsoAnim_t*)self->m_pTorsoAnim)->m_pCurAnim;
    if (torsoAnim == nullptr) {
        return;
    }
    CAnimBlendAssociation_SetFinishCallback_004AADD0(torsoAnim, (word_t)&SelectWantedSlotOnAnimEnd_0050E1C0,
                                                     (word_t)self);
    Hierarchy_t_FindBoneIndex_005BB800((Clump_t*)self->clump, 0x445);  // result not used

    if (torsoAnim->blendAmount > 0.99f) {
        CCollectable* wanted = (CCollectable*)((CInventory*)self->inventory)->slots[self->wantedSlot];
        if (wanted != nullptr && ((CCollectableTypeData*)wanted->typeData)->selectDelay <= torsoAnim->currentTime) {
            if ((self->pedFlags & PED_FLAG_ITEM_CHANGED) == 0) {
                SelectWantedSlotOnAnimEnd_0050E1C0(
                    CPedBodyAnim_t_GetCurrentAnim_004179DD((CPedBodyAnim_t*)self->m_pBodyAnim), self);
                void* itemAnim = AT(void*, wanted, 0x1F4);
                if (itemAnim != nullptr) {
                    CCollectable_PlayAnim_00528B90(wanted, itemAnim, 0);
                }
                CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 1);
            }
            // The original does not check that there is a current item.
            CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
            if (item->animAssociation != nullptr) {
                CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)item->animAssociation,
                                                              torsoAnim->currentTime);
                CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)item->animAssociation, 0.0f, 0);
            }
            return;
        }
    }
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 0);
}
