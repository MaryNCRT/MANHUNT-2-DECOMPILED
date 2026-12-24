// The audio manager's small parts: frontend sounds, the listener, the table of audio entities,
// the request queues, and the queues of script, animation and environment sounds.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AnimSoundQueue_t.h"
#include "mh2/classes/AnimSound_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/EnvSoundQueue_t.h"
#include "mh2/classes/EnvSound_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/ScriptSoundQueue_t.h"
#include "mh2/classes/ScriptSound_t.h"
#include "mh2/classes/StreamSoundPool_t.h"
#include "mh2/classes/StreamSoundSlot_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAudioCollisionManager.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/tAudioEntity.h"
#include "mh2/classes/tSound.h"

enum {
    kNumAudioEntities = 230,   // also marks an empty place in audioEntityIndices
    kNumAudioEntityTypes = 7,
    kEventNone = 100,
    kEntityNone = -5,          // tSound::entityIndex
    kSampleNone = 0x35E3,
    kNumSampleBanks = 9,
    kSamplesPerQueue = 64,
    kNumRandomNumbers = 5,

    kNumScriptSounds = 10,
    kNumAnimSounds = 30,
    kNumEnvSounds = 20,
    kNumStreamSounds = 32,

    kFrontendBank = 2,
    kTextBoxCounter = 0x14,

    kFirstSpeechContext = 0x27,
    kNumSpeechContexts = 59,

    // Handles: these bits are always set in one that is in use; bit 0 says the sound has finished.
    kHandleAllocated = 0xE0,
    kHandleFinished = 1,

    // Flags of script and environment sounds.
    kSoundOneShot = 0x02,
    kSoundStarted = 0x04,
    kSoundWaited = 0x08,  // a one-shot is let through one frame late
    kSoundQueued = 0x10,

    // StreamSoundSlot_t::state
    kSlotFree = 0,
    kSlotReleasing = 2,
    kOpenStateNone = 6,
};

extern "C" {
// @abi 0x004B7BA0 void(ecx,s0:b,s1,s2,s3)
void cAudioManager_PlayFrontendSample_004B7BA0(cAudioManager* self, uint8_t counter, int32_t bank, const char* sample,
                                               int32_t angle);
// @abi 0x004B8200 eax(s0)
int32_t GetDoorMaterialClass_004B8200(void* door);
// @abi 0x004B86A0 st0(s0)
float GetSpeechContextRadius_004B86A0(int32_t context);
// @abi 0x004B89D0 st0(ecx,s0)
float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position);
// @abi 0x004C6290 void(ecx,s0)
void cMusicManager_FadeOutAmbientTracks_004C6290(cMusicManager* self, float seconds);
// @abi 0x004BDBB0 void(ecx,s0)
void cAudioManager_ProcessEntity_004BDBB0(cAudioManager* self, int32_t index);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x004CDF30 void(s0,s1:b)
void SetListener_004CDF30(float* matrix, uint8_t hasListener);
// @abi 0x007D49F0 void(ecx)
void ScriptSoundQueue_t_StopAll_007D49F0(ScriptSoundQueue_t* self);
// @abi 0x007D2E30 void(ecx)
void AnimSoundQueue_t_StopAll_007D2E30(AnimSoundQueue_t* self);
// @abi 0x004BE480 eax(s0)
word_t HandleIsAllocated_004BE480(word_t handle);
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
word_t AnimSound_t_Reset_004B3050(AnimSound_t* self);
// @abi 0x004B3590 void(ecx)
void AnimSoundQueue_t_Reset_004B3590(AnimSoundQueue_t* self);
// @abi 0x007D34F0 void(ecx)
void cAudioManager_DestroyFixedEntities_007D34F0(cAudioManager* self);
// @abi 0x007D3B10 void(ecx,s0)
void cAudioManager_ClearHandlesOfEntity_007D3B10(cAudioManager* self, int32_t index);
// @abi 0x004C7050 void(ecx)
void cMusicManager_Terminate_004C7050(cMusicManager* self);
// @abi 0x00401F20 al(s0:b)
bool cSampleManager_IsSampleBankLoaded_00401F20(uint8_t bank);
// @abi 0x007D5F60 void(ecx,s0:b)
void cSampleManager_FreeBankInfo_007D5F60(cSampleManager* self, uint8_t bank);
// @abi 0x007D6820 void(ecx,s0)
void cSampleManager_UnloadBank_007D6820(cSampleManager* self, int32_t bank);
// @abi 0x004CA5A0 void(ecx)
void cSampleManager_Terminate_004CA5A0(cSampleManager* self);
// @abi 0x007D5ED0 void(ecx,s0)
void cSampleManager_StopChannel_007D5ED0(cSampleManager* self, int32_t channel);
// @abi 0x004E1150 void()
void NullStub_004E1150();
void Mem_Free_00580EF0(void* memory);
// @abi 0x004C1500 void(ecx)
void EnvSound_t_FreeHandle_004C1500(EnvSound_t* self);
// @abi 0x007D3F10 void(ecx)
void cAudioManager_AddSampleToRequestedQueue_007D3F10(cAudioManager* self);
// @abi 0x004B2F00 void(ecx,s0:b)
void cAudioManager_SetSampleLooping_004B2F00(cAudioManager* self, uint8_t index);
void cAudioManager_SetupEnvSoundSample_004C1640(cAudioManager* self);
// Returns 0 when a one-shot cannot be heard or the sample is not in its bank; isAudible is cleared when a loop cannot be heard.
// @abi 0x004C1680 eax(ecx,s0:b,s1:b,s2)
int32_t cAudioManager_ComputeEnvSoundSample_004C1680(cAudioManager* self, uint8_t index, uint8_t counter, int32_t* isAudible);
// @abi 0x004C1830 void(ecx,s0:b)
void cAudioManager_SetEnvSoundOneShotRandomPitch_004C1830(cAudioManager* self, uint8_t index);
void cAudioManager_SetupScriptSoundSample_004C23E0(cAudioManager* self);
// @abi 0x004C2420 eax(ecx,s0:b,s1:b,s2)
int32_t cAudioManager_ComputeScriptSoundSample_004C2420(cAudioManager* self, uint8_t index, uint8_t counter,
                                                        int32_t* isAudible);
// @abi 0x004C2600 void(ecx,s0:b)
void cAudioManager_SetScriptSoundOneShot_004C2600(cAudioManager* self, uint8_t index);
// @abi 0x004CDEB0 void()
void Audio_TrackPeakMemory_004CDEB0();
int32_t imp_FMOD_Sound_release(void* sound);

void HandleSignal_004BE4A0(uint32_t* handle, uint32_t value);
void EnvSoundQueue_t_StopAll_007D4430(EnvSoundQueue_t* self);
void EnvSoundQueue_t_Reset_004C1D80(EnvSoundQueue_t* self);
void EnvSound_t_Reset_004C1A30(EnvSound_t* self);
void ScriptSoundQueue_t_Reset_004C31E0(ScriptSoundQueue_t* self);
void ScriptSound_t_Reset_004C2D40(ScriptSound_t* self);

// Counters that tell sounds of one entity apart; each goes round in its own range.
extern uint8_t g_PickupSoundCounter_00696106;
extern uint8_t g_CheatSoundCounter_00696107;
extern uint8_t g_EnvSoundCounter_00696708;
extern uint8_t g_ScriptSoundCounter_00696710;
extern int32_t g_DoorOpenCounter_006EE8C0;

extern int32_t g_RandomSign_00696700;  // 0 makes the displacement negative
extern uint32_t g_RandomSeed_006F9060;

extern cMusicManager g_MusicManager_006FC1B8;
extern cSampleManager g_SampleManager_006FC2E0;
extern int32_t g_LevelOutcome_006D3830;
extern float g_FrameTime_006ECE68;
extern int32_t g_CutsceneRunning_0078D584;  // the listener stays at the camera while set
extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;

// Free handles are kept on a stack of pointers into the pool.
extern uint32_t* g_EnvHandleStack_006F9068[kNumEnvSounds];
extern uint32_t g_EnvHandles_006F90B8[kNumEnvSounds];
extern uint8_t g_NumFreeEnvHandles_006F9108;
extern int32_t g_EnvHandlesReady_006F910C;
extern uint32_t* g_ScriptHandleStack_006F9114[kNumScriptSounds];
extern uint32_t g_ScriptHandles_006F913C[kNumScriptSounds];
extern uint8_t g_NumFreeScriptHandles_006F9164;
extern int32_t g_ScriptHandlesReady_006F9168;
}

// Class headers keep these members as raw bytes.
static inline tAudioEntity* AudioEntities(cAudioManager* self)
{
    return (tAudioEntity*)self->audioEntities;
}

static inline tSound* ActiveSamples(cAudioManager* self)
{
    return (tSound*)self->activeSamples;
}

static inline tSound* SampleQueue(cAudioManager* self)
{
    return (tSound*)self->sampleQueue;
}

static inline ScriptSoundQueue_t* ScriptSounds(cAudioManager* self)
{
    return (ScriptSoundQueue_t*)self->scriptSounds;
}

static inline AnimSoundQueue_t* AnimSounds(cAudioManager* self)
{
    return (AnimSoundQueue_t*)self->animSounds;
}

static inline EnvSoundQueue_t* EnvSounds(cAudioManager* self)
{
    return (EnvSoundQueue_t*)self->envSounds;
}

static inline ScriptSound_t* Entries(ScriptSoundQueue_t* queue)
{
    return (ScriptSound_t*)queue->entries;
}

static inline AnimSound_t* Entries(AnimSoundQueue_t* queue)
{
    return (AnimSound_t*)queue->entries;
}

static inline EnvSound_t* Entries(EnvSoundQueue_t* queue)
{
    return (EnvSound_t*)queue->entries;
}

static inline StreamSoundSlot_t* Slots(StreamSoundPool_t* pool)
{
    return (StreamSoundSlot_t*)pool->slots;
}

static inline String_t* SampleNameOf(ScriptSound_t* sound)
{
    return (String_t*)&sound->sampleName;
}

static inline void ClearPosition(float* position)
{
    position[3] = 0.0f;
    position[2] = 0.0f;
    position[1] = 0.0f;
    position[0] = 0.0f;
}

// Where an entity's root frame is.
static inline const float* PositionOf(void* entity)
{
    return ((Clump_t*)((CEntity*)entity)->clump)->rootFrame->local.m[3];
}

static inline void CopyPosition(float* to, const float* from)
{
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    to[3] = from[3];
}

// Steps a counter and starts again at first once it is past last.
static inline uint8_t NextCounter(uint8_t& counter, uint8_t first, uint8_t last)
{
    counter += 1;
    if (counter > last) {
        counter = first;
    }
    return counter;
}

// ---- Frontend sounds ----

// @fn 0x004B9D20 void(ecx,s0:w)
extern "C" void cAudioManager_PlayPickupSound_004B9D20(cAudioManager* self, uint16_t event)
{
    uint8_t counter = NextCounter(g_PickupSoundCounter_00696106, 10, 19);
    if (event == 4) {
        cAudioManager_PlayFrontendSample_004B7BA0(self, counter, kFrontendBank, "PICKUP_HEALTH", 0);
    } else if (event == 5 || event == 6) {
        cAudioManager_PlayFrontendSample_004B7BA0(self, counter, kFrontendBank, "PICKUP_WEAPON", 0);
    }
}

// @fn 0x004B9D70 void(ecx,s0:w)
extern "C" void cAudioManager_PlayTextBoxSound_004B9D70(cAudioManager* self, uint16_t event)
{
    if (event == 7) {
        cAudioManager_PlayFrontendSample_004B7BA0(self, kTextBoxCounter, kFrontendBank, "TEXTBOX", 0);
    }
}

// Plays the cheat sound on both sides at once.
// @fn 0x007D39A0 void(ecx,s0:w)
extern "C" void cAudioManager_PlayCheatSound_007D39A0(cAudioManager* self, uint16_t event)
{
    (void)event;
    uint8_t counter = NextCounter(g_CheatSoundCounter_00696107, 31, 40);
    cAudioManager_PlayFrontendSample_004B7BA0(self, counter, kFrontendBank, "CHEAT_LEFT", 270);
    counter = NextCounter(g_CheatSoundCounter_00696107, 31, 40);
    cAudioManager_PlayFrontendSample_004B7BA0(self, counter, kFrontendBank, "CHEAT_RIGHT", 90);
}

// ---- Doors and speech ----

// Picks the opening sample for what the door is made of and sets up the queued sample's counter.
// @fn 0x004BC050 al(ecx,s0,s1,s2,s3)
extern "C" bool cAudioManager_GetDoorOpenSample_004BC050(cAudioManager* self, int32_t unused, float volume, void* door,
                                                        const char** sample)
{
    (void)unused;
    (void)volume;
    switch (GetDoorMaterialClass_004B8200(door)) {
    case 0:
        *sample = "OPEN_WOOD";
        break;
    case 1:
        *sample = "OPEN_METAL";
        break;
    case 2:
        *sample = "OPEN_HEAVY_METAL";
        break;
    case 3:
        *sample = "OPEN_WIRE";
        break;
    case 4:
        *sample = "OPEN_IRONBAR_DOOR";
        break;
    }
    g_DoorOpenCounter_006EE8C0 = (g_DoorOpenCounter_006EE8C0 + 1) % 20;
    SampleQueue(self)->counter = (uint16_t)g_DoorOpenCounter_006EE8C0;
    SampleQueue(self)->releasingVolumeModifier = 4;
    return true;
}

// Whether the listener is close enough to the entity to hear this kind of speech.
// @fn 0x004BCA80 eax(ecx,s0,s1:w)
extern "C" int32_t cAudioManager_IsSpeechContextAudible_004BCA80(cAudioManager* self, void* entity, uint16_t context)
{
    if (entity == nullptr) {
        return 0;
    }
    if (context < kFirstSpeechContext || context >= kFirstSpeechContext + kNumSpeechContexts) {
        return 0;
    }
    float radius = GetSpeechContextRadius_004B86A0(context);
    double distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(self, PositionOf(entity));
    float radiusSquared = (float)((double)radius * radius);
    if (radiusSquared < distanceSquared) {
        return 0;
    }
    return 1;
}

// ---- Volumes and listener ----

// @fn 0x004BDC10 void(ecx,s0,s1)
extern "C" void cAudioManager_SetEntityStatus_004BDC10(cAudioManager* self, uint32_t index, int32_t status)
{
    if (self->isInitialised != 0 && index < kNumAudioEntities && AudioEntities(self)[index].isUsed != 0) {
        AudioEntities(self)[index].status = status;
    }
}

// Always sets the one sample manager's volume, whatever object it is called on.
// @fn 0x004BDDE0 void(s0:b)
extern "C" void cSampleManager_SetMusicFadeVolume_004BDDE0(uint8_t volume)
{
    g_SampleManager_006FC2E0.musicFadeVolume = volume;
}

// Fades the ambient streams out, once, when the game pauses.
// @fn 0x004BDE10 void(ecx)
extern "C" void cAudioManager_DuckAmbientStreams_004BDE10(cAudioManager* self)
{
    if (g_LevelOutcome_006D3830 == 0 && self->ambientStreamsPlaying != 0 && self->isPaused == 0) {
        self->isPaused = 1;
        cMusicManager_FadeOutAmbientTracks_004C6290(&g_MusicManager_006FC1B8, 1.0f);
    }
}

// A random number below range; the sign flips whenever the number is odd.
// @fn 0x007D3A30 eax(ecx,s0)
extern "C" int32_t cAudioManager_RandomDisplacement_007D3A30(cAudioManager* self, uint32_t range)
{
    if (range == 0) {
        return 0;
    }
    uint32_t pick = (range + g_RandomSeed_006F9060) % kNumRandomNumbers;
    uint32_t displacement = (uint32_t)self->randomTable[pick] % range;
    g_RandomSeed_006F9060 += displacement;
    if ((displacement & 1) != 0) {
        g_RandomSign_00696700 = g_RandomSign_00696700 == 0;
    }
    if (g_RandomSign_00696700 == 0) {
        displacement = 0 - displacement;
    }
    return (int32_t)displacement;
}

// Lets every audio entity queue its samples, then forgets its events.
// @fn 0x007D3AB0 void(ecx)
extern "C" void cAudioManager_ProcessEntities_007D3AB0(cAudioManager* self)
{
    for (uint32_t i = 0; i < self->numAudioEntities; i++) {
        cAudioManager_ProcessEntity_004BDBB0(self, self->audioEntityIndices[i]);
        AudioEntities(self)[self->audioEntityIndices[i]].numEvents = 0;
    }
}

// The listener looks the way the camera does, but normally stands at the player's head.
// @fn 0x004BE280 void(ecx)
extern "C" void cAudioManager_UpdateListener_004BE280(cAudioManager* self)
{
    if (g_Camera_00789488 == nullptr) {
        SetListener_004CDF30(self->listenerMatrix, 0);
        return;
    }
    Matrix_Assign_0057E6F0((Matrix*)self->listenerMatrix, &((Frame_t*)g_Camera_00789488->frame)->local);
    if (g_Player_00789490 != nullptr && g_CutsceneRunning_0078D584 == 0) {
        float* position = &self->listenerMatrix[12];
        CopyPosition(position, PositionOf(g_Player_00789490));
        position[1] = (float)((double)position[1] + 1.7f);
    }
    SetListener_004CDF30(self->listenerMatrix, 1);
}

// ---- Request queues ----

// Empties the queue being filled; the order list gets the sample count, an index no sample has.
// @fn 0x004BE320 void(ecx)
extern "C" void cAudioManager_ClearRequestedQueue_004BE320(cAudioManager* self)
{
    for (uint32_t i = 0; i < self->numActiveSamples; i++) {
        self->requestedOrder[self->activeQueue * kSamplesPerQueue + i] = self->numActiveSamples;
    }
    self->requestedCount[self->activeQueue] = 0;
}

// @fn 0x004BE380 void(ecx)
extern "C" void cAudioManager_ClearActiveHandles_004BE380(cAudioManager* self)
{
    for (uint8_t i = 0; i < self->numActiveSamples; i++) {
        ActiveSamples(self)[i].handle = nullptr;
    }
}

// @fn 0x00426E70 void(ecx)
extern "C" void cAudioManager_GenerateIntegerRandomNumberTable_00426E70(cAudioManager* self)
{
    for (int32_t i = 0; i < kNumRandomNumbers; i++) {
        self->randomTable[i] = rand();
    }
}

// Stops all queued sounds and forgets collisions, reflections and the mission sample.
// @fn 0x004C4BB0 void(ecx)
extern "C" void cAudioManager_ResetLevelSounds_004C4BB0(cAudioManager* self)
{
    ScriptSoundQueue_t_StopAll_007D49F0(ScriptSounds(self));
    AnimSoundQueue_t_StopAll_007D2E30(AnimSounds(self));
    EnvSoundQueue_t_StopAll_007D4430(EnvSounds(self));

    cAudioCollisionManager* collisions = (cAudioCollisionManager*)self->collisionManager;
    for (int32_t i = 0; i < 10; i++) {
        collisions->order[i] = 10;
    }
    collisions->count = 0;
    self->missionSampleActive = 0;
    self->resetReflections = 1;
    AT(int32_t, self, 0x9784) = 0;
    AT(int32_t, self, 0x9788) = 0;
}

// ---- Handles ----

// Marks a handle as in use.
// @fn 0x004BE460 void(s0)
extern "C" void HandleInit_004BE460(uint32_t* handle)
{
    if (handle != nullptr) {
        *handle |= kHandleAllocated;
    }
}

// Tells whoever holds the handle how its sound is doing, if the handle is in use.
// @fn 0x004BE4A0 void(s0,s1)
extern "C" void HandleSignal_004BE4A0(uint32_t* handle, uint32_t value)
{
    if (handle != nullptr && HandleIsAllocated_004BE480(*handle) != 0) {
        *handle = value | kHandleAllocated;
    }
}

// Moves an occlusion value towards its target, taking occlusionFadeTime to go from 0 to 1.
// @fn 0x004BE5A0 void(ecx,s0,s1)
extern "C" void cAudioManager_FadeOcclusionTo_004BE5A0(cAudioManager* self, float target, float* value)
{
    if (target == *value) {
        return;
    }
    float elapsed = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    if (*value < target) {
        float next = (float)((double)elapsed / self->occlusionFadeTime + *value);
        *value = next;
        if (next >= target) {
            *value = target;
        }
    } else {
        float next = (float)(*value - (double)elapsed / self->occlusionFadeTime);
        *value = next;
        if (next <= target) {
            *value = target;
        }
    }
}

// ---- Sound queue constructors ----

// @fn 0x004BF0A0 eax(ecx)
extern "C" ScriptSoundQueue_t* ScriptSoundQueue_t_Constructor_004BF0A0(ScriptSoundQueue_t* self)
{
    for (int32_t i = 0; i < kNumScriptSounds; i++) {
        ScriptSound_t* sound = &Entries(self)[i];
        String_t_String_t_005FDA60(SampleNameOf(sound));
        ClearPosition(sound->position);
        ScriptSound_t_Reset_004C2D40(sound);
    }
    ScriptSound_t* pending = (ScriptSound_t*)self->pending;
    String_t_String_t_005FDA60(SampleNameOf(pending));
    ClearPosition(pending->position);
    ScriptSound_t_Reset_004C2D40(pending);
    ScriptSoundQueue_t_Reset_004C31E0(self);
    return self;
}

// @fn 0x004BF110 eax(ecx)
extern "C" AnimSoundQueue_t* AnimSoundQueue_t_Constructor_004BF110(AnimSoundQueue_t* self)
{
    for (int32_t i = 0; i < kNumAnimSounds; i++) {
        AnimSound_t* sound = &Entries(self)[i];
        ClearPosition(sound->position);
        AnimSound_t_Reset_004B3050(sound);
    }
    AnimSound_t* pending = (AnimSound_t*)self->pending;
    ClearPosition(pending->position);
    AnimSound_t_Reset_004B3050(pending);
    AnimSoundQueue_t_Reset_004B3590(self);
    return self;
}

// @fn 0x004BF170 eax(ecx)
extern "C" EnvSoundQueue_t* EnvSoundQueue_t_Constructor_004BF170(EnvSoundQueue_t* self)
{
    for (int32_t i = 0; i < kNumEnvSounds; i++) {
        EnvSound_t* sound = &Entries(self)[i];
        ClearPosition(sound->position);
        EnvSound_t_Reset_004C1A30(sound);
    }
    EnvSound_t* pending = (EnvSound_t*)self->pending;
    ClearPosition(pending->position);
    EnvSound_t_Reset_004C1A30(pending);
    EnvSoundQueue_t_Reset_004C1D80(self);
    return self;
}

// ---- Shutdown and audio entities ----

// Drops every audio entity, then shuts down the music and sample managers.
// @fn 0x004BF270 void(ecx)
extern "C" void cAudioManager_Terminate_004BF270(cAudioManager* self)
{
    if (self->isInitialised == 0) {
        return;
    }
    for (int32_t i = 0; i < kNumAudioEntities; i++) {
        AudioEntities(self)[i].isUsed = 0;
        self->audioEntityIndices[i] = kNumAudioEntities;
        self->stopSpeechRequested[i] = false;
    }
    self->numAudioEntities = 0;
    cAudioManager_DestroyFixedEntities_007D34F0(self);
    cMusicManager_Terminate_004C7050(&g_MusicManager_006FC1B8);
    for (int32_t bank = 0; bank < kNumSampleBanks; bank++) {
        if (cSampleManager_IsSampleBankLoaded_00401F20((uint8_t)bank)) {
            cSampleManager_FreeBankInfo_007D5F60(&g_SampleManager_006FC2E0, (uint8_t)bank);
            cSampleManager_UnloadBank_007D6820(&g_SampleManager_006FC2E0, bank);
        }
    }
    cSampleManager_Terminate_004CA5A0(&g_SampleManager_006FC2E0);
    self->isInitialised = 0;
    NullStub_004E1150();
    void* memory = AT(void*, self, 0xA6A8);
    if (memory != nullptr) {
        Mem_Free_00580EF0(memory);
    }
}

// Takes a free slot for an entity and returns its index, or a negative number: -4 not initialised,
// -2 no entity, -1 bad type, -3 no slot left.
// @fn 0x004BF330 eax(ecx,s0,s1)
extern "C" int32_t cAudioManager_CreateEntity_004BF330(cAudioManager* self, int32_t type, void* entity)
{
    if (self->isInitialised == 0) {
        return -4;
    }
    if (entity == nullptr) {
        return -2;
    }
    if (type >= kNumAudioEntityTypes) {
        return -1;
    }
    for (int32_t i = 0; i < kNumAudioEntities; i++) {
        tAudioEntity* slot = &AudioEntities(self)[i];
        if (slot->isUsed != 0) {
            continue;
        }
        slot->entity = entity;
        slot->type = type;
        slot->isUsed = 1;
        slot->status = 0;
        slot->events[0] = kEventNone;
        slot->events[1] = kEventNone;
        slot->events[2] = kEventNone;
        slot->events[3] = kEventNone;
        slot->numEvents = 0;
        self->audioEntityIndices[self->numAudioEntities] = i;
        self->numAudioEntities += 1;
        return i;
    }
    return -3;
}

// Frees a slot and closes the gap it leaves in the list of used ones.
// @fn 0x004BF3F0 void(ecx,s0)
extern "C" void cAudioManager_DestroyEntity_004BF3F0(cAudioManager* self, uint32_t index)
{
    if (self->isInitialised == 0 || index >= kNumAudioEntities || AudioEntities(self)[index].isUsed == 0) {
        return;
    }
    cAudioManager_ClearHandlesOfEntity_007D3B10(self, (int32_t)index);
    AudioEntities(self)[index].isUsed = 0;

    uint32_t count = self->numAudioEntities;
    for (uint32_t i = 0; i < count; i++) {
        if ((uint32_t)self->audioEntityIndices[i] != index) {
            continue;
        }
        if (i < kNumAudioEntities - 1) {
            memmove(&self->audioEntityIndices[i], &self->audioEntityIndices[i + 1], (count - i - 1) * sizeof(int32_t));
        }
        self->numAudioEntities -= 1;
        self->audioEntityIndices[self->numAudioEntities] = kNumAudioEntities;
        return;
    }
}

// Stops the channels whose sample nobody asked for this frame.
// @fn 0x007D3E70 void(ecx)
extern "C" void cAudioManager_StopUnprocessedActiveSamples_007D3E70(cAudioManager* self)
{
    for (int32_t i = 0; i < self->numActiveSamples; i++) {
        tSound* sample = &ActiveSamples(self)[i];
        if (sample->sampleIndex == kSampleNone || sample->isProcessed != 0) {
            continue;
        }
        cSampleManager_StopChannel_007D5ED0(&g_SampleManager_006FC2E0, i);
        sample->sampleIndex = kSampleNone;
        sample->entityIndex = kEntityNone;
        if (sample->handle != nullptr) {
            // Bug in the original: it means to ask whether the sample's entity is still in use, but
            // entityIndex is already -5, so it reads 5 slots before the table, inside activeSamples.
            if (AT(int32_t, self, 0x64F0 + kEntityNone * 0x2C) != 0) {
                HandleSignal_004BE4A0((uint32_t*)sample->handle, kHandleFinished);
            }
            sample->handle = nullptr;
        }
    }
}

// ---- Environment sounds ----

// Gives the sound a handle from the stack of free ones.
// @fn 0x007D43D0 void(ecx)
extern "C" void EnvSound_t_AllocHandle_007D43D0(EnvSound_t* self)
{
    g_NumFreeEnvHandles_006F9108 -= 1;
    self->handle = g_EnvHandleStack_006F9068[g_NumFreeEnvHandles_006F9108];
    g_EnvHandleStack_006F9068[g_NumFreeEnvHandles_006F9108] = nullptr;
    *(uint32_t*)self->handle = 0;
    HandleInit_004BE460((uint32_t*)self->handle);
}

// Reports the playing sounds as finished, and drops the new ones.
// @fn 0x007D4430 void(ecx)
extern "C" void EnvSoundQueue_t_StopAll_007D4430(EnvSoundQueue_t* self)
{
    uint8_t total = (uint8_t)(self->numNew + self->numPlaying);
    if (total == 0) {
        return;
    }
    uint8_t i = 0;
    for (; i < self->numPlaying; i++) {
        EnvSound_t* sound = &Entries(self)[i];
        // A one-shot that was started and queued signals its handle by itself.
        const uint8_t queuedOneShot = kSoundOneShot | kSoundStarted | kSoundQueued;
        if ((sound->flags & queuedOneShot) != queuedOneShot) {
            HandleSignal_004BE4A0((uint32_t*)sound->handle, kHandleFinished);
        }
    }
    for (; i < total; i++) {
        EnvSound_t_FreeHandle_004C1500(&Entries(self)[i]);
        self->numNew -= 1;
    }
}

// Queues the sample of a looping sound, which moves with its entity if it has one.
// @fn 0x004C18E0 void(ecx,s0:b)
extern "C" void cAudioManager_ProcessEnvLoop_004C18E0(cAudioManager* self, uint8_t index)
{
    EnvSound_t* sound = &Entries(EnvSounds(self))[index];
    if (sound->entity != nullptr) {
        CopyPosition(sound->position, PositionOf(sound->entity));
    }
    uint8_t counter = sound->counter;
    int32_t isAudible = 0;
    cAudioManager_SetupEnvSoundSample_004C1640(self);
    cAudioManager_ComputeEnvSoundSample_004C1680(self, index, counter, &isAudible);
    cAudioManager_SetSampleLooping_004B2F00(self, index);
    if (isAudible != 0) {
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
    }
}

// The first call also fills the stack of free handles.
// @fn 0x004C1A30 void(ecx)
extern "C" void EnvSound_t_Reset_004C1A30(EnvSound_t* self)
{
    self->estimatedVolume = 0.0f;
    self->flags = 0;
    self->handle = nullptr;
    self->sampleName = nullptr;
    self->id = 0;
    ClearPosition(self->position);
    self->entity = nullptr;
    self->volume = 0;
    self->radius = 0;
    self->counter = 0xFF;

    if (g_EnvHandlesReady_006F910C == 0) {
        for (int32_t i = 0; i < kNumEnvSounds; i++) {
            g_EnvHandleStack_006F9068[i] = &g_EnvHandles_006F90B8[i];
        }
        g_NumFreeEnvHandles_006F9108 = kNumEnvSounds;
        g_EnvHandlesReady_006F910C = 1;
    }
}

// Gives a new sound its counter and queues its sample; 0 if it is a one-shot nobody
// would hear or its sample is not loaded.
// @fn 0x007D4630 eax(ecx,s0:b)
extern "C" int32_t cAudioManager_ProcessNewEnvSound_007D4630(cAudioManager* self, uint8_t index)
{
    uint8_t counter = NextCounter(g_EnvSoundCounter_00696708, 1, 40);
    EnvSound_t* sound = &Entries(EnvSounds(self))[index];
    sound->counter = counter;
    if ((sound->flags & kSoundStarted) != 0) {
        return 1;
    }
    int32_t isAudible = 1;
    if (cAudioManager_ComputeEnvSoundSample_004C1680(self, index, counter, &isAudible) == 0) {
        HandleSignal_004BE4A0((uint32_t*)sound->handle, kHandleFinished);
        return 0;
    }
    if ((sound->flags & kSoundOneShot) != 0) {
        cAudioManager_SetEnvSoundOneShotRandomPitch_004C1830(self, index);
    } else {
        cAudioManager_SetSampleLooping_004B2F00(self, index);
    }
    if (isAudible != 0) {
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
    }
    return 1;
}

// @fn 0x004C1D80 void(ecx)
extern "C" void EnvSoundQueue_t_Reset_004C1D80(EnvSoundQueue_t* self)
{
    for (int32_t i = 0; i < kNumEnvSounds; i++) {
        EnvSound_t_Reset_004C1A30(&Entries(self)[i]);
    }
    self->numPlaying = 0;
    self->numNew = 0;
    EnvSound_t_Reset_004C1A30((EnvSound_t*)self->pending);
}

// ---- Script sounds ----

// Gives the sound a handle from the stack of free ones.
// @fn 0x007D4990 void(ecx)
extern "C" void ScriptSound_t_AllocHandle_007D4990(ScriptSound_t* self)
{
    g_NumFreeScriptHandles_006F9164 -= 1;
    self->handle = g_ScriptHandleStack_006F9114[g_NumFreeScriptHandles_006F9164];
    g_ScriptHandleStack_006F9114[g_NumFreeScriptHandles_006F9164] = nullptr;
    *(uint32_t*)self->handle = 0;
    HandleInit_004BE460((uint32_t*)self->handle);
}

// Queues the sample of a looping sound, which moves with its entity if it has one.
// @fn 0x004C2650 void(ecx,s0:b)
extern "C" void cAudioManager_ProcessScriptLoop_004C2650(cAudioManager* self, uint8_t index)
{
    ScriptSound_t* sound = &Entries(ScriptSounds(self))[index];
    if (sound->entity != nullptr) {
        CopyPosition(sound->position, PositionOf(sound->entity));
    }
    uint8_t counter = sound->counter;
    int32_t isAudible = 0;
    cAudioManager_SetupScriptSoundSample_004C23E0(self);
    cAudioManager_ComputeScriptSoundSample_004C2420(self, index, counter, &isAudible);
    cAudioManager_SetSampleLooping_004B2F00(self, index);
    if (isAudible != 0) {
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
    }
}

// Queues a one-shot's sample once, on the second call.
// @fn 0x004C26F0 void(ecx,s0:b)
extern "C" void cAudioManager_ProcessScriptOneShot_004C26F0(cAudioManager* self, uint8_t index)
{
    ScriptSound_t* sound = &Entries(ScriptSounds(self))[index];
    if ((sound->flags & kSoundQueued) != 0) {
        return;
    }
    if ((sound->flags & kSoundWaited) == 0) {
        sound->flags |= kSoundWaited;
        sound->framesPlayed = 1;
        return;
    }
    uint8_t counter = sound->counter;
    sound->flags |= kSoundQueued;
    int32_t isAudible = 0;
    cAudioManager_SetupScriptSoundSample_004C23E0(self);
    if (cAudioManager_ComputeScriptSoundSample_004C2420(self, index, counter, &isAudible) == 0) {
        HandleSignal_004BE4A0((uint32_t*)sound->handle, kHandleFinished);
        return;
    }
    cAudioManager_SetScriptSoundOneShot_004C2600(self, index);
    cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
}

// The first call also fills the stack of free handles.
// @fn 0x004C2D40 void(ecx)
extern "C" void ScriptSound_t_Reset_004C2D40(ScriptSound_t* self)
{
    self->flags = 0;
    self->handle = nullptr;
    if (self->sampleNameCapacity > 0) {
        String_t_Dtor_005FDB40(SampleNameOf(self));
    }
    self->id = 0;
    self->estimatedVolume = 0.0f;
    ClearPosition(self->position);
    self->entity = nullptr;
    self->volume = 0;
    self->radius = 0;
    self->counter = 0xFF;

    if (g_ScriptHandlesReady_006F9168 == 0) {
        for (int32_t i = 0; i < kNumScriptSounds; i++) {
            g_ScriptHandleStack_006F9114[i] = &g_ScriptHandles_006F913C[i];
        }
        g_NumFreeScriptHandles_006F9164 = kNumScriptSounds;
        g_ScriptHandlesReady_006F9168 = 1;
    }
}

// Gives a new sound its counter and queues its sample; 0 if it is a one-shot nobody
// would hear or its sample is not loaded.
// @fn 0x00428A60 eax(ecx,s0:b)
extern "C" int32_t cAudioManager_ProcessNewScriptSound_00428A60(cAudioManager* self, uint8_t index)
{
    uint8_t counter = NextCounter(g_ScriptSoundCounter_00696710, 1, 30);
    ScriptSound_t* sound = &Entries(ScriptSounds(self))[index];
    sound->counter = counter;
    if ((sound->flags & kSoundStarted) != 0) {
        return 1;
    }
    int32_t isAudible = 1;
    if (cAudioManager_ComputeScriptSoundSample_004C2420(self, index, counter, &isAudible) == 0) {
        HandleSignal_004BE4A0((uint32_t*)sound->handle, kHandleFinished);
        return 0;
    }
    if ((sound->flags & kSoundOneShot) != 0) {
        cAudioManager_SetScriptSoundOneShot_004C2600(self, index);
    } else {
        cAudioManager_SetSampleLooping_004B2F00(self, index);
    }
    if (isAudible != 0) {
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
    }
    return 1;
}

// @fn 0x004C31E0 void(ecx)
extern "C" void ScriptSoundQueue_t_Reset_004C31E0(ScriptSoundQueue_t* self)
{
    for (int32_t i = 0; i < kNumScriptSounds; i++) {
        ScriptSound_t_Reset_004C2D40(&Entries(self)[i]);
    }
    self->numPlaying = 0;
    self->numNew = 0;
    ScriptSound_t_Reset_004C2D40((ScriptSound_t*)self->pending);
}

// ---- Streamed sounds ----

// @fn 0x004C3820 void(ecx)
extern "C" void StreamSoundPool_t_Constructor_004C3820(StreamSoundPool_t* self)
{
    for (int32_t i = 0; i < kNumStreamSounds; i++) {
        StreamSoundSlot_t* slot = &Slots(self)[i];
        slot->index = i;
        slot->sound = nullptr;
        slot->state = kSlotFree;
        slot->field14 = -1;
        slot->openState = kOpenStateNone;
        slot->flag11C = false;
        slot->parentSound = nullptr;
    }
    self->isInitialised = true;
}

// Releases the sounds that were waiting for it, with their parents, and frees every slot.
// @fn 0x007D5210 void(ecx)
extern "C" void StreamSoundPool_t_ReleaseAll_007D5210(StreamSoundPool_t* self)
{
    for (int32_t i = 0; i < kNumStreamSounds; i++) {
        StreamSoundSlot_t* slot = &Slots(self)[i];
        if (slot->state == kSlotReleasing && slot->ownsSound && slot->sound != nullptr) {
            StreamSoundSlot_t* parent = (StreamSoundSlot_t*)slot->parentSound;  // another slot, not a sound
            if (parent != nullptr) {
                if (imp_FMOD_Sound_release(parent->sound) != 0) {
                    Audio_TrackPeakMemory_004CDEB0();
                }
                parent->state = kSlotFree;
                parent->field14 = -1;
                parent->sound = nullptr;
            }
            if (imp_FMOD_Sound_release(slot->sound) != 0) {
                Audio_TrackPeakMemory_004CDEB0();
            }
        }
        slot->field14 = -1;
        slot->sound = nullptr;
        slot->state = kSlotFree;
    }
}

// @fn 0x004C3A60 void(s0)
extern "C" void StreamSoundSlot_t_RequestRelease_004C3A60(StreamSoundSlot_t* slot)
{
    slot->state = kSlotReleasing;
}
