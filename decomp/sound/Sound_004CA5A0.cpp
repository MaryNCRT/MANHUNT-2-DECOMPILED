// Sound odds and ends: sample manager shutdown and reverb, scripted streams, the speech
// manager's streams and characters, volume faders, and the AgeSnd driver's command buffer.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/LipsyncEntry_t.h"
#include "mh2/classes/ScriptedStream_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/VolumeFader_t.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/neo_BufferedSoundWii.h"
#include "mh2/classes/tSpeechCharacter.h"
#include "mh2/classes/tSpeechEffectPool.h"

// First word of every AgeSnd command; sizeWords counts this word too.
struct AgeSndCommandHeader {
    uint8_t category;  // 1 system, 2 and 3 sound effects
    uint8_t sizeWords;
    uint16_t command;
};
MH2_SIZE(AgeSndCommandHeader, 0x4);

// What the driver reports back after processing a command buffer.
struct AgeSndStatus {
    int16_t processed;    // 1 once the buffer was handled, -1 before
    int16_t systemEvent;  // last system command that finished
    uint8_t unk_4[0x5CC];
};
MH2_SIZE(AgeSndStatus, 0x5D0);

// One sound of a tSpeechEffectPool.
struct PooledSpeechEffect {
    neo_BufferedSoundWii* sound;
    bool isLoaded;
};
MH2_SIZE(PooledSpeechEffect, 0x8);

// Byte offsets in the vtable shared by CriAdxStream and BufferedSoundWii.
enum {
    kStreamDelete = 0x00,
    kStreamStop = 0x08,
    kStreamPause = 0x0C,
    kStreamResume = 0x10,
    kStreamIsReady = 0x18,
    kStreamHasSound = 0x20,
    kStreamIsPaused = 0x24,
    kStreamIsFinished = 0x28,
};

enum {
    kNumSpeechStreams = 4,
    kNumPedSpeechStreams = 3,  // the fourth is the director's
    kNumSpeechCharacters = 24,
    kNumEffectPools = 3,
    kNumSpeechContexts = 59,

    kPositionFromEntity = 1,  // ScriptedStream_t::positionMode

    kAgeSndSystem = 1,  // command category
    kAgeSndStop = 0x1001,
    kAgeSndMasterVolume = 0x100A,
    kAgeSndStopped = 0x100F,
    kAgeSndCommand1013 = 0x1013,
    kAgeSndBufferWords = 0x400,
    kDebugTextSize = 0x400,
};

extern "C" {
// @abi 0x007D6820 void(ecx,s0)
void cSampleManager_UnloadBank_007D6820(cSampleManager* self, int32_t bank);
word_t AgeSnd_FreeVoices_004CDBE0();
void cSampleManager_ApplyReverbPreset_004CA4E0();
void cSampleManager_ApplyReverbLevel_004C95F0();
void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, word_t priority);
// @abi 0x004C40C0 void(ecx,s0,s1,s2,s3:b)
void CriAdxStream_SetPosition_004C40C0(void* self, float x, float y, float z, uint8_t is3D);
// @abi 0x007D6980 void(ecx,s0,s1)
void ScriptedStream_t_Prepare_007D6980(ScriptedStream_t* self, const char* name, int32_t a2);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x004E1150 void()
void NullStub_004E1150();
void* Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
// @abi 0x004CF490 void(ecx)
void BufferedSoundWii_Release_004CF490(neo_BufferedSoundWii* self);
int32_t Random_00401000();
// @abi 0x007D7090 eax(ecx)
cSpeechManager* cSpeechManager_Constructor_007D7090(void* memory);
// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();
// @abi 0x0042B1F0 void(s0)
void AgeSnd_AllocVoices_0042B1F0(int32_t numVoices);
// @abi 0x004CF260 void(s0,s1,s2,s3)
void ProcessCommandBuffer_004CF260(uint32_t* commands, int32_t numWords, AgeSndStatus* status, int32_t synchronous);
int _vsnprintf(char* out, size_t size, const char* format, __builtin_va_list args);
void exit(int code);

void AgeSnd_FlushCommands_007D8140(int32_t synchronous);
void AgeSnd_PushCommand3_0042D09A(uint8_t category, uint16_t command, const void* data);

extern int32_t g_ReverbLevel_00696F44;
extern bool g_ReverbPresetChanged_00696F54;
extern CTextOverlay g_SubtitleOverlay_006C07B8;
extern cSpeechManager* g_SpeechManager_006FCC90;
extern char g_AgeSndDebugText_006FCC98[kDebugTextSize];
extern AgeSndStatus g_AgeSndStatusBuffers_006FD098[2];
extern AgeSndStatus* g_AgeSndStatus_006FDC38;       // after a normal flush: the report of the flush before it
extern int32_t g_AgeSndState_006FDC40;
extern int32_t g_AgeSndCommandWords_006FDC44;       // words queued so far
extern uint32_t* g_AgeSndCommands_006FDC48;         // the buffer being filled
extern int32_t g_AgeSndBufferIndex_006FDC50;        // 0 or 1
extern uint32_t g_AgeSndCommandBuffers_006FDC58[2][kAgeSndBufferWords];
extern bool g_AgeSndRunning_006FFC58;
}

// Class headers keep these arrays as raw bytes.
static inline tSpeechCharacter* Characters(cSpeechManager* self)
{
    return (tSpeechCharacter*)self->characters;
}

static inline tSpeechEffectPool* EffectPools(cSpeechManager* self)
{
    return (tSpeechEffectPool*)self->effectPools;
}

static inline String_t* NameOf(tSpeechCharacter* character)
{
    return (String_t*)&character->name;
}

// Prepare sets +D; Play clears it and sets +C. The class header has the two names the other way round.
static inline bool& IsPlaying(ScriptedStream_t* self)
{
    return AT(bool, self, 0xC);
}

static inline bool& IsPrepared(ScriptedStream_t* self)
{
    return AT(bool, self, 0xD);
}

// Appends one word to the command buffer.
static inline void QueueWord(uint32_t word)
{
    g_AgeSndCommands_006FDC48[g_AgeSndCommandWords_006FDC44] = word;
    g_AgeSndCommandWords_006FDC44 += 1;
}

// Appends the first word of a command that carries dataWords words of data.
static inline void QueueHeader(uint8_t category, uint16_t command, uint8_t dataWords)
{
    AgeSndCommandHeader* header = (AgeSndCommandHeader*)&g_AgeSndCommands_006FDC48[g_AgeSndCommandWords_006FDC44];
    g_AgeSndCommandWords_006FDC44 += 1;
    header->category = category;
    header->command = command;
    header->sizeWords = (uint8_t)(dataWords + 1);
}

// ---- cSampleManager ----

// Unloads the two resident banks, stops the sound driver and waits until it says so.
// @fn 0x004CA5A0 void(ecx)
extern "C" void cSampleManager_Terminate_004CA5A0(cSampleManager* self)
{
    cSampleManager_UnloadBank_007D6820(self, 4);
    cSampleManager_UnloadBank_007D6820(self, 3);

    // The original only has the first word; the other two it sends are whatever is on the stack.
    int32_t data[3];
    data[0] = 0;
    AgeSnd_PushCommand3_0042D09A(kAgeSndSystem, kAgeSndStop, data);
    do {
        AgeSnd_FlushCommands_007D8140(1);
    } while (g_AgeSndStatus_006FDC38->systemEvent != kAgeSndStopped);
    AgeSnd_FreeVoices_004CDBE0();
    g_AgeSndRunning_006FFC58 = false;
}

// Changes the reverb level; true (1) if it was a different one.
// @fn 0x004CFB50 eax(s0:b)
extern "C" int32_t cSampleManager_SetReverbLevel_004CFB50(uint8_t level)
{
    if (level == g_ReverbLevel_00696F44) {
        return 0;
    }
    g_ReverbLevel_00696F44 = level;
    if (g_ReverbPresetChanged_00696F54) {
        cSampleManager_ApplyReverbPreset_004CA4E0();
        g_ReverbPresetChanged_00696F54 = false;
    } else {
        cSampleManager_ApplyReverbLevel_004C95F0();
    }
    return 1;
}

// ---- ScriptedStream_t ----

// Whether the prepared stream can start playing; the stream's own answer, passed on as it is.
// @fn 0x004CA880 al(ecx)
extern "C" uint8_t ScriptedStream_t_IsReady_004CA880(ScriptedStream_t* self)
{
    return CallThis<uint8_t>(VFUNC(self->stream, kStreamIsReady), self->stream);
}

// Stops the stream, forgets its position and lets the subtitle go.
// @fn 0x004CAA70 void(ecx)
extern "C" void ScriptedStream_t_Stop_004CAA70(ScriptedStream_t* self)
{
    self->positionMode = 0;
    self->entity = nullptr;
    self->volume = 0;
    self->radius = 0;
    self->position[3] = 0.0f;
    self->position[2] = 0.0f;
    self->position[1] = 0.0f;
    self->position[0] = 0.0f;
    if (self->stream != nullptr) {
        CallThis<void>(VFUNC(self->stream, kStreamStop), self->stream);
    }
    self->isPending = false;
    IsPlaying(self) = false;
    IsPrepared(self) = false;
    g_SubtitleOverlay_006C07B8.isActive = 0;
    CTextOverlay_SetPriority_0058A0E0(&g_SubtitleOverlay_006C07B8, 0);
}

// Prepares a stream and remembers where to play it; Service starts it once it is ready.
// Without an entity or a position it is never 3D.
// @fn 0x004CAAC0 void(ecx,s0,s1,s2,s3,s4,s5,s6:b)
extern "C" void ScriptedStream_t_PrepareAt_004CAAC0(ScriptedStream_t* self, const char* name, int32_t volume, void* entity,
                                                    const float* position, int32_t radius, int32_t a6, uint8_t is3D)
{
    ScriptedStream_t_Stop_004CAA70(self);
    if (entity == nullptr && position == nullptr) {
        is3D = 0;
    }
    CriAdxStream_SetPosition_004C40C0(self->stream, 0.0f, 0.0f, 0.0f, is3D);
    if (!IsPrepared(self)) {
        ScriptedStream_t_Prepare_007D6980(self, name, a6);
    }
    self->isPending = true;
    self->pendingVolume = volume;
    self->pendingRadius = radius;
    self->pendingEntity = entity;
    if (position != nullptr) {
        self->pendingPosition[0] = position[0];
        self->pendingPosition[1] = position[1];
        self->pendingPosition[2] = position[2];
        self->pendingPosition[3] = position[3];
        self->hasPendingPosition = true;
    }
}

// Whether the stream has played to its end, has lost its sound, or was never started.
// One that is prepared and waiting to play is not finished.
// @fn 0x004CAB60 al(ecx)
extern "C" bool ScriptedStream_t_IsFinished_004CAB60(ScriptedStream_t* self)
{
    if (IsPrepared(self)) {
        return false;
    }
    if (!IsPlaying(self)) {
        return true;
    }
    return CallThis<bool>(VFUNC(self->stream, kStreamIsFinished), self->stream)
        || !CallThis<bool>(VFUNC(self->stream, kStreamHasSound), self->stream);
}

// @fn 0x004CABB0 void(ecx)
extern "C" void ScriptedStream_t_Pause_004CABB0(ScriptedStream_t* self)
{
    CallThis<void>(VFUNC(self->stream, kStreamPause), self->stream);
}

// @fn 0x004CABC0 void(ecx)
extern "C" void ScriptedStream_t_Resume_004CABC0(ScriptedStream_t* self)
{
    if (CallThis<bool>(VFUNC(self->stream, kStreamIsPaused), self->stream)) {
        CallThis<void>(VFUNC(self->stream, kStreamResume), self->stream);
    }
}

// Stops the stream if it is following this entity.
// @fn 0x007D6EA0 void(ecx,s0)
extern "C" void ScriptedStream_t_StopIfEntity_007D6EA0(ScriptedStream_t* self, void* entity)
{
    if (entity != nullptr && self->positionMode == kPositionFromEntity && self->entity == entity) {
        ScriptedStream_t_Stop_004CAA70(self);
    }
}

// Stops the stream if it is playing and has subtitles.
// @fn 0x004CAF30 void(ecx)
extern "C" void ScriptedStream_t_StopIfTagged_004CAF30(ScriptedStream_t* self)
{
    if (IsPlaying(self) && self->numSubtitleTags > 0) {
        ScriptedStream_t_Stop_004CAA70(self);
    }
}

// The entity the stream follows, or null.
// @fn 0x004CAF50 eax(ecx)
extern "C" void* ScriptedStream_t_GetEntity_004CAF50(ScriptedStream_t* self)
{
    return self->positionMode == kPositionFromEntity ? self->entity : nullptr;
}

// @fn 0x004CAF60 void(ecx)
extern "C" void ScriptedStream_t_FreeName_004CAF60(ScriptedStream_t* self)
{
    if (self->nameCapacity > 0) {
        String_t_Dtor_005FDB40((String_t*)&self->name);
    }
}

// @fn 0x004CAF70 void(ecx)
extern "C" void ScriptedStream_t_Destructor_004CAF70(ScriptedStream_t* self)
{
    void* fader = self->fader;
    if (fader != nullptr) {
        NullStub_004E1150();  // the fader's empty destructor
        Mem_Free_00580EF0(fader);
    }
    String_t_Dtor_005FDB40((String_t*)&self->name);
}

// ---- cSpeechManager ----

// Deletes the pooled effects, the streams and all the names.
// @fn 0x004CB2B0 void(ecx)
extern "C" void cSpeechManager_Destructor_004CB2B0(cSpeechManager* self)
{
    for (int32_t p = 0; p < kNumEffectPools; p++) {
        tSpeechEffectPool* pool = &EffectPools(self)[p];
        for (int32_t i = 0; i < pool->count; i++) {
            neo_BufferedSoundWii* sound = ((PooledSpeechEffect*)pool->sounds)[i].sound;
            if (sound != nullptr) {
                CallThis<void>(VFUNC(sound, kStreamDelete), sound, 1);
            }
        }
        Mem_Free_00580EF0(pool->sounds);
    }
    for (int32_t i = 0; i < kNumSpeechStreams; i++) {
        self->channelInUse[i] = false;
        void* stream = self->streams[i];
        if (stream != nullptr) {
            CallThis<void>(VFUNC(stream, kStreamDelete), stream, 1);
        }
        self->streams[i] = nullptr;
    }
    String_t_Dtor_005FDB40((String_t*)&self->directorName);
    for (int32_t i = kNumSpeechCharacters - 1; i >= 0; i--) {
        String_t_Dtor_005FDB40(NameOf(&Characters(self)[i]));
    }
}

// Takes the first free stream for a ped; -1 if all are in use.
// @fn 0x007D6EF0 eax(ecx)
extern "C" int32_t cSpeechManager_ReserveChannel_007D6EF0(cSpeechManager* self)
{
    for (int32_t i = 0; i < kNumPedSpeechStreams; i++) {
        if (!self->channelInUse[i]) {
            self->channelInUse[i] = true;
            return i;
        }
    }
    return -1;
}

// Takes this stream; -1 if it is in use.
// @fn 0x004CB380 eax(ecx,s0)
extern "C" int32_t cSpeechManager_ReserveSpecificChannel_004CB380(cSpeechManager* self, int32_t channel)
{
    if (self->channelInUse[channel]) {
        return -1;
    }
    self->channelInUse[channel] = true;
    return channel;
}

// Stops and frees every stream.
// @fn 0x004CB3B0 void(ecx)
extern "C" void cSpeechManager_StopAll_004CB3B0(cSpeechManager* self)
{
    for (int32_t i = 0; i < kNumSpeechStreams; i++) {
        void* stream = self->streams[i];
        if (stream != nullptr) {
            CallThis<void>(VFUNC(stream, kStreamStop), stream);
            self->channelInUse[i] = false;
        }
    }
}

// @fn 0x004CB3F0 void(ecx)
extern "C" void cSpeechManager_PauseAll_004CB3F0(cSpeechManager* self)
{
    for (int32_t i = 0; i < kNumSpeechStreams; i++) {
        if (self->channelInUse[i]) {
            CallThis<void>(VFUNC(self->streams[i], kStreamPause), self->streams[i]);
        }
    }
}

// @fn 0x004CB420 void(ecx)
extern "C" void cSpeechManager_ResumeAll_004CB420(cSpeechManager* self)
{
    for (int32_t i = 0; i < kNumSpeechStreams; i++) {
        if (self->channelInUse[i] && CallThis<bool>(VFUNC(self->streams[i], kStreamIsPaused), self->streams[i])) {
            CallThis<void>(VFUNC(self->streams[i], kStreamResume), self->streams[i]);
        }
    }
}

// Unloads the pooled effects but keeps their sound objects.
// @fn 0x007D6F10 void(ecx)
extern "C" void cSpeechManager_ReleaseEffectPools_007D6F10(cSpeechManager* self)
{
    for (int32_t p = 0; p < kNumEffectPools; p++) {
        tSpeechEffectPool* pool = &EffectPools(self)[p];
        int32_t count = pool->count;
        for (int32_t i = 0; i < count; i++) {
            BufferedSoundWii_Release_004CF490(((PooledSpeechEffect*)pool->sounds)[i].sound);
            ((PooledSpeechEffect*)pool->sounds)[i].isLoaded = false;
        }
    }
}

// A random sound from the pool for this context, or null if there is no such pool.
// The second argument always receives 0.
// @fn 0x007D6F70 eax(ecx,s0,s1,s2:b)
extern "C" neo_BufferedSoundWii* cSpeechManager_GetRandomPooledEffect_007D6F70(cSpeechManager* self, int32_t context,
                                                                                int32_t* outZero, bool isPlayer)
{
    for (int32_t p = 0; p < kNumEffectPools; p++) {
        tSpeechEffectPool* pool = &EffectPools(self)[p];
        if (pool->context == context && pool->isPlayer == isPlayer) {
            uint32_t index = (uint32_t)Random_00401000() % (uint32_t)pool->count;
            *outZero = 0;
            return ((PooledSpeechEffect*)pool->sounds)[index].sound;
        }
    }
    return nullptr;
}

// Index of the speech character with this name, or -1.
// @fn 0x007D6FE0 eax(ecx,s0)
extern "C" int32_t cSpeechManager_FindCharacter_007D6FE0(cSpeechManager* self, const char* name)
{
    for (int32_t i = 0; i < self->numCharacters; i++) {
        if (String_t_Equals_005FDA80(NameOf(&Characters(self)[i]), name)) {
            return i;
        }
    }
    return -1;
}

// How many speech characters have a name that starts like this.
// @fn 0x00459690 eax(ecx,s0)
extern "C" int32_t cSpeechManager_CountCharactersWithPrefix_00459690(cSpeechManager* self, const char* prefix)
{
    size_t length = strlen(prefix);
    int32_t count = 0;
    for (int32_t i = 0; i < self->numCharacters; i++) {
        if (strncmp(Characters(self)[i].name, prefix, length) == 0) {
            count++;
        }
    }
    return count;
}

// First line of a context, counted within the character's lines. Asking for the context after
// the last one gives the last one's offset, so the last context always looks empty.
// @fn 0x00414B80 eax(ecx,s0,s1)
extern "C" int32_t cSpeechManager_GetContextOffset_00414B80(cSpeechManager* self, int32_t character, int32_t context)
{
    if (context == kNumSpeechContexts) {
        context = kNumSpeechContexts - 1;
    }
    return Characters(self)[character].contextOffsets[context];
}

// The stream a scripted line plays on, if this is the entity speaking it.
// @fn 0x004CB6F0 eax(ecx,s0)
extern "C" void* cSpeechManager_GetScriptedStreamOf_004CB6F0(cSpeechManager* self, void* entity)
{
    return entity == self->scriptedSpeaker ? self->scriptedSpeakerStream : nullptr;
}

// Whether the character has any line for this context.
// @fn 0x004B5470 al(ecx,s0,s1)
extern "C" bool cSpeechManager_HasLines_004B5470(cSpeechManager* self, int32_t character, int32_t context)
{
    if (character == -1) {
        return false;
    }
    int32_t end = cSpeechManager_GetContextOffset_00414B80(self, character, context + 1);
    int32_t start = cSpeechManager_GetContextOffset_00414B80(self, character, context);
    return end != start;
}

// Copy-constructs a vector element in place: a string and three plain words.
// @fn 0x007D78A0 void(s0,s1)
extern "C" void LipsyncEntry_t_CopyConstruct_007D78A0(LipsyncEntry_t* self, const LipsyncEntry_t* other)
{
    if (self == nullptr) {
        return;
    }
    String_t_String_t_005FDE20((String_t*)self, (const String_t*)other);
    int32_t* to = (int32_t*)((String_t*)self + 1);
    const int32_t* from = (const int32_t*)((const String_t*)other + 1);
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
}

// @fn 0x007D7900 void()
extern "C" void cSpeechManager_CreateInstance_007D7900()
{
    if (g_SpeechManager_006FCC90 != nullptr) {
        return;
    }
    void* memory = Mem_Alloc_00580ED0(sizeof(cSpeechManager));
    g_SpeechManager_006FCC90 = memory != nullptr ? cSpeechManager_Constructor_007D7090(memory) : nullptr;
}

// @fn 0x007D7950 void()
extern "C" void cSpeechManager_DestroyInstance_007D7950()
{
    cSpeechManager* manager = g_SpeechManager_006FCC90;
    if (manager != nullptr) {
        cSpeechManager_Destructor_004CB2B0(manager);
        Mem_Free_00580EF0(manager);
    }
    g_SpeechManager_006FCC90 = nullptr;
}

// ---- VolumeFader_t ----

// Starts a fade between two volumes.
// @fn 0x004CD390 void(ecx,s0,s1,s2,s3)
extern "C" void VolumeFader_t_FadeTo_004CD390(VolumeFader_t* self, float from, float to, float duration, float power)
{
    self->value = from;
    self->from = from;
    self->to = to;
    self->delta = (float)((double)to - from);
    self->duration = duration;
    self->power = power;
    self->progress = 0.0f;
    self->startTime = Clock_t_GetElapsedMs_004B1840();
    self->isActive = true;
}

// Switches the fader on, from the start of its fade, or off.
// @fn 0x004CD4A0 void(ecx,s0:b)
extern "C" void VolumeFader_t_SetActive_004CD4A0(VolumeFader_t* self, bool active)
{
    if (active) {
        self->progress = 0.0f;
        self->startTime = Clock_t_GetElapsedMs_004B1840();
    }
    self->isActive = active;
}

// Repeats the fade if it does not go down; a fade-out is switched off instead.
// @fn 0x004CD4C0 void(ecx)
extern "C" void VolumeFader_t_Restart_004CD4C0(VolumeFader_t* self)
{
    if (self->to >= self->from) {
        self->progress = 0.0f;
        self->startTime = Clock_t_GetElapsedMs_004B1840();
        self->isActive = true;
    } else {
        self->isActive = false;
    }
}

// ---- AgeSnd ----

// Formats a debug message; the release game shows it nowhere.
// @fn 0x0044B920 void(s0)
extern "C" void AgeSnd_DebugPrintf_0044B920(const char* format, ...)
{
    __builtin_va_list args;
    __builtin_va_start(args, format);
    _vsnprintf(g_AgeSndDebugText_006FCC98, kDebugTextSize, format, args);
    __builtin_va_end(args);
}

// Formats an error message and ends the game.
// @fn 0x004CD540 void(s0)
extern "C" void AgeSnd_FatalError_004CD540(const char* format, ...)
{
    __builtin_va_list args;
    __builtin_va_start(args, format);
    _vsnprintf(g_AgeSndDebugText_006FCC98, kDebugTextSize, format, args);
    __builtin_va_end(args);
    exit(1);
}

// Empties the command buffer, marks both status buffers as not processed and makes the voices.
// The caller passes a second word that is not used.
// @fn 0x007D80E0 void(s0,s1)
extern "C" void AgeSnd_InitBuffers_007D80E0(int32_t numVoices, int32_t /*unused*/)
{
    g_AgeSndBufferIndex_006FDC50 = 0;
    g_AgeSndCommandWords_006FDC44 = 0;
    g_AgeSndState_006FDC40 = 0;
    g_AgeSndCommands_006FDC48 = g_AgeSndCommandBuffers_006FDC58[0];
    for (int32_t i = 0; i < 2; i++) {
        g_AgeSndStatusBuffers_006FD098[i].processed = -1;
        g_AgeSndStatusBuffers_006FD098[i].systemEvent = kAgeSndStopped;
    }
    AgeSnd_AllocVoices_0042B1F0(numVoices);
}

// Ends the command buffer and has the driver process it. A normal flush then moves on to the
// other pair of buffers; a synchronous one keeps using the same pair.
// @fn 0x007D8140 void(s0)
extern "C" void AgeSnd_FlushCommands_007D8140(int32_t synchronous)
{
    QueueWord(0);
    ProcessCommandBuffer_004CF260(g_AgeSndCommands_006FDC48, g_AgeSndCommandWords_006FDC44,
                                  &g_AgeSndStatusBuffers_006FD098[g_AgeSndBufferIndex_006FDC50], synchronous);
    if ((uint8_t)synchronous == 0) {
        g_AgeSndBufferIndex_006FDC50 ^= 1;
    }
    g_AgeSndStatus_006FDC38 = &g_AgeSndStatusBuffers_006FD098[g_AgeSndBufferIndex_006FDC50];
    g_AgeSndCommands_006FDC48 = g_AgeSndCommandBuffers_006FDC58[g_AgeSndBufferIndex_006FDC50];
    g_AgeSndCommandWords_006FDC44 = 0;
}

// Queues a command with three words of data.
// @fn 0x0042D09A void(s0:b,s1:w,s2)
extern "C" void AgeSnd_PushCommand3_0042D09A(uint8_t category, uint16_t command, const void* data)
{
    const uint32_t* words = (const uint32_t*)data;
    QueueHeader(category, command, 3);
    QueueWord(words[0]);
    QueueWord(words[1]);
    QueueWord(words[2]);
}

// Queues a command with any number of data words.
// @fn 0x004CD770 void(s0:b,s1:w,s2,s3:b)
extern "C" void AgeSnd_PushCommandN_004CD770(uint8_t category, uint16_t command, const void* data, uint8_t numWords)
{
    const uint32_t* words = (const uint32_t*)data;
    QueueHeader(category, command, numWords);
    for (int32_t i = 0; i < numWords; i++) {
        QueueWord(words[i]);
    }
}

// Sets the driver's master volume: 1 is full, sent as 0, and 0 is sent as -5000.
// @fn 0x004CD7F0 void(s0)
extern "C" void AgeSnd_SetMasterVolume_004CD7F0(float volume)
{
    // The original only has the first word; the other two it sends are whatever is on the stack.
    int32_t data[3] = {(int32_t)(((double)volume - 1.0) * 5000.0), 0, 0};
    AgeSnd_PushCommand3_0042D09A(kAgeSndSystem, kAgeSndMasterVolume, data);
}

// Sends driver command 1013 with one value (0x1D at start-up; meaning unknown).
// @fn 0x00432150 void(s0)
extern "C" void AgeSnd_Command1013_00432150(int32_t value)
{
    // The original only has the first word; the other two it sends are whatever is on the stack.
    int32_t data[3] = {value, 0, 0};
    AgeSnd_PushCommand3_0042D09A(kAgeSndSystem, kAgeSndCommand1013, data);
}
