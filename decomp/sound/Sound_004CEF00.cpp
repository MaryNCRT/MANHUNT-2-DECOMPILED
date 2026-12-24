// The PC side of the AgeSnd driver: carries out a buffer of commands on FMOD and reports the
// states of banks and voices back. Also the sound entity that levels place in the world.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/neo_CEntitySound.h"
#include "mh2/classes/tSampleInfo.h"
#include "mh2/classes/tSound.h"

// One command: the header, then its data.
struct AgeSndCommand {
    uint8_t category;  // 0 ends the buffer
    uint8_t numWords;  // size with this header, in 32-bit words
    uint16_t command;
    int32_t data[1];
};
MH2_OFFSET(AgeSndCommand, data, 0x4);

// What the driver reports back after processing a command buffer (see AgeSnd_SetReverbSend_004CD840.cpp).
struct AgeSndStatus {
    int16_t processed;  // 1 once the buffer was handled
    int16_t systemEvent;
    int8_t bankStates[32];
    uint8_t unk_24[0x42];
    int8_t voiceStates[256];
    uint8_t unk_166[0x46A];
};
MH2_OFFSET(AgeSndStatus, bankStates, 0x4);
MH2_OFFSET(AgeSndStatus, voiceStates, 0x66);
MH2_SIZE(AgeSndStatus, 0x5D0);

// Data of command 1007.
struct LoadBankData {
    int32_t bank;
    int32_t unk_4;
    char fileName[504];
};
MH2_SIZE(LoadBankData, 0x200);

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
MH2_OFFSET(EventSlot, position, 0x14);
MH2_OFFSET(EventSlot, volume, 0x24);
MH2_SIZE(EventSlot, 0x38);

// An FMOD event project (.FEV) and its sound bank.
struct EventBank {
    bool isLoaded;
    int32_t field4;
    int32_t field8;
    uint8_t unk_C[0x4];
    void* eventProject;  // FMOD::EventProject
    int32_t field14;
    char name[128];
};
MH2_OFFSET(EventBank, eventProject, 0x10);
MH2_OFFSET(EventBank, name, 0x18);
MH2_SIZE(EventBank, 0x98);

enum {
    kAgeSndSystem = 1,  // command categories
    kAgeSndVoice = 2,
    kAgeSndVoice3 = 3,  // handled like kAgeSndVoice

    // System commands
    kAgeSndStart = 0x1000,
    kAgeSndStop = 0x1001,
    kAgeSndUnloadAllBanks = 0x1002,
    kAgeSndOutputMode = 0x1005,
    kAgeSndLoadBank = 0x1007,
    kAgeSndUnloadBank = 0x1008,
    kAgeSndReverbSend = 0x100B,
    kAgeSndReverbParams = 0x100C,

    // Voice and event states
    kStatePlaying = 0x11,
    kStatePlayingLoop = 0x12,
    kStateStopped = 0x13,

    kBankLoaded = 0x17,
    kBankFree = 0x18,

    kNumChannels = 256,  // the table runs from 00701008 to 00704808
    kNumOneShotEvents = 10,
    kNumBanks = 32,
    kMaxPath = 128,

    // FMOD results and values
    kFmodOk = 0,
    kFmodErrNoDisc = 8,  // FMOD_ERR_CDDA_NODISC (?); CheckDiscStatus is told about this one
    kFmodErrInvalidHandle = 0x24,
    kEventStatePlaying = 8,  // FMOD_EVENT_STATE_PLAYING (?)
    kEventResourceSamples = 2,

    // Byte offsets in FMOD vtables
    kEventSystemUpdate = 0x08,
    kEventSystemSetMediaPath = 0x0C,
    kEventSystemLoad = 0x20,
    kEventSystemGetCategory = 0x34,
    kEventSystemGetNumCategories = 0x3C,
    kEventGroupLoadEventData = 0x04,
    kEventProjectGetGroupByIndex = 0x0C,
    kEventProjectGetNumGroups = 0x10,

    kEntitySoundCounter = 13,  // added to the entity's index to tell its sound apart
};

extern "C" {
int32_t Random_00401000();
uint32_t Clock_t_GetElapsedMs_004B1840();
void AgeSnd_DebugPrintf_0044B920(const char* format, ...);
// @abi 0x0054A770 al(s0:b)
bool CheckDiscStatus_0054A770(bool showAlways);
// @abi 0x004CDEB0 void()
void Audio_TrackPeakMemory_004CDEB0();
void Audio_Update_004CDF10();
void UpdateListener_004CDFB0();
void StopStreamEvent_004CE0F0();
void StopOneShotEvent_004CE1E0(int32_t index);
void StopChannel_004CE230(int32_t channel);
bool IsBankReady_004CE800(int32_t bank);
void UnloadBank_004CE8B0(int32_t bank);
void UnloadAllBanks_004CEA20();
void HandleSfxCommand_004CF110(uint16_t command, const void* data);

float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position);
// @abi 0x004BDE50 al(s0:b,s1,s2)
uint8_t cAudioManager_ComputeVolume_004BDE50(uint8_t emittingVolume, float radius, float distance);
word_t cAudioManager_GetMiscEntity_004BE590(cAudioManager* self);
void cAudioManager_FadeOcclusionTo_004BE5A0(cAudioManager* self, float target, float* value);
// @abi 0x007D3F10 void(ecx)
void cAudioManager_AddSampleToRequestedQueue_007D3F10(cAudioManager* self);
// @abi 0x004D5470 st0(s0)
float GetListenerOcclusion_004D5470(const float* position);
bool cSampleManager_GetSampleInfo_007D5FB0(cSampleManager* self, int32_t bank, const char* name, tSampleInfo* info,
                                           int32_t unused);

int32_t imp_FMOD_Event_getState(void* event, uint32_t* state);
int32_t imp_FMOD_Event_set3DAttributes(void* event, const Vec3* position, const Vec3* velocity,
                                       const Vec3* orientation);

extern uint32_t g_AgeSndProcessTime_006FFC78;  // when the last command buffer came in
extern Vec3 g_ListenerUp_006FFC88;
extern Vec3 g_ListenerForward_006FFC94;
extern EventBank g_EventBanks_006FFCA0[kNumBanks];
extern bool g_AudioReady_00700FAC;
extern bool g_ListenerSet_00700FAD;
extern bool g_LoadEventDataAsync_00700FAE;
extern void* g_FmodEventSystem_00700FB4;
extern void* g_SfxCategory_00700FBC;    // FMOD::EventCategory
extern void* g_MusicCategory_00700FC0;  // FMOD::EventCategory
extern EventSlot g_StreamEvent_00700FCC;
extern EventSlot g_Channels_00701008[kNumChannels];
extern EventSlot g_OneShotEvents_00704808[kNumOneShotEvents];

extern uint32_t g_GameTimeMs_006ECE6C;
extern cAudioManager g_AudioManager_006EE908;
extern cSampleManager g_SampleManager_006FC2E0;
}

// Reports an FMOD call that failed.
static inline void CheckFmod(int32_t result)
{
    if (result != kFmodOk) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// ---- System commands ----

// Clears the banks, the channels and the stream event (004CE760 in the original). The one-shot
// events are not touched.
static void ResetDriver()
{
    for (int32_t i = 0; i < kNumBanks; i++) {
        EventBank* bank = &g_EventBanks_006FFCA0[i];
        bank->isLoaded = false;
        bank->eventProject = nullptr;
        bank->field14 = 0;
        bank->field8 = 0;
        bank->field4 = 0;
    }
    for (int32_t i = 0; i < kNumChannels; i++) {
        EventSlot* slot = &g_Channels_00701008[i];
        slot->volume = 0.0f;
        slot->index = i;
        slot->pitch = 0.0f;
        slot->event = nullptr;
        slot->state = kStateStopped;
        slot->is3D = false;
        slot->fmodState = 0;
    }
    g_StreamEvent_00700FCC.event = nullptr;
    g_StreamEvent_00700FCC.state = kStateStopped;
    g_StreamEvent_00700FCC.fmodState = 0;
    // Both directions really are the same; UpdateListener waits for proper ones.
    g_ListenerForward_006FFC94 = {1.0f, 1.0f, 0.0f};
    g_ListenerUp_006FFC88 = {1.0f, 1.0f, 0.0f};
    g_ListenerSet_00700FAD = false;
    g_AudioReady_00700FAC = true;
}

// Finds one of the event system's categories, unless that was done already.
static void FindCategory(const char* name, void** category)
{
    if (*category == nullptr) {
        void* eventSystem = g_FmodEventSystem_00700FB4;
        CheckFmod(CallStd<int32_t>(VFUNC(eventSystem, kEventSystemGetCategory), eventSystem, name, category));
    }
}

// Loads an event project and the samples of all its groups, and waits until they are there
// (004CEA50 in the original).
static void LoadEventBank(int32_t bank, const char* fileName)
{
    EventBank* entry = &g_EventBanks_006FFCA0[bank];
    if (entry->isLoaded) {
        UnloadBank_004CE8B0(bank);
    }
    Clock_t_GetElapsedMs_004B1840();  // the time is not used

    char mediaPath[kMaxPath];
    strncpy(mediaPath, "AUDIO/PC/", kMaxPath);
    void* eventSystem = g_FmodEventSystem_00700FB4;
    CheckFmod(CallStd<int32_t>(VFUNC(eventSystem, kEventSystemSetMediaPath), eventSystem, (const char*)mediaPath));

    strncpy(entry->name, fileName, kMaxPath);
    char projectFile[kMaxPath];
    _snprintf(projectFile, kMaxPath, "%s.FEV", fileName);
    Audio_TrackPeakMemory_004CDEB0();
    CheckDiscStatus_0054A770(false);
    for (;;) {  // tries until it works
        eventSystem = g_FmodEventSystem_00700FB4;
        int32_t result = CallStd<int32_t>(VFUNC(eventSystem, kEventSystemLoad), eventSystem, (const char*)projectFile,
                                          (void*)nullptr, &entry->eventProject);
        if (result == kFmodOk) {
            break;
        }
        CheckDiscStatus_0054A770(result == kFmodErrNoDisc);
    }
    Audio_TrackPeakMemory_004CDEB0();
    strrchr(fileName, '/');  // the result is not used

    void* project = entry->eventProject;
    int32_t numGroups = 0;
    CheckFmod(CallStd<int32_t>(VFUNC(project, kEventProjectGetNumGroups), project, &numGroups));
    void* group = nullptr;  // unset in the original, which shows only if FMOD fails without writing it
    for (int32_t i = 0; i < numGroups; i++) {
        project = entry->eventProject;
        CheckFmod(CallStd<int32_t>(VFUNC(project, kEventProjectGetGroupByIndex), project, i, (int32_t)1, &group));
        int32_t result;
        do {
            while (CheckDiscStatus_0054A770(false)) {
            }
            int32_t mode = g_LoadEventDataAsync_00700FAE ? 1 : 0;
            result = CallStd<int32_t>(VFUNC(group, kEventGroupLoadEventData), group, (int32_t)kEventResourceSamples, mode);
        } while (result != kFmodOk);
    }
    do {
        Audio_Update_004CDF10();
        CheckDiscStatus_0054A770(false);
    } while (!IsBankReady_004CE800(bank));
    Audio_TrackPeakMemory_004CDEB0();

    eventSystem = g_FmodEventSystem_00700FB4;
    int32_t numCategories = 0;
    CheckFmod(CallStd<int32_t>(VFUNC(eventSystem, kEventSystemGetNumCategories), eventSystem, &numCategories));
    if (numCategories != 0) {
        FindCategory("sfx", &g_SfxCategory_00700FBC);
        FindCategory("music", &g_MusicCategory_00700FC0);
    }
    Audio_TrackPeakMemory_004CDEB0();
    entry->isLoaded = true;
    Clock_t_GetElapsedMs_004B1840();
}

// Carries out a system command of the AgeSnd driver.
// @fn 0x004CEF00 void(s0:w,s1)
extern "C" void HandleSystemCommand_004CEF00(uint16_t command, const void* data)
{
    switch (command) {
    case kAgeSndStart:
        ResetDriver();
        break;
    case kAgeSndStop:
        UnloadAllBanks_004CEA20();
        g_AudioReady_00700FAC = false;
        break;
    case kAgeSndUnloadAllBanks:
        UnloadAllBanks_004CEA20();
        break;
    case kAgeSndLoadBank: {
        const LoadBankData* load = (const LoadBankData*)data;
        LoadEventBank(load->bank, load->fileName);
        break;
    }
    case kAgeSndUnloadBank:
        UnloadBank_004CE8B0(*(const int32_t*)data);
        break;
    // Commands that mean nothing on the PC.
    case kAgeSndOutputMode:
    case 0x1009:
    case 0x100A:
    case kAgeSndReverbSend:
    case kAgeSndReverbParams:
    case 0x100D:
    case 0x1012:
    case 0x1013:
    case 0x1016:
        break;
    default: {
        int32_t value = *(const int32_t*)data;
        if (value != 0) {
            AgeSnd_DebugPrintf_0044B920("AgeSnd: pcSystem: Not a pcSystem command: command = 0x%04X, data = %d",
                                        (int32_t)command, value);
        }
        break;
    }
    }
}

// ---- Command buffer ----

// Moves a channel's event to where the channel is.
static inline void ApplySlotPosition(const EventSlot* slot)
{
    if (slot->event == nullptr || !slot->is3D) {
        return;
    }
    Vec3 position = slot->position;
    Vec3 velocity = {0.0f, 0.0f, 0.0f};
    CheckFmod(imp_FMOD_Event_set3DAttributes(slot->event, &position, &velocity, nullptr));
}

// True if the event's handle is no longer valid or it has stopped playing.
static inline bool HasEventEnded(void* event, uint32_t* state)
{
    int32_t result = imp_FMOD_Event_getState(event, state);
    if (result == kFmodErrInvalidHandle) {
        return true;
    }
    CheckFmod(result);
    return (*state & kEventStatePlaying) == 0;
}

// Carries out all commands of a buffer, then brings FMOD up to date, frees the slots of events
// that have ended and reports the states of banks and channels.
// @fn 0x004CF260 void(s0,s1,s2,s3)
extern "C" void ProcessCommandBuffer_004CF260(const void* buffer, uint32_t numWords, AgeSndStatus* status,
                                              int32_t /*synchronous*/)
{
    g_AgeSndProcessTime_006FFC78 = Clock_t_GetElapsedMs_004B1840();

    // The size is only compared with 0; the buffer ends with a category of 0.
    const AgeSndCommand* command = (const AgeSndCommand*)buffer;
    while (command->category != 0 && numWords != 0) {
        if (command->category == kAgeSndSystem) {
            HandleSystemCommand_004CEF00(command->command, command->data);
        } else if (command->category == kAgeSndVoice || command->category == kAgeSndVoice3) {
            HandleSfxCommand_004CF110(command->command, command->data);
        } else {
            AgeSnd_DebugPrintf_0044B920("Invalid agesnd command %d", (int32_t)command->category);
        }
        command = (const AgeSndCommand*)((const uint8_t*)command + command->numWords * 4);
    }

    if (!g_AudioReady_00700FAC) {
        status->processed = 1;
        return;
    }

    for (int32_t i = 0; i < kNumBanks; i++) {
        status->bankStates[i] = g_EventBanks_006FFCA0[i].isLoaded ? kBankLoaded : kBankFree;
    }
    UpdateListener_004CDFB0();
    void* eventSystem = g_FmodEventSystem_00700FB4;
    CheckFmod(CallStd<int32_t>(VFUNC(eventSystem, kEventSystemUpdate), eventSystem));

    // The original keeps this in the stack word of the status argument and never clears it, so a
    // failing getState leaves the pointer or the state of an earlier event in it.
    uint32_t fmodState = (uint32_t)(uintptr_t)status;
    for (int32_t i = 0; i < kNumChannels; i++) {
        EventSlot* slot = &g_Channels_00701008[i];
        if (slot->event != nullptr) {
            // Looping events are left alone.
            if (slot->state != kStatePlayingLoop) {
                if (slot->state == kStateStopped) {
                    StopChannel_004CE230(i);
                }
                int32_t result = imp_FMOD_Event_getState(slot->event, &fmodState);
                if (result == kFmodErrInvalidHandle) {
                    StopChannel_004CE230(i);
                } else {
                    CheckFmod(result);
                }
                if ((fmodState & kEventStatePlaying) == 0) {
                    StopChannel_004CE230(i);
                }
                slot->fmodState = fmodState;
            }
            ApplySlotPosition(slot);
        }
        status->voiceStates[i] = (int8_t)slot->state;
    }

    const EventSlot* stream = &g_StreamEvent_00700FCC;
    if (stream->event != nullptr && stream->state == kStatePlaying && HasEventEnded(stream->event, &fmodState)) {
        StopStreamEvent_004CE0F0();
    }
    for (int32_t i = 0; i < kNumOneShotEvents; i++) {
        const EventSlot* slot = &g_OneShotEvents_00704808[i];
        if (slot->event != nullptr && slot->state == kStatePlaying && HasEventEnded(slot->event, &fmodState)) {
            StopOneShotEvent_004CE1E0(i);
        }
    }
    status->processed = 1;
}

// ---- Sound entity ----

// Queues the entity's sample when the listener is near enough. A sound without a trigger timeout
// loops; one with a timeout plays once each time the timeout has passed, if chance allows.
// @fn 0x00535EE0 void(ecx)
extern "C" void CEntitySound_UpdateSample_00535EE0(neo_CEntitySound* self)
{
    uint32_t& lastTriggerTime = AT(uint32_t, self, 0x208);
    uint32_t& lastOcclusionTime = AT(uint32_t, self, 0x20C);
    uint8_t& currentVolume = AT(uint8_t, self, 0x1FC);

    if ((self->flags & 6) != 0) {
        return;
    }
    self->isPlaying = false;
    if (self->isStreamed) {
        return;
    }

    float radiusSquared = (float)(self->radiusSetting * self->radiusSetting);
    const float* position = ((Clump_t*)self->clump)->rootFrame->local.m[3];
    float distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(&g_AudioManager_006EE908, position);
    if (!(radiusSquared > distanceSquared)) {
        return;
    }
    uint32_t now = g_GameTimeMs_006ECE6C;
    float nowMs = (float)now;
    if (!((double)self->triggerTimeout * 1000.0 + (double)lastTriggerTime < nowMs)) {
        return;
    }
    if ((uint32_t)Random_00401000() % 100 >= self->triggerProbability) {
        lastTriggerTime = now;
        return;
    }

    float distance = (float)sqrt(distanceSquared);
    tSound* sound = (tSound*)g_AudioManager_006EE908.sampleQueue;
    tSampleInfo info;
    uint8_t bank = (uint8_t)self->bankName;
    sound->bankIndex = bank;
    if (!cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, bank, self->sampleName, &info, 1)) {
        lastTriggerTime = now;
        return;
    }

    position = ((Clump_t*)self->clump)->rootFrame->local.m[3];
    sound->position[0] = position[0];
    sound->position[1] = position[1];
    sound->position[2] = position[2];
    sound->position[3] = position[3];
    sound->distance = distance;
    int32_t volume = cAudioManager_ComputeVolume_004BDE50((uint8_t)self->volume, (float)self->radiusSetting, distance);

    // A looping sound looks for walls in between only once a second.
    if (!(self->triggerTimeout == 0.0f) || (double)lastOcclusionTime + 1000.0 < nowMs) {
        float occlusion = GetListenerOcclusion_004D5470(sound->position);
        lastOcclusionTime = now;
        self->fadeTarget = (float)((1.0 - self->occlusionIgnorance) * (1.0 - occlusion) + occlusion);
    }
    cAudioManager_FadeOcclusionTo_004BE5A0(&g_AudioManager_006EE908, self->fadeTarget, &self->fade);
    currentVolume = (uint8_t)(int32_t)((double)volume * self->fade);

    sound->occlusion = self->fade;
    sound->occlusionSteps = 0xFE;
    sound->volume = currentVolume;
    sound->entityIndex = (int32_t)cAudioManager_GetMiscEntity_004BE590(&g_AudioManager_006EE908);
    sound->pitch = 0.0f;
    sound->sampleIndex = info.index;
    sound->counter = (uint16_t)(self->index + kEntitySoundCounter);
    sound->is2D = 0;
    sound->releasingVolumeModifier = 0;
    if (self->triggerTimeout == 0.0f) {
        sound->loopCount = 0;
        sound->releaseTimer = 120;
    } else {
        sound->loopCount = 1;
        sound->releaseTimer = 4;
    }
    sound->speedMultiplier = 0.0f;
    sound->emittingVolume = (uint8_t)self->volume;
    sound->loopStart = 0;
    sound->loopEnd = -1;
    sound->radius = (float)self->radiusSetting;
    sound->releasingSound = 0;
    sound->reverb = 1;
    sound->handle = nullptr;
    sound->reflectionDelay = 0;
    sound->requireReflection = 0;
    cAudioManager_AddSampleToRequestedQueue_007D3F10(&g_AudioManager_006EE908);
    self->isPlaying = true;
    lastTriggerTime = now;
}
