// Small straight-line functions of the sound code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/AmbientZone_t.h"
#include "mh2/classes/AnimSound_t.h"
#include "mh2/classes/AudioOutput_t.h"
#include "mh2/classes/EnvSound_t.h"
#include "mh2/classes/ScriptSound_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/neo_CriAdxStream.h"
#include "mh2/classes/neo_CriAixStream.h"
#include "mh2/classes/neo_CriAudioStream.h"

extern "C" {
void cMusicManager_FadeAmbientTrack_00403436(void*, void*, uint8_t, word_t, float);
void cMusicManager_SetAmbientPan_004C61F0(void*, void*, word_t);
void ColTriangle_t_Constructor_004DE9F0(void*);
float cAudioManager_RandomSemitoneDisplacement_004BDED0(void*, float);
void String_t_AssignString_005FDD40(void*, void*);
word_t Sub_004F8C40(word_t);
void HandleSignal_004BE4A0(word_t, word_t);
void String_t_Dtor_005FDB40(void*);
void cAudioManager_Terminate_004BF270(void*);
word_t cAudioManager_CreateEntity_004BF330(void*, word_t, word_t);
void cAudioManager_DestroyEntity_004BF3F0(void*, word_t);
void cAudioManager_SetEntityStatus_004BDC10(void*, word_t, word_t);
word_t cAudioManager_PlayOneShot_004BDC40(void*, word_t, uint16_t, float);
void cAudioManager_ReportCollision_004B5590(void*, word_t, word_t, word_t, uint8_t, uint8_t, float, float);
uint8_t ScriptedStream_t_IsPrepared_004CABA0(void*);
void cAudioManager_SetSpeechStopRequested_004B8540(void*, word_t);
void cMusicManager_StopAll_004C5C90(void*);
void cMusicManager_SetMode_004C5CD0(void*, uint8_t);
uint8_t cMusicManager_GetMode_004C5D10(void*);
uint8_t ScriptedStream_t_IsReady_004CA880(void*);
uint8_t ScriptedStream_t_IsFinished_004CAB60(void*);
extern uint8_t g_0063BD4C[];
extern uint8_t g_00659998[];
extern uint8_t g_0065A570[];
extern uint8_t vt_neo_CriAudioStream_0065AA14[];
extern uint8_t g_006960F4[];
extern uint8_t g_AnimHandleStack_006EE548[];
extern uint8_t g_NumFreeAnimHandles_006EE5C0[];
extern uint8_t g_006EE5C8[];
extern uint8_t g_AudioManager_006EE908[];
extern uint8_t g_EnvHandleStack_006F9068[];
extern uint8_t g_NumFreeEnvHandles_006F9108[];
extern uint8_t g_006F9110[];
extern uint8_t g_ScriptHandleStack_006F9114[];
extern uint8_t g_NumFreeScriptHandles_006F9164[];
extern uint8_t g_006F916C[];
extern uint8_t g_AudioOutput_006FC1A0[];
extern uint8_t g_MusicManager_006FC1B8[];
extern uint8_t g_006FC2E2[];
extern uint8_t g_006FC2E3[];
}
// @abi 0x00403436 void(ecx,s0,s1:b,s2,s3)
// @abi 0x004C61F0 void(ecx,s0,s1)
// @abi 0x004DE9F0 eax(ecx)
// @abi 0x004BDED0 st0(ecx,s0)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x004F8C40 eax(s0)
// @abi 0x004BE4A0 void(s0,s1)
// @abi 0x005FDB40 void(ecx)
// @abi 0x004BF270 void(ecx)
// @abi 0x004BF330 eax(ecx,s0,s1)
// @abi 0x004BF3F0 void(ecx,s0)
// @abi 0x004BDC10 void(ecx,s0,s1)
// @abi 0x004BDC40 eax(ecx,s0,s1:w,s2)
// @abi 0x004B5590 void(ecx,s0,s1,s2,s3:b,s4:b,s5,s6)
// @abi 0x004CABA0 al(ecx)
// @abi 0x004B8540 void(ecx,s0)
// @abi 0x004C5C90 void(ecx)
// @abi 0x004C5CD0 void(ecx,s0:b)
// @abi 0x004C5D10 al(ecx)
// @abi 0x004CA880 al(ecx)
// @abi 0x004CAB60 al(ecx)

// @fn 0x004B1FB0 void(s0,s1,s2)
extern "C" void AmbientStreamManager_t_FadeInStream_004B1FB0(uint8_t* a1, word_t a2, float a3)
{
    cMusicManager_FadeAmbientTrack_00403436(g_MusicManager_006FC1B8, (a1 - 0x5), (uint8_t)1, a2, a3);
}

// @fn 0x004B1FE0 void(s0,s1)
extern "C" void AmbientStreamManager_t_SetStreamPan_004B1FE0(uint8_t* a1, word_t a2)
{
    cMusicManager_SetAmbientPan_004C61F0(g_MusicManager_006FC1B8, (a1 - 0x5), a2);
}

// @fn 0x004B2040 eax(ecx)
extern "C" void* AmbientZone_t_Constructor_004B2040(AmbientZone_t* self)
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
    AT(float, self, 0x3C) = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    AT(float, self, 0x34) = 0.0f;
    AT(float, self, 0x30) = 0.0f;
    ColTriangle_t_Constructor_004DE9F0(((uint8_t*)self + 0x40));
    ColTriangle_t_Constructor_004DE9F0(((uint8_t*)self + 0x60));
    return self;
}

// @fn 0x004B2BA0 void(ecx)
extern "C" void AnimSound_t_AssignId_004B2BA0(AnimSound_t* self)
{
    uint8_t* v1 = AT(uint8_t*, g_006EE5C8, 0);
    AT(uint8_t*, g_006EE5C8, 0) = (v1 + 0x1);
    self->id = (int32_t)(word_t)((v1 + 0x1));
}

// @fn 0x004B2C10 void(ecx)
extern "C" void AnimSound_t_FreeHandle_004B2C10(AnimSound_t* self)
{
    AT(word_t, ((uint8_t*)self->handle), 0x0) = 0;
    uint8_t v2 = AT(uint8_t, g_NumFreeAnimHandles_006EE5C0, 0);
    AT(word_t, (g_AnimHandleStack_006EE548 + ((uint8_t)v2 * 4)), 0x0) = ((word_t)self->handle);
    AT(uint8_t, g_NumFreeAnimHandles_006EE5C0, 0) = (uint8_t)(((uint8_t)v2 + 1));
    self->handle = nullptr;
}

// @fn 0x004B2C90 eax(ecx,s0)
extern "C" void* AnimSound_t_CopyFrom_004B2C90(AnimSound_t* self, uint8_t* a1)
{
    self->flags = (uint8_t)((uint8_t)(AT(uint8_t, a1, 0x0)));
    self->handle = (void*)(AT(word_t, a1, 0x4));
    self->sampleName = (char*)(AT(word_t, a1, 0x8));
    self->bank = (int32_t)(AT(word_t, a1, 0xC));
    self->framesPlayed = (int32_t)(AT(word_t, a1, 0x10));
    self->id = (int32_t)(AT(word_t, a1, 0x14));
    AT(float, self, 0x18) = AT(float, a1, 0x18);
    AT(float, self, 0x1C) = AT(float, a1, 0x1C);
    AT(float, self, 0x20) = AT(float, a1, 0x20);
    AT(float, self, 0x24) = AT(float, a1, 0x24);
    self->entity = (void*)(AT(word_t, a1, 0x28));
    self->estimatedVolume = AT(float, a1, 0x2C);
    self->volume = (uint8_t)((uint8_t)(AT(uint8_t, a1, 0x30)));
    self->radius = (int8_t)((uint8_t)(AT(uint8_t, a1, 0x31)));
    self->userData = (int32_t)(AT(word_t, a1, 0x34));
    self->counter = (uint8_t)((uint8_t)(AT(uint8_t, a1, 0x38)));
    self->entityStatusIndex = (int32_t)(AT(word_t, a1, 0x3C));
    self->stopRequested = (uint8_t)((uint8_t)(AT(uint8_t, a1, 0x40)));
    return self;
}

// @fn 0x004B2D10 void(ecx)
extern "C" void cAudioManager_SetupAnimSoundSample_004B2D10(cAudioManager* self)
{
    float v2 = AT(float, g_0063BD4C, 0);
    AT(word_t, self, 0xDC) = ((word_t)self->animSoundEntity);
    AT(float, self, 0x10C) = v2;
    AT(word_t, self, 0xEC) = 0;
    AT(word_t, self, 0xF0) = 0;
    AT(word_t, self, 0x12C) = 1;
    AT(uint8_t, self, 0x134) = (uint8_t)0;
}

// @fn 0x004B2F00 void(ecx,s0:b)
extern "C" void cAudioManager_SetSampleLooping_004B2F00(cAudioManager* self, uint8_t a1)
{
    AT(word_t, self, 0x100) = 0;
    AT(word_t, self, 0x118) = 0;
    AT(word_t, self, 0x144) = 4;
    AT(word_t, self, 0x130) = 0;
}

// @fn 0x004B2F30 void(ecx,s0:b)
extern "C" void cAudioManager_SetAnimSoundOneShot_004B2F30(cAudioManager* self, uint8_t a1)
{
    AT(word_t, self, 0x104) = 0;
    AT(word_t, self, 0x144) = 0;
    AT(word_t, self, 0x100) = 1;
    AT(word_t, self, 0x118) = 1;
    AT(word_t, self, 0x108) = -1;
    AT(word_t, self, 0x130) = AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) + (uint8_t)a1) * 4)), 0x9790);
}

// @fn 0x004B4FC0 al(s0,s1,s2,s3,s4)
extern "C" uint8_t cAudioManager_GetFistVsPedSample_004B4FC0(uint8_t* a1, uint8_t* a2, word_t a3, word_t a4, word_t a5)
{
    AT(float, a2, 0xC) = 1.0f;
    AT(uint8_t*, a2, 0x0) = g_00659998;
    AT(word_t, a2, 0x4) = 7;
    AT(word_t, a1, 0x0) = (AT(word_t, a1, 0x0) + 1);
    return 1;
}

// @fn 0x004B5020 al(s0,s1,s2,s3,s4)
extern "C" uint8_t cAudioManager_ReturnTrue_004B5020(word_t a1, word_t a2, word_t a3, word_t a4, word_t a5)
{
    return 1;
}

// @fn 0x004B7A70 void(ecx)
extern "C" void cAudioManager_ClearWhiteNoise_004B7A70(cAudioManager* self)
{
    self->whiteNoiseOn = 0;
}

// @fn 0x004B7E80 ax(s0:w,s1)
extern "C" uint16_t cAudioManager_GetFootstepSample_004B7E80(uint16_t a1, word_t a2)
{
    return (uint16_t)a1;
}

// @fn 0x004B81F0 al(s0,s1,s2)
extern "C" uint8_t cAudioManager_ReturnFalse_004B81F0(word_t a1, word_t a2, word_t a3)
{
    return 0;
}

// @fn 0x004B86E0 void(s0)
extern "C" void SetSpeechDistanceFilter_004B86E0(float a1)
{
    AT(float, g_006960F4, 0) = a1;
}

// @fn 0x004BDDF0 al()
extern "C" uint8_t GetEffectsFadeVolume_004BDDF0()
{
    return AT(uint8_t, g_006FC2E2, 0);
}

// @fn 0x004BDE00 al()
extern "C" uint8_t GetMusicFadeVolume_004BDE00()
{
    return AT(uint8_t, g_006FC2E3, 0);
}

// @fn 0x004BDE50 al(s0:b,s1,s2)
extern "C" uint8_t cAudioManager_ComputeVolume_004BDE50(uint8_t a1, word_t a2, word_t a3)
{
    return (uint8_t)a1;
}

// @fn 0x004BE250 void(ecx,s0,s1,s2)
extern "C" void cAudioManager_SetListenerOffset_004BE250(cAudioManager* self, float a1, float a2, float a3)
{
    AT(float, self, 0xCC) = a1;
    AT(float, self, 0xD0) = a2;
    AT(float, self, 0xD4) = a3;
}

// @fn 0x004BE480 eax(s0)
extern "C" word_t HandleIsAllocated_004BE480(word_t a1)
{
    return (a1 & -2) == 224;
}

// @fn 0x004BE4D0 eax(s0)
extern "C" word_t HandleIsFinished_004BE4D0(word_t a1)
{
    return a1 & 1;
}

// @fn 0x004BE590 eax(ecx)
extern "C" word_t cAudioManager_GetMiscEntity_004BE590(cAudioManager* self)
{
    return (word_t)self->miscEntity;
}

// @fn 0x004BE640 void(ecx,s0)
extern "C" void cAudioManager_SetOcclusionFadeTime_004BE640(cAudioManager* self, float a1)
{
    self->occlusionFadeTime = a1;
}

// @fn 0x004BE650 void(ecx,s0)
extern "C" void cAudioManager_SetMinDoorVolume_004BE650(cAudioManager* self, float a1)
{
    self->minDoorVolume = a1;
}

// @fn 0x004C1490 void(ecx)
extern "C" void EnvSound_t_AssignId_004C1490(EnvSound_t* self)
{
    uint8_t* v1 = AT(uint8_t*, g_006F9110, 0);
    AT(uint8_t*, g_006F9110, 0) = (v1 + 0x1);
    self->id = (int32_t)(word_t)((v1 + 0x1));
}

// @fn 0x004C1500 void(ecx)
extern "C" void EnvSound_t_FreeHandle_004C1500(EnvSound_t* self)
{
    AT(word_t, ((uint8_t*)self->handle), 0x0) = 0;
    uint8_t v2 = AT(uint8_t, g_NumFreeEnvHandles_006F9108, 0);
    AT(word_t, (g_EnvHandleStack_006F9068 + ((uint8_t)v2 * 4)), 0x0) = ((word_t)self->handle);
    AT(uint8_t, g_NumFreeEnvHandles_006F9108, 0) = (uint8_t)(((uint8_t)v2 + 1));
    self->handle = nullptr;
}

// @fn 0x004C15D0 eax(ecx,s0)
extern "C" void* EnvSound_t_CopyFrom_004C15D0(EnvSound_t* self, uint8_t* a1)
{
    self->flags = (uint8_t)((uint8_t)(AT(uint8_t, a1, 0x0)));
    self->handle = (void*)(AT(word_t, a1, 0x4));
    self->sampleName = (char*)(AT(word_t, a1, 0x8));
    self->bank = (int32_t)(AT(word_t, a1, 0xC));
    self->framesPlayed = (int32_t)(AT(word_t, a1, 0x10));
    self->id = (int32_t)(AT(word_t, a1, 0x14));
    AT(float, self, 0x18) = AT(float, a1, 0x18);
    AT(float, self, 0x1C) = AT(float, a1, 0x1C);
    AT(float, self, 0x20) = AT(float, a1, 0x20);
    AT(float, self, 0x24) = AT(float, a1, 0x24);
    self->entity = (void*)(AT(word_t, a1, 0x28));
    self->estimatedVolume = AT(float, a1, 0x2C);
    self->volume = (uint8_t)((uint8_t)(AT(uint8_t, a1, 0x30)));
    self->radius = (int8_t)((uint8_t)(AT(uint8_t, a1, 0x31)));
    self->counter = (uint8_t)((uint8_t)(AT(uint8_t, a1, 0x32)));
    return self;
}

// @fn 0x004C1640 void(ecx)
extern "C" void cAudioManager_SetupEnvSoundSample_004C1640(cAudioManager* self)
{
    float v2 = AT(float, g_0063BD4C, 0);
    AT(word_t, self, 0xDC) = ((word_t)self->envSoundEntity);
    AT(float, self, 0x10C) = v2;
    AT(word_t, self, 0xEC) = 0;
    AT(word_t, self, 0xF0) = 0;
    AT(word_t, self, 0x12C) = 1;
    AT(uint8_t, self, 0x134) = (uint8_t)0;
}

// @fn 0x004C1830 void(ecx,s0:b)
extern "C" void cAudioManager_SetEnvSoundOneShotRandomPitch_004C1830(cAudioManager* self, uint8_t a1)
{
    float v2 = cAudioManager_RandomSemitoneDisplacement_004BDED0(self, AT(float, g_0065A570, 0));
    float v3 = AT(float, self, 0xF4);
    AT(word_t, self, 0x104) = 0;
    AT(word_t, self, 0x144) = 0;
    AT(float, self, 0xF4) = (v2 + v3);
    AT(word_t, self, 0x100) = 1;
    AT(word_t, self, 0x108) = -1;
    AT(word_t, self, 0x118) = 1;
    AT(word_t, self, 0x130) = AT(word_t, (uint8_t*)self + (uint8_t)a1 * 52, 0x9FD0);
}

// @fn 0x004C1890 void(ecx,s0:b)
extern "C" void cAudioManager_SetEnvSoundOneShot_004C1890(cAudioManager* self, uint8_t a1)
{
    AT(uint8_t, self, 0xE8) = (uint8_t)1;
    AT(word_t, self, 0x100) = 1;
    AT(word_t, self, 0x118) = 1;
    AT(word_t, self, 0x104) = 0;
    AT(word_t, self, 0x108) = -1;
    AT(word_t, self, 0x144) = 0;
    AT(word_t, self, 0x130) = AT(word_t, (uint8_t*)self + (uint8_t)a1 * 52, 0x9FD0);
}

// @fn 0x004C20F0 void(ecx)
extern "C" void ScriptSound_t_AssignId_004C20F0(ScriptSound_t* self)
{
    uint8_t* v1 = AT(uint8_t*, g_006F916C, 0);
    AT(uint8_t*, g_006F916C, 0) = (v1 + 0x1);
    self->id = (int32_t)(word_t)((v1 + 0x1));
}

// @fn 0x004C2160 void(ecx)
extern "C" void ScriptSound_t_FreeHandle_004C2160(ScriptSound_t* self)
{
    AT(word_t, ((uint8_t*)self->handle), 0x0) = 0;
    uint8_t v2 = AT(uint8_t, g_NumFreeScriptHandles_006F9164, 0);
    AT(word_t, (g_ScriptHandleStack_006F9114 + ((uint8_t)v2 * 4)), 0x0) = ((word_t)self->handle);
    AT(uint8_t, g_NumFreeScriptHandles_006F9164, 0) = (uint8_t)(((uint8_t)v2 + 1));
    self->handle = nullptr;
}

// @fn 0x004C22D0 eax(ecx,s0)
extern "C" void* ScriptSound_t_CopyFrom_004C22D0(ScriptSound_t* self, uint8_t* a1)
{
    self->flags = (uint8_t)((uint8_t)(AT(uint8_t, a1, 0x0)));
    self->handle = (void*)(AT(word_t, a1, 0x4));
    String_t_AssignString_005FDD40(((uint8_t*)self + 0x8), (a1 + 0x8));
    self->bank = (int32_t)(AT(word_t, a1, 0x10));
    self->framesPlayed = (int32_t)(AT(word_t, a1, 0x14));
    self->id = (int32_t)(AT(word_t, a1, 0x18));
    AT(float, self, 0x1C) = AT(float, a1, 0x1C);
    AT(float, self, 0x20) = AT(float, a1, 0x20);
    AT(float, self, 0x24) = AT(float, a1, 0x24);
    AT(float, self, 0x28) = AT(float, a1, 0x28);
    self->entity = (void*)(AT(word_t, a1, 0x2C));
    self->estimatedVolume = AT(float, a1, 0x30);
    self->volume = (uint8_t)((uint8_t)(AT(uint8_t, a1, 0x34)));
    self->radius = (int16_t)((uint16_t)(AT(uint16_t, a1, 0x36)));
    self->counter = (uint8_t)((uint8_t)(AT(uint8_t, a1, 0x38)));
    return self;
}

// @fn 0x004C23E0 void(ecx)
extern "C" void cAudioManager_SetupScriptSoundSample_004C23E0(cAudioManager* self)
{
    float v2 = AT(float, g_0063BD4C, 0);
    AT(word_t, self, 0xDC) = ((word_t)self->scriptSoundEntity);
    AT(float, self, 0x10C) = v2;
    AT(word_t, self, 0xEC) = 0;
    AT(word_t, self, 0xF0) = 0;
    AT(word_t, self, 0x12C) = 1;
    AT(uint8_t, self, 0x134) = (uint8_t)0;
}

// @fn 0x004C2600 void(ecx,s0:b)
extern "C" void cAudioManager_SetScriptSoundOneShot_004C2600(cAudioManager* self, uint8_t a1)
{
    AT(word_t, self, 0x104) = 0;
    AT(word_t, self, 0x144) = 0;
    AT(word_t, self, 0x100) = 1;
    AT(word_t, self, 0x118) = 1;
    AT(word_t, self, 0x108) = -1;
    AT(word_t, self, 0x130) = AT(word_t, ((uint8_t*)self + ((((uint8_t)a1 << 4) - (uint8_t)a1) * 4)), 0x94A0);
}

// @fn 0x0042E0D1 eax(s0)
extern "C" word_t cAudioManager_IsValidLoopSlot_0042E0D1(word_t a1)
{
    return Sub_004F8C40(a1);
}

// @fn 0x004C29F0 void(ecx,s0)
extern "C" void cAudioManager_ClearLevelSound_004C29F0(cAudioManager* self, uint8_t* a1)
{
    HandleSignal_004BE4A0((((word_t)self + ((word_t)a1 * 4)) + 0xA46C), 1);
    AT(word_t, ((uint8_t*)self + ((word_t)a1 * 4)), 0xA6A0) = 0;
    AT(float, (uint8_t*)(((word_t)(a1 + 0xA65) << 4) + (word_t)self), 0x0) = 0.0f;
    AT(float, (uint8_t*)(((word_t)(a1 + 0xA65) << 4) + (word_t)self), 0x4) = 0.0f;
    AT(float, (uint8_t*)(((word_t)(a1 + 0xA65) << 4) + (word_t)self), 0x8) = 0.0f;
    AT(float, (uint8_t*)(((word_t)(a1 + 0xA65) << 4) + (word_t)self), 0xC) = 0.0f;
    AT(word_t, ((uint8_t*)self + ((word_t)a1 * 4)), 0xA494) = 0;
    AT(word_t, ((uint8_t*)self + ((word_t)a1 * 4)), 0xA49C) = 0;
    AT(word_t, ((uint8_t*)self + ((word_t)a1 * 4)), 0xA464) = 0;
    AT(word_t, ((uint8_t*)self + ((word_t)a1 * 4)), 0xA474) = 1;
}

// @fn 0x004C3F70 void(ecx)
extern "C" void CriAdxStream_ResetFrequencyScales_004C3F70(neo_CriAdxStream* self)
{
    self->frequencyScale = 1.0f;
    self->frameRateScale = 1.0f;
}

// @fn 0x004C4B90 al(ecx)
extern "C" uint8_t CriAixStream_IsPaused_004C4B90(neo_CriAixStream* self)
{
    return (uint8_t)self->isPaused;
}

// @fn 0x004C4D50 eax(s0,s1,s2,s3,s4)
extern "C" word_t CriAixStream_ChannelCallback_004C4D50(word_t a1, word_t a2, word_t a3, word_t a4, word_t a5)
{
    return 0;
}

// @fn 0x004C5140 eax()
extern "C" word_t AudioOutput_t_GetInstance_004C5140()
{
    return AT(word_t, g_AudioOutput_006FC1A0, 0);
}

// @fn 0x004C5150 eax(ecx)
extern "C" void* AudioOutput_t_Constructor_004C5150(AudioOutput_t* self)
{
    AT(word_t, self, 0x0) = 0;
    AT(word_t, self, 0x4) = 0;
    *(uint8_t*)&self->isInitialised = (uint8_t)0;
    return self;
}

// @fn 0x004C5170 eax(s0)
extern "C" word_t AudioOutput_t_AdjustVolume_004C5170(word_t a1)
{
    return a1;
}

// @fn 0x00403B0F void(ecx)
extern "C" void CriAudioStream_Destructor_00403B0F(neo_CriAudioStream* self)
{
    self->vtable = (void**)vt_neo_CriAudioStream_0065AA14;
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x4));
}

// @fn 0x004C53C0 void()
extern "C" void cDMAudio_Terminate_004C53C0()
{
    cAudioManager_Terminate_004BF270(g_AudioManager_006EE908);
}

// @fn 0x004C53D0 eax(s0,s1)
extern "C" word_t cDMAudio_CreateEntity_004C53D0(word_t a1, word_t a2)
{
    return cAudioManager_CreateEntity_004BF330(g_AudioManager_006EE908, a1, a2);
}

// @fn 0x004C53E0 void(s0)
extern "C" void cDMAudio_DestroyEntity_004C53E0(word_t a1)
{
    cAudioManager_DestroyEntity_004BF3F0(g_AudioManager_006EE908, a1);
}

// @fn 0x004C53F0 void(s0,s1)
extern "C" void cDMAudio_SetEntityStatus_004C53F0(word_t a1, word_t a2)
{
    cAudioManager_SetEntityStatus_004BDC10(g_AudioManager_006EE908, a1, a2);
}

// @fn 0x004C5400 eax(s0,s1,s2)
extern "C" word_t cDMAudio_PlayOneShot_004C5400(word_t a1, word_t a2, float a3)
{
    return cAudioManager_PlayOneShot_004BDC40(g_AudioManager_006EE908, a1, (uint16_t)a2, a3);
}

// @fn 0x004C5570 void(s0,s1,s2,s3,s4,s5,s6)
extern "C" void cDMAudio_ReportCollision_004C5570(word_t a1, word_t a2, word_t a3, word_t a4, word_t a5, float a6, float a7)
{
    cAudioManager_ReportCollision_004B5590(g_AudioManager_006EE908, a1, a2, a3, (uint8_t)a4, (uint8_t)a5, a6, a7);
}

// @fn 0x004C56F0 al()
extern "C" uint8_t cDMAudio_IsScriptedStreamPrepared_004C56F0()
{
    uint8_t* v1 = AT(uint8_t*, g_MusicManager_006FC1B8, 0x40);
    return ScriptedStream_t_IsPrepared_004CABA0(v1);
}

// @fn 0x004C5810 void(s0)
extern "C" void cDMAudio_RequestStopSpeech_004C5810(word_t a1)
{
    cAudioManager_SetSpeechStopRequested_004B8540(g_AudioManager_006EE908, a1);
}

// @fn 0x004C5890 void()
extern "C" void cDMAudio_StopAllMusic_004C5890()
{
    cMusicManager_StopAll_004C5C90(g_MusicManager_006FC1B8);
}

// @fn 0x004C58A0 void(s0)
extern "C" void cDMAudio_SetMusicMode_004C58A0(word_t a1)
{
    cMusicManager_SetMode_004C5CD0(g_MusicManager_006FC1B8, (uint8_t)a1);
}

// @fn 0x004C58B0 al()
extern "C" uint8_t cDMAudio_GetMusicMode_004C58B0()
{
    return cMusicManager_GetMode_004C5D10(g_MusicManager_006FC1B8);
}

// @fn 0x004C5930 eax(ecx)
extern "C" word_t cDMAudio_IsDirectorSpeechActive_004C5930(cDMAudio* self)
{
    return ((uint8_t)self->directorSpeechActive) != (uint8_t)0;
}

// @fn 0x004C6470 eax(ecx)
extern "C" word_t cMusicManager_GetCurrentAmbientTrack_004C6470(cMusicManager* self)
{
    return (word_t)self->currentAmbientTrack;
}

// @fn 0x004C6480 void(ecx,s0,s1,s2)
extern "C" void cMusicManager_SetAmbientTrackSettings_004C6480(cMusicManager* self, word_t a1, word_t a2, word_t a3)
{
    AT(word_t, ((uint8_t*)self + (a1 * 4)), 0x98) = a2;
    AT(word_t, ((uint8_t*)self + (a1 * 4)), 0xA4) = a3;
}

// @fn 0x004C6780 al(ecx)
extern "C" uint8_t cMusicManager_IsScriptedStreamReady_004C6780(cMusicManager* self)
{
    uint8_t* v1 = ((uint8_t*)self->scriptedStreamB);
    return ScriptedStream_t_IsReady_004CA880(v1);
}

// @fn 0x004C67C0 al(ecx)
extern "C" uint8_t cMusicManager_IsScriptedStreamFinished_004C67C0(cMusicManager* self)
{
    uint8_t* v1 = ((uint8_t*)self->scriptedStreamB);
    return ScriptedStream_t_IsFinished_004CAB60(v1);
}
