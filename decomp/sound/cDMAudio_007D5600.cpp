// cDMAudio, the game's facade over the audio, sample and music managers, and the parts of
// cMusicManager that stop and fade music. Most facade functions ignore their object and go
// straight to the global managers.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AnimSoundQueue_t.h"
#include "mh2/classes/AnimSound_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/EnvSoundQueue_t.h"
#include "mh2/classes/EnvSound_t.h"
#include "mh2/classes/MusicSettings_t.h"
#include "mh2/classes/ScriptSoundQueue_t.h"
#include "mh2/classes/ScriptSound_t.h"
#include "mh2/classes/ScriptedStream_t.h"
#include "mh2/classes/VolumeFader_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"

// Byte offsets in the vtable shared by the CRI streams.
enum {
    kStreamStop = 0x08,
    kStreamIsPlaying = 0x20,
    kStreamIsFinished = 0x28,
};

enum {
    kMaxVolume = 0x7F,
    kFocusLostVolume = 2,
    kDirectorSpeechChannel = 3,
    kNumSampleChannels = 64,
    kMaxLevelSample = 0x35E1,

    kMaxScriptSounds = 10,
    kMaxAnimSounds = 30,
    kMaxEnvSounds = 20,
    kSoundFollowsEntity = 1,  // flags of the queued sounds
    kSoundOneShot = 2,

    kNumThunderHandles = 5,
    kNumExplosions = 2,
    kNumExecutionStreams = 2,
    kNumMoods = 4,

    kMusicModeFrontend = 0,
};

extern "C" {
// @abi 0x004BF1D0 void(ecx)
void cAudioManager_Initialise_004BF1D0(cAudioManager* self);
// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x004CB380 eax(ecx,s0)
int32_t cSpeechManager_ReserveSpecificChannel_004CB380(cSpeechManager* self, int32_t channel);
// @abi 0x004BDDE0 void(s0:b)
void cSampleManager_SetMusicFadeVolume_004BDDE0(uint8_t volume);
// @abi 0x004BDDF0 al()
uint8_t GetEffectsFadeVolume_004BDDF0();
// @abi 0x004BDE00 al()
uint8_t GetMusicFadeVolume_004BDE00();
// @abi 0x004B7A70 void(ecx)
void cAudioManager_ClearWhiteNoise_004B7A70(cAudioManager* self);
// @abi 0x004BDC40 eax(ecx,s0,s1:w,s2)
word_t cAudioManager_PlayOneShot_004BDC40(cAudioManager* self, int32_t entity, uint16_t sound, float volume);
// @abi 0x004C2D40 void(ecx)
void ScriptSound_t_Reset_004C2D40(ScriptSound_t* self);
// @abi 0x004C2F20 eax(ecx,s0,s1,s2,s3,s4)
int32_t cAudioManager_SetupScriptSound_004C2F20(cAudioManager* self, const float* position, int32_t bank, const char* sample,
                                                int32_t volume, int32_t radius);
// @abi 0x004C95E0 eax(s0,s1)
word_t cSampleManager_ReturnZero_004C95E0(word_t slot, word_t sample);
// @abi 0x0042E0D1 eax(s0)
word_t cAudioManager_IsValidLoopSlot_0042E0D1(word_t slot);
// @abi 0x007D4BE0 eax(ecx,s0,s1,s2,s3,s4,s5)
int32_t cAudioManager_PlayLevelSound_007D4BE0(cAudioManager* self, const float* position, int32_t slot, int32_t volume,
                                              int32_t radius, int32_t unused, int32_t occluded);
// @abi 0x007D4D10 eax(ecx,s0,s1,s2,s3)
int32_t cAudioManager_LoopLevelSound_007D4D10(cAudioManager* self, const float* position, int32_t slot, int32_t volume,
                                              int32_t radius);
// @abi 0x007D6980 void(ecx,s0,s1)
void ScriptedStream_t_Prepare_007D6980(ScriptedStream_t* self, const char* name, int32_t a2);
// @abi 0x004CA880 al(ecx)
bool ScriptedStream_t_IsReady_004CA880(ScriptedStream_t* self);
// @abi 0x004CA890 al(ecx,s0,s1,s2,s3)
bool ScriptedStream_t_Play_004CA890(ScriptedStream_t* self, int32_t volume, CEntity* entity, const float* position,
                                    int32_t radius);
// @abi 0x004CAA70 void(ecx)
void ScriptedStream_t_Stop_004CAA70(ScriptedStream_t* self);
// @abi 0x004CAB60 al(ecx)
bool ScriptedStream_t_IsFinished_004CAB60(ScriptedStream_t* self);
// @abi 0x004B3050 eax(ecx)
word_t AnimSound_t_Reset_004B3050(AnimSound_t* self);
// @abi 0x004B3220 eax(ecx,s0,s1,s2,s3,s4,s5)
int32_t cAudioManager_SetupAnimSoundWithSource_004B3220(cAudioManager* self, const float* position, int32_t bank,
                                                        const char* sample, int32_t volume, int32_t radius, int32_t userData);
// @abi 0x004B33D0 eax(ecx,s0,s1,s2,s3,s4)
int32_t cAudioManager_SetupAnimSound_004B33D0(cAudioManager* self, const float* position, int32_t bank, const char* sample,
                                              int32_t volume, int32_t radius);
// @abi 0x004C1A30 void(ecx)
void EnvSound_t_Reset_004C1A30(EnvSound_t* self);
// @abi 0x004C1BE0 eax(ecx,s0,s1,s2,s3,s4)
int32_t cAudioManager_SetupEnvSound_004C1BE0(cAudioManager* self, const float* position, int32_t bank, const char* sample,
                                             int32_t volume, int32_t radius);
// @abi 0x004BE4A0 void(s0,s1)
void HandleSignal_004BE4A0(int32_t* handle, int32_t signal);
// Shared getter of the word at +4; for cDMAudio that is isMuted.
// @abi 0x0056A9C0 eax(ecx)
word_t aGEN_Array_IsAllocated_0056A9C0(cDMAudio* self);
// @abi 0x004C72C0 void(ecx,s0,s1,s2,s3)
void cMusicManager_PlayMusicFile_004C72C0(cMusicManager* self, int32_t kind, const char* name, int32_t loop, int32_t unused);
// @abi 0x004CD390 void(ecx,s0,s1,s2,s3)
void VolumeFader_t_FadeTo_004CD390(VolumeFader_t* self, float from, float to, float duration, float power);
// @abi 0x007D5ED0 void(ecx,s0)
void cSampleManager_StopChannel_007D5ED0(cSampleManager* self, int32_t channel);
// @abi 0x004BE320 void(ecx)
void cAudioManager_ClearRequestedQueue_004BE320(cAudioManager* self);
// @abi 0x004C0500 void(ecx)
void cAudioManager_ClearActiveSamples_004C0500(cAudioManager* self);
// @abi 0x004C29F0 void(ecx,s0)
void cAudioManager_ClearLevelSound_004C29F0(cAudioManager* self, int32_t slot);
// @abi 0x004CDAE0 void()
void AgeSnd_Update_004CDAE0();
// @abi 0x004C6B40 eax(ecx)
word_t cMusicManager_GetSpeechVolume_004C6B40(cMusicManager* self);
// @abi 0x004C5140 eax()
word_t AudioOutput_t_GetInstance_004C5140();
// @abi 0x004C5170 eax(s0)
word_t AudioOutput_t_AdjustVolume_004C5170(word_t volume);
// @abi 0x004C3F30 void(ecx,s0)
void CriAdxStream_SetVolume_004C3F30(void* self, int32_t volume);
// @abi 0x004C12F0 void(ecx)
void cAudioManager_Service_004C12F0(cAudioManager* self);
// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();

void cDMAudio_SetEffectsFadeVolume_004C5460(uint8_t volume);
void cDMAudio_SetMusicFadeVolume_004C5480(uint8_t volume);
void cMusicManager_StopLayeredMusic_004C59B0(cMusicManager* self);
void cMusicManager_StopExecutionAudio_004C5BF0(cMusicManager* self, int32_t index);
void cMusicManager_StopScriptedStreams_004C5C40(cMusicManager* self);
void cMusicManager_StopAll_004C5C90(cMusicManager* self);

extern cDMAudio g_DMAudio_00696ED8;
extern cAudioManager g_AudioManager_006EE908;
extern cMusicManager g_MusicManager_006FC1B8;
extern cSampleManager g_SampleManager_006FC2E0;
}

static ScriptSoundQueue_t* ScriptSounds(cAudioManager* audio)
{
    return (ScriptSoundQueue_t*)audio->scriptSounds;
}

static AnimSoundQueue_t* AnimSounds(cAudioManager* audio)
{
    return (AnimSoundQueue_t*)audio->animSounds;
}

static EnvSoundQueue_t* EnvSounds(cAudioManager* audio)
{
    return (EnvSoundQueue_t*)audio->envSounds;
}

static ScriptedStream_t* ScriptedStreamA()
{
    return (ScriptedStream_t*)g_MusicManager_006FC1B8.scriptedStreamA;
}

static VolumeFader_t* MoodFader(cMusicManager* music, int32_t mood)
{
    return (VolumeFader_t*)music->moodFaders[mood];
}

static MusicSettings_t* Settings(cMusicManager* music)
{
    return (MusicSettings_t*)music->settings;
}

// The entity's position, inside the frame its clump starts with.
static const float* EntityPosition(const CEntity* entity)
{
    return (const float*)(*(word_t*)entity->clump + 0x70);
}

static bool CanQueueScriptSound(cAudioManager* audio)
{
    return audio->isInitialised != 0 && audio->scriptSoundEntity >= 0 && ScriptSounds(audio)->numPlaying < kMaxScriptSounds;
}

static bool CanQueueAnimSound(cAudioManager* audio)
{
    return audio->isInitialised != 0 && audio->animSoundEntity >= 0 && audio->isPaused == 0 &&
           AnimSounds(audio)->numPlaying < kMaxAnimSounds;
}

static bool CanQueueEnvSound(cAudioManager* audio)
{
    return audio->isInitialised != 0 && audio->envSoundEntity >= 0 && audio->isPaused == 0 &&
           EnvSounds(audio)->numPlaying < kMaxEnvSounds;
}

// Starts the audio manager and keeps one speech channel for the director.
// @fn 0x007D5600 void(ecx)
extern "C" void cDMAudio_Initialise_007D5600(cDMAudio* self)
{
    self->isMuted = 0;
    AT(uint8_t, self, 0x18) = 0;  // cAudioManager_Service pauses all sound while this is set
    self->muteFully = 0;
    cAudioManager_Initialise_004BF1D0(&g_AudioManager_006EE908);
    self->speechChannel =
        cSpeechManager_ReserveSpecificChannel_004CB380(cSpeechManager_GetInstance_004CB2A0(), kDirectorSpeechChannel);
}

// @fn 0x004C5420 void(s0:b)
extern "C" void cDMAudio_SetEffectsMasterVolume_004C5420(uint8_t volume)
{
    if (volume > kMaxVolume) {
        volume = kMaxVolume;
    }
    g_SampleManager_006FC2E0.effectsMasterVolume = volume;
}

// @fn 0x004C5440 void(s0:b)
extern "C" void cDMAudio_SetMusicMasterVolume_004C5440(uint8_t volume)
{
    if (volume > kMaxVolume) {
        volume = kMaxVolume;
    }
    g_SampleManager_006FC2E0.musicMasterVolume = volume;
}

// @fn 0x004C5460 void(s0:b)
extern "C" void cDMAudio_SetEffectsFadeVolume_004C5460(uint8_t volume)
{
    if (volume > kMaxVolume) {
        volume = kMaxVolume;
    }
    g_SampleManager_006FC2E0.effectsFadeVolume = volume;
}

// @fn 0x004C5480 void(s0:b)
extern "C" void cDMAudio_SetMusicFadeVolume_004C5480(uint8_t volume)
{
    if (volume > kMaxVolume) {
        volume = kMaxVolume;
    }
    cSampleManager_SetMusicFadeVolume_004BDDE0(volume);
}

// Turns the sound down (or off, with `fully`) while the game has no focus, and restores the
// fade volumes afterwards. `fully` only counts on the call that starts the mute.
// @fn 0x007D5660 void(ecx,s0,s1)
extern "C" void cDMAudio_SetFocusMute_007D5660(cDMAudio* self, int32_t mute, int32_t fully)
{
    if (mute != 0) {
        if (self->isMuted == 0) {
            self->savedEffectsFade = GetEffectsFadeVolume_004BDDF0();
            self->savedMusicFade = GetMusicFadeVolume_004BDE00();
            if (fully != 0) {
                self->muteFully = 1;
            }
            self->isMuted = 1;
        }
        uint8_t volume = self->muteFully != 0 ? 0 : kFocusLostVolume;
        cDMAudio_SetEffectsFadeVolume_004C5460(volume);
        cDMAudio_SetMusicFadeVolume_004C5480(volume);
        cAudioManager_ClearWhiteNoise_004B7A70(&g_AudioManager_006EE908);
    } else if (self->isMuted != 0) {
        cDMAudio_SetEffectsFadeVolume_004C5460(self->savedEffectsFade);
        cDMAudio_SetMusicFadeVolume_004C5480(self->savedMusicFade);
        self->isMuted = 0;
        self->muteFully = 0;
    }
}

// @fn 0x004C5540 void(s0,s1)
extern "C" void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume)
{
    int32_t entity = g_AudioManager_006EE908.frontEndEntity;
    if (entity >= 0) {
        cAudioManager_PlayOneShot_004BDC40(&g_AudioManager_006EE908, entity, (uint16_t)sound, volume);
    }
}

// Remembers where an explosion happened; the audio manager plays the last two.
// @fn 0x004C55B0 void(s0)
extern "C" void cDMAudio_AddExplosion_004C55B0(const float* position)
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    float* slot = &audio->explosionPositions[audio->explosionIndex * 4];
    slot[0] = position[0];
    slot[1] = position[1];
    slot[2] = position[2];
    slot[3] = position[3];
    audio->explosionIndex = (uint8_t)((audio->explosionIndex + 1) % kNumExplosions);
}

// Returns the sound's id for cDMAudio_IsScriptSoundFinished, 0 when it cannot play.
// @fn 0x004C55C0 eax(s0,s1,s2,s3,s4)
extern "C" int32_t cDMAudio_PlayScriptOneShotFromEntity_004C55C0(CEntity* entity, int32_t bank, const char* sample,
                                                                 int32_t volume, int32_t radius)
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    if (!CanQueueScriptSound(audio) || entity == nullptr) {
        return 0;
    }
    const float* position = EntityPosition(entity);
    if (position == nullptr) {
        return 0;
    }
    ScriptSound_t* sound = (ScriptSound_t*)ScriptSounds(audio)->pending;
    ScriptSound_t_Reset_004C2D40(sound);
    sound->flags |= kSoundOneShot;
    sound->entity = entity;
    sound->flags |= kSoundFollowsEntity;
    return cAudioManager_SetupScriptSound_004C2F20(audio, position, bank, sample, volume, radius);
}

// @fn 0x004C55D0 eax(s0,s1,s2,s3,s4)
extern "C" int32_t cDMAudio_PlayScriptOneShotAtPosition_004C55D0(const float* position, int32_t bank, const char* sample,
                                                                 int32_t volume, int32_t radius)
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    if (!CanQueueScriptSound(audio) || position == nullptr) {
        return 0;
    }
    ScriptSound_t* sound = (ScriptSound_t*)ScriptSounds(audio)->pending;
    ScriptSound_t_Reset_004C2D40(sound);
    sound->flags |= kSoundOneShot;
    return cAudioManager_SetupScriptSound_004C2F20(audio, position, bank, sample, volume, radius);
}

// @fn 0x004C55E0 eax(s0,s1,s2,s3,s4)
extern "C" int32_t cDMAudio_PlayScriptLoopFromEntity_004C55E0(CEntity* entity, int32_t bank, const char* sample,
                                                              int32_t volume, int32_t radius)
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    if (!CanQueueScriptSound(audio) || entity == nullptr) {
        return 0;
    }
    const float* position = EntityPosition(entity);
    if (position == nullptr) {
        return 0;
    }
    ScriptSound_t* sound = (ScriptSound_t*)ScriptSounds(audio)->pending;
    ScriptSound_t_Reset_004C2D40(sound);
    sound->entity = entity;
    sound->flags |= kSoundFollowsEntity;
    return cAudioManager_SetupScriptSound_004C2F20(audio, position, bank, sample, volume, radius);
}

// Whether no queued script sound has this id any more.
// @fn 0x004C5600 eax(s0)
extern "C" int32_t cDMAudio_IsScriptSoundFinished_004C5600(int32_t id)
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    if (audio->isInitialised == 0 || audio->scriptSoundEntity < 0 || id == 0) {
        return 1;
    }
    ScriptSoundQueue_t* queue = ScriptSounds(audio);
    const ScriptSound_t* sounds = (const ScriptSound_t*)queue->entries;
    uint8_t count = (uint8_t)(queue->numNew + queue->numPlaying);
    for (uint8_t i = 0; i < count; i++) {
        if (sounds[i].id == id) {
            return 0;
        }
    }
    return 1;
}

// Chooses the sample of a level sound slot. On PC the sample manager's check always answers
// 0, so the sample is never stored.
// @fn 0x004C5610 eax(s0,s1)
extern "C" word_t cDMAudio_SetLevelSoundSample_004C5610(int32_t slot, uint32_t sample)
{
    if (sample > kMaxLevelSample) {
        return 0;
    }
    word_t loaded = cSampleManager_ReturnZero_004C95E0(slot, sample);
    if (loaded != 0) {
        g_AudioManager_006EE908.levelSoundSample[slot] = sample;
    }
    return loaded;
}

// Volume -1 means full, radius -1 means 10.
// @fn 0x004C5630 eax(s0,s1,s2,s3)
extern "C" int32_t cDMAudio_PlayLevelSoundOnEntity_004C5630(CEntity* entity, int32_t slot, int32_t volume, int32_t radius)
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    if (cAudioManager_IsValidLoopSlot_0042E0D1(slot) == 0 || entity == nullptr) {
        return 0;
    }
    if (volume < -1 || volume > kMaxVolume) {
        return 0;
    }
    if (volume == -1) {
        volume = kMaxVolume;
    }
    if (radius < -1 || radius > 0xFF) {
        return 0;
    }
    if (radius == -1) {
        radius = 10;
    }
    int32_t result = cAudioManager_PlayLevelSound_007D4BE0(audio, EntityPosition(entity), slot, volume, radius, 1, 1);
    audio->levelSoundEntity[slot] = entity;
    return result;
}

// @fn 0x0046D630 eax(s0,s1,s2,s3)
extern "C" int32_t cDMAudio_PlayLevelSoundAtPosition_0046D630(const float* position, int32_t slot, int32_t volume,
                                                              int32_t radius)
{
    return cAudioManager_PlayLevelSound_007D4BE0(&g_AudioManager_006EE908, position, slot, volume, radius, 0, 1);
}

// @fn 0x004C5670 eax(s0,s1,s2,s3)
extern "C" int32_t cDMAudio_LoopLevelSoundOnEntity_004C5670(CEntity* entity, int32_t slot, int32_t volume, int32_t radius)
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    if (cAudioManager_IsValidLoopSlot_0042E0D1(slot) == 0 || entity == nullptr) {
        return 0;
    }
    int32_t result = cAudioManager_LoopLevelSound_007D4D10(audio, EntityPosition(entity), slot, volume, radius);
    audio->levelSoundEntity[slot] = entity;
    return result;
}

// The scripted stream is left alone while the death music plays.
// @fn 0x004C56A0 eax(s0,s1)
extern "C" int32_t cDMAudio_PreloadScriptedStream_004C56A0(const char* name, int32_t a2)
{
    if (g_MusicManager_006FC1B8.deathMusicPlaying) {
        return 0;
    }
    ScriptedStream_t_Prepare_007D6980(ScriptedStreamA(), name, a2);
    return 1;
}

// @fn 0x004C56B0 eax()
extern "C" int32_t cDMAudio_IsScriptedStreamReady_004C56B0()
{
    if (g_MusicManager_006FC1B8.deathMusicPlaying) {
        return 0;
    }
    return ScriptedStream_t_IsReady_004CA880(ScriptedStreamA());
}

// @fn 0x004C56C0 eax(s0,s1,s2,s3)
extern "C" int32_t cDMAudio_PlayScriptedStream_004C56C0(int32_t volume, CEntity* entity, const float* position, int32_t radius)
{
    if (g_MusicManager_006FC1B8.deathMusicPlaying) {
        return 1;
    }
    return ScriptedStream_t_Play_004CA890(ScriptedStreamA(), volume, entity, position, radius);
}

// @fn 0x004C56D0 void()
extern "C" void cDMAudio_StopScriptedStream_004C56D0()
{
    if (!g_MusicManager_006FC1B8.deathMusicPlaying) {
        ScriptedStream_t_Stop_004CAA70(ScriptedStreamA());
    }
}

// @fn 0x004C56E0 eax()
extern "C" int32_t cDMAudio_IsScriptedStreamFinished_004C56E0()
{
    if (g_MusicManager_006FC1B8.deathMusicPlaying) {
        return 0;
    }
    return ScriptedStream_t_IsFinished_004CAB60(ScriptedStreamA());
}

// @fn 0x004C5700 void(s0:b)
extern "C" void cDMAudio_SetScriptedStreamOcclusion_004C5700(bool useOcclusion)
{
    ScriptedStreamA()->useOcclusion = useOcclusion;
}

// @fn 0x004C5820 eax(s0,s1,s2,s3,s4,s5)
extern "C" int32_t cDMAudio_PlayAnimSoundFromEntity_004C5820(CEntity* entity, int32_t bank, const char* sample, int32_t volume,
                                                             int32_t radius, int32_t userData)
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    if (!CanQueueAnimSound(audio) || entity == nullptr) {
        return 0;
    }
    const float* position = EntityPosition(entity);
    if (position == nullptr) {
        return 0;
    }
    AnimSound_t* sound = (AnimSound_t*)AnimSounds(audio)->pending;
    AnimSound_t_Reset_004B3050(sound);
    sound->flags |= kSoundOneShot;
    sound->entity = entity;
    sound->flags |= kSoundFollowsEntity;
    return cAudioManager_SetupAnimSoundWithSource_004B3220(audio, position, bank, sample, volume, radius, userData);
}

// @fn 0x004C5830 eax(s0,s1,s2,s3,s4)
extern "C" int32_t cDMAudio_PlayAnimSoundAtPosition_004C5830(const float* position, int32_t bank, const char* sample,
                                                             int32_t volume, int32_t radius)
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    if (!CanQueueAnimSound(audio) || position == nullptr) {
        return 0;
    }
    AnimSound_t* sound = (AnimSound_t*)AnimSounds(audio)->pending;
    AnimSound_t_Reset_004B3050(sound);
    sound->flags |= kSoundOneShot;
    return cAudioManager_SetupAnimSound_004B33D0(audio, position, bank, sample, volume, radius);
}

// @fn 0x004C5840 eax(s0,s1,s2,s3,s4)
extern "C" int32_t cDMAudio_PlayEnvSoundFromEntity_004C5840(CEntity* entity, int32_t bank, const char* sample, int32_t volume,
                                                            int32_t radius)
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    if (!CanQueueEnvSound(audio) || entity == nullptr) {
        return 0;
    }
    const float* position = EntityPosition(entity);
    if (position == nullptr) {
        return 0;
    }
    EnvSound_t* sound = (EnvSound_t*)EnvSounds(audio)->pending;
    EnvSound_t_Reset_004C1A30(sound);
    sound->flags |= kSoundOneShot;
    sound->entity = entity;
    sound->flags |= kSoundFollowsEntity;
    return cAudioManager_SetupEnvSound_004C1BE0(audio, position, bank, sample, volume, radius);
}

// @fn 0x00420776 eax(s0,s1,s2,s3,s4)
extern "C" int32_t cDMAudio_PlayEnvSoundAtPosition_00420776(const float* position, int32_t bank, const char* sample,
                                                            int32_t volume, int32_t radius)
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    if (!CanQueueEnvSound(audio) || position == nullptr) {
        return 0;
    }
    EnvSound_t* sound = (EnvSound_t*)EnvSounds(audio)->pending;
    EnvSound_t_Reset_004C1A30(sound);
    sound->flags |= kSoundOneShot;
    return cAudioManager_SetupEnvSound_004C1BE0(audio, position, bank, sample, volume, radius);
}

// Signals the next of the five thunder handles.
// @fn 0x004C5860 void()
extern "C" void cDMAudio_TriggerThunder_004C5860()
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    HandleSignal_004BE4A0(&audio->thunderHandles[audio->thunderIndex], 0);
    audio->thunderIndex = (uint8_t)((audio->thunderIndex + 1) % kNumThunderHandles);
}

// Starts the menu music, unless the game is muted, in a level or about to show the credits.
// @fn 0x004C5870 void()
extern "C" void cDMAudio_PlayMenuMusic_004C5870()
{
    cMusicManager* music = &g_MusicManager_006FC1B8;
    if (aGEN_Array_IsAllocated_0056A9C0(&g_DMAudio_00696ED8) != 0) {
        return;
    }
    if (music->mode != kMusicModeFrontend || music->creditsPending || music->musicFinished) {
        return;
    }
    cMusicManager_StopAll_004C5C90(music);
    cMusicManager_PlayMusicFile_004C72C0(music, 0, "MAIN", 1, 0);
    VolumeFader_t_FadeTo_004CD390((VolumeFader_t*)music->musicFader, 0.0f, 30.0f, 1.0f, 1.0f);
    music->restoreCountdown = 3;
}

// @fn 0x004C5880 void()
extern "C" void cDMAudio_StopFrontendMusic_004C5880()
{
    if (g_MusicManager_006FC1B8.mode == kMusicModeFrontend) {
        cMusicManager_StopScriptedStreams_004C5C40(&g_MusicManager_006FC1B8);
    }
}

// Silences every channel and empties both request queues and the level sounds.
// @fn 0x004C5940 void()
extern "C" void cDMAudio_ResetTimers_004C5940()
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    for (int32_t channel = 0; channel < kNumSampleChannels; channel++) {
        cSampleManager_StopChannel_007D5ED0(&g_SampleManager_006FC2E0, channel);
    }

    // Clear the active queue, then switch to the other one just long enough to clear it too.
    cAudioManager_ClearRequestedQueue_004BE320(audio);
    if (audio->activeQueue == 0) {
        audio->activeQueue = 1;
        cAudioManager_ClearRequestedQueue_004BE320(audio);
        audio->activeQueue = 0;
    } else {
        audio->activeQueue = 0;
        cAudioManager_ClearRequestedQueue_004BE320(audio);
        audio->activeQueue = 1;
    }

    cAudioManager_ClearActiveSamples_004C0500(audio);
    cAudioManager_ClearLevelSound_004C29F0(audio, 0);
    cAudioManager_ClearLevelSound_004C29F0(audio, 1);
    audio->whiteNoise47C = 0;
    audio->ambientStreamsPlaying = 0;
    cAudioManager_ClearWhiteNoise_004B7A70(audio);
    AgeSnd_Update_004CDAE0();
}

// @fn 0x004C5950 void(s0,s1)
extern "C" void cDMAudio_SetReservedSample_004C5950(int32_t sample, int32_t bank)
{
    g_AudioManager_006EE908.reservedSample = sample;
    g_AudioManager_006EE908.reservedBank = bank;
}

// Runs the audio manager for a frame and keeps the director's speech at the current volume
// until it ends.
// @fn 0x004C5960 void(ecx)
extern "C" void cDMAudio_Service_004C5960(cDMAudio* self)
{
    cAudioManager_Service_004C12F0(&g_AudioManager_006EE908);
    if (!self->directorSpeechActive) {
        return;
    }
    int32_t channel = self->speechChannel;
    if (channel == -1) {
        return;
    }
    void* stream = cSpeechManager_GetInstance_004CB2A0()->streams[channel];
    if (CallThis<bool>(VFUNC(stream, kStreamIsFinished), stream) || !CallThis<bool>(VFUNC(stream, kStreamIsPlaying), stream)) {
        self->directorSpeechActive = false;
        return;
    }
    word_t volume = cMusicManager_GetSpeechVolume_004C6B40(&g_MusicManager_006FC1B8);
    AudioOutput_t_GetInstance_004C5140();
    CriAdxStream_SetVolume_004C3F30(stream, (int32_t)AudioOutput_t_AdjustVolume_004C5170(volume));
}

// @fn 0x004C5980 st0()
extern "C" float GetElapsedSeconds_004C5980()
{
    return (float)((double)Clock_t_GetElapsedMs_004B1840() / 1000.0);
}

// Stops the layered level music and drops its four mood layers to silence at once.
// @fn 0x004C59B0 void(ecx)
extern "C" void cMusicManager_StopLayeredMusic_004C59B0(cMusicManager* self)
{
    if (self->layeredStream != nullptr) {
        CallThis<void>(VFUNC(self->layeredStream, kStreamStop), self->layeredStream);
    }
    self->layeredLoaded = false;
    for (int32_t mood = 0; mood < kNumMoods; mood++) {
        if (self->moodFaders[mood] != nullptr) {
            VolumeFader_t_FadeTo_004CD390(MoodFader(self, mood), 0.0f, 0.0f, 0.0f, 1.0f);
        }
    }
}

// Stops one of the two execution streams.
// @fn 0x004C5BF0 void(ecx,s0)
extern "C" void cMusicManager_StopExecutionAudio_004C5BF0(cMusicManager* self, int32_t index)
{
    int32_t slot = index % kNumExecutionStreams;
    void* stream = self->executionStreams[slot];
    if (stream != nullptr) {
        CallThis<void>(VFUNC(stream, kStreamStop), stream);
    }
    self->executionSlotBusy[slot] = 0;
    if (index == 0) {
        self->executionStarted = false;
    }
    if (slot == 1) {
        self->executionPending = false;
        self->executionPending2 = false;
    }
}

// Stops both scripted streams and the music stream, death and level end music included.
// @fn 0x004C5C40 void(ecx)
extern "C" void cMusicManager_StopScriptedStreams_004C5C40(cMusicManager* self)
{
    if (self->scriptedStreamA != nullptr) {
        ScriptedStream_t_Stop_004CAA70((ScriptedStream_t*)self->scriptedStreamA);
    }
    if (self->scriptedStreamB != nullptr) {
        ScriptedStream_t_Stop_004CAA70((ScriptedStream_t*)self->scriptedStreamB);
    }
    if (self->musicStream != nullptr) {
        CallThis<void>(VFUNC(self->musicStream, kStreamStop), self->musicStream);
    }
    self->deathMusicPlaying = false;
    self->levelEndPlaying = false;
    // UpdateFrontendMusic: waiting to fade the music out before the credits, and fading it.
    AT(int32_t, self, 0x94) = 0;
    AT(int32_t, self, 0x98) = 0;
}

// @fn 0x004C5C90 void(ecx)
extern "C" void cMusicManager_StopAll_004C5C90(cMusicManager* self)
{
    cMusicManager_StopLayeredMusic_004C59B0(self);
    cMusicManager_StopScriptedStreams_004C5C40(self);
    for (int32_t i = 0; i < kNumExecutionStreams; i++) {
        cMusicManager_StopExecutionAudio_004C5BF0(self, i);
    }
}

// @fn 0x004C5CD0 void(ecx,s0:b)
extern "C" void cMusicManager_SetMode_004C5CD0(cMusicManager* self, uint8_t mode)
{
    switch (mode) {
    case 0:
        self->mode = 0;
        break;
    case 1:
        self->mode = 1;
        break;
    case 2:
        self->mode = 2;
        break;
    case 3:
        self->mode = 4;
        break;
    }
}

// Fades one mood's layer in (or out) and the other three out over the same time.
// @fn 0x004C5D20 void(ecx,s0,s1:b)
extern "C" void cMusicManager_FadeToMood_004C5D20(cMusicManager* self, int32_t mood, bool fadeIn)
{
    const MusicSettings_t* settings = Settings(self);
    float from = MoodFader(self, mood)->value;
    float to;
    float duration;
    if (fadeIn) {
        to = (float)settings->volume[mood];
        duration = settings->fadeInTime[mood];
        if (self->currentMood > 0) {
            duration = settings->fadeOutTime[0];
        }
    } else {
        to = 0.0f;
        duration = settings->fadeOutTime[mood];
    }
    VolumeFader_t_FadeTo_004CD390(MoodFader(self, mood), from, to, duration, 1.0f);
    for (int32_t other = 0; other < kNumMoods; other++) {
        if (other != mood) {
            VolumeFader_t* fader = MoodFader(self, other);
            VolumeFader_t_FadeTo_004CD390(fader, fader->value, 0.0f, duration, 1.0f);
        }
    }
}

// Fades the death music in or out; the mood layers fade out either way.
// @fn 0x004C5DE0 void(ecx,s0:b)
extern "C" void cMusicManager_FadeDeathMusic_004C5DE0(cMusicManager* self, bool fadeIn)
{
    const MusicSettings_t* settings = Settings(self);
    VolumeFader_t* deathFader = (VolumeFader_t*)self->deathFader;
    float from;
    float to;
    if (fadeIn) {
        from = 0.0f;
        to = (float)settings->deathVolume;
    } else {
        from = deathFader->value;
        to = 0.0f;
    }
    VolumeFader_t_FadeTo_004CD390(deathFader, from, to, settings->deathFadeTime, 1.0f);
    for (int32_t mood = 0; mood < kNumMoods; mood++) {
        VolumeFader_t* fader = MoodFader(self, mood);
        VolumeFader_t_FadeTo_004CD390(fader, fader->value, 0.0f, settings->deathFadeTime, 1.0f);
    }
}
