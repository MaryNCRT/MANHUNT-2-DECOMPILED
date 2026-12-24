// Camera helpers: the player camera's look-at and smoothing, camera paths, follow camera presets,
// and the scripted moves of the cutscene camera.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CCameraData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CScriptVM.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CameraPath_t.h"
#include "mh2/classes/CameraPreset_t.h"
#include "mh2/classes/ColMesh_t.h"
#include "mh2/classes/CutsceneCamera_t.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/FollowCamera_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Noise_t.h"
#include "mh2/classes/SearchSphere_t.h"

// Angle data QuatSlerpSetup works out once for a whole turn.
struct SlerpSetup {
    float angle;
    float inverseSine;
    bool negate;  // the quaternions point away from each other
};

// MSVC 2005 std::vector
struct RawVector {
    void* proxy;
    void* begin;
    void* end;
    void* capacityEnd;
};

enum : int32_t { GAMESTATE_PLAYING = 1 };  // (?)

static const float HIDE_OBJECTS_RADIUS = 10.0f;
static const int NUM_FOLLOW_CAMERA_SLOTS = 39;

extern "C" {
// @abi 0x005AF720 void(s0)
void Sub_005AF720(int32_t time);
// @abi 0x004F9A80 eax(ecx)
Vec4* CPed_GetHeadBonePosition_004F9A80(void* ped);
// @abi 0x0053E4C0 void(s0)
void SetDrugFilter_0053E4C0(int32_t enable);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec3* self);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0057EF20 void(ecx,s0)
void Matrix_Orthonormalise_0057EF20(Matrix* self, const Matrix* source);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* source);
// @abi 0x0057E250 void(ecx,s0)
void Matrix_SetFromQuat_0057E250(Matrix* self, const Quat* rotation);
// @abi 0x0057F770 void(ecx,s0)
void Quat_SetFromMatrix_0057F770(Quat* self, const Matrix* matrix);
// @abi 0x0057FEC0 void(ecx,s0,s1,s2)
void Quat_Slerp_0057FEC0(Quat* self, const Quat* from, const Quat* to, float t);
// @abi 0x0057FAB0 void(ecx,s0)
void Quat_ToMatrix_0057FAB0(const Quat* self, Matrix* out);
// @abi 0x0057FC50 void(s0,s1,s2)
void QuatSlerpSetup_0057FC50(const Quat* from, const Quat* to, SlerpSetup* setup);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004E7E50 void(ecx,s0,s1)
void EntityList_t_CollectInSphereFiltered_004E7E50(EntityList_t* self, const SearchSphere_t* sphere, void* filter);
// @abi 0x007D8970 eax(ecx)
CEntity* EntityList_t_First_007D8970(EntityList_t* self);
// @abi 0x007D8A30 eax(ecx)
CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);
// @abi 0x00524760 void(ecx,s0,s1)
void CCameraZone_t_Evaluate_00524760(CCameraZone_t* self, Camera_t* camera, const Vec4* position);
// @abi 0x005C9F30 void()
void CameraPath_t_StopAll_005C9F30();
// @abi 0x005CA8B0 void(ecx)
void FollowCamera_t_Reset_005CA8B0(FollowCamera_t* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x005D06B0 void(s0)
void SetCutsceneScript_005D06B0(CScriptVM* script);
word_t Sub_005AEBE0(void* self);  // entity filter: cameras

extern Camera_t* g_Camera_00789488;
extern int32_t g_GameState_006D3834;
extern Vec3 g_WorldUp_006D4E9C;

// Player camera (parts of the object at 0076F240)
extern uint8_t g_0076F674;
extern float g_CameraFrameCount_0076F2B8;  // Process adds 1 per call and compares it with the limit below
extern float g_CameraFrameLimit_0076F650;
extern int32_t g_CollisionMeshCount_0076F328;
extern ColMesh_t* g_CollisionMeshes_0076F32C[];
extern Quat g_SmoothFrom_0076F53C;
extern Quat g_SmoothTo_0076F54C;
extern float g_SmoothBlend_0076F604;
extern CEntity* g_LookAtEntity_0076F55C;
extern bool g_LookAtUsesOffset_0076F560;
extern Vec4 g_LookAtOffset_0076F564;

extern CameraPath_t* g_CameraPaths_00789600[];
extern int32_t g_CameraPathCount_00789790;
extern FollowCamera_t g_FollowCamera_00789808;

// Cutscene state
extern CutsceneCamera_t g_CutsceneCamera_0077E640;
extern Camera_t* g_CutsceneCamera_0078D57C;
extern char g_SkipScriptName_0078D544[32];
extern Matrix* g_TurnTarget_0078D56C;
extern float g_TurnFraction_0078D574;
extern Matrix* g_TurnMatrix_0078D588;
extern int32_t g_IsCameraTurning_0078D598;
extern float g_TurnDuration_0078D59C;
extern void* g_0078D5A0;
extern Matrix* g_0078D5A4;
extern Matrix* g_0078D5A8;
extern float g_TurnTimeLeft_0078D5AC;
extern int32_t g_0078D5D0;
extern CEntity* g_SkipEntity_0078D5E0;
extern int32_t g_0078D5E8;
extern int32_t g_CutsceneSkipped_0078D5EC;
extern Vec4 g_LookAtTarget_0078D604;
extern SlerpSetup g_TurnSlerp_0078D614;
extern Quat g_TurnFrom_0078D640;
extern Quat g_TurnTo_0078D650;

extern Noise_t g_ShakeNoiseA_0076DF98;
extern Noise_t g_ShakeNoiseB_0076DFA4;
extern Noise_t g_ShakeNoiseC_0076DFB0;
}

static inline Vec3* Row(Matrix* matrix, int row)
{
    return (Vec3*)matrix->m[row];
}

static inline Frame_t* CameraFrame(Camera_t* camera)
{
    return (Frame_t*)camera->frame;
}

// The clump's first word is its root frame.
static inline Frame_t* EntityFrame(CEntity* entity)
{
    return *(Frame_t**)entity->clump;
}

// Arrays made with new[] have their element count in front of the first element.
static inline void FreeCountedArray(void* elements)
{
    if (elements != nullptr) {
        Mem_Free_00580EF0((uint8_t*)elements - 4);
    }
}

static inline void DestroyVector(RawVector* vector)
{
    if (vector->begin != nullptr) {
        Mem_Free_00580EF0(vector->begin);
    }
    vector->begin = nullptr;
    vector->end = nullptr;
    vector->capacityEnd = nullptr;
}

template <class T> static inline void FreeAndClear(T*& memory)
{
    if (memory != nullptr) {
        Mem_Free_00580EF0(memory);
        memory = nullptr;
    }
}

// Script command: sets the flag at 0076F674 and turns the player camera's colour ramp on for
// `time` frames (?), without limit if negative, or off if 0.
// @fn 0x005AF780 void(s0)
extern "C" void Sub_005AF780(int32_t time)
{
    g_0076F674 = 1;
    Sub_005AF720(time);
}

// Makes the player look at a ped's head, unless a look-at is already running.
// @fn 0x005AF8D0 void(ecx,s0)
extern "C" void StartLookAtEntity_005AF8D0(CPlayer* self, void* entity)
{
    if (self->lookAtEntityActive == 1) {
        return;
    }
    const Vec4* head = CPed_GetHeadBonePosition_004F9A80(entity);
    AT(Vec4, &self->lookAtPosition, 0) = *head;
    self->lookAtEntity = entity;
    self->lookAtEntityActive = true;
    self->lookAtDistance = 1.0f;
    SetDrugFilter_0053E4C0(1);
}

// Position of the entity the player camera looks at, plus an offset in the entity's space
// or, without the flag, in world space.
// @fn 0x0042197D void(s0)
extern "C" void GetLookAtEntityPosition_0042197D(Vec4* out)
{
    *out = *(const Vec4*)EntityFrame(g_LookAtEntity_0076F55C)->local.m[3];
    if (g_LookAtUsesOffset_0076F560) {
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_RotateBy_00580390(&offset, &g_LookAtOffset_0076F564, &EntityFrame(g_LookAtEntity_0076F55C)->local);
        Vec3_Add_0060D800(out, out, &offset);
    } else {
        Vec3_Add_0060D800(out, out, &g_LookAtOffset_0076F564);
    }
}

// Turns `matrix` (the wanted view) into a rotation part of the way there from the current camera matrix.
// Both matrices are orthonormalised in place first.
// @fn 0x005B10A0 void(ecx,s0)
extern "C" void SmoothMatrix_005B10A0(CPlayer* self, Matrix* matrix)
{
    Matrix clean = {{{0.0f, 0.0f, 0.0f, 0.0f},
                     {0.0f, 0.0f, 0.0f, 0.0f},
                     {0.0f, 0.0f, 0.0f, 0.0f},
                     {0.0f, 0.0f, 0.0f, 1.0f}}};
    Matrix_Orthonormalise_0057EF20(&clean, self->cameraMatrix);
    Matrix_t_operatorAssign_004ADEE0(self->cameraMatrix, &clean);
    Matrix_Orthonormalise_0057EF20(&clean, matrix);
    Matrix_t_operatorAssign_004ADEE0(matrix, &clean);

    Quat_SetFromMatrix_0057F770(&g_SmoothFrom_0076F53C, self->cameraMatrix);
    Quat_SetFromMatrix_0057F770(&g_SmoothTo_0076F54C, matrix);
    Quat rotation;
    Quat_Slerp_0057FEC0(&rotation, &g_SmoothFrom_0076F53C, &g_SmoothTo_0076F54C, g_SmoothBlend_0076F604);
    Quat_ToMatrix_0057FAB0(&rotation, matrix);
}

// Frees the meshes collected for a camera collision test. The count and the list are left as they are.
// Returns nothing: the one caller that seems to read eax (005CAE4D) does `xor al, al`.
// @fn 0x005B15B0 void()
extern "C" void FreeCollisionMeshes_005B15B0()
{
    for (int32_t i = 0; i < g_CollisionMeshCount_0076F328; i++) {
        ColMesh_t* mesh = g_CollisionMeshes_0076F32C[i];
        if (mesh != nullptr) {
            FreeCountedArray(mesh->triangles);
            FreeCountedArray(mesh->vertices);
            Mem_Free_00580EF0(mesh->indices);
            Mem_Free_00580EF0(mesh);
        }
    }
}

// Lets every enabled camera zone within 10 m of `centre` react to the camera (fade its object, pull the view).
// @fn 0x005B1F00 void(s0,s1,s2,s3)
extern "C" void HideNearbyObjects_005B1F00(const Vec4* cameraPosition, word_t /*unused*/, const Vec4* centre,
                                           word_t /*unused*/)
{
    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, centre, HIDE_OBJECTS_RADIUS);

    EntityList_t nearby;
    nearby.begin = nullptr;
    nearby.end = nullptr;
    nearby.capacityEnd = nullptr;
    nearby.iterOwner = nullptr;
    nearby.iterPos = nullptr;
    EntityList_t_CollectInSphereFiltered_004E7E50(&nearby, &sphere, (void*)Sub_005AEBE0);

    for (CEntity* entity = EntityList_t_First_007D8970(&nearby); entity != nullptr;
         entity = EntityList_t_Next_007D8A30(&nearby)) {
        CCameraData* zoneEntity = (CCameraData*)entity;
        if (zoneEntity->enabled != 0 && zoneEntity->zone != nullptr) {
            CCameraZone_t_Evaluate_00524760(zoneEntity->zone, g_Camera_00789488, cameraPosition);
        }
    }
    if (nearby.begin != nullptr) {
        Mem_Free_00580EF0(nearby.begin);
    }
}

// @fn 0x005C9F10 void(ecx)
extern "C" void CameraPath_t_FreeKeys_005C9F10(CameraPath_t* self)
{
    FreeCountedArray(self->keys);
}

// Newest path with this name, or null.
// @fn 0x005C9F50 eax(s0)
extern "C" CameraPath_t* CameraPath_t_FindByName_005C9F50(const char* name)
{
    for (int32_t i = g_CameraPathCount_00789790; i != 0;) {
        i--;
        if (strcmp(g_CameraPaths_00789600[i]->name, name) == 0) {
            return g_CameraPaths_00789600[i];
        }
    }
    return nullptr;
}

// Frees all camera paths, last one first, and stops the one that plays.
// @fn 0x005CA180 void()
extern "C" void CameraPath_t_DestroyAll_005CA180()
{
    for (int32_t i = g_CameraPathCount_00789790; i != 0;) {
        i--;
        CameraPath_t* path = g_CameraPaths_00789600[i];
        if (path != nullptr) {
            CameraPath_t_FreeKeys_005C9F10(path);
            Mem_Free_00580EF0(path);
        }
    }
    CameraPath_t_StopAll_005C9F30();
    g_CameraPathCount_00789790 = 0;
}

// Last preset with this name, or null.
// @fn 0x005CA910 eax(s0)
extern "C" CameraPreset_t* FollowCamera_t_FindPreset_005CA910(const char* name)
{
    CameraPreset_t* presets = g_FollowCamera_00789808.presets;
    for (int32_t i = g_FollowCamera_00789808.numPresets; i != 0;) {
        i--;
        if (strcmp(presets[i].name, name) == 0) {
            return &presets[i];
        }
    }
    return nullptr;
}

// @fn 0x005CA9A0 eax(ecx)
extern "C" FollowCamera_t* FollowCamera_t_Construct_005CA9A0(FollowCamera_t* self)
{
    // 39 records of 0xA4 bytes; only two words of each are cleared
    for (int i = 0; i < NUM_FOLLOW_CAMERA_SLOTS; i++) {
        AT(int32_t, self, 0x1C + i * 0xA4) = 0;
        AT(int32_t, self, 0x20 + i * 0xA4) = 0;
    }
    AT(Matrix, self, 0x19C8) = {{{0.0f, 0.0f, 0.0f, 0.0f},
                                 {0.0f, 0.0f, 0.0f, 0.0f},
                                 {0.0f, 0.0f, 0.0f, 0.0f},
                                 {0.0f, 0.0f, 0.0f, 1.0f}}};
    FollowCamera_t_Reset_005CA8B0(self);
    return self;
}

// In the game a cutscene can be skipped once a skip script is registered; otherwise (?) while the main camera plays.
// @fn 0x005D0450 eax()
extern "C" int32_t IsCutsceneSkippable_005D0450()
{
    if (g_GameState_006D3834 == GAMESTATE_PLAYING) {
        return g_SkipEntity_0078D5E0 != nullptr;
    }
    return g_CutsceneCamera_0077E640.isPlaying;
}

// Starts turning the cutscene camera towards a direction, over `duration` seconds.
// @fn 0x005D05A0 void(s0,s1)
extern "C" void StartCameraTurn_005D05A0(const Vec3* direction, float duration)
{
    g_TurnDuration_0078D59C = duration;
    g_TurnTimeLeft_0078D5AC = duration;
    Quat_SetFromMatrix_0057F770(&g_TurnFrom_0078D640, &CameraFrame(g_CutsceneCamera_0078D57C)->local);
    Matrix_SetFromQuat_0057E250(g_TurnMatrix_0078D588, &g_TurnFrom_0078D640);

    // Original bug (?): the third row, the direction itself, is not written; StartCameraLookAt does write it.
    Vec3* right = Row(g_TurnTarget_0078D56C, 0);
    Vec3_Cross_0060D910(right, &g_WorldUp_006D4E9C, direction);
    Vec3_Cross_0060D910(Row(g_TurnTarget_0078D56C, 1), direction, right);
    Quat_SetFromMatrix_0057F770(&g_TurnTo_0078D650, g_TurnTarget_0078D56C);
    Matrix_SetFromQuat_0057E250(g_TurnMatrix_0078D588, &g_TurnTo_0078D650);

    g_IsCameraTurning_0078D598 = 1;
    g_0078D5D0 = 1;
    QuatSlerpSetup_0057FC50(&g_TurnFrom_0078D640, &g_TurnTo_0078D650, &g_TurnSlerp_0078D614);
    g_TurnFraction_0078D574 = 0.0f;
}

// Moves the cutscene camera at once. Returns 0 when there is no cutscene camera.
// @fn 0x005D0660 eax(s0)
extern "C" int32_t SetCameraPosition_005D0660(const Vec4* position)
{
    g_CameraFrameCount_0076F2B8 = g_CameraFrameLimit_0076F650;
    if (g_CutsceneCamera_0078D57C == nullptr) {
        return 0;
    }
    Frame_t* frame = CameraFrame(g_CutsceneCamera_0078D57C);
    *(Vec4*)frame->local.m[3] = *position;
    Frame_t_MarkDirty_005C0820(frame);
    return 1;
}

// Frees the matrices and the helper object made by InitCutscenes.
// @fn 0x005D08C0 void()
extern "C" void ShutdownCutscenes_005D08C0()
{
    FreeAndClear(g_0078D5A0);
    FreeAndClear(g_0078D5A4);
    FreeAndClear(g_0078D5A8);
    FreeAndClear(g_TurnMatrix_0078D588);
    FreeAndClear(g_TurnTarget_0078D56C);
}

// Remembers which entity's script to run when the player skips the cutscene, and where `script` stands now.
// @fn 0x005D0940 void(s0,s1,s2)
extern "C" void RegisterSkipScript_005D0940(CEntity* entity, const char* scriptName, CScriptVM* script)
{
    g_SkipEntity_0078D5E0 = entity;
    char* out = g_SkipScriptName_0078D544;
    do {
        *out++ = *scriptName;
    } while (*scriptName++ != '\0');
    SetCutsceneScript_005D06B0(script);
    g_CutsceneSkipped_0078D5EC = 0;
    g_0078D5E8 = 0;
}

// Fills the three axes of `out` for a view from `eye` to `target`; the position row is not touched.
// @fn 0x005D0990 void(s0,s1,s2)
extern "C" void BuildLookAtMatrix_005D0990(const Vec4* eye, const Vec4* target, Matrix* out)
{
    Vec3* right = Row(out, 0);
    Vec3* forward = Row(out, 2);
    Vec3_Sub_0060D830(forward, target, eye);
    if (Vec3IsZero_0041A300(forward) == 0) {
        Vec3_Scale_0060D860(forward, forward, (float)(1.0 / Vec3_Length_0060DA40(forward)));
    }
    Vec3_Cross_0060D910(right, &g_WorldUp_006D4E9C, forward);
    Vec3_Cross_0060D910(Row(out, 1), forward, right);
}

// Starts turning the cutscene camera towards a point, over `duration` seconds.
// @fn 0x005D0FB0 void(s0,s1)
extern "C" void StartCameraLookAt_005D0FB0(const Vec4* target, float duration)
{
    g_IsCameraTurning_0078D598 = 1;
    g_0078D5D0 = 1;
    g_LookAtTarget_0078D604 = *target;
    g_TurnDuration_0078D59C = duration;
    g_TurnTimeLeft_0078D5AC = duration;

    Matrix* camera = &CameraFrame(g_CutsceneCamera_0078D57C)->local;
    Quat_SetFromMatrix_0057F770(&g_TurnFrom_0078D640, camera);
    BuildLookAtMatrix_005D0990((const Vec4*)camera->m[3], target, g_TurnTarget_0078D56C);
    Quat_SetFromMatrix_0057F770(&g_TurnTo_0078D650, g_TurnTarget_0078D56C);
    QuatSlerpSetup_0057FC50(&g_TurnFrom_0078D640, &g_TurnTo_0078D650, &g_TurnSlerp_0078D614);
    g_TurnFraction_0078D574 = 0.0f;
}

// Static destructors of the three camera shake noise tables.
// @fn 0x00636BD0 void()
extern "C" void StaticDtorShakeNoiseC_00636BD0()
{
    Mem_Free_00580EF0(g_ShakeNoiseC_0076DFB0.octaves);
}

// @fn 0x00636BE0 void()
extern "C" void StaticDtorShakeNoiseB_00636BE0()
{
    Mem_Free_00580EF0(g_ShakeNoiseB_0076DFA4.octaves);
}

// @fn 0x00636BF0 void()
extern "C" void StaticDtorShakeNoiseA_00636BF0()
{
    Mem_Free_00580EF0(g_ShakeNoiseA_0076DF98.octaves);
}

// Static destructor of the main cutscene camera: its key and entity vectors, last one first.
// @fn 0x00636D80 void()
extern "C" void StaticDtorMainCamera_00636D80()
{
    CutsceneCamera_t* camera = &g_CutsceneCamera_0077E640;
    DestroyVector(&AT(RawVector, camera, 0xC0));  // animated entities
    DestroyVector(&AT(RawVector, camera, 0xAC));  // field of view keys
    DestroyVector(&AT(RawVector, camera, 0x98));  // roll keys
    DestroyVector(&AT(RawVector, camera, 0x84));  // target keys
    DestroyVector(&AT(RawVector, camera, 0x70));  // position keys
}
