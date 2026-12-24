// The audio manager's helpers: choosing samples for weapons, doors and collisions, the queue of
// animation sounds, ped speech streams, and the zones that pick a level's ambient stream.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AmbientStreamManager_t.h"
#include "mh2/classes/AmbientZone_t.h"
#include "mh2/classes/AnimSoundQueue_t.h"
#include "mh2/classes/AnimSound_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/MusicSettings_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/tAudioEntity.h"
#include "mh2/classes/tSound.h"

enum {
    kNumAudioEntities = 230,
    kEntityNone = -5,
    kSampleNone = 0x35E3,

    kNumAnimSounds = 30,
    kNumAmbientZones = 40,
    kTrackNone = -1,
    kFirstAmbientTrack = 5,
    kNumAmbientTracks = 3,

    kFirstSpeechContext = 0x27,
    kNumSpeechContexts = 59,
    kNumSpeechContextSettings = 60,  // entry 0 is never looked up
    kContextWalkBreath = 0x21,
    kNoSpeechChannel = -1,
    kStreamStop = 0x08,  // vtable offset

    kFrontendInGame = 2,
    kCheatFunnySounds = 0x20,

    // Flags of animation sounds.
    kSoundOneShot = 0x02,
    kSoundStarted = 0x04,

    // Sample banks of collision sounds.
    kBankMaterial = 4,
    kBankEnvironment = 5,
    kBankWeapon = 7,

    kAiSoundDoorHitLimit = 0x1C,
    kAiSoundDoorSlideClosed = 0x1F,
};

// Item types, named after the samples they play.
enum WeaponType {
    kWeapon6Shooter = 0x28,
    kWeaponGlock = 0x29,
    kWeapon2B = 0x2B,  // has the Glock's sounds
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
    kWeapon6E = 0x6E,
    kWeaponFlareGun = 0x7F,
    kWeapon82 = 0x82,
    kWeaponCrossbow = 0x83,
};

enum Material {
    kMaterialNone = 0,
    kMaterialStone = 1,
    kMaterialMetal = 3,
    kMaterialCar = 7,
    kMaterialWireMesh = 8,
    kMaterialMetalHard = 0x15,
    kMaterialSmallShutter = 0x27,
    kMaterialLargeShutter = 0x28,
    kMaterialCageShutter = 0x29,
    kMaterialThickMetalPlate = 0x2A,
    kMaterialMetalPole = 0x2B,
    kMaterialMetalContainer = 0x2C,
    kMaterialIronBarDoor = 0x3E,
    kNumMaterials = 0x45,
};

enum DoorMaterialClass {
    kDoorWood = 0,
    kDoorMetal = 1,
    kDoorHeavyMetal = 2,
    kDoorWire = 3,
    kDoorIronBar = 4,
};

// One of the samples that a collision plays.
struct CollisionSampleChoice {
    const char* sample;
    int32_t bank;
    int32_t material;
    float volumeScale;
    float volumeVariation;  // (?)
    float pitchVariation;   // (?)
    float unk_18;
    uint8_t reverb;
    uint8_t unk_1D[3];
    float materialVolume;
};
MH2_SIZE(CollisionSampleChoice, 0x24);

extern "C" {
// @abi 0x0058A0E0 void(ecx,s0)
void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, word_t priority);
// @abi 0x004C6350 void(ecx,s0)
void cMusicManager_StartAmbientTrack_004C6350(cMusicManager* self, int32_t track);
// @abi 0x004B2000 void(s0,s1,s2,s3,s4)
void CopyConstructArray_004B2000(uint8_t* dest, uint8_t* source, int32_t stride, int32_t count, void* copyConstructor);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
void* Vec4Zero_00414A50(void* self);
void* Vec4_t_Set_00414BF0(void* self, uint8_t* source);
void* ColTriangle_t_Constructor_004DE9F0(ColTriangle_t* self);
// @abi 0x004C8380 eax(ecx)
MusicSettings_t* MusicSettings_t_Construct_004C8380(MusicSettings_t* self);
void Sub_00635AB0();
// @abi 0x004BE460 void(s0)
void HandleInit_004BE460(uint32_t* handle);
// @abi 0x004BE4A0 void(s0,s1)
void HandleSignal_004BE4A0(uint32_t* handle, uint32_t value);
// Returns 0 when a one-shot cannot be heard or the sample is missing; isAudible is cleared when a loop cannot.
// @abi 0x004B2D50 eax(ecx,s0:b,s1:b,s2)
int32_t cAudioManager_ComputeAnimSoundSample_004B2D50(cAudioManager* self, uint8_t index, uint8_t counter,
                                                      int32_t* isAudible);
// @abi 0x004B2F30 void(ecx,s0:b)
void cAudioManager_SetAnimSoundOneShot_004B2F30(cAudioManager* self, uint8_t index);
// @abi 0x004B2F00 void(ecx,s0:b)
void cAudioManager_SetSampleLooping_004B2F00(cAudioManager* self, uint8_t index);
// @abi 0x007D3F10 void(ecx)
void cAudioManager_AddSampleToRequestedQueue_007D3F10(cAudioManager* self);
// @abi 0x004B3050 eax(ecx)
word_t AnimSound_t_Reset_004B3050(AnimSound_t* self);
// @abi 0x00420776 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayEnvSoundAtPosition_00420776(const float* position, int32_t bank, const char* sample, int32_t volume,
                                                 int32_t radius);
// @abi 0x004B46A0 al(s0,s1,s2,s3,s4,s5:b)
bool cAudioManager_GetMeleeVsPedSample_004B46A0(int32_t* numSamples, CollisionSampleChoice* samples, void* collision,
                                                word_t unused, int32_t weapon, bool blocked);
// @abi 0x004F6390 eax(ecx)
void* CCharacter_GetGroundTriangle_004F6390(CCharacter* self);
// @abi 0x005BC720 ax(s0,s1,s2)
int16_t MaterialManager_t_GetTriangleMaterial_005BC720(void* levelSector, void* worldSector, void* triangle);
float Sub_005BC540(MaterialType_t* self);
float Sub_005BC550(MaterialType_t* self);
float RemapClamped_004B5400(float value, float low, float high, float range);
// @abi 0x004BF3F0 void(ecx,s0)
void cAudioManager_DestroyEntity_004BF3F0(cAudioManager* self, uint32_t index);
word_t SaveProfile_t_GetSoundType_00547DB0();
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t unused);
word_t GetSfxVolume_00547D90();
word_t GetMusicVolume_00547DA0();
// @abi 0x004C5420 void(s0:b)
void cDMAudio_SetEffectsMasterVolume_004C5420(uint8_t volume);
// @abi 0x004C5440 void(s0:b)
void cDMAudio_SetMusicMasterVolume_004C5440(uint8_t volume);
// The ped's speech channel, or -1.
// @abi 0x004F9360 eax(ecx)
int32_t CPed_GetSpeechChannel_004F9360(CPed* self);
// @abi 0x004F9370 void(ecx,s0)
void CPed_SetSpeechChannel_004F9370(CPed* self, int32_t channel);
// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x004CB3A0 void(ecx,s0)
void cSpeechManager_ReleaseChannel_004CB3A0(cSpeechManager* self, int32_t channel);
// @abi 0x007D6EF0 eax(ecx)
int32_t cSpeechManager_ReserveChannel_007D6EF0(cSpeechManager* self);
// @abi 0x007D6F70 eax(ecx,s0,s1,s2:b)
void* cSpeechManager_GetRandomPooledEffect_007D6F70(cSpeechManager* self, int32_t context, int32_t* outZero, bool isPlayer);
// @abi 0x004C3C20 void(ecx,s0,s1)
void CriAdxStream_PlayEffectStream_004C3C20(void* stream, void* sound, int32_t unused);
// @abi 0x004C6900 al(ecx)
bool cMusicManager_IsExecutionAudioPlaying_004C6900(cMusicManager* self);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(void* self, int32_t sound, void* source, int32_t a3, int32_t a4);
// @abi 0x004103A7 eax()
int32_t GetFrontendMode_004103A7();
// @abi 0x004B6AB0 al(ecx)
uint8_t cAudioManager_ComputeReverbLevel_004B6AB0(cAudioManager* self);
// @abi 0x004CFB50 eax(s0:b)
int32_t cSampleManager_SetReverbLevel_004CFB50(uint8_t level);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);

extern cMusicManager g_MusicManager_006FC1B8;
extern uint8_t g_AiSoundManager_006E4B28[];
extern int16_t g_MaterialTypes_0077E918[];  // material id to material type
extern CPed* g_Player_00789490;

extern AmbientStreamManager_t g_AmbientStreamManager_006ECE98;
extern uint32_t g_AmbientStreamManagerReady_006EE4C8;  // bit 0: constructed

extern int32_t g_ActiveCheats_0076BE40;  // (?) 0x20 swaps weapon sounds for comical ones
extern int32_t g_GameState_006D3834;     // 1 while playing (?)
extern int32_t g_NumSfxVolumeSteps_0075C984;
extern int32_t g_NumMusicVolumeSteps_0075C988;

// Counters that tell sounds of one entity apart; each goes round in its own range.
extern uint8_t g_AnimSoundCounter_00695044;
extern uint8_t g_WeaponEmptyCounter_00696104;
extern uint8_t g_WeaponReloadCounter_00696105;
extern uint8_t g_ShellCasingCounter_006EE8C8;
extern int32_t g_DoorOpenCounter_006EE8C0;

// Free handles are kept on a stack of pointers into the pool.
extern uint32_t g_AnimHandles_006EE4D0[kNumAnimSounds];
extern uint32_t* g_AnimHandleStack_006EE548[kNumAnimSounds];
extern uint8_t g_NumFreeAnimHandles_006EE5C0;
extern int32_t g_AnimHandlesReady_006EE5C4;

// Settings of each speech context, starting one before kFirstSpeechContext.
extern int32_t g_SpeechVolumes_006EE6E0[kNumSpeechContextSettings];
extern float g_SpeechRadii_006EE7D0[kNumSpeechContextSettings];
extern int32_t g_DefaultSpeechVolume_00695B74;
extern float g_DefaultSpeechRadius_00695BF4;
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

static inline AnimSoundQueue_t* AnimSounds(cAudioManager* self)
{
    return (AnimSoundQueue_t*)self->animSounds;
}

static inline AnimSound_t* Entries(AnimSoundQueue_t* queue)
{
    return (AnimSound_t*)queue->entries;
}

// The handles of a ped's four kinds of speech event (?).
static inline uint32_t* SpeechHandle(CPed* ped, int32_t index)
{
    return &ped->speechHandles[index];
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

static inline bool FunnySoundsOn()
{
    return g_ActiveCheats_0076BE40 == kCheatFunnySounds;
}

// Hides a text overlay and gives it the lowest priority.
// @fn 0x00402580 void(ecx)
extern "C" void CTextOverlay_Deactivate_00402580(CTextOverlay* self)
{
    self->isActive = 0;
    CTextOverlay_SetPriority_0058A0E0(self, 0);
}

// ---- Ambient streams ----

// Whether the track is one of the three ambient ones.
// @fn 0x004B1A00 eax(s0)
extern "C" int32_t AmbientStreamManager_t_IsAmbientStreamIndex_004B1A00(int32_t track)
{
    return (uint32_t)track - kFirstAmbientTrack < kNumAmbientTracks;
}

// @fn 0x0043A2D0 void(ecx)
extern "C" void AmbientStreamManager_t_RestartCurrentStream_0043A2D0(AmbientStreamManager_t* self)
{
    cMusicManager_StartAmbientTrack_004C6350(&g_MusicManager_006FC1B8, self->currentTrack);
}

// Copies all but the padding.
static inline void CopyTriangle(ColTriangle_t* to, const ColTriangle_t* from)
{
    to->v0 = from->v0;
    to->v1 = from->v1;
    to->v2 = from->v2;
    to->dominantAxis = from->dominantAxis;
    to->normal.x = from->normal.x;
    to->normal.y = from->normal.y;
    to->normal.z = from->normal.z;
    to->planeD = from->planeD;
}

// The two triangles are copied with their vertex pointers, which still lead to where the
// original's did.
// @fn 0x004B2090 eax(ecx,s0)
extern "C" AmbientZone_t* AmbientZone_t_CopyConstructor_004B2090(AmbientZone_t* self, AmbientZone_t* other)
{
    CopyConstructArray_004B2000((uint8_t*)self->vertices, (uint8_t*)other->vertices, 0x10, 4,
                                (void*)Vec4_t_Set_00414BF0);
    CopyTriangle(&self->triangleA, &other->triangleA);
    CopyTriangle(&self->triangleB, &other->triangleB);
    self->width = other->width;
    self->fromTrack = other->fromTrack;
    self->toTrack = other->toTrack;
    return self;
}

// @fn 0x007D2AB0 eax(ecx)
extern "C" AmbientStreamManager_t* AmbientStreamManager_t_Constructor_007D2AB0(AmbientStreamManager_t* self)
{
    AmbientZone_t* zone = (AmbientZone_t*)self->zones;
    for (int32_t i = 0; i < kNumAmbientZones; i++, zone++) {
        VectorConstructorIterator_004149D0(zone->vertices, 0x10, 4, (void*)Vec4Zero_00414A50);
        ColTriangle_t_Constructor_004DE9F0(&zone->triangleA);
        ColTriangle_t_Constructor_004DE9F0(&zone->triangleB);
    }
    self->currentTrack = kTrackNone;
    self->currentZone = 0;
    MusicSettings_t_Construct_004C8380((MusicSettings_t*)self->musicSettings);
    return self;
}

// @fn 0x007D2B60 eax()
extern "C" AmbientStreamManager_t* AmbientStreamManager_t_GetInstance_007D2B60()
{
    if ((g_AmbientStreamManagerReady_006EE4C8 & 1) == 0) {
        g_AmbientStreamManagerReady_006EE4C8 |= 1;
        AmbientStreamManager_t_Constructor_007D2AB0(&g_AmbientStreamManager_006ECE98);
        atexit(Sub_00635AB0);
    }
    return &g_AmbientStreamManager_006ECE98;
}

// ---- Animation sounds ----

// Puts every handle on the free stack, the first time or when forced.
// @fn 0x004B2B50 void(s0:b)
extern "C" void AnimSound_t_InitHandlePool_004B2B50(bool force)
{
    if (g_AnimHandlesReady_006EE5C4 != 0 && !force) {
        return;
    }
    for (int32_t i = 0; i < kNumAnimSounds; i++) {
        g_AnimHandleStack_006EE548[i] = &g_AnimHandles_006EE4D0[i];
    }
    g_NumFreeAnimHandles_006EE5C0 = kNumAnimSounds;
    g_AnimHandlesReady_006EE5C4 = 1;
}

// @fn 0x0049D770 void(ecx)
extern "C" void AnimSound_t_AllocHandle_0049D770(AnimSound_t* self)
{
    g_NumFreeAnimHandles_006EE5C0 -= 1;
    self->handle = g_AnimHandleStack_006EE548[g_NumFreeAnimHandles_006EE5C0];
    g_AnimHandleStack_006EE548[g_NumFreeAnimHandles_006EE5C0] = nullptr;
    *(uint32_t*)self->handle = 0;
    HandleInit_004BE460((uint32_t*)self->handle);
}

// Asks every playing animation sound of the entity to stop.
// @fn 0x004B3040 void(ecx,s0)
extern "C" void cAudioManager_StopAnimSoundsOfEntity_004B3040(cAudioManager* self, void* entity)
{
    AnimSoundQueue_t* queue = AnimSounds(self);
    for (int32_t i = 0; i < queue->numPlaying; i++) {
        AnimSound_t* sound = &Entries(queue)[i];
        if (sound->entity == entity) {
            sound->stopRequested = 1;
            HandleSignal_004BE4A0((uint32_t*)sound->handle, 1);
        }
    }
}

// Gives a new sound its counter and queues its sample. Returns 0 for a one-shot that cannot be
// heard or a sound whose sample is missing, which is then finished already.
// @fn 0x007D2D20 eax(ecx,s0:b)
extern "C" int32_t cAudioManager_ProcessNewAnimSound_007D2D20(cAudioManager* self, uint8_t index)
{
    uint8_t counter = NextCounter(g_AnimSoundCounter_00695044, 1, 0x5A);
    AnimSound_t* sound = &Entries(AnimSounds(self))[index];
    uint8_t started = sound->flags & kSoundStarted;
    sound->counter = counter;
    if (started) {
        return 1;
    }

    int32_t isAudible = 1;
    if (cAudioManager_ComputeAnimSoundSample_004B2D50(self, index, counter, &isAudible) == 0) {
        HandleSignal_004BE4A0((uint32_t*)sound->handle, 1);
        return 0;
    }
    if (sound->flags & kSoundOneShot) {
        cAudioManager_SetAnimSoundOneShot_004B2F30(self, index);
    } else {
        cAudioManager_SetSampleLooping_004B2F00(self, index);
    }
    if (isAudible != 0) {
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
    }
    return 1;
}

// @fn 0x004B3590 void(ecx)
extern "C" void AnimSoundQueue_t_Reset_004B3590(AnimSoundQueue_t* self)
{
    for (int32_t i = 0; i < kNumAnimSounds; i++) {
        AnimSound_t_Reset_004B3050(&Entries(self)[i]);
    }
    self->numPlaying = 0;
    self->numNew = 0;
    AnimSound_t_Reset_004B3050((AnimSound_t*)self->pending);
}

// ---- Collisions and footsteps ----

// @fn 0x0042D540 void(s0,s1)
extern "C" void cAudioManager_PlayBloodDrop_0042D540(const float* position, const char* sample)
{
    cDMAudio_PlayEnvSoundAtPosition_00420776(position, kBankEnvironment, sample, 100, 20);
}

// Samples for a shot that hits a ped. False if the weapon has none.
// @fn 0x004B41E0 al(s0,s1,s2,s3,s4)
extern "C" bool cAudioManager_GetShooterVsPedSample_004B41E0(int32_t* numSamples, CollisionSampleChoice* samples,
                                                            void* collision, word_t unused, int32_t weapon)
{
    (void)collision;
    (void)unused;
    // The original tests the cheat here, but does the same either way.
    switch (weapon) {
    case kWeapon6Shooter:
    case kWeaponGlock:
    case kWeaponUzi:
    case kWeaponUzi2:
    case kWeaponShotgun:
    case kWeaponShotgunTorch:
    case kWeaponDesertEagle:
    case kWeaponColt:
    case kWeaponSniperRifle:
    case kWeaponTranqRifle:
    case kWeaponSawnOff:
    case kWeaponNailgun:
    case kWeaponCrossbow:
        samples[0].sample = "BULLET_HIT_PED";
        samples[0].bank = kBankWeapon;
        *numSamples += 1;
        return true;
    case kWeapon5A:
    case kWeapon6E:
        // The second sample's bank is left as the caller set it.
        samples[0].volumeScale = 0.2f;
        samples[0].sample = "BULLET_HIT_PED";
        samples[1].sample = "BRAIN_SPLAT";
        samples[1].volumeScale = 0.5f;
        samples[0].bank = kBankEnvironment;
        *numSamples += 1;
        *numSamples += 1;
        return true;
    case kWeaponFlareGun:
        samples[0].sample = "FLARE_HIT_PED";
        samples[0].bank = kBankWeapon;
        *numSamples += 1;
        return true;
    case kWeapon82:
        *numSamples += 1;  // counted without choosing a sample
        return true;
    default:
        return false;
    }
}

// @fn 0x007D2F30 al(s0,s1,s2,s3,s4)
extern "C" bool cAudioManager_GetMeleeVsPedSampleBlocked_007D2F30(int32_t* numSamples, CollisionSampleChoice* samples,
                                                                 void* collision, word_t unused, int32_t weapon)
{
    return cAudioManager_GetMeleeVsPedSample_004B46A0(numSamples, samples, collision, unused, weapon, true);
}

// Material under the feet of the ped whose sounds are being processed; stone if it is not known.
// @fn 0x007D2F70 ax(ecx)
extern "C" int16_t cAudioManager_GetFootstepSurface_007D2F70(cAudioManager* self)
{
    CCharacter* ped = (CCharacter*)AudioEntities(self)[SampleQueue(self)->entityIndex].entity;
    void* worldSector = ped->groundMesh;
    void* triangle = CCharacter_GetGroundTriangle_004F6390(ped);
    int16_t material;
    if (triangle != nullptr) {
        void* levelSector = ped->groundSector;
        material = MaterialManager_t_GetTriangleMaterial_005BC720(levelSector, worldSector, triangle);
    } else if (ped->onGroundMesh) {
        return kMaterialStone;
    } else {
        material = (int16_t)ped->groundMaterial;  // of the entity stood on
    }
    if (material >= kNumMaterials) {
        return kSampleNone;
    }
    if (material == kMaterialNone) {
        return kMaterialStone;
    }
    return material;
}

// Samples for hitting a ped with a gun. False if the weapon has none.
// @fn 0x004B4370 al(s0,s1,s2,s3,s4)
extern "C" bool cAudioManager_GetShooterVsShooterSample_004B4370(int32_t* numSamples, CollisionSampleChoice* samples,
                                                                void* collision, word_t unused, int32_t weapon)
{
    (void)collision;
    (void)unused;
    switch (weapon) {
    case kWeapon6Shooter:
    case kWeaponGlock:
    case kWeaponUzi:
    case kWeaponUzi2:
    case kWeaponDesertEagle:
    case kWeaponTranqRifle:
    case kWeaponFlareGun:
        samples[0].sample = "SHOOTER_COLLISION_SINGLEHAND";
        break;
    case kWeaponShotgun:
    case kWeaponShotgunTorch:
    case kWeaponColt:
    case kWeaponSniperRifle:
    case kWeaponSawnOff:
    case kWeaponNailgun:
    case kWeaponCrossbow:
        samples[0].sample = "SHOOTER_COLLISION_TWOHAND";
        break;
    default:
        return false;
    }
    samples[0].bank = kBankWeapon;
    samples[1].sample = "SOFT";
    samples[1].bank = kBankMaterial;
    *numSamples += 2;
    return true;
}

// How loud a collision of this intensity is on this material, 0..1.
// @fn 0x004B6060 st0(ecx,s0,s1)
extern "C" float cAudioManager_GetSurfaceIntensityVolume_004B6060(cAudioManager* self, uint32_t material, float intensity)
{
    (void)self;
    if (material == kMaterialNone || material >= kNumMaterials) {
        return 0.0f;
    }
    MaterialType_t* type = (MaterialType_t*)&g_MaterialTypes_0077E918[(int16_t)material];
    float low = Sub_005BC540(type);
    float high = Sub_005BC550(type);
    return RemapClamped_004B5400(intensity, low, high, (float)((double)high - (double)low));
}

// ---- Speech streams ----

// The stream of a speech channel, or null for -1.
// @fn 0x004B68D0 eax(ecx,s0)
extern "C" void* cSpeechManager_GetStream_004B68D0(cSpeechManager* self, int32_t channel)
{
    if (channel == kNoSpeechChannel) {
        return nullptr;
    }
    return self->streams[channel];
}

static inline void DestroyFixedEntity(cAudioManager* self, int32_t& index)
{
    if (index >= 0) {
        cAudioManager_DestroyEntity_004BF3F0(self, (uint32_t)index);
        index = kEntityNone;
    }
}

// @fn 0x007D34F0 void(ecx)
extern "C" void cAudioManager_DestroyFixedEntities_007D34F0(cAudioManager* self)
{
    DestroyFixedEntity(self, self->miscEntity);
    DestroyFixedEntity(self, self->envSoundEntity);
    DestroyFixedEntity(self, self->animSoundEntity);
    DestroyFixedEntity(self, self->scriptSoundEntity);
    DestroyFixedEntity(self, self->collisionEntity);
    DestroyFixedEntity(self, self->frontEndEntity);
}

// Works out the queued sample's distance, unless isDone says that has been done already.
// @fn 0x004B6F80 void(ecx,s0,s1)
extern "C" void cAudioManager_CalculateDistance_004B6F80(cAudioManager* self, int32_t* isDone, float distanceSquared)
{
    if (*isDone == 0) {
        SampleQueue(self)->distance = (float)sqrt((double)distanceSquared);
        *isDone = 1;
    }
}

// Option slider position as a volume of 0..127.
static inline uint8_t SliderToVolume(int32_t position, int32_t numSteps)
{
    float fraction = (float)((double)position / ((double)numSteps - 1.0));
    return (uint8_t)(int32_t)((double)fraction * 127.0);
}

// @fn 0x004B7AD0 void(ecx)
extern "C" void cAudioManager_UpdateOptionVolumes_004B7AD0(cAudioManager* self)
{
    (void)self;
    aAI_EntityInterface_NullStub_ret4_004670B0((uint8_t)SaveProfile_t_GetSoundType_00547DB0());
    int32_t sfx = (int32_t)GetSfxVolume_00547D90();
    cDMAudio_SetEffectsMasterVolume_004C5420(SliderToVolume(sfx, g_NumSfxVolumeSteps_0075C984));
    int32_t music = (int32_t)GetMusicVolume_00547DA0();
    cDMAudio_SetMusicMasterVolume_004C5440(SliderToVolume(music, g_NumMusicVolumeSteps_0075C988));
}

// Stops a ped's speech if that was asked for, and frees its channel.
// @fn 0x004B7CC0 void(ecx,s0)
extern "C" void cAudioManager_ReleasePedSpeechChannel_004B7CC0(cAudioManager* self, int32_t index)
{
    if (!self->stopSpeechRequested[index]) {
        return;
    }
    CPed* ped = (CPed*)AudioEntities(self)[index].entity;
    int32_t channel = CPed_GetSpeechChannel_004F9360(ped);
    cSpeechManager* speech = cSpeechManager_GetInstance_004CB2A0();
    if (channel == kNoSpeechChannel) {
        return;
    }
    void* stream = speech->streams[channel];
    if (stream == nullptr) {
        return;
    }
    CallThis<void>(VFUNC(stream, kStreamStop), stream);
    channel = CPed_GetSpeechChannel_004F9360(ped);
    speech = cSpeechManager_GetInstance_004CB2A0();
    cSpeechManager_ReleaseChannel_004CB3A0(speech, channel);
    CPed_SetSpeechChannel_004F9370(ped, kNoSpeechChannel);
    HandleSignal_004BE4A0(SpeechHandle(ped, 0), 0);
    HandleSignal_004BE4A0(SpeechHandle(ped, 1), 0);
    HandleSignal_004BE4A0(SpeechHandle(ped, 2), 0);
    HandleSignal_004BE4A0(SpeechHandle(ped, 3), 1);
}

// The ped's speech stream. Reserves a channel if it has none; null if all are in use.
// @fn 0x004B7D70 eax(ecx,s0)
extern "C" void* cAudioManager_GetPedSpeechStream_004B7D70(cAudioManager* self, CPed* ped)
{
    (void)self;
    if (ped == nullptr) {
        return nullptr;
    }
    int32_t channel = CPed_GetSpeechChannel_004F9360(ped);
    if (channel == kNoSpeechChannel) {
        channel = cSpeechManager_ReserveChannel_007D6EF0(cSpeechManager_GetInstance_004CB2A0());
        if (channel == kNoSpeechChannel) {
            HandleSignal_004BE4A0(SpeechHandle(ped, 1), 0);
            HandleSignal_004BE4A0(SpeechHandle(ped, 2), 0);
            HandleSignal_004BE4A0(SpeechHandle(ped, 3), 1);
            return nullptr;
        }
        CPed_SetSpeechChannel_004F9370(ped, channel);
    }
    cSpeechManager* speech = cSpeechManager_GetInstance_004CB2A0();
    if (channel == kNoSpeechChannel) {
        return nullptr;
    }
    return speech->streams[channel];
}

// Null while an execution has its own audio.
// @fn 0x007D3610 eax()
extern "C" const char* cAudioManager_GetHeadSplatSample_007D3610()
{
    if (cMusicManager_IsExecutionAudioPlaying_004C6900(&g_MusicManager_006FC1B8)) {
        return nullptr;
    }
    return FunnySoundsOn() ? "HEAD_SPLAT_X" : "HEAD_SPLAT";
}

// Plays one of the player's breaths, unless one was played a moment ago.
// @fn 0x007D3650 void(ecx,s0,s1,s2,s3)
extern "C" void cAudioManager_PlayPlayerWalkBreath_007D3650(cAudioManager* self, uint32_t event, float eventVolume,
                                                           void* unused1, void* unused2)
{
    (void)event;
    (void)eventVolume;
    (void)unused1;
    (void)unused2;
    if (self->breathCooldown != 0) {
        return;
    }
    self->breathCooldown = 20;
    void* stream = cAudioManager_GetPedSpeechStream_004B7D70(self, g_Player_00789490);
    if (stream != nullptr) {
        int32_t unused = 0;  // not set in the original; the next call writes 0 to it if it finds a sound
        cSpeechManager* speech = cSpeechManager_GetInstance_004CB2A0();
        void* sound = cSpeechManager_GetRandomPooledEffect_007D6F70(speech, kContextWalkBreath, &unused, true);
        CriAdxStream_PlayEffectStream_004C3C20(stream, sound, unused);
    }
}

// ---- Weapons ----

// Sample for pulling the trigger of an empty weapon. Returns 0 if the weapon has none.
// @fn 0x004B7E90 eax(ecx,s0,s1)
extern "C" int32_t cAudioManager_GetWeaponEmptySample_004B7E90(cAudioManager* self, int32_t weapon, const char** sample)
{
    if (FunnySoundsOn()) {
        *sample = "FIRE_EMPTY";
    } else {
        *sample = "FIRE_EMPTY_GLOCK";
        switch (weapon) {
        case kWeaponNailgun:
            *sample = "FIRE_NAILGUN_EMPTY";
            // The original has no break here, so the nail gun sounds like the six-shooter.
            [[fallthrough]];
        case kWeapon6Shooter:
            *sample = "FIRE_6SHOOTER_EMPTY";
            break;
        case kWeaponGlock:
            *sample = "FIRE_GLOCK_EMPTY";
            break;
        case kWeaponDesertEagle:
            *sample = "FIRE_DESERTEAGLE_EMPTY";
            break;
        case kWeaponUzi:
        case kWeaponUzi2:
            *sample = "FIRE_UZI_EMPTY";
            break;
        case kWeaponSawnOff:
            *sample = "FIRE_SAWNOFF_EMPTY";
            break;
        case kWeaponShotgun:
            *sample = "FIRE_SHOTGUN_EMPTY";
            break;
        case kWeaponShotgunTorch:
            *sample = "FIRE_SHOTGUN_TORCH_EMPTY";
            break;
        case kWeaponTranqRifle:
            *sample = "FIRE_TRANQRIFLE_EMPTY";
            break;
        case kWeaponColt:
            *sample = "FIRE_COLT_EMPTY";
            break;
        case kWeaponSniperRifle:
            *sample = "FIRE_SNIPERRIFLE_EMPTY";
            break;
        case kWeaponFlareGun:
            *sample = "FIRE_FLAREGUN_EMPTY";
            break;
        case kWeaponCrossbow:
            *sample = "FIRE_CROSSBOW_EMPTY";
            break;
        case kWeapon82:
            break;
        default:
            return 0;
        }
    }
    SampleQueue(self)->counter = NextCounter(g_WeaponEmptyCounter_00696104, 4, 0x23);
    SampleQueue(self)->releasingVolumeModifier = 3;
    return 1;
}

// Sample for reloading a weapon. Returns 0 if the weapon has none.
// The original has no breaks up to the sawn-off, so all of these weapons get its sample.
// @fn 0x004B8010 eax(ecx,s0,s1)
extern "C" int32_t cAudioManager_GetWeaponReloadSample_004B8010(cAudioManager* self, int32_t weapon, const char** sample)
{
    switch (weapon) {
    case kWeaponGlock:
    case kWeapon2B:
        *sample = "RELOAD_GLOCK";
        [[fallthrough]];
    case kWeaponUzi:
    case kWeaponUzi2:
        *sample = "RELOAD_UZI";
        [[fallthrough]];
    case kWeaponDesertEagle:
        *sample = "RELOAD_DESERTEAGLE";
        [[fallthrough]];
    case kWeaponColt:
        *sample = "RELOAD_COLT";
        [[fallthrough]];
    case kWeaponSniperRifle:
        *sample = "RELOAD_SNIPERRIFLE";
        [[fallthrough]];
    case kWeaponShotgun:
        *sample = "RELOAD_SHOTGUN";
        [[fallthrough]];
    case kWeaponShotgunTorch:
        *sample = "RELOAD_SHOTGUN_TORCH";
        [[fallthrough]];
    case kWeaponSawnOff:
        *sample = "RELOAD_SAWNOFF";
        break;
    case kWeaponCrossbow:
        *sample = "RELOAD_CROSSBOW";
        break;
    default:
        return 0;
    }
    SampleQueue(self)->counter = NextCounter(g_WeaponReloadCounter_00696105, 0x24, 0x33);
    SampleQueue(self)->releasingVolumeModifier = 3;
    return 1;
}

// Sample for a spent case hitting the ground. Returns 0 if the weapon throws none out.
// @fn 0x004B8130 eax(ecx,s0,s1)
extern "C" int32_t cAudioManager_GetShellCasingSample_004B8130(cAudioManager* self, int32_t weapon, const char** sample)
{
    *sample = "SHELL_CASING_PLASTIC";
    switch (weapon) {
    case kWeaponShotgun:
    case kWeaponShotgunTorch:
    case kWeaponTranqRifle:
    case kWeaponSawnOff:
        *sample = "SHELL_CASING_PLASTIC";
        break;
    case kWeapon6Shooter:
    case kWeaponGlock:
    case kWeapon2B:
    case kWeaponUzi:
    case kWeaponUzi2:
    case kWeaponDesertEagle:
    case kWeaponColt:
    case kWeaponSniperRifle:
        *sample = "SHELL_CASING_METAL";
        break;
    case kWeaponNailgun:
        *sample = "SHELL_CASING_NAILGUN";
        break;
    default:
        return 0;
    }
    SampleQueue(self)->counter = NextCounter(g_ShellCasingCounter_006EE8C8, 0, 3);
    SampleQueue(self)->releasingVolumeModifier = 2;
    return 1;
}

// ---- Doors ----

// Which set of door samples suits the door's material (DoorMaterialClass).
// @fn 0x004B8200 eax(s0)
extern "C" int32_t GetDoorMaterialClass_004B8200(CEntity* door)
{
    switch (((CTypeData*)door->typeData)->material) {
    case kMaterialMetal:
    case kMaterialSmallShutter:
    case kMaterialLargeShutter:
        return kDoorMetal;
    case kMaterialCar:
    case kMaterialMetalHard:
    case kMaterialThickMetalPlate:
    case kMaterialMetalContainer:
        return kDoorHeavyMetal;
    case kMaterialWireMesh:
    case kMaterialCageShutter:
        return kDoorWire;
    case kMaterialMetalPole:
    case kMaterialIronBarDoor:
        return kDoorIronBar;
    default:
        return kDoorWood;
    }
}

// Sample for a door reaching the end of its swing. The AI hears it if the door was fast enough.
// @fn 0x004B82A0 al(ecx,s0,s1,s2,s3)
extern "C" bool cAudioManager_GetDoorHingeLimitSample_004B82A0(cAudioManager* self, int32_t unused, float speed,
                                                              CEntity* door, const char** sample)
{
    (void)unused;
    switch (GetDoorMaterialClass_004B8200(door)) {
    case kDoorWood:
        *sample = "HIT_HINGE_LIMIT_WOOD";
        break;
    case kDoorMetal:
        *sample = "HIT_HINGE_LIMIT_METAL";
        break;
    case kDoorHeavyMetal:
        *sample = "HIT_HINGE_LIMIT_HEAVY_METAL";
        break;
    case kDoorWire:
        *sample = "HIT_HINGE_LIMIT_WIRE";
        break;
    case kDoorIronBar:
        *sample = "HIT_HINGE_LIMIT_IRONBAR_DOOR";
        break;
    }
    g_DoorOpenCounter_006EE8C0 = (g_DoorOpenCounter_006EE8C0 + 1) % 20;
    SampleQueue(self)->counter = (uint16_t)g_DoorOpenCounter_006EE8C0;
    SampleQueue(self)->bankIndex = 6;
    SampleQueue(self)->releasingVolumeModifier = 4;
    if (speed > 1000.0f) {
        cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, kAiSoundDoorHitLimit, door, 1, 1);
    }
    return true;
}

// The event's volume holds the counter to use.
// @fn 0x004B8360 al(ecx,s0,s1,s2,s3)
extern "C" bool cAudioManager_GetSlideOpenSample_004B8360(cAudioManager* self, int32_t unused, float counter, CEntity* door,
                                                         const char** sample)
{
    (void)unused;
    (void)door;
    SampleQueue(self)->counter = (uint16_t)(int32_t)counter;
    *sample = "SLIDE_OPEN";
    SampleQueue(self)->releasingVolumeModifier = 4;
    return true;
}

// As above; the AI always hears a door slide shut.
// @fn 0x004B83B0 al(ecx,s0,s1,s2,s3)
extern "C" bool cAudioManager_GetSlideCloseSample_004B83B0(cAudioManager* self, int32_t unused, float counter,
                                                          CEntity* door, const char** sample)
{
    (void)unused;
    SampleQueue(self)->counter = (uint16_t)(int32_t)counter;
    *sample = "SLIDE_CLOSE";
    SampleQueue(self)->releasingVolumeModifier = 4;
    cAI_SoundManager_t_TriggerSound_007AF940(g_AiSoundManager_006E4B28, kAiSoundDoorSlideClosed, door, 1, 1);
    return true;
}

// ---- Speech settings ----

// Has the entity's speech stopped when the entity is next processed.
// @fn 0x004B8540 void(ecx,s0)
extern "C" void cAudioManager_SetSpeechStopRequested_004B8540(cAudioManager* self, int32_t index)
{
    if (index >= kNumAudioEntities) {
        return;
    }
    tAudioEntity* entity = &AudioEntities(self)[index];
    if (entity->isUsed != 0 && entity->status != 0) {
        self->stopSpeechRequested[index] = true;
    }
}

// Sets the defaults and every context.
// @fn 0x004B8630 void(s0,s1)
extern "C" void SetAllSpeechContextSettings_004B8630(int32_t volume, float radius)
{
    g_DefaultSpeechRadius_00695BF4 = radius;
    for (int32_t i = 0; i < kNumSpeechContextSettings; i++) {
        g_SpeechRadii_006EE7D0[i] = radius;
    }
    for (int32_t i = 0; i < kNumSpeechContextSettings; i++) {
        g_SpeechVolumes_006EE6E0[i] = volume;
    }
    g_DefaultSpeechVolume_00695B74 = volume;
}

// Here the contexts count from 1 for kFirstSpeechContext.
// @fn 0x004B8670 void(s0,s1,s2)
extern "C" void SetSpeechContextSettings_004B8670(uint32_t index, int32_t volume, float radius)
{
    if (index < kNumSpeechContextSettings) {
        g_SpeechRadii_006EE7D0[index] = radius;
        g_SpeechVolumes_006EE6E0[index] = volume;
    }
}

// @fn 0x004B86A0 st0(s0)
extern "C" float GetSpeechContextRadius_004B86A0(int32_t context)
{
    uint32_t index = (uint32_t)context - kFirstSpeechContext;
    if (index < kNumSpeechContexts) {
        return g_SpeechRadii_006EE7D0[index + 1];
    }
    return g_DefaultSpeechRadius_00695BF4;
}

// @fn 0x004B86C0 eax(s0)
extern "C" int32_t GetSpeechContextVolume_004B86C0(int32_t context)
{
    uint32_t index = (uint32_t)context - kFirstSpeechContext;
    if (index < kNumSpeechContexts) {
        return g_SpeechVolumes_006EE6E0[index + 1];
    }
    return g_DefaultSpeechVolume_00695B74;
}

// Sample for firing a weapon, or null if it has none.
// @fn 0x004B87D0 eax(s0,s1,s2)
extern "C" const char* cAudioManager_GetWeaponFireSample_004B87D0(int32_t weapon, word_t unused1, word_t unused2)
{
    (void)unused1;
    (void)unused2;
    if (FunnySoundsOn()) {
        switch (weapon) {
        case kWeapon6Shooter:
        case kWeaponGlock:
        case kWeaponUzi:
        case kWeaponUzi2:
        case kWeaponDesertEagle:
        case kWeaponColt:
        case kWeaponSniperRifle:
        case kWeaponTranqRifle:
        case kWeaponNailgun:
        case kWeaponCrossbow:
            return "FIRE_POPGUN";
        case kWeaponShotgun:
        case kWeaponShotgunTorch:
        case kWeaponSawnOff:
        case kWeaponFlareGun:
            return "FIRE_BAZOOKA";
        default:
            return nullptr;
        }
    }
    switch (weapon) {
    case kWeaponNailgun:
        return "FIRE_NAILGUN";
    case kWeaponDesertEagle:
        return "FIRE_DESERTEAGLE";
    case kWeapon6Shooter:
        return "FIRE_6SHOOTER";
    case kWeaponGlock:
        return "FIRE_GLOCK";
    case kWeaponUzi:
    case kWeaponUzi2:
        return "FIRE_UZI";
    case kWeaponSawnOff:
        return "FIRE_SAWNOFF";
    case kWeaponShotgun:
    case kWeaponShotgunTorch:
        return "FIRE_SHOTGUN";
    case kWeaponTranqRifle:
        return "FIRE_TRANQRIFLE";
    case kWeaponColt:
        return "FIRE_COLT";
    case kWeaponSniperRifle:
        return "FIRE_SNIPERRIFLE";
    case kWeaponFlareGun:
        return "FIRE_FLAREGUN";
    case kWeaponCrossbow:
        return "FIRE_CROSSBOW";
    default:
        return nullptr;
    }
}

// ---- Listener ----

// Reverb follows the listener's surroundings in the game and is off elsewhere.
// @fn 0x007D3910 void(ecx)
extern "C" void cAudioManager_UpdateReverb_007D3910(cAudioManager* self)
{
    if (GetFrontendMode_004103A7() == kFrontendInGame && g_GameState_006D3834 == 1) {
        cSampleManager_SetReverbLevel_004CFB50(cAudioManager_ComputeReverbLevel_004B6AB0(self));
    } else {
        cSampleManager_SetReverbLevel_004CFB50(0);
    }
}

// Squared distance from the listener.
// @fn 0x004B89D0 st0(ecx,s0)
extern "C" float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, position, &self->listenerMatrix[12]);
    return Vec3_LengthSquared_0060DA30(&offset);
}
