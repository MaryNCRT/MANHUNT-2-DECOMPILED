// CPlayer: type data defaults, bouquet, inventory (saving, giving, picking up, drawing, choosing),
// stamina and breathing, free look, damage, screen tints and the jump execution setup.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/Bouquet_t.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CAnimBlendFrameData_t.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphConnection_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/HierarchyKey_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/InventorySlot_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/Neo_StreamedAnimationManager.h"
#include "mh2/classes/SavedSlot_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/World_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/neo_EntityFadeController.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_INVULNERABLE = 0x8,  // (?) damage is ignored
    PLAYER_FLAG_8000 = 0x8000,
    PLAYER_FREE_LOOK = 0x40000,
    PLAYER_CARRYING_BODY = 0x200000,
};

enum : uint32_t {
    PED_FLAG_400 = 0x400,
    ENTITY_FLAG_800 = 0x800,  // hides the holstered items (?)
    CLASS_PLAYER = 0x20F,
    CLASS_WEAPON = 0x3001,
    CLASS_PED_BITS = 0x7,  // all three set: a character
    ATOMIC_VISIBLE = 0x1,
};

enum : int32_t {
    INPUT_4 = 4,
    INPUT_PICKUP = 5,
    INPUT_27 = 27,
    INPUT_43 = 43,
    INPUT_ALT_PICKUP = 44,

    ACTION_SLOT_Y_MINUS = 0x27,
    ACTION_SLOT_LEFT = 0x28,
    ACTION_SLOT_Y_PLUS = 0x29,
    ACTION_SLOT_RIGHT = 0x2A,

    BODYSTATE_USE_SWITCH = 0xD,  // (?)
    BODYSTATE_E = 0xE,
    BODYSTATE_F = 0xF,
    BODYSTATE_2D = 0x2D,
    BODYSTATE_2E = 0x2E,
    BODYSTATE_WALL_FIRST = 0x31,  // (?) against a wall
    BODYSTATE_WALL_LAST = 0x37,

    ACTSTATE_DEAD = 0x1B,
    EXECUTION_JUMP = 2,

    WEAPONCLASS_AMMO = 3,
    ITEM_5B = 0x5B,
    ITEM_HEAD = 0x67,
    SLOT_BACK = 1,
    SLOT_LURE = 4,
    SLOT_SPECIAL = 5,

    BONE_STRAP_1 = 0x1E61,
    BONE_STRAP_2 = 0x22B8,

    SOUND_PLAYER_HIT = 0x15,
    SOUND_BREATHE_IN = 0x1B,   // (?)
    SOUND_BREATHE_OUT = 0x1C,  // (?)

    RAMP_SHADOW = 2,
    RAMP_EXECUTION = 3,

    CHEAT_20 = 0x20,
    NUM_SAVED_SLOTS = 6,
    NUM_STAMINA_BANDS = 10,
};

// Seconds until the next breath sound, per stamina band.
struct BreathTimes_t {
    float afterIn;
    float afterOut;
};

extern "C" {
// @abi 0x004F5840 eax(ecx,s0)
CPedTypeData* CPedTypeData_Ctor_004F5840(CPedTypeData* self, word_t classId);
// @abi 0x00410435 eax(s0)
CTypeData* FindTypeData_00410435(const char* name);
// @abi 0x004E12A0 eax(s0)
CEntity* CreateEntity_004E12A0(CTypeData* typeData);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x0052AC20 eax(ecx,s0)
void* CWeaponCollectable_CWeaponCollectable_0052AC20(CWeaponCollectable* self, CCollectableTypeData* type);

// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x00603830 eax(ecx,s0)
int32_t CAmmoWeapon_AddReserveAmmo_00603830(CAmmoWeapon* self, uint32_t ammo);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526970 eax(ecx)
int32_t CCollectable_GetSlotClass_00526970(CCollectable* self);
// @abi 0x00526EF0 void(ecx)
void CCollectable_ApplyHeadTexture_00526EF0(CCollectable* self);
// @abi 0x00527320 eax(ecx)
int32_t CWeaponCollectable_GetAnimGroup_00527320(CCollectable* self);
// @abi 0x00572600 eax(ecx,s0)
int32_t CInventory_CountItemsOfType_00572600(CInventory* self, const String_t* typeName);
// @abi 0x005726F0 eax(ecx,s0)
CWeaponCollectable* CInventory_FindItemByTypeId2_005726F0(CInventory* self, int32_t type);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x0054BFF0 void(s0)
void Inventory_SelectSlot_0054BFF0(int32_t slot);
// @abi 0x005981F0 void(ecx)
void CPlayer_UpdatePlayTime_005981F0(CPlayer* self);

// @abi 0x0041A380 eax(ecx,s0)
GraphConnection_t* GraphNode_t_GetConnection_0041A380(GraphNode_t* self, int32_t index);
// @abi 0x004152F0 eax(ecx)
word_t GraphConnection_t_GetCost_004152F0(GraphConnection_t* self);
// @abi 0x0051D480 eax(ecx)
GraphNode_t* CAutoPed_GetCurrentNavNode_0051D480(CAutoPed* self);

// @abi 0x00411EE7 eax(ecx)
int32_t CCharacter_IsInShadow_00411EE7(CCharacter* self);
// @abi 0x00427FF6 eax(ecx)
int32_t cAI_Manager_t_IsPlayerSpotted_00427FF6(cAI_Manager_t* self);
// @abi 0x00606B80 void(s0,s1,s2,s3)
void CColourRamp_t_PushRamp_00606B80(int32_t level, const char* textureName, int32_t slice, float fadeTime);
// @abi 0x00605E80 void(s0,s1,s2)
void CColourRamp_t_GetStackEntry_00605E80(word_t level, word_t* texture, word_t* slice);

// @abi 0x005C07A0 eax(ecx)
void* Frame_t_GetName_005C07A0(Frame_t* self);
// @abi 0x005841A0 st0(ecx)
float EntityFadeController_GetAlpha_005841A0(neo_EntityFadeController* self);
// @abi 0x005BBFA0 void(ecx)
void Clump_t_ShowAllAtomics_005BBFA0(Clump_t* self);
// @abi 0x005BBD50 void(ecx,s0,s1:b,s2,s3)
void Clump_t_RenderLit_005BBD50(Clump_t* self, int32_t alpha, uint8_t lights, int32_t, int32_t);
// @abi 0x005BBD20 eax(ecx,s0)
Atomic_t* Clump_t_FindAtomicByName_005BBD20(Clump_t* self, const char* name);
// Stores a word at +18; here it is used on an Atomic_t, where that is the flags word.
// @abi 0x0055AF50 void(ecx,s0)
void InventorySlot_t_SetGlow_0055AF50(void* self, word_t value);
// Draws the entity's reflection: a copy of its frames mirrored in the plane of the mirror 00789494,
// when it is near enough to that.
// @abi 0x00433BA7 void(ecx)
void CEntity_RenderReflection_00433BA7(CEntity* self);
// @abi 0x00515260 al(s0)
bool IsCrawlingAfterDive_00515260(CPed* ped);
// @abi 0x0053E0C0 eax()
word_t IsScopeOverlayShown_0053E0C0();
// @abi 0x005C31C0 eax(s0:b)
World_t* GetWorld_005C31C0(bool which);
// @abi 0x005C1560 void(s0)
void AddExtraWorldLight_005C1560(World_t* world);
// @abi 0x005C1580 void()
void RemoveExtraWorldLight_005C1580();
// @abi 0x0060A240 void()
void ToggleCullMode_0060A240();
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x004FCA60 void(ecx)
void CPed_Render_004FCA60(CPed* self);
// @abi 0x00402FB6 void(s0)
void AddTransparentEntity_00402FB6(CEntity* entity);

// @abi 0x004C5400 eax(s0,s1,s2)
word_t cDMAudio_PlayOneShot_004C5400(word_t entityId, word_t sound, float volume);
// @abi 0x005989B0 eax(ecx)
int32_t CPlayer_GetStaminaBand_005989B0(CPlayer* self);
// @abi 0x004F76D0 eax(ecx)
int32_t CPedBodyAnim_t_IsWallPeekingLeft_004F76D0(CPedBodyAnim_t* self);
// @abi 0x004F7710 eax(ecx)
int32_t CPedBodyAnim_t_IsWallPeekingRight_004F7710(CPedBodyAnim_t* self);
// @abi 0x004F7640 eax(ecx)
int32_t CPedBodyAnim_t_IsPeekingRight_004F7640(CPedBodyAnim_t* self);
// @abi 0x005AF5A0 void(ecx,s0,s1,s2,s3,s4)
void StartFreeLook_005AF5A0(CPlayer* self, float yawSpeed, float pitchSpeed, float minPitch, float maxPitch,
                            int32_t keepHeading);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t enable);
// @abi 0x004040A2 eax(s0,s1)
int32_t IsActionActive_004040A2(int32_t action, int32_t held);

// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x004A7700 eax(ecx)
int32_t CPedTorsoAnim_t_IsReloading_004A7700(CPedTorsoAnim_t* self);
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();
// @abi 0x004E1D20 void(ecx,s0)
void CEntity_SetHealth_004E1D20(CEntity* self, float health);
// @abi 0x004E73E0 eax(ecx,s0,s1,s2,s3)
int32_t CEntity_ApplyDamage_004E73E0(CEntity* self, float damage, int32_t damageClass, word_t, word_t);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x004F91C0 al(ecx,s0)
bool CPed_IsTransitionShapeBlocked_004F91C0(CPed* self, int32_t shape);
// @abi 0x00516850 al(s0)
bool EndCrouch_00516850(CPedBodyAnim_t* bodyAnim);
// @abi 0x00598960 void(ecx,s0)
void CPlayer_AddStress_00598960(CPlayer* self, float amount);
// @abi 0x00598150 eax()
int32_t IsScopeOverlayActive_00598150();

// @abi 0x005BB800 eax(ecx,s0)
int32_t Hierarchy_t_FindBoneIndex_005BB800(Clump_t* clump, int32_t boneId);
// @abi 0x005BB840 eax(ecx,s0)
HierarchyKey_t* Hierarchy_t_FindBoneKey_005BB840(Clump_t* clump, int32_t boneId);
// @abi 0x005BB870 void(s0,s1,s2)
void Hierarchy_t_UnpackBoneKey_005BB870(const HierarchyKey_t* key, Quat* rotation, float* translation);

// @abi 0x0058B9C0 void(ecx)
void Sub_0058B9C0(CCharacterPhysics* self);
// @abi 0x00517A10 al(s0,s1:b)
bool StartJump_00517A10(CPed* ped, bool moving);
// @abi 0x005864A0 eax(ecx,s0,s1)
int32_t StreamedAnimationManager_RequestAnimation_005864A0(Neo_StreamedAnimationManager* self, int32_t group,
                                                           int32_t index);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* other);
// @abi 0x005C0A30 void(ecx,s0,s1)
void Frame_t_Rotate_005C0A30(Frame_t* self, const Vec4* axis, float angle);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AABA0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetSpeed_004AABA0(CAnimBlendAssociation* self, float speed, int32_t a2);
// @abi 0x00599840 eax(ecx)
int32_t CPlayer_GetExecutionLevel_00599840(CPlayer* self);
// @abi 0x005D13C0 al()
uint8_t ReturnFalse_005D13C0();
// @abi 0x0059BC20 eax(ecx)
int32_t CPlayer_CanPickUp_0059BC20(CPlayer* self);

extern uint8_t vt_CPlayerTypeData_0065E78C[];
extern const int32_t g_StaminaHeals_0066751C;  // constant 0: resting never heals in this version

extern cAI_Manager_t g_AiManager_006E5F78;
extern Neo_StreamedAnimationManager* g_StreamedAnimationManager_00789470;
extern Camera_t* g_Camera_00789488;
extern Light_t* g_EntityLight_00788BEC;
extern Light_t* g_ExtraWorldLight_00788BF0;
extern int32_t g_LightsChanged_00788BE0;
extern float g_LightAlphaScale_006D0C90;

extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_FrameTime_006ECE68;
extern InputState_t g_InputState_0076BE7C;
extern int32_t g_ActiveCheats_0076BE40;
extern int32_t g_SelectedSlot_0075CF38;
extern SavedSlot_t g_SavedInventory_0076E460[NUM_SAVED_SLOTS];

extern bool g_ExecutionTimeValid_0076E5B2;  // an execution is running
extern int32_t g_CutsceneRunning_0078D584;
extern String_t g_ShadowRampName_0078957C;
extern int32_t g_ShadowRampSlice_00789584;
extern float g_ShadowRampFadeIn_00789588;
extern float g_ShadowRampFadeOut_0078958C;
extern uint8_t g_Marker_00758724;
extern String_t g_ExecutionRampTexture_00797718;  // texture name of the execution colour ramp
extern int32_t g_ColourRampTop_006DA17C;
extern uint8_t g_0076F860;
extern float g_ExecutionRampFadeOut_006D8F44;

extern bool g_Unknown_006D02CD;  // the player's body is drawn; false during free look
extern bool g_Unknown_0076F098;  // no extra light on the player while set
extern bool g_DrawReflections_00789462;  // the player's reflection is drawn even when his body is not (?)

extern float g_StaminaBands_006D0B78[NUM_STAMINA_BANDS];
extern BreathTimes_t g_BreathTimes_006D0BA0[NUM_STAMINA_BANDS];
extern int32_t g_BreathedIn_0076E5B4;
extern float g_NextBreathTime_0076E5B8;

extern float g_Unknown_00789544;
extern float g_Unknown_0076E37C;  // the value above before free look began
extern float g_Unknown_006D0C4C;  // and the one to use during it
extern float g_StressPerDamage_006F904C;
extern float g_PickupHoldTime_0076EB44;

void CPlayer_RenderInventory_005985F0(CPlayer* self);
void CPlayer_UpdateHolsterStraps_00599640(CPlayer* self);
}

static CInventory* InventoryOf(CPlayer* self)
{
    return (CInventory*)self->inventory;
}

static CCollectableTypeData* TypeDataOf(CCollectable* item)
{
    return (CCollectableTypeData*)item->typeData;
}

static float FrameTimeNotZero()
{
    float time = g_FrameTime_006ECE68;
    return time > 0.0f ? time : 0.0001f;
}

// Constructor: the defaults for what the player's ini record may leave out.
// @fn 0x004F5BD0 eax(ecx)
extern "C" CPlayerTypeData* CPlayerTypeData_Ctor_004F5BD0(CPlayerTypeData* self)
{
    CPedTypeData_Ctor_004F5840((CPedTypeData*)self, CLASS_PLAYER);
    self->vtable = (void**)vt_CPlayerTypeData_0065E78C;

    AT(Vec4, &self->camPosition, 0) = {0.0f, 0.0f, 0.0f, 0.0f};
    self->koRecoverySpeed = 1.0f;
    self->moveThresholds[0] = 0.5f;
    self->moveThresholds[1] = 0.9f;
    self->moveTransSpeed = 0.2f;
    self->acceleration[0] = 1.0f;
    self->acceleration[1] = 10.0f;
    self->stickDeadZone = 0.5f;
    self->monkeyStandTurnScale = 1.0f;
    self->zoomAimScale = 1.0f;
    self->zoomLevels[0] = 0.0f;
    self->zoomLevels[1] = 0.0f;
    self->zoomMoveScales[0] = 0.0f;
    self->zoomMoveScales[1] = 0.0f;
    self->zoomMaxZones[0] = 0.0f;
    self->zoomMaxZones[1] = 0.0f;
    AT(Vec4, &self->crosshairSizes, 0) = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, &self->minThrowVelocity, 0) = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, &self->maxThrowVelocity, 0) = {0.0f, 0.0f, 0.0f, 0.0f};
    self->skidTimer = 0.3f;
    self->aimLockonAngles[0] = 0.0f;
    self->aimLockonAngles[1] = 0.0f;
    self->executeStageTimes[0] = 0.0f;
    self->executeStageTimes[1] = 0.0f;
    self->qtmLength = 1.7f;
    self->qtmProbabilityBase = 20.0f;
    self->qtmProbabilityStaminaModifier = 10.0f;
    self->qtmProbabilityDeadBodyModifier = 10.0f;
    self->qtmProbabilitySoundModifier = 10.0f;

    self->aimZone1 = self->aimZone1Monkey = 0.0f;
    self->aimZone2 = self->aimZone2Monkey = 10.0f;
    self->aimZone3 = self->aimZone3Monkey = 20.0f;
    self->aimZone4 = self->aimZone4Monkey = 30.0f;
    self->aimZone5 = self->aimZone5Monkey = 40.0f;
    self->aimZone6 = self->aimZone6Monkey = 50.0f;
    self->aimZone7 = self->aimZone7Monkey = 60.0f;
    self->aimZone8 = self->aimZone8Monkey = 70.0f;
    self->aimZone9 = self->aimZone9Monkey = 80.0f;
    self->aimZone10 = self->aimZone10Monkey = 90.0f;
    return self;
}

// Creates the four bouquet items for their owner; ready is set when all of them exist.
// Like the original, does not survive running out of memory.
// @fn 0x00596B00 void(ecx,s0)
extern "C" void Bouquet_t_Create_00596B00(Bouquet_t* self, void* owner)
{
    const char* names[4] = {"bouquet_(ct)", "throwableBouquet_(CT)", "oneHandBouquet_(CT)", "TwoHandBouquet_(CT)"};

    for (int32_t i = 0; i < 4; i++) {
        CTypeData* typeData = FindTypeData_00410435(names[i]);
        if (typeData == nullptr)
            continue;
        void* memory = Mem_Alloc_00580ED0(sizeof(CWeaponCollectable));
        CCollectable* item = nullptr;
        if (memory != nullptr) {
            item = (CCollectable*)CWeaponCollectable_CWeaponCollectable_0052AC20((CWeaponCollectable*)memory,
                                                                                 (CCollectableTypeData*)typeData);
        }
        self->items[i] = item;
        item->owner = owner;
    }

    self->ready = true;
    for (int32_t i = 0; i < 4; i++)
        self->ready = self->ready && self->items[i] != nullptr;
}

// Notes what the player carries, for the next level or a checkpoint. A gun is saved with at least
// two rounds (three for item 5B), a severed head with the name of its model.
// @fn 0x00598210 void(ecx)
extern "C" void CPlayer_SaveInventory_00598210(CPlayer* self)
{
    if (self->inventory == nullptr)
        return;
    int32_t numSlots = (int32_t)InventoryOf(self)->numSlots;

    for (SavedSlot_t& slot : g_SavedInventory_0076E460) {
        slot.itemName[0] = '\0';
        slot.headName[0] = '\0';
        slot.ammo = -1;
        AT(uint8_t, &slot, 0x34) = 0;  // used
    }

    SavedSlot_t* saved = g_SavedInventory_0076E460;
    for (int32_t i = numSlots - 1; i >= 0; i--) {
        CCollectable* item = (CCollectable*)InventoryOf(self)->slots[i];
        if (item == nullptr)
            continue;

        memset(saved->itemName, 0, sizeof(saved->itemName));
        const CTypeData* typeData = (CTypeData*)item->typeData;
        strncpy(saved->itemName, typeData->nameLen != 0 ? typeData->name : nullptr, sizeof(saved->itemName) - 1);
        strncpy(saved->headName, "", sizeof(saved->headName) - 1);

        if (item->classFlags == CLASS_WEAPON) {
            CAmmoWeapon* weapon = (CAmmoWeapon*)((CWeaponCollectable*)item)->primaryShot;
            if (CWeapon_GetClass_00603490(weapon) == WEAPONCLASS_AMMO) {
                uint32_t ammo = weapon->clipAmmo + weapon->reserveAmmo;
                uint32_t minimum =
                    CCollectable_GetType_00526960((CCollectable*)weapon->collectable) == ITEM_5B ? 3 : 2;
                saved->ammo = (int32_t)(ammo < minimum ? minimum : ammo);
            }
        }
        if (strcmp(saved->itemName, "Severed_Head_(CT)") == 0) {
            const char* headName = (const char*)Frame_t_GetName_005C07A0(((Clump_t*)item->clump)->rootFrame);
            strncpy(saved->headName, headName, sizeof(saved->headName) - 1);
        }
        AT(uint8_t, saved, 0x34) = 1;
        saved++;
    }
    CPlayer_UpdatePlayTime_005981F0(self);
}

// Doubles the path cost of all links of the nav node the player is at, and puts those of the
// node he was at before back to normal.
// @fn 0x00598450 void(ecx)
extern "C" void CPlayer_UpdateNavNodeCosts_00598450(CPlayer* self)
{
    GraphNode_t*& costlyNode = AT(GraphNode_t*, self, 0x12C0);

    if (costlyNode != nullptr) {
        int32_t count = costlyNode->NumConnections;
        for (int32_t i = 0; i < count; i++) {
            GraphConnection_t* connection = GraphNode_t_GetConnection_0041A380(costlyNode, i);
            connection->Cost = (uint16_t)((uint32_t)GraphConnection_t_GetCost_004152F0(connection) >> 1);
        }
    }

    GraphNode_t* node = CAutoPed_GetCurrentNavNode_0051D480(self);
    if (node != nullptr) {
        int32_t count = node->NumConnections;
        for (int32_t i = 0; i < count; i++) {
            GraphConnection_t* connection = GraphNode_t_GetConnection_0041A380(node, i);
            connection->Cost = (uint16_t)(GraphConnection_t_GetCost_004152F0(connection) * 2);
        }
    }
    costlyNode = node;
}

// Tints the screen while the player is hidden in shadow and nobody has spotted him.
// @fn 0x00598500 void(ecx)
extern "C" void CPlayer_UpdateControllerLight_00598500(CPlayer* self)
{
    if (g_ExecutionTimeValid_0076E5B2)
        return;

    bool hidden = CCharacter_IsInShadow_00411EE7(self) != 0
        && cAI_Manager_t_IsPlayerSpotted_00427FF6(&g_AiManager_006E5F78) == 0;
    bool inCutscene = g_CutsceneRunning_0078D584 != 0;
    bool tinted = hidden && !inCutscene;

    bool& wasTinted = AT(bool, self, 0x139C);
    if (wasTinted == tinted)
        return;
    wasTinted = tinted;
    if (tinted) {
        CColourRamp_t_PushRamp_00606B80(RAMP_SHADOW, g_ShadowRampName_0078957C.text, g_ShadowRampSlice_00789584,
                                        inCutscene ? 0.0f : g_ShadowRampFadeIn_00789588);
    } else {
        CColourRamp_t_PushRamp_00606B80(RAMP_SHADOW, nullptr, 0, inCutscene ? 0.0f : g_ShadowRampFadeOut_0078958C);
    }
}

// Draws the carried items that are not in hand, in the player's light and with his alpha.
// @fn 0x005985F0 void(ecx)
extern "C" void CPlayer_RenderInventory_005985F0(CPlayer* self)
{
    if (self->fadeController != nullptr && EntityFadeController_GetAlpha_005841A0(self->fadeController) < 1.0f)
        return;

    const Vec4& light = AT(Vec4, &self->ambientColour, 0);
    for (uint32_t slot = 0; slot < InventoryOf(self)->numSlots; slot++) {
        if (slot == SLOT_SPECIAL)
            continue;
        CCollectable* item = (CCollectable*)InventoryOf(self)->slots[slot];
        if (item == nullptr || item == CCharacter_GetCurrentInventoryItem_00421A6F(self))
            continue;

        Clump_t* holsterClump = (Clump_t*)item->altClump;
        AT(Vec4, &item->ambientColour, 0) = light;
        if (holsterClump != nullptr) {
            Clump_t_ShowAllAtomics_005BBFA0(holsterClump);
            if (g_Unknown_006D02CD)
                Clump_t_RenderLit_005BBD50(holsterClump, (uint8_t)self->fadeAlpha, 1, 0, 0);
            continue;
        }

        if (item->animKey == nullptr && CCollectable_GetType_00526960(item) != ITEM_HEAD)
            continue;
        if (TypeDataOf(item)->collectableType == ITEM_HEAD)
            CCollectable_ApplyHeadTexture_00526EF0(item);
        Clump_t_ShowAllAtomics_005BBFA0((Clump_t*)item->clump);
        item->fadeAlpha = (uint8_t)self->fadeAlpha;
        AT(Vec4, &item->ambientColour, 0) = light;
        if (g_Unknown_006D02CD)
            CallThis<void>(VFUNC(item, 0x30), item);  // Render
        CEntity_RenderReflection_00433BA7(item);
    }
}

// Whether something in the lure slot class is carried but not in hand.
static bool CarriesLure(CPlayer* self)
{
    for (uint32_t slot = 0; slot < InventoryOf(self)->numSlots; slot++) {
        if (slot == SLOT_SPECIAL)
            continue;
        CCollectable* item = (CCollectable*)InventoryOf(self)->slots[slot];
        if (item != nullptr && item != CCharacter_GetCurrentInventoryItem_00421A6F(self)
            && TypeDataOf(item)->holsterSlot == SLOT_LURE)
            return true;
    }
    return false;
}

// Draws the player, the items on his body and what he carries. Without withItems only the body.
// @fn 0x00598760 void(ecx,s0)
extern "C" void CPlayer_Render_00598760(CPlayer* self, int32_t withItems)
{
    if (AT(int32_t, self, 0x3BC) == 5 || IsCrawlingAfterDive_00515260(self) || IsScopeOverlayShown_0053E0C0() == 1)
        return;

    World_t* litWorld = GetWorld_005C31C0(true);
    if (g_Unknown_0076F098)
        litWorld = nullptr;
    else if (litWorld != nullptr)
        AddExtraWorldLight_005C1560(litWorld);

    if (!g_Unknown_006D02CD && self->fadeAlpha > 0 && g_DrawReflections_00789462) {
        ToggleCullMode_0060A240();
        CEntity_RenderReflection_00433BA7(self);
        CCollectable* inHand = CCharacter_GetCurrentInventoryItem_00421A6F(self);
        if (inHand != nullptr && !String_t_Equals_005FDA80((String_t*)&inHand->name, "fists"))
            CEntity_RenderReflection_00433BA7(inHand);
        ToggleCullMode_0060A240();
    }

    bool transparent = (uint8_t)self->fadeAlpha < 0x80;
    if (withItems != 0) {
        bool hasLure = CarriesLure(self);
        // The empty bag shows only when there is no lure in it.
        Atomic_t* emptyBag = Clump_t_FindAtomicByName_005BBD20((Clump_t*)self->clump, "LurebagEmpty_(CT)");
        if (emptyBag != nullptr) {
            uint32_t flags = hasLure ? emptyBag->flags & ~ATOMIC_VISIBLE : emptyBag->flags | ATOMIC_VISIBLE;
            InventorySlot_t_SetGlow_0055AF50(emptyBag, flags);
        }
    }

    if (g_Unknown_006D02CD) {
        if (!transparent || withItems == 0)
            CPed_Render_004FCA60(self);
        if (transparent && withItems != 0)
            AddTransparentEntity_00402FB6(self);  // drawn later
    }
    if (withItems != 0 && (self->flags & ENTITY_FLAG_800) == 0)
        CPlayer_RenderInventory_005985F0(self);

    if (g_Unknown_006D02CD && withItems != 0 && (self->playerFlags & PLAYER_CARRYING_BODY) != 0) {
        const CEntity* carried = (CEntity*)self->carriedEntity;
        if ((carried->classFlags & CLASS_PED_BITS) != CLASS_PED_BITS) {
            Clump_t_ShowAllAtomics_005BBFA0((Clump_t*)carried->clump);
            carried = (CEntity*)self->carriedEntity;
            Clump_t_RenderLit_005BBD50((Clump_t*)carried->clump, (uint8_t)self->fadeAlpha, 1, 0, 0);
        }
    }
    if (litWorld != nullptr)
        RemoveExtraWorldLight_005C1580();
}

// Plays breathing in and out in turn while the player is tired; the more tired, the louder.
// @fn 0x005989F0 void(ecx)
extern "C" void CPlayer_UpdateBreathingSound_005989F0(CPlayer* self)
{
    if (self->actState == ACTSTATE_DEAD || g_StaminaBands_006D0B78[NUM_STAMINA_BANDS - 1] < self->stamina)
        return;

    float now = (float)(g_GameTimeMs_006ECE6C / 1000.0);
    if (!(g_NextBreathTime_0076E5B8 < now))
        return;

    float volume = (float)(1.0 - self->stamina);
    if (g_BreathedIn_0076E5B4 == 0) {
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, SOUND_BREATHE_IN, volume);
        int32_t band = CPlayer_GetStaminaBand_005989B0(self);
        g_BreathedIn_0076E5B4 = 1;
        g_NextBreathTime_0076E5B8 = (float)((double)g_BreathTimes_006D0BA0[band].afterIn + now);
    } else {
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, SOUND_BREATHE_OUT, volume);
        int32_t band = CPlayer_GetStaminaBand_005989B0(self);
        g_BreathedIn_0076E5B4 = 0;
        g_NextBreathTime_0076E5B8 = (float)((double)g_BreathTimes_006D0BA0[band].afterOut + now);
    }
}

// Lets the player look around freely, within limits that depend on his pose.
// @fn 0x00598D40 void(ecx)
extern "C" void CPlayer_StartFreeLook_00598D40(CPlayer* self)
{
    if ((self->playerFlags & (PLAYER_FREE_LOOK | PLAYER_FLAG_8000)) != 0)
        return;

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    int32_t state = bodyAnim->currentState;
    float minAngle = -90.0f;
    float maxAngle = 90.0f;
    if (state >= BODYSTATE_WALL_FIRST && state <= BODYSTATE_WALL_LAST) {
        if (CPedBodyAnim_t_IsWallPeekingLeft_004F76D0(bodyAnim) != 0) {
            minAngle = 0.0f;
            maxAngle = 150.0f;
        } else if (CPedBodyAnim_t_IsWallPeekingRight_004F7710(bodyAnim) != 0) {
            minAngle = -150.0f;
            maxAngle = 0.0f;
        } else if (bodyAnim->animIds[bodyAnim->currentState] == 0x7B4) {
            minAngle = 90.0f;
            maxAngle = 270.0f;
        }
    } else if (state == BODYSTATE_F
               && (bodyAnim->animIds[BODYSTATE_F] == 0x45B || bodyAnim->animIds[BODYSTATE_F] == 0x45D)) {
        minAngle = -45.0f;
    } else if (CPedBodyAnim_t_IsPeekingRight_004F7640(bodyAnim) != 0) {
        maxAngle = 45.0f;
    }

    StartFreeLook_005AF5A0(self, 150.0f, 150.0f, minAngle, maxAngle, 1);
    self->playerFlags |= PLAYER_FREE_LOOK;
    CPed_SetCombatStanceTimer_00503280(self, 0);
    g_Unknown_0076E37C = g_Unknown_00789544;
    g_Unknown_006D02CD = false;
    g_Unknown_00789544 = g_Unknown_006D0C4C;
}

// Changes the selected inventory slot with the four slot buttons or a push of the stick.
// Choosing the selected slot again selects slot 0.
// @fn 0x00598F80 void(ecx)
extern "C" void CPlayer_UpdateInventorySelection_00598F80(CPlayer* self)
{
    const double limit = 0.8f;
    float& stickX = AT(float, self, 0x1108);
    float& stickY = AT(float, self, 0x110C);
    float previousX = stickX;
    float previousY = stickY;
    stickX = g_InputState_0076BE7C.moveX;
    stickY = g_InputState_0076BE7C.moveY;

    int32_t slot;
    if (IsActionActive_004040A2(ACTION_SLOT_LEFT, 0) != 0 || (stickX < -limit && previousX >= -limit))
        slot = 3;
    else if (IsActionActive_004040A2(ACTION_SLOT_RIGHT, 0) != 0 || (stickX > limit && previousX <= limit))
        slot = 2;
    else if (IsActionActive_004040A2(ACTION_SLOT_Y_PLUS, 0) != 0 || (stickY > limit && previousY <= limit))
        slot = 1;
    else if (IsActionActive_004040A2(ACTION_SLOT_Y_MINUS, 0) != 0 || (stickY < -limit && previousY >= -limit))
        slot = 4;
    else
        return;

    if (InventoryOf(self)->slots[slot] == nullptr)
        return;
    Inventory_SelectSlot_0054BFF0(g_SelectedSlot_0075CF38 != slot ? slot : 0);
}

// Recovers stamina, faster at rest than on the move, after a pause. At 0.4 he can run again.
// @fn 0x005992F0 void(ecx)
extern "C" void CPlayer_UpdateStamina_005992F0(CPlayer* self)
{
    const CPlayerTypeData* typeData = (CPlayerTypeData*)self->typeData;
    if (self->health <= 0.0f)
        return;

    float recoveryTime;  // seconds from empty to full
    if (CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) == 0)
        recoveryTime = typeData->staminaRecoveryStill;
    else if (CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) != 0
             && (self->canRun == 0 || self->inputs[INPUT_27] == 0))
        recoveryTime = typeData->staminaRecoveryRunning;
    else
        recoveryTime = typeData->staminaRecoveryMoving;

    if (self->staminaDelay > 0.0f) {
        self->staminaDelay = (float)((double)self->staminaDelay - FrameTimeNotZero());
    } else {
        if (self->stamina < 1.0f) {
            float stamina = (float)((double)FrameTimeNotZero() / recoveryTime + self->stamina);
            self->stamina = stamina;
            if (stamina > 1.0f)
                self->stamina = 1.0f;
        }
        if (g_StaminaHeals_0066751C != 0
            && (double)(uint32_t)((CTypeData*)self->typeData)->hitPoints > self->health) {
            float health = (float)((double)GetFrameDelta_004892F0() / recoveryTime * 25.0 + self->health);
            CEntity_SetHealth_004E1D20(self, health);
            float maxHealth = (float)(uint32_t)((CTypeData*)self->typeData)->hitPoints;
            if (maxHealth < self->health)
                CEntity_SetHealth_004E1D20(self, maxHealth);
        }
    }

    if (self->stamina >= (double)0.4f)
        self->canRun = 1;
}

// Damages the player: he may be made to stand up, gets stressed, and the scope view shakes.
// Returns 0 if the damage had no effect.
// @fn 0x00599540 eax(ecx,s0,s1,s2,s3:b)
extern "C" int32_t CPlayer_Damage_00599540(CPlayer* self, float damage, int32_t damageClass, word_t a3, bool canStandUp)
{
    if ((uint8_t)CPed_IsCrouching_004F8D70(self) != 0 && AT(uint8_t, self, 0x12ED) != 0 && canStandUp
        && !CPed_IsTransitionShapeBlocked_004F91C0(self, 6)) {
        EndCrouch_00516850(self->m_pBodyAnim);
    }
    CPlayer_AddStress_00598960(self, (float)((double)g_StressPerDamage_006F904C * damage));

    if ((self->playerFlags & PLAYER_INVULNERABLE) != 0)
        return 1;
    if (CEntity_ApplyDamage_004E73E0(self, damage, damageClass, a3, 0) == 0)
        return 0;

    int32_t state = self->m_pBodyAnim->currentState;
    if (state != BODYSTATE_E && state != BODYSTATE_2D && state != BODYSTATE_2E && self->health > 0.0f) {
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, SOUND_PLAYER_HIT, 1.0f);
        if (IsScopeOverlayActive_00598150() != 0) {
            self->cameraShake[0].timer = 1.0f;
            self->cameraShake[0].amplitudeScale = 4.0f;
            self->cameraShake[0].speedScale = 10.0f;
        }
    }
    return 1;
}

// Poses the two bones of the shoulder strap: fitted to the item on the back when there is one
// that is not in hand, otherwise as they were the first time this ran.
// @fn 0x00599640 void(ecx)
extern "C" void CPlayer_UpdateHolsterStraps_00599640(CPlayer* self)
{
    const CAnimBlendClumpData_t* blendData = (CAnimBlendClumpData_t*)((Clump_t*)self->clump)->extraData;
    int32_t bone1 = Hierarchy_t_FindBoneIndex_005BB800((Clump_t*)self->clump, BONE_STRAP_1);
    int32_t bone2 = Hierarchy_t_FindBoneIndex_005BB800((Clump_t*)self->clump, BONE_STRAP_2);
    if (bone1 == -1 || bone2 == -1)
        return;

    CAnimBlendFrameData_t* frame1 = &((CAnimBlendFrameData_t*)blendData->frames)[bone1];
    CAnimBlendFrameData_t* frame2 = &((CAnimBlendFrameData_t*)blendData->frames)[bone2];
    CCollectable* backItem = (CCollectable*)InventoryOf(self)->slots[SLOT_BACK];

    Quat& restRotation1 = AT(Quat, self, 0x1278);
    Vec4& restPosition1 = AT(Vec4, self, 0x1288);
    Quat& restRotation2 = AT(Quat, self, 0x1298);
    Vec4& restPosition2 = AT(Vec4, self, 0x12A8);
    int32_t& haveRestPose = AT(int32_t, self, 0x12B8);
    if (haveRestPose == 0) {
        Hierarchy_t_UnpackBoneKey_005BB870(Hierarchy_t_FindBoneKey_005BB840((Clump_t*)self->clump, BONE_STRAP_1),
                                           &restRotation1, &restPosition1.x);
        Hierarchy_t_UnpackBoneKey_005BB870(Hierarchy_t_FindBoneKey_005BB840((Clump_t*)self->clump, BONE_STRAP_2),
                                           &restRotation2, &restPosition2.x);
        haveRestPose = 1;
    }

    // In a frame the position is at +0 and the rotation at +10.
    if (backItem != nullptr && backItem != CCharacter_GetCurrentInventoryItem_00421A6F(self)) {
        CCollectableTypeData* typeData = TypeDataOf(backItem);
        AT(Quat, frame1, 0x10) = typeData->strap1Rotation;
        AT(Vec4, frame1, 0) = AT(Vec4, &typeData->strap1Translation, 0);
        AT(Quat, frame2, 0x10) = typeData->strap2Rotation;
        AT(Vec4, frame2, 0) = AT(Vec4, &typeData->strap2Translation, 0);
    } else {
        AT(Quat, frame1, 0x10) = restRotation1;
        AT(Vec4, frame1, 0) = restPosition1;
        AT(Quat, frame2, 0x10) = restRotation2;
        AT(Vec4, frame2, 0) = restPosition2;
    }
}

// Prepares a jump execution of executionTarget: notes where the victim is, jumps, and requests
// the animation for the weapon in hand.
// @fn 0x00599950 void(ecx)
extern "C" void CPlayer_PrepareJumpExecution_00599950(CPlayer* self)
{
    const CEntity* victim = (CEntity*)self->executionTarget;
    self->executionStartTime = g_GameTimeMs_006ECE6C + 300;
    self->pendingTarget = self->executionTarget;
    self->executionPending = true;
    self->pendingExecutionType = EXECUTION_JUMP;
    AT(bool, self, 0x12E5) = AT(int32_t, self, 0x1184) != 0;  // copied back to +1184 at the start
    AT(Vec4, &self->executionPosition, 0) = AT(Vec4, ((Clump_t*)victim->clump)->rootFrame->local.m[3], 0);

    Sub_0058B9C0((CCharacterPhysics*)self->physics);
    bool moving = CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) != 0
        || CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim) != 0;
    if ((self->pedFlags & PED_FLAG_400) == 0 && StartJump_00517A10(self, moving))
        CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);

    int32_t animGroup = CWeaponCollectable_GetAnimGroup_00527320(CCharacter_GetCurrentInventoryItem_00421A6F(self));
    if (animGroup == 0x56)
        animGroup = 0x2D;
    int32_t handle =
        StreamedAnimationManager_RequestAnimation_005864A0(g_StreamedAnimationManager_00789470, animGroup, 0);
    self->executionHeading = self->heading;
    self->executionAnimHandle = handle;
}

// Points the two world lights as the camera, tilted 60 degrees about its x axis one way and the other
// (so up and down, not left and right), and gives the extra one
// the player's light colour.
// @fn 0x00599BB0 void(ecx)
extern "C" void CPlayer_UpdateWorldLights_00599BB0(CPlayer* self)
{
    const Vec4 xAxis = {1.0f, 0.0f, 0.0f, 0.0f};

    Frame_t* frame = g_EntityLight_00788BEC->frame;
    if (frame != nullptr) {
        Matrix_t_operatorAssign_004ADEE0(&frame->local, &((Frame_t*)g_Camera_00789488->frame)->local);
        Frame_t_Rotate_005C0A30(frame, &xAxis, 60.0f);
        Frame_t_MarkDirty_005C0820(frame);
    }
    frame = g_ExtraWorldLight_00788BF0->frame;
    if (frame != nullptr) {
        Matrix_t_operatorAssign_004ADEE0(&frame->local, &((Frame_t*)g_Camera_00789488->frame)->local);
        Frame_t_Rotate_005C0A30(frame, &xAxis, -60.0f);
        Frame_t_MarkDirty_005C0820(frame);
    }

    Vec4 colour = AT(Vec4, &self->ambientColour, 0);
    colour.w *= g_LightAlphaScale_006D0C90;
    g_LightsChanged_00788BE0 = 1;
    AT(Vec4, g_ExtraWorldLight_00788BF0->colour, 0) = colour;
}

// Stops the execution animations of the player, the victim and the environment object at a given
// time, or lets them run again.
// @fn 0x00429716 void(ecx,s0:b,s1)
extern "C" void CPlayer_FreezeExecutionAnims_00429716(CPlayer* self, bool freeze, float time)
{
    if (!g_ExecutionTimeValid_0076E5B2 && AT(int32_t, self, 0x1180) == 0)
        return;
    float speed = freeze ? 0.0f : 1.0f;

    if (freeze)
        CAnimBlendAssociation_SetCurrentTime_004AAA10(CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim), time);
    CAnimBlendAssociation_SetSpeed_004AABA0(CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim), speed, 0);

    const CPed* victim = (CPed*)self->executionTarget;
    if (victim != nullptr) {
        CPedBodyAnim_t* bodyAnim = victim->m_pBodyAnim;
        bool freezeVictim = freeze && bodyAnim->currentState == BODYSTATE_USE_SWITCH;
        if (freezeVictim)
            CAnimBlendAssociation_SetCurrentTime_004AAA10(CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim), time);
        CAnimBlendAssociation_SetSpeed_004AABA0(CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim),
                                                freezeVictim ? 0.0f : 1.0f, 0);
    }

    const EnvironmentalExecution* execution = (EnvironmentalExecution*)self->environmentObject;
    if (execution == nullptr)
        return;
    const CEntity* object = (CEntity*)execution->objectEntity;
    if (object == nullptr || object->currentAnim == nullptr)
        return;
    if (freeze)
        CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)object->currentAnim, time);
    CAnimBlendAssociation_SetSpeed_004AABA0((CAnimBlendAssociation*)object->currentAnim, speed, 0);
}

// Creates an item and gives it to the player in place of what was in its slot. Null if he has one
// already, there is no such type, or he cannot take it.
// @fn 0x0059A560 eax(ecx,s0)
extern "C" CCollectable* CPlayer_GiveItem_0059A560(CPlayer* self, const String_t* typeName)
{
    if (CInventory_CountItemsOfType_00572600(InventoryOf(self), typeName) != 0)
        return nullptr;
    CTypeData* typeData = FindTypeData_00410435(typeName->text);
    if (typeData == nullptr)
        return nullptr;

    CCollectable* item = (CCollectable*)CreateEntity_004E12A0(typeData);
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self) != nullptr)
        CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self));  // result not used

    CInventory* inventory = InventoryOf(self);
    void* replaced = inventory->slots[CCollectable_GetSlotClass_00526970(item)];
    if (CallThis<int32_t>(VFUNC(item, 0x78), item, (void*)self, 1, 1, 0) == 0) {
        CallThis<void>(VFUNC(item, 0), item, 1);  // delete
        return nullptr;
    }
    if (replaced != nullptr)
        CallThis<void>(VFUNC(replaced, 0), replaced, 1);  // delete
    if (CCollectable_GetSlotClass_00526970(item) == SLOT_BACK)
        CPlayer_UpdateHolsterStraps_00599640(self);
    return item;
}

// Tints the screen more with each execution level while the execute button is held, and takes the
// tint away afterwards.
// @fn 0x0059B390 void(ecx)
extern "C" void CPlayer_UpdateExecutionLight_0059B390(CPlayer* self)
{
    if (g_ActiveCheats_0076BE40 == CHEAT_20)
        return;

    float& tintLeftTime = AT(float, self, 0x13A4);  // how long a tint has been left over
    if (g_Marker_00758724 != 0 && self->executionHoldTime > 0.0f && !g_ExecutionTimeValid_0076E5B2) {
        int32_t level = CPlayer_GetExecutionLevel_00599840(self);
        if (self->executionLightLevel != level) {
            const CPlayerTypeData* typeData = (CPlayerTypeData*)self->typeData;
            float fadeTime = 1.0f;
            self->executionLightLevel = level;
            if (level == 0)
                fadeTime = typeData->executeStageTimes[0];
            else if (level > 0 && level <= 2)
                fadeTime = typeData->executeStageTimes[1] - typeData->executeStageTimes[0];
            CColourRamp_t_PushRamp_00606B80(RAMP_EXECUTION, g_ExecutionRampTexture_00797718.text, level + 1, fadeTime);
        }
        tintLeftTime = 0.0f;
    } else if (self->executionLightLevel >= 0) {
        if (!g_ExecutionTimeValid_0076E5B2)
            CColourRamp_t_PushRamp_00606B80(RAMP_EXECUTION, nullptr, 0, 1.0f);
        self->executionLightLevel = -1;
        tintLeftTime = 0.0f;
    }
    if (self->executionLightLevel >= 0)
        return;

    if (g_ExecutionTimeValid_0076E5B2 || g_ColourRampTop_006DA17C != RAMP_EXECUTION || g_0076F860 != 0)
        return;
    word_t texture = 0;
    word_t slice = 0;
    CColourRamp_t_GetStackEntry_00605E80(RAMP_EXECUTION, &texture, &slice);
    if (texture == 0)
        return;
    if (tintLeftTime > (double)0.1f) {
        CColourRamp_t_PushRamp_00606B80(RAMP_EXECUTION, nullptr, 0, g_ExecutionRampFadeOut_006D8F44);
        tintLeftTime = 0.0f;
    } else {
        tintLeftTime = (float)((double)GetFrameDelta_004892F0() + tintLeftTime);
    }
}

// Holding the pickup button swaps the item nearby for the one of another type carried in its slot (with
// that slot empty nothing is taken here); letting it go early counts as input 4 instead.
// pickupTimer is the time held, -1 once the hold has been dealt with.
// @fn 0x0059BC90 void(ecx)
extern "C" void CPlayer_UpdatePickup_0059BC90(CPlayer* self)
{
    AT(bool, self, 0x12EE) = false;
    bool altControls = ReturnFalse_005D13C0() != 0;  // never in this version
    int32_t button = altControls ? INPUT_ALT_PICKUP : INPUT_PICKUP;

    if (self->inputs[button] == 0 || (self->playerFlags & PLAYER_CARRYING_BODY) != 0) {
        if (self->pickupTimer != 0.0f) {
            if (self->pickupTimer < g_PickupHoldTime_0076EB44 && self->pickupTimer > 0.0f)
                self->inputs[INPUT_4] = 1;
            self->pickupTimer = 0.0f;
        }
        return;
    }

    self->inputs[INPUT_4] = 0;
    self->inputs[INPUT_43] = 0;
    if (self->nearbyPickup != nullptr)
        AT(bool, self, 0x12EE) = true;

    if (self->pickupTimer < g_PickupHoldTime_0076EB44) {
        if (self->pickupTimer >= 0.0f)
            self->pickupTimer = (float)((double)GetFrameDelta_004892F0() + self->pickupTimer);
        return;
    }
    if (self->nearbyPickup == nullptr) {
        self->pickupTimer = 0.0f;
        return;
    }

    self->inputs[INPUT_43] = 0;
    int32_t sameSlotAsInHand = 0;
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self) != nullptr) {
        int32_t slotInHand = CCollectable_GetSlotClass_00526970(CCharacter_GetCurrentInventoryItem_00421A6F(self));
        if (slotInHand == CCollectable_GetSlotClass_00526970((CCollectable*)self->nearbyPickup))
            sameSlotAsInHand = 1;
    }

    CInventory* inventory = InventoryOf(self);
    CCollectable* replaced =
        (CCollectable*)inventory->slots[CCollectable_GetSlotClass_00526970((CCollectable*)self->nearbyPickup)];
    if (CPlayer_CanPickUp_0059BC20(self) != 0 && replaced != nullptr) {
        int32_t replacedType = CCollectable_GetType_00526960(replaced);
        if (replacedType != CCollectable_GetType_00526960((CCollectable*)self->nearbyPickup)) {
            CallThis<int32_t>(VFUNC(self->nearbyPickup, 0x78), self->nearbyPickup, (void*)self, 1, sameSlotAsInHand, 1);
            if (altControls)
                self->inputs[INPUT_ALT_PICKUP] = 0;
        }
    }
    self->pickupTimer = -1.0f;
}

// Adds the rounds of an ammo item to the gun it is for, if the player has that gun and is not
// reloading it. Returns 1 if any were taken.
// @fn 0x0059BE30 eax(ecx,s0)
extern "C" int32_t CPlayer_TakeAmmo_0059BE30(CPlayer* self, CCollectable* ammoItem)
{
    uint32_t rounds;
    int32_t guns[3] = {0, 0, 0};  // item types that take this ammo, 0 for none
    switch (CCollectable_GetType_00526960(ammoItem)) {
    case 0x68:
        rounds = 10;
        guns[0] = 0x5B;
        break;
    case 0x69:
        rounds = 8;
        guns[0] = 0x2E;
        guns[1] = 0x2F;
        guns[2] = 0x34;
        break;
    case 0x6A:
        rounds = 12;
        guns[0] = 0x28;
        guns[1] = 0x29;
        guns[2] = 0x30;
        break;
    case 0x6B:
        rounds = 30;
        guns[0] = 0x2C;
        guns[1] = 0x2D;
        guns[2] = 0x31;
        break;
    case 0x6C:
        rounds = 6;
        guns[0] = 0x33;
        break;
    case 0x6D:
        rounds = 6;
        guns[0] = 0x32;
        guns[1] = 0x5F;
        break;
    case 0x80:
        rounds = 4;
        guns[0] = 0x7F;
        break;
    case 0x84:
        rounds = 10;
        guns[0] = 0x83;
        break;
    case 0x85:
        rounds = 1;
        guns[0] = 0x83;
        break;
    default:
        return 0;
    }

    CWeaponCollectable* gun = nullptr;
    for (int32_t i = 0; i < 3 && gun == nullptr && guns[i] != 0; i++)
        gun = CInventory_FindItemByTypeId2_005726F0(InventoryOf(self), guns[i]);
    if (gun == nullptr)
        return 0;

    CAmmoWeapon* weapon = (CAmmoWeapon*)gun->primaryShot;
    if (CWeapon_GetClass_00603490(weapon) != WEAPONCLASS_AMMO)
        return 0;
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self) == gun
        && CPedTorsoAnim_t_IsReloading_004A7700(self->m_pTorsoAnim) != 0)
        return 0;
    return CAmmoWeapon_AddReserveAmmo_00603830(weapon, rounds) != 0;
}
