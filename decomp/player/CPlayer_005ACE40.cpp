// CPlayer: what the player does each frame. ProcessControls turns the inputs into movement, blocking, executions,
// lock-on, inventory and stance changes; Process is the per-frame update around it (pick-ups, scope zoom, lighting).
#include <float.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ExecutionData_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/MouseGesture_t.h"
#include "mh2/classes/QteGame_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/cMusicManager.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_LOCKED_ON = 0x1,
    PLAYER_FROZEN = 0x200,
    PLAYER_FLAG_800 = 0x800,  // (?) the camera pitch is released when the lock ends
    PLAYER_FLAG_2000 = 0x2000,
    PLAYER_FREE_LOOK = 0x40000,
    PLAYER_BLOCK_1 = 0x80000,   // (?) which attack button was pressed last in a grapple
    PLAYER_BLOCK_2 = 0x100000,  // (?)
    PLAYER_CARRYING_BODY = 0x200000,
    PLAYER_LOCK_OFF = 0x4000000,        // (?) lock-on has been switched off by hand
    PLAYER_LEDGE_CHECK = 0x10000000,    // (?) the player may not move
    PLAYER_WEAPON_SWITCH_HELD = 0x20000000,
    PLAYER_FLAG_40000000 = 0x40000000,  // (?) the stick was pulled back in the first half of body state 8
    PLAYER_IGNORE_HELD_ATTACK = 0x80000000,  // (?) wait for the attack button to be released
};

enum : uint32_t {
    PED_AIMING = 0x200,         // CPed::pedFlags
    PED_GRAPPLING = 0x40000,    // holds another character
    PED_GRAPPLED = 0x80000,     // is held by another character
    PED_FLAG_1000000 = 0x1000000,

    AUTOPED_FLAG_2 = 0x2,       // CAutoPed::autoPedFlags

    ENTITY_REMOVED = 0x2,       // CEntity::flags
    ENTITY_FLAG_80 = 0x80,
    CLASS_PED_BITS = 0x7,       // all three set in CEntity::classFlags: a character
    CLASS_COLLECTABLE = 0x1001,
    TYPE_FLAG_400000 = 0x400000,
};

enum : int32_t {
    GAME_STATE_PLAYING = 1,

    // CPed::pedState
    PED_STATE_NONE = 0,
    PED_STATE_SNEAK = 3,  // (?) the default for the player
    PED_STATE_CROUCH = 6,
    PED_STATE_DIVE = 8,   // (?)
    PED_STATE_WALL_A = 10,
    PED_STATE_WALL_B = 13,
    PED_STATE_WALL_C = 14,
    PED_STATE_WALL_D = 17,

    // CPed::moveMode
    MOVE_NONE = 0,
    MOVE_WALK = 1,
    MOVE_RUN = 2,
    MOVE_SPRINT = 3,

    // CPedBodyAnim_t states
    BODY_STATE_8 = 8,
    BODY_STATE_0E = 0x0E,
    BODY_STATE_PEEK = 0x0F,
    BODY_STATE_JUMP_FIRST = 0x16,
    BODY_STATE_JUMP_LAST = 0x1A,
    BODY_STATE_GRAPPLE_FIRST = 0x27,
    BODY_STATE_GRAPPLE_LAST = 0x2F,
    BODY_STATE_USE = 0x30,
    BODY_STATE_FIRST_WALL = 0x31,
    BODY_STATE_WALL_FIRE = 0x37,  // the last wall state
    BODY_STATE_43 = 0x43,
    BODY_STATE_CROUCH = 0x44,
    BODY_STATE_CRAWL = 0x45,
    BODY_STATE_CROUCH_IDLE = 0x46,
    BODY_STATE_CROUCH_TURN = 0x47,
    BODY_STATE_CROUCH_SIDESTEP = 0x49,
    BODY_STATE_CROUCH_UP = 0x4A,

    // CPed::inputs
    INPUT_ACTION = 0,
    INPUT_1 = 1,  // hug or leave a wall
    INPUT_LOOK_BEHIND = 2,
    INPUT_4 = 4,  // pick up a body or a gas can
    INPUT_PICKUP = 5,
    INPUT_6 = 6,
    INPUT_ATTACK = 7,
    INPUT_ATTACK_2 = 8,
    INPUT_ATTACK_9 = 9,
    INPUT_ATTACK_10 = 10,
    INPUT_BLOCK = 12,
    INPUT_INVENTORY = 15,  // (?)
    INPUT_UP = 17,
    INPUT_DOWN = 18,
    INPUT_LEFT = 19,
    INPUT_RIGHT = 20,
    INPUT_ZOOM_IN = 25,
    INPUT_ZOOM_OUT = 26,
    INPUT_RUN = 27,  // needs stamina
    INPUT_WALK = 28,
    INPUT_29 = 29,
    INPUT_LOCK_ON = 32,
    INPUT_TOGGLE_LOCK = 33,
    INPUT_FREE_LOOK = 38,
    INPUT_SLOT_3 = 39,
    INPUT_SLOT_2 = 40,
    INPUT_SLOT_1 = 41,
    INPUT_SLOT_4 = 42,
    INPUT_PREV_SLOT = 43,
    INPUT_NEXT_SLOT = 44,
    INPUT_CRAWL = 45,
    INPUT_46 = 46,
    INPUT_EXECUTE = 53,
    INPUT_COUNT = 54,

    // CPed::executionState while one is being prepared, and the matching CPlayer::executionType
    EXECUTION_STATE_WEAPON = 3,
    EXECUTION_STATE_ENVIRONMENT = 4,
    EXECUTION_STATE_JUMP = 5,
    EXECUTION_WEAPON = 0,
    EXECUTION_ENVIRONMENT = 1,
    EXECUTION_JUMP = 2,

    ITEM_TYPE_16 = 0x10,
    ACTION_USE_OBJECT = 5,  // CPlayer::selectedWeaponSlot, which is really the current action
    EVENT_PICKUP = 0x0B,
    SOUND_PICKUP_HEALTH = 4,
    SOUND_PICKUP_AMMO = 5,
    QTE_FAILED = 4,     // (?)
    QTE_SUCCEEDED = 5,  // (?)
};

static const float kStickCentre = 128.0f;

extern "C" {
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_FrameTime_006ECE68;
extern float g_BreakFreeStep_006D02B8;    // 0.25, taken off by each attack input while grappled
extern float g_PickupRangeSq_006D02BC;    // 1.1
extern float g_PickupHoldTime_0076EB44;
extern float g_JumpForwardInput_0076BE80;
extern float g_Unknown_0076E5E4;
extern float g_ViewScale_00788C4C;  // one over the zoom
extern uint8_t g_Unknown_0076F4BC;          // (?) pick-ups and the inventory are allowed
extern uint8_t g_CheatFlag_0076BE50;
extern uint8_t g_LockOnToggled_0076E5EA;          // (?)
extern bool g_Unknown_0076E5B3;     // stops the game clock; the inventory selector is open
extern int32_t g_Paused_0078949C;
extern int32_t g_CutsceneRunning_0078D584;
extern int32_t g_GameState_006D3834;
extern int32_t g_InputMode_0076E5EC;
extern int32_t g_Unknown_007894A4;  // (?) set while there is no player
extern int32_t g_Unknown_007894A8;          // (?) allows input although 7894A4 is set
extern CPlayer* g_Player_00789490;
extern Camera_t* g_Camera_00789488;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern ExecutionData_t* g_ExecutionData_0077B4DC;
extern cMusicManager g_MusicManager_006FC1B8;
extern QteGame_t g_QteGame_0076DFD0;

// @abi 0x005C3BD0 eax(s0)
word_t SetPaused_005C3BD0(word_t paused);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x0051D730 eax(ecx)
word_t CAutoPed_GetAction500_0051D730(CAutoPed* self);
// @abi 0x0048BDC0 eax(ecx)
int32_t CPedBodyAnim_t_IsPeekFinished_0048BDC0(CPedBodyAnim_t* self);
// @abi 0x004034F6 eax(ecx)
int32_t CPedBodyAnim_t_IsStandingState_004034F6(CPedBodyAnim_t* self);
// @abi 0x005D13C0 al()
uint8_t ReturnFalse_005D13C0();
// @abi 0x00598D40 void(ecx)
void CPlayer_StartFreeLook_00598D40(CPlayer* self);
// @abi 0x00598EB0 void(ecx)
void CPlayer_StopFreeLook_00598EB0(CPlayer* self);
// @abi 0x00598060 void(ecx,s0)
void CPlayer_SetFrozen_00598060(CPlayer* self, int32_t frozen);
// @abi 0x004F8DA0 al(ecx)
uint8_t Sub_004F8DA0(CPed* self);
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x00599EA0 al(s0)
uint8_t CPlayer_IsWeaponSlotEnabled_00599EA0(word_t slot);
// @abi 0x00430B41 eax(ecx)
int32_t CPed_IsCrouching_00430B41(CPed* self);
// @abi 0x0059B9C0 void(ecx)
void CPlayer_UpdateExecutionHold_0059B9C0(CPlayer* self);
// @abi 0x005A9300 void(ecx)
void CPlayer_UpdateExecutionHoldState_005A9300(CPlayer* self);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x005981A0 eax(ecx)
word_t CPlayer_IsExecutionPending_005981A0(CPlayer* self);
// @abi 0x005A2E80 void(ecx,s0)
void CPlayer_CheckJumpExecution_005A2E80(CPlayer* self, int32_t start);
// @abi 0x005A5ED0 void(ecx,s0)
void CPlayer_CheckEnvironmentExecution_005A5ED0(CPlayer* self, int32_t start);
// @abi 0x005A3280 void(ecx,s0)
void CPlayer_CheckExecution_005A3280(CPlayer* self, int32_t start);
// @abi 0x00594420 eax()
MouseGesture_t* MouseGesture_t_GetInstance_00594420();
// @abi 0x005941B0 void(ecx,s0)
void MouseGesture_t_SetGesture_005941B0(MouseGesture_t* self, int32_t gesture);
// @abi 0x004C5BF0 void(ecx,s0)
void cMusicManager_StopExecutionAudio_004C5BF0(cMusicManager* self, int32_t index);
// @abi 0x004230FF eax()
ExecutionData_t* GetExecutionData_004230FF();
// @abi 0x005B5BC0 void(ecx)
void ExecutionData_t_HidePrompts_005B5BC0(ExecutionData_t* self);
// @abi 0x005A7150 void(ecx)
void CPlayer_ClearLockTarget_005A7150(CPlayer* self);
// @abi 0x005A9640 void(ecx)
void CPlayer_UpdateExecutionQte_005A9640(CPlayer* self);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x005B5AD0 eax(ecx)
ExecutionData_t* ExecutionData_t_Ctor_005B5AD0(ExecutionData_t* self);
// @abi 0x0059BC90 void(ecx)
void CPlayer_UpdatePickup_0059BC90(CPlayer* self);
// @abi 0x00598150 eax()
int32_t IsScopeOverlayActive_00598150();
// @abi 0x0059BC20 eax(ecx)
int32_t CPlayer_CanPickUp_0059BC20(CPlayer* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x0054BFF0 void(s0)
void Inventory_SelectSlot_0054BFF0(int32_t slot);
// @abi 0x0054C230 void()
void Inventory_SelectPrev_0054C230();
// @abi 0x0054C290 void()
void Inventory_SelectNext_0054C290();
// @abi 0x0054C040 void()
void Inventory_CloseSelector_0054C040();
// @abi 0x0059D690 void(ecx,s0)
void CPlayer_SetTargetPitch_0059D690(CPlayer* self, float pitch);
// @abi 0x0041F091 void(ecx,s0)
void CPlayer_UpdateLockTarget_0041F091(CPlayer* self, int32_t allowed);
// @abi 0x004F7580 eax(ecx)
int32_t CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(CPedBodyAnim_t* self);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x004F75C0 eax(ecx)
int32_t CPedBodyAnim_t_IsWallFireInProgress_004F75C0(CPedBodyAnim_t* self);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x004F84F0 void(ecx,s0)
void CPed_SetPedState_004F84F0(CPed* self, word_t state);
// @abi 0x00505360 void(ecx,s0,s1)
void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force);
// @abi 0x00506470 eax(ecx,s0)
int32_t CPed_FindWallToHug_00506470(CPed* self, int32_t enter);
// @abi 0x004F8570 eax(ecx,s0)
int32_t CPed_TryStartCrawl_004F8570(CPed* self, int32_t start);
// @abi 0x005A5D40 void(ecx,s0,s1,s2)
void CPlayer_DropCarried_005A5D40(CPlayer* self, int32_t quick, int32_t keepBodyAnim, int32_t bodyOnly);
// @abi 0x005A4080 void(ecx,s0)
void CPlayer_ChooseAction_005A4080(CPlayer* self, int32_t perform);
// @abi 0x00507200 void(ecx)
void CPed_UpdateBodyState_00507200(CPed* self);
// @abi 0x0059C240 eax(ecx,s0,s1)
int32_t CPlayer_PickUpBody_0059C240(CPlayer* self, int32_t wantGasCan, int32_t pickUp);
// @abi 0x005978D0 void(ecx)
void QteGame_t_Process_005978D0(QteGame_t* self);

// @abi 0x00598450 void(ecx)
void CPlayer_UpdateNavNodeCosts_00598450(CPlayer* self);
// @abi 0x00516D00 void(s0)
void TryStandUp_00516D00(CPed* ped);
// @abi 0x005A3170 void(ecx)
void CPlayer_UpdateGasPouring_005A3170(CPlayer* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00547CF0 eax()
int32_t SaveProfile_t_GetControllerSetup_00547CF0();
// @abi 0x0059A530 void(ecx,s0)
void CPlayer_SetInputMode_0059A530(CPlayer* self, int32_t mode);
// @abi 0x005ABCA0 void(ecx)
void CPlayer_ProcessInput_005ABCA0(CPlayer* self);
// @abi 0x0059A620 void(ecx)
void CPlayer_UpdatePitch_0059A620(CPlayer* self);
// @abi 0x0059C000 void(ecx)
void CPlayer_UpdateGunBlocked_0059C000(CPlayer* self);
// @abi 0x007CFD30 eax(ecx,s0)
void* CPedSpace_GetNearbyEntity_007CFD30(CPedSpace* self, uint32_t index);
// @abi 0x00526970 eax(ecx)
int32_t CCollectable_GetSlotClass_00526970(CCollectable* self);
// @abi 0x00526980 eax(ecx)
int32_t CCollectable_IsOneHandedGun_00526980(CCollectable* self);
// @abi 0x00526A10 eax(ecx)
int32_t CCollectable_IsTwoHandedGun_00526A10(CCollectable* self);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x00526B90 eax(ecx)
int32_t CCollectable_IsPainkillersOrFirstAid_00526B90(CCollectable* self);
// @abi 0x0042E11D al(ecx)
bool CPed_IsCrawling_0042E11D(CPed* self);
// @abi 0x004E1D20 void(ecx,s0)
void CEntity_SetHealth_004E1D20(CEntity* self, float health);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x004C5540 void(s0,s1)
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
// @abi 0x0054C1E0 void(s0)
void Inventory_ShowWeaponName_0054C1E0(int32_t collectableType);
// @abi 0x004E4A00 void(ecx)
void CEntity_OnRemoved_004E4A00(CEntity* self);
// @abi 0x00526B40 eax(ecx)
int32_t CCollectable_IsAmmo_00526B40(CCollectable* self);
// @abi 0x0059BE30 eax(ecx,s0)
int32_t CPlayer_TakeAmmo_0059BE30(CPlayer* self, CCollectable* ammoItem);
// @abi 0x0054C210 void()
void Inventory_MarkChanged_0054C210();
// @abi 0x0054C0B0 void(s0:b)
void WeaponSwap_SetActive_0054C0B0(uint8_t active);
// @abi 0x00533540 eax(ecx,s0)
char* CUseableTypeData_GetUserAnimName_00533540(CUseableTypeData* self, int32_t index);
// @abi 0x004E8A10 eax(ecx)
void* GetPedHeldObject_004E8A10(CPed* ped);
// @abi 0x005AF930 void(ecx)
void StopLookAtEntity_005AF930(void* self);
// @abi 0x0059FF40 void(ecx,s0:b,s1,s2)
void CPlayer_StartSneakQte_0059FF40(CPlayer* self, uint8_t active, int32_t a2, int32_t a3);
// @abi 0x005A1590 void(ecx)
void CPlayer_UpdateBurnExecutionFx_005A1590(CPlayer* self);
// @abi 0x004F6180 st0(ecx)
float CCharacter_GetLightLevel_004F6180(CCharacter* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x004F9A80 eax(ecx)
const Vec4* CPed_GetHeadBonePosition_004F9A80(CPed* self);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x00598500 void(ecx)
void CPlayer_UpdateControllerLight_00598500(CPlayer* self);
// @abi 0x0059B390 void(ecx)
void CPlayer_UpdateExecutionLight_0059B390(CPlayer* self);
// @abi 0x0051C660 void(ecx)
void CAutoPed_PreProcess_0051C660(CAutoPed* self);
}

// Fields of CPlayer without a name in the header.
static inline float& StickX(CPlayer* self) { return AT(float, self, 0x498); }
static inline float& StickY(CPlayer* self) { return AT(float, self, 0x49C); }
static inline float& RawStickX(CPlayer* self) { return AT(float, self, 0x1044); }  // (?) 0 to 255
static inline float& RawStickY(CPlayer* self) { return AT(float, self, 0x1048); }
static inline int32_t& UsingMouse(CPlayer* self) { return AT(int32_t, self, 0x1134); }
static inline float& RunDelay(CPlayer* self) { return AT(float, self, 0x1138); }       // (?) keeps the pace until 0
static inline float& NextSlotHoldTime(CPlayer* self) { return AT(float, self, 0x1208); }
static inline float& AttackHoldState(CPlayer* self) { return AT(float, self, 0x1218); }  // (?) -1 or 0
static inline float& BreakFreeTime(CPlayer* self) { return AT(float, self, 0x122C); }    // left to break free of a grapple
static inline float& WeaponSwitchDelay(CPlayer* self) { return AT(float, self, 0x1230); }
static inline float& ScopeZoom(CPlayer* self) { return AT(float, self, 0x125C); }  // 0 zoomed out to 1 zoomed in
static inline bool& QteSucceeded(CPlayer* self) { return AT(bool, self, 0x1351); }  // (?)
static inline float& QteParam(CPlayer* self) { return AT(float, self, 0x1358); }

static inline CCollectable* ItemInSlot(CPlayer* self, int32_t slot)
{
    return (CCollectable*)((CInventory*)self->inventory)->slots[slot];
}

static inline Vec4* Position(CEntity* entity)
{
    Frame_t* frame = *(Frame_t**)entity->clump;
    return (Vec4*)frame->local.m[3];
}

static inline float StickLength(CPlayer* self)
{
    float lengthSq = (float)((double)self->moveX * self->moveX + (double)self->moveY * self->moveY);
    return (float)sqrt(lengthSq);
}

static inline void SetMoveMode(CPlayer* self, int32_t mode)
{
    self->prevMoveMode = self->moveMode;
    self->moveMode = mode;
}

static inline float FrameTime()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

static inline bool IsPreparingExecution(CPlayer* self)
{
    return self->executionState == EXECUTION_STATE_WEAPON || self->executionState == EXECUTION_STATE_JUMP ||
           self->executionState == EXECUTION_STATE_ENVIRONMENT;
}

// Starts free look while its button is held and the player stands still, and ends it when that button
// or anything else is pressed.
static inline void UpdateFreeLookButton(CPlayer* self, float stick, bool otherInput)
{
    if (self->playerFlags & PLAYER_FREE_LOOK) {
        if (!otherInput && self->inputs[INPUT_FREE_LOOK] == 0) {
            self->inputs[INPUT_FREE_LOOK] = 1;
        } else {
            CPlayer_StopFreeLook_00598EB0(self);
            CPlayer_SetFrozen_00598060(self, 0);
        }
        return;
    }
    if (self->inputs[INPUT_FREE_LOOK] == 0) {
        return;
    }
    float stickSq = (float)((double)StickX(self) * StickX(self) + (double)StickY(self) * StickY(self));
    if (stickSq != 0.0f || (self->pedFlags & PED_AIMING)) {
        return;
    }
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    bool canLook = body->currentState == BODY_STATE_PEEK && CPedBodyAnim_t_IsPeekFinished_0048BDC0(body) != 0;
    if (!canLook && stick == 0.0f) {
        body = self->m_pBodyAnim;
        canLook = CPedBodyAnim_t_IsStandingState_004034F6(body) != 0 || body->currentState == BODY_STATE_CROUCH_IDLE;
    }
    if (canLook && !otherInput && !self->controlLocked && !ReturnFalse_005D13C0()) {
        CPlayer_StartFreeLook_00598D40(self);
    }
}

// The direction keys, and how fast the player moves: stand, walk or run.
static inline void UpdateMovement(CPlayer* self, float stick)
{
    bool keyPressed = false;
    if (self->inputs[INPUT_UP] != 0) {
        self->moveY = 1.0f;
        keyPressed = true;
    }
    if (self->inputs[INPUT_DOWN] != 0) {
        self->moveY = -1.0f;
        keyPressed = true;
    }
    if (self->inputs[INPUT_LEFT] != 0) {
        self->moveX = -1.0f;
        StickX(self) = -1.0f;
        keyPressed = true;
    }
    if (self->inputs[INPUT_RIGHT] != 0) {
        self->moveX = 1.0f;
        StickX(self) = 1.0f;
        keyPressed = true;
    }
    if (keyPressed) {
        float length = StickLength(self);
        self->moveX = self->moveX / length;
        self->moveY = self->moveY / length;
        stick = 1.0f;
        if (self->moveMode == MOVE_WALK && UsingMouse(self) == 0) {
            self->moveX = self->moveX * 0.5f;
            self->moveY = self->moveY * 0.5f;
            stick = 0.5f;
        } else {
            SetMoveMode(self, MOVE_RUN);
        }
    }

    // Along a wall the player only walks, and only for a clear push sideways or straight ahead.
    bool stopped = false;
    int32_t state = self->pedState;
    if (state == PED_STATE_WALL_A || state == PED_STATE_WALL_C || state == PED_STATE_WALL_B ||
        (state == PED_STATE_WALL_D && self->m_pBodyAnim->currentState != BODY_STATE_WALL_FIRE)) {
        float sideways = (float)fabs(self->moveX);
        if (sideways > 0.4f || (sideways < 0.05f && fabs(self->moveY) > 0.9f)) {
            SetMoveMode(self, MOVE_WALK);
        } else {
            self->moveX = 0.0f;
            self->moveY = 0.0f;
            SetMoveMode(self, MOVE_NONE);
            stopped = true;
        }
    }

    if (!stopped) {
        stopped = !(stick > 0.001f) || (self->playerFlags & PLAYER_LEDGE_CHECK) != 0 ||
                  (RawStickX(self) == kStickCentre && RawStickY(self) == kStickCentre &&
                   self->inputs[INPUT_LEFT] == 0 && self->inputs[INPUT_RIGHT] == 0 &&
                   g_CutsceneRunning_0078D584 == 0 && !Sub_004F8DA0(self));
    }

    if (stopped) {
        if (!keyPressed || (RawStickX(self) == kStickCentre && RawStickY(self) == kStickCentre)) {
            SetMoveMode(self, MOVE_NONE);
        }
    } else if (stick < 0.9f) {
        if (RunDelay(self) > 0.0f) {
            double delay = RunDelay(self);
            RunDelay(self) = (float)(delay - GetFrameDelta_004892F0());
            if (RunDelay(self) < 0.0f) {
                RunDelay(self) = 0.0f;
            }
        }
        if (RunDelay(self) == 0.0f && !keyPressed) {
            SetMoveMode(self, MOVE_WALK);
        }
    } else if (self->pedState == PED_STATE_SNEAK && self->executionTarget != nullptr &&
               CPedBodyAnim_t_IsMoving_00420320(((CPed*)self->executionTarget)->m_pBodyAnim) == 0) {
        SetMoveMode(self, MOVE_WALK);
    } else {
        SetMoveMode(self, MOVE_RUN);
    }

    if (self->inputs[INPUT_WALK] != 0 && self->moveMode != MOVE_NONE) {
        SetMoveMode(self, MOVE_WALK);
    }
}

static inline bool CanBlock(CPlayer* self)
{
    if (CPed_IsHoldingMeleeWeapon_004FDFC0(self) == 0 || (self->pedFlags & PED_FLAG_1000000) != 0 ||
        self->tranqHits != 0 || (self->playerFlags & PLAYER_FREE_LOOK) != 0) {
        return false;
    }
    int32_t bodyState = self->m_pBodyAnim->currentState;
    if (bodyState >= BODY_STATE_FIRST_WALL && bodyState < BODY_STATE_WALL_FIRE) {
        return false;
    }
    return CPlayer_IsWeaponSlotEnabled_00599EA0(1) && CPed_IsCrouching_00430B41(self) == 0;
}

// With a melee weapon in hand the two attack buttons together are a block (?). While grappling somebody, either
// button gives the same input and playerFlags remember which one was used.
static inline void UpdateBlocking(CPlayer* self)
{
    if (!CanBlock(self)) {
        AttackHoldState(self) = 0.0f;
        return;
    }

    int32_t& attack1 = self->inputs[INPUT_ATTACK];
    int32_t& attack2 = self->inputs[INPUT_ATTACK_2];
    if (attack1 != 0 && attack2 != 0) {
        attack1 = 0;
        attack2 = 0;
        if (self->pedFlags & PED_GRAPPLING) {
            self->inputs[INPUT_BLOCK] = 1;
            uint32_t flags = self->playerFlags;
            if (flags & PLAYER_BLOCK_2) {
                if (!(flags & PLAYER_BLOCK_1)) {
                    attack1 = 1;
                    self->playerFlags |= PLAYER_BLOCK_1;
                }
            } else if (flags & PLAYER_BLOCK_1) {
                attack2 = 1;
                self->playerFlags |= PLAYER_BLOCK_2;
            }
        } else if (AttackHoldState(self) == -1.0f) {
            if (CPed_IsCrouching_00430B41(self) != 0) {
                attack1 = 1;
            }
            self->playerFlags &= ~(PLAYER_BLOCK_1 | PLAYER_BLOCK_2);
        } else {
            self->inputs[INPUT_BLOCK] = 1;
            AttackHoldState(self) = -1.0f;
            self->playerFlags &= ~(PLAYER_BLOCK_1 | PLAYER_BLOCK_2);
        }
    } else if (attack1 != 0) {
        attack1 = 0;
        if (self->pedFlags & PED_GRAPPLING) {
            self->inputs[INPUT_BLOCK] = 1;
            self->playerFlags = (self->playerFlags & ~PLAYER_BLOCK_2) | PLAYER_BLOCK_1;
        } else {
            AttackHoldState(self) = -1.0f;
            attack1 = 1;
        }
    } else if (attack2 != 0) {
        attack2 = 0;
        if (self->pedFlags & PED_GRAPPLING) {
            self->inputs[INPUT_BLOCK] = 1;
            self->playerFlags = (self->playerFlags & ~PLAYER_BLOCK_1) | PLAYER_BLOCK_2;
        } else {
            AttackHoldState(self) = -1.0f;
            attack2 = 1;
        }
    } else {
        AttackHoldState(self) = 0.0f;
    }
}

// The execute button: held it prepares an execution, let go it starts the one that was prepared.
static inline void UpdateExecuteButton(CPlayer* self)
{
    int32_t pressed = self->inputs[INPUT_EXECUTE];
    if (pressed != 0 && (!self->gestureStarted || g_SaveProfile_007604B0->execType == 0)) {
        if (self->executionHoldTime != 0.0f) {
            CPlayer_UpdateExecutionHoldState_005A9300(self);
        } else if (self->executionState == EXECUTION_STATE_ENVIRONMENT) {
            self->executionType = EXECUTION_ENVIRONMENT;
            CPlayer_UpdateExecutionHold_0059B9C0(self);
        } else if (self->executionState == EXECUTION_STATE_WEAPON) {
            self->executionType = EXECUTION_WEAPON;
            CPlayer_UpdateExecutionHold_0059B9C0(self);
        } else if (self->executionState == EXECUTION_STATE_JUMP) {
            self->executionType = EXECUTION_JUMP;
            CPlayer_UpdateExecutionHold_0059B9C0(self);
        }
        return;
    }

    if (self->executionHoldTime > 0.0f && CPlayer_IsExecuting_005981B0(self) == 0 &&
        CPlayer_IsExecutionPending_005981A0(self) == 0) {
        if (self->gestureStarted) {
            self->gestureStarted = false;
            switch (self->executionType) {
            case EXECUTION_WEAPON:
                if (self->executionState == EXECUTION_STATE_WEAPON) {
                    CPlayer_CheckExecution_005A3280(self, 1);
                }
                break;
            case EXECUTION_ENVIRONMENT:
                if (self->executionState == EXECUTION_STATE_ENVIRONMENT) {
                    CPlayer_CheckEnvironmentExecution_005A5ED0(self, 1);
                }
                break;
            case EXECUTION_JUMP:
                if (self->executionState == EXECUTION_STATE_JUMP) {
                    CPlayer_CheckJumpExecution_005A2E80(self, 1);
                }
                break;
            }
            if (self->startExecution) {
                return;
            }
            if (CPlayer_IsExecuting_005981B0(self) == 0 && CPlayer_IsExecutionPending_005981A0(self) == 0) {
                self->executionHoldStarted = 0;
                MouseGesture_t_SetGesture_005941B0(MouseGesture_t_GetInstance_00594420(), 0);
                self->inputs[INPUT_EXECUTE] = 0;
                for (int32_t i = 0; i < 2; i++) {
                    cMusicManager_StopExecutionAudio_004C5BF0(&g_MusicManager_006FC1B8, i);
                }
                self->gestureLevel = 0;
                self->gestureStarted = false;
                self->gestureMatched = false;
            }
        }
        if (!self->startExecution && CPlayer_IsExecuting_005981B0(self) == 0 &&
            CPlayer_IsExecutionPending_005981A0(self) == 0) {
            self->executionHoldTime = 0.0f;
            self->inputs[INPUT_ATTACK] = 0;
            self->inputs[INPUT_ATTACK_2] = 0;
            self->inputs[INPUT_EXECUTE] = 0;
            self->playerFlags |= PLAYER_IGNORE_HELD_ATTACK;
        }
        return;
    }

    if (CPlayer_IsExecuting_005981B0(self) == 0 && CPlayer_IsExecutionPending_005981A0(self) == 0) {
        self->executionHoldStarted = 0;
        MouseGesture_t_SetGesture_005941B0(MouseGesture_t_GetInstance_00594420(), 0);
        self->gestureStarted = false;
        self->gestureMatched = false;
        self->gestureLevel = 0;
        if (GetExecutionData_004230FF()->started) {
            ExecutionData_t_HidePrompts_005B5BC0(GetExecutionData_004230FF());
        }
        CPlayer_ClearLockTarget_005A7150(self);
    }
}

// Runs the execution's quick time events, or takes leftover prompts away when no execution is on.
static inline void UpdateExecutionPrompts(CPlayer* self)
{
    if (CPlayer_IsExecuting_005981B0(self) != 0) {
        CPlayer_UpdateExecutionQte_005A9640(self);
        return;
    }
    if (g_ExecutionData_0077B4DC == nullptr) {
        ExecutionData_t* data = (ExecutionData_t*)Mem_Alloc_00580ED0(0xB05E4);
        g_ExecutionData_0077B4DC = data != nullptr ? ExecutionData_t_Ctor_005B5AD0(data) : nullptr;
    }
    if (g_ExecutionData_0077B4DC->started && !IsPreparingExecution(self) && CPlayer_IsExecuting_005981B0(self) == 0 &&
        CPlayer_IsExecutionPending_005981A0(self) == 0) {
        ExecutionData_t_HidePrompts_005B5BC0(GetExecutionData_004230FF());
        CPlayer_ClearLockTarget_005A7150(self);
    }
}

// Times how long the next slot button is held.
static inline void UpdateNextSlotHold(CPlayer* self)
{
    if (self->inputs[INPUT_NEXT_SLOT] == 0 || IsScopeOverlayActive_00598150() != 0) {
        if (NextSlotHoldTime(self) > 0.0f) {
            NextSlotHoldTime(self) = 0.0f;
        }
        return;
    }
    if (g_PickupHoldTime_0076EB44 > NextSlotHoldTime(self)) {
        NextSlotHoldTime(self) = (float)((double)FrameTime() + NextSlotHoldTime(self));
        return;
    }
    // Never true: the first test is a function that always gives false.
    bool canSwap = ReturnFalse_005D13C0() && self->pickupTimer != -1.0f && self->nearbyPickup != nullptr;
    if (!(self->playerFlags & PLAYER_CARRYING_BODY) && canSwap) {
        self->inputs[INPUT_NEXT_SLOT] = 1;
    }
    NextSlotHoldTime(self) = 0.0f;
}

static inline bool CanUseInventory(CPlayer* self)
{
    int32_t body = self->m_pBodyAnim->currentState;
    int32_t torso = ((CPedTorsoAnim_t*)self->m_pTorsoAnim)->m_state;
    if (body == BODY_STATE_0E || body == BODY_STATE_USE ||
        (body >= BODY_STATE_JUMP_FIRST && body <= BODY_STATE_JUMP_LAST) ||
        torso == 9 || torso == 6 || torso == 7 || torso == 8 ||
        (body >= BODY_STATE_GRAPPLE_FIRST && body <= BODY_STATE_GRAPPLE_LAST) || torso == 0x1A) {
        return false;
    }
    return CPlayer_CanPickUp_0059BC20(self) != 0 && !(self->playerFlags & PLAYER_CARRYING_BODY) &&
           g_Unknown_0076F4BC != 0 && CPlayer_IsExecuting_005981B0(self) == 0 &&
           CPlayer_IsExecutionPending_005981A0(self) == 0 && g_Paused_0078949C == 0;
}

// The inventory buttons: open or close the selector, or choose a slot.
static inline void UpdateInventoryButtons(CPlayer* self)
{
    if (!CanUseInventory(self)) {
        Inventory_CloseSelector_0054C040();
        return;
    }
    if (self->inputs[INPUT_INVENTORY] != 0) {
        for (int32_t slot = 1; slot <= 4; slot++) {
            CCollectable* item = ItemInSlot(g_Player_00789490, slot);
            if (item != nullptr && CCollectable_GetType_00526960(item) != ITEM_TYPE_16) {
                g_Unknown_0076E5B3 = !g_Unknown_0076E5B3;
                if (g_Unknown_0076E5B3) {
                    self->inputs[INPUT_ATTACK] = 0;
                    self->inputs[INPUT_ATTACK_2] = 0;
                    self->inputs[INPUT_ATTACK_9] = 0;
                    self->inputs[INPUT_ATTACK_10] = 0;
                    self->executionHoldTime = 0.0f;
                }
                break;
            }
        }
    }
    if (self->inputs[INPUT_SLOT_3] != 0) {
        Inventory_SelectSlot_0054BFF0(3);
    } else if (self->inputs[INPUT_SLOT_2] != 0 && ItemInSlot(self, 2) != nullptr) {
        Inventory_SelectSlot_0054BFF0(2);
    } else if (self->inputs[INPUT_SLOT_1] != 0 && ItemInSlot(self, 1) != nullptr) {
        Inventory_SelectSlot_0054BFF0(1);
    } else if (self->inputs[INPUT_SLOT_4] != 0 && ItemInSlot(self, 4) != nullptr) {
        Inventory_SelectSlot_0054BFF0(4);
    } else if (self->inputs[INPUT_PREV_SLOT] != 0 && IsScopeOverlayActive_00598150() == 0) {
        Inventory_SelectPrev_0054C230();
    } else if (self->inputs[INPUT_NEXT_SLOT] != 0 && IsScopeOverlayActive_00598150() == 0) {
        Inventory_SelectNext_0054C290();
    } else {
        Inventory_CloseSelector_0054C040();
    }
}

// Notes in playerFlags whether the stick was pulled back in the first half of body state 8 (?).
static inline void UpdateBodyState8(CPlayer* self)
{
    uint32_t flags = self->playerFlags;
    if (flags & PLAYER_CARRYING_BODY) {
        return;
    }
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    int32_t state = body->currentState;
    if (state == BODY_STATE_CRAWL || self->startExecution || self->controlLocked ||
        CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(body) != 0) {
        return;
    }
    if ((state == BODY_STATE_8 || body->requestedState == BODY_STATE_8) && self->pedState == PED_STATE_NONE &&
        (self->moveMode == MOVE_SPRINT || self->moveMode == MOVE_RUN)) {
        if (self->moveY < -0.5f) {
            bool early = state != BODY_STATE_8;
            if (!early && CPedBodyAnim_t_GetCurrentAnim_004179DD(body) != nullptr) {
                double time = CPedBodyAnim_t_GetCurrentAnim_004179DD(body)->currentTime;
                CAnimBlendAssociation* anim = CPedBodyAnim_t_GetCurrentAnim_004179DD(body);
                early = ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime * 0.5 > time;
            }
            if (early) {
                self->playerFlags = flags | PLAYER_FLAG_40000000;
                return;
            }
        }
        if (self->moveY > 0.6f && (flags & PLAYER_FLAG_40000000)) {
            AT(float, self, 0x1214) = 0.0f;
        }
    } else if (state != BODY_STATE_8 && body->requestedState != BODY_STATE_8) {
        self->playerFlags = flags & ~PLAYER_FLAG_40000000;
    }
}

// Locks on to a target while the lock button is held, and lets go of it afterwards.
static inline void UpdateLockOn(CPlayer* self)
{
    bool locked = (self->playerFlags & PLAYER_LOCKED_ON) != 0;
    if (locked && (self->lockMode == 1 || self->lockMode == 2)) {
        return;
    }
    if (self->inputs[INPUT_LOCK_ON] != 0) {
        bool allowed = self->prevInputs[INPUT_LOCK_ON] == 0 ||
                       CPedBodyAnim_t_IsWallFireInProgress_004F75C0(self->m_pBodyAnim) != 0;
        if (CPed_IsHoldingMeleeWeapon_004FDFC0(self) != 0 && !(self->playerFlags & PLAYER_LOCKED_ON)) {
            allowed = true;
        }
        if (allowed) {
            if (self->executionState == EXECUTION_STATE_ENVIRONMENT) {
                self->executionType = EXECUTION_ENVIRONMENT;
            } else {
                self->executionType = self->executionState == EXECUTION_STATE_JUMP ? EXECUTION_JUMP : EXECUTION_WEAPON;
            }
        }
        if (allowed || !IsPreparingExecution(self)) {
            CPlayer_UpdateLockTarget_0041F091(self, allowed ? 1 : 0);
            if (!(self->playerFlags & PLAYER_LOCKED_ON) && CPed_IsHoldingThrowable_004F8A20(self) != 0) {
                self->playerFlags = (self->playerFlags & ~PLAYER_LOCKED_ON) | PLAYER_LOCK_OFF;
                CPlayer_ClearLockTarget_005A7150(self);
                self->playerFlags |= PLAYER_FLAG_2000;
            }
        }
    } else if (UsingMouse(self) == 0) {
        g_LockOnToggled_0076E5EA = 0;
        if (locked || self->lastLockTarget != nullptr) {
            CPlayer_ClearLockTarget_005A7150(self);
        }
        self->playerFlags = (self->playerFlags & ~(PLAYER_LOCK_OFF | PLAYER_FLAG_2000)) | PLAYER_FLAG_800;
    }
}

// The pick-up button drops what is carried; the action button does whatever is in reach.
static inline void UpdateActionButtons(CPlayer* self)
{
    if (self->inputs[INPUT_PICKUP] != 0) {
        CEntity* carried = (CEntity*)self->carriedEntity;
        bool carriesObject = carried != nullptr && (((CTypeData*)carried->typeData)->flags & TYPE_FLAG_400000) != 0;
        bool carriesBody = (self->playerFlags & PLAYER_CARRYING_BODY) != 0 && carried != nullptr &&
                           (carried->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS;
        if ((carriesObject || carriesBody) && self->inputs[INPUT_LOOK_BEHIND] == 0) {
            CPlayer_DropCarried_005A5D40(self, 0, 0, 0);
        }
        self->inputs[INPUT_PICKUP] = 0;
    }

    if (self->inputs[INPUT_ACTION] != 0) {
        CPedBodyAnim_t* body = self->m_pBodyAnim;
        int32_t state = body->currentState;
        bool canAct;
        if (self->selectedWeaponSlot == ACTION_USE_OBJECT && !self->controlLocked) {
            canAct = body->requestedState != BODY_STATE_CROUCH_IDLE || state == BODY_STATE_CROUCH_IDLE;
        } else {
            canAct = state != BODY_STATE_43 && state != BODY_STATE_CROUCH && state != BODY_STATE_CRAWL &&
                     state != BODY_STATE_CROUCH_IDLE && state != BODY_STATE_CROUCH_TURN &&
                     state != BODY_STATE_CROUCH_SIDESTEP && state != BODY_STATE_CROUCH_UP &&
                     self->inputs[INPUT_46] == 0 && self->pedState != PED_STATE_CROUCH;
        }
        if (canAct) {
            CPlayer_ChooseAction_005A4080(self, 1);
            self->inputs[INPUT_ACTION] = 0;
        }
    }
}

static inline void UpdateScopeZoom(CPlayer* self, const CPlayerTypeData* typeData)
{
    if (self->inputs[INPUT_ZOOM_IN] != 0) {
        if (ScopeZoom(self) < 1.0f) {
            float speed = (float)(1.0 / typeData->zoomSpeed * 0.5);
            float zoom = (float)((double)FrameTime() * speed + ScopeZoom(self));
            ScopeZoom(self) = zoom > 1.0f ? 1.0f : zoom;
        }
    } else if (self->inputs[INPUT_ZOOM_OUT] != 0) {
        if (ScopeZoom(self) > 0.0f) {
            float speed = (float)(1.0 / typeData->zoomSpeed * 0.5);
            float zoom = (float)(ScopeZoom(self) - (double)FrameTime() * speed);
            ScopeZoom(self) = zoom < 0.0f ? 0.0f : zoom;
        }
    }
}

// Sprints while the run button is held and there is stamina left.
static inline void UpdateSprint(CPlayer* self, const CPlayerTypeData* typeData)
{
    if (self->inputs[INPUT_RUN] == 0 || !CPlayer_IsWeaponSlotEnabled_00599EA0(3)) {
        self->canRun = 1;
        return;
    }
    bool sidestepping = self->pedState == PED_STATE_SNEAK &&
                        (self->inputs[INPUT_LEFT] != 0 || self->inputs[INPUT_RIGHT] != 0);
    bool running = self->pedState == PED_STATE_NONE &&
                   (self->moveMode == MOVE_RUN || self->moveMode == MOVE_SPRINT);
    if (self->canRun == 0 || !(self->stamina > 0.0f) || (!sidestepping && !running)) {
        if (self->moveMode == MOVE_SPRINT) {
            SetMoveMode(self, MOVE_RUN);
        }
        return;
    }

    if (self->moveY > 0.9f) {
        SetMoveMode(self, MOVE_SPRINT);
    } else if (self->moveMode == MOVE_SPRINT) {
        SetMoveMode(self, MOVE_RUN);
    }
    // The original also tests a constant (00667514) that is always 0 here.
    if (g_CheatFlag_0076BE50 == 0) {
        double stamina = self->stamina;
        self->stamina = (float)(stamina - (double)GetFrameDelta_004892F0() / typeData->staminaTotalSprintTime);
    }
    if (self->stamina <= 0.01f) {
        self->stamina = 0.0f;
        SetMoveMode(self, MOVE_RUN);
        self->canRun = 0;
    }
}

// Acts on this frame's inputs.
// @fn 0x005ACE40 void(ecx)
extern "C" void CPlayer_ProcessControls_005ACE40(CPlayer* self)
{
    const CPlayerTypeData* typeData = (const CPlayerTypeData*)self->typeData;

    if (self->executionPending) {
        if (g_GameTimeMs_006ECE6C <= self->executionStartTime) {
            return;
        }
        if (self->pendingExecutionType == EXECUTION_JUMP) {
            self->startExecution = true;
            SetPaused_005C3BD0(1);
        }
        self->executionPending = false;
        return;
    }

    if (self->pedFlags & PED_GRAPPLED) {
        if (BreakFreeTime(self) > 0.0f && (self->inputs[INPUT_ATTACK] != 0 || self->inputs[INPUT_ATTACK_2] != 0)) {
            BreakFreeTime(self) = BreakFreeTime(self) - g_BreakFreeStep_006D02B8;
        }
        CPed_SetPedFlag_004F95C0(self, PED_AIMING, 0);
        CPlayer_ClearLockTarget_005A7150(self);
        return;
    }

    CAutoPed_GetAction500_0051D730(self);  // the result is not used
    float stick = StickLength(self);

    bool otherInput = false;  // anything but free look and the wall button
    for (int32_t i = 0; i < INPUT_COUNT; i++) {
        if (self->inputs[i] != 0 && i != INPUT_FREE_LOOK && i != INPUT_1) {
            otherInput = true;
        }
    }

    UpdateFreeLookButton(self, stick, otherInput);
    UpdateMovement(self, stick);
    UpdateBlocking(self);
    if (CPlayer_IsWeaponSlotEnabled_00599EA0(1)) {
        UpdateExecuteButton(self);
    }
    UpdateExecutionPrompts(self);
    CPlayer_UpdatePickup_0059BC90(self);
    UpdateNextSlotHold(self);
    UpdateInventoryButtons(self);

    if (self->inputs[INPUT_6] != 0) {
        CPlayer_SetTargetPitch_0059D690(self, FLT_MAX);
    }

    if (self->inputs[INPUT_TOGGLE_LOCK] != 0 && IsScopeOverlayActive_00598150() == 0) {
        self->playerFlags ^= PLAYER_LOCK_OFF;
        if (self->playerFlags & PLAYER_LOCK_OFF) {
            CPlayer_ClearLockTarget_005A7150(self);
            self->playerFlags |= PLAYER_FLAG_2000;
        } else {
            self->playerFlags &= ~PLAYER_FLAG_2000;
            CPlayer_UpdateLockTarget_0041F091(self, 1);
        }
    }

    UpdateBodyState8(self);
    UpdateLockOn(self);

    if (self->inputs[INPUT_29] != 0 && CPlayer_IsWeaponSlotEnabled_00599EA0(4)) {
        if (!(self->playerFlags & PLAYER_CARRYING_BODY) &&
            (self->pedState == PED_STATE_DIVE || self->pedState == PED_STATE_SNEAK) && fabs(self->moveY) > 0.1f) {
            CPed_SetPedState_004F84F0(self, PED_STATE_NONE);
        }
    } else if (self->pedState == PED_STATE_NONE) {
        CPed_SetPedState_004F84F0(self, PED_STATE_SNEAK);
    }

    if (self->inputs[INPUT_1] != 0) {
        int32_t state = self->m_pBodyAnim->currentState;
        if (state >= BODY_STATE_FIRST_WALL && state <= BODY_STATE_WALL_FIRE) {
            CPed_LeaveWallCover_00505360(self, 0, 0);
        } else {
            CPed_FindWallToHug_00506470(self, 1);
        }
    }
    if (self->inputs[INPUT_CRAWL] != 0) {
        CPed_TryStartCrawl_004F8570(self, 1);
    }

    UpdateActionButtons(self);
    UpdateScopeZoom(self, typeData);
    UpdateSprint(self, typeData);
    CPed_UpdateBodyState_00507200(self);

    if (self->inputs[INPUT_4] != 0 && self->tranqHits == 0 && self->inputs[INPUT_LOOK_BEHIND] == 0 &&
        g_JumpForwardInput_0076BE80 > -0.3f) {
        if (CPlayer_PickUpBody_0059C240(self, 1, 1) == 0) {
            CPlayer_PickUpBody_0059C240(self, 0, 1);
        }
    }

    if (self->qteActive && self->qteTimeLeft <= 0.0f) {
        QteGame_t_Process_005978D0(&g_QteGame_0076DFD0);
        bool finished = AT(uint8_t, &g_QteGame_0076DFD0, 0x41) != 0;
        if (g_QteGame_0076DFD0.state == QTE_SUCCEEDED && finished) {
            QteSucceeded(self) = true;
            QteParam(self) = -1.0f;
        } else if (g_QteGame_0076DFD0.state == QTE_FAILED && finished) {
            QteSucceeded(self) = false;
            QteParam(self) = -1.0f;
        }
    }
}

// The message, sound and event for something the player picked up and used at once.
static inline void AnnouncePickup(CPlayer* self, CCollectable* item, int32_t sound)
{
    TriggerEntityEvent_005DFCC0(self, EVENT_PICKUP);
    cDMAudio_PlayFrontEndSound_004C5540(sound, -1.0f);
    AT(int32_t, self, 0x1C4) = CCollectable_GetType_00526960(item);
    Inventory_ShowWeaponName_0054C1E0(CCollectable_GetType_00526960(item));
    CEntity_OnRemoved_004E4A00(item);
}

// Takes health and ammunition the player walks over, and finds the nearest other item for nearbyPickup.
static inline void FindNearbyPickup(CPlayer* self)
{
    float nearestSq = FLT_MAX;
    for (uint32_t i = 0;; i++) {
        CPedSpace* space = self->pedSpace;
        word_t* begin = (word_t*)space->entitiesBegin;
        if (begin == nullptr || i >= (uint32_t)((word_t*)space->entitiesEnd - begin)) {
            return;
        }
        CCollectable* item = (CCollectable*)CPedSpace_GetNearbyEntity_007CFD30(space, i);
        if (item == nullptr || (item->classFlags & CLASS_COLLECTABLE) != CLASS_COLLECTABLE ||
            (item->flags & ENTITY_REMOVED)) {
            continue;
        }

        // No use for a second one of what is in the slot, unless it is a gun with ammunition in it.
        CInventory* inventory = (CInventory*)self->inventory;
        CCollectable* owned = (CCollectable*)inventory->slots[CCollectable_GetSlotClass_00526970(item)];
        if (owned != nullptr && CCollectable_IsOneHandedGun_00526980(item) == 0 &&
            CCollectable_IsTwoHandedGun_00526A10(item) == 0) {
            int32_t ownedType = CCollectable_GetType_00526960(owned);
            if (CCollectable_GetType_00526960(item) == ownedType) {
                continue;
            }
        }

        Vec4 result;
        Vec4 offset = *Vec3Sub_00415CA0(&result, Position(item), Position(self));
        if (offset.y < -1.0f || offset.y > 3.0f) {
            continue;
        }
        offset.y = 0.0f;
        float distanceSq = Vec3_LengthSquared_0060DA30(&offset);
        if (!(g_PickupRangeSq_006D02BC > distanceSq)) {
            continue;
        }

        if (CCollectable_IsPainkillersOrFirstAid_00526B90(item) != 0) {
            if (!((CEntityAnim*)self->entityAnim)->applyMovement && !CPed_IsCrawling_0042E11D(self)) {
                continue;
            }
            float maxHealth = (float)(uint32_t)((CTypeData*)self->typeData)->hitPoints;
            if (!(maxHealth > self->health)) {
                continue;
            }
            double health = self->health + 75.0;
            CEntity_SetHealth_004E1D20(self, health >= maxHealth ? maxHealth : (float)health);
            AnnouncePickup(self, item, SOUND_PICKUP_HEALTH);
        } else if (CCollectable_IsAmmo_00526B40(item) != 0) {
            if (((CEntityAnim*)self->entityAnim)->applyMovement && CPlayer_TakeAmmo_0059BE30(self, item) != 0) {
                AnnouncePickup(self, item, SOUND_PICKUP_AMMO);
                Inventory_MarkChanged_0054C210();
            }
        } else if (nearestSq > distanceSq) {
            nearestSq = distanceSq;
            self->nearbyPickup = item;
        }
    }
}

// Offers the item found by FindNearbyPickup to the player.
static inline void TakeNearbyPickup(CPlayer* self)
{
    CCollectable* pickup = (CCollectable*)self->nearbyPickup;
    if (pickup == nullptr) {
        WeaponSwap_SetActive_0054C0B0(0);
        return;
    }
    if (!((CEntityAnim*)self->entityAnim)->applyMovement && self->m_pBodyAnim->currentState != BODY_STATE_CRAWL) {
        int32_t slot = CCollectable_GetSlotClass_00526970(pickup);
        if (ItemInSlot(self, slot) != nullptr) {
            pickup = (CCollectable*)self->nearbyPickup;
            CallThis<int32_t>(VFUNC(pickup, 0x78), pickup, (void*)self, 0, 0, 1);  // give it to the character
        }
        return;
    }

    // It goes straight into the hand when item type 16 is there and the hands are not busy.
    int32_t select = CCharacter_GetCurrentInventoryItem_00421A6F(self) != nullptr &&
                     CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self)) == ITEM_TYPE_16;
    CPedTorsoAnim_t* torso = (CPedTorsoAnim_t*)self->m_pTorsoAnim;
    if (torso->m_state != 0 || self->carriedEntity != nullptr || torso->disabled != 0) {
        select = 0;
    }
    pickup = (CCollectable*)self->nearbyPickup;
    if (CallThis<int32_t>(VFUNC(pickup, 0x78), pickup, (void*)self, 0, select, 1) != 0) {
        self->nearbyPickup = nullptr;
    }
}

// Sets executionState to 1 when the useable in reach can be used with what the player holds.
static inline void CheckUseableItem(CPlayer* self)
{
    if (self->executionTarget != nullptr || (self->executionState != 0 && self->executionState != 1)) {
        return;
    }
    CUseable* useable = (CUseable*)self->useable;
    self->executionState = 0;
    if (useable == nullptr || (void*)useable->user == (void*)self || self->selectedWeaponSlot != ACTION_USE_OBJECT) {
        return;
    }
    CUseableTypeData* useableType = (CUseableTypeData*)useable->typeData;
    for (int32_t i = 0; i < useableType->numUseItems; i++) {
        const char* wanted = CUseableTypeData_GetUserAnimName_00533540(useableType, i);
        if (wanted == nullptr) {
            continue;
        }
        bool matches = GetPedHeldObject_004E8A10(self) != nullptr && strcmp(wanted, "Gas_Can") == 0;
        if (!matches && CCharacter_GetCurrentInventoryItem_00421A6F(self) != nullptr) {
            CTypeData* itemType = (CTypeData*)CCharacter_GetCurrentInventoryItem_00421A6F(self)->typeData;
            const char* name = itemType->nameLen != 0 ? (const char*)itemType->name : nullptr;
            matches = strcmp(name, wanted) == 0;
        }
        if (matches) {
            self->executionState = 1;
            return;
        }
    }
}

// The player's light: its colour gets brighter in the dark, and it shines from the camera towards the head.
static inline void UpdatePlayerLight(CPlayer* self)
{
    float brightness = (float)(1.0 - (double)CCharacter_GetLightLevel_004F6180(self) * 4.0);
    if (brightness < 0.0f) {
        brightness = 0.0f;
    } else if (brightness > 1.0f) {
        brightness = 1.0f;
    }
    AT(float, self, 0x100) = brightness;
    AT(float, self, 0x104) = brightness;
    AT(float, self, 0x108) = brightness;

    Frame_t* cameraFrame = (Frame_t*)g_Camera_00789488->frame;
    if (cameraFrame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(cameraFrame);
    }
    const Vec4* head = CPed_GetHeadBonePosition_004F9A80(self);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, head, cameraFrame->world.m[3]);
    const float kTiny = 0.00001f;
    bool isZero = fabs(direction.x) <= kTiny && fabs(direction.y) <= kTiny && fabs(direction.z) <= kTiny;
    if (!isZero) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(&direction));
        Vec3_Scale_0060D860(&direction, &direction, scale);
    }
    Vec4& lightDirection = AT(Vec4, self, 0x110);
    lightDirection = direction;
    if (self->inputs[INPUT_LOOK_BEHIND] != 0) {
        lightDirection.x = -lightDirection.x;
        lightDirection.y = -lightDirection.y;
        lightDirection.z = -lightDirection.z;
    }
}

// Updates the player for this frame.
// @fn 0x005AE330 void(ecx)
extern "C" void CPlayer_Process_005AE330(CPlayer* self)
{
    if (self->warpPending) {
        self->warpPending = false;
        Vec4* position = Position(self);
        position->x = self->warpPosition.x;
        position->y = self->warpPosition.y;
        position->z = self->warpPosition.z;
        position->w = AT(float, self, 0x1348);
    }
    CPlayer_UpdateNavNodeCosts_00598450(self);
    if (g_GameState_006D3834 != GAME_STATE_PLAYING) {
        self->flags |= ENTITY_FLAG_80;
        AT(int32_t, self, 0xF4) = 4;
        self->fadeAlpha = 0;
    }
    TryStandUp_00516D00(self);
    CPlayer_UpdateGasPouring_005A3170(self);
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self) != nullptr) {
        CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self));  // the result is not used
    }
    const CPlayerTypeData* typeData = (const CPlayerTypeData*)self->typeData;
    if (g_InputMode_0076E5EC != SaveProfile_t_GetControllerSetup_00547CF0()) {
        CPlayer_SetInputMode_0059A530(self, SaveProfile_t_GetControllerSetup_00547CF0());
    }

    g_Unknown_0076E5E4 = 0.0f;
    if (g_Unknown_007894A4 != 0 || (self->playerFlags & PLAYER_FROZEN) || (self->autoPedFlags & AUTOPED_FLAG_2)) {
        if (g_Unknown_007894A8 != 0) {
            self->moveY = 0.0f;
            self->moveX = 0.0f;
            CPlayer_ProcessInput_005ABCA0(self);
            CPlayer_UpdatePitch_0059A620(self);
        }
        CAutoPed_PreProcess_0051C660(self);
        return;
    }

    if (self->health > 0.0f) {
        CPlayer_ProcessInput_005ABCA0(self);
        CPlayer_UpdatePitch_0059A620(self);
        if (self->combatStanceTimer <= 0.0f) {
            CPlayer_UpdateGunBlocked_0059C000(self);
        }
        uint32_t flags = self->playerFlags;
        if ((flags & PLAYER_WEAPON_SWITCH_HELD) && WeaponSwitchDelay(self) > 0.0f) {
            double delay = WeaponSwitchDelay(self);
            WeaponSwitchDelay(self) = (float)(delay - GetFrameDelta_004892F0());
            if (WeaponSwitchDelay(self) <= 0.0f) {
                WeaponSwitchDelay(self) = 0.0f;
                self->playerFlags = flags & ~PLAYER_WEAPON_SWITCH_HELD;
            }
        }

        self->nearbyPickup = nullptr;
        if (self->tranqHits == 0 && self->m_pBodyAnim->currentState != BODY_STATE_WALL_FIRE && g_Unknown_0076F4BC != 0) {
            FindNearbyPickup(self);
            TakeNearbyPickup(self);
        }
        CheckUseableItem(self);
    }

    if (IsScopeOverlayActive_00598150() != 0) {
        const float* zoomLevels = typeData->zoomLevels;  // zoomed out and zoomed in
        float scale = (float)(((double)zoomLevels[1] - zoomLevels[0]) * ScopeZoom(self) + zoomLevels[0]);
        g_ViewScale_00788C4C = scale < 0.4f ? 0.4f : scale;
    } else {
        g_ViewScale_00788C4C = 1.0f;
        ScopeZoom(self) = 0.0f;
    }

    if (self->lookAtEntity != nullptr && (((CEntity*)self->lookAtEntity)->flags & ENTITY_REMOVED)) {
        StopLookAtEntity_005AF930(self);
        CPlayer_StartSneakQte_0059FF40(self, 0, 0, 0);
    }
    CPlayer_UpdateBurnExecutionFx_005A1590(self);
    UpdatePlayerLight(self);
    CPlayer_UpdateControllerLight_00598500(self);
    CPlayer_UpdateExecutionLight_0059B390(self);
    CAutoPed_PreProcess_0051C660(self);
}
