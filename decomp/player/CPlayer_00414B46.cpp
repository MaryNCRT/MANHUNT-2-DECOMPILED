// CPlayer: putting a carried body or object down, choosing what the action button would do, and filtering the
// player's inputs for this frame.
#include <float.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPointMassPhysics.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseable.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/PlayerConfig_t.h"
#include "mh2/classes/String_t.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_LOCKED_ON = 0x1,
    PLAYER_FLAG_40 = 0x40,  // (?) the pitch is moving to targetPitch
    PLAYER_FLAG_100 = 0x100,
    PLAYER_FREE_LOOK = 0x40000,
    PLAYER_CARRYING_BODY = 0x200000,
    PLAYER_FLAG_4000000 = 0x4000000,  // (?) lock-on has been switched off by hand
    PLAYER_FLAG_8000000 = 0x8000000,
    PLAYER_WEAPON_SWITCH_HELD = 0x20000000,
    PLAYER_IGNORE_HELD_ATTACK = 0x80000000,  // (?) the attack button is still down from before, wait for its release
};

// Bits of CPed::pedFlags
enum : uint32_t {
    PED_FLAG_8 = 0x8,
    PED_FLAG_20 = 0x20,
    PED_AIMING = 0x200,  // (?)
    PED_FLAG_800 = 0x800,
    PED_FLAG_4000 = 0x4000,
    PED_LEADS_GRAPPLE = 0x40000,  // (?)
    PED_FLAG_80000 = 0x80000,
    PED_FLAG_1000000 = 0x1000000,
    PED_FLAG_4000000 = 0x4000000,
};

enum : uint32_t {
    ENTITY_FLAG_10 = 0x10,
    ENTITY_FLAG_200000 = 0x200000,
    CLASS_PED_BITS = 0x7,  // all three set in CEntity::classFlags: a character
    CLASS_WEAPON = 0x3001,
    CLASS_4000001 = 0x4000001,
    TYPE_GAS_CAN = 0x400000,  // CTypeData::flags
    ANIM_LINKED = 0x1,
    GROUND_TEST_MASK = 0xFBFFFFFE,
    HIT_ENTITY = 8,  // ColResult_t::hitKind
};

enum : int32_t {
    BT_STAND1 = 0x00,
    BT_STAND2 = 0x01,
    BT_PEEK = 0x0F,
    BT_COMBAT_STANCE_TRANSITION = 0x1B,
    BT_COMBAT_STANCE = 0x1C,
    BT_GRAB = 0x22,
    BT_USE = 0x30,
    BT_WALL_TRANSITION = 0x31,
    BT_WALL_STAND1 = 0x32,
    BT_WALL_STAND2 = 0x33,
    BT_WALL_MOVE1 = 0x34,
    BT_WALL_MOVE2 = 0x35,
    BT_WALL_PEEK = 0x36,
    BT_WALL_FIRE = 0x37,
    BT_CRAWL = 0x45,
    BT_CROUCH_IDLE = 0x46,

    ANIM_GRAB_4F6 = 0x4F6,
    ANIM_BODY_ON_GROUND = 0x5C1,  // (?) lies where it was put down
    ANIM_USE_6A3 = 0x6A3,
    BAT_USE_DEADBODY_PICKUP_FWD = 0x79E,
    BAT_USE_DEADBODY_PICKUP_BKW = 0x79F,
    BAT_USE_DEADBODY_PICKUP_180_FWD = 0x7A0,
    BAT_USE_DEADBODY_PICKUP_180_BKW = 0x7A1,
    BAT_USE_DEADBODY_PICKUP_GAS = 0x7A2,
    BAT_USE_DEADBODY_DROP = 0x7A3,
    BAT_USE_DEADBODY_DROP_QUICK = 0x7A4,
    BAT_USE_DEADBODY_DROP_GAS = 0x7A5,
    BAT_USE_DEADBODY_DROP_GAS_QUICK = 0x7A6,
    ANIM_CROUCH_AFTER_DIVE = 0x7FE,

    TT_FIRE = 3,
    TT_FIRE_CHARGE1 = 4,
    TT_FIRE_CHARGE2 = 5,
    TT_WALLTAP = 11,
    TT_RELOAD1 = 18,
    TT_RELOAD2 = 19,
    TT_BLOCK = 21,
    TT_BLOCK_LEFT = 22,
    TT_BLOCK_RIGHT = 23,

    PEDSTATE_4 = 4,
    PEDSTATE_5 = 5,
    PEDSTATE_6 = 6,
    PEDSTATE_8 = 8,
    PEDSTATE_WALL_10 = 10,
    PEDSTATE_WALL_13 = 13,
    PEDSTATE_WALL_14 = 14,
    PEDSTATE_WALL_17 = 17,
    PEDSTATE_CLIMBING = 0x14,

    // CPlayer::selectedWeaponSlot: what the action button would do. A lower number goes first.
    ACTION_PUT_IN_USE = 0,  // (?) the pedStates 10, 13, 14 and 17 give it
    ACTION_CARRYING = 1,
    ACTION_BODY_2 = 2,  // the two torso animations of CPlayer_TryPickUpBody
    ACTION_BODY_3 = 3,
    ACTION_PICK_UP_GAS_CAN = 4,
    ACTION_USE_OBJECT = 5,
    ACTION_OBSTACLE = 6,
    ACTION_WALL = 7,
    ACTION_CRAWL = 8,
    ACTION_TARGET = 9,
    ACTION_PICK_UP_BODY = 10,
    ACTION_GROUND_ATTACK = 11,
    ACTION_WALL_FROM_CRAWL = 12,
    ACTION_CROUCHING = 13,
    ACTION_NONE = 14,

    // Indexes of CPed::inputs. The names tell what this file shows of them.
    INPUT_ACTION = 0,
    INPUT_1 = 1,
    INPUT_2 = 2,
    INPUT_3 = 3,
    INPUT_4 = 4,
    INPUT_ATTACK = 7,
    INPUT_ATTACK_2 = 8,
    INPUT_ATTACK_9 = 9,    // the next two count as INPUT_ATTACK too
    INPUT_ATTACK_10 = 10,
    INPUT_11 = 11,
    INPUT_12 = 12,
    INPUT_14 = 14,
    INPUT_15 = 15,
    INPUT_17 = 17,
    INPUT_18 = 18,
    INPUT_19 = 19,
    INPUT_20 = 20,
    INPUT_21 = 21,  // with the pad's 0x10 button: stick to the left
    INPUT_22 = 22,  // stick to the right
    INPUT_23 = 23,
    INPUT_SCOPE_25 = 25,  // stick up or down while the scope is up
    INPUT_SCOPE_26 = 26,
    INPUT_RUN = 27,  // (?) needs stamina
    INPUT_30 = 30,
    INPUT_31 = 31,
    INPUT_LOCK_ON = 32,  // (?)
    INPUT_33 = 33,
    INPUT_TOGGLE_LOCK_ON = 34,  // (?)
    INPUT_LOCK_35 = 35,
    INPUT_LOCK_36 = 36,
    INPUT_37 = 37,
    INPUT_43 = 43,
    INPUT_44 = 44,
    INPUT_45 = 45,
    INPUT_46 = 46,
    INPUT_47 = 47,
    INPUT_48 = 48,
    INPUT_49 = 49,
    INPUT_50 = 50,
    NUM_INPUTS = 54,

    BUTTON_10 = 0x10,
    BUTTON_80 = 0x80,

    WEAPON_CLASS_0 = 0,  // 0 and 1 are the melee classes (?)
    WEAPON_CLASS_1 = 1,
    WEAPON_CLASS_FIREARM = 3,
    ITEM_TYPE_6E = 0x6E,

    BONE_CARRIED_415 = 0x415,
    TRANSITION_SHAPE_6 = 6,
    SOUND_PUT_DOWN = 0x1B,
    EVENT_BODY_PUT_DOWN = 0x50,  // (?)
};

static const float STICK_BACK_LIMIT = -0.3f;
static const double TIME_TOLERANCE = 0.0001f;

extern "C" {
// @abi 0x00597DF0 void(ecx,s0:4)
void CCharacter_SetTargetAmbientColour_00597DF0(CCharacter* self, Vec4 colour);
// @abi 0x004ADEE0 eax(ecx,s0)
Matrix* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float degrees);
// @abi 0x0048CF40 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallDie_0048CF40(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D6490 eax(ecx,s0,s1,s2,s3,s4,s5,s6:b)
int32_t ColLine_t_FindClosestHitEx_004D6490(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                            ColResult_t* result, float* distance, int32_t boundsOnly,
                                            uint8_t filterByMaterial);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CEntity* source, int32_t tag,
                                              int32_t updatePlayerVolume);
// Clears the matrix.
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(Matrix* self);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(Vec4* self, const Vec4* other);
// @abi 0x004E3B20 void(ecx,s0,s1,s2:b)
void CEntity_FindSafePosition_004E3B20(CEntity* self, CEntity* nearEntity, Matrix* matrix, bool boundSphereOnly);
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x004A5E80 void(ecx,s0)
void CPedSpace_AddNearbyEntity_004A5E80(CPedSpace* self, void* entity);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004D2FB0 void(ecx)
void CColData_SavePreviousPosition_004D2FB0(CColData* self);
// @abi 0x004D0F00 void(ecx)
void CColData_CollideAllEntities_004D0F00(CColData* self);
// @abi 0x0059CFB0 void(ecx)
void CPlayer_PlaceCarriedEntity_0059CFB0(CPlayer* self);
// @abi 0x004FFA90 void(ecx)
void CPed_CalcGroundSlope_004FFA90(CPed* self);
// @abi 0x00506F50 void(ecx,s0,s1,s2,s3,s4)
void CPed_BlendToMatrix_00506F50(CPed* self, const Matrix* target, float duration, int32_t finishNow,
                                 int32_t skipFitTest, int32_t freeze);
// @abi 0x004F8D30 void(ecx)
void CPed_ClearGroundSlope_004F8D30(CPed* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004FF370 void(ecx,s0)
void CPed_StartSeparateCollisionMatrix_004FF370(CPed* self, int32_t hold);
// @abi 0x004FAF20 void(ecx,s0)
void CPed_SetHeadingFromMatrix_004FAF20(CPed* self, const Matrix* matrix);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x004F8500 void(ecx)
void CPed_ResetPedState_004F8500(CPed* self);
// @abi 0x004FF6D0 void(ecx)
void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);

// @abi 0x005146D0 void(s0)
void StopClimbMove_005146D0(CPed* ped);
// @abi 0x005A18D0 al(ecx,s0:b)
bool CPlayer_FindTargetInView_005A18D0(CPlayer* self, bool onlyAware);
// @abi 0x00598150 eax()
int32_t IsScopeOverlayActive_00598150();
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004F8AC0 eax(ecx)
int32_t CPed_IsHoldingResponder_004F8AC0(CPed* self);  // only the low byte counts
// @abi 0x00430B41 eax(ecx)
int32_t CPed_IsCrouching_00430B41(CPed* self);
// @abi 0x005A1A80 eax(ecx,s0)
int32_t CPlayer_TryPickUpBody_005A1A80(CPlayer* self, int32_t startAnim);
// @abi 0x004E8A10 eax(ecx)
void* GetPedHeldObject_004E8A10(CPed* ped);
// The original's callers also push a radius (2), which it never reads.
// @abi 0x004A1D40 eax(s0)
CEntity* FindNearestUsableEntity_004A1D40(CAutoPed* ped);
// @abi 0x004F8B20 void(ecx,s0)
void CPed_SetUseable_004F8B20(CPed* self, void* useable);
// @abi 0x004FDC50 eax(ecx,s0,s1)
int32_t CPed_TryGroundAttack_004FDC50(CPed* self, int32_t attackObjects, int32_t startAttack);
// @abi 0x00533540 eax(ecx,s0)
char* CUseableTypeData_GetUserAnimName_00533540(CUseableTypeData* self, int32_t index);
// Looks for something nearby to carry: a gas can with wantGasCan, else a dead body. With pickUp the player also
// starts to pick it up.
// @abi 0x0059C240 eax(ecx,s0,s1)
int32_t CPlayer_PickUpBody_0059C240(CPlayer* self, int32_t wantGasCan, int32_t pickUp);
// @abi 0x0059B500 al(ecx)
bool CPlayer_ChooseUseAction_0059B500(CPlayer* self);
// @abi 0x004F8570 eax(ecx,s0)
int32_t CPed_TryStartCrawl_004F8570(CPed* self, int32_t start);
// @abi 0x00515260 al(s0)
bool IsCrawlingAfterDive_00515260(CPed* ped);
// @abi 0x00506700 eax(ecx,s0,s1)
int32_t CPed_TestWallProbe_00506700(CPed* self, void* a1, void* a2);
// @abi 0x004F85D0 eax(ecx)
int32_t CPed_ProbeAhead_004F85D0(CPed* self);
// @abi 0x004F75F0 eax(ecx)
int32_t CPedBodyAnim_t_IsUsingObject_004F75F0(CPedBodyAnim_t* self);
// @abi 0x00533720 void(ecx)
void CUseable_ReleaseUser_00533720(CUseable* self);

// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// With held 0 the action must have started just now.
// @abi 0x004040A2 eax(s0,s1)
int32_t IsActionActive_004040A2(int32_t action, int32_t held);
// @abi 0x00414DA0 st0()
float GetGameTimeSeconds_00414DA0();
// @abi 0x00491310 st0(ecx)
float CPedTorsoAnim_t_GetCurrentAttackEndTime_00491310(CPedTorsoAnim_t* self);
// @abi 0x00516330 al(s0)
bool IsCrouchingNotGrabbing_00516330(CPed* ped);
// @abi 0x004A6310 eax(ecx)
int32_t CAmmoWeapon_IsOutOfAmmo_004A6310(CAmmoWeapon* self);
// @abi 0x00402B00 eax(ecx)
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00491370 eax(ecx)
int32_t CPedTorsoAnim_t_IsInAttackChainWindow_00491370(CPedTorsoAnim_t* self);
// @abi 0x007CE700 eax(ecx)
int32_t CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(CPedTorsoAnim_t* self);
// Taps the wall and clears both attack inputs.
// @abi 0x00516370 void(s0)
void Sub_00516370(CPed* ped);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);  // only the low byte counts
// @abi 0x0042E11D al(ecx)
bool CPed_IsCrawling_0042E11D(CPed* self);
// @abi 0x007AEAE0 eax(ecx)
int32_t CWeaponData_t_IsMeleeType_007AEAE0(CWeapon* self);
// @abi 0x0054C2F0 eax()
int32_t Inventory_BlocksInput_0054C2F0();
// @abi 0x00401FD0 eax(ecx)
int32_t CPedBodyAnim_t_IsInGrapple_00401FD0(CPedBodyAnim_t* self);
// @abi 0x0056FF20 al(ecx,s0,s1:b)
bool PlayerConfig_t_IsActionActive_0056FF20(PlayerConfig_t* self, int32_t action, bool held);
// @abi 0x00598B00 void(ecx)
void CPlayer_TryHoldSneakRun_00598B00(CPlayer* self);
// @abi 0x004F7580 eax(ecx)
int32_t CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(CPedBodyAnim_t* self);
// @abi 0x00597FA0 eax(ecx)
int32_t CPedTorsoAnim_t_IsSwitchingWeapon_00597FA0(CPedTorsoAnim_t* self);
// @abi 0x00597FC0 eax(ecx)
int32_t CPedTorsoAnim_t_IsWeaponSwitchRequested_00597FC0(CPedTorsoAnim_t* self);
// @abi 0x004278F6 eax(ecx)
int32_t CPlayer_IsTargetLockActive_004278F6(CPlayer* self);
// @abi 0x005D13C0 al()
uint8_t ReturnFalse_005D13C0();
// @abi 0x0059D8D0 eax(ecx,s0,s1,s2)
int32_t CPlayer_CanSeeTarget_0059D8D0(CPlayer* self, CPed* target, int32_t useFirstRange, float margin);
// @abi 0x0059DA00 void(ecx,s0,s1)
void CPlayer_SetLockTarget_0059DA00(CPlayer* self, CPed* target, float turnTime);
// @abi 0x00547030 eax()
uint32_t Pad_WasPressed40_00547030();
// @abi 0x00597E60 eax()
int32_t IsButton80JustPressed_00597E60();
// @abi 0x00599DB0 eax(ecx)
int32_t CPlayer_HasEnoughStamina_00599DB0(CPlayer* self);
// @abi 0x00489170 st0(ecx)
float Vec2Length_00489170(const Vec2* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x0059D690 void(ecx,s0)
void CPlayer_SetTargetPitch_0059D690(CPlayer* self, float pitch);
// @abi 0x004F91C0 al(ecx,s0)
bool CPed_IsTransitionShapeBlocked_004F91C0(CPed* self, int32_t shape);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// Gives word 88 of the character's physics object.
// @abi 0x004F6300 eax(ecx)
word_t Sub_004F6300(CCharacter* self);
// @abi 0x0054C0C0 al()
uint8_t WeaponSwap_IsActive_0054C0C0();
// @abi 0x00402100 eax(ecx)
int32_t CPedTorsoAnim_t_IsBlocking_00402100(CPedTorsoAnim_t* self);
// @abi 0x00597F80 eax(ecx)
int32_t CPedTorsoAnim_t_IsBlockRequested_00597F80(CPedTorsoAnim_t* self);
// @abi 0x004019A0 eax(ecx)
int32_t CPedBodyAnim_t_IsWallStateNotTransition_004019A0(CPedBodyAnim_t* self);
// @abi 0x0051D7D0 eax(ecx)
word_t CAutoPed_GetAction4E4_0051D7D0(CAutoPed* self);
// @abi 0x0051D800 eax(ecx)
word_t CAutoPed_GetAction4E8_0051D800(CAutoPed* self);
// @abi 0x004021C0 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttackRequested_004021C0(CPedTorsoAnim_t* self);
// @abi 0x0042A6D0 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttacking_0042A6D0(CPedTorsoAnim_t* self);
// @abi 0x00402E80 eax(ecx)
int32_t CPedBodyAnim_t_IsState15Or54_00402E80(CPedBodyAnim_t* self);
// @abi 0x00526AA0 eax(ecx)
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
// @abi 0x007C1630 eax(ecx)
int32_t IsValue150InRange_007C1630(CPedBodyAnim_t* self);
// @abi 0x00402500 eax(ecx)
int32_t CPedBodyAnim_t_IsJumping_00402500(CPedBodyAnim_t* self);
// @abi 0x00597F30 eax(ecx)
int32_t CPedBodyAnim_t_IsMountingClimbable_00597F30(CPedBodyAnim_t* self);
// @abi 0x00402900 eax(ecx)
int32_t CPedBodyAnim_t_IsFiring_00402900(CPedBodyAnim_t* self);
// @abi 0x00402940 eax(ecx)
int32_t CPedBodyAnim_t_IsDiving_00402940(CPedBodyAnim_t* self);
// Whether the body state is 0x32, standing at a wall.
// @abi 0x004F8DA0 al(ecx)
uint8_t Sub_004F8DA0(CPed* self);

extern const Vec4 g_AxisY_006B3228;
extern uint8_t g_AiSoundManager_006E4B28[];
extern InputState_t g_InputState_0076BE7C;
extern PlayerConfig_t g_PlayerConfig_0076E608;
extern int32_t g_InputEnabled_006B17C4;
extern float g_ActionHoldTime_006D02B0;              // (?) what the player's three timers from 123C must reach
extern int32_t g_InputWhileHeld_006D02D0[NUM_INPUTS];  // 1: the input lasts while its button is held
extern uint8_t g_0076E5DB;
extern uint8_t g_0076E5E8;  // g_0076E5DB of the last frame
extern uint8_t g_LockOnToggled_0076E5EA;  // (?)
extern uint8_t g_Unknown_0076E5EB;  // (?)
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

static inline Vec4* Position(const CEntity* entity)
{
    return Row(LocalMatrix(entity), 3);
}

static inline CColData* ColData(const CEntity* entity)
{
    return (CColData*)entity->collisionObject;
}

static inline void CopyAmbientColour(CPed* body, CPlayer* self)
{
    CCharacter_SetTargetAmbientColour_00597DF0(body, *(const Vec4*)self->targetAmbientColour);
}

// Makes the body face the other way than the player.
static void TurnAgainstPlayer(CPed* body, CPlayer* self)
{
    Matrix_t_operatorAssign_004ADEE0(LocalMatrix(body), LocalMatrix(self));
    Matrix_Rotate_0057F6A0(LocalMatrix(body), &g_AxisY_006B3228, 180.0f);
}

static void PutWherePlayerStands(CPed* body, CPlayer* self)
{
    Vec4 position = *Position(self);
    TurnAgainstPlayer(body, self);
    CallThis<void>(VFUNC(body, 0x1B8), body, &position, (int32_t)1);  // SetPosition (?)
}

static void MakeCollidable(CPed* body)
{
    CColData_UpdateFromMatrix_004D1FE0(ColData(body));
    CColData_SavePreviousPosition_004D2FB0(ColData(body));
    CColData* colData = ColData(body);
    colData->disabled &= (uint8_t)~1;
    colData->ignoreEntities = 0;
    CColData_CollideAllEntities_004D0F00(ColData(body));
    body->ledgeShapeForced = 0;
}

static void LieOnBack(CPed* body)
{
    body->m_pBodyAnim->m_liesForwards = false;
    AT(uint8_t, body->m_pBodyAnim, 0x1A5) = 1;
}

// Lets go of the body beside the player; it falls by itself.
static void DropBeside(CPed* body, CPlayer* self)
{
    Vec4 offset = {-0.221f, 0.0f, 0.332f, 0.0f};
    Matrix_t_operatorAssign_004ADEE0(LocalMatrix(body), LocalMatrix(self));
    Vec3_RotateBy_00580390(Position(body), &offset, LocalMatrix(self));
    Vec3_Add_0060D800(Position(body), Position(body), Position(self));

    ColData(body)->useBoxTest = 0;
    MakeCollidable(body);
    CallThis<void>(VFUNC(body->physics, 0x3C), body->physics);
    CallThis<void>(VFUNC(body->physics, 0x28), body->physics);
    LieOnBack(body);
}

// Lays the body on the ground below it, tilted with the slope. If there is none within two units it stays
// collidable and falls.
static void LayOnGround(CPed* body)
{
    CPedBodyAnim_t_SetStateFallDie_0048CF40(body->m_pBodyAnim, ANIM_BODY_ON_GROUND);
    LieOnBack(body);
    CPedBodyAnim_t_TryChangeState_0048F5D0(body->m_pBodyAnim, 1);
    CPedBodyAnim_t_Update_00410BA9(body->m_pBodyAnim);
    CEntityAnim_Update_004033CC(body->entityAnim, body);
    CallThis<void>(VFUNC(body, 0x50), body, (int32_t)0);  // SetVisible (?)

    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, Position(body), &g_AxisY_006B3228);
    Vec4 down = {0.0f, -2.0f, 0.0f, 0.0f};
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &start, &down);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    ColResult_t ground;
    ColResult_t_Constructor_004DEB10(&ground);
    float distance = FLT_MAX;
    if (!ColLine_t_FindClosestHitEx_004D6490(&line, GROUND_TEST_MASK, 1, 1, &ground, &distance, 0, 0)) {
        MakeCollidable(body);
        CPed_StartSeparateCollisionMatrix_004FF370(body, 1);
        CallThis<void>(VFUNC(body->physics, 0x3C), body->physics);
        return;
    }

    bool onSpecialEntity = ground.hitKind == HIT_ENTITY && (ground.entity->classFlags & CLASS_4000001) == CLASS_4000001;
    AT(int32_t, body, 0x228) = onSpecialEntity;
    const Vec4* groundPoint = (const Vec4*)&ground.point;
    *Position(body) = *groundPoint;
    CPed_CalcGroundSlope_004FFA90(body);
    float pitch = AT(float, body, 0x43C);
    float roll = AT(float, body, 0x448);

    Matrix target;
    Sub_00476DE0(&target);
    Matrix_t_operatorAssign_004ADEE0(&target, LocalMatrix(body));
    Vec4 axisX = {1.0f, 0.0f, 0.0f, 0.0f};
    Matrix_Rotate_0057F6A0(&target, &axisX, -pitch);
    Vec4 axisZ = {0.0f, 0.0f, 1.0f, 0.0f};
    Matrix_Rotate_0057F6A0(&target, &axisZ, -roll);
    *Row(&target, 3) = *groundPoint;
    CPed_BlendToMatrix_00506F50(body, &target, 0.15f, 1, 0, 1);
    CallThis<void>(VFUNC(body, 0x50), body, (int32_t)0);
    CPed_ClearGroundSlope_004F8D30(body);

    ColData(body)->useBoxTest = 1;
    ColData(body)->disabled |= 1;
    CallThis<void>(VFUNC(body->physics, 0x38), body->physics);
    CPed_SetPedFlag_004F95C0(body, PED_FLAG_4000000, 1);
}

// Puts an object down upright in a free place near the player.
static void PutDownObject(CPlayer* self)
{
    Matrix matrix;
    Sub_00476DE0(&matrix);
    *Row(&matrix, 1) = g_AxisY_006B3228;
    *Row(&matrix, 0) = *Row(LocalMatrix((CEntity*)self->carriedEntity), 0);
    Row(&matrix, 0)->y = 0.0f;
    Vec3Normalise_0041A840(Row(&matrix, 0));
    Vec4_t_Set_00414BF0(Row(&matrix, 2), Row(LocalMatrix((CEntity*)self->carriedEntity), 2));
    Row(&matrix, 2)->y = 0.0f;
    Vec3Normalise_0041A840(Row(&matrix, 2));

    CEntity* carried = (CEntity*)self->carriedEntity;
    Vec4_t_Set_00414BF0(Row(&matrix, 3), Position(carried));
    CEntity_FindSafePosition_004E3B20(carried, self, &matrix, false);
    carried = (CEntity*)self->carriedEntity;
    CallThis<void>(VFUNC(carried, 0x40), carried, &matrix);  // SetMatrix (?)
    CEntity_SetDynamic_004E60D0((CEntity*)self->carriedEntity);
    CPedSpace_AddNearbyEntity_004A5E80(self->pedSpace, self->carriedEntity);
    self->playerFlags &= ~PLAYER_CARRYING_BODY;
    cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, SOUND_PUT_DOWN, self, 1, 1);
}

// Puts down what the player carries. How depends on the use animation that is running: the put-down animations
// end with the thing laid down, any other moment drops it. With atPlayer a body whose pick-up is cut short, or
// that is carried, is laid down where the player stands instead of being dropped beside.
// @fn 0x00414B46 void(ecx,s0)
extern "C" void CPlayer_PutDownBody_00414B46(CPlayer* self, int32_t atPlayer)
{
    CPed* body = (CPed*)self->carriedEntity;
    if (body) {
        bool isBody = true;
        bool layDown = false;
        int32_t useAnim = self->m_pBodyAnim->animIds[BT_USE];

        if (self->m_pBodyAnim->currentState != BT_USE) {
            if ((body->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS) {
                CopyAmbientColour(body, self);
                if (atPlayer) {
                    PutWherePlayerStands(body, self);
                    layDown = true;
                } else {
                    DropBeside(body, self);
                }
            } else {
                CPlayer_PlaceCarriedEntity_0059CFB0(self);
                isBody = false;
            }
        } else {
            switch (useAnim) {
            case BAT_USE_DEADBODY_PICKUP_FWD:
            case BAT_USE_DEADBODY_PICKUP_BKW:
            case BAT_USE_DEADBODY_PICKUP_180_FWD:
            case BAT_USE_DEADBODY_PICKUP_180_BKW:
                CopyAmbientColour(body, self);
                if (atPlayer) {
                    PutWherePlayerStands(body, self);
                    layDown = true;
                }
                break;
            case BAT_USE_DEADBODY_DROP: {
                CopyAmbientColour(body, self);
                TurnAgainstPlayer(body, self);
                Frame_t* bone = CPed_GetBoneNode_004F7E00(body, BONE_CARRIED_415);
                if (bone->root->dirty) {
                    Frame_t_UpdateIfDirty_005C0880(bone);
                }
                *Position(body) = *Row(&bone->world, 3);
                Position(body)->y = Position(self)->y;
                CallThis<void>(VFUNC(body, 0x1B8), body, Position(body), (int32_t)1);
                cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, SOUND_PUT_DOWN, self, 1, 1);
                layDown = true;
                break;
            }
            case BAT_USE_DEADBODY_DROP_QUICK:
                CopyAmbientColour(body, self);
                DropBeside(body, self);
                break;
            case BAT_USE_DEADBODY_DROP_GAS:
            case BAT_USE_DEADBODY_DROP_GAS_QUICK:
                PutDownObject(self);
                isBody = false;
                break;
            case ANIM_USE_6A3: {
                CEntity* carried = body;
                CallThis<void>(VFUNC(carried, 0x40), carried, LocalMatrix(carried));
                ColData((CEntity*)self->carriedEntity)->useBoxTest = 1;
                ColData((CEntity*)self->carriedEntity)->disabled |= 1;
                CallThis<void>(VFUNC(self->carriedEntity, 0x4C), self->carriedEntity);
                isBody = false;
                break;
            }
            default:
                CPlayer_PlaceCarriedEntity_0059CFB0(self);
                isBody = false;
                break;
            }
        }

        if (isBody) {
            if (layDown) {
                LayOnGround(body);
            }
            CPed_SetHeadingFromMatrix_004FAF20(body, nullptr);
            body->flags &= ~(ENTITY_FLAG_200000 | ENTITY_FLAG_10);
            body->deathTimer = 240.0f;
            body->carryPartner = nullptr;
            TriggerEntityEvent_005DFCC0(self, EVENT_BODY_PUT_DOWN);
        }
    }

    CPed_ResetPedState_004F8500(self);
    self->carriedEntity = nullptr;
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 0);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_4000, 0);
    CPed_EndSeparateCollisionMatrix_004FF6D0(self);
    self->playerFlags &= ~PLAYER_CARRYING_BODY;
    CPointMassPhysics* physics = (CPointMassPhysics*)self->physics;
    AT(float, physics, 0xAC) = 0.0f;
    AT(float, physics, 0xA8) = physics->entityMatrix->m[3][1];
    self->playerFlags &= ~PLAYER_WEAPON_SWITCH_HELD;
    if (self->selectedWeaponSlot == ACTION_CARRYING) {
        self->selectedWeaponSlot = ACTION_NONE;
    }
}

static inline bool HasBeenLongEnough(float timer)
{
    return (double)g_ActionHoldTime_006D02B0 - TIME_TOLERANCE <= (double)timer;
}

// Gives the object being used free again, unless its use animation still runs.
static void ReleaseUseable(CPlayer* self)
{
    if (CPedBodyAnim_t_IsUsingObject_004F75F0(self->m_pBodyAnim)) {
        return;
    }
    CUseable* useable = (CUseable*)self->useable;
    if (useable && useable->user == self) {
        CUseable_ReleaseUser_00533720(useable);
    }
}

// Does the action that was chosen before.
static void PerformAction(CPlayer* self)
{
    switch (self->selectedWeaponSlot) {
    case ACTION_CARRYING:
    case ACTION_BODY_2:
    case ACTION_BODY_3:
        CPlayer_TryPickUpBody_005A1A80(self, 1);
        break;
    case ACTION_USE_OBJECT:
        if ((self->playerFlags & PLAYER_CARRYING_BODY) && GetPedHeldObject_004E8A10(self)) {
            CPed_SetUseable_004F8B20(self, FindNearestUsableEntity_004A1D40(self));
        }
        if (self->useable) {
            CallThis<void>(VFUNC(self->useable, 0x78), self->useable, (CPed*)self);  // OnUsed (?)
        }
        break;
    case ACTION_GROUND_ATTACK:
        CPed_TryGroundAttack_004FDC50(self, 1, 1);
        break;
    default:
        break;
    }
    self->selectedWeaponSlot = ACTION_NONE;
}

// The choice while something is carried: a gas can may be used on the useable object nearby (action 5), all
// else can only be put down.
static void ChooseCarryingAction(CPlayer* self)
{
    int32_t& action = self->selectedWeaponSlot;
    if (GetPedHeldObject_004E8A10(self)) {
        if (!self->useable) {
            CPed_SetUseable_004F8B20(self, FindNearestUsableEntity_004A1D40(self));
        }
        CUseable* useable = (CUseable*)self->useable;
        if (useable) {
            CUseableTypeData* typeData = (CUseableTypeData*)useable->typeData;
            if (CUseableTypeData_GetUserAnimName_00533540(typeData, 0) &&
                strcmp(CUseableTypeData_GetUserAnimName_00533540(typeData, 0), "Gas_Can") == 0) {
                action = self->m_pBodyAnim->currentState == BT_USE ? ACTION_NONE : ACTION_USE_OBJECT;
                return;
            }
        }
        if (action == ACTION_USE_OBJECT) {
            action = ACTION_NONE;
        }
        CPed_SetUseable_004F8B20(self, nullptr);
    }
    if (!(self->pedFlags & PED_FLAG_8) && self->m_pBodyAnim->currentState != BT_USE) {
        action = ACTION_CARRYING;
    } else if (action == ACTION_CARRYING || action == ACTION_USE_OBJECT) {
        action = ACTION_NONE;
    }
}

// Chooses what the action button would do now, the lowest number that is possible, and keeps it for the prompt.
// An action already chosen is only replaced by a more important one, or dropped when it is no longer possible.
// With perform the current choice is carried out instead.
// @fn 0x005A4080 void(ecx,s0)
extern "C" void CPlayer_ChooseAction_005A4080(CPlayer* self, int32_t perform)
{
    int32_t& action = self->selectedWeaponSlot;
    if (perform) {
        StopClimbMove_005146D0(self);
    }
    if (self->pedState == PEDSTATE_CLIMBING || STICK_BACK_LIMIT > g_InputState_0076BE7C.moveY) {
        action = ACTION_NONE;
        return;
    }

    bool hasTarget = CPlayer_FindTargetInView_005A18D0(self, false);
    if (IsScopeOverlayActive_00598150() || self->tranqHits != 0 ||
        (!hasTarget && CPed_IsHoldingMeleeWeapon_004FDFC0(self) && (self->playerFlags & PLAYER_LOCKED_ON)) ||
        self->m_pBodyAnim->currentState == BT_WALL_FIRE) {
        action = ACTION_NONE;
        return;
    }

    bool holdsGun = CPed_HasFirearm_004F89A0(self) != 0 || (uint8_t)CPed_IsHoldingResponder_004F8AC0(self) != 0;
    bool aimsWithoutGun = (self->pedFlags & PED_AIMING) && !holdsGun;
    if (aimsWithoutGun && action != ACTION_NONE && action != ACTION_PUT_IN_USE && action != ACTION_WALL &&
        action != ACTION_USE_OBJECT) {
        action = ACTION_NONE;
        return;
    }
    if (CPed_IsCrouching_00430B41(self)) {
        action = ACTION_CROUCHING;
    }

    if (perform) {
        PerformAction(self);
        ReleaseUseable(self);
        return;
    }

    if (self->pedState == PEDSTATE_WALL_10 || self->pedState == PEDSTATE_WALL_14 ||
        self->pedState == PEDSTATE_WALL_13 || self->pedState == PEDSTATE_WALL_17) {
        action = ACTION_PUT_IN_USE;
        return;
    }
    if (action == ACTION_PUT_IN_USE) {
        action = ACTION_NONE;
    }

    if (!aimsWithoutGun) {
        if (self->playerFlags & PLAYER_CARRYING_BODY) {
            ChooseCarryingAction(self);
            return;
        }
        if (action == ACTION_CARRYING) {
            action = ACTION_NONE;
        }

        if (action >= ACTION_BODY_2 && HasBeenLongEnough(AT(float, self, 0x1244))) {
            if (CPlayer_TryPickUpBody_005A1A80(self, 0)) {
                action = (self->toggledPed->pedFlags & PED_FLAG_20) ? ACTION_BODY_3 : ACTION_BODY_2;
                return;
            }
            if (action == ACTION_BODY_3 || action == ACTION_BODY_2) {
                action = ACTION_NONE;
            }
        }

        if (action >= ACTION_PICK_UP_GAS_CAN && HasBeenLongEnough(AT(float, self, 0x123C))) {
            if (CPlayer_PickUpBody_0059C240(self, 1, 0)) {
                action = ACTION_PICK_UP_GAS_CAN;
                return;
            }
            if (action == ACTION_PICK_UP_GAS_CAN) {
                action = ACTION_NONE;
            }
        }

        if (CPlayer_ChooseUseAction_0059B500(self)) {
            return;
        }

        bool locked = self->m_pBodyAnim->animIds[BT_USE] == BAT_USE_DEADBODY_PICKUP_GAS || self->controlLocked;
        if (action >= ACTION_TARGET) {
            if (hasTarget && !locked) {
                action = ACTION_TARGET;
            } else if (action == ACTION_TARGET) {
                action = ACTION_NONE;
            }
        }
        if (CPed_TryStartCrawl_004F8570(self, 0)) {
            action = ACTION_CRAWL;
        }
    }

    if (action >= ACTION_OBSTACLE) {
        if (self->pedState != PEDSTATE_5 && !IsCrawlingAfterDive_00515260(self) &&
            CPed_TestWallProbe_00506700(self, &AT(uint8_t, self, 0x124C), &AT(uint8_t, self, 0x1254))) {
            if (!aimsWithoutGun && CPed_ProbeAhead_004F85D0(self)) {
                action = ACTION_OBSTACLE;
            } else {
                action = action == ACTION_CRAWL ? ACTION_WALL_FROM_CRAWL : ACTION_WALL;
            }
            return;
        }
        if (action == ACTION_WALL || action == ACTION_OBSTACLE) {
            action = ACTION_NONE;
        }
    }

    if (aimsWithoutGun) {
        if (CPlayer_ChooseUseAction_0059B500(self)) {
            return;
        }
    } else {
        if (action >= ACTION_PICK_UP_BODY && HasBeenLongEnough(AT(float, self, 0x123C))) {
            if (CPlayer_PickUpBody_0059C240(self, 0, 0) && self->tranqHits == 0) {
                action = ACTION_PICK_UP_BODY;
                return;
            }
            if (action == ACTION_PICK_UP_BODY) {
                action = ACTION_NONE;
            }
        }
        if (action >= ACTION_GROUND_ATTACK && HasBeenLongEnough(AT(float, self, 0x1240))) {
            if (CPed_TryGroundAttack_004FDC50(self, 1, 0)) {
                action = ACTION_GROUND_ATTACK;
                return;
            }
            if (action == ACTION_GROUND_ATTACK) {
                action = ACTION_NONE;
            }
        }
    }
    ReleaseUseable(self);
}

// What the input tests of one frame share.
struct AttackInputs {
    CWeapon* weapon;   // in the player's hand, may be null
    bool timed;        // the attack inputs are replaced by how long the button was held
    bool attackSeen;   // an attack input got as far as the check of PLAYER_IGNORE_HELD_ATTACK
    bool attack2Seen;  // the same for INPUT_ATTACK_2
};

// While the attack button is still down from before pedFlag 1000000 was set the attack inputs are ignored. A new
// press or crouching ends that. Returns whether to ignore them now.
static bool IgnoresHeldAttack(CPlayer* self, CWeapon* weapon, bool secondAttack)
{
    uint32_t flags = self->playerFlags;
    if (flags & PLAYER_IGNORE_HELD_ATTACK) {
        if (!CPed_IsCrouching_00430B41(self)) {
            return true;
        }
        self->playerFlags = flags & ~PLAYER_IGNORE_HELD_ATTACK;
        return false;
    }
    if (!(self->pedFlags & PED_FLAG_1000000) || CPed_IsCrouching_00430B41(self) ||
        (weapon && CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_FIREARM)) {
        return false;
    }
    if (secondAttack) {
        if (IsActionActive_004040A2(INPUT_ATTACK_2, 0)) {
            return false;
        }
    } else if (IsActionActive_004040A2(INPUT_ATTACK, 0) || IsActionActive_004040A2(INPUT_ATTACK_9, 0)) {
        return false;
    }
    self->playerFlags |= PLAYER_IGNORE_HELD_ATTACK;
    return true;
}

static bool IsAttackBlocked(CPlayer* self, int32_t input, int32_t whileHeld, AttackInputs* attacks)
{
    CWeapon* weapon = attacks->weapon;
    if (CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)0, (int32_t)1) && IsCrouchingNotGrabbing_00516330(self) &&
        !CPed_IsCrouching_00430B41(self) && !CPedBodyAnim_t_IsUsingObject_004F75F0(self->m_pBodyAnim)) {
        Sub_00516370(self);
        return true;
    }
    if (self->inputs[INPUT_ACTION]) {
        attacks->timed = false;
        return true;
    }
    if (self->m_pTorsoAnim->m_state == TT_WALLTAP) {
        return true;
    }

    bool armed = CPed_HasFirearm_004F89A0(self) ||
                 (CPed_IsHoldingThrowable_004F8A20(self) && (self->pedFlags & PED_AIMING));
    bool flag1000000 = self->m_pBodyAnim->currentState != BT_WALL_FIRE && (self->pedFlags & PED_FLAG_1000000);
    if ((uint8_t)CPed_IsCrouching_004F8D70(self) && armed) {
        return true;
    }
    if (input == INPUT_ATTACK_9 && armed && !flag1000000) {
        return true;
    }
    if (input == INPUT_ATTACK_10 && (!armed || flag1000000)) {
        return true;
    }

    if (CPed_IsCrawling_0042E11D(self)) {
        return true;
    }
    int32_t bodyState = self->m_pBodyAnim->currentState;
    if (bodyState == BT_WALL_PEEK || (self->playerFlags & PLAYER_FREE_LOOK) ||
        (bodyState == BT_CRAWL && weapon && CWeaponData_t_IsMeleeType_007AEAE0(weapon)) ||
        Inventory_BlocksInput_0054C2F0()) {
        return true;
    }
    CEntity* carried = (CEntity*)self->carriedEntity;
    if (carried && !(((CTypeData*)carried->typeData)->flags & TYPE_GAS_CAN)) {
        return true;
    }
    if (self->pedState == PEDSTATE_CLIMBING) {
        return true;
    }

    bool blocked = IgnoresHeldAttack(self, weapon, false);
    attacks->attackSeen = true;
    if (!CPedBodyAnim_t_IsInWallState_00402B00(self->m_pBodyAnim) && weapon &&
        CWeaponData_t_IsMeleeType_007AEAE0(weapon) && !CPed_IsCrouching_00430B41(self) &&
        !(self->pedFlags & PED_LEADS_GRAPPLE) && !CPedBodyAnim_t_IsInGrapple_00401FD0(self->m_pBodyAnim) &&
        !PlayerConfig_t_IsActionActive_0056FF20(&g_PlayerConfig_0076E608, INPUT_12, true) &&
        (IsActionActive_004040A2(INPUT_ATTACK, whileHeld) || IsActionActive_004040A2(INPUT_ATTACK_9, whileHeld)) &&
        (self->pedFlags & PED_FLAG_1000000)) {
        return blocked;
    }
    if (!blocked) {
        CPlayer_TryHoldSneakRun_00598B00(self);
    }
    return blocked;
}

static bool IsSecondAttackBlocked(CPlayer* self, AttackInputs* attacks)
{
    bool blocked = self->carriedEntity != nullptr || self->m_pBodyAnim->currentState == BT_CRAWL;
    if (self->m_pBodyAnim->currentState == BT_WALL_PEEK) {
        return true;
    }
    if (self->controlLocked) {
        blocked = true;
    }
    if (CPed_IsHoldingMeleeWeapon_004FDFC0(self) && self->tranqHits != 0) {
        blocked = true;
    }
    if (self->pedState == PEDSTATE_CLIMBING || (self->playerFlags & PLAYER_FREE_LOOK)) {
        return true;
    }
    if (IgnoresHeldAttack(self, attacks->weapon, true)) {
        blocked = true;
    }
    if (!blocked) {
        CPlayer_TryHoldSneakRun_00598B00(self);
    }
    attacks->attack2Seen = true;
    return blocked;
}

static bool IsInput11Blocked(CPlayer* self)
{
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    int32_t useAnim = bodyAnim->animIds[BT_USE];
    bool picksUpBody = bodyAnim->currentState == BT_USE && useAnim >= BAT_USE_DEADBODY_PICKUP_FWD &&
                       useAnim <= BAT_USE_DEADBODY_PICKUP_180_BKW;

    bool busy = (self->playerFlags & PLAYER_CARRYING_BODY) != 0;
    if (!busy) {
        busy = CCollectable_IsScopedWeapon_00526AA0(CCharacter_GetCurrentInventoryItem_00421A6F(self)) &&
               (self->pedFlags & PED_AIMING) && self->executionState != 3;
    }
    if (!busy) {
        bodyAnim = self->m_pBodyAnim;
        busy = CPedBodyAnim_t_IsInWallState_00402B00(bodyAnim) || (self->playerFlags & PLAYER_FREE_LOOK) ||
               IsValue150InRange_007C1630(bodyAnim) || CPedBodyAnim_t_IsJumping_00402500(bodyAnim) ||
               CPedBodyAnim_t_IsMountingClimbable_00597F30(bodyAnim) || self->pedState == PEDSTATE_4 ||
               self->pedState == PEDSTATE_CLIMBING || CPedBodyAnim_t_IsFiring_00402900(bodyAnim) ||
               self->inputs[INPUT_ATTACK] || self->inputs[INPUT_ATTACK_2] ||
               CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(bodyAnim) || self->pedState == PEDSTATE_6 ||
               self->inputs[INPUT_46] || CPedBodyAnim_t_IsDiving_00402940(bodyAnim) ||
               g_InputState_0076BE7C.moveY < -0.03f || AT(int32_t, self, 0x220) ||
               bodyAnim->animIds[BT_USE] == BAT_USE_DEADBODY_PICKUP_GAS || self->target || picksUpBody;
    }
    if (!busy || Sub_004F8DA0(self) || (uint8_t)CPed_IsCrouching_004F8D70(self)) {
        return false;
    }
    return self->pedState != PEDSTATE_6;
}

// The previous body animation, a peek round a corner, is still fading out.
static bool IsPeekFadingOut(CPlayer* self)
{
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)self->m_pBodyAnim->m_pPrevAnim;
    if (!anim) {
        return false;
    }
    if (!String_t_Equals_005FDA80((String_t*)anim->hierarchy, "BAT_PEEK_R_ANIM")) {
        anim = (CAnimBlendAssociation*)self->m_pBodyAnim->m_pPrevAnim;
        if (!String_t_Equals_005FDA80((String_t*)anim->hierarchy, "BAT_PEEK_L_ANIM")) {
            return false;
        }
    }
    anim = (CAnimBlendAssociation*)self->m_pBodyAnim->m_pPrevAnim;
    return (anim->flags & ANIM_LINKED) && 1.0f > anim->blendAmount;
}

static bool IsInput45Blocked(CPlayer* self)
{
    if ((self->playerFlags & PLAYER_CARRYING_BODY) || AT(uint8_t, self, 0x1014) == 1 || self->pedState == PEDSTATE_8 ||
        CAutoPed_GetAction4E4_0051D7D0(self) || CAutoPed_GetAction4E8_0051D800(self) ||
        self->pedState == PEDSTATE_CLIMBING) {
        return true;
    }
    CPedTorsoAnim_t* torsoAnim = self->m_pTorsoAnim;
    if (CPedTorsoAnim_t_IsMeleeAttackRequested_004021C0(torsoAnim) ||
        CPedTorsoAnim_t_IsMeleeAttacking_0042A6D0(torsoAnim) || self->inputs[INPUT_19] || self->inputs[INPUT_20]) {
        return true;
    }
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsUsingObject_004F75F0(bodyAnim) || bodyAnim->currentState == BT_USE) {
        return true;
    }
    int32_t anim = bodyAnim->animIds[bodyAnim->currentState];
    if (anim == ANIM_GRAB_4F6 && bodyAnim->currentState == BT_GRAB) {
        return true;
    }
    if (anim == ANIM_CROUCH_AFTER_DIVE && 1.0f > CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim)->blendAmount) {
        return true;
    }
    return CPedBodyAnim_t_IsState15Or54_00402E80(bodyAnim) || (self->pedFlags & PED_FLAG_80000) ||
           STICK_BACK_LIMIT > g_InputState_0076BE7C.moveY || self->target || self->controlLocked;
}

// Whether an input whose button is active must be ignored in the player's present state. Some inputs also act
// here at once, or clear others.
static bool IsInputBlocked(CPlayer* self, int32_t input, int32_t whileHeld, AttackInputs* attacks)
{
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    CPedTorsoAnim_t* torsoAnim = self->m_pTorsoAnim;
    bool blocked = false;

    switch (input) {
    case INPUT_ACTION:
        blocked = IsScopeOverlayActive_00598150() != 0;
        CPlayer_ChooseAction_005A4080(self, 0);
        return self->selectedWeaponSlot == ACTION_NONE || blocked;

    case INPUT_1:
        blocked = IsActionActive_004040A2(INPUT_2, 1) != 0;
        if (self->inputs[INPUT_ACTION] && self->selectedWeaponSlot != ACTION_WALL &&
            self->selectedWeaponSlot != ACTION_PUT_IN_USE && self->selectedWeaponSlot != ACTION_OBSTACLE) {
            blocked = true;
        }
        if (STICK_BACK_LIMIT > g_InputState_0076BE7C.moveY || self->target) {
            blocked = true;
        }
        if (IsScopeOverlayActive_00598150()) {
            blocked = true;
        }
        return blocked || (self->playerFlags & PLAYER_FREE_LOOK);

    case INPUT_2:
        blocked = self->inputs[INPUT_37] != 0;
        if ((self->pedFlags & PED_AIMING) || CPlayer_IsTargetLockActive_004278F6(self)) {
            blocked = true;
        } else {
            bodyAnim = self->m_pBodyAnim;
            if (CPedBodyAnim_t_IsInWallState_00402B00(bodyAnim) || bodyAnim->currentState == BT_CRAWL) {
                blocked = true;
            }
        }
        if (ReturnFalse_005D13C0()) {
            self->playerFlags |= PLAYER_FLAG_8000000 | PLAYER_FLAG_40;
            self->targetPitch = 0.0f;
            self->pitchSpeed = 2000.0f;
        }
        return blocked;

    case INPUT_3:
        return (self->playerFlags & PLAYER_CARRYING_BODY) != 0;

    case INPUT_4:
        return IsScopeOverlayActive_00598150() || self->target;

    case INPUT_ATTACK:
    case INPUT_ATTACK_9:
    case INPUT_ATTACK_10:
        return IsAttackBlocked(self, input, whileHeld, attacks);

    case INPUT_ATTACK_2:
        return IsSecondAttackBlocked(self, attacks);

    case INPUT_11:
        return IsInput11Blocked(self);

    case INPUT_12: {
        uint32_t flags = self->playerFlags;
        if ((flags & (PLAYER_CARRYING_BODY | PLAYER_FLAG_100)) ||
            CPedBodyAnim_t_IsCrouchedOrCrawling_004F7580(bodyAnim) || (self->pedFlags & PED_FLAG_1000000) ||
            (flags & PLAYER_FREE_LOOK) || !self->target || bodyAnim->currentState == BT_GRAB) {
            self->inputs[INPUT_ATTACK] = 0;
            self->inputs[INPUT_ATTACK_2] = 0;
            return true;
        }
        return false;
    }

    case INPUT_14:
        if ((self->playerFlags & PLAYER_CARRYING_BODY) || bodyAnim->currentState == BT_CRAWL ||
            (self->pedFlags & PED_LEADS_GRAPPLE) ||
            PlayerConfig_t_IsActionActive_0056FF20(&g_PlayerConfig_0076E608, INPUT_12, true)) {
            return true;
        }
        torsoAnim = self->m_pTorsoAnim;
        return CPedTorsoAnim_t_IsSwitchingWeapon_00597FA0(torsoAnim) ||
               CPedTorsoAnim_t_IsWeaponSwitchRequested_00597FC0(torsoAnim);

    case INPUT_15:
    case INPUT_43:
    case INPUT_44:
        if ((self->playerFlags & PLAYER_CARRYING_BODY) || (WeaponSwap_IsActive_0054C0C0() && input == INPUT_15)) {
            return true;
        }
        torsoAnim = self->m_pTorsoAnim;
        return CPedTorsoAnim_t_IsBlocking_00402100(torsoAnim) || CPedTorsoAnim_t_IsBlockRequested_00597F80(torsoAnim) ||
               (self->playerFlags & PLAYER_FREE_LOOK) || ReturnFalse_005D13C0();

    case INPUT_17:
    case INPUT_18:
        return self->controlLocked;

    case INPUT_19:
    case INPUT_20:
        if ((CPedBodyAnim_t_IsInWallState_00402B00(bodyAnim) &&
             !CPedBodyAnim_t_IsWallStateNotTransition_004019A0(bodyAnim)) ||
            self->controlLocked || bodyAnim->currentState == BT_WALL_FIRE) {
            return true;
        }
        self->inputs[INPUT_46] = 0;
        return false;

    case INPUT_21:
    case INPUT_22:
    case INPUT_30: {
        if (CPlayer_PickUpBody_0059C240(self, 1, 0)) {
            return true;
        }
        bool peeking = IsPeekFadingOut(self);
        if (IsScopeOverlayActive_00598150() ||
            (self->playerFlags & (PLAYER_CARRYING_BODY | PLAYER_FREE_LOOK | PLAYER_LOCKED_ON)) ||
            self->inputs[INPUT_2] || peeking) {
            return true;
        }
        self->inputs[INPUT_17] = 0;
        self->inputs[INPUT_18] = 0;
        self->inputs[INPUT_19] = 0;
        self->inputs[INPUT_20] = 0;
        if (ReturnFalse_005D13C0()) {
            CPlayer_SetTargetPitch_0059D690(self, FLT_MAX);
            self->playerFlags |= PLAYER_FLAG_8000000;
        }
        return false;
    }

    case INPUT_23: {
        bool leans = self->prevInputs[INPUT_21] || self->prevInputs[INPUT_22] || self->inputs[INPUT_21] ||
                     self->inputs[INPUT_22];
        blocked = IsScopeOverlayActive_00598150() || leans ||
                  (self->playerFlags & (PLAYER_CARRYING_BODY | PLAYER_FREE_LOOK | PLAYER_LOCKED_ON)) ||
                  g_LockOnToggled_0076E5EA;
        return Vec2Length_00489170((const Vec2*)&g_InputState_0076BE7C.lookX) < 0.5f || blocked;
    }

    case INPUT_SCOPE_25:
    case INPUT_SCOPE_26:
        blocked = IsScopeOverlayActive_00598150() && ReturnFalse_005D13C0();
        return !IsScopeOverlayActive_00598150() || blocked;

    case INPUT_RUN:
        if (ReturnFalse_005D13C0() && Pad_WasPressed40_00547030() && CPed_HasFirearm_004F89A0(self)) {
            int32_t bodyState = self->m_pBodyAnim->currentState;
            bool atWall = bodyState == BT_WALL_STAND1 || bodyState == BT_WALL_MOVE1 || bodyState == BT_WALL_MOVE2;
            if (CPed_IsCrawling_0042E11D(self) || atWall) {
                return true;
            }
            if (!IsButton80JustPressed_00597E60() && !AT(uint8_t, self, 0x1103)) {
                return false;
            }
            self->inputs[INPUT_ATTACK] = 1;
            AT(uint8_t, self, 0x1103) = CPed_HasFirearm_004F89A0(self) != 0;
            return true;
        }
        return !self->prevInputs[INPUT_RUN] && !CPlayer_HasEnoughStamina_00599DB0(self);

    case INPUT_31: {
        bool canStand = true;
        if ((uint8_t)CPed_IsCrouching_004F8D70(self)) {
            canStand = !CPed_IsTransitionShapeBlocked_004F91C0(self, TRANSITION_SHAPE_6);
        }
        bool stillCrouchingDown = false;
        if ((uint8_t)CPed_IsHoldingResponder_004F8AC0(self)) {
            bodyAnim = self->m_pBodyAnim;
            stillCrouchingDown = bodyAnim->currentState == BT_CROUCH_IDLE &&
                                 1.0f > CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim)->blendAmount;
        }
        return (self->playerFlags & PLAYER_CARRYING_BODY) || self->tranqHits != 0 || Sub_004F6300(self) ||
               self->m_pBodyAnim->currentState == BT_CRAWL || (self->pedFlags & PED_FLAG_80000) || !canStand ||
               stillCrouchingDown;
    }

    case INPUT_LOCK_ON:
        return Sub_004F6300(self) || (self->pedFlags & PED_FLAG_80000) || CPed_HasFirearm_004F89A0(self) ||
               (self->playerFlags & PLAYER_FREE_LOOK) || self->controlLocked;

    case INPUT_33:
        return !(self->pedFlags & PED_AIMING) ||
               (!CPed_HasFirearm_004F89A0(self) && !CPed_IsHoldingThrowable_004F8A20(self));

    case INPUT_TOGGLE_LOCK_ON:
        if (!IsActionActive_004040A2(INPUT_LOCK_ON, 1) ||
            (!CPed_HasFirearm_004F89A0(self) && !CPed_IsHoldingThrowable_004F8A20(self))) {
            return true;
        }
        if (!g_LockOnToggled_0076E5EA) {
            g_LockOnToggled_0076E5EA = 1;
            self->playerFlags = (self->playerFlags & ~PLAYER_LOCKED_ON) | PLAYER_FLAG_4000000;
        } else {
            g_LockOnToggled_0076E5EA = 0;
            self->playerFlags = (self->playerFlags & ~PLAYER_FLAG_4000000) | PLAYER_LOCKED_ON;
        }
        return false;

    case INPUT_LOCK_35:
    case INPUT_LOCK_36:
        if ((self->playerFlags & PLAYER_FLAG_4000000) || !IsActionActive_004040A2(INPUT_LOCK_ON, 1) ||
            !CPed_HasFirearm_004F89A0(self) || !self->target) {
            return true;
        }
        if (input == INPUT_LOCK_35) {
            g_Unknown_0076E5EB = 1;
            g_Unknown_0076E5EB = CPlayer_CanSeeTarget_0059D8D0(self, self->target, 1, 0.0f) != 0;
        } else {
            g_Unknown_0076E5EB = 0;
        }
        CPlayer_SetLockTarget_0059DA00(self, self->target, 0.0f);
        return false;

    case INPUT_37:
        blocked = STICK_BACK_LIMIT < g_InputState_0076BE7C.moveY || (self->pedFlags & PED_AIMING) ||
                  self->inputs[INPUT_11];
        return CPed_IsCrawling_0042E11D(self) || self->target || blocked;

    case INPUT_45:
    case INPUT_46:
        return IsInput45Blocked(self);

    case INPUT_47:
        return true;

    case INPUT_48:
        return self->inputs[INPUT_2] || self->inputs[INPUT_37];

    case INPUT_49:
    case INPUT_50:
        blocked = g_LockOnToggled_0076E5EA || !self->target;
        return IsScopeOverlayActive_00598150() || blocked;

    default:
        return false;
    }
}

// Whether the button of an input may stay down to keep it active. Mostly from the table, but the attack inputs
// need a new press while the weapon or the player is not ready.
static int32_t LastsWhileHeld(CPlayer* self, int32_t input, CWeapon* weapon)
{
    int32_t whileHeld = g_InputWhileHeld_006D02D0[input];
    switch (input) {
    case INPUT_3:
        if (CCharacter_GetCurrentInventoryItem_00421A6F(self) &&
            CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self)) == ITEM_TYPE_6E &&
            CPed_IsCrouching_00430B41(self)) {
            whileHeld = 1;
        }
        break;

    case INPUT_ATTACK:
    case INPUT_ATTACK_2:
    case INPUT_ATTACK_9:
    case INPUT_ATTACK_10: {
        if (!weapon) {
            break;
        }
        int32_t bodyState = self->m_pBodyAnim->currentState;
        if (bodyState >= BT_WALL_TRANSITION && bodyState < BT_WALL_FIRE) {
            whileHeld = 0;
        }
        if (IsCrouchingNotGrabbing_00516330(self)) {
            whileHeld = 0;
        }
        if (CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_0 || CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_1) {
            if (self->pedFlags & PED_FLAG_80000) {
                whileHeld = 0;
            }
        } else if (CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_FIREARM) {
            CPedTorsoAnim_t* torsoAnim = self->m_pTorsoAnim;
            if (CAmmoWeapon_IsOutOfAmmo_004A6310((CAmmoWeapon*)weapon) || torsoAnim->m_requestedState == TT_RELOAD1 ||
                torsoAnim->m_requestedState == TT_RELOAD2 || torsoAnim->m_state == TT_RELOAD1 ||
                torsoAnim->m_state == TT_RELOAD2) {
                whileHeld = 0;
            } else {
                CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
                if (CPedBodyAnim_t_IsInWallState_00402B00(bodyAnim) && bodyAnim->currentState != BT_WALL_FIRE) {
                    whileHeld = 0;
                }
            }
        }
        break;
    }

    case INPUT_21:
    case INPUT_22:
    case INPUT_23:
        if (self->playerFlags & PLAYER_LOCKED_ON) {
            whileHeld = 0;
        }
        break;
    }
    return whileHeld;
}

// What the pad's stick does while its 0x10 button is down: a lean to the left or right, else the view is
// released. Never runs, because ReturnFalse is always false.
static void ProcessPadLean(CPlayer* self)
{
    bool crouching = (uint8_t)CPed_IsCrouching_004F8D70(self) || self->m_pBodyAnim->requestedState == BT_CROUCH_IDLE;
    switch (self->m_pBodyAnim->currentState) {
    case BT_STAND1:
    case BT_STAND2:
    case BT_COMBAT_STANCE:
    case BT_COMBAT_STANCE_TRANSITION:
    case BT_CROUCH_IDLE:
    case BT_WALL_STAND1:
    case BT_WALL_STAND2:
    case BT_PEEK:
    case BT_WALL_PEEK:
        break;
    default:
        return;
    }
    if (crouching) {
        return;
    }
    float stickX = g_InputState_0076BE7C.moveX;
    if (stickX < 0.0f) {
        self->inputs[INPUT_21] = 1;
    } else if (stickX > 0.0f) {
        self->inputs[INPUT_22] = 1;
    } else {
        CPlayer_SetTargetPitch_0059D690(self, FLT_MAX);
        self->playerFlags |= PLAYER_FLAG_8000000;
        return;
    }
    self->moveX = 0.0f;
    self->moveY = 0.0f;
    self->inputs[INPUT_19] = 0;
    self->inputs[INPUT_20] = 0;
}

// Fills the player's 54 inputs from the buttons, leaving out what the present state forbids. For melee weapons
// the attack inputs are then replaced: 7 when the button was let go within the time of the present attack, 8 at
// the moment it was pressed. item is what the player holds.
// @fn 0x005A4670 void(ecx,s0)
extern "C" void CPlayer_ProcessButtons_005A4670(CPlayer* self, CCollectable* item)
{
    float& attackPressTime = AT(float, self, 0x12F0);
    uint8_t& attackWasDown = AT(uint8_t, self, 0x12F4);

    g_0076E5E8 = g_0076E5DB;
    g_0076E5DB = 0;
    if (self->qteActive && self->qteTimeLeft <= 0.0f) {
        for (int32_t i = 0; i < NUM_INPUTS; i++) {
            self->prevInputs[i] = self->inputs[i];
            self->inputs[i] = 0;
        }
        return;
    }

    AttackInputs attacks = {nullptr, false, false, false};
    if (item && (item->classFlags & CLASS_WEAPON) == CLASS_WEAPON) {
        attacks.weapon = AT(CWeapon*, item, 0x204);
    }

    bool attackPressed = false;
    bool attackReleased = false;
    if (attacks.weapon && (CWeapon_GetClass_00603490(attacks.weapon) == WEAPON_CLASS_0 ||
                           CWeapon_GetClass_00603490(attacks.weapon) == WEAPON_CLASS_1)) {
        bool attackDown = IsActionActive_004040A2(INPUT_ATTACK, 1) || IsActionActive_004040A2(INPUT_ATTACK_9, 1);
        if (self->executionState != 4 && self->executionState != 3 && self->executionState != 5) {
            attacks.timed = true;
            float now = GetGameTimeSeconds_00414DA0();
            if (attackDown && !attackWasDown) {
                attackPressed = true;
                attackPressTime = now;
            }
            if (attackWasDown) {
                float attackTime = CPedTorsoAnim_t_GetCurrentAttackEndTime_00491310(self->m_pTorsoAnim);
                if (attackDown) {
                    if ((double)now >= (double)attackPressTime + attackTime) {
                        attackPressTime = 0.0f;
                    }
                } else if (0.0f < attackPressTime && (double)now < (double)attackPressTime + attackTime) {
                    attackPressTime = 0.0f;
                    attackReleased = true;
                }
            }
        }
        attackWasDown = attackDown;
    }

    for (int32_t i = 0; i < NUM_INPUTS; i++) {
        self->prevInputs[i] = self->inputs[i];
        self->inputs[i] = 0;
        int32_t whileHeld = LastsWhileHeld(self, i, attacks.weapon);
        if (!IsActionActive_004040A2(i, whileHeld)) {
            continue;
        }
        self->inputs[i] = 1;
        if (i == INPUT_ATTACK_10 || i == INPUT_ATTACK_9) {
            self->inputs[INPUT_ATTACK] = 1;
        }
        if (!IsInputBlocked(self, i, whileHeld, &attacks)) {
            continue;
        }

        self->inputs[i] = 0;
        if (i >= INPUT_ATTACK && i <= INPUT_ATTACK_10) {
            attackPressTime = 0.0f;
            attacks.timed = false;
        }
        if ((i == INPUT_ATTACK_10 && !self->inputs[INPUT_ATTACK_9]) ||
            (i == INPUT_ATTACK_9 && !self->inputs[INPUT_ATTACK_10])) {
            self->inputs[INPUT_ATTACK] = 0;
        }
    }

    if (attacks.timed) {
        if (!CPed_IsHoldingMeleeWeapon_004FDFC0(self) ||
            (!CPedTorsoAnim_t_IsInAttackChainWindow_00491370(self->m_pTorsoAnim) && attackPressed)) {
            attackPressTime = 0.0f;
            attackPressed = false;
            attackReleased = false;
        }
        int32_t torsoState = self->m_pTorsoAnim->m_state;
        if ((torsoState == TT_BLOCK || torsoState == TT_BLOCK_LEFT || torsoState == TT_BLOCK_RIGHT) &&
            CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(self->m_pTorsoAnim)) {
            attackPressed = false;
            attackReleased = false;
        }
        if (attackReleased || attackPressed) {
            self->playerFlags &= ~PLAYER_IGNORE_HELD_ATTACK;
        }
        self->inputs[INPUT_ATTACK] = attackReleased;
        self->inputs[INPUT_ATTACK_2] = attackPressed;
    }

    // Opposite directions cancel each other.
    if (self->inputs[INPUT_19] == 1 && self->inputs[INPUT_20] == 1) {
        self->inputs[INPUT_19] = 0;
        self->inputs[INPUT_20] = 0;
    }
    if (!attacks.attackSeen && !attacks.attack2Seen) {
        self->playerFlags &= ~PLAYER_IGNORE_HELD_ATTACK;
    }

    if (ReturnFalse_005D13C0()) {
        const InputState_t& pad = g_InputState_0076BE7C;
        if (!g_InputEnabled_006B17C4 || (pad.heldButtons & BUTTON_80) || !(pad.buttons & BUTTON_80)) {
            AT(uint8_t, self, 0x1103) = 0;
        }
        if (g_InputEnabled_006B17C4 && !(pad.heldButtons & BUTTON_10) && (pad.buttons & BUTTON_10)) {
            ProcessPadLean(self);
        }
    }

    if (IsScopeOverlayActive_00598150()) {
        float stickY = g_InputState_0076BE7C.moveY;
        if (stickY > 0.75f) {
            self->inputs[INPUT_SCOPE_25] = 1;
        } else if (stickY < -0.75f) {
            self->inputs[INPUT_SCOPE_26] = 1;
        }
    }
}
