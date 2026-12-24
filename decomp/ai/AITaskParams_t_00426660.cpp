// The entity interfaces the AI uses to drive a ped (cAI_EntityGame: hunters, cAI_EntityPlayer: the
// player), and more accessors of AITaskParams_t.
//
// AITaskParams_t is a tagged record: `type` says what the task is and `data` points to a block
// whose layout depends on it (allocated in 004285D0, defaults in 004280C0). Each accessor below
// knows where its value sits for every type that has one. Setters ignore the other types;
// getters return a default for them.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/classes/cAI_EntityGame.h"
#include "mh2/classes/cAI_EntityPlayer.h"
#include "mh2/classes/AITaskParams_t.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CGunPerception.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CItemPerception.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"

enum {
    // aAI_EntityInterface::flags
    ENTITY_ACTIVE = 1,
    ENTITY_HAS_TORCH = 2,      // carries something with a torch light
    ENTITY_TORCH_ON = 4,
    ENTITY_TORCH_PENDING = 8,  // wants the torch on, had nothing in hand yet

    // aAI_EntityInterface::desiredWeaponKind
    WEAPON_KIND_FIREARM = 1,
    WEAPON_KIND_SNIPER_RIFLE = 2,  // item type 50

    ITEM_IS_GUN = 1,           // CItemPerception::flags
    WEAPON_CLASS_GUN = 3,

    CONTACT_LEVEL_NONE = 9,
    SENSE_KIND_NONE = 4,
    SEARCH_TYPE_NONE = 10,
    PHRASE_AUDIBLE_DEFAULT = 3,

    TASK_ROUTINE = 0x01,       // up to two routines to run
    TASK_PHRASE = 0x0F,
    TASK_REPLY = 0x11,         // holds an AITask_t
    TASK_REPORT = 0x14,        // something was seen or heard
    TASK_CONTROLLER = 0x15,    // instructions for a controller
    TASK_COORDINATOR = 0x16,   // instructions for a coordinator
    TASK_GOAL = 0x17,          // holds a cAI_Goal_t
};

extern "C" uint8_t vt_aAI_EntityInterface_0063BDDC[];
extern "C" uint8_t vt_cAI_EntityGame_0063BF2C[];
extern "C" uint8_t vt_cAI_EntityPlayer_0063BFAC[];
extern "C" uint8_t vt_CGunPerception_0063BDC8[];
extern "C" uint8_t vt_CItemPerception_0063BDD0[];

// @abi 0x00421A6F eax(ecx)
extern "C" CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x004F6700 eax(ecx)
extern "C" CWeapon* CCharacter_GetCurrentWeapon_004F6700(CPed* self);
// @abi 0x00603490 eax(ecx)
extern "C" int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x005725C0 eax(ecx,s0)
extern "C" int32_t CInventory_FindNextWeaponSlot_005725C0(CInventory* self, int32_t previousSlot);
extern "C" void CGunPerception_Clear_004A6330(CGunPerception* self);
extern "C" void CItemPerception_Clear_004A6950(CItemPerception* self);
// @abi 0x007D0960 void(ecx,s0)
extern "C" void CItemPerception_SetItem_007D0960(CItemPerception* self, void* item);
// @abi 0x004A6990 eax(ecx)
extern "C" int32_t CItemPerception_IsType32_004A6990(CItemPerception* self);
extern "C" void cAI_EntityGame_Shutdown_00426650(cAI_EntityGame* self);
extern "C" void aAI_EntityInterface_ResetState_0041D290(aAI_EntityInterface* self);
extern "C" void Mem_Free_00580EF0(void* memory);
extern "C" cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
extern "C" int32_t cSpeechManager_GetField3418_004CB690(cSpeechManager* self);
extern "C" int32_t cSpeechManager_GetField341C_004CB6B0(cSpeechManager* self);
// @abi 0x004270A0 void(ecx)
extern "C" void cAI_EntityPlayer_UpdateHints_004270A0(cAI_EntityPlayer* self);

// ---- cAI_EntityGame ----

// Notes in the flags whether any carried item has a torch light (TORCH_LIGHT in its type data).
// @fn 0x00426660 void(ecx)
extern "C" void cAI_EntityGame_UpdateHasTorch_00426660(cAI_EntityGame* self)
{
    CInventory* inventory = (CInventory*)self->ped->inventory;
    bool hasTorch = false;
    for (uint32_t i = 0; i < inventory->numSlots; i++) {
        CCollectable* item = (CCollectable*)inventory->slots[i];
        if (item && ((CCollectableTypeData*)item->typeData)->torchLight) {
            hasTorch = true;
            break;
        }
    }
    if (hasTorch) {
        self->flags |= ENTITY_HAS_TORCH;
    } else {
        self->flags &= ~ENTITY_HAS_TORCH;
    }
}

// Switches the torch on or off, for those who have one. With nothing in hand, "on" stays pending
// and is tried again every update.
// @fn 0x004266C0 void(ecx,s0)
extern "C" void cAI_EntityGame_SetTorchOn_004266C0(cAI_EntityGame* self, int32_t on)
{
    if (!(self->flags & ENTITY_HAS_TORCH)) {
        return;
    }
    if (on) {
        self->flags |= ENTITY_TORCH_PENDING;
    } else {
        self->flags &= ~ENTITY_TORCH_PENDING;
    }
    if (!self->ped || !CCharacter_GetCurrentInventoryItem_00421A6F(self->ped)) {
        return;
    }
    if (on) {
        self->flags |= ENTITY_TORCH_ON;
        self->flags &= ~ENTITY_TORCH_PENDING;
    } else {
        self->flags &= ~ENTITY_TORCH_ON;
    }
}

// Sets what kind of weapon the ped should hold. Kind 2 is only accepted when the inventory has a
// sniper rifle (item type 50); otherwise it becomes kind 1.
// @fn 0x00426710 void(ecx,s0)
extern "C" void cAI_EntityGame_SetDesiredWeaponKind_00426710(cAI_EntityGame* self, int32_t kind)
{
    if (kind != WEAPON_KIND_SNIPER_RIFLE) {
        self->desiredWeaponKind = kind;
        return;
    }

    CPed* ped = self->ped;
    struct {
        CItemPerception item;
        CGunPerception gun;  // must follow: SetItem fills it in for guns
    } perception;
    perception.item.vtable = (void**)vt_CItemPerception_0063BDD0;
    perception.gun.vtable = (void**)vt_CGunPerception_0063BDC8;
    CGunPerception_Clear_004A6330(&perception.gun);
    CItemPerception_Clear_004A6950(&perception.item);

    CInventory* inventory = (CInventory*)ped->inventory;
    if (inventory) {
        int32_t slot = -1;
        while ((slot = CInventory_FindNextWeaponSlot_005725C0(inventory, slot)) != -1) {
            CItemPerception_SetItem_007D0960(&perception.item, inventory->slots[slot]);
            if ((perception.item.flags & ITEM_IS_GUN) && CItemPerception_IsType32_004A6990(&perception.item)) {
                self->desiredWeaponKind = kind;
                return;
            }
        }
    }
    self->desiredWeaponKind = WEAPON_KIND_FIREARM;
}

// Tries again to switch the torch on while that is pending.
// @fn 0x004267C0 void(ecx)
extern "C" void cAI_EntityGame_UpdatePendingTorch_004267C0(cAI_EntityGame* self)
{
    if (self->flags & ENTITY_TORCH_PENDING) {
        CallThis<void>(VFUNC(self, 0x2C), self, (int32_t)1);  // SetTorchOn
    }
}

// Destructor.
// @fn 0x00462E80 void(ecx)
extern "C" void cAI_EntityGame_Destructor_00462E80(cAI_EntityGame* self)
{
    self->vtable = (void**)vt_cAI_EntityGame_0063BF2C;
    if (self->flags & ENTITY_ACTIVE) {
        cAI_EntityGame_Shutdown_00426650(self);
    }
    self->vtable = (void**)vt_aAI_EntityInterface_0063BDDC;
}

// @fn 0x00426950 eax(ecx,s0:b)
extern "C" cAI_EntityGame* cAI_EntityGame_ScalarDeletingDtor_00426950(cAI_EntityGame* self, uint8_t deleteFlags)
{
    cAI_EntityGame_Destructor_00462E80(self);
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x004269A0 eax(ecx)
extern "C" int32_t cAI_EntityGame_IsHoldingGun_004269A0(cAI_EntityGame* self)
{
    CWeapon* weapon = CCharacter_GetCurrentWeapon_004F6700(self->ped);
    if (!weapon) {
        return 0;
    }
    return CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_GUN;
}

// ---- cAI_EntityPlayer ----

// Restarts the crouch hint counters and reads the two settings the level script gave for them.
// @fn 0x007AEB80 void(ecx)
extern "C" void cAI_EntityPlayer_LoadTutorialSettings_007AEB80(cAI_EntityPlayer* self)
{
    AT(uint8_t, self, 0x22) = 0;  // times crouched
    AT(uint8_t, self, 0x21) = 1;  // give the hint when that count reaches this
    self->crouchHintCount = 0;
    // added to the threshold after each hint; 0 = no hints
    AT(uint8_t, self, 0x20) = (uint8_t)cSpeechManager_GetField3418_004CB690(cSpeechManager_GetInstance_004CB2A0());
    self->crouchHintLimit = (uint8_t)cSpeechManager_GetField341C_004CB6B0(cSpeechManager_GetInstance_004CB2A0());
}

// @fn 0x00426E20 void(ecx)
extern "C" void cAI_EntityPlayer_Shutdown_00426E20(cAI_EntityPlayer* self)
{
    if (self->flags & ENTITY_ACTIVE) {
        self->flags &= ~ENTITY_ACTIVE;
    }
}

// Whether the player's stance (CPed +488, called executionState in the header) is one of the
// crouched ones, 3 to 5.
// @fn 0x00426E30 eax(ecx)
extern "C" int32_t cAI_EntityPlayer_IsCrouching_00426E30(cAI_EntityPlayer* self)
{
    int32_t state = self->player->executionState;
    return state == 4 || state == 3 || state == 5;
}

// Clears everything, including which hints were given, unless the interface is in use.
// @fn 0x007AEE50 void(ecx)
extern "C" void cAI_EntityPlayer_Reset_007AEE50(cAI_EntityPlayer* self)
{
    if (self->flags & ENTITY_ACTIVE) {
        return;
    }
    aAI_EntityInterface_ResetState_0041D290(self);
    self->player = nullptr;
    self->isCrouching = 0;
    self->crouchHintState = 0;
    self->crouchHintTimer = 0;
    AT(int32_t, self, 0x1C) = 0;  // tutorial settings loaded
    AT(uint8_t, self, 0x20) = 0;
    AT(uint8_t, self, 0x21) = 0;
    AT(uint8_t, self, 0x22) = 0;
    self->crouchHintLimit = 0;
    self->crouchHintCount = 0;
    for (int i = 0; i < 6; i++) {
        self->moveHintsDone[i] = 0;
        self->lookHintsDone[i] = 0;
        self->actionHintsDone[i] = 0;
        (&AT(int32_t, self, 0x70))[i] = 0;
    }
    self->actionHintTimer = 0;
}

// Destructor.
// @fn 0x00403AE0 void(ecx)
extern "C" void cAI_EntityPlayer_Destructor_00403AE0(cAI_EntityPlayer* self)
{
    self->vtable = (void**)vt_cAI_EntityPlayer_0063BFAC;
    if (self->flags & ENTITY_ACTIVE) {
        cAI_EntityPlayer_Shutdown_00426E20(self);
    }
    self->vtable = (void**)vt_aAI_EntityInterface_0063BDDC;
}

// @fn 0x00427100 eax(ecx,s0:b)
extern "C" cAI_EntityPlayer* cAI_EntityPlayer_ScalarDeletingDtor_00427100(cAI_EntityPlayer* self, uint8_t deleteFlags)
{
    cAI_EntityPlayer_Destructor_00403AE0(self);
    if (deleteFlags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Gives the tutorial hints; does nothing when the argument is set (paused (?)).
// @fn 0x00427120 void(ecx,s0)
extern "C" void cAI_EntityPlayer_Update_00427120(cAI_EntityPlayer* self, int32_t skip)
{
    if (skip == 0) {
        cAI_EntityPlayer_UpdateHints_004270A0(self);
    }
}

// ---- AITaskParams_t ----

// Whether the phrase is really spoken: AISpeech_t_PlaySpeech (0043AF30) plays nothing when this is 0.
// Set by AITaskParams_t_SetPhraseAudible (00427940); 3 when the type has none.
// @fn 0x00427960 eax(ecx)
extern "C" int32_t AITaskParams_t_GetPhraseAudible_00427960(AITaskParams_t* self)
{
    return self->type == TASK_PHRASE ? AT(int32_t, self->data, 0x04) : PHRASE_AUDIBLE_DEFAULT;
}

// Sets how sure the AI is of the contact the task is about.
// @fn 0x00427980 void(ecx,s0)
extern "C" void AITaskParams_t_SetContactLevel_00427980(AITaskParams_t* self, int32_t level)
{
    switch (self->type) {
    case 0x0F:
        AT(int32_t, self->data, 0x0C) = level;
        break;
    case 0x10:
        AT(int32_t, self->data, 0x00) = level;
        break;
    case 0x12:
        AT(int32_t, self->data, 0x14) = level;
        break;
    case 0x14:
        AT(int32_t, self->data, 0x04) = level;
        break;
    case 0x15:
        AT(int32_t, self->data, 0x2C) = level;
        break;
    case 0x16:
        AT(int32_t, self->data, 0x30) = level;
        break;
    }
}

// How sure the AI is of the contact; 9 when the type has none.
// @fn 0x00427A00 eax(ecx)
extern "C" int32_t AITaskParams_t_GetContactLevel_00427A00(AITaskParams_t* self)
{
    switch (self->type) {
    case 0x0F:
        return AT(int32_t, self->data, 0x0C);
    case 0x10:
        return AT(int32_t, self->data, 0x00);
    case 0x12:
        return AT(int32_t, self->data, 0x14);
    case 0x14:
        return AT(int32_t, self->data, 0x04);
    case 0x15:
        return AT(int32_t, self->data, 0x2C);
    case 0x16:
        return AT(int32_t, self->data, 0x30);
    default:
        return CONTACT_LEVEL_NONE;
    }
}

// Sets the task (AITask_t) of a comms reply.
// @fn 0x00427A70 void(ecx,s0)
extern "C" void AITaskParams_t_SetReplyTask_00427A70(AITaskParams_t* self, AITask_t* task)
{
    if (self->type == TASK_REPLY) {
        AT(AITask_t*, self->data, 0x00) = task;
    }
}

// Forgets the task of a comms reply.
// @fn 0x00427A90 void(ecx)
extern "C" void AITaskParams_t_ClearReplyTask_00427A90(AITaskParams_t* self)
{
    if (self->type == TASK_REPLY) {
        AT(AITask_t*, self->data, 0x00) = nullptr;
    }
}

// The task of a comms reply, or null.
// @fn 0x00427AA0 eax(ecx)
extern "C" AITask_t* AITaskParams_t_GetReplyTask_00427AA0(AITaskParams_t* self)
{
    return self->type == TASK_REPLY ? AT(AITask_t*, self->data, 0x00) : nullptr;
}

// Sets the AI id of the entity the task is about.
// @fn 0x00427AB0 void(ecx,s0)
extern "C" void AITaskParams_t_SetSubjectId_00427AB0(AITaskParams_t* self, int32_t id)
{
    switch (self->type) {
    case 0x0F:
        AT(int32_t, self->data, 0x08) = id;
        break;
    case 0x14:
        AT(int32_t, self->data, 0x10) = id;
        break;
    case 0x12:
    case 0x15:
    case 0x16:
        AT(int32_t, self->data, 0x00) = id;
        break;
    }
}

// The AI id of the entity the task is about; 0 when the type has none.
// @fn 0x00427B20 eax(ecx)
extern "C" int32_t AITaskParams_t_GetSubjectId_00427B20(AITaskParams_t* self)
{
    switch (self->type) {
    case 0x0F:
        return AT(int32_t, self->data, 0x08);
    case 0x14:
        return AT(int32_t, self->data, 0x10);
    case 0x12:
    case 0x15:
    case 0x16:
        return AT(int32_t, self->data, 0x00);
    default:
        return 0;
    }
}

// Sets the goal the task passes to an objective.
// @fn 0x00427B70 void(ecx,s0)
extern "C" void AITaskParams_t_SetGoal_00427B70(AITaskParams_t* self, cAI_Goal_t* goal)
{
    if (self->type == TASK_GOAL) {
        AT(cAI_Goal_t*, self->data, 0x00) = goal;
    }
}

// The goal the task passes to an objective, or null.
// @fn 0x00427B90 eax(ecx)
extern "C" cAI_Goal_t* AITaskParams_t_GetGoal_00427B90(AITaskParams_t* self)
{
    return self->type == TASK_GOAL ? AT(cAI_Goal_t*, self->data, 0x00) : nullptr;
}

// Sets the area the task is about.
// @fn 0x00427BA0 void(ecx,s0:b)
extern "C" void AITaskParams_t_SetAreaId_00427BA0(AITaskParams_t* self, uint8_t areaId)
{
    switch (self->type) {
    case 0x0F:
    case 0x12:
        AT(uint8_t, self->data, 0x10) = areaId;
        break;
    case 0x14:
        AT(uint8_t, self->data, 0x18) = areaId;
        break;
    case 0x15:
    case 0x16:
        AT(uint8_t, self->data, 0x14) = areaId;
        break;
    }
}

// The area the task is about; 0 when the type has none.
// @fn 0x00427C20 al(ecx)
extern "C" uint8_t AITaskParams_t_GetAreaId_00427C20(AITaskParams_t* self)
{
    switch (self->type) {
    case 0x0F:
    case 0x12:
        return AT(uint8_t, self->data, 0x10);
    case 0x14:
        return AT(uint8_t, self->data, 0x18);
    case 0x15:
    case 0x16:
        return AT(uint8_t, self->data, 0x14);
    default:
        return 0;
    }
}

// Sets how long the task lasts.
// @fn 0x00427C80 void(ecx,s0)
extern "C" void AITaskParams_t_SetDuration_00427C80(AITaskParams_t* self, int32_t duration)
{
    switch (self->type) {
    case 0x08:
        AT(int32_t, self->data, 0x08) = duration;
        break;
    case 0x0A:
    case 0x13:
        AT(int32_t, self->data, 0x04) = duration;
        break;
    case 0x0E:
        AT(int32_t, self->data, 0x0C) = duration;
        break;
    case 0x12:
    case 0x16:
        AT(int32_t, self->data, 0x18) = duration;
        break;
    case 0x15:
        AT(int32_t, self->data, 0x20) = duration;
        break;
    }
}

// How long the task lasts; 0 when the type has no duration.
// @fn 0x00427D30 eax(ecx)
extern "C" int32_t AITaskParams_t_GetDuration_00427D30(AITaskParams_t* self)
{
    switch (self->type) {
    case 0x08:
        return AT(int32_t, self->data, 0x08);
    case 0x0A:
    case 0x13:
        return AT(int32_t, self->data, 0x04);
    case 0x0E:
        return AT(int32_t, self->data, 0x0C);
    case 0x12:
    case 0x16:
        return AT(int32_t, self->data, 0x18);
    case 0x15:
        return AT(int32_t, self->data, 0x20);
    default:
        return 0;
    }
}

// Sets the distance the task works with.
// @fn 0x00427DB0 void(ecx,s0)
extern "C" void AITaskParams_t_SetRadius_00427DB0(AITaskParams_t* self, float radius)
{
    switch (self->type) {
    case 0x05:
        AT(float, self->data, 0x0C) = radius;
        break;
    case 0x08:
        AT(float, self->data, 0x04) = radius;
        break;
    case 0x0D:
        AT(float, self->data, 0x10) = radius;
        break;
    case 0x12:
        AT(float, self->data, 0x1C) = radius;
        break;
    case 0x15:
        AT(float, self->data, 0x24) = radius;
        break;
    case 0x16:
        AT(float, self->data, 0x20) = radius;
        break;
    }
}

// The distance the task works with; 0 when the type has none.
// @fn 0x00427E50 st0(ecx)
extern "C" float AITaskParams_t_GetRadius_00427E50(AITaskParams_t* self)
{
    switch (self->type) {
    case 0x05:
        return AT(float, self->data, 0x0C);
    case 0x08:
        return AT(float, self->data, 0x04);
    case 0x0D:
        return AT(float, self->data, 0x10);
    case 0x12:
        return AT(float, self->data, 0x1C);
    case 0x15:
        return AT(float, self->data, 0x24);
    case 0x16:
        return AT(float, self->data, 0x20);
    default:
        return 0.0f;
    }
}

// Sets which kind of search a search coordinator does.
// @fn 0x00427ED0 void(ecx,s0)
extern "C" void AITaskParams_t_SetSearchType_00427ED0(AITaskParams_t* self, int32_t searchType)
{
    if (self->type == TASK_COORDINATOR) {
        AT(int32_t, self->data, 0x2C) = searchType;
    }
}

// Which kind of search to do.
// @fn 0x00427EF0 eax(ecx)
extern "C" int32_t AITaskParams_t_GetSearchType_00427EF0(AITaskParams_t* self)
{
    return self->type == TASK_COORDINATOR ? AT(int32_t, self->data, 0x2C) : SEARCH_TYPE_NONE;
}

// Sets which sense a report came from.
// @fn 0x00427F10 void(ecx,s0)
extern "C" void AITaskParams_t_SetSenseKind_00427F10(AITaskParams_t* self, int32_t sense)
{
    if (self->type == TASK_REPORT) {
        AT(int32_t, self->data, 0x00) = sense;
    }
}

// Which sense a report came from.
// @fn 0x00427F30 eax(ecx)
extern "C" int32_t AITaskParams_t_GetSenseKind_00427F30(AITaskParams_t* self)
{
    return self->type == TASK_REPORT ? AT(int32_t, self->data, 0x00) : SENSE_KIND_NONE;
}

// Sets a 0/1 option that only the search controller reads (its +670); meaning unknown (?).
// @fn 0x00427F50 void(ecx,s0)
extern "C" void AITaskParams_t_SetSearchFlag_00427F50(AITaskParams_t* self, int32_t value)
{
    if (self->type == TASK_CONTROLLER) {
        AT(int32_t, self->data, 0x30) = value;
    }
}

// The option set by SetSearchFlag.
// @fn 0x00427F70 eax(ecx)
extern "C" int32_t AITaskParams_t_GetSearchFlag_00427F70(AITaskParams_t* self)
{
    return self->type == TASK_CONTROLLER ? AT(int32_t, self->data, 0x30) : 0;
}

// Adds a routine to run (a 0x38 byte record, AiRoutine_t or the like). Type 1 holds two and ignores
// a third; controller instructions hold one, which is replaced.
// @fn 0x00422913 void(ecx,s0)
extern "C" void AITaskParams_t_PushAction_00422913(AITaskParams_t* self, void* action)
{
    switch (self->type) {
    case TASK_ROUTINE:
        if (!AT(void*, self->data, 0x00)) {
            AT(void*, self->data, 0x00) = action;
        } else if (!AT(void*, self->data, 0x04)) {
            AT(void*, self->data, 0x04) = action;
        }
        break;
    case TASK_CONTROLLER:
        AT(void*, self->data, 0x18) = action;
        break;
    }
}

// Takes the first routine; the second moves up. For controller instructions it is only read.
// @fn 0x0043765C eax(ecx)
extern "C" void* AITaskParams_t_PopAction_0043765C(AITaskParams_t* self)
{
    switch (self->type) {
    case TASK_ROUTINE: {
        void* action = AT(void*, self->data, 0x00);
        AT(void*, self->data, 0x00) = AT(void*, self->data, 0x04);
        AT(void*, self->data, 0x04) = nullptr;
        return action;
    }
    case TASK_CONTROLLER:
        return AT(void*, self->data, 0x18);
    default:
        return nullptr;
    }
}

// Sets what a stop controller should do (1 to 7: face a position, an entity, a node ...).
// @fn 0x0045D8D2 void(ecx,s0)
extern "C" void AITaskParams_t_SetStopMode_0045D8D2(AITaskParams_t* self, int32_t mode)
{
    switch (self->type) {
    case 0x15:
        AT(int32_t, self->data, 0x1C) = mode;
        break;
    case 0x16:
        AT(int32_t, self->data, 0x24) = mode;
        break;
    }
}

// What a stop controller should do; 0 when the type has no mode.
// @fn 0x00432112 eax(ecx)
extern "C" int32_t AITaskParams_t_GetStopMode_00432112(AITaskParams_t* self)
{
    switch (self->type) {
    case 0x15:
        return AT(int32_t, self->data, 0x1C);
    case 0x16:
        return AT(int32_t, self->data, 0x24);
    default:
        return 0;
    }
}
