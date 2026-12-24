// Small straight-line functions of the camera code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CCameraData.h"
#include "mh2/classes/CameraShake_t.h"
#include "mh2/classes/CameraVecPair_t.h"
#include "mh2/classes/CutsceneCamKey_t.h"
#include "mh2/classes/FollowCamera_t.h"
#include "mh2/classes/NoiseOctave_t.h"
#include "mh2/classes/PlayerCamera_t.h"

extern "C" {
void CEntity_Constructor_004E6750(void*, word_t);
void CCameraData_DestroyZone_005245B0(void*);
void CEntity_Destructor_004E79A0(void*);
void PlayerCamera_t_StopTargetBlend_00591740(void*, uint8_t, float);
void SetDrugFilter_0053E4C0(word_t);
void Noise_t_Ctor_00595890(void*, word_t, word_t);
void StaticDtorShakeNoiseC_00636BD0();
void StaticDtorShakeNoiseB_00636BE0();
void StaticDtorShakeNoiseA_00636BF0();
void PlayerCamera_t_Ctor_00591DD0(void*);
void StaticDtorPlayerCamera_00636CB0();
void Sub_00636C60();
void Sub_00636C70();
void Sub_00636C80();
void Sub_00636C90();
void CutsceneCamera_t_CutsceneCamera_t_00583910(void*);
void StaticDtorMainCamera_00636D80();
void Sub_00636D40();
void FollowCamera_t_Construct_005CA9A0(void*);
void StaticDtorFollowCamera_00636F70();
extern uint8_t g_00638A9C[];
extern uint8_t g_EmptyString_0063B731[];
extern uint8_t vt_CCameraData_0065F87C[];
extern uint8_t g_006D1278[];
extern uint8_t g_006D1288[];
extern uint8_t g_HideFrontend_0075B62C[];
extern uint8_t g_ShakeNoiseA_0076DF98[];
extern uint8_t g_ShakeNoiseB_0076DFA4[];
extern uint8_t g_ShakeNoiseC_0076DFB0[];
extern uint8_t g_PlayerCamera_0076F240[];
extern uint8_t g_FollowHeight_0076F2BC[];
extern uint8_t g_CollisionTriangles_0076F2C4[];
extern uint8_t g_SweepListA_0076F2C8[];
extern uint8_t g_SweepListB_0076F2CC[];
extern uint8_t g_CollisionMeshCount_0076F328[];
extern uint8_t g_0076F4BD[];
extern uint8_t g_0076F4C0[];
extern uint8_t g_0076F4C4[];
extern uint8_t g_0076F4C8[];
extern uint8_t g_0076F4CC[];
extern uint8_t g_0076F4D0[];
extern uint8_t g_0076F5F8[];
extern uint8_t g_0076F5F9[];
extern uint8_t g_0076F5FA[];
extern uint8_t g_0076F5FB[];
extern uint8_t g_0076F5FC[];
extern uint8_t g_0076F5FD[];
extern uint8_t g_0076F674[];
extern uint8_t g_CutsceneCamera_0077E640[];
extern uint8_t g_LightsChanged_00788BE0[];
extern uint8_t g_Camera_00789488[];
extern uint8_t g_CameraPathActive_00789794[];
extern uint8_t g_CameraPathActive2_00789795[];
extern uint8_t g_PositionPath_00789798[];
extern uint8_t g_LookAtPath_0078979C[];
extern uint8_t g_PairEndTime_007897F4[];
extern uint8_t g_CurrentPairIndex_007897F8[];
extern uint8_t g_FollowCamera_00789808[];
extern uint8_t g_CutsceneScriptFrameOffset_0078D540[];
extern uint8_t g_SkipScriptName_0078D544[];
extern uint8_t g_CutsceneScriptPc_0078D564[];
extern uint8_t g_CutsceneScriptStackOffset_0078D568[];
extern uint8_t g_CutsceneCamera_0078D57C[];
extern uint8_t g_SkipEntity_0078D5E0[];
extern uint8_t g_CutsceneScript_0078D5E4[];
}
// @abi 0x004E6750 eax(ecx,s0)
// @abi 0x005245B0 void(ecx)
// @abi 0x004E79A0 eax(ecx)
// @abi 0x00591740 void(ecx,s0:b,s1)
// @abi 0x0053E4C0 void(s0)
// @abi 0x00595890 eax(ecx,s0,s1)
// @abi 0x00636BD0 void()
// @abi 0x00636BE0 void()
// @abi 0x00636BF0 void()
// @abi 0x00591DD0 eax(ecx)
// @abi 0x00636CB0 eax()
// @abi 0x00636C60 void()
// @abi 0x00636C70 void()
// @abi 0x00636C80 void()
// @abi 0x00636C90 void()
// @abi 0x00583910 eax(ecx)
// @abi 0x00636D80 void()
// @abi 0x00636D40 void()
// @abi 0x005CA9A0 eax(ecx)
// @abi 0x00636F70 void()

// @fn 0x004E19E0 void(ecx,s0)
extern "C" void SetPositionOverride_004E19E0(void* self, uint8_t* a1)
{
    AT(word_t, g_LightsChanged_00788BE0, 0) = 1;
    AT(word_t, self, 0x10) = AT(word_t, a1, 0x0);
    AT(word_t, self, 0x14) = AT(word_t, a1, 0x4);
    AT(word_t, self, 0x18) = AT(word_t, a1, 0x8);
    AT(word_t, self, 0x1C) = AT(word_t, a1, 0xC);
}

// @fn 0x005243F0 eax(ecx,s0)
extern "C" void* CCameraData_CCameraData_005243F0(CCameraData* self, word_t a1)
{
    CEntity_Constructor_004E6750(self, a1);
    self->vtable = (void**)vt_CCameraData_0065F87C;
    self->zone = nullptr;
    return self;
}

// @fn 0x005247C0 void(ecx)
extern "C" void Sub_005247C0(CCameraData* self)
{
    self->vtable = (void**)vt_CCameraData_0065F87C;
    CCameraData_DestroyZone_005245B0(self);
    CEntity_Destructor_004E79A0(self);
}

// @fn 0x00581270 eax(ecx,s0)
extern "C" void* CutsceneCamKey_t_Assign_00581270(CutsceneCamKey_t* self, uint8_t* a1)
{
    self->time = AT(float, a1, 0x0);
    AT(float, self, 0x4) = AT(float, a1, 0x4);
    AT(float, self, 0x8) = AT(float, a1, 0x8);
    AT(float, self, 0xC) = AT(float, a1, 0xC);
    AT(float, self, 0x10) = AT(float, a1, 0x10);
    AT(float, self, 0x14) = AT(float, a1, 0x14);
    AT(float, self, 0x18) = AT(float, a1, 0x18);
    AT(float, self, 0x1C) = AT(float, a1, 0x1C);
    AT(float, self, 0x20) = AT(float, a1, 0x20);
    AT(float, self, 0x24) = AT(float, a1, 0x24);
    AT(float, self, 0x28) = AT(float, a1, 0x28);
    AT(float, self, 0x2C) = AT(float, a1, 0x2C);
    AT(float, self, 0x30) = AT(float, a1, 0x30);
    return self;
}

// @fn 0x00590D80 void(ecx)
extern "C" void PlayerCamera_t_ResetZoom_00590D80(PlayerCamera_t* self)
{
    float v1 = AT(float, g_00638A9C, 0);
    self->rollEndTime = v1;
    self->zoomEndTime = v1;
    self->fadeValue = 1.0f;
    self->roll = 0.0f;
}

// @fn 0x00590DA0 void(ecx,s0,s1,s2,s3)
extern "C" void PlayerCamera_t_StartZoom_00590DA0(PlayerCamera_t* self, float a1, float a2, float a3, float a4)
{
    self->fadeStart = a1;
    self->fadeEnd = a2;
    self->zoomStartTime = a4;
    self->zoomEndTime = (a4 + a3);
}

// @fn 0x00590DC0 void(ecx)
extern "C" void PlayerCamera_t_ResetColour_00590DC0(PlayerCamera_t* self)
{
    AT(uint8_t, self, 0x2D0) = 20;
    AT(uint8_t, self, 0x2D1) = (uint8_t)0;
    AT(uint8_t, self, 0x2D2) = (uint8_t)0;
    AT(uint8_t, self, 0x2D3) = 150;
}

// @fn 0x00590F00 void(ecx,s0:b)
extern "C" void PlayerCamera_t_SetAllCollisionFlags_00590F00(PlayerCamera_t* self, uint8_t a1)
{
    AT(uint8_t, self, 0x3B8) = (uint8_t)((uint8_t)a1);
    AT(uint8_t, self, 0x3B9) = (uint8_t)((uint8_t)a1);
    AT(uint8_t, self, 0x3BA) = (uint8_t)((uint8_t)a1);
    AT(uint8_t, self, 0x3BB) = (uint8_t)((uint8_t)a1);
    AT(uint8_t, self, 0x3BC) = (uint8_t)((uint8_t)a1);
}

// @fn 0x00590FA0 eax(ecx,s0)
extern "C" void* PlayerCamera_t_GetCurrentPositionOffset_00590FA0(PlayerCamera_t* self, word_t a1)
{
    return (uint8_t*)self + 0x5E0;
}

// @fn 0x00590FB0 eax(ecx,s0)
extern "C" void* PlayerCamera_t_GetCurrentLookAtOffset_00590FB0(PlayerCamera_t* self, word_t a1)
{
    return (uint8_t*)self + 0x5F0;
}

// @fn 0x00590FC0 eax(ecx,s0)
extern "C" void* PlayerCamera_t_GetCurrentThirdOffset_00590FC0(PlayerCamera_t* self, word_t a1)
{
    return (uint8_t*)self + 0x600;
}

// @fn 0x00590FD0 void(ecx,s0)
extern "C" void PlayerCamera_t_SetPositionOffset_00590FD0(PlayerCamera_t* self, uint8_t* a1)
{
    AT(float, self, 0x580) = AT(float, a1, 0x0);
    AT(float, self, 0x584) = AT(float, a1, 0x4);
    AT(float, self, 0x588) = AT(float, a1, 0x8);
    AT(float, self, 0x58C) = AT(float, a1, 0xC);
    AT(float, self, 0x5E0) = AT(float, self, 0x580);
    AT(float, self, 0x5E4) = AT(float, self, 0x584);
    AT(float, self, 0x5E8) = AT(float, self, 0x588);
    AT(float, self, 0x5EC) = AT(float, self, 0x58C);
}

// @fn 0x00591030 void(ecx,s0)
extern "C" void PlayerCamera_t_SetLookAtOffset_00591030(PlayerCamera_t* self, uint8_t* a1)
{
    AT(float, self, 0x590) = AT(float, a1, 0x0);
    AT(float, self, 0x594) = AT(float, a1, 0x4);
    AT(float, self, 0x598) = AT(float, a1, 0x8);
    AT(float, self, 0x59C) = AT(float, a1, 0xC);
    AT(float, self, 0x5F0) = AT(float, self, 0x590);
    AT(float, self, 0x5F4) = AT(float, self, 0x594);
    AT(float, self, 0x5F8) = AT(float, self, 0x598);
    AT(float, self, 0x5FC) = AT(float, self, 0x59C);
}

// @fn 0x00591090 void(ecx,s0)
extern "C" void PlayerCamera_t_SetThirdOffset_00591090(PlayerCamera_t* self, uint8_t* a1)
{
    AT(float, self, 0x5A0) = AT(float, a1, 0x0);
    AT(float, self, 0x5A4) = AT(float, a1, 0x4);
    AT(float, self, 0x5A8) = AT(float, a1, 0x8);
    AT(float, self, 0x5AC) = AT(float, a1, 0xC);
    AT(float, self, 0x600) = AT(float, self, 0x5A0);
    AT(float, self, 0x604) = AT(float, self, 0x5A4);
    AT(float, self, 0x608) = AT(float, self, 0x5A8);
    AT(float, self, 0x60C) = AT(float, self, 0x5AC);
}

// @fn 0x00591120 void(ecx,s0)
extern "C" void Sub_00591120(PlayerCamera_t* self, float a1)
{
    AT(float, self, 0x618) = a1;
}

// @fn 0x00591140 void(ecx,s0)
extern "C" void Sub_00591140(PlayerCamera_t* self, float a1)
{
    AT(float, self, 0x61C) = a1;
}

// @fn 0x00591150 st0(ecx)
extern "C" float Sub_00591150(PlayerCamera_t* self)
{
    return AT(float, self, 0x61C);
}

// @fn 0x005911F0 void(ecx,s0)
extern "C" void PlayerCamera_t_SetShakeIndex_005911F0(PlayerCamera_t* self, word_t a1)
{
    self->shakeIndex = a1;
}

// @fn 0x00595500 eax(ecx)
extern "C" void* NoiseOctave_t_Ctor_00595500(NoiseOctave_t* self)
{
    AT(float, self, 0x0) = 1.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    return self;
}

// @fn 0x00595630 void(ecx,s0:b)
extern "C" void CameraShake_t_SetEnabled_00595630(CameraShake_t* self, uint8_t a1)
{
    *(uint8_t*)&self->enabled = (uint8_t)((uint8_t)a1);
}

// @fn 0x005AEBE0 eax(ecx)
extern "C" word_t Sub_005AEBE0(void* self)
{
    return (AT(word_t, self, 0x70) & 0x20000001) == 0x20000001;
}

// @fn 0x005AED00 void()
extern "C" void Sub_005AED00()
{
    AT(word_t, g_CollisionMeshCount_0076F328, 0) = 0;
}

// @fn 0x005AED10 void(s0:b)
extern "C" void Sub_005AED10(uint8_t a1)
{
    AT(uint8_t, g_0076F4BD, 0) = (uint8_t)((uint8_t)a1);
    AT(word_t, g_0076F4C0, 0) = 30;
}

// @fn 0x005AED30 void(s0)
extern "C" void SetOverridePosition_005AED30(uint8_t* a1)
{
    AT(float, g_0076F4C4, 0) = AT(float, a1, 0x0);
    AT(float, g_0076F4C8, 0) = AT(float, a1, 0x4);
    AT(float, g_0076F4CC, 0) = AT(float, a1, 0x8);
    AT(float, g_0076F4D0, 0) = AT(float, a1, 0xC);
}

// @fn 0x005AEFA0 void(s0,s1)
extern "C" void StopTargetBlend_005AEFA0(word_t a1, float a2)
{
    PlayerCamera_t_StopTargetBlend_00591740(g_PlayerCamera_0076F240, (uint8_t)a1, a2);
}

// @fn 0x005AEFC0 void()
extern "C" void Sub_005AEFC0()
{
    AT(uint8_t, g_0076F5FD, 0) = (uint8_t)0;
    AT(word_t, g_SweepListA_0076F2C8, 0) = 0;
    AT(word_t, g_SweepListB_0076F2CC, 0) = 0;
}

// @fn 0x005AEFE0 void()
extern "C" void Sub_005AEFE0()
{
    uint8_t* v1 = AT(uint8_t*, g_CollisionTriangles_0076F2C4, 0);
    AT(uint8_t*, g_SweepListA_0076F2C8, 0) = (v1 + 0x9600);
    AT(uint8_t, g_0076F5FD, 0) = 1;
    AT(uint8_t*, g_SweepListB_0076F2CC, 0) = ((v1 + 0x9600) + 0x12C0);
}

// @fn 0x005AF010 void(s0:b)
extern "C" void Sub_005AF010(uint8_t a1)
{
    AT(uint8_t, g_0076F5F8, 0) = (uint8_t)((uint8_t)a1);
}

// @fn 0x005AF020 void(s0:b)
extern "C" void Sub_005AF020(uint8_t a1)
{
    AT(uint8_t, g_0076F5F9, 0) = (uint8_t)((uint8_t)a1);
}

// @fn 0x005AF030 void(s0:b)
extern "C" void Sub_005AF030(uint8_t a1)
{
    AT(uint8_t, g_0076F5FA, 0) = (uint8_t)((uint8_t)a1);
}

// @fn 0x005AF040 void(s0:b)
extern "C" void Sub_005AF040(uint8_t a1)
{
    AT(uint8_t, g_0076F5FB, 0) = (uint8_t)((uint8_t)a1);
}

// @fn 0x005AF050 void(s0:b)
extern "C" void Sub_005AF050(uint8_t a1)
{
    AT(uint8_t, g_0076F5FC, 0) = (uint8_t)((uint8_t)a1);
}

// @fn 0x005AF710 void(ecx)
extern "C" void StopFreeLook_005AF710(void* self)
{
    AT(uint8_t, self, 0x10B8) = 0;
}

// @fn 0x005AF770 void(s0:b)
extern "C" void Sub_005AF770(uint8_t a1)
{
    AT(uint8_t, g_0076F674, 0) = (uint8_t)((uint8_t)a1);
}

// @fn 0x005AF930 void(ecx)
extern "C" void StopLookAtEntity_005AF930(void* self)
{
    AT(word_t, self, 0x137C) = 0;
    AT(uint8_t, self, 0x1374) = (uint8_t)0;
    AT(word_t, g_HideFrontend_0075B62C, 0) = 0;
    SetDrugFilter_0053E4C0(0);
}

// @fn 0x005C9F30 void()
extern "C" void CameraPath_t_StopAll_005C9F30()
{
    AT(uint8_t, g_CameraPathActive_00789794, 0) = (uint8_t)0;
    AT(uint8_t, g_CameraPathActive2_00789795, 0) = (uint8_t)0;
    AT(word_t, g_PositionPath_00789798, 0) = 0;
    AT(word_t, g_LookAtPath_0078979C, 0) = 0;
}

// @fn 0x005CA8B0 void(ecx)
extern "C" void FollowCamera_t_Reset_005CA8B0(FollowCamera_t* self)
{
    AT(float, self, 0x14) = 0.0f;
    AT(word_t, self, 0x8) = 0;
    self->numPresets = 0;
    AT(uint8_t, self, 0x10) = (uint8_t)0;
    AT(uint8_t, self, 0x11) = (uint8_t)0;
    AT(word_t, self, 0x19B4) = 0;
    AT(word_t, self, 0x19B8) = 0;
    AT(word_t, self, 0x19BC) = -1;
    AT(word_t, self, 0x19C0) = 0;
    AT(uint8_t, self, 0x19C4) = 1;
    AT(uint8_t, self, 0x1A08) = (uint8_t)0;
}

// @fn 0x005CA8F0 void()
extern "C" void FollowCamera_t_ClearState_005CA8F0()
{
    AT(word_t, g_CurrentPairIndex_007897F8, 0) = 0;
    AT(float, g_PairEndTime_007897F4, 0) = 0.0f;
}

// @fn 0x005CA980 eax(ecx)
extern "C" void* CameraVecPair_t_Construct_005CA980(CameraVecPair_t* self)
{
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x14) = 0.0f;
    return self;
}

// @fn 0x005D02A0 void()
extern "C" void SetCutsceneCamera_005D02A0()
{
    AT(word_t, g_CutsceneCamera_0078D57C, 0) = AT(word_t, g_Camera_00789488, 0);
}

// @fn 0x005D0430 void()
extern "C" void ResetCutsceneState_005D0430()
{
    uint8_t v1 = AT(uint8_t, g_EmptyString_0063B731, 0);
    AT(word_t, g_SkipEntity_0078D5E0, 0) = 0;
    AT(uint8_t, g_SkipScriptName_0078D544, 0) = (uint8_t)v1;
    AT(word_t, g_CutsceneScript_0078D5E4, 0) = 0;
}

// @fn 0x005D06B0 void(s0)
extern "C" void SetCutsceneScript_005D06B0(uint8_t* a1)
{
    AT(uint8_t*, g_CutsceneScript_0078D5E4, 0) = a1;
    AT(word_t, g_CutsceneScriptPc_0078D564, 0) = AT(word_t, a1, 0x38);
    AT(word_t, g_CutsceneScriptStackOffset_0078D568, 0) = AT(word_t, a1, 0x5C);
    AT(word_t, g_CutsceneScriptFrameOffset_0078D540, 0) = AT(word_t, a1, 0x60);
}

// @fn 0x006349F0 eax()
extern "C" word_t StaticInitShakeNoiseC_006349F0()
{
    Noise_t_Ctor_00595890(g_ShakeNoiseC_0076DFB0, 5, 0);
    word_t v2 = (word_t)atexit(StaticDtorShakeNoiseC_00636BD0);
    return v2;
}

// @fn 0x00634A10 eax()
extern "C" word_t StaticInitShakeNoiseB_00634A10()
{
    Noise_t_Ctor_00595890(g_ShakeNoiseB_0076DFA4, 5, 0);
    word_t v2 = (word_t)atexit(StaticDtorShakeNoiseB_00636BE0);
    return v2;
}

// @fn 0x00634A30 eax()
extern "C" word_t StaticInitShakeNoiseA_00634A30()
{
    Noise_t_Ctor_00595890(g_ShakeNoiseA_0076DF98, 5, 0);
    word_t v2 = (word_t)atexit(StaticDtorShakeNoiseA_00636BF0);
    return v2;
}

// @fn 0x00634AC0 eax()
extern "C" word_t StaticInitPlayerCamera_00634AC0()
{
    PlayerCamera_t_Ctor_00591DD0(g_PlayerCamera_0076F240);
    word_t v2 = (word_t)atexit(StaticDtorPlayerCamera_00636CB0);
    return v2;
}

// @fn 0x00634AE0 eax()
extern "C" word_t InitCameraParamFromPlayerCameraA_00634AE0()
{
    AT(float, g_006D1278, 0) = AT(float, g_FollowHeight_0076F2BC, 0);
    word_t v2 = (word_t)atexit(Sub_00636C60);
    return v2;
}

// @fn 0x00634B00 eax()
extern "C" word_t InitCameraParamFromPlayerCameraB_00634B00()
{
    AT(float, g_006D1288, 0) = AT(float, g_FollowHeight_0076F2BC, 0);
    word_t v2 = (word_t)atexit(Sub_00636C70);
    return v2;
}

// @fn 0x00634B20 eax()
extern "C" word_t Sub_00634B20()
{
    word_t v1 = (word_t)atexit(Sub_00636C80);
    return v1;
}

// @fn 0x00634B30 eax()
extern "C" word_t Sub_00634B30()
{
    word_t v1 = (word_t)atexit(Sub_00636C90);
    return v1;
}

// @fn 0x00634D90 eax()
extern "C" word_t StaticInitMainCamera_00634D90()
{
    CutsceneCamera_t_CutsceneCamera_t_00583910(g_CutsceneCamera_0077E640);
    word_t v2 = (word_t)atexit(StaticDtorMainCamera_00636D80);
    return v2;
}

// @fn 0x00634DB0 eax()
extern "C" word_t Sub_00634DB0()
{
    word_t v1 = (word_t)atexit(Sub_00636D40);
    return v1;
}

// @fn 0x00635050 eax()
extern "C" word_t StaticInitFollowCamera_00635050()
{
    FollowCamera_t_Construct_005CA9A0(g_FollowCamera_00789808);
    word_t v2 = (word_t)atexit(StaticDtorFollowCamera_00636F70);
    return v2;
}
