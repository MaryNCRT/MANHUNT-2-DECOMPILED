// AI peds: what their body is doing (perception flags), their vision (settings, view frustum,
// sight tests), and the CAutoPed constructor, head turning and turn input.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CHeadDriver.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CNavPoint.h"
#include "mh2/classes/CNavTactics.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSenses.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/CVision_t.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColPointList_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PedCondition_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/neo_Cylinder.h"

// CPedBodyAnim_t::currentState
enum {
    BT_STAND1 = 0x00,
    BT_STAND2 = 0x01,
    BT_TURN1 = 0x02,
    BT_TURN2 = 0x03,
    BT_TURN_BIG = 0x04,
    BT_MOVE1 = 0x06,
    BT_MOVE2 = 0x07,
    BT_IDLE1 = 0x09,
    BT_IDLE2 = 0x0A,
    BT_IDLELOOP1 = 0x0B,
    BT_IDLELOOP2 = 0x0C,
    BT_DAMAGE = 0x0D,
    BT_DIE = 0x0E,
    BT_PEEK = 0x0F,
    BT_JUMP_LAUNCH = 0x13,
    BT_JUMP_GLIDE = 0x14,
    BT_JUMP_LAND = 0x15,
    BT_CLIMABLE_FIRST = 0x16,
    BT_CLIMABLE_LAST = 0x1A,
    BT_COMBAT_STANCE_TRANSITION = 0x1B,
    BT_COMBAT_STANCE = 0x1C,
    BT_COMBAT_STANCE_FIRE1 = 0x1D,
    BT_COMBAT_STANCE_FIRE2 = 0x1E,
    BT_COMBAT_STANCE_FIRE_CHARGE = 0x1F,
    BT_COMBAT_STANCE_TURN = 0x20,
    BT_GRAPPLE_ATTACK1 = 0x23,
    BT_GRAPPLE_BREAK = 0x26,
    BT_FALL_LAUNCH = 0x27,
    BT_FALL_LAND = 0x2A,
    BT_FALL_STUN = 0x2B,
    BT_FALL_DAMAGE = 0x2C,
    BT_FALL_DIE = 0x2D,
    BT_FALL_DIE_DAMAGE = 0x2E,
    BT_FALL_GETUP = 0x2F,
    BT_USE = 0x30,
    BT_WALL_STAND1 = 0x32,
    BT_WALL_STAND2 = 0x33,
    BT_WALL_PEEK = 0x36,
    BT_WALL_FIRE = 0x37,
    BT_CROUCH_IDLE = 0x46,
};

// CPedTorsoAnim_t::m_state
enum {
    TT_DEFAULT = 0,
    TT_AIM1 = 1,
    TT_AIM2 = 2,
    TT_FIRE = 3,
    TT_MELEE_ATTACK1 = 6,
    TT_MELEE_ATTACK2 = 7,
    TT_MELEE_ATTACK3 = 8,
    TT_HOLD1 = 12,
    TT_HOLD2 = 13,
    TT_PICKUP = 14,
    TT_DROP = 15,
    TT_SELECT = 17,
    TT_RELOAD1 = 18,
    TT_RELOAD2 = 19,
    TT_DAMAGE = 20,
    TT_BLOCK = 21,
    TT_BLOCK_LEFT = 22,
    TT_BLOCK_RIGHT = 23,
    TT_READY = 25,
    TT_USE = 26,
};

// CPedPerception_t::bodyFlags. Bits without a better name are named after what sets them.
enum : uint32_t {
    BODY_GRAPPLING = 0x2,
    BODY_BIG_TURN = 0x4,
    BODY_CLIMBING = 0x8,
    BODY_FLAG_10 = 0x10,  // some standing animations, or ped state 14
    BODY_STANDING = 0x40,
    BODY_TURNING = 0x80,
    BODY_WALKING = 0x100,
    BODY_RUNNING = 0x200,
    BODY_SPRINTING = 0x600,  // running and one more bit
    BODY_JUMPING = 0x800,
    BODY_USING = 0x1000,
    BODY_AIMING = 0x2000,
    BODY_TORSO_FREE = 0x4000,
    BODY_READY = 0x8000,
    BODY_DAMAGED = 0x10000,
    BODY_AT_WALL = 0x40000,
    BODY_FALLING = 0x100000,
    BODY_FALL_ENDING = 0x200000,
    BODY_FALL_LANDED = 0x400000,
    BODY_ATTACKING = 0x800000,
    BODY_PICKING_UP = 0x1000000,
    BODY_DROPPING = 0x2000000,
    BODY_SELECTING = 0x4000000,
    BODY_RELOADING = 0x8000000,
    BODY_BLOCKING = 0x10000000,
    BODY_DYING = 0x80000000,
};

// CEntity::classFlags
enum {
    CLASS_HUNTER = 0x1F,
    CLASS_PLAYER = 0x20F,
};

// CPed::pedFlags
enum {
    PED_FLAG_10 = 0x10,
    PED_FLAG_40 = 0x40,
    PED_FLAG_80000 = 0x80000,
};

// CAutoPed::autoPedFlags
enum {
    AUTOPED_FLAG_20 = 0x20,
    AUTOPED_FLAG_400 = 0x400,
    AUTOPED_FLAG_800 = 0x800,
};

enum { ACT_DEAD = 0x1B, ACT_INITIAL = 0x1C };              // CAutoPed::actState
enum { NAVPOINT_NONE = 6 };                                // CNavPoint::type
enum { BONE_HEAD = 0x3E9, BONE_BODY_MIDDLE = 0x415 };      // (?) 004F9C30 puts the ped's bounding sphere on the second
enum { VISION_NOT_SEEN = 9 };                              // CVision_t::result
enum { NUM_VISION_LEVELS = 5 };

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;
static const uint32_t SIGHT_BLOCK_MASK = 0x104A1210;
static const uint32_t FLASHLIGHT_BLOCK_MASK = 0x210;
static const float FLASHLIGHT_RANGE = 15.0f;

// One "band" of the vision settings: a switch and five levels, the best seen first.
struct VisionBand {
    int32_t enabled;
    float levels[NUM_VISION_LEVELS];
};
MH2_SIZE(VisionBand, 0x18);

struct ApproachLimits {
    float min;
    float max;
    float rate;
};
MH2_SIZE(ApproachLimits, 12);

extern "C" {
extern uint8_t vt_CAutoPed_0065F2BC[];
extern uint8_t vt_CNavPoint_0063E214[];

extern const Vec4 g_AxisX_006B3218;
extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_AxisZ_006B3238;

extern ApproachLimits g_HeadYawLimits_006925F4;  // degrees
extern ApproachLimits g_HeadPitchLimits_00692600;

extern CPlayer* g_Player_00789490;
extern int32_t g_GameState_006D3834;  // 1 while playing (?)

extern CIniFileHandler g_IniFileHandler_006ECD10;
extern String_t g_GlobalDataFolder_0075961C;
extern String_t g_SoundVolumesFileName_007595C4;  // also read for the AI's sound volumes

// Vision settings read from the vision data.
extern float g_VisionViewDistance_0069386C;
extern VisionBand g_VisionBand2_0069387C;
extern VisionBand g_VisionBand4_00693894;
extern VisionBand g_VisionBand3_006938AC;
extern VisionBand g_VisionBand1_006938C4;
extern float g_VisionNormalFov_006938DC;
extern float g_VisionAlertedFov_006938E0;
extern float g_VisionSearchingFov_006938E4;
extern float g_VisionFovY_006938E8;
extern float g_VisionPeripheralFovX_006938EC;
extern float g_VisionPeripheralFovY_006938F0;
extern float g_VisionPeripheralViewDistance_006938F4;
extern float g_VisionPeripheralMaxDistance_006938F8;
extern int32_t g_VisionSettingsChanged_006EB038;  // (?)
extern int32_t g_VisionTextSwitch_006EB03C;       // a true/false setting; its use is not known

// The peds that can be seen, and their collision shapes: one local-space source and a
// world-space copy for each ped.
extern CEntity* g_VisionTargets_006EB01C[];
extern ColPointList_t* g_VisionTargetShape_006EB020;
extern ColPointList_t** g_VisionTargetWorldShapes_006EB024;
extern ColSphere_t* g_VisionTargetSphere_006EB028;
extern ColSphere_t** g_VisionTargetWorldSpheres_006EB02C;
extern uint32_t g_NumVisionTargets_006EB030;

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* v);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);

// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(void* self, const void* axis, float degrees);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(void* self, const void* other);
// @abi 0x0057EEE0 void(ecx,s0)
void Matrix_SetTransposed3x3_0057EEE0(void* self, const void* other);
// @abi 0x0057F590 void(ecx,s0)
void Matrix_PostMultiply_0057F590(void* self, const void* other);
// @abi 0x0057F5A0 void(ecx,s0)
void Matrix_PreMultiply_0057F5A0(void* self, const void* other);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(void* self, const void* axis, float degrees);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const void* other);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x005B6F40 eax(s0)
String_t* ReturnArgument_005B6F40(String_t* value);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, int32_t length);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FE050 eax(ecx,s0)
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);

// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B6F0 void(ecx,s0)
void CIniFileHandler_ReadCString_0053B6F0(CIniFileHandler* self, char* text);
// @abi 0x00547CC0 eax()
word_t SaveProfile_t_GetDifficulty_00547CC0();

// @abi 0x004A7FA0 void(s0)
void ParseVisionLightMin_004A7FA0(CIniFileHandler* file);
// @abi 0x004A8280 void(s0)
void ParseVisionPair_004A8280(CIniFileHandler* file);
// @abi 0x004A82F0 void(s0)
void ParseVisionBand1_004A82F0(CIniFileHandler* file);
// @abi 0x004A8470 void(s0)
void ParseVisionBand2_004A8470(CIniFileHandler* file);
// @abi 0x004A85F0 void(s0)
void ParseVisionBand3_004A85F0(CIniFileHandler* file);
// @abi 0x004A8770 void(s0)
void ParseVisionBand4_004A8770(CIniFileHandler* file);
// @abi 0x004A89E0 eax(s0,s1,s2,s3,s4,s5)
int32_t ClassifyThreshold_004A89E0(float value, float limit4, float limit3, float limit2, float limit1, float limit0);
// @abi 0x004DB410 eax(ecx)
ColPointList_t* ColPointList_t_CloneEmpty_004DB410(ColPointList_t* self);

// @abi 0x004D3740 void(ecx)
void ViewFrustum_t_UpdatePlanes_004D3740(void* self);
// @abi 0x004D4790 eax(ecx,s0)
int32_t ViewFrustum_t_IsPointVisible_004D4790(void* self, const Vec4* point);
// @abi 0x004D42D0 void(ecx,s0,s1,s2,s3,s4)
void ViewFrustum_t_GetCorners_004D42D0(void* self, Vec4* apex, Vec4* corner1, Vec4* corner2, Vec4* corner3, Vec4* corner4);

// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x004D62E0 eax(ecx,s0,s1,s2)
int32_t ColLine_t_IsSightBlocked_004D62E0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes);
// @abi 0x004D6490 eax(ecx,s0,s1,s2,s3,s4,s5,s6:b)
int32_t ColLine_t_FindClosestHitEx_004D6490(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                            ColResult_t* result, float* distance, int32_t boundsOnly, uint8_t filterByMaterial);
// @abi 0x004D4820 eax(ecx,s0,s1,s2)
int32_t ColLine_t_HitSphereListClosest_004D4820(ColLine_t* self, ColSphereList_t* spheres, ColResult_t* result, float* distance);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x00414C80 void(ecx)
void ColResult_t_Reset_00414C80(ColResult_t* self);
// @abi 0x004A8F50 eax(ecx,s0,s1,s2)
ColTriangle_t* ColTriangle_t_SetVertices_004A8F50(ColTriangle_t* self, void* v0, void* v1, void* v2);
// @abi 0x004D89C0 eax(s0,s1)
int32_t Line_TestTriangle_004D89C0(ColLine_t* line, ColTriangle_t* triangle);

// @abi 0x004A3570 eax(ecx)
int32_t CPedBodyAnim_t_IsSneaking_004A3570(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x0051C610 eax(ecx)
int32_t CPedBodyAnim_t_CanTurn_0051C610(CPedBodyAnim_t* self);
// @abi 0x004A7700 eax(ecx)
int32_t CPedTorsoAnim_t_IsReloading_004A7700(CPedTorsoAnim_t* self);
// @abi 0x004F7890 eax(ecx)
int32_t CPedTorsoAnim_t_IsAnyIdleState_004F7890(CPedTorsoAnim_t* self);
// @abi 0x004F78C0 eax(ecx)
int32_t CPedTorsoAnim_t_IsHolding_004F78C0(CPedTorsoAnim_t* self);

// @abi 0x004941D0 eax(s0,s1,s2)
int32_t ApproachClamped_004941D0(const ApproachLimits* limits, float* value, float target);
// @abi 0x00494270 void(ecx)
void CCompDriver_ApplyRotation_00494270(CCompDriver* self);
// @abi 0x004943A0 void(ecx,s0)
void CHeadDriver_LookAt_004943A0(CHeadDriver* self, const void* point);
// @abi 0x00494370 void(ecx,s0,s1)
void CHeadDriver_SetTargetAngles_00494370(CHeadDriver* self, float yaw, float pitch);
// @abi 0x00494390 void(ecx)
void CHeadDriver_ClearTarget_00494390(CHeadDriver* self);

// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00526AA0 eax(ecx)
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
// @abi 0x006042D0 eax(ecx,s0,s1,s2,s3)
Vec4* CAmmoWeapon_GetAimDirection_006042D0(void* self, Vec4* out, float spread, const Vec4* direction, int32_t shotIndex);
// @abi 0x004A8EC0 eax(s0)
int32_t IsFlashlightLit_004A8EC0(CPed* ped);
// @abi 0x004F9A80 eax(ecx)
const Vec4* CPed_GetHeadBonePosition_004F9A80(CPed* self);
// @abi 0x004F9AB0 eax(ecx,s0)
Vec4* CPed_GetHeadDirection_004F9AB0(CPed* self, Vec4* out);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x00515260 al(s0)
bool IsCrawlingAfterDive_00515260(CPed* ped);
// @abi 0x004F8240 void(ecx,s0)
void CPed_Turn_004F8240(CPed* self, float degrees);
// @abi 0x00507080 void(ecx,s0,s1,s2)
void CPed_StartTurnAnim_00507080(CPed* self, float angle, int32_t turnRound, int32_t playerTurnRound);
// @abi 0x00501D10 eax(ecx,s0)
void* CPed_Ctor_00501D10(CPed* self, void* instance);

// @abi 0x00536F40 eax(s0,s1:b,s2)
EnvironmentalExecution* FindInRadius_00536F40(const void* position, bool skipUsed, float radius);
// @abi 0x00584330 al(ecx,s0)
bool Cylinder_ContainsPoint_00584330(neo_Cylinder* self, const void* point);

// @abi 0x0051D300 eax(ecx)
int32_t CAutoPed_IsActFinished_0051D300(CAutoPed* self);
// @abi 0x0051C6A0 eax(ecx)
int32_t CAutoPed_CanFireNow_0051C6A0(CAutoPed* self);
// @abi 0x0045BAA2 void(ecx)
void CAutoPed_ClearFlag10_0045BAA2(CAutoPed* self);
// @abi 0x0051DC00 void(ecx,s0)
void CAutoPed_SetActive_0051DC00(CAutoPed* self, int32_t excluded);
// @abi 0x00475620 eax(ecx)
Vec3* CNavigation_GetMoveDir_00475620(CNavigation* self);
// @abi 0x004755E0 eax(ecx)
int32_t CPedMotion_IsStopped_004755E0(CPedMotion* self);
// @abi 0x0045BC90 eax(ecx)
int32_t CCombat_t_IsFiringFromCover_0045BC90(CCombat_t* self);
// @abi 0x00474020 eax(ecx)
int32_t PedCondition_t_IsTimedStateActive_00474020(PedCondition_t* self);

// @abi 0x004A03C0 eax(ecx,s0)
void* CNavTactics_CNavTactics_004A03C0(void* self, void* ped);
// @abi 0x00499F20 eax(ecx,s0)
CPedMotion* CPedMotion_CPedMotion_00499F20(CPedMotion* self, void* ped);
// @abi 0x004BE4F0 eax(ecx)
void* CPedPerception_t_CPedPerception_004BE4F0(void* self);
// @abi 0x004A7780 void(ecx,s0)
void CPedPerception_t_Init_004A7780(void* self, void* ped);
// @abi 0x004242F2 eax(ecx)
void* Sub_004242F2(void* self);
// @abi 0x004740A0 void(ecx,s0)
void PedCondition_t_Init_004740A0(void* self, CAutoPed* ped);
// @abi 0x00495330 eax(ecx,s0)
void* CCombat_t_CCombat_00495330(void* self, CAutoPed* ped);
// @abi 0x004A16E0 eax(ecx,s0)
CSquadController* CSquadController_CSquadController_004A16E0(CSquadController* self, CAutoPed* ped);
// @abi 0x007CCD70 eax(ecx,s0)
CPedActController* CPedActController_Ctor_007CCD70(CPedActController* self, CAutoPed* ped);
// @abi 0x004A4E20 eax(ecx,s0)
CPedSpace* CPedSpace_CPedSpace_004A4E20(CPedSpace* self, CAutoPed* ped);
// @abi 0x0056A5B0 void()
void IncrementHunterCount_0056A5B0();

void ParseVisionCones_004A8000(CIniFileHandler* file);
}

static inline float Abs(float x)
{
    return x < 0.0f ? -x : (x == 0.0f ? 0.0f : x);
}

// Vectors are declared as three floats but copied as four words.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline Frame_t* RootFrame(const CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame;
}

static inline Vec4* RootPosition(const CEntity* entity)
{
    return (Vec4*)RootFrame(entity)->local.m[3];
}

static inline bool IsPlayer(const CEntity* entity)
{
    return (entity->classFlags & CLASS_PLAYER) == CLASS_PLAYER;
}

// ---- Body state ----

static inline uint32_t MovingFlags(CPedBodyAnim_t* anim)
{
    if (CPedBodyAnim_t_IsSneaking_004A3570(anim)) {
        return BODY_WALKING;
    }
    if (CPedBodyAnim_t_IsRunning_004757C0(anim) || anim->animIds[anim->currentState] == 0x5D) {
        return BODY_RUNNING;
    }
    if (CPedBodyAnim_t_IsSprinting_004891D0(anim)) {
        return BODY_SPRINTING;
    }
    return BODY_WALKING;
}

// Is the animation playing now past its end?
static inline bool CurAnimFinished(const CPedBodyAnim_t* anim)
{
    const CAnimBlendAssociation* playing = (const CAnimBlendAssociation*)anim->m_pCurAnim;
    return ((const CAnimBlendHierarchy_t*)playing->hierarchy)->totalTime <= playing->currentTime;
}

// Works out from the ped's animations what its body is doing. Returns whether that changed.
// @fn 0x004A77A0 eax(ecx)
extern "C" int32_t CPedPerception_t_UpdateBodyState_004A77A0(CPedPerception_t* self)
{
    uint32_t previous = self->bodyFlags;
    CPedBodyAnim_t* body = ((CAutoPed*)self->ped)->m_pBodyAnim;
    self->bodyFlags = 0;

    switch (body->currentState) {
    case BT_STAND1:
    case BT_STAND2:
    case BT_IDLE1:
    case BT_IDLE2:
    case BT_IDLELOOP1:
    case BT_IDLELOOP2:
    case BT_DIE:
    case BT_PEEK:
    case BT_COMBAT_STANCE_TRANSITION:
    case BT_COMBAT_STANCE:
    case BT_COMBAT_STANCE_FIRE1:
    case BT_COMBAT_STANCE_FIRE2:
    case BT_COMBAT_STANCE_FIRE_CHARGE:
        self->bodyFlags = BODY_STANDING;
        break;
    case BT_TURN_BIG:
        self->bodyFlags = BODY_BIG_TURN | BODY_TURNING;
        break;
    case BT_TURN1:
    case BT_TURN2:
    case BT_COMBAT_STANCE_TURN:
        self->bodyFlags |= BODY_TURNING;
        break;
    case BT_MOVE1:
    case BT_MOVE2:
        self->bodyFlags |= MovingFlags(body);
        break;
    case BT_JUMP_LAUNCH:
    case BT_JUMP_GLIDE:
    case BT_JUMP_LAND:
        self->bodyFlags = BODY_JUMPING;
        break;
    case BT_CLIMABLE_FIRST:
    case 0x17:
    case 0x18:
    case 0x19:
    case BT_CLIMABLE_LAST:
        self->bodyFlags = BODY_CLIMBING;
        break;
    case BT_GRAPPLE_ATTACK1:
    case 0x24:
    case 0x25:
    case BT_GRAPPLE_BREAK:
        self->bodyFlags = BODY_GRAPPLING;
        break;
    case BT_FALL_LAUNCH:
    case 0x28:
    case 0x29:
    case BT_FALL_LAND:
    case BT_FALL_STUN:
    case BT_FALL_DAMAGE:
        self->bodyFlags = BODY_FALLING;
        break;
    case BT_USE:
        self->bodyFlags = BODY_USING;
        break;
    case BT_WALL_STAND1:
    case BT_WALL_STAND2:
    case 0x34:
    case 0x35:
    case BT_WALL_PEEK:
        self->bodyFlags = BODY_AT_WALL;
        break;
    }

    CAutoPed* ped = (CAutoPed*)self->ped;
    CPedBodyAnim_t* anim = ped->m_pBodyAnim;
    int32_t state = anim->currentState;
    bool standing = state == BT_STAND1 || state == BT_STAND2 || state == BT_COMBAT_STANCE || state == BT_COMBAT_STANCE_TRANSITION ||
                    state == BT_CROUCH_IDLE || state == BT_WALL_STAND1 || state == BT_WALL_STAND2;
    if ((standing && (anim->animIds[state] == 8 || anim->animIds[state] == 6)) ||
        (ped->pedState == 14 && !(anim->currentState == BT_WALL_FIRE && CurAnimFinished(anim)))) {
        self->bodyFlags |= BODY_FLAG_10;
    }
    if (ped->pedState == 10 || ped->pedState == 18) {
        self->bodyFlags |= BODY_STANDING;
    }
    if (anim->animIds[anim->currentState] == 0x370) {
        self->stateFlags |= 0x10000;  // incapacitated
    }

    switch (body->currentState) {
    case BT_DAMAGE:
        self->bodyFlags |= BODY_DAMAGED;
        break;
    case BT_DIE:
        self->bodyFlags |= BODY_DYING;
        break;
    case BT_FALL_LAND:
    case BT_FALL_GETUP:
        self->bodyFlags |= BODY_FALL_LANDED | BODY_FALL_ENDING;
        break;
    case BT_FALL_STUN:
    case BT_FALL_DAMAGE:
        self->bodyFlags |= BODY_FALL_LANDED;
        break;
    case BT_FALL_DIE:
    case BT_FALL_DIE_DAMAGE:
        self->bodyFlags |= BODY_FALL_LANDED | BODY_DYING;
        break;
    }
    if (ped->pedFlags & PED_FLAG_80000) {
        self->bodyFlags |= BODY_DAMAGED;
    }
    if (ped->actState == ACT_DEAD) {
        self->bodyFlags |= BODY_DYING;
    }

    CPedTorsoAnim_t* torso = ped->m_pTorsoAnim;
    switch (torso->m_state) {
    case TT_DEFAULT:
    case TT_HOLD1:
    case TT_HOLD2:
        self->bodyFlags |= BODY_TORSO_FREE;
        break;
    case TT_AIM1:
    case TT_AIM2:
        self->bodyFlags |= BODY_AIMING;
        break;
    case TT_FIRE:
    case TT_MELEE_ATTACK1:
    case TT_MELEE_ATTACK2:
    case TT_MELEE_ATTACK3:
        self->bodyFlags |= BODY_ATTACKING;
        break;
    case TT_PICKUP:
        self->bodyFlags |= BODY_PICKING_UP;
        break;
    case TT_DROP:
        self->bodyFlags |= BODY_DROPPING;
        break;
    case TT_SELECT:
        self->bodyFlags |= BODY_SELECTING;
        break;
    case TT_RELOAD1:
    case TT_RELOAD2:
        if (CPedTorsoAnim_t_IsReloading_004A7700(torso)) {
            self->bodyFlags |= BODY_RELOADING;
        }
        break;
    case TT_DAMAGE:
        self->bodyFlags |= BODY_DAMAGED;
        break;
    case TT_BLOCK:
        self->bodyFlags |= BODY_BLOCKING;
        break;
    case TT_READY:
        self->bodyFlags |= BODY_READY;
        break;
    case TT_USE:
        self->bodyFlags |= BODY_USING;
        break;
    }

    self->previousBodyFlags = previous;
    return previous != self->bodyFlags;
}

// ---- Vision settings ----

static inline void ReadFloatSetting(CIniFileHandler* file, String_t* key, float* value)
{
    CIniFileHandler_ReadKey_0053B190(file, key);
    CIniFileHandler_ReadFloat_0053B260(file, value);
}

// Reads the fields of view and distances, one setting per line in a fixed order. The three
// horizontal fields of view are there twice: for difficulty 0, then for the others.
// A line that cannot be read leaves the setting with the value read before into the same variable.
// @fn 0x004A8000 void(s0)
extern "C" void ParseVisionCones_004A8000(CIniFileHandler* file)
{
    bool firstDifficulty = SaveProfile_t_GetDifficulty_00547CC0() == 0;
    String_t key;
    String_t_String_t_005FDDF0(&key, 0x100);

    CIniFileHandler_ReadKey_0053B190(file, &key);
    float value = 0.0f;
    CIniFileHandler_ReadFloat_0053B260(file, &value);
    if (firstDifficulty) {
        g_VisionNormalFov_006938DC = value;
    }
    ReadFloatSetting(file, &key, &value);
    if (firstDifficulty) {
        g_VisionAlertedFov_006938E0 = value;
    }
    ReadFloatSetting(file, &key, &value);
    if (firstDifficulty) {
        g_VisionSearchingFov_006938E4 = value;
    }

    ReadFloatSetting(file, &key, &value);
    if (!firstDifficulty) {
        g_VisionNormalFov_006938DC = value;
    }
    ReadFloatSetting(file, &key, &value);
    if (!firstDifficulty) {
        g_VisionAlertedFov_006938E0 = value;
    }
    ReadFloatSetting(file, &key, &value);
    if (!firstDifficulty) {
        g_VisionSearchingFov_006938E4 = value;
    }

    CIniFileHandler_ReadKey_0053B190(file, &key);
    float fovY = 0.0f;
    CIniFileHandler_ReadFloat_0053B260(file, &fovY);
    g_VisionFovY_006938E8 = fovY;
    CIniFileHandler_ReadKey_0053B190(file, &key);
    float distance = 0.0f;
    CIniFileHandler_ReadFloat_0053B260(file, &distance);
    g_VisionViewDistance_0069386C = distance;

    g_VisionSettingsChanged_006EB038 = 1;
    CIniFileHandler_ReadKey_0053B190(file, &key);
    char text[268];
    CIniFileHandler_ReadCString_0053B6F0(file, text);
    int32_t isOn = strcmp(text, "true") == 0;  // the original also compares with "false", with no effect
    g_VisionTextSwitch_006EB03C = isOn;

    ReadFloatSetting(file, &key, &value);
    g_VisionPeripheralFovX_006938EC = value;
    ReadFloatSetting(file, &key, &fovY);
    g_VisionPeripheralFovY_006938F0 = fovY;
    ReadFloatSetting(file, &key, &distance);
    g_VisionPeripheralViewDistance_006938F4 = distance;
    ReadFloatSetting(file, &key, &distance);
    g_VisionPeripheralMaxDistance_006938F8 = distance;
    String_t_Dtor_005FDB40(&key);
}

// Reads the 'vision_data' section of the AI settings file.
static void LoadVisionData()
{
    CIniFileHandler* file = &g_IniFileHandler_006ECD10;
    String_t path;
    String_t_String_t_005FDE20(&path, ReturnArgument_005B6F40(&g_GlobalDataFolder_0075961C));
    String_t_AppendString_005FE050(&path, &g_SoundVolumesFileName_007595C4);
    if (CIniFileHandler_Open_0053BDE0(file, &path, 0)) {
        String_t section;
        String_t_String_t_005FDDF0(&section, 0x100);
        while (CIniFileHandler_ReadSectionHeader_0053B0A0(file, &section)) {
            if (String_t_Equals_005FDA80(&section, "vision_data")) {
                ParseVisionLightMin_004A7FA0(file);
                ParseVisionCones_004A8000(file);
                ParseVisionPair_004A8280(file);
                ParseVisionBand1_004A82F0(file);
                ParseVisionBand2_004A8470(file);
                ParseVisionBand3_004A85F0(file);
                ParseVisionBand4_004A8770(file);
                break;
            }
        }
        CIniFileHandler_Close_0053AFA0(file);
        String_t_Dtor_005FDB40(&section);
    }
    String_t_Dtor_005FDB40(&path);
}

// Makes the player the only vision target, with world-space shapes for it, and loads the settings.
// @fn 0x004AA560 void()
extern "C" void InitVision_004AA560()
{
    if (g_NumVisionTargets_006EB030 > 0) {
        for (uint32_t i = 0; i < g_NumVisionTargets_006EB030; i++) {
            ColSphere_t* sphere = g_VisionTargetWorldSpheres_006EB02C[i];
            if (sphere) {
                Mem_Free_00580EF0(sphere);
            }
            ColPointList_t* shape = g_VisionTargetWorldShapes_006EB024[i];
            if (shape) {
                if (shape->points) {
                    Mem_Free_00580EF0((uint8_t*)shape->points - 4);  // the array's element count is in front of it
                }
                Mem_Free_00580EF0(shape);
            }
        }
        Mem_Free_00580EF0(g_VisionTargetWorldSpheres_006EB02C);
        Mem_Free_00580EF0(g_VisionTargetWorldShapes_006EB024);
    }

    g_VisionTargets_006EB01C[0] = g_Player_00789490;
    g_NumVisionTargets_006EB030 = 1;
    g_VisionTargetWorldSpheres_006EB02C = (ColSphere_t**)Mem_Alloc_00580ED0(sizeof(ColSphere_t*));
    for (uint32_t i = 0; i < g_NumVisionTargets_006EB030; i++) {
        ColSphere_t* sphere = (ColSphere_t*)Mem_Alloc_00580ED0(sizeof(ColSphere_t));
        if (sphere) {
            Whole(sphere->prevCentre) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
            sphere->radius = 0.0f;
            sphere->radiusSq = 0.0f;
            Whole(sphere->centre) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
        }
        g_VisionTargetWorldSpheres_006EB02C[i] = sphere;
        float radius = g_VisionTargetSphere_006EB028->radius;
        sphere = g_VisionTargetWorldSpheres_006EB02C[i];
        sphere->radius = radius;
        sphere->radiusSq = (float)((double)radius * radius);
    }

    g_VisionTargetWorldShapes_006EB024 =
        (ColPointList_t**)Mem_Alloc_00580ED0((uint32_t)(g_NumVisionTargets_006EB030 * sizeof(ColPointList_t*)));
    for (uint32_t i = 0; i < g_NumVisionTargets_006EB030; i++) {
        ColPointList_t* shape = ColPointList_t_CloneEmpty_004DB410(g_VisionTargetShape_006EB020);
        g_VisionTargetWorldShapes_006EB024[i] = shape;
    }
    LoadVisionData();
}

// ---- Vision ----

static inline CAutoPed* Viewer(const CVision_t* self)
{
    return (CAutoPed*)((CSenses*)self->senses)->ped;
}

static inline Matrix* ViewMatrix(const CVision_t* self)
{
    return (Matrix*)self->viewMatrix;
}

static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

// Where the view frustum starts.
static inline const Vec4* EyePosition(const CVision_t* self)
{
    return Row(((ViewFrustum_t*)self->frustum)->matrix, 3);
}

static inline int32_t ClassifyInBand(const VisionBand& band, float value)
{
    return ClassifyThreshold_004A89E0(value, band.levels[0], band.levels[1], band.levels[2], band.levels[3], band.levels[4]);
}

// How well a target is seen: 0 to 4, or 9 when not at all. A visible face counts by its light alone
// if that band is on; otherwise it is the average over the bands that are on for visibility, light
// and distance. The inputs and the parts of the answer are kept in the object's first words.
// @fn 0x004A8A50 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CVision_t_ClassifyVisibility_004A8A50(CVision_t* self, float visibility, int32_t faceVisible, float light,
                                                         float distanceRatio)
{
    const VisionBand& faceBand = g_VisionBand1_006938C4;
    const VisionBand& distanceBand = g_VisionBand2_0069387C;
    const VisionBand& lightBand = g_VisionBand3_006938AC;
    const VisionBand& visibilityBand = g_VisionBand4_00693894;

    AT(bool, self, 0x1) = faceVisible != 0;
    AT(bool, self, 0x0) = visibilityBand.enabled != 0;
    AT(bool, self, 0x2) = lightBand.enabled != 0;
    AT(bool, self, 0x4) = distanceBand.enabled != 0;
    AT(float, self, 0x8) = light;
    AT(float, self, 0xC) = visibility;
    AT(float, self, 0x14) = distanceRatio;
    AT(bool, self, 0x3) = faceBand.enabled != 0;

    if (faceVisible && faceBand.enabled) {
        int32_t level = ClassifyInBand(faceBand, light);
        AT(int32_t, self, 0x18) = level;
        return level;
    }

    int32_t visibilityLevel = 0;
    if (visibilityBand.enabled) {
        visibilityLevel = ClassifyInBand(visibilityBand, visibility);
        AT(int32_t, self, 0x1C) = visibilityLevel;
        if (visibilityLevel == VISION_NOT_SEEN) {
            return VISION_NOT_SEEN;
        }
    }

    int32_t lightLevel = 0;
    if (lightBand.enabled) {
        lightLevel = ClassifyInBand(lightBand, light);
        AT(int32_t, self, 0x20) = lightLevel;
        if (lightLevel == VISION_NOT_SEEN) {
            return VISION_NOT_SEEN;
        }
    }

    // Original bug: past the last limit the level is never set. It shares its stack slot with
    // distanceRatio, so the bits of that float are then used as the level.
    int32_t distanceLevel;
    memcpy(&distanceLevel, &distanceRatio, sizeof(distanceLevel));
    if (distanceBand.enabled) {
        if (distanceBand.levels[0] > distanceRatio) {
            distanceLevel = 4;
        } else if (distanceBand.levels[1] > distanceRatio) {
            distanceLevel = 3;
        } else if (distanceBand.levels[2] > distanceRatio) {
            distanceLevel = 2;
        } else if (distanceBand.levels[3] > distanceRatio) {
            distanceLevel = 1;
        } else if (distanceBand.levels[4] >= distanceRatio) {
            distanceLevel = 0;
        }
        AT(int32_t, self, 0x24) = distanceLevel;
    }

    if (!visibilityBand.enabled && !lightBand.enabled && !distanceBand.enabled) {
        return VISION_NOT_SEEN;
    }
    float count = 0.0f;
    float sum = 0.0f;
    if (visibilityBand.enabled) {
        sum = (float)visibilityLevel;
        count = 1.0f;
    }
    if (lightBand.enabled) {
        sum = (float)((double)lightLevel + sum);
        count += 1.0f;
    }
    if (distanceBand.enabled) {
        sum = (float)((double)distanceLevel + sum);
        count += 1.0f;
    }
    return (int32_t)(int64_t)(float)((double)sum / count);
}

static inline float ClampToOne(float x)
{
    if (x < -1.0f) {
        return -1.0f;
    }
    return x > 1.0f ? 1.0f : x;
}

// Points the view from 1.75 above the ped's root at the look point.
static inline void AimViewAtLookPoint(CVision_t* self)
{
    const float SMALL = 9.999999747378752e-06f;
    CAutoPed* ped = Viewer(self);
    Matrix_SetIdentity_0057E390(ViewMatrix(self));

    Vec4 eye = *RootPosition(ped);
    eye.y = (float)(eye.y + 1.75);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &self->lookPoint, &eye);
    if (!(Abs(direction.x) <= SMALL && Abs(direction.y) <= SMALL && Abs(direction.z) <= SMALL)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(&direction));
        Vec3_Scale_0060D860(&direction, &direction, scale);
    }
    direction.y = ClampToOne(direction.y);
    direction.z = ClampToOne(direction.z);

    float cosine = (float)sqrt((float)(1.0 - (double)direction.y * direction.y));
    float pitch = (float)atan2(direction.y, cosine);
    Matrix_SetRotateAxisAngle_0057E440(ViewMatrix(self), &g_AxisX_006B3218, (float)-(pitch * 180.0 / 3.1415927410125732));

    *Row(ViewMatrix(self), 2) = direction;
    Matrix* view = ViewMatrix(self);
    Vec3_Cross_0060D910(Row(view, 0), Row(view, 2), Row(view, 1));
    view = ViewMatrix(self);
    Vec3_Negate_0060D8C0(Row(view, 0), Row(view, 0));
    *Row(ViewMatrix(self), 3) = eye;
}

// Moves the view frustum to where the ped looks from now: at the look point if there is one, else
// along the matrix it is attached to (the head), or simply with the ped when it is not drawn (?).
// @fn 0x004A9100 void(ecx)
extern "C" void CVision_t_UpdateFrustum_004A9100(CVision_t* self)
{
    if (!Vec3IsZero_0041A300(&self->lookPoint)) {
        AimViewAtLookPoint(self);
    } else if (Viewer(self)->flags & 0x11) {
        Matrix_t_operatorAssign_004ADEE0(self->viewMatrix, self->matrix);
        Matrix_PostMultiply_0057F590(self->viewMatrix, self->attachMatrix);

        // from the head bone's axes to the view's, and a little forward
        Matrix offset = {};
        offset.m[3][3] = 1.0f;
        Matrix_SetRotateAxisAngle_0057E440(&offset, &g_AxisX_006B3218, 180.0f);
        Matrix_Rotate_0057F6A0(&offset, &g_AxisZ_006B3238, -90.0f);
        offset.m[3][0] = 0.15f;
        Matrix_PreMultiply_0057F5A0(self->viewMatrix, &offset);
    } else {
        Matrix_Assign_0057E6F0(self->viewMatrix, &RootFrame(Viewer(self))->local);
        Matrix* view = ViewMatrix(self);
        view->m[3][1] = (float)(view->m[3][1] + 1.75);
    }
    ViewFrustum_t_UpdatePlanes_004D3740(self->frustum);
}

// Tests with one ray whether a vision target can be seen. Visibility is 1 near the eye and falls to 0
// at maxDistance. The face is visible when the target is near enough and its head is turned this way.
// @fn 0x004A9960 void(ecx,s0,s1,s2,s3,s4)
extern "C" void CVision_t_TestTargetVisible_004A9960(CVision_t* self, CEntity* viewer, uint32_t index, float* visibility,
                                                     int32_t* visible, int32_t* faceVisible)
{
    *visibility = 0.0f;
    *faceVisible = 0;
    *visible = 0;
    const Vec4* eye = EyePosition(self);
    CPed* ped = (CPed*)g_VisionTargets_006EB01C[index];

    const Vec4* head = CPed_GetHeadBonePosition_004F9A80(ped);
    Vec4 toHead = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toHead, head, eye);
    float distance = Vec3_Length_0060DA40(&toHead);

    CPedBodyAnim_t* anim = ped->m_pBodyAnim;
    bool peeking = anim && (anim->currentState == BT_PEEK || anim->currentState == BT_WALL_PEEK);
    bool crawling = ped->pedState == 5 || IsCrawlingAfterDive_00515260(ped);
    int32_t bone = (peeking || crawling) ? BONE_BODY_MIDDLE : BONE_HEAD;

    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    Frame_t* node = CPed_GetBoneNode_004F7E00(ped, bone);
    if (node->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(node);
    }
    point.x = node->world.m[3][0];
    point.y = node->world.m[3][1];
    point.z = node->world.m[3][2];
    if (!ViewFrustum_t_IsPointVisible_004D4790(self->frustum, &point)) {
        return;
    }

    MarkIgnoreEntity_004D1040(ped);
    MarkIgnoreEntity_004D1040(viewer);
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    Whole(line.Start) = *EyePosition(self);
    Whole(line.End) = point;
    ColLine_t_UpdateDirection_00414CD0(&line);
    if (!ColLine_t_IsSightBlocked_004D62E0(&line, SIGHT_BLOCK_MASK, 1, 1)) {
        float seen = (float)(1.0 - (double)distance / self->maxDistance);
        *visibility = seen;
        if (seen < 0.0f) {
            *visibility = 0.0f;
        }
        *visible = 1;
        if (AT(float, self, 0x78) > distance) {
            Vec4 headDirection = {0.0f, 0.0f, 0.0f, 0.0f};
            CPed_GetHeadDirection_004F9AB0(ped, &headDirection);
            if (Vec3_Dot_0060D8E0(&headDirection, &toHead) < 0.0f) {
                *faceVisible = 1;
            }
        }
    }
    PopIgnoreEntity_004D1030();
}

// Does the line go through one side of the view, the triangle from the eye to two of its far corners?
static inline bool LineHitsSide(ColLine_t* line, Vec4* apex, Vec4* cornerA, Vec4* cornerB)
{
    ColTriangle_t side;
    ColTriangle_t_SetVertices_004A8F50(&side, apex, cornerA, cornerB);
    return Line_TestTriangle_004D89C0(line, &side) != 0;
}

// Would the ped's flashlight be noticed? True when the spot it lights is in view, or when its beam
// touches the viewer or passes through the view.
// @fn 0x004A9BC0 eax(ecx,s0)
extern "C" int32_t CVision_t_CanSeeFlashlightBeam_004A9BC0(CVision_t* self, CPed* ped)
{
    if (!IsFlashlightLit_004A8EC0(ped)) {
        return 0;
    }

    CWeaponCollectable* item = (CWeaponCollectable*)CCharacter_GetCurrentInventoryItem_00421A6F(ped);
    void* weapon = item->primaryShot;
    Vec4 start = *RootPosition(ped);
    start.y = (float)(start.y + 1.7000000476837158);
    Vec4 aim;
    const Vec4* direction = CAmmoWeapon_GetAimDirection_006042D0(weapon, &aim, 0.0f, nullptr, -1);
    Vec4 beam = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&beam, direction, FLASHLIGHT_RANGE);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &start, &beam);
    Vec4 litPoint = {end.x, end.y, end.z, 0.0f};

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = NO_HIT_DISTANCE;
    if (ColLine_t_FindClosestHitEx_004D6490(&line, FLASHLIGHT_BLOCK_MASK, 1, 1, &hit, &distance, 0, 0)) {
        // The beam stops at the hit. Compare on the level of the hit how far that and the viewer are.
        Vec4 pedPosition = *RootPosition(ped);
        pedPosition.y = hit.point.y;
        Vec4 viewerPosition = *RootPosition(Viewer(self));
        viewerPosition.y = hit.point.y;
        Vec4 toHit = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toHit, &hit.point, &pedPosition);
        Vec4 toViewer = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toViewer, &viewerPosition, &pedPosition);
        float hitDistanceSq = Vec3_LengthSquared_0060DA30(&toHit);
        if (Vec3_LengthSquared_0060DA30(&toViewer) > hitDistanceSq) {
            return 0;
        }
        Whole(line.End) = Whole(hit.point);
        litPoint.x = hit.point.x;
        litPoint.y = hit.point.y;
        litPoint.z = hit.point.z;
        ColLine_t_UpdateDirection_00414CD0(&line);
    }
    if (ViewFrustum_t_IsPointVisible_004D4790(self->frustum, &litPoint)) {
        return 1;
    }

    ColResult_t_Reset_00414C80(&hit);
    distance = NO_HIT_DISTANCE;
    ColSphereList_t* viewerSpheres = ((CColData*)Viewer(self)->collisionObject)->instance->spheres;
    if (ColLine_t_HitSphereListClosest_004D4820(&line, viewerSpheres, &hit, &distance)) {
        return 1;
    }

    Vec4 apex = start;
    Vec4 corner1 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 corner2 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 corner3 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 corner4 = {0.0f, 0.0f, 0.0f, 0.0f};
    ViewFrustum_t_GetCorners_004D42D0(self->frustum, &apex, &corner1, &corner2, &corner3, &corner4);
    if (LineHitsSide(&line, &apex, &corner4, &corner3) || LineHitsSide(&line, &apex, &corner4, &corner1) ||
        LineHitsSide(&line, &apex, &corner2, &corner3) || LineHitsSide(&line, &apex, &corner1, &corner2)) {
        return 1;
    }
    return 0;
}

// ---- Head and turning ----

// Turns the head one step towards its target angles and applies the rotation to the bone.
static void UpdateHeadDriver(CHeadDriver* self)
{
    if (!self->active) {
        return;
    }
    int32_t yawMoving = ApproachClamped_004941D0(&g_HeadYawLimits_006925F4, &AT(float, self, 0x4), self->targetYaw);
    int32_t pitchMoving = ApproachClamped_004941D0(&g_HeadPitchLimits_00692600, &AT(float, self, 0x8), self->targetPitch);
    if (self->done && !yawMoving && !pitchMoving) {
        self->active = false;
    }

    Matrix toLocal = {};
    toLocal.m[3][3] = 1.0f;
    Frame_t* frame = (Frame_t*)self->owner;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    Matrix_SetTransposed3x3_0057EEE0(&toLocal, &frame->world);
    Vec3_RotateBy_00580390(&AT(Vec4, self, 0x40), &g_AxisY_006B3228, &toLocal);  // yaw axis
    Vec3_RotateBy_00580390(&AT(Vec4, self, 0x50), &g_AxisX_006B3218, &toLocal);  // pitch axis
    CCompDriver_ApplyRotation_00494270(self);
}

// What the ped should turn its head to, or null.
static inline CEntity* FindLookTarget(CAutoPed* self)
{
    CEntity* target = self->target;
    if (IsPlayer(self)) {
        int32_t weaponSlot = AT(int32_t, self, 0x1238);  // CPlayer::selectedWeaponSlot
        if (weaponSlot == 5) {
            return (CEntity*)self->useable;
        }
        CEntity* playerTarget = AT(CEntity*, self, 0x11A4);  // CPlayer::target
        if (playerTarget) {
            return playerTarget;
        }
        if (weaponSlot == 3 || weaponSlot == 2) {
            return AT(CEntity*, self, 0x1188);  // CPlayer::toggledPed
        }
        if (!target) {
            EnvironmentalExecution* execution = FindInRadius_00536F40(RootPosition(self), true, 80.0f);
            if (execution && Cylinder_ContainsPoint_00584330((neo_Cylinder*)execution->area, RootPosition(self))) {
                return execution;
            }
        }
    } else if ((self->pedFlags & PED_FLAG_10) && (self->pedFlags & PED_FLAG_40)) {
        return g_Player_00789490;
    }
    return target;
}

// Do the ped's animations leave the head free to look around?
static inline bool CanTurnHead(CAutoPed* self)
{
    CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
    int32_t torsoState = torso->m_state;
    if (torsoState != TT_DEFAULT && torsoState != TT_BLOCK && torsoState != TT_BLOCK_LEFT && torsoState != TT_BLOCK_RIGHT &&
        !CPedTorsoAnim_t_IsAnyIdleState_004F7890(torso)) {
        return false;
    }
    CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (body->currentState <= BT_IDLELOOP2 && !CPedBodyAnim_t_IsSprinting_004891D0(body)) {
        return true;
    }
    int32_t bodyState = self->m_pBodyAnim->currentState;
    return bodyState == BT_COMBAT_STANCE || bodyState == BT_COMBAT_STANCE_TRANSITION || bodyState == BT_COMBAT_STANCE_TURN;
}

// Makes the head look at the ped's target, or for the player at whatever is of interest.
// @fn 0x0051C940 void(ecx)
extern "C" void CAutoPed_UpdateLookAtTarget_0051C940(CAutoPed* self)
{
    if ((self->autoPedFlags & AUTOPED_FLAG_20) || !CallThis<int32_t>(VFUNC(self, 0x1D8), self, 1, 1)) {
        CHeadDriver_ClearTarget_00494390(self->headDriver);
        return;
    }

    CEntity* target = FindLookTarget(self);
    if (IsPlayer(self) && target && (target->classFlags & CLASS_HUNTER) == CLASS_HUNTER &&
        (((CPed*)target)->flags308 & 0x400)) {
        CHeadDriver_ClearTarget_00494390(self->headDriver);
        return;
    }

    if (target && CanTurnHead(self)) {
        CHeadDriver_LookAt_004943A0(self->headDriver, RootPosition(target));
    } else if (IsPlayer(self) && self->inputs[2]) {
        CHeadDriver_SetTargetAngles_00494370(self->headDriver, 180.0f, 0.0f);  // looks back
    } else if (self->headDriver->active) {
        CHeadDriver_ClearTarget_00494390(self->headDriver);
    }
    UpdateHeadDriver(self->headDriver);
}

static inline void SetTurnInput(CAutoPed* self, float x, float y)
{
    self->turnAnimSpeed = x;
    AT(float, self, 0x4BC) = y;
}

// Decides how the ped turns this frame: by its motion's turn input, straight by some degrees, or
// with a turn animation when it has to turn more than 70 degrees.
// @fn 0x0051DF30 void(ecx)
extern "C" void CAutoPed_UpdateTurnInput_0051DF30(CAutoPed* self)
{
    if (((CColData*)self->collisionObject)->useBoxTest) {
        return;
    }

    if (CAutoPed_IsActFinished_0051D300(self) && self->scriptedAnimCallback && !self->target) {
        if ((self->autoPedFlags & AUTOPED_FLAG_800) && CNavigation_GetMoveDir_00475620((CNavigation*)self->navigation)) {
            float step = AT(float, self->motion, 0x94);
            if (Abs(step) > 1.0f) {
                CPed_Turn_004F8240(self, step);
            }
        }
        SetTurnInput(self, 0.0f, 0.0f);
        return;
    }

    if (self->pedFlags & PED_FLAG_80000) {
        return;
    }
    int32_t bodyState = self->m_pBodyAnim->currentState;
    if (bodyState >= BT_JUMP_LAUNCH && bodyState <= BT_JUMP_LAND) {
        return;
    }
    if (!(((CNavigation*)self->navigation)->m_moveDist > 0.0f) || !(Abs(AT(float, self->motion, 0x94)) > 1.0f)) {
        SetTurnInput(self, 0.0f, 0.0f);
        return;
    }

    bool facingRightWay = Abs(self->motion->turnAngle) < 10.0f;
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    bool aimingFromCover =
        CCollectable_IsScopedWeapon_00526AA0(item) && CCombat_t_IsFiringFromCover_0045BC90((CCombat_t*)self->m_pAim);
    if (self->classFlags == CLASS_PLAYER) {
        aimingFromCover = aimingFromCover && self->executionState != 3;
    }
    if (facingRightWay || aimingFromCover) {
        SetTurnInput(self, 0.0f, 0.0f);
    } else {
        if (CPedMotion_IsStopped_004755E0(self->motion)) {
            CAutoPed_ClearFlag10_0045BAA2(self);
            if (CAutoPed_CanFireNow_0051C6A0(self)) {
                CPedTorsoAnim_t* torso = self->m_pTorsoAnim;
                if (!CPedTorsoAnim_t_IsHolding_004F78C0(torso) || !torso->stateDone) {
                    SetTurnInput(self, 0.0f, 0.0f);
                    return;
                }
            }
        }
        SetTurnInput(self, AT(float, self->motion, 0x78), AT(float, self->motion, 0x7C));
    }

    if (!CPedBodyAnim_t_CanTurn_0051C610(self->m_pBodyAnim)) {
        return;
    }
    if ((self->autoPedFlags & AUTOPED_FLAG_400) && !Vec3IsZero_0041A300(&AT(Vec3, self, 0xF80))) {
        CPed_Turn_004F8240(self, self->motion->turnAngle);
        return;
    }
    if (!(((CPedPerception_t*)self->perception)->bodyFlags & BODY_BIG_TURN)) {
        float angle = self->motion->turnAngle;
        bool turnRound = (angle > 70.0f || angle < -70.0f) && self->motion->turnStarted &&
                         CallThis<int32_t>(VFUNC(self, 0x1D8), self, 1, 1);
        if (!turnRound) {
            CPed_Turn_004F8240(self, AT(float, self->motion, 0x94));
            return;
        }
        int32_t timedState = PedCondition_t_IsTimedStateActive_00474020((PedCondition_t*)self->aiTimers);
        CPed_StartTurnAnim_00507080(self, angle, timedState ? 1 : 0, 0);
    }
    SetTurnInput(self, 0.0f, 0.0f);
}

// ---- Constructor ----

// Makes the ped and the parts of its AI. `instance` is the level's data for it.
// @fn 0x0051E860 eax(ecx,s0)
extern "C" CAutoPed* CAutoPed_CAutoPed_0051E860(CAutoPed* self, void* instance)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    CPed_Ctor_00501D10(self, instance);
    self->vtable = (void**)vt_CAutoPed_0065F2BC;
    self->actController = nullptr;
    self->navigation = nullptr;
    self->motion = nullptr;
    self->m_pAim = nullptr;
    self->aiTimers = nullptr;
    self->perception = nullptr;
    self->pedSpace = nullptr;
    self->squadController = nullptr;
    self->target = nullptr;
    AT(int32_t, self, 0xF64) = 0;
    AT(Vec4, self, 0xF68) = zero;
    self->lastNavNode = nullptr;
    self->autoPedFlags = (self->autoPedFlags & 0xFFFFC5FB) | 0x143;
    AT(Vec4, self, 0xF80) = zero;

    CNavPoint* navPoint = (CNavPoint*)self->targetNavPoint;
    navPoint->posW = 0.0f;
    navPoint->vtable = (void**)vt_CNavPoint_0063E214;
    navPoint->m_pos = Vec3{0.0f, 0.0f, 0.0f};
    navPoint->type = NAVPOINT_NONE;
    navPoint->reference = nullptr;

    self->lastAttacker = nullptr;
    AT(float, self, 0xFD4) = 0.0f;
    self->targetingState = 4;
    self->alertLevel = 0;
    self->targetingStateTime = 0;
    AT(Vec4, self, 0xFD8) = zero;
    AT(Vec4, self, 0xFE8) = zero;
    AT(float, self, 0xFF8) = 0.0f;
    AT(float, self, 0xFFC) = 0.0f;
    AT(float, self, 0x1000) = 1.0f;
    AT(float, self, 0x1004) = 0.0f;

    void* memory = Mem_Alloc_00580ED0(sizeof(CNavTactics));
    self->navigation = memory ? CNavTactics_CNavTactics_004A03C0(memory, self) : nullptr;

    memory = Mem_Alloc_00580ED0(sizeof(CPedMotion));
    self->motion = memory ? CPedMotion_CPedMotion_00499F20((CPedMotion*)memory, self) : nullptr;

    memory = Mem_Alloc_00580ED0(sizeof(CPedPerception_t));
    self->perception = memory ? CPedPerception_t_CPedPerception_004BE4F0(memory) : nullptr;
    CPedPerception_t_Init_004A7780(self->perception, self);

    memory = Mem_Alloc_00580ED0(sizeof(PedCondition_t));
    self->aiTimers = memory ? Sub_004242F2(memory) : nullptr;
    PedCondition_t_Init_004740A0(self->aiTimers, self);

    memory = Mem_Alloc_00580ED0(sizeof(CCombat_t));
    self->m_pAim = memory ? CCombat_t_CCombat_00495330(memory, self) : nullptr;

    memory = Mem_Alloc_00580ED0(sizeof(CSquadController));
    self->squadController = memory ? CSquadController_CSquadController_004A16E0((CSquadController*)memory, self) : nullptr;

    memory = Mem_Alloc_00580ED0(sizeof(CPedActController));
    self->actController = memory ? CPedActController_Ctor_007CCD70((CPedActController*)memory, self) : nullptr;

    memory = Mem_Alloc_00580ED0(sizeof(CPedSpace));
    self->pedSpace = memory ? CPedSpace_CPedSpace_004A4E20((CPedSpace*)memory, self) : nullptr;

    self->scriptedAnimCallback = nullptr;
    self->actState = ACT_INITIAL;
    if (g_GameState_006D3834 == 1) {
        self->flags &= ~0x800u;  // no longer kept out of the entity grid
        CAutoPed_SetActive_0051DC00(self, 1);
    }
    if (self->classFlags == CLASS_HUNTER) {
        IncrementHunterCount_0056A5B0();
    }
    return self;
}
