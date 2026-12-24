// Small straight-line functions of the level code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/LevelSettings_t.h"

extern "C" {
word_t FollowCamera_t_LoadPresets_005CB270();
void CEntityInstanceStore_t_Clear_00523C00(void*);
void World_t_AddLight_005CF800(void*, word_t);
void CEffectManager_t_Render_005F3930(word_t);
void SetRenderState_0060BFC0(word_t, word_t);
void PushBlendState_006094C0();
void Fx_t_Render_00572BA0(word_t);
void PopBlendState_006094F0();
void ClearCurrentCamera_005B7720();
void Begin2D_0060B610(word_t);
void SetTextColour_0053F490(word_t, word_t, word_t, word_t);
void RenderTextOverlays_005896A0();
void Camera_t_EndScene_005B7700();
uint8_t* EntityShadowManager_GetInstance_00403076();
void EntityShadowManager_Render_005C0710(void*);
uint8_t* GetWorld_005C31C0(uint8_t);
word_t World_t_GetSectorMaskAt_005CD2C0(void*, word_t);
void LevelSettings_t_SetDefaults_005C86F0(void*);
void CWeather_t_InterpolateSettings_005F5710();
void LevelSettings_t_ParseFile_005C9B50(void*, uint8_t);
void StaticDtorLevelNames_006365F0();
void Sub_00636640();
void String_t_String_t_005FDE50(void*, word_t);
void StaticDtorCurrentLevelName_00636E30();
void LevelSettings_t_Construct_005C9970(void*);
void StaticDtorLevelSettings_00636E40();
void Sub_00636E50();
void Sub_00636F80();
void String_t_String_t_005FDA60(void*);
void StaticDtorBookendExecutionAnim_006372B0();
void Sub_006372C0();
void StaticDtorBookendExecutionVectors_00637330();
extern uint8_t g_MemPhaseFlag_006B324C[];
extern uint8_t g_LevelNames_006EBF90[];
extern uint8_t g_LevelNumber_006ECBA0[];
extern uint8_t g_EntityInstanceStore_00758870[];
extern uint8_t g_SavedMemPhaseFlag_0076CEFC[];
extern uint8_t g_ExtraWorldLight_00788BF0[];
extern uint8_t g_ExtraWorldLightAdded_00788BF8[];
extern uint8_t g_IsFullView_00789460[];
extern uint8_t g_World_0078947C[];
extern uint8_t g_Paused_0078949C[];
extern uint8_t g_LevelSettings_00789510[];
extern uint8_t g_LevelName_007895E4[];
extern uint8_t g_BookendExecutionVectors_007976F8[];
extern uint8_t g_007976FC[];
extern uint8_t g_00797700[];
extern uint8_t g_00797704[];
extern uint8_t g_00797708[];
extern uint8_t g_0079770C[];
extern uint8_t g_00797710[];
extern uint8_t g_00797714[];
extern uint8_t g_ExecutionRampTexture_00797718[];
}
// @abi 0x005CB270 eax()
// @abi 0x00523C00 void(ecx)
// @abi 0x005CF800 void(ecx,s0)
// @abi 0x005F3930 eax(s0)
// @abi 0x0060BFC0 eax(s0,s1)
// @abi 0x006094C0 void()
// @abi 0x00572BA0 void(s0)
// @abi 0x006094F0 eax()
// @abi 0x005B7720 void()
// @abi 0x0060B610 void(s0)
// @abi 0x0053F490 void(s0,s1,s2,s3)
// @abi 0x005896A0 eax()
// @abi 0x005B7700 void()
// @abi 0x00403076 eax()
// @abi 0x005C0710 void(ecx)
// @abi 0x005C31C0 eax(s0:b)
// @abi 0x005CD2C0 eax(ecx,s0)
// @abi 0x005C86F0 void(ecx)
// @abi 0x005F5710 eax()
// @abi 0x005C9B50 eax(ecx,s0:b)
// @abi 0x006365F0 void()
// @abi 0x00636640 void()
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x00636E30 eax()
// @abi 0x005C9970 eax(ecx)
// @abi 0x00636E40 void()
// @abi 0x00636E50 void()
// @abi 0x00636F80 void()
// @abi 0x005FDA60 eax(ecx)
// @abi 0x006372B0 eax()
// @abi 0x006372C0 void()
// @abi 0x00637330 void()

// @fn 0x004B05F0 al()
extern "C" uint8_t IsLevelDataLoaded_004B05F0()
{
    return FollowCamera_t_LoadPresets_005CB270() != 0;
}

// @fn 0x00523CE0 void()
extern "C" void ClearStore_00523CE0()
{
    CEntityInstanceStore_t_Clear_00523C00(g_EntityInstanceStore_00758870);
}

// @fn 0x005C1560 void(s0)
extern "C" void AddExtraWorldLight_005C1560(uint8_t* a1)
{
    word_t v1 = AT(word_t, g_ExtraWorldLight_00788BF0, 0);
    AT(uint8_t, g_ExtraWorldLightAdded_00788BF8, 0) = 1;
    World_t_AddLight_005CF800(a1, v1);
}

// @fn 0x005C31B0 void(s0)
extern "C" void SetWorld_005C31B0(word_t a1)
{
    AT(word_t, g_World_0078947C, 0) = a1;
}

// @fn 0x005C3430 void(s0)
extern "C" void RenderEffects_005C3430(word_t a1)
{
    CEffectManager_t_Render_005F3930(a1);
    SetRenderState_0060BFC0(14, 0);
    PushBlendState_006094C0();
    Fx_t_Render_00572BA0(a1);
    PopBlendState_006094F0();
}

// @fn 0x005C3460 void(s0)
extern "C" void Sub_005C3460(word_t a1)
{
    ClearCurrentCamera_005B7720();
}

// @fn 0x005C3470 void(s0)
extern "C" void Sub_005C3470(word_t a1)
{
    Begin2D_0060B610(0);
    SetTextColour_0053F490(255, 255, 255, 255);
    RenderTextOverlays_005896A0();
    Begin2D_0060B610(1);
}

// @fn 0x005C34B0 void(s0)
extern "C" void EndScene_005C34B0(word_t a1)
{
    Camera_t_EndScene_005B7700();
}

// @fn 0x005C36D0 void()
extern "C" void RenderShadows_005C36D0()
{
    AT(uint8_t, g_SavedMemPhaseFlag_0076CEFC, 0) = (uint8_t)(AT(uint8_t, g_MemPhaseFlag_006B324C, 0));
    AT(uint8_t, g_MemPhaseFlag_006B324C, 0) = 0;
    EntityShadowManager_Render_005C0710(EntityShadowManager_GetInstance_00403076());
    AT(uint8_t, g_MemPhaseFlag_006B324C, 0) = (uint8_t)(AT(uint8_t, g_SavedMemPhaseFlag_0076CEFC, 0));
}

// @fn 0x005C3BC0 al()
extern "C" uint8_t IsFullViewWindow_005C3BC0()
{
    return AT(uint8_t, g_IsFullView_00789460, 0);
}

// @fn 0x005C3BD0 eax(s0)
extern "C" word_t SetPaused_005C3BD0(word_t a1)
{
    AT(word_t, g_Paused_0078949C, 0) = a1;
    return 1;
}

// @fn 0x005C3C90 eax(s0)
extern "C" word_t GetSectorMaskAt_005C3C90(word_t a1)
{
    uint8_t* v1 = GetWorld_005C31C0((uint8_t)0);
    return World_t_GetSectorMaskAt_005CD2C0(v1, a1);
}

// @fn 0x005C9ED0 void(ecx)
extern "C" void LevelSettings_t_Load_005C9ED0(LevelSettings_t* self)
{
    LevelSettings_t_SetDefaults_005C86F0(self);
    CWeather_t_InterpolateSettings_005F5710();
    LevelSettings_t_ParseFile_005C9B50(self, (uint8_t)1);
    LevelSettings_t_ParseFile_005C9B50(self, (uint8_t)0);
}

// @fn 0x006342A0 eax()
extern "C" word_t StaticInitLevelNames_006342A0()
{
    word_t v1 = (word_t)atexit(StaticDtorLevelNames_006365F0);
    return v1;
}

// @fn 0x006342B0 eax()
extern "C" word_t Sub_006342B0()
{
    word_t v1 = (word_t)atexit(Sub_00636640);
    return v1;
}

// @fn 0x00634F10 eax()
extern "C" word_t StaticInitCurrentLevelName_00634F10()
{
    word_t v1 = AT(word_t, g_LevelNumber_006ECBA0, 0);
    String_t_String_t_005FDE50(g_LevelName_007895E4, (word_t)(g_LevelNames_006EBF90 + ((v1 + (v1 * 4)) * 4)));
    word_t v3 = (word_t)atexit(StaticDtorCurrentLevelName_00636E30);
    return v3;
}

// @fn 0x00634F40 eax()
extern "C" word_t StaticInitLevelSettings_00634F40()
{
    LevelSettings_t_Construct_005C9970(g_LevelSettings_00789510);
    word_t v2 = (word_t)atexit(StaticDtorLevelSettings_00636E40);
    return v2;
}

// @fn 0x00634F60 eax()
extern "C" word_t Sub_00634F60()
{
    word_t v1 = (word_t)atexit(Sub_00636E50);
    return v1;
}

// @fn 0x00635070 eax()
extern "C" word_t Sub_00635070()
{
    word_t v1 = (word_t)atexit(Sub_00636F80);
    return v1;
}

// @fn 0x00635480 eax()
extern "C" word_t StaticInitBookendExecutionAnim_00635480()
{
    String_t_String_t_005FDA60(g_ExecutionRampTexture_00797718);
    word_t v2 = (word_t)atexit(StaticDtorBookendExecutionAnim_006372B0);
    return v2;
}

// @fn 0x006354A0 eax()
extern "C" word_t Sub_006354A0()
{
    word_t v1 = (word_t)atexit(Sub_006372C0);
    return v1;
}

// @fn 0x00635510 eax()
extern "C" word_t StaticInitBookendExecutionVectors_00635510()
{
    AT(float, g_00797704, 0) = 0.0f;
    AT(float, g_00797700, 0) = 0.0f;
    AT(float, g_007976FC, 0) = 0.0f;
    AT(float, g_BookendExecutionVectors_007976F8, 0) = 0.0f;
    AT(float, g_00797714, 0) = 0.0f;
    AT(float, g_00797710, 0) = 0.0f;
    AT(float, g_0079770C, 0) = 0.0f;
    AT(float, g_00797708, 0) = 0.0f;
    word_t v1 = (word_t)atexit(StaticDtorBookendExecutionVectors_00637330);
    return v1;
}

// @fn 0x00635F40 void()
extern "C" void Sub_00635F40() {}
