// Camera data and movement: loading the follow camera presets, and the per-frame update of a cutscene.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AnimNameFilter_t.h"
#include "mh2/classes/CEScriptManager.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/CScriptVM.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CameraPreset_t.h"
#include "mh2/classes/CameraVecPair_t.h"
#include "mh2/classes/FollowCamera_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/QuatSlerpState.h"
#include "mh2/classes/ScriptVM_t.h"
#include "mh2/classes/String_t.h"

enum : int32_t { GAMESTATE_PLAYING = 1 };  // (?)

// Room in the temporary load buffers; the original does not check either limit.
static const int32_t MAX_LOADED_PAIRS = 1100;
static const int32_t MAX_LOADED_PRESETS = 1000;

static const float MIN_FRAME_TIME = 0.0001f;
static const float MIN_VIEW_SCALE = 0.4f;
static const float ZERO_LENGTH = 1e-5f;

extern "C" {
// @abi 0x005B6F40 eax(s0)
String_t* ReturnArgument_005B6F40(String_t* value);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FE050 eax(ecx,s0)
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, int32_t capacity);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B920 void(ecx,s0)
void CIniFileHandler_ReadSplineKey_0053B920(CIniFileHandler* self, float* key);
// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x00580E30 eax()
Heap_t* GetHeap_00580E30();
// @abi 0x00580C30 eax(ecx,s0)
void* Heap_t_Alloc_00580C30(Heap_t* self, int32_t size);
// @abi 0x00580D80 void(ecx,s0)
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
// @abi 0x005CA980 eax(ecx)
void* CameraVecPair_t_Construct_005CA980(CameraVecPair_t* self);
// @abi 0x00588CA0 eax(ecx,s0)
void* CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(CInstanceDataWriter_t* self, String_t* name);
// @abi 0x00589060 eax(ecx)
int32_t AnimNameFilter_t_IsNeeded_00589060(AnimNameFilter_t* self);

// @abi 0x005D0450 eax()
int32_t IsCutsceneSkippable_005D0450();
// @abi 0x0056F2E0 eax()
int32_t IsSkipPressed_0056F2E0();
// @abi 0x005DEE00 eax(s0,s1)
int32_t StartScript_005DEE00(const char* scriptName, CEntity* entity);
// @abi 0x005DF910 eax(s0)
CEScriptManager* FindManager_005DF910(CEntity* entity);
// @abi 0x005DF1B0 eax(ecx,s0)
CScriptVM* CEScriptManager_FindVM_005DF1B0(CEScriptManager* self, const char* scriptName);
// @abi 0x005E1500 eax(ecx)
word_t ScriptVM_t_Resume_005E1500(ScriptVM_t* self);
// @abi 0x005DF5C0 eax(ecx,s0)
int32_t CEScriptManager_StopScript_005DF5C0(CEScriptManager* self, const char* scriptName);
// @abi 0x005AF720 void(s0)
void Sub_005AF720(int32_t time);
// @abi 0x00402580 void(ecx)
void CTextOverlay_Deactivate_00402580(CTextOverlay* self);
// @abi 0x005E0E50 eax(ecx,s0,s1,s2)
int32_t ScriptVM_t_JumpToHandlerEnd_005E0E50(CScriptVM* self, int32_t programCounter, int32_t stackOffset, int32_t frameOffset);
// @abi 0x005C9F30 void()
void CameraPath_t_StopAll_005C9F30();
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x0057FD10 void(ecx,s0,s1,s2,s3)
void Quat_SlerpFromSetup_0057FD10(Quat* self, const Quat* from, const Quat* to, const QuatSlerpState* state, float t);
// @abi 0x0057E250 void(ecx,s0)
void Matrix_SetFromQuat_0057E250(Matrix* self, const Quat* rotation);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const Vec4* v);

extern CIniFileHandler g_IniFileHandler_006ECD10;
extern String_t g_PathGlobalIni_007596F4;
extern String_t g_PathTimedVectorPairsIni_0075966C;
extern FollowCamera_t g_FollowCamera_00789808;

extern CTextOverlay g_TextOverlayA_006B3FB8;
extern int32_t g_GameState_006D3834;
extern float g_FrameTime_006ECE68;  // seconds
extern int32_t g_Unknown_0075B0F4;  // blocks menu input while set
extern float g_ViewScale_00788C4C;  // one over the zoom

// Where the cutscene's script stood when the skip was registered
extern CScriptVM* g_CutsceneScript_0078D5E4;
extern int32_t g_CutsceneScriptPc_0078D564;
extern int32_t g_CutsceneScriptStackOffset_0078D568;
extern int32_t g_CutsceneScriptFrameOffset_0078D540;
extern char g_SkipScriptName_0078D544[32];
extern CEntity* g_SkipEntity_0078D5E0;
extern int32_t g_0078D5E8;
extern int32_t g_CutsceneSkipped_0078D5EC;

// Cutscene camera: turn, move and zoom, each with its own time left
extern Camera_t* g_CutsceneCamera_0078D57C;
extern int32_t g_IsCameraTurning_0078D598;
extern float g_TurnDuration_0078D59C;
extern float g_TurnTimeLeft_0078D5AC;
extern float g_TurnFraction_0078D574;
extern QuatSlerpState g_TurnSlerp_0078D614;
extern Quat g_TurnFrom_0078D640;
extern Quat g_TurnTo_0078D650;
extern int32_t g_IsCameraMoving_0078D58C;
extern float g_MoveTimeLeft_0078D594;
extern Vec4 g_MoveTarget_0078D5F4;
extern int32_t g_IsCameraZooming_0078D5B0;
extern float g_ZoomTarget_0078D5B4;
extern float g_ZoomCurrent_0078D5B8;
extern float g_ZoomTimeLeft_0078D5C0;
}

static inline Frame_t* CameraFrame(Camera_t* camera)
{
    return (Frame_t*)camera->frame;
}

static inline void UpdateFrame(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
}

static inline void CopyText(char* out, const char* text)
{
    do {
        *out++ = *text;
    } while (*text++ != '\0');
}

// Size of a new[] block, all ones when it does not fit in 32 bits.
static inline uint32_t ArrayBytes(uint32_t count, uint32_t stride)
{
    uint64_t size = (uint64_t)count * stride;
    return size > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)size;
}

// new CameraVecPair_t[count], with the element count in front of the first element.
static inline CameraVecPair_t* NewVecPairs(uint32_t count)
{
    uint32_t size = ArrayBytes(count, sizeof(CameraVecPair_t));
    size = size > 0xFFFFFFFFu - 4 ? 0xFFFFFFFFu : size + 4;
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(size);
    if (block == nullptr) {
        return nullptr;
    }
    CameraVecPair_t* pairs = (CameraVecPair_t*)(block + 1);
    *block = count;
    VectorConstructorIterator_004149D0(pairs, sizeof(CameraVecPair_t), (int32_t)count,
        (void*)&CameraVecPair_t_Construct_005CA980);
    return pairs;
}

// Reads the camera presets (one ini section each, a list of timed vector pairs) and keeps those whose
// animation this level needs. Returns 0 if the file could not be opened.
// @fn 0x005CB270 eax()
extern "C" int32_t FollowCamera_t_LoadPresets_005CB270()
{
    String_t path;
    String_t sectionName;
    String_t_String_t_005FDE20(&path, ReturnArgument_005B6F40(&g_PathGlobalIni_007596F4));
    String_t_AppendString_005FE050(&path, &g_PathTimedVectorPairsIni_0075966C);
    String_t_String_t_005FDDF0(&sectionName, 32);

    uint32_t pairCount = 0;
    if (!CIniFileHandler_Open_0053BDE0(&g_IniFileHandler_006ECD10, &path, 0)) {
        String_t_Dtor_005FDB40(&sectionName);
        String_t_Dtor_005FDB40(&path);
        return 0;
    }

    uint32_t presetCount = 0;
    CameraVecPair_t* loadedPairs = (CameraVecPair_t*)Heap_t_Alloc_00580C30(
        GetHeap_00580E30(), (int32_t)sizeof(CameraVecPair_t) * MAX_LOADED_PAIRS);
    CameraPreset_t* loadedPresets = (CameraPreset_t*)Heap_t_Alloc_00580C30(
        GetHeap_00580E30(), (int32_t)sizeof(CameraPreset_t) * MAX_LOADED_PRESETS);

    // Presets that are not needed are parsed into these two and forgotten.
    CameraPreset_t unusedPreset;
    CameraVecPair_t unusedPair;
    for (int i = 0; i < 4; i++) {
        unusedPair.offset[i] = 0.0f;
        unusedPair.lookAt[i] = 0.0f;
    }

    while (CIniFileHandler_ReadSectionHeader_0053B0A0(&g_IniFileHandler_006ECD10, &sectionName)) {
        AnimNameFilter_t filter;
        CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0((CInstanceDataWriter_t*)&filter, &sectionName);
        bool isNeeded = (uint8_t)AnimNameFilter_t_IsNeeded_00589060(&filter) != 0;
        CameraPreset_t* preset = isNeeded ? &loadedPresets[presetCount] : &unusedPreset;
        CameraVecPair_t* pair = isNeeded ? &loadedPairs[pairCount] : &unusedPair;

        String_t key;
        String_t_String_t_005FDDF0(&key, 32);
        CopyText(preset->name, sectionName.text);
        preset->pairs = pair;
        int32_t numPairs = 0;
        bool shortenPair = true;

        while (CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, &key)) {
            if (String_t_Equals_005FDA80(&key, "VECPAIR")) {
                AT(bool, pair, 0x28) = false;
                CIniFileHandler_ReadSplineKey_0053B920(&g_IniFileHandler_006ECD10, &pair->duration);
                if (shortenPair) {
                    pair->duration = (float)((double)pair->duration - 1.0f / 60.0f);
                }
                shortenPair = false;
                pair = isNeeded ? &loadedPairs[++pairCount] : &unusedPair;
            } else if (String_t_Equals_005FDA80(&key, "VECPAIR@")) {
                AT(bool, pair, 0x28) = true;  // last pair of its slot, see 005CAE70
                shortenPair = true;  // the next slot's first plain pair is one frame shorter again
                CIniFileHandler_ReadSplineKey_0053B920(&g_IniFileHandler_006ECD10, &pair->duration);
                pair = isNeeded ? &loadedPairs[++pairCount] : &unusedPair;
            }
            // Original bug (?): keys with any other name are counted too.
            if (isNeeded) {
                numPairs++;
            }
        }
        preset->numPairs = numPairs;
        if (isNeeded) {
            presetCount++;
        }
        String_t_Dtor_005FDB40(&key);
    }

    // Copy what was kept into arrays of the right size.
    CameraVecPair_t* pairs = NewVecPairs(pairCount);
    AT(CameraVecPair_t*, &g_FollowCamera_00789808, 0x4) = pairs;
    AT(uint32_t, &g_FollowCamera_00789808, 0x8) = pairCount;
    memcpy(pairs, loadedPairs, pairCount * sizeof(CameraVecPair_t));

    CameraPreset_t* presets = (CameraPreset_t*)Mem_Alloc_00580ED0(ArrayBytes(presetCount, sizeof(CameraPreset_t)));
    g_FollowCamera_00789808.presets = presets;
    g_FollowCamera_00789808.numPresets = (int32_t)presetCount;
    memcpy(presets, loadedPresets, presetCount * sizeof(CameraPreset_t));

    // The presets still point into the load buffer.
    int32_t firstPair = 0;
    for (int32_t i = 0; i < (int32_t)presetCount; i++) {
        CameraPreset_t* preset = &g_FollowCamera_00789808.presets[i];
        preset->pairs = AT(CameraVecPair_t*, &g_FollowCamera_00789808, 0x4) + firstPair;
        firstPair += preset->numPairs;
    }

    CIniFileHandler_Close_0053AFA0(&g_IniFileHandler_006ECD10);
    Heap_t_Free_00580D80(GetHeap_00580E30(), loadedPairs);
    Heap_t_Free_00580D80(GetHeap_00580E30(), loadedPresets);
    String_t_Dtor_005FDB40(&sectionName);
    String_t_Dtor_005FDB40(&path);
    return 1;
}

// Runs the skip script if there is one, and moves the cutscene's own script to its end.
static inline void SkipCutscene()
{
    if (g_GameState_006D3834 == GAMESTATE_PLAYING) {
        StartScript_005DEE00(g_SkipScriptName_0078D544, g_SkipEntity_0078D5E0);
        CEScriptManager* manager = FindManager_005DF910(g_SkipEntity_0078D5E0);
        if (manager != nullptr) {
            CScriptVM* script = CEScriptManager_FindVM_005DF1B0(manager, g_SkipScriptName_0078D544);
            if (script != nullptr) {
                ScriptVM_t_Resume_005E1500((ScriptVM_t*)script);
                CEScriptManager_StopScript_005DF5C0(manager, g_SkipScriptName_0078D544);
                Sub_005AF720(1);
            }
        }
    }
    if (g_TextOverlayA_006B3FB8.isActive != 0) {
        CTextOverlay_Deactivate_00402580(&g_TextOverlayA_006B3FB8);
    }
    ScriptVM_t_JumpToHandlerEnd_005E0E50(g_CutsceneScript_0078D5E4, g_CutsceneScriptPc_0078D564,
        g_CutsceneScriptStackOffset_0078D568, g_CutsceneScriptFrameOffset_0078D540);
    CameraPath_t_StopAll_005C9F30();
    g_CutsceneSkipped_0078D5EC = 1;
    g_0078D5E8 = 0;
}

static inline void UpdateTurn(Camera_t* camera, Matrix* matrix, float frameTime)
{
    g_TurnTimeLeft_0078D5AC = (float)((double)g_TurnTimeLeft_0078D5AC - frameTime);
    g_TurnFraction_0078D574 = (float)(1.0 - (double)g_TurnTimeLeft_0078D5AC / g_TurnDuration_0078D59C);
    UpdateFrame(CameraFrame(camera));
    if (g_TurnFraction_0078D574 > 1.0f || g_TurnTimeLeft_0078D5AC < 0.0f) {
        g_TurnFraction_0078D574 = 1.0f;
        g_IsCameraTurning_0078D598 = 0;
    }
    Quat rotation;
    Quat_SlerpFromSetup_0057FD10(&rotation, &g_TurnFrom_0078D640, &g_TurnTo_0078D650, &g_TurnSlerp_0078D614,
        g_TurnFraction_0078D574);
    Matrix_SetFromQuat_0057E250(matrix, &rotation);
}

// Moves `position` towards the target so that it arrives when the time is up.
static inline void UpdateMove(Camera_t* camera, Vec4* position, float frameTime)
{
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &g_MoveTarget_0078D5F4, position);
    float distance = Vec3_Length_0060DA40(&direction);
    if (distance == 0.0f) {
        g_IsCameraMoving_0078D58C = 0;
        return;
    }
    float step = (float)((double)distance / g_MoveTimeLeft_0078D594 * frameTime);

    bool isZero = fabs(direction.x) <= ZERO_LENGTH && fabs(direction.y) <= ZERO_LENGTH
        && fabs(direction.z) <= ZERO_LENGTH;
    if (!isZero) {
        Vec3_Scale_0060D860(&direction, &direction, (float)(1.0 / Vec3_Length_0060DA40(&direction)));
    }
    Vec4 movement = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&movement, &direction, step);
    Vec3_Add_0060D800(position, position, &movement);
    UpdateFrame(CameraFrame(camera));

    g_MoveTimeLeft_0078D594 = (float)((double)g_MoveTimeLeft_0078D594 - frameTime);
    Vec4 remaining = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&remaining, &g_MoveTarget_0078D5F4, position);
    if (Vec3_LengthSquared_0060DA30(&remaining) < 0.03f) {
        g_IsCameraMoving_0078D58C = 0;
    } else if (g_MoveTimeLeft_0078D594 < 0.0f) {
        *position = g_MoveTarget_0078D5F4;
        g_IsCameraMoving_0078D58C = 0;
    }
}

static inline void UpdateZoom(float frameTime)
{
    float target = g_ZoomTarget_0078D5B4;
    float timeLeft = g_ZoomTimeLeft_0078D5C0;
    float change = (float)(((double)target - g_ZoomCurrent_0078D5B8) / timeLeft * frameTime);
    float current = (float)((double)g_ZoomCurrent_0078D5B8 + change);
    g_ZoomCurrent_0078D5B8 = current;
    g_ViewScale_00788C4C = current < MIN_VIEW_SCALE ? MIN_VIEW_SCALE : current;
    g_ZoomTimeLeft_0078D5C0 = (float)((double)timeLeft - frameTime);

    // Close enough: stop on the target.
    if (current <= target + 0.1 && current >= target - 0.1) {
        g_IsCameraZooming_0078D5B0 = 0;
        g_ViewScale_00788C4C = target < MIN_VIEW_SCALE ? MIN_VIEW_SCALE : target;
    }
}

// Runs once per frame during a cutscene: handles the skip button, then the scripted turn, move and zoom
// of the cutscene camera.
// @fn 0x005D0A00 void()
extern "C" void UpdateCutscene_005D0A00()
{
    if (IsCutsceneSkippable_005D0450() != 0 && g_Unknown_0075B0F4 == 0 && IsSkipPressed_0056F2E0() != 0) {
        SkipCutscene();
    }

    Camera_t* camera = g_CutsceneCamera_0078D57C;
    float frameTime = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : MIN_FRAME_TIME;
    Matrix* matrix = &CameraFrame(camera)->local;
    if (g_IsCameraTurning_0078D598 != 0) {
        UpdateTurn(camera, matrix, frameTime);
    }

    Frame_t* frame = CameraFrame(g_CutsceneCamera_0078D57C);
    UpdateFrame(frame);
    Vec4* position = (Vec4*)matrix->m[3];
    *position = *(const Vec4*)frame->world.m[3];

    if (g_IsCameraMoving_0078D58C != 0) {
        UpdateMove(camera, position, frameTime);
    }
    if (g_IsCameraZooming_0078D5B0 != 0) {
        UpdateZoom(frameTime);
    }
    Frame_t_MarkDirty_005C0820(CameraFrame(camera));
}
