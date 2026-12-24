// Buffered (fully loaded) FMOD sounds, the CEntitySound world entity, menu audio switching
// and the start-up and exit code of the sound globals.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CPedSoundData.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/ScriptSoundQueue_t.h"
#include "mh2/classes/ScriptSound_t.h"
#include "mh2/classes/StreamSoundPool_t.h"
#include "mh2/classes/StreamSoundSlot_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/neo_BufferedSoundWii.h"
#include "mh2/classes/neo_CEntitySound.h"

struct Heap_t;

// FMOD Ex results and flags used here.
enum {
    kFmodOk = 0,
    kFmodErrChannelStolen = 0xB,
    kFmodErrInvalidHandle = 0x24,
};

enum {
    kFmodOpenStateReady = 0,
    kFmodOpenStateUnset = 6,  // what the caller fills in before asking
};

// 3D, software, non-blocking, linear roll-off, low memory
constexpr uint32_t kBufferedSoundMode = 0x08210050;

// FMOD_CREATESOUNDEXINFO; only its size and the first subsound are filled in.
struct FmodCreateSoundInfo {
    int32_t size;
    uint32_t length;
    uint32_t fileOffset;
    int32_t numChannels;
    int32_t defaultFrequency;
    int32_t format;
    uint32_t decodeBufferSize;
    int32_t initialSubsound;
    int32_t numSubsounds;
    int32_t* inclusionList;
    int32_t inclusionListSize;
    void* pcmReadCallback;
    void* pcmSetPosCallback;
    void* nonBlockCallback;
    const char* dlsName;
    const char* encryptionKey;
    int32_t maxPolyphony;
    void* userData;
    int32_t suggestedSoundType;
    void* userOpen;
    void* userClose;
    void* userRead;
    void* userSeek;
    int32_t speakerMap;
    void* initialSoundGroup;
    uint32_t initialSeekPosition;
    uint32_t initialSeekPositionType;
};
MH2_OFFSET(FmodCreateSoundInfo, initialSubsound, 0x1C);
MH2_SIZE(FmodCreateSoundInfo, 0x6C);

// std::list<neo_BufferedSoundWii*>; the head node is a sentinel.
struct SoundListNode {
    SoundListNode* next;
    SoundListNode* prev;
    neo_BufferedSoundWii* sound;
};

struct SoundList {
    word_t allocator;
    SoundListNode* head;
    uint32_t size;
};
MH2_OFFSET(SoundList, head, 0x4);

// An FMOD event the driver plays (see AgeSnd_SetReverbSend_004CD840.cpp).
struct EventSlot {
    int32_t index;
    void* event;  // FMOD::Event
    int32_t state;
    uint32_t fmodState;
    bool is3D;
    Vec4 position;
    float volume;
    float pitch;
    int32_t bank;
    int32_t sample;
    bool isLooping;
};
MH2_OFFSET(EventSlot, position, 0x14);
MH2_SIZE(EventSlot, 0x38);

// A stream that holds a place in a global table (class name unknown).
struct CriStream {
    uint8_t unk_0[0x4];
    int32_t tableIndex;  // -1 when it has none
    uint8_t unk_8[0x10C];
    void* workBuffer;
    void* stream;  // object with a virtual destructor
};
MH2_OFFSET(CriStream, tableIndex, 0x4);
MH2_OFFSET(CriStream, workBuffer, 0x114);
MH2_OFFSET(CriStream, stream, 0x118);

constexpr int32_t kNumChannels = 256;
constexpr int32_t kNumOneShotEvents = 10;
constexpr int32_t kNumStreamSlots = 32;
constexpr int32_t kNumScriptSounds = 10;

enum HeliDistance { kHeliFar, kHeliMedium, kHeliClose, kNumHeliDistances };

enum MusicMode { kMusicFrontend = 0, kMusicLevel = 1, kMusicMode3 = 3 };

extern "C" {
// @abi 0x004CDEB0 void()
void Audio_TrackPeakMemory_004CDEB0();
// @abi 0x004C4DE0 st0(s0)
float VolumeToFloat_004C4DE0(int32_t volume);
// @abi 0x007D8410 void(ecx,s0)
void List_Remove_007D8410(SoundList* self, neo_BufferedSoundWii* const* value);
// @abi 0x007D8350 eax(ecx,s0,s1,s2)
SoundListNode* List_BuyNode_007D8350(SoundList* self, SoundListNode* next, SoundListNode* prev,
                                     neo_BufferedSoundWii* const* value);
// @abi 0x007D8520 void(ecx,s0)
void List_IncSize_007D8520(SoundList* self, uint32_t count);
// @abi 0x00403B0F eax(ecx)
word_t CriAudioStream_Destructor_00403B0F(neo_CriAudioStream* self);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00580E30 eax()
Heap_t* GetHeap_00580E30();
// @abi 0x00580D80 void(ecx,s0)
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
// @abi 0x004F2700 void(ecx)
void CEntitySoundData_Destructor_004F2700(CEntitySoundData* self);
// @abi 0x004E8350 void(ecx,s0)
void CEntity_PlaceInWorld_004E8350(CEntity* self, const Matrix* matrix);
// @abi 0x004E6750 eax(ecx,s0)
void* CEntity_Constructor_004E6750(CEntity* self, CTypeData* typeData);
// @abi 0x00535B20 void(ecx)
void CEntitySound_Destructor_00535B20(neo_CEntitySound* self);
// @abi 0x004C58B0 eax()
word_t cDMAudio_GetMusicMode_004C58B0();
// @abi 0x004C58A0 eax(s0)
word_t cDMAudio_SetMusicMode_004C58A0(word_t mode);
// @abi 0x004C5870 void()
void cDMAudio_PlayMenuMusic_004C5870();
// @abi 0x004C5880 void()
void cDMAudio_StopFrontendMusic_004C5880();
// @abi 0x004C3820 void(ecx)
void StreamSoundPool_t_Constructor_004C3820(StreamSoundPool_t* self);
// @abi 0x004BF270 void(ecx)
void cAudioManager_Terminate_004BF270(cAudioManager* self);
// @abi 0x004C7050 void(ecx)
void cMusicManager_Terminate_004C7050(cMusicManager* self);
// @abi 0x00635B60 void()
void StaticDtorChannelPositions_00635B60();
// @abi 0x00635B50 void()
void StaticDtorOneShotPositions_00635B50();

int32_t imp_FMOD_System_createSound(void* system, const char* name, uint32_t mode, FmodCreateSoundInfo* info,
                                    void** sound);
int32_t imp_FMOD_Sound_release(void* sound);
int32_t imp_FMOD_Sound_getOpenState(void* sound, int32_t* openState, uint32_t* percentBuffered, bool* starving);
int32_t imp_FMOD_Channel_setPaused(void* channel, int32_t paused);
int32_t imp_FMOD_Channel_getPaused(void* channel, bool* paused);
int32_t imp_FMOD_Channel_isPlaying(void* channel, bool* playing);
int32_t imp_FMOD_Channel_stop(void* channel);
int32_t imp_FMOD_Channel_setVolume(void* channel, float volume);
int32_t imp_FMOD_Channel_set3DMinMaxDistance(void* channel, float minDistance, float maxDistance);
int32_t imp_FMOD_Channel_set3DAttributes(void* channel, const Vec3* position, const Vec3* velocity);

extern uint8_t vt_neo_CriAudioStream_0065AA14[];
extern uint8_t vt_neo_BufferedSoundWii_0065B6D4[];
extern uint8_t vt_neo_CEntitySound_0066175C[];

extern void* g_FmodSystem_00700FB0;
extern int32_t g_BufferedSoundCounter_00704A38;
extern SoundList g_BufferedSounds_00704A3C;
extern int32_t g_EntitySoundCounter_00759300;
extern float g_HeliSoundVolumes_006A032C[kNumHeliDistances];
extern float g_HeliSoundRadii_006A0338[kNumHeliDistances];
extern int32_t g_MenuAudioActive_0075C9EC;
extern CriStream* g_CriStreams_0076D8E0[];
extern StreamSoundPool_t g_StreamSoundPool_006F9D98;
extern EventSlot g_Channels_00701008[kNumChannels];
extern EventSlot g_OneShotEvents_00704808[kNumOneShotEvents];
extern cAudioManager g_AudioManager_006EE908;
extern cMusicManager g_MusicManager_006FC1B8;
}

// ---- BufferedSoundWii ----

static inline bool HasChannel(const neo_BufferedSoundWii* self)
{
    return self->fmodSystem != nullptr && self->fmodSound != nullptr && self->fmodChannel != nullptr;
}

// @fn 0x004CF500 void(ecx)
extern "C" void BufferedSoundWii_Pause_004CF500(neo_BufferedSoundWii* self)
{
    if (HasChannel(self) && imp_FMOD_Channel_setPaused(self->fmodChannel, 1) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// @fn 0x004CF530 void(ecx)
extern "C" void BufferedSoundWii_Resume_004CF530(neo_BufferedSoundWii* self)
{
    if (HasChannel(self) && imp_FMOD_Channel_setPaused(self->fmodChannel, 0) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// Stops what is playing and starts loading a file in the background.
// @fn 0x004CF560 void(ecx,s0,s1)
extern "C" void BufferedSoundWii_Load_004CF560(neo_BufferedSoundWii* self, const char* fileName, int32_t /*unused*/)
{
    if (self->fmodSystem == nullptr) {
        return;
    }
    CallThis<void>(VFUNC(self, 0x8), self);  // Stop

    FmodCreateSoundInfo info;
    memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    info.initialSubsound = 0;
    int32_t result =
        imp_FMOD_System_createSound(self->fmodSystem, fileName, kBufferedSoundMode, &info, &self->fmodSound);
    if (result != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    Audio_TrackPeakMemory_004CDEB0();
    strncpy(self->fileName, fileName, sizeof(self->fileName));
    if (result != kFmodOk && self->fmodSound != nullptr) {
        imp_FMOD_Sound_release(self->fmodSound);
        self->fmodSound = nullptr;
    }
}

// True once the background loading has finished.
// @fn 0x004CF6F0 al(ecx)
extern "C" bool BufferedSoundWii_IsReady_004CF6F0(neo_BufferedSoundWii* self)
{
    if (self->fmodSystem == nullptr || self->fmodSound == nullptr) {
        return false;
    }
    int32_t openState = kFmodOpenStateUnset;
    if (imp_FMOD_Sound_getOpenState(self->fmodSound, &openState, nullptr, nullptr) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
        return false;
    }
    return openState == kFmodOpenStateReady;
}

// @fn 0x004CF730 al(ecx)
extern "C" bool BufferedSoundWii_IsLoaded_004CF730(neo_BufferedSoundWii* self)
{
    return self->fmodSystem != nullptr && self->fmodSound != nullptr;
}

// @fn 0x004CF750 al(ecx)
extern "C" bool BufferedSoundWii_IsPlaying_004CF750(neo_BufferedSoundWii* self)
{
    if (!HasChannel(self)) {
        return false;
    }
    bool isPlaying = false;  // the original leaves it unset, which shows only if FMOD fails without writing it
    int32_t result = imp_FMOD_Channel_isPlaying(self->fmodChannel, &isPlaying);
    if (result == kFmodErrInvalidHandle || result == kFmodErrChannelStolen) {
        return false;
    }
    if (result != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    return isPlaying;
}

// @fn 0x004CF790 al(ecx)
extern "C" bool BufferedSoundWii_IsPaused_004CF790(neo_BufferedSoundWii* self)
{
    if (!HasChannel(self)) {
        return false;
    }
    bool isPaused = false;  // unset in the original, as in IsPlaying
    if (imp_FMOD_Channel_getPaused(self->fmodChannel, &isPaused) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    return isPaused;
}

// True when the sound was started and has played to its end.
// @fn 0x004CF7D0 al(ecx)
extern "C" bool BufferedSoundWii_IsFinished_004CF7D0(neo_BufferedSoundWii* self)
{
    return self->fmodChannel != nullptr && !BufferedSoundWii_IsPlaying_004CF750(self);
}

// The volume goes from 0 to 127.
// @fn 0x004CF7F0 void(ecx,s0)
extern "C" void BufferedSoundWii_SetVolume_004CF7F0(neo_BufferedSoundWii* self, int32_t volume)
{
    void* channel = self->fmodChannel;
    self->volume = volume;
    if (channel != nullptr) {
        imp_FMOD_Channel_setVolume(channel, VolumeToFloat_004C4DE0(volume));
    }
}

// @fn 0x004CF820 void(ecx,s0,s1)
extern "C" void BufferedSoundWii_SetMinMaxDistance_004CF820(neo_BufferedSoundWii* self, float minDistance,
                                                            float maxDistance)
{
    self->minDistance = minDistance;
    self->maxDistance = maxDistance;
    if (self->fmodSystem != nullptr && self->is3D && self->fmodChannel != nullptr &&
        imp_FMOD_Channel_set3DMinMaxDistance(self->fmodChannel, minDistance, maxDistance) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// @fn 0x004CF870 void(ecx,s0,s1,s2,s3:b)
extern "C" void BufferedSoundWii_SetPosition_004CF870(neo_BufferedSoundWii* self, float x, float y, float z, bool is3D)
{
    self->position.x = x;
    self->position.y = y;
    self->is3D = is3D;
    self->position.z = z;
    if (is3D && self->fmodSystem != nullptr && self->fmodChannel != nullptr) {
        Vec3 position = {x, y, z};
        Vec3 velocity = {0.0f, 0.0f, 0.0f};
        if (imp_FMOD_Channel_set3DAttributes(self->fmodChannel, &position, &velocity) != kFmodOk) {
            Audio_TrackPeakMemory_004CDEB0();
        }
    }
}

// Stops and releases the sound and takes it off the global list.
// @fn 0x004CFBE0 void(ecx)
extern "C" void BufferedSoundWii_Destructor_004CFBE0(neo_BufferedSoundWii* self)
{
    self->vtable = (void**)vt_neo_BufferedSoundWii_0065B6D4;
    Audio_TrackPeakMemory_004CDEB0();
    if (self->fmodSystem != nullptr) {
        if (self->fmodChannel != nullptr) {
            imp_FMOD_Channel_stop(self->fmodChannel);
            self->fmodChannel = nullptr;
        }
        if (self->fmodSound != nullptr) {
            imp_FMOD_Sound_release(self->fmodSound);
            self->fmodSound = nullptr;
        }
    }
    neo_BufferedSoundWii* sound = self;
    List_Remove_007D8410(&g_BufferedSounds_00704A3C, &sound);
    Audio_TrackPeakMemory_004CDEB0();
    CriAudioStream_Destructor_00403B0F(self);
}

// @fn 0x004CFC40 eax(ecx,s0:b)
extern "C" neo_BufferedSoundWii* BufferedSoundWii_DeletingDtor_004CFC40(neo_BufferedSoundWii* self, uint8_t flags)
{
    BufferedSoundWii_Destructor_004CFBE0(self);
    if ((flags & 1) != 0) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Adds itself to the end of the global list. The only caller passes 1 channel, 24000 Hz and zeros.
// @fn 0x004CFCF0 eax(ecx,s0,s1,s2,s3:b,s4)
extern "C" neo_BufferedSoundWii* BufferedSoundWii_Constructor_004CFCF0(neo_BufferedSoundWii* self, int32_t numChannels,
                                                                       int32_t /*frequency*/, int32_t /*unused*/,
                                                                       bool is3D, int32_t /*unused*/)
{
    self->vtable = (void**)vt_neo_CriAudioStream_0065AA14;
    String_t_String_t_005FDA60((String_t*)&self->name);
    self->vtable = (void**)vt_neo_BufferedSoundWii_0065B6D4;
    AT(float, self, 0x134) = 0.0f;  // fourth word of the position
    self->position.z = 0.0f;
    self->position.y = 0.0f;
    self->position.x = 0.0f;
    self->numChannels = numChannels;
    self->is3D = is3D;
    self->volume = 0;

    neo_BufferedSoundWii* sound = self;
    SoundListNode* head = g_BufferedSounds_00704A3C.head;
    SoundListNode* node = List_BuyNode_007D8350(&g_BufferedSounds_00704A3C, head, head->prev, &sound);
    List_IncSize_007D8520(&g_BufferedSounds_00704A3C, 1);
    head->prev = node;
    node->prev->next = node;

    self->fmodSystem = g_FmodSystem_00700FB0;
    self->fmodChannel = nullptr;
    self->fmodSound = nullptr;
    AT(int32_t, self, 0x1C) = -1;
    self->serial = g_BufferedSoundCounter_00704A38;
    g_BufferedSoundCounter_00704A38 += 1;
    return self;
}

// ---- Entity sounds ----

// @fn 0x004F5820 eax(ecx,s0:b)
extern "C" CPedSoundData* CPedSoundData_ScalarDeletingDtor_004F5820(CPedSoundData* self, uint8_t flags)
{
    CEntitySoundData_Destructor_004F2700(self);
    if ((flags & 1) != 0) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Sets where the sound is heard. The radius setting becomes the radius rounded down.
// @fn 0x00535DB0 void(ecx,s0,s1)
extern "C" void CEntitySound_SetSphere_00535DB0(neo_CEntitySound* self, const float* position, float radius)
{
    self->position[0] = position[0];
    self->position[1] = position[1];
    self->position[2] = position[2];
    self->position[3] = position[3];
    self->radius = radius;
    self->radiusSquared = (float)((double)radius * radius);
    self->radiusSetting = (uint32_t)(int64_t)radius;
}

// @fn 0x00535E20 st0(ecx)
extern "C" double CEntitySound_GetRadius_00535E20(neo_CEntitySound* self)
{
    return (double)self->radiusSetting;
}

// @fn 0x00535E40 st0(ecx)
extern "C" double CEntitySound_GetVolume_00535E40(neo_CEntitySound* self)
{
    return (double)self->volume;
}

// Virtual slot 16: puts the entity in the world and its sound around the place it got.
// @fn 0x00535EA0 void(ecx,s0)
extern "C" void CEntitySound_Spawn_00535EA0(neo_CEntitySound* self, const Matrix* matrix)
{
    CEntity_PlaceInWorld_004E8350(self, matrix);
    float radius = (float)self->radiusSetting;
    const Frame_t* frame = ((Clump_t*)self->clump)->rootFrame;
    CEntitySound_SetSphere_00535DB0(self, frame->local.m[3], radius);
}

static inline void ClearVector1D0(neo_CEntitySound* self)
{
    AT(float, self, 0x1DC) = 0.0f;
    AT(float, self, 0x1D8) = 0.0f;
    AT(float, self, 0x1D4) = 0.0f;
    AT(float, self, 0x1D0) = 0.0f;
}

// @fn 0x00536280 eax(ecx,s0)
extern "C" neo_CEntitySound* CEntitySound_CEntitySound_00536280(neo_CEntitySound* self, CTypeData* typeData)
{
    CEntity_Constructor_004E6750(self, typeData);
    self->vtable = (void**)vt_neo_CEntitySound_0066175C;
    ClearVector1D0(self);
    self->radius = 0.0f;
    self->radiusSquared = 0.0f;
    self->position[3] = 0.0f;
    self->position[2] = 0.0f;
    self->position[1] = 0.0f;
    self->position[0] = 0.0f;
    ClearVector1D0(self);  // done twice in the original
    self->isStreamed = false;
    self->bankName = 10;
    String_t_String_t_005FDE50((String_t*)&self->sampleName, "");

    self->triggerTimeout = 1.0f;
    self->streamId = 0;
    self->fade = 0.0f;
    self->radiusSetting = 1;
    self->fadeTarget = 0.0f;
    self->volume = 1;
    self->triggerProbability = 0;
    AT(int32_t, self, 0x208) = 0;
    AT(int32_t, self, 0x20C) = 0;
    self->isPlaying = false;
    self->occlusionIgnorance = 1.0f;
    self->index = g_EntitySoundCounter_00759300;
    g_EntitySoundCounter_00759300 += 1;
    return self;
}

// @fn 0x00536370 eax(ecx,s0:b)
extern "C" neo_CEntitySound* CEntitySound_ScalarDeletingDtor_00536370(neo_CEntitySound* self, uint8_t flags)
{
    CEntitySound_Destructor_00535B20(self);  // the destructor
    if ((flags & 1) != 0) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Sets the volume and radius of the helicopter sample for one distance (from audiocnf.ini).
// @fn 0x00537990 void(s0,s1,s2)
extern "C" void SetHeliSoundDistance_00537990(String_t* distanceName, float volume, float radius)
{
    int32_t distance;
    if (String_t_Equals_005FDA80(distanceName, "FAR")) {
        distance = kHeliFar;
    } else if (String_t_Equals_005FDA80(distanceName, "MED")) {
        distance = kHeliMedium;
    } else if (String_t_Equals_005FDA80(distanceName, "CLOSE")) {
        distance = kHeliClose;
    } else {
        return;
    }
    g_HeliSoundVolumes_006A032C[distance] = volume;
    g_HeliSoundRadii_006A0338[distance] = radius;
}

// ---- Menu audio ----

// Changes from level audio to the menu's music, once.
// @fn 0x00547670 void()
extern "C" void PauseMenuAudio_00547670()
{
    if (g_MenuAudioActive_0075C9EC == 0 && (uint8_t)cDMAudio_GetMusicMode_004C58B0() != kMusicLevel) {
        cDMAudio_SetMusicMode_004C58A0(kMusicFrontend);
        cDMAudio_PlayMenuMusic_004C5870();
        g_MenuAudioActive_0075C9EC = 1;
    }
}

// Undoes PauseMenuAudio.
// @fn 0x005476D0 void()
extern "C" void ResumeMenuAudio_005476D0()
{
    if (g_MenuAudioActive_0075C9EC != 0) {
        if ((uint8_t)cDMAudio_GetMusicMode_004C58B0() == kMusicFrontend) {
            cDMAudio_StopFrontendMusic_004C5880();
            cDMAudio_SetMusicMode_004C58A0(kMusicMode3);
        }
        g_MenuAudioActive_0075C9EC = 0;
    }
}

// ---- Cri stream ----

// @fn 0x005843D0 void(ecx)
extern "C" void ReleaseSlot_005843D0(CriStream* self)
{
    if (self->tableIndex != -1) {
        g_CriStreams_0076D8E0[self->tableIndex] = nullptr;
    }
}

// @fn 0x005843F0 void(ecx)
extern "C" void CriStreamCleanup_005843F0(CriStream* self)
{
    ReleaseSlot_005843D0(self);
    if (self->stream != nullptr) {
        CallThis<void>(VFUNC(self->stream, 0x0), self->stream, 1);  // delete
    }
    void* workBuffer = self->workBuffer;
    Heap_t_Free_00580D80(GetHeap_00580E30(), workBuffer);
}

// ---- Start-up and exit ----

// Constructs the pool of streamed sounds.
// @fn 0x00632E70 void()
extern "C" void StaticInit_632E70_00632E70()
{
    StreamSoundPool_t* pool = &g_StreamSoundPool_006F9D98;
    StreamSoundSlot_t* slots = (StreamSoundSlot_t*)pool->slots;
    for (int32_t i = 0; i < kNumStreamSlots; i++) {
        StreamSoundSlot_t* slot = &slots[i];
        slot->sound = nullptr;
        slot->parentSound = nullptr;
        slot->ownsSound = true;
        slot->state = 0;
        slot->index = -1;
        slot->flag11C = false;
    }
    pool->nextSlot = 0;
    pool->isInitialised = false;
    StreamSoundPool_t_Constructor_004C3820(pool);
}

static inline void ClearPositions(EventSlot* slots, int32_t count)
{
    for (int32_t i = 0; i < count; i++) {
        slots[i].position.w = 0.0f;
        slots[i].position.z = 0.0f;
        slots[i].position.y = 0.0f;
        slots[i].position.x = 0.0f;
    }
}

// @fn 0x00632F00 void()
extern "C" void StaticInit_632F00_00632F00()
{
    ClearPositions(g_Channels_00701008, kNumChannels);
    atexit(StaticDtorChannelPositions_00635B60);
}

// @fn 0x00632F40 void()
extern "C" void StaticInit_632F40_00632F40()
{
    ClearPositions(g_OneShotEvents_00704808, kNumOneShotEvents);
    atexit(StaticDtorOneShotPositions_00635B50);
}

// Shuts the audio manager down if it still runs and frees the names of its script sounds.
// @fn 0x00635AF0 void()
extern "C" void StaticDtorAudioManager_00635AF0()
{
    cAudioManager* self = &g_AudioManager_006EE908;
    if (self->isInitialised != 0) {
        cAudioManager_Terminate_004BF270(self);
    }
    ScriptSoundQueue_t* queue = (ScriptSoundQueue_t*)self->scriptSounds;
    ScriptSound_t* pending = (ScriptSound_t*)queue->pending;
    String_t_Dtor_005FDB40((String_t*)&pending->sampleName);
    ScriptSound_t* entries = (ScriptSound_t*)queue->entries;
    for (int32_t i = kNumScriptSounds - 1; i >= 0; i--) {
        String_t_Dtor_005FDB40((String_t*)&entries[i].sampleName);
    }
}

// @fn 0x00635B20 void()
extern "C" void StaticDtorMusicManager_00635B20()
{
    cMusicManager* self = &g_MusicManager_006FC1B8;
    if (AT(int32_t, self, 0x84) != 0) {  // initialised
        cMusicManager_Terminate_004C7050(self);
    }
    String_t_Dtor_005FDB40((String_t*)((uint8_t*)self + 0x50));
}
