// The audio manager's sounds of weapons, the dispatch of audio entities by class, the
// [heartbeat] settings, the rays that measure the room around the listener, and the step from
// requested samples to sounding channels.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCollectableTypeData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAudioCollisionManager.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/tAudioCollision.h"
#include "mh2/classes/tAudioEntity.h"
#include "mh2/classes/tSampleInfo.h"
#include "mh2/classes/tSound.h"

enum {
    kQueueSize = 64,
    kSampleNone = 0x35E3,
    kFirstReflectionCounter = 0x100,  // counters from here on belong to reflections
    kHandleFinished = 1,
    kMaxHalfVolume = 0x3F,            // volumes are clamped to this before they are doubled
    kFullTurn = 360,                  // an angle from here on is followed every frame

    kOcclusionStepsNone = 0xFF,     // the sample has no occlusion
    kOcclusionStepsCopied = 0xFE,   // it is taken from the request each frame
    kOcclusionSteps = 10,           // otherwise it is measured every 10 frames

    kFirstSpeechSample = 0x1AF2,
    kLastSpeechSample = 0x343B,

    // Event numbers of weapons.
    kEventWeaponSwing = 0x0B,
    kEventWeaponEmpty = 0x0C,
    kEventWeaponReload = 0x0D,
    kEventWeaponCasing = 0x0E,

    kBankPed = 5,
    kBankWeapon = 7,

    kCheatFunnySounds = 0x20,

    // Types of audio entity.
    kTypeFrontend = 0,
    kTypePhysical = 1,

    // Classes of entity.
    kClassCharacter = 3,
    kClassPed = 7,
    kClassHunter = 0x1F,
    kClassHead = 0x3F,
    kClassLeader = 0x7F,
    kClassHelicopter = 0x181,
    kClassPlayer = 0x20F,
    kClassWeapon = 0x3001,
    kClassDoor = 0x60001,
    kClassSlidingDoor = 0x200001,
    kClassEntitySound = 0x40000001,

    kMusicFadeFull = 0x7F,
    kMusicFadePaused = 0x20,
};

extern "C" {
// @abi 0x004B8130 eax(ecx,s0,s1)
int32_t cAudioManager_GetShellCasingSample_004B8130(cAudioManager* self, int32_t weapon, const char** sample);
// @abi 0x004BBE70 eax(ecx,s0,s1,s2,s3,s4,s5)
int32_t cAudioManager_GetWeaponSwingSample_004BBE70(cAudioManager* self, int32_t weapon, int32_t swingKind, void* unused1,
                                                    float* multiplier, void* unused2, const char** sample);
// @abi 0x004B7E90 eax(ecx,s0,s1)
int32_t cAudioManager_GetWeaponEmptySample_004B7E90(cAudioManager* self, int32_t weapon, const char** sample);
// @abi 0x004B8010 eax(ecx,s0,s1)
int32_t cAudioManager_GetWeaponReloadSample_004B8010(cAudioManager* self, int32_t weapon, const char** sample);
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
// @abi 0x004D5470 st0(s0)
float GetListenerOcclusion_004D5470(const float* position);
// @abi 0x007D3F10 void(ecx)
void cAudioManager_AddSampleToRequestedQueue_007D3F10(cAudioManager* self);

// @abi 0x00562DF0 eax()
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x00426B91 eax(ecx)
String_t* Page_GetName_00426B91(void* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x004BDDE0 void(s0:b)
void cSampleManager_SetMusicFadeVolume_004BDDE0(uint8_t volume);
// @abi 0x004B7AD0 void(ecx)
void cAudioManager_UpdateOptionVolumes_004B7AD0(cAudioManager* self);
// @abi 0x004B9C50 void(ecx,s0:w)
void cAudioManager_PlayMenuSound_004B9C50(cAudioManager* self, uint16_t event);
// @abi 0x004B9D20 void(ecx,s0:w)
void cAudioManager_PlayPickupSound_004B9D20(cAudioManager* self, uint16_t event);
// @abi 0x004B9D70 void(ecx,s0:w)
void cAudioManager_PlayTextBoxSound_004B9D70(cAudioManager* self, uint16_t event);
// @abi 0x007D39A0 void(ecx,s0:w)
void cAudioManager_PlayCheatSound_007D39A0(cAudioManager* self, uint16_t event);

// @abi 0x004BCF00 void(ecx,s0)
void cAudioManager_ProcessHead_004BCF00(cAudioManager* self, int32_t index);
// @abi 0x004BCC60 void(ecx,s0)
void cAudioManager_ProcessHunter_004BCC60(cAudioManager* self, int32_t index);
// @abi 0x005374A0 void(ecx)
void CHelicopter_UpdateSound_005374A0(CEntity* self);
// @abi 0x004BD010 void(ecx,s0)
void cAudioManager_ProcessPlayer_004BD010(cAudioManager* self, int32_t index);
// @abi 0x004BC230 void(ecx,s0)
void cAudioManager_ProcessDoor_004BC230(cAudioManager* self, int32_t index);
// @abi 0x004BC590 void(ecx,s0)
void cAudioManager_ProcessSlidingDoor_004BC590(cAudioManager* self, int32_t index);
// @abi 0x00535EE0 void(ecx)
void CEntitySound_UpdateSample_00535EE0(CEntity* self);

// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// Copies both points, 16 bytes each.
// @abi 0x00414D40 void(ecx,s0,s1)
void ColLine_t_Set_00414D40(ColLine_t* self, const float* start, const float* end);
// @abi 0x00414C80 void(ecx)
void ColResult_t_Reset_00414C80(ColResult_t* self);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distanceSquared);

// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(float* self, const float* other);
// @abi 0x004BE4A0 void(s0,s1)
void HandleSignal_004BE4A0(uint32_t* handle, uint32_t value);
// @abi 0x004BDE60 void(s0,s1)
void CopyVec3_004BDE60(const float* from, float* to);
// @abi 0x004BDE80 eax(s0)
int32_t ReturnZero_004BDE80(const float* position);
// Channel settings this version leaves out: occlusion, angle and loop count. They do nothing.
// @abi 0x00502B40 void(s0,s1)
void Sub_00502B40(int32_t channel, uint32_t value);

// @abi 0x004C8A20 al(ecx,s0,s1,s2:b)
uint8_t cSampleManager_InitialiseChannel_004C8A20(cSampleManager* self, int32_t channel, int32_t sample, uint8_t bank);
// @abi 0x004ACB50 void(ecx,s0)
void cSampleManager_AllocVoice_004ACB50(cSampleManager* self, int32_t channel);
// @abi 0x004C8AA0 void(ecx,s0)
void cSampleManager_StartChannel_004C8AA0(cSampleManager* self, int32_t channel);
// @abi 0x004C8B90 void(ecx,s0,s1,s2)
void cSampleManager_SetChannelReverb_004C8B90(cSampleManager* self, int32_t channel, int32_t hasReverb, int32_t unused);
// @abi 0x004C8BF0 void(ecx,s0,s1)
void cSampleManager_SetChannelVolumeRaw_004C8BF0(cSampleManager* self, int32_t channel, uint32_t volume);
// @abi 0x004C8C60 void(ecx,s0,s1)
void cSampleManager_SetChannelPitch_004C8C60(cSampleManager* self, int32_t channel, float pitch);
// @abi 0x004C8CD0 void(ecx,s0,s1)
void cSampleManager_SetChannelVolume_004C8CD0(cSampleManager* self, int32_t channel, uint32_t volume);
// @abi 0x004C8D30 void(ecx,s0,s1,s2,s3,s4:b)
void cSampleManager_SetChannel3DPosition_004C8D30(cSampleManager* self, int32_t channel, float x, float y, float z,
                                                  bool is3D);
// @abi 0x004C8D70 void(s0,s1,s2)
void cSampleManager_SetChannelLoopPoints_004C8D70(int32_t channel, int32_t start, int32_t end);

extern cSampleManager g_SampleManager_006FC2E0;
extern Camera_t* g_Camera_00789488;
extern int32_t g_LevelNumber_006ECBA0;
extern int32_t g_ActiveCheats_0076BE40;
extern uint8_t g_AudioPauseRequested_00696EF0;  // cDMAudio::pauseRequested; the music's fade is left alone then
extern const float g_SineTable_0065A6D0[91];  // sines of 0..90 degrees, rounded to 4 digits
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
static inline const float* PositionOf(const CEntity* entity)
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

// Scales a volume and cuts it to a whole byte.
static inline uint8_t ScaleVolume(uint8_t volume, float scale)
{
    return (uint8_t)(int32_t)((double)volume * scale);
}

static inline uint32_t ChannelVolume(const cAudioManager* self, uint32_t volume)
{
    if (self->doubleVolumes == 0) {
        return volume;
    }
    return (volume < kMaxHalfVolume ? volume : kMaxHalfVolume) * 2;
}

// ---- Audio entities ----

// Queues the samples for the events of a weapon: swing, empty click, reload and shell casing.
// @fn 0x004BD650 void(ecx,s0)
extern "C" void cAudioManager_ProcessWeapon_004BD650(cAudioManager* self, int32_t index)
{
    tAudioEntity* audioEntity = &AudioEntities(self)[index];
    if (audioEntity->numEvents == 0) {
        return;
    }
    CCollectable* weapon = (CCollectable*)audioEntity->entity;
    if (weapon == nullptr || weapon->typeData == nullptr) {
        return;
    }
    int32_t weaponType = ((CCollectableTypeData*)weapon->typeData)->collectableType;

    // A weapon someone holds sounds from 1 above its owner's root.
    tSound* sound = SampleQueue(self);
    CopyPosition(sound->position, PositionOf(weapon));
    const CEntity* owner = (const CEntity*)weapon->owner;
    if (owner != nullptr) {
        CopyPosition(sound->position, PositionOf(owner));
        sound->position[1] = (float)(sound->position[1] + 1.0);
    }

    const char* sample = nullptr;
    int32_t isDone = 0;
    int32_t numEvents = audioEntity->numEvents;
    for (int32_t i = 0; i < numEvents; i++) {
        float multiplier = 1.0f;  // the swing sample may change it, but nothing uses it
        int32_t unused;
        bool canBeFunny = false;
        int32_t found;
        switch (audioEntity->events[i]) {
        case kEventWeaponSwing:
            found = cAudioManager_GetWeaponSwingSample_004BBE70(self, weaponType, (int32_t)audioEntity->eventVolumes[i],
                                                                &unused, &multiplier, &unused, &sample);
            canBeFunny = true;
            break;
        case kEventWeaponEmpty:
            found = cAudioManager_GetWeaponEmptySample_004B7E90(self, weaponType, &sample);
            canBeFunny = true;
            break;
        case kEventWeaponReload:
            found = cAudioManager_GetWeaponReloadSample_004B8010(self, weaponType, &sample);
            break;
        case kEventWeaponCasing:
            if (g_ActiveCheats_0076BE40 == kCheatFunnySounds) {
                continue;
            }
            found = cAudioManager_GetShellCasingSample_004B8130(self, weaponType, &sample);
            break;
        default:
            continue;
        }
        if (found == 0) {
            continue;
        }

        // The comical replacements are in the peds' bank.
        if (canBeFunny && g_ActiveCheats_0076BE40 == kCheatFunnySounds && strstr(sample, "SWING") == nullptr) {
            sound->bankIndex = kBankPed;
        } else {
            sound->bankIndex = kBankWeapon;
        }
        tSampleInfo info;
        cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, sound->bankIndex, sample, &info, 1);
        sound->sampleIndex = info.index;
        float radius = (float)info.radius;

        float distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(self, sound->position);
        float radiusSquared = (float)((double)radius * radius);
        if (!(radiusSquared > distanceSquared)) {
            continue;
        }
        cAudioManager_CalculateDistance_004B6F80(self, &isDone, distanceSquared);

        uint8_t volume = info.volume;
        if (audioEntity->events[i] == kEventWeaponCasing) {
            volume = ScaleVolume(volume, audioEntity->eventVolumes[i]);
        }
        uint8_t emittingVolume = (uint8_t)(int32_t)floor((double)volume);
        volume = cAudioManager_ComputeVolume_004BDE50(emittingVolume, radius, sound->distance);
        sound->volume = (uint8_t)(int32_t)floor((double)volume);

        sound->occlusion = GetListenerOcclusion_004D5470(sound->position);
        sound->occlusionSteps = kOcclusionSteps;
        sound->is2D = 0;
        sound->loopCount = 1;
        sound->volume = ScaleVolume(sound->volume, sound->occlusion);
        sound->pitch = 0.0f;
        if ((uint32_t)sound->angle >= kFullTurn) {
            sound->volume = ScaleVolume(sound->volume, 0.707f);
            emittingVolume = ScaleVolume(emittingVolume, 0.707f);
        }
        sound->speedMultiplier = 0.0f;
        sound->loopStart = 0;
        sound->handle = nullptr;
        sound->reflectionDelay = 0;
        sound->radius = radius;
        sound->requireReflection = 0;
        sound->emittingVolume = emittingVolume;
        sound->loopEnd = -1;
        sound->reverb = 1;
        sound->releasingSound = 1;
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);
    }
}

// Sets how loud the music is behind the menus and plays the menu's sounds.
// Music is turned down while paused, but not on the page where its volume is chosen.
static void ProcessFrontend(cAudioManager* self, int32_t index)
{
    bool isOnAudioPage = false;
    if (MenuManager_t_GetInstance_00562DF0()->active) {
        void* page = MenuManager_t_GetInstance_00562DF0()->currentPage;
        if (page != nullptr) {
            isOnAudioPage = String_t_Equals_005FDA80(Page_GetName_00426B91(page), "ingame audio/video");
        }
    }
    if (g_AudioPauseRequested_00696EF0 == 0) {
        bool turnDown = self->isPaused != 0 && !isOnAudioPage;
        cSampleManager_SetMusicFadeVolume_004BDDE0(turnDown ? kMusicFadePaused : kMusicFadeFull);
    }
    cAudioManager_UpdateOptionVolumes_004B7AD0(self);

    tAudioEntity* audioEntity = &AudioEntities(self)[index];
    if (audioEntity->status == 0) {
        return;
    }
    for (uint8_t i = 0; i < audioEntity->numEvents; i++) {
        uint16_t event = audioEntity->events[i];
        switch (event) {
        case 0:
        case 1:
        case 2:
        case 3:
            cAudioManager_PlayMenuSound_004B9C50(self, event);
            break;
        case 4:
        case 5:
        case 6:
            cAudioManager_PlayPickupSound_004B9D20(self, event);
            break;
        case 7:
        case 8:
            cAudioManager_PlayTextBoxSound_004B9D70(self, event);
            break;
        case 10:
            cAudioManager_PlayCheatSound_007D39A0(self, event);
            break;
        }
    }
}

// Hands an entity of the world to the function for its class.
static void ProcessPhysical(cAudioManager* self, int32_t index)
{
    CEntity* entity = (CEntity*)AudioEntities(self)[index].entity;
    if (entity == nullptr) {
        return;
    }
    switch (((CTypeData*)entity->typeData)->classId) {
    case kClassHunter:
        cAudioManager_ProcessHunter_004BCC60(self, index);
        break;
    case kClassHead:
        cAudioManager_ProcessHead_004BCF00(self, index);
        break;
    case kClassHelicopter:
        CHelicopter_UpdateSound_005374A0(entity);
        break;
    case kClassPlayer:
        cAudioManager_ProcessPlayer_004BD010(self, index);
        break;
    case kClassWeapon:
        cAudioManager_ProcessWeapon_004BD650(self, index);
        break;
    case kClassDoor:
        cAudioManager_ProcessDoor_004BC230(self, index);
        break;
    case kClassSlidingDoor:
        cAudioManager_ProcessSlidingDoor_004BC590(self, index);
        break;
    case kClassEntitySound:
        CEntitySound_UpdateSample_00535EE0(entity);
        break;
    }
}

// Queues this frame's samples of one audio entity. Entities of the world are silent while paused.
// @fn 0x004BDBB0 void(ecx,s0)
extern "C" void cAudioManager_ProcessEntity_004BDBB0(cAudioManager* self, int32_t index)
{
    const tAudioEntity* audioEntity = &AudioEntities(self)[index];
    if (audioEntity->status == 0) {
        return;
    }
    SampleQueue(self)->entityIndex = index;
    if (audioEntity->type == kTypeFrontend) {
        ProcessFrontend(self, index);
    } else if (audioEntity->type == kTypePhysical && self->isPaused == 0) {
        SampleQueue(self)->reverb = 1;
        ProcessPhysical(self, index);
    }
}

// ---- Settings ----

// Sets the heartbeat setting with the given name; unknown names are ignored.
// @fn 0x004BE7B0 void(ecx,s0,s1)
extern "C" void cAudioManager_SetHeartbeatSetting_004BE7B0(cAudioManager* self, String_t* name, float value)
{
    if (String_t_Equals_005FDA80(name, "SPEED")) {
        self->heartbeatSpeed = value;
    } else if (String_t_Equals_005FDA80(name, "MIN_STAM_MULTIPLIER")) {
        self->heartbeatMinStamMultiplier = value;
    } else if (String_t_Equals_005FDA80(name, "MIN_MULTIPLIER")) {
        self->heartbeatMinMultiplier = value;
    } else if (String_t_Equals_005FDA80(name, "MAX_BOOST")) {
        self->heartbeatMaxBoost = value;
    } else if (String_t_Equals_005FDA80(name, "BEAT_1")) {
        self->heartbeatBeat1 = value;
    } else if (String_t_Equals_005FDA80(name, "BEAT_2")) {
        self->heartbeatBeat2 = value;
    } else if (String_t_Equals_005FDA80(name, "LOW_HEALTH")) {
        self->heartbeatLowHealth = value;
    } else if (String_t_Equals_005FDA80(name, "LOW_HEALTH_BOOST")) {
        self->heartbeatLowHealthBoost = value;
    } else if (String_t_Equals_005FDA80(name, "EXECUTE_BOOST")) {
        self->heartbeatExecuteBoost = value;
    } else if (String_t_Equals_005FDA80(name, "EXECUTE_STAGE_BOOST")) {
        self->heartbeatExecuteStageBoost = value;
    } else if (String_t_Equals_005FDA80(name, "SLOWDOWN_RATE")) {
        self->heartbeatSlowdownRate = value;
    } else if (String_t_Equals_005FDA80(name, "SPEEDUP_POINT")) {
        self->heartbeatSpeedupPoint = value;
    } else if (String_t_Equals_005FDA80(name, "SPEEDUP_MAX")) {
        self->heartbeatSpeedupMax = value;
    } else if (String_t_Equals_005FDA80(name, "ERRATIC")) {
        self->heartbeatErratic = value;
    } else if (String_t_Equals_005FDA80(name, "HUNTER_SEARCH_BOOST")) {
        self->heartbeatHunterSearchBoost = value;
    } else if (String_t_Equals_005FDA80(name, "DAMAGE_BOOST")) {
        self->heartbeatDamageBoost = value;
    } else if (String_t_Equals_005FDA80(name, "QTM_BOOST")) {
        self->heartbeatQtmBoost = value;
    } else if (String_t_Equals_005FDA80(name, "VOLUME_BOOST")) {
        self->heartbeatVolumeBoost = value;
    } else if (String_t_Equals_005FDA80(name, "RADIUS_BOOST")) {
        self->heartbeatRadiusBoost = value;
    }
}

// ---- Collisions ----

// Everything but the hit count.
static void ClearCollision(tAudioCollision* collision)
{
    collision->entity1 = nullptr;
    collision->entity2 = nullptr;
    collision->surface1 = 0;
    collision->surface2 = 0;
    collision->intensity1 = 0.0f;
    collision->intensity2 = 0.0f;
    for (float& coordinate : collision->position) {
        coordinate = 0.0f;
    }
    collision->distanceSquared = 0.0f;
}

// @fn 0x004BEA10 eax(ecx)
extern "C" cAudioCollisionManager* cAudioCollisionManager_Constructor_004BEA10(cAudioCollisionManager* self)
{
    const int32_t kNumCollisions = 10;
    for (int32_t i = 0; i < kNumCollisions; i++) {
        ClearCollision((tAudioCollision*)self->queue + i);
    }
    for (int32_t i = 0; i < kNumCollisions; i++) {
        ClearCollision((tAudioCollision*)self->previous + i);
    }
    ClearCollision((tAudioCollision*)self->current);
    for (uint8_t& place : self->order) {
        place = kNumCollisions;  // empty
    }
    self->count = 0;
    return self;
}

// ---- Reflections ----

// Casts a ray from the listener to 50 units away along one axis and stores how far the world is
// that way, 0 if there is nothing.
static void MeasureReflection(cAudioManager* self, ColLine_t* line, ColResult_t* result, int32_t index, int32_t axis,
                              double reach)
{
    const float* listener = &self->listenerMatrix[12];
    float* target = &self->reflectionPositions[index * 4];
    CopyPosition(target, listener);
    target[axis] = (float)(listener[axis] + reach);
    ColLine_t_Set_00414D40(line, listener, target);

    float distanceSquared = 3.4028234663852886e+38f;  // FLT_MAX
    ColResult_t_Reset_00414C80(result);
    if (ColLine_t_FindWorldHit_004D5BC0(line, result, &distanceSquared) != 0) {
        self->reflectionDistances[index] = (float)sqrt(distanceSquared);
    } else {
        self->reflectionDistances[index] = 0.0f;
    }
}

// Every 8th frame measures the room around the listener; one time along z and up, the next along x.
// @fn 0x004BF6D0 void(ecx)
extern "C" void cAudioManager_UpdateReflections_004BF6D0(cAudioManager* self)
{
    uint32_t frame = self->frameCounter;
    if ((frame & 7) != 4 || g_Camera_00789488 == nullptr) {
        return;
    }
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);

    if ((frame & 8) != 0) {
        MeasureReflection(self, &line, &result, 0, 2, 50.0);
        MeasureReflection(self, &line, &result, 1, 2, -50.0);
        MeasureReflection(self, &line, &result, 4, 1, 50.0);
    } else {
        MeasureReflection(self, &line, &result, 2, 0, -50.0);
        MeasureReflection(self, &line, &result, 3, 0, 50.0);
    }
}

// ---- Channels ----

// Moves a sounding sample's pitch towards the requested one, 0.2 a frame.
static void UpdatePitch(int32_t channel, const tSound* requested, tSound* active)
{
    float target = requested->pitch;
    float current = active->pitch;
    if (current == target) {
        return;
    }
    double pitch;
    if (current < target) {
        pitch = (double)current + 0.2f;
        if (!(pitch < target)) {
            pitch = target;
        }
    } else {
        pitch = (double)current - 0.2f;
        if (!(pitch > target)) {
            pitch = target;
        }
    }
    active->pitch = (float)pitch;
    cSampleManager_SetChannelPitch_004C8C60(&g_SampleManager_006FC2E0, channel, active->pitch);
}

// Puts the sample at the root of its entity, where that is now.
// Returns the entity, or null if the sample does not follow one.
static CEntity* FollowEntity(cAudioManager* self, tSound* active)
{
    if (active->entityIndex == 0) {
        return nullptr;
    }
    const tAudioEntity* audioEntity = &AudioEntities(self)[active->entityIndex];
    if (audioEntity->type != kTypePhysical || audioEntity->isUsed == 0 || audioEntity->entity == nullptr) {
        return nullptr;
    }
    Vec4_t_Set_00414BF0(active->position, PositionOf((CEntity*)audioEntity->entity));
    return (CEntity*)AudioEntities(self)[active->entityIndex].entity;
}

static bool IsCharacter(const CEntity* entity)
{
    switch (entity->classFlags) {
    case kClassCharacter:
    case kClassPed:
    case kClassHunter:
    case kClassHead:
    case kClassLeader:
    case kClassPlayer:
        return true;
    default:
        return false;
    }
}

static void UpdateOcclusion(const tSound* requested, tSound* active)
{
    if (active->occlusionSteps == kOcclusionStepsCopied) {
        active->occlusion = requested->occlusion;
        return;
    }
    active->occlusionSteps -= 1;
    if (active->occlusionSteps != 0) {
        return;
    }
    if (g_LevelNumber_006ECBA0 == 4 && active->bankIndex == 8 && active->sampleIndex == 0) {
        active->occlusion = 1.0f;  // one sample of level 4 is never muffled
    } else {
        active->occlusion = GetListenerOcclusion_004D5470(requested->position);
    }
    active->occlusionSteps = kOcclusionSteps;
}

// How loud a sample with occlusion should be now. Characters' samples that can be heard raise
// a flag in their entity.
static uint8_t TargetVolume(cAudioManager* self, const tSound* requested, tSound* active)
{
    const CEntity* followed = FollowEntity(self, active);
    bool isCharacter = followed != nullptr && IsCharacter(followed);
    if (isCharacter) {
        active->position[1] = (float)((double)active->position[1] + 1.8f);
    }
    UpdateOcclusion(requested, active);

    float distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(self, requested->position);
    float radiusSquared = (float)((double)active->radius * active->radius);
    if (!(radiusSquared > distanceSquared)) {
        return 0;
    }
    uint8_t volume = cAudioManager_ComputeVolume_004BDE50(active->emittingVolume, active->radius, requested->distance);
    uint32_t sample = (uint32_t)active->sampleIndex;
    if (sample >= kFirstSpeechSample && sample <= kLastSpeechSample) {
        // The original turns the factor round here: speech in the clear (1.0) comes out silent.
        float scale = active->occlusion > 0.5f ? (float)(1.0 - active->occlusion) : 0.5f;
        volume = ScaleVolume(volume, scale);
    } else {
        volume = ScaleVolume(volume, active->occlusion);
        if (!isCharacter) {
            return volume;
        }
    }

    if (volume > 5) {
        const tAudioEntity* audioEntity = &AudioEntities(self)[active->entityIndex];
        if (audioEntity->isUsed != 0 && (uintptr_t)audioEntity->entity > 1) {
            // While this character talks, 0043BD80 polls the handle and then raises the AI's alert level (?).
            HandleSignal_004BE4A0(&AT(uint32_t, audioEntity->entity, 0x264), kHandleFinished);
        }
    }
    return volume;
}

// Brings a sounding channel up to date with what was requested for it this frame. Volume and
// pitch glide; samples in 2D or with a followed angle take them over at once.
// @fn 0x004BFA50 void(ecx,s0,s1,s2)
extern "C" void cAudioManager_UpdateActiveSample_004BFA50(cAudioManager* self, int32_t channel, tSound** requestedSample,
                                                          tSound** activeSample)
{
    const tSound* requested = *requestedSample;
    tSound* active = *activeSample;
    if (requested->is2D != 0 || (uint32_t)active->angle >= kFullTurn) {
        uint32_t volume = ChannelVolume(self, requested->volume);
        cSampleManager_SetChannelPitch_004C8C60(&g_SampleManager_006FC2E0, channel, requested->pitch);
        cSampleManager_SetChannelVolume_004C8CD0(&g_SampleManager_006FC2E0, channel, volume);
        return;
    }

    active->distance = requested->distance;
    UpdatePitch(channel, requested, active);

    int32_t volume = active->volume;
    int32_t targetVolume = volume;
    if (active->occlusionSteps != kOcclusionStepsNone) {
        targetVolume = TargetVolume(self, requested, active);
    }
    if (targetVolume != volume) {
        const int32_t kMaxStep = 4;
        if (targetVolume > volume + kMaxStep) {
            volume += kMaxStep;
        } else if (targetVolume < volume - kMaxStep) {
            volume -= kMaxStep;
        } else {
            volume = targetVolume;
        }
        active->volume = (uint8_t)volume;
    }
    cSampleManager_SetChannelVolumeRaw_004C8BF0(&g_SampleManager_006FC2E0, channel, ChannelVolume(self, volume));

    float position[3] = {0.0f, 0.0f, 0.0f};
    CopyVec3_004BDE60(requested->position, position);
    if (active->angle < kFullTurn) {
        int32_t angle = ReturnZero_004BDE80(requested->position);
        if (angle != active->angle) {
            active->angle = angle;
        }
    }
    Sub_00502B40(channel, (uint32_t)active->angle);
    cSampleManager_SetChannel3DPosition_004C8D30(&g_SampleManager_006FC2E0, channel, position[0], position[1], position[2],
                                                 active->is2D == 0);
}

// The direction of a 2D sample. Angles behind the listener are mirrored to the front, so only
// left and right remain.
static void DirectionOfAngle(int32_t angle, float& x, float& z)
{
    if (angle >= kFullTurn) {
        angle -= kFullTurn;
    }
    if (angle == 0 || angle == 180) {
        x = 0.0f;
        z = 1.0f;
        return;
    }
    if (angle >= 90 && angle < 180) {
        angle = 180 - angle;
    } else if (angle > 180 && angle < 270) {
        angle = 540 - angle;
    }
    if (angle < 180) {
        x = -g_SineTable_0065A6D0[angle];
        z = g_SineTable_0065A6D0[90 - angle];
    } else {
        x = g_SineTable_0065A6D0[360 - angle];
        z = g_SineTable_0065A6D0[angle - 270];
    }
}

// Channel 0 is only for samples that ask for it, and those take no other.
static bool MayUseChannel(const tSound* sound, uint8_t channel)
{
    return (channel == 0) == (sound->fixedChannel == 0);
}

// Copies a requested sample to a channel and starts it. False if the channel cannot be set up.
static bool StartOnChannel(cAudioManager* self, tSound* sound, uint8_t channel)
{
    cSampleManager* samples = &g_SampleManager_006FC2E0;
    tSound* active = (tSound*)self->activeSamples + channel;
    if (sound->loopCount != 0) {
        sound->releaseTimer = 0x78;
    }
    float position[3] = {0.0f, 0.0f, 0.0f};
    *active = *sound;
    if (active->is2D == 0) {
        CopyVec3_004BDE60(active->position, position);
    }
    uint8_t volume = (uint8_t)ChannelVolume(self, active->volume);
    if (cSampleManager_InitialiseChannel_004C8A20(samples, channel, active->sampleIndex, active->bankIndex) == 0) {
        return false;
    }

    cSampleManager_AllocVoice_004ACB50(samples, channel);
    cSampleManager_SetChannelPitch_004C8C60(samples, channel, active->pitch);
    float muffling = active->occlusionSteps == kOcclusionStepsNone ? 0.0f : (float)(1.0 - active->occlusion);
    uint32_t mufflingBits;
    memcpy(&mufflingBits, &muffling, sizeof(mufflingBits));
    Sub_00502B40(channel, mufflingBits);
    cSampleManager_SetChannelVolume_004C8CD0(samples, channel, volume);
    cSampleManager_SetChannelLoopPoints_004C8D70(channel, active->loopStart, active->loopEnd);
    Sub_00502B40(channel, (uint32_t)active->loopCount);
    uint32_t sample = (uint32_t)active->sampleIndex;
    cSampleManager_SetChannelReverb_004C8B90(samples, channel, active->reverb, sample > 0x1A5 && sample <= 0x35B2);

    bool is3D = active->is2D == 0 && (uint32_t)active->angle < kFullTurn;
    if (!is3D) {
        DirectionOfAngle(active->angle, position[0], position[2]);
        position[1] = 0.0f;
        active->is2D = 1;
        active->radius = 100.0f;
    }
    cSampleManager_SetChannel3DPosition_004C8D30(samples, channel, position[0], position[1], position[2], is3D);
    cSampleManager_StartChannel_004C8AA0(samples, channel);

    active->isProcessed = 1;
    sound->isProcessed = 1;
    AT(uint8_t, sound, 0x78) = 0xFF;  // volume lost per frame while releasing: not worked out yet
    return true;
}

// Gives each requested sample that is not sounding yet a free channel, loudest first. A sample
// that finds none has its handle signalled. Reflections wait out their delay.
// Returns how many samples it started.
// @fn 0x004BFFA0 al(ecx)
extern "C" uint8_t cAudioManager_StartNewSamples_004BFFA0(cAudioManager* self)
{
    int32_t numStarted = 0;
    for (int32_t i = 0; i < self->requestedCount[self->activeQueue]; i++) {
        int32_t firstOfQueue = self->activeQueue * kQueueSize;
        tSound* sound = (tSound*)self->requestedSamples + firstOfQueue + self->requestedOrder[firstOfQueue + i];
        if (sound->isProcessed != 0 || sound->isFinished != 0 || AudioEntities(self)[sound->entityIndex].isUsed == 0 ||
            sound->sampleIndex == kSampleNone) {
            continue;
        }
        if (sound->counter >= kFirstReflectionCounter && sound->loopCount != 0 && sound->reflectionDelay != 0) {
            sound->reflectionDelay -= 1;
            sound->releaseTimer = 1;
            continue;
        }

        bool isStarted = false;
        for (int32_t j = 0; j < self->numActiveSamples && !isStarted; j++) {
            uint8_t channel = (uint8_t)((self->channelScanStart + j) % self->numActiveSamples);
            const tSound* active = (const tSound*)self->activeSamples + channel;
            if (MayUseChannel(sound, channel) && active->isProcessed == 0) {
                isStarted = StartOnChannel(self, sound, channel);
            }
        }
        if (isStarted) {
            numStarted++;
        } else if (sound->handle != nullptr) {
            if (AudioEntities(self)[sound->entityIndex].isUsed != 0) {
                HandleSignal_004BE4A0((uint32_t*)sound->handle, kHandleFinished);
            }
            sound->handle = nullptr;
        }
    }
    return (uint8_t)numStarted;
}
