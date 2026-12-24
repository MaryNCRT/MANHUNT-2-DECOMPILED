// The audio manager's queues of animation and collision sounds, and its miscellaneous sounds:
// frontend, white noise, explosions and mission speech.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AmbientZone_t.h"
#include "mh2/classes/AnimSoundQueue_t.h"
#include "mh2/classes/AnimSound_t.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CProjectileShot.h"
#include "mh2/classes/CShotEntity.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/Vec4_t.h"
#include "mh2/classes/cAudioCollisionManager.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/tAudioCollision.h"
#include "mh2/classes/tSampleInfo.h"
#include "mh2/classes/tSound.h"

enum {
    kNumAnimSounds = 30,
    kNumCollisions = 10,
    kNumExplosions = 2,
    kNumProbes = 20,
    kNumSampleBanks = 9,

    kNoIndex = 0xFF,
    kFromSampleInfo = -1,  // volume or radius of a sound: take the sample's own
    kNoOcclusionSteps = 0xFF,
    kWhiteNoiseCounter = 0x13,
    kMissionCounter = 0xFF,

    kHandleFinished = 1,

    // Flags of animation sounds.
    kSoundOneShot = 0x02,
    kSoundStarted = 0x04,
    kSoundWaited = 0x08,  // a one-shot is let through one frame late
    kSoundQueued = 0x10,

    // Sample banks.
    kBankMission = 1,
    kBankFrontend = 2,
    kBankSoft = 4,
    kBankEnvironment = 5,
    kBankWeapon = 7,
    kBankExplosion = 8,

    // What sounds hit, in the order the collision samples are looked up by.
    kMaterial1B = 0x1B,       // a ped (?)
    kMaterialWeapon = 0x1C,
    kMaterial1E = 0x1E,
    kMaterialShot = 0x1F,     // replaced by the material of what was shot
    kMaterial20 = 0x20,
    kNumMaterials = 0x45,

    kClassFlagsCollectable = 0x1001,
    kClassFlagsWeapon = 0x3001,
    kClassIdShot = 0x8001,

    kNoSampleWanted = -2,

    kCheatFunnySounds = 0x20,
};

// Items that are thrown.
enum ThrownType {
    kThrownBottle = 0x16,
    kThrownBrick = 0x3A,
    kThrownCan = 0x5D,
    kThrownSoft = 0x67,
    kThrownGolfBall = 0x8B,
    kThrownCashBundle = 0x8C,
    kThrownPaper = 0x8D,
    kThrownMatchbook = 0x8E,
};

// Values of g_LevelOutcome_006D3830 used here.
enum LevelOutcome {
    kLevelFailed = 0,
    kLevelCompleted = 1,
    kLevelRunning = 5,  // (?)
};

enum MenuSound {
    kMenuMove = 0,
    kMenuToggle = 1,
    kMenuSelect = 2,
    kMenuBack = 3,
};

// One of the samples that a collision plays.
struct CollisionSampleChoice {
    const char* sample;
    int32_t bank;
    uint8_t rest[0x1C];
};
MH2_SIZE(CollisionSampleChoice, 0x24);

extern "C" {
// @abi 0x004B89D0 st0(ecx,s0)
float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position);
// @abi 0x004BDE50 al(s0:b,s1,s2)
uint8_t cAudioManager_ComputeVolume_004BDE50(uint8_t volume, float radius, float distance);
// @abi 0x004D5470 st0(s0)
float GetListenerOcclusion_004D5470(const float* position);
// @abi 0x007D5FB0 al(ecx,s0,s1,s2,s3)
bool cSampleManager_GetSampleInfo_007D5FB0(cSampleManager* self, int32_t bank, const char* name, tSampleInfo* info,
                                           int32_t unused);
// @abi 0x004B2D10 void(ecx)
void cAudioManager_SetupAnimSoundSample_004B2D10(cAudioManager* self);
// @abi 0x004B2F30 void(ecx,s0:b)
void cAudioManager_SetAnimSoundOneShot_004B2F30(cAudioManager* self, uint8_t index);
// @abi 0x004BE4A0 void(s0,s1)
void HandleSignal_004BE4A0(uint32_t* handle, uint32_t value);
// @abi 0x007D3F10 void(ecx)
void cAudioManager_AddSampleToRequestedQueue_007D3F10(cAudioManager* self);
// @abi 0x004B2BA0 void(ecx)
void AnimSound_t_AssignId_004B2BA0(AnimSound_t* self);
// @abi 0x004B2C10 void(ecx)
void AnimSound_t_FreeHandle_004B2C10(AnimSound_t* self);
// @abi 0x004B2C90 eax(ecx,s0)
void* AnimSound_t_CopyFrom_004B2C90(AnimSound_t* self, uint8_t* other);
// @abi 0x0049D770 void(ecx)
void AnimSound_t_AllocHandle_0049D770(AnimSound_t* self);
// @abi 0x004B2B50 void(s0:b)
void AnimSound_t_InitHandlePool_004B2B50(bool force);
// @abi 0x004B3590 void(ecx)
void AnimSoundQueue_t_Reset_004B3590(AnimSoundQueue_t* self);
// @abi 0x00402700 al(s0)
uint8_t ClampTo1_127_00402700(int32_t value);
// @abi 0x0041CEE1 st0(s0:b,s1:b,s2)
float LinearFalloffVolume_0041CEE1(uint8_t volume, uint8_t radius, float distance);
// @abi 0x004E1DB0 eax(ecx)
int32_t CEntity_GetClassId_004E1DB0(CEntity* self);
// @abi 0x004B54D0 void(s0,s1,s2:b,s3:b,s4)
void RaiseCollisionNoise_004B54D0(CEntity* entityA, CEntity* entityB, uint8_t materialA, uint8_t materialB,
                                  float intensity);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(Vec4_t* self, uint8_t* source);
// @abi 0x007D3020 al(ecx,s0,s1,s2,s3)
bool cAudioManager_GetWeaponVsPedSample_007D3020(cAudioManager* self, int32_t* numSamples,
                                                 CollisionSampleChoice* samples, tAudioCollision* collision,
                                                 bool* useOcclusion);
// @abi 0x004B5030 al(s0,s1,s2,s3)
bool cAudioManager_GetShooterVsWorldSample_004B5030(int32_t* numSamples, CollisionSampleChoice* samples,
                                                    tAudioCollision* collision, bool* useOcclusion);
// @abi 0x004B5A50 al(ecx,s0,s1,s2,s3)
bool cAudioManager_GetWeaponVsWorldSample_004B5A50(cAudioManager* self, int32_t* numSamples,
                                                   CollisionSampleChoice* samples, tAudioCollision* collision,
                                                   bool* useOcclusion);
// @abi 0x004B6270 void(ecx,s0)
void cAudioManager_ProcessOneShotCollision_004B6270(cAudioManager* self, tAudioCollision* collision);
// Returns the word at +4, here cDMAudio::isMuted.
// @abi 0x0056A9C0 eax(ecx)
int32_t aGEN_Array_IsAllocated_0056A9C0(cDMAudio* self);
// @abi 0x007D50E0 void(s0,s1:b)
void ShowSubtitleFromTag_007D50E0(const char* tag, uint8_t part);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x004B6F80 void(ecx,s0,s1)
void cAudioManager_CalculateDistance_004B6F80(cAudioManager* self, int32_t* isDone, float distanceSquared);

extern cSampleManager g_SampleManager_006FC2E0;
extern cDMAudio g_DMAudio_00696ED8;
extern uint8_t g_AudioPauseRequested_00696EF0;  // cDMAudio::pauseRequested of the object above
extern int32_t g_LevelOutcome_006D3830;  // LevelOutcome
extern uint8_t g_0076F860;               // the colour ramp is on
extern int32_t g_ActiveCheats_0076BE40;
extern int32_t g_NumBulletImpacts_006EE6D4;  // this frame; no more than 3 are played
extern uint8_t g_MenuSoundCounter_006EE8C9;
}

// Class headers keep these members as raw bytes.
static inline tSound* SampleQueue(cAudioManager* self)
{
    return (tSound*)self->sampleQueue;
}

static inline AnimSoundQueue_t* AnimSounds(cAudioManager* self)
{
    return (AnimSoundQueue_t*)self->animSounds;
}

static inline AnimSound_t* Entries(AnimSoundQueue_t* queue)
{
    return (AnimSound_t*)queue->entries;
}

static inline AnimSound_t* Pending(AnimSoundQueue_t* queue)
{
    return (AnimSound_t*)queue->pending;
}

static inline cAudioCollisionManager* Collisions(cAudioManager* self)
{
    return (cAudioCollisionManager*)self->collisionManager;
}

static inline tAudioCollision* Queue(cAudioCollisionManager* manager)
{
    return (tAudioCollision*)manager->queue;
}

static inline tAudioCollision* Previous(cAudioCollisionManager* manager)
{
    return (tAudioCollision*)manager->previous;
}

static inline tAudioCollision* Current(cAudioCollisionManager* manager)
{
    return (tAudioCollision*)manager->current;
}

static inline void CopyPosition(float* to, const float* from)
{
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    to[3] = from[3];
}

static inline void ClearPosition(float* position)
{
    position[0] = 0.0f;
    position[1] = 0.0f;
    position[2] = 0.0f;
    position[3] = 0.0f;
}

// Whether two collisions are between the same things.
static inline bool SameCollision(const tAudioCollision* a, const tAudioCollision* b)
{
    return a->entity1 == b->entity1 && a->entity2 == b->entity2 && a->surface1 == b->surface1 &&
           a->surface2 == b->surface2;
}

// Copies all but the padding.
static inline void CopyTriangle(ColTriangle_t* to, const ColTriangle_t* from)
{
    to->v0 = from->v0;
    to->v1 = from->v1;
    to->v2 = from->v2;
    to->normal.x = from->normal.x;
    to->normal.y = from->normal.y;
    to->normal.z = from->normal.z;
    to->planeD = from->planeD;
    to->dominantAxis = from->dominantAxis;
}

// The two triangles keep the vertex pointers of the other zone.
// @fn 0x004B1A30 eax(ecx,s0)
extern "C" AmbientZone_t* AmbientZone_t_CopyFrom_004B1A30(AmbientZone_t* self, const AmbientZone_t* other)
{
    for (int32_t i = 0; i < 16; i++) {
        self->vertices[i] = other->vertices[i];
    }
    CopyTriangle(&self->triangleA, &other->triangleA);
    CopyTriangle(&self->triangleB, &other->triangleB);
    self->width = other->width;
    self->fromTrack = other->fromTrack;
    self->toTrack = other->toTrack;
    return self;
}

// ---- Animation sounds ----

// Fills in the queued sample from an animation sound: how loud, how far, how much is in the way.
// Returns 0 when a one-shot cannot be heard or the sample is not in its bank; isAudible is cleared
// when a loop cannot be heard. The counter comes from the sound, not from the argument.
// @fn 0x004B2D50 eax(ecx,s0:b,s1:b,s2)
extern "C" int32_t cAudioManager_ComputeAnimSoundSample_004B2D50(cAudioManager* self, uint8_t index, uint8_t counter,
                                                                 int32_t* isAudible)
{
    (void)counter;
    AnimSound_t* sound = &Entries(AnimSounds(self))[index];
    tSound* sample = SampleQueue(self);

    *isAudible = 1;
    float distance = (float)sqrt(cAudioManager_GetDistanceSquared_004B89D0(self, sound->position));
    uint8_t emittingVolume = sound->volume;
    float radius = (float)sound->radius;
    int32_t volume = cAudioManager_ComputeVolume_004BDE50(emittingVolume, radius, distance);
    if (volume <= 0) {
        if (sound->flags & kSoundOneShot) {
            return 0;
        }
        *isAudible = 0;
    }

    float occlusion = GetListenerOcclusion_004D5470(sound->position);
    sample->occlusionSteps = 10;
    sample->occlusion = occlusion;
    volume = (int32_t)((double)occlusion * volume);
    sample->counter = sound->counter;
    sample->bankIndex = (uint8_t)sound->bank;

    tSampleInfo info;
    if (!cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, (uint8_t)sound->bank, sound->sampleName,
                                               &info, 1)) {
        return 0;
    }
    sample->pitch = 0.0f;
    sample->sampleIndex = info.index;
    sample->distance = distance;
    sample->volume = (uint8_t)volume;
    sample->radius = radius;
    sample->emittingVolume = emittingVolume;
    CopyPosition(sample->position, sound->position);
    sample->requireReflection = 0;
    return 1;
}

// Plays a one-shot in the frame after it was started, unless its entity says otherwise.
// @fn 0x007D2BD0 void(ecx,s0:b)
extern "C" void cAudioManager_ProcessAnimSoundOneShot_007D2BD0(cAudioManager* self, uint8_t index)
{
    AnimSound_t* sound = &Entries(AnimSounds(self))[index];
    if (sound->flags & kSoundQueued) {
        return;
    }
    if (!(sound->flags & kSoundWaited)) {
        sound->flags |= kSoundWaited;
        sound->framesPlayed = 1;
        return;
    }

    uint8_t status = AT(uint8_t, sound->entity, 0x12C + sound->entityStatusIndex);
    if (status == 1) {
        return;
    }
    if (status == 3) {
        sound->stopRequested = 1;
        return;
    }

    uint8_t counter = sound->counter;
    sound->flags |= kSoundQueued;
    int32_t isAudible = 0;
    cAudioManager_SetupAnimSoundSample_004B2D10(self);
    if (cAudioManager_ComputeAnimSoundSample_004B2D50(self, index, counter, &isAudible) == 0) {
        HandleSignal_004BE4A0((uint32_t*)sound->handle, kHandleFinished);
        return;
    }
    cAudioManager_SetAnimSoundOneShot_004B2F30(self, index);
    cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
}

// Adds the pending sound to the queue. When there is no room it takes the place of the quietest new
// sound, unless that is louder than the pending one. Returns the sound's id, 0 when it was dropped.
// @fn 0x004B3090 eax(ecx)
extern "C" int32_t AnimSoundQueue_t_CommitPending_004B3090(AnimSoundQueue_t* self)
{
    uint8_t numPlaying = self->numPlaying;
    if (numPlaying >= kNumAnimSounds) {
        return 0;
    }

    AnimSound_t* pending = Pending(self);
    bool isAppended = true;
    uint8_t index = (uint8_t)(self->numNew + numPlaying);
    if (index >= kNumAnimSounds) {
        index = kNoIndex;
        float lowestVolume = 999999.875f;
        for (uint8_t i = numPlaying; i < kNumAnimSounds; i++) {
            if (lowestVolume > Entries(self)[i].estimatedVolume) {
                lowestVolume = Entries(self)[i].estimatedVolume;
                index = i;
            }
        }
        if (index == kNoIndex || Entries(self)[index].estimatedVolume > pending->estimatedVolume) {
            return 0;
        }
        isAppended = false;
    }

    AnimSound_t_AssignId_004B2BA0(pending);
    AnimSound_t* sound = &Entries(self)[index];
    if (!isAppended) {
        AnimSound_t_FreeHandle_004B2C10(sound);
    }
    AnimSound_t_CopyFrom_004B2C90(sound, (uint8_t*)pending);
    AnimSound_t_AllocHandle_0049D770(sound);
    if (isAppended) {
        self->numNew += 1;
    }
    return pending->id;
}

// Starts a sound that belongs to something: userData is kept with it. The volume is added to the
// sample's own; a radius of -1 means the sample's own. Returns the sound's id, or 0.
// @fn 0x004B3220 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t cAudioManager_SetupAnimSoundWithSource_004B3220(cAudioManager* self, const float* position,
                                                                   int32_t bank, char* sampleName, int32_t volume,
                                                                   int32_t userData, int32_t radius)
{
    if (bank >= kNumSampleBanks) {
        return 0;
    }
    tSampleInfo info;
    cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, bank, sampleName, &info, 1);
    volume += info.volume;
    if (radius == kFromSampleInfo) {
        radius = info.radius;
    }
    uint8_t clampedVolume = ClampTo1_127_00402700(volume);
    int8_t clampedRadius = (int8_t)ClampTo1_127_00402700(radius);

    float soundPosition[4];
    CopyPosition(soundPosition, position);
    float distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(self, soundPosition);
    AnimSound_t* pending = Pending(AnimSounds(self));
    if (distanceSquared > (float)(clampedRadius * clampedRadius) && (pending->flags & kSoundOneShot)) {
        return 0;
    }

    pending->sampleName = sampleName;
    pending->bank = bank;
    CopyPosition(pending->position, soundPosition);
    pending->volume = clampedVolume;
    pending->userData = userData;
    pending->radius = clampedRadius;
    float distance = (float)sqrt(distanceSquared);
    pending->estimatedVolume = LinearFalloffVolume_0041CEE1(clampedVolume, (uint8_t)clampedRadius, distance);
    return AnimSoundQueue_t_CommitPending_004B3090(AnimSounds(self));
}

// Starts a sound at a place. A volume or radius of -1 means the sample's own.
// Returns the sound's id, or 0.
// @fn 0x004B33D0 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t cAudioManager_SetupAnimSound_004B33D0(cAudioManager* self, const float* position, int32_t bank,
                                                         char* sampleName, int32_t volume, int32_t radius)
{
    if (bank >= kNumSampleBanks) {
        return 0;
    }
    tSampleInfo info;
    if (volume == kFromSampleInfo || radius == kFromSampleInfo) {
        cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, bank, sampleName, &info, 1);
    }
    if (volume == kFromSampleInfo) {
        volume = info.volume;
    }
    if (radius == kFromSampleInfo) {
        radius = info.radius;
    }
    uint8_t clampedVolume = ClampTo1_127_00402700(volume);
    int8_t clampedRadius = (int8_t)ClampTo1_127_00402700(radius);

    float soundPosition[4];
    CopyPosition(soundPosition, position);
    float distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(self, soundPosition);
    AnimSound_t* pending = Pending(AnimSounds(self));
    if (distanceSquared > (float)(clampedRadius * clampedRadius) && (pending->flags & kSoundOneShot)) {
        return 0;
    }

    pending->sampleName = sampleName;
    pending->bank = bank;
    CopyPosition(pending->position, soundPosition);
    pending->volume = clampedVolume;
    pending->radius = clampedRadius;
    float distance = (float)sqrt(distanceSquared);
    pending->estimatedVolume = LinearFalloffVolume_0041CEE1(clampedVolume, (uint8_t)clampedRadius, distance);
    return AnimSoundQueue_t_CommitPending_004B3090(AnimSounds(self));
}

// Tells everyone who holds a handle that the sound is over, then empties the queue.
// @fn 0x007D2E30 void(ecx)
extern "C" void AnimSoundQueue_t_StopAll_007D2E30(AnimSoundQueue_t* self)
{
    uint8_t numSounds = (uint8_t)(self->numNew + self->numPlaying);
    if (numSounds == 0) {
        return;
    }

    // One-shots that were already handed over signal their own end.
    const uint8_t kHandedOver = kSoundOneShot | kSoundStarted | kSoundQueued;
    uint8_t i = 0;
    for (; i < self->numPlaying; i++) {
        AnimSound_t* sound = &Entries(self)[i];
        if ((sound->flags & kHandedOver) != kHandedOver) {
            HandleSignal_004BE4A0((uint32_t*)sound->handle, kHandleFinished);
        }
    }
    for (; i < numSounds; i++) {
        AnimSound_t_FreeHandle_004B2C10(&Entries(self)[i]);
        self->numNew -= 1;
    }
    AnimSoundQueue_t_Reset_004B3590(self);
    AnimSound_t_InitHandlePool_004B2B50(true);
}

// ---- Collision sounds ----

// Adds the current collision to the queue, whose order is kept sorted from near to far. One that is
// already there only gets the higher intensity; when the queue is full the farthest makes room.
// The original's bug: the place that is reused serves as the number of sorted entries as well, so
// with a full queue only that many are searched, and the last one can stay in the order twice.
// @fn 0x004B4070 void(ecx)
extern "C" void cAudioCollisionManager_AddCollisionToRequestedQueue_004B4070(cAudioCollisionManager* self)
{
    tAudioCollision* current = Current(self);
    for (uint8_t i = 0; i < self->count; i++) {
        tAudioCollision* queued = &Queue(self)[i];
        if (SameCollision(queued, current)) {
            if (queued->intensity1 < current->intensity1) {
                queued->intensity1 = current->intensity1;
            }
            return;
        }
    }

    uint8_t index = self->count;
    if (index < kNumCollisions) {
        self->count = (uint8_t)(index + 1);
    } else {
        index = self->order[kNumCollisions - 1];
        if (Queue(self)[index].distanceSquared <= current->distanceSquared) {
            return;
        }
    }

    tAudioCollision* added = &Queue(self)[index];
    *added = *current;

    uint8_t place = 0;
    while (place < index) {
        if (added->distanceSquared < Queue(self)[self->order[place]].distanceSquared) {
            memmove(&self->order[place + 1], &self->order[place], kNumCollisions - 1 - place);
            break;
        }
        place++;
    }
    self->order[place] = index;
}

static inline bool ChooseSample(int32_t* numSamples, CollisionSampleChoice* choice, const char* sample, int32_t bank)
{
    choice->sample = sample;
    choice->bank = bank;
    *numSamples += 1;
    return true;
}

// The sample of a thrown item that hits the world; false when the item has none.
// @fn 0x004B4430 al(s0,s1,s2,s3,s4)
extern "C" bool cAudioManager_GetThrownVsWorldSample_004B4430(int32_t* numSamples, CollisionSampleChoice* samples,
                                                              tAudioCollision* collision, bool* useOcclusion,
                                                              int32_t itemType)
{
    (void)collision;
    (void)useOcclusion;
    if (g_ActiveCheats_0076BE40 == kCheatFunnySounds) {
        switch (itemType) {
        case kThrownBottle:
        case kThrownBrick:
        case kThrownCan:
        case kThrownSoft:
        case kThrownGolfBall:
        case kThrownCashBundle:
        case kThrownPaper:
        case kThrownMatchbook:
            return ChooseSample(numSamples, samples, "DUCKY", kBankEnvironment);
        }
        return false;
    }

    switch (itemType) {
    case kThrownBottle:
        return ChooseSample(numSamples, samples, "BOTTLE_THROWER_COLLISION", kBankWeapon);
    case kThrownBrick:
        return ChooseSample(numSamples, samples, "BRICK_THROWER_COLLISION", kBankWeapon);
    case kThrownCan:
        return ChooseSample(numSamples, samples, "CAN_THROWER_COLLISION", kBankWeapon);
    case kThrownSoft:
        return ChooseSample(numSamples, samples, "SOFT", kBankSoft);
    case kThrownGolfBall:
        return ChooseSample(numSamples, samples, "GOLFBALL_THROWER_COLLISION", kBankWeapon);
    case kThrownCashBundle:
        return ChooseSample(numSamples, samples, "CASH_BUNDLE_THROWER_COLLISION", kBankWeapon);
    case kThrownPaper:
        return ChooseSample(numSamples, samples, "PAPER", kBankSoft);
    case kThrownMatchbook:
        return ChooseSample(numSamples, samples, "MATCHBOOK", kBankSoft);
    }
    return false;
}

// Whether the entity is an item (of the given kind) that nobody holds.
static inline bool IsLooseItem(CEntity* entity, uint32_t classFlags)
{
    return (entity->classFlags & classFlags) == classFlags && ((CCollectable*)entity)->owner == nullptr;
}

// If the entity is a flying shot, goes on to the entity that it hit and takes that one's material.
static inline bool ResolveShot(CEntity*& entity, uint8_t& material)
{
    if (material != kMaterialShot || entity == nullptr || CEntity_GetClassId_004E1DB0(entity) != kClassIdShot) {
        return false;
    }
    entity = (CEntity*)((CProjectileShot*)((CShotEntity*)entity)->shot)->hitEntity;
    material = (uint8_t)((CTypeData*)entity->typeData)->material;
    return true;
}

// Reports that two things hit each other: the hunters may hear it, and it is queued to be played
// when it is loud enough and within 60 metres.
// @fn 0x004B5590 void(ecx,s0,s1,s2,s3:b,s4:b,s5,s6)
extern "C" void cAudioManager_ReportCollision_004B5590(cAudioManager* self, const float* position, CEntity* entity1,
                                                       CEntity* entity2, uint8_t surface1, uint8_t surface2,
                                                       float intensity1, float intensity2)
{
    if (surface1 >= kNumMaterials || surface2 >= kNumMaterials) {
        return;
    }
    if (entity1 != nullptr && IsLooseItem(entity1, kClassFlagsCollectable)) {
        return;
    }
    if (entity2 != nullptr && IsLooseItem(entity2, kClassFlagsCollectable)) {
        return;
    }

    CEntity* hitter = entity1;
    CEntity* target = entity2;
    if (!ResolveShot(hitter, surface1)) {
        ResolveShot(target, surface2);
    }
    RaiseCollisionNoise_004B54D0(entity1, entity2, surface1, surface2, intensity1);

    if (self->isInitialised == 0 || self->collisionEntity < 0 || self->isPaused != 0 || 0.01f > intensity1) {
        return;
    }
    float distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(self, position);
    if (distanceSquared < 3600.0f) {
        tAudioCollision* current = Current(Collisions(self));
        current->intensity1 = intensity1;
        current->surface2 = surface2;
        current->intensity2 = intensity2;
        current->entity1 = hitter;
        current->entity2 = target;
        current->surface1 = surface1;
        Vec4_t_Set_00414BF0((Vec4_t*)current->position, (uint8_t*)position);
        current->distanceSquared = distanceSquared;
        cAudioCollisionManager_AddCollisionToRequestedQueue_004B4070(Collisions(self));
    }
}

static inline uint32_t MaterialPair(uint32_t high, uint32_t low)
{
    return (high << 16) + low;
}

// Chooses the samples of a collision, looked at with the lower material first. Returns false when
// there are none; numSamples is then -2 if a weapon that nobody holds was involved.
// @fn 0x004B60E0 al(ecx,s0,s1,s2,s3)
extern "C" bool cAudioManager_GetCollisionSamples_004B60E0(cAudioManager* self, int32_t* numSamples,
                                                           CollisionSampleChoice* samples,
                                                           const tAudioCollision* collision, bool* useOcclusion)
{
    uint8_t surface1 = collision->surface1;
    uint8_t surface2 = collision->surface2;
    CEntity* entity1 = (CEntity*)collision->entity1;
    CEntity* entity2 = (CEntity*)collision->entity2;

    tAudioCollision sorted = *collision;
    *useOcclusion = true;
    uint32_t pair;
    if (surface1 > surface2) {
        pair = MaterialPair(surface1, surface2);
        sorted.entity1 = entity2;
        sorted.entity2 = entity1;
        sorted.surface1 = surface2;
        sorted.surface2 = surface1;
    } else {
        pair = MaterialPair(surface2, surface1);
    }

    if (pair == MaterialPair(kMaterialShot, kMaterial1B) || pair == MaterialPair(kMaterialWeapon, kMaterial1B) ||
        pair == MaterialPair(kMaterial1E, kMaterial1B) || pair == MaterialPair(kMaterial20, kMaterial1B)) {
        if (cAudioManager_GetWeaponVsPedSample_007D3020(self, numSamples, samples, &sorted, useOcclusion)) {
            return true;
        }
    }

    CEntity* weapon = nullptr;
    if (surface1 == kMaterialWeapon) {
        weapon = entity1;
    } else if (surface2 == kMaterialWeapon) {
        weapon = entity2;
    }
    if ((surface1 == kMaterialWeapon || surface2 == kMaterialWeapon) && IsLooseItem(weapon, kClassFlagsWeapon)) {
        *numSamples = kNoSampleWanted;
        return false;
    }

    if (cAudioManager_GetShooterVsWorldSample_004B5030(numSamples, samples, &sorted, useOcclusion)) {
        return true;
    }
    return cAudioManager_GetWeaponVsWorldSample_004B5A50(self, numSamples, samples, &sorted, useOcclusion);
}

// Plays the queued collisions that were not there in the frame before, and remembers all of them.
// The original's bug: a place given to a new collision is not marked as taken, so all new ones of a
// frame go to the same place and only the last is remembered.
// @fn 0x004B6690 void(ecx)
extern "C" void cAudioManager_ServiceCollisions_004B6690(cAudioManager* self)
{
    cAudioCollisionManager* collisions = Collisions(self);
    tAudioCollision* queue = Queue(collisions);
    tAudioCollision* previous = Previous(collisions);

    g_NumBulletImpacts_006EE6D4 = 0;
    SampleQueue(self)->entityIndex = self->collisionEntity;

    int32_t isPreviousKept[kNumCollisions] = {};
    int32_t isContinued[kNumCollisions] = {};
    for (uint8_t i = 0; i < collisions->count; i++) {
        uint8_t index = collisions->order[i];
        for (uint8_t j = 0; j < kNumCollisions; j++) {
            if (SameCollision(&queue[index], &previous[j])) {
                isPreviousKept[j] = 1;
                previous[j].hitCount += 1;
                isContinued[index] = 1;
                queue[index].hitCount = previous[j].hitCount;
                break;
            }
        }
    }

    for (int32_t i = 0; i < kNumCollisions; i++) {
        if (isPreviousKept[i] == 0) {
            tAudioCollision* ended = &previous[i];  // position[3] and hitCount stay as they are
            ended->intensity2 = 0.0f;
            ended->entity1 = nullptr;
            ended->intensity1 = 0.0f;
            ended->entity2 = nullptr;
            ended->position[0] = 0.0f;
            ended->surface1 = 0;
            ended->position[1] = 0.0f;
            ended->surface2 = 0;
            ended->position[2] = 0.0f;
            ended->distanceSquared = 0.0f;
        }
    }

    for (uint8_t i = 0; i < collisions->count; i++) {
        uint8_t index = collisions->order[i];
        if (isContinued[index] != 0) {
            continue;
        }
        for (uint8_t j = 0; j < kNumCollisions; j++) {
            if (isPreviousKept[j] == 0) {
                previous[j].hitCount = 1;
                previous[j].entity1 = queue[index].entity1;
                previous[j].entity2 = queue[index].entity2;
                previous[j].surface1 = queue[index].surface1;
                previous[j].surface2 = queue[index].surface2;
                break;
            }
        }
        cAudioManager_ProcessOneShotCollision_004B6270(self, &queue[index]);
    }

    for (int32_t i = 0; i < kNumCollisions; i++) {
        collisions->order[i] = kNumCollisions;
    }
    collisions->count = 0;
}

// ---- Surroundings ----

// How much a probe counts for one ear: least when it points to it at 180 degrees, most at 0.
static inline float ProbeWeight(float angle)
{
    float wrapped = (float)fmod(angle, 360.0);
    double offset = (double)wrapped / 180.0 - 1.0;
    if (0.0 > offset) {
        offset = -offset;
    }
    return (float)(offset * 0.8f + 0.1f);
}

// Works out how enclosed the listener is at each ear: 1 with something near on all sides, less for
// every probe that finds nothing near, 0 without a ceiling above. (So "openness" is the wrong way round.)
// @fn 0x004B6FB0 void(ecx)
extern "C" void cAudioManager_ComputeOpenness_004B6FB0(cAudioManager* self)
{
    if (self->ceilingDistance == 0.0f) {
        self->opennessLeft = 0.0f;
        self->opennessRight = 0.0f;
        return;
    }

    self->opennessLeft = 1.0f;
    self->opennessRight = 1.0f;
    // Four rows of 20 distances, one for every 18 degrees; 0 means no hit.
    const float* probes = self->probeDistances;
    const float* thirdRow = &AT(float, self, 0xA56C);
    const float* fourthRow = &AT(float, self, 0xA5BC);
    for (int32_t i = 0; i < kNumProbes; i++) {
        if (!(5.0f < probes[i]) && probes[i] != 0.0f) {
            continue;
        }
        if (thirdRow[i] != 0.0f && (probes[i] != 0.0f || fourthRow[i] != 0.0f)) {
            continue;
        }
        float angle = (float)(180.0 * i / 10.0);
        float leftWeight = ProbeWeight((float)(angle + 90.0));
        float rightWeight = ProbeWeight((float)(angle + 270.0));
        self->opennessLeft = (float)(self->opennessLeft - leftWeight * 3.0 / 10.0);
        self->opennessRight = (float)(self->opennessRight - rightWeight * 3.0 / 10.0);
    }
    if (0.0f > self->opennessLeft) {
        self->opennessLeft = 0.0f;
    }
    if (0.0f > self->opennessRight) {
        self->opennessRight = 0.0f;
    }
}

// ---- Miscellaneous sounds ----

// Keeps the white noise loop going; it is only heard while the colour ramp is on.
// @fn 0x004B78F0 void(ecx)
extern "C" void cAudioManager_ProcessWhiteNoise_004B78F0(cAudioManager* self)
{
    tSound* sample = SampleQueue(self);
    tSampleInfo info;
    sample->entityIndex = self->miscEntity;
    sample->bankIndex = kBankEnvironment;
    cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, kBankEnvironment, "WHITE_NOISE_LP", &info, 1);
    sample->counter = kWhiteNoiseCounter;
    sample->sampleIndex = info.index;
    sample->releasingVolumeModifier = 0;

    int32_t outcome = g_LevelOutcome_006D3830;
    if (g_AudioPauseRequested_00696EF0 == 0 && (outcome == kLevelRunning || outcome == kLevelFailed || outcome == kLevelCompleted) &&
        g_0076F860 != 0 && aGEN_Array_IsAllocated_0056A9C0(&g_DMAudio_00696ED8) == 0) {
        sample->loopCount = 0;
        sample->volume = 127;
        self->whiteNoiseOn = 1;
        if (g_LevelOutcome_006D3830 == kLevelFailed) {
            self->ambientStreamsPlaying = 1;
        }
    } else {
        sample->loopCount = 0;
        sample->volume = 0;
        self->whiteNoiseOn = 0;
    }

    sample->pitch = 0.0f;
    ClearPosition(sample->position);
    sample->distance = 0.0f;
    sample->emittingVolume = sample->volume;
    sample->is2D = 1;
    sample->angle = 0;
    sample->radius = (float)info.radius;
    AT(uint8_t, sample, 0x64) = 0;
    sample->reflectionDelay = 0;
    sample->speedMultiplier = 0.0f;
    sample->requireReflection = 0;
    sample->releasingSound = 0;
    sample->occlusion = -1.0f;
    sample->releaseTimer = 4;
    sample->handle = nullptr;
    sample->reverb = 0;
    sample->occlusionSteps = kNoOcclusionSteps;
    sample->fixedChannel = 0;
    cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
}

// Plays a sample once without a place in the world; angle is where it comes from, 0 for the middle.
// @fn 0x004B7BA0 void(ecx,s0:b,s1,s2,s3)
extern "C" void cAudioManager_PlayFrontendSample_004B7BA0(cAudioManager* self, uint8_t counter, int32_t bank,
                                                          const char* sampleName, int32_t angle)
{
    tSound* sample = SampleQueue(self);
    tSampleInfo info;
    cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, bank, sampleName, &info, 1);
    sample->pitch = 0.0f;
    sample->speedMultiplier = 0.0f;
    sample->entityIndex = self->frontEndEntity;
    sample->sampleIndex = info.index;
    sample->volume = info.volume;
    sample->emittingVolume = info.volume;
    sample->counter = counter;
    sample->radius = (float)info.radius;
    sample->loopEnd = -1;
    sample->occlusionSteps = kNoOcclusionSteps;
    sample->occlusion = -1.0f;
    sample->bankIndex = (uint8_t)bank;
    sample->is2D = 1;
    sample->releasingVolumeModifier = 0;
    sample->loopCount = 1;
    sample->loopStart = 0;
    sample->reverb = 0;
    sample->releasingSound = 1;
    sample->handle = nullptr;
    sample->reflectionDelay = 0;
    sample->requireReflection = 0;
    sample->angle = angle;
    AT(uint8_t, sample, 0x64) = 0;
    cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
}

// Plays the mission's sample and shows the subtitle that goes with it.
// @fn 0x004B8410 void(ecx)
extern "C" void cAudioManager_QueueMissionSample_004B8410(cAudioManager* self)
{
    tSound* sample = SampleQueue(self);
    sample->speedMultiplier = 0.0f;
    sample->pitch = 0.0f;
    sample->distance = 0.0f;
    sample->sampleIndex = self->missionSample;
    sample->entityIndex = self->scriptSoundEntity;
    sample->angle = 0;
    sample->radius = (float)self->missionSampleRadius;
    sample->releasingVolumeModifier = 0;
    sample->reverb = 0;
    sample->reflectionDelay = 0;
    sample->counter = kMissionCounter;
    sample->is2D = 1;
    sample->volume = 100;
    sample->emittingVolume = 100;
    CopyPosition(sample->position, self->missionSamplePosition);
    sample->loopEnd = -1;
    sample->occlusionSteps = kNoOcclusionSteps;
    sample->occlusion = -1.0f;
    sample->requireReflection = 0;
    sample->bankIndex = kBankMission;
    sample->loopCount = 1;
    sample->loopStart = 0;
    sample->releasingSound = 1;
    sample->releaseTimer = 0;
    sample->handle = &self->missionSampleHandle;
    cAudioManager_AddSampleToRequestedQueue_007D3F10(self);

    const char* subtitleTag = &AT(char, self, 0x9760);
    if (subtitleTag[0] != '\0') {
        uint8_t firstSample = (uint8_t)AT(int32_t, self, 0x9750);  // of the run that shares the tag
        ShowSubtitleFromTag_007D50E0(subtitleTag, (uint8_t)((uint8_t)self->missionSample - firstSample));
    }
}

static inline void SetPair(float* pair, float first, float second)
{
    pair[0] = first;
    pair[1] = second;
}

// Sets the two multipliers of one kind of footstep; other names are ignored.
// @fn 0x004B86F0 void(ecx,s0,s1,s2)
extern "C" void cAudioManager_SetFootstepMultiplier_004B86F0(cAudioManager* self, String_t* name, float first,
                                                             float second)
{
    if (String_t_Equals_005FDA80(name, "SNEAK")) {
        SetPair(self->sneakMultipliers, first, second);
    } else if (String_t_Equals_005FDA80(name, "WALK")) {
        SetPair(self->walkMultipliers, first, second);
    } else if (String_t_Equals_005FDA80(name, "RUN")) {
        SetPair(self->runMultipliers, first, second);
    } else if (String_t_Equals_005FDA80(name, "SKID")) {
        SetPair(self->skidMultipliers, first, second);
    } else if (String_t_Equals_005FDA80(name, "LAND")) {
        SetPair(self->landMultipliers, first, second);
    }
}

// Plays the explosions that were reported, and empties their places.
// @fn 0x004B9A10 void(ecx)
extern "C" void cAudioManager_ProcessExplosions_004B9A10(cAudioManager* self)
{
    tSound* sample = SampleQueue(self);
    for (int32_t i = 0; i < kNumExplosions; i++) {
        float* position = &self->explosionPositions[i * 4];
        if (position[1] == -1000.0f) {
            continue;
        }
        int32_t isDone = 0;
        cAudioManager_CalculateDistance_004B6F80(self, &isDone,
                                                 cAudioManager_GetDistanceSquared_004B89D0(self, position));

        tSampleInfo info;
        sample->bankIndex = kBankExplosion;
        bool hasSample =
            cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, kBankExplosion, "EXP_CAR", &info, 0);
        if (!hasSample) {
            hasSample = cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, sample->bankIndex, "EXP_BAR",
                                                              &info, 0);
        }
        sample->counter = (uint16_t)(i * 5);
        sample->sampleIndex = info.index;
        sample->releasingVolumeModifier = 0;
        uint8_t volume = cAudioManager_ComputeVolume_004BDE50(info.volume, (float)info.radius, sample->distance);
        double wholeVolume = floor((double)volume);
        sample->reflectionDelay = 0;
        sample->angle = 0;
        sample->volume = (uint8_t)(int32_t)wholeVolume;
        if (!hasSample) {
            continue;
        }

        sample->pitch = 0.0f;
        sample->entityIndex = self->miscEntity;
        CopyPosition(sample->position, position);
        sample->handle = &self->explosionHandles[i];
        sample->reverb = 1;
        sample->loopCount = 1;
        sample->radius = (float)info.radius;
        sample->is2D = 0;
        sample->speedMultiplier = 0.0f;
        AT(uint8_t, sample, 0x64) = 0;
        sample->reflectionDelay = 0;
        sample->occlusion = -1.0f;
        sample->requireReflection = 0;
        sample->releasingSound = 0;
        sample->releaseTimer = 0;
        sample->emittingVolume = info.volume;
        sample->loopStart = 0;
        sample->loopEnd = -1;
        sample->occlusionSteps = kNoOcclusionSteps;
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
        position[1] = -1000.0f;
    }
}

// Plays a menu sound; select and back have a sample for each side.
// @fn 0x004B9C50 void(ecx,s0:w)
extern "C" void cAudioManager_PlayMenuSound_004B9C50(cAudioManager* self, uint16_t sound)
{
    const int32_t angles[2] = {270, 90};
    for (int32_t side = 0; side < 2; side++) {
        g_MenuSoundCounter_006EE8C9 += 1;
        if (g_MenuSoundCounter_006EE8C9 > 9) {
            g_MenuSoundCounter_006EE8C9 = 0;
        }
        uint8_t counter = g_MenuSoundCounter_006EE8C9;

        const char* sampleName;
        switch (sound) {
        case kMenuMove:
            cAudioManager_PlayFrontendSample_004B7BA0(self, counter, kBankFrontend, "MOVE_MENU", 0);
            return;
        case kMenuToggle:
            cAudioManager_PlayFrontendSample_004B7BA0(self, counter, kBankFrontend, "TOGGLE", 0);
            return;
        case kMenuSelect:
            sampleName = side == 0 ? "SELECT_LEFT" : "SELECT_RIGHT";
            break;
        case kMenuBack:
            sampleName = side == 0 ? "BACK_LEFT" : "BACK_RIGHT";
            break;
        default:
            return;
        }
        cAudioManager_PlayFrontendSample_004B7BA0(self, counter, kBankFrontend, sampleName, angles[side]);
    }
}
