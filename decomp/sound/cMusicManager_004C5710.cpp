// The music manager: execution audio, ambient tracks, front end music, volumes, scripted streams
// and shutdown. Also the sample manager's start-up and bank tables, and the scripted stream.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/MusicSettings_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/ScriptedStream_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/VolumeFader_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/neo_CEntitySound.h"
#include "mh2/classes/neo_CriAdxStream.h"
#include "mh2/classes/neo_CriAixStream.h"
#include "mh2/classes/tSampleInfo.h"

struct AudioOutput_t;
struct CriStream;

// One timed subtitle of a stream. The arrays are preceded by their element count.
struct SubtitleTag {
    String_t text;
    uint8_t unk_8[0x8];
    bool flag10;
    uint8_t unk_11[0x3];
};
MH2_SIZE(SubtitleTag, 0x14);

// Which subtitle tags belong to a stream.
struct StreamTagsRecord {
    uint32_t nameHash;
    SubtitleTag* tags;
    int32_t numTags;
};
MH2_SIZE(StreamTagsRecord, 0xC);

// Byte offsets in the vtable CriAdxStream and CriAixStream share.
enum {
    kStreamDelete = 0x00,
    kStreamOpen = 0x04,
    kStreamIsReady = 0x18,
    kStreamPlay = 0x1C,
    kStreamIsPlaying = 0x20,
};

enum { kPositionNone = 0, kPositionFromEntity = 1, kPositionFixed = 2 };  // ScriptedStream_t::positionMode
enum { kMusicFileFrontend = 0 };
enum { kFirstAmbientTrack = 5, kNumAmbientTracks = 3, kNumMoods = 4 };
enum { kNumBanks = 9, kExecuteBank = 1 };
enum { kNumChannels = 64 };
enum { kMaxVolume = 0x7F };
enum { kNotFound = -1 };

constexpr uint32_t kClassEntitySound = 0x40000001;
constexpr int32_t kMaxReadyPolls = 100;
constexpr int32_t kVolumeStep = 5;

extern "C" {
extern String_t g_AudioFolder_006EE900;
extern cAudioManager g_AudioManager_006EE908;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern cDMAudio g_DMAudio_00696ED8;
extern cMusicManager g_MusicManager_006FC1B8;
extern cSampleManager g_SampleManager_006FC2E0;
extern const char* g_BankNames_00696F14[kNumBanks];
extern bool g_BankSkippedAtStart_00696F38[kNumBanks];
extern bool g_AmbientFadingOut_006FC2D8;
extern PtrListNode_t* g_WorldEntityList_007575F0;
extern PtrListNode_t* g_NextSoundEntity_007575F8;

// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x004CB650 eax(ecx)
String_t* cSpeechManager_GetDirectorName_004CB650(cSpeechManager* self);
// @abi 0x007D6FE0 eax(ecx,s0)
int32_t cSpeechManager_FindCharacter_007D6FE0(cSpeechManager* self, const char* name);
// @abi 0x007D7750 eax(ecx,s0,s1)
int32_t cSpeechManager_PickRandomLine_007D7750(cSpeechManager* self, int32_t character, int32_t context);
// @abi 0x004CB530 eax(ecx,s0)
word_t cSpeechManager_GetCharacterBaseIndex_004CB530(cSpeechManager* self, word_t character);
// @abi 0x004CB6C0 void(ecx,s0,s1)
void cSpeechManager_SetScriptedSpeaker_004CB6C0(cSpeechManager* self, word_t speaker, word_t stream);
// @abi 0x007D7950 void()
void cSpeechManager_DestroyInstance_007D7950();

// @abi 0x004C3E50 al(ecx)
bool CriAdxStream_IsPlaying_004C3E50(neo_CriAdxStream* self);
// @abi 0x004C3F30 void(ecx,s0)
void CriAdxStream_SetVolume_004C3F30(neo_CriAdxStream* self, int32_t volume);
// @abi 0x004C4050 void(ecx,s0,s1)
void CriAdxStream_SetMinMaxDistance_004C4050(neo_CriAdxStream* self, float minDistance, float maxDistance);
// @abi 0x004C40C0 void(ecx,s0,s1,s2,s3:b)
void CriAdxStream_SetPosition_004C40C0(neo_CriAdxStream* self, float x, float y, float z, bool is3D);
// @abi 0x007D53B0 void(ecx,s0)
void CriAdxStream_SetPan2D_007D53B0(neo_CriAdxStream* self, int32_t angle);
// @abi 0x0041DCC6 void(ecx,s0,s1,s2)
void CriAdxStream_OpenSpeech_0041DCC6(neo_CriAdxStream* self, word_t baseIndex, int32_t line, int32_t unused);
// @abi 0x007D55B0 void(ecx,s0,s1,s2)
void CriAixStream_OpenSubStream_007D55B0(neo_CriAixStream* self, word_t container, int32_t index, int32_t isLooping);
// @abi 0x005843F0 void(ecx)
void CriStreamCleanup_005843F0(CriStream* self);

// @abi 0x004C5140 eax()
AudioOutput_t* AudioOutput_t_GetInstance_004C5140();
// @abi 0x004C5170 eax(s0)
word_t AudioOutput_t_AdjustVolume_004C5170(word_t volume);
// @abi 0x004C5180 eax(s0)
int32_t ApplySpeakerAngle_004C5180(int32_t angle);
// @abi 0x0042EB70 void()
void AudioOutput_t_DestroyInstance_0042EB70();

// @abi 0x004C5C90 void(ecx)
void cMusicManager_StopAll_004C5C90(cMusicManager* self);
// @abi 0x004C5EE0 void(ecx,s0:b)
void cMusicManager_UpdateLayerVolumes_004C5EE0(cMusicManager* self, bool onlyWhenFading);
// @abi 0x004C61F0 void(ecx,s0,s1)
void cMusicManager_SetAmbientPan_004C61F0(cMusicManager* self, int32_t index, int32_t angle);
// @abi 0x00403436 void(ecx,s0,s1:b,s2,s3)
void cMusicManager_FadeAmbientTrack_00403436(cMusicManager* self, int32_t index, bool fadeIn, int32_t volume,
                                             float duration);
// @abi 0x004C6B40 eax(ecx)
word_t cMusicManager_GetSpeechVolume_004C6B40(cMusicManager* self);
// @abi 0x004C72C0 void(ecx,s0,s1,s2,s3)
void cMusicManager_PlayMusicFile_004C72C0(cMusicManager* self, int32_t type, const char* name, int32_t isLooping,
                                          int32_t unused);

// @abi 0x004CD390 void(ecx,s0,s1,s2,s3)
void VolumeFader_t_FadeTo_004CD390(VolumeFader_t* self, float from, float to, float duration, float power);
// @abi 0x004CD3D0 al(ecx)
bool VolumeFader_t_Update_004CD3D0(VolumeFader_t* self);
// @abi 0x004CD4A0 void(ecx,s0:b)
void VolumeFader_t_SetActive_004CD4A0(VolumeFader_t* self, bool active);
// @abi 0x004CD4F0 eax(ecx,s0,s1,s2,s3)
void* VolumeFader_t_Constructor_004CD4F0(VolumeFader_t* self, float from, float to, float duration, float power);

// @abi 0x004CAAC0 void(ecx,s0,s1,s2,s3,s4,s5,s6:b)
void ScriptedStream_t_PrepareAt_004CAAC0(ScriptedStream_t* self, const char* name, int32_t volume, void* entity,
                                         const float* position, int32_t radius, int32_t a6, bool is3D);
// @abi 0x004CAF70 void(ecx)
void ScriptedStream_t_Destructor_004CAF70(ScriptedStream_t* self);
// @abi 0x004CAFA0 void(ecx)
void ScriptedStream_t_Service_004CAFA0(ScriptedStream_t* self);

// @abi 0x004B8540 void(ecx,s0)
void cAudioManager_SetSpeechStopRequested_004B8540(cAudioManager* self, int32_t index);
// @abi 0x004BE5A0 void(ecx,s0,s1)
void cAudioManager_FadeOcclusionTo_004BE5A0(cAudioManager* self, float target, float* value);
// @abi 0x004BDE50 al(s0:b,s1,s2)
uint8_t cAudioManager_ComputeVolume_004BDE50(uint8_t volume, float radius, float distance);
// @abi 0x004C61A0 st0(s0)
float GetSoundEntityDistance_004C61A0(void* entity);
// @abi 0x004D5470 st0(s0)
float GetListenerOcclusion_004D5470(const float* position);

// @abi 0x00536270 al(ecx)
uint8_t CEntitySound_IsStreamed_00536270(neo_CEntitySound* self);
// @abi 0x00536260 eax(ecx)
word_t CEntitySound_GetStreamId_00536260(neo_CEntitySound* self);
// @abi 0x00535E20 st0(ecx)
double CEntitySound_GetRadius_00535E20(neo_CEntitySound* self);
// @abi 0x00535E40 st0(ecx)
double CEntitySound_GetVolume_00535E40(neo_CEntitySound* self);
// @abi 0x00535E60 st0(ecx)
float CEntitySound_GetOcclusionIgnorance_00535E60(neo_CEntitySound* self);
// @abi 0x00535E70 st0(ecx)
float CEntitySound_GetFade_00535E70(neo_CEntitySound* self);
// @abi 0x00535E80 void(ecx,s0)
void CEntitySound_SetFade_00535E80(neo_CEntitySound* self, float fade);

// @abi 0x00401F20 al(s0:b)
bool cSampleManager_IsSampleBankLoaded_00401F20(uint8_t bank);
// @abi 0x007D5F00 al(s0:b,s1)
bool cSampleManager_LoadBankFile_007D5F00(uint8_t bank, const char* fileName);
// @abi 0x004C96C0 void(ecx,s0:b,s1:b)
void cSampleManager_LoadAudioConfig_004C96C0(cSampleManager* self, bool a1, bool a2);
// @abi 0x004CECC0 void(s0,s1)
void LoadBank_004CECC0(int32_t bank, const char* fileName);
// @abi 0x004CE990 al(s0,s1)
bool IsEventLooping_004CE990(int32_t bank, int32_t sample);

// @abi 0x007D80E0 void(s0,s1)
void AgeSnd_InitBuffers_007D80E0(int32_t numVoices, int32_t unused);
// @abi 0x007D8250 void(s0,s1,s2)
void AgeSnd_Start_007D8250(int32_t a1, int32_t unused1, int32_t unused2);
// @abi 0x004CDB00 void()
void AgeSnd_ResetMix_004CDB00();
// @abi 0x0042A3C0 void(s0)
void AgeSnd_Command1004_0042A3C0(int32_t value);
// @abi 0x0043C890 void(s0)
void AgeSnd_SetOutputMode_0043C890(int32_t mode);
// @abi 0x00432150 void(s0)
void AgeSnd_Command1013_00432150(int32_t value);
// @abi 0x004CDAE0 void()
void AgeSnd_Update_004CDAE0();
// @abi 0x004CD7F0 void(s0)
void AgeSnd_SetMasterVolume_004CD7F0(float volume);

// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B4C0 eax(ecx,s0,s1)
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);

// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDEC0 eax(s0,s1,s2)
String_t* ConcatStringCString_005FDEC0(String_t* result, const String_t* left, const char* right);
// @abi 0x005FDE90 eax(s0,s1,s2)
String_t* ConcatStringString_005FDE90(String_t* result, const String_t* left, const String_t* right);
// @abi 0x005FDF00 eax(s0,s1,s2)
String_t* ConcatCStringString_005FDF00(String_t* result, const char* left, const String_t* right);
// @abi 0x0053ABA0 void(s0)
void NormalizePathSlashes_0053ABA0(char* path);
// @abi 0x005890A0 eax(s0)
uint32_t HashStringUpper_005890A0(const char* text);
// @abi 0x007D2790 eax(s0)
String_t* GetLevelShortName_007D2790(String_t* result);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(void* self, const float* value);
// @abi 0x0056A9C0 eax(ecx)
int32_t aGEN_Array_IsAllocated_0056A9C0(cDMAudio* self);
// @abi 0x0054A770 al(s0:b)
bool CheckDiscStatus_0054A770(bool wait);
// @abi 0x004CDF10 void()
void Audio_Update_004CDF10();
// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();
// @abi 0x004E1150 void()
void NullStub_004E1150();

int32_t cMusicManager_FindStreamFile_007D5A80(cMusicManager* self, const char* name);
void cSampleManager_LoadBankInfo_004C9270(cSampleManager* self, uint8_t bank, const char* path);
}

static const float* EntityPosition(const CEntity* entity)
{
    return ((const Clump_t*)entity->clump)->rootFrame->local.m[3];
}

static int32_t FloorToInt(float value)
{
    return (int32_t)(int64_t)(float)floor(value);
}

// The product of two 0..127 volumes, as a 0..127 volume.
static int32_t CombineVolumes(int32_t a, int32_t b)
{
    float product = (float)((int64_t)a * b);
    return FloorToInt((float)(product / 127.0));
}

static void SetAdjustedVolume(void* stream, int32_t volume)
{
    AudioOutput_t_GetInstance_004C5140();
    int32_t adjusted = (int32_t)AudioOutput_t_AdjustVolume_004C5170((word_t)volume);
    CriAdxStream_SetVolume_004C3F30((neo_CriAdxStream*)stream, adjusted);
}

// What the game does each time round a loop that waits for sound data.
static void ServiceWhileWaiting()
{
    CheckDiscStatus_0054A770(false);
    Audio_Update_004CDF10();
    NullStub_004E1150();
}

// Plays a random line of the level's director for a context, on the reserved speech channel.
// Returns 1 when it started one, else -1.
// @fn 0x004C5710 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t cDMAudio_PlayDirectorSpeech_004C5710(cDMAudio* self, const float* /*position*/, int32_t context,
                                                       int32_t /*unused*/, int32_t /*unused*/)
{
    int32_t channel = self->speechChannel;
    if (channel == kNotFound || self->directorSpeechActive) {
        return kNotFound;
    }
    neo_CriAdxStream* stream = (neo_CriAdxStream*)cSpeechManager_GetInstance_004CB2A0()->streams[channel];
    if (CriAdxStream_IsPlaying_004C3E50(stream)) {
        return kNotFound;
    }

    const char* director = cSpeechManager_GetDirectorName_004CB650(cSpeechManager_GetInstance_004CB2A0())->text;
    int32_t character = cSpeechManager_FindCharacter_007D6FE0(cSpeechManager_GetInstance_004CB2A0(), director);
    if (character == kNotFound) {
        return kNotFound;
    }
    cSpeechManager_GetInstance_004CB2A0();  // the result is not used
    int32_t line = cSpeechManager_PickRandomLine_007D7750(cSpeechManager_GetInstance_004CB2A0(), character, context);
    if (line == kNotFound) {
        return kNotFound;
    }

    CriAdxStream_SetVolume_004C3F30(stream, (uint8_t)cMusicManager_GetSpeechVolume_004C6B40(&g_MusicManager_006FC1B8));
    CriAdxStream_SetPosition_004C40C0(stream, 0.0f, 0.0f, 0.0f, false);
    word_t baseIndex =
        cSpeechManager_GetCharacterBaseIndex_004CB530(cSpeechManager_GetInstance_004CB2A0(), (word_t)character);
    if (cSpeechManager_GetInstance_004CB2A0()->isLoaded) {
        CriAdxStream_OpenSpeech_0041DCC6(stream, baseIndex, line, 0);
    }
    self->directorSpeechContext = context;
    self->directorSpeechActive = true;
    return 1;
}

// Starts a prepared piece of execution audio, once its stream is ready. Kinds 1 and 2 always use the
// second stream and give up after about a hundred polls; the others wait as long as it takes.
// @fn 0x004C5A00 void(ecx,s0,s1)
extern "C" void cMusicManager_PlayExecutionAudio_004C5A00(cMusicManager* self, int32_t slot, int32_t kind)
{
    slot %= 2;
    if (kind == 1 || kind == 2) {
        if (self->executionStreams[1] == nullptr || (!self->executionPending && !self->executionPending2)) {
            return;
        }
        int32_t polls = 0;
        while (!CallThis<bool>(VFUNC(self->executionStreams[1], kStreamIsReady), self->executionStreams[1])) {
            ServiceWhileWaiting();
            if (polls++ > kMaxReadyPolls) {
                return;
            }
        }
        int32_t volume = CombineVolumes(self->executionVolume, self->speechVolume);
        SetAdjustedVolume(self->executionStreams[1], volume);
        CallThis<void>(VFUNC(self->executionStreams[1], kStreamPlay), self->executionStreams[1]);
        SetAdjustedVolume(self->executionStreams[1], volume);
        self->executionPending = false;
        self->executionPending2 = false;
        self->executionSlotBusy[1] = 0;
    } else {
        if (self->executionStreams[slot] == nullptr || self->executionSlotBusy[slot] == 0) {
            return;
        }
        while (!CallThis<bool>(VFUNC(self->executionStreams[slot], kStreamIsReady), self->executionStreams[slot])) {
            ServiceWhileWaiting();
        }
        int32_t volume = CombineVolumes(self->executionVolume, self->speechVolume);
        SetAdjustedVolume(self->executionStreams[slot], volume);
        CallThis<void>(VFUNC(self->executionStreams[slot], kStreamPlay), self->executionStreams[slot]);
        SetAdjustedVolume(self->executionStreams[slot], volume);
        self->executionSlotBusy[0] = 0;
        self->executionStarted = false;
        self->executionSlotBusy[1] = 0;
    }
}

// Fades the ambient tracks out, or silences them at once when the duration is 0. While a fade is
// running further calls only check whether it has finished.
// @fn 0x004C6290 void(ecx,s0)
extern "C" void cMusicManager_FadeOutAmbientTracks_004C6290(cMusicManager* self, float duration)
{
    if (duration == 0.0f) {
        for (int32_t i = 0; i < kNumAmbientTracks; i++) {
            VolumeFader_t_FadeTo_004CD390((VolumeFader_t*)self->ambientFaders[i], 0.0f, 0.0f, 0.0f, 1.0f);
            VolumeFader_t_Update_004CD3D0((VolumeFader_t*)self->ambientFaders[i]);
        }
    } else if (!g_AmbientFadingOut_006FC2D8) {
        g_AmbientFadingOut_006FC2D8 = true;
        for (int32_t i = 0; i < kNumAmbientTracks; i++) {
            VolumeFader_t* fader = (VolumeFader_t*)self->ambientFaders[i];
            VolumeFader_t_FadeTo_004CD390(fader, fader->value, 0.0f, duration, 1.0f);
        }
    } else if (((VolumeFader_t*)self->ambientFaders[0])->progress == 1.0f) {
        g_AmbientFadingOut_006FC2D8 = false;
    }
}

// Mixes two ambient tracks: blend 0 is all "from", 1 is all "to". Either may be -1 for none.
// The louder one becomes the current track.
// @fn 0x004C63A0 void(ecx,s0,s1,s2,s3)
extern "C" void cMusicManager_CrossfadeAmbientTracks_004C63A0(cMusicManager* self, int32_t from, int32_t to, float blend,
                                                             float duration)
{
    if (from != kNotFound) {
        int32_t index = from - kFirstAmbientTrack;
        int32_t fullVolume = AT(int32_t, &self->ambientVolumes[index], 0);
        int32_t volume = (int32_t)(int64_t)((1.0 - blend) * fullVolume);
        cMusicManager_FadeAmbientTrack_00403436(self, index, true, volume, duration);
        cMusicManager_SetAmbientPan_004C61F0(self, index, AT(int32_t, &self->ambientPans[index], 0));
        if (blend < 0.5f) {
            self->currentAmbientTrack = from;
        }
    }
    if (to != kNotFound) {
        int32_t index = to - kFirstAmbientTrack;
        int32_t fullVolume = AT(int32_t, &self->ambientVolumes[index], 0);
        int32_t volume = (int32_t)(int64_t)((double)blend * fullVolume);
        cMusicManager_FadeAmbientTrack_00403436(self, index, true, volume, duration);
        cMusicManager_SetAmbientPan_004C61F0(self, index, AT(int32_t, &self->ambientPans[index], 0));
        if (blend >= 0.5f) {
            self->currentAmbientTrack = to;
        }
    }
}

// Moves a volume towards its target by at most one step.
static int32_t StepVolume(int32_t current, int32_t target)
{
    if (current > target) {
        current -= kVolumeStep;
        return current > target ? current : target;
    }
    current += kVolumeStep;
    return current < target ? current : target;
}

// Moves the music and speech volumes towards master volume times fade, and applies them.
// @fn 0x007D5780 void(ecx)
extern "C" void cMusicManager_UpdateVolumes_007D5780(cMusicManager* self)
{
    const uint32_t unit = kMaxVolume * kMaxVolume;
    const cSampleManager* samples = &g_SampleManager_006FC2E0;
    int32_t musicTarget =
        (int32_t)((uint32_t)samples->musicFadeVolume * samples->musicMasterVolume * unit / (unit * kMaxVolume));
    int32_t speechTarget =
        (int32_t)((uint32_t)samples->effectsFadeVolume * samples->effectsMasterVolume * unit / (unit * kMaxVolume));

    bool changed = false;
    if (self->musicVolume != musicTarget) {
        self->musicVolume = StepVolume(self->musicVolume, musicTarget);
        changed = true;
    }
    if (self->speechVolume != speechTarget) {
        self->speechVolume = StepVolume(self->speechVolume, speechTarget);
        changed = true;
    }
    if (changed || AT(int32_t, self, 0x80) != 0 || !self->speechOccludedWhenFacingAway) {
        cMusicManager_UpdateLayerVolumes_004C5EE0(self, false);
    }
}

// Prepares one of the two scripted streams, on an entity or at a position. A ped as the source
// becomes the scripted speaker. Does nothing while the death music plays.
// @fn 0x007D58A0 void(ecx,s0,s1,s2,s3,s4,s5,s6:b)
extern "C" void cMusicManager_PrepareScriptedStream_007D58A0(cMusicManager* self, const char* name, int32_t volume,
                                                            CEntity* entity, const float* position, int32_t radius,
                                                            int32_t a6, bool useStreamB)
{
    if (self->deathMusicPlaying) {
        return;
    }
    void** stream = useStreamB ? &self->scriptedStreamB : &self->scriptedStreamA;
    ScriptedStream_t_PrepareAt_004CAAC0((ScriptedStream_t*)*stream, name, volume, entity, position, radius, a6, true);
    if (entity != nullptr && (entity->classFlags & 7) == 7) {
        word_t speakerStream = (word_t)*stream;
        cSpeechManager_SetScriptedSpeaker_004CB6C0(cSpeechManager_GetInstance_004CB2A0(), (word_t)entity, speakerStream);
    }
}

// Number of a stream in the level's stream file, counted from 1, or -1. An .adx name is looked up as .fsb.
// @fn 0x007D5A80 eax(ecx,s0)
extern "C" int32_t cMusicManager_FindStreamFile_007D5A80(cMusicManager* self, const char* name)
{
    char fsbName[1024];
    if (strstr(name, ".adx") != nullptr || strstr(name, ".ADX") != nullptr) {
        memcpy(fsbName, name, strlen(name) + 1);
        // The first dot of the whole path, not the one strstr found.
        memcpy(strchr(fsbName, '.'), ".fsb", 5);
        name = fsbName;
    }
    uint32_t hash = HashStringUpper_005890A0(name);
    const StreamTagsRecord* records = (const StreamTagsRecord*)self->streamTags;
    for (int32_t i = 0; i < self->numStreamTags; i++) {
        if (records[i].nameHash == hash) {
            return i + 1;
        }
    }
    return kNotFound;
}

static void DeleteFader(void*& fader)
{
    if (fader != nullptr) {
        NullStub_004E1150();  // the fader's empty destructor
        Mem_Free_00580EF0(fader);
        fader = nullptr;
    }
}

static void DeleteStream(void*& stream)
{
    if (stream != nullptr) {
        CallThis<void>(VFUNC(stream, kStreamDelete), stream, (int32_t)1);
        stream = nullptr;
    }
}

static void DeleteScriptedStream(void*& stream)
{
    if (stream != nullptr) {
        ScriptedStream_t_Destructor_004CAF70((ScriptedStream_t*)stream);
        Mem_Free_00580EF0(stream);
        stream = nullptr;
    }
}

// Stops the music and frees everything Initialise made.
// @fn 0x004C7050 void(ecx)
extern "C" void cMusicManager_Terminate_004C7050(cMusicManager* self)
{
    cMusicManager_StopAll_004C5C90(self);
    for (int32_t i = 0; i < kNumMoods; i++) {
        DeleteFader(self->moodFaders[i]);
    }
    for (int32_t i = 0; i < kNumAmbientTracks; i++) {
        DeleteFader(self->ambientFaders[i]);
    }
    DeleteFader(self->deathFader);
    DeleteFader(self->musicFader);
    DeleteStream(self->layeredStream);
    DeleteStream(self->musicStream);
    DeleteStream(self->scriptedStream);
    for (int32_t i = 0; i < 2; i++) {
        DeleteStream(self->executionStreams[i]);
    }
    DeleteScriptedStream(self->scriptedStreamA);
    DeleteScriptedStream(self->scriptedStreamB);
    cSpeechManager_DestroyInstance_007D7950();
    AudioOutput_t_GetInstance_004C5140();
    NullStub_004E1150();
    AudioOutput_t_DestroyInstance_0042EB70();
    self->isInitialised = 0;
}

// Opens the level's layered music, from the level's stream file if there is one.
// @fn 0x004C71B0 void(ecx,s0)
extern "C" void cMusicManager_LoadLayeredMusic_004C71B0(cMusicManager* self, int32_t /*unused*/)
{
    String_t levelName;
    String_t folder;
    String_t levelFolder;
    String_t path;
    String_t nameInFile;

    GetLevelShortName_007D2790(&levelName);
    String_t* left = ConcatStringCString_005FDEC0(&folder, &g_AudioFolder_006EE900, "MUSIC/");
    left = ConcatStringString_005FDE90(&levelFolder, left, &levelName);
    ConcatStringCString_005FDEC0(&path, left, "/streams");
    String_t_Dtor_005FDB40(&levelFolder);
    String_t_Dtor_005FDB40(&folder);

    left = ConcatCStringString_005FDF00(&folder, "MUSIC/", &levelName);
    ConcatStringCString_005FDEC0(&nameInFile, left, "/streams");
    String_t_Dtor_005FDB40(&folder);

    NormalizePathSlashes_0053ABA0(path.text);
    if (self->hasLevelStreamFile) {
        int32_t index = cMusicManager_FindStreamFile_007D5A80(self, nameInFile.text);
        if (index != kNotFound) {
            word_t container = (word_t)AT(int32_t, self->levelStreamFile, 0x4);
            CriAixStream_OpenSubStream_007D55B0((neo_CriAixStream*)self->layeredStream, container, index, 1);
        }
    } else {
        CallThis<void>(VFUNC(self->layeredStream, kStreamOpen), self->layeredStream, (const char*)path.text, (int32_t)1);
    }
    self->layeredLoaded = true;

    String_t_Dtor_005FDB40(&nameInFile);
    String_t_Dtor_005FDB40(&path);
    String_t_Dtor_005FDB40(&levelName);
}

// Front end music: normally keeps MAIN playing. For the credits it fades the music out a minute
// after the start time, then plays CREDITS.
// @fn 0x004C7560 void(ecx)
extern "C" void cMusicManager_UpdateFrontendMusic_004C7560(cMusicManager* self)
{
    if (self->creditsPending) {
        if (self->creditsFadePending != 0) {
            float seconds = (float)(Clock_t_GetElapsedMs_004B1840() / 1000.0);
            float fadeStart = (float)(AT(uint32_t, self, 0x7C) + 60.0);  // +7C: start time in seconds
            if (fadeStart < seconds) {
                VolumeFader_t* fader = (VolumeFader_t*)self->musicFader;
                self->creditsFadePending = 0;
                self->creditsFading = 1;
                VolumeFader_t_FadeTo_004CD390(fader, fader->value, 0.0f, 15.0f, 1.0f);
                return;
            }
        }
        if (self->creditsFading != 0 && ((VolumeFader_t*)self->musicFader)->progress == 1.0f) {
            self->creditsFading = 0;
            cMusicManager_StopAll_004C5C90(self);
            cMusicManager_PlayMusicFile_004C72C0(self, kMusicFileFrontend, "CREDITS", 1, 0);
            VolumeFader_t_FadeTo_004CD390((VolumeFader_t*)self->musicFader, 0.0f, 30.0f, 5.0f, 1.0f);
            self->musicFinished = true;
            self->creditsPending = false;
            self->restoreCountdown = 3;
        }
    } else if (!self->musicFinished && self->musicStream != nullptr &&
               !CallThis<bool>(VFUNC(self->musicStream, kStreamIsPlaying), self->musicStream) && !self->levelEndPlaying &&
               aGEN_Array_IsAllocated_0056A9C0(&g_DMAudio_00696ED8) == 0) {
        cMusicManager_StopAll_004C5C90(self);
        cMusicManager_PlayMusicFile_004C72C0(self, kMusicFileFrontend, "MAIN", 1, 0);
        VolumeFader_t_FadeTo_004CD390((VolumeFader_t*)self->musicFader, 0.0f, 30.0f, 1.0f, 1.0f);
        self->restoreCountdown = 3;
    }
}

// Frees the level's subtitle tag table and closes its stream file.
// @fn 0x007D5CA0 void(ecx)
extern "C" void cMusicManager_FreeStreamTags_007D5CA0(cMusicManager* self)
{
    for (int32_t i = 0; i < self->numStreamTags; i++) {
        SubtitleTag* tags = ((StreamTagsRecord*)self->streamTags)[i].tags;
        if (tags != nullptr) {
            uint8_t* block = (uint8_t*)tags - sizeof(int32_t);
            for (int32_t j = AT(int32_t, block, 0) - 1; j >= 0; j--) {
                String_t_Dtor_005FDB40(&tags[j].text);
            }
            Mem_Free_00580EF0(block);
            ((StreamTagsRecord*)self->streamTags)[i].tags = nullptr;
            ((StreamTagsRecord*)self->streamTags)[i].numTags = 0;
        }
    }
    Mem_Free_00580EF0(self->streamTags);
    CriStream* streamFile = (CriStream*)self->levelStreamFile;
    self->streamTags = nullptr;
    if (streamFile != nullptr) {
        CriStreamCleanup_005843F0(streamFile);
        Mem_Free_00580EF0(streamFile);
    }
    self->levelStreamFile = nullptr;
    self->numStreamTags = 0;
    AT(bool, self, 0x0) = false;  // the tags are loaded
    self->hasLevelStreamFile = false;
}

// Takes over those music settings that are not -1.
// @fn 0x004C8370 void(ecx,s0)
extern "C" void MusicSettings_t_MergeFrom_004C8370(cMusicManager* self, const MusicSettings_t* from)
{
    MusicSettings_t* settings = (MusicSettings_t*)self->settings;
    for (int32_t mood = 0; mood < kNumMoods; mood++) {
        if (from->volume[mood] != -1) {
            settings->volume[mood] = from->volume[mood];
        }
        if (from->fadeInTime[mood] != -1.0f) {
            settings->fadeInTime[mood] = from->fadeInTime[mood];
        }
        if (from->fadeOutTime[mood] != -1.0f) {
            settings->fadeOutTime[mood] = from->fadeOutTime[mood];
        }
    }
    if (from->deathVolume != -1) {
        settings->deathVolume = from->deathVolume;
    }
    if (from->deathFadeTime != -1.0f) {
        settings->deathFadeTime = from->deathFadeTime;
    }
    if (from->levelEndVolume != -1) {
        settings->levelEndVolume = from->levelEndVolume;
    }
}

// Steps the global iterator over the list the sound entities are in; null at the end.
static CEntity* NextListedEntity()
{
    PtrListNode_t* node = g_NextSoundEntity_007575F8;
    if (node == nullptr) {
        return nullptr;
    }
    CEntity* entity = (CEntity*)node->data;
    g_NextSoundEntity_007575F8 = node->next;
    return entity;
}

// Finds the streamed sound entity nearest to the listener and, if the listener is within its
// radius, sets the volume of its ambient track by distance and occlusion.
// @fn 0x004C8470 void(ecx)
extern "C" void cMusicManager_UpdateAmbientEntityOcclusion_004C8470(cMusicManager* self)
{
    float nearestDistance = 1000.0f;
    neo_CEntitySound* nearest = nullptr;

    g_NextSoundEntity_007575F8 = g_WorldEntityList_007575F0;
    for (CEntity* entity = NextListedEntity(); entity != nullptr; entity = NextListedEntity()) {
        if (entity->classFlags == kClassEntitySound && CEntitySound_IsStreamed_00536270((neo_CEntitySound*)entity)) {
            float distance = GetSoundEntityDistance_004C61A0(entity);
            if (nearestDistance > distance) {
                nearestDistance = distance;
                nearest = (neo_CEntitySound*)entity;
            }
        }
    }
    if (nearest == nullptr) {
        return;
    }
    int32_t streamId = (int32_t)CEntitySound_GetStreamId_00536260(nearest);
    if (streamId == 0) {
        return;
    }
    if (!(CEntitySound_GetRadius_00535E20(nearest) > nearestDistance)) {
        return;
    }

    float occlusion = GetListenerOcclusion_004D5470(EntityPosition(nearest));
    float ignorance = CEntitySound_GetOcclusionIgnorance_00535E60(nearest);
    float fade = CEntitySound_GetFade_00535E70(nearest);
    float target = (float)((1.0 - ignorance) * (1.0 - occlusion) + occlusion);
    cAudioManager_FadeOcclusionTo_004BE5A0(&g_AudioManager_006EE908, target, &fade);
    CEntitySound_SetFade_00535E80(nearest, fade);

    int32_t fullVolume = (int32_t)CEntitySound_GetVolume_00535E40(nearest);
    float radius = (float)CEntitySound_GetRadius_00535E20(nearest);
    uint8_t distanceVolume = cAudioManager_ComputeVolume_004BDE50((uint8_t)fullVolume, radius, nearestDistance);
    int32_t volume = FloorToInt((float)((double)distanceVolume * fade));

    int32_t index = streamId - 1;  // stream ids 1..3 are the ambient tracks
    if (((VolumeFader_t*)self->ambientFaders[index])->isActive) {
        return;
    }
    if (volume > 0) {
        cMusicManager_FadeAmbientTrack_00403436(self, index, true, volume, 0.0f);
    } else {
        cMusicManager_FadeAmbientTrack_00403436(self, index, false, 0, 0.0f);
    }
    cMusicManager_SetAmbientPan_004C61F0(self, index, 0);
}

// Reads a sound bank's table of samples from its .INI file. INFO has NUM_SOUNDS; in every other
// section each key is a sample's name and its first number the sample's index.
// @fn 0x004C9270 void(ecx,s0:b,s1)
extern "C" void cSampleManager_LoadBankInfo_004C9270(cSampleManager* self, uint8_t bank, const char* path)
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;
    self->bankInfo[bank] = nullptr;
    self->bankInfoCount[bank] = 0;

    String_t pathString;
    String_t_String_t_005FDE50(&pathString, path);
    bool opened = CIniFileHandler_Open_0053BDE0(ini, &pathString, 0);
    String_t_Dtor_005FDB40(&pathString);
    if (!opened) {
        return;
    }

    String_t section;
    String_t key;
    String_t_String_t_005FDDF0(&section, 256);
    String_t_String_t_005FDDF0(&key, 256);
    int32_t numSounds = -1;
    float sampleIndex;  // the original does not clear these two either
    float unusedNumber;
    while (CIniFileHandler_ReadSectionHeader_0053B0A0(ini, &section)) {
        if (String_t_Equals_005FDA80(&section, "INFO")) {
            while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
                if (String_t_Equals_005FDA80(&key, "NUM_SOUNDS")) {
                    CIniFileHandler_ReadInt_0053B6D0(ini, &numSounds);
                }
            }
        } else if (numSounds > 0) {
            uint64_t size = (uint64_t)numSounds * sizeof(tSampleInfo);
            tSampleInfo* samples = (tSampleInfo*)Mem_Alloc_00580ED0(size > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)size);
            // Nothing stops the file from listing more samples than NUM_SOUNDS, or longer names.
            tSampleInfo* sample = samples;
            while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
                strncpy(sample->name, key.text, strlen(key.text) + 1);
                sample->name[sizeof(sample->name) - 1] = '\0';
                sample->nameHash = HashStringUpper_005890A0(sample->name);
                CIniFileHandler_ReadFloat2_0053B4C0(ini, &sampleIndex, &unusedNumber);
                sample->index = (int32_t)(int64_t)sampleIndex;
                sample->isLooping = IsEventLooping_004CE990(bank, sample->index);
                sample->volume = kMaxVolume;
                sample->radius = 40;
                sample++;
            }
            self->bankInfo[bank] = samples;
            self->bankInfoCount[bank] = numSounds;
        }
    }
    CIniFileHandler_Close_0053AFA0(ini);
    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
}

// Whether a mission sample can be played at once: true for eight fixed samples. For the others the
// original also looks through the four ids at +34..+40, but answers false either way.
// @fn 0x004C94E0 al(ecx,s0)
extern "C" bool cSampleManager_GetMissionSampleStatus_004C94E0(cSampleManager* /*self*/, uint32_t sample)
{
    switch (sample) {
    case 0x23:
    case 0x3466:
    case 0x34A3:
    case 0x34C5:
    case 0x34EE:
    case 0x352B:
    case 0x354D:
    case 0x35B2:
        return true;
    default:
        return false;
    }
}

// Makes the paths of a bank's sound file (SFX/name) and of its .INI file.
static void BuildBankPaths(const char* const* bankName, String_t* bankPath, String_t* iniPath)
{
    String_t prefix;
    const char* name = *bankName;
    ConcatStringCString_005FDEC0(bankPath, String_t_String_t_005FDE50(&prefix, "SFX/"), name);
    String_t_Dtor_005FDB40(&prefix);

    String_t folder;
    String_t pathWithoutExtension;
    name = *bankName;
    String_t* left = ConcatStringCString_005FDEC0(&folder, &g_AudioFolder_006EE900, "SFX/");
    left = ConcatStringCString_005FDEC0(&pathWithoutExtension, left, name);
    ConcatStringCString_005FDEC0(iniPath, left, ".INI");
    String_t_Dtor_005FDB40(&pathWithoutExtension);
    String_t_Dtor_005FDB40(&folder);

    NormalizePathSlashes_0053ABA0(bankPath->text);
    NormalizePathSlashes_0053ABA0(iniPath->text);
}

// Loads the bank of execution sounds unless it is there already.
// @fn 0x0042B410 void(ecx)
extern "C" void cSampleManager_LoadExecuteBank_0042B410(cSampleManager* self)
{
    if (cSampleManager_IsSampleBankLoaded_00401F20(kExecuteBank)) {
        return;
    }
    String_t bankPath;
    String_t iniPath;
    BuildBankPaths(&g_BankNames_00696F14[kExecuteBank], &bankPath, &iniPath);

    char fileName[256];
    strncpy(fileName, bankPath.text, sizeof(fileName));
    LoadBank_004CECC0(kExecuteBank, fileName);
    cSampleManager_LoadBankInfo_004C9270(self, kExecuteBank, iniPath.text);
    String_t_Dtor_005FDB40(&iniPath);
    String_t_Dtor_005FDB40(&bankPath);
}

// Starts the sound driver, loads the banks every level needs and clears the channels.
// @fn 0x004CA2B0 eax(ecx)
extern "C" int32_t cSampleManager_Initialise_004CA2B0(cSampleManager* self)
{
    self->effectsFadeVolume = kMaxVolume;
    self->musicFadeVolume = kMaxVolume;
    AgeSnd_InitBuffers_007D80E0(kNumChannels, 0);
    AgeSnd_Start_007D8250(0, 0, 1);
    AgeSnd_ResetMix_004CDB00();
    AgeSnd_Command1004_0042A3C0(0);
    AgeSnd_SetOutputMode_0043C890(0);
    AgeSnd_Command1013_00432150(0x1D);
    NullStub_004E1150();
    AgeSnd_Update_004CDAE0();
    AgeSnd_SetMasterVolume_004CD7F0(1.0f);

    for (int32_t bank = 0; bank < kNumBanks; bank++) {
        if (strcmp(g_BankNames_00696F14[bank], "UNUSED") == 0 || g_BankSkippedAtStart_00696F38[bank]) {
            continue;
        }
        String_t bankPath;
        String_t iniPath;
        BuildBankPaths(&g_BankNames_00696F14[bank], &bankPath, &iniPath);
        cSampleManager_LoadBankFile_007D5F00((uint8_t)bank, bankPath.text);
        while (!cSampleManager_IsSampleBankLoaded_00401F20((uint8_t)bank)) {
            AgeSnd_Update_004CDAE0();
            CheckDiscStatus_0054A770(false);
            NullStub_004E1150();
        }
        cSampleManager_LoadBankInfo_004C9270(self, (uint8_t)bank, iniPath.text);
        String_t_Dtor_005FDB40(&iniPath);
        String_t_Dtor_005FDB40(&bankPath);
    }
    cSampleManager_LoadAudioConfig_004C96C0(self, true, false);

    for (int32_t i = 0; i < kNumChannels; i++) {
        self->channelSample[i] = 0;
        self->channelVoice[i] = nullptr;
        self->channelVolume[i] = 0;
        self->channelPitch[i] = 0.0f;
        self->channelPan[i] = 0;
    }
    AT(bool, self, 0x4) = true;  // initialised
    return 1;
}

// Plays the prepared stream on an entity, at a position, or in 2D when both are null. Waits until
// the stream is ready. Returns false if nothing was prepared or the volume is above 127.
// @fn 0x004CA890 al(ecx,s0,s1,s2,s3)
extern "C" bool ScriptedStream_t_Play_004CA890(ScriptedStream_t* self, int32_t volume, CEntity* entity,
                                               const float* position, int32_t radius)
{
    // The header has the names of +C (is playing) and +D (is prepared) the wrong way round.
    bool& isPlaying = AT(bool, self, 0xC);
    bool& isPrepared = AT(bool, self, 0xD);
    if (!isPrepared || (uint32_t)volume > kMaxVolume) {
        return false;
    }

    self->volume = volume;
    self->radius = radius;
    self->positionMode = kPositionNone;
    if (entity != nullptr) {
        self->positionMode = kPositionFromEntity;
        self->entity = entity;
        if ((entity->classFlags & 0x1F) == 0x1F) {
            cAudioManager_SetSpeechStopRequested_004B8540(&g_AudioManager_006EE908, entity->soundEntityId);
        }
        const float* at = EntityPosition(entity);
        CriAdxStream_SetPosition_004C40C0((neo_CriAdxStream*)self->stream, at[0], at[1], at[2], true);
        CriAdxStream_SetMinMaxDistance_004C4050((neo_CriAdxStream*)self->stream, 1.0f, (float)radius);
    } else if (position != nullptr) {
        self->positionMode = kPositionFixed;
        Vec4_t_Set_00414BF0(self->position, position);
        CriAdxStream_SetPosition_004C40C0((neo_CriAdxStream*)self->stream, position[0], position[1], position[2], true);
        CriAdxStream_SetMinMaxDistance_004C4050((neo_CriAdxStream*)self->stream, 1.0f, (float)radius);
    }

    while (!CallThis<bool>(VFUNC(self->stream, kStreamIsReady), self->stream)) {
        ServiceWhileWaiting();
    }
    if (self->positionMode == kPositionNone) {
        int32_t speechVolume = (int32_t)cMusicManager_GetSpeechVolume_004C6B40(&g_MusicManager_006FC1B8);
        SetAdjustedVolume(self->stream, CombineVolumes(speechVolume, volume));
        AudioOutput_t_GetInstance_004C5140();
        CriAdxStream_SetPan2D_007D53B0((neo_CriAdxStream*)self->stream, ApplySpeakerAngle_004C5180(0));
        CriAdxStream_SetPosition_004C40C0((neo_CriAdxStream*)self->stream, 0.0f, 0.0f, 0.0f, false);
    }
    CallThis<void>(VFUNC(self->stream, kStreamPlay), self->stream);

    self->useOcclusion = true;
    VolumeFader_t_FadeTo_004CD390((VolumeFader_t*)self->fader, 0.0f, 0.0f, 0.0f, 1.0f);
    self->firstUpdate = true;
    ScriptedStream_t_Service_004CAFA0(self);
    isPlaying = true;
    isPrepared = false;
    return true;
}

// @fn 0x004CB1D0 eax(ecx,s0)
extern "C" ScriptedStream_t* ScriptedStream_t_Constructor_004CB1D0(ScriptedStream_t* self, neo_CriAdxStream* stream)
{
    String_t_String_t_005FDE50((String_t*)self, "");  // the name
    self->stream = stream;
    AT(bool, self, 0xC) = false;  // is playing
    AT(bool, self, 0xD) = false;  // is prepared
    AT(uint8_t, self, 0xE) = 0;
    self->isPending = false;
    self->pendingVolume = kMaxVolume;
    self->pendingRadius = 40;
    self->pendingEntity = nullptr;
    for (int32_t i = 0; i < 4; i++) {
        self->pendingPosition[i] = 0.0f;
        self->position[i] = 0.0f;
    }
    self->hasPendingPosition = false;
    self->occlusion = 0.0f;
    self->useOcclusion = true;
    self->currentVolume = 0;
    self->firstUpdate = true;
    self->numSubtitleTags = 0;
    self->currentTag = -1;

    void* fader = Mem_Alloc_00580ED0(sizeof(VolumeFader_t));
    if (fader != nullptr) {
        fader = VolumeFader_t_Constructor_004CD4F0((VolumeFader_t*)fader, 0.0f, 127.0f, 1.0f, 1.0f);
    }
    self->fader = fader;
    VolumeFader_t_SetActive_004CD4A0((VolumeFader_t*)fader, false);

    self->positionMode = kPositionNone;
    self->entity = nullptr;
    self->volume = 0;
    self->radius = 0;
    for (int32_t i = 0; i < 4; i++) {
        self->position[i] = 0.0f;
    }
    return self;
}
