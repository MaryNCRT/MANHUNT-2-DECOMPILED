// Small straight-line functions of the fx code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/BloodSplatConfig_t.h"
#include "mh2/classes/BloodSplatList_t.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CParticleEffect.h"
#include "mh2/classes/CTrailEffect.h"
#include "mh2/classes/CharDamageEntry_t.h"
#include "mh2/classes/CharDamage_t.h"
#include "mh2/classes/Crow_t.h"
#include "mh2/classes/FxInterpInfo255_c.h"
#include "mh2/classes/FxInterpInfo32_c.h"
#include "mh2/classes/FxInterpInfoFloat_c.h"
#include "mh2/classes/FxInterpInfoU255_c.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxPrimBP_c.h"
#include "mh2/classes/FxPrtMult_t.h"
#include "mh2/classes/JitterEffect_t.h"
#include "mh2/classes/RubbishSheet_t.h"

extern "C" {
void Sub_00579450(void*);
uint8_t* FxMemoryPool_t_AllocSystemBP_0057A530(void*, word_t);
void FxSystemBP_t_Load_0057D940(void*, word_t, word_t, word_t);
void List_t_AddItem_0057A1E0(void*, void*);
void cGEN_Timer_t_Ctor_00569A90(void*);
void FxInfoManager_t_FxInfoManager_t_005751D0(void*);
void TextureDictionary_t_SetCurrent_005CA4C0(word_t);
uint8_t TextureDictionary_t_Destroy_005CA550(word_t, word_t);
void ModelList_t_Load_005BC3D0(void*, word_t, word_t);
void BloodEvent_t_Set_005B5C50(void*, float, word_t, float, float);
word_t LoadTexDictionary_0053DF00(word_t);
void CGlass_t_DeletePanes_005E2720();
void CGlass_t_Init_005E1520();
void CGlass_t_BreakEntity_005E3670(word_t, word_t, word_t, word_t, word_t, word_t, word_t, word_t, word_t);
void CDecals_t_Shutdown_0042E95E();
void CDecals_t_Init_005E4BA0();
word_t RandomVecInSphere_005EADC0(float, word_t);
float RandomRange_005EA4C0(float, float);
void SetRenderState_0060BFC0(word_t, word_t);
void CParticleEffect_CParticleEffect_005EBC60(void*, word_t);
void CParticleEffect_CParticleEffect_005EB1A0(void*, void*);
void vector_t_PushBackConeConfig_005FBF60(void*, word_t);
void FxManager_t_FxManager_t_0057B4D0(void*);
void StaticDtorFxManager_00636A70();
void StaticDtorFxTexDictionary_00636A80();
void ScreenSplatPool_t_Ctor_005B89C0(void*);
void StaticDtorScreenSplatPool_00636D70();
void Texture_t_Construct_005CA850(void*);
void StaticDtorPlayerBackupSurface_00636D90();
void Sub_00637120();
void Sub_00637130();
void Sub_00637150();
void Sub_00637160();
void Sub_006371A0();
void Sub_006371B0();
void String_t_String_t_005FDE50(void*, word_t);
void StaticDtorVerminCockroachName_006371C0();
void Sub_006371D0();
extern uint8_t g_00663C60[];
extern uint8_t vt_FxInterpInfoFloat_c_00667D74[];
extern uint8_t vt_FxInterpInfoU255_c_00667D84[];
extern uint8_t vt_FxInterpInfo32_c_00667D94[];
extern uint8_t vt_FxInterpInfo255_c_00667DA4[];
extern uint8_t vt_FxPrimBP_c_006683D8[];
extern uint8_t g_00669C00[];
extern uint8_t g_0066CD40[];
extern uint8_t vt_CTrailEffect_0066CDBC[];
extern uint8_t g_006D8E0C[];
extern uint8_t g_FxManager_0076BF38[];
extern uint8_t g_0076C240[];
extern uint8_t g_0076CA90[];
extern uint8_t g_ScreenSplatPool_0077D788[];
extern uint8_t g_CharDamageTextures_0077E850[];
extern uint8_t g_PlayerBackupTexture_0077E858[];
extern uint8_t g_NumFogPatches_00790140[];
extern uint8_t g_00791D08[];
extern uint8_t g_00791D20[];
extern uint8_t g_EffectDestBlend_00794284[];
extern uint8_t g_EffectSrcBlend_00794288[];
extern uint8_t g_EffectTexture_0079428C[];
extern uint8_t g_RatModelName_00794A70[];
extern uint8_t g_RubbishHidden_007953D5[];
extern uint8_t g_OldWeatherType_00796134[];
extern uint8_t g_WeatherType_00796178[];
extern uint8_t g_CoverCheckRequested_0079617B[];
extern uint8_t g_ForcedWeather_0079625C[];
extern uint8_t g_LightConeConfigs_00797090[];
}
// @abi 0x00579450 void(ecx)
// @abi 0x0057A530 eax(ecx,s0)
// @abi 0x0057D940 eax(ecx,s0,s1,s2)
// @abi 0x0057A1E0 void(ecx,s0)
// @abi 0x00569A90 eax(ecx)
// @abi 0x005751D0 eax(ecx)
// @abi 0x005CA4C0 void(s0)
// @abi 0x005CA550 al(s0,s1)
// @abi 0x005BC3D0 eax(ecx,s0,s1)
// @abi 0x005B5C50 void(ecx,s0,s1,s2,s3)
// @abi 0x0053DF00 eax(s0)
// @abi 0x005E2720 void()
// @abi 0x005E1520 eax()
// @abi 0x005E3670 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8)
// @abi 0x0042E95E void()
// @abi 0x005E4BA0 void()
// @abi 0x005EADC0 eax(s0,s1)
// @abi 0x005EA4C0 st0(s0,s1)
// @abi 0x0060BFC0 eax(s0,s1)
// @abi 0x005EBC60 eax(ecx,s0)
// @abi 0x005EB1A0 eax(ecx,s0)
// @abi 0x005FBF60 eax(ecx,s0)
// @abi 0x0057B4D0 eax(ecx)
// @abi 0x00636A70 eax()
// @abi 0x00636A80 eax()
// @abi 0x005B89C0 eax(ecx)
// @abi 0x00636D70 void()
// @abi 0x005CA850 eax(ecx)
// @abi 0x00636D90 eax()
// @abi 0x00637120 void()
// @abi 0x00637130 void()
// @abi 0x00637150 void()
// @abi 0x00637160 void()
// @abi 0x006371A0 void()
// @abi 0x006371B0 void()
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x006371C0 eax()
// @abi 0x006371D0 void()

// @fn 0x005795D0 void(ecx)
extern "C" void Sub_005795D0(FxInterpInfoFloat_c* self)
{
    self->vtable = (void**)vt_FxInterpInfoFloat_c_00667D74;
    Sub_00579450(self);
}

// @fn 0x005799F0 void(ecx)
extern "C" void Sub_005799F0(FxInterpInfoU255_c* self)
{
    self->vtable = (void**)vt_FxInterpInfoU255_c_00667D84;
    Sub_00579450(self);
}

// @fn 0x00579B70 void(ecx)
extern "C" void Sub_00579B70(FxInterpInfo32_c* self)
{
    self->vtable = (void**)vt_FxInterpInfo32_c_00667D94;
    Sub_00579450(self);
}

// @fn 0x00579CF0 void(ecx)
extern "C" void Sub_00579CF0(FxInterpInfo255_c* self)
{
    self->vtable = (void**)vt_FxInterpInfo255_c_00667DA4;
    Sub_00579450(self);
}

// @fn 0x0057AA70 void(ecx,s0,s1)
extern "C" void FxManager_t_LoadFxSystemBP_0057AA70(FxManager_t* self, word_t a1, word_t a2)
{
    uint8_t* v1 = FxMemoryPool_t_AllocSystemBP_0057A530(g_0076C240, 1);
    FxSystemBP_t_Load_0057D940(v1, a1, a2, 0);
    List_t_AddItem_0057A1E0(self, v1);
}

// @fn 0x0057C330 eax(ecx)
extern "C" void* FxPrimBP_c_FxPrimBP_c_0057C330(FxPrimBP_c* self)
{
    self->vtable = (void**)vt_FxPrimBP_c_006683D8;
    cGEN_Timer_t_Ctor_00569A90(((uint8_t*)self + 0x20));
    FxInfoManager_t_FxInfoManager_t_005751D0(((uint8_t*)self + 0x2C));
    AT(word_t, self, 0x10) = 0;
    AT(word_t, self, 0x14) = 0;
    AT(word_t, self, 0x18) = 0;
    AT(word_t, self, 0x1C) = 0;
    return self;
}

// @fn 0x0057DA90 eax(ecx)
extern "C" void* FxPrtMult_t_FxPrtMult_t_0057DA90(FxPrtMult_t* self)
{
    self->red = 1.0f;
    self->green = 1.0f;
    self->blue = 1.0f;
    self->alpha = 1.0f;
    self->size = 1.0f;
    AT(float, self, 0x14) = 1.0f;
    self->life = 1.0f;
    return self;
}

// @fn 0x0057DAB0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" void* FxPrtMult_t_SetUp_0057DAB0(FxPrtMult_t* self, float a1, float a2, float a3, float a4, float a5, float a6, float a7)
{
    self->red = a1;
    self->green = a2;
    self->blue = a3;
    self->alpha = a4;
    self->size = a5;
    AT(float, self, 0x14) = a6;
    self->life = a7;
    return self;
}

// @fn 0x0057DAF0 void(s0)
extern "C" void FxSetCurrentTexDictionary_0057DAF0(word_t a1)
{
    TextureDictionary_t_SetCurrent_005CA4C0(AT(word_t, g_0076CA90, 0));
}

// @fn 0x0057DB00 void()
extern "C" void FxDestroyTexDictionary_0057DB00()
{
    TextureDictionary_t_Destroy_005CA550(AT(word_t, g_0076CA90, 0), 0);
}

// @fn 0x0057DB20 void(s0,s1)
extern "C" void FxLoadTexDictionary_0057DB20(word_t a1, word_t a2)
{
    ModelList_t_Load_005BC3D0(g_0076CA90, a2, 0);
}

// @fn 0x00595C20 eax(ecx)
extern "C" void* BloodSplatConfig_t_GetPosition_00595C20(BloodSplatConfig_t* self)
{
    return (uint8_t*)self + 0xCDA0;
}

// @fn 0x00595DE0 void(ecx,s0,s1,s2)
extern "C" void BloodSplatList_t_Add_00595DE0(BloodSplatList_t* self, word_t a1, float a2, float a3)
{
    BloodEvent_t_Set_005B5C50((uint8_t*)(((((word_t)self->count) << 5) + (word_t)self) + 4), 0.0f, a1, a2, a3);
    self->count = (int32_t)((((word_t)self->count) + 1));
}

// @fn 0x005B8D30 void()
extern "C" void CharDamage_t_LoadTextures_005B8D30()
{
    AT(word_t, g_CharDamageTextures_0077E850, 0) = LoadTexDictionary_0053DF00((word_t)g_00669C00);
}

// @fn 0x005B9240 eax(ecx)
extern "C" word_t CharDamage_t_GetCurrentSurface_005B9240(CharDamage_t* self)
{
    return (word_t)self->currentSurface;
}

// @fn 0x005BB260 void(ecx)
extern "C" void CharDamageEntry_t_Reset_005BB260(CharDamageEntry_t* self)
{
    self->entity = nullptr;
    self->surface = nullptr;
    AT(word_t, self, 0x2D8) = 0;
    self->splatCount = (uint8_t)((uint8_t)0);
    self->drawnCount = (uint8_t)((uint8_t)0);
    self->flags = (uint8_t)((uint8_t)0);
}

// @fn 0x005E2750 void()
extern "C" void CGlass_t_Shutdown_005E2750()
{
    CGlass_t_DeletePanes_005E2720();
    CGlass_t_Init_005E1520();
}

// @fn 0x005E3A10 void(s0,s1,s2,s3,s4,s5,s6)
extern "C" void CGlass_t_BreakFlatGlass_005E3A10(word_t a1, word_t a2, word_t a3, word_t a4, word_t a5, word_t a6, word_t a7)
{
    CGlass_t_BreakEntity_005E3670(a1, 0, a2, a3, a4, a5, a6, a7, 255);
}

// @fn 0x005E3A50 void(s0,s1,s2,s3,s4)
extern "C" void CGlass_t_BreakMeshGlass_005E3A50(word_t a1, word_t a2, word_t a3, word_t a4, word_t a5)
{
    CGlass_t_BreakEntity_005E3670(a1, 1, a2, 0, 0, a3, a4, a5, 255);
}

// @fn 0x005E6180 void()
extern "C" void CDecals_t_Reinit_005E6180()
{
    CDecals_t_Shutdown_0042E95E();
    CDecals_t_Init_005E4BA0();
}

// @fn 0x005E6780 void()
extern "C" void CFogPatch_t_Reset_005E6780()
{
    AT(word_t, g_NumFogPatches_00790140, 0) = 0;
}

// @fn 0x005E8B60 void(s0)
extern "C" void CCoronas_t_RemoveSlot_005E8B60(word_t a1)
{
    AT(word_t, (g_00791D08 + (a1 * 100)), 0x0) = 0;
    AT(word_t, (g_00791D20 + (a1 * 100)), 0x0) = 0;
}

// @fn 0x005E8C20 st0()
extern "C" float CCoronas_t_GetIntensity_005E8C20()
{
    return 1.0f;
}

// @fn 0x005EA460 st0(s0)
extern "C" float CParticleEffect_GenerateTimeFixed_005EA460(uint8_t* a1)
{
    return AT(float, a1, 0x24);
}

// @fn 0x005EA470 st0(s0)
extern "C" float CParticleEffect_GenerateDelayFixed_005EA470(uint8_t* a1)
{
    return AT(float, a1, 0x18);
}

// @fn 0x005EA480 void()
extern "C" void ResetEffectRenderCache_005EA480()
{
    AT(word_t, g_EffectSrcBlend_00794288, 0) = 0;
    AT(word_t, g_EffectDestBlend_00794284, 0) = 0;
    AT(word_t, g_EffectTexture_0079428C, 0) = 0;
}

// @fn 0x005EA4A0 void(s0,s1,s2)
extern "C" void SetEffectRenderCache_005EA4A0(word_t a1, word_t a2, word_t a3)
{
    AT(word_t, g_EffectSrcBlend_00794288, 0) = a2;
    AT(word_t, g_EffectDestBlend_00794284, 0) = a3;
    AT(word_t, g_EffectTexture_0079428C, 0) = a1;
}

// @fn 0x005EA880 void(ecx,s0)
extern "C" void CParticleEffect_KillParticle_005EA880(CParticleEffect* self, word_t a1)
{
    AT(word_t, AT(uint8_t*, (((uint8_t*)self->particles) + (a1 * 4)), 0x0), 0x18) = 2;
    uint8_t* v3 = ((uint8_t*)self->vertices);
    AT(uint8_t, (v3 + ((a1 + (a1 * 2)) << 5)), 0xC) = (uint8_t)0;
    AT(uint8_t, (v3 + ((a1 + (a1 * 2)) << 5)), 0xD) = (uint8_t)0;
    AT(uint8_t, (v3 + ((a1 + (a1 * 2)) << 5)), 0xE) = (uint8_t)0;
    AT(uint8_t, (v3 + ((a1 + (a1 * 2)) << 5)), 0xF) = (uint8_t)0;
    uint8_t* v4 = ((uint8_t*)self->vertices);
    AT(uint8_t, (v4 + ((a1 + (a1 * 2)) << 5)), 0x24) = (uint8_t)0;
    AT(uint8_t, (v4 + ((a1 + (a1 * 2)) << 5)), 0x25) = (uint8_t)0;
    AT(uint8_t, (v4 + ((a1 + (a1 * 2)) << 5)), 0x26) = (uint8_t)0;
    AT(uint8_t, (v4 + ((a1 + (a1 * 2)) << 5)), 0x27) = (uint8_t)0;
    word_t v5 = ((word_t)self->vertices);
    AT(uint8_t, (uint8_t*)((v5 + ((a1 + (a1 * 2)) << 5)) + 48), 0xC) = (uint8_t)0;
    AT(uint8_t, (uint8_t*)((v5 + ((a1 + (a1 * 2)) << 5)) + 48), 0xD) = (uint8_t)0;
    AT(uint8_t, (uint8_t*)((v5 + ((a1 + (a1 * 2)) << 5)) + 48), 0xE) = (uint8_t)0;
    AT(uint8_t, (uint8_t*)((v5 + ((a1 + (a1 * 2)) << 5)) + 48), 0xF) = (uint8_t)0;
    word_t v6 = ((word_t)self->vertices);
    AT(uint8_t, (uint8_t*)((v6 + ((a1 + (a1 * 2)) << 5)) + 72), 0xC) = (uint8_t)0;
    AT(uint8_t, (uint8_t*)((v6 + ((a1 + (a1 * 2)) << 5)) + 72), 0xD) = (uint8_t)0;
    AT(uint8_t, (uint8_t*)((v6 + ((a1 + (a1 * 2)) << 5)) + 72), 0xE) = (uint8_t)0;
    AT(uint8_t, (uint8_t*)((v6 + ((a1 + (a1 * 2)) << 5)) + 72), 0xF) = (uint8_t)0;
    self->deadParticles = (int32_t)((((word_t)self->deadParticles) + 1));
}

// @fn 0x005EAF60 eax(s0,s1)
extern "C" word_t CParticleEffect_GenerateVelocitySphere_005EAF60(uint8_t* a1, word_t a2)
{
    float v1 = AT(float, a1, 0x60);
    return RandomVecInSphere_005EADC0(v1, a2);
}

// @fn 0x005EB160 st0(s0)
extern "C" float CParticleEffect_GenerateTimeRandom_005EB160(uint8_t* a1)
{
    float v1 = AT(float, a1, 0x28);
    float v2 = AT(float, a1, 0x24);
    return RandomRange_005EA4C0(v2, v1);
}

// @fn 0x005EB180 st0(s0)
extern "C" float CParticleEffect_GenerateDelayRandom_005EB180(uint8_t* a1)
{
    float v1 = AT(float, a1, 0x1C);
    float v2 = AT(float, a1, 0x18);
    return RandomRange_005EA4C0(v2, v1);
}

// @fn 0x005ECC40 void(ecx,s0)
extern "C" void CDebris_t_SetAlpha_005ECC40(CDebris_t* self, float a1)
{
    self->alpha = a1;
}

// @fn 0x005ECC50 al(ecx)
extern "C" uint8_t CDebris_t_WasPickedUp_005ECC50(CDebris_t* self)
{
    return self->pickedUp;
}

// @fn 0x005ECC60 void(ecx,s0)
extern "C" void CDebris_t_SetEmitterPosition_005ECC60(CDebris_t* self, uint8_t* a1)
{
    AT(float, self, 0xCC) = AT(float, a1, 0x0);
    AT(float, self, 0xD0) = AT(float, a1, 0x4);
    AT(float, self, 0xD4) = AT(float, a1, 0x8);
    AT(float, self, 0xD8) = AT(float, a1, 0xC);
}

// @fn 0x005ECC90 void(ecx,s0:b)
extern "C" void Sub_005ECC90(CDebris_t* self, uint8_t a1)
{
    AT(uint8_t, self, 0xDC) = (uint8_t)((uint8_t)a1);
}

// @fn 0x005ECCA0 void(ecx,s0)
extern "C" void Sub_005ECCA0(CDebris_t* self, word_t a1)
{
    AT(word_t, self, 0xE4) = a1;
}

// @fn 0x005EEE50 eax(ecx)
extern "C" void* Crow_t_Crow_t_005EEE50(Crow_t* self)
{
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x0) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    return self;
}

// @fn 0x005F24D0 void(ecx,s0)
extern "C" void RubbishSheet_t_AddToList_005F24D0(RubbishSheet_t* self, uint8_t* a1)
{
    self->next = (RubbishSheet_t*)(AT(word_t, a1, 0x4C));
    self->prev = (RubbishSheet_t*)a1;
    AT(void*, a1, 0x4C) = self;
    AT(void*, ((uint8_t*)self->next), 0x50) = self;
}

// @fn 0x005F24F0 void(ecx)
extern "C" void RubbishSheet_t_RemoveFromList_005F24F0(RubbishSheet_t* self)
{
    AT(word_t, ((uint8_t*)self->next), 0x50) = ((word_t)self->prev);
    AT(word_t, ((uint8_t*)self->prev), 0x4C) = ((word_t)self->next);
}

// @fn 0x005F2510 void(s0:b)
extern "C" void CRubbish_t_SetVisibility_005F2510(uint8_t a1)
{
    AT(uint8_t, g_RubbishHidden_007953D5, 0) = (uint8_t)(((uint8_t)a1 == 0));
}

// @fn 0x005F37D0 void()
extern "C" void CEffectManager_t_SetRenderStates_005F37D0()
{
    SetRenderState_0060BFC0(6, 1);
    SetRenderState_0060BFC0(21, 0);
}

// @fn 0x005F4BD0 eax(ecx)
extern "C" void* CTrailEffect_CTrailEffect_005F4BD0(CTrailEffect* self)
{
    CParticleEffect_CParticleEffect_005EBC60(self, 2);
    self->stepTime = AT(float, g_00663C60, 0);
    self->numTrails = 0;
    self->numTrailParticles = 0;
    self->trailParticles = nullptr;
    self->trailVertices = nullptr;
    self->vtable = (void**)vt_CTrailEffect_0066CDBC;
    return self;
}

// @fn 0x005F4C10 eax(ecx,s0)
extern "C" void* CTrailEffect_CTrailEffect_005F4C10(CTrailEffect* self, uint8_t* a1)
{
    CParticleEffect_CParticleEffect_005EB1A0(self, a1);
    self->trailVertices = nullptr;
    self->trailParticles = nullptr;
    self->vtable = (void**)vt_CTrailEffect_0066CDBC;
    self->numTrails = (uint32_t)(AT(word_t, a1, 0x11C));
    self->stepTime = AT(float, a1, 0x120);
    self->numTrailParticles = (uint32_t)(AT(word_t, a1, 0x124));
    return self;
}

// @fn 0x005F56B0 void()
extern "C" void CWeather_t_RequestCoverCheck_005F56B0()
{
    AT(uint8_t, g_CoverCheckRequested_0079617B, 0) = 1;
}

// @fn 0x005F5A90 void(s0:w)
extern "C" void CWeather_t_ForceWeather_005F5A90(uint16_t a1)
{
    AT(uint16_t, g_ForcedWeather_0079625C, 0) = (uint16_t)((uint16_t)a1);
}

// @fn 0x005F5AA0 void(s0)
extern "C" void CWeather_t_ForceWeatherNow_005F5AA0(word_t a1)
{
    AT(uint16_t, g_ForcedWeather_0079625C, 0) = (uint16_t)a1;
    AT(uint16_t, g_OldWeatherType_00796134, 0) = (uint16_t)a1;
    AT(uint16_t, g_WeatherType_00796178, 0) = (uint16_t)a1;
}

// @fn 0x005F7E70 eax(ecx,s0,s1)
extern "C" void* JitterEffect_t_JitterEffect_t_005F7E70(JitterEffect_t* self, word_t a1, word_t a2)
{
    self->timer = 0.0f;
    self->alpha = 1.0f;
    self->effect = nullptr;
    self->colour = (void*)g_006D8E0C;
    self->entity = (void*)(a1);
    self->active = 0;
    self->kind = a2;
    return self;
}

// @fn 0x005FC000 void(s0)
extern "C" void AddLightConeConfig_005FC000(word_t a1)
{
    vector_t_PushBackConeConfig_005FBF60(g_LightConeConfigs_00797090, a1);
}

// @fn 0x006347C0 eax()
extern "C" word_t StaticInitFxManager_006347C0()
{
    FxManager_t_FxManager_t_0057B4D0(g_FxManager_0076BF38);
    word_t v2 = (word_t)atexit(StaticDtorFxManager_00636A70);
    return v2;
}

// @fn 0x006347E0 eax()
extern "C" word_t StaticInitFxTexDictionary_006347E0()
{
    cGEN_Timer_t_Ctor_00569A90(g_0076CA90);
    word_t v2 = (word_t)atexit(StaticDtorFxTexDictionary_00636A80);
    return v2;
}

// @fn 0x00634D70 eax()
extern "C" word_t StaticInitScreenSplatPool_00634D70()
{
    ScreenSplatPool_t_Ctor_005B89C0(g_ScreenSplatPool_0077D788);
    word_t v2 = (word_t)atexit(StaticDtorScreenSplatPool_00636D70);
    return v2;
}

// @fn 0x00634DF0 eax()
extern "C" word_t StaticInitPlayerBackupSurface_00634DF0()
{
    Texture_t_Construct_005CA850(g_PlayerBackupTexture_0077E858);
    word_t v2 = (word_t)atexit(StaticDtorPlayerBackupSurface_00636D90);
    return v2;
}

// @fn 0x006351F0 eax()
extern "C" word_t Sub_006351F0()
{
    word_t v1 = (word_t)atexit(Sub_00637120);
    return v1;
}

// @fn 0x00635200 eax()
extern "C" word_t Sub_00635200()
{
    word_t v1 = (word_t)atexit(Sub_00637130);
    return v1;
}

// @fn 0x00635210 eax()
extern "C" word_t Sub_00635210()
{
    word_t v1 = (word_t)atexit(Sub_00637150);
    return v1;
}

// @fn 0x00635220 eax()
extern "C" word_t Sub_00635220()
{
    word_t v1 = (word_t)atexit(Sub_00637160);
    return v1;
}

// @fn 0x006352F0 eax()
extern "C" word_t Sub_006352F0()
{
    word_t v1 = (word_t)atexit(Sub_006371A0);
    return v1;
}

// @fn 0x00635300 eax()
extern "C" word_t Sub_00635300()
{
    word_t v1 = (word_t)atexit(Sub_006371B0);
    return v1;
}

// @fn 0x00635310 eax()
extern "C" word_t StaticInitVerminCockroachName_00635310()
{
    String_t_String_t_005FDE50(g_RatModelName_00794A70, (word_t)g_0066CD40);
    word_t v2 = (word_t)atexit(StaticDtorVerminCockroachName_006371C0);
    return v2;
}

// @fn 0x00635330 eax()
extern "C" word_t Sub_00635330()
{
    word_t v1 = (word_t)atexit(Sub_006371D0);
    return v1;
}
