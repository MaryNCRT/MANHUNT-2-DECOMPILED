// Hunter sight (CVision_t) helpers, and the CAutoPed calls that start each act of an AI ped.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AIEntity_t.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CHunterTypeData.h"
#include "mh2/classes/CLeader.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedActController.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedMotion.h"
#include "mh2/classes/CPedPerception_t.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CSenses.h"
#include "mh2/classes/CVision_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/cAI_IdentifierManager_t.h"
#include "mh2/classes/cGEN_Timer_t.h"
#include "mh2/classes/neo_EntityFadeController.h"

// CAutoPed::actState
enum {
    ACT_IDLE = 0x00,
    ACT_FOLLOW = 0x02,  // (?)
    ACT_EVADE = 0x07,
    ACT_ORBIT = 0x08,
    ACT_USE = 0x0A,
    ACT_0B = 0x0B,
    ACT_PATROL = 0x0C,
    ACT_GOTO_POSITION_0D = 0x0D,
    ACT_PATROL_0E = 0x0E,
    ACT_BLIND_MELEE_COMBAT = 0x11,
    ACT_BLIND_GUN_COMBAT = 0x15,
    ACT_16 = 0x16,
    ACT_DEAD = 0x1B,
};

enum { ENTITY_FLAG_800 = 0x800 };           // CEntity::flags; such a ped takes no new act
enum { PED_FLAG_4000000 = 0x4000000 };      // CPed::pedFlags
enum { VISION_NOT_SEEN = 9 };               // CVision_t::result

// Collision materials
enum {
    MATERIAL_04 = 0x04,
    MATERIAL_1E = 0x1E,
    MATERIAL_20 = 0x20,
    MATERIAL_35 = 0x35,
};

// AI sounds
enum {
    AI_SOUND_COLLISION_18 = 0x18,
    AI_SOUND_COLLISION_1A = 0x1A,
};

extern "C" {
// Vision settings read from the vision data file.
extern float g_VisionViewDistance_0069386C;
extern float g_DarkLightThreshold_00693878;
extern float g_VisionFlashlightLightLevel_006938B4;
extern float g_VisionNormalFov_006938DC;
extern float g_VisionAlertedFov_006938E0;
extern float g_VisionSearchingFov_006938E4;
extern float g_VisionFovY_006938E8;
extern float g_VisionLongRangeDistance_00693900;
extern float g_VisionLongRange78_00693904;
extern float g_VisionLongRangeTooClose_00693908;
extern float g_VisionLongRangeFovX_0069390C;
extern float g_VisionLongRangeFovY_00693910;
extern float g_VisionLightBias_006EB034;

// The peds that can be seen, and a world-space collision sphere for each.
extern CEntity* g_VisionTargets_006EB01C[];
extern ColSphere_t** g_VisionTargetWorldSpheres_006EB02C;
extern uint32_t g_NumVisionTargets_006EB030;

extern cAI_IdentifierManager_t g_AiIdentifierManager_006E5968;
extern uint8_t g_AiSoundManager_006E4B28[];
extern int32_t g_UnloadedWorldResult_00704FF8;  // what a query answers outside the loaded world

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void NullStub_004E1150();
void _invalid_parameter_noinfo_00618954();
void String_t_Dtor_005FDB40(void* self);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
int32_t CCollectable_IsLightConeEnabled_00527210(CCollectable* self);
float CCharacter_GetLightLevel_004F6180(CPed* self);
void ViewFrustum_t_Set_00433756(ViewFrustum_t* self, float fovX, float fovY, float distance);
void* ViewFrustum_t_Init_004D4700(ViewFrustum_t* self, void* matrix, float fovX, float fovY, float distance);
void CVision_t_UpdateFrustum_004A9100(CVision_t* self);
int32_t CVision_t_TestPeripheral_004A9680(CVision_t* self, CEntity* entity, ColSphere_t* sphere);
int32_t CVision_t_SeeTargetPed_004AA050(CVision_t* self, uint8_t index, float distanceScale);
int32_t CVision_t_SeeEntity_004AA2A0(CVision_t* self, CEntity* entity);
AIEntity_t* cAI_IdentifierManager_t_GetAiEntity_0042C190(cAI_IdentifierManager_t* self, CEntity* entity);
int32_t AIEntity_t_IsScriptedOrDebugState_00402D00(AIEntity_t* self);
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, void* source, int32_t a3, int32_t a4);

void CLeader_Dtor_00522B60(CLeader* self);
void CPedTypeData_Destructor_004DFC80(CPedTypeData* self);

void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
int32_t cGEN_Timer_t_GetTimeFromNow_00569B70(int32_t seconds);
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
int32_t CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsMovingDeadBodyGas_0050C830(CPedBodyAnim_t* self);
void EntityFadeController_Update_00584080(neo_EntityFadeController* self);
void CPed_PreProcess_0050BD90(CPed* self);

bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);
word_t Graph_GetClimbCost_004152E0();
void Graph_SetClimbCost_004152D0(word_t cost);
void CPedMotion_SetArriveDistancesDefault_004269DC(CPedMotion* self, int32_t shorter);
void CPedMotion_SetFollowMode_0049A7B0(CPedMotion* self, int32_t slack);
void CNavigation_ReleaseNode_00427FDC(CNavigation* self);

int32_t CAutoPed_StopAct_0051CD20(CAutoPed* self);
void CPedAct_EndSubAct_00474370(CPedAct* self);
void CPedActController_StartIdle_00474FE0(CPedActController* self, void* direction);
void CPedActController_StartGoto_004748B0(CPedActController* self, CAutoPed* target);
void CPedActController_StartGotoSlot7_00474860(CPedActController* self, void* node, const Vec4* finalPosition);
void CPedActController_StartUse_00474F10(CPedActController* self, void* useable);
void CPedActController_StartPatrol_00474F70(CPedActController* self, void* path, int32_t forward);
void CPedActController_StartBlindMeleeCombat_00474DA0(CPedActController* self, void* node, const Vec3* target);
void CPedActController_StartBlindGunCombatV8_00474DF0(CPedActController* self, void* node, const void* from, const Vec3* target, float distance);
void CPedActController_StartBlindGunCombatV7_00474E50(CPedActController* self, void* node, const void* from, CEntity* target, float distance);
void CPedActController_StartBlindGunCombat_00474EB0(CPedActController* self, void* node, const void* from, CAutoPed* target, float distance);
void CPedActController_StartEvade_00474960(CPedActController* self, void* target, float distance);
void CPedActController_StartOrbit_004749C0(CPedActController* self, void* target, float maxRadius, float minRadius);
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x004E1150 void()
// @abi 0x00618954 void()
// @abi 0x005FDB40 void(ecx)
// @abi 0x005C0880 void(ecx)
// @abi 0x00421A6F eax(ecx)
// @abi 0x00527210 eax(ecx)
// @abi 0x004F6180 st0(ecx)
// @abi 0x00433756 void(ecx,s0,s1,s2)
// @abi 0x004D4700 eax(ecx,s0,s1,s2,s3)
// @abi 0x004A9100 void(ecx)
// @abi 0x004A9680 eax(ecx,s0,s1)
// @abi 0x004AA050 eax(ecx,s0:b,s1)
// @abi 0x004AA2A0 eax(ecx,s0)
// @abi 0x0042C190 eax(ecx,s0)
// @abi 0x00402D00 eax(ecx)
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
// @abi 0x00522B60 void(ecx)
// @abi 0x004DFC80 void(ecx)
// @abi 0x00569A90 eax(ecx)
// @abi 0x00569B70 eax(s0)
// @abi 0x00569B60 void(ecx)
// @abi 0x00420370 eax(ecx)
// @abi 0x004757C0 eax(ecx)
// @abi 0x004891D0 eax(ecx)
// @abi 0x0050C830 eax(ecx)
// @abi 0x00584080 void(ecx)
// @abi 0x0050BD90 void(ecx)
// @abi 0x0057DE70 al(s0,s1,s2)
// @abi 0x004152E0 eax()
// @abi 0x004152D0 void(s0)
// @abi 0x004269DC void(ecx,s0)
// @abi 0x0049A7B0 void(ecx,s0)
// @abi 0x00427FDC void(ecx)
// @abi 0x0051CD20 eax(ecx)
// @abi 0x00474370 void(ecx)
// @abi 0x00474FE0 void(ecx,s0)
// @abi 0x004748B0 void(ecx,s0)
// @abi 0x00474860 void(ecx,s0,s1)
// @abi 0x00474F10 void(ecx,s0)
// @abi 0x00474F70 void(ecx,s0,s1)
// @abi 0x00474DA0 void(ecx,s0,s1)
// @abi 0x00474DF0 void(ecx,s0,s1,s2,s3)
// @abi 0x00474E50 void(ecx,s0,s1,s2,s3)
// @abi 0x00474EB0 void(ecx,s0,s1,s2,s3)
// @abi 0x00474960 void(ecx,s0,s1)
// @abi 0x004749C0 void(ecx,s0,s1,s2)

// Is the ped holding a light source that is switched on?
// @fn 0x004A8EC0 eax(s0)
extern "C" int32_t IsFlashlightLit_004A8EC0(CPed* ped)
{
    if (!ped) {
        return 0;
    }
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(ped);
    if (!item || !((CCollectableTypeData*)item->typeData)->torchLight) {
        return 0;
    }
    return CCollectable_IsLightConeEnabled_00527210(item);
}

// Distance as a share of the furthest distance that can be seen, at most 1.
// @fn 0x004A8EF0 st0(ecx,s0)
extern "C" float CVision_t_GetDistanceRatio_004A8EF0(CVision_t* self, float distance)
{
    if (self->maxDistance < distance) {
        distance = self->maxDistance;
    }
    return (float)((double)distance / self->maxDistance);
}

// @fn 0x004A8F20 eax(ecx,s0,s1)
extern "C" int32_t CVision_t_IsTooClose_004A8F20(CVision_t* self, int32_t visible, float distance)
{
    return visible && self->tooCloseDistance > distance;
}

// The world matrix of the entity's root frame, brought up to date first.
// @fn 0x00434B3C eax(ecx)
extern "C" Matrix* CEntity_GetWorldMatrix_00434B3C(CEntity* self)
{
    Frame_t* frame = ((Clump_t*)self->clump)->rootFrame;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &frame->world;
}

// @fn 0x004B8580 void(ecx)
extern "C" void CVision_t_Destructor_CVision_004B8580(CVision_t* self)
{
    void* frustum = self->frustum;
    if (frustum) {
        NullStub_004E1150();  // the frustum's empty destructor
        Mem_Free_00580EF0(frustum);
    }
    if (self->matrix) {
        Mem_Free_00580EF0(self->matrix);
    }
    if (self->viewMatrix) {
        Mem_Free_00580EF0(self->viewMatrix);
    }
}

// Switches to the fixed long range cone, used while aiming. Distance 0 means the default one;
// a given distance only changes the frustum, not maxDistance.
// @fn 0x004A9470 void(ecx,s0)
extern "C" void CVision_t_SetLongRangeVision_004A9470(CVision_t* self, float distance)
{
    if (distance == 0.0f) {
        distance = g_VisionLongRangeDistance_00693900;
    }
    ViewFrustum_t_Set_00433756((ViewFrustum_t*)self->frustum, g_VisionLongRangeFovX_0069390C, g_VisionLongRangeFovY_00693910,
                               distance);
    self->longRange = 1;
    self->maxDistance = g_VisionLongRangeDistance_00693900;
    AT(float, self, 0x78) = g_VisionLongRange78_00693904;
    self->tooCloseDistance = g_VisionLongRangeTooClose_00693908;
    CVision_t_UpdateFrustum_004A9100(self);
}

// Makes a new view frustum, as wide as the alert state asks for. Does nothing in long range vision.
// @fn 0x004A94E0 void(ecx)
extern "C" void CVision_t_SetNormalFrustum_004A94E0(CVision_t* self)
{
    if (self->longRange) {
        return;
    }
    void* old = self->frustum;
    if (old) {
        NullStub_004E1150();  // the frustum's empty destructor
        Mem_Free_00580EF0(old);
    }

    float fov = g_VisionNormalFov_006938DC;
    if (!self->normalActive) {
        fov = self->alertedActive ? g_VisionAlertedFov_006938E0 : g_VisionSearchingFov_006938E4;
    }

    void* frustum = Mem_Alloc_00580ED0(sizeof(ViewFrustum_t));
    if (frustum) {
        frustum = ViewFrustum_t_Init_004D4700((ViewFrustum_t*)frustum, self->viewMatrix, fov, g_VisionFovY_006938E8,
                                              g_VisionViewDistance_0069386C);
    }
    self->frustum = frustum;
    self->fov = fov;
    self->nearClip = g_VisionFovY_006938E8;  // really the vertical fov
    self->viewDistance = g_VisionViewDistance_0069386C;
    CVision_t_UpdateFrustum_004A9100(self);
}

// How brightly lit the ped is for the eyes of hunters. In the dark a lit flashlight gives it away.
// @fn 0x004A9630 st0(s0)
extern "C" float GetPedLightLevel_004A9630(CPed* ped)
{
    float light = (float)((double)CCharacter_GetLightLevel_004F6180(ped) + g_VisionLightBias_006EB034);
    if (g_DarkLightThreshold_00693878 > light) {
        return IsFlashlightLit_004A8EC0(ped) ? g_VisionFlashlightLightLevel_006938B4 : 0.0f;
    }
    return light;
}

// Reads the ped's alert state and makes a new frustum when it changed.
// @fn 0x004AA200 void(ecx)
extern "C" void CVision_t_UpdateAlertState_004AA200(CVision_t* self)
{
    CAutoPed* ped = (CAutoPed*)((CSenses*)self->senses)->ped;
    uint32_t bodyFlags = ((CPedPerception_t*)ped->perception)->bodyFlags;
    int32_t searching = (bodyFlags & 0x600) != 0;
    int32_t alerted = (bodyFlags & 0x100) != 0;
    int32_t normal = !searching && !alerted;

    self->peripheralEnabled = 0;
    AIEntity_t* aiEntity = cAI_IdentifierManager_t_GetAiEntity_0042C190(&g_AiIdentifierManager_006E5968, ped);
    if (aiEntity) {
        self->peripheralEnabled = AIEntity_t_IsScriptedOrDebugState_00402D00(aiEntity);
    }

    if ((searching && self->searchingActive) || (alerted && self->alertedActive) || (normal && self->normalActive)) {
        return;
    }
    self->searchingActive = searching;
    self->alertedActive = alerted;
    self->normalActive = normal;
    CVision_t_SetNormalFrustum_004A94E0(self);
}

// @fn 0x0042E4D0 eax(ecx,s0)
extern "C" int32_t CVision_t_SeeEntityPeripheral_0042E4D0(CVision_t* self, CEntity* entity)
{
    if (!self->peripheralEnabled || self->longRange) {
        return VISION_NOT_SEEN;
    }
    ColSphere_t** worldSpheres = AT(ColSphere_t**, entity->collisionObject, 0x18);
    return CVision_t_TestPeripheral_004A9680(self, entity, worldSpheres[0]);
}

// The same for one of the registered vision targets.
// @fn 0x004AE680 eax(ecx,s0:b)
extern "C" int32_t CVision_t_SeeTargetPedPeripheral_004AE680(CVision_t* self, uint8_t index)
{
    if (!self->peripheralEnabled || self->longRange) {
        return VISION_NOT_SEEN;
    }
    return CVision_t_TestPeripheral_004A9680(self, g_VisionTargets_006EB01C[index],
                                             g_VisionTargetWorldSpheres_006EB02C[index]);
}

// How well the ped is seen, 0 to 4, or 9 when it is not. Looks straight ahead first, then in the
// corner of the eye.
// @fn 0x004AA7A0 eax(ecx,s0,s1)
extern "C" int32_t CVision_t_SeePed_004AA7A0(CVision_t* self, CPed* ped, float distanceScale)
{
    if (!ped) {
        return VISION_NOT_SEEN;
    }
    for (uint8_t i = 0; i < g_NumVisionTargets_006EB030; i++) {
        if (g_VisionTargets_006EB01C[i] == ped) {
            int32_t result = CVision_t_SeeTargetPed_004AA050(self, i, distanceScale);
            if (result == VISION_NOT_SEEN) {
                result = CVision_t_SeeTargetPedPeripheral_004AE680(self, i);
            }
            return result;
        }
    }

    // Not a registered target. Unloaded parts of the world count as blocking (?) during the test.
    bool previous = g_UnloadedWorldResult_00704FF8 != 0;
    g_UnloadedWorldResult_00704FF8 = 1;
    int32_t result = CVision_t_SeeEntity_004AA2A0(self, ped);
    g_UnloadedWorldResult_00704FF8 = previous;
    if (result == VISION_NOT_SEEN) {
        result = CVision_t_SeeEntityPeripheral_0042E4D0(self, ped);
    }
    return result;
}

// Lets the AI hear a hard enough collision. The noise comes from A when its material is a noisy
// one, else from B when B's is.
// @fn 0x004B54D0 void(s0,s1,s2:b,s3:b,s4)
extern "C" void RaiseCollisionNoise_004B54D0(CEntity* entityA, CEntity* entityB, uint8_t materialA, uint8_t materialB,
                                             float intensity)
{
    bool fromA;
    int32_t sound;
    if (materialA == MATERIAL_04 || materialA == MATERIAL_35) {
        fromA = true;
        sound = AI_SOUND_COLLISION_1A;
    } else if (materialA >= MATERIAL_1E && materialA <= MATERIAL_20) {
        fromA = true;
        sound = AI_SOUND_COLLISION_18;
    } else if (materialB >= MATERIAL_1E && materialB <= MATERIAL_20) {
        fromA = false;
        sound = AI_SOUND_COLLISION_18;
    } else if (materialB == MATERIAL_35) {  // 4 is not looked for here
        fromA = false;
        sound = AI_SOUND_COLLISION_1A;
    } else {
        return;
    }

    if (intensity > 20.0f) {
        CEntity* source = fromA ? entityA : entityB;
        if (source) {
            cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, sound, source, 1, 1);
        }
    }
}

// @fn 0x004D2430 eax(ecx)
extern "C" uint32_t CPedSpace_GetNearbyEntityCount_004D2430(CPedSpace* self)
{
    CEntity** begin = (CEntity**)self->entitiesBegin;
    return begin ? (uint32_t)((CEntity**)self->entitiesEnd - begin) : 0;
}

// @fn 0x004D2450 eax(ecx)
extern "C" uint32_t CPedSpace_GetNearbyPedCount_004D2450(CPedSpace* self)
{
    CPed** begin = (CPed**)self->pedsBegin;
    return begin ? (uint32_t)((CPed**)self->pedsEnd - begin) : 0;
}

// Bounds-checked std::vector access.
// @fn 0x007D8EA0 eax(ecx,s0)
extern "C" CPed* CPedSpace_GetNearbyPed_007D8EA0(CPedSpace* self, uint32_t index)
{
    CPed** begin = (CPed**)self->pedsBegin;
    if (!begin || index >= (uint32_t)((CPed**)self->pedsEnd - begin)) {
        _invalid_parameter_noinfo_00618954();
    }
    return ((CPed**)self->pedsBegin)[index];
}

// @fn 0x004E1280 eax(ecx,s0:b)
extern "C" CLeader* CLeader_DeletingDtor_004E1280(CLeader* self, uint8_t flags)
{
    CLeader_Dtor_00522B60(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x004F5A10 eax(ecx,s0:b)
extern "C" CHunterTypeData* CHunterTypeData_ScalarDeletingDtor_004F5A10(CHunterTypeData* self, uint8_t flags)
{
    String_t_Dtor_005FDB40(&self->leader);
    CPedTypeData_Destructor_004DFC80(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Notes when the ped starts to move noisily: the flag at 6B0 is set, and 6B4 holds the time one
// second later. Both are cleared when it stops.
// @fn 0x0050E2A0 void(ecx)
extern "C" void CPed_UpdateMoveNoiseTimer_0050E2A0(CPed* self)
{
    cGEN_Timer_t timer;
    cGEN_Timer_t_Ctor_00569A90(&timer);
    if (CPedBodyAnim_t_IsAnimInRange1DTo3C_00420370(self->m_pBodyAnim) ||
        CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) || CPedBodyAnim_t_IsSprinting_004891D0(self->m_pBodyAnim) ||
        CPedBodyAnim_t_IsMovingDeadBodyGas_0050C830(self->m_pBodyAnim)) {
        if (!self->movingNoisily) {
            self->movingNoisily = 1;
            AT(int32_t, self, 0x6B4) = cGEN_Timer_t_GetTimeFromNow_00569B70(1);
        }
    } else {
        self->movingNoisily = 0;
        AT(int32_t, self, 0x6B4) = 0;
    }
    cGEN_Timer_t_Dtor_00569B60(&timer);
}

// The position of the combat target, or null without a target.
// @fn 0x0051C640 eax(ecx)
extern "C" Vec4* CCombat_t_GetTargetPosition_0051C640(CCombat_t* self)
{
    return self->hasTarget ? &self->targetPosition : nullptr;
}

// @fn 0x0051C660 void(ecx)
extern "C" void CAutoPed_PreProcess_0051C660(CAutoPed* self)
{
    if (!(self->pedFlags & PED_FLAG_4000000)) {
        CPed_PreProcess_0050BD90(self);
        return;
    }
    if (self->fadeController) {
        EntityFadeController_Update_00584080(self->fadeController);
    }
    CallThis<void>(VFUNC(self->physics, 0x38), self->physics);
}

// The functions below each start one act. They return 0, and do nothing, when the ped has entity
// flag 800.

// Walks to a node, then to a final position. That one is raised by 1, and dropped when it is the
// node's own. (A node starts with its position.)
// @fn 0x0051CC30 eax(ecx,s0,s1)
extern "C" int32_t CAutoPed_GotoPositionActD_0051CC30(CAutoPed* self, void* node, const Vec4* finalPosition)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_GOTO_POSITION_0D;
    ((CNavigation*)self->navigation)->run = 0;

    Vec4 raised;
    const Vec4* destination = nullptr;
    if (finalPosition && !Vec4NearlyEqual_0057DE70(finalPosition, (const Vec4*)node, 1e-5f)) {
        raised = *finalPosition;
        raised.y += 1.0f;
        destination = &raised;
    }
    CPedActController_StartGotoSlot7_00474860(self->actController, node, destination);
    return 1;
}

// Unlike the others this one always works.
// @fn 0x0051CCE0 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartIdle_0051CCE0(CAutoPed* self, void* direction)
{
    self->actState = ACT_IDLE;
    CPedActController_StartIdle_00474FE0(self->actController, direction);
    ((CNavigation*)self->navigation)->run = 1;
    return 1;
}

// The act of a dying ped: ends the current one and gives up its navigation node.
// @fn 0x0051CD60 eax(ecx)
extern "C" int32_t CAutoPed_StartAct1B_0051CD60(CAutoPed* self)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_DEAD;
    CPedAct_EndSubAct_00474370(self->actController);
    CallThis<void>(VFUNC(self->navigation, 0x10), self->navigation, (int32_t)0);
    CNavigation_ReleaseNode_00427FDC((CNavigation*)self->navigation);
    ((CNavigation*)self->navigation)->run = 1;
    return 1;
}

// Goes after another ped, with a climb cost of 4 while the path is made.
// @fn 0x0051CDC0 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartAct2_0051CDC0(CAutoPed* self, CAutoPed* target)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_FOLLOW;
    CPedMotion_SetArriveDistancesDefault_004269DC(self->motion, 1);
    CPedMotion_SetFollowMode_0049A7B0(self->motion, 1);
    self->motion->m_speed = 0.75f;
    ((CNavigation*)self->navigation)->run = 1;

    word_t climbCost = Graph_GetClimbCost_004152E0();
    Graph_SetClimbCost_004152D0(4);
    CPedActController_StartGoto_004748B0(self->actController, target);
    Graph_SetClimbCost_004152D0(climbCost);
    return 1;
}

// StopAct puts actState straight back to idle.
// @fn 0x0051CE50 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartActB_0051CE50(CAutoPed* self, word_t)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_0B;
    ((CNavigation*)self->navigation)->run = 1;
    CAutoPed_StopAct_0051CD20(self);
    return 1;
}

// @fn 0x0051CE90 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartUse_0051CE90(CAutoPed* self, void* useable)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_USE;
    ((CNavigation*)self->navigation)->run = 1;
    CPedActController_StartUse_00474F10(self->actController, useable);
    return 1;
}

// @fn 0x0051CED0 eax(ecx,s0,s1)
extern "C" int32_t CAutoPed_StartPatrol_0051CED0(CAutoPed* self, void* path, int32_t forward)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_PATROL;
    ((CNavigation*)self->navigation)->run = 1;
    CPedActController_StartPatrol_00474F70(self->actController, path, forward);
    return 1;
}

// @fn 0x0051CF20 eax(ecx,s0,s1)
extern "C" int32_t CAutoPed_StartPatrolActE_0051CF20(CAutoPed* self, void* path, int32_t forward)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_PATROL_0E;
    ((CNavigation*)self->navigation)->run = 0;
    CPedActController_StartPatrol_00474F70(self->actController, path, forward);
    return 1;
}

// @fn 0x0042BAF6 eax(ecx,s0,s1)
extern "C" int32_t CAutoPed_StartBlindMeleeCombat_0042BAF6(CAutoPed* self, void* node, const Vec3* target)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_BLIND_MELEE_COMBAT;
    ((CNavigation*)self->navigation)->run = 1;
    CPedActController_StartBlindMeleeCombat_00474DA0(self->actController, node, target);
    return 1;
}

// Blind gun combat goes to a node and fights from a position there. The target is a position in A, an
// entity in B and a ped in C, each through its own virtual function of the act.
// @fn 0x0051CFC0 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CAutoPed_StartBlindGunCombatA_0051CFC0(CAutoPed* self, void* node, const void* from, const Vec3* target,
                                                          float distance)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_BLIND_GUN_COMBAT;
    ((CNavigation*)self->navigation)->run = 1;
    CPedActController_StartBlindGunCombatV8_00474DF0(self->actController, node, from, target, distance);
    return 1;
}

// @fn 0x0051D020 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CAutoPed_StartBlindGunCombatB_0051D020(CAutoPed* self, void* node, const void* from, CEntity* target,
                                                          float distance)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_BLIND_GUN_COMBAT;
    ((CNavigation*)self->navigation)->run = 1;
    CPedActController_StartBlindGunCombatV7_00474E50(self->actController, node, from, target, distance);
    return 1;
}

// @fn 0x0051D080 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CAutoPed_StartBlindGunCombatC_0051D080(CAutoPed* self, void* node, const void* from, CAutoPed* target,
                                                          float distance)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_BLIND_GUN_COMBAT;
    ((CNavigation*)self->navigation)->run = 1;
    CPedActController_StartBlindGunCombat_00474EB0(self->actController, node, from, target, distance);
    return 1;
}

// StopAct puts actState straight back to idle.
// @fn 0x0051D0E0 eax(ecx,s0)
extern "C" int32_t CAutoPed_StartAct16_0051D0E0(CAutoPed* self, word_t)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_16;
    ((CNavigation*)self->navigation)->run = 1;
    CAutoPed_StopAct_0051CD20(self);
    return 1;
}

// @fn 0x0051D120 eax(ecx,s0,s1)
extern "C" int32_t CAutoPed_StartEvade_0051D120(CAutoPed* self, void* target, float distance)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_EVADE;
    ((CNavigation*)self->navigation)->run = 1;
    CPedActController_StartEvade_00474960(self->actController, target, distance);
    return 1;
}

// @fn 0x0051D170 eax(ecx,s0,s1,s2)
extern "C" int32_t CAutoPed_StartOrbit_0051D170(CAutoPed* self, void* target, float maxRadius, float minRadius)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    self->actState = ACT_ORBIT;
    ((CNavigation*)self->navigation)->run = 1;
    CPedActController_StartOrbit_004749C0(self->actController, target, maxRadius, minRadius);
    return 1;
}

// Hands the argument to virtual function 10 of the act controller; the AI's look-at code uses it.
// @fn 0x0051D1D0 eax(ecx,s0)
extern "C" int32_t CAutoPed_SetActLookAt_0051D1D0(CAutoPed* self, word_t target)
{
    if (self->flags & ENTITY_FLAG_800) {
        return 0;
    }
    CallThis<void>(VFUNC(self->actController, 0x10), self->actController, target);
    return 1;
}

// Is the body in state B or C and playing animation 11A?
// @fn 0x0051D240 eax(ecx)
extern "C" int32_t CAutoPed_IsBodyPlayingAnim11A_0051D240(CAutoPed* self)
{
    const CPedBodyAnim_t* anim = self->m_pBodyAnim;
    return (anim->currentState == 0xB || anim->currentState == 0xC) && anim->animIds[anim->currentState] == 0x11A;
}

// The ped's condition has a hit result (?), of kind 1.
// @fn 0x0051D290 eax(ecx)
extern "C" int32_t CAutoPed_IsHitResult1_0051D290(CAutoPed* self)
{
    return AT(int32_t, self->aiTimers, 0x38) != 0 && AT(int32_t, self->aiTimers, 0x3C) == 1;
}

// The same, of kind 2.
// @fn 0x0051D2B0 eax(ecx)
extern "C" int32_t CAutoPed_IsHitResult2_0051D2B0(CAutoPed* self)
{
    return AT(int32_t, self->aiTimers, 0x38) != 0 && AT(int32_t, self->aiTimers, 0x3C) == 2;
}
