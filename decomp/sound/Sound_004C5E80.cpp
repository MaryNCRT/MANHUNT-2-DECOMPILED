// The music manager's small services (mood layers, ambient tracks, execution audio, scripted
// streams, settings) and the sample manager's channels and sound banks.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AgeVoice_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/MusicSettings_t.h"
#include "mh2/classes/ScriptedStream_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/VolumeFader_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/tSampleInfo.h"

struct CriAdxStream;
struct CriAixStream;

// Which subtitle tags belong to a stream.
struct StreamTagsRecord {
    uint32_t nameHash;
    void* tags;
    int32_t numTags;
};

enum MusicMode {
    kMusicFrontend = 0,
    kMusicLevel = 1,
    kMusicMode2 = 2,
    kMusicNone = 4,
};

enum { kMoodNone = 5 };
enum { kFirstAmbientTrack = 5 };          // tracks 5..7 of the layered stream; they are also the ambient ids
enum { kBankLoaded = 0x17, kBankFree = 0x18 };
enum { kNumBanks = 9, kBankNotFound = 10 };
enum { kMaxVolume = 0x7F };

// Byte offsets in the vtable CriAdxStream and CriAixStream share.
enum { kStreamPause = 0xC, kStreamResume = 0x10, kStreamIsPaused = 0x24 };

static const double kMaxVolumeProduct = 2048383.0;  // 127 * 127 * 127

extern "C" {
extern cAudioManager g_AudioManager_006EE908;
extern CPlayer* g_Player_00789490;
extern const char* g_BankNames_00696F14[kNumBanks];
extern uint8_t g_AudioPauseRequested_00696EF0;
extern int32_t g_006F8FD0;
extern int32_t g_006F8FD4;
extern uint8_t g_006FC1A8;

// @abi 0x004CD390 void(ecx,s0,s1,s2,s3)
void VolumeFader_t_FadeTo_004CD390(VolumeFader_t* self, float from, float to, float duration, float power);
// @abi 0x00536260 eax(ecx)
word_t CEntitySound_GetStreamId_00536260(void* entity);
// @abi 0x004B89D0 st0(ecx,s0)
float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position);
// @abi 0x004C5140 eax()
void* AudioOutput_t_GetInstance_004C5140();
// @abi 0x004C5180 eax(s0)
int32_t ApplySpeakerAngle_004C5180(int32_t angle);
// @abi 0x004C52D0 void(s0,s1,s2)
void AngleToVector_004C52D0(int32_t angle, float* x, float* y);
// @abi 0x004C6290 void(ecx,s0)
void cMusicManager_FadeOutAmbientTracks_004C6290(cMusicManager* self, float duration);
// @abi 0x004C3E50 al(ecx)
bool CriAdxStream_IsPlaying_004C3E50(void* self);
// @abi 0x004C3FD0 void(ecx,s0,s1)
void CriAdxStream_SetFrameRateScale_004C3FD0(void* self, uint32_t a1, uint32_t a2);
// @abi 0x004C3F80 void(ecx,s0)
void CriAdxStream_SetFrequencyScale_004C3F80(void* self, float scale);
// @abi 0x007D6980 void(ecx,s0,s1)
void ScriptedStream_t_Prepare_007D6980(void* self, const char* name, int32_t volume);
// @abi 0x004CAAC0 void(ecx,s0,s1,s2,s3,s4,s5,s6:b)
void ScriptedStream_t_PrepareAt_004CAAC0(void* self, const char* name, int32_t volume, void* entity, const float* position,
                                         int32_t radius, int32_t a6, bool is3D);
// @abi 0x007D6EA0 void(ecx,s0)
void ScriptedStream_t_StopIfEntity_007D6EA0(void* self, void* entity);
// @abi 0x004CABA0 al(ecx)
bool ScriptedStream_t_IsPrepared_004CABA0(void* self);
// @abi 0x004CAF50 eax(ecx)
void* ScriptedStream_t_GetEntity_004CAF50(void* self);
// @abi 0x004CAF60 void(ecx)
void ScriptedStream_t_FreeName_004CAF60(void* self);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005890A0 eax(s0)
uint32_t HashStringUpper_005890A0(const char* text);
// @abi 0x004C5EE0 void(ecx,s0:b)
void cMusicManager_UpdateLayerVolumes_004C5EE0(cMusicManager* self, bool updateFaders);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x004C72C0 void(ecx,s0,s1,s2,s3)
void cMusicManager_PlayMusicFile_004C72C0(cMusicManager* self, int32_t file, int32_t a2, int32_t a3, int32_t a4);
// @abi 0x004C6CE0 void(ecx,eax)
void MusicSettings_t_Constructor_004C6CE0(MusicSettings_t* self, word_t unused);
// @abi 0x004C48B0 void()
void CriAdxStream_UpdateAll_004C48B0();
// @abi 0x004C4CA0 void(ecx)
void CriAixStream_PlayIfPending_004C4CA0(void* self);
// @abi 0x007D5780 void(ecx)
void cMusicManager_UpdateVolumes_007D5780(cMusicManager* self);
// @abi 0x004C8640 void(ecx)
void cMusicManager_UpdateLevelMusic_004C8640(cMusicManager* self);
// @abi 0x004C7560 void(ecx)
void cMusicManager_UpdateFrontendMusic_004C7560(cMusicManager* self);

// @abi 0x00402380 eax(ecx)
int32_t AgeVoice_t_IsPlaying_00402380(void* self);
// @abi 0x00402780 eax(ecx)
int32_t AgeVoice_t_IsPausedState_00402780(void* self);
// @abi 0x004CDB60 eax(s0)
void* AgeSnd_GetVoice_004CDB60(int32_t channel);
// @abi 0x007D8320 void(ecx)
void AgeVoice_t_Stop_007D8320(void* self);
// @abi 0x0042F3C0 void(ecx)
void AgeVoice_t_Pause_0042F3C0(void* self);
// @abi 0x007D82F0 void(ecx)
void AgeVoice_t_Resume_007D82F0(void* self);
// @abi 0x004CDDA0 void(ecx,s0,s1,s2)
void AgeVoice_t_SetReverbSend_004CDDA0(void* self, int32_t bank, int32_t sample, float level);
// @abi 0x004CDD10 void(ecx,s0)
void AgeVoice_t_SetVolume_004CDD10(void* self, float volume);
// @abi 0x004CDD50 void(ecx,s0)
void AgeVoice_t_SetPitch_004CDD50(void* self, float pitch);
// @abi 0x004CDE20 void(ecx,s0,s1,s2,s3:b)
void AgeVoice_t_SetPosition_004CDE20(void* self, float x, float y, float z, bool is3D);
// @abi 0x004CD9A0 eax(s0)
int32_t AgeSnd_GetBankState_004CD9A0(int32_t bank);
// @abi 0x0042F410 void(s0,s1,s2)
void AgeSnd_LoadBank_0042F410(int32_t bank, int32_t a2, const char* fileName);
// @abi 0x007D8230 void(s0)
void AgeSnd_UnloadBank_007D8230(int32_t bank);
// @abi 0x004CDAE0 void()
void AgeSnd_Update_004CDAE0();
// @abi 0x0054A770 al(s0:b)
bool CheckDiscStatus_0054A770(bool a1);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

void cMusicManager_SetAmbientPan_004C61F0(cMusicManager* self, int32_t index, int32_t angle);
bool cMusicManager_IsExecutionAudioPlaying_004C6900(cMusicManager* self);
void* MusicSettings_t_Construct_004C8380(MusicSettings_t* self);
void cMusicManager_ServiceVolumes_007D5C70(cMusicManager* self);
void cMusicManager_FadeAmbientTrack_00403436(cMusicManager* self, int32_t index, bool fadeIn, int32_t volume, float duration);
}

// Where the entity's model stands (x, y, z, w).
static inline const float* PositionOf(void* entity)
{
    return ((Clump_t*)((CEntity*)entity)->clump)->rootFrame->local.m[3];
}

// ---- Music manager: layers and ambient tracks ----

// Fades the four mood layers to half of what they play at now.
// @fn 0x004C5E80 void(ecx)
extern "C" void cMusicManager_DuckLayers_004C5E80(cMusicManager* self)
{
    for (int32_t i = 0; i < 4; i++) {
        VolumeFader_t* fader = (VolumeFader_t*)self->moodFaders[i];
        float volume = fader->value;
        VolumeFader_t_FadeTo_004CD390(fader, volume, (float)(volume * 0.5), 0.3f, 1.0f);
    }
}

// How far the listener is from an entity; 1000 when none of its streams 1..3 is active.
// @fn 0x004C61A0 st0(s0)
extern "C" float GetSoundEntityDistance_004C61A0(void* entity)
{
    uint32_t streamId = (uint32_t)CEntitySound_GetStreamId_00536260(entity);
    float distance = 1000.0f;
    if (streamId - 1 <= 2) {
        distance = (float)sqrt(cAudioManager_GetDistanceSquared_004B89D0(&g_AudioManager_006EE908, PositionOf(entity)));
    }
    return distance;
}

// Turns an ambient track to an angle in degrees. The end of it is the layered stream's track
// panning, which only works out a direction and drops it: this version does not pan the track.
// @fn 0x004C61F0 void(ecx,s0,s1)
extern "C" void cMusicManager_SetAmbientPan_004C61F0(cMusicManager* self, int32_t index, int32_t angle)
{
    AudioOutput_t_GetInstance_004C5140();
    int32_t speakerAngle = ApplySpeakerAngle_004C5180(angle);
    if (self->layeredStream != nullptr) {
        // The original also passes track 4 + index here; nothing reads it.
        float x;
        float y;
        AudioOutput_t_GetInstance_004C5140();
        AngleToVector_004C52D0(speakerAngle, &x, &y);
    }
}

// Fades an ambient track from its present volume to the given one, or to silence.
// @fn 0x00403436 void(ecx,s0,s1:b,s2,s3)
extern "C" void cMusicManager_FadeAmbientTrack_00403436(cMusicManager* self, int32_t index, bool fadeIn, int32_t volume,
                                                        float duration)
{
    VolumeFader_t* fader = (VolumeFader_t*)self->ambientFaders[index];
    float target = fadeIn ? (float)volume : 0.0f;
    VolumeFader_t_FadeTo_004CD390(fader, fader->value, target, duration, 1.0f);
}

// Silences the ambient tracks and fades one in over a second; track is 5..7, -1 for none.
// @fn 0x004C6350 void(ecx,s0)
extern "C" void cMusicManager_StartAmbientTrack_004C6350(cMusicManager* self, int32_t track)
{
    cMusicManager_FadeOutAmbientTracks_004C6290(self, 0.0f);
    if (track != -1) {
        self->currentAmbientTrack = track;
        int32_t index = track - kFirstAmbientTrack;
        // Both arrays hold whole numbers, although the header calls them float.
        cMusicManager_FadeAmbientTrack_00403436(self, index, true, AT(int32_t, &self->ambientVolumes[index], 0), 1.0f);
        cMusicManager_SetAmbientPan_004C61F0(self, index, AT(int32_t, &self->ambientPans[index], 0));
    }
}

// ---- Music manager: execution audio ----

// Keeps the sound of an execution in step with its animation speed.
// @fn 0x004C64B0 void(ecx,s0,s1,s2,s3)
extern "C" void cMusicManager_SyncExecutionAudioRate_004C64B0(cMusicManager* self, int32_t stage, float frequencyScale,
                                                              uint32_t a3, uint32_t a4)
{
    int32_t slot = stage % 2;
    if (!CriAdxStream_IsPlaying_004C3E50(self->executionStreams[slot])) {
        return;
    }
    void* stream = self->executionStreams[slot];
    if (CallThis<bool>(VFUNC(stream, kStreamIsPaused), stream)) {
        return;
    }
    CriAdxStream_SetFrameRateScale_004C3FD0(self->executionStreams[slot], a3, a4);
    CriAdxStream_SetFrequencyScale_004C3F80(self->executionStreams[slot], frequencyScale);
}

// @fn 0x004C6880 void(ecx)
extern "C" void cMusicManager_PauseExecutionAudio_004C6880(cMusicManager* self)
{
    for (int32_t i = 0; i < 2; i++) {
        void* stream = self->executionStreams[i];
        CallThis<void>(VFUNC(stream, kStreamPause), stream);
    }
}

// Whether either execution stream is playing and not paused.
// @fn 0x004C6900 al(ecx)
extern "C" bool cMusicManager_IsExecutionAudioPlaying_004C6900(cMusicManager* self)
{
    for (int32_t i = 0; i < 2; i++) {
        if (self->executionStreams[i] != nullptr && CriAdxStream_IsPlaying_004C3E50(self->executionStreams[i])) {
            void* stream = self->executionStreams[i];
            if (!CallThis<bool>(VFUNC(stream, kStreamIsPaused), stream)) {
                return true;
            }
        }
    }
    return false;
}

// ---- Music manager: scripted streams ----

// Gets scripted stream B ready; always returns true.
// @fn 0x00423470 al(ecx,s0,s1)
extern "C" bool cMusicManager_PreloadScriptedStream_00423470(cMusicManager* self, const char* name, int32_t volume)
{
    ScriptedStream_t_Prepare_007D6980(self->scriptedStreamB, name, volume);
    return true;
}

// Gets scripted stream B ready to play without 3D sound. The last argument is not used.
// @fn 0x004172F0 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void cMusicManager_PrepareScriptedStream2D_004172F0(cMusicManager* self, const char* name, int32_t volume,
                                                               void* entity, const float* position, int32_t radius,
                                                               int32_t unused)
{
    ScriptedStream_t_PrepareAt_004CAAC0(self->scriptedStreamB, name, volume, entity, position, radius, 0, false);
}

// Stops the scripted streams that play from an entity; it is about to go away.
// @fn 0x007D59B0 void(ecx,s0)
extern "C" void cMusicManager_StopStreamsOfEntity_007D59B0(cMusicManager* self, void* entity)
{
    if (self->scriptedStreamA != nullptr) {
        ScriptedStream_t_StopIfEntity_007D6EA0(self->scriptedStreamA, entity);
    }
    if (self->scriptedStreamB != nullptr) {
        ScriptedStream_t_StopIfEntity_007D6EA0(self->scriptedStreamB, entity);
    }
}

// Whether a ped may talk: not during an execution, while stream B is in use, or while
// stream A is in use for that same ped.
// @fn 0x007D5A00 al(ecx,s0)
extern "C" bool cMusicManager_CanPedSpeak_007D5A00(cMusicManager* self, void* ped)
{
    if (cMusicManager_IsExecutionAudioPlaying_004C6900(self)) {
        return false;
    }
    if (self->scriptedStreamB != nullptr && ScriptedStream_t_IsPrepared_004CABA0(self->scriptedStreamB)) {
        return false;
    }
    if (self->scriptedStreamA != nullptr && ScriptedStream_t_IsPrepared_004CABA0(self->scriptedStreamA)
        && ScriptedStream_t_GetEntity_004CAF50(self->scriptedStreamA) == ped) {
        return false;
    }
    return true;
}

// Frees the names of the execution audio and of both scripted streams.
// @fn 0x004C69A0 void(ecx)
extern "C" void cMusicManager_ClearStreamNames_004C69A0(cMusicManager* self)
{
    String_t* executionName = &AT(String_t, self, 0x50);
    if (executionName->capacity > 0) {
        String_t_Dtor_005FDB40(executionName);
    }
    if (self->scriptedStreamA != nullptr) {
        ScriptedStream_t_FreeName_004CAF60(self->scriptedStreamA);
    }
    if (self->scriptedStreamB != nullptr) {
        ScriptedStream_t_FreeName_004CAF60(self->scriptedStreamB);
    }
}

// Finds a stream's subtitle tags by its name; null and a count of 0 when it has none.
// @fn 0x007D5BD0 eax(ecx,s0,s1)
extern "C" void* cMusicManager_FindStreamTags_007D5BD0(cMusicManager* self, const char* name, int32_t* numTags)
{
    uint32_t hash = HashStringUpper_005890A0(name);
    StreamTagsRecord* records = (StreamTagsRecord*)self->streamTags;
    for (int32_t i = 0; i < self->numStreamTags; i++) {
        if (records[i].nameHash == hash) {
            if (AT(uint8_t, records[i].tags, 0x10) == 0) {
                break;  // the first tag is empty (?)
            }
            *numTags = records[i].numTags;
            return records[i].tags;
        }
    }
    *numTags = 0;
    return nullptr;
}

// ---- Music manager: settings and service ----

// @fn 0x004C6C80 void(ecx)
extern "C" void MusicSettings_t_SetDefaults_004C6C80(MusicSettings_t* self)
{
    for (int32_t mood = 0; mood < 4; mood++) {
        self->volume[mood] = 50;
        self->fadeInTime[mood] = 0.3f;
        self->fadeOutTime[mood] = 5.0f;
    }
    self->deathVolume = 45;
    self->levelEndVolume = 50;
    self->fadeInTime[0] = 1.6f;
    self->deathFadeTime = 1.0f;
}

// Updates the layers' volumes, once the pause after a restore has run out.
// @fn 0x007D5C70 void(ecx)
extern "C" void cMusicManager_ServiceVolumes_007D5C70(cMusicManager* self)
{
    if (self->restoreCountdown > 0) {
        self->restoreCountdown--;
        return;
    }
    cMusicManager_UpdateLayerVolumes_004C5EE0(self, true);
}

// @fn 0x004C7720 st0(s0)
extern "C" float GetDistanceToPlayer_004C7720(const Vec4* position)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    const float* from = PositionOf(g_Player_00789490);
    Vec4 playerPosition = {from[0], from[1], from[2], from[3]};
    Vec3_Sub_0060D830(&delta, position, &playerPosition);
    float xx = (float)((double)delta.x * delta.x);
    float yy = (float)((double)delta.y * delta.y);
    float zz = (float)((double)delta.z * delta.z);
    return (float)sqrt((float)((double)xx + yy + zz));
}

// @fn 0x00468BF0 void(ecx)
extern "C" void cMusicManager_PlayLevelEndMusic_00468BF0(cMusicManager* self)
{
    NullStub_004E1150();
    NullStub_004E1150();
    cMusicManager_PlayMusicFile_004C72C0(self, 2, 0, 0, 0);
}

// The constructor's second argument is not a real one: it overwrites eax without using it.
// @fn 0x004C8380 eax(ecx)
extern "C" void* MusicSettings_t_Construct_004C8380(MusicSettings_t* self)
{
    MusicSettings_t_Constructor_004C6CE0(self, 0);
    return self;
}

// @fn 0x007D5DF0 eax(ecx)
extern "C" cMusicManager* cMusicManager_Constructor_007D5DF0(cMusicManager* self)
{
    String_t_String_t_005FDA60(&AT(String_t, self, 0x50));  // name of the execution audio
    MusicSettings_t_Construct_004C8380((MusicSettings_t*)self->settings);
    g_006FC1A8 = 1;
    self->speechOccludedWhenFacingAway = true;
    AT(int32_t, self, 0x80) = 1;
    self->musicVolume = 0;
    self->speechVolume = 0;
    self->restoreCountdown = 0;
    self->executionSlotBusy[0] = 0;
    self->executionSlotBusy[1] = 0;
    self->layeredLoaded = false;
    self->deathMusicPlaying = false;
    self->levelEndPlaying = false;
    self->creditsPending = false;
    self->musicFinished = false;
    self->deathMusicStarted = 0;
    AT(int32_t, self, 0xA4) = 0;
    self->swingCooldown = 0;
    AT(int32_t, self, 0x94) = 0;
    AT(int32_t, self, 0x98) = 0;
    self->duckLayers = 0;
    AT(int32_t, self, 0x84) = 0;
    self->layeredStream = nullptr;
    self->scriptedStream = nullptr;
    self->musicStream = nullptr;
    AT(uint8_t, self, 0x5F) = kMusicNone;
    self->mode = kMusicNone;
    self->currentMood = kMoodNone;
    self->executionStreams[0] = nullptr;
    self->executionStreams[1] = nullptr;
    self->scriptedStreamA = nullptr;
    self->scriptedStreamB = nullptr;
    self->executionVolume = 100;
    AT(int32_t, self, 0x11C) = -1;
    return self;
}

// Runs the music for a frame, by mode.
// @fn 0x004C8980 void(ecx)
extern "C" void cMusicManager_Service_004C8980(cMusicManager* self)
{
    CriAdxStream_UpdateAll_004C48B0();
    CriAixStream_PlayIfPending_004C4CA0(self->layeredStream);
    if (g_AudioPauseRequested_00696EF0 == 0 && g_006F8FD0 != 0 && g_006F8FD4 == 0 && self->mode == kMusicFrontend) {
        self->mode = kMusicNone;
        return;
    }
    cMusicManager_UpdateVolumes_007D5780(self);
    if (AT(int32_t, self, 0xA4) != 0) {
        return;
    }
    switch (self->mode) {
    case kMusicFrontend:
        cMusicManager_UpdateFrontendMusic_004C7560(self);
        cMusicManager_ServiceVolumes_007D5C70(self);
        break;
    case kMusicLevel:
        cMusicManager_UpdateLevelMusic_004C8640(self);
        cMusicManager_ServiceVolumes_007D5C70(self);
        break;
    case kMusicMode2:
        break;
    default:
        return;
    }
    AudioOutput_t_GetInstance_004C5140();
    NullStub_004E1150();
}

// @fn 0x004C68E0 void(ecx)
extern "C" void cMusicManager_PauseLayeredMusic_004C68E0(cMusicManager* self)
{
    CallThis<void>(VFUNC(self->layeredStream, kStreamPause), self->layeredStream);
}

// @fn 0x004C68F0 void(ecx)
extern "C" void cMusicManager_ResumeLayeredMusic_004C68F0(cMusicManager* self)
{
    CallThis<void>(VFUNC(self->layeredStream, kStreamResume), self->layeredStream);
}

// ---- Sample manager: channels ----

// 1 while the channel's voice plays or is paused.
// @fn 0x004A4AA0 eax(ecx,s0)
extern "C" int32_t cSampleManager_GetChannelUsedFlag_004A4AA0(cSampleManager* self, int32_t channel)
{
    if (self->channelVoice[channel] == nullptr) {
        return 0;
    }
    if (AgeVoice_t_IsPlaying_00402380(self->channelVoice[channel]) != 0
        || AgeVoice_t_IsPausedState_00402780(self->channelVoice[channel]) != 0) {
        return 1;
    }
    return 0;
}

// Gives the channel the driver voice of the same number.
// @fn 0x004ACB50 void(ecx,s0)
extern "C" void cSampleManager_AllocVoice_004ACB50(cSampleManager* self, int32_t channel)
{
    self->channelVoice[channel] = AgeSnd_GetVoice_004CDB60(channel);
}

// @fn 0x007D5ED0 void(ecx,s0)
extern "C" void cSampleManager_StopChannel_007D5ED0(cSampleManager* self, int32_t channel)
{
    if (self->channelVoice[channel] != nullptr) {
        AgeVoice_t_Stop_007D8320(self->channelVoice[channel]);
    }
}

// @fn 0x0042BBB0 void(ecx,s0)
extern "C" void cSampleManager_PauseChannel_0042BBB0(cSampleManager* self, int32_t channel)
{
    if (self->channelVoice[channel] != nullptr) {
        AgeVoice_t_Pause_0042F3C0(self->channelVoice[channel]);
    }
}

// @fn 0x00427F90 void(ecx,s0)
extern "C" void cSampleManager_ResumeChannel_00427F90(cSampleManager* self, int32_t channel)
{
    if (self->channelVoice[channel] != nullptr) {
        AgeVoice_t_Resume_007D82F0(self->channelVoice[channel]);
    }
}

// Sends the channel's sample to the reverb in full or not at all. The last argument is not used.
// @fn 0x004C8B90 void(ecx,s0,s1,s2)
extern "C" void cSampleManager_SetChannelReverb_004C8B90(cSampleManager* self, int32_t channel, int32_t hasReverb, int32_t unused)
{
    void* voice = self->channelVoice[channel];
    if (voice == nullptr) {
        return;
    }
    int32_t bankAndSample = self->channelSample[channel];
    AgeVoice_t_SetReverbSend_004CDDA0(voice, bankAndSample >> 16, bankAndSample & 0xFFFF, hasReverb != 0 ? 1.0f : 0.0f);
}

// Sets a channel's volume, scaled by the effects master and fade volumes (all 0..127).
// @fn 0x004C8BF0 void(ecx,s0,s1)
extern "C" void cSampleManager_SetChannelVolumeRaw_004C8BF0(cSampleManager* self, int32_t channel, uint32_t volume)
{
    if (volume > kMaxVolume) {
        volume = kMaxVolume;
    }
    self->channelVolume[channel] = (uint8_t)volume;
    void* voice = self->channelVoice[channel];
    if (voice != nullptr) {
        uint32_t product = self->effectsFadeVolume * self->effectsMasterVolume * volume;
        AgeVoice_t_SetVolume_004CDD10(voice, (float)(product / kMaxVolumeProduct));
    }
}

// Sets a channel's pitch in semitones, at most 8 up or down.
// @fn 0x004C8C60 void(ecx,s0,s1)
extern "C" void cSampleManager_SetChannelPitch_004C8C60(cSampleManager* self, int32_t channel, float pitch)
{
    if (pitch > 8.0f) {
        pitch = 8.0f;
    } else if (pitch < -8.0f) {
        pitch = -8.0f;
    }
    void* voice = self->channelVoice[channel];
    if (voice != nullptr) {
        self->channelPitch[channel] = pitch;
        AgeVoice_t_SetPitch_004CDD50(voice, pitch);
    }
}

// The same as SetChannelVolumeRaw.
// @fn 0x004C8CD0 void(ecx,s0,s1)
extern "C" void cSampleManager_SetChannelVolume_004C8CD0(cSampleManager* self, int32_t channel, uint32_t volume)
{
    if (volume > kMaxVolume) {
        volume = kMaxVolume;
    }
    self->channelVolume[channel] = (uint8_t)volume;
    void* voice = self->channelVoice[channel];
    if (voice != nullptr) {
        int32_t product = self->effectsFadeVolume * self->effectsMasterVolume * (uint8_t)volume;
        AgeVoice_t_SetVolume_004CDD10(voice, (float)(product / kMaxVolumeProduct));
    }
}

// @fn 0x004C8D30 void(ecx,s0,s1,s2,s3,s4:b)
extern "C" void cSampleManager_SetChannel3DPosition_004C8D30(cSampleManager* self, int32_t channel, float x, float y, float z,
                                                             bool is3D)
{
    if (self->channelVoice[channel] != nullptr) {
        AgeVoice_t_SetPosition_004CDE20(self->channelVoice[channel], x, y, z, is3D);
    }
}

// ---- Sample manager: banks ----

// Starts loading a bank's sounds unless something is in it; always returns true.
// @fn 0x007D5F00 al(s0:b,s1)
extern "C" bool cSampleManager_LoadBankFile_007D5F00(uint8_t bank, const char* fileName)
{
    if (AgeSnd_GetBankState_004CD9A0(bank) == kBankFree) {
        AgeSnd_LoadBank_0042F410(bank, 0, fileName);
    }
    return true;
}

// Frees the table of a bank's samples.
// @fn 0x007D5F60 void(ecx,s0:b)
extern "C" void cSampleManager_FreeBankInfo_007D5F60(cSampleManager* self, uint8_t bank)
{
    Mem_Free_00580EF0(self->bankInfo[bank]);
    self->bankInfo[bank] = nullptr;
    self->bankInfoCount[bank] = 0;
}

// @fn 0x00401F20 al(s0:b)
extern "C" bool cSampleManager_IsSampleBankLoaded_00401F20(uint8_t bank)
{
    return AgeSnd_GetBankState_004CD9A0(bank) == kBankLoaded;
}

// Copies the record of a sample, found by name in a bank's table. When it is not there, returns
// false and leaves sample 0 with volume 127 and radius 40. The last argument is not used.
// @fn 0x007D5FB0 al(ecx,s0,s1,s2,s3)
extern "C" bool cSampleManager_GetSampleInfo_007D5FB0(cSampleManager* self, int32_t bank, const char* name, tSampleInfo* info,
                                                      int32_t unused)
{
    info->index = 0;
    info->volume = 0x7F;
    info->radius = 40;
    if (name == nullptr) {
        return false;
    }
    int32_t count = self->bankInfoCount[bank];
    const tSampleInfo* table = (const tSampleInfo*)self->bankInfo[bank];
    if (table == nullptr) {
        return false;
    }
    uint32_t hash = HashStringUpper_005890A0(name);
    for (int32_t i = 0; i < count; i++) {
        if (table[i].nameHash == hash) {
            *info = table[i];
            return true;
        }
    }
    return false;
}

// The number of the bank with this name, 10 if there is none.
// @fn 0x004C9DF0 eax(s0)
extern "C" int32_t FindBankByName_004C9DF0(const char* name)
{
    for (int32_t bank = 0; bank < kNumBanks; bank++) {
        if (_stricmp(g_BankNames_00696F14[bank], name) == 0) {
            return bank;
        }
    }
    return kBankNotFound;
}

// Unloads a bank and waits until the driver has done it.
// @fn 0x007D6820 void(ecx,s0)
extern "C" void cSampleManager_UnloadBank_007D6820(cSampleManager* self, int32_t bank)
{
    AgeSnd_UnloadBank_007D8230((uint8_t)bank);
    while (cSampleManager_IsSampleBankLoaded_00401F20((uint8_t)bank)) {
        AgeSnd_Update_004CDAE0();
        CheckDiscStatus_0054A770(false);
        NullStub_004E1150();
    }
}

// Unloads the two banks a level brings, 8 and 7.
// @fn 0x007D68C0 void(ecx)
extern "C" void cSampleManager_UnloadLevelBanks_007D68C0(cSampleManager* self)
{
    for (int32_t bank = 8; bank >= 7; bank--) {
        if (cSampleManager_IsSampleBankLoaded_00401F20((uint8_t)bank)) {
            cSampleManager_FreeBankInfo_007D5F60(self, (uint8_t)bank);
            cSampleManager_UnloadBank_007D6820(self, bank);
        }
    }
}
