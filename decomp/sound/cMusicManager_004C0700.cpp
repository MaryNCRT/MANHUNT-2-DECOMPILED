// The big sound start-up pieces: constructors of the audio manager and the sample manager, and
// the music manager's streams, volumes, music files, level tables and choice of mood. Also the
// loading of a level's own sound banks.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AmbientStreamManager_t.h"
#include "mh2/classes/AudioOutput_t.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/MusicSettings_t.h"
#include "mh2/classes/ScriptedStream_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/VolumeFader_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/neo_CriAdxStream.h"
#include "mh2/classes/neo_CriAixStream.h"
#include "mh2/classes/tAudioEntity.h"
#include "mh2/classes/tSound.h"

struct AnimSoundQueue_t;
struct EnvSoundQueue_t;
struct ScriptSoundQueue_t;
struct cAudioCollisionManager;

struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

// One timed subtitle of a stream. The arrays are preceded by their element count.
struct SubtitleTag {
    String_t text;
    int32_t startTime;
    int32_t endTime;
    bool isUsed;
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

// One of the sample manager's 34 slots from +178 on; only the event is known.
struct SampleEventSlot {
    uint8_t unk_0[0x10];
    void* event;
};
MH2_SIZE(SampleEventSlot, 0x14);

// Byte offsets in the vtable CriAdxStream and CriAixStream share.
enum {
    kStreamStop = 0x08,
    kStreamIsPlaying = 0x20,
};

// Byte offsets in the vtable of a file.
enum {
    kFileRead = 0x0C,
    kFileClose = 0x18,
};

enum { kMusicFileFrontend = 0, kMusicFileDeath = 1, kMusicFileLevelEnd = 2 };
enum { kMusicModeFrontend = 0, kMusicModeLevel = 1, kMusicModeNone = 4 };
enum {
    kMoodWandering = 0,
    kMoodInvestigate = 1,
    kMoodChase = 2,
    kMoodCombat = 3,
    kNumMoods = 4,
    kMoodNone = 5,
};
enum { kFirstAmbientLayer = 4, kNumAmbientTracks = 3, kFirstAmbientTrack = 5, kNumLayers = 7 };
enum { kNumExecutionStreams = 2 };
enum { kNumSounds = 64, kNumAudioEntities = 230 };
enum { kSampleNone = 0x35E3, kEntityNone = 0xE6 };
enum { kNumProbeRows = 4, kProbesPerRow = 20, kNumProbesCleared = 10 };
enum { kMaxTagsPerStream = 32 };
enum { kNumSampleEvents = 34, kNumSampleIds = 66, kNumBanks = 9 };
enum { kLevelWeaponsBank = 7, kLevelBank = 8 };
enum { kFrontendInGame = 2, kOutcomePlaying = 5, kGamePlaying = 1 };
enum { kMaxVolume = 0x7F };

constexpr int32_t kMoodHoldFrames = 90;
constexpr int32_t kShortNameLength = 6;
constexpr float kEmptyHeight = -1000.0f;  // y of a position that is not in use

extern "C" {
extern String_t g_AudioFolder_006EE900;
extern cAudioManager g_AudioManager_006EE908;
extern LevelName g_LevelNames_006EBF90[];
extern int32_t g_LevelNumber_006ECBA0;
extern CPlayer* g_Player_00789490;
extern cAI_Manager_t g_AiManager_006E5F78;
extern int32_t g_LevelOutcome_006D3830;
extern int32_t g_GameState_006D3834;
extern int32_t g_Unknown_0075B0F4;  // blocks menu input while set
extern bool g_Unknown_0076E5B3;     // like g_Paused, stops the game clock
extern int32_t g_InvestigateFrames_006FC1AC;
extern int32_t g_ChaseFrames_006FC1B0;
extern uint8_t g_0076F5F8;
extern uint8_t g_0076F5F9;
extern uint8_t g_0076F5FA;
extern uint8_t g_0076F5FB;
extern uint8_t g_0076F5FC;
extern uint8_t g_Unknown_0076F4BC;
extern uint8_t g_CameraPathActive_00789794;
extern uint8_t g_CameraPathActive2_00789795;
extern int32_t g_CurrentPreset_007897F0;
extern int32_t g_Unknown_0075B234;

void* imp_CreateEventW(void* attributes, int32_t manualReset, int32_t initialState, const void* name);

// @abi 0x004BEA10 eax(ecx)
cAudioCollisionManager* cAudioCollisionManager_Constructor_004BEA10(cAudioCollisionManager* self);
// @abi 0x004BF0A0 eax(ecx)
ScriptSoundQueue_t* ScriptSoundQueue_t_Constructor_004BF0A0(ScriptSoundQueue_t* self);
// @abi 0x004BF110 eax(ecx)
AnimSoundQueue_t* AnimSoundQueue_t_Constructor_004BF110(AnimSoundQueue_t* self);
// @abi 0x004BF170 eax(ecx)
EnvSoundQueue_t* EnvSoundQueue_t_Constructor_004BF170(EnvSoundQueue_t* self);
// @abi 0x004BE320 void(ecx)
void cAudioManager_ClearRequestedQueue_004BE320(cAudioManager* self);
// @abi 0x004BE380 void(ecx)
void cAudioManager_ClearActiveHandles_004BE380(cAudioManager* self);
// @abi 0x004C0500 void(ecx)
void cAudioManager_ClearActiveSamples_004C0500(cAudioManager* self);
// @abi 0x00426E70 void(ecx)
void cAudioManager_GenerateIntegerRandomNumberTable_00426E70(cAudioManager* self);
// @abi 0x004BE460 void(s0)
void HandleInit_004BE460(uint32_t* handle);
// @abi 0x004B8630 void(s0,s1)
void SetAllSpeechContextSettings_004B8630(int32_t volume, float radius);

// @abi 0x004CD4F0 eax(ecx,s0,s1,s2,s3)
void* VolumeFader_t_Constructor_004CD4F0(VolumeFader_t* self, float from, float to, float duration, float power);
// @abi 0x004CD3D0 al(ecx)
bool VolumeFader_t_Update_004CD3D0(VolumeFader_t* self);
// @abi 0x004CD4A0 void(ecx,s0:b)
void VolumeFader_t_SetActive_004CD4A0(VolumeFader_t* self, bool active);
// @abi 0x004CD4C0 void(ecx)
void VolumeFader_t_Restart_004CD4C0(VolumeFader_t* self);

// @abi 0x004AE7C0 eax()
AudioOutput_t* AudioOutput_t_CreateInstance_004AE7C0();
// @abi 0x004C5140 eax()
AudioOutput_t* AudioOutput_t_GetInstance_004C5140();
// @abi 0x004C5160 void(ecx)
void AudioOutput_t_Init_004C5160(AudioOutput_t* self);
// @abi 0x004C5170 eax(s0)
word_t AudioOutput_t_AdjustVolume_004C5170(word_t volume);

// @abi 0x004C4F00 eax(ecx,s0)
neo_CriAixStream* CriAixStream_Constructor_004C4F00(neo_CriAixStream* self, uint32_t numTracks);
// @abi 0x004C4E30 void(ecx,s0,s1)
void CriAixStream_SetTrackVolume_004C4E30(neo_CriAixStream* self, int32_t track, int32_t volume);
// @abi 0x004C4950 eax(ecx,s0,s1:b,s2:b)
neo_CriAdxStream* CriAdxStream_Constructor_004C4950(neo_CriAdxStream* self, const char* containerName, bool is3D,
                                                    bool hasSecondContainer);
// @abi 0x004C3F30 void(ecx,s0)
void CriAdxStream_SetVolume_004C3F30(neo_CriAdxStream* self, int32_t volume);
// @abi 0x007D53B0 void(ecx,s0)
void CriAdxStream_SetPan2D_007D53B0(neo_CriAdxStream* self, int32_t angle);
// @abi 0x004C40C0 void(ecx,s0,s1,s2,s3:b)
void CriAdxStream_SetPosition_004C40C0(neo_CriAdxStream* self, float x, float y, float z, bool is3D);
// @abi 0x004C42F0 void(ecx,s0,s1:b)
void CriAdxStream_OpenFileWithInfo_004C42F0(neo_CriAdxStream* self, const char* path, uint8_t isLooping);
// @abi 0x004CB1D0 eax(ecx,s0)
ScriptedStream_t* ScriptedStream_t_Constructor_004CB1D0(ScriptedStream_t* self, neo_CriAdxStream* stream);
// @abi 0x004CAFA0 void(ecx)
void ScriptedStream_t_Service_004CAFA0(ScriptedStream_t* self);
// @abi 0x007D7900 eax()
cSpeechManager* cSpeechManager_CreateInstance_007D7900();
// @abi 0x007D2B60 eax()
AmbientStreamManager_t* AmbientStreamManager_t_GetInstance_007D2B60();
// @abi 0x004B27A0 void(ecx)
void AmbientStreamManager_t_Update_004B27A0(AmbientStreamManager_t* self);

// @abi 0x004C6C80 void(ecx)
void MusicSettings_t_SetDefaults_004C6C80(MusicSettings_t* self);
// @abi 0x004C5BF0 void(ecx,s0)
void cMusicManager_StopExecutionAudio_004C5BF0(cMusicManager* self, int32_t index);
// @abi 0x004C5C40 void(ecx)
void cMusicManager_StopScriptedStreams_004C5C40(cMusicManager* self);
// @abi 0x004C5C90 void(ecx)
void cMusicManager_StopAll_004C5C90(cMusicManager* self);
// @abi 0x004C5D20 void(ecx,s0,s1:b)
void cMusicManager_FadeToMood_004C5D20(cMusicManager* self, int32_t mood, bool fadeIn);
// @abi 0x004C5DE0 void(ecx,s0:b)
void cMusicManager_FadeDeathMusic_004C5DE0(cMusicManager* self, bool fadeIn);
// @abi 0x004C5E80 void(ecx)
void cMusicManager_DuckLayers_004C5E80(cMusicManager* self);
// @abi 0x004C71B0 void(ecx,s0)
void cMusicManager_LoadLayeredMusic_004C71B0(cMusicManager* self, int32_t unused);
// @abi 0x004C8470 void(ecx)
void cMusicManager_UpdateAmbientEntityOcclusion_004C8470(cMusicManager* self);

// @abi 0x0042F7D0 eax(ecx)
Vec3* cAI_Manager_t_GetNearestThreatPosition_0042F7D0(cAI_Manager_t* self);
// @abi 0x00427FF6 eax(ecx)
int32_t cAI_Manager_t_IsPlayerSpotted_00427FF6(cAI_Manager_t* self);
// @abi 0x004C7720 st0(s0)
float GetDistanceToPlayer_004C7720(const Vec3* position);
// @abi 0x00562DF0 eax()
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x004103A7 eax()
int32_t GetFrontendMode_004103A7();

// @abi 0x004C8D80 al(s0)
bool CanOpenFile_004C8D80(const char* path);
// @abi 0x007D5F00 al(s0:b,s1)
bool cSampleManager_LoadBankFile_007D5F00(uint8_t bank, const char* fileName);
// @abi 0x00401F20 al(s0:b)
bool cSampleManager_IsSampleBankLoaded_00401F20(uint8_t bank);
// @abi 0x004C9270 void(ecx,s0:b,s1)
void cSampleManager_LoadBankInfo_004C9270(cSampleManager* self, uint8_t bank, const char* path);
// @abi 0x004C96C0 void(ecx,s0:b,s1:b)
void cSampleManager_LoadAudioConfig_004C96C0(cSampleManager* self, bool a1, bool a2);
// @abi 0x004CDAE0 void()
void AgeSnd_Update_004CDAE0();
// @abi 0x0054A770 al(s0:b)
bool CheckDiscStatus_0054A770(bool showAlways);
// @abi 0x004E1150 void()
void NullStub_004E1150();

// @abi 0x00580ED0 eax(s0)
word_t Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x0053BCC0 eax(s0,s1)
BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);
// @abi 0x0053ABA0 void(s0)
void NormalizePathSlashes_0053ABA0(char* path);
// @abi 0x007D2790 eax(s0)
String_t* GetLevelShortName_007D2790(String_t* result);

// @abi 0x005FDA60 eax(ecx)
String_t* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDC70 void(ecx,s0)
void String_t_Truncate_005FDC70(String_t* self, int32_t maxLength);
// @abi 0x005FDD40 eax(ecx,s0)
String_t* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x005FDE90 eax(s0,s1,s2)
String_t* ConcatStringString_005FDE90(String_t* result, const String_t* left, const String_t* right);
// @abi 0x005FDEC0 eax(s0,s1,s2)
String_t* ConcatStringCString_005FDEC0(String_t* result, const String_t* left, const char* right);
// @abi 0x005FDF00 eax(s0,s1,s2)
String_t* ConcatCStringString_005FDF00(String_t* result, const char* left, const String_t* right);
}

static void SetVector4(float* v, float x, float y, float z, float w)
{
    v[0] = x;
    v[1] = y;
    v[2] = z;
    v[3] = w;
}

static void ClearFloats(float* values, int32_t count)
{
    for (int32_t i = 0; i < count; i++) {
        values[i] = 0.0f;
    }
}

// Puts the whole audio manager in its start state: no sounds, no entities, default tuning.
// @fn 0x004C0700 eax(ecx)
extern "C" cAudioManager* cAudioManager_Constructor_004C0700(cAudioManager* self)
{
    ClearFloats(self->reflectionPositions, 20);
    ClearFloats(self->listenerMatrix, 15);
    self->listenerMatrix[15] = 1.0f;
    ClearFloats(self->listenerOffset, 3);
    AT(float, self, 0xD8) = 1.0f;  // w of the listener offset

    ClearFloats(((tSound*)self->sampleQueue)->position, 4);
    tSound* requested = (tSound*)self->requestedSamples;
    for (int32_t i = 0; i < 2 * kNumSounds; i++) {
        ClearFloats(requested[i].position, 4);
    }
    tSound* active = (tSound*)self->activeSamples;
    for (int32_t i = 0; i < kNumSounds; i++) {
        ClearFloats(active[i].position, 4);
    }

    cAudioCollisionManager_Constructor_004BEA10((cAudioCollisionManager*)self->collisionManager);
    ScriptSoundQueue_t_Constructor_004BF0A0((ScriptSoundQueue_t*)self->scriptSounds);
    ClearFloats(self->missionSamplePosition, 4);
    AnimSoundQueue_t_Constructor_004BF110((AnimSoundQueue_t*)self->animSounds);
    EnvSoundQueue_t_Constructor_004BF170((EnvSoundQueue_t*)self->envSounds);
    ClearFloats(&AT(float, self, 0xA620), 12);
    ClearFloats(self->levelSoundPositions, 8);
    ClearFloats(self->explosionPositions, 8);
    ClearFloats(&AT(float, self, 0xA690), 4);

    self->isInitialised = 0;
    AT(float, self, 0x18) = 11.433333396911621f;
    AT(uint8_t, self, 0xA6C0) = 30;
    self->activeQueue = 1;
    cAudioManager_ClearRequestedQueue_004BE320(self);
    self->activeQueue = 0;
    cAudioManager_ClearRequestedQueue_004BE320(self);
    cAudioManager_ClearActiveHandles_004BE380(self);
    cAudioManager_ClearActiveSamples_004C0500(self);
    self->channelScanStart = 0;
    cAudioManager_GenerateIntegerRandomNumberTable_00426E70(self);

    self->doubleVolumes = 0;
    AT(int32_t, self, 0x10) = 1;
    tAudioEntity* entities = (tAudioEntity*)self->audioEntities;
    for (uint32_t i = 0; i < kNumAudioEntities; i++) {
        entities[i].isUsed = 0;
        self->audioEntityIndices[i] = kEntityNone;
        self->stopSpeechRequested[i] = false;
    }
    self->numAudioEntities = 0;
    self->frameCounter = 0;
    self->updateReverb = 0;
    AT(int32_t, self, 0x1C) = 0;
    AT(int32_t, self, 0x20) = 0;
    AT(int32_t, self, 0xA430) = 0;
    AT(int32_t, self, 0xA434) = 0;
    SetVector4(&AT(float, self, 0xA630), 0.0f, kEmptyHeight, 0.0f, 0.0f);
    SetVector4(&AT(float, self, 0xA640), 0.0f, kEmptyHeight, 0.0f, 0.0f);

    // Four rows of 20 probe distances; only the first ten of each are cleared.
    AT(float, self, 0xA4C8) = 0.0f;
    for (int32_t i = 0; i < kNumProbesCleared; i++) {
        for (int32_t row = 0; row < kNumProbeRows; row++) {
            AT(float, self, 0xA4CC + (row * kProbesPerRow + i) * 4) = 0.0f;
        }
    }
    AT(int32_t, self, 0xA438) = 0;
    self->ceilingDistance = 0.0f;
    self->opennessLeft = 0.0f;
    self->opennessRight = 0.0f;
    AT(float, self, 0xA618) = 0.0f;
    AT(float, self, 0xA61C) = 0.0f;
    AT(int32_t, self, 0xA43C) = 0;
    AT(uint8_t, self, 0xA4AC) = 0;
    AT(uint8_t, self, 0xA4AD) = 0;
    self->rainVolumeLeft = 0;
    AT(uint8_t, self, 0xA4AF) = 0;
    AT(float, self, 0xA4B4) = 0.0f;
    AT(float, self, 0xA4B8) = 0.0f;
    AT(float, self, 0xA4BC) = 0.0f;

    self->thunderIndex = 0;
    for (int32_t i = 0; i < 5; i++) {
        self->thunderHandles[i] = 1;
        HandleInit_004BE460((uint32_t*)&self->thunderHandles[i]);
    }
    self->explosionIndex = 0;
    for (int32_t i = 0; i < 2; i++) {
        self->explosionHandles[i] = 1;
        HandleInit_004BE460(&self->explosionHandles[i]);
        SetVector4(&self->explosionPositions[i * 4], 0.0f, kEmptyHeight, 0.0f, 0.0f);
    }

    AT(int32_t, self, 0x9750) = kSampleNone;
    AT(int32_t, self, 0x9754) = kSampleNone;
    self->missionSample = kSampleNone;
    self->missionSampleActive = 0;
    AT(int32_t, self, 0x9738) = 0;
    AT(int32_t, self, 0x973C) = 0;
    ClearFloats(self->missionSamplePosition, 4);
    self->missionSampleRadius = 0;
    AT(uint8_t, self, 0x9760) = 0;
    self->missionSampleStarted = 0;
    AT(int32_t, self, 0x9774) = 0;
    self->missionSampleHandle = 0;
    HandleInit_004BE460((uint32_t*)&self->missionSampleHandle);
    AT(uint8_t, self, 0x977C) = 0;
    AT(int32_t, self, 0x9780) = 0;
    AT(int32_t, self, 0x9784) = 0;
    AT(int32_t, self, 0x9788) = 0;

    for (int32_t i = 0; i < 2; i++) {
        self->levelSoundSample[i] = kSampleNone;
        self->levelSoundStart[i] = 0;
        ClearFloats(&self->levelSoundPositions[i * 4], 4);
        self->levelSoundVolume[i] = 0;
        self->levelSoundRadius[i] = 0;
        self->levelSoundLooping[i] = 0;
        self->levelSoundOccluded[i] = 1;
        self->levelSoundHandle[i] = 1;
        HandleInit_004BE460(&self->levelSoundHandle[i]);
    }

    ((tSound*)self->sampleQueue)->fixedChannel = -1;
    AT(int32_t, self, 0xA6C4) = 0;
    self->ambientStreamsPlaying = 0;
    self->whiteNoise47C = 0;
    SetVector4(&AT(float, self, 0xA690), 0.0f, kEmptyHeight, 0.0f, 0.0f);
    self->breathCooldown = 0;
    self->exertionSpeechCooldown = 0;
    self->occlusionFadeTime = 1.0f;
    self->whiteNoiseOn = 0;
    self->reservedSample = kSampleNone;
    self->reservedBank = 10;
    self->minDoorVolume = 0.0f;
    self->resetReflections = 1;
    SetAllSpeechContextSettings_004B8630(80, 40.0f);

    AT(float, self, 0xA704) = 1.0f;
    self->heartbeatSpeed = 0.9f;
    self->heartbeatMinStamMultiplier = 0.75f;
    self->heartbeatMinMultiplier = 0.4f;
    self->heartbeatMaxBoost = 1.5f;
    self->heartbeatQtmBoost = 0.25f;
    self->heartbeatBeat1 = 0.27f;
    self->heartbeatBeat2 = 0.73f;
    self->heartbeatLowHealth = 0.1f;
    self->heartbeatLowHealthBoost = 0.75f;
    self->heartbeatExecuteBoost = 0.75f;
    self->heartbeatExecuteStageBoost = 0.25f;
    self->heartbeatSlowdownRate = 0.15f;
    self->heartbeatSpeedupPoint = 0.85f;
    self->heartbeatSpeedupMax = 0.25f;
    self->heartbeatErratic = 0.03f;
    self->heartbeatHunterSearchBoost = 0.5f;
    self->heartbeatDamageBoost = 0.1f;
    self->heartbeatVolumeBoost = 160.0f;
    self->heartbeatRadiusBoost = 5.0f;
    return self;
}

// A 0..127 volume scaled by where a fader stands.
static int32_t GetFadedVolume(int32_t volume, const void* fader)
{
    float scaled = (float)((double)volume * ((const VolumeFader_t*)fader)->value);
    scaled = (float)(scaled / 127.0);
    return (int32_t)(float)floor(scaled);
}

static int32_t AdjustForOutput(int32_t volume)
{
    AudioOutput_t_GetInstance_004C5140();
    return (int32_t)AudioOutput_t_AdjustVolume_004C5170((word_t)volume);
}

static bool IsStreamPlaying(void* stream)
{
    return stream != nullptr && CallThis<bool>(VFUNC(stream, kStreamIsPlaying), stream);
}

static void SetMusicStreamVolume(cMusicManager* self, const void* fader)
{
    int32_t volume = GetFadedVolume(self->musicVolume, fader);
    if (IsStreamPlaying(self->musicStream)) {
        int32_t adjusted = AdjustForOutput(volume);
        CriAdxStream_SetVolume_004C3F30((neo_CriAdxStream*)self->musicStream, adjusted);
    }
}

// Applies the faders to the streams. With onlyWhenFading the faders are stepped first and those
// that are not moving are left alone.
// @fn 0x004C5EE0 void(ecx,s0:b)
extern "C" void cMusicManager_UpdateLayerVolumes_004C5EE0(cMusicManager* self, bool onlyWhenFading)
{
    if (self->mode == kMusicModeLevel) {
        for (int32_t mood = 0; mood < kNumMoods; mood++) {
            if (onlyWhenFading && !VolumeFader_t_Update_004CD3D0((VolumeFader_t*)self->moodFaders[mood])) {
                continue;
            }
            int32_t volume = AdjustForOutput(GetFadedVolume(self->musicVolume, self->moodFaders[mood]));
            if (IsStreamPlaying(self->layeredStream)) {
                CriAixStream_SetTrackVolume_004C4E30((neo_CriAixStream*)self->layeredStream, mood, volume);
            }
        }

        if (self->deathMusicPlaying && ((VolumeFader_t*)self->deathFader)->progress != 1.0f &&
            (!onlyWhenFading || VolumeFader_t_Update_004CD3D0((VolumeFader_t*)self->deathFader))) {
            SetMusicStreamVolume(self, self->deathFader);
        }

        for (int32_t i = 0; i < kNumAmbientTracks; i++) {
            int32_t track = kFirstAmbientLayer + i;
            bool isFading = !onlyWhenFading || VolumeFader_t_Update_004CD3D0((VolumeFader_t*)self->ambientFaders[i]);
            bool isInGame = self->inGame != 0;
            if (self->wasInGame != isInGame) {
                if (isInGame) {
                    VolumeFader_t_Restart_004CD4C0((VolumeFader_t*)self->ambientFaders[i]);
                    VolumeFader_t_Update_004CD3D0((VolumeFader_t*)self->ambientFaders[i]);
                }
            } else if (!isFading) {
                if (!isInGame) {
                    // No check for a missing or silent stream here, unlike below.
                    CriAixStream_SetTrackVolume_004C4E30((neo_CriAixStream*)self->layeredStream, track, 0);
                }
                continue;
            }

            int32_t volume = AdjustForOutput(GetFadedVolume(self->speechVolume, self->ambientFaders[i]));
            if (IsStreamPlaying(self->layeredStream)) {
                CriAixStream_SetTrackVolume_004C4E30((neo_CriAixStream*)self->layeredStream, track,
                                                     self->inGame != 0 ? volume : 0);
            }
        }
    }

    if (self->mode == kMusicModeFrontend &&
        (!onlyWhenFading || VolumeFader_t_Update_004CD3D0((VolumeFader_t*)self->musicFader))) {
        SetMusicStreamVolume(self, self->musicFader);
    }
}

static neo_CriAdxStream* NewAdxStream(const char* containerName, bool is3D, bool hasSecondContainer)
{
    neo_CriAdxStream* memory = (neo_CriAdxStream*)Mem_Alloc_00580ED0(sizeof(neo_CriAdxStream));
    return memory != nullptr ? CriAdxStream_Constructor_004C4950(memory, containerName, is3D, hasSecondContainer)
                             : nullptr;
}

static void* NewFader()
{
    VolumeFader_t* memory = (VolumeFader_t*)Mem_Alloc_00580ED0(sizeof(VolumeFader_t));
    return memory != nullptr ? VolumeFader_t_Constructor_004CD4F0(memory, 0.0f, 127.0f, 1.0f, 1.0f) : nullptr;
}

static ScriptedStream_t* NewScriptedStream(neo_CriAdxStream* stream)
{
    ScriptedStream_t* memory = (ScriptedStream_t*)Mem_Alloc_00580ED0(sizeof(ScriptedStream_t));
    return memory != nullptr ? ScriptedStream_t_Constructor_004CB1D0(memory, stream) : nullptr;
}

// path = audio folder + name
static void AssignAudioPath(String_t* path, const char* name)
{
    String_t fullPath;
    String_t_AssignString_005FDD40(path, ConcatStringCString_005FDEC0(&fullPath, &g_AudioFolder_006EE900, name));
    String_t_Dtor_005FDB40(&fullPath);
}

// Creates the streams and faders of the music manager, and the speech manager.
// @fn 0x004C6D30 eax(ecx)
extern "C" int32_t cMusicManager_Initialise_004C6D30(cMusicManager* self)
{
    self->mode = kMusicModeNone;
    self->executionSlotBusy[0] = 0;
    self->executionSlotBusy[1] = 0;
    MusicSettings_t_SetDefaults_004C6C80((MusicSettings_t*)self->settings);
    AudioOutput_t_Init_004C5160(AudioOutput_t_CreateInstance_004AE7C0());

    neo_CriAixStream* layered = (neo_CriAixStream*)Mem_Alloc_00580ED0(sizeof(neo_CriAixStream));
    self->layeredStream = layered != nullptr ? CriAixStream_Constructor_004C4F00(layered, kNumLayers) : nullptr;

    String_t container;
    String_t_String_t_005FDA60(&container);
    AssignAudioPath(&container, "MUSIC");  // not used: the music stream gets no container
    self->musicStream = NewAdxStream(nullptr, false, false);
    AssignAudioPath(&container, "SCRIPTED");
    self->scriptedStream = NewAdxStream(container.text, true, true);

    for (int32_t i = 0; i < kNumExecutionStreams; i++) {
        String_t executions;
        String_t_String_t_005FDA60(&executions);
        AssignAudioPath(&executions, "EXECUTIONS");
        self->executionStreams[i] = NewAdxStream(executions.text, false, false);
        String_t_Dtor_005FDB40(&executions);
    }
    self->executionStarted = false;
    self->executionPending = false;
    self->executionPending2 = false;

    for (int32_t i = 0; i < kNumMoods; i++) {
        self->moodFaders[i] = NewFader();
        VolumeFader_t_SetActive_004CD4A0((VolumeFader_t*)self->moodFaders[i], false);
    }
    for (int32_t i = 0; i < kNumAmbientTracks; i++) {
        self->ambientFaders[i] = NewFader();
        VolumeFader_t_SetActive_004CD4A0((VolumeFader_t*)self->ambientFaders[i], false);
    }
    self->deathFader = NewFader();
    VolumeFader_t_SetActive_004CD4A0((VolumeFader_t*)self->deathFader, false);
    self->musicFader = NewFader();
    VolumeFader_t_SetActive_004CD4A0((VolumeFader_t*)self->musicFader, false);

    self->scriptedStreamA = NewScriptedStream((neo_CriAdxStream*)self->scriptedStream);
    cSpeechManager* speech = cSpeechManager_CreateInstance_007D7900();
    self->scriptedStreamB = NewScriptedStream((neo_CriAdxStream*)speech->streams[3]);

    self->levelStreamFile = nullptr;
    self->hasLevelStreamFile = false;
    self->streamTags = nullptr;
    AT(bool, self, 0x0) = false;  // the stream tags are loaded
    self->currentAmbientTrack = kFirstAmbientTrack;
    self->isInitialised = 1;
    String_t_Dtor_005FDB40(&container);
    return 1;
}

// Sets the music stream's volume and puts it in the middle, not positioned.
static void PrepareMusicStream(cMusicManager* self, int32_t volume)
{
    int32_t adjusted = AdjustForOutput(volume);
    CriAdxStream_SetVolume_004C3F30((neo_CriAdxStream*)self->musicStream, adjusted);
    CriAdxStream_SetPan2D_007D53B0((neo_CriAdxStream*)self->musicStream, 0);
    CriAdxStream_SetPosition_004C40C0((neo_CriAdxStream*)self->musicStream, 0.0f, 0.0f, 0.0f, false);
}

// Stops the current music and plays a front end piece by name, the death music or the level end
// music. The last argument is not used.
// @fn 0x004C72C0 void(ecx,s0,s1,s2,s3)
extern "C" void cMusicManager_PlayMusicFile_004C72C0(cMusicManager* self, int32_t type, const char* name,
                                                     int32_t isLooping, int32_t /*unused*/)
{
    if (self->musicStream == nullptr) {
        return;
    }
    if (self->scriptedStream != nullptr) {
        CallThis<void>(VFUNC(self->scriptedStream, kStreamStop), self->scriptedStream);
    }
    CallThis<void>(VFUNC(self->musicStream, kStreamStop), self->musicStream);

    if (type == kMusicFileFrontend) {
        String_t path;
        String_t_String_t_005FDA60(&path);
        String_t fileName;
        String_t folder;
        String_t base;
        String_t fullPath;
        const String_t* right = String_t_String_t_005FDE50(&fileName, name);
        const String_t* left = ConcatStringCString_005FDEC0(&folder, &g_AudioFolder_006EE900, "MUSIC/FRONTEND/");
        left = ConcatStringString_005FDE90(&base, left, right);
        String_t_AssignString_005FDD40(&path, ConcatStringCString_005FDEC0(&fullPath, left, ".SND"));
        String_t_Dtor_005FDB40(&fullPath);
        String_t_Dtor_005FDB40(&base);
        String_t_Dtor_005FDB40(&folder);
        String_t_Dtor_005FDB40(&fileName);

        PrepareMusicStream(self, 0);
        CriAdxStream_OpenFileWithInfo_004C42F0((neo_CriAdxStream*)self->musicStream, path.text, (uint8_t)isLooping);
        String_t_Dtor_005FDB40(&path);
    } else if (type == kMusicFileDeath) {
        String_t levelName;
        GetLevelShortName_007D2790(&levelName);
        String_t path;
        ConcatStringCString_005FDEC0(&path, &g_AudioFolder_006EE900, "MUSIC/FRONTEND/DEATH.SND");
        // The level's own death music: the path is built but not used.
        String_t_Truncate_005FDC70(&levelName, kShortNameLength);
        String_t levelFolder;
        String_t levelPath;
        const String_t* left = ConcatCStringString_005FDF00(&levelFolder, "MUSIC\\", &levelName);
        ConcatStringCString_005FDEC0(&levelPath, left, "\\DEATH.ADX");
        String_t_Dtor_005FDB40(&levelFolder);

        PrepareMusicStream(self, 0);
        CriAdxStream_OpenFileWithInfo_004C42F0((neo_CriAdxStream*)self->musicStream, path.text, (uint8_t)isLooping);
        cMusicManager_FadeDeathMusic_004C5DE0(self, true);
        self->deathMusicPlaying = true;
        String_t_Dtor_005FDB40(&levelPath);
        String_t_Dtor_005FDB40(&path);
        String_t_Dtor_005FDB40(&levelName);
    } else if (type == kMusicFileLevelEnd) {
        CallThis<void>(VFUNC(self->layeredStream, kStreamStop), self->layeredStream);
        // Uses the wandering volume, not levelEndVolume.
        PrepareMusicStream(self, ((MusicSettings_t*)self->settings)->volume[kMoodWandering]);
        String_t levelName;
        GetLevelShortName_007D2790(&levelName);  // not used
        String_t path;
        ConcatStringCString_005FDEC0(&path, &g_AudioFolder_006EE900, "MUSIC/FRONTEND/LEVELEND.SND");
        CriAdxStream_OpenFileWithInfo_004C42F0((neo_CriAdxStream*)self->musicStream, path.text, (uint8_t)isLooping);
        self->levelEndPlaying = true;
        String_t_Dtor_005FDB40(&path);
        String_t_Dtor_005FDB40(&levelName);
    }
}

// Read again at every use, as the original does: the calls in between may replace it.
static StreamTagsRecord* StreamTags(cMusicManager* self)
{
    return (StreamTagsRecord*)self->streamTags;
}

static SubtitleTag* NewSubtitleTags()
{
    uint8_t* block = (uint8_t*)Mem_Alloc_00580ED0(sizeof(int32_t) + kMaxTagsPerStream * sizeof(SubtitleTag));
    if (block == nullptr) {
        return nullptr;
    }
    AT(int32_t, block, 0) = kMaxTagsPerStream;
    SubtitleTag* tags = (SubtitleTag*)(block + sizeof(int32_t));
    for (int32_t i = 0; i < kMaxTagsPerStream; i++) {
        String_t_String_t_005FDA60(&tags[i].text);
    }
    return tags;
}

// Loads SCRIPTED/<level>.TAG: for each scripted stream the texts to show and when. In the file a
// text is its length, then the characters padded with 1 to 4 bytes, then start time and duration.
// @fn 0x004C7EE0 void(ecx)
extern "C" void cMusicManager_LoadLevelStreams_004C7EE0(cMusicManager* self)
{
    String_t levelName;
    String_t folder;
    String_t base;
    String_t path;
    String_t_String_t_005FDE50(&levelName, g_LevelNames_006EBF90[g_LevelNumber_006ECBA0].text);
    const String_t* left = ConcatStringCString_005FDEC0(&folder, &g_AudioFolder_006EE900, "SCRIPTED/");
    left = ConcatStringString_005FDE90(&base, left, &levelName);
    ConcatStringCString_005FDEC0(&path, left, ".TAG");
    String_t_Dtor_005FDB40(&base);
    String_t_Dtor_005FDB40(&folder);

    BufferedStream* file = RawFile_Open_0053BCC0(path.text, 1);
    if (file == nullptr) {
        AT(bool, self, 0x0) = false;  // the stream tags are loaded
    } else {
        uint32_t numStreams = 0;
        CallThis<void>(VFUNC(file, kFileRead), file, &numStreams, 4);
        uint64_t tableSize = (uint64_t)numStreams * sizeof(StreamTagsRecord);
        self->streamTags = (void*)Mem_Alloc_00580ED0(tableSize > 0xFFFFFFFFu ? 0xFFFFFFFFu : (word_t)tableSize);
        self->numStreamTags = (int32_t)numStreams;

        uint32_t nameHash = 0;
        uint32_t blockSize = 0;
        for (uint32_t i = 0; i < numStreams; i++) {
            CallThis<void>(VFUNC(file, kFileRead), file, &nameHash, 4);
            CallThis<void>(VFUNC(file, kFileRead), file, &blockSize, 4);
            StreamTags(self)[i].nameHash = nameHash;
            SubtitleTag* tags = NewSubtitleTags();
            StreamTags(self)[i].tags = tags;
            for (int32_t j = 0; j < kMaxTagsPerStream; j++) {
                StreamTags(self)[i].tags[j].isUsed = false;
            }

            int32_t* block = (int32_t*)Mem_Alloc_00580ED0(blockSize);
            CallThis<void>(VFUNC(file, kFileRead), file, block, blockSize);
            int32_t numTags = block[0];
            if (numTags > 0) {
                if (numTags > kMaxTagsPerStream) {
                    numTags = kMaxTagsPerStream;
                }
                const int32_t* data = block + 1;
                for (int32_t j = 0; j < numTags; j++) {
                    char text[32];  // not checked against the length in the file
                    int32_t length = *data++;
                    int32_t paddedLength = 4 - length % 4 + length;
                    memcpy(text, data, (size_t)paddedLength);
                    data += paddedLength / 4;
                    text[length] = '\0';
                    CStrId_t_SetString_005FDD60(&StreamTags(self)[i].tags[j].text, text);
                    StreamTags(self)[i].tags[j].startTime = data[0];
                    SubtitleTag* tag = &StreamTags(self)[i].tags[j];
                    tag->endTime = tag->startTime + data[1];
                    StreamTags(self)[i].tags[j].isUsed = true;
                    data += 2;
                }
                StreamTags(self)[i].numTags = numTags;
            }
            Mem_Free_00580EF0(block);
        }
        CallThis<void>(VFUNC(file, kFileClose), file);

        self->hasLevelStreamFile = false;
        AT(bool, self, 0x0) = true;

        // The path of the level end music is built but not used.
        String_t shortName;
        String_t musicFolder;
        String_t levelEndPath;
        GetLevelShortName_007D2790(&shortName);
        String_t_Truncate_005FDC70(&shortName, kShortNameLength);
        left = ConcatCStringString_005FDF00(&musicFolder, "MUSIC/", &shortName);
        ConcatStringCString_005FDEC0(&levelEndPath, left, "/LEVELEND.fsb");
        String_t_Dtor_005FDB40(&musicFolder);
        AT(int32_t, self, 0x11C) = -1;
        String_t_Dtor_005FDB40(&levelEndPath);
        String_t_Dtor_005FDB40(&shortName);
    }
    String_t_Dtor_005FDB40(&path);
    String_t_Dtor_005FDB40(&levelName);
}

// True while the game is in one of the states that turn the music layers down.
static bool IsDuckingState()
{
    if (g_0076F5F8 == 0 && g_0076F5F9 == 0 && g_0076F5FA == 0 && g_0076F5FB == 0 && g_0076F5FC == 0 &&
        g_Unknown_0076F4BC != 0) {
        return false;
    }
    return g_CameraPathActive2_00789795 != 0 || g_CameraPathActive_00789794 != 0 || g_CurrentPreset_007897F0 != 0 ||
           AT(uint8_t, g_Player_00789490, 0x10E0) != 0 || g_Unknown_0075B234 != 0;
}

static void CountDownToMinusOne(int32_t* frames)
{
    *frames -= 1;
    if (*frames < -1) {
        *frames = -1;
    }
}

// Every frame of a level: picks the mood from what the hunters are doing and fades to it, or
// starts the death music once the player is dead or the level is lost.
// @fn 0x004C8640 void(ecx)
extern "C" void cMusicManager_UpdateLevelMusic_004C8640(cMusicManager* self)
{
    float threatDistance = -1.0f;
    if (self->levelEndPlaying) {
        return;
    }
    AmbientStreamManager_t_Update_004B27A0(AmbientStreamManager_t_GetInstance_007D2B60());

    bool isPlayerDead =
        g_Player_00789490 != nullptr && (AT(uint32_t, g_Player_00789490->perception, 0) & 0x80000000u) != 0;  // (?)
    if (isPlayerDead || g_LevelOutcome_006D3830 == 0) {
        if (!self->deathMusicPlaying) {
            for (int32_t i = 0; i < kNumExecutionStreams; i++) {
                if (self->executionSlotBusy[i] != 0) {
                    cMusicManager_StopExecutionAudio_004C5BF0(self, i);
                }
            }
            cMusicManager_PlayMusicFile_004C72C0(self, kMusicFileDeath, nullptr, 0, 0);
            self->currentMood = kMoodNone;
            self->deathMusicStarted = 1;
        }
    } else {
        self->deathMusicStarted = 0;
        if (self->deathMusicPlaying) {
            cMusicManager_StopScriptedStreams_004C5C40(self);
        }

        self->wasInGame = self->inGame != 0;
        self->inGame = g_Unknown_0075B0F4 == 0 && !g_Unknown_0076E5B3 &&
                       !MenuManager_t_GetInstance_00562DF0()->active &&
                       GetFrontendMode_004103A7() == kFrontendInGame && g_LevelOutcome_006D3830 == kOutcomePlaying;
        if (self->inGame != 0) {
            cMusicManager_UpdateAmbientEntityOcclusion_004C8470(self);
        }

        if (!self->layeredLoaded && g_GameState_006D3834 == kGamePlaying) {
            cMusicManager_StopAll_004C5C90(self);
            self->restoreCountdown = 10;
            cMusicManager_LoadLayeredMusic_004C71B0(self, 1);
            for (int32_t i = 0; i < kNumMoods; i++) {
                cMusicManager_FadeToMood_004C5D20(self, i, false);
            }
            cMusicManager_FadeToMood_004C5D20(self, kMoodWandering, true);
        }

        int32_t mood = kMoodWandering;
        const Vec3* threat = cAI_Manager_t_GetNearestThreatPosition_0042F7D0(&g_AiManager_006E5F78);
        if (threat != nullptr) {
            threatDistance = GetDistanceToPlayer_004C7720(threat);
            if (threatDistance > 0.0f && (threat->x != 0.0f || threat->y != 0.0f || threat->z != 0.0f)) {
                g_InvestigateFrames_006FC1AC = kMoodHoldFrames;
                mood = kMoodInvestigate;
            }
        }
        if (cAI_Manager_t_IsPlayerSpotted_00427FF6(&g_AiManager_006E5F78) != 0) {
            g_ChaseFrames_006FC1B0 = kMoodHoldFrames;
            mood = kMoodChase;
            if (threatDistance > 0.0f && threatDistance < 4.0f) {
                mood = kMoodCombat;
            }
        }
        if (MenuManager_t_GetInstance_00562DF0()->active) {
            mood = kMoodInvestigate;
        }

        bool duckingEnded = false;
        if (IsDuckingState() && self->inGame != 0) {
            self->duckLayers = 1;
        } else if (self->duckLayers != 0) {
            duckingEnded = true;
            self->duckLayers = 0;
        }

        if (mood != self->currentMood || duckingEnded) {
            if (mood == kMoodNone) {
                cMusicManager_FadeToMood_004C5D20(self, kMoodWandering, false);
            } else {
                cMusicManager_FadeToMood_004C5D20(self, mood, true);
            }
        }
        self->currentMood = mood;
        if (self->duckLayers != 0 && !duckingEnded) {
            cMusicManager_DuckLayers_004C5E80(self);
        }

        CountDownToMinusOne(&g_InvestigateFrames_006FC1AC);
        CountDownToMinusOne(&g_ChaseFrames_006FC1B0);
    }

    ScriptedStream_t_Service_004CAFA0((ScriptedStream_t*)self->scriptedStreamA);
    ScriptedStream_t_Service_004CAFA0((ScriptedStream_t*)self->scriptedStreamB);
}

// Full master volumes, no banks, no samples, and an event for each of the 34 slots.
// @fn 0x004C8DB0 eax(ecx)
extern "C" cSampleManager* cSampleManager_Constructor_004C8DB0(cSampleManager* self)
{
    self->effectsMasterVolume = kMaxVolume;
    self->musicMasterVolume = kMaxVolume;
    for (int32_t i = 0; i < 6; i++) {
        AT(int32_t, self, 0x8 + i * 4) = 0;
    }
    AT(int32_t, self, 0x24) = 0;
    AT(int32_t, self, 0x28) = 0;
    for (int32_t i = 0; i < 14; i++) {
        AT(int32_t, self, 0x13C + i * 4) = 0;
    }

    // Eight arrays one after the other: 4, 4, 2, 6, 4, 6, 6 and 2 slots.
    SampleEventSlot* slots = &AT(SampleEventSlot, self, 0x178);
    for (int32_t i = 0; i < kNumSampleEvents; i++) {
        slots[i].event = imp_CreateEventW(nullptr, 0, 0, nullptr);
    }

    memset(&AT(uint8_t, self, 0x420), 0, 64 * sizeof(int32_t));
    AT(int32_t, self, 0x30) = 0;
    AT(int32_t, self, 0x2C) = 1;
    for (int32_t i = 0; i < kNumSampleIds; i++) {
        AT(int32_t, self, 0x34 + i * 4) = kSampleNone;
    }
    for (int32_t bank = 0; bank < kNumBanks; bank++) {
        self->bankInfo[bank] = nullptr;
        self->bankInfoCount[bank] = 0;
    }
    return self;
}

// path = <audio folder>SFX/<level><suffix>
static void BuildLevelSfxPath(String_t* path, const char* suffix)
{
    String_t levelName;
    String_t folder;
    String_t base;
    const String_t* right = GetLevelShortName_007D2790(&levelName);
    const String_t* left = ConcatStringCString_005FDEC0(&folder, &g_AudioFolder_006EE900, "SFX/");
    left = ConcatStringString_005FDE90(&base, left, right);
    ConcatStringCString_005FDEC0(path, left, suffix);
    String_t_Dtor_005FDB40(&base);
    String_t_Dtor_005FDB40(&folder);
    String_t_Dtor_005FDB40(&levelName);
}

// Loads a bank, waits for it, then reads its sample table.
static void LoadBankAndWait(cSampleManager* self, uint8_t bank, const char* bankPath, const char* iniPath)
{
    cSampleManager_LoadBankFile_007D5F00(bank, bankPath);
    while (!cSampleManager_IsSampleBankLoaded_00401F20(bank)) {
        AgeSnd_Update_004CDAE0();
        CheckDiscStatus_0054A770(false);
        NullStub_004E1150();
    }
    cSampleManager_LoadBankInfo_004C9270(self, bank, iniPath);
}

// Loads the banks of the current level, those that exist: SFX/<level>_weapons and SFX/<level>.
// @fn 0x007D6040 void(ecx)
extern "C" void cSampleManager_LoadLevelBanks_007D6040(cSampleManager* self)
{
    String_t weaponsBank;
    {
        String_t levelName;
        String_t folder;
        String_t base;
        const String_t* right = GetLevelShortName_007D2790(&levelName);
        const String_t* left = String_t_String_t_005FDE50(&folder, "SFX/");
        left = ConcatStringString_005FDE90(&base, left, right);
        ConcatStringCString_005FDEC0(&weaponsBank, left, "_weapons");
        String_t_Dtor_005FDB40(&base);
        String_t_Dtor_005FDB40(&folder);
        String_t_Dtor_005FDB40(&levelName);
    }
    String_t weaponsEventFile;
    BuildLevelSfxPath(&weaponsEventFile, "_weapons.fev");
    String_t weaponsIni;
    BuildLevelSfxPath(&weaponsIni, "_weapons.ini");
    NormalizePathSlashes_0053ABA0(weaponsBank.text);
    NormalizePathSlashes_0053ABA0(weaponsIni.text);
    if (CanOpenFile_004C8D80(weaponsEventFile.text)) {
        LoadBankAndWait(self, kLevelWeaponsBank, weaponsBank.text, weaponsIni.text);
    }

    cSampleManager_LoadAudioConfig_004C96C0(self, false, true);

    String_t levelName;
    String_t_String_t_005FDA60(&levelName);
    {
        String_t shortName;
        String_t_AssignString_005FDD40(&levelName, GetLevelShortName_007D2790(&shortName));
        String_t_Dtor_005FDB40(&shortName);
    }
    String_t levelBank;
    String_t levelIni;
    String_t_String_t_005FDA60(&levelBank);
    String_t_String_t_005FDA60(&levelIni);
    {
        String_t path;
        String_t_AssignString_005FDD40(&levelBank, ConcatCStringString_005FDF00(&path, "SFX/", &levelName));
        String_t_Dtor_005FDB40(&path);
    }
    {
        String_t folder;
        String_t base;
        String_t path;
        const String_t* left = ConcatStringCString_005FDEC0(&folder, &g_AudioFolder_006EE900, "SFX/");
        left = ConcatStringString_005FDE90(&base, left, &levelName);
        String_t_AssignString_005FDD40(&levelIni, ConcatStringCString_005FDEC0(&path, left, ".INI"));
        String_t_Dtor_005FDB40(&path);
        String_t_Dtor_005FDB40(&base);
        String_t_Dtor_005FDB40(&folder);
    }
    String_t levelEventFile;
    {
        String_t folder;
        String_t base;
        const String_t* left = ConcatStringCString_005FDEC0(&folder, &g_AudioFolder_006EE900, "SFX/");
        left = ConcatStringString_005FDE90(&base, left, &levelName);
        ConcatStringCString_005FDEC0(&levelEventFile, left, ".fev");
        String_t_Dtor_005FDB40(&base);
        String_t_Dtor_005FDB40(&folder);
    }
    NormalizePathSlashes_0053ABA0(levelBank.text);
    NormalizePathSlashes_0053ABA0(levelIni.text);
    if (CanOpenFile_004C8D80(levelEventFile.text)) {
        LoadBankAndWait(self, kLevelBank, levelBank.text, levelIni.text);
    }

    String_t_Dtor_005FDB40(&levelEventFile);
    String_t_Dtor_005FDB40(&levelIni);
    String_t_Dtor_005FDB40(&levelBank);
    String_t_Dtor_005FDB40(&levelName);
    String_t_Dtor_005FDB40(&weaponsIni);
    String_t_Dtor_005FDB40(&weaponsEventFile);
    String_t_Dtor_005FDB40(&weaponsBank);
}
