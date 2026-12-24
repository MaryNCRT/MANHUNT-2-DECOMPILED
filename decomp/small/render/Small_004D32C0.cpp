// Small straight-line functions of the render code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/FadedEntityRenderer_t.h"
#include "mh2/classes/ShadowFader_t.h"
#include "mh2/classes/ShadowVolume_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/neo_CShadowPlane.h"
#include "mh2/classes/neo_EntityFadeController.h"

extern "C" {
void ViewFrustum_t_Set_00433756(void*, float, float, float);
void CEntity_Constructor_004E6750(void*, word_t);
void String_t_String_t_005FDE50(void*, word_t);
void String_t_Dtor_005FDB40(void*);
void CEntity_Destructor_004E79A0(void*);
uint8_t CInstanceData_t_GetString_00586F20(void*, word_t, void*);
word_t PtrList_t_PushFront_00556F10(void*, word_t);
void PtrList_t_Clear_00605A80(void*);
bool CutsceneCamera_t_Update_00582D40(void*, word_t);
uint8_t* ShaderManager_t_GetInstance_0060D7D0();
void ShaderManager_t_SetOverrideShader_0060D560(void*, word_t);
void Atomic_t_UpdateSkin_005B6F80(void*, bool);
uint8_t* MaterialList_t_GetMaterial_005C2E30(void*, word_t);
void Material_t_SetDualTexture_005C2C30(void*, word_t);
void Material_t_SetDualBlend_005C2CD0(void*, word_t, word_t);
void SetRenderState_0060BFC0(word_t, word_t);
uint8_t Texture_t_SetRenderTarget_005CA650(void*);
void CIm_t_Flush2D_00608730(word_t, word_t);
void GetRenderState_0060B790(word_t, word_t);
void Set2DMode_0060CC00(word_t);
void Sub_006365D0();
word_t ListCreateHead_005841D0();
void Sub_00636B00();
void Sub_00636CE0();
void Sub_00636D20();
void Sub_00636D30();
void Sub_00636DD0();
void Sub_00636E20();
extern uint8_t g_EmptyString_0063B731[];
extern uint8_t vt_neo_CShadowPlane_00661C3C[];
extern uint8_t g_00661CE4[];
extern uint8_t vt_neo_EntityFadeController_006684D4[];
extern uint8_t g_DefaultAspect_006D2574[];
extern uint8_t g_DefaultViewWidth_006D25F4[];
extern uint8_t g_ReferenceWidth_006D32AC[];
extern uint8_t g_ReferenceHeight_006D332C[];
extern uint8_t g_GameViewScaleY_006D382C[];
extern uint8_t g_SceneState_006DA1AC[];
extern uint8_t g_NightVisionRed_0075B170[];
extern uint8_t g_NightVisionGreen_0075B174[];
extern uint8_t g_NightVisionBlue_0075B178[];
extern uint8_t g_Unknown_0075B234[];
extern uint8_t g_0076D8AC[];
extern uint8_t g_0076D8B0[];
extern uint8_t g_CurrentCamera_0077D6A0[];
extern uint8_t g_ScreenScaleY_0077D780[];
extern uint8_t g_CutsceneCamera_0077E640[];
extern uint8_t g_ScreenOffsetY_0077E7F8[];
extern uint8_t g_ScreenOffsetX_0077E7FC[];
extern uint8_t g_GameViewOffsetX_00789458[];
extern uint8_t g_GameViewOffsetY_0078945C[];
extern uint8_t g_GameViewScaleX_007894E0[];
extern uint8_t g_ScreenMinX_007894FC[];
extern uint8_t g_ScreenMinY_00789500[];
extern uint8_t g_ScreenMaxX_00789504[];
extern uint8_t g_ScreenMaxY_00789508[];
extern uint8_t g_ViewScaleX_007895EC[];
extern uint8_t g_ViewScaleY_007895F0[];
extern uint8_t g_ViewOffsetX_007895F4[];
extern uint8_t g_ViewOffsetY_007895F8[];
extern uint8_t g_CurrentBackBuffer_0079BED0[];
extern uint8_t g_0079BF00[];
extern uint8_t g_ScreenHeight_0079BF40[];
extern uint8_t g_BackBufferSurfaces_0079BF78[];
extern uint8_t g_ImRotation_0079D0E8[];
extern uint8_t g_ImDepth2D_0079D0EC[];
extern uint8_t g_0079D120[];
extern uint8_t g_DepthStateDepth_0079D124[];
extern uint8_t g_0079D12C[];
extern uint8_t g_0079D134[];
extern uint8_t g_0079D13C[];
extern uint8_t g_SavedDepthTest_0079D140[];
extern uint8_t g_SavedDepthWrite_0079D144[];
extern uint8_t g_RenderStateStackSize_0079D160[];
extern uint8_t g_0079D164[];
extern uint8_t g_0079D1E4[];
extern uint8_t g_ViewMatrix_0079D678[];
extern uint8_t g_WorldMatrices_0079D6B8[];
extern uint8_t g_ViewProjectionMatrix_0079E4F8[];
}
// @abi 0x00433756 eax(ecx,s0,s1,s2)
// @abi 0x004E6750 eax(ecx,s0)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x004E79A0 eax(ecx)
// @abi 0x00586F20 al(ecx,s0,s1)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x00582D40 al(ecx,s0)
// @abi 0x0060D7D0 eax()
// @abi 0x0060D560 eax(ecx,s0)
// @abi 0x005B6F80 void(ecx,s0:b)
// @abi 0x005C2E30 eax(ecx,s0)
// @abi 0x005C2C30 void(ecx,s0)
// @abi 0x005C2CD0 void(ecx,s0,s1)
// @abi 0x0060BFC0 eax(s0,s1)
// @abi 0x005CA650 al(ecx)
// @abi 0x00608730 void(s0,s1)
// @abi 0x0060B790 eax(s0,s1)
// @abi 0x0060CC00 eax(s0)
// @abi 0x006365D0 void()
// @abi 0x005841D0 eax()
// @abi 0x00636B00 eax()
// @abi 0x00636CE0 eax()
// @abi 0x00636D20 eax()
// @abi 0x00636D30 void()
// @abi 0x00636DD0 void()
// @abi 0x00636E20 void()

// @fn 0x004D32C0 void(ecx)
extern "C" void ViewFrustum_t_SetPlanePointers_004D32C0(ViewFrustum_t* self)
{
    AT(uint8_t*, self, 0x5C) = ((uint8_t*)self + 0x1C);
    AT(uint8_t*, self, 0x6C) = ((uint8_t*)self + 0x1C);
    AT(uint8_t*, self, 0x58) = ((uint8_t*)self + 0xC);
    AT(uint8_t*, self, 0x68) = ((uint8_t*)self + 0xC);
    AT(uint8_t*, self, 0x50) = ((uint8_t*)self + 0x2C);
    AT(uint8_t*, self, 0x54) = ((uint8_t*)self + 0x3C);
    AT(uint8_t*, self, 0x60) = ((uint8_t*)self + 0x2C);
    AT(uint8_t*, self, 0x64) = ((uint8_t*)self + 0x3C);
}

// @fn 0x004D4700 eax(ecx,s0,s1,s2,s3)
extern "C" void* ViewFrustum_t_Init_004D4700(ViewFrustum_t* self, word_t a1, float a2, float a3, float a4)
{
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    self->matrix = (Matrix*)(a1);
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    AT(float, self, 0x34) = 0.0f;
    AT(float, self, 0x30) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x48) = 0.0f;
    AT(float, self, 0x44) = 0.0f;
    AT(float, self, 0x40) = 0.0f;
    AT(float, self, 0x3C) = 0.0f;
    ViewFrustum_t_Set_00433756(self, a2, a3, a4);
    return self;
}

// @fn 0x005371E0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void CEntityLight_SetEffect_005371E0(CEntityLight* self, word_t a1, word_t a2, word_t a3, word_t a4, word_t a5)
{
    self->effectType = a1;
    self->effectTimeLeft = a2;
    self->effectDuration = a2;
    self->flickerOnTime = a3;
    self->flickerOffTime = a4;
    AT(word_t, self, 0x1D8) = 0;
    self->switchOffAfterDuration = (bool)((uint8_t)(a5 != 0));
    AT(uint8_t, self, 0x229) = 1;
}

// @fn 0x0053A950 eax(ecx,s0)
extern "C" void* CShadowPlane_CShadowPlane_0053A950(neo_CShadowPlane* self, word_t a1)
{
    CEntity_Constructor_004E6750(self, a1);
    self->vtable = (void**)vt_neo_CShadowPlane_00661C3C;
    String_t_String_t_005FDE50(((uint8_t*)self + 0x1B8), (word_t)g_EmptyString_0063B731);
    self->light = nullptr;
    return self;
}

// @fn 0x0053A990 void(ecx)
extern "C" void CShadowPlane_Dtor_0053A990(neo_CShadowPlane* self)
{
    self->vtable = (void**)vt_neo_CShadowPlane_00661C3C;
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x1B8));
    CEntity_Destructor_004E79A0(self);
}

// @fn 0x0053AAE0 eax(ecx,s0,s1)
extern "C" word_t CShadowPlane_ShouldCollide_0053AAE0(neo_CShadowPlane* self, word_t a1, word_t a2)
{
    return ((word_t)self->fadeAlpha) == 0;
}

// @fn 0x0053AB00 al(ecx,s0)
extern "C" uint8_t CShadowPlane_LoadSettings_0053AB00(neo_CShadowPlane* self, uint8_t* a1)
{
    return CInstanceData_t_GetString_00586F20(a1, (word_t)g_00661CE4, ((uint8_t*)self + 0x1B8));
}

// @fn 0x00584040 eax(ecx,s0)
extern "C" void* EntityFadeController_EntityFadeController_00584040(neo_EntityFadeController* self, word_t a1)
{
    self->alpha = 0.0f;
    self->targetAlpha = 0.0f;
    self->vtable = (void**)vt_neo_EntityFadeController_006684D4;
    self->delta = 0.0f;
    self->isFading = 0;
    self->duration = 0.0f;
    self->entity = (void*)(a1);
    return self;
}

// @fn 0x00584070 void(ecx)
extern "C" void EntityFadeController_Dtor_00584070(neo_EntityFadeController* self)
{
    self->vtable = (void**)vt_neo_EntityFadeController_006684D4;
}

// @fn 0x005841A0 st0(ecx)
extern "C" float EntityFadeController_GetAlpha_005841A0(neo_EntityFadeController* self)
{
    return self->alpha;
}

// @fn 0x00587870 void(ecx)
extern "C" void FadedEntityRenderer_t_Reset_00587870(FadedEntityRenderer_t* self)
{
    AT(word_t, self, 0x20) = 0;
    self->alpha = 0.0f;
    self->hasPending = 0;
}

// @fn 0x00587880 void(ecx)
extern "C" void FadedEntityRenderer_t_ClearPending_00587880(FadedEntityRenderer_t* self)
{
    self->hasPending = 0;
}

// @fn 0x005879A0 eax(ecx,s0)
extern "C" word_t FadedEntityRenderer_t_AddEntity_005879A0(FadedEntityRenderer_t* self, word_t a1)
{
    word_t v1 = PtrList_t_PushFront_00556F10(((uint8_t*)self + 0xC), a1);
    self->hasPending = 1;
    return v1;
}

// @fn 0x005879C0 void(ecx)
extern "C" void FadedEntityRenderer_t_InitLevel_005879C0(FadedEntityRenderer_t* self)
{
    PtrList_t_Clear_00605A80(((uint8_t*)self + 0xC));
}

// @fn 0x00587A90 eax(ecx)
extern "C" void* FadedEntityRenderer_t_FadedEntityRenderer_t_00587A90(FadedEntityRenderer_t* self)
{
    *(uint8_t*)&self->hasPending = (uint8_t)0;
    self->currentEntity = nullptr;
    self->listCount = 0;
    self->listFirst = nullptr;
    self->listLast = nullptr;
    self->listIter = nullptr;
    self->alpha = 0.0f;
    AT(word_t, self, 0x20) = 0;
    AT(word_t, self, 0x24) = 0;
    AT(word_t, self, 0x28) = 0;
    return self;
}

// @fn 0x005B7710 al(s0)
extern "C" bool Sub_005B7710(word_t a1)
{
    return CutsceneCamera_t_Update_00582D40(g_CutsceneCamera_0077E640, a1);
}

// @fn 0x005B7720 void()
extern "C" void ClearCurrentCamera_005B7720()
{
    AT(word_t, g_CurrentCamera_0077D6A0, 0) = 0;
}

// @fn 0x005B7840 eax()
extern "C" word_t GetScreenHeight_005B7840()
{
    return AT(word_t, g_ScreenHeight_0079BF40, 0);
}

// Callback for each atomic of a clump; returns the atomic.
// @fn 0x005BC970 eax(s0)
extern "C" uint8_t* ShadowVolume_t_RenderAtomicDepthCB_005BC970(uint8_t* a1)
{
    ShaderManager_t_SetOverrideShader_0060D560(ShaderManager_t_GetInstance_0060D7D0(), 10);
    Atomic_t_UpdateSkin_005B6F80(a1, false);
    ShaderManager_t_SetOverrideShader_0060D560(ShaderManager_t_GetInstance_0060D7D0(), 14);
    return a1;
}

// @fn 0x005BCC50 eax(ecx)
extern "C" void* ShadowVolume_t_Construct_005BCC50(ShadowVolume_t* self)
{
    AT(float, self, 0x38) = 0.0f;
    AT(float, self, 0x34) = 0.0f;
    AT(float, self, 0x30) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x48) = 0.0f;
    AT(float, self, 0x44) = 0.0f;
    AT(float, self, 0x40) = 0.0f;
    AT(float, self, 0x3C) = 0.0f;
    *(uint8_t*)&self->isFromAbove = (uint8_t)0;
    self->isDirty = 1;
    self->positions = nullptr;
    self->vertices = nullptr;
    self->vertexCapacity = 0;
    return self;
}

// @fn 0x005BE2A0 void(ecx,s0)
extern "C" void EntityShadowManager_PopCameraClip_005BE2A0(EntityShadowManager* self, uint8_t* a1)
{
    AT(float, a1, 0xF0) = self->savedNear;
    AT(float, a1, 0xF4) = self->savedFar;
}

// @fn 0x005BE3E0 eax(ecx,s0)
extern "C" word_t EntityShadowManager_GetLightFrame_005BE3E0(EntityShadowManager* self, word_t a1)
{
    return AT(word_t, ((uint8_t*)self + (a1 * 4)), 0xC);
}

// @fn 0x005BE3F0 eax(ecx,s0)
extern "C" word_t EntityShadowManager_GetLightCamera_005BE3F0(EntityShadowManager* self, word_t a1)
{
    return AT(word_t, ((uint8_t*)self + (a1 * 4)), 0x34);
}

// @fn 0x005BE400 void(ecx)
extern "C" void EntityShadowManager_ForceLightUpdate_005BE400(EntityShadowManager* self)
{
    self->forceLightUpdate = 1;
}

// @fn 0x005D10E0 eax(ecx)
extern "C" void* ShadowFader_t_Construct_005D10E0(ShadowFader_t* self)
{
    self->progress = 0.0f;
    *(uint8_t*)&self->isActive = (uint8_t)0;
    self->light = nullptr;
    self->duration = 0x3E8;
    self->startTime = 0;
    *(uint8_t*)&self->isRunning = (uint8_t)0;
    *(uint8_t*)&self->isFinished = (uint8_t)0;
    *(uint8_t*)&self->isFadeIn = (uint8_t)0;
    return self;
}

// @fn 0x005D1110 void(ecx,s0,s1)
extern "C" void ShadowFader_t_Start_005D1110(ShadowFader_t* self, word_t a1, word_t a2)
{
    self->progress = 0.0f;
    self->light = (void*)(a1);
    self->duration = a2;
    self->isRunning = 0;
    self->isActive = 1;
}

// @fn 0x005D1170 void(ecx)
extern "C" void ShadowFader_t_Reset_005D1170(ShadowFader_t* self)
{
    self->progress = 0.0f;
    self->light = nullptr;
    *(uint8_t*)&self->isActive = (uint8_t)0;
    *(uint8_t*)&self->isRunning = (uint8_t)0;
}

// @fn 0x005E6720 void(s0,s1)
extern "C" void SetMaterialTextureColourCB_005E6720(uint8_t* a1, uint8_t* a2)
{
    uint8_t* v2 = MaterialList_t_GetMaterial_005C2E30(AT(uint8_t*, a1, 0xC), 0);
    Material_t_SetDualTexture_005C2C30(v2, AT(word_t, a2, 0x8));
    Material_t_SetDualBlend_005C2CD0(v2, AT(word_t, a2, 0x0), AT(word_t, a2, 0x4));
}

// @fn 0x005E87E0 void(s0:b,s1:b,s2:b)
extern "C" void SetGlobalColour_005E87E0(uint8_t a1, uint8_t a2, uint8_t a3)
{
    AT(word_t, g_NightVisionRed_0075B170, 0) = (uint8_t)a1;
    AT(word_t, g_NightVisionGreen_0075B174, 0) = (uint8_t)a2;
    AT(word_t, g_NightVisionBlue_0075B178, 0) = (uint8_t)a3;
}

// @fn 0x005E8810 void(s0)
extern "C" void Sub_005E8810(word_t a1)
{
    AT(word_t, g_Unknown_0075B234, 0) = a1;
}

// @fn 0x00606C10 void()
extern "C" void CVideo_t_SetDefaultRenderStates_00606C10()
{
    SetRenderState_0060BFC0(6, 1);
    SetRenderState_0060BFC0(8, 1);
    SetRenderState_0060BFC0(33, 4);
    SetRenderState_0060BFC0(41, 2);
}

// @fn 0x00606C40 eax()
extern "C" word_t CVideo_t_IsInScene_00606C40()
{
    return AT(word_t, g_SceneState_006DA1AC, 0) != -1;
}

// @fn 0x00606C50 void()
extern "C" void Sub_00606C50()
{
    AT(word_t, g_SceneState_006DA1AC, 0) = (AT(word_t, g_0079BF00, 0) & 1);
}

// @fn 0x00606C90 eax()
extern "C" word_t CVideo_t_GetCurrentBackBuffer_00606C90()
{
    return (AT(word_t, g_CurrentBackBuffer_0079BED0, 0) * 108) + (word_t)g_BackBufferSurfaces_0079BF78;
}

// @fn 0x00606CA0 eax()
extern "C" word_t CVideo_t_GetPreviousBackBuffer_00606CA0()
{
    return (((word_t)(AT(uint8_t*, g_CurrentBackBuffer_0079BED0, 0) - 0x1) & 1) * 108) + (word_t)g_BackBufferSurfaces_0079BF78;
}

// @fn 0x00606CC0 eax()
extern "C" word_t CVideo_t_FlipBackBuffers_00606CC0()
{
    uint8_t* v1 = AT(uint8_t*, g_CurrentBackBuffer_0079BED0, 0);
    AT(word_t, g_CurrentBackBuffer_0079BED0, 0) = ((word_t)(v1 - 0x1) & 1);
    Texture_t_SetRenderTarget_005CA650((uint8_t*)((((word_t)(v1 - 0x1) & 1) * 108) + (word_t)g_BackBufferSurfaces_0079BF78));
    return AT(word_t, g_CurrentBackBuffer_0079BED0, 0);
}

// @fn 0x00608960 void(s0)
extern "C" void CIm_t_SetRotation_00608960(float a1)
{
    AT(float, g_ImRotation_0079D0E8, 0) = a1;
}

// @fn 0x00608970 void(s0,s1)
extern "C" void CIm_t_SetDepthFromDistance_00608970(float a1, uint8_t* a2)
{
    AT(float, g_ImDepth2D_0079D0EC, 0) = ((AT(float, a2, 0x104) / a1) + AT(float, a2, 0x108));
}

// @fn 0x00608990 void()
extern "C" void CIm_t_Flush2DDefault_00608990()
{
    CIm_t_Flush2D_00608730(0, 0);
}

// @fn 0x00609480 eax(s0,s1)
extern "C" word_t SetBlendFunc_00609480(word_t a1, word_t a2)
{
    SetRenderState_0060BFC0(10, a1);
    SetRenderState_0060BFC0(11, a2);
    return 1;
}

// @fn 0x006094C0 void()
extern "C" void PushBlendState_006094C0()
{
    AT(word_t, g_0079D120, 0) = (AT(word_t, g_0079D120, 0) + 1);
    GetRenderState_0060B790(10, (word_t)g_0079D12C);
    GetRenderState_0060B790(11, (word_t)g_0079D134);
    GetRenderState_0060B790(12, (word_t)g_0079D13C);
}

// @fn 0x00609520 void()
extern "C" void PushDepthState_00609520()
{
    AT(word_t, g_DepthStateDepth_0079D124, 0) = (AT(word_t, g_DepthStateDepth_0079D124, 0) + 1);
    GetRenderState_0060B790(6, (word_t)g_SavedDepthTest_0079D140);
    GetRenderState_0060B790(8, (word_t)g_SavedDepthWrite_0079D144);
}

// @fn 0x00609580 void(s0)
extern "C" void PushRenderState_00609580(word_t a1)
{
    AT(word_t, (g_0079D164 + (AT(word_t, g_RenderStateStackSize_0079D160, 0) * 4)), 0x0) = a1;
    GetRenderState_0060B790(a1, (word_t)(g_0079D1E4 + (AT(word_t, g_RenderStateStackSize_0079D160, 0) * 4)));
    AT(word_t, g_RenderStateStackSize_0079D160, 0) = (AT(word_t, g_RenderStateStackSize_0079D160, 0) + 1);
}

// @fn 0x0060BDE0 eax()
extern "C" void* GetViewMatrix_0060BDE0()
{
    return g_ViewMatrix_0079D678;
}

// @fn 0x0060BDF0 eax()
extern "C" void* GetViewProjectionMatrix_0060BDF0()
{
    return g_ViewProjectionMatrix_0079E4F8;
}

// @fn 0x0060BED0 eax(s0)
extern "C" word_t GetWorldMatrix_0060BED0(word_t a1)
{
    return (a1 << 6) + (word_t)g_WorldMatrices_0079D6B8;
}

// @fn 0x0060CEA0 void()
extern "C" void Begin2DMode_0060CEA0()
{
    Set2DMode_0060CC00(1);
}

// @fn 0x00634260 eax()
extern "C" word_t Sub_00634260()
{
    word_t v1 = (word_t)atexit(Sub_006365D0);
    return v1;
}

// @fn 0x006348E0 eax()
extern "C" word_t Sub_006348E0()
{
    AT(word_t, g_0076D8AC, 0) = ListCreateHead_005841D0();
    AT(word_t, g_0076D8B0, 0) = 0;
    word_t v2 = (word_t)atexit(Sub_00636B00);
    return v2;
}

// @fn 0x00634C00 eax()
extern "C" word_t Sub_00634C00()
{
    word_t v1 = (word_t)atexit(Sub_00636CE0);
    return v1;
}

// @fn 0x00634CF0 eax()
extern "C" word_t Sub_00634CF0()
{
    word_t v1 = (word_t)atexit(Sub_00636D20);
    return v1;
}

// @fn 0x00634D00 eax()
extern "C" word_t Sub_00634D00()
{
    word_t v1 = (word_t)atexit(Sub_00636D30);
    return v1;
}

// @fn 0x00634D20 void()
extern "C" void InitCameraConstNegated_00634D20()
{
    AT(float, g_ScreenOffsetX_0077E7FC, 0) = -(AT(float, g_DefaultViewWidth_006D25F4, 0));
}

// @fn 0x00634D30 void()
extern "C" void InitCameraConstScaledRatio_00634D30()
{
    AT(float, g_ScreenScaleY_0077D780, 0) = ((AT(float, g_DefaultViewWidth_006D25F4, 0) * -2.0f) / AT(float, g_DefaultAspect_006D2574, 0));
}

// @fn 0x00634D50 void()
extern "C" void InitCameraConstRatio_00634D50()
{
    AT(float, g_ScreenOffsetY_0077E7F8, 0) = (AT(float, g_DefaultViewWidth_006D25F4, 0) / AT(float, g_DefaultAspect_006D2574, 0));
}

// @fn 0x00634E80 eax()
extern "C" word_t Sub_00634E80()
{
    word_t v1 = (word_t)atexit(Sub_00636DD0);
    return v1;
}

// @fn 0x00634EC0 void()
extern "C" void InitViewAspectRatio_00634EC0()
{
    AT(float, g_GameViewScaleX_007894E0, 0) = (AT(float, g_ReferenceHeight_006D332C, 0) / AT(float, g_ReferenceWidth_006D32AC, 0));
}

// @fn 0x00634EE0 eax()
extern "C" word_t Sub_00634EE0()
{
    AT(float, g_ScreenMinX_007894FC, 0) = 0.0f;
    AT(float, g_ScreenMinY_00789500, 0) = 0.0f;
    AT(float, g_ScreenMaxX_00789504, 0) = 0.0f;
    AT(float, g_ScreenMaxY_00789508, 0) = 0.0f;
    word_t v1 = (word_t)atexit(Sub_00636E20);
    return v1;
}

// @fn 0x00634F70 void()
extern "C" void InitViewWindowSaved_00634F70()
{
    AT(float, g_ViewOffsetX_007895F4, 0) = AT(float, g_GameViewOffsetX_00789458, 0);
    AT(float, g_ViewOffsetY_007895F8, 0) = AT(float, g_GameViewOffsetY_0078945C, 0);
}

// @fn 0x00634F90 void()
extern "C" void InitViewAspectSaved_00634F90()
{
    AT(float, g_ViewScaleX_007895EC, 0) = AT(float, g_GameViewScaleX_007894E0, 0);
    AT(float, g_ViewScaleY_007895F0, 0) = AT(float, g_GameViewScaleY_006D382C, 0);
}
