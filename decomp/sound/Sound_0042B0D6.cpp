// What peds say (the state machine behind their speech handles), all sounds of the player, the
// sound streams of executions, and the reader of AUDIOCNF.INI.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAudioManager.h"
#include "mh2/classes/cDMAudio.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"
#include "mh2/classes/neo_CriAdxStream.h"
#include "mh2/classes/tAudioEntity.h"
#include "mh2/classes/tSampleInfo.h"
#include "mh2/classes/tSound.h"

enum {
    kSpeechEventStop = 0x59,   // cuts off what the ped is saying
    kSpeechEventNone = 0x64,
    kFirstSpeechEvent = 0x27,  // the event that means context 0
    kSpeechContext21 = 0x21,
    kSpeechContext22 = 0x22,   // uses the settings of context 0x21

    kNoChannel = -1,
    kNoCharacter = -1,
    kNoLine = -1,

    kMinAudibleVolume = 5,
};

// The four handles of a ped's speech.
enum { kHandleStop = 0, kHandleReady = 1, kHandlePlay = 2, kHandleFinished = 3 };

// Bones the player's sounds come from.
enum { kBoneQuietSound = 0x3FB, kBoneEvent14 = 0x415, kBoneLoudSound = 0x431 };

// Byte offsets in the stream's vtable.
enum {
    kStreamStop = 0x08,
    kStreamResume = 0x10,
    kStreamHasSound = 0x20,
    kStreamIsPaused = 0x24,
    kStreamIsFinished = 0x28,
};

enum { kExecutionNormal = 0, kExecutionEnvironment = 1, kExecutionJump = 2 };
enum { kFileNormal1 = 0, kFileNormal2 = 1, kFileNormal3 = 2, kFileJump = 3, kNumExecutionFiles = 4 };
enum { kNumExecutionStreams = 2, kMaxExecutionNameLength = 8 };

enum { kNumBanks = 9 };

constexpr float kMaxVolume = 127.0f;
constexpr float kSpeechEventEnd = 98.0f;  // 0x27 + 59 contexts, though the setter takes contexts counted from 1
constexpr float kMouthHeight = 1.8f;
constexpr float kFacingAwayAngle = 45.0f;

extern "C" {
// @abi 0x004CB2A0 eax()
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
// @abi 0x004CB3A0 void(ecx,s0)
void cSpeechManager_ReleaseChannel_004CB3A0(cSpeechManager* self, word_t channel);
// @abi 0x004B68D0 eax(ecx,s0)
void* cSpeechManager_GetStream_004B68D0(cSpeechManager* self, int32_t channel);
// @abi 0x007D6FE0 eax(ecx,s0)
int32_t cSpeechManager_FindCharacter_007D6FE0(cSpeechManager* self, const char* name);
// @abi 0x00459690 eax(ecx,s0)
int32_t cSpeechManager_CountCharactersWithPrefix_00459690(cSpeechManager* self, const char* prefix);
// @abi 0x007D7750 eax(ecx,s0,s1)
int32_t cSpeechManager_PickRandomLine_007D7750(cSpeechManager* self, int32_t character, int32_t context);
// @abi 0x004CB530 eax(ecx,s0)
word_t cSpeechManager_GetCharacterBaseIndex_004CB530(cSpeechManager* self, word_t character);
// @abi 0x007D6F70 eax(ecx,s0,s1,s2:b)
neo_BufferedSoundWii* cSpeechManager_GetRandomPooledEffect_007D6F70(cSpeechManager* self, int32_t context,
                                                                    int32_t* outZero, bool isPlayer);
// @abi 0x004B7CB0 eax(s0)
const char* GetSpeechCharacterName_004B7CB0(CPed* ped);
// @abi 0x004B86A0 st0(s0)
float GetSpeechContextRadius_004B86A0(int32_t context);
// @abi 0x004B86C0 eax(s0)
int32_t GetSpeechContextVolume_004B86C0(int32_t context);

// @abi 0x004C5930 eax(ecx)
word_t cDMAudio_IsDirectorSpeechActive_004C5930(cDMAudio* self);
// @abi 0x007D5A00 al(ecx,s0)
bool cMusicManager_CanPedSpeak_007D5A00(cMusicManager* self, void* ped);
// @abi 0x004C6B40 eax(ecx)
word_t cMusicManager_GetSpeechVolume_004C6B40(cMusicManager* self);
// @abi 0x004BE4D0 eax(s0)
word_t HandleIsFinished_004BE4D0(word_t handle);
// @abi 0x004BE4A0 void(s0,s1)
void HandleSignal_004BE4A0(uint32_t* handle, uint32_t value);
// @abi 0x004C95E0 eax(s0,s1)
word_t cSampleManager_ReturnZero_004C95E0(word_t a1, word_t a2);

// @abi 0x004F9360 eax(ecx)
word_t CPed_GetSpeechChannel_004F9360(CPed* self);
// @abi 0x004F9370 void(ecx,s0)
void CPed_SetSpeechChannel_004F9370(CPed* self, word_t channel);
// Get and set the occlusion of the ped's speech, which fades between frames.
// @abi 0x004F9380 st0(ecx)
float Sub_004F9380(CPed* self);
// @abi 0x004F9390 void(ecx,s0)
void Sub_004F9390(CPed* self, float occlusion);
// @abi 0x004F7E00 eax(ecx,s0)
void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F9A80 eax(ecx)
const Vec4* CPed_GetHeadBonePosition_004F9A80(CPed* self);
// @abi 0x00434B3C eax(ecx)
Matrix* CEntity_GetWorldMatrix_00434B3C(CEntity* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* result, const float* a, const float* b);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec4* self);
// @abi 0x0043E9D0 eax(s0,s1)
Vec4* Vec3Negate_0043E9D0(Vec4* result, const Vec4* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x0041A2E0 eax(s0)
int32_t FloorToInt_0041A2E0(float x);

// @abi 0x004B89D0 st0(ecx,s0)
float cAudioManager_GetDistanceSquared_004B89D0(cAudioManager* self, const float* position);
// @abi 0x004B6F80 void(ecx,s0,s1)
void cAudioManager_CalculateDistance_004B6F80(cAudioManager* self, int32_t* isDone, float distanceSquared);
// Returns the volume unchanged.
// @abi 0x004BDE50 al(s0:b,s1,s2)
uint8_t cAudioManager_ComputeVolume_004BDE50(uint8_t volume, float radius, float distance);
// @abi 0x004D5470 st0(s0)
float GetListenerOcclusion_004D5470(const float* position);
// @abi 0x004BE5A0 void(ecx,s0,s1)
void cAudioManager_FadeOcclusionTo_004BE5A0(cAudioManager* self, float target, float* value);
// Would give the angle of a position; this version has no such thing.
// @abi 0x004BDE80 eax(s0)
word_t ReturnZero_004BDE80(const float* position);
// @abi 0x004B7D70 eax(ecx,s0)
void* cAudioManager_GetPedSpeechStream_004B7D70(cAudioManager* self, CPed* ped);

// @abi 0x004C5140 eax()
word_t AudioOutput_t_GetInstance_004C5140();
// @abi 0x004C5170 eax(s0)
word_t AudioOutput_t_AdjustVolume_004C5170(word_t volume);
// @abi 0x004C5180 eax(s0)
int32_t ApplySpeakerAngle_004C5180(int32_t angle);

// @abi 0x004C3E50 al(ecx)
bool CriAdxStream_IsPlaying_004C3E50(neo_CriAdxStream* self);
// @abi 0x004C3F30 void(ecx,s0)
void CriAdxStream_SetVolume_004C3F30(neo_CriAdxStream* self, int32_t volume);
// @abi 0x007D53B0 void(ecx,s0)
void CriAdxStream_SetPan2D_007D53B0(neo_CriAdxStream* self, int32_t angle);
// @abi 0x004C40C0 void(ecx,s0,s1,s2,s3:b)
void CriAdxStream_SetPosition_004C40C0(neo_CriAdxStream* self, float x, float y, float z, bool is3D);
// @abi 0x004C4050 void(ecx,s0,s1)
void CriAdxStream_SetMinMaxDistance_004C4050(neo_CriAdxStream* self, float minDistance, float maxDistance);
// @abi 0x0041DCC6 void(ecx,s0,s1,s2)
void CriAdxStream_OpenSpeech_0041DCC6(neo_CriAdxStream* self, int32_t start, int32_t index, int32_t unused);
// @abi 0x004C3C20 void(ecx,s0,s1)
void CriAdxStream_PlayEffectStream_004C3C20(neo_CriAdxStream* self, neo_BufferedSoundWii* effect, int32_t unused);
// @abi 0x004C45F0 al(ecx,s0,s1)
bool CriAdxStream_OpenSubStream_004C45F0(neo_CriAdxStream* self, const char* name, int32_t unused);

// @abi 0x004BBA40 void(ecx,s0,s1,s2,s3)
void cAudioManager_PlayFootstep_004BBA40(cAudioManager* self, uint32_t event, float volume, int32_t* isDone,
                                         float* distanceSquared);
// @abi 0x007D3650 void(ecx,s0,s1,s2,s3)
void cAudioManager_PlayPlayerWalkBreath_007D3650(cAudioManager* self, uint32_t event, float volume, void* unused1,
                                                 void* unused2);
// @abi 0x004BAAB0 void(ecx,s0:w,s1,s2,s3)
void cAudioManager_PlayHeartbeat_004BAAB0(cAudioManager* self, uint16_t event, float volume, int32_t* isDone,
                                          float* distanceSquared);
// @abi 0x004BA6B0 void(ecx,s0,s1,s2,s3,s4)
void cAudioManager_PlayPlayerBreath_004BA6B0(cAudioManager* self, int32_t event, float volumeScale, int32_t* isDone,
                                             float* distanceSquared, int32_t isBreathingOut);
// @abi 0x004BA8E0 void(ecx,s0,s1,s2,s3)
void cAudioManager_PlayGasCanSlosh_004BA8E0(cAudioManager* self, int32_t event, float volume, int32_t* isDone,
                                            float* distanceSquared);
// @abi 0x004BAD60 void(ecx,s0,s1,s2,s3)
void cAudioManager_PlayPlayerExertionSpeech_004BAD60(cAudioManager* self, int32_t event, float volume,
                                                     int32_t* isDone, float* distanceSquared);
// @abi 0x004BB2B0 void(ecx,s0,s1,s2,s3)
void cAudioManager_PlayPlayerSpeechContext26_004BB2B0(cAudioManager* self, int32_t event, float volume,
                                                      int32_t* isDone, float* distanceSquared);
// @abi 0x004BAEC0 void(ecx,s0)
void cAudioManager_PlayPlayerSpeech_004BAEC0(cAudioManager* self, int32_t event);
// @abi 0x004BB010 void(ecx)
void cAudioManager_PlayPlayerSpeechContext1F_004BB010(cAudioManager* self);
// @abi 0x004BB160 void(ecx)
void cAudioManager_PlayPlayerSpeechContext20_004BB160(cAudioManager* self);

// @abi 0x007D5A80 eax(ecx,s0)
int32_t cMusicManager_FindStreamFile_007D5A80(cMusicManager* self, const char* name);
// Does nothing in this version.
// @abi 0x004C8D70 void(s0,s1,s2)
void cSampleManager_SetChannelLoopPoints_004C8D70(word_t a1, word_t a2, word_t a3);

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, String_t* other);
// @abi 0x005FE000 eax(ecx,s0)
String_t* String_t_AppendCString_005FE000(String_t* self, const char* text);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB80 eax(ecx,s0:b)
int32_t String_t_IndexOf_005FDB80(String_t* self, char c);
// @abi 0x005FDC70 void(ecx,s0)
void String_t_Truncate_005FDC70(String_t* self, int32_t maxLength);
// @abi 0x005FDBD0 void(ecx)
void String_t_ToUpper_005FDBD0(String_t* self);
// @abi 0x005FDF00 eax(s0,s1,s2)
String_t* ConcatCStringString_005FDF00(String_t* result, const char* left, const String_t* right);
// @abi 0x005FDEC0 eax(s0,s1,s2)
String_t* ConcatStringCString_005FDEC0(String_t* result, const String_t* left, const char* right);
// @abi 0x005B6F40 eax(s0)
String_t* ReturnArgument_005B6F40(String_t* argument);

// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B4C0 eax(ecx,s0,s1)
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);
// @abi 0x0053B490 eax(ecx,s0,s1,s2)
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);

// @abi 0x004B8630 void(s0,s1)
void SetAllSpeechContextSettings_004B8630(int32_t volume, float radius);
// @abi 0x004B8670 void(s0,s1,s2)
void SetSpeechContextSettings_004B8670(uint32_t index, int32_t volume, float radius);
// @abi 0x004B86E0 void(s0)
void SetSpeechDistanceFilter_004B86E0(float value);
// @abi 0x004BE640 void(ecx,s0)
void cAudioManager_SetOcclusionFadeTime_004BE640(cAudioManager* self, float seconds);
// @abi 0x004BE650 void(ecx,s0)
void cAudioManager_SetMinDoorVolume_004BE650(cAudioManager* self, float volume);
// @abi 0x004C6B90 void(ecx,s0)
void cMusicManager_SetExecutionVolume_004C6B90(cMusicManager* self, word_t volume);
// @abi 0x004BE250 void(ecx,s0,s1,s2)
void cAudioManager_SetListenerOffset_004BE250(cAudioManager* self, float x, float y, float z);
// @abi 0x004B86F0 void(ecx,s0,s1,s2)
void cAudioManager_SetFootstepMultiplier_004B86F0(cAudioManager* self, String_t* name, float first, float second);
// @abi 0x004BE7B0 void(ecx,s0,s1)
void cAudioManager_SetHeartbeatSetting_004BE7B0(cAudioManager* self, String_t* name, float value);
// @abi 0x00537990 void(s0,s1,s2)
void SetHeliSoundDistance_00537990(String_t* distanceName, float volume, float radius);

extern String_t g_AudioFolder_006EE900;
extern cAudioManager g_AudioManager_006EE908;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern cDMAudio g_DMAudio_00696ED8;
extern cMusicManager g_MusicManager_006FC1B8;
extern CPed* g_Player_00758854;
extern int32_t g_DefaultSpeechVolume_00695B74;
extern float g_DefaultSpeechRadius_00695BF4;
// pc_NORMAL1.WAV, pc_NORMAL2.WAV, pc_NORMAL3.WAV, pc_JUMP.WAV
extern const char* g_ExecutionFiles_00696EF8[kNumExecutionFiles];
extern const char* g_BankNames_00696F14[kNumBanks];
extern bool g_BankSkippedAtStart_00696F38[kNumBanks];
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

static inline void CopyPosition(float* to, const float* from)
{
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
    to[3] = from[3];
}

// What the ped is to say, as an event number.
static inline uint16_t& SpeechEvent(CPed* ped)
{
    return AT(uint16_t, ped, 0x244);
}

// Goes with the speech event (?); -1 when there is none.
static inline int32_t& SpeechParameter(CPed* ped)
{
    return AT(int32_t, ped, 0x258);
}

static inline void ClearSpeechEvent(CPed* ped)
{
    SpeechEvent(ped) = kSpeechEventNone;
    SpeechParameter(ped) = -1;
}

// ---- Speech of peds ----

static void SignalSpeechFinished(CPed* ped)
{
    HandleSignal_004BE4A0(&ped->speechHandles[kHandleReady], 0);
    HandleSignal_004BE4A0(&ped->speechHandles[kHandlePlay], 0);
    HandleSignal_004BE4A0(&ped->speechHandles[kHandleFinished], 1);
}

static void SignalSpeechStopped(CPed* ped)
{
    HandleSignal_004BE4A0(&ped->speechHandles[kHandleStop], 0);
    SignalSpeechFinished(ped);
}

static void ReleaseSpeechChannel(cSpeechManager* speech, CPed* ped)
{
    cSpeechManager_ReleaseChannel_004CB3A0(speech, CPed_GetSpeechChannel_004F9360(ped));
    CPed_SetSpeechChannel_004F9370(ped, kNoChannel);
}

static void StopSpeech(cSpeechManager* speech, CPed* ped)
{
    int32_t channel = (int32_t)CPed_GetSpeechChannel_004F9360(ped);
    void* stream = cSpeechManager_GetStream_004B68D0(speech, channel);
    if (stream != nullptr) {
        CallThis<void>(VFUNC(stream, kStreamStop), stream);
        cSpeechManager_ReleaseChannel_004CB3A0(speech, channel);
        CPed_SetSpeechChannel_004F9370(ped, kNoChannel);
    }
    SignalSpeechStopped(ped);
}

// How much of the ped's voice gets through to the listener.
static float GetSpeechOcclusion(cAudioManager* self, CPed* ped, float angle)
{
    float occlusion = GetListenerOcclusion_004D5470(SampleQueue(self)->position);
    if (angle < kFacingAwayAngle) {
        occlusion *= AT(float, self, 0xA704);  // SPEECH_OCCLUDE_WHEN_FACING_AWAY
    }
    float faded = Sub_004F9380(ped);
    cAudioManager_FadeOcclusionTo_004BE5A0(&g_AudioManager_006EE908, occlusion, &faded);
    Sub_004F9390(ped, faded);
    return faded;
}

// Degrees between where the ped faces and the way from the listener to it, seen from above.
static float GetFacingAwayAngle(cAudioManager* self, CPed* ped)
{
    const float* row = CEntity_GetWorldMatrix_00434B3C(ped)->m[2];
    Vec4 forward = {row[0], row[1], row[2], row[3]};
    forward.y = 0.0f;
    Vec3Normalise_0041A840(&forward);

    Vec4 fromListener;
    Vec3Sub_00415CA0(&fromListener, PositionOf(ped), &self->listenerMatrix[12]);
    fromListener.y = 0.0f;
    if (Vec3IsZero_0041A300(&fromListener) != 0) {
        Vec4 backward;
        fromListener = *Vec3Negate_0043E9D0(&backward, &forward);
    } else {
        Vec3Normalise_0041A840(&fromListener);
    }
    float cosine = Vec3_Dot_0060D8E0(&fromListener, &forward);
    return (float)((double)ACos_004226E0(cosine) * 180.0 / 3.1415927410125732);
}

static void UpdateSpeechStream(neo_CriAdxStream* stream, CPed* ped, int32_t volume, int32_t pan, float radius)
{
    CriAdxStream_SetVolume_004C3F30(stream, volume);
    CriAdxStream_SetPan2D_007D53B0(stream, pan);
    const float* position = PositionOf(ped);
    CriAdxStream_SetPosition_004C40C0(stream, position[0], position[1], position[2], true);
    CriAdxStream_SetMinMaxDistance_004C4050(stream, 1.0f, radius);
}

// Finds which speech character the ped is; name gets its name. A ped type can have several
// voices, called NAME_1, NAME_2 and so on; the ped's texture decides which one it has.
static int32_t FindPedCharacter(cSpeechManager* speech, CPed* ped, String_t* name)
{
    const char* typeName = GetSpeechCharacterName_004B7CB0(ped);
    CStrId_t_SetString_005FDD60(name, typeName);
    int32_t numVoices = cSpeechManager_CountCharactersWithPrefix_00459690(speech, typeName);
    if (numVoices <= 0) {
        return kNoCharacter;
    }
    char voiceName[64];
    _snprintf(voiceName, sizeof(voiceName), "%s_%d", typeName,
              (uint32_t)ped->textureVariant % (uint32_t)numVoices + 1);
    CStrId_t_SetString_005FDD60(name, voiceName);
    return cSpeechManager_FindCharacter_007D6FE0(speech, voiceName);
}

// Starts the sound of a context. False when there is nothing to say.
static bool StartSpeech(cSpeechManager* speech, CPed* ped, neo_CriAdxStream* stream, String_t* name, int32_t context,
                        bool isGeneric, bool isPooled)
{
    if (isPooled) {
        int32_t unused;
        neo_BufferedSoundWii* effect = cSpeechManager_GetRandomPooledEffect_007D6F70(speech, context, &unused, false);
        CallThis<void>(VFUNC(stream, kStreamResume), stream);
        CriAdxStream_PlayEffectStream_004C3C20(stream, effect, unused);
        return true;
    }

    int32_t character;
    if (isGeneric) {
        character = cSpeechManager_FindCharacter_007D6FE0(speech, "GENERIC");
        CStrId_t_SetString_005FDD60(name, "GENERIC");
        if (character == kNoCharacter) {
            // Unlike the failures below, this one keeps the channel.
            SignalSpeechFinished(ped);
            return false;
        }
    } else {
        character = FindPedCharacter(speech, ped, name);
        if (character == kNoCharacter) {
            SignalSpeechFinished(ped);
            ReleaseSpeechChannel(speech, ped);
            return false;
        }
    }

    int32_t line = cSpeechManager_PickRandomLine_007D7750(speech, character, context);
    if (line == kNoLine) {
        SignalSpeechFinished(ped);
        ReleaseSpeechChannel(speech, ped);
        return false;
    }
    CallThis<void>(VFUNC(stream, kStreamResume), stream);
    int32_t start = (int32_t)cSpeechManager_GetCharacterBaseIndex_004CB530(speech, character);
    if (speech->isLoaded) {
        CriAdxStream_OpenSpeech_0041DCC6(stream, start, line, 0);
    }
    return true;
}

// Starts, updates or ends what a ped says, as its speech event and handles ask. The position of
// the queued sample must be the ped's; isDone tells whether its distance is known already.
// @fn 0x0042B0D6 void(ecx,s0,s1,s2)
extern "C" void cAudioManager_ProcessPedSpeech_0042B0D6(cAudioManager* self, CPed* ped, int32_t* isDone,
                                                        float* distanceSquared)
{
    cSpeechManager* speech = cSpeechManager_GetInstance_004CB2A0();
    if (ped == nullptr) {
        return;
    }
    bool isSilenced = cDMAudio_IsDirectorSpeechActive_004C5930(&g_DMAudio_00696ED8) != 0 ||
                      (!cMusicManager_CanPedSpeak_007D5A00(&g_MusicManager_006FC1B8, ped) &&
                       SpeechEvent(ped) != kSpeechEventStop);

    if (HandleIsFinished_004BE4D0(ped->speechHandles[kHandleStop]) != 0 && SpeechEvent(ped) != kSpeechEventNone) {
        if (isSilenced) {
            ClearSpeechEvent(ped);
            SignalSpeechStopped(ped);
        } else {
            HandleSignal_004BE4A0(&ped->speechHandles[kHandleStop], 0);
            HandleSignal_004BE4A0(&ped->speechHandles[kHandleReady], 1);
        }
        return;
    }

    int32_t channel = (int32_t)CPed_GetSpeechChannel_004F9360(ped);
    if (channel != kNoChannel) {
        void* playing = speech->streams[channel];
        if (playing != nullptr && CallThis<bool>(VFUNC(playing, kStreamIsFinished), playing)) {
            CallThis<void>(VFUNC(playing, kStreamStop), playing);
            ReleaseSpeechChannel(speech, ped);
            SignalSpeechFinished(ped);
            return;
        }
    }

    if (HandleIsFinished_004BE4D0(ped->speechHandles[kHandleReady]) == 0 ||
        HandleIsFinished_004BE4D0(ped->speechHandles[kHandlePlay]) == 0) {
        return;
    }
    if (isSilenced) {
        ClearSpeechEvent(ped);
        SignalSpeechStopped(ped);
        void* playing = cSpeechManager_GetStream_004B68D0(speech, (int32_t)CPed_GetSpeechChannel_004F9360(ped));
        if (playing != nullptr) {
            CallThis<void>(VFUNC(playing, kStreamStop), playing);
            ReleaseSpeechChannel(speech, ped);
        }
        return;
    }
    if (SpeechEvent(ped) == kSpeechEventStop) {
        StopSpeech(speech, ped);
        return;
    }

    // Too far away to be heard?
    tSound* sound = SampleQueue(self);
    float radius = GetSpeechContextRadius_004B86A0(SpeechEvent(ped));
    if (*isDone == 0) {
        float distance = cAudioManager_GetDistanceSquared_004B89D0(self, sound->position);
        *distanceSquared = distance;
        float radiusSquared = radius * radius;
        if (!(radiusSquared > distance)) {
            ClearSpeechEvent(ped);
            SignalSpeechFinished(ped);
            return;
        }
        cAudioManager_CalculateDistance_004B6F80(self, isDone, distance);
    } else if (radius <= sound->distance) {
        ClearSpeechEvent(ped);
        SignalSpeechFinished(ped);
        return;
    }

    float angle = GetFacingAwayAngle(self, ped);
    uint8_t contextVolume = (uint8_t)GetSpeechContextVolume_004B86C0(SpeechEvent(ped));
    int32_t volume = cAudioManager_ComputeVolume_004BDE50(contextVolume, radius, sound->distance);
    volume = (int32_t)((double)volume * GetSpeechOcclusion(self, ped, angle));

    int32_t context = SpeechEvent(ped) - kFirstSpeechEvent;
    if (context == kSpeechContext22) {
        context = kSpeechContext21;
    }
    bool isGeneric = speech->contextFlagA[context];
    bool isPooled = speech->contextIsPooled[context];
    // Script command 0x376 sets this switch: the ped may then only use the GENERIC voice.
    if (!isGeneric && AT(uint8_t, ped, 0xEF5) != 0) {
        StopSpeech(speech, ped);
        return;
    }

    int32_t pan = (int32_t)ReturnZero_004BDE80(sound->position);
    AudioOutput_t_GetInstance_004C5140();
    pan = ApplySpeakerAngle_004C5180(pan);
    int32_t speechVolume = (int32_t)cMusicManager_GetSpeechVolume_004C6B40(&g_MusicManager_006FC1B8);
    float scaled = (float)((double)speechVolume * volume);
    scaled = (float)(scaled / 127.0);
    int32_t streamVolume = FloorToInt_0041A2E0(scaled);
    AudioOutput_t_GetInstance_004C5140();
    AudioOutput_t_AdjustVolume_004C5170(streamVolume);  // the original drops the adjusted volume

    bool isFinished = HandleIsFinished_004BE4D0(ped->speechHandles[kHandleFinished]) != 0;
    neo_CriAdxStream* stream = (neo_CriAdxStream*)cAudioManager_GetPedSpeechStream_004B7D70(self, ped);
    String_t characterName;
    String_t_String_t_005FDA60(&characterName);
    if (stream != nullptr) {
        bool isStarted = true;
        if (!CallThis<bool>(VFUNC(stream, kStreamHasSound), stream) && !isFinished) {
            UpdateSpeechStream(stream, ped, streamVolume, pan, radius);
            isStarted = StartSpeech(speech, ped, stream, &characterName, context, isGeneric, isPooled);
            if (isStarted) {
                HandleSignal_004BE4A0(&ped->speechHandles[kHandleFinished], 0);
                word_t zero = cSampleManager_ReturnZero_004C95E0(AT(uint8_t, ped, 0x26C), SpeechParameter(ped));
                HandleSignal_004BE4A0(&AT(uint32_t, ped, 0x268), (uint32_t)zero);
            }
        }
        if (isStarted) {
            if (volume > kMinAudibleVolume) {
                HandleSignal_004BE4A0(&AT(uint32_t, ped, 0x264), 1);
            }
            UpdateSpeechStream(stream, ped, streamVolume, pan, radius);
        }
    }
    String_t_Dtor_005FDB40(&characterName);
}

// ---- The player ----

static inline void RaisePosition(float* position, float height)
{
    position[1] = (float)((double)position[1] + height);
}

// Keeps the stream of the player's voice at the player, or lets go of it once it has ended.
static void UpdatePlayerSpeechStream(cAudioManager* self, CPed* player, int32_t channel, neo_CriAdxStream* stream,
                                     int32_t* isDone)
{
    if (CallThis<bool>(VFUNC(stream, kStreamIsFinished), stream)) {
        CallThis<void>(VFUNC(stream, kStreamStop), stream);
        cSpeechManager_ReleaseChannel_004CB3A0(cSpeechManager_GetInstance_004CB2A0(), channel);
        CPed_SetSpeechChannel_004F9370(player, kNoChannel);
        return;
    }

    tSound* sound = SampleQueue(self);
    float radius = g_DefaultSpeechRadius_00695BF4;
    uint8_t defaultVolume = (uint8_t)g_DefaultSpeechVolume_00695B74;
    if (*isDone == 0) {
        float distanceSquared = cAudioManager_GetDistanceSquared_004B89D0(self, sound->position);
        float radiusSquared = radius * radius;
        if (radiusSquared > distanceSquared) {
            cAudioManager_CalculateDistance_004B6F80(self, isDone, distanceSquared);
        }
    }
    int32_t volume = cAudioManager_ComputeVolume_004BDE50(defaultVolume, radius, sound->distance);
    int32_t pan = (int32_t)ReturnZero_004BDE80(sound->position);
    AudioOutput_t_GetInstance_004C5140();
    pan = ApplySpeakerAngle_004C5180(pan);

    int32_t speechVolume = (int32_t)cMusicManager_GetSpeechVolume_004C6B40(&g_MusicManager_006FC1B8);
    float scaled = (float)((double)speechVolume * volume);
    scaled = (float)(scaled / 127.0);
    scaled = (float)floor(scaled);
    int32_t streamVolume = (int32_t)scaled;
    AudioOutput_t_GetInstance_004C5140();
    CriAdxStream_SetVolume_004C3F30(stream, (int32_t)AudioOutput_t_AdjustVolume_004C5170(streamVolume));
    CriAdxStream_SetPan2D_007D53B0(stream, pan);
    CriAdxStream_SetPosition_004C40C0(stream, sound->position[0], sound->position[1], sound->position[2], true);
    CriAdxStream_SetMinMaxDistance_004C4050(stream, 1.0f, radius);
}

// Plays the sounds in the player's event queue and looks after the player's speech.
// @fn 0x004BD010 void(ecx,s0)
extern "C" void cAudioManager_ProcessPlayer_004BD010(cAudioManager* self, int32_t index)
{
    tAudioEntity* audioEntity = &AudioEntities(self)[index];
    CPed* player = (CPed*)audioEntity->entity;
    int32_t isDone = 0;
    float distanceSquared;
    if (player == nullptr) {
        return;
    }

    int32_t cooldown = self->breathCooldown - 1;
    self->breathCooldown = cooldown > 0 ? cooldown : 0;
    cooldown = self->exertionSpeechCooldown - 1;
    self->exertionSpeechCooldown = cooldown > 0 ? cooldown : 0;

    float* position = SampleQueue(self)->position;
    for (uint8_t i = 0; i < audioEntity->numEvents; i++) {
        int32_t boneId;
        if (audioEntity->events[i] == 0x14) {
            boneId = kBoneEvent14;
        } else if (audioEntity->eventVolumes[i] < 0.5f) {
            boneId = kBoneQuietSound;
        } else {
            boneId = kBoneLoudSound;
        }
        Frame_t* bone = (Frame_t*)CPed_GetBoneNode_004F7E00(player, boneId);
        if (bone->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(bone);
        }
        CopyPosition(position, bone->world.m[3]);

        uint16_t event = audioEntity->events[i];
        switch (event) {
        case 0x0F:
        case 0x10:
        case 0x11:
        case 0x13:
        case 0x14:
            cAudioManager_PlayFootstep_004BBA40(self, event, audioEntity->eventVolumes[i], &isDone, &distanceSquared);
            break;
        case 0x15:
            RaisePosition(position, kMouthHeight);
            cAudioManager_PlayPlayerWalkBreath_007D3650(self, event, audioEntity->eventVolumes[i], &isDone,
                                                        &distanceSquared);
            break;
        case 0x19:
        case 0x1A:
            RaisePosition(position, 1.5f);
            cAudioManager_PlayHeartbeat_004BAAB0(self, event, audioEntity->eventVolumes[i], &isDone, &distanceSquared);
            break;
        case 0x1B:
            RaisePosition(position, kMouthHeight);
            cAudioManager_PlayPlayerBreath_004BA6B0(self, event, audioEntity->eventVolumes[i], &isDone,
                                                    &distanceSquared, 0);
            break;
        case 0x1C:
            RaisePosition(position, kMouthHeight);
            cAudioManager_PlayPlayerBreath_004BA6B0(self, event, audioEntity->eventVolumes[i], &isDone,
                                                    &distanceSquared, 1);
            break;
        case 0x25:
            RaisePosition(position, 0.9f);
            cAudioManager_PlayGasCanSlosh_004BA8E0(self, event, audioEntity->eventVolumes[i], &isDone,
                                                   &distanceSquared);
            break;
        case 0x3D:
        case 0x3E:
        case 0x51:
            if (g_Player_00758854 != nullptr) {
                const Vec4* head = CPed_GetHeadBonePosition_004F9A80(g_Player_00758854);
                CopyPosition(position, &head->x);
                cAudioManager_PlayPlayerSpeech_004BAEC0(self, event);
            }
            break;
        case 0x46:
            RaisePosition(position, kMouthHeight);
            cAudioManager_PlayPlayerSpeechContext1F_004BB010(self);
            break;
        case 0x47:
            RaisePosition(position, kMouthHeight);
            cAudioManager_PlayPlayerSpeechContext20_004BB160(self);
            break;
        case 0x4B:
            cAudioManager_PlayPlayerExertionSpeech_004BAD60(self, event, audioEntity->eventVolumes[i], &isDone,
                                                            &distanceSquared);
            break;
        case 0x4D:
            RaisePosition(position, kMouthHeight);
            cAudioManager_PlayPlayerSpeechContext26_004BB2B0(self, event, audioEntity->eventVolumes[i], &isDone,
                                                             &distanceSquared);
            break;
        default:
            break;
        }
    }

    CopyPosition(position, PositionOf(player));
    RaisePosition(position, kMouthHeight);
    cAudioManager_ProcessPedSpeech_0042B0D6(self, player, &isDone, &distanceSquared);

    int32_t channel = (int32_t)CPed_GetSpeechChannel_004F9360(player);
    cSpeechManager* speech = cSpeechManager_GetInstance_004CB2A0();
    if (channel != kNoChannel) {
        neo_CriAdxStream* stream = (neo_CriAdxStream*)speech->streams[channel];
        if (stream != nullptr) {
            UpdatePlayerSpeechStream(self, player, channel, stream, &isDone);
        }
    }
    CopyPosition(position, PositionOf(player));
}

// ---- Executions ----

// path = folder + name + "\" + file
static void MakeExecutionPath(String_t* path, const char* folder, const String_t* name, const char* file)
{
    String_t withName;
    String_t withSlash;
    const String_t* left = ConcatCStringString_005FDF00(&withName, folder, name);
    left = ConcatStringCString_005FDEC0(&withSlash, left, "\\");
    ConcatStringCString_005FDEC0(path, left, file);
    String_t_Dtor_005FDB40(&withSlash);
    String_t_Dtor_005FDB40(&withName);
}

// Stops the stream in the slot and gives it another file, from the level's stream file when there
// is one. path is where the file is in there. False when it is not.
static bool OpenExecutionStream(cMusicManager* self, void** slot, const String_t* path, const String_t* name,
                                const char* const* file, bool* isOpened)
{
    *isOpened = false;
    CallThis<void>(VFUNC(*slot, kStreamStop), *slot);
    if (self->hasLevelStreamFile) {
        int32_t index = cMusicManager_FindStreamFile_007D5A80(self, path->text);
        if (index == -1) {
            return false;
        }
        cSampleManager_SetChannelLoopPoints_004C8D70(AT(word_t, self->levelStreamFile, 4), index, 0);
        return true;
    }
    CriAdxStream_SetPosition_004C40C0((neo_CriAdxStream*)*slot, 0.0f, 0.0f, 0.0f, false);
    String_t filePath;
    MakeExecutionPath(&filePath, "Executions\\", name, *file);
    *isOpened = CriAdxStream_OpenSubStream_004C45F0((neo_CriAdxStream*)*slot, filePath.text, 0);
    String_t_Dtor_005FDB40(&filePath);
    return true;
}

// Prepares the only sound of an environment or jump execution, unless that has been done.
static void PrepareSingleExecution(cMusicManager* self, const String_t* name, int32_t file, bool* isPending)
{
    String_t path;
    MakeExecutionPath(&path, "EXECUTE\\", name, g_ExecutionFiles_00696EF8[file]);
    void** slot = &self->executionStreams[1];
    if (*slot != nullptr && !*isPending) {
        bool isOpened;
        if (OpenExecutionStream(self, slot, &path, name, &g_ExecutionFiles_00696EF8[file], &isOpened)) {
            *isPending = isOpened;
        }
    }
    String_t_Dtor_005FDB40(&path);
}

// Prepares the first two sounds of a normal execution in the streams that are free.
static void PrepareNormalExecution(cMusicManager* self, const String_t* name)
{
    for (int32_t i = 0; i < kNumExecutionStreams; i++) {
        if (self->executionSlotBusy[i] != 0) {
            continue;
        }
        String_t path;
        MakeExecutionPath(&path, "EXECUTE\\", name, g_ExecutionFiles_00696EF8[i]);
        void** slot = &self->executionStreams[i];
        bool isFound = true;
        if (*slot != nullptr) {
            bool isOpened;
            isFound = OpenExecutionStream(self, slot, &path, name, &g_ExecutionFiles_00696EF8[i], &isOpened);
            if (isFound) {
                self->executionSlotBusy[i] = isOpened;
            }
        }
        String_t_Dtor_005FDB40(&path);
        if (!isFound) {
            return;
        }
    }
}

// Prepares the third sound, for when the player holds the button long enough.
static void PrepareLongExecution(cMusicManager* self, const String_t* name)
{
    String_t path;
    MakeExecutionPath(&path, "EXECUTE\\", name, g_ExecutionFiles_00696EF8[kFileNormal3]);
    void** slot = &self->executionStreams[0];
    if (*slot != nullptr) {
        bool isOpened;
        if (OpenExecutionStream(self, slot, &path, name, &g_ExecutionFiles_00696EF8[kFileNormal3], &isOpened)) {
            self->executionSlotBusy[0] = isOpened;
            self->executionStarted = isOpened;
        }
    }
    String_t_Dtor_005FDB40(&path);
}

// Opens the sound streams of the execution the player is about to do with a weapon, or with the
// object of an environment execution. Does nothing while an execution is still heard.
// @fn 0x004C7850 void(ecx,s0,s1,s2)
extern "C" void cMusicManager_PrepareExecutionAudio_004C7850(cMusicManager* self, const char* weapon, int32_t level,
                                                             int32_t kind)
{
    for (int32_t i = 0; i < kNumExecutionStreams; i++) {
        if (CriAdxStream_IsPlaying_004C3E50((neo_CriAdxStream*)self->executionStreams[i]) &&
            !CallThis<bool>(VFUNC(self->executionStreams[i], kStreamIsPaused), self->executionStreams[i])) {
            return;
        }
    }

    String_t name;
    String_t_String_t_005FDA60(&name);
    if (kind == kExecutionEnvironment) {
        CStrId_t_SetString_005FDD60(&name, weapon);
        self->executionSlotBusy[0] = 0;
        self->executionSlotBusy[1] = 0;
    } else {
        if (!String_t_Equals_005FDA80(&self->executionName, weapon)) {
            CStrId_t_SetString_005FDD60(&self->executionName, weapon);
            self->executionSlotBusy[0] = 0;
            self->executionSlotBusy[1] = 0;
            self->executionStarted = false;
        } else if (self->executionStarted && level == 0) {
            self->executionSlotBusy[0] = 0;
            self->executionStarted = false;
        }

        // Drop the end of names like "BAT_(CT)" (?).
        CStrId_t_SetString_005FDD60(&name, weapon);
        int32_t length = String_t_IndexOf_005FDB80(&name, '(');
        if (length > 0 && name.text[length - 1] == '_') {
            length -= 1;
        }
        if (length >= 0) {
            String_t_Truncate_005FDC70(&name, length);
        }
        self->executionPending = false;
    }

    String_t_Truncate_005FDC70(&name, kMaxExecutionNameLength);
    String_t_ToUpper_005FDBD0(&name);
    if (String_t_Equals_005FDA80(&name, "SYRINGEI")) {
        CStrId_t_SetString_005FDD60(&name, "SYRINGE");
    }

    if (kind == kExecutionEnvironment) {
        PrepareSingleExecution(self, &name, kFileNormal1, &self->executionPending);
    } else if (kind == kExecutionJump) {
        PrepareSingleExecution(self, &name, kFileJump, &self->executionPending2);
    } else if (level == 0) {
        PrepareNormalExecution(self, &name);
    } else if (!self->executionStarted) {
        PrepareLongExecution(self, &name);
    }
    String_t_Dtor_005FDB40(&name);
}

// ---- AUDIOCNF.INI ----

static inline void LimitVolume(float& volume)
{
    if (volume > kMaxVolume) {
        volume = kMaxVolume;
    }
}

// Reads the value of one key of the GLOBAL section.
static void ReadGlobalSetting(CIniFileHandler* ini, String_t* key)
{
    cAudioManager* audio = &g_AudioManager_006EE908;
    if (String_t_Equals_005FDA80(key, "SPEECH")) {
        float volume;
        float radius;
        CIniFileHandler_ReadFloat2_0053B4C0(ini, &volume, &radius);
        LimitVolume(volume);
        LimitVolume(radius);
        SetAllSpeechContextSettings_004B8630((int32_t)volume, radius);
    } else if (String_t_Equals_005FDA80(key, "SPEECH_CONTEXT_OVERRIDE")) {
        float context;
        float volume;
        float radius;
        CIniFileHandler_ReadVec3_0053B490(ini, &context, &volume, &radius);
        LimitVolume(volume);
        LimitVolume(radius);
        if (context >= 0.0f && context < kSpeechEventEnd) {
            SetSpeechContextSettings_004B8670((uint32_t)(int32_t)context, (int32_t)volume, radius);
        }
    } else if (String_t_Equals_005FDA80(key, "SPEECH_OCCLUDE_WHEN_FACING_AWAY")) {
        float factor = 1.0f;
        CIniFileHandler_ReadFloat_0053B260(ini, &factor);
        AT(float, audio, 0xA704) = factor;
    } else if (String_t_Equals_005FDA80(key, "OCCLUSION_FADETIME")) {
        float seconds = 1.0f;
        CIniFileHandler_ReadFloat_0053B260(ini, &seconds);
        cAudioManager_SetOcclusionFadeTime_004BE640(audio, seconds);
    } else if (String_t_Equals_005FDA80(key, "MIN_DOOR_VOLUME")) {
        int32_t volume = 20;
        CIniFileHandler_ReadInt_0053B6D0(ini, &volume);
        cAudioManager_SetMinDoorVolume_004BE650(audio, (float)(volume / 127.0));
    } else if (String_t_Equals_005FDA80(key, "EXECUTION_VOLUME")) {
        int32_t volume = 100;
        CIniFileHandler_ReadInt_0053B6D0(ini, &volume);
        cMusicManager_SetExecutionVolume_004C6B90(&g_MusicManager_006FC1B8, volume);
    } else if (String_t_Equals_005FDA80(key, "SPEECH_FILTER_LINEARITY")) {
        float linearity = 0.5f;  // read but not used
        CIniFileHandler_ReadFloat_0053B260(ini, &linearity);
    } else if (String_t_Equals_005FDA80(key, "SPEECH_DISTANCE_FILTER")) {
        float filter = 0.2f;
        CIniFileHandler_ReadFloat_0053B260(ini, &filter);
        SetSpeechDistanceFilter_004B86E0(filter);
    } else if (String_t_Equals_005FDA80(key, "LISTENER_OFFSET")) {
        float x;
        float y;
        float z;
        CIniFileHandler_ReadVec3_0053B490(ini, &x, &y, &z);
        cAudioManager_SetListenerOffset_004BE250(audio, x, y, z);
    }
}

// Reads the volume and radius of each sample of a bank.
static void ReadBankSamples(cSampleManager* self, CIniFileHandler* ini, int32_t bank, const String_t* section,
                            String_t* key, bool levelBanks)
{
    tSampleInfo* samples = (tSampleInfo*)self->bankInfo[bank];
    int32_t numSamples = self->bankInfoCount[bank];
    while (CIniFileHandler_ReadKey_0053B190(ini, key)) {
        int32_t i = 0;
        while (i < numSamples && _stricmp(samples[i].name, key->text) != 0) {
            i++;
        }
        if (i < numSamples) {
            float volume;
            float radius;
            CIniFileHandler_ReadFloat2_0053B4C0(ini, &volume, &radius);
            LimitVolume(volume);
            LimitVolume(radius);
            samples[i].volume = (uint8_t)(int32_t)volume;
            samples[i].radius = (uint8_t)(int32_t)radius;
        } else if (!levelBanks) {
            char message[256];  // was shown in development versions
            _snprintf(message, sizeof(message), "audiocnf.ini contains unknown sample %s in bank %s", key->text,
                      section->text);
        }
    }
}

// Reads the general sound settings and the settings of the samples: those of the banks loaded at
// the start, of the banks loaded with a level, or of all when both or neither are asked for (?).
// @fn 0x004C96C0 void(ecx,s0:b,s1:b)
extern "C" void cSampleManager_LoadAudioConfig_004C96C0(cSampleManager* self, bool startBanks, bool levelBanks)
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;
    String_t path;
    String_t_String_t_005FDA60(&path);
    String_t* folder = &g_AudioFolder_006EE900;
    if (levelBanks) {
        folder = ReturnArgument_005B6F40(folder);
    }
    String_t_AssignString_005FDD40(&path, folder);
    String_t_AppendCString_005FE000(&path, "AUDIOCNF.INI");
    CIniFileHandler_Open_0053BDE0(ini, &path, 0);

    String_t section;
    String_t key;
    String_t_String_t_005FDDF0(&section, 0x100);
    String_t_String_t_005FDDF0(&key, 0x100);
    while (CIniFileHandler_ReadSectionHeader_0053B0A0(ini, &section)) {
        if (String_t_Equals_005FDA80(&section, "GLOBAL")) {
            while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
                ReadGlobalSetting(ini, &key);
            }
        } else if (String_t_Equals_005FDA80(&section, "FOOTSTEP_MULTIPLIERS")) {
            while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
                float first;
                float second;
                CIniFileHandler_ReadFloat2_0053B4C0(ini, &first, &second);
                cAudioManager_SetFootstepMultiplier_004B86F0(&g_AudioManager_006EE908, &key, first, second);
            }
        } else if (String_t_Equals_005FDA80(&section, "HEARTBEAT_SETTINGS")) {
            while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
                float value;
                CIniFileHandler_ReadFloat_0053B260(ini, &value);
                cAudioManager_SetHeartbeatSetting_004BE7B0(&g_AudioManager_006EE908, &key, value);
            }
        } else if (String_t_Equals_005FDA80(&section, "HELICOPTER")) {
            while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
                float volume;
                float radius;
                CIniFileHandler_ReadFloat2_0053B4C0(ini, &volume, &radius);
                SetHeliSoundDistance_00537990(&key, volume, radius);
            }
        } else {
            int32_t bank = 0;
            while (bank < kNumBanks && _stricmp(section.text, g_BankNames_00696F14[bank]) != 0) {
                bank++;
            }
            if (bank == kNumBanks) {
                continue;
            }
            bool isLevelBank = g_BankSkippedAtStart_00696F38[bank];
            if ((startBanks && !levelBanks && isLevelBank) || (!startBanks && levelBanks && !isLevelBank)) {
                continue;
            }
            ReadBankSamples(self, ini, bank, &section, &key, levelBanks);
        }
    }

    CIniFileHandler_Close_0053AFA0(ini);
    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
    String_t_Dtor_005FDB40(&path);
}
