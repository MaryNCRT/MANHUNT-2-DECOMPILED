// Sounds started by level scripts (their queue and the two level sound slots), and the opening and
// playing of the FMOD streams: CriAdxStream (one stream, from a file or out of a container),
// CriAixStream (multi-track music) and the pool of slots that keeps the streams' FMOD sounds.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/ScriptSoundQueue_t.h"
#include "mh2/classes/ScriptSound_t.h"
#include "mh2/classes/StreamDirectory_t.h"
#include "mh2/classes/StreamSoundPool_t.h"
#include "mh2/classes/StreamSoundSlot_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/Timer_t.h"
#include "mh2/classes/Vec4_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/neo_CriAdxStream.h"
#include "mh2/classes/neo_CriAixStream.h"
#include "mh2/classes/tSampleInfo.h"
#include "mh2/classes/tSound.h"

constexpr int32_t kNumScriptSounds = 10;
constexpr int32_t kNumSampleBanks = 9;
constexpr int32_t kNumLevelSounds = 2;
constexpr int32_t kNumStreamSounds = 32;
constexpr int32_t kFromSampleInfo = -1;
constexpr int32_t kDefault = -1;
constexpr int32_t kStreamNotFound = -1;
constexpr int32_t kTrackMuted = -960;
constexpr int32_t kMaxTracks = 7;

// Flags of script sounds.
enum {
    kSoundOneShot = 0x02,
    kSoundStarted = 0x04,
};

enum { kHandleFinished = 1 };

enum StreamSlotState {
    kSlotFree = 0,
    kSlotUsed = 1,
    kSlotReleasing = 2,
};

// FMOD Ex results and constants used here.
enum {
    kFmodOk = 0,
    kFmodErrInvalidHandle = 0x24,

    kFmodChannelFree = -1,

    kFmodOpenStateReady = 0,
    kFmodOpenStateLoading = 1,
    kFmodOpenStateError = 2,
    kFmodOpenStateNone = 6,  // not a state that needs any handling here

    kFmodSpeakerFrontLeft = 0,
    kFmodSpeakerFrontRight = 1,

    kFmodCallbackEnd = 0,
    kFmodCallbackVirtualVoice = 1,
};

// FMOD_MODE flags.
enum {
    kModeLoopOff = 0x1,
    kModeLoopNormal = 0x2,
    kMode2D = 0x8,
    kMode3D = 0x10,
    kModeHardware = 0x20,
    kModeSoftware = 0x40,
    kModeCompressedSample = 0x200,
    kModeNonBlocking = 0x10000,
    kMode3DHeadRelative = 0x40000,
    kMode3DWorldRelative = 0x80000,
    kMode3DLinearRolloff = 0x200000,
    kModeLowMemory = 0x8000000,

    kModeContainer = kModeLowMemory | kModeNonBlocking | kModeSoftware,
    kModeStream = kModeContainer | kMode3DLinearRolloff,
};

// Byte offsets in the vtable shared by all sounds derived from CriAudioStream.
enum {
    kSoundStop = 0x8,
    kSoundIsReady = 0x18,
    kSoundPlay = 0x1C,
};

// FMOD_CREATESOUNDEXINFO
struct FmodCreateSoundInfo {
    int32_t size;
    uint32_t length;
    uint32_t fileOffset;
    int32_t numChannels;
    int32_t defaultFrequency;
    int32_t format;
    uint32_t decodeBufferSize;
    int32_t initialSubsound;
    int32_t rest[19];
};

// std::list<neo_CriAdxStream*>; the head node is a sentinel.
struct AdxStreamListNode {
    AdxStreamListNode* next;
    AdxStreamListNode* prev;
    neo_CriAdxStream* stream;
};

struct AdxStreamList {
    word_t allocator;
    AdxStreamListNode* head;
    uint32_t size;
};
MH2_OFFSET(AdxStreamList, head, 0x4);

typedef word_t (*FmodChannelCallback)(word_t channel, word_t type, word_t command, word_t data1, word_t data2);

extern "C" {
// @abi 0x004B89D0 st0(ecx,s0)
float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position);
// @abi 0x004BDE50 al(s0:b,s1,s2)
uint8_t cAudioManager_ComputeVolume_004BDE50(uint8_t volume, float radius, float distance);
// @abi 0x004D5470 st0(s0)
float GetListenerOcclusion_004D5470(const float* position);
// @abi 0x007D5FB0 al(ecx,s0,s1,s2,s3)
bool cSampleManager_GetSampleInfo_007D5FB0(cSampleManager* self, int32_t bank, const char* name, tSampleInfo* info,
                                           int32_t unused);
// @abi 0x0042E0D1 eax(s0)
word_t cAudioManager_IsValidLoopSlot_0042E0D1(word_t slot);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(Vec4_t* self, uint8_t* source);
// @abi 0x00402700 al(s0)
uint8_t ClampTo1_127_00402700(int32_t value);
// @abi 0x00402F80 al(s0)
uint8_t ClampTo1_255_00402F80(int32_t value);
// @abi 0x0041CEE1 st0(s0:b,s1:b,s2)
float LinearFalloffVolume_0041CEE1(uint8_t volume, uint8_t radius, float distance);
// @abi 0x004BE4A0 void(s0,s1)
void HandleSignal_004BE4A0(uint32_t* handle, uint32_t value);
// @abi 0x004BE4D0 eax(s0)
word_t HandleIsFinished_004BE4D0(word_t handle);

// @abi 0x004C20F0 void(ecx)
void ScriptSound_t_AssignId_004C20F0(ScriptSound_t* self);
// @abi 0x004C2160 void(ecx)
void ScriptSound_t_FreeHandle_004C2160(ScriptSound_t* self);
// @abi 0x004C22D0 eax(ecx,s0)
void* ScriptSound_t_CopyFrom_004C22D0(ScriptSound_t* self, uint8_t* other);
// @abi 0x007D4990 void(ecx)
void ScriptSound_t_AllocHandle_007D4990(ScriptSound_t* self);
// @abi 0x004C2D40 void(ecx)
void ScriptSound_t_Reset_004C2D40(ScriptSound_t* self);
// @abi 0x004C23E0 void(ecx)
void cAudioManager_SetupScriptSoundSample_004C23E0(cAudioManager* self);
// @abi 0x004C2650 void(ecx,s0:b)
void cAudioManager_ProcessScriptLoop_004C2650(cAudioManager* self, uint8_t index);
// @abi 0x004C26F0 void(ecx,s0:b)
void cAudioManager_ProcessScriptOneShot_004C26F0(cAudioManager* self, uint8_t index);
// @abi 0x00428A60 eax(ecx,s0:b)
int32_t cAudioManager_ProcessNewScriptSound_00428A60(cAudioManager* self, uint8_t index);

// @abi 0x005FE3B0 eax(ecx)
void* Timer_t_Timer_t_005FE3B0(Timer_t* self);
// @abi 0x005FE3A0 void(ecx)
void Timer_t_Start_005FE3A0(Timer_t* self);
// @abi 0x0053CC10 al(s0)
bool FileExists_0053CC10(const char* path);
// @abi 0x004CDEB0 void()
void Audio_TrackPeakMemory_004CDEB0();

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FDEC0 eax(s0,s1,s2)
String_t* ConcatStringCString_005FDEC0(String_t* result, const String_t* left, const char* right);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);

// @abi 0x007D8350 eax(ecx,s0,s1,s2)
AdxStreamListNode* List_BuyNode_007D8350(AdxStreamList* self, AdxStreamListNode* next, AdxStreamListNode* prev,
                                         neo_CriAdxStream* const* value);
// @abi 0x007D8520 void(ecx,s0)
void List_IncSize_007D8520(AdxStreamList* self, uint32_t count);

// @abi 0x004C3A60 void(s0)
void StreamSoundSlot_t_RequestRelease_004C3A60(StreamSoundSlot_t* slot);
// @abi 0x004C3A70 void(ecx,s0)
void StreamDirectory_t_Load_004C3A70(StreamDirectory_t* self, const char* path);
// @abi 0x004376B0 eax(ecx,s0)
int32_t StreamDirectory_t_FindIndex_004376B0(StreamDirectory_t* self, const char* name);
// @abi 0x004C3F70 void(ecx)
void CriAdxStream_ResetFrequencyScales_004C3F70(neo_CriAdxStream* self);
// @abi 0x004C3E50 al(ecx)
bool CriAdxStream_IsPlaying_004C3E50(neo_CriAdxStream* self);
// @abi 0x004C3F30 void(ecx,s0)
void CriAdxStream_SetVolume_004C3F30(neo_CriAdxStream* self, int32_t volume);
// @abi 0x004C40C0 void(ecx,s0,s1,s2,s3:b)
void CriAdxStream_SetPosition_004C40C0(neo_CriAdxStream* self, float x, float y, float z, bool is3D);
// @abi 0x004C4050 void(ecx,s0,s1)
void CriAdxStream_SetMinMaxDistance_004C4050(neo_CriAdxStream* self, float minDistance, float maxDistance);
// @abi 0x007D5550 al(ecx)
bool CriAixStream_IsPlaying_007D5550(neo_CriAixStream* self);
// @abi 0x004C4D50 eax(s0,s1,s2,s3,s4)
word_t CriAixStream_ChannelCallback_004C4D50(word_t channel, word_t type, word_t command, word_t data1, word_t data2);
// @abi 0x004C4DE0 st0(s0)
float VolumeToFloat_004C4DE0(int32_t volume);

int32_t imp_FMOD_System_createStream(void* system, const char* name, uint32_t mode, FmodCreateSoundInfo* info,
                                     void** sound);
int32_t imp_FMOD_System_playSound(void* system, int32_t channelIndex, void* sound, bool paused, void** channel);
int32_t imp_FMOD_Sound_release(void* sound);
int32_t imp_FMOD_Sound_getOpenState(void* sound, int32_t* openState, uint32_t* percentBuffered, bool* starving);
int32_t imp_FMOD_Sound_getSubSound(void* sound, int32_t index, void** subSound);
int32_t imp_FMOD_Sound_setMode(void* sound, uint32_t mode);
int32_t imp_FMOD_Channel_getFrequency(void* channel, float* frequency);
int32_t imp_FMOD_Channel_setPriority(void* channel, int32_t priority);
int32_t imp_FMOD_Channel_setSpeakerLevels(void* channel, int32_t speaker, const float* levels, int32_t numLevels);
int32_t imp_FMOD_Channel_setCallback(void* channel, int32_t type, FmodChannelCallback callback, int32_t command);

extern uint8_t vt_neo_CriAudioStream_0065AA14[];
extern uint8_t vt_neo_CriAdxStream_0065AA68[];

extern cAudioManager g_AudioManager_006EE908;
extern cSampleManager g_SampleManager_006FC2E0;
extern StreamSoundPool_t g_StreamSoundPool_006F9D98;
extern AdxStreamList g_AdxStreams_006F9D88;
extern int32_t g_AdxStreamCounter_006F9D84;
extern void* g_FmodSystem_00700FB0;
extern int32_t g_006F8FD0;  // no stream is started while set
extern Timer_t g_CalibrationTick_00797F78;

int32_t ScriptSoundQueue_t_CommitPending_004C2D90(ScriptSoundQueue_t* self);
StreamSoundSlot_t* StreamSoundPool_t_AllocSlot_007D52C0(StreamSoundPool_t* self, bool ownsSound);
void CriAixStream_SetTrackVolume_004C4E30(neo_CriAixStream* self, int32_t track, int32_t volume);
}

// Class headers keep these members as raw bytes.
static inline tSound* SampleQueue(cAudioManager* self)
{
    return (tSound*)self->sampleQueue;
}

static inline ScriptSoundQueue_t* ScriptSounds(cAudioManager* self)
{
    return (ScriptSoundQueue_t*)self->scriptSounds;
}

static inline ScriptSound_t* Entries(ScriptSoundQueue_t* queue)
{
    return (ScriptSound_t*)queue->entries;
}

static inline ScriptSound_t* Pending(ScriptSoundQueue_t* queue)
{
    return (ScriptSound_t*)queue->pending;
}

static inline String_t* SampleNameOf(ScriptSound_t* sound)
{
    return (String_t*)&sound->sampleName;
}

static inline StreamSoundSlot_t* Slots(StreamSoundPool_t* pool)
{
    return (StreamSoundSlot_t*)pool->slots;
}

static inline StreamSoundSlot_t* Slot(const neo_CriAdxStream* self)
{
    return (StreamSoundSlot_t*)self->slot;
}

static inline void CopyPosition(float* to, const float* from)
{
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    to[3] = from[3];
}

// Notes the memory use when an FMOD call failed; all that is left of the original's error check.
static inline bool CheckFmod(int32_t result)
{
    if (result != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
        return false;
    }
    return true;
}

// ---- Script sounds ----

// Fills in the queued sample from a script sound: how loud, how far, how much is in the way.
// Returns 0 when a one-shot cannot be heard or the sample is not in its bank; isAudible is cleared
// when a loop cannot be heard. The counter comes from the sound, not from the argument.
// @fn 0x004C2420 eax(ecx,s0:b,s1:b,s2)
extern "C" int32_t cAudioManager_ComputeScriptSoundSample_004C2420(cAudioManager* self, uint8_t index,
                                                                   uint8_t /*counter*/, int32_t* isAudible)
{
    ScriptSound_t* sound = &Entries(ScriptSounds(self))[index];
    tSound* sample = SampleQueue(self);

    *isAudible = 1;
    float distance = (float)sqrt(cAudioManager_GetDistanceSquared_004B89D0(self, sound->position));
    uint8_t emittingVolume = sound->volume;
    float radius = (float)sound->radius;
    int32_t fullVolume = cAudioManager_ComputeVolume_004BDE50(emittingVolume, radius, distance);

    // This one is heard through walls.
    float occlusion = 1.0f;
    if (!String_t_Equals_005FDA80(SampleNameOf(sound), "KMACH1_LP")) {
        occlusion = GetListenerOcclusion_004D5470(sound->position);
    }
    sample->occlusion = occlusion;
    sample->occlusionSteps = 10;
    uint8_t volume = (uint8_t)(int32_t)((double)fullVolume * occlusion);
    if (volume == 0) {
        if ((sound->flags & kSoundOneShot) != 0) {
            return 0;
        }
        *isAudible = 0;
    }

    sample->counter = sound->counter;
    uint8_t bank = (uint8_t)sound->bank;
    sample->bankIndex = bank;
    // If the sample is not found, its index is whatever was in info.
    tSampleInfo info;
    bool isFound = cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, bank, sound->sampleName, &info, 1);
    sample->pitch = 0.0f;
    sample->sampleIndex = info.index;
    if (self->isPaused != 0) {
        sample->volume = 0;
        sample->emittingVolume = 0;
    } else {
        sample->volume = volume;
        sample->emittingVolume = emittingVolume;
    }
    sample->distance = distance;
    sample->radius = radius;
    CopyPosition(sample->position, sound->position);
    sample->requireReflection = 0;
    return isFound;
}

// Sets up one of the two level sounds. Volume -1 means full, radius -1 means 10.
static bool StartLevelSound(cAudioManager* self, const float* position, uint32_t slot, int32_t volume, int32_t radius)
{
    if (cAudioManager_IsValidLoopSlot_0042E0D1(slot) == 0 || position == nullptr || slot >= (uint32_t)kNumLevelSounds) {
        return false;
    }
    if (volume < kDefault || volume > 127) {
        return false;
    }
    if (volume == kDefault) {
        volume = 127;
    }
    if (radius < kDefault || radius > 255) {
        return false;
    }
    if (radius == kDefault) {
        radius = 10;
    }
    self->levelSoundStart[slot] = 1;
    self->levelSoundEntity[slot] = nullptr;
    Vec4_t_Set_00414BF0((Vec4_t*)&self->levelSoundPositions[slot * 4], (uint8_t*)position);
    self->levelSoundRadius[slot] = radius;
    self->levelSoundVolume[slot] = volume;
    return true;
}

// Plays a level sound once. Returns whether it was accepted.
// @fn 0x007D4BE0 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t cAudioManager_PlayLevelSound_007D4BE0(cAudioManager* self, const float* position, int32_t slot,
                                                         int32_t volume, int32_t radius, int32_t /*unused*/,
                                                         int32_t occluded)
{
    if (!StartLevelSound(self, position, (uint32_t)slot, volume, radius)) {
        return 0;
    }
    self->levelSoundOccluded[slot] = occluded;
    self->levelSoundLooping[slot] = 0;
    return 1;
}

// Plays a level sound over and over. Returns whether it was accepted.
// @fn 0x007D4D10 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t cAudioManager_LoopLevelSound_007D4D10(cAudioManager* self, const float* position, int32_t slot,
                                                         int32_t volume, int32_t radius)
{
    if (!StartLevelSound(self, position, (uint32_t)slot, volume, radius)) {
        return 0;
    }
    self->levelSoundLooping[slot] = 1;
    return 1;
}

// Moves the pending sound into the queue. If the queue is full it takes the place of the quietest
// new sound, unless that one is louder. Returns the sound's id, or 0.
// @fn 0x004C2D90 eax(ecx)
extern "C" int32_t ScriptSoundQueue_t_CommitPending_004C2D90(ScriptSoundQueue_t* self)
{
    if (self->numPlaying >= kNumScriptSounds) {
        return 0;
    }
    ScriptSound_t* pending = Pending(self);
    uint8_t index = (uint8_t)(self->numNew + self->numPlaying);
    bool isFree = index < kNumScriptSounds;
    if (!isFree) {
        const uint8_t kNone = 0xFF;
        index = kNone;
        float lowestVolume = 999999.875f;
        for (uint8_t i = self->numPlaying; i < kNumScriptSounds; i++) {
            if (lowestVolume > Entries(self)[i].estimatedVolume) {
                lowestVolume = Entries(self)[i].estimatedVolume;
                index = i;
            }
        }
        if (index == kNone || Entries(self)[index].estimatedVolume > pending->estimatedVolume) {
            return 0;
        }
    }

    ScriptSound_t_AssignId_004C20F0(pending);
    ScriptSound_t* entry = &Entries(self)[index];
    if (!isFree) {
        ScriptSound_t_FreeHandle_004C2160(entry);
    }
    ScriptSound_t_CopyFrom_004C22D0(entry, (uint8_t*)pending);
    ScriptSound_t_AllocHandle_007D4990(entry);
    if (isFree) {
        self->numNew += 1;
    }
    return pending->id;
}

// Starts a sound at a place. A volume or radius of -1 means the sample's own.
// Returns the sound's id, or 0.
// @fn 0x004C2F20 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t cAudioManager_SetupScriptSound_004C2F20(cAudioManager* self, const float* position, int32_t bank,
                                                           const char* sampleName, int32_t volume, int32_t radius)
{
    if (bank >= kNumSampleBanks) {
        return 0;
    }
    tSampleInfo info;
    cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, bank, sampleName, &info, 1);
    if (volume == kFromSampleInfo) {
        volume = info.volume;
    }
    if (radius == kFromSampleInfo) {
        radius = info.radius;
    }
    uint8_t clampedVolume = ClampTo1_127_00402700(volume);
    uint8_t clampedRadius = ClampTo1_255_00402F80(radius);

    float soundPosition[4];
    CopyPosition(soundPosition, position);
    float distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(self, soundPosition);
    // The original's mistake: the flag still belongs to the sound that was set up before this one.
    ScriptSound_t* pending = Pending(ScriptSounds(self));
    if (distanceSquared > (float)(clampedRadius * clampedRadius) && (pending->flags & kSoundOneShot) != 0) {
        return 0;
    }

    CStrId_t_SetString_005FDD60(SampleNameOf(pending), sampleName);
    pending->bank = bank;
    CopyPosition(pending->position, soundPosition);
    pending->volume = clampedVolume;
    pending->radius = clampedRadius;
    float distance = (float)sqrt(distanceSquared);
    pending->estimatedVolume = LinearFalloffVolume_0041CEE1(clampedVolume, clampedRadius, distance);
    if (info.isLooping) {
        pending->flags &= (uint8_t)~kSoundOneShot;
    } else {
        pending->flags |= kSoundOneShot;
    }
    return ScriptSoundQueue_t_CommitPending_004C2D90(ScriptSounds(self));
}

// Runs the queue for a frame: drops the sounds that are over, keeps the loops going and starts the
// new sounds, closing the gaps in the array on the way.
// @fn 0x007D4E20 void(ecx)
extern "C" void cAudioManager_ProcessScriptSounds_007D4E20(cAudioManager* self)
{
    if (self->isInitialised == 0 || self->scriptSoundEntity < 0) {
        return;
    }
    ScriptSoundQueue_t* queue = ScriptSounds(self);
    ScriptSound_t* entries = Entries(queue);
    const uint8_t numOld = queue->numPlaying;
    const uint8_t numSounds = (uint8_t)(queue->numNew + numOld);
    if (numSounds == 0) {
        return;
    }

    uint8_t numKept = 0;
    for (uint8_t i = 0; i < numOld; i++) {
        if (HandleIsFinished_004BE4D0(*(uint32_t*)entries[i].handle) == 0) {
            if (i != numKept) {
                ScriptSound_t_CopyFrom_004C22D0(&entries[numKept], (uint8_t*)&entries[i]);
            }
            numKept++;
        } else {
            ScriptSound_t_FreeHandle_004C2160(&entries[i]);
            queue->numPlaying -= 1;
        }
    }

    for (uint8_t i = 0; i < queue->numPlaying; i++) {
        if ((entries[i].flags & kSoundOneShot) == 0) {
            cAudioManager_ProcessScriptLoop_004C2650(self, i);
        }
    }

    if (queue->numNew != 0) {
        cAudioManager_SetupScriptSoundSample_004C23E0(self);
        for (uint8_t i = numOld; i < numSounds; i++) {
            if (cAudioManager_ProcessNewScriptSound_00428A60(self, i) != 0) {
                if (i != numKept) {
                    ScriptSound_t_CopyFrom_004C22D0(&entries[numKept], (uint8_t*)&entries[i]);
                }
                queue->numPlaying += 1;
                numKept++;
            } else {
                ScriptSound_t_FreeHandle_004C2160(&entries[i]);
            }
            queue->numNew -= 1;
        }
    }

    const uint8_t firstUnused = queue->numPlaying;
    for (uint8_t i = firstUnused; i < numSounds; i++) {
        ScriptSound_t_Reset_004C2D40(&entries[i]);
    }

    for (uint8_t i = 0; i < queue->numPlaying; i++) {
        if ((entries[i].flags & kSoundStarted) != 0) {
            cAudioManager_ProcessScriptOneShot_004C26F0(self, i);
        }
    }
}

// Stops a script sound by its id. One that already plays is only marked as finished.
// @fn 0x004C55F0 void(s0)
extern "C" void cDMAudio_StopScriptSound_004C55F0(int32_t id)
{
    cAudioManager* self = &g_AudioManager_006EE908;
    if (self->isInitialised == 0 || self->scriptSoundEntity < 0 || id == 0) {
        return;
    }
    ScriptSoundQueue_t* queue = ScriptSounds(self);
    ScriptSound_t* entries = Entries(queue);
    const uint8_t numSounds = (uint8_t)(queue->numNew + queue->numPlaying);
    if (numSounds == 0) {
        return;
    }

    uint8_t i = 0;
    for (; i < queue->numPlaying; i++) {
        if (entries[i].id == id) {
            HandleSignal_004BE4A0((uint32_t*)entries[i].handle, kHandleFinished);
            return;
        }
    }
    for (; i < numSounds; i++) {
        if (entries[i].id == id) {
            ScriptSound_t* removed = &entries[i];
            ScriptSound_t_FreeHandle_004C2160(removed);
            // The original's bug: nothing advances here, so it hangs unless the sound is the last one.
            const uint8_t next = (uint8_t)(i + 1);
            while (next < numSounds) {
                ScriptSound_t_CopyFrom_004C22D0(removed, (uint8_t*)&entries[next]);
            }
            ScriptSound_t_Reset_004C2D40(removed);
            queue->numNew -= 1;
            return;
        }
    }
}

// ---- Stream slots ----

// Takes the next free slot, going round the pool, or returns null when all are in use.
// @fn 0x007D52C0 eax(ecx,s0:b)
extern "C" StreamSoundSlot_t* StreamSoundPool_t_AllocSlot_007D52C0(StreamSoundPool_t* self, bool ownsSound)
{
    Timer_t timer;  // nothing reads it
    Timer_t_Timer_t_005FE3B0(&timer);
    timer = g_CalibrationTick_00797F78;
    Timer_t_Start_005FE3A0(&timer);

    const int32_t first = self->nextSlot;
    while (Slots(self)[self->nextSlot].state != kSlotFree) {
        self->nextSlot += 1;
        if (self->nextSlot == kNumStreamSounds) {
            self->nextSlot = 0;
        }
        if (self->nextSlot == first) {
            return nullptr;
        }
    }

    StreamSoundSlot_t* slot = &Slots(self)[self->nextSlot];
    self->nextSlot += 1;
    if (self->nextSlot == kNumStreamSounds) {
        self->nextSlot = 0;
    }
    slot->sound = nullptr;
    slot->flag11C = false;
    slot->parentSound = nullptr;
    slot->state = kSlotUsed;
    slot->field14 = -1;
    slot->ownsSound = ownsSound;
    slot->openState = kFmodOpenStateLoading;
    return slot;
}

// Frees the slots whose release was asked for, once FMOD is no longer busy with their sounds.
static void ReleaseWaitingSlots(StreamSoundPool_t* self)
{
    for (int32_t i = 0; i < kNumStreamSounds; i++) {
        StreamSoundSlot_t* slot = &Slots(self)[i];
        if (slot->state != kSlotReleasing) {
            continue;
        }
        if (slot->sound == nullptr) {
            slot->state = kSlotFree;
            continue;
        }

        int32_t openState = kFmodOpenStateNone;
        int32_t result = imp_FMOD_Sound_getOpenState(slot->sound, &openState, nullptr, nullptr);
        slot->openState = openState;
        CheckFmod(result);
        if (result == kFmodErrInvalidHandle) {
            slot->field14 = -1;
            slot->sound = nullptr;
            slot->state = kSlotFree;
            continue;
        }
        if (openState != kFmodOpenStateReady && openState != kFmodOpenStateError) {
            continue;
        }

        if (slot->ownsSound) {
            StreamSoundSlot_t* parent = (StreamSoundSlot_t*)slot->parentSound;  // another slot, not a sound
            if (parent != nullptr) {
                imp_FMOD_Sound_release(parent->sound);
                parent = (StreamSoundSlot_t*)slot->parentSound;
                parent->state = kSlotFree;
                parent->field14 = -1;
                parent->sound = nullptr;
            }
            result = imp_FMOD_Sound_release(slot->sound);
        }
        slot->state = kSlotFree;
        slot->field14 = -1;
        slot->sound = nullptr;
        CheckFmod(result);
    }
}

// ---- CriAdxStream ----

static inline uint32_t DimensionMode(const neo_CriAdxStream* self)
{
    return self->is3D ? kMode3D : kMode2D;
}

static inline uint32_t LoopMode(bool isLooping)
{
    return isLooping ? kModeLoopNormal : kModeLoopOff;
}

static void ReleaseSlot(neo_CriAdxStream* self)
{
    if (self->slot != nullptr) {
        StreamSoundSlot_t_RequestRelease_004C3A60(Slot(self));
        self->slot = nullptr;
    }
}

// Sets the stream up anew and opens the external container that speech comes from. Returns whether
// the file exists.
// @fn 0x004C3B10 al(ecx,s0,s1:b)
extern "C" bool CriAdxStream_OpenContainer_004C3B10(neo_CriAdxStream* self, const char* path, bool is3D)
{
    self->minDistance = 1.0f;
    self->maxDistance = 60.0f;
    self->frequencyScale = 1.0f;
    self->frameRateScale = 1.0f;
    self->is3D = is3D;
    self->field268 = 1;
    self->volume = 0;
    self->slot = nullptr;
    self->channel = nullptr;
    self->externalContainer = nullptr;
    self->playWhenReady = false;
    self->positionSet = false;
    strncpy(self->containerFile, path, sizeof(self->containerFile));
    if (!FileExists_0053CC10(path)) {
        return false;
    }
    Audio_TrackPeakMemory_004CDEB0();
    CheckFmod(imp_FMOD_System_createStream(self->fmodSystem, path,
                                           DimensionMode(self) | kModeStream | kModeCompressedSample, nullptr,
                                           &self->externalContainer));
    Audio_TrackPeakMemory_004CDEB0();
    return true;
}

// Stops the stream and opens a file in a new slot.
static void OpenFile(neo_CriAdxStream* self, const char* path, bool isLooping, FmodCreateSoundInfo* info,
                     bool playWhenReady)
{
    self->playWhenReady = playWhenReady;
    CriAdxStream_ResetFrequencyScales_004C3F70(self);
    if (self->fmodSystem == nullptr) {
        return;
    }
    CallThis<void>(VFUNC(self, kSoundStop), self);
    self->slot = StreamSoundPool_t_AllocSlot_007D52C0(&g_StreamSoundPool_006F9D98, true);
    if (self->slot == nullptr) {
        return;
    }
    strncpy(Slot(self)->name, path, sizeof(Slot(self)->name));
    bool isOpen = CheckFmod(imp_FMOD_System_createStream(self->fmodSystem, path,
                                                         DimensionMode(self) | LoopMode(isLooping) | kModeStream, info,
                                                         &Slot(self)->sound));
    Audio_TrackPeakMemory_004CDEB0();
    strncpy(self->currentFile, path, sizeof(self->currentFile));
    if (!isOpen) {
        ReleaseSlot(self);
    } else if (playWhenReady) {
        self->playWhenReady = true;  // stopping cleared it
    }
}

// Opens a file and plays it as soon as it is ready.
// @fn 0x004C4210 void(ecx,s0,s1:b)
extern "C" void CriAdxStream_OpenFile_004C4210(neo_CriAdxStream* self, const char* path, bool isLooping)
{
    OpenFile(self, path, isLooping, nullptr, true);
}

// The same, naming the first sound in the file as the one to start with.
// @fn 0x004C42F0 void(ecx,s0,s1:b)
extern "C" void CriAdxStream_OpenFileWithInfo_004C42F0(neo_CriAdxStream* self, const char* path, bool isLooping)
{
    FmodCreateSoundInfo info;
    memset(&info, 0, sizeof(info));
    info.size = 0x6C;
    info.initialSubsound = 0;
    OpenFile(self, path, isLooping, &info, true);
}

// Opens a file without playing it.
// @fn 0x004C4520 void(ecx,s0,s1:b)
extern "C" void CriAdxStream_OpenFileAlt_004C4520(neo_CriAdxStream* self, const char* path, bool isLooping)
{
    OpenFile(self, path, isLooping, nullptr, false);
}

// Opens a line of speech out of the external container and plays it as soon as it is ready.
// @fn 0x0041DCC6 void(ecx,s0,s1,s2)
extern "C" void CriAdxStream_OpenSpeech_0041DCC6(neo_CriAdxStream* self, int32_t start, int32_t index,
                                                 int32_t /*unused*/)
{
    self->playWhenReady = true;
    CriAdxStream_ResetFrequencyScales_004C3F70(self);
    if (self->fmodSystem == nullptr) {
        return;
    }
    CallThis<void>(VFUNC(self, kSoundStop), self);
    self->slot = StreamSoundPool_t_AllocSlot_007D52C0(&g_StreamSoundPool_006F9D98, false);
    if (self->slot == nullptr) {
        return;
    }
    char description[256];
    _snprintf(description, sizeof(description), "speech start(%d) index(%d)", start, index);
    strncpy(Slot(self)->name, description, sizeof(Slot(self)->name));
    bool isOpen = CheckFmod(imp_FMOD_Sound_getSubSound(self->externalContainer, start + index, &Slot(self)->sound));
    strncpy(self->currentFile, description, sizeof(self->currentFile));
    if (isOpen) {
        self->playWhenReady = true;
    } else {
        ReleaseSlot(self);
    }
}

// Opens a stream of the container by name, without playing it. Returns whether that worked.
// @fn 0x004C45F0 al(ecx,s0,s1)
extern "C" bool CriAdxStream_OpenSubStream_004C45F0(neo_CriAdxStream* self, const char* name, int32_t /*unused*/)
{
    self->volume = 0;
    CriAdxStream_ResetFrequencyScales_004C3F70(self);
    self->playWhenReady = false;
    if (self->fmodSystem == nullptr) {
        return false;
    }
    CallThis<void>(VFUNC(self, kSoundStop), self);
    int32_t index = StreamDirectory_t_FindIndex_004376B0((StreamDirectory_t*)self->directory, name);
    if (index == kStreamNotFound) {
        return false;
    }
    self->slot = StreamSoundPool_t_AllocSlot_007D52C0(&g_StreamSoundPool_006F9D98, false);
    if (self->slot == nullptr) {
        return false;
    }
    char description[256];
    _snprintf(description, sizeof(description), "%s %d", name, index);
    strncpy(Slot(self)->name, description, sizeof(Slot(self)->name));

    void* container;
    if (!self->is3D && self->hasSecondContainer) {
        CheckFmod(imp_FMOD_Sound_setMode(self->containerSound2D, kModeContainer | kMode2D));
        container = self->containerSound2D;
    } else {
        uint32_t mode = self->is3D ? kMode3D | kMode3DWorldRelative | kMode3DLinearRolloff : kMode2D;
        CheckFmod(imp_FMOD_Sound_setMode(self->containerSound3D, kModeContainer | mode));
        container = self->containerSound3D;
    }
    bool isOpen = CheckFmod(imp_FMOD_Sound_getSubSound(container, index, &Slot(self)->sound));
    strncpy(self->currentFile, name, sizeof(self->currentFile));
    if (!isOpen) {
        ReleaseSlot(self);
    }
    return isOpen;
}

// Starts the opened sound, if it is ready, with the volume and position set before.
// @fn 0x004C4750 void(ecx)
extern "C" void CriAdxStream_Play_004C4750(neo_CriAdxStream* self)
{
    if (!CallThis<bool>(VFUNC(self, kSoundIsReady), self) || CriAdxStream_IsPlaying_004C3E50(self)) {
        return;
    }
    if (g_006F8FD0 != 0 || self->fmodSystem == nullptr || self->slot == nullptr || Slot(self)->sound == nullptr) {
        return;
    }
    uint32_t mode = kModeStream | kMode3D | (self->is3D ? kMode3DWorldRelative : kMode3DHeadRelative);
    CheckFmod(imp_FMOD_Sound_setMode(Slot(self)->sound, mode));
    CheckFmod(imp_FMOD_System_playSound(self->fmodSystem, kFmodChannelFree, Slot(self)->sound, false, &self->channel));
    if (self->channel != nullptr) {
        CriAdxStream_SetVolume_004C3F30(self, self->volume);
        CriAdxStream_SetPosition_004C40C0(self, self->position[0], self->position[1], self->position[2], self->is3D);
        CriAdxStream_SetMinMaxDistance_004C4050(self, self->minDistance, self->maxDistance);
        CheckFmod(imp_FMOD_Channel_getFrequency(self->channel, &self->baseFrequency));
        CheckFmod(imp_FMOD_Channel_setPriority(self->channel, 0));
    }
    if (self->playWhenReady) {
        self->playWhenReady = false;
    }
}

// Tries to start every stream that waits to be played, then frees the slots nobody needs.
// (The original's checked list iterators are left out: their errors cannot happen here.)
// @fn 0x004C48B0 void()
extern "C" void CriAdxStream_UpdateAll_004C48B0()
{
    for (AdxStreamListNode* node = g_AdxStreams_006F9D88.head->next; node != g_AdxStreams_006F9D88.head;
         node = node->next) {
        if (node->stream->playWhenReady) {
            CallThis<void>(VFUNC(node->stream, kSoundPlay), node->stream);
        }
    }
    ReleaseWaitingSlots(&g_StreamSoundPool_006F9D98);
}

// path = name + extension
static void SetPath(String_t* path, const char* name, const char* extension)
{
    String_t base;
    String_t full;
    const String_t* left = String_t_String_t_005FDE50(&base, name);
    String_t_AssignString_005FDD40(path, ConcatStringCString_005FDEC0(&full, left, extension));
    String_t_Dtor_005FDB40(&full);
    String_t_Dtor_005FDB40(&base);
}

// Adds the stream to the end of the global list and, if a container is named, opens "<name>.FSB"
// and reads the stream names from "<name>.DIR". A second copy of the container is opened for
// playing without a position. pendingSlot, effectSound, baseFrequency and currentFile are not set.
// @fn 0x004C4950 eax(ecx,s0,s1:b,s2:b)
extern "C" neo_CriAdxStream* CriAdxStream_Constructor_004C4950(neo_CriAdxStream* self, const char* containerName,
                                                               bool is3D, bool hasSecondContainer)
{
    self->vtable = (void**)vt_neo_CriAudioStream_0065AA14;
    String_t_String_t_005FDA60((String_t*)&self->name);
    self->vtable = (void**)vt_neo_CriAdxStream_0065AA68;
    StreamDirectory_t* directory = (StreamDirectory_t*)self->directory;
    directory->count = 0;
    directory->hashes = nullptr;
    self->position[3] = 0.0f;
    self->position[2] = 0.0f;
    self->position[1] = 0.0f;
    self->position[0] = 0.0f;
    self->hasSecondContainer = hasSecondContainer;
    self->is3D = is3D;
    self->minDistance = 1.0f;
    self->field268 = 1;
    self->volume = 0;
    self->maxDistance = 60.0f;
    self->frequencyScale = 1.0f;
    self->frameRateScale = 1.0f;

    neo_CriAdxStream* stream = self;
    AdxStreamListNode* head = g_AdxStreams_006F9D88.head;
    AdxStreamListNode* node = List_BuyNode_007D8350(&g_AdxStreams_006F9D88, head, head->prev, &stream);
    List_IncSize_007D8520(&g_AdxStreams_006F9D88, 1);
    head->prev = node;
    node->prev->next = node;

    self->fmodSystem = g_FmodSystem_00700FB0;
    self->slot = nullptr;
    self->channel = nullptr;
    self->containerSound3D = nullptr;
    self->containerSound2D = nullptr;
    self->externalContainer = nullptr;
    self->playWhenReady = false;
    self->positionSet = false;
    self->streamId = g_AdxStreamCounter_006F9D84;
    g_AdxStreamCounter_006F9D84 += 1;

    if (containerName != nullptr) {
        String_t path;
        String_t_String_t_005FDA60(&path);
        SetPath(&path, containerName, ".FSB");
        strncpy(self->containerFile, containerName, sizeof(self->containerFile));
        if (FileExists_0053CC10(path.text)) {
            Audio_TrackPeakMemory_004CDEB0();
            CheckFmod(imp_FMOD_System_createStream(self->fmodSystem, path.text, DimensionMode(self) | kModeStream,
                                                   nullptr, &self->containerSound3D));
            Audio_TrackPeakMemory_004CDEB0();
            if (self->hasSecondContainer) {
                CheckFmod(imp_FMOD_System_createStream(self->fmodSystem, path.text, kModeContainer | kMode2D, nullptr,
                                                       &self->containerSound2D));
                Audio_TrackPeakMemory_004CDEB0();
            }
            SetPath(&path, containerName, ".DIR");
            StreamDirectory_t_Load_004C3A70(directory, path.text);
        }
        String_t_Dtor_005FDB40(&path);
    }
    return self;
}

// ---- CriAixStream ----

// Opens a multi-track file and has it played as soon as it is ready.
// @fn 0x007D5400 void(ecx,s0,s1:b)
extern "C" void CriAixStream_OpenFile_007D5400(neo_CriAixStream* self, const char* path, bool isLooping)
{
    if (!FileExists_0053CC10(path)) {
        return;
    }
    bool isOpen = CheckFmod(imp_FMOD_System_createStream(
        self->fmodSystem, path, LoopMode(isLooping) | kModeNonBlocking | kModeSoftware, nullptr, &self->sound));
    Audio_TrackPeakMemory_004CDEB0();
    if (isOpen) {
        int32_t openState;  // filled by FMOD, never read: only the result of the call matters
        if (CheckFmod(imp_FMOD_Sound_getOpenState(self->sound, &openState, nullptr, nullptr))) {
            self->playPending = true;
            return;
        }
        imp_FMOD_Sound_release(self->sound);
        self->sound = nullptr;
    } else if (self->sound != nullptr) {
        imp_FMOD_Sound_release(self->sound);
        self->sound = nullptr;
    }
}

// Sets a track's volume and hands the levels of all tracks to FMOD. Each track is a pair of
// channels: the first goes to the left speaker, the second to the right.
// @fn 0x004C4E30 void(ecx,s0,s1)
extern "C" void CriAixStream_SetTrackVolume_004C4E30(neo_CriAixStream* self, int32_t track, int32_t volume)
{
    ((int32_t*)self->trackVolumes)[track] = volume;

    // No check against more tracks than this, as in the original.
    float leftLevels[kMaxTracks * 2];
    float rightLevels[kMaxTracks * 2];
    const int32_t numTracks = self->numTracks;
    const int32_t* trackVolumes = (const int32_t*)self->trackVolumes;
    for (int32_t i = 0; i < numTracks; i++) {
        float level = VolumeToFloat_004C4DE0(trackVolumes[i]);
        leftLevels[i * 2] = level;
        leftLevels[i * 2 + 1] = 0.0f;
        rightLevels[i * 2] = 0.0f;
        rightLevels[i * 2 + 1] = level;
    }
    if (self->fmodSystem != nullptr && self->sound != nullptr && self->channel != nullptr) {
        CheckFmod(imp_FMOD_Channel_setSpeakerLevels(self->channel, kFmodSpeakerFrontLeft, leftLevels, numTracks * 2));
        CheckFmod(imp_FMOD_Channel_setSpeakerLevels(self->channel, kFmodSpeakerFrontRight, rightLevels,
                                                    self->numTracks * 2));
    }
}

// Starts the opened file, if it is ready, with all tracks muted.
// @fn 0x004C5070 void(ecx)
extern "C" void CriAixStream_Play_004C5070(neo_CriAixStream* self)
{
    if (!CallThis<bool>(VFUNC(self, kSoundIsReady), self) || CriAixStream_IsPlaying_007D5550(self) ||
        self->fmodSystem == nullptr) {
        return;
    }
    if (self->sound != nullptr) {
        CheckFmod(imp_FMOD_System_playSound(self->fmodSystem, kFmodChannelFree, self->sound, false, &self->channel));
        if (self->channel != nullptr) {
            CheckFmod(imp_FMOD_Channel_setPriority(self->channel, 0));
            CheckFmod(imp_FMOD_Channel_setCallback(self->channel, kFmodCallbackEnd,
                                                   CriAixStream_ChannelCallback_004C4D50, 0));
            CheckFmod(imp_FMOD_Channel_setCallback(self->channel, kFmodCallbackVirtualVoice,
                                                   CriAixStream_ChannelCallback_004C4D50, 0));
        }
        for (int32_t track = 0; track < self->numTracks; track++) {
            CriAixStream_SetTrackVolume_004C4E30(self, track, kTrackMuted);
        }
    }
    if (self->playPending) {
        self->playPending = false;
    }
}

// ---- Speakers ----

// Turns a direction in degrees into a pan: negative is left, positive right, at most 10 either way.
// Directions behind the listener are mirrored to the front.
// @fn 0x004C5180 eax(s0)
extern "C" int32_t ApplySpeakerAngle_004C5180(int32_t angle)
{
    if (angle >= 90 && angle < 180) {
        angle = 180 - angle;
    } else if (angle == 180) {
        angle = 0;
    } else if (angle > 180 && angle < 270) {
        angle = 540 - angle;
    }

    const bool isLeft = angle >= 180;
    if (isLeft) {
        angle = 360 - angle;
    }
    float radians = (float)(angle * 3.1415927410125732 / 180.0);
    float sine = (float)sin(radians);
    float scaled = (float)(sine * 64.0);
    int32_t warped = (int32_t)(float)floor(scaled);
    if (isLeft) {
        warped = 360 - warped;
    }

    if (warped <= 90) {
        return (int32_t)(warped / 90.0 * 15.0);
    }
    return (int32_t)((360 - warped) / 90.0 * -15.0);
}
