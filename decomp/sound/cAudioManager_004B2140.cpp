// The audio manager's larger jobs: reading a level's sound settings, servicing the sounds of
// animations, choosing the samples of a melee hit, and probing the walls around the listener.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AmbientStreamManager_t.h"
#include "mh2/classes/AmbientZone_t.h"
#include "mh2/classes/AnimSoundQueue_t.h"
#include "mh2/classes/AnimSound_t.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/MusicSettings_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/tAudioCollision.h"
#include "mh2/classes/tSampleInfo.h"

enum {
    kMaxKeyLength = 0x100,
    kTrackNone = -1,
    kTrackFileOffset = 4,  // stream n of the file is track n + 4
    kDefaultStreamVolume = 0x7F,

    kCheatFunnySounds = 0x20,
    kPlayerFreeLook = 0x40000,

    // CEntity::classFlags
    kClassFlagsPed = 0xF,
    kClassFlagsWeapon = 0x3001,

    // Flags of AnimSound_t.
    kSoundOneShot = 0x02,
    kSoundStarted = 0x04,

    // What the entity's animation is told about its sound (?).
    kSoundStatusNone = 0,
    kSoundStatusStop = 3,
    kSoundStatusEnded = 4,

    // Sample banks.
    kBankEnvironment = 5,
    kBankWeapon = 7,

    // Torso states of a ped; the block states are guessed from their use here (?).
    kTorsoMeleeAttack1 = 6,
    kTorsoMeleeAttack2 = 7,
    kTorsoMeleeAttack3 = 8,
    kTorsoBlockFirst = 0x15,
    kTorsoBlockLast = 0x17,

    // Body states of a ped.
    kBodyDamage = 0x0D,
    kBodyKick = 0x12,

    // Damage animations of a ped that blocks (?).
    kAnimBlockedA = 0x268,
    kAnimBlockedB = 0x269,
    kAnimBlockedFirst = 0x27F,
    kAnimBlockedLast = 0x292,

    kFirstStrongAttack1Anim = 0x6F,
    kFirstFaceAttack3Anim = 0x9C,

    kProbeRayMask = 0x3210,
    kNumProbes = 20,
    kNumProbePairs = 10,  // a probe and the one opposite are cast together
    kFramesPerProbe = 8,
};

// Materials of items.
enum Material {
    kMaterialWeapon = 0x1C,
    kMaterialBrick = 0x1E,
    kMaterialCan = 0x1F,
    kMaterialBottle = 0x20,
};

// Item types, named after the samples they play.
enum ItemType {
    kItemTorch = 0x06,
    kItem10 = 0x10,  // sounds like fists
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
    kItemThrownBrick = 0x3A,
    kItemBag = 0x3C,
    kItemGun5A = 0x5A,
    kItemWire = 0x5C,
    kItemThrownCan = 0x5D,
    kItemWoodenSpike = 0x5E,
    kItem60 = 0x60,
    kItem62 = 0x62,
    kItemHammer = 0x63,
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
    kItemNewspaper = 0x86,
    kItemMilkBottle = 0x87,
    kItemDildo = 0x88,
    kItemKatana = 0x89,
    kItemHacksaw = 0x8A,
    kItemGolfBall = 0x8B,
    kItem8C = 0x8C,
    kItem8D = 0x8D,
};

static const float kNoHitDistance = 3.4028234663852886e+38f;  // FLT_MAX
static const double kPi = 3.1415927410125732;                 // a float's pi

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

struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

extern "C" {
// @abi 0x005FDEC0 eax(s0,s1,s2)
String_t* ConcatStringCString_005FDEC0(String_t* result, const String_t* left, const char* right);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);

// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B8F0 void(ecx,s0)
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x0053B490 eax(ecx,s0,s1,s2)
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);

// @abi 0x004B1B20 al(ecx,s0,s1)
bool AmbientStreamManager_t_ParseMusicSettings_004B1B20(AmbientStreamManager_t* self, CIniFileHandler* ini,
                                                        String_t* section);
// @abi 0x004B1A00 eax(s0)
int32_t AmbientStreamManager_t_IsAmbientStreamIndex_004B1A00(int32_t track);
// @abi 0x004B2040 eax(ecx)
void* AmbientZone_t_Constructor_004B2040(AmbientZone_t* self);
// @abi 0x004B1A30 eax(ecx,s0)
AmbientZone_t* AmbientZone_t_CopyFrom_004B1A30(AmbientZone_t* self, const AmbientZone_t* other);
// @abi 0x004C6CE0 void(ecx,eax)
void MusicSettings_t_Constructor_004C6CE0(MusicSettings_t* self, word_t unused);
// @abi 0x004C8370 void(ecx,s0)
void MusicSettings_t_MergeFrom_004C8370(cMusicManager* self, const MusicSettings_t* from);
// @abi 0x004C6350 void(ecx,s0)
void cMusicManager_StartAmbientTrack_004C6350(cMusicManager* self, int32_t track);
// @abi 0x004C6480 void(ecx,s0,s1,s2)
void cMusicManager_SetAmbientTrackSettings_004C6480(cMusicManager* self, word_t track, word_t volume, word_t a3);

// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x004CB640 void(ecx,s0)
void cSpeechManager_SetDirectorName_004CB640(cSpeechManager* self, String_t* name);
// @abi 0x004CB660 void(ecx,s0)
void cSpeechManager_SetField3414_004CB660(cSpeechManager* self, word_t value);
// @abi 0x004CB680 void(ecx,s0)
void cSpeechManager_SetField3418_004CB680(cSpeechManager* self, word_t value);
// @abi 0x004CB6A0 void(ecx,s0)
void cSpeechManager_SetField341C_004CB6A0(cSpeechManager* self, word_t value);

// @abi 0x004DEA80 void(ecx)
void ColTriangle_t_ComputeNormal_004DEA80(ColTriangle_t* self);
// @abi 0x004DE980 void(ecx)
void ColTriangle_t_ComputeDominantAxis_004DE980(ColTriangle_t* self);

// @abi 0x004BE4D0 eax(s0)
word_t HandleIsFinished_004BE4D0(word_t handle);
// @abi 0x007D5FB0 al(ecx,s0,s1,s2,s3)
bool cSampleManager_GetSampleInfo_007D5FB0(cSampleManager* self, int32_t bank, const char* name, tSampleInfo* info,
                                           int32_t unused);
// @abi 0x007D3C20 void(ecx,s0,s1,s2,s3:b)
void cAudioManager_StopSample_007D3C20(cAudioManager* self, uint32_t counter, int32_t sample, uint32_t bank,
                                       bool muteOnly);
// @abi 0x004B2C10 void(ecx)
void AnimSound_t_FreeHandle_004B2C10(AnimSound_t* self);
// @abi 0x004B2C90 eax(ecx,s0)
void* AnimSound_t_CopyFrom_004B2C90(AnimSound_t* self, const AnimSound_t* other);
// @abi 0x004B3050 void(ecx)
void AnimSound_t_Reset_004B3050(AnimSound_t* self);
// @abi 0x004B2D10 void(ecx)
void cAudioManager_SetupAnimSoundSample_004B2D10(cAudioManager* self);
// Returns 0 if the sound is over before it could start.
// @abi 0x007D2D20 eax(ecx,s0:b)
int32_t cAudioManager_ProcessNewAnimSound_007D2D20(cAudioManager* self, uint8_t index);
// @abi 0x004C2650 void(ecx,s0:b)
void cAudioManager_ProcessScriptLoop_004C2650(cAudioManager* self, uint8_t index);
// @abi 0x007D2BD0 void(ecx,s0:b)
void cAudioManager_ProcessAnimSoundOneShot_007D2BD0(cAudioManager* self, uint8_t index);

// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);

// @abi 0x005C31C0 eax(s0:b)
void* GetWorld_005C31C0(bool mainWorld);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const void* other);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(void* self, const void* axis, float angle);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(void* self, const void* other);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* a);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x00422760 st0(ecx,s0)
float AngleBetweenVectorsDeg_00422760(const void* a, const void* b);
// @abi 0x0041A2E0 eax(s0)
int32_t FloorToInt_0041A2E0(float x);

// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00414D40 void(ecx,s0,s1)
void ColLine_t_Set_00414D40(ColLine_t* self, const void* start, const void* end);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x00434A8C eax(ecx,s0,s1,s2,s3,s4:b)
int32_t ColLine_t_HitAll_00434A8C(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                  int32_t boundsOnly, uint8_t filterByMaterial);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distanceSquared);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004DEBD0 ax(ecx)
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);
// @abi 0x004DD7E0 void()
void SortQueryResults_004DD7E0();
// Whether the material stops sound (?).
// @abi 0x005BC570 al(ecx)
uint8_t Sub_005BC570(MaterialType_t* self);

extern CIniFileHandler g_IniFileHandler_006ECD10;
extern cMusicManager g_MusicManager_006FC1B8;
extern cSampleManager g_SampleManager_006FC2E0;
extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern int32_t g_ActiveCheats_0076BE40;
extern int32_t g_LevelNumber_006ECBA0;
extern LevelName g_LevelFolders_006EB580[];
extern String_t g_LevelsPath_007595E4;
extern const char* g_LevelSoundConfigName_0069503C;  // "resource2.glg"
extern char g_FunnySampleName_006EE5D0[256];
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern int16_t g_MaterialTypes_0077E918[];  // material id to material type
}

// ---- Level settings ----

static inline AmbientZone_t* Zones(AmbientStreamManager_t* self)
{
    return (AmbientZone_t*)self->zones;
}

static inline bool IsAmbientStream(int32_t track)
{
    return (uint8_t)AmbientStreamManager_t_IsAmbientStreamIndex_004B1A00(track) != 0;
}

// Reads the number of a stream and turns it into a track.
static inline void ReadTrack(CIniFileHandler* ini, int32_t* track)
{
    CIniFileHandler_ReadInt_0053B6D0(ini, track);
    *track += kTrackFileOffset;
}

// The [DIRECTOR] section: the voice on the earpiece and how often it speaks.
static inline void ReadDirector(CIniFileHandler* ini, String_t* key)
{
    while (CIniFileHandler_ReadKey_0053B190(ini, key)) {
        if (String_t_Equals_005FDA80(key, "VOICE")) {
            String_t voice;
            String_t_String_t_005FDA60(&voice);
            CIniFileHandler_ReadString_0053B8F0(ini, &voice);
            cSpeechManager_SetDirectorName_004CB640(cSpeechManager_GetInstance_004CB2A0(), &voice);
            String_t_Dtor_005FDB40(&voice);
        } else if (String_t_Equals_005FDA80(key, "EXCITEMENT")) {
            int32_t excitement = 0;
            CIniFileHandler_ReadInt_0053B6D0(ini, &excitement);
            cSpeechManager_SetField3414_004CB660(cSpeechManager_GetInstance_004CB2A0(), (word_t)excitement);
        } else if (String_t_Equals_005FDA80(key, "EXECUTE_SPEECH_FREQUENCY")) {
            int32_t frequency = 1;
            CIniFileHandler_ReadInt_0053B6D0(ini, &frequency);
            cSpeechManager_SetField3418_004CB680(cSpeechManager_GetInstance_004CB2A0(), (word_t)frequency);
        } else if (String_t_Equals_005FDA80(key, "EXECUTE_SPEECH_MAXIMUM")) {
            int32_t maximum = 10;
            CIniFileHandler_ReadInt_0053B6D0(ini, &maximum);
            cSpeechManager_SetField341C_004CB6A0(cSpeechManager_GetInstance_004CB2A0(), (word_t)maximum);
        }
    }
}

// The [DEFAULT] section: the ambient stream the level starts with.
static inline void ReadDefaultStream(AmbientStreamManager_t* self, CIniFileHandler* ini, String_t* key)
{
    int32_t track = kTrackNone;
    while (CIniFileHandler_ReadKey_0053B190(ini, key)) {
        if (String_t_Equals_005FDA80(key, "AMBIENT_STREAM")) {
            ReadTrack(ini, &track);
        }
    }
    if (IsAmbientStream(track)) {
        self->currentTrack = track;
        cMusicManager_StartAmbientTrack_004C6350(&g_MusicManager_006FC1B8, track);
    }
}

// An [AMBIENT_STREAM] section: how loud one of the streams is.
static inline void ReadStreamVolume(CIniFileHandler* ini, String_t* key, const String_t* platformVolumeKey)
{
    int32_t track = kTrackNone;
    int32_t volume = kDefaultStreamVolume;
    while (CIniFileHandler_ReadKey_0053B190(ini, key)) {
        if (String_t_Equals_005FDA80(key, "STREAM_ID")) {
            ReadTrack(ini, &track);
            if (!IsAmbientStream(track)) {
                track = kTrackNone;
            }
        } else if (String_t_Equals_005FDA80(key, "VOLUME") ||
                   String_t_Equals_005FDA80(key, platformVolumeKey->text)) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &volume);
        }
    }
    if (track != kTrackNone) {
        cMusicManager_SetAmbientTrackSettings_004C6480(&g_MusicManager_006FC1B8, (word_t)track, (word_t)volume, 0);
    }
}

// Works out the plane of a zone's triangle from three of the zone's corners.
static inline void SetTriangle(ColTriangle_t* triangle, float* v0, float* v1, float* v2)
{
    triangle->v0 = (Vec3*)v0;
    triangle->v1 = (Vec3*)v1;
    triangle->v2 = (Vec3*)v2;
    ColTriangle_t_ComputeNormal_004DEA80(triangle);
    triangle->planeD = Vec3_Dot_0060D8E0(&triangle->normal, triangle->v0);
    ColTriangle_t_ComputeDominantAxis_004DE980(triangle);
}

// Any other section: a zone, whose four corners lie between two streams. The original checks neither
// the number of corners nor the number of zones.
static inline void ReadZone(AmbientStreamManager_t* self, CIniFileHandler* ini, String_t* key, AmbientZone_t* zone)
{
    zone->fromTrack = kTrackNone;
    zone->toTrack = kTrackNone;
    float* vertex = zone->vertices;
    while (CIniFileHandler_ReadKey_0053B190(ini, key)) {
        if (String_t_Equals_005FDA80(key, "VERTEX")) {
            float x, y, z;
            CIniFileHandler_ReadVec3_0053B490(ini, &x, &y, &z);
            // The file has z up, the game y.
            vertex[0] = x;
            vertex[1] = z;
            vertex[2] = -y;
            vertex += 4;
        } else if (String_t_Equals_005FDA80(key, "STREAMS_FROM")) {
            ReadTrack(ini, &zone->fromTrack);
        } else if (String_t_Equals_005FDA80(key, "STREAMS_TO")) {
            ReadTrack(ini, &zone->toTrack);
        }
    }

    Vec4 across = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&across, &zone->vertices[8], &zone->vertices[4]);
    zone->width = Vec3_Length_0060DA40(&across);
    AmbientZone_t_CopyFrom_004B1A30(&Zones(self)[self->numZones], zone);

    AmbientZone_t* added = &Zones(self)[self->numZones];
    SetTriangle(&added->triangleA, &added->vertices[0], &added->vertices[4], &added->vertices[8]);
    added = &Zones(self)[self->numZones];
    SetTriangle(&added->triangleB, &added->vertices[0], &added->vertices[8], &added->vertices[12]);
    self->numZones += 1;
}

// Reads the sound settings of the current level: its music volumes, the director's voice, the
// ambient streams and the zones that mix them.
// @fn 0x004B2140 void(ecx)
extern "C" void AmbientStreamManager_t_LoadLevelConfig_004B2140(AmbientStreamManager_t* self)
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;
    self->numZones = 0;
    self->currentZone = 0;

    String_t levelPath;
    String_t folderPath;
    String_t path;
    const char* fileName = g_LevelSoundConfigName_0069503C;
    ConcatStringCString_005FDEC0(
        &path,
        ConcatStringCString_005FDEC0(&folderPath,
                                     ConcatStringCString_005FDEC0(&levelPath, &g_LevelsPath_007595E4,
                                                                  g_LevelFolders_006EB580[g_LevelNumber_006ECBA0].text),
                                     "/"),
        fileName);
    String_t_Dtor_005FDB40(&folderPath);
    String_t_Dtor_005FDB40(&levelPath);

    if (CIniFileHandler_Open_0053BDE0(ini, &path, 0)) {
        String_t platformVolumeKey;
        String_t section;
        String_t key;
        AmbientZone_t zone;
        String_t_String_t_005FDE50(&platformVolumeKey, "VOLUME_PC");
        String_t_String_t_005FDDF0(&section, kMaxKeyLength);
        String_t_String_t_005FDDF0(&key, kMaxKeyLength);
        word_t constructed = (word_t)AmbientZone_t_Constructor_004B2040(&zone);
        zone.fromTrack = kTrackNone;
        MusicSettings_t* musicSettings = (MusicSettings_t*)self->musicSettings;
        MusicSettings_t_Constructor_004C6CE0(musicSettings, constructed);

        while (CIniFileHandler_ReadSectionHeader_0053B0A0(ini, &section)) {
            if (AmbientStreamManager_t_ParseMusicSettings_004B1B20(self, ini, &section)) {
                continue;
            }
            if (String_t_Equals_005FDA80(&section, "DIRECTOR")) {
                ReadDirector(ini, &key);
            } else if (String_t_Equals_005FDA80(&section, "DEFAULT")) {
                ReadDefaultStream(self, ini, &key);
            } else if (String_t_Equals_005FDA80(&section, "AMBIENT_STREAM")) {
                ReadStreamVolume(ini, &key, &platformVolumeKey);
            } else {
                ReadZone(self, ini, &key, &zone);
            }
        }

        MusicSettings_t_MergeFrom_004C8370(&g_MusicManager_006FC1B8, musicSettings);
        CIniFileHandler_Close_0053AFA0(ini);
        String_t_Dtor_005FDB40(&key);
        String_t_Dtor_005FDB40(&section);
        String_t_Dtor_005FDB40(&platformVolumeKey);
    }
    String_t_Dtor_005FDB40(&path);
}

// ---- Sounds of animations ----

static inline AnimSoundQueue_t* AnimSounds(cAudioManager* self)
{
    return (AnimSoundQueue_t*)self->animSounds;
}

static inline AnimSound_t* Entries(AnimSoundQueue_t* queue)
{
    return (AnimSound_t*)queue->entries;
}

// The entity's byte that tells how the sound is doing.
static inline uint8_t& EntitySoundStatus(const AnimSound_t* sound)
{
    return AT(uint8_t, sound->entity, 0x12C + sound->entityStatusIndex);
}

// Copies all fields; the original has AnimSound_t_CopyFrom inlined here.
static inline void CopyAnimSound(AnimSound_t* to, const AnimSound_t* from)
{
    to->flags = from->flags;
    to->handle = from->handle;
    to->sampleName = from->sampleName;
    to->bank = from->bank;
    to->framesPlayed = from->framesPlayed;
    to->id = from->id;
    to->position[0] = from->position[0];
    to->position[1] = from->position[1];
    to->position[2] = from->position[2];
    to->position[3] = from->position[3];
    to->entity = from->entity;
    to->estimatedVolume = from->estimatedVolume;
    to->volume = from->volume;
    to->radius = from->radius;
    to->userData = from->userData;
    to->counter = from->counter;
    to->entityStatusIndex = from->entityStatusIndex;
    to->stopRequested = from->stopRequested;
}

// Services the sounds that animations play: drops the finished ones, takes in the new ones, and
// requests a sample for each that goes on. The playing sounds stay at the front of the queue, the
// new ones wait behind them.
// @fn 0x004B3690 void(ecx)
extern "C" void cAudioManager_ProcessAnimSounds_004B3690(cAudioManager* self)
{
    if (self->isInitialised == 0 || self->animSoundEntity < 0 || self->isPaused != 0) {
        return;
    }
    AnimSoundQueue_t* queue = AnimSounds(self);
    AnimSound_t* sounds = Entries(queue);
    uint8_t oldCount = queue->numPlaying;
    uint8_t total = (uint8_t)(queue->numNew + oldCount);
    if (total == 0) {
        return;
    }

    uint8_t kept = 0;
    uint8_t i = 0;
    for (; i < oldCount; i++) {
        AnimSound_t* sound = &sounds[i];
        bool isFinished = HandleIsFinished_004BE4D0(AT(uint32_t, sound->handle, 0)) != 0;
        bool mustStop = sound->stopRequested != 0;
        if (!mustStop && !isFinished) {
            if (i != kept) {
                AnimSound_t_CopyFrom_004B2C90(&sounds[kept], sound);
            }
            kept++;
            continue;
        }
        if (sound->entity != nullptr) {
            EntitySoundStatus(sound) = kSoundStatusEnded;
            if (mustStop) {
                tSampleInfo info;
                cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, sound->bank, sound->sampleName, &info,
                                                      1);
                cAudioManager_StopSample_007D3C20(self, sound->counter, info.index, (uint32_t)sound->bank, false);
            }
        }
        AnimSound_t_FreeHandle_004B2C10(sound);
        queue->numPlaying--;
    }

    if (queue->numNew > 0) {
        cAudioManager_SetupAnimSoundSample_004B2D10(self);
        for (; i < total; i++) {
            AnimSound_t* sound = &sounds[i];
            if (cAudioManager_ProcessNewAnimSound_007D2D20(self, i) != 0) {
                if (i != kept) {
                    AnimSound_t_CopyFrom_004B2C90(&sounds[kept], sound);
                }
                queue->numPlaying++;
                kept++;
            } else {
                AnimSound_t_FreeHandle_004B2C10(sound);
            }
            queue->numNew--;
        }
    }

    uint8_t numPlaying = queue->numPlaying;
    if (numPlaying < total) {
        AnimSound_t* sound = &sounds[numPlaying];
        for (uint8_t left = (uint8_t)(total - numPlaying); left != 0; left--) {
            AnimSound_t_Reset_004B3050(sound);
            sound++;
        }
    }

    for (i = 0; i < queue->numPlaying; i++) {
        if ((sounds[i].flags & kSoundOneShot) == 0) {
            cAudioManager_ProcessScriptLoop_004C2650(self, i);
        }
    }
    for (i = 0; i < queue->numPlaying; i++) {
        AnimSound_t* sound = &sounds[i];
        if ((sound->flags & kSoundStarted) != 0) {
            cAudioManager_ProcessAnimSoundOneShot_007D2BD0(self, i);
            if (sound->entity != nullptr && EntitySoundStatus(sound) == kSoundStatusStop) {
                sound->stopRequested = 1;
            }
        }
    }

    // New sounds that were stopped before they started leave the queue. The original steps over the
    // sound that moves into the place of a removed one.
    i = queue->numPlaying;
    int32_t end = queue->numPlaying + queue->numNew;
    while (i < end) {
        AnimSound_t* sound = &sounds[i];
        if (sound->stopRequested != 0) {
            AnimSound_t_FreeHandle_004B2C10(sound);
            EntitySoundStatus(sound) = kSoundStatusNone;
            for (int32_t next = i + 1; next < end; next++) {
                CopyAnimSound(&sounds[next - 1], &sounds[next]);
            }
            queue->numNew--;
            end--;
        }
        i++;
    }
}

// ---- Melee hits ----

static inline bool IsItemMaterial(int32_t material)
{
    return material == kMaterialWeapon || material == kMaterialBrick || material == kMaterialCan ||
           material == kMaterialBottle;
}

static inline CCollectable* AsWeapon(void* entity)
{
    bool isWeapon = ((uint32_t)((CEntity*)entity)->classFlags & kClassFlagsWeapon) == kClassFlagsWeapon;
    return isWeapon ? (CCollectable*)entity : nullptr;
}

// The direction an entity faces: the third row of its frame's matrix.
static inline const float* FacingOf(const void* entity)
{
    return &AT(float, AT(uint8_t*, ((const CEntity*)entity)->clump, 0), 0x60);
}

static inline bool IsBlocking(const CPed* ped)
{
    int32_t state = ((CPedTorsoAnim_t*)ped->m_pTorsoAnim)->m_state;
    if (state >= kTorsoBlockFirst && state <= kTorsoBlockLast) {
        return true;
    }
    const CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)ped->m_pBodyAnim;
    if (bodyAnim->currentState != kBodyDamage) {
        return false;
    }
    int32_t damageAnim = AT(int32_t, bodyAnim, kBodyDamage * 4);  // the animation of this state
    return damageAnim == kAnimBlockedA || damageAnim == kAnimBlockedB ||
           (damageAnim >= kAnimBlockedFirst && damageAnim <= kAnimBlockedLast);
}

// What an item sounds like when it blocks a blow.
static inline const char* BlockSample(int32_t itemType)
{
    switch (itemType) {
    case kItemBaseballBat: return "BASEBALL_BAT_MELEE_COLLISION";
    case kItemWoodBat: return "WOOD_BAT_MELEE_COLLISION";
    case kItemFireAxe: return "FIREAXE_MELEE_COLLISION";
    case kItemBaseballBatBlades: return "BASEBALL_BAT_BLADES_MELEE_COLLISION";
    case kItemShovel: return "SHOVEL_MELEE_COLLISION";
    case kItemSledgehammer: return "SLEDGEHAMMER_MELEE_COLLISION";
    case kItemMace: return "MACE_MELEE_COLLISION";
    case kItemMetalHook: return "METALHOOK_MELEE_COLLISION";
    default: return "BLOCK_WITH_ARM";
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

// The name of the cheat's version of a sample, in a buffer shared by all.
static inline const char* FunnyName(const char* sample)
{
    CopyText(CopyText(g_FunnySampleName_006EE5D0, sample), "_X");
    return g_FunnySampleName_006EE5D0;
}

static inline bool IsMeleeSample(const char* sample)
{
    return sample != nullptr && strstr(sample, "MELEE_COLLISION") != nullptr;
}

// Replaces the samples of a hit by comical ones, for the cheat.
static inline void ChooseFunnySamples(CollisionSampleChoice* samples)
{
    if (IsMeleeSample(samples[0].sample) || IsMeleeSample(samples[1].sample)) {
        samples[0].sample = "PUNCH_PED_BODY_X";
        samples[0].bank = kBankEnvironment;
        // The original tests the name it has just set, so this is never true.
        if (strstr("PUNCH_PED_BODY_X", "MELEE_COLLISION") != nullptr) {
            samples[1].sample = "PUNCH_PED_BODY_X";
            samples[1].bank = kBankEnvironment;
        } else if (samples[1].sample != nullptr) {
            samples[1].sample = FunnyName(samples[1].sample);
            samples[1].bank = kBankEnvironment;
        }
    } else if (samples[0].sample != nullptr) {
        samples[0].sample = FunnyName(samples[0].sample);
        samples[0].bank = kBankEnvironment;
        samples[1].sample = g_FunnySampleName_006EE5D0;
        samples[1].bank = kBankEnvironment;
    }
}

// Samples for a blow with a melee weapon: one of the weapon and one of the body it hits, or of what
// the victim blocks it with. False if the item has none.
// The original relies on one of the two entities being a weapon with an owner.
// @fn 0x004B46A0 al(s0,s1,s2,s3,s4,s5:b)
extern "C" bool cAudioManager_GetMeleeVsPedSample_004B46A0(int32_t* numSamples, CollisionSampleChoice* samples,
                                                           tAudioCollision* collision, bool* useOcclusion,
                                                           int32_t itemType, bool bodyOnly)
{
    (void)useOcclusion;
    samples[0].sample = "";
    samples[1].sample = "";

    CCollectable* weapon = nullptr;
    CPed* victim = nullptr;
    if (IsItemMaterial(collision->surface1)) {
        weapon = AsWeapon(collision->entity1);
        victim = (CPed*)collision->entity2;
    } else if (IsItemMaterial(collision->surface2)) {
        weapon = AsWeapon(collision->entity2);
        victim = (CPed*)collision->entity1;
    }

    bool isQuickBlow = false;
    bool canHitFace = true;
    bool isBlocked = false;
    int32_t blockingItem = -1;
    uint32_t victimClass = (uint32_t)((CEntity*)victim)->classFlags;
    CPed* attacker = (CPed*)weapon->owner;
    if ((victimClass & kClassFlagsPed) == kClassFlagsPed) {
        // A block only works against a blow from the front.
        if (IsBlocking(victim) && Vec3_Dot_0060D8E0(FacingOf(victim), FacingOf(attacker)) < 0.0f) {
            blockingItem =
                CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F((CCharacter*)victim));
            isBlocked = true;
        }
        if (attacker != nullptr) {
            const CPedTorsoAnim_t* torso = (CPedTorsoAnim_t*)attacker->m_pTorsoAnim;
            if (torso->m_state == kTorsoMeleeAttack3 && torso->stateAnim[kTorsoMeleeAttack3] < kFirstFaceAttack3Anim) {
                canHitFace = false;
            } else if (bodyOnly) {
                canHitFace = false;
            } else if (torso->m_state == kTorsoMeleeAttack1 &&
                       torso->stateAnim[kTorsoMeleeAttack1] < kFirstStrongAttack1Anim) {
                isQuickBlow = true;
            }
        }
    }

    CollisionSampleChoice& blow = samples[0];
    CollisionSampleChoice& body = samples[1];
    switch (itemType) {
    case kItemTorch:
        blow.volumeScale = 0.0f;
        blow.sample = "TORCH_MELEE_COLLISION";
        break;
    case kItem10:
    case kItemThrownBottle:
    case kItemThrownBrick:
    case kItemThrownCan:
    case kItemGolfBall:
    case kItem8C:
    case kItem8D:
        blow.volumeScale = 0.0f;
        blow.sample = "FISTS_MELEE_COLLISION";
        break;
    case kItemBag:
        blow.volumeScale = 0.0f;
        blow.sample = "BAG_MELEE_COLLISION";
        break;
    case kItemWire:
        blow.volumeScale = 0.0f;
        blow.sample = "WIRE_MELEE_COLLISION";
        break;
    case kItemShard:
    case kItemPen:
    case kItemCutThroatRazor:
        blow.sample = "STAB_FLESH";
        break;
    case kItemWoodenSpike:
        blow.sample = "WOODEN_SPIKE_MELEE_COLLISION";
        break;
    case kItemKnife:
        blow.sample = "KNIFE_MELEE_COLLISION";
        break;
    case kItemHammer:
        blow.sample = "HAMMER_MELEE_COLLISION";
        break;
    case kItemAxe:
        blow.sample = "AXE_MELEE_COLLISION_AXE";
        blow.volumeScale = 0.5f;
        break;
    case kItemIcePick:
        blow.sample = "ICEPICK_MELEE_COLLISION";
        break;
    case kItemMachete:
        blow.sample = "MACHETE_MELEE_COLLISION";
        blow.volumeScale = isBlocked ? 0.5f : 0.25f;
        break;
    case kItemSickle:
        blow.sample = "SICKLE_MELEE_COLLISION";
        blow.volumeScale = isBlocked ? 0.5f : 0.25f;
        break;
    case kItemCleaver:
        blow.sample = "CLEAVER_MELEE_COLLISION";
        blow.volumeScale = isBlocked ? 0.5f : 0.25f;
        break;
    case kItemCrowbar:
        blow.sample = "CROWBAR_MELEE_COLLISION";
        blow.volumeScale = isBlocked ? 0.5f : 0.65f;
        break;
    case kItemSmallBat:
        blow.sample = "SMALL_BAT_MELEE_COLLISION";
        break;
    case kItemPliers:
        blow.sample = "PLIERS_MELEE_COLLISION";
        break;
    case kItemNightstick:
        blow.sample = "NIGHTSTICK_MELEE_COLLISION";
        if (isQuickBlow) {
            blow.volumeScale = 0.5f;
        }
        break;
    case kItemWoodBat:
        blow.sample = "WOOD_BAT_MELEE_COLLISION";
        if (isQuickBlow) {
            blow.volumeScale = 0.5f;
        }
        break;
    case kItemBaseballBat:
        blow.sample = "BASEBALL_BAT_MELEE_COLLISION";
        if (isQuickBlow) {
            blow.volumeScale = 0.5f;
        }
        break;
    case kItemFireAxe:
        blow.sample = "FIREAXE_MELEE_COLLISION";
        blow.volumeScale = 0.65f;
        break;
    case kItemShovel:
        blow.sample = "SHOVEL_MELEE_COLLISION";
        if (isQuickBlow) {
            blow.volumeScale = 0.5f;
        }
        break;
    case kItemBaseballBatBlades:
        blow.sample = "BASEBALL_BAT_BLADES_MELEE_COLLISION";
        if (isQuickBlow) {
            blow.volumeScale = 0.5f;
        }
        break;
    case kItemGun5A:
    case kItemGun6E:
        // Both samples are chosen, but only one is counted.
        blow.volumeScale = 0.2f;
        blow.sample = "BULLET_HIT_PED";
        blow.bank = kBankWeapon;
        body.volumeScale = 0.5f;
        body.sample = "BRAIN_SPLAT";
        body.bank = kBankEnvironment;
        *numSamples += 1;
        return true;
    case kItemSyringe:
        // Its second attack and kicks sound like fists.
        if (((CPedTorsoAnim_t*)attacker->m_pTorsoAnim)->m_state != kTorsoMeleeAttack2 &&
            ((CPedBodyAnim_t*)attacker->m_pBodyAnim)->currentState != kBodyKick) {
            blow.sample = "STAB_FLESH";
        } else {
            blow.sample = "FISTS_MELEE_COLLISION";
        }
        break;
    case kItemSledgehammer:
        blow.sample = "SLEDGEHAMMER_MELEE_COLLISION";
        if (isQuickBlow) {
            blow.volumeScale = 0.5f;
        }
        break;
    case kItemStunProd:
        blow.sample = "STUNPROD_MELEE_COLLISION";
        break;
    case kItemAcidBottle:
        blow.sample = "ACIDBOTTLE_MELEE_COLLISION";
        break;
    case kItemOneHandFirearm:
        blow.sample = "1HFIREARM_MELEE_COLLISION";
        if (isQuickBlow) {
            blow.volumeScale = 0.5f;
        }
        break;
    case kItemTwoHandFirearm:
        blow.sample = "2HFIREARM_MELEE_COLLISION";
        if (isQuickBlow) {
            blow.volumeScale = 0.5f;
        }
        break;
    case kItemBlowtorch:
        blow.sample = "BLOWTORCH_MELEE_COLLISION";
        break;
    case kItemMace:
        blow.sample = "MACE_MELEE_COLLISION";
        blow.volumeScale = 0.5f;
        break;
    case kItemHedgeTrimmer:
        blow.sample = "HEDGETRIMMER_MELEE_COLLISION";
        break;
    case kItemMetalHook:
        blow.sample = "METALHOOK_MELEE_COLLISION";
        break;
    case kItemCircularSaw:
        blow.sample = "CIRCULARSAW_MELEE_COLLISION";
        blow.volumeScale = 0.5f;
        break;
    case kItemNewspaper:
        blow.sample = "NEWSPAPER_MELEE_COLLISION";
        break;
    case kItemMilkBottle:
        blow.sample = "MILKBOTTLE_MELEE_COLLISION";
        break;
    case kItemDildo:
        blow.sample = "DILDO_MELEE_COLLISION";
        break;
    case kItemKatana:
        blow.sample = "KATANA_MELEE_COLLISION";
        blow.volumeScale = 0.5f;
        break;
    case kItemHacksaw:
        blow.sample = "HACKSAW_MELEE_COLLISION";
        break;
    default:
        return false;
    }
    blow.bank = kBankWeapon;
    *numSamples += 1;

    if (isBlocked) {
        body.sample = BlockSample(blockingItem);
    } else {
        switch (itemType) {
        case kItemKnife:
        case kItemShard:
        case kItemCleaver:
        case kItemSickle:
        case kItemAxe:
        case kItemIcePick:
        case kItemWoodenSpike:
        case kItem60:
        case kItem62:
        case kItemSyringe:
        case kItemCutThroatRazor:
        case kItemMetalHook:
        case kItemKatana:
        case kItemHacksaw:
            body.sample = "SHARP_MELEE_COLLISION";
            break;
        case kItemMachete:
        case kItemBaseballBat:
        case kItemWoodBat:
        case kItemFireAxe:
        case kItemBaseballBatBlades:
        case kItemGun5A:
        case kItemSledgehammer:
        case kItemMace:
        case kItemCircularSaw:
            body.sample = "HEAVY_FLESH_HIT";
            break;
        default:
            // A blow from behind cannot hit the face.
            if (canHitFace && !(Vec3_Dot_0060D8E0(FacingOf(victim), FacingOf(attacker)) > 0.0f)) {
                body.sample = "PUNCH_PED_FACE";
            } else {
                body.sample = "PUNCH_PED_BODY";
            }
            body.volumeScale = itemType == kItemHammer ? 0.4f : 1.0f;
            break;
        }
    }
    body.bank = kBankWeapon;
    *numSamples += 1;

    if (g_ActiveCheats_0076BE40 == kCheatFunnySounds) {
        ChooseFunnySamples(samples);
    }
    return true;
}

// ---- Surroundings of the listener ----

static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline void ClearResult(ColResult_t* result)
{
    Whole(result->point) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Whole(result->normal) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    result->distance = kNoHitDistance;
    result->queryShape = nullptr;
    result->hitShape = nullptr;
    result->entity = nullptr;
    result->queryShapeType = 0;
    result->hitShapeType = 0;
    result->hitKind = 0;
    result->noResponse = 0;
    result->worldSector = nullptr;
    result->triangleIndex = -1;
    result->worldAtomic = nullptr;
    result->blocked = 0;
}

// The nearest thing on the line that is made of a material that counts, or null.
static inline ColResult_t* FindNearestSolid(ColLine_t* line)
{
    if (ColLine_t_HitAll_00434A8C(line, kProbeRayMask, 1, 1, 0, 0) == 0) {
        return nullptr;
    }
    SortQueryResults_004DD7E0();
    for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
        int16_t material = (int16_t)ColResult_t_GetMaterial_004DEBD0(g_QueryResults_00705268[i]);
        if (Sub_005BC570((MaterialType_t*)&g_MaterialTypes_0077E918[material]) != 0) {
            ColResult_t* hit = g_QueryResults_00705268[i];
            return hit != nullptr && hit->hitShape != nullptr ? hit : nullptr;
        }
    }
    return nullptr;
}

// How high the ceiling is at a distance from the listener, up to 30 units; 0 if there is none.
static inline float MeasureCeiling(ColLine_t* line, ColResult_t* result, const Vec4* origin, const Vec4* direction,
                                   float distance)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, direction, distance);
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, origin, &offset);
    Vec4 end = start;
    end.y = (float)(start.y + 30.0);
    Whole(line->Start) = start;
    Whole(line->End) = end;
    ColLine_t_UpdateDirection_00414CD0(line);

    float distanceSquared = kNoHitDistance;
    ClearResult(result);
    if (ColLine_t_FindWorldHit_004D5BC0(line, result, &distanceSquared) == 0) {
        return 0.0f;
    }
    return (float)sqrt(distanceSquared);
}

// Moves the values of a ring of probes on by some places.
static inline void RotateProbes(float* values, int32_t steps)
{
    float moved[kNumProbes];
    for (int32_t i = 0; i < kNumProbes; i++) {
        int32_t place = i - steps;
        if (place < 0) {
            place += kNumProbes;
        }
        moved[place] = values[i];
    }
    for (int32_t i = 0; i < kNumProbes; i++) {
        values[i] = moved[i];
    }
}

// Measures the walls and ceilings around the listener with 20 probes that stand 18 degrees apart. A
// probe and its opposite are cast every 8th frame. While the player looks around freely nothing is
// cast; the measured values are turned with the view instead. Returns 0 if nothing was done.
// @fn 0x004B8A10 eax(ecx)
extern "C" int32_t cAudioManager_UpdateEnvironmentProbes_004B8A10(cAudioManager* self)
{
    // Set while free look is on, and one round of probes later than the first.
    int32_t& isLookingFreely = AT(int32_t, self, 0xA430);
    int32_t& probesAreFrozen = AT(int32_t, self, 0xA434);
    float& turnedAngle = AT(float, self, 0xA4C8);  // not yet applied to the probes
    float* distances = self->probeDistances;
    float* angles = &AT(float, self, 0xA51C);        // between each probe and the wall it hit
    float* ceilingsNear = &AT(float, self, 0xA56C);  // 5 units from the listener
    float* ceilingsFar = &AT(float, self, 0xA5BC);   // 10 units from the listener
    Vec4* playerPosition = &AT(Vec4, self, 0xA620);
    Vec4* origin = &AT(Vec4, self, 0xA630);
    Vec4* viewDirection = &AT(Vec4, self, 0xA640);

    ColLine_t line;
    ColResult_t result;
    ColLine_t_ColLine_t_00414A60(&line);
    ColResult_t_Constructor_004DEB10(&result);
    if (GetWorld_005C31C0(false) == nullptr) {
        return 0;
    }
    if (self->frameCounter % kFramesPerProbe != 0) {
        return 0;
    }
    uint32_t probe = self->frameCounter / kFramesPerProbe % kNumProbePairs;

    if (probe == 0) {
        // A new round: take over the camera's matrix, which then turns by 18 degrees for each probe.
        if (g_Camera_00789488 == nullptr) {
            return 0;
        }
        Matrix_t_operatorAssign_004ADEE0(self->memoryBlock, (uint8_t*)g_Camera_00789488->frame + 0x40);
        if (g_Player_00789490 == nullptr) {
            return 0;
        }
        if ((g_Player_00789490->playerFlags & kPlayerFreeLook) != 0) {
            if (isLookingFreely != 0) {
                probesAreFrozen = 1;
            }
            isLookingFreely = 1;
        } else {
            if (isLookingFreely == 0) {
                probesAreFrozen = 0;
            }
            isLookingFreely = 0;
        }

        if (isLookingFreely != 0 && probesAreFrozen == 0) {
            Vec4 facing = AT(Vec4, self->memoryBlock, 0x20);
            if (facing.y < 1.0f) {
                *viewDirection = facing;
                viewDirection->y = 0.0f;
                Vec3Normalise_0041A840(viewDirection);
            }
            turnedAngle = 0.0f;
        }

        if (probesAreFrozen == 0) {
            // Cast from the camera's place, but at the height of the player's head if nothing is between.
            Vec4_t_Set_00414BF0(origin, (uint8_t*)self->memoryBlock + 0x30);
            if (g_Player_00789490 == nullptr) {
                return 0;
            }
            Vec4_t_Set_00414BF0(playerPosition, AT(uint8_t*, ((CEntity*)g_Player_00789490)->clump, 0) + 0x70);
            Vec4 raised = {origin->x, (float)((double)playerPosition->y + 1.8f), origin->z, origin->w};
            if (origin->y != raised.y) {
                ColLine_t_Set_00414D40(&line, origin, &raised);
                if (FindNearestSolid(&line) == nullptr) {
                    *origin = raised;
                }
            }

            Vec4 start = *origin;
            Vec4 end = *origin;
            end.y = (float)(end.y + 30.0);
            ColLine_t_Set_00414D40(&line, &start, &end);
            const ColResult_t* ceiling = FindNearestSolid(&line);
            self->ceilingDistance = ceiling != nullptr ? (float)sqrt(ceiling->distance) : 0.0f;
        }
    }

    if (probesAreFrozen == 0) {
        Vec4 direction = AT(Vec4, self->memoryBlock, 0x20);
        if (Vec3IsZero_0041A300(&direction)) {
            direction.x = 0.0f;
            direction.z = 1.0f;
        } else if (!(direction.y < 1.0f)) {
            return 0;
        }
        direction.y = 0.0f;
        Vec3Normalise_0041A840(&direction);

        for (uint32_t index = probe; index < kNumProbes; index += kNumProbePairs) {
            Vec4 start = *origin;
            Vec4 reach = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&reach, &direction, 10.0f);
            Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&end, origin, &reach);
            Whole(line.Start) = start;
            Whole(line.End) = end;
            ColLine_t_UpdateDirection_00414CD0(&line);

            const ColResult_t* wall = FindNearestSolid(&line);
            if (wall != nullptr) {
                distances[index] = (float)sqrt(wall->distance);
                float cosine = Vec3_Dot_0060D8E0(&direction, &wall->normal);
                if (cosine > 1.0f) {
                    cosine = 1.0f;
                } else if (cosine < -1.0f) {
                    cosine = -1.0f;
                }
                angles[index] = (float)(180.0 - (double)ACos_004226E0(cosine) * 180.0 / kPi);
            } else {
                distances[index] = 0.0f;
                angles[index] = 0.0f;
            }
            ceilingsNear[index] = MeasureCeiling(&line, &result, origin, &direction, 5.0f);
            ceilingsFar[index] = MeasureCeiling(&line, &result, origin, &direction, 10.0f);
            Vec3_Negate_0060D8C0(&direction, &direction);
        }

        Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
        Matrix_Rotate_0057F6A0(self->memoryBlock, &up, -18.0f);
        return 1;
    }

    if (probe == 0) {
        return 1;
    }
    if (g_Camera_00789488 == nullptr) {
        return 0;
    }
    Camera_t* camera = g_Camera_00789488;
    Vec4 direction = AT(Vec4, camera->frame, 0x60);
    if (direction.y >= 1.0f) {
        return 0;
    }
    direction.y = 0.0f;
    Vec3Normalise_0041A840(&direction);
    Vec4 side = AT(Vec4, camera->frame, 0x40);
    side.y = 0.0f;
    Vec3Normalise_0041A840(&side);

    float angle = AngleBetweenVectorsDeg_00422760(viewDirection, &direction);
    if (Vec3_Dot_0060D8E0(viewDirection, &side) < 0.0f) {
        angle = (float)(360.0 - angle);
    }
    turnedAngle = (float)((double)turnedAngle + angle);
    if (turnedAngle >= 360.0f) {
        turnedAngle = (float)(turnedAngle - 360.0);
    }

    // Turn the rings by whole probes and keep the rest for later.
    int32_t steps = FloorToInt_0041A2E0((float)(turnedAngle / 18.0 + 0.5));
    if (steps != kNumProbes && steps > 0) {
        turnedAngle = (float)(turnedAngle - steps * 18.0);
        if (turnedAngle < 0.0f) {
            turnedAngle = (float)(turnedAngle + 360.0);
        }
        RotateProbes(distances, steps);
        RotateProbes(angles, steps);
        RotateProbes(ceilingsNear, steps);
        RotateProbes(ceilingsFar, steps);
    }
    *viewDirection = direction;
    return 1;
}
