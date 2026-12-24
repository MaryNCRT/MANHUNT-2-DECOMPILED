// The audio manager's sounds of the world and of peds: thunder of the rain, the reverb level, footsteps,
// the player's heartbeat, doors, sounds a level script starts, and the events of a hunter.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/tAudioEntity.h"
#include "mh2/classes/tSampleInfo.h"
#include "mh2/classes/tSound.h"

enum {
    kNumProbePairs = 10,  // a probe and the one pointing the other way
    kNumThunderSounds = 5,
    kNumLevelSounds = 2,

    kBankMission = 1,
    kBankFootstep = 3,
    kBankPed = 5,  // the weather's samples are in it too
    kBankDoor = 6,

    kFrontendModeGame = 2,
    kLevelOutcomePlaying = 5,
    kMusicModeGame = 1,

    kHandleFinished = 1,
    kNoOcclusionSteps = 0xFF,
    kOcclusionSteps = 10,
    kLevelSoundCounter = 0x10,  // and the one after it

    kAngleRight = 90,
    kAngleLeft = 270,
    kAngleNone = 360,

    kSpeechContextNumbered = 0x1B,

    kBoneFootLeft = 0x3FB,   // (?) which of the two is which side
    kBoneFootRight = 0x431,

    // Footstep samples, in the order of the multipliers.
    kFootstepSneak = 0x0F,
    kFootstepWalk = 0x10,
    kFootstepRun = 0x11,
    kFootstepSkid = 0x12,
    kFootstepLand = 0x13,
    kFootstepNone = 100,

    // Events of audio entities.
    kEventFootstepSneak = 0x0F,
    kEventFootstepWalk = 0x10,
    kEventFootstepRun = 0x11,
    kEventFootstepLand = 0x13,
    kEventCrawl = 0x14,
    kEventWalkBreath = 0x15,
    kEventBrainSplat = 0x16,
    kEventHeadSplat = 0x17,
    kEventHeadPop = 0x18,
    kEventHeartbeat2 = 0x19,
    kEventDoorOpen = 0x1D,
    kEventDoorClose = 0x1E,
    kEventDoor1F = 0x1F,
    kEventDoorHingeLimit = 0x22,
    kEventSlideOpen = 0x23,
    kEventSlideClose = 0x24,
};

extern "C" {
// @abi 0x004103A7 eax()
int32_t GetFrontendMode_004103A7();
// @abi 0x004C5D10 al(ecx)
uint8_t cMusicManager_GetMode_004C5D10(cMusicManager* self);
// @abi 0x007D5FB0 al(ecx,s0,s1,s2,s3)
bool cSampleManager_GetSampleInfo_007D5FB0(cSampleManager* self, int32_t bank, const char* name, tSampleInfo* info,
                                           int32_t unused);
// @abi 0x004BDE90 st0(s0)
float Log2_004BDE90(float x);
// @abi 0x004BE460 void(s0)
void HandleInit_004BE460(uint32_t* handle);
// @abi 0x004BE4A0 void(s0,s1)
void HandleSignal_004BE4A0(uint32_t* handle, uint32_t value);
// @abi 0x004BE4D0 eax(s0)
word_t HandleIsFinished_004BE4D0(word_t handle);
// @abi 0x007D3F10 void(ecx)
void cAudioManager_AddSampleToRequestedQueue_007D3F10(cAudioManager* self);
// @abi 0x004B89D0 st0(ecx,s0)
float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position);
// @abi 0x004B6F80 void(ecx,s0,s1)
void cAudioManager_CalculateDistance_004B6F80(cAudioManager* self, int32_t* isDone, float distanceSquared);
// Returns the volume unchanged.
// @abi 0x004BDE50 al(s0:b,s1,s2)
uint8_t cAudioManager_ComputeVolume_004BDE50(uint8_t volume, float radius, float distance);
// @abi 0x004D5470 st0(s0)
float GetListenerOcclusion_004D5470(const float* position);

// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x004B7CB0 eax(s0)
const char* GetSpeechCharacterName_004B7CB0(CPed* ped);
// @abi 0x00459690 eax(ecx,s0)
int32_t cSpeechManager_CountCharactersWithPrefix_00459690(cSpeechManager* self, const char* prefix);
// @abi 0x007D6FE0 eax(ecx,s0)
int32_t cSpeechManager_FindCharacter_007D6FE0(cSpeechManager* self, const char* name);
// @abi 0x004B5470 al(ecx,s0,s1)
bool cSpeechManager_HasLines_004B5470(cSpeechManager* self, int32_t character, int32_t context);

// @abi 0x0059B5C0 st0(ecx)
float CPlayer_GetStressLevel_0059B5C0(CPlayer* self);

// @abi 0x007D2F70 ax(ecx)
int16_t cAudioManager_GetFootstepSurface_007D2F70(cAudioManager* self);
// Returns the event unchanged.
// @abi 0x004B7E80 ax(s0:w,s1)
uint16_t cAudioManager_GetFootstepSample_004B7E80(uint16_t event, word_t surface);
// @abi 0x005BC5E0 st0(ecx)
float Sub_005BC5E0(MaterialType_t* self);
// @abi 0x004B53E0 eax(s0:w)
const char* GetSurfaceSampleName_004B53E0(uint16_t surface);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FE000 eax(ecx,s0)
String_t* String_t_AppendCString_005FE000(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);

// @abi 0x004BC050 al(ecx,s0,s1,s2,s3)
bool cAudioManager_GetDoorOpenSample_004BC050(cAudioManager* self, int32_t unused, float volume, void* door,
                                              const char** sample);
// @abi 0x004BC0F0 al(ecx,s0,s1,s2,s3)
bool cAudioManager_GetDoorCloseSample_004BC0F0(cAudioManager* self, int32_t unused, float speed, CEntity* door,
                                               const char** sample);
// @abi 0x004B81F0 al(s0,s1,s2)
bool cAudioManager_ReturnFalse_004B81F0(int32_t unused, float speed, CEntity* door);
// @abi 0x004B82A0 al(ecx,s0,s1,s2,s3)
bool cAudioManager_GetDoorHingeLimitSample_004B82A0(cAudioManager* self, int32_t unused, float speed, CEntity* door,
                                                    const char** sample);
// @abi 0x004B8360 al(ecx,s0,s1,s2,s3)
bool cAudioManager_GetSlideOpenSample_004B8360(cAudioManager* self, int32_t unused, float counter, CEntity* door,
                                               const char** sample);
// @abi 0x004B83B0 al(ecx,s0,s1,s2,s3)
bool cAudioManager_GetSlideCloseSample_004B83B0(cAudioManager* self, int32_t unused, float counter, CEntity* door,
                                                const char** sample);

// @abi 0x004B9A10 void(ecx)
void cAudioManager_ProcessExplosions_004B9A10(cAudioManager* self);
// @abi 0x004B78F0 void(ecx)
void cAudioManager_ProcessWhiteNoise_004B78F0(cAudioManager* self);

// @abi 0x004F7E00 eax(ecx,s0)
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x004BB830 void(ecx,s0,s1,s2,s3)
void cAudioManager_PlayBrainSplat_004BB830(cAudioManager* self, int32_t event, float volume, int32_t* isDone,
                                           float* distanceSquared);
// @abi 0x004BB400 void(ecx,s0,s1,s2,s3)
void cAudioManager_PlayHeadSplat_004BB400(cAudioManager* self, int32_t event, float volume, int32_t* isDone,
                                          float* distanceSquared);
// @abi 0x004BB620 void(ecx,s0,s1,s2,s3)
void cAudioManager_PlayHeadPop_004BB620(cAudioManager* self, int32_t event, float volume, int32_t* isDone,
                                        float* distanceSquared);
// @abi 0x007D3650 void(ecx,s0,s1,s2,s3)
void cAudioManager_PlayPlayerWalkBreath_007D3650(cAudioManager* self, uint32_t event, float eventVolume, void* unused1,
                                                 void* unused2);
// @abi 0x004B7CC0 void(ecx,s0)
void cAudioManager_ReleasePedSpeechChannel_004B7CC0(cAudioManager* self, int32_t index);
// @abi 0x0042B0D6 void(ecx,s0,s1,s2)
void cAudioManager_ProcessPedSpeech_0042B0D6(cAudioManager* self, CPed* ped, int32_t* isDone, float* distanceSquared);

extern CPlayer* g_Player_00789490;
extern cMusicManager g_MusicManager_006FC1B8;
extern cSampleManager g_SampleManager_006FC2E0;
extern int16_t g_MaterialTypes_0077E918[];  // material id to material type
extern int32_t g_LevelOutcome_006D3830;

extern int32_t g_WeatherEnabled_0078951C;     // the weather is only updated and drawn while set
extern float g_WeatherReverbScale_00796254;   // (?)
extern float g_ReverbLevel_006EE8C4;          // follows the wanted level slowly, 0..1

// Rates the rain is played at on each side, in Hz; -1 before the first frame.
extern float g_RainFrequencyLeft_00696100;
extern float g_RainFrequencyRight_006960FC;

// How much stress adds to the heartbeat's volume, and widens its radius.
extern float g_HeartbeatStressVolume_006F9054;
extern float g_HeartbeatStressRadius_006F9058;

// Counters that tell sounds of one entity apart; each goes round in its own range.
extern uint8_t g_HeartbeatCounter_0069610A;
extern uint8_t g_FootstepCounter_006EE8CA;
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

// Fields of cAudioManager that its header does not have yet.
static inline int32_t& IsRainPlaying(cAudioManager* self) { return AT(int32_t, self, 0xA43C); }
static inline uint8_t& RainVolumeRight(cAudioManager* self) { return AT(uint8_t, self, 0xA4AF); }
static inline float RainPitchLeft(cAudioManager* self) { return AT(float, self, 0xA4B8); }
static inline float RainPitchRight(cAudioManager* self) { return AT(float, self, 0xA4BC); }

// Where an entity's root frame is.
static inline const float* PositionOf(CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame->local.m[3];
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
    sound->handle = nullptr;
    sound->reflectionDelay = 0;
    sound->requireReflection = 0;
}

// Makes the queued sample quieter by what stands between it and the listener.
static void ApplyOcclusion(tSound* sound, const float* position)
{
    float occlusion = GetListenerOcclusion_004D5470(position);
    sound->occlusion = occlusion;
    sound->occlusionSteps = kOcclusionSteps;
    sound->volume = (uint8_t)(int32_t)((double)sound->volume * occlusion);
}

// ---- Reverb ----

// 1 for a surface right in front of the probe, down to 0 from 18 on.
static inline float ProbeWeight(float probeAngle)
{
    if (!(probeAngle <= 18.0f)) {  // also 0 when it is not a number
        return 0.0f;
    }
    return (float)(1.0 - probeAngle / 18.0);
}

// How open the surroundings of the listener are, 0..100: walls close by on two opposite sides and a low
// ceiling take away from it. The level moves a tenth of the way each time.
// @fn 0x004B6AB0 al(ecx)
extern "C" uint8_t cAudioManager_ComputeReverbLevel_004B6AB0(cAudioManager* self)
{
    if (self->isPaused != 0) {
        return 0;
    }

    float enclosure = 0.0f;
    if (self->ceilingDistance > 0.0f) {
        double height = (double)self->ceilingDistance + 1.8f;  // from the floor (?)
        if (height < 5.0) {
            enclosure = 0.34f;
        } else if (height < 10.0) {
            enclosure = 0.17f;
        }
    }

    const float* distances = self->probeDistances;
    const float* angles = &AT(float, self, 0xA51C);  // one for each probe (?)
    for (int32_t i = 0; i < kNumProbePairs; i++) {
        float distance = distances[i];
        float oppositeDistance = distances[i + kNumProbePairs];
        if (!(distance > 0.0f) || !(oppositeDistance > 0.0f)) {
            continue;
        }
        float width = (float)((double)distance + oppositeDistance);
        if (!(width < 10.0f)) {
            continue;
        }
        float weight = ProbeWeight(angles[i]);
        float oppositeWeight = ProbeWeight(angles[i + kNumProbePairs]);
        double scale = width < 5.0f ? 0.33f : 0.165f;
        enclosure = (float)(((double)oppositeWeight + weight) * scale * 0.5 + enclosure);
    }
    if (enclosure > 1.0f) {
        enclosure = 1.0f;
    }

    float wanted = (float)(1.0 - enclosure);
    if (g_WeatherEnabled_0078951C != 0) {
        wanted = (float)((double)g_WeatherReverbScale_00796254 * wanted);
    }
    float difference = (float)((double)wanted - g_ReverbLevel_006EE8C4);
    float level = (float)((double)difference * 0.1f + g_ReverbLevel_006EE8C4);
    g_ReverbLevel_006EE8C4 = level;
    float percent = (float)((double)level * 100.0);
    percent = (float)floor(percent);
    return (uint8_t)(int64_t)percent;
}

// ---- Weather ----

// Volume of the rain on one side; factor is lower the more open that side is.
static uint8_t RainVolume(uint8_t sampleVolume, float factor)
{
    float volume = (float)((double)sampleVolume * factor * 110.0 / 127.0);
    return (uint8_t)(int32_t)floor(volume);
}

// Moves a volume by one towards the wanted one.
static void StepVolume(uint8_t& volume, uint8_t wanted)
{
    if (wanted > volume) {
        volume += 1;
    } else if (wanted < volume) {
        volume -= 1;
    }
}

// Lowers a volume by 20, down to 0.
static inline uint8_t FadeVolume(uint8_t volume)
{
    return volume > 20 ? (uint8_t)(volume - 20) : (uint8_t)0;
}

// Limits a change of frequency to 150.
static float LimitFrequencyStep(float wanted, float current)
{
    if (wanted > current) {
        if ((double)current + 150.0 < wanted) {
            return (float)((double)current + 150.0);
        }
    } else if (wanted < current) {
        if ((double)current - 150.0 > wanted) {
            return (float)((double)current - 150.0);
        }
    }
    return wanted;
}

// Plays the rain, one sound on the left and one on the right, by how open each side is. It fades out
// when the game is not being played. The original finds the sample's info only while it is being played,
// so sounds started during the fade take whatever was on the stack as sample and radius; that is kept.
// @fn 0x004B7380 void(ecx)
extern "C" void cAudioManager_ProcessWeather_004B7380(cAudioManager* self)
{
    tSound* sound = SampleQueue(self);
    tSampleInfo info;

    if (GetFrontendMode_004103A7() == kFrontendModeGame && g_LevelOutcome_006D3830 == kLevelOutcomePlaying &&
        cMusicManager_GetMode_004C5D10(&g_MusicManager_006FC1B8) == kMusicModeGame) {
        if (self->isPaused != 0) {
            return;
        }
        float leftFactor = (float)(1.0 - self->opennessLeft * 0.75);
        float rightFactor = (float)(1.0 - self->opennessRight * 0.75);
        sound->bankIndex = kBankPed;
        cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, kBankPed, "THUNDER", &info, 1);
        uint8_t wantedLeft = RainVolume(info.volume, leftFactor);
        uint8_t wantedRight = RainVolume(info.volume, rightFactor);
        StepVolume(self->rainVolumeLeft, wantedLeft);
        StepVolume(RainVolumeRight(self), wantedRight);

        leftFactor = (float)(1.0 - (double)self->opennessLeft * 0.2f);
        rightFactor = (float)(1.0 - (double)self->opennessRight * 0.2f);
        float frequencyLeft = (float)(leftFactor * 4300.0);
        float frequencyRight = (float)(rightFactor * 3700.0);
        if (g_RainFrequencyLeft_00696100 == -1.0f) {
            g_RainFrequencyLeft_00696100 = frequencyLeft;
        }
        if (g_RainFrequencyRight_006960FC == -1.0f) {
            g_RainFrequencyRight_006960FC = frequencyRight;
        }
        frequencyLeft = LimitFrequencyStep(frequencyLeft, g_RainFrequencyLeft_00696100);
        frequencyRight = LimitFrequencyStep(frequencyRight, g_RainFrequencyRight_006960FC);
        g_RainFrequencyLeft_00696100 = frequencyLeft;
        g_RainFrequencyRight_006960FC = frequencyRight;
        // The original drops both results, so the frequencies are never heard.
        Log2_004BDE90((float)(frequencyLeft / 3400.0));
        Log2_004BDE90((float)(frequencyRight / 3400.0));
        IsRainPlaying(self) = 1;
    } else {
        if (IsRainPlaying(self) == 0) {
            return;
        }
        self->rainVolumeLeft = FadeVolume(self->rainVolumeLeft);
        RainVolumeRight(self) = FadeVolume(RainVolumeRight(self));
        if (self->rainVolumeLeft == 0 && RainVolumeRight(self) == 0) {
            for (int32_t i = 0; i < kNumThunderSounds; i++) {
                HandleSignal_004BE4A0((uint32_t*)&self->thunderHandles[i], kHandleFinished);
            }
            IsRainPlaying(self) = 0;
        }
    }

    for (int32_t i = 0; i < kNumThunderSounds; i++) {
        int32_t* handle = &self->thunderHandles[i];
        if (HandleIsFinished_004BE4D0((uint32_t)*handle) != 0) {
            continue;
        }
        sound->pitch = RainPitchLeft(self);
        sound->entityIndex = self->miscEntity;
        sound->sampleIndex = info.index;
        sound->volume = self->rainVolumeLeft;
        sound->releasingVolumeModifier = 0;
        sound->counter = (uint16_t)(i * 2);
        sound->position[0] = 0.0f;
        sound->position[1] = 0.0f;
        sound->position[2] = 0.0f;
        sound->position[3] = 0.0f;
        sound->distance = 0.0f;
        sound->is2D = 1;
        sound->reverb = 1;
        sound->loopCount = 1;
        sound->radius = (float)info.radius;
        sound->angle = kAngleLeft;
        AT(uint8_t, sound, 0x64) = 0;
        sound->speedMultiplier = 0.0f;
        sound->reflectionDelay = 0;
        sound->requireReflection = 0;
        sound->occlusion = -1.0f;
        sound->releasingSound = 0;
        sound->releaseTimer = 0;
        sound->handle = handle;
        sound->emittingVolume = self->rainVolumeLeft;
        sound->loopStart = 0;
        sound->loopEnd = -1;
        sound->occlusionSteps = kNoOcclusionSteps;
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);

        // The rest is as the left side left it.
        sound->pitch = RainPitchRight(self);
        sound->counter = (uint16_t)(i * 2 + 1);
        sound->volume = RainVolumeRight(self);
        sound->angle = kAngleRight;
        sound->radius = (float)info.radius;
        sound->handle = handle;
        sound->emittingVolume = RainVolumeRight(self);
        sound->occlusion = -1.0f;
        sound->occlusionSteps = kNoOcclusionSteps;
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
    }
}

// ---- Speech ----

// Several hunters share a character name and differ by a number, name_1 and on, which is picked by the
// ped's texture. Tells if the ped's own one has lines of context 1B.
// @fn 0x007D3710 eax(ecx,s0)
extern "C" int32_t cAudioManager_HasNumberedSpeechBank_007D3710(cAudioManager* self, CPed* ped)
{
    (void)self;
    if (ped == nullptr) {
        return 0;
    }
    cSpeechManager* speech = cSpeechManager_GetInstance_004CB2A0();
    const char* name = GetSpeechCharacterName_004B7CB0(ped);
    int32_t count = cSpeechManager_CountCharactersWithPrefix_00459690(speech, name);
    if (count <= 0) {
        return 0;
    }
    char numberedName[64];
    uint32_t number = (uint32_t)ped->textureVariant % (uint32_t)count + 1;
    _snprintf(numberedName, sizeof(numberedName), "%s_%d", name, number);
    int32_t character = cSpeechManager_FindCharacter_007D6FE0(speech, numberedName);
    return cSpeechManager_HasLines_004B5470(speech, character, kSpeechContextNumbered);
}

// ---- Sounds of peds ----

// Plays one beat of the player's heart, louder and further the more stress there is.
// @fn 0x004BAAB0 void(ecx,s0:w,s1,s2,s3)
extern "C" void cAudioManager_PlayHeartbeat_004BAAB0(cAudioManager* self, uint16_t event, float volume, int32_t* isDone,
                                                     float* distanceSquared)
{
    CPlayer* player = g_Player_00789490;
    if (player == nullptr) {
        return;
    }
    NextCounter(g_HeartbeatCounter_0069610A, 0x1B, 0x1C);

    tSound* sound = SampleQueue(self);
    tSampleInfo info;
    sound->bankIndex = kBankPed;
    const char* sample = event == kEventHeartbeat2 ? "HEART2" : "HEART1";
    cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, kBankPed, sample, &info, 1);
    uint32_t emittingVolume = (uint32_t)(int64_t)((double)info.volume * volume);
    float radius = (float)info.radius;

    float volumeScale = g_HeartbeatStressVolume_006F9054;
    float volumeBoost = (float)((double)CPlayer_GetStressLevel_0059B5C0(player) * volumeScale);
    if (volumeBoost > 0.0f) {
        emittingVolume = (uint32_t)(int64_t)((double)emittingVolume + volumeBoost);
        if (emittingVolume > 255) {
            emittingVolume = 255;
        }
    }
    float radiusScale = g_HeartbeatStressRadius_006F9058;
    float radiusBoost = (float)((double)CPlayer_GetStressLevel_0059B5C0(player) * radiusScale);
    if (radiusBoost > 1.0f) {
        radius = (float)((double)radiusBoost * radius);
    }

    if (!IsWithinRadius(self, radius, isDone, distanceSquared)) {
        return;
    }
    sound->volume = cAudioManager_ComputeVolume_004BDE50((uint8_t)emittingVolume, radius, sound->distance);
    if (sound->volume == 0) {
        return;
    }
    sound->pitch = 0.0f;
    sound->counter = g_HeartbeatCounter_0069610A;
    sound->sampleIndex = info.index;
    sound->is2D = 0;
    sound->releasingVolumeModifier = 4;
    SetUpOneShot(sound, (uint8_t)emittingVolume, radius);
    sound->reverb = 0;
    sound->angle = kAngleNone;
    sound->occlusion = -1.0f;
    sound->occlusionSteps = kNoOcclusionSteps;
    cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
}

// Scales volume and radius of a footstep by the multipliers for the way of moving.
static inline void ScaleFootstep(const float* multipliers, uint8_t& volume, float& radius)
{
    volume = (uint8_t)(int32_t)((double)volume * multipliers[0]);
    radius = (float)((double)multipliers[1] * radius);
}

// Plays a footstep on the surface the ped stands on, or the ped crawling over it.
// @fn 0x004BBA40 void(ecx,s0,s1,s2,s3)
extern "C" void cAudioManager_PlayFootstep_004BBA40(cAudioManager* self, uint32_t event, float eventVolume,
                                                    int32_t* isDone, float* distanceSquared)
{
    (void)eventVolume;
    NextCounter(g_FootstepCounter_006EE8CA, 0, 0x12);
    uint16_t surface = (uint16_t)cAudioManager_GetFootstepSurface_007D2F70(self);
    uint16_t footstep = cAudioManager_GetFootstepSample_004B7E80((uint16_t)event, surface);
    if (footstep == kFootstepNone) {
        return;
    }
    // The original drops the result.
    Sub_005BC5E0((MaterialType_t*)&g_MaterialTypes_0077E918[(int16_t)surface]);

    tSound* sound = SampleQueue(self);
    tSampleInfo info;
    sound->bankIndex = kBankFootstep;
    const char* surfaceName = GetSurfaceSampleName_004B53E0(surface);
    if ((uint16_t)event == kEventCrawl) {
        String_t sample;
        String_t_String_t_005FDE50(&sample, "CRAWLING_");
        String_t_AppendCString_005FE000(&sample, surfaceName);
        if (!cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, sound->bankIndex, sample.text, &info, 0)) {
            cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, sound->bankIndex, "CRAWLING", &info, 1);
        }
        String_t_Dtor_005FDB40(&sample);
    } else {
        cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, sound->bankIndex, surfaceName, &info, 1);
    }

    uint8_t volume = info.volume;
    float radius = (float)info.radius;
    switch (footstep) {
    case kFootstepSneak:
        ScaleFootstep(self->sneakMultipliers, volume, radius);
        break;
    case kFootstepWalk:
        ScaleFootstep(self->walkMultipliers, volume, radius);
        break;
    case kFootstepRun:
        ScaleFootstep(self->runMultipliers, volume, radius);
        break;
    case kFootstepSkid:
        ScaleFootstep(self->skidMultipliers, volume, radius);
        break;
    case kFootstepLand:
        ScaleFootstep(self->landMultipliers, volume, radius);
        break;
    }

    sound->position[1] = (float)((double)sound->position[1] + 0.2f);
    if (!IsWithinRadius(self, radius, isDone, distanceSquared)) {
        return;
    }
    sound->volume = cAudioManager_ComputeVolume_004BDE50(volume, radius, sound->distance);
    ApplyOcclusion(sound, sound->position);
    sound->counter = g_FootstepCounter_006EE8CA;
    sound->sampleIndex = info.index;
    sound->is2D = 0;
    sound->releasingVolumeModifier = 4;
    sound->angle = 0;
    sound->pitch = 0.0f;
    SetUpOneShot(sound, volume, radius);
    sound->reverb = 1;
    cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
}

// ---- Doors ----

// Plays a door's sample where the queued sample was put. The sample's counter was set by whoever picked it.
static void PlayDoorSample(cAudioManager* self, const char* sample, float volumeScale, int32_t* isDone)
{
    tSound* sound = SampleQueue(self);
    tSampleInfo info;
    cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, sound->bankIndex, sample, &info, 1);
    sound->sampleIndex = info.index;
    float radius = (float)info.radius;
    float distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(self, sound->position);
    float radiusSquared = (float)((double)radius * radius);
    if (!(radiusSquared > distanceSquared)) {
        return;
    }
    cAudioManager_CalculateDistance_004B6F80(self, isDone, distanceSquared);

    uint8_t volume = (uint8_t)(int32_t)((double)info.volume * volumeScale);
    sound->volume = cAudioManager_ComputeVolume_004BDE50(volume, radius, sound->distance);
    ApplyOcclusion(sound, sound->position);
    sound->is2D = 0;
    sound->pitch = 0.0f;
    SetUpOneShot(sound, volume, radius);
    sound->reverb = 1;
    cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
}

// Plays the events of a hinged door, louder the faster it moves.
// @fn 0x004BC230 void(ecx,s0)
extern "C" void cAudioManager_ProcessDoor_004BC230(cAudioManager* self, int32_t index)
{
    tAudioEntity* audioEntity = &AudioEntities(self)[index];
    CEntity* door = (CEntity*)audioEntity->entity;
    if (door == nullptr) {
        return;
    }
    tSound* sound = SampleQueue(self);
    CopyPosition(sound->position, PositionOf(door));

    int32_t isDone = 0;
    const char* sample = nullptr;
    int32_t numEvents = audioEntity->numEvents;
    for (int32_t i = 0; i < numEvents; i++) {
        sound->bankIndex = kBankDoor;
        float speed = audioEntity->eventVolumes[i];
        float volumeScale = (float)(speed / 300.0);
        if (volumeScale > 1.0f) {
            volumeScale = 1.0f;
        }
        if (self->minDoorVolume > volumeScale) {
            volumeScale = self->minDoorVolume;
        }

        bool hasSample = false;
        switch (audioEntity->events[i]) {
        case kEventDoorOpen:
            hasSample = cAudioManager_GetDoorOpenSample_004BC050(self, 0, speed, door, &sample);
            break;
        case kEventDoorClose:
            hasSample = cAudioManager_GetDoorCloseSample_004BC0F0(self, 0, speed, door, &sample);
            break;
        case kEventDoor1F:
            hasSample = cAudioManager_ReturnFalse_004B81F0(0, speed, door);
            volumeScale = 1.0f;
            break;
        case kEventDoorHingeLimit:
            hasSample = cAudioManager_GetDoorHingeLimitSample_004B82A0(self, 0, speed, door, &sample);
            break;
        }
        if (hasSample) {
            PlayDoorSample(self, sample, volumeScale, &isDone);
        }
    }
    ((CDoor*)door)->soundAArmed = false;
    ((CDoor*)door)->soundBArmed = false;
}

// Plays the events of a sliding door.
// @fn 0x004BC590 void(ecx,s0)
extern "C" void cAudioManager_ProcessSlidingDoor_004BC590(cAudioManager* self, int32_t index)
{
    tAudioEntity* audioEntity = &AudioEntities(self)[index];
    CEntity* door = (CEntity*)audioEntity->entity;
    if (door == nullptr) {
        return;
    }
    tSound* sound = SampleQueue(self);
    CopyPosition(sound->position, PositionOf(door));

    int32_t isDone = 0;
    const char* sample = nullptr;
    int32_t numEvents = audioEntity->numEvents;
    for (int32_t i = 0; i < numEvents; i++) {
        bool hasSample = false;
        switch (audioEntity->events[i]) {
        case kEventSlideOpen:
            hasSample = cAudioManager_GetSlideOpenSample_004B8360(self, 0, audioEntity->eventVolumes[i], door, &sample);
            break;
        case kEventSlideClose:
            hasSample = cAudioManager_GetSlideCloseSample_004B83B0(self, 0, audioEntity->eventVolumes[i], door, &sample);
            break;
        }
        if (hasSample) {
            sound->bankIndex = kBankDoor;
            PlayDoorSample(self, sample, 1.0f, &isDone);
        }
    }
}

// ---- Miscellaneous sounds ----

// Works out volume and occlusion of a level sound; it plays on without volume when it cannot be heard.
static void SetLevelSoundVolume(cAudioManager* self, int32_t slot)
{
    tSound* sound = SampleQueue(self);
    const float* position = &self->levelSoundPositions[slot * 4];
    bool isAudible = false;
    if (self->isPaused == 0) {
        float distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(self, position);
        int32_t radius = self->levelSoundRadius[slot];
        if ((double)(radius * radius) > distanceSquared) {
            int32_t isDone = 0;
            cAudioManager_CalculateDistance_004B6F80(self, &isDone, distanceSquared);
            sound->volume = cAudioManager_ComputeVolume_004BDE50((uint8_t)self->levelSoundVolume[slot],
                                                                 (float)self->levelSoundRadius[slot], sound->distance);
            isAudible = true;
        }
    }
    if (!isAudible) {
        sound->volume = 0;
    }

    if (self->levelSoundOccluded[slot] == 0) {
        sound->occlusion = -1.0f;
        sound->occlusionSteps = kNoOcclusionSteps;
    } else if (isAudible) {
        ApplyOcclusion(sound, position);
    } else {
        sound->occlusion = 0.0f;
        sound->occlusionSteps = kOcclusionSteps;
    }
}

// Plays the sounds the level asked for: starts new ones, and keeps loops going. In the original this is
// 004C2A70, which ProcessMiscSounds ends by jumping to.
static void ProcessLevelSounds(cAudioManager* self)
{
    if (g_LevelOutcome_006D3830 != kLevelOutcomePlaying) {
        return;
    }
    tSound* sound = SampleQueue(self);
    for (int32_t i = 0; i < kNumLevelSounds; i++) {
        uint32_t* handle = &self->levelSoundHandle[i];
        if (self->levelSoundStart[i] != 0) {
            *handle = 0;
            HandleInit_004BE460(handle);
        } else if (self->levelSoundLooping[i] == 0) {
            continue;
        } else if (HandleIsFinished_004BE4D0(*handle) != 0) {
            return;  // the original skips the other sound as well
        }

        SetLevelSoundVolume(self, i);
        sound->entityIndex = self->miscEntity;
        sound->bankIndex = kBankMission;
        sound->counter = (uint16_t)(kLevelSoundCounter + i);
        sound->pitch = 0.0f;
        sound->sampleIndex = self->levelSoundSample[i];
        sound->releasingVolumeModifier = 0;

        float* position = &self->levelSoundPositions[i * 4];
        CEntity* entity = (CEntity*)self->levelSoundEntity[i];
        if (entity != nullptr) {
            CopyPosition(position, PositionOf(entity));
        }
        CopyPosition(sound->position, position);
        sound->distance = 0.0f;
        sound->emittingVolume = (uint8_t)self->levelSoundVolume[i];
        sound->is2D = 0;
        sound->radius = (float)self->levelSoundRadius[i];
        sound->angle = 0;
        AT(uint8_t, sound, 0x64) = 0;
        sound->speedMultiplier = 0.0f;
        sound->reflectionDelay = 0;
        sound->requireReflection = 0;
        sound->releasingSound = 0;
        sound->reverb = 1;
        sound->handle = handle;
        if (self->levelSoundLooping[i] != 0) {
            sound->releaseTimer = 4;
            sound->loopCount = 0;
        } else {
            sound->releaseTimer = 0;
            sound->loopCount = 1;
            sound->loopStart = 0;
            sound->loopEnd = -1;
        }
        sound->fixedChannel = (int8_t)i;
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
        self->levelSoundStart[i] = 0;
    }
}

// Plays what belongs to no entity: weather, explosions, white noise and the sounds of the level.
// @fn 0x004BCB00 void(ecx)
extern "C" void cAudioManager_ProcessMiscSounds_004BCB00(cAudioManager* self)
{
    cAudioManager_ProcessWeather_004B7380(self);
    cAudioManager_ProcessExplosions_004B9A10(self);
    cAudioManager_ProcessWhiteNoise_004B78F0(self);
    ProcessLevelSounds(self);
}

// ---- Hunters ----

// Puts the queued sample at head height, above where it was.
static inline void RaiseToHead(tSound* sound)
{
    sound->position[1] = (float)((double)sound->position[1] + 1.8f);
}

// Plays the events of a hunter at the foot they came from, or at the head, and then the hunter's speech.
// @fn 0x004BCC60 void(ecx,s0)
extern "C" void cAudioManager_ProcessHunter_004BCC60(cAudioManager* self, int32_t index)
{
    tAudioEntity* audioEntity = &AudioEntities(self)[index];
    CPed* ped = (CPed*)audioEntity->entity;
    int32_t isDone = 0;
    if (ped == nullptr) {
        return;
    }
    tSound* sound = SampleQueue(self);
    float distanceSquared;
    for (uint8_t i = 0; i < audioEntity->numEvents; i++) {
        float* volume = &audioEntity->eventVolumes[i];
        int32_t bone = *volume < 0.5f ? kBoneFootLeft : kBoneFootRight;
        Frame_t* foot = (Frame_t*)CPed_GetBoneNode_004F7E00(ped, bone);
        if (foot->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(foot);
        }
        CopyPosition(sound->position, foot->world.m[3]);

        uint16_t event = audioEntity->events[i];
        switch (event) {
        case kEventFootstepSneak:
        case kEventFootstepWalk:
        case kEventFootstepRun:
        case kEventFootstepLand:
            cAudioManager_PlayFootstep_004BBA40(self, event, *volume, &isDone, &distanceSquared);
            break;
        case kEventWalkBreath:
            RaiseToHead(sound);
            cAudioManager_PlayPlayerWalkBreath_007D3650(self, event, *volume, &isDone, &distanceSquared);
            break;
        case kEventBrainSplat:
            RaiseToHead(sound);
            cAudioManager_PlayBrainSplat_004BB830(self, event, *volume, &isDone, &distanceSquared);
            break;
        case kEventHeadSplat:
            RaiseToHead(sound);
            cAudioManager_PlayHeadSplat_004BB400(self, event, *volume, &isDone, &distanceSquared);
            break;
        case kEventHeadPop:
            RaiseToHead(sound);
            cAudioManager_PlayHeadPop_004BB620(self, event, *volume, &isDone, &distanceSquared);
            break;
        }
    }

    CopyPosition(sound->position, PositionOf((CEntity*)ped));
    RaiseToHead(sound);
    cAudioManager_ReleasePedSpeechChannel_004B7CC0(self, index);
    cAudioManager_ProcessPedSpeech_0042B0D6(self, ped, &isDone, &distanceSquared);
}
