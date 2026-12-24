// CPed: the marker drawn over a targeted ped, and the choice of the torso's state (how the item in
// hand is held) from what the ped is doing.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"

enum {
    CLASS_PLAYER = 0x20F,  // CEntity::classFlags
    CLASS_RESPONDER = 0x7001,

    PLAYER_FREE_LOOK = 0x40000,  // CPlayer::playerFlags

    PED_FLAG_AIM = 0x4,  // CPed::pedFlags
    PED_FLAG_AIM_ZOOMED = 0x200,
    PED_FLAG_WALL_END_LEFT = 0x10000,
    PED_FLAG_WALL_END_RIGHT = 0x20000,
    PED_FLAG_BLOCK = 0x100000,
    PED_FLAG_AIM_OBSTRUCTED = 0x1000000,
    PED_FLAG_WALL_LEFT = 0x10000000,
    PED_FLAG_WALL_RIGHT = 0x20000000,

    PED_FLAG2_BLOCK_GRAPPLE = 0x2,  // CPed::flags308 (?)

    COLLECTABLE_TYPE_10 = 0x10,
    COLLECTABLE_CHAINSAW = 0x6E,

    WEAPON_CLASS_THROWN = 2,

    PED_STATE_SNEAK = 3,  // (?)
    PED_STATE_CROUCH = 6,
    PED_STATE_DIVE = 8,          // (?)
    PED_STATE_WALL_CROUCH = 14,  // (?)
    PED_STATE_CARRY = 19,        // carriedEntity is valid here

    MOVE_NONE = 0,  // CPed::moveMode
    MOVE_WALK = 1,
    MOVE_RUN = 2,
    MOVE_SPRINT = 3,
    MOVE_6 = 6,  // held like MOVE_NONE; turning on the spot (?)

    EXECUTION_NONE = 0,  // CPed::executionState
    EXECUTION_USE_PADLOCK = 1,
    EXECUTION_APPROACH = 3,
    EXECUTION_ENVIRONMENT = 4,
    EXECUTION_JUMP = 5,

    BT_TURN_BIG = 4,
    BT_WALL_TRANSITION = 0x31,
    BT_WALL_FIRE = 0x37,
    BT_CRAWL = 0x45,
    BAT_ANIM_7B4 = 0x7B4,

    MELEE_BEATER1 = 1,
    GUN_FIRST_TWOHANDED = 8,  // gun types 0-7 are one-handed
    GUN_CHAINSAW = 13,
};

// Torso states, and animations named after the table at 00690DE0 (_C: crouching).
enum {
    TT_DEFAULT = 0,
    TT_AIM1 = 1,
    TT_AIM2 = 2,
    TT_HOLD1 = 12,
    TT_HOLD2 = 13,
    TT_24 = 24,

    TAT_AIM_ZOOM_MOVE_NAILGUN = 0x22,   // first of one per gun type
    TAT_AIM_ZOOM_MOVE_NAILGUN_C = 0x2F,  // all one-handed guns share it
    TAT_AIM_ZOOM_MOVE_SAWNOFF_C = 0x30,  // first of one per two-handed gun type
    TAT_AIM_THROW_C = 0x35,
    TAT_AIM_THROW = 0x36,
    TAT_HOLD_CHAINSAW_SAFEZONE = 0xBB,
    TAT_HOLD_TWOHANDED_SAFEZONE = 0xC0,
    TAT_HOLD_TWOHANDED_SAFEZONE_TIRED = 0xC1,
    TAT_HOLD_WALK_FISTS = 0xC2,  // the _FISTS ones: first of one per melee weapon type
    TAT_HOLD_WALK_CHAINSAW = 0xC7,
    TAT_HOLD_WALK_ONEHANDED = 0xC8,
    TAT_HOLD_WALK_TWOHANDED = 0xC9,
    TAT_HOLD_RUN_FISTS = 0xCA,
    TAT_HOLD_RUN_CHAINSAW = 0xCF,
    TAT_HOLD_RUN_ONEHANDED = 0xD0,
    TAT_HOLD_RUN_TWOHANDED = 0xD1,
    TAT_HOLD_SPRINT_FISTS = 0xD2,
    TAT_HOLD_SPRINT_CHAINSAW = 0xD7,
    TAT_HOLD_SPRINT_ONEHANDED = 0xD8,
    TAT_HOLD_SPRINT_TWOHANDED = 0xD9,
    TAT_HOLD_SNEAK_FISTS = 0xDA,
    TAT_HOLD_SNEAK_ONEHANDED = 0xE0,
    TAT_HOLD_SNEAK_TWOHANDED = 0xE1,
    TAT_HOLD_SNEAK_TWOHANDED_C = 0xE2,
    TAT_HOLD_SNEAK_TWOHANDED_TIRED = 0xE3,
    TAT_HOLD_SNEAK_WALK_FISTS = 0xE4,
    TAT_HOLD_SNEAK_WALK_ONEHANDED = 0xEA,
    TAT_HOLD_SNEAK_WALK_TWOHANDED = 0xEB,
    TAT_HOLD_SNEAK_WALK_TWOHANDED_C = 0xEC,
    TAT_HOLD_SNEAK_WALK_ONEHANDED_C = 0xED,
    TAT_HOLD_EXECUTE = 0x117,
    TAT_HOLD_EXECUTE_WALK = 0x118,
    TAT_HOLD_EXECUTE_C = 0x119,
    TAT_HOLD_EXECUTE_WALK_C = 0x11A,
    TAT_HOLD_EXECUTE_RUN_C = 0x11B,
    TAT_HOLD_ENV_EXECUTE_C = 0x11C,
    TAT_HOLD_EXECUTE_RUN = 0x11D,
    TAT_HOLD_ENV_EXECUTE = 0x11E,
    TAT_HOLD_JUMP_EXECUTE = 0x11F,
    TAT_HOLD_USE_PADLOCK = 0x126,
    TAT_HOLD_FIRSTPERSON_ONEHANDED = 0x131,
    TAT_HOLD_FIRSTPERSON_TWOHANDED = 0x132,
    TAT_HOLD_FIRSTPERSON_MELEE = 0x133,
    TAT_INDICATE_DOUSE_PETROL = 0x134,
    TAT_BLOCK_GRAPPLE = 0x195,
    TAT_NONE = 0x1C0,
};

extern "C" {
extern CPlayer* g_Player_00789490;
extern Camera_t* g_Camera_00789488;
extern uint32_t g_FrameDeltaMs_006ECE5C;
extern float g_ImDepth2D_0079D0EC;
extern void* g_MarkerTexture_0075BF30;
extern void* g_MarkerExecuteTexture_0075BF34;

// The target marker (one object at 007586A8, set up by 004F79F0; those values in brackets).
// Times are in frames of 1/30 s.
extern float g_MarkerFadeTurns_007586A8;       // [1] turns made while fading
extern float g_MarkerWidth_007586AC;           // [0.13] fraction of the screen
extern float g_MarkerHeight_007586B0;          // [0.13]
extern float g_MarkerBrightness_007586B4;      // [0.8]
extern float g_MarkerOpacity_007586B8;         // [0.4]
extern Vec4 g_MarkerHeadOffset_007586BC;       // [0, 0.1, 0]
extern float g_MarkerPulseClock_007586CC;      // picks the pulse's direction
extern float g_MarkerPulseTime_007586D0;       // [20]
extern float g_MarkerPulseRadius_007586D4;     // [0.5]
extern float g_MarkerPulseOffset_007586D8;     // what the pulse adds to the radius now
extern float g_MarkerPulse_007586DC;           // 0 to the pulse time
extern float g_MarkerMinScale_007586E0;        // [0.3]
extern float g_MarkerMaxDistance_007586E4;     // [10] smallest from here on
extern float g_MarkerSize_007586E8;            // [1]
extern float g_MarkerSpin_007586EC;            // degrees
extern float g_MarkerSpinSpeed_007586F0;       // [1] degrees per frame
extern float g_MarkerNearDistance_007586F4;    // [10] beyond it the ring keeps its size on screen
extern float g_MarkerHighlight_007586F8;       // 0 to the highlight time
extern float g_MarkerHighlightTime_007586FC;   // [30]
extern float g_MarkerCount_00758718;           // [3] sprites in the ring
extern float g_MarkerRadius_0075871C;          // [0.25] once faded in
extern float g_MarkerFadeRadius_00758720;      // [1.25] added to it at the start of the fade
extern uint8_t g_Marker_00758724;              // shows the execution level instead of the health
extern uint8_t g_Marker_00758725;              // highlighted, at the player's aim point
extern int32_t g_Marker_00758744;

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0060BF50 void(s0,s1)
void MatrixCopy_0060BF50(const Matrix* from, Matrix* to);
// @abi 0x0060BDF0 eax()
Matrix* GetViewProjectionMatrix_0060BDF0();
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060B610 void(s0)
void Begin2D_0060B610(int32_t action);
// @abi 0x0060CEA0 void()
void Begin2DMode_0060CEA0();
// @abi 0x0060CEB0 eax()
word_t End2DMode_0060CEB0();
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool keepReference, bool centreVertically);
// @abi 0x00608960 void(s0)
void CIm_t_SetRotation_00608960(float degrees);
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                               void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);

// @abi 0x005A5E50 eax(ecx,s0)
int32_t CPlayer_GetAimPosition_005A5E50(CPlayer* self, Vec4* position);
// @abi 0x005A2660 void(ecx,s0,s1,s2)
void CPlayer_GetAimPoint_005A2660(CPlayer* self, CPed* target, Vec4* point, int32_t lockedWithFirearm);
// @abi 0x00599840 eax(ecx)
int32_t CPlayer_GetExecutionLevel_00599840(CPlayer* self);
// @abi 0x00599DB0 eax(ecx)
int32_t CPlayer_HasEnoughStamina_00599DB0(CPlayer* self);

// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x00411EE7 eax(ecx)
int32_t CCharacter_IsInShadow_00411EE7(CPed* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00603490 eax(ecx)
int32_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004F8A00 eax(ecx)
int32_t CPed_IsHoldingTwoHandedGun_004F8A00(CPed* self);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x004F8AA0 eax(ecx)
int32_t CPed_IsHoldingItemType6_004F8AA0(CPed* self);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004FDFC0 eax(ecx)
int32_t CPed_IsHoldingMeleeWeapon_004FDFC0(CPed* self);
// @abi 0x004E8A10 eax(ecx)
void* GetPedHeldObject_004E8A10(CPed* ped);
// @abi 0x005129C0 st0(s0)
float GetDamageAnimFrame_005129C0(int32_t animId);
// @abi 0x00512B80 st0(s0)
float GetAttackHitTime_00512B80(int32_t animId);

// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x00402B00 eax(ecx)
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x00420370 eax(ecx)
int32_t CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(CPedBodyAnim_t* self);
// @abi 0x004F7560 eax(ecx)
int32_t CPedBodyAnim_t_IsWallMoving_004F7560(CPedBodyAnim_t* self);
// @abi 0x007CD380 eax(ecx)
int32_t CPedBodyAnim_t_IsWallCrouchAnim_007CD380(CPedBodyAnim_t* self);

// @abi 0x00490600 eax(ecx)
CWeapon* CPedTorsoAnim_t_GetCurrentWeapon_00490600(CPedTorsoAnim_t* self);
// @abi 0x00431940 eax(ecx)
int32_t CPedTorsoAnim_t_GetGunType_00431940(CPedTorsoAnim_t* self);
// @abi 0x007CE700 eax(ecx)
int32_t CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(CPedTorsoAnim_t* self);
// @abi 0x0042A6D0 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttacking_0042A6D0(CPedTorsoAnim_t* self);
// @abi 0x00402100 eax(ecx)
int32_t CPedTorsoAnim_t_IsBlocking_00402100(CPedTorsoAnim_t* self);
// @abi 0x004919C0 eax(ecx,s0,s1,s2)
int32_t CPedTorsoAnim_t_RequestState_004919C0(CPedTorsoAnim_t* self, int32_t state, int32_t anim, int32_t skipBlend);
// @abi 0x0041F300 eax(ecx,s0)
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x00491AD0 eax(ecx)
int32_t CPedTorsoAnim_t_StartAim_00491AD0(CPedTorsoAnim_t* self);
// @abi 0x00491B70 eax(ecx)
int32_t CPedTorsoAnim_t_StartAimAlternate_00491B70(CPedTorsoAnim_t* self);
// @abi 0x004935A0 eax(ecx)
int32_t CPedTorsoAnim_t_StartBlock_004935A0(CPedTorsoAnim_t* self);
// @abi 0x00491F50 eax(ecx)
int32_t CPedTorsoAnim_t_StartHold_00491F50(CPedTorsoAnim_t* self);
// @abi 0x004922B0 eax(ecx)
int32_t CPedTorsoAnim_t_StartHoldSneakRun_004922B0(CPedTorsoAnim_t* self);
// @abi 0x004927A0 eax(ecx)
int32_t CPedTorsoAnim_t_StartHoldObstruct_004927A0(CPedTorsoAnim_t* self);
// @abi 0x007CF0F0 al(ecx)
bool CPedTorsoAnim_t_StartHoldSneakTwoHanded_007CF0F0(CPedTorsoAnim_t* self);
// @abi 0x007CEC70 eax(ecx,s0,s1)
int32_t CPedTorsoAnim_t_StartHoldWallSquash_007CEC70(CPedTorsoAnim_t* self, int32_t crouching, int32_t second);
// @abi 0x007CED40 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartHoldWallSquashLeft_007CED40(CPedTorsoAnim_t* self, int32_t crouching);
// @abi 0x007CEDE0 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartHoldWallSquashRight_007CEDE0(CPedTorsoAnim_t* self, int32_t crouching);
// @abi 0x007CEE70 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartHoldWallSquashMoveLeft_007CEE70(CPedTorsoAnim_t* self, int32_t crouching);
// @abi 0x0048FE50 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartHoldWallSquashMoveRight_0048FE50(CPedTorsoAnim_t* self, int32_t crouching);
// @abi 0x007CEF00 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartHoldWallSquashEndLeft_007CEF00(CPedTorsoAnim_t* self, int32_t crouching);
// @abi 0x007CF000 eax(ecx,s0)
int32_t CPedTorsoAnim_t_StartHoldWallSquashEndRight_007CF000(CPedTorsoAnim_t* self, int32_t crouching);
}

// ---------------------------------------------------------------------------------------------
// Target marker

// Cuts off the fraction and keeps the low byte.
static inline uint8_t ToByte(double value)
{
    return (uint8_t)(int32_t)value;
}

static inline Frame_t* UpdatedCameraFrame(Camera_t* camera)
{
    Frame_t* frame = (Frame_t*)camera->frame;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return frame;
}

// The ped's health from 0 to 1, against the ped's own maximum if it has one, else its type's.
static inline float HealthFraction(CPed* ped)
{
    float health = ped->health;
    if (health < 0.0f) {
        health = 0.0f;
    }
    int16_t ownMaximum = AT(int16_t, ped, 0x6A6);
    double maximum = ownMaximum > 0 ? (double)ownMaximum : (double)(uint32_t)((CTypeData*)ped->typeData)->hitPoints;
    float fraction = (float)(health / maximum);
    if (fraction > 1.0f) {
        return 1.0f;
    }
    return fraction < 0.0f ? 0.0f : fraction;
}

// Draws a ring of sprites around the ped's head or the point aimed at. The ring closes in and turns
// as `fraction` goes from 0 to 1. Its colour runs from green to red with the ped's health; as an
// execution marker it pulses in white, yellow or red for the execution level.
// @fn 0x00435591 void(ecx,s0)
extern "C" void CPed_DrawTargetMarker_00435591(CPed* self, float fraction)
{
    Vec4 target = {0.0f, 0.0f, 0.0f, 0.0f};

    // Never used for anything; not freed either when the ped has no head.
    Matrix* unused = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (unused != nullptr) {
        *unused = Matrix{};
        unused->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(unused);
    Matrix_SetIdentity_0057E390(unused);

    uint32_t deltaMs = g_FrameDeltaMs_006ECE5C;
    if (deltaMs == 0) {
        deltaMs = 1;
    }
    float frames = (float)((float)deltaMs / (double)33.333f);

    if (g_Marker_00758725) {
        Vec4 aim = {0.0f, 0.0f, 0.0f, 0.0f};
        if (CPlayer_GetAimPosition_005A5E50(g_Player_00789490, &aim)) {
            target = aim;
        }
    } else {
        CPedHead* head = self->head;
        if (head == nullptr || head->clump == nullptr) {
            return;
        }
        Frame_t* frame = ((Clump_t*)head->clump)->rootFrame;
        target = *(Vec4*)frame->local.m[3];
        Vec3_Add_0060D800(&target, &target, &g_MarkerHeadOffset_007586BC);
    }

    if (CPed_HasFirearm_004F89A0(g_Player_00789490) && g_Marker_00758744 == 0) {
        if (g_Marker_00758725) {
            CPlayer_GetAimPosition_005A5E50(g_Player_00789490, &target);
        } else {
            CPlayer_GetAimPoint_005A2660(g_Player_00789490, self, &target, 1);
        }
    }

    float radius = (float)(((double)g_MarkerRadius_0075871C + g_MarkerFadeRadius_00758720)
                           - (double)g_MarkerFadeRadius_00758720 * fraction);
    float angle = (float)((double)fraction * 360.0 * g_MarkerFadeTurns_007586A8 + 0.0 + g_MarkerSpin_007586EC);
    float angleStep = (float)(360.0 / g_MarkerCount_00758718);
    if (g_Marker_00758724) {
        angle = 180.0f;
        angleStep = 90.0f;
    }

    g_MarkerSpin_007586EC = (float)((double)g_MarkerSpinSpeed_007586F0 * frames + g_MarkerSpin_007586EC);
    if (g_MarkerSpin_007586EC > 360.0f) {
        g_MarkerSpin_007586EC = (float)(g_MarkerSpin_007586EC - 360.0);
    }

    // The sprites shrink with the distance.
    Camera_t* camera = g_Camera_00789488;
    Vec4 toCamera = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toCamera, (Vec4*)((Frame_t*)camera->frame)->local.m[3], &target);
    float distance = Vec3_Length_0060DA40(&toCamera);
    float scale = (float)((double)distance / g_MarkerMaxDistance_007586E4);
    if (scale > 1.0f) {
        scale = 1.0f;
    }
    scale = (float)(1.0 - scale);
    if (g_MarkerNearDistance_007586F4 < distance) {
        radius = (float)((double)distance / g_MarkerNearDistance_007586F4 * radius);
    }

    Begin2D_0060B610(0);

    if (g_Marker_00758724 && fraction == 1.0f) {
        g_MarkerPulseClock_007586CC = (float)((double)g_MarkerPulseClock_007586CC + frames);
        float pulses = (float)((double)g_MarkerPulseClock_007586CC / g_MarkerPulseTime_007586D0);
        if (((int32_t)pulses & 1) == 0) {
            g_MarkerPulse_007586DC = (float)((double)g_MarkerPulse_007586DC + frames);
            if (g_MarkerPulse_007586DC > g_MarkerPulseTime_007586D0) {
                g_MarkerPulse_007586DC = g_MarkerPulseTime_007586D0;
            }
        } else {
            g_MarkerPulse_007586DC = (float)((double)g_MarkerPulse_007586DC - frames);
            if (g_MarkerPulse_007586DC < 0.0f) {
                g_MarkerPulse_007586DC = 0.0f;
            }
        }
    } else {
        g_MarkerPulseClock_007586CC = 0.0f;
        g_MarkerPulse_007586DC = (float)((double)g_MarkerPulse_007586DC - frames);
        if (g_MarkerPulse_007586DC < 0.0f) {
            g_MarkerPulse_007586DC = 0.0f;
        }
    }

    bool environment = g_Player_00789490->executionState == EXECUTION_ENVIRONMENT;
    if (!environment) {
        scale = (float)((double)g_MarkerPulse_007586DC / g_MarkerPulseTime_007586D0 + scale);
    }

    Matrix viewProjection = {};
    viewProjection.m[3][3] = 1.0f;
    MatrixCopy_0060BF50(GetViewProjectionMatrix_0060BDF0(), &viewProjection);

    // The original leaves these unset for an execution level above 2, which there never is.
    uint8_t red = 0;
    uint8_t green = 0;
    uint8_t blue = 0;

    for (int32_t i = 0; i < g_MarkerCount_00758718; i++) {
        angle = (float)((double)angleStep + angle);
        if (environment) {
            g_MarkerPulseOffset_007586D8 = (float)(g_MarkerPulseRadius_007586D4 * 0.25);
        } else {
            g_MarkerPulseOffset_007586D8 =
                (float)((double)g_MarkerPulseRadius_007586D4 * g_MarkerPulse_007586DC / g_MarkerPulseTime_007586D0);
        }
        float spriteRadius = (float)((double)g_MarkerPulseOffset_007586D8 + radius);
        float health = HealthFraction(self);
        spriteRadius = (float)((double)g_MarkerHighlight_007586F8 / g_MarkerHighlightTime_007586FC + spriteRadius);

        // Place the sprite on a circle that faces the camera.
        float radians = (float)(angle * 3.1415927410125732 / 180.0);
        float cosine = (float)cos((double)radians);
        Frame_t* frame = UpdatedCameraFrame(camera);
        Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&up, (Vec4*)frame->world.m[1], spriteRadius);
        Vec4 upPart = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&upPart, &up, cosine);

        float sine = (float)sin((double)radians);
        frame = UpdatedCameraFrame(camera);
        Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&right, (Vec4*)frame->world.m[0], spriteRadius);
        Vec4 rightPart = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&rightPart, &right, -sine);

        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&position, &rightPart, &upPart);
        position.w = 1.0f;
        Vec3_Add_0060D800(&position, &position, &target);

        Vec4 screen = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_TransformBy_00580410(&screen, &position, &viewProjection);
        float inverseW = screen.w == 0.0f ? 0.0f : (float)(1.0 / screen.w);
        Vec3_Scale_0060D860(&screen, &screen, inverseW);
        if (!(screen.z > 0.0f)) {
            continue;
        }

        screen.x = (float)(screen.x * 0.5 + 0.5);
        screen.y = (float)(0.5 - screen.y * 0.5);
        float depth = screen.z;
        bool visible = true;
        void* texture;

        if (g_Marker_00758724) {
            texture = g_MarkerExecuteTexture_0075BF34;
            int32_t level = CPlayer_GetExecutionLevel_00599840(g_Player_00789490);
            float darkness;
            if (environment) {
                // blinks, six frames on and six off
                darkness = 0.0f;
                if ((int32_t)g_MarkerPulseClock_007586CC % 12 >= 6) {
                    darkness = 1.0f;
                    visible = false;
                }
            } else {
                darkness = (float)((double)g_MarkerPulse_007586DC / g_MarkerPulseTime_007586D0);
            }
            uint8_t light = ToByte(255.0 - darkness * 255.0);
            if (level == 0) {
                red = light;
                green = light;
                blue = light;
            } else if (level == 1) {
                red = light;
                green = light;
                blue = 0;
            } else if (level == 2) {
                red = light;
                green = 0;
                blue = 0;
            }
        } else {
            texture = g_MarkerTexture_0075BF30;
            red = ToByte(255.0 - health * 255.0);
            green = ToByte(health * 255.0);
            blue = 0;
        }

        uint8_t alpha = ToByte(255.0 * fraction * g_MarkerOpacity_007586B8);
        red = ToByte((double)g_MarkerBrightness_007586B4 * red);
        green = ToByte((double)g_MarkerBrightness_007586B4 * green);
        blue = ToByte((double)g_MarkerBrightness_007586B4 * blue);

        // Highlighting moves the colour towards grey. As in the original, this is counted once per
        // sprite, not once per frame.
        if (g_Marker_00758725) {
            g_MarkerHighlight_007586F8 = (float)((double)g_MarkerHighlight_007586F8 + frames);
            if (g_MarkerHighlight_007586F8 > g_MarkerHighlightTime_007586FC) {
                g_MarkerHighlight_007586F8 = g_MarkerHighlightTime_007586FC;
            }
        } else {
            g_MarkerHighlight_007586F8 = (float)((double)g_MarkerHighlight_007586F8 - frames);
            if (g_MarkerHighlight_007586F8 < 0.0f) {
                g_MarkerHighlight_007586F8 = 0.0f;
            }
        }
        float highlight = (float)((double)g_MarkerHighlight_007586F8 / g_MarkerHighlightTime_007586FC);
        alpha = ToByte(alpha - alpha * (double)0.3f * highlight);
        double keep = 1.0 - highlight;
        double grey = highlight * 128.0;
        red = ToByte(red * keep + grey);
        green = ToByte(green * keep + grey);
        blue = ToByte(blue * keep + grey);

        float offsetX = 0.0f;
        float offsetY = 0.0f;
        float width = g_MarkerWidth_007586AC;
        float height = g_MarkerHeight_007586B0;
        if (g_MarkerMinScale_007586E0 > scale) {
            scale = g_MarkerMinScale_007586E0;
        }
        double size = (double)g_MarkerSize_007586E8 * scale * 0.5;
        width = (float)(width * size);
        height = (float)(size * height);
        AdjustRectForAspect_0053F5F0(&offsetX, &offsetY, &width, &height, false, false);

        if (visible) {
            float rotation = (float)(angle + 180.0);
            CIm_t_SetRotation_00608960(rotation);
            CIm_t_SetRotation_00608960(rotation);
            g_ImDepth2D_0079D0EC = depth;
            Begin2DMode_0060CEA0();
            CIm_t_DrawSprite_0042041B((float)(screen.x - width * 0.5), (float)(screen.y - height * 0.5), width, height, red, green, blue, alpha,
                                      texture, false, 0, 0);
            End2DMode_0060CEB0();
            g_ImDepth2D_0079D0EC = 0.0f;
        }
    }

    Begin2D_0060B610(1);
    if (unused != nullptr) {
        Mem_Free_00580EF0(unused);
    }
}

// ---------------------------------------------------------------------------------------------
// Torso state

static inline bool HasAnim(CPedTorsoAnim_t* torso, int32_t anim)
{
    return ((int32_t*)torso->animTable)[anim] != 0;
}

static inline void RequestHold(CPedTorsoAnim_t* torso, int32_t anim)
{
    CPedTorsoAnim_t_RequestState_004919C0(torso, TT_HOLD1, anim, 0);
}

// The same if the ped's group has the animation, else back to TT_DEFAULT.
static inline void RequestHoldOrDefault(CPedTorsoAnim_t* torso, int32_t anim)
{
    if (anim != TAT_NONE && HasAnim(torso, anim)) {
        RequestHold(torso, anim);
    } else {
        CPedTorsoAnim_t_RequestDefault_0041F300(torso, 0);
    }
}

// The melee weapon type for the animations below, -1 for none. Asks about the player's item of
// type 6, whoever this ped is.
static inline int32_t GetHoldMeleeType(CPedTorsoAnim_t* torso)
{
    int32_t meleeType = CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(torso);
    if (CPed_IsHoldingItemType6_004F8AA0(g_Player_00789490)) {
        meleeType = MELEE_BEATER1;
    }
    return meleeType;
}

// One of three animations for a gun, TAT_NONE without one.
static inline int32_t PickGunAnim(CPedTorsoAnim_t* torso, int32_t chainsaw, int32_t oneHanded, int32_t twoHanded)
{
    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(torso);
    if (gunType == GUN_CHAINSAW) {
        return chainsaw;
    }
    if (gunType >= GUN_FIRST_TWOHANDED) {
        return twoHanded;
    }
    return gunType >= 0 ? oneHanded : TAT_NONE;
}

static void StartHoldFirstPerson(CPedTorsoAnim_t* torso)
{
    int32_t anim = TAT_NONE;
    if (CPed_IsHoldingMeleeWeapon_004FDFC0(torso->ped) || CPed_IsHoldingThrowable_004F8A20(torso->ped)) {
        anim = TAT_HOLD_FIRSTPERSON_MELEE;
    } else if (CPed_IsHoldingTwoHandedGun_004F8A00(torso->ped)) {
        anim = TAT_HOLD_FIRSTPERSON_TWOHANDED;
    } else if (CPed_HasFirearm_004F89A0(torso->ped)) {
        anim = TAT_HOLD_FIRSTPERSON_ONEHANDED;
    }

    if (torso->stateAnim[torso->m_state] == anim) {
        return;
    }
    if (anim != TAT_NONE && HasAnim(torso, anim)) {
        CPedTorsoAnim_t_RequestState_004919C0(torso, TT_HOLD1, anim, 1);
    } else {
        CPedTorsoAnim_t_RequestDefault_0041F300(torso, 0);
    }
}

// Zoomed aiming while on the move.
static void StartAimZoomMove(CPedTorsoAnim_t* torso)
{
    CWeapon* weapon = CPedTorsoAnim_t_GetCurrentWeapon_00490600(torso);
    if (torso->ped->m_pBodyAnim->currentState == BT_TURN_BIG) {
        return;
    }
    if (CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_THROWN) {
        // looks at the player's body, whoever this ped is
        CPedBodyAnim_t* playerBody = g_Player_00789490->m_pBodyAnim;
        int32_t playerState = playerBody->currentState;
        if ((playerState < BT_WALL_TRANSITION || playerState > BT_WALL_FIRE)
            && !(uint8_t)CPedBodyAnim_t_IsWallCrouchAnim_007CD380(playerBody)) {
            int32_t anim = (uint8_t)CPed_IsCrouching_004F8D70(torso->ped) ? TAT_AIM_THROW_C : TAT_AIM_THROW;
            CPedTorsoAnim_t_RequestState_004919C0(torso, TT_AIM1, anim, 0);
            return;
        }
    }

    int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(torso);
    if (gunType == -1) {
        return;
    }
    int32_t anim = TAT_AIM_ZOOM_MOVE_NAILGUN + gunType;
    if ((uint8_t)CPed_IsCrouching_004F8D70(torso->ped)) {
        anim = gunType >= GUN_FIRST_TWOHANDED ? TAT_AIM_ZOOM_MOVE_SAWNOFF_C + (gunType - GUN_FIRST_TWOHANDED) : TAT_AIM_ZOOM_MOVE_NAILGUN_C;
    }
    if (HasAnim(torso, anim)) {
        CPedTorsoAnim_t_RequestState_004919C0(torso, TT_AIM1, anim, 0);
    } else {
        CPedTorsoAnim_t_StartAimAlternate_00491B70(torso);
    }
}

static void StartHoldWalk(CPedTorsoAnim_t* torso)
{
    int32_t meleeType = GetHoldMeleeType(torso);
    RequestHoldOrDefault(torso, meleeType != -1 ? TAT_HOLD_WALK_FISTS + meleeType
                                                : PickGunAnim(torso, TAT_HOLD_WALK_CHAINSAW, TAT_HOLD_WALK_ONEHANDED, TAT_HOLD_WALK_TWOHANDED));
}

static void StartHoldRun(CPedTorsoAnim_t* torso)
{
    int32_t meleeType = GetHoldMeleeType(torso);
    RequestHoldOrDefault(torso, meleeType != -1 ? TAT_HOLD_RUN_FISTS + meleeType
                                                : PickGunAnim(torso, TAT_HOLD_RUN_CHAINSAW, TAT_HOLD_RUN_ONEHANDED, TAT_HOLD_RUN_TWOHANDED));
}

static void StartHoldSprint(CPedTorsoAnim_t* torso)
{
    int32_t meleeType = CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(torso);  // no test for the item of type 6 here
    RequestHoldOrDefault(torso, meleeType != -1
                                    ? TAT_HOLD_SPRINT_FISTS + meleeType
                                    : PickGunAnim(torso, TAT_HOLD_SPRINT_CHAINSAW, TAT_HOLD_SPRINT_ONEHANDED, TAT_HOLD_SPRINT_TWOHANDED));
}

static void StartHoldSneak(CPedTorsoAnim_t* torso)
{
    int32_t anim = TAT_NONE;
    int32_t meleeType = GetHoldMeleeType(torso);
    if (meleeType != -1) {
        anim = TAT_HOLD_SNEAK_FISTS + meleeType;
    } else {
        int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(torso);
        if (gunType >= GUN_FIRST_TWOHANDED) {
            anim = (uint8_t)CPed_IsCrouching_004F8D70(torso->ped) ? TAT_HOLD_SNEAK_TWOHANDED_C : TAT_HOLD_SNEAK_TWOHANDED;
        } else if (gunType >= 0) {
            anim = TAT_HOLD_SNEAK_ONEHANDED;
        }
    }
    RequestHoldOrDefault(torso, anim);
}

static void StartHoldSneakWalk(CPedTorsoAnim_t* torso)
{
    int32_t anim = TAT_NONE;
    int32_t meleeType = GetHoldMeleeType(torso);
    if (meleeType != -1) {
        anim = TAT_HOLD_SNEAK_WALK_FISTS + meleeType;
    } else {
        int32_t gunType = CPedTorsoAnim_t_GetGunType_00431940(torso);
        if (gunType >= GUN_FIRST_TWOHANDED) {
            anim = (uint8_t)CPed_IsCrouching_004F8D70(torso->ped) ? TAT_HOLD_SNEAK_WALK_TWOHANDED_C : TAT_HOLD_SNEAK_WALK_TWOHANDED;
        } else if (gunType >= 0) {
            anim = (uint8_t)CPed_IsCrouching_004F8D70(torso->ped) ? TAT_HOLD_SNEAK_WALK_ONEHANDED_C : TAT_HOLD_SNEAK_WALK_ONEHANDED;
        }
    }
    RequestHoldOrDefault(torso, anim);
}

// Holds a melee weapon ready for an execution; returns false without one.
static bool StartHoldExecute(CPedTorsoAnim_t* torso, int32_t standing, int32_t crouching)
{
    if (CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(torso) == -1) {
        return false;
    }
    RequestHold(torso, (uint8_t)CPed_IsCrouching_004F8D70(torso->ped) ? crouching : standing);
    return true;
}

static void StartHoldExecuteStill(CPedTorsoAnim_t* torso)
{
    if (!StartHoldExecute(torso, TAT_HOLD_EXECUTE, TAT_HOLD_EXECUTE_C)) {
        CPedTorsoAnim_t_StartHoldSneakTwoHanded_007CF0F0(torso);
    }
}

// With the back against a wall.
static void UpdateWallHold(CPed* self, CPedBodyAnim_t* body, uint32_t pedFlags)
{
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    int32_t crouching = self->pedState == PED_STATE_WALL_CROUCH;
    int32_t bodyState = body->currentState;
    if (bodyState == BT_WALL_FIRE) {
        CPedTorsoAnim_t_RequestDefault_0041F300(torso, 0);
        return;
    }

    if (CPedBodyAnim_t_IsWallMoving_004F7560(body)) {
        if (pedFlags & PED_FLAG_WALL_LEFT) {
            CPedTorsoAnim_t_StartHoldWallSquashMoveLeft_007CEE70(torso, crouching);
        } else if (pedFlags & PED_FLAG_WALL_RIGHT) {
            CPedTorsoAnim_t_StartHoldWallSquashMoveRight_0048FE50(torso, crouching);
        }
        return;
    }

    if (self->m_pBodyAnim->animIds[bodyState] == BAT_ANIM_7B4) {
        CPedTorsoAnim_t_StartHoldWallSquash_007CEC70(torso, crouching, 1);
    } else if ((pedFlags & PED_FLAG_WALL_END_LEFT) && bodyState != BT_WALL_TRANSITION) {
        CPedTorsoAnim_t_StartHoldWallSquashEndLeft_007CEF00(torso, crouching);
    } else if ((pedFlags & PED_FLAG_WALL_END_RIGHT) && bodyState != BT_WALL_TRANSITION) {
        CPedTorsoAnim_t_StartHoldWallSquashEndRight_007CF000(torso, crouching);
    } else if (pedFlags & PED_FLAG_WALL_LEFT) {
        CPedTorsoAnim_t_StartHoldWallSquashLeft_007CED40(torso, crouching);
    } else if (pedFlags & PED_FLAG_WALL_RIGHT) {
        CPedTorsoAnim_t_StartHoldWallSquashRight_007CEDE0(torso, crouching);
    } else {
        CPedTorsoAnim_t_StartHoldWallSquash_007CEC70(torso, crouching, 0);
    }
}

static void HoldSneakStill(CPed* self, bool tired)
{
    if (tired && CPed_IsHoldingTwoHandedGun_004F8A00(self)) {
        RequestHold(self->m_pTorsoAnim, TAT_HOLD_SNEAK_TWOHANDED_TIRED);
    } else {
        StartHoldSneak(self->m_pTorsoAnim);
    }
}

// Blocks unless the attack now playing has already passed its hit, or the ped is being hurt and that
// animation has not reached its key frame.
static void UpdateBlock(CPed* self)
{
    if (!CPed_IsHoldingMeleeWeapon_004FDFC0(self) && !CPed_HasFirearm_004F89A0(self)) {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_BLOCK, 0);
        return;
    }
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    if (CPedTorsoAnim_t_IsBlocking_00402100(torso)) {
        return;
    }
    int32_t bodyAnimId = self->m_pBodyAnim->animIds[self->m_pBodyAnim->currentState];
    int32_t torsoAnimId = torso->stateAnim[torso->m_state];
    float damageTime = GetDamageAnimFrame_005129C0(bodyAnimId);
    float hitTime = GetAttackHitTime_00512B80(torsoAnimId);

    torso = self->m_pTorsoAnim;
    CAnimBlendAssociation* torsoAnim = (CAnimBlendAssociation*)torso->m_pCurAnim;
    float bodyTime = CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->currentTime;
    float torsoTime = torsoAnim != nullptr ? torsoAnim->currentTime : 0.0f;
    if (damageTime <= bodyTime && !(hitTime < torsoTime)) {
        CPedTorsoAnim_t_StartBlock_004935A0(torso);
    }
}

// Zoomed aiming, player only.
static void UpdateAimZoomed(CPed* self)
{
    if (self->m_pBodyAnim->currentState == BT_WALL_FIRE) {
        CPedTorsoAnim_t_RequestDefault_0041F300(self->m_pTorsoAnim, 0);
        return;
    }
    if (!CPed_HasFirearm_004F89A0(self) || (CPed_HasFirearm_004F89A0(self) && (uint8_t)CPed_IsCrouching_004F8D70(self))) {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_AIM_ZOOMED, 0);
        return;
    }
    if (CPedTorsoAnim_t_IsMeleeAttacking_0042A6D0(self->m_pTorsoAnim)) {
        return;
    }
    if (self->pedState == PED_STATE_DIVE && CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim)) {
        StartAimZoomMove(self->m_pTorsoAnim);
    } else {
        CPedTorsoAnim_t_StartAimAlternate_00491B70(self->m_pTorsoAnim);
    }
}

// Everything outside an execution.
static void UpdateNormalTorsoState(CPed* self, CCollectable* item, bool tired, bool chainsaw)
{
    if (self->classFlags == CLASS_PLAYER && (((CPlayer*)self)->playerFlags & PLAYER_FREE_LOOK)) {
        StartHoldFirstPerson(self->m_pTorsoAnim);
        return;
    }

    if ((self->pedFlags & PED_FLAG_AIM_OBSTRUCTED) && !(CCharacter_IsInShadow_00411EE7(self) && self->pedState == PED_STATE_SNEAK)
        && CCollectable_GetType_00526960(item) != COLLECTABLE_TYPE_10 && self->m_pBodyAnim->currentState != BT_CRAWL) {
        CPedTorsoAnim_t_StartHoldObstruct_004927A0(self->m_pTorsoAnim);
        return;
    }

    uint32_t pedFlags = self->pedFlags;
    if ((pedFlags & PED_FLAG_AIM_ZOOMED) && self->classFlags == CLASS_PLAYER && !(pedFlags & PED_FLAG_BLOCK)) {
        UpdateAimZoomed(self);
        return;
    }
    if (pedFlags & PED_FLAG_AIM) {
        bool hasFirearm = CPed_HasFirearm_004F89A0(self) != 0;
        bool blocking = self->classFlags == CLASS_PLAYER && (self->pedFlags & PED_FLAG_BLOCK);
        if (hasFirearm && !blocking) {
            CPedTorsoAnim_t_StartAim_00491AD0(self->m_pTorsoAnim);
        } else {
            CPed_SetPedFlag_004F95C0(self, PED_FLAG_AIM, 0);
        }
        return;
    }
    if (pedFlags & PED_FLAG_BLOCK) {
        UpdateBlock(self);
        return;
    }
    if (self->flags308 & PED_FLAG2_BLOCK_GRAPPLE) {
        if (CPed_IsHoldingMeleeWeapon_004FDFC0(self)) {
            CPedTorsoAnim_t_RequestState_004919C0(self->m_pTorsoAnim, TT_24, TAT_BLOCK_GRAPPLE, 0);
        } else {
            self->flags308 &= ~(uint32_t)PED_FLAG2_BLOCK_GRAPPLE;
        }
        return;
    }

    if (self->pedState == PED_STATE_SNEAK || self->pedState == PED_STATE_CROUCH) {
        switch (self->moveMode) {
        case MOVE_NONE:
        case MOVE_6:
            if (CCharacter_IsInShadow_00411EE7(self)) {
                bool twoHanded = CPed_IsHoldingTwoHandedGun_004F8A00(self) != 0;
                if (chainsaw) {
                    RequestHold(self->m_pTorsoAnim, TAT_HOLD_CHAINSAW_SAFEZONE);
                    return;
                }
                if (twoHanded) {
                    RequestHold(self->m_pTorsoAnim, tired ? TAT_HOLD_TWOHANDED_SAFEZONE_TIRED : TAT_HOLD_TWOHANDED_SAFEZONE);
                    return;
                }
            }
            HoldSneakStill(self, tired);
            return;
        case MOVE_WALK:
            StartHoldSneakWalk(self->m_pTorsoAnim);
            return;
        case MOVE_RUN:
            CPedTorsoAnim_t_StartHoldSneakRun_004922B0(self->m_pTorsoAnim);
            return;
        }
        return;
    }

    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsInWallState_00402B00(body)) {
        UpdateWallHold(self, body, pedFlags);
        return;
    }

    if (self->classFlags == CLASS_PLAYER) {
        switch (self->moveMode) {
        case MOVE_NONE:
        case MOVE_6:
            if (CCharacter_IsInShadow_00411EE7(self) && CPed_IsHoldingTwoHandedGun_004F8A00(self)) {
                // The original has these two the wrong way round, unlike the sneaking case above.
                RequestHold(self->m_pTorsoAnim, tired ? TAT_HOLD_TWOHANDED_SAFEZONE : TAT_HOLD_TWOHANDED_SAFEZONE_TIRED);
                return;
            }
            HoldSneakStill(self, tired);
            return;
        case MOVE_WALK:
            StartHoldWalk(self->m_pTorsoAnim);
            return;
        case MOVE_RUN:
            StartHoldRun(self->m_pTorsoAnim);
            return;
        case MOVE_SPRINT:
            StartHoldSprint(self->m_pTorsoAnim);
            return;
        }
        return;
    }

    switch (self->moveMode) {
    case MOVE_NONE:
    case MOVE_6:
        if (pedFlags & PED_FLAG_AIM_ZOOMED) {
            CPedTorsoAnim_t_StartAimAlternate_00491B70(self->m_pTorsoAnim);
        } else {
            CPedTorsoAnim_t_StartHold_00491F50(self->m_pTorsoAnim);
        }
        return;
    case MOVE_WALK:
        if (CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(body) && self->m_pBodyAnim->m_blendDone != 0) {
            CPedTorsoAnim_t_RequestDefault_0041F300(self->m_pTorsoAnim, 0);
        }
        return;
    case MOVE_RUN:
        StartHoldRun(self->m_pTorsoAnim);
        return;
    }
}

// Chooses how the torso holds, aims or blocks with the item in hand, from the ped's state, flags and
// way of moving. Does nothing while the torso is changing to a state other than the default, aiming
// and holding ones, or without a usable item.
// @fn 0x004FE130 void(ecx)
extern "C" void CPed_UpdateTorsoState_004FE130(CPed* self)
{
    if (self->health <= 0.0f) {
        return;
    }
    int32_t requested = self->m_pTorsoAnim->m_requestedState;
    if (self->m_pTorsoAnim->m_state != requested) {
        switch (requested) {
        case TT_DEFAULT:
        case TT_AIM1:
        case TT_AIM2:
        case TT_HOLD1:
        case TT_HOLD2:
            break;
        default:
            return;
        }
    }

    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    bool tired = self->classFlags == CLASS_PLAYER && !CPlayer_HasEnoughStamina_00599DB0((CPlayer*)self);
    bool chainsaw = item != nullptr && CCollectable_GetType_00526960(item) == COLLECTABLE_CHAINSAW;
    if (item == nullptr || (item->classFlags & CLASS_RESPONDER) == CLASS_RESPONDER) {
        return;
    }

    switch (self->executionState) {
    case EXECUTION_NONE:
        UpdateNormalTorsoState(self, item, tired, chainsaw);
        break;
    case EXECUTION_USE_PADLOCK:
        if (self->classFlags == CLASS_PLAYER && GetPedHeldObject_004E8A10(self) != nullptr) {
            RequestHold(self->m_pTorsoAnim, TAT_INDICATE_DOUSE_PETROL);
        } else {
            RequestHold(self->m_pTorsoAnim, TAT_HOLD_USE_PADLOCK);
        }
        break;
    case EXECUTION_APPROACH:
        if (chainsaw) {
            StartHoldSneak(self->m_pTorsoAnim);
        } else if (self->pedState != PED_STATE_SNEAK && self->pedState != PED_STATE_CROUCH) {
            StartHoldExecuteStill(self->m_pTorsoAnim);
        } else {
            switch (self->moveMode) {
            case MOVE_NONE:
            case MOVE_6:
                StartHoldExecuteStill(self->m_pTorsoAnim);
                break;
            case MOVE_WALK:
                StartHoldExecute(self->m_pTorsoAnim, TAT_HOLD_EXECUTE_WALK, TAT_HOLD_EXECUTE_WALK_C);
                break;
            case MOVE_RUN:
                StartHoldExecute(self->m_pTorsoAnim, TAT_HOLD_EXECUTE_RUN, TAT_HOLD_EXECUTE_RUN_C);
                break;
            }
        }
        break;
    case EXECUTION_ENVIRONMENT:
        if (self->pedState != PED_STATE_CARRY
            && !StartHoldExecute(self->m_pTorsoAnim, TAT_HOLD_ENV_EXECUTE, TAT_HOLD_ENV_EXECUTE_C)) {
            CPedTorsoAnim_t_StartHoldSneakTwoHanded_007CF0F0(self->m_pTorsoAnim);
        }
        break;
    case EXECUTION_JUMP:
        if (CPedTorsoAnim_t_GetMeleeWeaponType_007CE700(self->m_pTorsoAnim) != -1) {
            RequestHold(self->m_pTorsoAnim, TAT_HOLD_JUMP_EXECUTE);
        } else {
            CPedTorsoAnim_t_StartHoldSneakTwoHanded_007CF0F0(self->m_pTorsoAnim);
        }
        break;
    }
}
