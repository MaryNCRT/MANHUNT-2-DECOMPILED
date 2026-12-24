// CPlayer: combat stance near an enemy, putting down a carried body, target pitch, scoring and checking lock
// targets, fitting an execution victim into the space available, sneak QTE start, inventory restore, burn
// execution effects and gas pouring.
#include <float.h>
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAmmoWeaponTypeData.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CHunter.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/LinkedListIterator_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/QteGame_t.h"
#include "mh2/classes/SavedSlot_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/neo_Cylinder.h"

// Bits of CPlayer::playerFlags
enum : uint32_t {
    PLAYER_LOCKED_ON = 0x1,
    PLAYER_FLAG_40 = 0x40,  // (?) the pitch is moving to targetPitch
    PLAYER_CARRYING_BODY = 0x200000,
    PLAYER_LEDGE_CHECK = 0x10000000,  // (?) cleared when the player can move or something is close ahead
};

// Bits of CPed::pedFlags
enum : uint32_t {
    PED_FLAG_8 = 0x8,
    PED_FLAG_10 = 0x10,
    PED_FLAG_200 = 0x200,
    PED_FLAG_400 = 0x400,
    PED_FLAG_4000 = 0x4000,
    PED_FLAG_4000000 = 0x4000000,
    PED_FLAG_VISIBLE_TO_PLAYER = 0x8000000,  // (?)
};

enum : uint32_t {
    // Bits of CEntity::flags
    ENTITY_REMOVED_BITS = 0x6,
    ENTITY_FORCED_RENDER = 0x10,
    ENTITY_RENDERED_BITS = 0x11,
    ENTITY_FLAG_80 = 0x80,
    ENTITY_FLAG_200000 = 0x200000,
    ENTITY_FLAG_2000000 = 0x2000000,

    CLASS_PED_BITS = 0x7,  // all three set in CEntity::classFlags: a character
    CLASS_WEAPON = 0x3001,

    PED308_FLAG_1 = 0x1,
    ANIM_PLAYING = 0x2,
    TYPE_CUSTOM_GAS_CAN_TIME = 0x400000,  // (?) CTypeData::flags
};

enum : int32_t {
    TORSO_STATE_16 = 0x10,
    TORSO_STATE_17 = 0x11,

    BODYSTATE_STAND_0 = 0,
    BODYSTATE_STAND_1 = 1,
    BODYSTATE_TURN_2 = 2,
    BODYSTATE_TURN_3 = 3,
    BODYSTATE_MOVE_6 = 6,
    BODYSTATE_MOVE_7 = 7,
    BODYSTATE_USE = 0x30,
    BODYSTATE_3C = 0x3C,

    ANIM_POUR_GAS = 0xF4,
    ANIM_USE_DEADBODY_7A3 = 0x7A3,
    ANIM_USE_DEADBODY_7A4 = 0x7A4,

    BONE_CARRY_HAND = 0x3FD,
    BONE_CARRY_SHOULDER = 0x447,
    BONE_HEAD = 0x448,

    HIT_ENTITY = 8,          // ColResult_t::hitKind
    WEAPON_CLASS_AMMO = 3,
    COLLECTABLE_TYPE_7F = 0x7F,
    TRANSITION_SHAPE_6 = 6,
    EXECUTION_TYPE_16 = 0x16,  // EnvironmentalExecution::executionType, burns the victim's head (?)
    EVENT_SNEAK_QTE_STARTED = 0x65,
    SOUND_BODY_DOWN = 0x19,
    SOUND_POUR_GAS = 0x1B,
    NUM_SAVED_SLOTS = 6,
};

static const float SMALLEST_FIT_RADIUS = 0.5f;

extern "C" {
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x007AEAE0 eax(ecx)
int32_t CWeaponData_t_IsMeleeType_007AEAE0(CWeapon* self);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004DE2E0 eax(ecx,s0,s1)
int32_t ColSphere_t_FindEntityHits_004DE2E0(ColSphere_t* self, uint32_t skipClasses, int32_t boundsOnly);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D6730 eax(ecx,s0)
int32_t ColLine_t_TestLineClear_004D6730(ColLine_t* self, uint32_t mask);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x0048D470 void(ecx)
void CPedBodyAnim_t_SetStateDeadcarryStand_0048D470(CPedBodyAnim_t* self);
// @abi 0x0048D480 void(ecx)
void CPedBodyAnim_t_SetStateDeadcarryTurn_0048D480(CPedBodyAnim_t* self);
// @abi 0x0048D490 void(ecx)
void CPedBodyAnim_t_SetStateDeadcarryMove_0048D490(CPedBodyAnim_t* self);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t a1);
// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);
// @abi 0x004ADEE0 eax(ecx,s0)
Matrix* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float degrees);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x004E3B20 void(ecx,s0,s1,s2:b)
void CEntity_FindSafePosition_004E3B20(CEntity* self, CEntity* carrier, Matrix* matrix, bool useSphere);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0057EF20 void(ecx,s0)
void Matrix_Orthonormalise_0057EF20(Matrix* self, const Matrix* source);
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x004A5E80 void(ecx,s0)
void CPedSpace_AddNearbyEntity_004A5E80(CPedSpace* self, void* entity);
// @abi 0x0048D0A0 void(ecx,s0,s1)
void CPedBodyAnim_t_SetStateUseDeadbody2_0048D0A0(CPedBodyAnim_t* self, int32_t quick, int32_t isGas);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, void* source, int32_t a3, int32_t a4);
// @abi 0x0051D8F0 st0(ecx)
float CAutoPed_LandAndReacquireNode_0051D8F0(CAutoPed* self);
// @abi 0x004F7EC0 eax(ecx)
int32_t CPed_CanMove_004F7EC0(CPed* self);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x004D6660 eax(ecx)
int32_t ColLine_t_TestAnything_004D6660(ColLine_t* self);
// @abi 0x005994B0 st0(ecx)
float CPlayer_GetDefaultPitch_005994B0(CPlayer* self);
// @abi 0x004903F0 eax(ecx)
int32_t CPedBodyAnim_t_IsSneakRunning_004903F0(CPedBodyAnim_t* self);
// @abi 0x00420370 eax(ecx)
int32_t CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const Vec4* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x005A2660 void(ecx,s0,s1,s2)
void CPlayer_GetAimPoint_005A2660(CPlayer* self, CPed* target, Vec4* point, int32_t lockedWithFirearm);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x004F9260 al(ecx,s0,s1)
uint8_t CPed_IsTransitionShapeBlockedAt_004F9260(CPed* self, word_t shape, Matrix* matrix);
// @abi 0x004DB640 eax(ecx,s0)
ColSphere_t* ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, word_t index);
// @abi 0x004D0FF0 void(ecx)
void CColData_InvalidateTransforms_004D0FF0(CColData* self);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x0059F000 al(ecx)
bool CPlayer_ResolvePlacementContacts_0059F000(CPlayer* self);
// @abi 0x0059F320 al(ecx)
bool CPlayer_ResolvePlacementPair_0059F320(CPlayer* self);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec4* self);
// @abi 0x004FAF20 void(ecx,s0)
void CPed_SetHeadingFromMatrix_004FAF20(CPed* self, const Matrix* matrix);
// @abi 0x004D0DF0 void(ecx,s0)
void CColData_SetMatrix_004D0DF0(CColData* self, Matrix* matrix);
// @abi 0x004D2FB0 void(ecx)
void CColData_SavePreviousPosition_004D2FB0(CColData* self);
// @abi 0x0059A0C0 st0()
float CPlayer_GetQteParam_0059A0C0();
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x005973B0 void(ecx)
void QteGame_t_Start_005973B0(QteGame_t* self);
// @abi 0x005974C0 void(s0)
void QteGame_t_ShowHudElements_005974C0(int32_t visible);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0059A560 eax(ecx,s0)
CCollectable* CPlayer_GiveItem_0059A560(CPlayer* self, const String_t* typeName);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(CWeapon* self);
// @abi 0x006037C0 void(ecx,s0)
void CAmmoWeapon_SetTotalAmmo_006037C0(CAmmoWeapon* self, uint32_t ammo);
// @abi 0x005BC300 eax(ecx,s0)
Clump_t* ModelList_t_CloneByName_005BC300(ModelList_t* self, const char* name);
// @abi 0x0054C200 void()
void Sub_0054C200();
// @abi 0x00599D50 void(ecx,s0)
void CPlayer_SwitchToBestWeapon_00599D50(CPlayer* self, int32_t a1);
// @abi 0x00599F20 al(s0)
bool GetTimeSince_00599F20(float* seconds);
// @abi 0x0057A3E0 eax(ecx,s0)
FxSystemBP_t* FxManager_t_FindFxSystemBP_0057A3E0(FxManager_t* self, const char* name);
// @abi 0x0057A980 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystemFromBPAtPos_0057A980(FxManager_t* self, FxSystemBP_t* blueprint,
                                                           const Vec4* position, word_t a3, word_t a4);
// @abi 0x0057B360 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystemAtPos_0057B360(FxManager_t* self, const char* name, const Vec4* position,
                                                     word_t a3, word_t a4);
// @abi 0x0057C810 void(ecx)
void FxSystem_t_PlayAndKill_0057C810(FxSystem_t* self);
// @abi 0x0057C8C0 void(ecx)
void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self);
// @abi 0x00520710 void(ecx)
void CHunter_StartHeadBurn_00520710(CHunter* self);
// @abi 0x00584330 al(ecx,s0)
bool Cylinder_ContainsPoint_00584330(neo_Cylinder* self, const Vec4* point);
// @abi 0x00421390 void(ecx)
void AdvanceIterator_00421390(LinkedListIterator_t* self);
// @abi 0x004FE900 void(ecx,s0)
void CPed_SetVisible_004FE900(CPed* self, int32_t visible);
// @abi 0x00528980 void(ecx)
void CCollectable_UpdateHolstered_00528980(CCollectable* self);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x004E20E0 void(ecx)
void CEntity_UpdateAnimation_004E20E0(CEntity* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x00598020 eax()
int32_t IsPlayerSpottedOrHudBlinking_00598020();
// @abi 0x0059B980 al(ecx,s0)
bool CPlayer_IsLineClear_0059B980(CPlayer* self, CPed* other);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x005A0AD0 void(s0,s1)
void CreateGasPuddle_005A0AD0(const Vec4* position, float heading);
// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0059EBA0 eax(ecx,s0,s1,s2)
Vec4* CPlayer_GetExecutionOffset_0059EBA0(CPlayer* self, Vec4* offset, word_t a2, word_t a3);
// @abi 0x0059EC40 void(ecx,s0,s1)
void CPlayer_CreatePlacementCollision_0059EC40(CPlayer* self, const Vec4* offset, Matrix* matrix);
// @abi 0x0059F9A0 al(ecx)
bool CPlayer_FitPlacement_0059F9A0(CPlayer* self);
// @abi 0x0059EFA0 void(ecx)
void CPlayer_DestroyPlacementCollision_0059EFA0(CPlayer* self);
}

extern "C" {
extern int32_t g_FrameCounter_00697ED4;
extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_AxisZ_006B3238;
extern float g_GunBlockedSearchRadius_006D0270;  // 6
extern ColResult_t** g_QueryResults_00705268;
extern int32_t g_QueryResultCount_0070526C;
extern float g_GroundProbeLength_00698C7C;        // 1
extern float g_MinTargetPitch_006D028C;    // -15
extern float g_MaxTargetPitch_006D0290;    // 45
extern float g_TargetAngleWeight_006CFCA4;  // 0.1 metres per degree
extern uint8_t g_Unknown_0076E5EB;
extern int32_t g_CutsceneRunning_0078D584;  // (?) switches the nearest enemy search off
extern QteGame_t g_QteGame_0076DFD0;
extern SavedSlot_t g_SavedInventory_0076E460[NUM_SAVED_SLOTS];
extern ModelList_t g_ModelList_006ECE38;
extern ModelList_t g_LevelModels_007575B4;
extern FxManager_t g_FxManager_0076BF38;
extern PtrList_t g_Hunters_00758834;
extern uint8_t g_AiSoundManager_006E4B28[];
extern float g_InViewCosine_0076EA74;
extern float g_InViewDistanceSq_0076EA78;
extern uint8_t g_AlwaysFindTargetInView_006D02CC;  // (?)
}

static inline Frame_t* RootFrame(const CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame;
}

static inline Matrix* LocalMatrix(const CEntity* entity)
{
    return &RootFrame(entity)->local;
}

// Rows of a matrix: 0 right, 1 up, 2 forward, 3 position.
static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

static inline Vec4* Forward(const CEntity* entity)
{
    return Row(LocalMatrix(entity), 2);
}

static inline Vec4* Position(const CEntity* entity)
{
    return Row(LocalMatrix(entity), 3);
}

static inline bool IsNearZero(const Vec4& v)
{
    return __builtin_fabsf(v.x) <= 1e-5f && __builtin_fabsf(v.y) <= 1e-5f && __builtin_fabsf(v.z) <= 1e-5f;
}

static inline void ForceRenderThisFrame(CEntity* entity, uint32_t flags)
{
    entity->flags |= flags;
    entity->forcedRenderFrame = g_FrameCounter_00697ED4;
}

// Takes the next hunter off the global list's own cursor.
static inline CPed* NextHunter()
{
    PtrListNode_t* node = g_Hunters_00758834.cursor;
    if (!node) {
        return nullptr;
    }
    CPed* hunter = (CPed*)node->data;
    g_Hunters_00758834.cursor = node->next;
    return hunter;
}

// With a melee weapon in hand, starts the combat stance timer while a ped that targets the player is locked on
// or near with nothing between the two heads, and stops it when the player moves. The name does not fit (?).
// @fn 0x0059C000 void(ecx)
extern "C" void CPlayer_UpdateGunBlocked_0059C000(CPlayer* self)
{
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    int32_t torsoState = self->m_pTorsoAnim->m_state;
    if (torsoState == TORSO_STATE_17 || torsoState == TORSO_STATE_16) {
        return;
    }
    if (!item || item->classFlags != CLASS_WEAPON) {
        return;
    }
    CWeapon* weapon = AT(CWeapon*, item, 0x204);
    if (!weapon || !CWeaponData_t_IsMeleeType_007AEAE0(weapon)) {
        return;
    }

    if ((self->playerFlags & PLAYER_LOCKED_ON) && self->target && ((CAutoPed*)self->target)->target == self) {
        CPed_SetCombatStanceTimer_00503280(self, 1);
        return;
    }
    if (CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim)) {
        CPed_SetCombatStanceTimer_00503280(self, 0);
        return;
    }

    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, Position(self), g_GunBlockedSearchRadius_006D0270);
    MarkIgnoreEntity_004D1040(self);
    ColSphere_t_FindEntityHits_004DE2E0((ColSphere_t*)&sphere, ~0x10u, 1);
    PopIgnoreEntity_004D1030();

    int32_t count = g_QueryResultCount_0070526C;
    for (int32_t i = 0; i < count; i++) {
        ColResult_t* hit = g_QueryResults_00705268[i];
        if (hit->hitKind != HIT_ENTITY) {
            continue;
        }
        CAutoPed* ped = (CAutoPed*)hit->entity;
        if (!ped || !(ped->flags & ENTITY_RENDERED_BITS) || (ped->pedFlags & PED_FLAG_10) ||
            (ped->flags308 & PED308_FLAG_1) || !(ped->health > 0.0f) || ped->target != self ||
            CPedBodyAnim_t_IsFallenOrDying_00427261(ped->m_pBodyAnim)) {
            continue;
        }
        Vec4 pedHead = *Row(GetSyncedMatrix_0044FB40(CPed_GetBoneNode_004F7E00(ped, BONE_HEAD)), 3);
        Vec4 ownHead = *Row(GetSyncedMatrix_0044FB40(CPed_GetBoneNode_004F7E00(self, BONE_HEAD)), 3);
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, &pedHead, &ownHead);
        if (ColLine_t_TestLineClear_004D6730(&line, 0xFFFBFFFE) == 0) {
            CPed_SetCombatStanceTimer_00503280(self, 1);
            return;
        }
    }
}

// Lets a carried body follow the player: its carry animation is kept in step with the player's and it is put
// on the shoulder bone, or turned to face the player while it is being picked up or put down.
// @fn 0x0059CDA0 void(ecx)
extern "C" void CPlayer_DropBody_0059CDA0(CPlayer* self)
{
    if (!(self->playerFlags & PLAYER_CARRYING_BODY)) {
        return;
    }
    ForceRenderThisFrame((CEntity*)self->carriedEntity, ENTITY_FLAG_200000 | ENTITY_FORCED_RENDER);
    ((CEntity*)self->carriedEntity)->visibleSector = self->visibleSector;

    CPed* body = (CPed*)self->carriedEntity;
    if ((body->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS && body->carryPartner) {
        CPed_SetPedFlag_004F95C0(body, PED_FLAG_4000000, 0);
        body->flags &= ~ENTITY_FLAG_80;
        if (body->deathTimer < 0.0f) {
            body->deathTimer = 60.0f;
        }

        int32_t bodyState = body->m_pBodyAnim->currentState;
        if (bodyState != BODYSTATE_3C) {
            int32_t ownState = self->m_pBodyAnim->currentState;
            if (bodyState != ownState) {
                bool changed = true;
                switch (ownState) {
                case BODYSTATE_STAND_0:
                case BODYSTATE_STAND_1:
                case BODYSTATE_USE:
                    CPedBodyAnim_t_SetStateDeadcarryStand_0048D470(body->m_pBodyAnim);
                    break;
                case BODYSTATE_TURN_2:
                case BODYSTATE_TURN_3:
                    CPedBodyAnim_t_SetStateDeadcarryTurn_0048D480(body->m_pBodyAnim);
                    break;
                case BODYSTATE_MOVE_6:
                case BODYSTATE_MOVE_7:
                    CPedBodyAnim_t_SetStateDeadcarryMove_0048D490(body->m_pBodyAnim);
                    break;
                default:
                    changed = false;
                    break;
                }
                if (changed) {
                    CPedBodyAnim_t_ChangeState_0048E970(body->m_pBodyAnim, 0);
                }
                CPedBodyAnim_t_Update_00410BA9(body->m_pBodyAnim);
                CEntityAnim_Update_004033CC(body->entityAnim, body);
            }
        }

        CPedBodyAnim_t* ownAnim = self->m_pBodyAnim;
        int32_t useAnim = ownAnim->animIds[BODYSTATE_USE];
        if (ownAnim->currentState == BODYSTATE_USE &&
            (useAnim == ANIM_USE_DEADBODY_7A3 || useAnim == ANIM_USE_DEADBODY_7A4)) {
            body = (CPed*)self->carriedEntity;
            if (body->carryPartner) {
                Matrix_t_operatorAssign_004ADEE0(LocalMatrix(body), LocalMatrix(self));
                Matrix_Rotate_0057F6A0(LocalMatrix((CEntity*)self->carriedEntity), &g_AxisY_006B3228, 180.0f);
            }
        } else {
            Frame_t* shoulder = CPed_GetBoneNode_004F7E00(self, BONE_CARRY_SHOULDER);
            if (shoulder->root->dirty) {
                Frame_t_UpdateIfDirty_005C0880(shoulder);
            }
            Matrix_t_operatorAssign_004ADEE0(LocalMatrix((CEntity*)self->carriedEntity), &shoulder->world);
        }
        CallThis<void>(VFUNC(self->carriedEntity, 0x50), self->carriedEntity, 0);  // SetVisible (?)
    }
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_4000, 1);
}

// Puts the carried entity on the ground in front of the player, upright and lying along the player's right.
// @fn 0x0059CFB0 void(ecx)
extern "C" void CPlayer_PlaceCarriedEntity_0059CFB0(CPlayer* self)
{
    CEntity* carried = (CEntity*)self->carriedEntity;
    CEntity_FindSafePosition_004E3B20(carried, self, LocalMatrix(carried), false);

    Matrix* matrix = LocalMatrix((CEntity*)self->carriedEntity);
    *Row(matrix, 1) = g_AxisY_006B3228;
    *Row(matrix, 2) = *Row(LocalMatrix(self), 0);
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&right, Row(matrix, 1), Row(matrix, 2));
    matrix = LocalMatrix((CEntity*)self->carriedEntity);
    *Row(matrix, 0) = right;
    Matrix_Orthonormalise_0057EF20(matrix, matrix);

    carried = (CEntity*)self->carriedEntity;
    CallThis<void>(VFUNC(carried, 0x40), carried, LocalMatrix(carried));
    CEntity_SetDynamic_004E60D0((CEntity*)self->carriedEntity);
    CPedSpace_AddNearbyEntity_004A5E80(self->pedSpace, self->carriedEntity);
    CPedBodyAnim_t_SetStateUseDeadbody2_0048D0A0(self->m_pBodyAnim, 1, 1);
    cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, SOUND_BODY_DOWN, self, 1, 1);
}

// Gives what landing returned, or 0. Also clears player flag 0x10000000 once the player can move, or when there
// is ground just below the point half a stick length ahead. (?) The name does not describe this well.
// @fn 0x0059D1E0 st0(ecx)
extern "C" float CPlayer_GetMoveSpeed_0059D1E0(CPlayer* self)
{
    float result = 0.0f;
    if (self->pedFlags & PED_FLAG_8) {
        result = CAutoPed_LandAndReacquireNode_0051D8F0(self);
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
    }
    if (!(self->playerFlags & PLAYER_LEDGE_CHECK)) {
        return result;
    }
    if (CPed_CanMove_004F7EC0(self)) {
        self->playerFlags &= ~PLAYER_LEDGE_CHECK;
        return result;
    }

    Vec4 stick = {-self->moveX, 0.0f, self->moveY, 0.0f};
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&direction, &stick, LocalMatrix(self));
    Vec4 ahead = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&ahead, &direction, 0.5f);
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, Position(self), &ahead);
    Vec4 down = {0.0f, -g_GroundProbeLength_00698C7C, 0.0f, 0.0f};
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &start, &down);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    if (ColLine_t_TestAnything_004D6660(&line)) {
        self->playerFlags &= ~PLAYER_LEDGE_CHECK;
    }
    return result;
}

// Sets the pitch the view moves to, FLT_MAX for the default one, and how fast it moves there.
// @fn 0x0059D690 void(ecx,s0)
extern "C" void CPlayer_SetTargetPitch_0059D690(CPlayer* self, float pitch)
{
    if (self->pedFlags & PED_FLAG_200) {
        return;
    }
    self->playerFlags |= PLAYER_FLAG_40;
    if (pitch == FLT_MAX) {
        pitch = CPlayer_GetDefaultPitch_005994B0(self);
    }
    self->targetPitch = pitch;
    if (self->targetPitch < g_MinTargetPitch_006D028C) {
        self->targetPitch = g_MinTargetPitch_006D028C;
    } else if (self->targetPitch > g_MaxTargetPitch_006D0290) {
        self->targetPitch = g_MaxTargetPitch_006D0290;
    }

    if (CPedBodyAnim_t_IsSneakRunning_004903F0(self->m_pBodyAnim) ||
        CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(self->m_pBodyAnim)) {
        self->pitchSpeed = 500.0f;
    } else if (CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) ||
               CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim)) {
        self->pitchSpeed = 700.0f;
    } else {
        self->pitchSpeed = 300.0f;
    }
}

// How good a lock target a ped is, lower is better: its distance plus a weight per degree off the player's
// forward direction.
// @fn 0x0059D780 st0(ecx,s0)
extern "C" float CPlayer_ScoreTarget_0059D780(CPlayer* self, CPed* target)
{
    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toTarget, Position(target), Position(self));
    float distance = Vec3_Length_0060DA40(&toTarget);
    if (!IsNearZero(toTarget)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(&toTarget));
        Vec3_Scale_0060D860(&toTarget, &toTarget, scale);
    }

    float cosine = Vec3_Dot_0060D8E0(Forward(self), &toTarget);
    if (cosine < -1.0f) {
        cosine = -1.0f;
    } else if (cosine > 1.0f) {
        cosine = 1.0f;
    }
    float degrees = (float)((double)ACos_004226E0(cosine) * 180.0 / (double)3.1415927f);
    return (float)((double)degrees * g_TargetAngleWeight_006CFCA4 + distance);
}

// Is the target within the current weapon's lock range, measured between the two aim points? There are two
// ranges; useFirstRange picks one, and margin is added to it.
// @fn 0x0059D8D0 eax(ecx,s0,s1,s2)
extern "C" int32_t CPlayer_CanSeeTarget_0059D8D0(CPlayer* self, CPed* target, int32_t useFirstRange, float margin)
{
    if (!AT(uint8_t, target, 0xEFC)) {
        return 0;
    }
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (((CCollectableTypeData*)item->typeData)->collectableType == COLLECTABLE_TYPE_7F) {
        return 0;
    }
    item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    CWeapon* weapon = AT(CWeapon*, item, 0x204);
    CAmmoWeaponTypeData* weaponType = (CAmmoWeaponTypeData*)weapon->typeData;

    Vec4 ownPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 targetPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    CPlayer_GetAimPoint_005A2660(self, self, &ownPoint, 0);
    // The flag is only set while the target's aim point is worked out.
    int32_t wasVisible = (target->pedFlags & PED_FLAG_VISIBLE_TO_PLAYER) == PED_FLAG_VISIBLE_TO_PLAYER;
    CPed_SetPedFlag_004F95C0(target, PED_FLAG_VISIBLE_TO_PLAYER, 1);
    CPlayer_GetAimPoint_005A2660(self, target, &targetPoint, 1);
    CPed_SetPedFlag_004F95C0(target, PED_FLAG_VISIBLE_TO_PLAYER, wasVisible);

    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, &targetPoint, &ownPoint);
    float range = weaponType->lockonTargetRanges[useFirstRange ? 0 : 1];
    if ((double)range + margin > Vec3_Length_0060DA40(&difference)) {
        return 1;
    }
    g_Unknown_0076E5EB = 0;
    return 0;
}

// std::vector element with the library's range check.
static inline CPed* NearbyPed(const CPedSpace* space, uint32_t index)
{
    CPed** begin = (CPed**)space->pedsBegin;
    if (!begin || index >= (uint32_t)((CPed**)space->pedsEnd - begin)) {
        _invalid_parameter_noinfo_00618954();
    }
    return ((CPed**)space->pedsBegin)[index];
}

// Makes the nearest living ped in front of the player its CAutoPed target and stores the distance squared.
// @fn 0x0059DCC0 void(ecx)
extern "C" void CPlayer_UpdateNearestEnemyInFront_0059DCC0(CPlayer* self)
{
    if ((self->autoPedFlags & 3) || g_CutsceneRunning_0078D584) {
        self->CAutoPed::target = nullptr;
        return;
    }

    Vec4 toPed = {0.0f, 0.0f, 0.0f, 0.0f};
    CPed* nearest = nullptr;
    float nearestDistanceSq = FLT_MAX;
    for (uint32_t i = 0;; i++) {
        const CPedSpace* space = self->pedSpace;
        CPed** begin = (CPed**)space->pedsBegin;
        if (!begin || i >= (uint32_t)((CPed**)space->pedsEnd - begin)) {
            break;
        }
        CPed* ped = NearbyPed(space, i);
        if ((ped->flags & ENTITY_REMOVED_BITS) || ped->health <= 0.0f || !(ped->flags & ENTITY_RENDERED_BITS) ||
            (ped->pedFlags & PED_FLAG_10) || (ped->flags308 & PED308_FLAG_1)) {
            continue;
        }
        Vec3_Sub_0060D830(&toPed, Position(ped), Position(self));
        float distanceSq = Vec3_LengthSquared_0060DA30(&toPed);
        if (nearestDistanceSq > distanceSq && Vec3_Dot_0060D8E0(&toPed, Forward(self)) > 0.0f) {
            nearestDistanceSq = distanceSq;
            nearest = ped;
        }
    }
    self->CAutoPed::target = (CAutoPed*)nearest;
    self->targetDistance = nearestDistanceSq;
}

// Would the player fit everywhere from a position to 1.5 along a direction? Tests every half unit.
// @fn 0x0059EA10 al(ecx,s0,s1)
extern "C" bool CPlayer_IsSpaceClear_0059EA10(CPlayer* self, const Vec4* position, const Vec4* direction)
{
    Matrix matrix;
    *Row(&matrix, 3) = *position;
    *Row(&matrix, 2) = *direction;
    *Row(&matrix, 1) = g_AxisY_006B3228;
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&right, Row(&matrix, 1), Row(&matrix, 2));
    *Row(&matrix, 0) = right;

    float distance = 0.0f;
    do {
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&offset, direction, distance);
        Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&point, position, &offset);
        *Row(&matrix, 3) = point;
        if (CPed_IsTransitionShapeBlockedAt_004F9260(self, TRANSITION_SHAPE_6, &matrix)) {
            return false;
        }
        distance = (float)(distance + 0.5);
    } while (distance <= 1.59f);
    return true;
}

static inline void ShrinkSphere(ColSphere_t* sphere)
{
    float radius = (float)((double)sphere->radius - 0.1f);
    sphere->radius = radius;
    sphere->radiusSq = (float)((double)radius * radius);
}

// Shrinks the first placement sphere until its contacts can be resolved; false if it gets too small.
// @fn 0x0059F250 al(ecx)
extern "C" bool CPlayer_FitFirstSphere_0059F250(CPlayer* self)
{
    ColSphere_t* sphere = ColSphereList_t_GetSphere_004DB640(self->placementColData->archetype->spheres, 0);
    ColSphere_t* worldSphere = ColSphereList_t_GetSphere_004DB640(self->placementColData->instance->spheres, 0);
    CColData_InvalidateTransforms_004D0FF0(self->placementColData);
    CColData_UpdateFromMatrix_004D1FE0(self->placementColData);
    while (sphere->radius > SMALLEST_FIT_RADIUS) {
        if (CPlayer_ResolvePlacementContacts_0059F000(self)) {
            return true;
        }
        ShrinkSphere(sphere);
        ShrinkSphere(worldSphere);
        CColData_InvalidateTransforms_004D0FF0(self->placementColData);
        CColData_UpdateFromMatrix_004D1FE0(self->placementColData);
    }
    return false;
}

// The same for the second and third placement spheres together.
// @fn 0x0059F860 al(ecx)
extern "C" bool CPlayer_FitOtherSpheres_0059F860(CPlayer* self)
{
    ColSphere_t* second = ColSphereList_t_GetSphere_004DB640(self->placementColData->archetype->spheres, 1);
    ColSphere_t* worldSecond = ColSphereList_t_GetSphere_004DB640(self->placementColData->instance->spheres, 1);
    ColSphere_t* third = ColSphereList_t_GetSphere_004DB640(self->placementColData->archetype->spheres, 2);
    ColSphere_t* worldThird = ColSphereList_t_GetSphere_004DB640(self->placementColData->instance->spheres, 2);
    CColData_InvalidateTransforms_004D0FF0(self->placementColData);
    CColData_UpdateFromMatrix_004D1FE0(self->placementColData);
    while (second->radius > SMALLEST_FIT_RADIUS) {
        if (CPlayer_ResolvePlacementPair_0059F320(self)) {
            return true;
        }
        ShrinkSphere(second);
        ShrinkSphere(worldSecond);
        ShrinkSphere(third);
        ShrinkSphere(worldThird);
        CColData_InvalidateTransforms_004D0FF0(self->placementColData);
        CColData_UpdateFromMatrix_004D1FE0(self->placementColData);
    }
    return false;
}

// Moves the execution target to the place found for it, upright, and the player to one unit behind it.
// @fn 0x0059F9C0 void(ecx)
extern "C" void CPlayer_ApplyPlacement_0059F9C0(CPlayer* self)
{
    Vec4* direction = &AT(Vec4, self, 0x1314);  // placeDirection
    if (!Vec3IsZero_0041A300(direction)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(direction));
        Vec3_Scale_0060D860(direction, direction, scale);
    }

    Matrix* matrix = LocalMatrix((CEntity*)self->executionTarget);
    *Row(matrix, 3) = AT(Vec4, self, 0x1304);  // placePosition
    *Row(matrix, 2) = *direction;
    *Row(matrix, 1) = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&right, Row(matrix, 1), direction);
    CPed* victim = (CPed*)self->executionTarget;
    *Row(LocalMatrix(victim), 0) = right;
    CColData_UpdateFromMatrix_004D1FE0((CColData*)victim->collisionObject);
    CPed_SetHeadingFromMatrix_004FAF20((CPed*)self->executionTarget, nullptr);

    Matrix_t_operatorAssign_004ADEE0(LocalMatrix(self), LocalMatrix((CEntity*)self->executionTarget));
    Vec4 behind = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&behind, Position(self), Forward(self));
    *Position(self) = behind;
    CColData_SetMatrix_004D0DF0((CColData*)self->collisionObject, LocalMatrix(self));
    CColData_UpdateFromMatrix_004D1FE0((CColData*)self->collisionObject);
    CPed_SetHeadingFromMatrix_004FAF20(self, nullptr);
    CallThis<void>(VFUNC(self->physics, 0x28), self->physics);
    CColData_SavePreviousPosition_004D2FB0((CColData*)self->collisionObject);
}

// Starts the sneak attack's button game with random targets, or only shows its display when active is not 1.
// The flag goes to the ped that is attacked, not to the player. The node is only stored.
// @fn 0x0059FF40 void(ecx,s0:b,s1,s2)
extern "C" void CPlayer_StartSneakQte_0059FF40(CPlayer* self, uint8_t active, CAutoPed* ped, void* node)
{
    AT(uint8_t, self, 0x1350) = active;  // qteActive
    self->qtePed = ped;
    AT(void*, self, 0x1370) = node;
    CPed_SetPedFlag_004F95C0(ped, PED_FLAG_400, 1);
    if (AT(uint8_t, self, 0x1350) != 1) {
        QteGame_t_ShowHudElements_005974C0(1);
        return;
    }

    AT(float, self, 0x1358) = CPlayer_GetQteParam_0059A0C0();
    // The original scales a 31-bit random number down to nothing here, so this is always 2.
    self->qteTimeLeft = (float)(int32_t)(((uint32_t)Random_00401000() >> 31) + 2);
    AT(uint8_t, self, 0x1351) = 0;
    uint32_t side = 0;
    if (self->sneakQteCount == 1) {
        side = Random_00401000() & 1;
    }
    // Each target is one of four on one side; the sides alternate.
    for (int32_t i = 0; i < self->sneakQteCount; i++) {
        uint32_t choice = (uint32_t)(((uint64_t)(uint32_t)Random_00401000() * 4) >> 31);
        AT(uint32_t, self, 0x1360 + i * 4) = choice + side * 4;
        AT(uint8_t, self, 0x1368 + i) = 0;
        side ^= 1;
    }
    TriggerEntityEvent_005DFCC0(self, EVENT_SNEAK_QTE_STARTED);
    QteGame_t_Start_005973B0(&g_QteGame_0076DFD0);
}

// Gives the player back the items saved by SaveInventory, with their ammo and, for a carried head, its model.
// @fn 0x005A0DC0 void(ecx)
extern "C" void CPlayer_RestoreInventory_005A0DC0(CPlayer* self)
{
    for (SavedSlot_t& slot : g_SavedInventory_0076E460) {
        if (!AT(uint8_t, &slot, 0x34)) {  // slot not used
            continue;
        }
        String_t itemName;
        String_t_String_t_005FDE50(&itemName, slot.itemName);
        CCollectable* item = CPlayer_GiveItem_0059A560(self, &itemName);
        if (item) {
            if (item->classFlags == CLASS_WEAPON) {
                CWeapon* weapon = AT(CWeapon*, item, 0x204);
                if ((int32_t)CWeapon_GetClass_00603490(weapon) == WEAPON_CLASS_AMMO) {
                    CAmmoWeapon_SetTotalAmmo_006037C0((CAmmoWeapon*)weapon, slot.ammo);
                }
            }
            String_t headName;
            String_t_String_t_005FDE50(&headName, slot.headName);
            if (headName.length != 0) {
                Clump_t* clump = ModelList_t_CloneByName_005BC300(&g_ModelList_006ECE38, headName.text);
                if (!clump) {
                    clump = ModelList_t_CloneByName_005BC300(&g_LevelModels_007575B4, headName.text);
                }
                if (clump) {
                    CallThis<void>(VFUNC(item, 0xC), item, clump);  // SetClump (?)
                }
            }
            String_t_Dtor_005FDB40(&headName);
        }
        String_t_Dtor_005FDB40(&itemName);
    }
    Sub_0054C200();
    CPlayer_SwitchToBestWeapon_00599D50(self, 1);
}

// Environmental executions that burn: from one second on, starts the fire and the victim's burning head, then
// kills every other hunter that stands in the execution's area.
// @fn 0x005A1590 void(ecx)
extern "C" void CPlayer_UpdateBurnExecutionFx_005A1590(CPlayer* self)
{
    float seconds;
    if (!GetTimeSince_00599F20(&seconds)) {
        return;
    }
    CHunter* victim = (CHunter*)self->executionTarget;
    if (!victim || !victim->envExecution) {
        return;
    }
    if (!CallThis<bool>(VFUNC(victim->envExecution, 0x74), victim->envExecution)) {
        if (victim->envExecution->executionType == EXECUTION_TYPE_16 && seconds >= 1.0f) {
            CHunter_StartHeadBurn_00520710(victim);
        }
        return;
    }
    if (!(seconds >= 1.0f)) {
        return;
    }

    if (AT(uint8_t, self, 0x1105)) {  // the fire has not been started yet
        FxSystemBP_t* blueprint = FxManager_t_FindFxSystemBP_0057A3E0(&g_FxManager_0076BF38, "burn08");
        if (blueprint) {
            FxSystem_t* fire = FxManager_t_CreateFxSystemFromBPAtPos_0057A980(&g_FxManager_0076BF38, blueprint,
                                                                              Position(victim->envExecution), 0, 0);
            AT(FxSystem_t*, self, 0x10F4) = fire;
            if (fire) {
                FxSystem_t_PlayAndKill_0057C810(fire);
            }
        }
        CHunter_StartHeadBurn_00520710(victim);
        AT(uint8_t, self, 0x1105) = 0;
        return;
    }

    EnvironmentalExecution* execution = victim->envExecution;
    LinkedListIterator_t it;
    it.list = (LinkedList_t*)&g_Hunters_00758834;
    it.current = (LinkedListNode_t*)g_Hunters_00758834.head;
    it.prev = nullptr;
    it.next = nullptr;
    while (it.current) {
        CHunter* hunter = (CHunter*)it.current->data;
        if (hunter != victim && !(hunter->flags & ENTITY_FLAG_2000000) &&
            Cylinder_ContainsPoint_00584330((neo_Cylinder*)execution->area, Position(hunter))) {
            FxSystem_t* flame = FxManager_t_CreateFxSystemAtPos_0057B360(&g_FxManager_0076BF38, "BURNFLA",
                                                                         Position(hunter), 0, 0);
            if (flame) {
                FxSystem_t_PlayAndKill2_0057C8C0(flame);
            }
            CHunter_StartHeadBurn_00520710(hunter);
            CallThis<void>(VFUNC(hunter, 0x58), hunter, 1);  // Die (?)
        }
        AdvanceIterator_00421390(&it);
    }
}

// Shows or hides the player with the holstered items and whatever is carried: a carried object is put in the
// hand, turned and offset unless it has an animation of its own. A carried body is left to DropBody.
// @fn 0x005A1730 void(ecx,s0)
extern "C" void CPlayer_SetVisible_005A1730(CPlayer* self, int32_t visible)
{
    CPed_SetVisible_004FE900(self, visible);
    for (uint32_t i = 0; i < ((CInventory*)self->inventory)->numSlots; i++) {
        CCollectable* item = (CCollectable*)((CInventory*)self->inventory)->slots[i];
        if (item && item != CCharacter_GetCurrentInventoryItem_00421A6F(self)) {
            ForceRenderThisFrame(item, ENTITY_FORCED_RENDER);
            CCollectable_UpdateHolstered_00528980(item);
            CallThis<void>(VFUNC(item, 0x50), item, visible);
        }
    }

    if ((self->playerFlags & PLAYER_CARRYING_BODY) &&
        (((CEntity*)self->carriedEntity)->classFlags & CLASS_PED_BITS) != CLASS_PED_BITS) {
        Frame_t* hand = CPed_GetBoneNode_004F7E00(self, BONE_CARRY_HAND);
        if (hand->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(hand);
        }
        Vec4 offset = {-0.042f, -0.699f, -0.0412f, 0.0f};
        ForceRenderThisFrame((CEntity*)self->carriedEntity, ENTITY_FORCED_RENDER);
        Matrix* matrix = LocalMatrix((CEntity*)self->carriedEntity);
        Matrix_Assign_0057E6F0(matrix, &hand->world);
        if (!((CEntity*)self->carriedEntity)->currentAnim) {
            Matrix_Rotate_0057F6A0(matrix, &g_AxisZ_006B3238, 90.0f);
            Vec3_RotateBy_00580390(Row(matrix, 3), &offset, matrix);
            Vec3_Add_0060D800(Row(matrix, 3), Row(matrix, 3), Row(&hand->world, 3));
        } else {
            *Row(matrix, 3) = *Row(&hand->world, 3);
        }
        CEntity_UpdateAnimation_004E20E0((CEntity*)self->carriedEntity);
        Frame_t_MarkDirty_005C0820(RootFrame((CEntity*)self->carriedEntity));
        CallThis<void>(VFUNC(self->carriedEntity, 0x50), self->carriedEntity, visible);
    }
    CPlayer_DropBody_0059CDA0(self);
}

// While the player is spotted: is there a living hunter in front, near enough and with a clear line? With
// onlyAware set only hunters whose perception flags are not all clear count (?); without it the player
// must also be locked on in lock mode 0, or the global switch be set.
// @fn 0x005A18D0 al(ecx,s0:b)
extern "C" bool CPlayer_FindTargetInView_005A18D0(CPlayer* self, bool onlyAware)
{
    Vec4 toHunter = {0.0f, 0.0f, 0.0f, 0.0f};
    bool lockedOn = (self->playerFlags & PLAYER_LOCKED_ON) && self->lockMode == 0;
    float minCosine = g_InViewCosine_0076EA74;
    float maxDistanceSq = g_InViewDistanceSq_0076EA78;
    if (!(uint8_t)IsPlayerSpottedOrHudBlinking_00598020()) {
        return false;
    }
    if (!onlyAware && !lockedOn && !g_AlwaysFindTargetInView_006D02CC) {
        return false;
    }

    g_Hunters_00758834.cursor = g_Hunters_00758834.head;
    while (CPed* hunter = NextHunter()) {
        if ((hunter->pedFlags & PED_FLAG_10) || (hunter->flags308 & PED308_FLAG_1) ||
            (hunter->pedFlags & PED_FLAG_4000000) || !(hunter->health > 0.0f) ||
            CPedBodyAnim_t_IsFallenOrDying_00427261(hunter->m_pBodyAnim)) {
            continue;
        }
        if (onlyAware && !(AT(uint8_t, ((CAutoPed*)hunter)->perception, 0xC) & 7)) {
            continue;
        }
        if (!CPlayer_IsLineClear_0059B980(self, hunter)) {
            continue;
        }
        Vec3_Sub_0060D830(&toHunter, Position(hunter), Position(self));
        if (!(maxDistanceSq > Vec3_LengthSquared_0060DA30(&toHunter))) {
            continue;
        }
        Vec3Normalise_0041A840(&toHunter);
        if (minCosine < Vec3_Dot_0060D8E0(&toHunter, Forward(self))) {
            return true;
        }
    }
    return false;
}

// Pouring from a gas can: makes the noise once the animation's time has reached 0.9 and leaves a puddle once the
// can's creation time has passed. Ends when the animation is replaced.
// @fn 0x005A3170 void(ecx)
extern "C" void CPlayer_UpdateGasPouring_005A3170(CPlayer* self)
{
    if (!self->gasPouring) {
        return;
    }
    CPedBodyAnim_t* anim = self->m_pBodyAnim;
    if (anim->animIds[anim->currentState] == ANIM_POUR_GAS) {
        if (!(((CAnimBlendAssociation*)anim->m_pCurAnim)->flags & ANIM_PLAYING)) {
            CPedBodyAnim_t_SetStateStand1_0048DC10(anim, 9);
            return;
        }
        CEntity* gasCan = (CEntity*)self->carriedEntity;
        if (!gasCan) {
            return;
        }
        float puddleTime = 0.0f;
        CTypeData* type = (CTypeData*)gasCan->typeData;
        if (type->flags & TYPE_CUSTOM_GAS_CAN_TIME) {
            puddleTime = type->gasCanCreationTimeOfEnvexecObj;
        }
        CAnimBlendAssociation* pour = CPedBodyAnim_t_GetCurrentAnim_004179DD(anim);
        if (((CAnimBlendHierarchy_t*)pour->hierarchy)->totalTime <= puddleTime) {
            puddleTime = 0.0f;
        }
        if (CPedBodyAnim_t_GetCurrentAnim_004179DD(anim)->currentTime >= 0.9f) {
            cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, SOUND_POUR_GAS, self, 1, 1);
        }
        if (!(puddleTime <= CPedBodyAnim_t_GetCurrentAnim_004179DD(self->m_pBodyAnim)->currentTime)) {
            return;
        }
        CreateGasPuddle_005A0AD0(Position(self), self->heading);
    }
    self->gasPouring = false;
}

// Turns the execution target the player's way and finds a place where the execution fits, first from the
// target's position, then from the player's. On failure the target's matrix is put back, except when the
// execution does not move the target at all.
// @fn 0x005A3DF0 al(ecx,s0,s1)
extern "C" bool CPlayer_PlaceExecutionTarget_005A3DF0(CPlayer* self, word_t a1, word_t a2)
{
    Matrix oldMatrix;
    Matrix_t_operatorAssign_004ADEE0(&oldMatrix, LocalMatrix((CEntity*)self->executionTarget));
    Matrix* matrix = LocalMatrix((CEntity*)self->executionTarget);
    Matrix* ownMatrix = LocalMatrix(self);
    *Row(matrix, 2) = *Row(ownMatrix, 2);
    *Row(matrix, 1) = *Row(ownMatrix, 1);
    *Row(matrix, 0) = *Row(ownMatrix, 0);

    Vec4 offset;
    CPlayer_GetExecutionOffset_0059EBA0(self, &offset, a1, a2);
    if (IsNearZero(offset)) {
        return false;
    }

    CPlayer_CreatePlacementCollision_0059EC40(self, &offset, LocalMatrix((CEntity*)self->executionTarget));
    bool fits = CPlayer_FitPlacement_0059F9A0(self);
    if (!fits) {
        CPlayer_DestroyPlacementCollision_0059EFA0(self);
        CPlayer_CreatePlacementCollision_0059EC40(self, &offset, LocalMatrix(self));
        fits = CPlayer_FitPlacement_0059F9A0(self);
    }
    CPlayer_DestroyPlacementCollision_0059EFA0(self);
    if (fits) {
        CPlayer_ApplyPlacement_0059F9C0(self);
        return true;
    }
    Matrix_t_operatorAssign_004ADEE0(LocalMatrix((CEntity*)self->executionTarget), &oldMatrix);
    return false;
}
