// Small straight-line functions of the sound code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/MusicSettings_t.h"
#include "mh2/classes/ScriptedStream_t.h"
#include "mh2/classes/VolumeFader_t.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/neo_CEntitySound.h"

extern "C" {
word_t cAudioManager_IsValidLoopSlot_0042E0D1(word_t);
void cAudioManager_ClearLevelSound_004C29F0(void*, word_t);
word_t HandleIsFinished_004BE4D0(word_t);
void ScriptedStream_t_Stop_004CAA70(void*);
void ScriptedStream_t_StopIfTagged_004CAF30(void*);
void ScriptedStream_t_Pause_004CABB0(void*);
void ScriptedStream_t_Resume_004CABC0(void*);
void AgeVoice_t_Play_004CDBF0(void*, word_t, word_t, float, float, float, uint8_t);
void AgeSnd_SetReverbSend_004CD840(word_t, float, float);
word_t CriAdxStream_GetPosition_004C4170(void*);
void String_t_AssignString_005FDD40(void*, word_t);
void VolumeFader_t_FadeTo_004CD390(void*, float, float, float, float);
void Mem_Free_00580EF0(word_t);
void String_t_Dtor_005FDB40(void*);
void CEntity_Destructor_004E79A0(void*);
void cAudioManager_Constructor_004C0700(void*);
void StaticDtorAudioManager_00635AF0();
void cMusicManager_Constructor_007D5DF0(void*);
void StaticDtorMusicManager_00635B20();
void cSampleManager_Constructor_004C8DB0(void*);
void StaticDtorSampleManager_00635B30();
extern uint8_t g_00638A9C[];
extern uint8_t vt_neo_CEntitySound_0066175C[];
extern uint8_t g_BankNames_00696F14[];
extern uint8_t g_ReverbLevel_00696F44[];
extern uint8_t g_006EE8F8[];
extern uint8_t g_AudioFolder_006EE900[];
extern uint8_t g_AudioManager_006EE908[];
extern uint8_t g_MusicManager_006FC1B8[];
extern uint8_t g_SampleManager_006FC2E0[];
extern uint8_t g_SpeechManager_006FCC90[];
extern uint8_t g_AgeSndStatus_006FDC38[];
extern uint8_t g_AgeSndNumVoices_006FFC60[];
extern uint8_t g_AgeSndVoices_006FFC64[];
extern uint8_t g_ListenerPosition_006FFC7C[];
extern uint8_t g_006FFC80[];
extern uint8_t g_006FFC84[];
extern uint8_t g_ListenerUp_006FFC88[];
extern uint8_t g_006FFC8C[];
extern uint8_t g_006FFC90[];
extern uint8_t g_ListenerForward_006FFC94[];
extern uint8_t g_006FFC98[];
extern uint8_t g_006FFC9C[];
extern uint8_t g_ListenerVelocity_00700FA0[];
extern uint8_t g_00700FA4[];
extern uint8_t g_00700FA8[];
extern uint8_t g_ListenerSet_00700FAD[];
extern uint8_t g_EntitySoundCounter_00759300[];
}
// @abi 0x0042E0D1 eax(s0)
// @abi 0x004C29F0 void(ecx,s0)
// @abi 0x004BE4D0 eax(s0)
// @abi 0x004CAA70 void(ecx)
// @abi 0x004CAF30 void(ecx)
// @abi 0x004CABB0 void(ecx)
// @abi 0x004CABC0 void(ecx)
// @abi 0x004CDBF0 void(ecx,s0,s1,s2,s3,s4,s5:b)
// @abi 0x004CD840 void(s0,s1,s2)
// @abi 0x004C4170 eax(ecx)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x004CD390 void(ecx,s0,s1,s2,s3)
// @abi 0x00580EF0 void(s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x004E79A0 eax(ecx)
// @abi 0x004C0700 eax(ecx)
// @abi 0x00635AF0 void()
// @abi 0x007D5DF0 eax(ecx)
// @abi 0x00635B20 void()
// @abi 0x004C8DB0 eax(ecx)
// @abi 0x00635B30 eax()

// @fn 0x004C5620 eax(s0)
extern "C" word_t cDMAudio_IsValidLoopSlot_004C5620(word_t a1)
{
    return cAudioManager_IsValidLoopSlot_0042E0D1(a1);
}

// @fn 0x004C5680 void(s0)
extern "C" void cDMAudio_ClearLevelSound_004C5680(word_t a1)
{
    cAudioManager_ClearLevelSound_004C29F0(g_AudioManager_006EE908, a1);
}

// @fn 0x004C5690 eax(s0)
extern "C" word_t cDMAudio_IsLevelSoundFinished_004C5690(word_t a1)
{
    word_t v1 = AT(word_t, (g_AudioManager_006EE908 + (a1 * 4)), 0xA46C);
    return HandleIsFinished_004BE4D0(v1);
}

// @fn 0x004C5D10 al(ecx)
extern "C" uint8_t cMusicManager_GetMode_004C5D10(cMusicManager* self)
{
    return self->mode;
}

// @fn 0x004C67D0 void(ecx)
extern "C" void cMusicManager_StopScriptedStream_004C67D0(cMusicManager* self)
{
    ScriptedStream_t_Stop_004CAA70(((uint8_t*)self->scriptedStreamB));
}

// @fn 0x004C6820 void(ecx)
extern "C" void cMusicManager_StopTaggedStreams_004C6820(cMusicManager* self)
{
    ScriptedStream_t_StopIfTagged_004CAF30(((uint8_t*)self->scriptedStreamA));
    ScriptedStream_t_StopIfTagged_004CAF30(((uint8_t*)self->scriptedStreamB));
}

// @fn 0x004C6840 void(ecx)
extern "C" void cMusicManager_PauseScriptedStreams_004C6840(cMusicManager* self)
{
    ScriptedStream_t_Pause_004CABB0(((uint8_t*)self->scriptedStreamA));
    ScriptedStream_t_Pause_004CABB0(((uint8_t*)self->scriptedStreamB));
}

// @fn 0x004C6860 void(ecx)
extern "C" void cMusicManager_ResumeScriptedStreams_004C6860(cMusicManager* self)
{
    ScriptedStream_t_Resume_004CABC0(((uint8_t*)self->scriptedStreamA));
    ScriptedStream_t_Resume_004CABC0(((uint8_t*)self->scriptedStreamB));
}

// @fn 0x004C6990 void(ecx)
extern "C" void cMusicManager_SetSwingCooldown_004C6990(cMusicManager* self)
{
    self->swingCooldown = 0x12C;
}

// @fn 0x004C6B30 al(ecx)
extern "C" uint8_t cMusicManager_IsSpeechOccludedWhenFacingAway_004C6B30(cMusicManager* self)
{
    return (uint8_t)self->speechOccludedWhenFacingAway;
}

// @fn 0x004C6B40 eax(ecx)
extern "C" word_t cMusicManager_GetSpeechVolume_004C6B40(cMusicManager* self)
{
    return (word_t)self->speechVolume;
}

// @fn 0x004C6B50 al(ecx)
extern "C" uint8_t cMusicManager_IsInGame_004C6B50(cMusicManager* self)
{
    return ((word_t)self->inGame) != 0;
}

// @fn 0x004C6B60 eax(ecx)
extern "C" word_t cMusicManager_GetLevelContainer_004C6B60(cMusicManager* self)
{
    return (word_t)self->levelStreamFile;
}

// @fn 0x004C6B70 al(ecx)
extern "C" uint8_t cMusicManager_HasLevelContainer_004C6B70(cMusicManager* self)
{
    return (uint8_t)self->hasLevelStreamFile;
}

// @fn 0x004C6B80 void(ecx)
extern "C" void cMusicManager_ClearExecutionPending_004C6B80(cMusicManager* self)
{
    self->executionPending = 0;
}

// @fn 0x004C6B90 void(ecx,s0)
extern "C" void cMusicManager_SetExecutionVolume_004C6B90(cMusicManager* self, word_t a1)
{
    self->executionVolume = a1;
}

// @fn 0x004C6CE0 void(ecx,eax)
extern "C" void MusicSettings_t_Constructor_004C6CE0(MusicSettings_t* self, word_t a1)
{
    float v1 = AT(float, g_00638A9C, 0);
    AT(float, self, 0x10) = v1;
    AT(word_t, self, 0x0) = -1;
    AT(float, self, 0x20) = v1;
    AT(word_t, self, 0x4) = -1;
    AT(float, self, 0x14) = v1;
    AT(word_t, self, 0x8) = -1;
    AT(float, self, 0x24) = v1;
    AT(word_t, self, 0xC) = -1;
    AT(float, self, 0x18) = v1;
    AT(float, self, 0x28) = v1;
    AT(float, self, 0x1C) = v1;
    AT(float, self, 0x2C) = v1;
    self->deathVolume = -1;
    self->deathFadeTime = v1;
    self->levelEndVolume = -1;
}

// @fn 0x004C6D20 eax(ecx)
extern "C" word_t cMusicManager_GetSecondScriptedStream_004C6D20(cMusicManager* self)
{
    return (word_t)self->scriptedStreamB;
}

// @fn 0x004C8A20 al(ecx,s0,s1,s2:b)
extern "C" uint8_t cSampleManager_InitialiseChannel_004C8A20(cSampleManager* self, word_t a1, word_t a2, uint8_t a3)
{
    AT(word_t, ((uint8_t*)self + (a1 * 4)), 0x528) = (((uint8_t)a3 << 16) | a2);
    return 1;
}

// @fn 0x004C8AA0 void(ecx,s0)
extern "C" void cSampleManager_StartChannel_004C8AA0(cSampleManager* self, uint8_t* a1)
{
    word_t v6 = AT(word_t, ((uint8_t*)self + ((word_t)a1 * 4)), 0x528);
    AgeVoice_t_Play_004CDBF0(AT(uint8_t*, ((uint8_t*)self + ((word_t)a1 * 4)), 0x628), (word_t)((int32_t)v6 >> 16), (v6 & 0xFFFF), (float)((float)(int32_t)(((AT(uint8_t, (a1 + (word_t)self), 0x728) * self->effectsFadeVolume) * self->effectsMasterVolume)) / 2048383.0f), (float)((float)(int32_t)(AT(word_t, ((uint8_t*)self + ((word_t)a1 * 4)), 0x768)) / 90.0f), AT(float, ((uint8_t*)self + ((word_t)a1 * 4)), 0x868), (uint8_t)1);
}

// @fn 0x004C8D70 void(s0,s1,s2)
extern "C" void cSampleManager_SetChannelLoopPoints_004C8D70(word_t a1, word_t a2, word_t a3) {}

// @fn 0x004C95D0 al(eax,s0)
extern "C" uint8_t cSampleManager_ReturnMinusOneByte_004C95D0(word_t a1, word_t a2)
{
    return (uint8_t)a1 | 255;
}

// @fn 0x004C95E0 eax(s0,s1)
extern "C" word_t cSampleManager_ReturnZero_004C95E0(word_t a1, word_t a2)
{
    return 0;
}

// @fn 0x004C95F0 void()
extern "C" void cSampleManager_ApplyReverbLevel_004C95F0()
{
    word_t v1 = AT(word_t, g_ReverbLevel_00696F44, 0);
    AgeSnd_SetReverbSend_004CD840(0, (float)(((float)(int32_t)v1 / 127.0f) * 0.5f), (float)(((float)(int32_t)v1 / 127.0f) * 0.5f));
    AgeSnd_SetReverbSend_004CD840(1, (float)(((float)(int32_t)v1 / 127.0f) * 0.5f), (float)(((float)(int32_t)v1 / 127.0f) * 0.5f));
}

// @fn 0x004C9DE0 eax(s0)
extern "C" word_t GetBankName_004C9DE0(word_t a1)
{
    return AT(word_t, (g_BankNames_00696F14 + (a1 * 4)), 0x0);
}

// @fn 0x004CABA0 al(ecx)
extern "C" uint8_t ScriptedStream_t_IsPrepared_004CABA0(ScriptedStream_t* self)
{
    return (uint8_t)self->isPrepared;
}

// @fn 0x004CABE0 eax(ecx)
extern "C" word_t ScriptedStream_t_GetPosition_004CABE0(ScriptedStream_t* self)
{
    uint8_t* v1 = ((uint8_t*)self->stream);
    return CriAdxStream_GetPosition_004C4170(v1);
}

// @fn 0x004CB2A0 eax()
extern "C" word_t cSpeechManager_GetInstance_004CB2A0()
{
    return AT(word_t, g_SpeechManager_006FCC90, 0);
}

// @fn 0x004CB3A0 void(ecx,s0)
extern "C" void cSpeechManager_ReleaseChannel_004CB3A0(cSpeechManager* self, uint8_t* a1)
{
    AT(uint8_t, (a1 + (word_t)self), 0x14) = 0;
}

// @fn 0x004CB510 eax(ecx,s0,s1)
extern "C" word_t cSpeechManager_GetLastLinePlayed_004CB510(cSpeechManager* self, word_t a1, word_t a2)
{
    return (int32_t)(int8_t)(AT(uint8_t, ((uint8_t*)((a1 * 59) + a2) + (word_t)self), 0x2DDC));
}

// @fn 0x004CB530 eax(ecx,s0)
extern "C" word_t cSpeechManager_GetCharacterBaseIndex_004CB530(cSpeechManager* self, word_t a1)
{
    return AT(word_t, ((uint8_t*)(a1 * 252) + (word_t)self), 0x24);
}

// @fn 0x004CB640 void(ecx,s0)
extern "C" void cSpeechManager_SetDirectorName_004CB640(cSpeechManager* self, word_t a1)
{
    String_t_AssignString_005FDD40(((uint8_t*)self + 0x340C), a1);
}

// @fn 0x004CB650 eax(ecx)
extern "C" void* cSpeechManager_GetDirectorName_004CB650(cSpeechManager* self)
{
    return (uint8_t*)self + 0x340C;
}

// @fn 0x004CB660 void(ecx,s0)
extern "C" void cSpeechManager_SetField3414_004CB660(cSpeechManager* self, word_t a1)
{
    self->field3414 = a1;
}

// @fn 0x004CB670 eax(ecx)
extern "C" word_t cSpeechManager_GetField3414_004CB670(cSpeechManager* self)
{
    return (word_t)self->field3414;
}

// @fn 0x004CB680 void(ecx,s0)
extern "C" void cSpeechManager_SetField3418_004CB680(cSpeechManager* self, word_t a1)
{
    self->field3418 = a1;
}

// @fn 0x004CB690 eax(ecx)
extern "C" word_t cSpeechManager_GetField3418_004CB690(cSpeechManager* self)
{
    return (word_t)self->field3418;
}

// @fn 0x004CB6A0 void(ecx,s0)
extern "C" void cSpeechManager_SetField341C_004CB6A0(cSpeechManager* self, word_t a1)
{
    self->field341C = a1;
}

// @fn 0x004CB6B0 eax(ecx)
extern "C" word_t cSpeechManager_GetField341C_004CB6B0(cSpeechManager* self)
{
    return (word_t)self->field341C;
}

// @fn 0x004CB6C0 void(ecx,s0,s1)
extern "C" void cSpeechManager_SetScriptedSpeaker_004CB6C0(cSpeechManager* self, word_t a1, word_t a2)
{
    self->scriptedSpeaker = (void*)(a1);
    self->scriptedSpeakerStream = (void*)(a2);
}

// @fn 0x004CB6E0 void(ecx)
extern "C" void cSpeechManager_ClearScriptedSpeaker_004CB6E0(cSpeechManager* self)
{
    self->scriptedSpeaker = nullptr;
    self->scriptedSpeakerStream = nullptr;
}

// @fn 0x004CD4F0 eax(ecx,s0,s1,s2,s3)
extern "C" void* VolumeFader_t_Constructor_004CD4F0(VolumeFader_t* self, float a1, float a2, float a3, float a4)
{
    VolumeFader_t_FadeTo_004CD390(self, a1, a2, a3, a4);
    return self;
}

// @fn 0x004CD9A0 eax(s0)
extern "C" word_t AgeSnd_GetBankState_004CD9A0(word_t a1)
{
    return (int32_t)(int8_t)(AT(uint8_t, (AT(uint8_t*, g_AgeSndStatus_006FDC38, 0) + a1), 0x4));
}

// @fn 0x004CDB60 eax(s0)
extern "C" word_t AgeSnd_GetVoice_004CDB60(word_t a1)
{
    return AT(word_t, g_AgeSndVoices_006FFC64, 0) + (a1 * 8);
}

// @fn 0x004CDB70 eax()
extern "C" word_t AgeSnd_GetVoiceCount_004CDB70()
{
    return AT(word_t, g_AgeSndNumVoices_006FFC60, 0);
}

// @fn 0x004CDBE0 void()
extern "C" void AgeSnd_FreeVoices_004CDBE0()
{
    Mem_Free_00580EF0(AT(word_t, g_AgeSndVoices_006FFC64, 0));
}

// @fn 0x004CDEF0 void(s0,s1)
extern "C" void Sub_004CDEF0(word_t a1, uint8_t* a2)
{
    AT(uint8_t, a2, 0x0) = (uint8_t)0;
    AT(uint8_t, a2, 0x2) = (uint8_t)0;
    AT(uint8_t, a2, 0x1) = (uint8_t)0;
    AT(uint8_t, a2, 0x3) = 1;
}

// @fn 0x004CDF30 void(s0,s1:b)
extern "C" void SetListener_004CDF30(uint8_t* a1, uint8_t a2)
{
    AT(uint8_t, g_ListenerSet_00700FAD, 0) = (uint8_t)((uint8_t)a2);
    AT(float, g_ListenerPosition_006FFC7C, 0) = AT(float, a1, 0x30);
    AT(float, g_006FFC80, 0) = AT(float, a1, 0x34);
    AT(float, g_006FFC84, 0) = AT(float, a1, 0x38);
    AT(float, g_ListenerVelocity_00700FA0, 0) = 0.0f;
    AT(float, g_00700FA4, 0) = 0.0f;
    AT(float, g_00700FA8, 0) = 0.0f;
    AT(float, g_ListenerForward_006FFC94, 0) = AT(float, a1, 0x20);
    AT(float, g_006FFC98, 0) = AT(float, a1, 0x24);
    AT(float, g_006FFC9C, 0) = AT(float, a1, 0x28);
    AT(float, g_ListenerUp_006FFC88, 0) = AT(float, a1, 0x10);
    AT(float, g_006FFC8C, 0) = AT(float, a1, 0x14);
    AT(float, g_006FFC90, 0) = AT(float, a1, 0x18);
}

// @fn 0x00535B20 void(ecx)
extern "C" void CEntitySound_Destructor_00535B20(neo_CEntitySound* self)
{
    self->vtable = (void**)vt_neo_CEntitySound_0066175C;
    AT(word_t, g_EntitySoundCounter_00759300, 0) = (AT(word_t, g_EntitySoundCounter_00759300, 0) - 1);
    String_t_Dtor_005FDB40(((uint8_t*)self + 0x1E8));
    CEntity_Destructor_004E79A0(self);
}

// @fn 0x00535E60 st0(ecx)
extern "C" float CEntitySound_GetOcclusionIgnorance_00535E60(neo_CEntitySound* self)
{
    return self->occlusionIgnorance;
}

// @fn 0x00535E70 st0(ecx)
extern "C" float CEntitySound_GetFade_00535E70(neo_CEntitySound* self)
{
    return self->fade;
}

// @fn 0x00535E80 void(ecx,s0)
extern "C" void CEntitySound_SetFade_00535E80(neo_CEntitySound* self, float a1)
{
    self->fade = a1;
    self->fadeTarget = a1;
}

// @fn 0x00536260 eax(ecx)
extern "C" word_t CEntitySound_GetStreamId_00536260(neo_CEntitySound* self)
{
    return (word_t)self->streamId;
}

// @fn 0x00536270 al(ecx)
extern "C" uint8_t CEntitySound_IsStreamed_00536270(neo_CEntitySound* self)
{
    return (uint8_t)self->isStreamed;
}

// @fn 0x00632E50 eax()
extern "C" word_t StaticInit_6EE908_00632E50()
{
    cAudioManager_Constructor_004C0700(g_AudioManager_006EE908);
    word_t v2 = (word_t)atexit(StaticDtorAudioManager_00635AF0);
    return v2;
}

// @fn 0x00632EC0 eax()
extern "C" word_t StaticInit_6FC1B8_00632EC0()
{
    cMusicManager_Constructor_007D5DF0(g_MusicManager_006FC1B8);
    word_t v2 = (word_t)atexit(StaticDtorMusicManager_00635B20);
    return v2;
}

// @fn 0x00632EE0 eax()
extern "C" word_t StaticInit_6FC2E0_00632EE0()
{
    cSampleManager_Constructor_004C8DB0(g_SampleManager_006FC2E0);
    word_t v2 = (word_t)atexit(StaticDtorSampleManager_00635B30);
    return v2;
}

// @fn 0x00635AB0 void()
extern "C" void Sub_00635AB0() {}

// @fn 0x00635AD0 void()
extern "C" void StaticDtorAudioDir_00635AD0()
{
    String_t_Dtor_005FDB40(g_006EE8F8);
}

// @fn 0x00635AE0 void()
extern "C" void StaticDtorAudioPcDir_00635AE0()
{
    String_t_Dtor_005FDB40(g_AudioFolder_006EE900);
}
