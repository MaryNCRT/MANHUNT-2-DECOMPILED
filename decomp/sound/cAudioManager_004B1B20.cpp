// Choosing and playing the samples of collisions and blood, and the zones that mix a level's
// ambient streams.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AmbientStreamManager_t.h"
#include "mh2/classes/AmbientZone_t.h"
#include "mh2/classes/AnimSound_t.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/MusicSettings_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/tAudioCollision.h"
#include "mh2/classes/tSampleInfo.h"
#include "mh2/classes/tSound.h"

enum {
    kMaxKeyLength = 0x100,

    kCheatFunnySounds = 0x20,
    kClassFlagsWeapon = 0x3001,
    kMaxBulletImpacts = 3,       // per frame
    kMaxCollisionSamples = 2,
    kNoOcclusionSteps = 0xFF,
    kBloodOcclusionSteps = 0xFE,
    kNoAnimSoundCounter = 0xFF,

    // One-shot collisions take their counters from this range in turn.
    kFirstCollisionCounter = 0x40,
    kLastCollisionCounter = 0xFF,

    // Sample banks.
    kBankMaterial = 4,
    kBankEnvironment = 5,
    kBankWeapon = 7,

    // CWeapon_GetClass
    kWeaponClassMelee = 0,
    kWeaponClassMelee2 = 1,
    kWeaponClassThrown = 2,
    kWeaponClassGun = 3,

    // Body states of a ped.
    kBodyKick = 0x12,
    kBodyWallFirst = 0x31,
    kBodyWallLast = 0x37,

    kLastKickAnim = 0x467,  // later ones are kicks with a weapon in hand
};

// Material ids; the names are the game's.
enum Material {
    kMaterialStone = 0x01,
    kMaterialWood = 0x02,
    kMaterialMetal = 0x03,
    kMaterialTile = 0x06,
    kMaterialCar = 0x07,
    kMaterialDumpster = 0x0A,
    kMaterialStreetLight = 0x0B,
    kMaterialPedBarrier = 0x0D,
    kMaterialMetalRailing = 0x0E,
    kMaterialCeramic = 0x12,
    kMaterialPlaster = 0x13,
    kMaterialWoodHard = 0x14,
    kMaterialMetalHard = 0x15,
    kMaterialWeapon = 0x1C,
    kMaterialHalfOpenShutter = 0x1D,
    kMaterialBrick = 0x1E,
    kMaterialCan = 0x1F,
    kMaterialBottle = 0x20,
    kMaterialWoodPlank = 0x21,
    kMaterialWoodBoard = 0x22,
    kMaterialWoodDoor = 0x23,
    kMaterialWoodBigDoor = 0x24,
    kMaterialWoodThin = 0x25,
    kMaterialWoodTrunk = 0x26,
    kMaterialSmallShutter = 0x27,
    kMaterialLargeShutter = 0x28,
    kMaterialCageShutter = 0x29,
    kMaterialThickMetalPlate = 0x2A,
    kMaterialMetalPole = 0x2B,
    kMaterialMetalContainer = 0x2C,
    kMaterialTarmac = 0x30,
    kMaterialTrashCan = 0x31,
    kMaterialPedBarrierWood = 0x32,
    kMaterialPedBarrierMetal = 0x33,
    kMaterialPedBarrierStone = 0x34,
};

// Item types, named after the samples they play.
enum ItemType {
    kItemTorch = 0x06,
    kItem10 = 0x10,  // this and the other numbered ones sound like fists
    kItemKnife = 0x12,
    kItemShard = 0x13,
    kItemThrownBottle = 0x16,
    kItemCleaver = 0x18,
    kItemCrowbar = 0x1A,
    kItemSickle = 0x1B,
    kItemNightstick = 0x1C,
    kItemAxe = 0x1E,
    kItemIcePick = 0x1F,
    kItemMachete = 0x20,
    kItemSmallBat = 0x21,
    kItemPliers = 0x22,
    kItemBaseballBat = 0x23,
    kItemWoodBat = 0x24,
    kItemFireAxe = 0x25,
    kItemBaseballBatBlades = 0x27,
    kItem6Shooter = 0x28,
    kItemGlock = 0x29,
    kItemUzi = 0x2C,
    kItemUzi2 = 0x2D,
    kItemShotgun = 0x2E,
    kItemShotgunTorch = 0x2F,
    kItemDesertEagle = 0x30,
    kItemColt = 0x31,
    kItemSniperRifle = 0x32,
    kItemTranqRifle = 0x33,
    kItemSawnOff = 0x34,
    kItemThrownBrick = 0x3A,
    kItemBag = 0x3C,
    kItem53 = 0x53,
    kItem55 = 0x55,
    kItemGun5A = 0x5A,
    kItemNailgun = 0x5B,
    kItemWire = 0x5C,
    kItemThrownCan = 0x5D,
    kItemWoodenSpike = 0x5E,
    kItem61 = 0x61,
    kItemHammer = 0x63,
    kItem64 = 0x64,
    kItem65 = 0x65,
    kItem66 = 0x66,
    kItemGun6E = 0x6E,
    kItemSyringe = 0x71,
    kItemShovel = 0x72,
    kItemSledgehammer = 0x73,
    kItemStunProd = 0x74,
    kItemPen = 0x75,
    kItemAcidBottle = 0x76,
    kItemOneHandFirearm = 0x77,
    kItemTwoHandFirearm = 0x78,
    kItemCutThroatRazor = 0x79,
    kItemBlowtorch = 0x7A,
    kItemMace = 0x7B,
    kItemHedgeTrimmer = 0x7C,
    kItemMetalHook = 0x7D,
    kItemCircularSaw = 0x7E,
    kItemFlareGun = 0x7F,
    kItemCrossbow = 0x83,
    kItemNewspaper = 0x86,
    kItemMilkBottle = 0x87,
    kItemDildo = 0x88,
    kItemKatana = 0x89,
    kItemHacksaw = 0x8A,
    kItemGolfBall = 0x8B,
};

// One of the samples that a collision plays.
struct CollisionSampleChoice {
    const char* sample;
    int32_t bank;
    int32_t material;  // makes the volume depend on the intensity; -1 for none
    float volumeScale;
    float volumeVariation;  // part of the volume that is random
    float pitchVariation;   // semitones
    float unk_18;
    uint8_t reverb;
    uint8_t unk_1D[3];
    float materialVolume;
};
MH2_SIZE(CollisionSampleChoice, 0x24);

extern "C" {
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// Reads the next key of the present section; false at its end.
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);

// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D8D40 eax(s0,s1,s2,s3)
int32_t Line_HitTriangle_004D8D40(ColLine_t* line, ColTriangle_t* triangle, ColResult_t* result, float* distance);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00401000 eax()
int32_t Random_00401000();

// @abi 0x004B2090 eax(ecx,s0)
AmbientZone_t* AmbientZone_t_CopyConstructor_004B2090(AmbientZone_t* self, AmbientZone_t* other);
// @abi 0x004C63A0 void(ecx,s0,s1,s2,s3)
void cMusicManager_CrossfadeAmbientTracks_004C63A0(cMusicManager* self, int32_t from, int32_t to, float blend,
                                                   float duration);
// @abi 0x004B2B50 void(s0:b)
void AnimSound_t_InitHandlePool_004B2B50(bool force);

// @abi 0x004B89D0 st0(ecx,s0)
float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position);
// @abi 0x004D5470 st0(s0)
float GetListenerOcclusion_004D5470(const float* position);
// @abi 0x007D5FB0 al(ecx,s0,s1,s2,s3)
bool cSampleManager_GetSampleInfo_007D5FB0(cSampleManager* self, int32_t bank, const char* name, tSampleInfo* info,
                                           int32_t unused);
// Returns the volume unchanged.
// @abi 0x004BDE50 al(s0:b,s1,s2)
uint8_t cAudioManager_ComputeVolume_004BDE50(uint8_t volume, float radius, float distance);
// @abi 0x004BE590 eax(ecx)
word_t cAudioManager_GetMiscEntity_004BE590(cAudioManager* self);
// @abi 0x007D3A30 eax(ecx,s0)
int32_t cAudioManager_RandomDisplacement_007D3A30(cAudioManager* self, uint32_t range);
// @abi 0x004BDED0 st0(ecx,s0)
float cAudioManager_RandomSemitoneDisplacement_004BDED0(cAudioManager* self, float range);
// @abi 0x007D3F10 void(ecx)
void cAudioManager_AddSampleToRequestedQueue_007D3F10(cAudioManager* self);

// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00603490 eax(ecx)
word_t CWeapon_GetClass_00603490(void* self);
// @abi 0x00527BA0 eax(ecx)
word_t CWeaponCollectable_IsUsingPrimaryShot_00527BA0(CWeaponCollectable* self);
// @abi 0x00527BC0 eax(ecx)
int32_t CWeaponCollectable_IsSecondaryAnimEarly_00527BC0(CWeaponCollectable* self);
// @abi 0x00527BF0 eax(ecx)
int32_t CWeaponCollectable_IsSecondaryAnimLate_00527BF0(CWeaponCollectable* self);
// @abi 0x00527C20 eax(ecx)
int32_t CWeaponCollectable_IsFistsShotAnim7C_00527C20(CWeaponCollectable* self);
// @abi 0x00527C50 eax(ecx)
word_t CWeaponCollectable_IsUsingThirdShot_00527C50(CWeaponCollectable* self);
// @abi 0x00527C70 eax(ecx)
int32_t CWeaponCollectable_IsThirdShotAnim46D_00527C70(CWeaponCollectable* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPed* self);
// @abi 0x007CD380 eax(ecx)
int32_t CPedBodyAnim_t_IsWallCrouchAnim_007CD380(CPedBodyAnim_t* self);

// @abi 0x005BC800 eax(ecx)
const char* MaterialType_t_GetName_005BC800(MaterialType_t* self);
// The material's part of the volume of what hits it (?).
// @abi 0x005BC5B0 st0(ecx)
float Sub_005BC5B0(MaterialType_t* self);
// @abi 0x004B53E0 eax(s0:w)
const char* GetSurfaceSampleName_004B53E0(uint16_t material);
// @abi 0x004B6060 st0(ecx,s0,s1)
float cAudioManager_GetSurfaceIntensityVolume_004B6060(cAudioManager* self, uint32_t material, float intensity);
// @abi 0x004B60E0 al(ecx,s0,s1,s2,s3)
bool cAudioManager_GetCollisionSamples_004B60E0(cAudioManager* self, int32_t* numSamples,
                                                CollisionSampleChoice* samples, const tAudioCollision* collision,
                                                bool* useOcclusion);
// @abi 0x004B41E0 al(s0,s1,s2,s3,s4)
bool cAudioManager_GetShooterVsPedSample_004B41E0(int32_t* numSamples, CollisionSampleChoice* samples,
                                                  tAudioCollision* collision, bool* useOcclusion, int32_t itemType);
// @abi 0x004B4370 al(s0,s1,s2,s3,s4)
bool cAudioManager_GetShooterVsShooterSample_004B4370(int32_t* numSamples, CollisionSampleChoice* samples,
                                                      tAudioCollision* collision, bool* useOcclusion,
                                                      int32_t itemType);
// @abi 0x004B4430 al(s0,s1,s2,s3,s4)
bool cAudioManager_GetThrownVsWorldSample_004B4430(int32_t* numSamples, CollisionSampleChoice* samples,
                                                   tAudioCollision* collision, bool* useOcclusion, int32_t itemType);
// @abi 0x004B4FC0 al(s0,s1,s2,s3,s4)
bool cAudioManager_GetFistVsPedSample_004B4FC0(int32_t* numSamples, CollisionSampleChoice* samples,
                                               tAudioCollision* collision, bool* useOcclusion, word_t itemType);
// @abi 0x004B5020 al(s0,s1,s2,s3,s4)
bool cAudioManager_ReturnTrue_004B5020(int32_t* numSamples, CollisionSampleChoice* samples,
                                       tAudioCollision* collision, bool* useOcclusion, word_t itemType);
// @abi 0x004B46A0 al(s0,s1,s2,s3,s4,s5:b)
bool cAudioManager_GetMeleeVsPedSample_004B46A0(int32_t* numSamples, CollisionSampleChoice* samples,
                                                tAudioCollision* collision, bool* useOcclusion, int32_t itemType,
                                                bool blocked);
// @abi 0x007D2F30 al(s0,s1,s2,s3,s4)
bool cAudioManager_GetMeleeVsPedSampleBlocked_007D2F30(int32_t* numSamples, CollisionSampleChoice* samples,
                                                       tAudioCollision* collision, bool* useOcclusion,
                                                       int32_t itemType);

extern cAudioManager g_AudioManager_006EE908;
extern cMusicManager g_MusicManager_006FC1B8;
extern cSampleManager g_SampleManager_006FC2E0;
extern CPed* g_Player_00789490;
extern int16_t g_MaterialTypes_0077E918[];  // material id to material type
extern int32_t g_ActiveCheats_0076BE40;
extern int32_t g_NumBulletImpacts_006EE6D4;  // this frame
extern char g_FunnySampleName_006EE5D0[256];
extern uint16_t g_CollisionCounter_00695B68;

// How the shots of guns 5A and 6E sound on the world. The one at 695654 changes at random with each
// shot, by up to the step, and stays within the limits.
extern float g_ShotVolumeScale_006955D4;
extern float g_ShotUnk18_00695654;
extern float g_ShotVolumeVariation_00695B54;
extern float g_ShotPitchVariation_00695B58;
extern float g_ShotUnk18Step_00695B5C;
extern float g_ShotUnk18Max_00695B60;
extern float g_ShotUnk18Min_00695B64;
}

// Class headers keep these members as raw bytes.
static inline tSound* SampleQueue(cAudioManager* self)
{
    return (tSound*)self->sampleQueue;
}

static inline AmbientZone_t* Zones(AmbientStreamManager_t* self)
{
    return (AmbientZone_t*)self->zones;
}

static inline MaterialType_t* MaterialTypeOf(int32_t material)
{
    return (MaterialType_t*)&g_MaterialTypes_0077E918[(int16_t)material];
}

static inline void CopyPosition(float* to, const float* from)
{
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    to[3] = from[3];
}

static inline bool FunnySoundsOn()
{
    return g_ActiveCheats_0076BE40 == kCheatFunnySounds;
}

static inline bool IsWeapon(const CEntity* entity)
{
    return ((uint32_t)entity->classFlags & kClassFlagsWeapon) == kClassFlagsWeapon;
}

// Materials of items that can be thrown.
static inline bool IsThrownMaterial(int32_t material)
{
    return material == kMaterialBottle || material == kMaterialCan || material == kMaterialBrick;
}

// ---- Ambient streams ----

// Whether the key is VOLUME, or the volume key of this platform.
static inline bool IsVolumeKey(String_t* key, const String_t* platformKey)
{
    return String_t_Equals_005FDA80(key, "VOLUME") || String_t_Equals_005FDA80(key, platformKey->text);
}

// Reads the section of one of the four kinds of music that play during a level.
static inline void ReadLevelMusic(CIniFileHandler* ini, String_t* key, const String_t* platformKey,
                                  MusicSettings_t* settings, int32_t kind)
{
    while (CIniFileHandler_ReadKey_0053B190(ini, key)) {
        if (IsVolumeKey(key, platformKey)) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &settings->volume[kind]);
        } else if (String_t_Equals_005FDA80(key, "FADE_IN_TIME")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &settings->fadeInTime[kind]);
        } else if (String_t_Equals_005FDA80(key, "FADE_OUT_TIME")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &settings->fadeOutTime[kind]);
        }
    }
}

// Reads a section of the level's music settings; false if the section is something else.
// @fn 0x004B1B20 al(ecx,s0,s1)
extern "C" bool AmbientStreamManager_t_ParseMusicSettings_004B1B20(AmbientStreamManager_t* self, CIniFileHandler* ini,
                                                                   String_t* section)
{
    enum { kWandering, kInvestigate, kChase, kCombat };
    MusicSettings_t* settings = (MusicSettings_t*)self->musicSettings;
    String_t key;
    String_t platformKey;
    String_t_String_t_005FDDF0(&key, kMaxKeyLength);
    String_t_String_t_005FDE50(&platformKey, "VOLUME_PC");

    bool isKnown = true;
    if (String_t_Equals_005FDA80(section, "WANDERING_MUSIC")) {
        ReadLevelMusic(ini, &key, &platformKey, settings, kWandering);
    } else if (String_t_Equals_005FDA80(section, "INVESTIGATE_MUSIC")) {
        ReadLevelMusic(ini, &key, &platformKey, settings, kInvestigate);
    } else if (String_t_Equals_005FDA80(section, "CHASE_MUSIC")) {
        ReadLevelMusic(ini, &key, &platformKey, settings, kChase);
    } else if (String_t_Equals_005FDA80(section, "COMBAT_MUSIC")) {
        ReadLevelMusic(ini, &key, &platformKey, settings, kCombat);
    } else if (String_t_Equals_005FDA80(section, "DEATH_MUSIC")) {
        while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
            if (IsVolumeKey(&key, &platformKey)) {
                CIniFileHandler_ReadInt_0053B6D0(ini, &settings->deathVolume);
            } else if (String_t_Equals_005FDA80(&key, "FADE_TIME")) {
                CIniFileHandler_ReadFloat_0053B260(ini, &settings->deathFadeTime);
            }
        }
    } else if (String_t_Equals_005FDA80(section, "LEVELEND_MUSIC")) {
        while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
            if (IsVolumeKey(&key, &platformKey)) {
                CIniFileHandler_ReadInt_0053B6D0(ini, &settings->levelEndVolume);
            }
        }
    } else {
        isKnown = false;
    }

    String_t_Dtor_005FDB40(&platformKey);
    String_t_Dtor_005FDB40(&key);
    return isKnown;
}

static inline bool IsNearlyZero(const Vec4& v)
{
    const float kEpsilon = 1e-5f;
    return fabs(v.x) <= kEpsilon && fabs(v.y) <= kEpsilon && fabs(v.z) <= kEpsilon;
}

// While the player stands in a zone, mixes the zone's two streams by how far across it he is. Once
// he has left it, the nearer stream takes over within three seconds.
// @fn 0x004B27A0 void(ecx)
extern "C" void AmbientStreamManager_t_Update_004B27A0(AmbientStreamManager_t* self)
{
    // The field as a pointer; the header has a number.
    AmbientZone_t*& currentZone = AT(AmbientZone_t*, self, 0x15F0);

    // An upright line through the player.
    const float* position = ((Clump_t*)((CEntity*)g_Player_00789490)->clump)->rootFrame->local.m[3];
    Vec4 top = {position[0], (float)(position[1] + (double)1.8f), position[2], position[3]};
    Vec4 bottom = {position[0], (float)(position[1] - (double)0.2f), position[2], position[3]};
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &top, &bottom);

    for (int32_t i = 0; i < self->numZones; i++) {
        AmbientZone_t zone;
        ColResult_t hit;
        AmbientZone_t_CopyConstructor_004B2090(&zone, &Zones(self)[i]);
        ColResult_t_Constructor_004DEB10(&hit);
        float distance = 3.0f;
        if (!Line_HitTriangle_004D8D40(&line, &zone.triangleA, &hit, &distance) &&
            !Line_HitTriangle_004D8D40(&line, &zone.triangleB, &hit, &distance)) {
            continue;
        }

        // The distance of the hit from the zone's first edge, as a part of its width.
        const float* corner = &zone.vertices[0];
        Vec4 edge = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&edge, &zone.vertices[4], corner);
        if (!IsNearlyZero(edge)) {
            float scale = (float)(1.0 / Vec3_Length_0060DA40(&edge));
            Vec3_Scale_0060D860(&edge, &edge, scale);
        }
        Vec4 toHit = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toHit, &hit.point, corner);
        float alongEdge = Vec3_Dot_0060D8E0(&toHit, &edge);
        Vec4 along = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&along, &edge, alongEdge);
        Vec4 across = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&across, &toHit, &along);

        self->blend = (float)((double)Vec3_Length_0060DA40(&across) / zone.width);
        if (self->blend < 0.0f) {
            self->blend = 0.0f;
        }
        if (self->blend > 1.0f) {
            self->blend = 1.0f;
        }
        cMusicManager_CrossfadeAmbientTracks_004C63A0(&g_MusicManager_006FC1B8, zone.fromTrack, zone.toTrack,
                                                      self->blend, 0.0f);
        currentZone = &Zones(self)[i];
        self->insideZone = true;
        return;
    }

    if (self->insideZone && currentZone != nullptr) {
        cMusicManager_CrossfadeAmbientTracks_004C63A0(&g_MusicManager_006FC1B8, currentZone->fromTrack,
                                                      currentZone->toTrack, self->blend < 0.5f ? 0.0f : 1.0f, 3.0f);
        currentZone = nullptr;
    }
    self->insideZone = false;
}

// ---- Animation sounds and blood ----

// Empties the entry. The bank, framesPlayed, entityStatusIndex and stopRequested stay as they are.
// @fn 0x004B3050 void(ecx)
extern "C" void AnimSound_t_Reset_004B3050(AnimSound_t* self)
{
    self->estimatedVolume = 0.0f;
    self->flags = 0;
    self->handle = nullptr;
    self->sampleName = nullptr;
    self->id = 0;
    self->position[3] = 0.0f;
    self->position[2] = 0.0f;
    self->position[1] = 0.0f;
    self->position[0] = 0.0f;
    self->entity = nullptr;
    self->volume = 0;
    self->userData = 0;
    self->radius = 0;
    self->counter = kNoAnimSoundCounter;
    AnimSound_t_InitHandlePool_004B2B50(false);
}

// Plays the sound of a blood or fire effect at a position. Does nothing for counter 0. If the name
// is not a known one, the sample index is left over from the stack (the original's bug).
// @fn 0x004B3DF0 void(s0,s1,s2:b)
extern "C" void cAudioManager_PlayBloodSplat_004B3DF0(const char* sampleName, const float* position, uint8_t counter)
{
    if (counter == 0) {
        return;
    }
    cAudioManager* audio = &g_AudioManager_006EE908;
    tSound* sample = SampleQueue(audio);
    float distance = (float)sqrt(cAudioManager_GetDistanceSquared_004B89D0(audio, position));
    float occlusion = GetListenerOcclusion_004D5470(position);

    sample->bankIndex = kBankEnvironment;
    const char* known = nullptr;
    if (FunnySoundsOn()) {
        if (strcmp(sampleName, "LBLOODA_X") == 0) {
            known = "LBLOODA_X";
        } else if (strcmp(sampleName, "LBLOODF_X") == 0) {
            known = "LBLOODF_X";
        }
    } else {
        if (strcmp(sampleName, "LBLOODA") == 0) {
            known = "LBLOODA";
        } else if (strcmp(sampleName, "LBLOODF") == 0) {
            known = "LBLOODF";
        }
    }
    if (known == nullptr && strcmp(sampleName, "BURNFLA") == 0) {
        known = "BURNFLA";
    }
    tSampleInfo info;
    if (known != nullptr) {
        cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, kBankEnvironment, known, &info, 1);
    }

    CopyPosition(sample->position, position);
    sample->distance = distance;
    uint8_t volume = cAudioManager_ComputeVolume_004BDE50(100, 20.0f, distance);
    float audible = (float)(occlusion * 4.0);
    sample->occlusion = audible > 1.0f ? 1.0f : audible;
    sample->occlusionSteps = kBloodOcclusionSteps;
    sample->volume = (uint8_t)(int32_t)((double)sample->occlusion * volume);
    sample->entityIndex = (int32_t)cAudioManager_GetMiscEntity_004BE590(audio);
    sample->sampleIndex = info.index;
    sample->counter = counter;
    sample->pitch = 0.0f;
    sample->is2D = 0;
    sample->speedMultiplier = 0.0f;
    sample->releasingVolumeModifier = 0;
    sample->loopCount = 0;
    sample->radius = 20.0f;
    sample->releaseTimer = 120;
    sample->emittingVolume = 100;
    sample->loopStart = 0;
    sample->loopEnd = -1;
    sample->releasingSound = 0;
    sample->reverb = 1;
    sample->handle = nullptr;
    sample->reflectionDelay = 0;
    sample->requireReflection = 0;
    cAudioManager_AddSampleToRequestedQueue_007D3F10(audio);
}

// ---- Collisions ----

// Samples for a bullet that hits the world, or for hitting the world with a gun. True without a
// sample when enough bullets have hit something in this frame.
// @fn 0x004B5030 al(s0,s1,s2,s3)
extern "C" bool cAudioManager_GetShooterVsWorldSample_004B5030(int32_t* numSamples, CollisionSampleChoice* samples,
                                                               tAudioCollision* collision, bool* useOcclusion)
{
    (void)useOcclusion;
    if (g_NumBulletImpacts_006EE6D4 >= kMaxBulletImpacts) {
        return true;
    }

    CEntity* entity;
    int32_t material;  // of what was hit
    if (collision->surface1 == kMaterialWeapon) {
        entity = (CEntity*)collision->entity1;
        material = collision->surface2;
    } else if (collision->surface2 == kMaterialWeapon) {
        entity = (CEntity*)collision->entity2;
        material = collision->surface1;
    } else {
        return false;
    }
    if (!IsWeapon(entity) || entity == nullptr) {
        return false;
    }
    CWeaponCollectable* weapon = (CWeaponCollectable*)entity;
    void* primaryShot = weapon->primaryShot;
    if (primaryShot == nullptr) {
        return false;
    }
    int32_t itemType = CCollectable_GetType_00526960((CCollectable*)weapon);
    if (CWeapon_GetClass_00603490(primaryShot) != kWeaponClassGun) {
        return false;
    }

    if (CWeaponCollectable_IsUsingPrimaryShot_00527BA0(weapon)) {
        samples[0].pitchVariation = 0.085f;
        samples[0].bank = kBankWeapon;
        if (itemType == kItemGun6E || itemType == kItemGun5A) {
            samples[0].volumeScale = g_ShotVolumeScale_006955D4;
            samples[0].unk_18 = g_ShotUnk18_00695654;
            samples[0].volumeVariation = g_ShotVolumeVariation_00695B54;
            samples[0].pitchVariation = g_ShotPitchVariation_00695B58;
            float change = (float)((Random_00401000() & 0x3FF) * (1.0 / 1024.0) * g_ShotUnk18Step_00695B5C);
            g_ShotUnk18_00695654 = (float)((change + 1.0) * g_ShotUnk18_00695654);
            if (g_ShotUnk18Max_00695B60 < g_ShotUnk18_00695654) {
                g_ShotUnk18_00695654 = g_ShotUnk18Max_00695B60;
            } else if (g_ShotUnk18Min_00695B64 > g_ShotUnk18_00695654) {
                g_ShotUnk18_00695654 = g_ShotUnk18Min_00695B64;
            }
            samples[0].bank = kBankWeapon;
            samples[0].sample = "BULLET_RICOCHET_WOOD";
            *numSamples += 1;
            return true;
        }

        switch (material) {
        case kMaterialStone:
        case kMaterialTile:
        case kMaterialCeramic:
        case kMaterialPlaster:
        case kMaterialTarmac:
        case kMaterialPedBarrierStone:
            samples[0].sample = "BULLET_RICOCHET_STONE";
            break;
        case kMaterialMetal:
        case kMaterialCar:
        case kMaterialDumpster:
        case kMaterialSmallShutter:
        case kMaterialLargeShutter:
        case kMaterialCageShutter:
        case kMaterialTrashCan:
            samples[0].sample = "BULLET_IMPACT_METAL";
            break;
        case kMaterialStreetLight:
        case kMaterialMetalRailing:
        case kMaterialMetalHard:
        case kMaterialThickMetalPlate:
        case kMaterialMetalPole:
        case kMaterialMetalContainer:
        case kMaterialPedBarrierMetal:
            samples[0].sample = "BULLET_RICOCHET_METAL";
            break;
        default:
            samples[0].unk_18 = 0.672f;
            samples[0].sample = "BULLET_RICOCHET_WOOD";
            break;
        case kMaterialWood:
        case kMaterialWoodHard:
        case kMaterialHalfOpenShutter:
        case kMaterialWoodPlank:
        case kMaterialWoodBoard:
        case kMaterialWoodDoor:
        case kMaterialWoodBigDoor:
        case kMaterialWoodThin:
        case kMaterialWoodTrunk:
        case kMaterialPedBarrierWood:
            samples[0].sample = "BULLET_RICOCHET_WOOD";
            break;
        }
        samples[0].bank = kBankWeapon;
        *numSamples += 1;
        g_NumBulletImpacts_006EE6D4 += 1;
        return true;
    }

    if (CWeaponCollectable_IsThirdShotAnim46D_00527C70(weapon) ||
        !CWeaponCollectable_IsUsingThirdShot_00527C50(weapon)) {
        return false;
    }
    switch (itemType) {
    case kItem6Shooter:
    case kItemColt:
    case kItemNailgun:
        samples[0].sample = "SHOOTER_COLLISION_SINGLEHAND";
        break;
    case kItemGlock:
    case kItemDesertEagle:
        samples[0].sample = "SHOOTER_COLLISION_TWOHAND";
        break;
    case kItemUzi:
    case kItemUzi2:
        samples[0].sample = "UZI_HIT_WALL";
        break;
    case kItemShotgun:
        samples[0].sample = "SHOTGUN_HIT_WALL";
        break;
    case kItemShotgunTorch:
        samples[0].sample = "SHOTGUN_TORCH_HIT_WALL";
        break;
    case kItemSniperRifle:
        samples[0].sample = "SNIPERRIFLE_HIT_WALL";
        break;
    case kItemTranqRifle:
        samples[0].sample = "TRANQRIFLE_HIT_WALL";
        break;
    case kItemSawnOff:
        samples[0].sample = "SAWNOFF_HIT_WALL";
        break;
    case kItemFlareGun:
        samples[0].sample = "FLAREGUN_HIT_WALL";
        break;
    case kItemCrossbow:
        samples[0].sample = "CROSSBOW_HIT_WALL";
        break;
    default:
        return false;
    }
    samples[0].bank = kBankWeapon;
    samples[1].sample = MaterialType_t_GetName_005BC800(MaterialTypeOf(material));
    samples[1].bank = kBankMaterial;
    *numSamples += 2;
    return true;
}

static inline bool IsItemMaterial(int32_t material)
{
    return material == kMaterialWeapon || IsThrownMaterial(material);
}

// Samples for a ped that is hit by a weapon, by the weapon's class and the shot in use. False if
// there are none.
// @fn 0x007D3020 al(ecx,s0,s1,s2,s3)
extern "C" bool cAudioManager_GetWeaponVsPedSample_007D3020(cAudioManager* self, int32_t* numSamples,
                                                            CollisionSampleChoice* samples, tAudioCollision* collision,
                                                            bool* useOcclusion)
{
    (void)self;
    CEntity* entity;
    if (IsItemMaterial(collision->surface1)) {
        entity = (CEntity*)collision->entity1;
    } else if (IsItemMaterial(collision->surface2)) {
        entity = (CEntity*)collision->entity2;
    } else {
        return false;
    }
    if (!IsWeapon(entity) || entity == nullptr) {
        return false;
    }
    CWeaponCollectable* weapon = (CWeaponCollectable*)entity;
    void* primaryShot = weapon->primaryShot;
    if (primaryShot == nullptr) {
        return false;
    }
    int32_t itemType = CCollectable_GetType_00526960((CCollectable*)weapon);

    if (CWeapon_GetClass_00603490(primaryShot) == kWeaponClassGun) {
        if (CWeaponCollectable_IsUsingPrimaryShot_00527BA0(weapon)) {
            return cAudioManager_GetShooterVsPedSample_004B41E0(numSamples, samples, collision, useOcclusion, itemType);
        }
        if (CWeaponCollectable_IsSecondaryAnimEarly_00527BC0(weapon)) {
            return cAudioManager_GetFistVsPedSample_004B4FC0(numSamples, samples, collision, useOcclusion,
                                                             (word_t)itemType);
        }
        if (CWeaponCollectable_IsSecondaryAnimLate_00527BF0(weapon) ||
            CWeaponCollectable_IsUsingThirdShot_00527C50(weapon)) {
            return cAudioManager_GetShooterVsShooterSample_004B4370(numSamples, samples, collision, useOcclusion,
                                                                    itemType);
        }
        return false;
    }

    // Against a wall the player cannot throw, so the item is used as a melee weapon (?).
    if (CWeapon_GetClass_00603490(primaryShot) == kWeaponClassThrown) {
        CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)g_Player_00789490->m_pBodyAnim;
        int32_t state = bodyAnim->currentState;
        if ((state < kBodyWallFirst || state > kBodyWallLast) &&
            (uint8_t)CPedBodyAnim_t_IsWallCrouchAnim_007CD380(bodyAnim) == 0) {
            if (CWeaponCollectable_IsUsingPrimaryShot_00527BA0(weapon)) {
                return cAudioManager_GetThrownVsWorldSample_004B4430(numSamples, samples, collision, useOcclusion,
                                                                     itemType);
            }
            if (CWeaponCollectable_IsSecondaryAnimLate_00527BF0(weapon)) {
                return cAudioManager_GetMeleeVsPedSampleBlocked_007D2F30(numSamples, samples, collision, useOcclusion,
                                                                         itemType);
            }
            return false;
        }
    }

    if (CWeapon_GetClass_00603490(primaryShot) != kWeaponClassMelee &&
        CWeapon_GetClass_00603490(primaryShot) != kWeaponClassMelee2) {
        CWeapon_GetClass_00603490(primaryShot);  // the original asks once more and ignores the answer
        return false;
    }
    if (CWeaponCollectable_IsUsingPrimaryShot_00527BA0(weapon)) {
        return cAudioManager_GetMeleeVsPedSample_004B46A0(numSamples, samples, collision, useOcclusion, itemType, false);
    }
    bool isFist = CWeaponCollectable_IsSecondaryAnimEarly_00527BC0(weapon) != 0;
    if (!isFist) {
        if (CWeaponCollectable_IsSecondaryAnimLate_00527BF0(weapon)) {
            return cAudioManager_GetMeleeVsPedSampleBlocked_007D2F30(numSamples, samples, collision, useOcclusion,
                                                                     itemType);
        }
        isFist = CWeaponCollectable_IsFistsShotAnim7C_00527C20(weapon) != 0;
    }
    if (isFist) {
        return cAudioManager_GetFistVsPedSample_004B4FC0(numSamples, samples, collision, useOcclusion,
                                                         (word_t)itemType);
    }
    if (CWeaponCollectable_IsUsingThirdShot_00527C50(weapon)) {
        return cAudioManager_ReturnTrue_004B5020(numSamples, samples, collision, useOcclusion, (word_t)itemType);
    }
    return false;
}

// What a melee weapon sounds like when it hits the world, or null.
static inline const char* MeleeSample(int32_t itemType)
{
    switch (itemType) {
    case kItemTorch: return "TORCH_MELEE_COLLISION";
    case kItem10:
    case kItem53:
    case kItem55:
    case kItem61:
    case kItem64:
    case kItem65:
    case kItem66:
    case kItemGolfBall: return "FISTS_MELEE_COLLISION";
    case kItemKnife: return "KNIFE_MELEE_COLLISION";
    case kItemShard: return "SHARD_MELEE_COLLISION";
    case kItemCleaver: return "CLEAVER_MELEE_COLLISION";
    case kItemCrowbar: return "CROWBAR_MELEE_COLLISION";
    case kItemSickle: return "SICKLE_MELEE_COLLISION";
    case kItemNightstick: return "NIGHTSTICK_MELEE_COLLISION";
    case kItemAxe: return "AXE_MELEE_COLLISION_AXE";
    case kItemIcePick: return "ICEPICK_MELEE_COLLISION";
    case kItemMachete: return "MACHETE_MELEE_COLLISION";
    case kItemSmallBat: return "SMALL_BAT_MELEE_COLLISION";
    case kItemPliers: return "PLIERS_MELEE_COLLISION";
    case kItemBaseballBat: return "BASEBALL_BAT_MELEE_COLLISION";
    case kItemWoodBat: return "WOOD_BAT_MELEE_COLLISION";
    case kItemFireAxe: return "FIREAXE_MELEE_COLLISION";
    case kItemBaseballBatBlades: return "BASEBALL_BAT_BLADES_MELEE_COLLISION";
    case kItemBag: return "BAG_MELEE_COLLISION";
    case kItemWire: return "WIRE_MELEE_COLLISION";
    case kItemWoodenSpike: return "WOODEN_SPIKE_MELEE_COLLISION";
    case kItemHammer: return "HAMMER_MELEE_COLLISION";
    case kItemSyringe: return "SYRINGE_MELEE_COLLISION";
    case kItemShovel: return "SHOVEL_MELEE_COLLISION";
    case kItemSledgehammer: return "SLEDGEHAMMER_MELEE_COLLISION";
    case kItemStunProd: return "STUNPROD_MELEE_COLLISION";
    case kItemPen: return "PEN_MELEE_COLLISION";
    case kItemAcidBottle: return "ACIDBOTTLE_MELEE_COLLISION";
    case kItemOneHandFirearm: return "1HFIREARM_MELEE_COLLISION";
    case kItemTwoHandFirearm: return "2HFIREARM_MELEE_COLLISION";
    case kItemCutThroatRazor: return "CUTTHROATRAZOR_MELEE_COLLISION";
    case kItemBlowtorch: return "BLOWTORCH_MELEE_COLLISION";
    case kItemMace: return "MACE_MELEE_COLLISION";
    case kItemHedgeTrimmer: return "HEDGETRIMMER_MELEE_COLLISION";
    case kItemMetalHook: return "METALHOOK_MELEE_COLLISION";
    case kItemCircularSaw: return "CIRCULARSAW_MELEE_COLLISION";
    case kItemNewspaper: return "NEWSPAPER_MELEE_COLLISION";
    case kItemMilkBottle: return "MILKBOTTLE_MELEE_COLLISION";
    case kItemDildo: return "DILDO_MELEE_COLLISION";
    case kItemKatana: return "KATANA_MELEE_COLLISION";
    case kItemHacksaw: return "HACKSAW_MELEE_COLLISION";
    default: return nullptr;
    }
}

// Copies a string and returns the end of the copy.
static inline char* CopyText(char* to, const char* from)
{
    while (*from != '\0') {
        *to++ = *from++;
    }
    *to = '\0';
    return to;
}

// The cheat's samples for a collision that has none of its own. Always false, so the caller goes on
// as if nothing had been chosen.
static inline bool ChooseFunnySamples(CollisionSampleChoice* samples)
{
    if (!FunnySoundsOn() || samples[0].sample == nullptr) {
        return false;
    }
    if (strstr(samples[0].sample, "MELEE_COLLISION") != nullptr) {
        samples[0].sample = "PUNCH_PED_BODY_X";
    } else {
        char* end = CopyText(g_FunnySampleName_006EE5D0, samples[0].sample);
        CopyText(end, "_X");
        samples[0].sample = g_FunnySampleName_006EE5D0;
    }
    samples[1].bank = kBankEnvironment;
    samples[1].sample = "POOP";
    samples[0].bank = kBankEnvironment;
    return false;
}

// Samples for a melee weapon or a thrown item that hits the world: one of the item and one of what
// it hits. False if there are none.
// @fn 0x004B5A50 al(ecx,s0,s1,s2,s3)
extern "C" bool cAudioManager_GetWeaponVsWorldSample_004B5A50(cAudioManager* self, int32_t* numSamples,
                                                              CollisionSampleChoice* samples,
                                                              tAudioCollision* collision, bool* useOcclusion)
{
    (void)self;
    (void)useOcclusion;
    samples[0].sample = "";
    samples[1].sample = "";
    int32_t surface1 = collision->surface1;
    int32_t surface2 = collision->surface2;

    CWeaponCollectable* weapon = nullptr;
    int32_t material = 0;  // of what was hit
    if (surface1 == kMaterialWeapon) {
        if (IsWeapon((CEntity*)collision->entity1)) {
            weapon = (CWeaponCollectable*)collision->entity1;
        }
        material = surface2;
    } else if (surface2 == kMaterialWeapon) {
        if (IsWeapon((CEntity*)collision->entity2)) {
            weapon = (CWeaponCollectable*)collision->entity2;
        }
        material = surface1;
    }

    if (weapon != nullptr && weapon->primaryShot != nullptr) {
        void* primaryShot = weapon->primaryShot;
        int32_t itemType = CCollectable_GetType_00526960((CCollectable*)weapon);
        if ((CWeapon_GetClass_00603490(primaryShot) != kWeaponClassMelee &&
             CWeapon_GetClass_00603490(primaryShot) != kWeaponClassMelee2) ||
            surface1 == kMaterialPedBarrier) {
            return ChooseFunnySamples(samples);
        }
        if (CWeaponCollectable_IsUsingPrimaryShot_00527BA0(weapon) ||
            CWeaponCollectable_IsUsingThirdShot_00527C50(weapon)) {
            const char* sample = MeleeSample(itemType);
            if (sample == nullptr) {
                return false;
            }
            samples[0].sample = sample;
            samples[0].bank = kBankWeapon;
            samples[1].sample = GetSurfaceSampleName_004B53E0((uint16_t)material);
            samples[1].bank = kBankMaterial;
            samples[0].materialVolume = Sub_005BC5B0(MaterialTypeOf(material));
            *numSamples += 2;
            return true;
        }
        if (CWeaponCollectable_IsSecondaryAnimEarly_00527BC0(weapon)) {
            samples[0].unk_18 = 0.8f;
            samples[0].sample = "PUNCH_PED_BODY";
            samples[0].bank = kBankWeapon;
            samples[1].sample = GetSurfaceSampleName_004B53E0((uint16_t)material);
            samples[1].bank = kBankMaterial;
            *numSamples += 2;
            return true;
        }
        if (CWeaponCollectable_IsSecondaryAnimLate_00527BF0(weapon)) {
            return false;
        }
        if (CWeaponCollectable_IsUsingThirdShot_00527C50(weapon)) {
            return true;
        }
        return ChooseFunnySamples(samples);
    }

    // No weapon took part, but the player may have thrown something.
    CPed* player = g_Player_00789490;
    if (player == nullptr) {
        return ChooseFunnySamples(samples);
    }
    CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(player);
    if (item == nullptr || (CCollectable_GetType_00526960(item) != kItemThrownBottle &&
                            CCollectable_GetType_00526960(item) != kItemThrownCan &&
                            CCollectable_GetType_00526960(item) != kItemThrownBrick)) {
        return ChooseFunnySamples(samples);
    }
    int32_t itemMaterial;
    if (IsThrownMaterial(surface1)) {
        itemMaterial = surface1;
        material = surface2;
    } else if (IsThrownMaterial(surface2)) {
        itemMaterial = surface2;
        material = surface1;
    } else {
        return false;
    }

    CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)player->m_pBodyAnim;
    if (bodyAnim->currentState == kBodyKick && bodyAnim->animIds[kBodyKick] <= kLastKickAnim) {
        samples[0].sample = "PUNCH_PED_BODY";
        samples[0].bank = kBankWeapon;
    } else if (FunnySoundsOn()) {
        samples[0].sample = "DUCKY";
        samples[0].bank = kBankEnvironment;
    } else {
        // The original first chooses MILKBOTTLE_MELEE_COLLISION for a bottle, but then goes on to the
        // can's sample (its bug).
        samples[0].sample = itemMaterial == kMaterialBrick ? "BRICK_THROWER_COLLISION" : "CAN_THROWER_COLLISION";
        samples[0].bank = kBankWeapon;
    }
    samples[1].sample = GetSurfaceSampleName_004B53E0((uint16_t)material);
    samples[1].pitchVariation = (float)(samples[1].pitchVariation * 0.25);
    samples[1].bank = kBankMaterial;
    *numSamples += 2;
    return true;
}

// Plays the samples of a collision. When none were chosen, both materials sound, each as loud as the
// other one makes it.
// @fn 0x004B6270 void(ecx,s0)
extern "C" void cAudioManager_ProcessOneShotCollision_004B6270(cAudioManager* self, tAudioCollision* collision)
{
    tSound* queued = SampleQueue(self);
    int32_t numSamples = 0;
    CollisionSampleChoice samples[kMaxCollisionSamples];
    for (int32_t i = 0; i < kMaxCollisionSamples; i++) {
        samples[i].reverb = 1;
        samples[i].unk_18 = 1.0f;
        samples[i].material = -1;
        samples[i].volumeScale = 1.0f;
        samples[i].bank = 0;
        samples[i].materialVolume = 1.0f;
        samples[i].pitchVariation = 0.0f;
        samples[i].volumeVariation = 0.0f;
    }
    float occlusion = 1.0f;
    bool useOcclusion = true;

    if (!cAudioManager_GetCollisionSamples_004B60E0(self, &numSamples, samples, collision, &useOcclusion)) {
        if (numSamples < 0) {
            return;
        }
        samples[0].material = collision->surface1;
        samples[1].material = collision->surface2;
        MaterialType_t* type = MaterialTypeOf(collision->surface1);
        MaterialType_t* otherType = MaterialTypeOf(collision->surface2);
        CollisionSampleChoice* choice = &samples[numSamples];
        numSamples += 2;
        for (int32_t i = 0; i < 2; i++) {
            choice->sample = MaterialType_t_GetName_005BC800(type);
            choice->bank = kBankMaterial;
            if (strcmp(choice->sample, "BOTTLE") == 0) {
                choice->sample = nullptr;
            }
            choice->materialVolume = Sub_005BC5B0(otherType);
            choice->reverb = 1;
            choice++;
            MaterialType_t* next = otherType;
            otherType = type;
            type = next;
        }
    }

    if (useOcclusion) {
        occlusion = GetListenerOcclusion_004D5470(collision->position);
    }

    for (int32_t i = 0; i < numSamples; i++) {
        CollisionSampleChoice* choice = &samples[i];
        float intensityVolume = 1.0f;
        if (choice->material > 0) {
            intensityVolume = cAudioManager_GetSurfaceIntensityVolume_004B6060(self, (uint32_t)choice->material,
                                                                               collision->intensity1);
        }
        if (FunnySoundsOn() && IsThrownMaterial(samples[0].material) && samples[0].bank == kBankMaterial) {
            samples[0].sample = "DUCKY";
            samples[0].bank = kBankEnvironment;
        }

        tSampleInfo info;
        cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, choice->bank, choice->sample, &info, 1);
        float loudness = (float)((double)info.volume * intensityVolume * occlusion * choice->materialVolume);
        if (!(loudness > 0.0f)) {
            continue;
        }
        float radius = (float)info.radius;
        if (i == 0) {
            queued->distance = collision->distanceSquared == 0.0f ? 0.0f : (float)sqrt(collision->distanceSquared);
        }

        uint8_t emittingVolume = (uint8_t)(int32_t)loudness;
        queued->volume = cAudioManager_ComputeVolume_004BDE50(emittingVolume, radius, queued->distance);
        uint32_t range = (uint32_t)(int64_t)((double)queued->volume * choice->volumeVariation);
        uint8_t displacement = (uint8_t)cAudioManager_RandomDisplacement_007D3A30(self, range);
        uint8_t varied = (uint8_t)(displacement + queued->volume);
        queued->volume = (uint8_t)(int32_t)((double)varied * choice->volumeScale);
        if (queued->volume == 0) {
            continue;
        }

        queued->sampleIndex = info.index;
        queued->pitch = cAudioManager_RandomSemitoneDisplacement_004BDED0(self, choice->pitchVariation);
        queued->counter = g_CollisionCounter_00695B68;
        CopyPosition(queued->position, collision->position);
        queued->is2D = 0;
        queued->loopStart = 0;
        queued->speedMultiplier = 4.0f;
        queued->loopCount = 1;
        queued->radius = radius;
        queued->releasingSound = 1;
        queued->occlusion = -1.0f;
        queued->bankIndex = (uint8_t)choice->bank;
        queued->releasingVolumeModifier = 11;
        queued->emittingVolume = emittingVolume;
        queued->loopEnd = -1;
        queued->reverb = choice->reverb;
        queued->occlusionSteps = kNoOcclusionSteps;
        cAudioManager_AddSampleToRequestedQueue_007D3F10(self);

        g_CollisionCounter_00695B68 += 1;
        if (g_CollisionCounter_00695B68 > kLastCollisionCounter) {
            g_CollisionCounter_00695B68 = kFirstCollisionCounter;
        }
    }
}
