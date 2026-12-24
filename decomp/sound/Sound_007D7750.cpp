// Sound odds and ends: picking speech lines, volume fades, the FMOD event side of the AgeSnd
// driver (banks, channels, one-shots), blocking sound loads, the CEntitySound settings and
// the helicopter's rotor sound.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/CInstanceData_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/VolumeFader_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/neo_BufferedSoundWii.h"
#include "mh2/classes/neo_CEntitySound.h"
#include "mh2/classes/neo_CHelicopter.h"
#include "mh2/classes/tSampleInfo.h"
#include "mh2/classes/tSound.h"

// Data of command 4002.
struct PlayVoiceData {
    int32_t voice;
    int32_t bank;
    int32_t sample;
    float volume;
    int32_t pan;    // degrees
    int32_t pitch;  // cents
    int32_t isLooping;
};
MH2_SIZE(PlayVoiceData, 0x1C);

// Data of command 400B.
struct VoicePositionData {
    int32_t voice;
    float x, y, z;
    int32_t is3D;
};
MH2_SIZE(VoicePositionData, 0x14);

// An FMOD event the driver plays (see AgeSnd_SetReverbSend_004CD840.cpp).
struct EventSlot {
    int32_t index;
    void* event;  // FMOD::Event
    int32_t state;
    uint32_t fmodState;
    bool is3D;
    Vec3 position;
    uint8_t unk_20[0x4];
    float volume;
    float pitch;
    int32_t bank;
    int32_t sample;
    bool isLooping;
};
MH2_OFFSET(EventSlot, bank, 0x2C);
MH2_OFFSET(EventSlot, isLooping, 0x34);
MH2_SIZE(EventSlot, 0x38);

// An FMOD event project (.FEV) and its sound bank.
struct EventBank {
    bool isLoaded;
    int32_t field4;  // cleared when the bank is unloaded
    uint8_t unk_8[0x8];
    void* eventProject;  // FMOD::EventProject
    uint8_t unk_14[0x4];
    char name[128];
};
MH2_OFFSET(EventBank, eventProject, 0x10);
MH2_OFFSET(EventBank, name, 0x18);
MH2_SIZE(EventBank, 0x98);

enum {
    kNumSpeechContexts = 59,

    // Voice commands
    kVoicePlay = 0x4002,
    kVoiceStop = 0x4003,
    kVoicePause = 0x4004,
    kVoiceResume = 0x4005,
    kVoiceVolume = 0x4006,
    kVoicePitch = 0x400A,
    kVoicePosition = 0x400B,
    kVoiceReverbSend = 0x400E,

    // Voice and event states
    kStatePlaying = 0x11,
    kStatePlayingLoop = 0x12,
    kStateStopped = 0x13,
    kStatePaused = 0x14,
    kStatePausedLoop = 0x15,

    kNumChannels = 64,
    kNumOneShotEvents = 10,
    kNumBanks = 32,

    // FMOD results and values
    kFmodOk = 0,
    kFmodErrInvalidHandle = 0x24,
    kFmodError25 = 0x25,  // expected when an event starts, and not reported
    kFmodOpenStateReady = 0,
    kFmodChannelFree = -1,
    kEventPropertyOneShot = 0x1C,
    kEventStateLoading = 2,

    // Byte offsets in vtables
    kEventProjectRelease = 0x00,
    kEventProjectGetGroupByIndex = 0x0C,
    kEventProjectGetNumGroups = 0x10,
    kEventProjectGetEvent = 0x18,
    kEventGroupFreeEventData = 0x08,
    kEventGroupGetState = 0x38,
    kSoundRelease = 0x08,
    kSoundIsReady = 0x18,

    kMaxSoundSetting = 0x7F,

    kEntityFlag800 = 0x800,  // the helicopter makes no sound with it
    kHelicopterBank = 8,
    kHelicopterCounter = 10,  // first of three
    kNumHeliDistances = 3,

    kNumSampleManagerHandles = 34,
};

// 3D, software, non-blocking, linear roll-off, low memory
constexpr uint32_t kBufferedSoundMode = 0x08210050;

extern "C" {
int32_t cSpeechManager_GetContextOffset_00414B80(cSpeechManager* self, int32_t character, int32_t context);
int32_t Random_00401000();
uint32_t Clock_t_GetElapsedMs_004B1840();
// @abi 0x004CDEB0 void()
void Audio_TrackPeakMemory_004CDEB0();
void Audio_Update_004CDF10();
// @abi 0x0054A770 al(s0:b)
bool CheckDiscStatus_0054A770(bool a1);
void AgeSnd_DebugPrintf_0044B920(const char* format, ...);

void SetChannelVolume_004CE2F0(int32_t channel, float volume);
void SetChannelPitch_004CE340(int32_t channel, int32_t cents);
void SetChannelPosition_004CE3D0(int32_t channel, float x, float y, float z, bool is3D);
void ApplyChannelPosition_004CE410(int32_t channel);
void StopChannel_004CE230(int32_t channel);
// @abi 0x004CEEE0 eax(s0,s1,s2,s3,s4)
int32_t EventCallback_004CEEE0(void* event, int32_t type, void* param1, void* param2, void* userData);

bool BufferedSoundWii_IsPlaying_004CF750(neo_BufferedSoundWii* self);
void BufferedSoundWii_SetVolume_004CF7F0(neo_BufferedSoundWii* self, int32_t volume);
void BufferedSoundWii_SetPosition_004CF870(neo_BufferedSoundWii* self, float x, float y, float z, bool is3D);
void BufferedSoundWii_SetMinMaxDistance_004CF820(neo_BufferedSoundWii* self, float minDistance, float maxDistance);

bool CInstanceData_t_GetBool_00586D50(CInstanceData_t* self, const char* name, bool* value);
// @abi 0x00586DE0 al(ecx,s0,s1)
bool CInstanceData_t_GetInt_00586DE0(CInstanceData_t* self, const char* name, int32_t* value);
bool CInstanceData_t_GetString_00586F20(CInstanceData_t* self, const char* name, String_t* value);
bool CInstanceData_t_GetFloat_00586E80(CInstanceData_t* self, const char* name, float* value);

// The writers return the number of bytes written.
void* CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(CInstanceDataWriter_t* self, void* cursor);
int32_t CInstanceDataWriter_t_WriteBoolParam_00587820(CInstanceDataWriter_t* self, const char* name, uint8_t value);
int32_t CInstanceDataWriter_t_WriteIntParam_005877A0(CInstanceDataWriter_t* self, const char* name, int32_t value);
int32_t CInstanceDataWriter_t_WriteStringParam_00587760(CInstanceDataWriter_t* self, const char* name,
                                                        const char* value);
int32_t CInstanceDataWriter_t_WriteFloatParam_005877E0(CInstanceDataWriter_t* self, const char* name, float value);
void NullStub_004E1150();

float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position);
// @abi 0x004D5470 st0(s0)
float GetListenerOcclusion_004D5470(const float* position);
bool cSampleManager_GetSampleInfo_007D5FB0(cSampleManager* self, int32_t bank, const char* name, tSampleInfo* info,
                                           int32_t unused);
// @abi 0x004BDE50 al(s0:b,s1,s2)
uint8_t cAudioManager_ComputeVolume_004BDE50(uint8_t emittingVolume, float radius, float distance);
// @abi 0x007D3F10 void(ecx)
void cAudioManager_AddSampleToRequestedQueue_007D3F10(cAudioManager* self);

int32_t imp_FMOD_System_createSound(void* system, const char* name, uint32_t mode, void* info, void** sound);
int32_t imp_FMOD_System_playSound(void* system, int32_t channelIndex, void* sound, bool paused, void** channel);
int32_t imp_FMOD_Sound_getOpenState(void* sound, int32_t* openState, uint32_t* percentBuffered, bool* starving);
int32_t imp_FMOD_Sound_release(void* sound);
int32_t imp_FMOD_Channel_getFrequency(void* channel, float* frequency);
int32_t imp_FMOD_Channel_setPriority(void* channel, int32_t priority);
int32_t imp_FMOD_Event_setVolume(void* event, float volume);
int32_t imp_FMOD_Event_start(void* event);
int32_t imp_FMOD_Event_setPaused(void* event, bool paused);
int32_t imp_FMOD_Event_setCallback(void* event, int32_t (*callback)(void*, int32_t, void*, void*, void*),
                                   void* userData);
int32_t imp_FMOD_Event_setUserData(void* event, void* userData);
int32_t imp_FMOD_Event_getPropertyByIndex(void* event, int32_t index, void* value, bool thisInstance);
int32_t imp_CloseHandle(void* handle);

extern EventBank g_EventBanks_006FFCA0[kNumBanks];
extern EventSlot g_Channels_00701008[kNumChannels];
extern EventSlot g_OneShotEvents_00704808[kNumOneShotEvents];
extern char g_EventUserData_00696F78[];  // "c"

extern cAudioManager g_AudioManager_006EE908;
extern cSampleManager g_SampleManager_006FC2E0;
extern float g_HeliSoundVolumes_006A032C[kNumHeliDistances];
extern float g_HeliSoundRadii_006A0338[kNumHeliDistances];
}

// Rounds towards zero and keeps the low 32 bits, as the original's conversions do.
static inline int32_t ToInt(double value)
{
    return (int32_t)(int64_t)value;
}

// Reports an FMOD call that failed.
static inline void CheckFmod(int32_t result)
{
    if (result != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// ---- Speech and fades ----

// Picks one of a character's lines for a context, not one used before until all have been
// used, and not the last one again. Returns the line's index, or -1 if there is none.
// @fn 0x007D7750 eax(ecx,s0,s1)
extern "C" int32_t cSpeechManager_PickRandomLine_007D7750(cSpeechManager* self, int32_t character, int32_t context)
{
    if (character == -1) {
        return -1;
    }
    int32_t firstLine = cSpeechManager_GetContextOffset_00414B80(self, character, context);
    int32_t numLines = cSpeechManager_GetContextOffset_00414B80(self, character, context + 1) - firstLine;
    if (numLines == 0) {
        return -1;
    }
    int32_t slot = character * kNumSpeechContexts + context;
    if (numLines == 1) {
        self->lastLine[slot] = 0;
        return firstLine;
    }

    uint32_t used = self->usedLines[slot];
    int32_t last = (int8_t)self->lastLine[slot];
    int32_t numUnused = 0;
    for (int32_t i = 0; i < numLines; i++) {
        if ((used & (1u << (i & 31))) == 0) {
            numUnused++;
        }
    }

    int32_t line = 0;
    if (numUnused > 0) {
        do {
            line = (int32_t)((uint32_t)Random_00401000() % (uint32_t)numLines);
        } while ((used & (1u << (line & 31))) != 0 || line == last);
        self->usedLines[slot] |= 1u << (line & 31);
        self->lastLine[slot] = (uint8_t)line;
    }
    if (numUnused == 1) {
        self->usedLines[slot] = 0;  // that was the last one: start over
    }
    return firstLine + line;
}

// Moves the fade on to the current time. False once there is nothing left to fade.
// @fn 0x004CD3D0 al(ecx)
extern "C" bool VolumeFader_t_Update_004CD3D0(VolumeFader_t* self)
{
    if (!self->isActive || !(self->progress < 1.0f) || !((float)fabs(self->delta) > 0.0f)) {
        self->progress = 1.0f;
        self->isActive = false;
        return false;
    }

    uint32_t elapsed = Clock_t_GetElapsedMs_004B1840() - self->startTime;
    float seconds = (float)((double)elapsed / 1000.0);
    self->progress = seconds;
    if (self->duration == 0.0f) {
        self->progress = 1.0f;
    } else {
        self->progress = (float)((double)seconds / self->duration);
    }
    if (self->progress >= 1.0f) {
        self->progress = 1.0f;
        self->isActive = false;
    }

    float amount = self->progress;
    if (self->power != 1.0f) {
        amount = (float)pow(amount, self->power);
    }
    self->value = (float)((double)amount * self->delta + self->from);
    return true;
}

// ---- FMOD events ----

// Plays an event in a free one-shot slot; does nothing when all are taken.
// @fn 0x004CE120 void(s0,s1,s2)
extern "C" void PlayOneShotEvent_004CE120(int32_t bank, int32_t sample, float volume)
{
    if (!g_EventBanks_006FFCA0[bank].isLoaded) {
        return;
    }
    int32_t index = 0;
    while (g_OneShotEvents_00704808[index].event != nullptr || g_OneShotEvents_00704808[index].state != kStateStopped) {
        index++;
        if (index >= kNumOneShotEvents) {
            return;
        }
    }

    EventSlot* slot = &g_OneShotEvents_00704808[index];
    void* project = g_EventBanks_006FFCA0[bank].eventProject;
    if (CallStd<int32_t>(VFUNC(project, kEventProjectGetEvent), project, sample, (int32_t)0, &slot->event) != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
        return;
    }
    void* event = slot->event;
    CheckFmod(imp_FMOD_Event_setVolume(event, volume));
    int32_t result = imp_FMOD_Event_start(event);
    if (result == kFmodOk) {
        slot->state = kStatePlaying;
        return;
    }
    if (result != kFmodError25) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    slot->event = nullptr;
    slot->state = kStateStopped;
}

// True when none of the bank's event groups is still loading.
// @fn 0x004CE800 al(s0)
extern "C" bool IsBankReady_004CE800(int32_t bank)
{
    EventBank* entry = &g_EventBanks_006FFCA0[bank];
    void* project = entry->eventProject;
    if (project == nullptr) {
        return false;
    }
    int32_t numGroups = 0;
    CheckFmod(CallStd<int32_t>(VFUNC(project, kEventProjectGetNumGroups), project, &numGroups));

    // The original leaves these two unset, which shows only if FMOD fails without writing them.
    void* group = nullptr;
    uint32_t state = 0;
    for (int32_t i = 0; i < numGroups; i++) {
        project = entry->eventProject;
        CheckFmod(CallStd<int32_t>(VFUNC(project, kEventProjectGetGroupByIndex), project, i, (int32_t)0, &group));
        CheckFmod(CallStd<int32_t>(VFUNC(group, kEventGroupGetState), group, &state));
        if ((state & kEventStateLoading) != 0) {
            return false;
        }
    }
    return true;
}

// Frees the data of the bank's event groups and releases its project.
// @fn 0x004CE8B0 void(s0)
extern "C" void UnloadBank_004CE8B0(int32_t bank)
{
    EventBank* entry = &g_EventBanks_006FFCA0[bank];
    if (entry->isLoaded) {
        Audio_TrackPeakMemory_004CDEB0();
        void* project = entry->eventProject;
        int32_t numGroups = 0;
        CheckFmod(CallStd<int32_t>(VFUNC(project, kEventProjectGetNumGroups), project, &numGroups));

        void* group = nullptr;  // unset in the original, as in IsBankReady
        for (int32_t i = 0; i < numGroups; i++) {
            project = entry->eventProject;
            CheckFmod(CallStd<int32_t>(VFUNC(project, kEventProjectGetGroupByIndex), project, i, (int32_t)1, &group));
            // No event in particular, and wait until it is done.
            CheckFmod(CallStd<int32_t>(VFUNC(group, kEventGroupFreeEventData), group, (void*)nullptr, (int32_t)1));
            Audio_TrackPeakMemory_004CDEB0();
        }

        project = entry->eventProject;
        if (project != nullptr) {
            CheckFmod(CallStd<int32_t>(VFUNC(project, kEventProjectRelease), project));
        }
        Audio_TrackPeakMemory_004CDEB0();
    }
    entry->name[0] = '\0';
    entry->eventProject = nullptr;
    entry->isLoaded = false;
    entry->field4 = 0;
}

// Starts an event on a channel. The pan is not used, nor is the caller's loop flag: the event
// itself says whether it loops.
// @fn 0x004CEFD0 void(s0,s1,s2,s3,s4,s5,s6)
extern "C" void StartChannel_004CEFD0(int32_t channel, int32_t bank, int32_t sample, float volume, int32_t /*pan*/,
                                      int32_t pitch, int32_t /*isLooping*/)
{
    if (!g_EventBanks_006FFCA0[bank].isLoaded) {
        return;
    }
    EventSlot* slot = &g_Channels_00701008[channel];
    void* project = g_EventBanks_006FFCA0[bank].eventProject;
    if (CallStd<int32_t>(VFUNC(project, kEventProjectGetEvent), project, sample, (int32_t)0, &slot->event) != kFmodOk) {
        return;
    }

    void* event = slot->event;
    CheckFmod(imp_FMOD_Event_setCallback(event, EventCallback_004CEEE0, slot));
    // One event of bank 4 is marked; what reads the mark is not known.
    imp_FMOD_Event_setUserData(event, bank == 4 && sample == 0x26 ? g_EventUserData_00696F78 : nullptr);
    slot->bank = bank;
    slot->sample = sample;
    SetChannelVolume_004CE2F0(channel, volume);
    SetChannelPitch_004CE340(channel, pitch);
    ApplyChannelPosition_004CE410(channel);

    int32_t result = imp_FMOD_Event_start(event);
    if (result != kFmodOk) {
        if (result != kFmodError25) {
            Audio_TrackPeakMemory_004CDEB0();
        }
        slot->state = kStateStopped;
        slot->isLooping = false;
        return;
    }
    int32_t isOneShot = 1;
    if (imp_FMOD_Event_getPropertyByIndex(event, kEventPropertyOneShot, &isOneShot, false) == kFmodOk && isOneShot == 0) {
        slot->isLooping = true;
        slot->state = kStatePlayingLoop;
    } else {
        slot->state = kStatePlaying;
        slot->isLooping = false;
    }
}

// Pauses or resumes a channel's event (004CE290 in the original).
static inline void SetChannelPaused(int32_t channel, bool paused)
{
    EventSlot* slot = &g_Channels_00701008[channel];
    if (slot->event == nullptr) {
        return;
    }
    imp_FMOD_Event_setPaused(slot->event, paused);
    if (paused) {
        slot->state = slot->state == kStatePlayingLoop ? kStatePausedLoop : kStatePaused;
    } else {
        slot->state = slot->state == kStatePausedLoop ? kStatePlayingLoop : kStatePlaying;
    }
}

// Carries out a voice command of the AgeSnd driver. The first word of the data is the channel.
// @fn 0x004CF110 void(s0:w,s1)
extern "C" void HandleSfxCommand_004CF110(uint16_t command, const void* data)
{
    int32_t channel = *(const int32_t*)data;
    switch (command) {
    case kVoicePlay: {
        const PlayVoiceData* play = (const PlayVoiceData*)data;
        StartChannel_004CEFD0(channel, play->bank, play->sample, play->volume, play->pan, play->pitch, play->isLooping);
        break;
    }
    case kVoiceStop:
        StopChannel_004CE230(channel);
        break;
    case kVoicePause:
        SetChannelPaused(channel, true);
        break;
    case kVoiceResume:
        SetChannelPaused(channel, false);
        break;
    case kVoiceVolume:
        SetChannelVolume_004CE2F0(channel, ((const float*)data)[1]);
        break;
    case kVoicePitch:
        SetChannelPitch_004CE340(channel, ((const int32_t*)data)[1]);
        break;
    case kVoicePosition: {
        const VoicePositionData* position = (const VoicePositionData*)data;
        SetChannelPosition_004CE3D0(channel, position->x, position->y, position->z, position->is3D != 0);
        break;
    }
    // Known commands that do nothing on the PC
    case 0x2002:
    case 0x2007:
    case 0x2008:
    case 0x2009:
    case 0x200A:
    case 0x200B:
    case 0x200D:
    case 0x200E:
    case 0x4007:
    case kVoiceReverbSend:
        break;
    default:
        AgeSnd_DebugPrintf_0044B920("AgeSnd: system_pc: Not a pc sound command SfxNum = %d, command = %d\n", channel,
                                    (int32_t)command);
        break;
    }
}

// ---- BufferedSoundWii ----

// Loads a sound file and waits until it is ready. Keeps trying for as long as FMOD cannot
// open the file or the disc is missing.
// @fn 0x004CF600 al(ecx,s0,s1)
extern "C" bool BufferedSoundWii_LoadBlocking_004CF600(neo_BufferedSoundWii* self, const char* fileName,
                                                       int32_t /*unused*/)
{
    if (self->fmodSystem == nullptr) {
        return false;
    }
    CallThis<void>(VFUNC(self, kSoundRelease), self);
    Audio_TrackPeakMemory_004CDEB0();

    for (;;) {
        while (CheckDiscStatus_0054A770(false)) {
        }
        if (imp_FMOD_System_createSound(self->fmodSystem, fileName, kBufferedSoundMode, nullptr, &self->fmodSound) ==
            kFmodOk) {
            break;
        }
        Audio_TrackPeakMemory_004CDEB0();
    }

    int32_t result = kFmodErrInvalidHandle;
    if (self->fmodSound != nullptr) {
        bool isReady = false;
        bool discError = false;
        int32_t openState;  // not set here in the original either
        do {
            if (!discError) {
                result = imp_FMOD_Sound_getOpenState(self->fmodSound, &openState, nullptr, nullptr);
                if (result != kFmodOk) {
                    Audio_TrackPeakMemory_004CDEB0();
                } else if (openState == kFmodOpenStateReady) {
                    isReady = true;
                }
            }
            discError = CheckDiscStatus_0054A770(false);
            Audio_Update_004CDF10();
        } while (!isReady);
    }

    Audio_TrackPeakMemory_004CDEB0();
    strncpy(self->fileName, fileName, sizeof(self->fileName));
    if (result == kFmodOk) {
        return true;
    }
    if (self->fmodSound != nullptr) {
        imp_FMOD_Sound_release(self->fmodSound);
        self->fmodSound = nullptr;
    }
    return false;
}

// Starts the sound if it is ready and not playing yet, and gives the new channel its settings.
// @fn 0x004CF940 void(ecx)
extern "C" void BufferedSoundWii_Play_004CF940(neo_BufferedSoundWii* self)
{
    if (!CallThis<bool>(VFUNC(self, kSoundIsReady), self) || BufferedSoundWii_IsPlaying_004CF750(self)) {
        return;
    }
    if (self->fmodSystem == nullptr || self->fmodSound == nullptr) {
        return;
    }
    CheckFmod(imp_FMOD_System_playSound(self->fmodSystem, kFmodChannelFree, self->fmodSound, false, &self->fmodChannel));
    if (self->fmodChannel == nullptr) {
        return;
    }
    BufferedSoundWii_SetVolume_004CF7F0(self, self->volume);
    BufferedSoundWii_SetPosition_004CF870(self, self->position.x, self->position.y, self->position.z, self->is3D);
    BufferedSoundWii_SetMinMaxDistance_004CF820(self, self->minDistance, self->maxDistance);
    CheckFmod(imp_FMOD_Channel_getFrequency(self->fmodChannel, &self->frequency));
    CheckFmod(imp_FMOD_Channel_setPriority(self->fmodChannel, 0));
}

// ---- CEntitySound ----

// @fn 0x00535B50 void(ecx,s0)
extern "C" void CEntitySound_LoadSettings_00535B50(neo_CEntitySound* self, CInstanceData_t* settings)
{
    CInstanceData_t_GetBool_00586D50(settings, "Is Streamed", &self->isStreamed);
    CInstanceData_t_GetInt_00586DE0(settings, "Stream Id", &self->streamId);
    CInstanceData_t_GetInt_00586DE0(settings, "Bank Name", &self->bankName);
    CInstanceData_t_GetString_00586F20(settings, "Name in Samplebank", (String_t*)&self->sampleName);
    CInstanceData_t_GetInt_00586DE0(settings, "Volume", (int32_t*)&self->volume);
    CInstanceData_t_GetInt_00586DE0(settings, "Radius", (int32_t*)&self->radiusSetting);
    CInstanceData_t_GetInt_00586DE0(settings, "Trigger Probability", (int32_t*)&self->triggerProbability);
    CInstanceData_t_GetFloat_00586E80(settings, "Trigger Timeout", &self->triggerTimeout);
    CInstanceData_t_GetFloat_00586E80(settings, "Occlusion Ignorance", &self->occlusionIgnorance);
    if (self->occlusionIgnorance < 0.0f) {
        self->occlusionIgnorance = 0.0f;
    }
    if (self->occlusionIgnorance > 1.0f) {
        self->occlusionIgnorance = 1.0f;
    }

    // The messages are built and never shown.
    char message[256];
    if (self->volume > kMaxSoundSetting) {
        _snprintf(message, sizeof(message), "Volume of sound entity %s is out of range!", self->name);
    }
    if (self->radiusSetting > kMaxSoundSetting) {
        _snprintf(message, sizeof(message), "Radius of sound entity %s is out of range!", self->name);
    }
}

// Writes the settings LoadSettings reads; returns the number of bytes.
// @fn 0x00535CB0 eax(ecx,s0)
extern "C" int32_t CEntitySound_SaveSettings_00535CB0(neo_CEntitySound* self, void* cursor)
{
    CInstanceDataWriter_t writer;
    CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(&writer, cursor);
    int32_t bytes = CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Is Streamed", self->isStreamed);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Stream Id", self->streamId);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Bank Name", self->bankName);
    bytes += CInstanceDataWriter_t_WriteStringParam_00587760(&writer, "Name in Samplebank", self->sampleName);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Volume", (int32_t)self->volume);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Radius", (int32_t)self->radiusSetting);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Trigger Probability",
                                                          (int32_t)self->triggerProbability);
    bytes += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "Trigger Timeout", self->triggerTimeout);
    bytes += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "Occlusion Ignorance", self->occlusionIgnorance);
    NullStub_004E1150();  // the writer's empty destructor
    return bytes;
}

// ---- CHelicopter ----

// Queues the far, medium and close rotor loops, each with its own radius, while the
// listener is near enough to hear the first.
// @fn 0x005374A0 void(ecx)
extern "C" void CHelicopter_UpdateSound_005374A0(neo_CHelicopter* self)
{
    if ((self->flags & kEntityFlag800) != 0) {
        return;
    }
    const char* const sampleNames[kNumHeliDistances] = {"CHOPPERFAR_LP", "CHOPPERMED_LP", "CHOPPERCLOSE_LP"};
    cAudioManager* audio = &g_AudioManager_006EE908;
    Clump_t* clump = (Clump_t*)self->clump;

    float distance = (float)sqrt(cAudioManager_GetDistanceSquared_004B89D0(audio, clump->rootFrame->local.m[3]));
    int32_t closest = -1;  // only tells whether any loop can be heard
    for (int32_t i = 0; i < kNumHeliDistances && g_HeliSoundRadii_006A0338[i] > distance; i++) {
        closest = i;
    }
    if (closest == -1) {
        return;
    }

    clump = (Clump_t*)self->clump;
    float occlusion = GetListenerOcclusion_004D5470(clump->rootFrame->local.m[3]);
    float loudness = (float)((double)occlusion * 4.0);

    tSound* sound = (tSound*)audio->sampleQueue;
    tSampleInfo info;  // keeps the previous sample's data if a lookup fails
    for (int32_t i = 0; i < kNumHeliDistances; i++) {
        uint8_t emittingVolume = (uint8_t)ToInt(g_HeliSoundVolumes_006A032C[i]);
        float radius = g_HeliSoundRadii_006A0338[i];
        sound->bankIndex = kHelicopterBank;
        cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, kHelicopterBank, sampleNames[i], &info, 1);

        const float* position = ((Clump_t*)self->clump)->rootFrame->local.m[3];
        sound->position[0] = position[0];
        sound->position[1] = position[1];
        sound->position[2] = position[2];
        sound->position[3] = position[3];
        sound->distance = distance;
        uint8_t volume = cAudioManager_ComputeVolume_004BDE50(emittingVolume, radius, distance);
        sound->occlusion = loudness > 1.0f ? 1.0f : loudness;
        sound->occlusionSteps = 0xFE;
        sound->volume = (uint8_t)ToInt((double)volume * sound->occlusion);
        sound->entityIndex = self->soundEntityId;
        sound->sampleIndex = info.index;
        sound->counter = (uint16_t)(kHelicopterCounter + i);
        sound->is2D = 0;
        sound->releasingVolumeModifier = 0;
        sound->loopCount = 0;
        sound->pitch = 0.0f;
        sound->releaseTimer = 0x78;
        sound->speedMultiplier = 0.0f;
        sound->emittingVolume = emittingVolume;
        sound->loopStart = 0;
        sound->radius = radius;
        sound->loopEnd = -1;
        sound->releasingSound = 0;
        sound->reverb = 1;
        sound->handle = nullptr;
        sound->reflectionDelay = 0;
        sound->requireReflection = 0;
        cAudioManager_AddSampleToRequestedQueue_007D3F10(audio);
    }
}

// ---- Exit ----

// Closes the sample manager's handles: eight neighbouring arrays of 4, 4, 2, 6, 4, 6, 6
// and 2 entries of 0x14 bytes, each starting with its handle.
// @fn 0x00635B30 void()
extern "C" void StaticDtorSampleManager_00635B30()
{
    for (int32_t i = 0; i < kNumSampleManagerHandles; i++) {
        imp_CloseHandle(AT(void*, &g_SampleManager_006FC2E0, 0x188 + i * 0x14));
    }
}
