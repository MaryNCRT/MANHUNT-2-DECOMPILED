// The audio manager's frame: collects the samples requested this frame in one of two queues
// (sorted by loudness), matches them with the 64 active channels, and services the queues of
// environment and script sounds.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/EnvSoundQueue_t.h"
#include "mh2/classes/EnvSound_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/ScriptSoundQueue_t.h"
#include "mh2/classes/ScriptSound_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/aGEN_Array.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/tAudioEntity.h"
#include "mh2/classes/tSampleInfo.h"
#include "mh2/classes/tSound.h"

enum {
    kNumChannels = 64,
    kQueueSize = 64,
    kNumQueues = 2,
    kNumReflections = 5,
    kMaxEnvSounds = 20,

    kEntityNone = -5,
    kSampleNone = 0x35E3,
    kLastSample = 0x35E2,
    kBankNone = 10,
    kHandleFinished = 1,

    kFixedChannelNone = -1,
    kOcclusionStepsNone = 0xFF,
    kReleasingStepNone = 0xFF,
    kMaxReleasingModifier = 20,
    kFirstReflectionCounter = 0x100,  // counters from here on belong to reflections

    // Flags of EnvSound_t and ScriptSound_t.
    kSoundOneShot = 2,
    kSoundReady = 4,    // (?)
    kSoundWaited = 8,   // one frame has passed since the sound was set up
    kSoundQueued = 0x10,

    // Byte offset in the stream's vtable.
    kStreamResume = 0x10,
};

extern "C" {
// @abi 0x004BE4A0 void(s0,s1)
void HandleSignal_004BE4A0(uint32_t* handle, uint32_t value);
// @abi 0x004BE4D0 eax(s0)
word_t HandleIsFinished_004BE4D0(word_t handle);
// @abi 0x004BE070 eax(ecx,s0)
tSound* tSound_CopyFrom_004BE070(tSound* self, const tSound* other);
// @abi 0x004C8BF0 void(ecx,s0,s1)
void cSampleManager_SetChannelVolumeRaw_004C8BF0(cSampleManager* self, int32_t channel, uint32_t volume);
// @abi 0x007D5ED0 void(ecx,s0)
void cSampleManager_StopChannel_007D5ED0(cSampleManager* self, int32_t channel);
// @abi 0x004A4AA0 eax(ecx,s0)
int32_t cSampleManager_GetChannelUsedFlag_004A4AA0(cSampleManager* self, int32_t channel);
// @abi 0x0042BBB0 void(ecx,s0)
void cSampleManager_PauseChannel_0042BBB0(cSampleManager* self, int32_t channel);
// @abi 0x00427F90 void(ecx,s0)
void cSampleManager_ResumeChannel_00427F90(cSampleManager* self, int32_t channel);
// @abi 0x004CA2B0 eax(ecx)
int32_t cSampleManager_Initialise_004CA2B0(cSampleManager* self);
// @abi 0x007D5FB0 al(ecx,s0,s1,s2,s3)
bool cSampleManager_GetSampleInfo_007D5FB0(cSampleManager* self, int32_t bank, const char* name, tSampleInfo* info,
                                           int32_t unused);

// @abi 0x004BF330 eax(ecx,s0,s1)
int32_t cAudioManager_CreateEntity_004BF330(cAudioManager* self, int32_t type, void* entity);
// @abi 0x004BDC10 void(ecx,s0,s1)
void cAudioManager_SetEntityStatus_004BDC10(cAudioManager* self, uint32_t index, int32_t status);
// Returns the volume unchanged.
// @abi 0x004BDE50 al(s0:b,s1,s2)
uint8_t cAudioManager_ComputeVolume_004BDE50(uint8_t volume, float radius, float distance);
// @abi 0x004BDED0 st0(ecx,s0)
float cAudioManager_RandomSemitoneDisplacement_004BDED0(cAudioManager* self, float range);
// @abi 0x004B89D0 st0(ecx,s0)
float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position);
// @abi 0x004D5470 st0(s0)
float GetListenerOcclusion_004D5470(const Vec3* point);
// @abi 0x00402700 al(s0)
uint8_t ClampTo1_127_00402700(int32_t value);
// @abi 0x0041CEE1 st0(s0:b,s1:b,s2)
float LinearFalloffVolume_0041CEE1(uint8_t volume, uint8_t radius, float distance);

// @abi 0x004BFA50 void(ecx,s0,s1,s2)
void cAudioManager_UpdateActiveSample_004BFA50(cAudioManager* self, int32_t channel, tSound** requested, tSound** active);
// @abi 0x007D3E70 void(ecx)
void cAudioManager_StopUnprocessedActiveSamples_007D3E70(cAudioManager* self);
// Returns how many samples it started.
// @abi 0x004BFFA0 al(ecx)
uint8_t cAudioManager_StartNewSamples_004BFFA0(cAudioManager* self);

// @abi 0x004BE320 void(ecx)
void cAudioManager_ClearRequestedQueue_004BE320(cAudioManager* self);
// @abi 0x007D3AB0 void(ecx)
void cAudioManager_ProcessEntities_007D3AB0(cAudioManager* self);
// @abi 0x004B6690 void(ecx)
void cAudioManager_ServiceCollisions_004B6690(cAudioManager* self);
// @abi 0x007D4E20 void(ecx)
void cAudioManager_ProcessScriptSounds_007D4E20(cAudioManager* self);
// @abi 0x004B3690 void(ecx)
void cAudioManager_ProcessAnimSounds_004B3690(cAudioManager* self);
// @abi 0x004BCB00 void(ecx)
void cAudioManager_ProcessMiscSounds_004BCB00(cAudioManager* self);
// @abi 0x004BC840 void(ecx)
void cAudioManager_ProcessMissionAudio_004BC840(cAudioManager* self);
// @abi 0x007D3910 void(ecx)
void cAudioManager_UpdateReverb_007D3910(cAudioManager* self);
// @abi 0x004CDAE0 void()
void AgeSnd_Update_004CDAE0();

// @abi 0x00426E70 void(ecx)
void cAudioManager_GenerateIntegerRandomNumberTable_00426E70(cAudioManager* self);
// @abi 0x004BDE00 al()
uint8_t GetMusicFadeVolume_004BDE00();
// @abi 0x004BDE10 void(ecx)
void cAudioManager_DuckAmbientStreams_004BDE10(cAudioManager* self);
// @abi 0x004BE280 void(ecx)
void cAudioManager_UpdateListener_004BE280(cAudioManager* self);
// @abi 0x004BCB20 void(ecx)
void cAudioManager_ProcessEnvironmentProbes_004BCB20(cAudioManager* self);
// @abi 0x004BF6D0 void(ecx)
void cAudioManager_UpdateReflections_004BF6D0(cAudioManager* self);

// @abi 0x004C6D30 void(ecx)
void cMusicManager_Initialise_004C6D30(cMusicManager* self);
// @abi 0x004C5D10 al(ecx)
uint8_t cMusicManager_GetMode_004C5D10(cMusicManager* self);
// @abi 0x004C68E0 void(ecx)
void cMusicManager_PauseLayeredMusic_004C68E0(cMusicManager* self);
// @abi 0x004C68F0 void(ecx)
void cMusicManager_ResumeLayeredMusic_004C68F0(cMusicManager* self);
// @abi 0x004C8980 void(ecx)
void cMusicManager_Service_004C8980(cMusicManager* self);
// @abi 0x004C6840 void(ecx)
void cMusicManager_PauseScriptedStreams_004C6840(cMusicManager* self);
// @abi 0x004C6860 void(ecx)
void cMusicManager_ResumeScriptedStreams_004C6860(cMusicManager* self);
// @abi 0x004C6880 void(ecx)
void cMusicManager_PauseExecutionAudio_004C6880(cMusicManager* self);

// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x004CB3F0 void(ecx)
void cSpeechManager_PauseAll_004CB3F0(cSpeechManager* self);
// @abi 0x004CB420 void(ecx)
void cSpeechManager_ResumeAll_004CB420(cSpeechManager* self);
// @abi 0x004CEFB0 void(s0:b)
void StopAllEvents_004CEFB0(bool stop);

// @abi 0x004C1490 void(ecx)
void EnvSound_t_AssignId_004C1490(EnvSound_t* self);
// @abi 0x007D43D0 void(ecx)
void EnvSound_t_AllocHandle_007D43D0(EnvSound_t* self);
// @abi 0x004C1500 void(ecx)
void EnvSound_t_FreeHandle_004C1500(EnvSound_t* self);
// @abi 0x004C15D0 eax(ecx,s0)
void* EnvSound_t_CopyFrom_004C15D0(EnvSound_t* self, const EnvSound_t* other);
// @abi 0x004C1A30 void(ecx)
void EnvSound_t_Reset_004C1A30(EnvSound_t* self);
// @abi 0x004C1640 void(ecx)
void cAudioManager_SetupEnvSoundSample_004C1640(cAudioManager* self);
// @abi 0x004C1890 void(ecx,s0:b)
void cAudioManager_SetEnvSoundOneShot_004C1890(cAudioManager* self, uint8_t index);
// @abi 0x007D4630 eax(ecx,s0:b)
int32_t cAudioManager_ProcessNewEnvSound_007D4630(cAudioManager* self, uint8_t index);
// @abi 0x004C18E0 void(ecx,s0:b)
void cAudioManager_ProcessEnvLoop_004C18E0(cAudioManager* self, uint8_t index);
// @abi 0x004C2160 void(ecx)
void ScriptSound_t_FreeHandle_004C2160(ScriptSound_t* self);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0056A9C0 eax(ecx)
word_t aGEN_Array_IsAllocated_0056A9C0(aGEN_Array* self);
// @abi 0x00562DF0 eax()
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x004103A7 eax()
int32_t GetFrontendMode_004103A7();

// Defined further down.
void cAudioManager_AddSampleToRequestedQueue_007D3F10(cAudioManager* self);

extern cAudioManager g_AudioManager_006EE908;
extern cSampleManager g_SampleManager_006FC2E0;
extern cMusicManager g_MusicManager_006FC1B8;
extern cDMAudio g_DMAudio_00696ED8;
extern Camera_t* g_Camera_00789488;
extern int32_t g_LevelOutcome_006D3830;
extern int32_t g_GameState_006D3834;  // 1 while playing (?)
extern int32_t g_Unknown_0075B0F4;    // blocks menu input while set
extern bool g_Unknown_0076E5B3;       // like g_Paused, stops the game clock
}

// The sample that is being put together for the requested queue.
static tSound* QueuedSample(cAudioManager* self)
{
    return (tSound*)self->sampleQueue;
}

static tSound* RequestedSamples(cAudioManager* self, uint32_t queue)
{
    return (tSound*)self->requestedSamples + queue * kQueueSize;
}

// Indices into RequestedSamples(queue), loudest first.
static uint8_t* RequestedOrder(cAudioManager* self, uint32_t queue)
{
    return self->requestedOrder + queue * kQueueSize;
}

static tSound* ActiveSamples(cAudioManager* self)
{
    return (tSound*)self->activeSamples;
}

static EnvSound_t* EnvSounds(cAudioManager* self)
{
    return (EnvSound_t*)self->envSounds;
}

static bool IsEntityUsed(cAudioManager* self, int32_t entityIndex)
{
    return ((tAudioEntity*)self->audioEntities)[entityIndex].isUsed != 0;
}

static bool IsSameSample(const tSound* a, const tSound* b)
{
    return a->entityIndex == b->entityIndex && a->counter == b->counter && a->sampleIndex == b->sampleIndex &&
           a->bankIndex == b->bankIndex;
}

// How much a releasing sound loses each frame; kReleasingStepNone until it is worked out.
static uint8_t& ReleasingVolumeStep(tSound* sound)
{
    return AT(uint8_t, sound, 0x78);
}

// Puts the sample in `slot` at `position` (the end) of the current queue's order, then moves it
// up in front of the first sample with a higher sort key.
// @fn 0x004BE160 void(ecx,s0:b,s1:b)
extern "C" void cAudioManager_AddDetailsToRequestedOrderList_004BE160(cAudioManager* self, uint8_t position, uint8_t slot)
{
    RequestedOrder(self, self->activeQueue)[position] = slot;

    uint8_t* order = RequestedOrder(self, self->activeQueue);
    const tSound* sounds = RequestedSamples(self, self->activeQueue);
    uint32_t key = (uint32_t)sounds[slot].calculatedVolume;
    for (int32_t i = 0; i < position; i++) {
        if (key < (uint32_t)sounds[order[i]].calculatedVolume) {
            for (int32_t j = position; j > i; j--) {
                order[j] = order[j - 1];
            }
            order[i] = slot;
            return;
        }
    }
}

// Makes all samples of an entity forget their handles, in both queues and the active list.
// The original's test for the count leaves out a queue that is completely full.
// @fn 0x007D3B10 void(ecx,s0)
extern "C" void cAudioManager_ClearHandlesOfEntity_007D3B10(cAudioManager* self, int32_t entityIndex)
{
    if (entityIndex < 0) {
        return;
    }
    for (uint32_t queue = 0; queue < kNumQueues; queue++) {
        uint8_t count = self->requestedCount[queue];
        if (count >= kQueueSize) {
            continue;
        }
        const uint8_t* order = RequestedOrder(self, queue);
        for (uint32_t i = 0; i < count; i++) {
            tSound* sound = RequestedSamples(self, queue) + order[i];
            if (sound->entityIndex == entityIndex) {
                sound->handle = nullptr;
            }
        }
    }
    for (int32_t i = 0; i < kNumChannels; i++) {
        tSound* sound = ActiveSamples(self) + i;
        if (sound->entityIndex == entityIndex) {
            sound->handle = nullptr;
        }
    }
}

static bool IsSample(const tSound* sound, uint32_t counter, int32_t sample, uint32_t bank)
{
    return sound->counter == counter && sound->bankIndex == bank && sound->sampleIndex == sample;
}

static void MarkSampleFinished(tSound* sound)
{
    sound->isProcessed = 0;
    sound->sampleIndex = kSampleNone;
    sound->entityIndex = kEntityNone;
    sound->isFinished = 1;
    sound->reflectionDelay = 0;
}

// Stops every channel that plays the sample and drops it from both queues. With `muteOnly` the
// channel is only turned down to 0.
// @fn 0x007D3C20 void(ecx,s0,s1,s2,s3:b)
extern "C" void cAudioManager_StopSample_007D3C20(cAudioManager* self, uint32_t counter, int32_t sample, uint32_t bank,
                                                  bool muteOnly)
{
    for (int32_t channel = 0; channel < self->numActiveSamples; channel++) {
        tSound* active = ActiveSamples(self) + channel;
        if (!IsSample(active, counter, sample, bank)) {
            continue;
        }
        if (muteOnly) {
            cSampleManager_SetChannelVolumeRaw_004C8BF0(&g_SampleManager_006FC2E0, channel, 0);
        } else {
            cSampleManager_StopChannel_007D5ED0(&g_SampleManager_006FC2E0, channel);
        }
        MarkSampleFinished(active);

        for (int32_t i = 0; i < self->numActiveSamples; i++) {
            for (uint32_t queue = 0; queue < kNumQueues; queue++) {
                tSound* requested = RequestedSamples(self, queue) + i;
                if (IsSample(requested, counter, sample, bank)) {
                    MarkSampleFinished(requested);
                }
            }
        }
    }
}

static int32_t CreateFixedEntity(cAudioManager* self, int32_t type)
{
    return cAudioManager_CreateEntity_004BF330(self, type, (void*)1);
}

static void EnableFixedEntity(cAudioManager* self, int32_t index)
{
    if (index >= 0) {
        cAudioManager_SetEntityStatus_004BDC10(self, (uint32_t)index, 1);
    }
}

// Creates the entities that are always there and sets the default footstep multipliers. The
// original jumps here (004B68F0) from the end of Initialise.
static void InitialiseFixedEntities(cAudioManager* self)
{
    self->frontEndEntity = CreateFixedEntity(self, 0);
    EnableFixedEntity(self, self->frontEndEntity);
    self->collisionEntity = CreateFixedEntity(self, 2);
    EnableFixedEntity(self, self->collisionEntity);
    self->scriptSoundEntity = CreateFixedEntity(self, 3);
    EnableFixedEntity(self, self->scriptSoundEntity);
    self->animSoundEntity = CreateFixedEntity(self, 4);
    EnableFixedEntity(self, self->animSoundEntity);
    self->envSoundEntity = CreateFixedEntity(self, 5);
    EnableFixedEntity(self, self->envSoundEntity);
    self->miscEntity = CreateFixedEntity(self, 6);
    EnableFixedEntity(self, self->miscEntity);

    self->sneakMultipliers[0] = 0.5f;
    self->sneakMultipliers[1] = 0.5f;
    self->walkMultipliers[0] = 1.0f;
    self->walkMultipliers[1] = 1.0f;
    self->runMultipliers[0] = 2.4f;
    self->runMultipliers[1] = 1.0f;
    self->skidMultipliers[0] = 1.0f;
    self->skidMultipliers[1] = 1.0f;
    self->landMultipliers[0] = 2.7f;
    self->landMultipliers[1] = 1.5f;
}

// Starts the sample and music managers and creates the fixed audio entities.
// @fn 0x004BF1D0 void(ecx)
extern "C" void cAudioManager_Initialise_004BF1D0(cAudioManager* self)
{
    if (self->isInitialised != 0) {
        return;
    }

    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (matrix != nullptr) {
        for (int32_t row = 0; row < 4; row++) {
            for (int32_t column = 0; column < 4; column++) {
                matrix->m[row][column] = 0.0f;
            }
        }
        matrix->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(matrix);
    self->memoryBlock = matrix;
    Matrix_SetIdentity_0057E390(matrix);
    NullStub_004E1150();

    self->isInitialised = cSampleManager_Initialise_004CA2B0(&g_SampleManager_006FC2E0);
    if (self->isInitialised != 0) {
        self->numActiveSamples = kNumChannels;
        cMusicManager_Initialise_004C6D30(&g_MusicManager_006FC1B8);
        InitialiseFixedEntities(self);
    }
}

// Requests up to five echoes of the queued sample, at the reflection points around the listener,
// each delayed by its distance and heard over half the radius.
// @fn 0x004BF4A0 void(ecx)
extern "C" void cAudioManager_AddReflectionsToRequestedQueue_004BF4A0(cAudioManager* self)
{
    tSound* queued = QueuedSample(self);
    uint16_t counter = queued->counter;
    if (g_Camera_00789488 == nullptr) {
        return;
    }

    float distance = queued->distance;
    uint8_t emittingVolume = queued->volume >> 4;
    queued->angle = 0;
    float position[4] = {queued->position[0], queued->position[1], queued->position[2], queued->position[3]};
    queued->radius = (float)(queued->radius * 0.5);

    for (int32_t i = 0; i < kNumReflections; i++) {
        float reflectionDistance = self->reflectionDistances[i];
        if (!(reflectionDistance > 0.0f) || !(reflectionDistance < 50.0f) || queued->radius <= reflectionDistance) {
            continue;
        }
        // Sound travels 343 m/s, so this is the delay in hundredths of a second.
        uint8_t delay = (uint8_t)(int32_t)(reflectionDistance / (double)3.43f);
        queued->reflectionDelay = delay;
        if (delay <= 3) {
            continue;
        }
        queued->distance = reflectionDistance;
        queued->emittingVolume = emittingVolume;
        queued->volume = cAudioManager_ComputeVolume_004BDE50(emittingVolume, queued->radius, queued->distance);
        if (queued->volume <= (emittingVolume >> 4)) {
            continue;
        }

        queued->counter = (uint16_t)((i + 1) * kFirstReflectionCounter + counter);
        if (queued->loopCount != 0) {
            float displacement = (float)fabs(cAudioManager_RandomSemitoneDisplacement_004BDED0(self, 0.03125f));
            queued->pitch = queued->pitch + displacement;
        }
        queued->releasingVolumeModifier += 20;
        queued->handle = nullptr;
        for (int32_t axis = 0; axis < 4; axis++) {
            queued->position[axis] = self->reflectionPositions[i * 4 + axis];
        }
        queued->occlusionSteps = kOcclusionStepsNone;
        queued->occlusion = -1.0f;
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
    }

    for (int32_t axis = 0; axis < 4; axis++) {
        queued->position[axis] = position[axis];
    }
    queued->distance = distance;
}

// Tells whether a one-shot has ended on its channel; if so its handle is signalled and the active
// sample freed. Each channel is looked at every second frame only.
// @fn 0x007D3D90 al(ecx,s0,s1,s2)
extern "C" bool cAudioManager_IsActiveSampleFinished_007D3D90(cAudioManager* self, uint32_t channel, tSound** requested,
                                                              tSound** active)
{
    tSound* sound = *requested;
    if (sound->loopCount == 0) {
        return false;
    }

    bool isChannelsTurn = (self->frameCounter & 1) == (channel & 1);
    if (!isChannelsTurn ||
        cSampleManager_GetChannelUsedFlag_004A4AA0(&g_SampleManager_006FC2E0, (int32_t)channel) != 0) {
        sound = *requested;
        if (sound->releaseTimer == 0) {
            sound->releaseTimer = 1;
        }
        return false;
    }

    sound = *requested;
    if (sound->handle != nullptr) {
        if (IsEntityUsed(self, sound->entityIndex)) {
            HandleSignal_004BE4A0((uint32_t*)sound->handle, kHandleFinished);
        }
        (*requested)->handle = nullptr;
    }
    (*requested)->isFinished = 1;
    (*active)->isFinished = 1;
    (*active)->sampleIndex = kSampleNone;
    (*active)->entityIndex = kEntityNone;
    return true;
}

// Updates the channels whose samples were requested again, stops the others and starts the new ones.
// @fn 0x004C0370 void(ecx)
extern "C" void cAudioManager_ProcessActiveQueues_004C0370(cAudioManager* self)
{
    for (int32_t i = 0; i < self->numActiveSamples; i++) {
        RequestedSamples(self, self->activeQueue)[i].isProcessed = 0;
        ActiveSamples(self)[i].isProcessed = 0;
    }

    for (int32_t i = 0; i < self->requestedCount[self->activeQueue]; i++) {
        uint32_t queue = self->activeQueue;
        tSound* sound = RequestedSamples(self, queue) + RequestedOrder(self, queue)[i];
        tSound* requested = sound;
        if (sound->sampleIndex == kSampleNone) {
            continue;
        }
        for (int32_t channel = 0; channel < self->numActiveSamples; channel++) {
            tSound* activeSound = ActiveSamples(self) + channel;
            tSound* active = activeSound;
            if (!IsSameSample(sound, activeSound) ||
                cAudioManager_IsActiveSampleFinished_007D3D90(self, (uint32_t)channel, &requested, &active)) {
                continue;
            }
            sound->isProcessed = 1;
            activeSound->isProcessed = 1;
            ReleasingVolumeStep(sound) = kReleasingStepNone;
            if (sound->releasingSound == 0) {
                cAudioManager_UpdateActiveSample_004BFA50(self, channel, &requested, &active);
                break;
            }
            sound->isProcessed = 0;
            activeSound->isProcessed = 0;
        }
    }

    cAudioManager_StopUnprocessedActiveSamples_007D3E70(self);
    uint8_t started = cAudioManager_StartNewSamples_004BFFA0(self);
    uint8_t scanStart = (uint8_t)(self->channelScanStart + started);
    self->channelScanStart = (uint8_t)(scanStart % self->numActiveSamples);
}

// Resets every active sample; the handles of those in use are signalled first.
// @fn 0x004C0500 void(ecx)
extern "C" void cAudioManager_ClearActiveSamples_004C0500(cAudioManager* self)
{
    for (uint8_t i = 0; i < self->numActiveSamples; i++) {
        tSound* sound = ActiveSamples(self) + i;
        if (sound->isProcessed != 0 && sound->handle != nullptr && IsEntityUsed(self, sound->entityIndex)) {
            HandleSignal_004BE4A0((uint32_t*)sound->handle, kHandleFinished);
        }
        sound->pitch = 0.0f;
        sound->distance = 0.0f;
        sound->speedMultiplier = 0.0f;
        sound->radius = 200.0f;
        sound->position[0] = 0.0f;
        sound->position[1] = 0.0f;
        sound->position[2] = 0.0f;
        sound->entityIndex = kEntityNone;
        sound->counter = 0;
        sound->sampleIndex = kSampleNone;
        sound->bankIndex = kBankNone;
        sound->is2D = 0;
        sound->releasingVolumeModifier = 5;
        sound->volume = 0;
        sound->emittingVolume = 0;
        sound->isProcessed = 0;
        sound->isFinished = 0;
        sound->loopCount = 1;
        sound->loopStart = 0;
        sound->loopEnd = -1;
        sound->angle = 0;
        AT(uint8_t, sound, 0x64) = 63;  // the centre of a 0..127 pan (?)
        sound->releasingSound = 0;
        sound->calculatedVolume = 0;
        sound->releaseTimer = 0;
        ReleasingVolumeStep(sound) = kReleasingStepNone;
        sound->reverb = 0;
        sound->handle = nullptr;
        sound->reflectionDelay = 0;
        sound->requireReflection = 0;
    }
}

// Copies the queued sample into the current queue. When that is full the sample replaces the last
// one of the order, or is dropped (its handle signalled) if it is no louder than that one.
// @fn 0x007D3F10 void(ecx)
extern "C" void cAudioManager_AddSampleToRequestedQueue_007D3F10(cAudioManager* self)
{
    tSound* queued = QueuedSample(self);
    if ((uint32_t)queued->sampleIndex >= kLastSample || queued->bankIndex == 0 || queued->bankIndex == kBankNone) {
        return;
    }
    if (queued->sampleIndex == self->reservedSample && queued->bankIndex == self->reservedBank) {
        self->reservedSample = kSampleNone;
        self->reservedBank = kBankNone;
        return;
    }
    if (queued->loopCount == 0 && queued->handle != nullptr) {
        queued->handle = nullptr;
    }

    // The sort key: the lower, the louder.
    uint32_t key = (uint32_t)((127 - queued->volume) * queued->releasingVolumeModifier);
    uint32_t queue = self->activeQueue;
    uint8_t position;
    uint8_t slot;
    if (self->requestedCount[queue] < self->numActiveSamples) {
        position = self->requestedCount[queue];
        slot = position;
        self->requestedCount[queue]++;
    } else {
        position = (uint8_t)(self->numActiveSamples - 1);
        slot = RequestedOrder(self, queue)[(int32_t)self->numActiveSamples - 1];
        tSound* last = RequestedSamples(self, queue) + slot;
        if ((uint32_t)last->calculatedVolume <= key) {
            if (queued->handle != nullptr) {
                HandleSignal_004BE4A0((uint32_t*)queued->handle, kHandleFinished);
            }
            return;
        }
        if (last->handle != nullptr) {
            if (IsEntityUsed(self, last->entityIndex)) {
                HandleSignal_004BE4A0((uint32_t*)last->handle, kHandleFinished);
            }
            RequestedSamples(self, self->activeQueue)[slot].handle = nullptr;
        }
    }

    queued->calculatedVolume = (int32_t)key;
    queued->isFinished = 0;
    if (queued->is2D != 0) {
        queued->requireReflection = 0;
        queued->reflectionDelay = 0;
    }
    bool addReflections = false;
    if (AT(int32_t, self, 0x10) != 0 && queued->loopCount != 0) {
        addReflections = queued->requireReflection != 0;
    } else {
        queued->reflectionDelay = 0;
    }
    queued->requireReflection = 0;

    tSound_CopyFrom_004BE070(RequestedSamples(self, self->activeQueue) + slot, queued);
    cAudioManager_AddDetailsToRequestedOrderList_004BE160(self, position, slot);
    if (addReflections) {
        cAudioManager_AddReflectionsToRequestedQueue_004BF4A0(self);
    }
    queued->angle = 0;
    queued->fixedChannel = kFixedChannelNone;
    queued->handle = nullptr;
}

// Requests again the samples of the previous frame that nobody requested in this one: reflections
// that still wait for their delay, and sounds with a release timer, which fade out if they loop.
// @fn 0x004C1020 void(ecx)
extern "C" void cAudioManager_AddReleasingSounds_004C1020(cAudioManager* self)
{
    uint32_t previousQueue = self->activeQueue == 0 ? 1 : 0;
    for (uint8_t i = 0; i < self->requestedCount[previousQueue]; i++) {
        tSound* sound = RequestedSamples(self, previousQueue) + RequestedOrder(self, previousQueue)[i];
        if (sound->isFinished != 0) {
            continue;
        }

        bool isRequestedAgain = false;
        uint32_t queue = self->activeQueue;
        for (uint8_t j = 0; j < self->requestedCount[queue]; j++) {
            if (IsSameSample(sound, RequestedSamples(self, queue) + RequestedOrder(self, queue)[j])) {
                isRequestedAgain = true;
                break;
            }
        }
        if (isRequestedAgain) {
            continue;
        }

        bool isDelayedReflection = sound->counter >= kFirstReflectionCounter && sound->reflectionDelay != 0;
        if (!isDelayedReflection) {
            if (sound->releaseTimer == 0) {
                continue;
            }
            if (sound->loopCount == 0) {
                uint8_t& step = ReleasingVolumeStep(sound);
                if (step == kReleasingStepNone) {
                    step = (uint8_t)(sound->volume / (uint32_t)sound->releaseTimer);
                    if ((int8_t)step <= 0) {
                        step = 1;
                    }
                }
                if (sound->volume <= step) {
                    sound->releaseTimer = 0;
                    continue;
                }
                sound->volume = (uint8_t)(sound->volume - step);
            }
            sound->releaseTimer--;
            if (self->updateReverb != 0 && (uint32_t)sound->releasingVolumeModifier < kMaxReleasingModifier) {
                sound->releasingVolumeModifier++;
            }
            sound->releasingSound = 0;
        }
        *QueuedSample(self) = *sound;
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
    }
}

extern "C" void cAudioManager_ProcessEnvSounds_007D4720(cAudioManager* self);

// Swaps the request queues, lets everything that makes sound fill the new one and updates the
// channels from it. Channel 0 is left alone when the game pauses.
// @fn 0x007D4170 void(ecx)
extern "C" void cAudioManager_ServiceSoundEffects_007D4170(cAudioManager* self)
{
    uint32_t frame = self->frameCounter;
    self->frameCounter = frame + 1;
    self->updateReverb = frame % 5 == 0 ? 1 : 0;

    if (self->isPaused != 0) {
        if (self->wasPaused == 0) {
            for (int32_t channel = 1; channel < kNumChannels; channel++) {
                cSampleManager_PauseChannel_0042BBB0(&g_SampleManager_006FC2E0, channel);
            }
        }
    } else if (self->wasPaused != 0 && GetFrontendMode_004103A7() == 2 && g_LevelOutcome_006D3830 == 5 &&
               cMusicManager_GetMode_004C5D10(&g_MusicManager_006FC1B8) == 1) {
        for (int32_t channel = 1; channel < kNumChannels; channel++) {
            cSampleManager_ResumeChannel_00427F90(&g_SampleManager_006FC2E0, channel);
        }
    }

    self->activeQueue = self->activeQueue != 1 ? 1 : 0;
    cAudioManager_ClearRequestedQueue_004BE320(self);
    if (g_GameState_006D3834 == 1) {
        cAudioManager_ProcessEntities_007D3AB0(self);
        cAudioManager_ServiceCollisions_004B6690(self);
        cAudioManager_ProcessScriptSounds_007D4E20(self);
        cAudioManager_ProcessAnimSounds_004B3690(self);
        cAudioManager_ProcessEnvSounds_007D4720(self);
        cAudioManager_ProcessMiscSounds_004BCB00(self);
        cAudioManager_ProcessMissionAudio_004BC840(self);
    }
    cAudioManager_AddReleasingSounds_004C1020(self);
    cAudioManager_ProcessActiveQueues_004C0370(self);
    cAudioManager_UpdateReverb_007D3910(self);
    AgeSnd_Update_004CDAE0();
    memset(self->stopSpeechRequested, 0, sizeof(self->stopSpeechRequested));
}

// The original jumps here (004C68B0) from the end of Service.
static void ResumeExecutionAudio(cMusicManager* music)
{
    for (int32_t i = 0; i < 2; i++) {
        void* stream = music->executionStreams[i];
        CallThis<void>(VFUNC(stream, kStreamResume), stream);
    }
}

static bool IsGamePaused()
{
    // 0056A9C0 is shared by many classes: it returns the object's second word, isMuted here (?).
    bool isInterrupted = g_Unknown_0075B0F4 != 0 ||
                         aGEN_Array_IsAllocated_0056A9C0((aGEN_Array*)&g_DMAudio_00696ED8) != 0 ||
                         g_Unknown_0076E5B3 || MenuManager_t_GetInstance_00562DF0()->active;
    return isInterrupted && GetFrontendMode_004103A7() == 2;
}

// Runs once a frame: works out whether sound is paused, then updates music, effects and speech.
// @fn 0x004C12F0 void(ecx)
extern "C" void cAudioManager_Service_004C12F0(cAudioManager* self)
{
    cMusicManager* music = &g_MusicManager_006FC1B8;

    cAudioManager_GenerateIntegerRandomNumberTable_00426E70(self);
    if (self->isInitialised == 0) {
        return;
    }

    self->wasPaused = self->isPaused;
    self->isPaused = IsGamePaused() ? 1 : 0;
    if (g_DMAudio_00696ED8.pauseRequested) {
        cMusicManager_PauseLayeredMusic_004C68E0(music);
        self->isPaused = 1;
    }
    if (self->isPaused != 0 && GetMusicFadeVolume_004BDE00() == 0) {
        cMusicManager_PauseLayeredMusic_004C68E0(music);
    } else if (!g_DMAudio_00696ED8.pauseRequested) {
        cMusicManager_ResumeLayeredMusic_004C68F0(music);
    }

    cAudioManager_DuckAmbientStreams_004BDE10(self);
    cAudioManager_UpdateListener_004BE280(self);
    cAudioManager_ProcessEnvironmentProbes_004BCB20(self);
    cAudioManager_UpdateReflections_004BF6D0(self);
    cMusicManager_Service_004C8980(music);
    cAudioManager_ServiceSoundEffects_007D4170(self);

    if (self->isPaused != 0 && self->wasPaused == 0) {
        cSpeechManager_PauseAll_004CB3F0(cSpeechManager_GetInstance_004CB2A0());
        cMusicManager_PauseScriptedStreams_004C6840(music);
        cMusicManager_PauseExecutionAudio_004C6880(music);
        StopAllEvents_004CEFB0(true);
    }
    if (self->isPaused == 0 && self->wasPaused != 0) {
        cSpeechManager_ResumeAll_004CB420(cSpeechManager_GetInstance_004CB2A0());
        cMusicManager_ResumeScriptedStreams_004C6860(music);
        ResumeExecutionAudio(music);
    }
}

// Fills the queued sample from an environment sound. Returns 0 for a one-shot that cannot be heard;
// `isAudible` is cleared for a loop that cannot be heard.
// @fn 0x004C1680 eax(ecx,s0:b,s1:b,s2)
extern "C" int32_t cAudioManager_ComputeEnvSoundSample_004C1680(cAudioManager* self, uint8_t index, uint8_t counter,
                                                                int32_t* isAudible)
{
    (void)counter;  // the original does not read it either
    tSound* queued = QueuedSample(self);
    EnvSound_t* sound = EnvSounds(self) + index;

    *isAudible = 1;
    float distance = (float)sqrt(cAudioManager_GetDistanceSquared_004B89D0(self, sound->position));
    float radius = (float)sound->radius;
    uint8_t emittingVolume = sound->volume;
    int32_t loudness = cAudioManager_ComputeVolume_004BDE50(emittingVolume, radius, distance);
    float occlusion = GetListenerOcclusion_004D5470((const Vec3*)sound->position);
    queued->occlusionSteps = 10;
    queued->occlusion = occlusion;
    uint8_t volume = (uint8_t)(int32_t)((double)occlusion * loudness);
    if (volume == 0) {
        if ((sound->flags & kSoundOneShot) != 0) {
            return 0;
        }
        *isAudible = 0;
    }

    queued->counter = sound->counter;
    queued->bankIndex = (uint8_t)sound->bank;
    tSampleInfo info;
    bool isFound =
        cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, (uint8_t)sound->bank, sound->sampleName, &info, 1);
    queued->pitch = 0.0f;
    queued->sampleIndex = info.index;
    queued->distance = distance;
    queued->volume = volume;
    queued->emittingVolume = emittingVolume;
    queued->radius = radius;
    for (int32_t axis = 0; axis < 4; axis++) {
        queued->position[axis] = sound->position[axis];
    }
    queued->requireReflection = 0;
    return isFound ? 1 : 0;
}

// Requests a one-shot environment sound, once, in the second frame after it was set up.
// @fn 0x007D44F0 void(ecx,s0:b)
extern "C" void cAudioManager_ProcessEnvOneShot_007D44F0(cAudioManager* self, uint8_t index)
{
    tSound* queued = QueuedSample(self);
    EnvSound_t* sound = EnvSounds(self) + index;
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
    cAudioManager_SetupEnvSoundSample_004C1640(self);
    if (cAudioManager_ComputeEnvSoundSample_004C1680(self, index, counter, &isAudible) == 0) {
        HandleSignal_004BE4A0((uint32_t*)sound->handle, kHandleFinished);
        return;
    }
    cAudioManager_SetEnvSoundOneShot_004C1890(self, index);

    uint32_t sample = (uint32_t)queued->sampleIndex;
    if (sample > 0x355F && sample < 0x35B3) {
        queued->counter = 400;
    }
    if (sample == 0x35B2) {
        queued->reflectionDelay = 6;
    }
    cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
}

// Moves the pending sound into the queue, behind the others or, when the queue is full, over the
// quietest sound added this frame. Returns its id, 0 if there was no place for it.
// @fn 0x004C1A60 eax(ecx)
extern "C" int32_t EnvSoundQueue_t_CommitPending_004C1A60(EnvSoundQueue_t* self)
{
    EnvSound_t* entries = (EnvSound_t*)self->entries;
    EnvSound_t* pending = (EnvSound_t*)self->pending;
    if (self->numPlaying >= kMaxEnvSounds) {
        return 0;
    }

    bool isNewSlot = true;
    uint8_t slot = (uint8_t)(self->numNew + self->numPlaying);
    if (slot >= kMaxEnvSounds) {
        const uint8_t kSlotNone = 0xFF;
        float lowestVolume = 999999.875f;
        slot = kSlotNone;
        for (uint8_t i = self->numPlaying; i < kMaxEnvSounds; i++) {
            if (lowestVolume > entries[i].estimatedVolume) {
                lowestVolume = entries[i].estimatedVolume;
                slot = i;
            }
        }
        if (slot == kSlotNone || entries[slot].estimatedVolume > pending->estimatedVolume) {
            return 0;
        }
        isNewSlot = false;
    }

    EnvSound_t_AssignId_004C1490(pending);
    if (!isNewSlot) {
        EnvSound_t_FreeHandle_004C1500(&entries[slot]);
    }
    EnvSound_t_CopyFrom_004C15D0(&entries[slot], pending);
    EnvSound_t_AllocHandle_007D43D0(&entries[slot]);
    if (isNewSlot) {
        self->numNew++;
    }
    return pending->id;
}

// Queues an environment sound; -1 for volume or radius takes the sample's own. Returns the sound's
// id, 0 if it was not queued.
// @fn 0x004C1BE0 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t cAudioManager_SetupEnvSound_004C1BE0(cAudioManager* self, const float* position, int32_t bank,
                                                        const char* sample, int32_t volume, int32_t radius)
{
    EnvSoundQueue_t* queue = (EnvSoundQueue_t*)self->envSounds;
    EnvSound_t* pending = (EnvSound_t*)queue->pending;

    tSampleInfo info;
    cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, bank, sample, &info, 1);
    if (volume == -1) {
        volume = info.volume;
    }
    if (radius == -1) {
        radius = info.radius;
    }
    uint8_t clampedVolume = ClampTo1_127_00402700(volume);
    int8_t clampedRadius = (int8_t)ClampTo1_127_00402700(radius);

    float soundPosition[4] = {position[0], position[1], position[2], position[3]};
    float distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(self, soundPosition);
    // The flag is still that of the sound before this one; the new one is only set below.
    if (distanceSquared > (float)(clampedRadius * clampedRadius) && (pending->flags & kSoundOneShot) != 0) {
        return 0;
    }

    pending->sampleName = (char*)sample;
    pending->bank = bank;
    for (int32_t axis = 0; axis < 4; axis++) {
        pending->position[axis] = soundPosition[axis];
    }
    pending->volume = clampedVolume;
    pending->radius = clampedRadius;
    pending->estimatedVolume =
        LinearFalloffVolume_0041CEE1(clampedVolume, (uint8_t)clampedRadius, (float)sqrt(distanceSquared));
    if (info.isLooping) {
        pending->flags &= (uint8_t)~kSoundOneShot;
    } else {
        pending->flags |= kSoundOneShot;
    }
    return EnvSoundQueue_t_CommitPending_004C1A60(queue);
}

// Drops the environment sounds that have finished, takes in the new ones, closes the gaps and
// requests the samples of all that remain.
// @fn 0x007D4720 void(ecx)
extern "C" void cAudioManager_ProcessEnvSounds_007D4720(cAudioManager* self)
{
    if (self->isInitialised == 0 || self->envSoundEntity < 0 || self->isPaused != 0) {
        return;
    }
    EnvSoundQueue_t* queue = (EnvSoundQueue_t*)self->envSounds;
    EnvSound_t* sounds = EnvSounds(self);
    uint8_t numPlaying = queue->numPlaying;
    uint8_t numSounds = (uint8_t)(queue->numNew + numPlaying);
    if (numSounds == 0) {
        return;
    }

    uint8_t i = 0;
    uint8_t numKept = 0;
    for (; i < numPlaying; i++) {
        EnvSound_t* sound = &sounds[i];
        if (HandleIsFinished_004BE4D0(*(uint32_t*)sound->handle) == 0) {
            if (i != numKept) {
                EnvSound_t_CopyFrom_004C15D0(&sounds[numKept], sound);
            }
            numKept++;
        } else {
            EnvSound_t_FreeHandle_004C1500(sound);
            queue->numPlaying--;
        }
    }

    if (queue->numNew != 0) {
        cAudioManager_SetupEnvSoundSample_004C1640(self);
        for (; i < numSounds; i++) {
            EnvSound_t* sound = &sounds[i];
            if (cAudioManager_ProcessNewEnvSound_007D4630(self, i) != 0) {
                if (i != numKept) {
                    EnvSound_t_CopyFrom_004C15D0(&sounds[numKept], sound);
                }
                queue->numPlaying++;
                numKept++;
            } else {
                EnvSound_t_FreeHandle_004C1500(sound);
            }
            queue->numNew--;
        }
    }

    for (int32_t unused = queue->numPlaying; unused < numSounds; unused++) {
        EnvSound_t_Reset_004C1A30(&sounds[unused]);
    }

    for (i = 0; i < queue->numPlaying; i++) {
        if ((sounds[i].flags & kSoundOneShot) == 0) {
            cAudioManager_ProcessEnvLoop_004C18E0(self, i);
        }
    }
    for (i = 0; i < queue->numPlaying; i++) {
        if ((sounds[i].flags & kSoundReady) != 0) {
            cAudioManager_ProcessEnvOneShot_007D44F0(self, i);
        }
    }
}

static void FreeSampleName(ScriptSound_t* sound)
{
    if (sound->sampleNameCapacity > 0) {
        String_t_Dtor_005FDB40((String_t*)&sound->sampleName);
    }
}

// Stops the script sounds that play and frees the names of all, and the handles of those that had
// not started. The number of playing sounds is left as it is.
// @fn 0x007D49F0 void(ecx)
extern "C" void ScriptSoundQueue_t_StopAll_007D49F0(ScriptSoundQueue_t* self)
{
    ScriptSound_t* sounds = (ScriptSound_t*)self->entries;
    FreeSampleName((ScriptSound_t*)self->pending);

    uint8_t numSounds = (uint8_t)(self->numNew + self->numPlaying);
    if (numSounds == 0) {
        return;
    }

    uint8_t i = 0;
    for (; i < self->numPlaying; i++) {
        ScriptSound_t* sound = &sounds[i];
        tSampleInfo info;
        cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, sound->bank, sound->sampleName, &info, 1);
        FreeSampleName(sound);

        const uint8_t kOneShotDone = kSoundOneShot | kSoundReady | kSoundQueued;
        if ((sound->flags & kOneShotDone) != kOneShotDone) {
            HandleSignal_004BE4A0((uint32_t*)sound->handle, kHandleFinished);
            cAudioManager_StopSample_007D3C20(&g_AudioManager_006EE908, sound->counter, info.index, (uint32_t)sound->bank,
                                              true);
            AgeSnd_Update_004CDAE0();
        }
    }
    for (; i < numSounds; i++) {
        FreeSampleName(&sounds[i]);
        ScriptSound_t_FreeHandle_004C2160(&sounds[i]);
        self->numNew--;
    }
}
