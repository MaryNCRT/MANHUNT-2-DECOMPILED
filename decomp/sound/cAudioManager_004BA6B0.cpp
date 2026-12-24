// The audio manager's sounds of the player and of dying hunters, weapon swings and door samples,
// mission audio, the reverb of nearby walls, and the event queue of each audio entity.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cGEN_Timer_t.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/neo_CriAdxStream.h"
#include "mh2/classes/tAudioEntity.h"
#include "mh2/classes/tSampleInfo.h"
#include "mh2/classes/tSound.h"

enum {
    kNumAudioEntities = 230,
    kNumEvents = 99,
    kMaxEventsPerEntity = 4,
    kSampleNone = 0x35E3,
    kNumRandomNumbers = 5,
    kNumProbes = 20,

    kBankPed = 5,
    kBankDoor = 6,
    kBankGasCan = 8,

    kAngleNone = 360,

    // Speech contexts of the player.
    kFirstSpeechEvent = 0x27,  // the event that means context 0
    kSpeechContext1F = 0x1F,
    kSpeechContext20 = 0x20,
    kSpeechContextExertion = 0x24,
    kSpeechContext26 = 0x26,
    kExertionSpeechCooldown = 300,

    // Byte offset in the stream's vtable.
    kStreamResume = 0x10,

    kMissionSampleReady = 1,
    kMaxMissionLoadAttempts = 30,
    kMissionPreloadDelay = 30,

    kEventFootstepFirst = 0x0F,
    kEventFootstepLast = 0x11,
    kEventFootstepExtra = 0x13,

    kDoorWood = 0,
    kDoorMetal = 1,
    kDoorHeavyMetal = 2,
    kDoorWire = 3,
    kDoorIronBar = 4,

    kWeapon6Shooter = 0x28,
    kWeaponGlock = 0x29,
    kWeaponUzi = 0x2C,
    kWeaponUzi2 = 0x2D,
    kWeaponShotgun = 0x2E,
    kWeaponShotgunTorch = 0x2F,
    kWeaponDesertEagle = 0x30,
    kWeaponColt = 0x31,
    kWeaponSniperRifle = 0x32,
    kWeaponTranqRifle = 0x33,
    kWeaponSawnOff = 0x34,
    kWeapon5A = 0x5A,
    kWeaponNailgun = 0x5B,
    kWeaponFlareGun = 0x7F,
    kWeapon82 = 0x82,
    kWeaponCrossbow = 0x83,
};

extern "C" {
// @abi 0x005989B0 eax(ecx)
int32_t CPlayer_GetStaminaBand_005989B0(CPlayer* self);
// @abi 0x007D5FB0 al(ecx,s0,s1,s2,s3)
bool cSampleManager_GetSampleInfo_007D5FB0(cSampleManager* self, int32_t bank, const char* name, tSampleInfo* info,
                                           int32_t unused);
// @abi 0x004B89D0 st0(ecx,s0)
float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position);
// @abi 0x004B6F80 void(ecx,s0,s1)
void cAudioManager_CalculateDistance_004B6F80(cAudioManager* self, int32_t* isDone, float distanceSquared);
// Returns the volume unchanged.
// @abi 0x004BDE50 al(s0:b,s1,s2)
uint8_t cAudioManager_ComputeVolume_004BDE50(uint8_t volume, float radius, float distance);
// @abi 0x007D3F10 void(ecx)
void cAudioManager_AddSampleToRequestedQueue_007D3F10(cAudioManager* self);
// @abi 0x007D3610 eax()
const char* cAudioManager_GetHeadSplatSample_007D3610();
// @abi 0x004D5470 st0(s0)
float GetListenerOcclusion_004D5470(const float* position);

// @abi 0x004B7D70 eax(ecx,s0)
void* cAudioManager_GetPedSpeechStream_004B7D70(cAudioManager* self, CPed* ped);
// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x007D6FE0 eax(ecx,s0)
int32_t cSpeechManager_FindCharacter_007D6FE0(cSpeechManager* self, const char* name);
// @abi 0x007D7750 eax(ecx,s0,s1)
int32_t cSpeechManager_PickRandomLine_007D7750(cSpeechManager* self, int32_t character, int32_t context);
// @abi 0x004CB530 eax(ecx,s0)
word_t cSpeechManager_GetCharacterBaseIndex_004CB530(cSpeechManager* self, word_t character);
// @abi 0x004B86C0 eax(s0)
int32_t GetSpeechContextVolume_004B86C0(int32_t context);
// @abi 0x004B86A0 st0(s0)
float GetSpeechContextRadius_004B86A0(int32_t context);
// @abi 0x004C6B40 eax(ecx)
word_t cMusicManager_GetSpeechVolume_004C6B40(cMusicManager* self);
// @abi 0x004C3F30 void(ecx,s0)
void CriAdxStream_SetVolume_004C3F30(neo_CriAdxStream* self, int32_t volume);
// @abi 0x004C40C0 void(ecx,s0,s1,s2,s3:b)
void CriAdxStream_SetPosition_004C40C0(neo_CriAdxStream* self, float x, float y, float z, bool is3D);
// @abi 0x004C4050 void(ecx,s0,s1)
void CriAdxStream_SetMinMaxDistance_004C4050(neo_CriAdxStream* self, float minDistance, float maxDistance);
// @abi 0x0041DCC6 void(ecx,s0,s1,s2)
void CriAdxStream_OpenSpeech_0041DCC6(neo_CriAdxStream* self, int32_t start, int32_t index, int32_t unused);

// @abi 0x004B87D0 eax(s0,s1,s2)
const char* cAudioManager_GetWeaponFireSample_004B87D0(int32_t weapon, word_t unused1, word_t unused2);
// @abi 0x004C6990 void(ecx)
void cMusicManager_SetSwingCooldown_004C6990(cMusicManager* self);
// @abi 0x004B8200 eax(s0)
int32_t GetDoorMaterialClass_004B8200(CEntity* door);

// @abi 0x004C94E0 al(ecx,s0)
int8_t cSampleManager_GetMissionSampleStatus_004C94E0(cSampleManager* self, uint32_t sample);
// @abi 0x004C95D0 al(eax,s0)
uint8_t cSampleManager_ReturnMinusOneByte_004C95D0(word_t eax, word_t sample);
// @abi 0x004BE4A0 void(s0,s1)
void HandleSignal_004BE4A0(uint32_t* handle, uint32_t value);
// @abi 0x004BE4D0 eax(s0)
word_t HandleIsFinished_004BE4D0(word_t handle);
// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(cGEN_Timer_t* self);
// @abi 0x00569AB0 eax(s0)
int32_t cGEN_Timer_t_HasPassed_00569AB0(uint32_t timeMs);
// @abi 0x00569B60 void(ecx)
void cGEN_Timer_t_Dtor_00569B60(cGEN_Timer_t* self);
// @abi 0x004B8410 void(ecx)
void cAudioManager_QueueMissionSample_004B8410(cAudioManager* self);

// @abi 0x004B8A10 eax(ecx)
int32_t cAudioManager_UpdateEnvironmentProbes_004B8A10(cAudioManager* self);
// @abi 0x004B6FB0 void(ecx)
void cAudioManager_ComputeOpenness_004B6FB0(cAudioManager* self);

// @abi 0x004BBA40 void(ecx,s0,s1,s2,s3)
void cAudioManager_PlayFootstep_004BBA40(cAudioManager* self, uint32_t event, float volume, int32_t* isDone,
                                         float* distanceSquared);
// @abi 0x0042B0D6 void(ecx,s0,s1,s2)
void cAudioManager_ProcessPedSpeech_0042B0D6(cAudioManager* self, CPed* ped, int32_t* isDone, float* distanceSquared);

// @abi 0x004BDE90 st0(s0)
float Log2_004BDE90(float x);

extern CPlayer* g_Player_00789490;
extern cMusicManager g_MusicManager_006FC1B8;
extern cSampleManager g_SampleManager_006FC2E0;

// Breathing samples of each stamina band: in, out.
extern const char* g_BreathSamples_006D0BF0[][2];
// The lower an event's number here, the earlier it stands in an entity's queue.
extern uint8_t g_EventPriorities_00696698[kNumEvents];

// Counters that tell sounds of one entity apart; each goes round in its own range.
extern uint8_t g_BreathCounter_00696108;
extern uint8_t g_GasCanCounter_00696109;
extern uint8_t g_HeadSplatCounter_0069610B;
extern uint8_t g_HeadPopCounter_0069610C;
extern uint8_t g_BrainSplatCounter_0069610D;
extern uint8_t g_WeaponSwingCounter_0069610E;
extern int32_t g_DoorOpenCounter_006EE8C0;  // shared with the other door sounds

extern int32_t g_SemitoneSign_006966FC;  // 0 makes the displacement negative
extern uint32_t g_SemitoneSeed_006F905C;
}

// Class headers keep these members as raw bytes.
static inline tAudioEntity* AudioEntities(cAudioManager* self)
{
    return (tAudioEntity*)self->audioEntities;
}

static inline tSound* SampleQueue(cAudioManager* self)
{
    return (tSound*)self->sampleQueue;
}

// Where an entity's root frame is.
static inline const float* PositionOf(CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame->local.m[3];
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

extern "C" float cAudioManager_RandomSemitoneDisplacement_004BDED0(cAudioManager* self, float range);

// ---- Sounds of the player and of hunters ----

// Works out how far the queued sample is from the listener unless that was done already.
// False if it is too far away to be heard.
static bool IsWithinRadius(cAudioManager* self, float radius, int32_t* isDone, float* distanceSquaredOut)
{
    if (*isDone == 0) {
        float distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(self, SampleQueue(self)->position);
        *distanceSquaredOut = distanceSquared;
        float radiusSquared = (float)((double)radius * radius);
        if (!(radiusSquared > distanceSquared)) {
            return false;
        }
        cAudioManager_CalculateDistance_004B6F80(self, isDone, distanceSquared);
    }
    return true;
}

// What every sound played once has in common.
static void SetUpOneShot(tSound* sound, uint8_t emittingVolume, float radius)
{
    sound->loopCount = 1;
    sound->loopStart = 0;
    sound->loopEnd = -1;
    sound->speedMultiplier = 0.0f;
    sound->emittingVolume = emittingVolume;
    sound->radius = radius;
    sound->releasingSound = 1;
    sound->reverb = 1;
    sound->handle = nullptr;
    sound->reflectionDelay = 0;
    sound->requireReflection = 0;
}

// Plays the player breathing in or out, by how much stamina is left.
// @fn 0x004BA6B0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void cAudioManager_PlayPlayerBreath_004BA6B0(cAudioManager* self, int32_t event, float volumeScale,
                                                        int32_t* isDone, float* distanceSquared, int32_t isBreathingOut)
{
    (void)event;
    uint8_t counter = NextCounter(g_BreathCounter_00696108, 0x1D, 0x1E);
    if (((CEntity*)g_Player_00789490)->health <= 0.0f) {
        return;
    }
    int32_t band = CPlayer_GetStaminaBand_005989B0(g_Player_00789490);
    const char* sample = g_BreathSamples_006D0BF0[band][isBreathingOut != 0 ? 1 : 0];

    tSound* sound = SampleQueue(self);
    tSampleInfo info;
    sound->bankIndex = kBankPed;
    cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, kBankPed, sample, &info, 1);
    uint8_t emittingVolume = (uint8_t)(int64_t)((double)info.volume * volumeScale);
    float radius = (float)info.radius;
    if (!IsWithinRadius(self, radius, isDone, distanceSquared)) {
        return;
    }
    sound->volume = cAudioManager_ComputeVolume_004BDE50(emittingVolume, radius, sound->distance);
    if (sound->volume == 0) {
        return;
    }
    sound->pitch = 0.0f;
    sound->sampleIndex = info.index;
    sound->counter = counter;
    sound->is2D = 0;
    sound->releasingVolumeModifier = 4;
    // The original drops the result, so breaths always have the same pitch.
    cAudioManager_RandomSemitoneDisplacement_004BDED0(self, 0.00390625f);
    sound->pitch = 0.0f;
    SetUpOneShot(sound, emittingVolume, radius);
    sound->angle = kAngleNone;
    sound->occlusion = -1.0f;
    sound->occlusionSteps = 0xFF;
    cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
}

// Plays the petrol can the player carries; splish and splosh take turns.
// @fn 0x004BA8E0 void(ecx,s0,s1,s2,s3)
extern "C" void cAudioManager_PlayGasCanSlosh_004BA8E0(cAudioManager* self, int32_t event, float volume, int32_t* isDone,
                                                       float* distanceSquared)
{
    (void)event;
    (void)volume;
    uint8_t counter = NextCounter(g_GasCanCounter_00696109, 0x1F, 0x20);
    const char* sample = counter == 0x1F ? "GAS_CAN_SPLISH" : "GAS_CAN_SPLOSH";

    tSound* sound = SampleQueue(self);
    tSampleInfo info;
    sound->bankIndex = kBankGasCan;
    if (!cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, kBankGasCan, sample, &info, 1)) {
        return;
    }
    float radius = (float)info.radius;
    if (!IsWithinRadius(self, radius, isDone, distanceSquared)) {
        return;
    }
    sound->volume = cAudioManager_ComputeVolume_004BDE50(info.volume, radius, sound->distance);
    if (sound->volume == 0) {
        return;
    }
    sound->pitch = 0.0f;
    sound->sampleIndex = info.index;
    sound->counter = counter;
    sound->is2D = 0;
    sound->releasingVolumeModifier = 3;
    SetUpOneShot(sound, info.volume, radius);
    sound->angle = kAngleNone;
    sound->occlusion = -1.0f;
    sound->occlusionSteps = 0xFF;
    cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
}

// Lets the player say a random line of the context.
static void PlayPlayerSpeechLine(cAudioManager* self, int32_t context)
{
    CPlayer* player = g_Player_00789490;
    neo_CriAdxStream* stream = (neo_CriAdxStream*)cAudioManager_GetPedSpeechStream_004B7D70(self, (CPed*)player);
    if (stream == nullptr) {
        return;
    }
    int32_t character = cSpeechManager_FindCharacter_007D6FE0(cSpeechManager_GetInstance_004CB2A0(), "PLAYER");
    int32_t line = cSpeechManager_PickRandomLine_007D7750(cSpeechManager_GetInstance_004CB2A0(), character, context);
    if (line == -1) {
        return;
    }

    // Volume and radius come from the context the ped last spoke in, not from this one.
    int32_t contextVolume = GetSpeechContextVolume_004B86C0(AT(uint16_t, player, 0x244));
    int32_t speechVolume = (int32_t)cMusicManager_GetSpeechVolume_004C6B40(&g_MusicManager_006FC1B8);
    float volume = (float)((double)speechVolume * contextVolume);
    volume = (float)(volume / 127.0);
    volume = (float)floor(volume);
    CriAdxStream_SetVolume_004C3F30(stream, (int32_t)(int64_t)volume);

    float radius = GetSpeechContextRadius_004B86A0(AT(uint16_t, player, 0x244));
    const float* position = PositionOf((CEntity*)player);
    CriAdxStream_SetPosition_004C40C0(stream, position[0], position[1], position[2], true);
    CriAdxStream_SetMinMaxDistance_004C4050(stream, 1.0f, radius);
    CallThis<void>(VFUNC(stream, kStreamResume), stream);

    int32_t start = (int32_t)cSpeechManager_GetCharacterBaseIndex_004CB530(cSpeechManager_GetInstance_004CB2A0(), character);
    if (cSpeechManager_GetInstance_004CB2A0()->isLoaded) {
        CriAdxStream_OpenSpeech_0041DCC6(stream, start, line, 0);
    }
}

// Not again until the cooldown has run out.
// @fn 0x004BAD60 void(ecx,s0,s1,s2,s3)
extern "C" void cAudioManager_PlayPlayerExertionSpeech_004BAD60(cAudioManager* self, int32_t event, float volume,
                                                                int32_t* isDone, float* distanceSquared)
{
    (void)event;
    (void)volume;
    (void)isDone;
    (void)distanceSquared;
    if (self->exertionSpeechCooldown != 0) {
        return;
    }
    self->exertionSpeechCooldown = kExertionSpeechCooldown;
    PlayPlayerSpeechLine(self, kSpeechContextExertion);
}

// The event's number says which context to speak in.
// @fn 0x004BAEC0 void(ecx,s0)
extern "C" void cAudioManager_PlayPlayerSpeech_004BAEC0(cAudioManager* self, int32_t event)
{
    PlayPlayerSpeechLine(self, event - kFirstSpeechEvent);
}

// @fn 0x004BB010 void(ecx)
extern "C" void cAudioManager_PlayPlayerSpeechContext1F_004BB010(cAudioManager* self)
{
    PlayPlayerSpeechLine(self, kSpeechContext1F);
}

// @fn 0x004BB160 void(ecx)
extern "C" void cAudioManager_PlayPlayerSpeechContext20_004BB160(cAudioManager* self)
{
    PlayPlayerSpeechLine(self, kSpeechContext20);
}

// @fn 0x004BB2B0 void(ecx,s0,s1,s2,s3)
extern "C" void cAudioManager_PlayPlayerSpeechContext26_004BB2B0(cAudioManager* self, int32_t event, float volume,
                                                                 int32_t* isDone, float* distanceSquared)
{
    (void)event;
    (void)volume;
    (void)isDone;
    (void)distanceSquared;
    PlayPlayerSpeechLine(self, kSpeechContext26);
}

// Plays a sound of a head being destroyed, quieter behind walls and at a slightly random pitch.
static void PlayHeadSound(cAudioManager* self, const char* sample, uint8_t counter, int32_t* isDone,
                          float* distanceSquared)
{
    tSound* sound = SampleQueue(self);
    tSampleInfo info;
    sound->bankIndex = kBankPed;
    cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, kBankPed, sample, &info, 1);
    float radius = (float)info.radius;
    if (!IsWithinRadius(self, radius, isDone, distanceSquared)) {
        return;
    }
    sound->volume = cAudioManager_ComputeVolume_004BDE50(info.volume, radius, sound->distance);
    float occlusion = GetListenerOcclusion_004D5470(sound->position);
    sound->occlusion = occlusion;
    sound->sampleIndex = info.index;
    sound->occlusionSteps = 10;
    sound->counter = counter;
    sound->is2D = 0;
    sound->volume = (uint8_t)(int32_t)((double)sound->volume * occlusion);
    sound->releasingVolumeModifier = 4;
    sound->pitch = 0.0f;
    double displacement = cAudioManager_RandomSemitoneDisplacement_004BDED0(self, 0.0625f);
    sound->pitch = (float)(displacement + sound->pitch);
    SetUpOneShot(sound, info.volume, radius);
    cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
}

// @fn 0x004BB400 void(ecx,s0,s1,s2,s3)
extern "C" void cAudioManager_PlayHeadSplat_004BB400(cAudioManager* self, int32_t event, float volume, int32_t* isDone,
                                                     float* distanceSquared)
{
    (void)event;
    (void)volume;
    uint8_t counter = NextCounter(g_HeadSplatCounter_0069610B, 0x16, 0x16);
    const char* sample = cAudioManager_GetHeadSplatSample_007D3610();
    if (sample == nullptr) {
        return;
    }
    PlayHeadSound(self, sample, counter, isDone, distanceSquared);
}

// @fn 0x004BB620 void(ecx,s0,s1,s2,s3)
extern "C" void cAudioManager_PlayHeadPop_004BB620(cAudioManager* self, int32_t event, float volume, int32_t* isDone,
                                                   float* distanceSquared)
{
    (void)event;
    (void)volume;
    uint8_t counter = NextCounter(g_HeadPopCounter_0069610C, 0x1A, 0x1A);
    PlayHeadSound(self, "HEAD_POP", counter, isDone, distanceSquared);
}

// @fn 0x004BB830 void(ecx,s0,s1,s2,s3)
extern "C" void cAudioManager_PlayBrainSplat_004BB830(cAudioManager* self, int32_t event, float volume, int32_t* isDone,
                                                      float* distanceSquared)
{
    (void)event;
    (void)volume;
    uint8_t counter = NextCounter(g_BrainSplatCounter_0069610D, 0x17, 0x19);
    PlayHeadSound(self, "BRAIN_SPLAT", counter, isDone, distanceSquared);
}

// ---- Weapons and doors ----

// Sample for using a weapon: a swing for melee weapons, the shot for guns. The sample is null if the
// weapon has neither. Returns 0 only for a gun when swingKind (the event's volume) is not 0.
// @fn 0x004BBE70 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t cAudioManager_GetWeaponSwingSample_004BBE70(cAudioManager* self, int32_t weapon, int32_t swingKind,
                                                               word_t unused1, float* multiplier, word_t unused2,
                                                               const char** sample)
{
    (void)unused1;
    (void)unused2;
    SampleQueue(self)->releasingVolumeModifier = 3;
    *sample = "SWING";
    switch (weapon) {
    case 0x06:
    case 0x12:
    case 0x13:
    case 0x18:
    case 0x1B:
    case 0x20:
    case 0x5E:
    case 0x60:
    case 0x62:
    case 0x71:
    case 0x74:
    case 0x75:
    case 0x79:
    case 0x89:
    case 0x8A:
        *sample = "SWING_HI";
        if (swingKind == 0) {
            *multiplier = 0.9f;
        }
        break;
    case 0x10:
    case 0x16:
    case 0x3C:
    case 0x53:
    case 0x55:
    case 0x5C:
    case 0x5D:
    case 0x61:
    case 0x64:
    case 0x65:
    case 0x66:
    case 0x76:
    case 0x87:
    case 0x8B:
        *sample = "SWING_LO";
        if (swingKind == 0) {
            *multiplier = 0.9f;
        }
        break;
    case 0x1A:
    case 0x1C:
    case 0x1E:
    case 0x1F:
    case 0x21:
    case 0x22:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x27:
    case 0x3A:
    case 0x63:
    case 0x67:
    case 0x72:
    case 0x73:
    case 0x7A:
    case 0x7B:
    case 0x7C:
    case 0x7D:
    case 0x7E:
    case 0x86:
    case 0x88:
    case 0x8C:
    case 0x8D:
        *sample = "SWING";
        if (swingKind == 0) {
            *multiplier = 0.9f;
        }
        break;
    case kWeapon6Shooter:
    case kWeaponDesertEagle:
    case kWeaponGlock:
    case kWeaponUzi:
    case kWeaponUzi2:
    case kWeaponShotgun:
    case kWeaponShotgunTorch:
    case kWeaponColt:
    case kWeaponSniperRifle:
    case kWeaponTranqRifle:
    case kWeaponSawnOff:
    case kWeaponNailgun:
        if (weapon == kWeapon6Shooter && *multiplier == 1.0f) {
            *multiplier = 1.15f;
        } else if (weapon == kWeaponDesertEagle) {
            *multiplier = 0.85f;
        }
        if (swingKind != 0) {
            return 0;
        }
        *sample = cAudioManager_GetWeaponFireSample_004B87D0(weapon, 0, 0);
        cMusicManager_SetSwingCooldown_004C6990(&g_MusicManager_006FC1B8);
        break;
    case kWeapon5A:
        *sample = "SWING_LO";
        break;
    case kWeaponFlareGun:
    case kWeaponCrossbow:
        *sample = cAudioManager_GetWeaponFireSample_004B87D0(weapon, 0, 0);
        break;
    case kWeapon82:
        break;
    default:
        *sample = nullptr;
        break;
    }
    SampleQueue(self)->counter = NextCounter(g_WeaponSwingCounter_0069610E, 4, 0x23);
    return 1;
}

// Sample for a door shutting: a slam if it was fast.
// @fn 0x004BC0F0 al(ecx,s0,s1,s2,s3)
extern "C" bool cAudioManager_GetDoorCloseSample_004BC0F0(cAudioManager* self, int32_t unused, float speed, CEntity* door,
                                                          const char** sample)
{
    (void)unused;
    bool isSlam = speed > 300.0f;
    switch (GetDoorMaterialClass_004B8200(door)) {
    case kDoorWood:
        *sample = isSlam ? "SLAM_WOOD" : "CLOSE_WOOD";
        break;
    case kDoorMetal:
        *sample = isSlam ? "SLAM_METAL" : "CLOSE_METAL";
        break;
    case kDoorHeavyMetal:
        *sample = isSlam ? "SLAM_HEAVY_METAL" : "CLOSE_HEAVY_METAL";
        break;
    case kDoorWire:
        *sample = isSlam ? "SLAM_WIRE" : "CLOSE_WIRE";
        break;
    case kDoorIronBar:
        *sample = isSlam ? "SLAM_IRONBAR_DOOR" : "CLOSE_IRONBAR_DOOR";
        break;
    }
    g_DoorOpenCounter_006EE8C0 = (g_DoorOpenCounter_006EE8C0 + 1) % 20;
    SampleQueue(self)->counter = (uint16_t)g_DoorOpenCounter_006EE8C0;
    SampleQueue(self)->bankIndex = kBankDoor;
    SampleQueue(self)->releasingVolumeModifier = 4;
    return true;
}

// ---- Mission audio ----

// Mission audio is a run of samples, first to last, played one after the other.
static inline uint32_t& FirstMissionSample(cAudioManager* self) { return AT(uint32_t, self, 0x9750); }
static inline uint32_t& LastMissionSample(cAudioManager* self) { return AT(uint32_t, self, 0x9754); }
static inline uint32_t& CurrentMissionSample(cAudioManager* self) { return AT(uint32_t, self, 0x9758); }
static inline uint32_t& MissionLoadAttempts(cAudioManager* self) { return AT(uint32_t, self, 0x9770); }
static inline uint32_t& MissionStartTime(cAudioManager* self) { return AT(uint32_t, self, 0x9774); }
static inline uint32_t& MissionPreloadTimer(cAudioManager* self) { return AT(uint32_t, self, 0x9778); }

static void ClearMissionAudio(cAudioManager* self)
{
    self->missionSampleActive = 0;
    FirstMissionSample(self) = kSampleNone;
    LastMissionSample(self) = kSampleNone;
    CurrentMissionSample(self) = kSampleNone;
    self->missionSamplePosition[3] = 0.0f;
    self->missionSamplePosition[2] = 0.0f;
    self->missionSamplePosition[1] = 0.0f;
    self->missionSamplePosition[0] = 0.0f;
    self->missionSampleRadius = 0;
    AT(uint8_t, self, 0x9760) = 0;
    MissionStartTime(self) = 0;
}

// Starts the current mission sample once it is loaded and its time has come, and goes on to the
// next when it has finished. Gives up if loading takes too long.
// @fn 0x004BC840 void(ecx)
extern "C" void cAudioManager_ProcessMissionAudio_004BC840(cAudioManager* self)
{
    if (self->missionSampleActive == 0 || self->isPaused != 0 || self->wasPaused != 0) {
        return;
    }
    uint32_t* handle = (uint32_t*)&self->missionSampleHandle;

    if (self->missionSampleStarted == 0) {
        int32_t status = cSampleManager_GetMissionSampleStatus_004C94E0(&g_SampleManager_006FC2E0, CurrentMissionSample(self));
        if (status != kMissionSampleReady) {
            // Once a request to load the sample, now a stub; its first argument is only what eax holds.
            cSampleManager_ReturnMinusOneByte_004C95D0(status - 1, CurrentMissionSample(self));
            MissionLoadAttempts(self) += 1;
            if (MissionLoadAttempts(self) > kMaxMissionLoadAttempts) {
                ClearMissionAudio(self);
                self->missionSampleStarted = 0;
                HandleSignal_004BE4A0(handle, 0);
            }
            return;
        }
        if (MissionStartTime(self) != 0) {
            cGEN_Timer_t timer;
            cGEN_Timer_t_Ctor_00569A90(&timer);
            if (!cGEN_Timer_t_HasPassed_00569AB0(MissionStartTime(self))) {
                cGEN_Timer_t_Dtor_00569B60(&timer);
                return;
            }
            MissionStartTime(self) = 0;
            cGEN_Timer_t_Dtor_00569B60(&timer);
        }
        HandleSignal_004BE4A0(handle, 0);
        cAudioManager_QueueMissionSample_004B8410(self);
        self->missionSampleStarted = 1;
        MissionPreloadTimer(self) = 0;
        return;
    }

    if (!HandleIsFinished_004BE4D0(*handle)) {
        // Still playing: after a while, ask for the next sample.
        if (CurrentMissionSample(self) < LastMissionSample(self)) {
            MissionPreloadTimer(self) += 1;
            if (MissionPreloadTimer(self) >= kMissionPreloadDelay) {
                cSampleManager_ReturnMinusOneByte_004C95D0(MissionPreloadTimer(self), CurrentMissionSample(self) + 1);
            }
        }
        return;
    }

    self->missionSampleStarted = 0;
    HandleSignal_004BE4A0(handle, 0);
    if (CurrentMissionSample(self) >= LastMissionSample(self)) {
        ClearMissionAudio(self);
        return;
    }
    MissionLoadAttempts(self) = 1;
    CurrentMissionSample(self) += 1;
}

// ---- Surroundings ----

// How much a direction faces one side: 0.9 straight at it down to 0.1 straight away from it.
// toSide turns the angle so that this side is at 0 degrees.
static float SideWeight(float angle, double toSide)
{
    float turned = (float)(angle + toSide);
    turned = (float)fmod(turned, 360.0);
    double weight = turned / 180.0 - 1.0;
    if (weight < 0.0) {
        weight = -weight;
    }
    return (float)(weight * 0.8f + 0.1f);
}

// Adds up how close the walls around the listener are, for each ear; 5 units away counts as none.
// The probes stand 18 degrees apart and 0 means one hit nothing.
// (004B7190, which only the function below uses.)
static void ComputeWallCloseness(cAudioManager* self)
{
    float& closenessA = AT(float, self, 0xA618);
    float& closenessB = AT(float, self, 0xA61C);
    closenessA = 0.0f;
    closenessB = 0.0f;
    for (int32_t i = 0; i < kNumProbes; i++) {
        if (!(self->probeDistances[i] > 0.0f)) {
            continue;
        }
        float angle = (float)(180.0 * i / 10.0);
        float weightA = SideWeight(angle, 90.0);
        float weightB = SideWeight(angle, 270.0);
        float closeness = (float)((5.0 - self->probeDistances[i]) / 5.0);
        if (closeness < 0.0f) {
            closeness = 0.0f;
        }
        closenessA = (float)((double)closeness * weightA / 10.0 + closenessA);
        closenessB = (float)((double)closeness * weightB / 10.0 + closenessB);
    }
    if (closenessA > 1.0f) {
        closenessA = 1.0f;
    }
    if (closenessB > 1.0f) {
        closenessB = 1.0f;
    }
}

// Measures the listener's surroundings, and draws conclusions once a round of probes is complete (?).
// @fn 0x004BCB20 void(ecx)
extern "C" void cAudioManager_ProcessEnvironmentProbes_004BCB20(cAudioManager* self)
{
    if (self->isPaused != 0) {
        return;
    }
    if (cAudioManager_UpdateEnvironmentProbes_004B8A10(self) == 0) {
        return;
    }
    cAudioManager_ComputeOpenness_004B6FB0(self);
    ComputeWallCloseness(self);
}

// ---- Audio entities ----

// Plays the footsteps in a head's event queue, then its speech from mouth height.
// @fn 0x004BCF00 void(ecx,s0)
extern "C" void cAudioManager_ProcessHead_004BCF00(cAudioManager* self, int32_t index)
{
    tAudioEntity* audioEntity = &AudioEntities(self)[index];
    CPed* ped = (CPed*)audioEntity->entity;
    int32_t isDone = 0;
    float distanceSquared;
    if (ped == nullptr) {
        return;
    }
    const float* from = PositionOf((CEntity*)ped);
    float* position = SampleQueue(self)->position;
    position[0] = from[0];
    position[1] = from[1];
    position[2] = from[2];
    position[3] = from[3];

    for (uint8_t i = 0; i < audioEntity->numEvents; i++) {
        uint16_t event = audioEntity->events[i];
        if ((event >= kEventFootstepFirst && event <= kEventFootstepLast) || event == kEventFootstepExtra) {
            cAudioManager_PlayFootstep_004BBA40(self, event, audioEntity->eventVolumes[i], &isDone, &distanceSquared);
        }
    }
    position[1] = (float)((double)position[1] + 1.8f);
    cAudioManager_ProcessPedSpeech_0042B0D6(self, ped, &isDone, &distanceSquared);
}

// Puts an event in an entity's queue, which is sorted by priority and holds four.
// A more urgent event pushes the last one out of a full queue.
// @fn 0x004BDC40 void(ecx,s0,s1:w,s2)
extern "C" void cAudioManager_PlayOneShot_004BDC40(cAudioManager* self, int32_t index, uint16_t event, float volume)
{
    if (self->isInitialised == 0 || (uint32_t)index >= kNumAudioEntities) {
        return;
    }
    tAudioEntity* audioEntity = &AudioEntities(self)[index];
    if (audioEntity->isUsed == 0 || event >= kNumEvents) {
        return;
    }

    uint8_t place = 0;
    for (; place < audioEntity->numEvents; place++) {
        if (g_EventPriorities_00696698[audioEntity->events[place]] > g_EventPriorities_00696698[event]) {
            if (place < kMaxEventsPerEntity - 1) {
                int32_t numMoved = kMaxEventsPerEntity - 1 - place;
                memmove(&audioEntity->events[place + 1], &audioEntity->events[place], numMoved * sizeof(uint16_t));
                memmove(&audioEntity->eventVolumes[place + 1], &audioEntity->eventVolumes[place], numMoved * sizeof(float));
            }
            audioEntity->events[place] = event;
            audioEntity->eventVolumes[place] = volume;
            if (audioEntity->numEvents < kMaxEventsPerEntity) {
                audioEntity->numEvents += 1;
            }
            return;
        }
    }
    if (audioEntity->numEvents < kMaxEventsPerEntity) {
        audioEntity->events[place] = event;
        audioEntity->eventVolumes[place] = volume;
        audioEntity->numEvents += 1;
    }
}

// ---- Queued samples ----

// A random change of pitch, up to log2(1 + range) either way; the sign flips whenever the
// random number is odd.
// @fn 0x004BDED0 st0(ecx,s0)
extern "C" float cAudioManager_RandomSemitoneDisplacement_004BDED0(cAudioManager* self, float range)
{
    if (range == 0.0f) {
        return 0.0f;
    }
    float limit = Log2_004BDE90((float)((double)range + 1.0));
    uint32_t scaledLimit = (uint32_t)(int64_t)(-10000.0 * limit);
    uint32_t pick = (g_SemitoneSeed_006F905C - scaledLimit) % kNumRandomNumbers;
    int32_t displacement = (int32_t)((uint32_t)self->randomTable[pick] % 10000);
    g_SemitoneSeed_006F905C += displacement;
    if ((displacement & 1) != 0) {
        g_SemitoneSign_006966FC = g_SemitoneSign_006966FC == 0;
    }
    if (g_SemitoneSign_006966FC == 0) {
        displacement = -displacement;
    }
    return (float)(displacement / 10000.0 * limit);
}

// Copies every member but not the padding between them.
// @fn 0x004BE070 eax(ecx,s0)
extern "C" tSound* tSound_CopyFrom_004BE070(tSound* self, const tSound* other)
{
    self->entityIndex = other->entityIndex;
    self->counter = other->counter;
    self->sampleIndex = other->sampleIndex;
    self->bankIndex = other->bankIndex;
    self->is2D = other->is2D;
    self->releasingVolumeModifier = other->releasingVolumeModifier;
    self->pitch = other->pitch;
    self->volume = other->volume;
    self->distance = other->distance;
    self->loopCount = other->loopCount;
    self->loopStart = other->loopStart;
    self->loopEnd = other->loopEnd;
    self->speedMultiplier = other->speedMultiplier;
    self->emittingVolume = other->emittingVolume;
    self->radius = other->radius;
    self->releasingSound = other->releasingSound;
    self->position[0] = other->position[0];
    self->position[1] = other->position[1];
    self->position[2] = other->position[2];
    self->position[3] = other->position[3];
    self->reverb = other->reverb;
    self->handle = other->handle;
    self->reflectionDelay = other->reflectionDelay;
    self->requireReflection = other->requireReflection;
    self->angle = other->angle;
    AT(uint8_t, self, 0x64) = AT(uint8_t, other, 0x64);
    self->releaseTimer = other->releaseTimer;
    self->isProcessed = other->isProcessed;
    self->isFinished = other->isFinished;
    self->calculatedVolume = other->calculatedVolume;
    AT(uint8_t, self, 0x78) = AT(uint8_t, other, 0x78);
    self->fixedChannel = other->fixedChannel;
    self->occlusion = other->occlusion;
    self->occlusionSteps = other->occlusionSteps;
    return self;
}
