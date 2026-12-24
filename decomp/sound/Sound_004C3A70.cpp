// The two FMOD streams of the sound code: CriAdxStream (one stream out of a container of many,
// for speech, scripted streams and execution audio) and CriAixStream (one multi-track music
// stream), with the directory of stream names, volume and pan helpers and the AudioOutput_t instance.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AudioOutput_t.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/StreamDirectory_t.h"
#include "mh2/classes/StreamSoundSlot_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/neo_BufferedSoundWii.h"
#include "mh2/classes/neo_CriAdxStream.h"
#include "mh2/classes/neo_CriAixStream.h"

// FMOD Ex results and flags used here.
enum {
    kFmodOk = 0,
    kFmodErrChannelStolen = 0xB,
    kFmodErrInvalidHandle = 0x24,
};

enum {
    kFmodOpenStateReady = 0,
    kFmodOpenStateLoading = 1,
};

enum { kFmodTimeUnitMs = 1 };

// Byte offsets in the vtable shared by all sounds derived from CriAudioStream.
enum {
    kSoundStop = 0x8,
    kSoundPause = 0xC,
    kSoundResume = 0x10,
    kSoundPlay = 0x1C,
    kSoundHasSound = 0x20,
    kSoundIsPaused = 0x24,
    kSoundIsFinished = 0x28,
};

// Byte offsets in BufferedStream's vtable.
enum {
    kFileGetSize = 0x8,
    kFileRead = 0xC,
    kFileClose = 0x18,
};

constexpr int32_t kTrackMuted = -960;
constexpr int32_t kStreamNotFound = -1;

// std::list<neo_CriAdxStream*>
struct AdxStreamList;

extern "C" {
// @abi 0x0053BCC0 eax(s0,s1)
BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x007D8610 eax(ecx,s0)
uint32_t Crc32NoCase_007D8610(const uint32_t* table, const char* text);
// @abi 0x004CDEB0 void()
void Audio_TrackPeakMemory_004CDEB0();
// @abi 0x004CF750 al(ecx)
bool BufferedSoundWii_IsPlaying_004CF750(neo_BufferedSoundWii* self);
// @abi 0x004CF7F0 void(ecx,s0)
void BufferedSoundWii_SetVolume_004CF7F0(neo_BufferedSoundWii* self, int32_t volume);
// @abi 0x004CF820 void(ecx,s0,s1)
void BufferedSoundWii_SetMinMaxDistance_004CF820(neo_BufferedSoundWii* self, float minDistance, float maxDistance);
// @abi 0x004CF870 void(ecx,s0,s1,s2,s3:b)
void BufferedSoundWii_SetPosition_004CF870(neo_BufferedSoundWii* self, float x, float y, float z, bool is3D);
// @abi 0x004C3A60 void(s0)
void StreamSoundSlot_t_RequestRelease_004C3A60(StreamSoundSlot_t* slot);
// @abi 0x004C5140 eax()
AudioOutput_t* AudioOutput_t_GetInstance_004C5140();
// @abi 0x004C5150 eax(ecx)
AudioOutput_t* AudioOutput_t_Constructor_004C5150(AudioOutput_t* self);
// @abi 0x007D8410 void(ecx,s0)
void List_Remove_007D8410(AdxStreamList* self, neo_CriAdxStream* const* value);
// @abi 0x00403B0F eax(ecx)
word_t CriAudioStream_Destructor_00403B0F(neo_CriAudioStream* self);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x007D5400 void(ecx,s0,s1:b)
void CriAixStream_OpenFile_007D5400(neo_CriAixStream* self, const char* path, bool isLooping);
// @abi 0x004C4E30 void(ecx,s0,s1)
void CriAixStream_SetTrackVolume_004C4E30(neo_CriAixStream* self, int32_t track, int32_t volume);

int32_t imp_FMOD_Sound_release(void* sound);
int32_t imp_FMOD_Sound_getOpenState(void* sound, int32_t* openState, uint32_t* percentBuffered, bool* starving);
int32_t imp_FMOD_Channel_stop(void* channel);
int32_t imp_FMOD_Channel_setPaused(void* channel, int32_t paused);
int32_t imp_FMOD_Channel_getPaused(void* channel, bool* paused);
int32_t imp_FMOD_Channel_isPlaying(void* channel, bool* playing);
int32_t imp_FMOD_Channel_setVolume(void* channel, float volume);
int32_t imp_FMOD_Channel_setFrequency(void* channel, float frequency);
int32_t imp_FMOD_Channel_set3DMinMaxDistance(void* channel, float minDistance, float maxDistance);
int32_t imp_FMOD_Channel_set3DAttributes(void* channel, const Vec3* position, const Vec3* velocity);
int32_t imp_FMOD_Channel_getPosition(void* channel, uint32_t* position, uint32_t timeUnit);

extern uint8_t vt_neo_CriAudioStream_0065AA14[];
extern uint8_t vt_neo_CriAdxStream_0065AA68[];
extern uint8_t vt_neo_CriAixStream_0065AABC[];

extern const uint32_t g_Crc32Table_00704A48[256];
extern void* g_FmodSystem_00700FB0;
extern AdxStreamList g_AdxStreams_006F9D88;
extern AudioOutput_t* g_AudioOutput_006FC1A0;

int32_t StreamDirectory_t_FindIndex_004376B0(StreamDirectory_t* self, const char* name);
bool CriAdxStream_IsPlaying_004C3E50(neo_CriAdxStream* self);
void CriAdxStream_Destructor_004C4880(neo_CriAdxStream* self);
void CriAixStream_Destructor_004C4B70(neo_CriAixStream* self);
bool CriAixStream_IsPlaying_007D5550(neo_CriAixStream* self);
float VolumeToFloat_004C4DE0(int32_t volume);
void AngleToVector_004C52D0(int32_t angle, float* x, float* y);
}

// ---- StreamDirectory_t ----

// Reads the name hashes of a container's streams from its .DIR file.
// @fn 0x004C3A70 void(ecx,s0)
extern "C" void StreamDirectory_t_Load_004C3A70(StreamDirectory_t* self, const char* path)
{
    BufferedStream* file = RawFile_Open_0053BCC0(path, 1);
    uint32_t size = CallThis<uint32_t>(VFUNC(file, kFileGetSize), file);
    self->count = size / sizeof(uint32_t);
    self->hashes = nullptr;
    void* hashes = Mem_Alloc_00580ED0(size);
    self->hashes = hashes;
    CallThis<void>(VFUNC(file, kFileRead), file, hashes, size);
    CallThis<void>(VFUNC(file, kFileClose), file);
}

// Index of a stream in its container, or -1.
// @fn 0x004376B0 eax(ecx,s0)
extern "C" int32_t StreamDirectory_t_FindIndex_004376B0(StreamDirectory_t* self, const char* name)
{
    uint32_t hash = Crc32NoCase_007D8610(g_Crc32Table_00704A48, name);
    const uint32_t* hashes = (const uint32_t*)self->hashes;
    for (uint32_t i = 0; i < self->count; i++) {
        if (hashes[i] == hash) {
            return (int32_t)i;
        }
    }
    return kStreamNotFound;
}

// ---- CriAdxStream ----

// While `effectSound` is set, the stream only passes everything on to that buffered sound.
static inline neo_BufferedSoundWii* Effect(const neo_CriAdxStream* self)
{
    return (neo_BufferedSoundWii*)self->effectSound;
}

static inline StreamSoundSlot_t* Slot(const neo_CriAdxStream* self)
{
    return (StreamSoundSlot_t*)self->slot;
}

static inline bool HasLoadedSlot(const neo_CriAdxStream* self)
{
    return self->slot != nullptr && Slot(self)->sound != nullptr;
}

// Releases the external speech container and forgets what was open.
// @fn 0x004AE940 void(ecx)
extern "C" void CriAdxStream_CloseContainer_004AE940(neo_CriAdxStream* self)
{
    if (self->externalContainer != nullptr) {
        Audio_TrackPeakMemory_004CDEB0();
        if (imp_FMOD_Sound_release(self->externalContainer) != kFmodOk) {
            Audio_TrackPeakMemory_004CDEB0();
        }
        Audio_TrackPeakMemory_004CDEB0();
    }
    self->containerFile[0] = '\0';
    self->slot = nullptr;
    self->channel = nullptr;
    self->externalContainer = nullptr;
    self->playWhenReady = false;
    self->positionSet = false;
}

// Plays a buffered sound in place of the stream, with the stream's volume and position.
// @fn 0x004C3C20 void(ecx,s0,s1)
extern "C" void CriAdxStream_PlayEffectStream_004C3C20(neo_CriAdxStream* self, neo_BufferedSoundWii* effect,
                                                       int32_t /*unused*/)
{
    CallThis<void>(VFUNC(self, kSoundStop), self);
    self->playWhenReady = false;
    self->effectSound = effect;
    BufferedSoundWii_SetVolume_004CF7F0(effect, self->volume);
    BufferedSoundWii_SetPosition_004CF870(Effect(self), self->position[0], self->position[1], self->position[2],
                                          self->is3D);
    BufferedSoundWii_SetMinMaxDistance_004CF820(Effect(self), self->minDistance, self->maxDistance);
    CallThis<void>(VFUNC(Effect(self), kSoundPlay), Effect(self));
}

// @fn 0x004C3CA0 void(ecx)
extern "C" void CriAdxStream_Stop_004C3CA0(neo_CriAdxStream* self)
{
    if (self->fmodSystem != nullptr) {
        if (self->effectSound != nullptr) {
            CallThis<void>(VFUNC(Effect(self), kSoundStop), Effect(self));
            self->effectSound = nullptr;
        }
        if (self->channel != nullptr) {
            int32_t result = imp_FMOD_Channel_stop(self->channel);
            if (result != kFmodErrChannelStolen && result != kFmodErrInvalidHandle && result != kFmodOk) {
                Audio_TrackPeakMemory_004CDEB0();
            }
        }
        if (self->slot != nullptr) {
            StreamSoundSlot_t_RequestRelease_004C3A60(Slot(self));
            self->slot = nullptr;
        }
        if (self->pendingSlot != nullptr) {
            StreamSoundSlot_t_RequestRelease_004C3A60((StreamSoundSlot_t*)self->pendingSlot);
            self->pendingSlot = nullptr;
        }
        self->channel = nullptr;
    }
    self->playWhenReady = false;
    self->positionSet = false;
}

// @fn 0x004C3D20 void(ecx)
extern "C" void CriAdxStream_Pause_004C3D20(neo_CriAdxStream* self)
{
    if (self->fmodSystem == nullptr) {
        return;
    }
    if (self->effectSound != nullptr) {
        CallThis<void>(VFUNC(Effect(self), kSoundPause), Effect(self));
    }
    if (self->slot != nullptr && self->channel != nullptr &&
        imp_FMOD_Channel_setPaused(self->channel, 1) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// @fn 0x004C3D60 void(ecx)
extern "C" void CriAdxStream_Resume_004C3D60(neo_CriAdxStream* self)
{
    if (self->fmodSystem == nullptr) {
        return;
    }
    if (self->effectSound != nullptr) {
        CallThis<void>(VFUNC(Effect(self), kSoundResume), Effect(self));
    }
    if (self->slot != nullptr && self->channel != nullptr &&
        imp_FMOD_Channel_setPaused(self->channel, 0) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// @fn 0x0042EF80 al(ecx,s0)
extern "C" bool CriAdxStream_HasSubStream_0042EF80(neo_CriAdxStream* self, const char* name)
{
    return StreamDirectory_t_FindIndex_004376B0((StreamDirectory_t*)self->directory, name) != kStreamNotFound;
}

// True once the stream has opened, and also when there is nothing to wait for.
// @fn 0x004C3DC0 al(ecx)
extern "C" bool CriAdxStream_IsReady_004C3DC0(neo_CriAdxStream* self)
{
    if (self->fmodSystem == nullptr || self->effectSound != nullptr || self->slot == nullptr) {
        return true;
    }
    if (Slot(self)->sound == nullptr) {
        return false;
    }
    int32_t openState = kFmodOpenStateLoading;
    int32_t result = imp_FMOD_Sound_getOpenState(Slot(self)->sound, &openState, nullptr, nullptr);
    Slot(self)->openState = openState;
    if (result != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
        return false;
    }
    return openState == kFmodOpenStateReady;
}

// @fn 0x004C3E20 al(ecx)
extern "C" uint8_t CriAdxStream_HasSound_004C3E20(neo_CriAdxStream* self)
{
    if (self->fmodSystem == nullptr) {
        return false;
    }
    if (self->effectSound != nullptr) {
        return CallThis<uint8_t>(VFUNC(Effect(self), kSoundHasSound), Effect(self));
    }
    return HasLoadedSlot(self);
}

// @fn 0x004C3E50 al(ecx)
extern "C" bool CriAdxStream_IsPlaying_004C3E50(neo_CriAdxStream* self)
{
    if (self->fmodSystem == nullptr) {
        return false;
    }
    if (self->effectSound != nullptr) {
        return BufferedSoundWii_IsPlaying_004CF750(Effect(self));
    }
    if (!HasLoadedSlot(self) || self->channel == nullptr) {
        return false;
    }
    bool isPlaying;  // left unset, which shows only if FMOD fails without writing it
    int32_t result = imp_FMOD_Channel_isPlaying(self->channel, &isPlaying);
    if (result == kFmodErrInvalidHandle || result == kFmodErrChannelStolen) {
        return false;
    }
    if (result != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    return isPlaying;
}

// @fn 0x004C3EB0 al(ecx)
extern "C" uint8_t CriAdxStream_IsPaused_004C3EB0(neo_CriAdxStream* self)
{
    if (self->fmodSystem == nullptr) {
        return false;
    }
    if (self->effectSound != nullptr) {
        return CallThis<uint8_t>(VFUNC(Effect(self), kSoundIsPaused), Effect(self));
    }
    if (!HasLoadedSlot(self) || self->channel == nullptr) {
        return false;
    }
    bool isPaused;  // left unset, as in IsPlaying
    if (imp_FMOD_Channel_getPaused(self->channel, &isPaused) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    return isPaused;
}

// True when the stream was started and has played to its end.
// @fn 0x004C3F00 al(ecx)
extern "C" uint8_t CriAdxStream_IsFinished_004C3F00(neo_CriAdxStream* self)
{
    if (self->fmodSystem == nullptr) {
        return false;
    }
    if (self->effectSound != nullptr) {
        return CallThis<uint8_t>(VFUNC(Effect(self), kSoundIsFinished), Effect(self));
    }
    return self->channel != nullptr && !CriAdxStream_IsPlaying_004C3E50(self);
}

// The volume goes from 0 to 127.
// @fn 0x004C3F30 void(ecx,s0)
extern "C" void CriAdxStream_SetVolume_004C3F30(neo_CriAdxStream* self, int32_t volume)
{
    self->volume = volume;
    if (self->fmodSystem == nullptr) {
        return;
    }
    if (self->effectSound != nullptr) {
        BufferedSoundWii_SetVolume_004CF7F0(Effect(self), volume);
    } else if (self->channel != nullptr) {
        imp_FMOD_Channel_setVolume(self->channel, VolumeToFloat_004C4DE0(volume));
    }
}

// A scale of 0 is remembered but not applied.
// @fn 0x004C3F80 void(ecx,s0)
extern "C" void CriAdxStream_SetFrequencyScale_004C3F80(neo_CriAdxStream* self, float scale)
{
    self->frequencyScale = scale;
    if (self->fmodSystem == nullptr || self->channel == nullptr || scale == 0.0f) {
        return;
    }
    float frequency = (float)((double)scale * self->baseFrequency * self->frameRateScale);
    if (imp_FMOD_Channel_setFrequency(self->channel, frequency) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// Slows the stream down when the game's frame time is shorter than the real time that passed (both
// in milliseconds). Takes effect with the next SetFrequencyScale.
// @fn 0x004C3FD0 void(ecx,s0,s1)
extern "C" void CriAdxStream_SetFrameRateScale_004C3FD0(neo_CriAdxStream* self, uint32_t frameMs, uint32_t realMs)
{
    if (self->fmodSystem == nullptr || self->channel == nullptr) {
        return;
    }
    if (realMs > frameMs) {
        self->frameRateScale = (float)(1.0 / ((double)realMs / (double)frameMs));
    } else {
        self->frameRateScale = 1.0f;
    }
}

// Makes the stream a 2D sound. The direction worked out from the angle is not used.
// @fn 0x007D53B0 void(ecx,s0)
extern "C" void CriAdxStream_SetPan2D_007D53B0(neo_CriAdxStream* self, int32_t angle)
{
    float x;
    float y;
    AudioOutput_t_GetInstance_004C5140();
    AngleToVector_004C52D0(angle, &x, &y);
    self->is3D = false;
}

// @fn 0x004C4050 void(ecx,s0,s1)
extern "C" void CriAdxStream_SetMinMaxDistance_004C4050(neo_CriAdxStream* self, float minDistance, float maxDistance)
{
    self->minDistance = minDistance;
    self->maxDistance = maxDistance;
    if (self->fmodSystem == nullptr) {
        return;
    }
    if (self->effectSound != nullptr) {
        BufferedSoundWii_SetMinMaxDistance_004CF820(Effect(self), minDistance, maxDistance);
    } else if (self->channel != nullptr && self->is3D &&
               imp_FMOD_Channel_set3DMinMaxDistance(self->channel, minDistance, maxDistance) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// @fn 0x004C40C0 void(ecx,s0,s1,s2,s3:b)
extern "C" void CriAdxStream_SetPosition_004C40C0(neo_CriAdxStream* self, float x, float y, float z, bool is3D)
{
    self->position[0] = x;
    self->position[1] = y;
    self->positionSet = true;
    self->is3D = is3D;
    self->position[2] = z;
    if (!is3D || self->fmodSystem == nullptr) {
        return;
    }
    if (self->effectSound != nullptr) {
        BufferedSoundWii_SetPosition_004CF870(Effect(self), x, y, z, is3D);
    } else if (self->channel != nullptr) {
        Vec3 position = {x, y, z};
        Vec3 velocity = {0.0f, 0.0f, 0.0f};
        if (imp_FMOD_Channel_set3DAttributes(self->channel, &position, &velocity) != kFmodOk) {
            Audio_TrackPeakMemory_004CDEB0();
        }
    }
}

// How far a channel has played, in milliseconds; 1 if FMOD cannot say, 0 without a channel.
static inline uint32_t GetChannelPosition(void* fmodSystem, void* channel)
{
    if (fmodSystem == nullptr || channel == nullptr) {
        return 0;
    }
    uint32_t position = 1;
    if (imp_FMOD_Channel_getPosition(channel, &position, kFmodTimeUnitMs) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    return position;
}

// @fn 0x004C4170 eax(ecx)
extern "C" uint32_t CriAdxStream_GetPosition_004C4170(neo_CriAdxStream* self)
{
    if (self->fmodSystem != nullptr && self->effectSound != nullptr) {
        return GetChannelPosition(Effect(self)->fmodSystem, Effect(self)->fmodChannel);
    }
    return GetChannelPosition(self->fmodSystem, self->channel);
}

// Takes the stream off the global list.
// @fn 0x004C4880 void(ecx)
extern "C" void CriAdxStream_Destructor_004C4880(neo_CriAdxStream* self)
{
    self->vtable = (void**)vt_neo_CriAdxStream_0065AA68;
    neo_CriAdxStream* stream = self;
    List_Remove_007D8410(&g_AdxStreams_006F9D88, &stream);
    CriAudioStream_Destructor_00403B0F(self);
}

// @fn 0x004C4930 eax(ecx,s0:b)
extern "C" neo_CriAdxStream* CriAdxStream_ScalarDeletingDestructor_004C4930(neo_CriAdxStream* self, uint8_t flags)
{
    CriAdxStream_Destructor_004C4880(self);
    if ((flags & 1) != 0) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- CriAixStream ----

static inline bool HasChannel(const neo_CriAixStream* self)
{
    return self->fmodSystem != nullptr && self->sound != nullptr && self->channel != nullptr;
}

static inline void MuteAllTracks(neo_CriAixStream* self)
{
    for (int32_t track = 0; track < self->numTracks; track++) {
        CriAixStream_SetTrackVolume_004C4E30(self, track, kTrackMuted);
    }
}

// The array of track volumes is not freed.
// @fn 0x004C4B70 void(ecx)
extern "C" void CriAixStream_Destructor_004C4B70(neo_CriAixStream* self)
{
    self->vtable = (void**)vt_neo_CriAixStream_0065AABC;
    if (self->sound != nullptr) {
        imp_FMOD_Sound_release(self->sound);
    }
    CriAudioStream_Destructor_00403B0F(self);
}

// @fn 0x004C4C40 void(ecx)
extern "C" void CriAixStream_Stop_004C4C40(neo_CriAixStream* self)
{
    if (self->fmodSystem != nullptr) {
        if (self->channel != nullptr) {
            if (imp_FMOD_Channel_stop(self->channel) != kFmodOk) {
                Audio_TrackPeakMemory_004CDEB0();
            }
            self->channel = nullptr;
        }
        if (self->sound != nullptr) {
            if (imp_FMOD_Sound_release(self->sound) != kFmodOk) {
                Audio_TrackPeakMemory_004CDEB0();
            }
            self->sound = nullptr;
        }
    }
    if (self->nameCapacity > 0) {
        String_t_Dtor_005FDB40((String_t*)&self->name);
    }
}

// Starts a stream that was opened but not played yet.
// @fn 0x004C4CA0 void(ecx)
extern "C" void CriAixStream_PlayIfPending_004C4CA0(neo_CriAixStream* self)
{
    if (self->playPending) {
        CallThis<void>(VFUNC(self, kSoundPlay), self);
    }
}

// @fn 0x004C4CB0 void(ecx)
extern "C" void CriAixStream_Pause_004C4CB0(neo_CriAixStream* self)
{
    if (HasChannel(self) && imp_FMOD_Channel_setPaused(self->channel, 1) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    self->isPaused = true;
}

// @fn 0x004C4CE0 void(ecx)
extern "C" void CriAixStream_Resume_004C4CE0(neo_CriAixStream* self)
{
    if (HasChannel(self) && imp_FMOD_Channel_setPaused(self->channel, 0) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    self->isPaused = false;
}

// True once the stream has opened, and also when there is nothing to wait for.
// @fn 0x004C4D10 al(ecx)
extern "C" bool CriAixStream_IsReady_004C4D10(neo_CriAixStream* self)
{
    if (self->fmodSystem == nullptr || self->sound == nullptr) {
        return true;
    }
    int32_t openState;  // set by FMOD whenever it succeeds
    if (imp_FMOD_Sound_getOpenState(self->sound, &openState, nullptr, nullptr) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
        return false;
    }
    return openState == kFmodOpenStateReady;
}

// @fn 0x004C4D60 al(ecx)
extern "C" bool CriAixStream_IsActive_004C4D60(neo_CriAixStream* self)
{
    return !CallThis<bool>(VFUNC(self, kSoundIsFinished), self);
}

// @fn 0x007D5550 al(ecx)
extern "C" bool CriAixStream_IsPlaying_007D5550(neo_CriAixStream* self)
{
    if (!HasChannel(self)) {
        return false;
    }
    bool isPlaying = false;  // unset in the original, as in CriAdxStream_IsPlaying
    if (imp_FMOD_Channel_isPlaying(self->channel, &isPlaying) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    return isPlaying;
}

// True when the stream was started and has played to its end.
// @fn 0x004C4DB0 al(ecx)
extern "C" bool CriAixStream_IsFinished_004C4DB0(neo_CriAixStream* self)
{
    return HasChannel(self) && !CriAixStream_IsPlaying_007D5550(self);
}

// Volume 0..127 as 0..1, clamped.
// @fn 0x004C4DE0 st0(s0)
extern "C" float VolumeToFloat_004C4DE0(int32_t volume)
{
    float level = (float)(volume / 127.0);
    if (level < 0.0f) {
        return 0.0f;
    }
    if (level > 1.0f) {
        return 1.0f;
    }
    return level;
}

// All tracks start muted.
// @fn 0x004C4F00 eax(ecx,s0)
extern "C" neo_CriAixStream* CriAixStream_Constructor_004C4F00(neo_CriAixStream* self, uint32_t numTracks)
{
    self->vtable = (void**)vt_neo_CriAudioStream_0065AA14;
    String_t_String_t_005FDA60((String_t*)&self->name);
    self->numTracks = (int32_t)numTracks;
    self->vtable = (void**)vt_neo_CriAixStream_0065AABC;
    self->isPaused = false;
    uint64_t size = (uint64_t)numTracks * sizeof(int32_t);
    self->trackVolumes = Mem_Alloc_00580ED0((size >> 32) != 0 ? 0xFFFFFFFFu : (uint32_t)size);
    self->fmodSystem = g_FmodSystem_00700FB0;
    self->sound = nullptr;
    self->channel = nullptr;
    self->playPending = false;
    for (int32_t track = 0; track < self->numTracks; track++) {
        ((int32_t*)self->trackVolumes)[track] = kTrackMuted;
    }
    return self;
}

// @fn 0x004C4F80 eax(ecx,s0:b)
extern "C" neo_CriAixStream* CriAixStream_ScalarDeletingDestructor_004C4F80(neo_CriAixStream* self, uint8_t flags)
{
    CriAixStream_Destructor_004C4B70(self);
    if ((flags & 1) != 0) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Opens "<name>.fsb" with all tracks muted.
// @fn 0x004C4FA0 void(ecx,s0,s1:b)
extern "C" void CriAixStream_Open_004C4FA0(neo_CriAixStream* self, const char* name, bool isLooping)
{
    self->playPending = false;
    if (self->fmodSystem != nullptr) {
        char path[256];
        _snprintf(path, sizeof(path), "%s.fsb", name);
        CriAixStream_OpenFile_007D5400(self, path, isLooping);
    }
    MuteAllTracks(self);
}

// Opens nothing: it only sets a fixed name and mutes all tracks, whatever the caller asks for.
// @fn 0x007D55B0 void(ecx,s0,s1,s2)
extern "C" void CriAixStream_OpenSubStream_007D55B0(neo_CriAixStream* self, const char* /*container*/,
                                                    int32_t /*index*/, int32_t /*isLooping*/)
{
    CStrId_t_SetString_005FDD60((String_t*)&self->name, "FSB");
    MuteAllTracks(self);
}

// ---- AudioOutput_t ----

// @fn 0x004C5160 void(ecx)
extern "C" void AudioOutput_t_Init_004C5160(AudioOutput_t* self)
{
    if (!self->isInitialised) {
        self->isInitialised = true;
    }
}

// Direction of a pan angle: -15 is 0 degrees, 0 is 45 and 15 is 90.
// @fn 0x004C52D0 void(s0,s1,s2)
extern "C" void AngleToVector_004C52D0(int32_t angle, float* x, float* y)
{
    float radians = (float)((angle / 15.0 + 1.0) * 3.1415927410125732 * 0.25);
    *x = (float)cos(radians);
    *y = (float)sin(radians);
}

// @fn 0x004AE7C0 void()
extern "C" void AudioOutput_t_CreateInstance_004AE7C0()
{
    if (g_AudioOutput_006FC1A0 != nullptr) {
        return;
    }
    AudioOutput_t* memory = (AudioOutput_t*)Mem_Alloc_00580ED0(sizeof(AudioOutput_t));
    g_AudioOutput_006FC1A0 = memory != nullptr ? AudioOutput_t_Constructor_004C5150(memory) : nullptr;
}

// @fn 0x0042EB70 void()
extern "C" void AudioOutput_t_DestroyInstance_0042EB70()
{
    if (g_AudioOutput_006FC1A0 != nullptr) {
        Mem_Free_00580EF0(g_AudioOutput_006FC1A0);
    }
    g_AudioOutput_006FC1A0 = nullptr;
}
