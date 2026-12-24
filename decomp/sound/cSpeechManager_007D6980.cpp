// The speech manager: construction, a level's speech containers, pooled effects and lip sync data.
// Also the scripted stream's opening and per-frame service, and the loading of an FMOD event bank.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/FaceAnimSlot_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/ScriptedStream_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/VolumeFader_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/neo_BufferedSoundWii.h"
#include "mh2/classes/neo_CriAdxStream.h"
#include "mh2/classes/tSpeechCharacter.h"
#include "mh2/classes/tSpeechEffectPool.h"

typedef uint16_t wchar16;

struct AudioOutput_t;

struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

// MSVC 2005 std::vector and its iterator, which knows the vector it belongs to.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

template <class T> struct VectorIterator {
    StdVector<T>* container;
    T* position;
};

// One timed subtitle of a stream.
struct SubtitleTag {
    String_t text;  // key in the level's text
    uint32_t start;
    uint32_t end;
    bool isEnabled;
    uint8_t unk_11[0x3];
};
MH2_SIZE(SubtitleTag, 0x14);

// Lip sync data of one speech context of a character.
struct LipsyncContext {
    uint8_t context;
    uint8_t numLines;
    uint8_t unk_2[0x2];
    StdVector<uint16_t> lineOffsets;  // into LipsyncCharacter::data, one per line
};
MH2_SIZE(LipsyncContext, 0x14);

// Lip sync data of one character (LipsyncEntry_t).
struct LipsyncCharacter {
    String_t name;
    uint32_t numContexts;      // without the last one, which only holds the end of the data
    LipsyncContext* contexts;  // numContexts + 1; new[] keeps the count in front of them
    uint8_t* data;             // three bytes per key: a 16-bit value and a byte
};
MH2_SIZE(LipsyncCharacter, 0x14);

// One key as FaceAnimSlot_t's buffer keeps it.
struct LipsyncKey {
    uint16_t value;
    uint8_t phoneme;  // (?)
    uint8_t unk_3;
};
MH2_SIZE(LipsyncKey, 0x4);

// One sound of a tSpeechEffectPool.
struct PooledSpeechEffect {
    neo_BufferedSoundWii* sound;
    bool isLoaded;
};
MH2_SIZE(PooledSpeechEffect, 0x8);

enum { kNumSpeechContexts = 59 };

// Contents of a character's context_map.bin.
struct SpeechContextMap {
    char name[32];
    int32_t contextOffsets[kNumSpeechContexts];
};

enum { kNumBanks = 32, kBankNameSize = 128 };

// An FMOD event project (.FEV) and its sound bank.
struct EventBank {
    bool isLoaded;
    uint8_t unk_1[0xF];
    void* eventProject;  // FMOD::EventProject
    uint8_t unk_14[0x4];
    char name[kBankNameSize];
};
MH2_OFFSET(EventBank, eventProject, 0x10);
MH2_OFFSET(EventBank, name, 0x18);
MH2_SIZE(EventBank, 0x98);

enum {
    // Byte offsets in CriAdxStream's vtable
    kStreamIsPlaying = 0x20,
    kStreamIsFinished = 0x28,

    // ... BufferedStream's
    kFileIsAtEnd = 0x04,
    kFileGetSize = 0x08,
    kFileRead = 0x0C,
    kFileReadLine = 0x10,
    kFileClose = 0x18,

    // ... FMOD's
    kEventSystemSetMediaPath = 0x0C,
    kEventSystemLoad = 0x20,
    kEventSystemGetCategory = 0x34,
    kEventSystemGetNumCategories = 0x3C,
    kEventProjectGetGroupByIndex = 0x0C,
    kEventProjectGetNumGroups = 0x10,
    kEventGroupLoadEventData = 0x04,

    kEventResourceSamples = 2,
    kFmodError8 = 8,  // the file error that makes the disc message appear
};

enum { kPositionNone = 0, kPositionFromEntity = 1 };  // ScriptedStream_t::positionMode

enum {
    kNumSpeechStreams = 4,
    kDirectorStream = 3,  // plays from SCRIPTED instead of SPEECH, and never in 3D
    kNumSpeechCharacters = 24,
    kNumEffectPools = 3,

    kNoTag = -1,
    kNotFound = -1,
    kNoLine = -1,
    kBoneHead = 1001,
    kScriptedStreamStartVolume = 45,
    kMaxLineLength = 255,
};

constexpr uint32_t kClassPed = 7;  // all three bits of CEntity::classFlags
constexpr float kFadeSeconds = 0.6f;

extern "C" {
extern String_t g_AudioFolder_006EE900;
extern String_t g_LevelsPath_007595E4;
extern LevelName g_LevelFolders_006EB580[];
extern LevelName g_LevelNames_006EBF90[];
extern int32_t g_LevelNumber_006ECBA0;
extern const char* g_SpeechListFileName_00696F64;  // "speech.lst"
extern const char* g_LipsyncFileName_00696F68;     // "LIPSYNC.LSD"
extern cAudioManager g_AudioManager_006EE908;
extern cMusicManager g_MusicManager_006FC1B8;
extern CText g_LevelText_0075FC88;
extern CTextOverlay g_SubtitleOverlay_006C07B8;
extern int32_t g_SubtitlesEnabled_007605E4;
extern EventBank g_EventBanks_006FFCA0[kNumBanks];
extern bool g_LoadEventDataAsync_00700FAE;
extern void* g_FmodEventSystem_00700FB4;
extern void* g_SfxCategory_00700FBC;    // FMOD::EventCategory
extern void* g_MusicCategory_00700FC0;  // FMOD::EventCategory

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDC70 void(ecx,s0)
void String_t_Truncate_005FDC70(String_t* self, int32_t maxLength);
// @abi 0x005FDBD0 void(ecx)
void String_t_ToUpper_005FDBD0(String_t* self);
// @abi 0x005FDC10 void(ecx)
void String_t_ToLower_005FDC10(String_t* self);
// @abi 0x005FDEC0 eax(s0,s1,s2)
String_t* ConcatStringCString_005FDEC0(String_t* result, const String_t* left, const char* right);
// @abi 0x005FDE90 eax(s0,s1,s2)
String_t* ConcatStringString_005FDE90(String_t* result, const String_t* left, const String_t* right);
// @abi 0x005FDF00 eax(s0,s1,s2)
String_t* ConcatCStringString_005FDF00(String_t* result, const char* left, const String_t* right);

// @abi 0x004C6B70 al(ecx)
uint8_t cMusicManager_HasLevelContainer_004C6B70(cMusicManager* self);
// @abi 0x004C6B60 eax(ecx)
void* cMusicManager_GetLevelContainer_004C6B60(cMusicManager* self);
// @abi 0x007D5BD0 eax(ecx,s0,s1)
void* cMusicManager_FindStreamTags_007D5BD0(cMusicManager* self, const char* name, int32_t* numTags);
// @abi 0x007D5A80 eax(ecx,s0)
int32_t cMusicManager_FindStreamFile_007D5A80(cMusicManager* self, const char* name);
// @abi 0x004C6B30 al(ecx)
uint8_t cMusicManager_IsSpeechOccludedWhenFacingAway_004C6B30(cMusicManager* self);
// @abi 0x004C6B40 eax(ecx)
word_t cMusicManager_GetSpeechVolume_004C6B40(cMusicManager* self);
// @abi 0x004C6B50 al(ecx)
uint8_t cMusicManager_IsInGame_004C6B50(cMusicManager* self);
// @abi 0x004C8D70 void(s0,s1,s2)
void cSampleManager_SetChannelLoopPoints_004C8D70(word_t a1, word_t a2, word_t a3);

// @abi 0x004C4950 eax(ecx,s0,s1:b,s2:b)
neo_CriAdxStream* CriAdxStream_Constructor_004C4950(neo_CriAdxStream* self, const char* containerName, bool is3D,
                                                    bool hasSecondContainer);
// @abi 0x004C3B10 al(ecx,s0,s1:b)
bool CriAdxStream_OpenContainer_004C3B10(neo_CriAdxStream* self, const char* path, bool is3D);
// @abi 0x004AE940 void(ecx)
void CriAdxStream_CloseContainer_004AE940(neo_CriAdxStream* self);
// @abi 0x0042EF80 al(ecx,s0)
bool CriAdxStream_HasSubStream_0042EF80(neo_CriAdxStream* self, const char* name);
// @abi 0x004C45F0 al(ecx,s0,s1)
bool CriAdxStream_OpenSubStream_004C45F0(neo_CriAdxStream* self, const char* name, int32_t unused);
// @abi 0x004C3E50 al(ecx)
bool CriAdxStream_IsPlaying_004C3E50(neo_CriAdxStream* self);
// @abi 0x004C4170 eax(ecx)
uint32_t CriAdxStream_GetPosition_004C4170(neo_CriAdxStream* self);
// @abi 0x004C3F30 void(ecx,s0)
void CriAdxStream_SetVolume_004C3F30(neo_CriAdxStream* self, int32_t volume);
// @abi 0x007D53B0 void(ecx,s0)
void CriAdxStream_SetPan2D_007D53B0(neo_CriAdxStream* self, int32_t angle);
// @abi 0x004C40C0 void(ecx,s0,s1,s2,s3:b)
void CriAdxStream_SetPosition_004C40C0(neo_CriAdxStream* self, float x, float y, float z, bool is3D);
// @abi 0x004C4050 void(ecx,s0,s1)
void CriAdxStream_SetMinMaxDistance_004C4050(neo_CriAdxStream* self, float minDistance, float maxDistance);
// @abi 0x004CFCF0 eax(ecx,s0,s1,s2,s3:b,s4)
neo_BufferedSoundWii* BufferedSoundWii_Constructor_004CFCF0(neo_BufferedSoundWii* self, int32_t numChannels,
                                                            int32_t frequency, int32_t unused1, bool is3D,
                                                            int32_t unused2);
// @abi 0x004CF600 al(ecx,s0,s1)
bool BufferedSoundWii_LoadBlocking_004CF600(neo_BufferedSoundWii* self, const char* fileName, int32_t unused);

// @abi 0x004C5140 eax()
AudioOutput_t* AudioOutput_t_GetInstance_004C5140();
// @abi 0x004C5170 eax(s0)
word_t AudioOutput_t_AdjustVolume_004C5170(word_t volume);
// @abi 0x004C5180 eax(s0)
int32_t ApplySpeakerAngle_004C5180(int32_t angle);
// @abi 0x004B89D0 st0(ecx,s0)
float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position);
// @abi 0x004D5470 st0(s0)
float GetListenerOcclusion_004D5470(const float* position);
// @abi 0x004BDE50 al(s0:b,s1,s2)
uint8_t cAudioManager_ComputeVolume_004BDE50(uint8_t volume, float radius, float distance);
// @abi 0x004BE5A0 void(ecx,s0,s1)
void cAudioManager_FadeOcclusionTo_004BE5A0(cAudioManager* self, float target, float* value);
// @abi 0x004BDE80 eax(s0)
word_t ReturnZero_004BDE80(const float* position);
// @abi 0x004CD390 void(ecx,s0,s1,s2,s3)
void VolumeFader_t_FadeTo_004CD390(VolumeFader_t* self, float from, float to, float duration, float power);
// @abi 0x004CD3D0 al(ecx)
bool VolumeFader_t_Update_004CD3D0(VolumeFader_t* self);

// @abi 0x004CA880 al(ecx)
uint8_t ScriptedStream_t_IsReady_004CA880(ScriptedStream_t* self);
// @abi 0x004CA890 al(ecx,s0,s1,s2,s3)
bool ScriptedStream_t_Play_004CA890(ScriptedStream_t* self, int32_t volume, CEntity* entity, const float* position,
                                    int32_t radius);
// @abi 0x004CAA70 void(ecx)
void ScriptedStream_t_Stop_004CAA70(ScriptedStream_t* self);

// @abi 0x0056B730 eax(ecx,s0,s1)
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
// @abi 0x0058B2B0 eax(ecx,s0,s1,s2)
int32_t CTextOverlay_SetText_0058B2B0(CTextOverlay* self, const wchar16* text, int32_t playSound, int32_t displayTimeMs);
// @abi 0x0058A0E0 void(ecx,s0)
void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, word_t priority);
// @abi 0x004F7E00 eax(ecx,s0)
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x007D6FE0 eax(ecx,s0)
int32_t cSpeechManager_FindCharacter_007D6FE0(cSpeechManager* self, const char* name);
// @abi 0x00414B80 eax(ecx,s0,s1)
int32_t cSpeechManager_GetContextOffset_00414B80(cSpeechManager* self, int32_t character, int32_t context);
// @abi 0x007D6F10 void(ecx)
void cSpeechManager_ReleaseEffectPools_007D6F10(cSpeechManager* self);
// @abi 0x004CB3B0 void(ecx)
void cSpeechManager_StopAll_004CB3B0(cSpeechManager* self);

// @abi 0x005F83D0 void(ecx)
void FaceAnimSlot_t_Release_005F83D0(FaceAnimSlot_t* self);
// @abi 0x005F8400 al(ecx,s0)
bool FaceAnimSlot_t_Acquire_005F8400(FaceAnimSlot_t* self, uint32_t size);

// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x00445330 eax(ecx,s0,s1:2,s3)
VectorIterator<uint16_t>* vector_InsertU16_00445330(StdVector<uint16_t>* self, VectorIterator<uint16_t>* result,
                                                    VectorIterator<uint16_t> where, const uint16_t* value);
// @abi 0x007D7E80 void(ecx)
void vector_Tidy_007D7E80(StdVector<LipsyncCharacter>* self);
// @abi 0x007D8010 void(ecx,s0)
void vector_PushBack_007D8010(StdVector<LipsyncCharacter>* self, const LipsyncCharacter* value);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x0053CF10 eax()
String_t* Paths_GetLevelFolder_0053CF10();
// @abi 0x0053BCC0 eax(s0,s1)
BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);
// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();
// @abi 0x004CDEB0 void()
void Audio_TrackPeakMemory_004CDEB0();
// @abi 0x004CE8B0 void(s0)
void UnloadBank_004CE8B0(int32_t bank);
// @abi 0x0054A770 al(s0:b)
bool CheckDiscStatus_0054A770(bool showAlways);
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

static inline String_t* DirectorName(cSpeechManager* self)
{
    return (String_t*)&self->directorName;
}

static inline StdVector<LipsyncCharacter>* LipsyncCharacters(cSpeechManager* self)
{
    return (StdVector<LipsyncCharacter>*)self->lipsyncEntries;
}

static inline neo_CriAdxStream* StreamOf(ScriptedStream_t* self)
{
    return (neo_CriAdxStream*)self->stream;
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

static inline int32_t FloorToInt(float value)
{
    return (int32_t)(float)floor(value);
}

static inline void SetAdjustedVolume(ScriptedStream_t* self, int32_t volume)
{
    AudioOutput_t_GetInstance_004C5140();
    int32_t adjusted = (int32_t)AudioOutput_t_AdjustVolume_004C5170((word_t)volume);
    CriAdxStream_SetVolume_004C3F30(StreamOf(self), adjusted);
}

// Plays the stream at a 0..127 volume, scaled by the speech volume.
static inline void SetSpeechVolume(ScriptedStream_t* self, int32_t volume)
{
    int32_t speechVolume = (int32_t)cMusicManager_GetSpeechVolume_004C6B40(&g_MusicManager_006FC1B8);
    float product = (float)((int64_t)speechVolume * volume);
    SetAdjustedVolume(self, FloorToInt((float)(product / 127.0)));
}

// Bytes for new[]; everything if that does not fit 32 bits, so that the allocation fails.
static inline uint32_t ArrayBytes(uint32_t count, uint32_t elementSize)
{
    uint64_t bytes = (uint64_t)count * elementSize;
    return bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes;
}

template <class T> static inline uint32_t SizeOf(const StdVector<T>* vector)
{
    return vector->first != nullptr ? (uint32_t)(vector->last - vector->first) : 0;
}

// The library's checked operator[].
template <class T> static inline T& ElementAt(StdVector<T>* vector, uint32_t index)
{
    if (index >= SizeOf(vector)) {
        _invalid_parameter_noinfo_00618954();
    }
    return vector->first[index];
}

static inline void ReadFile(BufferedStream* file, void* data, int32_t size)
{
    CallThis<void>(VFUNC(file, kFileRead), file, data, size);
}

static inline int32_t ReadLine(BufferedStream* file, char* line, int32_t size)
{
    return CallThis<int32_t>(VFUNC(file, kFileReadLine), file, line, size);
}

static inline bool IsAtEnd(BufferedStream* file)
{
    return CallThis<bool>(VFUNC(file, kFileIsAtEnd), file);
}

static inline void CloseFile(BufferedStream* file)
{
    CallThis<void>(VFUNC(file, kFileClose), file);
}

// ---- ScriptedStream_t ----

// Opens a scripted stream and finds its subtitles: in the level's container if there is one, else as
// scripted\<level>\<name>\pc_stream.wav. Only the first 8 letters of the name count.
// @fn 0x007D6980 void(ecx,s0,s1)
extern "C" void ScriptedStream_t_Prepare_007D6980(ScriptedStream_t* self, const char* name, int32_t a2)
{
    // a2 only reaches unused arguments and the byte at +E.
    String_t folder;
    String_t_String_t_005FDE50(&folder, name);
    String_t_Truncate_005FDC70(&folder, 8);
    String_t_ToUpper_005FDBD0(&folder);

    if (cMusicManager_HasLevelContainer_004C6B70(&g_MusicManager_006FC1B8)) {
        String_t start;
        String_t streamPath;
        String_t tagPath;
        ConcatStringCString_005FDEC0(&streamPath, ConcatCStringString_005FDF00(&start, "SCRIPTED\\", &folder),
                                     "\\STREAM.ADX");
        String_t_Dtor_005FDB40(&start);
        ConcatStringCString_005FDEC0(&tagPath, ConcatCStringString_005FDF00(&start, "SCRIPTED\\", &folder),
                                     "\\STREAM.TAG");
        String_t_Dtor_005FDB40(&start);

        self->subtitleTags =
            cMusicManager_FindStreamTags_007D5BD0(&g_MusicManager_006FC1B8, tagPath.text, &self->numSubtitleTags);
        int32_t file = cMusicManager_FindStreamFile_007D5A80(&g_MusicManager_006FC1B8, streamPath.text);
        void* container = cMusicManager_GetLevelContainer_004C6B60(&g_MusicManager_006FC1B8);
        if (file != kNotFound) {
            // An empty function in this version, so nothing is opened here.
            cSampleManager_SetChannelLoopPoints_004C8D70(AT(word_t, container, 0x4), (word_t)file, (word_t)a2);
            IsPrepared(self) = true;
        }
        String_t_Dtor_005FDB40(&tagPath);
        String_t_Dtor_005FDB40(&streamPath);
    } else {
        String_t levelName;
        String_t_String_t_005FDE50(&levelName, g_LevelNames_006EBF90[g_LevelNumber_006ECBA0].text);

        bool streamTagsLoaded = AT(bool, &g_MusicManager_006FC1B8, 0x0);
        if (streamTagsLoaded) {
            String_t tagPath;
            ConcatStringCString_005FDEC0(&tagPath, &folder, "\\pc_stream.tag");
            String_t_ToLower_005FDC10(&tagPath);
            self->subtitleTags =
                cMusicManager_FindStreamTags_007D5BD0(&g_MusicManager_006FC1B8, tagPath.text, &self->numSubtitleTags);
            String_t_Dtor_005FDB40(&tagPath);
        }

        String_t levelPath;
        String_t levelFolder;
        String_t streamFolder;
        String_t streamPath;
        String_t* left = ConcatCStringString_005FDF00(&levelPath, "scripted\\", &levelName);
        left = ConcatStringCString_005FDEC0(&levelFolder, left, "\\");
        left = ConcatStringString_005FDE90(&streamFolder, left, &folder);
        ConcatStringCString_005FDEC0(&streamPath, left, "\\pc_stream.wav");
        String_t_Dtor_005FDB40(&streamFolder);
        String_t_Dtor_005FDB40(&levelFolder);
        String_t_Dtor_005FDB40(&levelPath);

        if (!CriAdxStream_HasSubStream_0042EF80(StreamOf(self), streamPath.text)) {
            String_t_Dtor_005FDB40(&streamPath);
            String_t_Dtor_005FDB40(&levelName);
            String_t_Dtor_005FDB40(&folder);
            return;
        }
        CriAdxStream_OpenSubStream_004C45F0(StreamOf(self), streamPath.text, a2);
        IsPrepared(self) = true;
        String_t_Dtor_005FDB40(&streamPath);
        String_t_Dtor_005FDB40(&levelName);
    }

    SetAdjustedVolume(self, kScriptedStreamStartVolume);
    CStrId_t_SetString_005FDD60((String_t*)&self->name, name);
    AT(uint8_t, self, 0xE) = (uint8_t)a2;
    self->isPending = false;
    String_t_Dtor_005FDB40(&folder);
}

// Sets the stream's volume, angle and 3D position for a source at this place. Volume changes are
// faded; the volume is 0 from the radius on.
// @fn 0x004CABF0 void(ecx,s0,s1,s2,s3:b)
extern "C" void ScriptedStream_t_Update3DVolume_004CABF0(ScriptedStream_t* self, const float* position, int32_t volume,
                                                         int32_t radius, bool ignoreAngle)
{
    float distance = (float)sqrt(cAudioManager_GetDistanceSquared_004B89D0(&g_AudioManager_006EE908, position));
    int32_t oldVolume = self->currentVolume;
    float maxDistance = (float)radius;
    int32_t angle = 0;
    VolumeFader_t* fader = (VolumeFader_t*)self->fader;

    if (maxDistance > distance) {
        float occlusion = GetListenerOcclusion_004D5470(position);
        self->currentVolume = cAudioManager_ComputeVolume_004BDE50((uint8_t)volume, maxDistance, distance);
        if (self->useOcclusion) {
            if (self->firstUpdate) {
                self->occlusion = occlusion;
            } else {
                cAudioManager_FadeOcclusionTo_004BE5A0(&g_AudioManager_006EE908, occlusion, &self->occlusion);
            }
            self->currentVolume = FloorToInt((float)((double)self->currentVolume * self->occlusion));
        }
        if (!ignoreAngle) {
            angle = (int32_t)ReturnZero_004BDE80(position);
        }
        if (self->firstUpdate) {
            float target = (float)self->currentVolume;
            VolumeFader_t_FadeTo_004CD390(fader, target, target, 0.0f, 1.0f);
            self->firstUpdate = false;
        } else if (self->currentVolume != oldVolume) {
            VolumeFader_t_FadeTo_004CD390(fader, fader->value, (float)self->currentVolume, kFadeSeconds, 1.0f);
        }
    } else {
        self->currentVolume = 0;
        VolumeFader_t_FadeTo_004CD390(fader, 0.0f, 0.0f, kFadeSeconds, 1.0f);
    }

    VolumeFader_t_Update_004CD3D0(fader);
    float fadedVolume = fader->value;
    int32_t speechVolume = (int32_t)cMusicManager_GetSpeechVolume_004C6B40(&g_MusicManager_006FC1B8);
    float product = (float)((double)speechVolume * fadedVolume);
    int32_t streamVolume = FloorToInt((float)(product / 127.0));
    if (!cMusicManager_IsInGame_004C6B50(&g_MusicManager_006FC1B8)) {
        streamVolume = 0;
    }
    SetAdjustedVolume(self, streamVolume);

    AudioOutput_t_GetInstance_004C5140();
    CriAdxStream_SetPan2D_007D53B0(StreamOf(self), ApplySpeakerAngle_004C5180(angle));
    CriAdxStream_SetPosition_004C40C0(StreamOf(self), position[0], position[1], position[2], true);
    CriAdxStream_SetMinMaxDistance_004C4050(StreamOf(self), 1.0f, maxDistance);
}

// Shows the subtitle that belongs to the stream's present position, or none.
static void UpdateSubtitle(ScriptedStream_t* self)
{
    self->currentTag = kNoTag;
    if (!IsPlaying(self) || !CriAdxStream_IsPlaying_004C3E50(StreamOf(self)) || self->numSubtitleTags <= 0) {
        return;
    }

    const SubtitleTag* tags = (const SubtitleTag*)self->subtitleTags;
    uint32_t now = CriAdxStream_GetPosition_004C4170(StreamOf(self));
    for (int32_t i = 0; i < self->numSubtitleTags; i++) {
        if (tags[i].isEnabled && now >= tags[i].start && now < tags[i].end) {
            self->currentTag = i;
            break;
        }
    }

    if (g_SubtitlesEnabled_007605E4 != 0 && self->currentTag != kNoTag) {
        const wchar16* text = CText_GetText_0056B730(&g_LevelText_0075FC88, tags[self->currentTag].text.text, nullptr);
        CTextOverlay_SetText_0058B2B0(&g_SubtitleOverlay_006C07B8, text, 0, -1);
    } else {
        g_SubtitleOverlay_006C07B8.isActive = 0;
        CTextOverlay_SetPriority_0058A0E0(&g_SubtitleOverlay_006C07B8, 0);
    }
}

// Every frame: follows the stream's entity, sets the volume, starts a pending stream once it is
// ready, stops one that has ended, and updates the subtitle.
// @fn 0x004CAFA0 void(ecx)
extern "C" void ScriptedStream_t_Service_004CAFA0(ScriptedStream_t* self)
{
    if (self->positionMode != kPositionNone) {
        if (self->positionMode == kPositionFromEntity) {
            CEntity* entity = (CEntity*)self->entity;
            if (entity == nullptr) {
                return;
            }
            const float* position;
            if ((entity->classFlags & kClassPed) == kClassPed) {
                Frame_t* head = (Frame_t*)CPed_GetBoneNode_004F7E00((CPed*)entity, kBoneHead);
                if (head->root->dirty) {
                    Frame_t_UpdateIfDirty_005C0880(head);
                }
                position = head->world.m[3];
            } else {
                position = ((const Clump_t*)entity->clump)->rootFrame->local.m[3];
            }
            self->position[0] = position[0];
            self->position[1] = position[1];
            self->position[2] = position[2];
            self->position[3] = position[3];
        }
        bool ignoreAngle = !cMusicManager_IsSpeechOccludedWhenFacingAway_004C6B30(&g_MusicManager_006FC1B8);
        ScriptedStream_t_Update3DVolume_004CABF0(self, self->position, self->volume, self->radius, ignoreAngle);
    } else if (IsPlaying(self)) {
        SetSpeechVolume(self, self->volume);
    }

    if (self->isPending && ScriptedStream_t_IsReady_004CA880(self)) {
        self->isPending = false;
        if (self->hasPendingPosition) {
            ScriptedStream_t_Play_004CA890(self, self->pendingVolume, nullptr, self->pendingPosition, self->pendingRadius);
            self->hasPendingPosition = false;
        } else {
            ScriptedStream_t_Play_004CA890(self, self->pendingVolume, (CEntity*)self->pendingEntity, nullptr,
                                           self->pendingRadius);
        }
    }

    if (!IsPrepared(self)) {
        if (IsPlaying(self) && (CallThis<bool>(VFUNC(self->stream, kStreamIsFinished), self->stream) ||
                                !CallThis<bool>(VFUNC(self->stream, kStreamIsPlaying), self->stream))) {
            ScriptedStream_t_Stop_004CAA70(self);
        }
        // This also replaces the volume a positioned stream was given above.
        if (!IsPrepared(self) && IsPlaying(self) &&
            !CallThis<bool>(VFUNC(self->stream, kStreamIsFinished), self->stream) &&
            CallThis<bool>(VFUNC(self->stream, kStreamIsPlaying), self->stream)) {
            SetSpeechVolume(self, self->pendingVolume);
        }
    }

    UpdateSubtitle(self);
}

// ---- cSpeechManager ----

// Makes the four streams and the three pools of short effects; nothing is loaded yet.
// @fn 0x007D7090 eax(ecx)
extern "C" cSpeechManager* cSpeechManager_Constructor_007D7090(cSpeechManager* self)
{
    for (int32_t i = 0; i < kNumSpeechCharacters; i++) {
        String_t_String_t_005FDA60(NameOf(&Characters(self)[i]));
    }
    String_t_String_t_005FDA60(DirectorName(self));

    for (int32_t i = 0; i < kNumSpeechStreams; i++) {
        bool isDirector = i == kDirectorStream;
        String_t containerName;
        String_t path;
        String_t_String_t_005FDA60(&containerName);
        String_t_AssignString_005FDD40(&containerName, ConcatStringCString_005FDEC0(&path, &g_AudioFolder_006EE900,
                                                                                   isDirector ? "SCRIPTED" : "SPEECH"));
        String_t_Dtor_005FDB40(&path);

        neo_CriAdxStream* stream = (neo_CriAdxStream*)Mem_Alloc_00580ED0(sizeof(neo_CriAdxStream));
        if (stream != nullptr) {
            // The name made for the other three is not used: LoadLevel opens their containers.
            stream = isDirector ? CriAdxStream_Constructor_004C4950(stream, containerName.text, true, true)
                                : CriAdxStream_Constructor_004C4950(stream, nullptr, true, false);
        }
        self->streams[i] = stream;
        String_t_Dtor_005FDB40(&containerName);
        self->channelInUse[i] = false;
    }

    self->numCharacters = 0;
    for (int32_t i = 0; i < kNumSpeechCharacters * kNumSpeechContexts; i++) {
        self->usedLines[i] = 0;
        self->lastLine[i] = 0xFF;
    }
    for (int32_t i = 0; i < kNumSpeechContexts; i++) {
        self->contextFlagA[i] = false;
        self->contextIsPooled[i] = false;
    }
    self->contextFlagA[40] = true;
    self->contextFlagA[33] = true;
    self->contextFlagA[35] = true;

    tSpeechEffectPool* pools = EffectPools(self);
    pools[0].context = 33;
    pools[0].count = 6;
    pools[0].isPlayer = false;
    pools[1].context = 35;
    pools[1].count = 6;
    pools[1].isPlayer = false;
    pools[2].context = 33;
    pools[2].count = 4;
    pools[2].isPlayer = true;
    for (int32_t p = 0; p < kNumEffectPools; p++) {
        tSpeechEffectPool* pool = &pools[p];
        pool->sounds = Mem_Alloc_00580ED0(ArrayBytes((uint32_t)pool->count, sizeof(PooledSpeechEffect)));
        for (int32_t i = 0; i < pool->count; i++) {
            neo_BufferedSoundWii* sound = (neo_BufferedSoundWii*)Mem_Alloc_00580ED0(sizeof(neo_BufferedSoundWii));
            if (sound != nullptr) {
                sound = BufferedSoundWii_Constructor_004CFCF0(sound, 1, 24000, 0, false, 0);
            }
            ((PooledSpeechEffect*)pool->sounds)[i].sound = sound;
        }
        self->contextIsPooled[pool->context] = true;
    }

    self->field3414 = 0;
    self->field3418 = 1;
    self->field341C = 10;
    self->lipsyncEntries = nullptr;
    self->scriptedSpeaker = nullptr;
    self->scriptedSpeakerStream = nullptr;
    self->isLoaded = false;
    return self;
}

// Fills every pool with different random lines of its context, spoken by GENERIC or PLAYER.
// Never ends if the character has fewer lines for the context than the pool has places.
// @fn 0x007D7440 void(ecx)
extern "C" void cSpeechManager_LoadEffectPools_007D7440(cSpeechManager* self)
{
    for (int32_t p = 0; p < kNumEffectPools; p++) {
        tSpeechEffectPool* pool = &EffectPools(self)[p];
        int32_t character = cSpeechManager_FindCharacter_007D6FE0(self, pool->isPlayer ? "PLAYER" : "GENERIC");
        if (character == kNotFound) {
            continue;
        }
        int32_t context = pool->context;
        int32_t firstLine = cSpeechManager_GetContextOffset_00414B80(self, character, context);
        int32_t numLines = cSpeechManager_GetContextOffset_00414B80(self, character, context + 1) - firstLine;
        if (numLines == 0) {
            continue;
        }

        int32_t count = pool->count;
        int32_t* chosen = (int32_t*)Mem_Alloc_00580ED0(ArrayBytes((uint32_t)count, sizeof(int32_t)));
        for (int32_t i = 0; i < count; i++) {
            chosen[i] = kNoLine;
        }
        for (int32_t i = 0; i < count; i++) {
            int32_t line;
            bool isTaken;
            do {
                line = (int32_t)((uint32_t)Random_00401000() % (uint32_t)numLines) + firstLine;
                isTaken = false;
                for (int32_t j = 0; j < i && !isTaken; j++) {
                    isTaken = chosen[j] == line;
                }
            } while (isTaken);
            chosen[i] = line;

            char number[16];
            sprintf(number, "%d", line);
            String_t characterPath;
            String_t characterFolder;
            String_t pathWithoutExtension;
            String_t path;
            String_t* left =
                ConcatCStringString_005FDF00(&characterPath, "AUDIO/PC/SPEECH/", NameOf(&Characters(self)[character]));
            left = ConcatStringCString_005FDEC0(&characterFolder, left, "/");
            left = ConcatStringCString_005FDEC0(&pathWithoutExtension, left, number);
            ConcatStringCString_005FDEC0(&path, left, ".snd");
            String_t_Dtor_005FDB40(&pathWithoutExtension);
            String_t_Dtor_005FDB40(&characterFolder);
            String_t_Dtor_005FDB40(&characterPath);

            bool isLoaded =
                BufferedSoundWii_LoadBlocking_004CF600(((PooledSpeechEffect*)pool->sounds)[i].sound, path.text, 0);
            ((PooledSpeechEffect*)pool->sounds)[i].isLoaded = isLoaded;
            String_t_Dtor_005FDB40(&path);
        }
        Mem_Free_00580EF0(chosen);
    }
}

// The lip sync keys of one line, from its own offset up to the next line's.
static bool CopyLipsyncLine(cSpeechManager* self, FaceAnimSlot_t* slot, const char* name, uint32_t context, uint32_t line)
{
    uint32_t index = 0;
    while (index < SizeOf(LipsyncCharacters(self))) {
        if (String_t_Equals_005FDA80(&ElementAt(LipsyncCharacters(self), index).name, name)) {
            break;
        }
        index++;
    }
    if (index == SizeOf(LipsyncCharacters(self))) {
        return false;
    }

    LipsyncCharacter* character = &ElementAt(LipsyncCharacters(self), index);
    uint32_t c = 0;
    while (c < character->numContexts && character->contexts[c].context != context) {
        c++;
    }
    if (c == character->numContexts) {
        return false;
    }
    const uint8_t* source = character->data;
    if (source == nullptr || line >= character->contexts[c].numLines) {
        return false;
    }

    int32_t start = ElementAt(&character->contexts[c].lineOffsets, line);
    source += start;
    line++;
    if (line == character->contexts[c].numLines) {
        line = 0;
        c++;
    }
    int32_t end = ElementAt(&character->contexts[c].lineOffsets, line);
    uint32_t numKeys = (uint32_t)((end - start) / 3);
    if (!FaceAnimSlot_t_Acquire_005F8400(slot, numKeys)) {
        return false;
    }
    for (uint32_t i = 0; i < numKeys; i++) {
        LipsyncKey* key = &((LipsyncKey*)slot->buffer)[i];
        memcpy(&key->value, source, sizeof(key->value));
        key->phoneme = source[2];
        source += 3;
    }
    return true;
}

// Copies the lip sync keys of a character's line into the slot; false if there are none or no
// buffer is free.
// @fn 0x007D79A0 al(ecx,s0,s1,s2,s3)
extern "C" bool cSpeechManager_GetLipsyncData_007D79A0(cSpeechManager* self, FaceAnimSlot_t* slot, const char* character,
                                                       int32_t context, int32_t line)
{
    FaceAnimSlot_t_Release_005F83D0(slot);
    if (self->lipsyncEntries == nullptr) {
        return false;
    }
    String_t name;
    String_t_String_t_005FDE50(&name, character);
    String_t_ToUpper_005FDBD0(&name);
    bool found = CopyLipsyncLine(self, slot, name.text, (uint32_t)context, (uint32_t)line);
    String_t_Dtor_005FDB40(&name);
    return found;
}

// Frees the lip sync data of every character.
static void FreeLipsync(cSpeechManager* self)
{
    if (self->lipsyncEntries == nullptr) {
        return;
    }
    for (uint32_t i = 0; i < SizeOf(LipsyncCharacters(self)); i++) {
        LipsyncContext* contexts = ElementAt(LipsyncCharacters(self), i).contexts;
        if (contexts != nullptr) {
            uint8_t* block = (uint8_t*)contexts - sizeof(int32_t);
            for (int32_t c = AT(int32_t, block, 0) - 1; c >= 0; c--) {
                StdVector<uint16_t>* offsets = &contexts[c].lineOffsets;
                if (offsets->first != nullptr) {
                    Mem_Free_00580EF0(offsets->first);
                }
                offsets->first = nullptr;
                offsets->last = nullptr;
                offsets->end = nullptr;
            }
            Mem_Free_00580EF0(block);
        }
        if (ElementAt(LipsyncCharacters(self), i).data != nullptr) {
            Mem_Free_00580EF0(ElementAt(LipsyncCharacters(self), i).data);
        }
    }
    StdVector<LipsyncCharacter>* characters = LipsyncCharacters(self);
    if (characters != nullptr) {
        vector_Tidy_007D7E80(characters);
        Mem_Free_00580EF0(characters);
    }
    self->lipsyncEntries = nullptr;
}

// Drops the level's effects, character names, containers and lip sync data.
// @fn 0x004CCC40 void(ecx)
extern "C" void cSpeechManager_UnloadLevel_004CCC40(cSpeechManager* self)
{
    cSpeechManager_ReleaseEffectPools_007D6F10(self);
    for (int32_t i = 0; i < self->numCharacters; i++) {
        String_t* name = NameOf(&Characters(self)[i]);
        if (name->capacity > 0) {
            String_t_Dtor_005FDB40(name);
        }
    }
    cSpeechManager_StopAll_004CB3B0(self);
    for (int32_t i = 0; i < kNumSpeechStreams; i++) {
        CriAdxStream_CloseContainer_004AE940((neo_CriAdxStream*)self->streams[i]);
        self->channelInUse[i] = false;
    }
    self->isLoaded = false;
    self->numCharacters = 0;
    if (DirectorName(self)->capacity > 0) {
        String_t_Dtor_005FDB40(DirectorName(self));
    }
    FreeLipsync(self);
}

// new LipsyncContext[count], with the count in front.
static LipsyncContext* NewLipsyncContexts(int32_t count)
{
    uint32_t bytes = ArrayBytes((uint32_t)count, sizeof(LipsyncContext));
    bytes = bytes > 0xFFFFFFFFu - sizeof(int32_t) ? 0xFFFFFFFFu : bytes + (uint32_t)sizeof(int32_t);
    uint8_t* block = (uint8_t*)Mem_Alloc_00580ED0(bytes);
    if (block == nullptr) {
        return nullptr;
    }
    AT(int32_t, block, 0) = count;
    LipsyncContext* contexts = (LipsyncContext*)(block + sizeof(int32_t));
    for (int32_t i = 0; i < count; i++) {
        contexts[i].lineOffsets.first = nullptr;
        contexts[i].lineOffsets.last = nullptr;
        contexts[i].lineOffsets.end = nullptr;
    }
    return contexts;
}

// vector::push_back as the compiler inlined it.
static void AppendOffset(StdVector<uint16_t>* offsets, const uint16_t* offset)
{
    uint16_t* first = offsets->first;
    if (first != nullptr && SizeOf(offsets) < (uint32_t)(offsets->end - first)) {
        *offsets->last = *offset;
        offsets->last++;
        return;
    }
    VectorIterator<uint16_t> where = {offsets, offsets->last};
    if (first > where.position) {
        _invalid_parameter_noinfo_00618954();
    }
    VectorIterator<uint16_t> inserted;
    vector_InsertU16_00445330(offsets, &inserted, where, offset);
}

// *(vector.end() - 1) with the library's iterator checks.
static uint16_t LastOffset(const StdVector<uint16_t>* offsets)
{
    const uint16_t* position = offsets->last;
    if (offsets->first > position) {
        _invalid_parameter_noinfo_00618954();
    }
    position--;
    if (position > offsets->last || position < offsets->first) {
        _invalid_parameter_noinfo_00618954();
    }
    if (position >= offsets->last) {
        _invalid_parameter_noinfo_00618954();
    }
    return *position;
}

// Reads the level's LIPSYNC.LSD: per character a name, the line offsets of each context, and the keys.
// @fn 0x004CCCD0 void(ecx)
extern "C" void cSpeechManager_LoadLipsync_004CCCD0(cSpeechManager* self)
{
    String_t path;
    const char* fileName = g_LipsyncFileName_00696F68;
    ConcatStringCString_005FDEC0(&path, Paths_GetLevelFolder_0053CF10(), fileName);
    BufferedStream* file = RawFile_Open_0053BCC0(path.text, 1);
    if (file != nullptr) {
        StdVector<LipsyncCharacter>* characters =
            (StdVector<LipsyncCharacter>*)Mem_Alloc_00580ED0(sizeof(StdVector<LipsyncCharacter>));
        if (characters != nullptr) {
            characters->first = nullptr;
            characters->last = nullptr;
            characters->end = nullptr;
        }
        self->lipsyncEntries = characters;

        while (!IsAtEnd(file)) {
            char name[260];
            ReadLine(file, name, kMaxLineLength);
            if (name[0] == '\0') {
                continue;
            }

            uint8_t numContexts;
            ReadFile(file, &numContexts, 1);
            LipsyncContext* contexts = NewLipsyncContexts(numContexts + 1);
            for (uint32_t c = 0; c < (uint32_t)numContexts + 1; c++) {
                LipsyncContext* context = &contexts[c];
                ReadFile(file, &context->context, 1);
                ReadFile(file, &context->numLines, 1);
                for (uint32_t line = 0; line < context->numLines; line++) {
                    uint16_t offset;
                    ReadFile(file, &offset, 2);
                    AppendOffset(&context->lineOffsets, &offset);
                }
            }

            // The extra context's last offset is the size of the keys.
            int32_t dataSize = LastOffset(&contexts[numContexts].lineOffsets);
            uint8_t* data = nullptr;
            if (dataSize != 0) {
                data = (uint8_t*)Mem_Alloc_00580ED0((word_t)dataSize);
                ReadFile(file, data, dataSize);
            }

            LipsyncCharacter character;
            String_t_String_t_005FDA60(&character.name);
            CStrId_t_SetString_005FDD60(&character.name, name);
            String_t_ToUpper_005FDBD0(&character.name);
            character.numContexts = numContexts;
            character.contexts = contexts;
            character.data = data;
            vector_PushBack_007D8010(LipsyncCharacters(self), &character);
            String_t_Dtor_005FDB40(&character.name);
        }
        CloseFile(file);
    }
    String_t_Dtor_005FDB40(&path);
}

// Opens the level's speech container for one stream. Only the last stream's result is kept.
static inline void OpenLevelContainer(cSpeechManager* self, int32_t stream, bool is3D)
{
    String_t containerPath;
    String_t folder;
    String_t pathWithoutExtension;
    String_t path;
    String_t_String_t_005FDA60(&containerPath);
    const char* levelFolder = g_LevelFolders_006EB580[g_LevelNumber_006ECBA0].text;
    String_t* left = ConcatStringCString_005FDEC0(&folder, &g_AudioFolder_006EE900, "SPEECH/");
    left = ConcatStringCString_005FDEC0(&pathWithoutExtension, left, levelFolder);
    left = ConcatStringCString_005FDEC0(&path, left, ".fsb");
    String_t_AssignString_005FDD40(&containerPath, left);
    String_t_Dtor_005FDB40(&path);
    String_t_Dtor_005FDB40(&pathWithoutExtension);
    String_t_Dtor_005FDB40(&folder);
    self->isLoaded =
        CriAdxStream_OpenContainer_004C3B10((neo_CriAdxStream*)self->streams[stream], containerPath.text, is3D);
    self->channelInUse[stream] = false;
    String_t_Dtor_005FDB40(&containerPath);
}

// Opens the level's speech containers, then reads speech.lst and the context map of every character
// in it, the pooled effects and the lip sync data.
// @fn 0x004CCFC0 void(ecx)
extern "C" void cSpeechManager_LoadLevel_004CCFC0(cSpeechManager* self)
{
    for (int32_t i = 0; i < kNumSpeechStreams; i++) {
        if (i == kDirectorStream) {
            OpenLevelContainer(self, kDirectorStream, false);
        } else {
            OpenLevelContainer(self, i, true);
        }
    }

    String_t levelPath;
    String_t levelFolder;
    String_t listPath;
    const char* listName = g_SpeechListFileName_00696F64;
    String_t* left = ConcatStringCString_005FDEC0(&levelPath, &g_LevelsPath_007595E4,
                                                  g_LevelFolders_006EB580[g_LevelNumber_006ECBA0].text);
    left = ConcatStringCString_005FDEC0(&levelFolder, left, "/");
    ConcatStringCString_005FDEC0(&listPath, left, listName);
    String_t_Dtor_005FDB40(&levelFolder);
    String_t_Dtor_005FDB40(&levelPath);

    BufferedStream* list = RawFile_Open_0053BCC0(listPath.text, 1);
    if (list != nullptr) {
        // In this order, because an empty line makes the original write a 0 in front of `line`.
        struct {
            char name[32];
            char line[260];
        } text;
        int32_t index = 0;
        int32_t baseIndex = 0;
        while (ReadLine(list, text.line, 0x100) != 0) {
            // Cuts off the last character, the line's end.
            AT(char, &text, (ptrdiff_t)sizeof(text.name) - 1 + (ptrdiff_t)strlen(text.line)) = '\0';
            if (text.line[0] == '\0') {
                continue;
            }

            String_t speechFolder;
            String_t characterFolder;
            String_t mapPath;
            left = String_t_String_t_005FDE50(&speechFolder, "AUDIO/PC/SPEECH/");
            left = ConcatStringCString_005FDEC0(&characterFolder, left, text.line);
            ConcatStringCString_005FDEC0(&mapPath, left, "/context_map.bin");
            String_t_Dtor_005FDB40(&characterFolder);
            String_t_Dtor_005FDB40(&speechFolder);

            BufferedStream* file = RawFile_Open_0053BCC0(mapPath.text, 1);
            if (file != nullptr) {
                int32_t size = CallThis<int32_t>(VFUNC(file, kFileGetSize), file);
                SpeechContextMap* map = (SpeechContextMap*)Mem_Alloc_00580ED0((word_t)size);
                ReadFile(file, map, size);
                CloseFile(file);

                memcpy(text.name, map->name, sizeof(text.name));
                text.name[sizeof(text.name) - 1] = '\0';
                tSpeechCharacter* character = &Characters(self)[index];
                CStrId_t_SetString_005FDD60(NameOf(character), text.name);
                character->index = index;
                character->baseIndex = baseIndex;
                for (int32_t i = 0; i < kNumSpeechContexts; i++) {
                    character->contextOffsets[i] = map->contextOffsets[i];
                }
                // Counts the lines up to context 57, not up to the last one.
                baseIndex += cSpeechManager_GetContextOffset_00414B80(self, index, 57);
                Mem_Free_00580EF0(map);
                index++;
            }
            String_t_Dtor_005FDB40(&mapPath);
        }
        CloseFile(list);

        self->numCharacters = index;
        cSpeechManager_LoadEffectPools_007D7440(self);
        if (DirectorName(self)->capacity == 0) {
            CStrId_t_SetString_005FDD60(DirectorName(self), "DIRECTOR_LEO");
        }
        cSpeechManager_LoadLipsync_004CCCD0(self);
    }
    String_t_Dtor_005FDB40(&listPath);
}

// ---- FMOD event banks ----

// What is left of the original's error check.
static inline void CheckFmod(int32_t result)
{
    if (result != 0) {
        Audio_TrackPeakMemory_004CDEB0();
    }
}

// Loads AUDIO/PC/<name>.FEV and the sound data of all its event groups; waits for the disc if needed.
// @fn 0x004CECC0 void(s0,s1)
extern "C" void LoadBank_004CECC0(int32_t bank, const char* name)
{
    EventBank* eventBank = &g_EventBanks_006FFCA0[bank];
    if (eventBank->isLoaded) {
        UnloadBank_004CE8B0(bank);
    }
    Clock_t_GetElapsedMs_004B1840();

    char mediaPath[128];
    strncpy(mediaPath, "AUDIO/PC/", sizeof(mediaPath));
    void* eventSystem = g_FmodEventSystem_00700FB4;
    CheckFmod(CallStd<int32_t>(VFUNC(eventSystem, kEventSystemSetMediaPath), eventSystem, (const char*)mediaPath));

    strncpy(eventBank->name, name, kBankNameSize);
    char projectFile[128];
    _snprintf(projectFile, sizeof(projectFile), "%s.FEV", name);
    Audio_TrackPeakMemory_004CDEB0();
    while (true) {
        eventSystem = g_FmodEventSystem_00700FB4;
        int32_t result = CallStd<int32_t>(VFUNC(eventSystem, kEventSystemLoad), eventSystem, (const char*)projectFile,
                                          (void*)nullptr, &eventBank->eventProject);
        if (result == 0) {
            break;
        }
        CheckDiscStatus_0054A770(result == kFmodError8);
    }
    Audio_TrackPeakMemory_004CDEB0();
    strrchr(name, '/');  // the result is not used

    int32_t numGroups = 0;
    void* project = eventBank->eventProject;
    CheckFmod(CallStd<int32_t>(VFUNC(project, kEventProjectGetNumGroups), project, &numGroups));
    void* group = nullptr;  // unset in the original, which shows only if FMOD fails without writing it
    for (int32_t i = 0; i < numGroups; i++) {
        Clock_t_GetElapsedMs_004B1840();
        project = eventBank->eventProject;
        CheckFmod(CallStd<int32_t>(VFUNC(project, kEventProjectGetGroupByIndex), project, i, (int32_t)0, &group));
        int32_t result;
        do {
            while (CheckDiscStatus_0054A770(false)) {
            }
            int32_t mode = g_LoadEventDataAsync_00700FAE ? 1 : 0;
            result = CallStd<int32_t>(VFUNC(group, kEventGroupLoadEventData), group, (int32_t)kEventResourceSamples, mode);
        } while (result != 0);
        Clock_t_GetElapsedMs_004B1840();
    }
    Audio_TrackPeakMemory_004CDEB0();

    int32_t numCategories = 0;
    eventSystem = g_FmodEventSystem_00700FB4;
    CheckFmod(CallStd<int32_t>(VFUNC(eventSystem, kEventSystemGetNumCategories), eventSystem, &numCategories));
    if (numCategories != 0) {
        if (g_SfxCategory_00700FBC == nullptr) {
            eventSystem = g_FmodEventSystem_00700FB4;
            CheckFmod(CallStd<int32_t>(VFUNC(eventSystem, kEventSystemGetCategory), eventSystem, "sfx",
                                       &g_SfxCategory_00700FBC));
        }
        if (g_MusicCategory_00700FC0 == nullptr) {
            eventSystem = g_FmodEventSystem_00700FB4;
            CheckFmod(CallStd<int32_t>(VFUNC(eventSystem, kEventSystemGetCategory), eventSystem, "music",
                                       &g_MusicCategory_00700FC0));
        }
    }
    Audio_TrackPeakMemory_004CDEB0();
    eventBank->isLoaded = true;
    Clock_t_GetElapsedMs_004B1840();
}
