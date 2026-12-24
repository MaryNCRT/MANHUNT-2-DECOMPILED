// CPed: the per-frame update, falling, the aim marker over the targeted ped, and the handlers of
// some body and torso states (called through the state tables in CPed_Process).
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CMeleeWeaponTypeData.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"

extern "C" {
extern float g_FrameTime_006ECE68;  // seconds
extern uint32_t g_FrameDeltaMs_006ECE5C;
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_FrameCounter_00697ED4;
extern uint32_t g_AiFrameCounter_0075F71C;
extern CPlayer* g_Player_00789490;
extern int32_t g_Unknown_007894A4;  // set when a level starts without a player
extern int32_t g_IgnoreStreaming_00704FF4;  // treat the whole world as loaded
extern int32_t g_Unknown_006D4904;
extern int32_t g_CutsceneRunning_0078D584;
extern uint8_t g_Unknown_0076F4BC;
extern int32_t g_Unknown_0075B0F4;  // blocks menu input while set
extern int32_t g_MenuState_006A3DAC;
extern int32_t g_CurrentPreset_007897F0;
extern uint8_t g_CameraPathActive_00789794;
extern uint8_t g_CameraPathActive2_00789795;

extern float g_GroundProbeLength_00698C7C;  // 1
extern float g_FastProbeFactor_0069917C;    // lengthens the ground probe of a ped that moves fast
extern float g_FallHeightDeadly_00698BFC;
extern float g_TimerStep_006991C8;  // taken off CPed +318 every frame
extern float g_CombatStanceTimeMoving_0069919C;

// The aim marker drawn over one ped. Times count in frames of 1/30 second.
extern float g_MarkerFadeInTime_00758700;
extern float g_MarkerFadeOutTime_00758704;
extern CPed* g_MarkerTarget_00758708;
extern float g_MarkerFadeInLevel_0075870C;
extern float g_MarkerFadeOutLevel_00758710;
extern uint8_t g_Marker_00758714;  // the marker was asked for this frame (?)
extern uint8_t g_Marker_00758724;
extern uint8_t g_Marker_00758725;
extern CPed* g_MarkerLastTarget_00758728;  // (?)
extern int32_t g_Marker_00758744;
extern int32_t g_Marker_00758748;  // hold the marker at full strength (?)
extern uint32_t g_MarkerFrame_0075874C;  // AI frame of the last check
extern int32_t g_Marker_00758750;

extern uint8_t g_DMAudio_00696ED8[];
extern uint8_t g_AiSoundManager_006E4B28[];
extern uint8_t g_006AADE8[];
extern FxManager_t g_FxManager_0076BF38;
extern ColResult_t** g_SphereContacts_00705140;
extern const Vec3 g_AxisZ_006B3238;

// Per-frame handlers, one per body state and one per torso state; null where there is nothing to do.
extern void* g_BodyStateHandlers_0065EEC0[];
extern void* g_TorsoStateHandlers_0065EE38[];

// Ped
// @abi 0x004F6300 eax(ecx)
word_t Sub_004F6300(CCharacter* self);
// @abi 0x004F8DA0 al(ecx)
uint8_t Sub_004F8DA0(CPed* self);
// @abi 0x00505360 void(ecx,s0,s1)
void CPed_LeaveWallCover_00505360(CPed* self, int32_t turnRound, int32_t force);
// @abi 0x004F8020 void(ecx,s0)
void CPed_TurnBy180_004F8020(CPed* self, int32_t a1);
// @abi 0x004F7EC0 eax(ecx)
int32_t CPed_CanMove_004F7EC0(CPed* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004F74F0 eax(ecx)
void* CPlayer_GetCarriedEntity_004F74F0(CPlayer* self);
// @abi 0x004E8A10 eax(ecx)
void* GetPedHeldObject_004E8A10(CPed* ped);
// @abi 0x00414B46 void(ecx,s0)
void CPlayer_PutDownBody_00414B46(CPlayer* self, int32_t quick);
// @abi 0x004F8D70 eax(ecx)
int32_t CPed_IsCrouching_004F8D70(CPed* self);
// @abi 0x00516850 al(s0)
bool EndCrouch_00516850(CPedBodyAnim_t* bodyAnim);
// @abi 0x004FF6D0 void(ecx)
void CPed_EndSeparateCollisionMatrix_004FF6D0(CPed* self);
// @abi 0x004F9130 void(ecx,s0)
void CPed_SetCollisionShape_004F9130(CPed* self, int32_t shape);
// @abi 0x00501090 void(ecx)
void CPed_UpdateBloodPool_00501090(CPed* self);
// @abi 0x00500DB0 eax(ecx,s0)
int32_t CPed_IsStandingOnEntity_00500DB0(CPed* self, ColResult_t* result);
// @abi 0x004F8F50 void(ecx)
void CPed_ClearTranqEffect_004F8F50(CPed* self);
// @abi 0x004F8D50 eax(ecx)
int32_t CPed_IsCarryingDeadBody_004F8D50(CPed* self);
// @abi 0x0042B011 void(ecx,s0)
void CPed_UpdateModelOffset_0042B011(CPed* self, int32_t a1);
// @abi 0x004FEEF0 void(ecx)
void CPed_UpdateMatrixBlend_004FEEF0(CPed* self);
// @abi 0x004F6E60 void(ecx)
void CCharacter_Process_004F6E60(CCharacter* self);
// @abi 0x004FC980 void(ecx)
void CPed_UpdateMoveVelocity_004FC980(CPed* self);
// @abi 0x0050E2A0 void(ecx)
void CPed_UpdateMoveNoiseTimer_0050E2A0(CPed* self);
// @abi 0x004FC3E0 void(ecx)
void CPed_UpdateAimObstruction_004FC3E0(CPed* self);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x00506AE0 void(ecx,s0,s1)
void CPed_SetPosition_00506AE0(CPed* self, const Vec4* position, int32_t resetPhysics);
// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x004FC8B0 eax(ecx)
int32_t CPed_ProcessLedgeShape_004FC8B0(CPed* self);
// @abi 0x00506A60 void(ecx,s0)
void CPed_FadeOutTargetMarker_00506A60(CPed* self, int32_t time);
// @abi 0x00506A40 void(ecx,s0)
void CPed_FadeInTargetMarker_00506A40(CPed* self, int32_t time);
// @abi 0x00435591 void(ecx,s0)
void CPed_DrawTargetMarker_00435591(CPed* self, float fraction);
// @abi 0x005990F0 void(ecx)
void Sub_005990F0(CPlayer* self);
// @abi 0x00599100 void(ecx)
void Sub_00599100(CPlayer* self);
// @abi 0x004F93E0 void(ecx,s0,s1,s2)
void CPed_StartPushback_004F93E0(CPed* self, word_t contact, float a2, float a3);
// @abi 0x00503280 void(ecx,s0)
void CPed_SetCombatStanceTimer_00503280(CPed* self, int32_t start);
// @abi 0x0050E340 void(ecx)
void CPed_TriggerMoveNoise_0050E340(CPed* self);
// @abi 0x004F6390 eax(ecx)
void* CCharacter_GetGroundTriangle_004F6390(CCharacter* self);
// @abi 0x005012B0 void(ecx,s0:b,s1:b)
void CPed_LeaveFootprint_005012B0(CPed* self, bool stepEffect, bool firstFoot);
// @abi 0x004FF260 void(ecx,s0)
void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t blendBack);
// @abi 0x004FE010 void(ecx,s0)
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t endBlends);
// @abi 0x004F8FD0 void(ecx,s0,s1)
void CPed_SyncAnimTimeWithPed_004F8FD0(CPed* self, CPed* other, float offset);
// @abi 0x005983D0 void(ecx,s0,s1,s2)
void CPlayer_StartRecoil_005983D0(CPlayer* self, const Vec2* kick, float duration, int32_t a3);
// @abi 0x00513C50 void(ecx,s0)
void CPedAimTwist_t_Update_00513C50(CPedAimTwist_t* self, CPed* ped);
// @abi 0x005F7EA0 void(ecx)
void JitterEffect_t_Update_005F7EA0(JitterEffect_t* self);

// Animation
// @abi 0x0048DC10 void(ecx,s0)
void CPedBodyAnim_t_SetStateStand1_0048DC10(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048F5D0 eax(ecx,s0)
int32_t CPedBodyAnim_t_TryChangeState_0048F5D0(CPedBodyAnim_t* self, int32_t skipBlend);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t toRequested);
// @abi 0x0048BFC0 void(ecx,s0,s1)
void CPedBodyAnim_t_SetAnimForState_0048BFC0(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048CE60 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallFlail_0048CE60(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CE70 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallFlailDeath_0048CE70(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CE90 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallStun_0048CE90(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CF90 void(ecx,s0)
void CPedBodyAnim_t_SetStateFallGetup_0048CF90(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0046D780 void(ecx,s0)
void CPedBodyAnim_t_SetStateDie_0046D780(CPedBodyAnim_t* self, int32_t animId);
// @abi 0x0048CBF0 void(ecx,s0)
void CPedBodyAnim_t_SetStateCombatStanceFire1_0048CBF0(CPedBodyAnim_t* self, int32_t obstructed);
// @abi 0x007CDA90 void(ecx)
void CPedBodyAnim_t_SetStateGrappleBreakDeath_007CDA90(CPedBodyAnim_t* self);
// @abi 0x007CE3E0 eax(ecx,s0)
int32_t CPedBodyAnim_t_StartGrappleAttackIndex_007CE3E0(CPedBodyAnim_t* self, int32_t weapon);
// @abi 0x004412D0 eax(ecx)
int32_t CPedBodyAnim_t_IsDeathAnimFinished_004412D0(CPedBodyAnim_t* self);
// @abi 0x0048F7A0 void(ecx)
void CPedBodyAnim_t_UpdateState_0048F7A0(CPedBodyAnim_t* self);
// @abi 0x00410BA9 void(ecx)
void CPedBodyAnim_t_Update_00410BA9(CPedBodyAnim_t* self);
// @abi 0x004179DD eax(ecx)
CAnimBlendAssociation* CPedBodyAnim_t_GetCurrentAnim_004179DD(CPedBodyAnim_t* self);
// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x0050C8F0 eax(ecx)
int32_t CPedBodyAnim_t_IsFiringObstructed_0050C8F0(CPedBodyAnim_t* self);
// @abi 0x007CCDE0 eax(ecx)
int32_t CPedBodyAnim_t_IsSneakWalking_007CCDE0(CPedBodyAnim_t* self);
// @abi 0x004903F0 eax(ecx)
int32_t CPedBodyAnim_t_IsSneakRunning_004903F0(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x00493EC0 void(ecx)
void CPedTorsoAnim_t_Update_00493EC0(CPedTorsoAnim_t* self);
// @abi 0x00488B20 eax(ecx)
int32_t CPedTorsoAnim_t_IsMeleeAttackQuick_00488B20(CPedTorsoAnim_t* self);
// @abi 0x004AAA10 void(ecx,s0)
void CAnimBlendAssociation_SetCurrentTime_004AAA10(CAnimBlendAssociation* self, float time);
// @abi 0x004AADD0 void(ecx,s0,s1)
void CAnimBlendAssociation_SetFinishCallback_004AADD0(CAnimBlendAssociation* self, word_t callback, word_t arg);
// @abi 0x0050DB70 void(s0,s1)
void OnTurnBigEnd_0050DB70(CAnimBlendAssociation* anim, CPed* ped);
// @abi 0x0050DC10 void(s0,s1)
void OnGrappleAttackEnd_0050DC10(CAnimBlendAssociation* anim, CPed* ped);

// Collision, physics and entities
// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x004DB020 eax(ecx,s0)
ColLine_t* ColLineList_t_GetLine_004DB020(ColLineList_t* self, uint32_t index);
// @abi 0x00494630 eax(ecx,s0)
ColLine_t* CopyStruct48_00494630(ColLine_t* self, const ColLine_t* other);
// @abi 0x0042E020 void(ecx,s0)
void ColLine_t_SetEnd_0042E020(ColLine_t* self, const Vec4* end);
// @abi 0x004D6730 eax(ecx,s0)
int32_t ColLine_t_TestLineClear_004D6730(ColLine_t* self, uint32_t mask);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D0F00 void(ecx)
void CColData_CollideAllEntities_004D0F00(CColData* self);
// @abi 0x004DB490 void()
void ClearSphereContacts_004DB490();
// @abi 0x00434A82 eax()
uint32_t GetSphereContactCount_00434A82();
// @abi 0x004DCA50 eax(ecx,s0,s1,s2,s3)
int32_t ColSphereList_t_CollideEntities_004DCA50(ColSphereList_t* self, uint32_t skipClasses, int32_t testMeshes, int32_t testShapes, ColSphere_t* bounds);
// @abi 0x004E4A00 void(ecx)
void CEntity_OnRemoved_004E4A00(CEntity* self);
// @abi 0x004E8280 void(ecx)
void CEntity_UpdateSectorAndGrid_004E8280(CEntity* self);
// @abi 0x0058B960 void(ecx)
void CCharacterPhysics_UpdateHitHistory_0058B960(CCharacterPhysics* self);
// @abi 0x005BC720 ax(s0,s1,s2)
uint16_t MaterialManager_t_GetTriangleMaterial_005BC720(void* levelSector, void* worldSector, void* triangle);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// Collectables
// @abi 0x00527200 void(ecx)
void CCollectable_DisableLightCone_00527200(CCollectable* self);
// @abi 0x005271F0 void(ecx)
void CCollectable_EnableLightCone_005271F0(CCollectable* self);
// @abi 0x00527B20 eax(ecx)
int32_t CWeaponCollectable_IsMuzzleLightOn_00527B20(CWeaponCollectable* self);
// @abi 0x00527AE0 void(ecx)
void CWeaponCollectable_StopMuzzleLight_00527AE0(CWeaponCollectable* self);
// @abi 0x00427FD1 void(ecx)
void CWeaponCollectable_StartThirdAttack_00427FD1(CWeaponCollectable* self);

// Sound and effects
// @abi 0x004C5400 eax(s0,s1,s2)
word_t cDMAudio_PlayOneShot_004C5400(word_t soundEntity, word_t sound, float a3);
// @abi 0x004C5570 void(s0,s1,s2,s3,s4,s5,s6)
void cDMAudio_ReportCollision_004C5570(word_t position, word_t entityA, word_t entityB, word_t materialA, word_t materialB, float a6, float a7);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, CEntity* source, int32_t a3, int32_t a4);
// @abi 0x0057D780 void(ecx)
void FxSystem_t_Kill_0057D780(FxSystem_t* self);
// @abi 0x0057B880 void(ecx,s0)
void FxManager_t_DestroyFxSystem_0057B880(FxManager_t* self, FxSystem_t* system);
// @abi 0x0057A950 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystem_0057A950(FxManager_t* self, const char* name, const Matrix* matrix, word_t a3, word_t a4);
// @abi 0x0057C8C0 void(ecx)
void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self);

// Other
// @abi 0x004103A7 eax()
int32_t GetFrontendMode_004103A7();
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(void* self);  // Matrix constructor
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const void* axis, float degrees);
}

enum {
    CLASS_PLAYER = 0x20F,
    CLASS_WEAPON = 0x3001,

    ANIM_NONE = 0x820,  // keep the state's present animation

    HIT_ENTITY = 8,  // ColResult_t::hitKind
};

// CPed::pedFlags
enum : uint32_t {
    PED_FLAG_1 = 0x1,
    PED_FLAG_ITEM_CHANGED = 0x2,  // the attack, drop or weapon switch has been done (?)
    PED_FLAG_FALLING = 0x8,
    PED_FLAG_200 = 0x200,
    PED_FLAG_400 = 0x400,
    PED_FLAG_800 = 0x800,
    PED_FLAG_4000 = 0x4000,
    PED_FLAG_40000 = 0x40000,
    PED_FLAG_200000 = 0x200000,
    PED_FLAG_4000000 = 0x4000000,
};

// CEntity::flags
enum : uint32_t {
    ENTITY_REMOVED = 0x2,
    ENTITY_FORCED_RENDER = 0x10,
    ENTITY_RENDERED = 0x11,  // either bit: on screen (?)
    ENTITY_FLAG_80 = 0x80,
    ENTITY_FLAG_100 = 0x100,
};

// CPedBodyAnim_t::currentState
enum {
    BODY_COMBAT_STANCE_FIRE = 0x1D,
    BODY_GRAPPLE_ATTACK_1 = 0x23,
    BODY_GRAPPLE_ATTACK_2 = 0x24,
    BODY_GRAPPLE_ATTACK_3 = 0x25,
    BODY_FALL_FLAIL = 0x28,
    BODY_FALL_FLAIL_DEATH = 0x29,
    BODY_FALL_LAND = 0x2A,  // (?)
    BODY_FALL_STUN = 0x2B,
};

static inline CColData* ColData(CPed* ped) { return (CColData*)ped->collisionObject; }
static inline CCharacterPhysics* Physics(CPed* ped) { return (CCharacterPhysics*)ped->physics; }
static inline CAnimBlendHierarchy_t* Hierarchy(CAnimBlendAssociation* anim) { return (CAnimBlendHierarchy_t*)anim->hierarchy; }

// The position row of the ped's root frame.
static inline float* RootPosition(CPed* ped) { return ((Clump_t*)ped->clump)->rootFrame->local.m[3]; }

// Inlined CPedBodyAnim_t::GetCurrentAnim: current animation, else the first one blending, else the previous.
static inline CAnimBlendAssociation* GetActiveAnim(CPedBodyAnim_t* bodyAnim)
{
    if (bodyAnim->m_pCurAnim != nullptr) {
        return (CAnimBlendAssociation*)bodyAnim->m_pCurAnim;
    }
    for (int32_t i = 0; i < 4; ++i) {
        if (bodyAnim->m_pBlendAnims[i] != nullptr) {
            return (CAnimBlendAssociation*)bodyAnim->m_pBlendAnims[i];
        }
    }
    return (CAnimBlendAssociation*)bodyAnim->m_pPrevAnim;
}

// Seconds since the last frame, never 0 or less.
static inline float PositiveFrameTime()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

static inline bool IsPlayerCarrying(CPed* ped)
{
    return ped->classFlags == CLASS_PLAYER && ((CPlayer*)ped)->carriedEntity != nullptr;
}

// The animations of an ordinary fall: flailing, landing (?) and state 2F.
static inline void SetFallAnims(CPed* ped)
{
    CPedBodyAnim_t_SetAnimForState_0048BFC0(ped->m_pBodyAnim, BODY_FALL_FLAIL, 0x582);
    CPedBodyAnim_t_SetAnimForState_0048BFC0(ped->m_pBodyAnim, BODY_FALL_LAND, 0x588);
    CPedBodyAnim_t_SetAnimForState_0048BFC0(ped->m_pBodyAnim, 0x2F, 0x693);
    CPedBodyAnim_t_SetStateFallFlail_0048CE60(ped->m_pBodyAnim, ANIM_NONE);
}

// The ped has dropped far enough for the fall to kill it.
static void StartDeadlyFall(CPed* self)
{
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    int32_t landAnim;
    if (bodyAnim->currentState == BODY_FALL_FLAIL && bodyAnim->animIds[BODY_FALL_FLAIL] != 0x582) {
        if (bodyAnim->m_liesForwards) {
            CPedBodyAnim_t_SetAnimForState_0048BFC0(bodyAnim, BODY_FALL_FLAIL_DEATH, 0x586);
            landAnim = 0x59F;
        } else {
            CPedBodyAnim_t_SetAnimForState_0048BFC0(bodyAnim, BODY_FALL_FLAIL_DEATH, 0x587);
            landAnim = 0x5A0;
        }
    } else {
        CPedBodyAnim_t_SetAnimForState_0048BFC0(bodyAnim, BODY_FALL_FLAIL_DEATH, 0x585);
        landAnim = 0x589;
    }
    CPedBodyAnim_t_SetAnimForState_0048BFC0(self->m_pBodyAnim, BODY_FALL_LAND, landAnim);
    if (!IsPlayerCarrying(self)) {
        CPedBodyAnim_t_SetStateFallFlailDeath_0048CE70(self->m_pBodyAnim, ANIM_NONE);
        CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
    }
    self->events328 |= 8;
    if (self->classFlags == CLASS_PLAYER) {
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0x4B, -1.0f);
    }
}

// Nothing is below the ped: it starts to fall from its present height.
static void StartFall(CPed* self)
{
    AT(float, self, 0x31C) = RootPosition(self)[1] + 0.672f;  // height the fall starts from
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_FALLING, 1);

    if (self->classFlags == CLASS_PLAYER && (((CPlayer*)self)->playerFlags & 0x200000) != 0 &&
        (CPlayer_GetCarriedEntity_004F74F0((CPlayer*)self) != nullptr || GetPedHeldObject_004E8A10(self) != nullptr)) {
        CPlayer_PutDownBody_00414B46((CPlayer*)self, 1);
    }

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (bodyAnim->currentState == 0x27) {
        CPedBodyAnim_t_SetAnimForState_0048BFC0(bodyAnim, BODY_FALL_FLAIL, bodyAnim->m_liesForwards ? 0x583 : 0x584);
        CPedBodyAnim_t_SetStateFallFlail_0048CE60(self->m_pBodyAnim, ANIM_NONE);
    } else if (bodyAnim->currentState != 0x14 && !IsPlayerCarrying(self) && self->health > 0.0f) {
        if ((uint8_t)CPed_IsCrouching_004F8D70(self) != 0) {
            EndCrouch_00516850(bodyAnim);
        }
        SetFallAnims(self);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 0);
    }
    CPed_EndSeparateCollisionMatrix_004FF6D0(self);
}

// Watches for the ground going away under the ped, then follows the fall by the height lost.
// Returns 1 only for a player with nothing below that is not allowed to fall now.
// @fn 0x0050B750 eax(ecx)
extern "C" int32_t CPed_UpdateFalling_0050B750(CPed* self)
{
    if (g_Unknown_007894A4 != 0) {
        return 0;
    }

    if ((self->pedFlags & PED_FLAG_FALLING) != 0) {
        float drop = AT(float, self, 0x31C) - RootPosition(self)[1];
        if (drop >= g_FallHeightDeadly_00698BFC) {
            StartDeadlyFall(self);
        } else if (self->m_pBodyAnim->currentState == 0x14 && drop > 1.0f) {
            SetFallAnims(self);
            CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
        }
        return 0;
    }

    if (Sub_004F6300(self) == 0 && Sub_004F8DA0(self) != 0) {
        CPed_LeaveWallCover_00505360(self, 0, 0);
        CPedBodyAnim_t_SetStateStand1_0048DC10(self->m_pBodyAnim, 0);
        CPed_TurnBy180_004F8020(self, 1);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 1);
    }
    if (!(Physics(self)->velocity[1] < -6.0f)) {
        return 0;
    }
    if (Sub_004F6300(self) != 0 || ColData(self)->useBoxTest != 0) {
        return 0;
    }

    ColLine_t probe;
    ColLine_t_ColLine_t_00414A60(&probe);
    ColLineList_t* lines = ColData(self)->instance->lines;
    if (lines == nullptr) {
        return 0;
    }
    CopyStruct48_00494630(&probe, ColLineList_t_GetLine_004DB020(lines, 0));

    // Lengthen the ped's own ground line, more so when it moves fast sideways.
    Vec4 end = AT(Vec4, &probe, 0x10);
    Vec4 sideways = AT(Vec4, Physics(self), 0x2C);
    sideways.y = 0.0f;
    double depth = g_GroundProbeLength_00698C7C;
    if (Vec3_LengthSquared_0060DA30(&sideways) > 6.0f) {
        depth = (double)g_FastProbeFactor_0069917C * g_GroundProbeLength_00698C7C;
    }
    end.y = (float)(end.y - depth);
    ColLine_t_SetEnd_0042E020(&probe, &end);
    probe.Start.y += 0.672f;
    probe.End.y += 0.672f;

    MarkIgnoreEntity_004D1040(self);
    g_IgnoreStreaming_00704FF4 = 1;
    int32_t result = 0;
    if (ColLine_t_TestLineClear_004D6730(&probe, 0xFBFFFFFE) == 0) {
        if (CPed_CanMove_004F7EC0(self) != 0 && self->m_pBodyAnim->currentState != 0x4D &&
            self->m_pBodyAnim->currentState != 0x13) {
            StartFall(self);
        } else if (self->classFlags == CLASS_PLAYER) {
            result = 1;
        }
    }
    g_IgnoreStreaming_00704FF4 = 0;
    PopIgnoreEntity_004D1030();
    return result;
}

// Keeps the collision shape in step with the body state: standing for states 0 to 10, crouched
// while crouching. (004FC910, reached by a tail jump at the end of CPed_Process.)
static void UpdateCollisionShape(CPed* self)
{
    int32_t state = self->m_pBodyAnim->currentState;
    if (state >= 0 && state <= 10 && self->collisionShape != 0) {
        CPed_SetCollisionShape_004F9130(self, 0);
        return;
    }
    if ((uint8_t)CPed_IsCrouching_004F8D70(self) != 0 && self->collisionShape != 2) {
        CPed_SetCollisionShape_004F9130(self, 2);
    }
}

// Runs a dead ped's timer: fades the body out and removes it once it is no longer needed.
static void UpdateDeathTimer(CPed* self)
{
    if ((self->pedFlags & PED_FLAG_200000) == 0) {
        self->deathTimer -= PositiveFrameTime();
    }
    if (self->classFlags == CLASS_PLAYER || self == g_Player_00789490->carriedEntity) {
        return;
    }

    if (self->deathTimer <= 0.0f && ((self->flags & ENTITY_RENDERED) == 0 || g_Unknown_006D4904 == 0)) {
        CEntity_OnRemoved_004E4A00(self);
    }
    if (self->deathTimer < -60.0f) {
        self->flags |= ENTITY_FLAG_80;
        if (self->fadeAlpha < 8) {
            self->fadeAlpha = 0;
            CEntity_OnRemoved_004E4A00(self);
        } else {
            self->fadeAlpha -= 8;
        }
    }
    FxSystem_t* fx = AT(FxSystem_t*, self, 0x454);
    if (fx != nullptr && self->deathTimer < 237.0f) {
        FxSystem_t_Kill_0057D780(fx);
        FxManager_t_DestroyFxSystem_0057B880(&g_FxManager_0076BF38, AT(FxSystem_t*, self, 0x454));
        AT(FxSystem_t*, self, 0x454) = nullptr;
    }
}

// Virtual: the ped's update, once a frame.
// @fn 0x0050BEE0 void(ecx)
extern "C" void CPed_Process_0050BEE0(CPed* self)
{
    if (self->jitterEffect != nullptr) {
        JitterEffect_t_Update_005F7EA0(self->jitterEffect);
    }
    CPed_UpdateBloodPool_00501090(self);

    if (self->health <= 0.0f) {
        UpdateDeathTimer(self);

        bool isPlayer = (self->classFlags & CLASS_PLAYER) == CLASS_PLAYER;
        if ((self->pedFlags & PED_FLAG_4000000) != 0 || self->m_pBodyAnim->currentState == 0x38 ||
            (isPlayer && CPedBodyAnim_t_IsDeathAnimFinished_004412D0(self->m_pBodyAnim) != 0)) {
            if (AT(int32_t, self, 0x228) != 0) {
                ColResult_t ground;
                ColResult_t_Constructor_004DEB10(&ground);
                if (CPed_IsStandingOnEntity_00500DB0(self, &ground) != 0) {
                    CallThis<void>(VFUNC(self, 0x3C), self, &ground, (int32_t)1);  // SetPosition to ground.point
                    CallThis<void>(VFUNC(self, 0x50), self, (int32_t)1);
                }
            }
            // A body that lies still needs nothing more.
            if ((self->classFlags & CLASS_PLAYER) != CLASS_PLAYER && self->m_pBodyAnim->currentState != 0x38) {
                return;
            }
        }
    }

    if (self->tranqHits != 0) {
        float now = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
        if (self->tranqEndTime < now) {
            if (g_CutsceneRunning_0078D584 == 0 && g_Unknown_0076F4BC != 0) {
                CPed_ClearTranqEffect_004F8F50(self);
            } else {
                self->tranqEndTime = now + 1.0f;
            }
        }
    }

    // Body states 38 to 3C (a corpse and its carrier (?)): lit and drawn like the player.
    if (CPed_IsCarryingDeadBody_004F8D50(self) != 0) {
        CColData* colData = ColData(self);
        bool wasDisabled = colData->disabled != 0;
        colData->ignoreEntities = 0;
        colData->disabled &= 0xFE;
        CColData_CollideAllEntities_004D0F00(ColData(self));
        self->ledgeShapeForced = 0;
        CEntity_UpdateSectorAndGrid_004E8280(self);
        if (wasDisabled) {
            ColData(self)->disabled |= 1;
        }

        AT(Vec4, self, 0xD4) = AT(Vec4, g_Player_00789490, 0xD4);  // ambientColour
        if ((g_Player_00789490->flags & ENTITY_RENDERED) != 0) {
            self->flags |= ENTITY_FORCED_RENDER;
            self->forcedRenderFrame = g_FrameCounter_00697ED4;
        } else {
            self->flags &= ~ENTITY_FORCED_RENDER;
        }
    }

    if (Sub_004F6300(self) == 0) {
        CCharacterPhysics_UpdateHitHistory_0058B960(Physics(self));
    }
    CPedAimTwist_t_Update_00513C50(self->aimTwist, self);
    if (AT(float, self, 0x318) > 0.0f) {
        AT(float, self, 0x318) -= g_TimerStep_006991C8;
    }

    if (self->entityAnim != nullptr) {
        CPedBodyAnim_t_UpdateState_0048F7A0(self->m_pBodyAnim);
        CPedTorsoAnim_t_Update_00493EC0(self->m_pTorsoAnim);
        void* bodyHandler = g_BodyStateHandlers_0065EEC0[self->m_pBodyAnim->currentState];
        if (bodyHandler != nullptr) {
            CallThis<void>(bodyHandler, self);
        }
        void* torsoHandler = g_TorsoStateHandlers_0065EE38[self->m_pTorsoAnim->m_state];
        if (torsoHandler != nullptr) {
            CallThis<void>(torsoHandler, self);
        }
    }

    CPed_UpdateModelOffset_0042B011(self, 0);
    CPed_UpdateMatrixBlend_004FEEF0(self);
    CCharacter_Process_004F6E60(self);
    CPed_UpdateMoveVelocity_004FC980(self);
    CPed_UpdateMoveNoiseTimer_0050E2A0(self);
    if (self->classFlags == CLASS_PLAYER) {
        CPed_UpdateAimObstruction_004FC3E0(self);
    }

    // Lower (or raise) the ped so that the bone is 0.1 above the height at +808, the y of the
    // obstacle probe's +DC (highestY).
    if (AT(uint8_t, self, 0x2A9) != 0 && AT(uint8_t, self, 0x81C) != 0) {
        Frame_t* bone = CPed_GetBoneNode_004F7E00(self, AT(int32_t, self, 0x2AC));
        if (bone->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(bone);
        }
        float wantedY = self->obstacleProbe.highestY + 0.1f;
        float offset = bone->world.m[3][1] - wantedY;
        Vec4 position = *(Vec4*)RootPosition(self);
        position.y -= offset;
        CPed_SetPosition_00506AE0(self, &position, 1);
    }

    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (item != nullptr) {
        if (((CCollectableTypeData*)item->typeData)->torchLight != 0 && self->classFlags != CLASS_PLAYER) {
            if ((self->flags & ENTITY_RENDERED) != 0) {
                CCollectable_EnableLightCone_005271F0(item);
            } else {
                CCollectable_DisableLightCone_00527200(item);
            }
        }
        if (CWeaponCollectable_IsMuzzleLightOn_00527B20(item) != 0 && self->classFlags != CLASS_PLAYER &&
            (self->flags & ENTITY_RENDERED) == 0) {
            CWeaponCollectable_StopMuzzleLight_00527AE0(item);
        }
    }

    if (CPed_ProcessLedgeShape_004FC8B0(self) == 0) {
        UpdateCollisionShape(self);
    }
}

static inline void ResetMarker()
{
    g_MarkerTarget_00758708 = nullptr;
    g_Marker_00758714 = 0;
    g_Marker_00758724 = 0;
    g_Marker_00758725 = 0;
}

static inline bool IsPlayerLockedOn(CPed* ped)
{
    return g_Player_00789490->target == ped && (g_Player_00789490->playerFlags & 1) != 0;
}

// Drops the marker when its ped is dead or no longer aimed at, then fades it in or out and draws it.
// @fn 0x0050C360 void()
extern "C" void UpdateTargetMarker_0050C360()
{
    if (AT(int32_t, g_Player_00789490, 0x1134) == 0) {
        if (g_MarkerLastTarget_00758728 == g_MarkerTarget_00758708 && !IsPlayerLockedOn(g_MarkerLastTarget_00758728)) {
            ResetMarker();
        }
        g_Marker_00758744 = 0;
        g_MarkerLastTarget_00758728 = nullptr;
        g_Marker_00758748 = 0;
    } else if (g_MarkerFrame_0075874C != g_AiFrameCounter_0075F71C) {
        g_MarkerFrame_0075874C = g_AiFrameCounter_0075F71C;
        CPed* target = g_MarkerTarget_00758708;
        CPed* last = g_MarkerLastTarget_00758728;
        if ((target != nullptr && target->health <= 0.0f) ||
            (g_Marker_00758750 == 0 && last != nullptr && last == target && !IsPlayerLockedOn(last))) {
            ResetMarker();
            g_Marker_00758748 = 0;
        }
    }
    g_Marker_00758750 = 0;

    if (g_MarkerTarget_00758708 == nullptr || g_Unknown_0076F4BC == 0) {
        return;
    }
    if ((g_MarkerTarget_00758708->flags & ENTITY_REMOVED) != 0) {
        g_MarkerTarget_00758708 = nullptr;
        return;
    }
    if (g_Unknown_0075B0F4 != 0 || g_MenuState_006A3DAC != -1) {
        if (GetFrontendMode_004103A7() == 2) {
            return;
        }
    }

    CPed* target = g_MarkerTarget_00758708;
    bool hidden = g_CurrentPreset_007897F0 != 0 || g_CameraPathActive2_00789795 != 0 || g_CameraPathActive_00789794 != 0;
    uint32_t ms = g_FrameDeltaMs_006ECE5C;
    if (ms == 0) {
        ms = 1;
    }
    float frames = (float)((double)ms / 33.333f);

    if (g_Marker_00758714 != 0) {
        g_MarkerFadeInLevel_0075870C += frames;
        if (g_MarkerFadeInLevel_0075870C > g_MarkerFadeInTime_00758700) {
            g_MarkerFadeInLevel_0075870C = g_MarkerFadeInTime_00758700;
        }
        if (g_MarkerFadeOutLevel_00758710 < g_MarkerFadeOutTime_00758704) {
            g_MarkerFadeOutLevel_00758710 += frames;
            if (!hidden) {
                CPed_FadeOutTargetMarker_00506A60(target, (int32_t)g_MarkerFadeOutLevel_00758710);
            }
        } else if (!hidden) {
            CPed_DrawTargetMarker_00435591(target, 1.0f);
        }
        g_Marker_00758714 = 0;
        return;
    }

    if (g_Marker_00758748 != 0) {
        if (!hidden) {
            CPed_DrawTargetMarker_00435591(target, 1.0f);
        }
        return;
    }

    g_MarkerFadeOutLevel_00758710 -= frames;
    if (g_MarkerFadeOutLevel_00758710 < 0.0f) {
        g_MarkerFadeOutLevel_00758710 = 0.0f;
    }
    g_MarkerFadeInLevel_0075870C -= frames;
    if (g_MarkerFadeInLevel_0075870C <= 0.0f) {
        g_Marker_00758724 = 0;
        g_MarkerFadeInLevel_0075870C = 0.0f;
    } else if (!hidden) {
        CPed_FadeInTargetMarker_00506A40(target, (int32_t)g_MarkerFadeInLevel_0075870C);
    }
}

// Body state 2B, lying stunned after a fall. When the stun time is over the ped gets up, unless
// something other than a character touches it: then it waits up to another second.
// @fn 0x0050D020 void(ecx)
extern "C" void CPed_UpdateBodyFallStun_0050D020(CPed* self)
{
    Physics(self)->velocity[0] = 0.0f;
    Physics(self)->velocity[2] = 0.0f;
    if (self->classFlags == CLASS_PLAYER) {
        Sub_005990F0((CPlayer*)self);
    }

    if (self->scale314 > 0.0f) {  // the stun time left, in seconds
        self->scale314 -= PositiveFrameTime();
    }
    if (!(self->scale314 <= 0.0f && self->health > 0.0f)) {
        if (self->m_pBodyAnim->requestedState != BODY_FALL_STUN) {
            CPedBodyAnim_t_SetStateFallStun_0048CE90(self->m_pBodyAnim, ANIM_NONE);
        } else if (self->health <= 0.0f) {
            CPedBodyAnim_t_SetStateDie_0046D780(self->m_pBodyAnim, ANIM_NONE);
        }
        return;
    }

    self->scale314 = 0.0f;
    if (self->classFlags == CLASS_PLAYER) {
        Sub_00599100((CPlayer*)self);
    }

    MarkIgnoreEntity_004D1040(self);
    ClearSphereContacts_004DB490();
    ColArchetype_t* shapes = ColData(self)->instance;
    if (ColSphereList_t_CollideEntities_004DCA50(shapes->spheres, 0x7000, 0, 1, shapes->boundSphere) != 0) {
        for (uint32_t i = 0; i < GetSphereContactCount_00434A82(); ++i) {
            ColResult_t* contact = g_SphereContacts_00705140[i];
            // The original does not check for null here either.
            CPed* other = contact->hitKind == HIT_ENTITY ? (CPed*)contact->entity : nullptr;
            if ((other->classFlags & 7) != 7) {
                self->scale314 = RandomFloatInRange_0057DC70(0.0f, 1.0f);
                PopIgnoreEntity_004D1030();
                return;
            }
            CPed_StartPushback_004F93E0(other, (word_t)contact, 1.25f, 0.35f);
            CPed_StartPushback_004F93E0(self, (word_t)contact, 1.25f, 0.35f);
        }
    }

    CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);  // Wake
    CColData* colData = ColData(self);
    colData->disabled &= 0xFE;
    colData->ignoreEntities = 0;
    CColData_CollideAllEntities_004D0F00(ColData(self));
    self->ledgeShapeForced = 0;

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    int32_t getupAnim = ANIM_NONE;
    if (bodyAnim->animIds[BODY_FALL_STUN] == 0x5B4) {
        getupAnim = 0x696;
    } else if (bodyAnim->animIds[0x27] == 0x575 || bodyAnim->animIds[0x27] == 0x576) {
        getupAnim = 0x697;
    }
    CPedBodyAnim_t_SetStateFallGetup_0048CF90(bodyAnim, getupAnim);
    CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
    PopIgnoreEntity_004D1030();
}

// Torso state B with one of the three wall tap animations (B2 to B4): keeps the body in step with
// the torso, and at 0.2 s makes the tap, once.
// @fn 0x0050D7E0 void(ecx)
extern "C" void CPed_UpdateTorsoWallTap_0050D7E0(CPed* self)
{
    if ((uint8_t)CPed_IsCrouching_004F8D70(self) != 0 || self->m_pTorsoAnim->m_state != 0xB) {
        return;
    }
    int32_t tapAnim = self->m_pTorsoAnim->stateAnim[0xB];
    if (tapAnim != 0xB2 && tapAnim != 0xB3 && tapAnim != 0xB4) {
        return;
    }

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    int32_t bodyAnimId = bodyAnim->animIds[bodyAnim->currentState];
    if (bodyAnimId >= 0x49C && bodyAnimId <= 0x4DD) {
        CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BODY_COMBAT_STANCE_FIRE, 0x4ED);
        CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 0);

        // Cross-fade the body in the same time as the torso.
        bodyAnim = self->m_pBodyAnim;
        CAnimBlendAssociation* current = CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim);
        CAnimBlendAssociation* previous = (CAnimBlendAssociation*)bodyAnim->m_pPrevAnim;
        if (previous != nullptr && current != nullptr) {
            float blendTime = self->m_pTorsoAnim->activeBlendTime;
            previous->blendTarget = 0.0f;
            previous->blendDelta = blendTime == 0.0f ? 0.0f : (float)(-1.0 / blendTime);
            current->blendTarget = 1.0f;
            current->blendDelta = blendTime == 0.0f ? 0.0f : (float)(1.0 / blendTime);
        }
    }

    float time = ((CAnimBlendAssociation*)self->m_pTorsoAnim->m_pCurAnim)->currentTime;
    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    if (self->m_pTorsoAnim->stateAnim[0xB] >= 0xB2) {
        if (time < 0.2f && self->m_pBodyAnim->m_blendDone != 0 &&
            CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) == 0) {
            bodyAnim = self->m_pBodyAnim;
            if (bodyAnim->currentState != 0x37 && CPedBodyAnim_t_IsFiringObstructed_0050C8F0(bodyAnim) == 0) {
                CPedBodyAnim_t_SetStateCombatStanceFire1_0048CBF0(bodyAnim, 1);
                CPedBodyAnim_t_TryChangeState_0048F5D0(self->m_pBodyAnim, 0);
                CPedBodyAnim_t_Update_00410BA9(self->m_pBodyAnim);
                CPedBodyAnim_t_ChangeState_0048E970(self->m_pBodyAnim, 0);
            }
        }
        bodyAnim = self->m_pBodyAnim;
        if (bodyAnim->currentState == BODY_COMBAT_STANCE_FIRE || bodyAnim->currentState == 0x1E) {
            CAnimBlendAssociation_SetCurrentTime_004AAA10(CPedBodyAnim_t_GetCurrentAnim_004179DD(bodyAnim), time);
            CPed_SetCombatStanceTimer_00503280(self, 0);
        }
    }

    if (!(time >= 0.2f)) {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 0);
        return;
    }
    if ((self->pedFlags & PED_FLAG_ITEM_CHANGED) != 0) {
        return;
    }
    if (item != nullptr && (item->classFlags & CLASS_WEAPON) == CLASS_WEAPON && self->m_pBodyAnim->currentState != 0x31) {
        CWeaponCollectable_StartThirdAttack_00427FD1(item);
        if (self->classFlags == CLASS_PLAYER) {
            bool quick = CPedTorsoAnim_t_IsMeleeAttackQuick_00488B20(self->m_pTorsoAnim) != 0;
            aAI_EntityInterface_NullStub_ret4_004670B0(quick ? 0 : 1);
        }
    }
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_ITEM_CHANGED, 1);
}

// Body state 4 (or 48, crouched), a large turn: turns the heading by the angle at +688 during the
// part of the animation in which the feet turn.
// @fn 0x0050E4B0 void(ecx)
extern "C" void CPed_UpdateBodyTurnBig_0050E4B0(CPed* self)
{
    CAnimBlendAssociation* anim = GetActiveAnim(self->m_pBodyAnim);
    CAnimBlendAssociation_SetFinishCallback_004AADD0(anim, (word_t)OnTurnBigEnd_0050DB70, (word_t)self);
    Physics(self)->velocity[0] = 0.0f;
    Physics(self)->velocity[2] = 0.0f;
    CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch

    float time = GetActiveAnim(self->m_pBodyAnim)->currentTime;

    // The original leaves both unset for any other animation.
    float turnStart = 0.0f;
    float turnEnd = 0.0f;
    if ((uint8_t)CPed_IsCrouching_004F8D70(self) != 0) {
        turnStart = 0.1666f;
        turnEnd = 0.5f;
    } else {
        switch (self->m_pBodyAnim->animIds[4]) {
        case 0x10:
        case 0x11:
            turnStart = 0.1333f;
            turnEnd = 0.4667f;
            break;
        case 0x12:
        case 0x13:
            turnStart = 0.4f;
            turnEnd = 1.5f;
            break;
        case 0x14:
        case 0x15:
            turnStart = 0.367f;
            turnEnd = 0.867f;
            break;
        case 0x16:
        case 0x17:
            turnStart = 0.0f;
            turnEnd = 1.0f;
            break;
        case 0x18:
            anim->flags |= 0x80;
            turnStart = 0.0f;
            turnEnd = 0.4f;
            break;
        }
    }

    const float startHeading = AT(float, self, 0x680);
    const float turnAngle = AT(float, self, 0x688);
    if (!(time <= turnEnd)) {
        AT(float, self, 0x684) = turnAngle + startHeading;
    } else if (time > turnStart) {
        float turned = (float)(((double)time - turnStart) / ((double)turnEnd - turnStart) * turnAngle);
        float amount = turned < 0.0f ? -turned : turned;

        // Take the turn off what is still wanted, without passing 0.
        if (self->turnDelta > 0.0f) {
            self->turnDelta -= amount;
            if (self->turnDelta < 0.0f) {
                self->turnDelta = 0.0f;
            }
        } else if (self->turnDelta < 0.0f) {
            self->turnDelta += amount;
            if (self->turnDelta > 0.0f) {
                self->turnDelta = 0.0f;
            }
        }
        AT(float, self, 0x684) = turned + startHeading;
    }
    CallThis<void>(VFUNC(self, 0x1C0), self, AT(float, self, 0x684), (int32_t)1);  // SetHeading
}

// A foot comes down: its sound, the noise others can hear, and a footprint on material F.
static void MakeFootstep(CPed* self, bool firstFoot, bool secondFoot)
{
    const float foot = secondFoot ? 1.0f : 0.0f;
    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    if (CPedBodyAnim_t_IsSneakWalking_007CCDE0(bodyAnim) != 0 || CPedBodyAnim_t_IsSneakRunning_004903F0(bodyAnim) != 0) {
        // A player who sneaks at walking pace is silent.
        if (self->classFlags != CLASS_PLAYER || CPedBodyAnim_t_IsSneakWalking_007CCDE0(self->m_pBodyAnim) == 0) {
            cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0xF, foot);
        }
    } else if (CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) != 0 ||
               CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim) != 0) {
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0x11, foot);
    } else {
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0x10, foot);
    }
    if (self->pedState == 0x13) {
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0x25, 0.0f);
    }
    CPed_TriggerMoveNoise_0050E340(self);

    uint16_t material;
    void* triangle = CCharacter_GetGroundTriangle_004F6390(self);
    if (triangle != nullptr) {
        material = MaterialManager_t_GetTriangleMaterial_005BC720(self->groundSector, self->groundMesh, triangle);
    } else if (!self->onGroundMesh) {
        material = (uint16_t)self->groundMaterial;
    } else {
        return;
    }
    if (material == 0xF) {
        bool stepEffect = self->moveMode == 3 || (self->classFlags != CLASS_PLAYER && self->moveMode == 2);
        CPed_LeaveFootprint_005012B0(self, stepEffect, firstFoot);
    }
}

// Body states that walk or run: footsteps at two points of the walk cycle, and the torso kept in
// time with the legs.
// @fn 0x0050E780 void(ecx)
extern "C" void CPed_UpdateBodyMove_0050E780(CPed* self)
{
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_400, 0);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_800, 0);
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_4000, self->pedState >= 10 || (self->pedFlags & PED_FLAG_200) != 0 ? 1 : 0);

    CPedTorsoAnim_t* torsoAnim = self->m_pTorsoAnim;
    if ((torsoAnim->m_state == 0xC || torsoAnim->m_state == 0xD) && torsoAnim->m_pCurAnim != nullptr) {
        ((CAnimBlendAssociation*)torsoAnim->m_pCurAnim)->flags &= 0xFFFD;  // not playing by itself
    }

    CPedBodyAnim_t* bodyAnim = self->m_pBodyAnim;
    CAnimBlendAssociation* anim = GetActiveAnim(bodyAnim);
    if (bodyAnim->m_blendDone != 0) {
        const float totalTime = Hierarchy(anim)->totalTime;
        float now = anim->currentTime / totalTime;
        float previousTime = anim->currentTime - anim->timeStep;
        float before = previousTime / totalTime;
        float firstStep = 0.25f;
        float secondStep = 0.75f;
        if (self->pedState == 0x12) {
            firstStep = 0.51f;
            secondStep = 0.95f;
        }
        bool firstFoot = now >= firstStep && before < firstStep;
        bool secondFoot = now >= secondStep && before < secondStep;
        if (firstFoot || secondFoot) {
            MakeFootstep(self, firstFoot, secondFoot);
        }
    }

    if (self->combatStanceTimer > g_CombatStanceTimeMoving_0069919C) {
        self->combatStanceTimer = g_CombatStanceTimeMoving_0069919C;
    }
    CallThis<void>(VFUNC(self, 0x1C4), self);  // FinishWeaponSwitch

    torsoAnim = self->m_pTorsoAnim;
    int32_t torsoState = torsoAnim->m_state;
    if (torsoState == 0xC || torsoState == 0xD || torsoState == 1 || torsoState == 2) {
        CAnimBlendAssociation_SetCurrentTime_004AAA10((CAnimBlendAssociation*)torsoAnim->m_pCurAnim,
                                                      GetActiveAnim(self->m_pBodyAnim)->currentTime);
    }
    if (ColData(self)->useBoxTest != 0) {
        CPed_EndMatrixBlend_004FF260(self, 1);
        ColData(self)->useBoxTest = 0;
    }
}

// The matrix that turns the Z axis to dir, or no rotation when they are (almost) parallel.
static void SetRotationToDirection(Matrix* matrix, const Vec4* dir)
{
    float cosAngle = Vec3_Dot_0060D8E0(dir, &g_AxisZ_006B3238);
    if (cosAngle < -1.0f) {
        cosAngle = -1.0f;
    }
    if (cosAngle > 1.0f) {
        cosAngle = 1.0f;
    }
    if (cosAngle != 1.0f && cosAngle != -1.0f) {
        Vec4 axis;
        float cosine = Vec3_Dot_0060D8E0(dir, &g_AxisZ_006B3238);
        Vec3_Cross_0060D910(&axis, dir, &g_AxisZ_006B3238);
        if (!(Vec3_LengthSquared_0060DA30(&axis) < 0.01f)) {
            Vec3Normalise_0041A840(&axis);
            float degrees = (float)(-(double)ACos_004226E0(cosine) * 180.0 / 3.1415927f);
            Matrix_SetRotateAxisAngle_0057E440(matrix, &axis, degrees);
            return;
        }
    }
    Matrix_SetIdentity_0057E390(matrix);
}

// The blow of a grapple attack lands: recoil, sounds, blood, and damage to the partner.
static void LandGrappleBlow(CPed* self, CWeaponCollectable* weapon, float damage)
{
    if (self->classFlags == CLASS_PLAYER || self->grapplePartner->classFlags == CLASS_PLAYER) {
        Vec2 kick = {-10.0f, 0.0f};
        CPlayer_StartRecoil_005983D0(g_Player_00789490, &kick, 0.2f, 1);
    }
    if (self->grapplePartner->classFlags == CLASS_PLAYER) {
        cDMAudio_PlayOneShot_004C5400(self->soundEntityId, 0x15, 1.0f);
        NullStub_004E1150();
        cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, 0x19, self, 1, 1);
        uint32_t damageBits;  // this stub was given a float
        memcpy(&damageBits, &damage, 4);
        aAI_EntityInterface_NullStub_ret4_004670B0(damageBits);
    } else {
        self->grapplePartner->events328 |= 4;
        if (self->classFlags == CLASS_PLAYER) {
            aAI_EntityInterface_NullStub_ret4_004670B0(1);
        }
    }

    CWeaponCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    item->currentShot = item->primaryShot;

    Frame_t* bone = CPed_GetBoneNode_004F7E00(self, 0x433);
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    Vec4 hitPosition = *(Vec4*)bone->world.m[3];
    CPed* partner = self->grapplePartner;
    cDMAudio_ReportCollision_004C5570((word_t)&hitPosition, (word_t)weapon, (word_t)partner,
                                      AT(uint16_t, weapon->typeData, 0x54), AT(uint16_t, partner->typeData, 0x54),  // material
                                      50.0f, 0.0f);

    // Blood flies from the partner towards the attacker.
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, RootPosition(self), RootPosition(self->grapplePartner));
    Matrix fxMatrix;
    Sub_00476DE0(&fxMatrix);
    Vec3Normalise_0041A840(&direction);
    SetRotationToDirection(&fxMatrix, &direction);
    *(Vec4*)fxMatrix.m[3] = hitPosition;
    FxSystem_t* fx = FxManager_t_CreateFxSystem_0057A950(&g_FxManager_0076BF38, "LBLOOD8", &fxMatrix, 0, 0);
    if (fx != nullptr) {
        FxSystem_t_PlayAndKill2_0057C8C0(fx);
    }

    ((CAutoPed*)self->grapplePartner)->lastAttacker = self;
    partner = self->grapplePartner;
    if ((partner->flags & ENTITY_FLAG_100) == 0 && (double)partner->health - damage <= 0.0001f) {
        CPedBodyAnim_t_SetStateGrappleBreakDeath_007CDA90(self->m_pBodyAnim);
    } else {
        CallThis<void>(VFUNC(partner, 0x54), partner, damage, (int32_t)1, self, (int32_t)0);  // take damage
    }
    CPed_SetPedFlag_004F95C0(self, PED_FLAG_1, 1);
}

// Body states 23 to 25, hitting the ped held in a grapple: keeps the partner in the matching state
// and lands the blow once, at the time the weapon's type data gives.
// @fn 0x0050EBD0 void(ecx)
extern "C" void CPed_UpdateBodyGrappleAttack_0050EBD0(CPed* self)
{
    CAnimBlendAssociation* anim = GetActiveAnim(self->m_pBodyAnim);
    CPed_StopTorsoAction_004FE010(self, 1);
    if ((self->pedFlags & PED_FLAG_40000) == 0) {
        return;
    }
    CAnimBlendAssociation_SetFinishCallback_004AADD0(anim, (word_t)OnGrappleAttackEnd_0050DC10, (word_t)self);

    if (self->grapplePartner->m_pBodyAnim->currentState != self->m_pBodyAnim->currentState) {
        CPedBodyAnim_t_StartGrappleAttackIndex_007CE3E0(self->grapplePartner->m_pBodyAnim, -1);
        CPedBodyAnim_t_ChangeState_0048E970(self->grapplePartner->m_pBodyAnim, 0);
        CPedBodyAnim_t_Update_00410BA9(self->grapplePartner->m_pBodyAnim);
        if (self->grapplePartner->classFlags == CLASS_PLAYER) {
            AT(float, self->grapplePartner, 0x122C) = Hierarchy(anim)->totalTime;  // time left to break free (?)
        }
    } else {
        CPed_SyncAnimTimeWithPed_004F8FD0(self, self->grapplePartner, 0.0f);
    }

    CWeaponCollectable* weapon = CCharacter_GetCurrentInventoryItem_00421A6F(self);
    const CMeleeWeaponTypeData* data = (CMeleeWeaponTypeData*)((CWeapon*)weapon->primaryShot)->typeData;
    bool hitsPlayer = self->grapplePartner->classFlags == CLASS_PLAYER;
    // The original leaves both unset in any other state.
    float damage = 0.0f;
    float hitTime = 0.0f;
    switch (self->m_pBodyAnim->currentState) {
    case BODY_GRAPPLE_ATTACK_1:
        damage = hitsPlayer ? data->grappleDamagePlayer.x : data->grappleDamage.x;
        hitTime = data->grappleDamageTimes.x;
        break;
    case BODY_GRAPPLE_ATTACK_2:
        damage = hitsPlayer ? data->grappleDamagePlayer.y : data->grappleDamage.y;
        hitTime = data->grappleDamageTimes.y;
        break;
    case BODY_GRAPPLE_ATTACK_3:  // the original uses the second damage here, not the third
        damage = hitsPlayer ? data->grappleDamagePlayer.y : data->grappleDamage.y;
        hitTime = data->grappleDamageTimes.z;
        break;
    }

    if (!(anim->currentTime >= hitTime)) {
        CPed_SetPedFlag_004F95C0(self, PED_FLAG_1, 0);
    } else if ((self->pedFlags & PED_FLAG_1) == 0) {
        LandGrappleBlow(self, weapon, damage);
    }
}
