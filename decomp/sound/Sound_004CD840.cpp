// The AgeSnd driver's game side (commands for the mix, banks and voices) and its PC side
// (FMOD event channels, the listener, the stream event and one-shot events).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/AgeVoice_t.h"
#include "mh2/classes/neo_BufferedSoundWii.h"

struct Heap_t;

// What the driver reports back after processing a command buffer.
struct AgeSndStatus {
    int16_t processed;       // 1 once the buffer was handled, -1 on error
    int16_t systemEvent;     // last system command that finished
    int8_t bankStates[32];   // kBankLoaded, kBankFree
    uint8_t unk_24[0x42];
    int8_t voiceStates[64];
    uint8_t unk_A6[0x52A];
};
MH2_OFFSET(AgeSndStatus, voiceStates, 0x66);
MH2_SIZE(AgeSndStatus, 0x5D0);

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

// Data of command 1007.
struct LoadBankData {
    int32_t bank;
    int32_t unk_4;
    char fileName[504];
};
MH2_SIZE(LoadBankData, 0x200);

// An FMOD event the driver plays.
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
MH2_OFFSET(EventSlot, sample, 0x30);
MH2_SIZE(EventSlot, 0x38);

// An FMOD event project (.FEV) and its sound bank.
struct EventBank {
    bool isLoaded;
    uint8_t unk_1[0xF];
    void* eventGroup;  // FMOD::EventGroup
    uint8_t unk_14[0x4];
    char name[128];
};
MH2_OFFSET(EventBank, eventGroup, 0x10);
MH2_SIZE(EventBank, 0x98);

enum {
    kAgeSndSystem = 1,  // command categories
    kAgeSndVoice = 2,

    kAgeSndStart = 0x1000,
    kAgeSndCommand1004 = 0x1004,
    kAgeSndOutputMode = 0x1005,
    kAgeSndLoadBank = 0x1007,
    kAgeSndUnloadBank = 0x1008,
    kAgeSndReverbSend = 0x100B,
    kAgeSndReverbParams = 0x100C,
    kAgeSndCommand100D = 0x100D,
    kAgeSndStopped = 0x100F,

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
    kStateStarting = 0x16,

    kBankLoaded = 0x17,

    kNumChannels = 64,
    kNumOneShotEvents = 10,
    kNumBanks = 32,
    kNumReverbs = 2,

    // FMOD results the driver expects and does not report; which errors they are is not checked (?)
    kFmodError23 = 0x23,
    kFmodError25 = 0x25,

    kEventCallbackStolen = 3,  // event callback type: FMOD took the event instance for another one (?)
    kEventInfoOnly = 4,         // getEvent mode: look at the event without an instance to play
    kEventPropertyOneShot = 0x1C,

    // Byte offsets in FMOD vtables
    kEventSystemRelease = 0x04,
    kEventSystemUpdate = 0x08,
    kEventSystemSet3DListener = 0x78,
    kEventGroupGetEventByIndex = 0x18,
};

extern "C" {
void AgeSnd_PushCommand3_0042D09A(uint8_t category, uint16_t command, const void* data);
void AgeSnd_PushCommandN_004CD770(uint8_t category, uint16_t command, const void* data, uint8_t numWords);
void AgeSnd_FlushCommands_007D8140(int32_t synchronous);
void AgeSnd_SetMasterVolume_004CD7F0(float volume);
void AgeSnd_FatalError_004CD540(const char* format, ...);
void AgeSnd_DebugPrintf_0044B920(const char* format, ...);
int32_t AgeSnd_GetBankState_004CD9A0(int32_t bank);
AgeVoice_t* AgeSnd_GetVoice_004CDB60(int32_t voice);
int32_t AgeSnd_GetVoiceCount_004CDB70();
void Sub_004CDEF0(int32_t a1, void* state);
// Both are shared with other classes that keep a word at +4.
int32_t aGEN_Array_IsAllocated_0056A9C0(AgeVoice_t* self);
void cAI_Goal_t_SetField04_0045EB20(AgeVoice_t* self, int32_t state);
void* Mem_Alloc_00580ED0(uint32_t size);
Heap_t* GetHeap_00580E30();
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
// @abi 0x004CDEB0 void()
void Audio_TrackPeakMemory_004CDEB0();
// @abi 0x004CE8B0 void(s0)
void UnloadBank_004CE8B0(int32_t bank);

int32_t imp_FMOD_System_set3DListenerAttributes(void* system, int32_t listener, const Vec3* position,
                                                const Vec3* velocity, const Vec3* forward, const Vec3* up);
int32_t imp_FMOD_Event_setVolume(void* event, float volume);
int32_t imp_FMOD_Event_setPitch(void* event, float pitch);
int32_t imp_FMOD_Event_start(void* event);
int32_t imp_FMOD_Event_stop(void* event, bool immediate);
int32_t imp_FMOD_Event_getUserData(void* event, void** userData);
int32_t imp_FMOD_Event_set3DAttributes(void* event, const Vec3* position, const Vec3* velocity,
                                       const Vec3* orientation);
int32_t imp_FMOD_Event_getPropertyByIndex(void* event, int32_t index, void* value, bool thisInstance);
int32_t imp_FMOD_Channel_stop(void* channel);
int32_t imp_FMOD_Sound_release(void* sound);

void AgeSnd_Update_004CDAE0();

extern AgeSndStatus* g_AgeSndStatus_006FDC38;
extern int32_t g_AgeSndValue1004_006FDC3C;
extern int32_t g_AgeSndState_006FDC40;
extern int32_t g_AgeSndOutputMode_006FDC4C;  // the mode + 1
extern bool g_AgeSndRunning_006FFC58;
extern int32_t g_AgeSndStarted_006FFC5C;
extern int32_t g_AgeSndNumVoices_006FFC60;
extern AgeVoice_t* g_AgeSndVoices_006FFC64;

extern Vec3 g_ListenerPosition_006FFC7C;
extern Vec3 g_ListenerUp_006FFC88;
extern Vec3 g_ListenerForward_006FFC94;
extern Vec3 g_ListenerVelocity_00700FA0;
extern EventBank g_EventBanks_006FFCA0[kNumBanks];
extern bool g_AudioReady_00700FAC;
extern bool g_ListenerSet_00700FAD;
extern void* g_FmodSystem_00700FB0;
extern void* g_FmodEventSystem_00700FB4;
extern void* g_FmodMemory_00700FB8;
extern EventSlot g_StreamEvent_00700FCC;
extern EventSlot g_Channels_00701008[kNumChannels];
extern EventSlot g_OneShotEvents_00704808[kNumOneShotEvents];
}

// Rounds towards zero and keeps the low 32 bits, as the original's conversions do.
static inline int32_t ToInt(double value)
{
    return (int32_t)(int64_t)value;
}

// 1 is full level, sent as 0; 0 is sent as -5000.
static inline int32_t LevelToDriver(float level)
{
    return ToInt(((double)level - 1.0) * 5000.0);
}

// Sends a voice command that carries only the voice's number.
static inline void SendVoiceCommand(const AgeVoice_t* voice, uint16_t command)
{
    // Only the first word is set; the other two sent are whatever is on the stack.
    int32_t data[3];
    data[0] = voice->index;
    AgeSnd_PushCommand3_0042D09A(kAgeSndVoice, command, data);
}

// ---- AgeSnd: mix, banks, start ----

// Sets how much of the left and right channels goes to a reverb unit.
// @fn 0x004CD840 void(s0,s1,s2)
extern "C" void AgeSnd_SetReverbSend_004CD840(int32_t reverb, float left, float right)
{
    int32_t data[3] = {reverb, LevelToDriver(left), LevelToDriver(right)};
    AgeSnd_PushCommand3_0042D09A(kAgeSndSystem, kAgeSndReverbSend, data);
}

// Sends a reverb unit its three preset values.
// @fn 0x007D81E0 void(s0,s1,s2,s3)
extern "C" void AgeSnd_SetReverbParams_007D81E0(int32_t reverb, int32_t a2, int32_t a3, int32_t a4)
{
    int32_t data[4] = {reverb, a2, a3, a4};
    AgeSnd_PushCommandN_004CD770(kAgeSndSystem, kAgeSndReverbParams, data, 4);
}

// Asks the driver to load a sound bank. The name is not checked against the buffer's size.
// @fn 0x0042F410 void(s0,s1,s2)
extern "C" void AgeSnd_LoadBank_0042F410(int32_t bank, int32_t a2, const char* fileName)
{
    LoadBankData data = {};  // the original leaves the bytes after the name as they were on the stack
    data.bank = bank;
    data.unk_4 = a2;
    uint32_t length = 0;
    while ((data.fileName[length] = fileName[length]) != '\0') {
        length++;
    }
    uint8_t numWords = (uint8_t)((length >> 2) + 3);  // two words, then the name with its end
    AgeSnd_PushCommandN_004CD770(kAgeSndSystem, kAgeSndLoadBank, &data, numWords);
}

// Asks the driver to unload a sound bank.
// @fn 0x007D8230 void(s0)
extern "C" void AgeSnd_UnloadBank_007D8230(int32_t bank)
{
    // The original only has the first word; the other two it sends are whatever is on the stack.
    int32_t data[3] = {bank, 0, 0};
    AgeSnd_PushCommand3_0042D09A(kAgeSndSystem, kAgeSndUnloadBank, data);
}

// Sends driver command 100D with a level (1 at start-up; meaning unknown).
// @fn 0x004CD9B0 void(s0)
extern "C" void AgeSnd_Command100D_004CD9B0(float level)
{
    // The original only has the first word; the other two it sends are whatever is on the stack.
    int32_t data[3] = {LevelToDriver(level), 0, 0};
    AgeSnd_PushCommand3_0042D09A(kAgeSndSystem, kAgeSndCommand100D, data);
}

// Sends driver command 1004 with one value (0 at start-up; meaning unknown) and remembers it.
// @fn 0x0042A3C0 void(s0)
extern "C" void AgeSnd_Command1004_0042A3C0(int32_t value)
{
    g_AgeSndValue1004_006FDC3C = value;
    // The original only has the first word; the other two it sends are whatever is on the stack.
    int32_t data[3] = {value, 0, 0};
    AgeSnd_PushCommand3_0042D09A(kAgeSndSystem, kAgeSndCommand1004, data);
}

// Sets the speaker output mode; the copy kept here is one higher than the value sent.
// @fn 0x0043C890 void(s0)
extern "C" void AgeSnd_SetOutputMode_0043C890(int32_t mode)
{
    g_AgeSndOutputMode_006FDC4C = mode + 1;
    // The original only has the first word; the other two it sends are whatever is on the stack.
    int32_t data[3] = {mode, 0, 0};
    AgeSnd_PushCommand3_0042D09A(kAgeSndSystem, kAgeSndOutputMode, data);
}

// Starts the driver and waits for its answer. The caller passes two more words that are not used.
// @fn 0x007D8250 void(s0,s1,s2)
extern "C" void AgeSnd_Start_007D8250(int32_t a1, int32_t /*unused*/, int32_t /*unused*/)
{
    if (g_AgeSndStarted_006FFC5C == 0) {
        Sub_004CDEF0(a1, &g_AgeSndState_006FDC40);
        g_AgeSndStarted_006FFC5C = 1;
    }
    // The original only has the first word; the other two it sends are whatever is on the stack.
    int32_t data[3];
    data[0] = 0;
    AgeSnd_PushCommand3_0042D09A(kAgeSndSystem, kAgeSndStart, data);
    AgeSnd_FlushCommands_007D8140(1);
    if (g_AgeSndStatus_006FDC38->processed == 1) {
        g_AgeSndRunning_006FFC58 = true;
    }
}

// Takes over the voice states the driver reported, or handles the error it reported.
static inline void ReadDriverStatus()
{
    const AgeSndStatus* status = g_AgeSndStatus_006FDC38;
    if (status->processed == 1) {
        for (int32_t i = 0; i < AgeSnd_GetVoiceCount_004CDB70(); i++) {
            // A voice started since the last update has no report yet.
            int32_t state = kStatePlaying;
            if (aGEN_Array_IsAllocated_0056A9C0(AgeSnd_GetVoice_004CDB60(i)) != kStateStarting) {
                state = g_AgeSndStatus_006FDC38->voiceStates[i];
            }
            cAI_Goal_t_SetField04_0045EB20(AgeSnd_GetVoice_004CDB60(i), state);
        }
    } else if (status->processed == -1) {
        int32_t event = status->systemEvent;
        if (event == kAgeSndLoadBank) {
            return;
        }
        if (event == kAgeSndStopped) {
            AgeSnd_DebugPrintf_0044B920("Agesnd: Driver Stopped\n");
        } else {
            AgeSnd_FatalError_004CD540("AgeSnd : Error : Something Broke in the Sound System.\nSystemError = %d\n", event);
        }
    }
}

// Sends the queued commands to the driver and reads back its status.
// @fn 0x004CDAE0 void()
extern "C" void AgeSnd_Update_004CDAE0()
{
    if (g_AgeSndRunning_006FFC58) {
        AgeSnd_FlushCommands_007D8140(0);
        ReadDriverStatus();
    }
}

// Full volume, no reverb, and every voice stopped.
// @fn 0x004CDB00 void()
extern "C" void AgeSnd_ResetMix_004CDB00()
{
    if (!g_AgeSndRunning_006FFC58) {
        return;
    }
    AgeSnd_SetMasterVolume_004CD7F0(1.0f);
    AgeSnd_Command100D_004CD9B0(1.0f);
    for (int32_t i = 0; i < kNumReverbs; i++) {
        AgeSnd_SetReverbSend_004CD840(i, 0.0f, 0.0f);
        AgeSnd_SetReverbParams_007D81E0(i, 0, 0, 0);
    }
    AgeSnd_Update_004CDAE0();
    for (int32_t i = 0; i < g_AgeSndNumVoices_006FFC60; i++) {
        g_AgeSndVoices_006FFC64[i].index = i;
        g_AgeSndVoices_006FFC64[i].state = kStateStopped;
    }
}

// Makes the array of voices.
// @fn 0x0042B1F0 void(s0)
extern "C" void AgeSnd_AllocVoices_0042B1F0(int32_t numVoices)
{
    // operator new[]: a size that does not fit in 32 bits becomes the largest one, which fails.
    uint64_t size = (uint64_t)(uint32_t)numVoices * sizeof(AgeVoice_t);
    void* voices = Mem_Alloc_00580ED0((size >> 32) != 0 ? 0xFFFFFFFFu : (uint32_t)size);
    g_AgeSndNumVoices_006FFC60 = numVoices;
    g_AgeSndVoices_006FFC64 = (AgeVoice_t*)voices;
}

// ---- AgeVoice_t ----

// Starts a sample if its bank is loaded. Pan is in quarter turns, pitch in octaves.
// @fn 0x004CDBF0 void(ecx,s0,s1,s2,s3,s4,s5:b)
extern "C" void AgeVoice_t_Play_004CDBF0(AgeVoice_t* self, int32_t bank, int32_t sample, float volume, float pan,
                                         float pitch, uint8_t isLooping)
{
    if (AgeSnd_GetBankState_004CD9A0(bank) != kBankLoaded) {
        return;
    }
    PlayVoiceData data;
    data.pitch = ToInt((double)pitch * 1200.0);
    if (pan >= 0.0f) {
        data.pan = ToInt((double)pan * 90.0);
    } else {
        data.pan = 360 - ToInt((double)pan * -90.0);
    }
    data.voice = self->index;
    data.bank = bank;
    data.sample = sample;
    data.volume = volume * volume;
    data.isLooping = isLooping != 0;
    AgeSnd_PushCommandN_004CD770(kAgeSndVoice, kVoicePlay, &data, 7);
    self->state = kStateStarting;
}

// @fn 0x0042F3C0 void(ecx)
extern "C" void AgeVoice_t_Pause_0042F3C0(AgeVoice_t* self)
{
    SendVoiceCommand(self, kVoicePause);
}

// @fn 0x007D82F0 void(ecx)
extern "C" void AgeVoice_t_Resume_007D82F0(AgeVoice_t* self)
{
    SendVoiceCommand(self, kVoiceResume);
}

// @fn 0x007D8320 void(ecx)
extern "C" void AgeVoice_t_Stop_007D8320(AgeVoice_t* self)
{
    SendVoiceCommand(self, kVoiceStop);
}

// Sets the volume, squared for a more even fade.
// @fn 0x004CDD10 void(ecx,s0)
extern "C" void AgeVoice_t_SetVolume_004CDD10(AgeVoice_t* self, float volume)
{
    struct {
        int32_t voice;
        float volume;
        int32_t unused;  // the original sends whatever is on the stack
    } data = {self->index, volume * volume, 0};
    AgeSnd_PushCommand3_0042D09A(kAgeSndVoice, kVoiceVolume, &data);
}

// Sets the pitch in octaves, sent in cents.
// @fn 0x004CDD50 void(ecx,s0)
extern "C" void AgeVoice_t_SetPitch_004CDD50(AgeVoice_t* self, float pitch)
{
    // The third word the original sends is whatever is on the stack.
    int32_t data[3] = {self->index, ToInt((double)pitch * 1200.0), 0};
    AgeSnd_PushCommand3_0042D09A(kAgeSndVoice, kVoicePitch, data);
}

// Sets how much of the voice goes to the reverb, if its bank is loaded.
// @fn 0x004CDDA0 void(ecx,s0,s1,s2)
extern "C" void AgeVoice_t_SetReverbSend_004CDDA0(AgeVoice_t* self, int32_t bank, int32_t sample, float level)
{
    if (AgeSnd_GetBankState_004CD9A0(bank) != kBankLoaded) {
        return;
    }
    int32_t data[4] = {self->index, bank, sample, LevelToDriver(level)};
    AgeSnd_PushCommandN_004CD770(kAgeSndVoice, kVoiceReverbSend, data, 4);
}

// @fn 0x004CDE20 void(ecx,s0,s1,s2,s3:b)
extern "C" void AgeVoice_t_SetPosition_004CDE20(AgeVoice_t* self, float x, float y, float z, uint8_t is3D)
{
    VoicePositionData data = {self->index, x, y, z, is3D != 0};
    AgeSnd_PushCommandN_004CD770(kAgeSndVoice, kVoicePosition, &data, 5);
}

// @fn 0x00402380 eax(ecx)
extern "C" int32_t AgeVoice_t_IsPlaying_00402380(AgeVoice_t* self)
{
    return self->state == kStatePlaying || self->state == kStatePlayingLoop || self->state == kStateStarting;
}

// @fn 0x00402780 eax(ecx)
extern "C" int32_t AgeVoice_t_IsPausedState_00402780(AgeVoice_t* self)
{
    return self->state == kStatePaused || self->state == kStatePausedLoop;
}

// ---- FMOD side ----

// Keeps FMOD running; called while the game waits for something to load.
// @fn 0x004CDF10 void()
extern "C" void Audio_Update_004CDF10()
{
    if (!g_AudioReady_00700FAC) {
        return;
    }
    void* eventSystem = g_FmodEventSystem_00700FB4;
    if (CallStd<int32_t>(VFUNC(eventSystem, kEventSystemUpdate), eventSystem) != 0) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// Gives the listener's position and orientation to FMOD and to its event system.
// @fn 0x004CDFB0 void()
extern "C" void UpdateListener_004CDFB0()
{
    if (g_FmodSystem_00700FB0 == nullptr || !g_ListenerSet_00700FAD) {
        return;
    }
    if (imp_FMOD_System_set3DListenerAttributes(g_FmodSystem_00700FB0, 0, &g_ListenerPosition_006FFC7C,
                                                &g_ListenerVelocity_00700FA0, &g_ListenerForward_006FFC94,
                                                &g_ListenerUp_006FFC88) != 0) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    void* eventSystem = g_FmodEventSystem_00700FB4;
    if (CallStd<int32_t>(VFUNC(eventSystem, kEventSystemSet3DListener), eventSystem, (int32_t)0,
                         &g_ListenerPosition_006FFC7C, &g_ListenerVelocity_00700FA0, &g_ListenerForward_006FFC94,
                         &g_ListenerUp_006FFC88) != 0) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// @fn 0x004CE020 al()
extern "C" bool IsStreamEventPlaying_004CE020()
{
    return g_StreamEvent_00700FCC.event != nullptr && g_StreamEvent_00700FCC.state == kStatePlaying;
}

// Plays an event in the single stream slot; does nothing while the slot is taken.
// @fn 0x004CE040 void(s0,s1,s2)
extern "C" void PlayStreamEvent_004CE040(int32_t bank, int32_t sample, float volume)
{
    EventSlot* slot = &g_StreamEvent_00700FCC;
    if (slot->event != nullptr || !g_EventBanks_006FFCA0[bank].isLoaded) {
        return;
    }
    void* group = g_EventBanks_006FFCA0[bank].eventGroup;
    if (CallStd<int32_t>(VFUNC(group, kEventGroupGetEventByIndex), group, sample, (int32_t)0, &slot->event) != 0) {
        Audio_TrackPeakMemory_004CDEB0();
        return;
    }
    void* event = slot->event;
    slot->volume = volume;
    slot->bank = bank;
    slot->sample = sample;
    if (imp_FMOD_Event_setVolume(event, volume) != 0) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    int32_t result = imp_FMOD_Event_start(event);
    if (result == 0) {
        slot->state = kStatePlaying;
        return;
    }
    if (result != kFmodError25) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    slot->state = kStateStopped;
}

// @fn 0x004CE0F0 void()
extern "C" void StopStreamEvent_004CE0F0()
{
    EventSlot* slot = &g_StreamEvent_00700FCC;
    if (slot->event == nullptr) {
        return;
    }
    if (imp_FMOD_Event_stop(slot->event, false) != 0) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    slot->event = nullptr;
    slot->state = kStateStopped;
}

// @fn 0x004CE1E0 void(s0)
extern "C" void StopOneShotEvent_004CE1E0(int32_t index)
{
    EventSlot* slot = &g_OneShotEvents_00704808[index];
    if (slot->event != nullptr) {
        int32_t result = imp_FMOD_Event_stop(slot->event, false);
        if (result != kFmodError23 && result != 0) {
            Audio_TrackPeakMemory_004CDEB0();
        }
    }
    slot->event = nullptr;
    slot->state = kStateStopped;
}

// @fn 0x004CE2F0 void(s0,s1)
extern "C" void SetChannelVolume_004CE2F0(int32_t channel, float volume)
{
    EventSlot* slot = &g_Channels_00701008[channel];
    void* event = slot->event;
    if (event == nullptr) {
        return;
    }
    slot->volume = volume;
    if (imp_FMOD_Event_setVolume(event, volume) != 0) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    void* userData = nullptr;  // read and not used
    imp_FMOD_Event_getUserData(event, &userData);
}

// Sets the pitch from cents; FMOD gets octaves, at most four up or down.
// @fn 0x004CE340 void(s0,s1)
extern "C" void SetChannelPitch_004CE340(int32_t channel, int32_t cents)
{
    EventSlot* slot = &g_Channels_00701008[channel];
    void* event = slot->event;
    if (event == nullptr) {
        return;
    }
    float pitch = (float)((double)cents / 1200.0);
    if (pitch < -4.0f) {
        pitch = -4.0f;
    } else if (pitch > 4.0f) {
        pitch = 4.0f;
    }
    slot->pitch = pitch;
    if (imp_FMOD_Event_setPitch(event, pitch) != 0) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// Only stores the position; FMOD gets it when the channel starts and with each command buffer.
// @fn 0x004CE3D0 void(s0,s1,s2,s3,s4:b)
extern "C" void SetChannelPosition_004CE3D0(int32_t channel, float x, float y, float z, bool is3D)
{
    EventSlot* slot = &g_Channels_00701008[channel];
    slot->position.x = x;
    slot->is3D = is3D;
    slot->position.y = y;
    slot->position.z = z;
}

// @fn 0x004CE410 void(s0)
extern "C" void ApplyChannelPosition_004CE410(int32_t channel)
{
    EventSlot* slot = &g_Channels_00701008[channel];
    if (slot->event == nullptr || !slot->is3D) {
        return;
    }
    Vec3 position = slot->position;
    Vec3 velocity = {0.0f, 0.0f, 0.0f};
    if (imp_FMOD_Event_set3DAttributes(slot->event, &position, &velocity, nullptr) != 0) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// Releases FMOD's event system and frees the memory FMOD worked in.
// @fn 0x004CE710 void()
extern "C" void Audio_Shutdown_004CE710()
{
    void* eventSystem = g_FmodEventSystem_00700FB4;
    if (eventSystem != nullptr) {
        CallStd<int32_t>(VFUNC(eventSystem, kEventSystemRelease), eventSystem);
        g_FmodEventSystem_00700FB4 = nullptr;
        g_FmodSystem_00700FB0 = nullptr;
    }
    void* memory = g_FmodMemory_00700FB8;
    if (memory != nullptr) {
        Heap_t_Free_00580D80(GetHeap_00580E30(), memory);
        g_FmodMemory_00700FB8 = nullptr;
    }
}

// True if the event is not a one-shot.
// @fn 0x004CE990 al(s0,s1)
extern "C" bool IsEventLooping_004CE990(int32_t bank, int32_t sample)
{
    void* group = g_EventBanks_006FFCA0[bank].eventGroup;
    void* event;
    if (CallStd<int32_t>(VFUNC(group, kEventGroupGetEventByIndex), group, sample, (int32_t)kEventInfoOnly, &event) != 0) {
        Audio_TrackPeakMemory_004CDEB0();
        return false;
    }
    int32_t isOneShot = 1;
    return imp_FMOD_Event_getPropertyByIndex(event, kEventPropertyOneShot, &isOneShot, false) == 0 && isOneShot == 0;
}

// @fn 0x004CE230 void(s0)
extern "C" void StopChannel_004CE230(int32_t channel)
{
    EventSlot* slot = &g_Channels_00701008[channel];
    void* event = slot->event;
    if (event != nullptr) {
        void* userData = nullptr;  // read and not used
        imp_FMOD_Event_getUserData(event, &userData);
        imp_FMOD_Event_stop(event, false);
        slot->event = nullptr;
    }
    slot->state = kStateStopped;
}

// @fn 0x00402200 void()
extern "C" void StopAllOneShotEvents_00402200()
{
    for (int32_t i = 0; i < kNumOneShotEvents; i++) {
        StopOneShotEvent_004CE1E0(i);
    }
}

// @fn 0x004CEA20 void()
extern "C" void UnloadAllBanks_004CEA20()
{
    for (int32_t i = 0; i < kNumBanks; i++) {
        UnloadBank_004CE8B0(i);
    }
}

// FMOD calls this about a channel's event, and a stolen one gives up its slot; userData points to the channel's EventSlot.
// @fn 0x004CEEE0 eax(s0,s1,s2,s3,s4)
extern "C" int32_t EventCallback_004CEEE0(void* /*event*/, int32_t type, void* /*param1*/, void* /*param2*/,
                                          void* userData)
{
    if (type == kEventCallbackStolen) {
        StopChannel_004CE230(((EventSlot*)userData)->index);
    }
    return 0;
}

// Stops the one-shots and the stream event, if asked to.
// @fn 0x004CEFB0 void(s0:b)
extern "C" void StopAllEvents_004CEFB0(bool stop)
{
    if (stop) {
        StopAllOneShotEvents_00402200();
        StopStreamEvent_004CE0F0();
    }
}

// ---- BufferedSoundWii ----

// Stops the sound and releases it.
// @fn 0x004CF490 void(ecx)
extern "C" void BufferedSoundWii_Release_004CF490(neo_BufferedSoundWii* self)
{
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
    Audio_TrackPeakMemory_004CDEB0();
}

// @fn 0x004CF4D0 void(ecx)
extern "C" void BufferedSoundWii_Stop_004CF4D0(neo_BufferedSoundWii* self)
{
    if (self->fmodSystem == nullptr) {
        return;
    }
    if (self->fmodChannel != nullptr && imp_FMOD_Channel_stop(self->fmodChannel) != 0) {
        Audio_TrackPeakMemory_004CDEB0();
    }
    self->fmodChannel = nullptr;
}
