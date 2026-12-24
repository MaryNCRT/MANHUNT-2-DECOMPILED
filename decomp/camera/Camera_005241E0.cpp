// Camera work: the zones that fade objects and pull the view in, playing back cutscene.cam, the
// handheld shake, and the player camera's lean, free look, distance, collision and blending.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCameraData.h"
#include "mh2/classes/CCameraZone_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CameraShake_t.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/CutsceneCamera_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Noise_t.h"
#include "mh2/classes/PlayerCamera_t.h"
#include "mh2/classes/QuatSlerpState.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/StreamedLevelSectorManager.h"
#include "mh2/classes/String_t.h"

// One octave of the shake noise (NoiseOctave_t): glides from one random value to the next.
struct Octave {
    float period;  // seconds from one value to the next
    float from;
    float to;
    float timeLeft;
};
MH2_SIZE(Octave, 0x10);

enum : int32_t {
    GAMESTATE_PLAYING = 1,  // (?)
    SECTOR_READY = 4,       // StreamedLevelSector::state
};
enum : uint32_t {
    CLASS_HUNTER = 0x1F,             // CEntity::classFlags
    PED_AIMING = 0x200,              // CPed::pedFlags (?)
    PLAYERFLAG_LOCKED_ON = 0x1,         // CPlayer::playerFlags (?)
    PLAYERFLAG_LEAN_ENABLED = 0x800,    // (?)
    PLAYERFLAG_LEAN_BLOCKED = 0x8000,   // (?)
    PLAYERFLAG_LEAN_FROZEN = 0x40000,   // (?)
    CAMERA_IGNORED_CLASSES = 0xFBD0FFFE,  // entity types whose meshes the camera passes through
};

static const uint8_t ALPHA_OPAQUE = 0xFF;
static const double MS_PER_SECOND = 1000.0;
static const double MS_PER_FRAME = 33.33330154418945;  // the float value, kept as a double
static const float MIN_FRAME_TIME = 0.0001f;
static const int SHAKE_PARAMS_PER_SET = 7;

extern "C" {
// @abi 0x004670B0 void(s0:b)
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t a1);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec3* self);
// @abi 0x004DA250 void(s0,s1,s2,s3)
void Segment_ClosestPoint_004DA250(const Vec4* point, const Vec4* start, const Vec4* end, Vec4* closest);

// @abi 0x00588CA0 eax(ecx,s0)
void* CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(CInstanceDataWriter_t* self, void* cursor);
// @abi 0x00587820 eax(ecx,s0,s1:b)
int32_t CInstanceDataWriter_t_WriteBoolParam_00587820(CInstanceDataWriter_t* self, const char* name, uint8_t value);
// @abi 0x005877E0 eax(ecx,s0,s1)
int32_t CInstanceDataWriter_t_WriteFloatParam_005877E0(CInstanceDataWriter_t* self, const char* name, float value);
// @abi 0x005877A0 eax(ecx,s0,s1)
int32_t CInstanceDataWriter_t_WriteIntParam_005877A0(CInstanceDataWriter_t* self, const char* name, int32_t value);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x00524530 al(ecx,s0)
bool CCameraZone_t_HasLineOfSight_00524530(CCameraZone_t* self, Camera_t* camera);

// @abi 0x00581430 void(ecx,s0)
void CutsceneCamera_t_CalcTangents_00581430(CutsceneCamera_t* self, void* keys);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x004AAB80 void(ecx,s0)
void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float time);
// @abi 0x00583B10 void(ecx,s0:b)
void CutsceneCamera_t_Reset_00583B10(CutsceneCamera_t* self, bool force);
// @abi 0x005839C0 void(ecx,s0,s1)
void CutsceneCamera_t_AddPositionKey_005839C0(CutsceneCamera_t* self, float time, const Vec4* position);
// @abi 0x00583A20 void(ecx,s0,s1)
void CutsceneCamera_t_AddTargetKey_00583A20(CutsceneCamera_t* self, float time, const Vec4* target);
// @abi 0x00583AB0 void(ecx,s0,s1)
void CutsceneCamera_t_AddFovKey_00583AB0(CutsceneCamera_t* self, float time, float fov);
// @abi 0x00583A80 void(ecx,s0,s1)
void CutsceneCamera_t_AddRollKey_00583A80(CutsceneCamera_t* self, float time, float roll);
// @abi 0x0053CF10 eax()
String_t* Paths_GetLevelFolder_0053CF10();
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FE000 eax(ecx,s0)
String_t* String_t_AppendCString_005FE000(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0053BCC0 eax(s0,s1)
BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* source);
// @abi 0x0057EF20 void(ecx,s0)
void Matrix_Orthonormalise_0057EF20(Matrix* self, const Matrix* source);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float angle);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec4* axis, float degrees);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x0057F770 void(ecx,s0)
void Quat_SetFromMatrix_0057F770(Quat* self, const Matrix* matrix);
// @abi 0x0057FEC0 void(ecx,s0,s1,s2)
void Quat_Slerp_0057FEC0(Quat* self, const Quat* from, const Quat* to, float t);
// @abi 0x0057FAB0 void(ecx,s0)
void Quat_ToMatrix_0057FAB0(const Quat* self, Matrix* out);
// @abi 0x0057FC50 void(s0,s1,s2)
void QuatSlerpSetup_0057FC50(const Quat* from, const Quat* to, QuatSlerpState* setup);

// @abi 0x00595430 st0(s0)
float CameraShake_t_IntNoise_00595430(uint32_t table);
// @abi 0x005954B0 st0(s0,s1,s2)
float CameraShake_t_CosineInterpolate_005954B0(float from, float to, float t);
// @abi 0x00595640 void(ecx,s0,s1,s2,s3,s4,s5,s6)
void CameraShake_t_SetParams_00595640(CameraShake_t* self, float positionAmplitude, float positionFrequency, float positionRoughness,
                                      float rotationAmplitude, float rotationFrequency, float rotationRoughness, float overallScale);

// @abi 0x00402B00 eax(ecx)
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
// @abi 0x004F6300 eax(ecx)
word_t Sub_004F6300(CPlayer* self);
// @abi 0x005994F0 eax(ecx)
int32_t CPlayer_IsTargetInActState15Or16Ahead_005994F0(CPlayer* self);
// @abi 0x005A93B0 al(ecx,s0:b)
bool CPlayer_TryStartExecution_005A93B0(CPlayer* self, bool allowed);
// @abi 0x005910F0 void(ecx,s0:b)
void Sub_005910F0(PlayerCamera_t* self, uint8_t enable);  // the colour ramp
// @abi 0x005B80D0 eax(ecx,s0)
int32_t Camera_t_BeginScene_005B80D0(Camera_t* self, int32_t clear);
// @abi 0x0060B610 void(s0)
void Begin2D_0060B610(int32_t a1);
// @abi 0x0053E4B0 void()
void BookendModels_Render_0053E4B0();
// @abi 0x005B7720 void()
void ClearCurrentCamera_005B7720();

// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x00585060 eax(ecx,s0)
int32_t StreamedLevelSector_IntersectsSphere_00585060(StreamedLevelSector* self, const float* sphere);
// @abi 0x0060EBE0 al(s0,s1,s2,s3,s4)
bool Sphere_ForAllWorldTriangles_0060EBE0(World_t* world, StreamedLevelSector* levelSector, ColSphere_t* sphere, void* callback,
                                          void* userData);
bool CountCollisionTriangles_005AED90(void* shape, const void* hit);  // only its address is used here
// @abi 0x004DE170 eax(ecx,s0,s1)
int32_t ColSphere_t_CollectTriangles_004DE170(ColSphere_t* self, uint32_t skipClasses, int32_t unused);
// @abi 0x004DDCC0 eax(ecx,s0,s1,s2,s3,s4,s5)
int32_t ColSphere_t_SweepAndSlide_004DDCC0(ColSphere_t* self, const float* maxDistance, int32_t count, ColTriangle_t** triangles,
                                           const Vec4* sweep, ColTriangle_t** hits, int32_t* hitCount);

extern CPlayer* g_Player_00789490;
extern Camera_t* g_Camera_00789488;
extern Camera_t* g_FrontendCamera_0075B6F0;
extern int32_t g_GameState_006D3834;
extern uint32_t g_GameTimeMs_006ECE6C;
extern uint32_t g_FrameDeltaMs_006ECE5C;
extern float g_FrameTime_006ECE68;  // seconds
extern const Vec4 g_AxisX_006B3218;
extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_AxisZ_006B3238;

extern bool g_IsLevelStreamed_00789461;
extern StreamedLevelSectorManager* g_SectorManager_00789464;
extern StreamedLevelSector* g_LevelSector_00789468;  // the only sector when not streaming

extern Noise_t g_ShakeNoiseA_0076DF98;
extern Noise_t g_ShakeNoiseB_0076DFA4;
extern Noise_t g_ShakeNoiseC_0076DFB0;

// The player camera, and parts of it that the code reaches directly
extern PlayerCamera_t g_PlayerCamera_0076F240;
extern float g_SavedMaxDistance_0076F274;  // the zones' limit from when their object was last behind (?)
extern uint8_t g_0076F278;
extern float g_CollisionRadius_0076F2C0;  // of the camera at its full distance (?)
extern ColTriangle_t** g_SweepListA_0076F2C8;
extern ColTriangle_t** g_SweepListB_0076F2CC;
extern float g_Distance_0076F2D8;
extern float g_WantedDistance_0076F2DC;
extern float g_MaxDistance_0076F2E4;  // set by the camera zones
extern float g_SweepTolerance_0076F2E8;
extern float g_TargetDistanceLimit_0076F2EC;  // limit while locked on a close target
extern void* g_TriangleUserData_0076F4F4;
extern bool g_IsLimitShrinking_0076F4FF;
extern bool g_IsLimitGrowing_0076F500;
extern float g_LimitShrinkStep_0076F504;
extern float g_LimitGrowStep_0076F508;
extern float g_MinTargetLimit_0076F50C;
extern Quat g_SmoothFrom_0076F53C;
extern Quat g_SmoothTo_0076F54C;
extern float g_MinLookYaw_0076F66C;
extern float g_MaxLookYaw_0076F670;
extern uint8_t g_0076F674;  // the colour ramp was started with a time (?)
extern float g_ColourRampTime_0076F678;  // counted down here in 1/30 s; -1 = no limit
extern uint8_t g_0076F860;  // the colour ramp is on (PlayerCamera_t+620, stored by 005910F0)
extern float g_006D0230;  // value of CPlayer+11BC that means "no target" (?)
extern float g_CloseTargetDistance_006D0234;
}

static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

static inline Frame_t* CameraFrame(void* camera)
{
    return (Frame_t*)((Camera_t*)camera)->frame;
}

static inline Frame_t* EntityFrame(void* entity)
{
    return ((Clump_t*)((CEntity*)entity)->clump)->rootFrame;
}

// Seconds since the last frame, never zero.
static inline float FrameTime()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : MIN_FRAME_TIME;
}

static void NormaliseIfNotZero(Vec4* v)
{
    if (Vec3IsZero_0041A300((const Vec3*)v) == 0) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
        Vec3_Scale_0060D860(v, v, scale);
    }
}

// ---- Camera zones ----

// Fades the zone's object by the camera's distance and, with "Closest %" set, limits how far out the
// camera may be. A forced zone saves that limit while the point is behind its object's centre, and
// keeps to the saved one while the point is in front.
// @fn 0x005241E0 void(ecx,s0,s1,s2)
extern "C" void CCameraZone_t_ApplyBlend_005241E0(CCameraZone_t* self, Camera_t* /*camera*/, float distance, const Vec4* closest)
{
    float fade = 0.0f;
    if (!(self->minDistance >= distance)) {
        fade = (float)(((double)distance - self->minDistance) / ((double)self->maxDistance - self->minDistance));
    }

    if (!self->disabled) {
        uint8_t alpha = (uint8_t)self->alpha;
        if (alpha != ALPHA_OPAQUE) {
            CEntity* entity = (CEntity*)self->entity;
            entity->fadeAlpha = (uint8_t)(int32_t)((double)(uint8_t)(ALPHA_OPAQUE - alpha) * fade + alpha);
            aAI_EntityInterface_NullStub_ret4_004670B0((word_t)self->entity);
        }
        if (self->closestPercent >= 0.0f && (self->forceToZone || g_MaxDistance_0076F2E4 > fade)) {
            g_MaxDistance_0076F2E4 = fade;
            if (self->closestPercent > fade) {
                g_MaxDistance_0076F2E4 = self->closestPercent;
            }
        }
    }

    if (self->forceToZone) {
        Vec4 facing = *Row(&EntityFrame(self->entity)->local, 2);
        float centreDepth = Vec3_Dot_0060D8E0(self->centre, &facing);
        double depth = (double)Vec3_Dot_0060D8E0(closest, &facing) - centreDepth;
        if (depth > 0.0) {
            if (g_SavedMaxDistance_0076F274 < g_MaxDistance_0076F2E4) {
                g_MaxDistance_0076F2E4 = g_SavedMaxDistance_0076F274;
            }
        } else {
            g_SavedMaxDistance_0076F274 = g_MaxDistance_0076F2E4;
        }
        g_0076F278 = 0;
    }
}

// Writes the zone's settings as instance data; returns the number of bytes.
// @fn 0x00524420 eax(ecx,s0)
extern "C" int32_t CCameraData_SaveSettings_00524420(CCameraData* self, void* cursor)
{
    CInstanceDataWriter_t writer;
    CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(&writer, cursor);
    int32_t bytes = CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Line of sight", AT(uint8_t, self->zone, 0x1));
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Force to zone", AT(uint8_t, self->zone, 0x0));
    bytes += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "Max distance", self->zone->maxDistance);
    bytes += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "Min distance", self->zone->minDistance);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Closest %",
                                                         (int32_t)(int64_t)(self->zone->closestPercent * 100.0));
    NullStub_004E1150();  // the writer's empty destructor
    return bytes;
}

// Is the camera close enough for the zone to act? Gives the distance from the zone's centre to the line
// from the player to the camera, and the closest point on it. A zone on a hunter only looks at its
// distance to the camera and leaves `closest` alone.
// @fn 0x005245D0 al(ecx,s0,s1,s2,s3)
extern "C" bool CCameraZone_t_IsInRange_005245D0(CCameraZone_t* self, Camera_t* camera, const Vec4* position, float* distance,
                                                 Vec4* closest)
{
    if (self->disabled || g_Player_00789490 == nullptr) {
        return false;
    }

    Vec4 player = *Row(&EntityFrame(g_Player_00789490)->local, 3);
    player.y = (float)(player.y + 1.5);

    Vec4 toCentre = {0.0f, 0.0f, 0.0f, 0.0f};
    if (((CEntity*)self->entity)->classFlags == CLASS_HUNTER) {
        Vec3_Sub_0060D830(&toCentre, Row(&CameraFrame(camera)->local, 3), self->centre);
        *distance = Vec3_Length_0060DA40(&toCentre);
    } else {
        Vec3_Sub_0060D830(&toCentre, &player, self->centre);
        Vec4 cameraToCentre = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&cameraToCentre, position, self->centre);
        float playerDistance = Vec3_Length_0060DA40(&toCentre);
        Vec3_Length_0060DA40(&cameraToCentre);  // result not used

        Segment_ClosestPoint_004DA250((const Vec4*)self->centre, &player, position, closest);
        Vec4 closestToCentre = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&closestToCentre, closest, self->centre);
        *distance = Vec3_Length_0060DA40(&closestToCentre);
        if (self->maxDistance < playerDistance) {
            return false;
        }
    }

    if (self->maxDistance < *distance) {
        return false;
    }
    return !self->lineOfSight || CCameraZone_t_HasLineOfSight_00524530(self, camera);
}

// ---- Cutscene camera ----

static inline uint32_t AnimEntityCount(const CutsceneCamera_t* self)
{
    return self->animEntitiesBegin == nullptr ? 0 : (uint32_t)(self->animEntitiesEnd - self->animEntitiesBegin);
}

// std::vector::operator[] with MSVC 2005's range check
static inline CEntity* AnimEntity(const CutsceneCamera_t* self, uint32_t index)
{
    if (index >= AnimEntityCount(self)) {
        _invalid_parameter_noinfo_00618954();
    }
    return (CEntity*)self->animEntitiesBegin[index];
}

// Starts playing: remembers the view window and the time, and restarts the animations of all entities
// that take part. The longest one of them becomes the clock.
// @fn 0x00581D60 void(ecx)
extern "C" void CutsceneCamera_t_Start_00581D60(CutsceneCamera_t* self)
{
    if (!self->isPlaying && !self->isStopped) {
        self->savedViewWindow[0] = g_Camera_00789488->viewWindow.x;
        self->savedViewWindow[1] = g_Camera_00789488->viewWindow.y;
    }
    self->isStopped = false;
    self->isPlaying = true;
    self->startTime = (float)((double)g_GameTimeMs_006ECE6C / MS_PER_SECOND);
    CutsceneCamera_t_CalcTangents_00581430(self, &AT(uint8_t, self, 0x70));  // position keys
    CutsceneCamera_t_CalcTangents_00581430(self, &AT(uint8_t, self, 0x84));  // target keys

    float longest = -1.0f;
    self->longestAnimIndex = -1;
    for (uint32_t i = 0; i < AnimEntityCount(self); i++) {
        CEntity* entity = AnimEntity(self, i);
        CAnimBlendAssociation* anim = (CAnimBlendAssociation*)entity->currentAnim;
        float totalTime = ((CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime;
        if (longest < totalTime) {
            longest = totalTime;
            self->longestAnimIndex = (int32_t)i;
        }
        anim->flags |= 1;
        CAnimBlendAssociation_Start_004AAB80(anim, 0.0f);
    }
}

// Seconds into the cutscene: from the longest animation (one frame ahead), else from the game clock.
// @fn 0x005821B0 st0(ecx)
extern "C" float CutsceneCamera_t_GetTime_005821B0(CutsceneCamera_t* self)
{
    if (AnimEntityCount(self) != 0 && self->longestAnimIndex != -1) {
        CEntity* entity = AnimEntity(self, (uint32_t)self->longestAnimIndex);
        float animTime = ((CAnimBlendAssociation*)entity->currentAnim)->currentTime;
        return FrameTime() + animTime;
    }
    float now = (float)((double)g_GameTimeMs_006ECE6C / MS_PER_SECOND);
    return now - self->startTime;
}

// Reads the keys from the level's cutscene.cam: four blocks (position, target, field of view, roll),
// each with a word that is skipped, a count and the keys.
// @fn 0x00583E90 al(ecx)
extern "C" bool CutsceneCamera_t_Load_00583E90(CutsceneCamera_t* self)
{
    CutsceneCamera_t_Reset_00583B10(self, false);

    String_t path;
    String_t_String_t_005FDE20(&path, Paths_GetLevelFolder_0053CF10());
    String_t_AppendCString_005FE000(&path, "cutscene.cam");

    BufferedStream* file = RawFile_Open_0053BCC0(path.text, 1);  // must exist
    uint32_t size = CallThis<uint32_t>(VFUNC(file, 0x8), file);
    uint8_t* data = (uint8_t*)Mem_Alloc_00580ED0(size);
    CallThis<void>(VFUNC(file, 0xC), file, data, size);  // read
    CallThis<void>(VFUNC(file, 0x18), file);             // close

    const uint8_t* cursor = data;
    int32_t count = *(const int32_t*)(cursor + 4);
    cursor += 8;
    for (; count > 0; count--) {
        const float* key = (const float*)cursor;
        Vec4 position = {key[1], key[2], key[3], 0.0f};
        cursor += 16;
        CutsceneCamera_t_AddPositionKey_005839C0(self, key[0], &position);
    }

    count = *(const int32_t*)(cursor + 4);
    cursor += 8;
    for (; count > 0; count--) {
        const float* key = (const float*)cursor;
        Vec4 target = {key[1], key[2], key[3], 0.0f};
        cursor += 16;
        CutsceneCamera_t_AddTargetKey_00583A20(self, key[0], &target);
    }

    count = *(const int32_t*)(cursor + 4);
    cursor += 8;
    for (; count > 0; count--) {
        const float* key = (const float*)cursor;
        cursor += 8;
        CutsceneCamera_t_AddFovKey_00583AB0(self, key[0], key[1]);
    }

    count = *(const int32_t*)(cursor + 4);
    cursor += 8;
    for (; count > 0; count--) {
        const float* key = (const float*)cursor;
        cursor += 8;
        CutsceneCamera_t_AddRollKey_00583A80(self, key[0], key[1]);
    }

    Mem_Free_00580EF0(data);
    String_t_Dtor_005FDB40(&path);
    return true;
}

// ---- Player camera: target blend ----

// Remembers the view and the entity (plus an offset) to look at; with `blend` set, also sets up the
// turn towards it over `seconds`.
// @fn 0x00591610 void(ecx,s0,s1,s2,s3,s4:b,s5:b,s6)
extern "C" void PlayerCamera_t_StartTargetBlend_00591610(PlayerCamera_t* self, CPlayer* player, float nowMs, CEntity* target,
                                                         const Vec4* offset, uint8_t usesOffset, uint8_t blend, float seconds)
{
    if (self->targetMatrix == nullptr) {
        Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
        if (matrix != nullptr) {
            *matrix = {{{0.0f, 0.0f, 0.0f, 0.0f},
                        {0.0f, 0.0f, 0.0f, 0.0f},
                        {0.0f, 0.0f, 0.0f, 0.0f},
                        {0.0f, 0.0f, 0.0f, 1.0f}}};
        }
        Matrix_SetIdentity_0057E390(matrix);
        self->targetMatrix = matrix;
        Matrix_SetIdentity_0057E390(matrix);
    }

    AT(uint8_t, self, 0x2E6) = 1;
    Matrix_t_operatorAssign_004ADEE0(self->targetMatrix, &CameraFrame(player->camera)->local);
    self->lookAtEntity = target;
    AT(Vec4, self, 0x324) = *offset;
    AT(uint8_t, self, 0x320) = usesOffset;  // lookAtUsesOffset

    if (blend != 0) {
        int32_t startMs = (int32_t)(int64_t)nowMs;
        self->blendStartMs = startMs;
        self->blendEndMs = (int32_t)(int64_t)(seconds * MS_PER_SECOND + startMs);
        AT(uint8_t, self, 0x2E4) = blend;
        QuatSlerpSetup_0057FC50(&AT(Quat, self, 0x2FC), &AT(Quat, self, 0x30C), &AT(QuatSlerpState, self, 0x2F0));
    }
}

// ---- Handheld shake ----

// Sum of all octaves, `deltaTime` seconds on. Each octave has twice the frequency of the one before
// and `persistence` times its amplitude.
// @fn 0x00595530 st0(ecx,s0,s1,s2,s3)
extern "C" float CameraShake_t_PerlinNoise_00595530(Noise_t* self, float amplitude, float frequency, float persistence,
                                                    float deltaTime)
{
    float total = 0.0f;
    for (uint32_t i = 0; i < (uint32_t)self->octaveCount; i++) {
        Octave* octave = (Octave*)self->octaves + i;
        if (octave->timeLeft <= 0.0f) {
            float period = (float)(1.0 / frequency);
            octave->period = period;
            octave->timeLeft = period + octave->timeLeft;
            octave->from = octave->to;
            float noise = CameraShake_t_IntNoise_00595430(AT(uint32_t, self, 0x4));
            float octaveScale = (float)pow(persistence, (double)i);
            float octaveAmplitude = octaveScale * amplitude;
            octave->to = octaveAmplitude * noise;
        }
        float blend = (float)(1.0 - (double)octave->timeLeft / octave->period);
        total = CameraShake_t_CosineInterpolate_005954B0(octave->from, octave->to, blend) + total;
        octave->timeLeft = octave->timeLeft - deltaTime;
        frequency = frequency + frequency;
    }
    return total;
}

// Turns the camera matrix by noise around all three axes, with the shake set the camera uses now.
// While the timer runs, strength and speed are scaled.
// @fn 0x005956C0 void(ecx,s0,s1,s2)
extern "C" void CameraShake_t_Update_005956C0(CameraShake_t* self, const Vec4* /*position*/, Matrix* matrix, float deltaMs)
{
    if (!self->enabled) {
        return;
    }
    const float* params = &g_PlayerCamera_0076F240.shakeParams[g_PlayerCamera_0076F240.shakeIndex * SHAKE_PARAMS_PER_SET];
    CameraShake_t_SetParams_00595640(self, params[0], params[1], params[2], params[3], params[4], params[5], params[6]);

    float deltaTime = (float)(deltaMs / MS_PER_SECOND);
    float amplitudeScale = 1.0f;
    float speedScale = 1.0f;
    if (self->timer > 0.0f) {
        self->timer = self->timer - deltaTime;
        amplitudeScale = self->amplitudeScale;
        speedScale = self->speedScale;
    }
    deltaTime = deltaTime * speedScale;

    float pitch = CameraShake_t_PerlinNoise_00595530(
        &g_ShakeNoiseC_0076DFB0, (float)((double)self->positionAmplitude * amplitudeScale * self->overallScale),
        self->positionFrequency, (float)(1.0 - self->positionRoughness), deltaTime);
    float yaw = CameraShake_t_PerlinNoise_00595530(
        &g_ShakeNoiseB_0076DFA4, (float)((double)self->positionAmplitude * amplitudeScale * self->overallScale),
        self->positionFrequency, (float)(1.0 - self->positionRoughness), deltaTime);
    float roll = CameraShake_t_PerlinNoise_00595530(
        &g_ShakeNoiseA_0076DF98, (float)((double)self->rotationAmplitude * amplitudeScale * self->overallScale),
        self->rotationFrequency, (float)(1.0 - self->rotationRoughness), deltaTime);
    Matrix_Rotate_0057F6A0(matrix, &g_AxisY_006B3228, yaw);
    Matrix_Rotate_0057F6A0(matrix, &g_AxisX_006B3218, pitch);
    Matrix_Rotate_0057F6A0(matrix, &g_AxisZ_006B3238, roll);
}

// ---- Player camera: lean and free look ----

// Scales the lean by `base` once per 1/30 s.
static void DecayLean(CPlayer* self, double base)
{
    float frames = (float)(FrameTime() * 30.0);
    float decay = (float)pow(base, frames);
    self->leanX = self->leanX * decay;
    self->leanY = self->leanY * decay;
}

static inline float ClampToOne(float value)
{
    if (value > 1.0f) {
        return 1.0f;
    }
    return value < -1.0f ? -1.0f : value;
}

// Lets the camera lean with the stick, and swing back when the player lets go. It swings back faster
// while aiming, at a wall, and in some animations.
// @fn 0x005AF360 void(ecx)
extern "C" void UpdateLean_005AF360(CPlayer* self)
{
    if ((self->playerFlags & PLAYERFLAG_LEAN_BLOCKED) || AT(int32_t, self, 0x1134) != 0 ||
        !(self->playerFlags & PLAYERFLAG_LEAN_ENABLED)) {
        self->leanX = 0.0f;
        self->leanY = 0.0f;
        return;
    }

    DecayLean(self, 0.949999988079071);

    CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)self->m_pBodyAnim;
    if ((self->pedFlags & PED_AIMING) || bodyAnim->currentState == 0xF || bodyAnim->currentState == 0x36 ||
        CPedBodyAnim_t_IsInWallState_00402B00(bodyAnim) != 0 || Sub_004F6300(self) != 0) {
        DecayLean(self, 0.75);
    } else if ((self->playerFlags & PLAYERFLAG_LEAN_ENABLED) && !(self->playerFlags & PLAYERFLAG_LEAN_FROZEN)) {
        const double rate = 0.10000000149011612;
        self->leanX = (float)(self->leanX - AT(float, self, 0x4A0) * rate);  // stick, left and right (?)
        self->leanY = (float)(AT(float, self, 0x4A4) * rate + self->leanY);  // forwards and back (?)
    }

    self->leanX = ClampToOne(self->leanX);
    self->leanY = ClampToOne(self->leanY);
}

// Turns the free look by the stick, inside its limits.
// @fn 0x005AF600 void(ecx,s0,s1)
extern "C" void UpdateFreeLook_005AF600(CPlayer* self, float pitchInput, float yawInput)
{
    self->lookYaw = (float)((double)self->yawSpeed * yawInput * FrameTime() + self->lookYaw);
    self->lookPitch = (float)((double)self->lookPitchSpeed * pitchInput * FrameTime() + self->lookPitch);

    if (self->minPitch > self->lookPitch) {
        self->lookPitch = self->minPitch;
    } else if (self->maxPitch < self->lookPitch) {
        self->lookPitch = self->maxPitch;
    }

    if (g_MinLookYaw_0076F66C > self->lookYaw) {
        self->lookYaw = g_MinLookYaw_0076F66C;
    } else if (g_MaxLookYaw_0076F670 < self->lookYaw) {
        self->lookYaw = g_MaxLookYaw_0076F670;
    }
}

// Counts the timed colour ramp down and ends it in time; it lasts at least two more frames while the
// player starts an execution. Then draws the bookend models over the screen if the ramp is still on
// and 0076F674 is set.
// Returns whether it drew.
// @fn 0x005AF790 al()
extern "C" bool Sub_005AF790()
{
    uint32_t deltaMs = g_FrameDeltaMs_006ECE5C;
    if (deltaMs == 0) {
        deltaMs = 1;
    }
    float frames = (float)((double)deltaMs / MS_PER_FRAME);

    if (g_ColourRampTime_0076F678 > 0.0f) {
        bool executing = g_Player_00789490 != nullptr && CPlayer_TryStartExecution_005A93B0(g_Player_00789490, true);
        g_ColourRampTime_0076F678 = g_ColourRampTime_0076F678 - frames;
        if (executing && g_ColourRampTime_0076F678 < (double)frames + frames) {
            g_ColourRampTime_0076F678 = frames + frames;
        }
        bool justRanOut = g_ColourRampTime_0076F678 <= 0.0f && -frames <= g_ColourRampTime_0076F678;
        if (justRanOut && g_GameState_006D3834 == GAMESTATE_PLAYING) {
            Sub_005910F0(&g_PlayerCamera_0076F240, 0);
        }
    }

    if (g_GameState_006D3834 != GAMESTATE_PLAYING) {
        if (g_0076F860 == 0) {
            return false;
        }
        if (g_0076F674 == 0) {
            Sub_005910F0(&g_PlayerCamera_0076F240, 0);
        }
    }
    if (g_0076F860 == 0 || g_0076F674 == 0) {
        return false;
    }

    Camera_t* camera = g_FrontendCamera_0075B6F0;
    Camera_t_BeginScene_005B80D0(camera, 0);
    Begin2D_0060B610(0);
    BookendModels_Render_0053E4B0();
    Begin2D_0060B610(1);
    ClearCurrentCamera_005B7720();
    return true;
}

// ---- Player camera: distance and collision ----

// Collects the triangles of the world and of entities in a sphere around the line from `start` to
// `start + line`, for the camera's sweeps. `line` is not a unit vector: it is `length` long.
// @fn 0x005B03E0 void(s0,s1,s2,s3)
extern "C" void CollectTrianglesNearLine_005B03E0(const Vec4* start, const Vec4* line, float length, void* userData)
{
    Vec4 half = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&half, line, 0.5f);
    Vec4 middle = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&middle, start, &half);

    SearchSphere_t sphere;  // same layout as ColSphere_t
    SearchSphere_t_Constructor_0043EA00(&sphere, &middle,
                                        (float)(length * 0.5 + g_CollisionRadius_0076F2C0 + 0.009999999776482582));

    if (g_IsLevelStreamed_00789461) {
        StreamedLevelSectorManager* manager = g_SectorManager_00789464;
        for (int32_t i = 0; i < manager->numSlots; i++) {
            StreamedLevelSector* sector = &manager->slots[i];
            if (sector->state == SECTOR_READY &&
                (uint8_t)StreamedLevelSector_IntersectsSphere_00585060(sector, (const float*)&sphere) != 0) {
                Sphere_ForAllWorldTriangles_0060EBE0((World_t*)sector->firstWorld, sector, (ColSphere_t*)&sphere,
                                                     (void*)&CountCollisionTriangles_005AED90, userData);
            }
        }
    } else {
        StreamedLevelSector* sector = g_LevelSector_00789468;
        Sphere_ForAllWorldTriangles_0060EBE0((World_t*)sector->firstWorld, sector, (ColSphere_t*)&sphere,
                                             (void*)&CountCollisionTriangles_005AED90, userData);
    }

    g_TriangleUserData_0076F4F4 = userData;
    ColSphere_t_CollectTriangles_004DE170((ColSphere_t*)&sphere, CAMERA_IGNORED_CLASSES, 0);
}

static void ShrinkTargetLimit()
{
    g_TargetDistanceLimit_0076F2EC = g_TargetDistanceLimit_0076F2EC - g_LimitShrinkStep_0076F504;
    if (g_TargetDistanceLimit_0076F2EC < g_MinTargetLimit_0076F50C) {
        g_TargetDistanceLimit_0076F2EC = g_MinTargetLimit_0076F50C;
    }
}

static void GrowTargetLimit()
{
    g_TargetDistanceLimit_0076F2EC = g_LimitGrowStep_0076F508 + g_TargetDistanceLimit_0076F2EC;
    if (g_TargetDistanceLimit_0076F2EC > 1.0f) {
        g_TargetDistanceLimit_0076F2EC = 1.0f;
    }
}

static void LimitDistance(float limit)
{
    if (limit < g_WantedDistance_0076F2DC) {
        g_WantedDistance_0076F2DC = limit;
        g_Distance_0076F2D8 = limit;
    }
}

// Works out the wanted camera distance (a fraction): closer to the player the closer the locked target
// is, moving there step by step, and never beyond the limit of the camera zones.
// @fn 0x005B09B0 void(ecx)
extern "C" void UpdateTargetDistance_005B09B0(CPlayer* self)
{
    g_WantedDistance_0076F2DC = g_Distance_0076F2D8;
    CPlayer_IsTargetInActState15Or16Ahead_005994F0(self);  // result not used

    if (!(self->playerFlags & PLAYERFLAG_LOCKED_ON) || AT(float, self, 0x11BC) == g_006D0230) {
        g_IsLimitShrinking_0076F4FF = false;
        g_IsLimitGrowing_0076F500 = true;
        GrowTargetLimit();
    } else {
        const Vec4* playerPosition = Row(&EntityFrame(self)->local, 3);
        const void* targetPosition = &self->aimPosition;
        if (self->target != nullptr) {
            targetPosition = Row(&EntityFrame(self->target)->local, 3);
        }
        Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toTarget, targetPosition, playerPosition);
        float distance = Vec3_Length_0060DA40(&toTarget);

        if (g_CloseTargetDistance_006D0234 > distance) {
            g_IsLimitGrowing_0076F500 = false;
            float fraction = distance / g_CloseTargetDistance_006D0234;
            float limit = (float)((1.0 - g_MinTargetLimit_0076F50C) * fraction + g_MinTargetLimit_0076F50C);
            if ((double)g_TargetDistanceLimit_0076F2EC - limit > g_LimitShrinkStep_0076F504) {
                g_IsLimitShrinking_0076F4FF = true;
                ShrinkTargetLimit();
            } else {
                g_IsLimitShrinking_0076F4FF = false;
                g_TargetDistanceLimit_0076F2EC = limit;
            }
        } else if (g_IsLimitShrinking_0076F4FF) {
            ShrinkTargetLimit();
        } else if (g_IsLimitGrowing_0076F500) {
            GrowTargetLimit();
        }
    }

    LimitDistance(g_MaxDistance_0076F2E4);
    LimitDistance(g_TargetDistanceLimit_0076F2EC);
}

// Finds by bisection how far along `direction` a sphere can move from `centre` before it hits one of
// the collected triangles. `fraction` (of `length`) holds the longest move at first, and the last one
// tried at the end. The sphere's radius is the same fraction of the camera's full radius, but at
// least the near clip distance; if the move is shorter than that fraction, the radius is the move.
// Each round tests only the triangles that the last hit found. Always returns true.
// @fn 0x005B0BD0 al(s0,s1,s2,s3,s4)
extern "C" bool SweepSphere_005B0BD0(float* fraction, int32_t triangleCount, const Vec4* centre, float length,
                                     const Vec4* direction)
{
    float clear = 0.0f;
    float blocked = *fraction;
    ColTriangle_t** triangles = g_SweepListA_0076F2C8;
    ColTriangle_t** hits = g_SweepListB_0076F2CC;
    float tolerance = g_SweepTolerance_0076F2E8;
    float minRadius = g_Camera_00789488 != nullptr ? g_Camera_00789488->nearClip : 0.2f;

    float range = blocked;
    do {
        float middle = (float)(range * 0.5 + clear);
        *fraction = middle;

        float move = middle * length;
        float radius = g_CollisionRadius_0076F2C0 * middle;
        if (move < radius) {
            radius = move;
        } else if (radius < minRadius) {
            radius = minRadius;
        }

        SearchSphere_t sphere;  // same layout as ColSphere_t
        AT(Vec4, &sphere, 0x0) = *centre;
        sphere.radius = radius;
        sphere.radiusSq = radius * radius;
        AT(Vec4, &sphere, 0x18) = *centre;

        Vec4 sweep = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&sweep, direction, move);
        float maxDistance = *fraction;
        int32_t hitCount = 0;
        if (ColSphere_t_SweepAndSlide_004DDCC0((ColSphere_t*)&sphere, &maxDistance, triangleCount, triangles, &sweep, hits,
                                               &hitCount) != 0) {
            blocked = *fraction;
            triangleCount = hitCount;
            ColTriangle_t** previous = triangles;
            triangles = hits;
            hits = previous;
        } else {
            clear = *fraction;
        }
        range = blocked - clear;
    } while (tolerance < range);
    return true;
}

// ---- Player camera: view matrices ----

// Fills the rotation part of `matrix` with a view from `position` to `target`, upright.
// @fn 0x005B0DB0 void(s0,s1,s2)
extern "C" void BuildLookAtMatrix_005B0DB0(const Vec4* target, Matrix* matrix, const Vec4* position)
{
    Vec4* right = Row(matrix, 0);
    Vec4* up = Row(matrix, 1);
    Vec4* forward = Row(matrix, 2);

    Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&result, target, position);
    *forward = result;
    NormaliseIfNotZero(forward);

    Vec4 worldUp = {0.0f, 1.0f, 0.0f, 0.0f};
    result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&result, &worldUp, forward);
    *right = result;
    NormaliseIfNotZero(right);

    result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&result, forward, right);
    *up = result;
    NormaliseIfNotZero(up);
}

// Turns the camera to a rotation between two matrices, which are orthonormalised in place first.
// @fn 0x005B0FC0 void(ecx,s0,s1,s2)
extern "C" void BlendMatrices_005B0FC0(CPlayer* self, Matrix* from, Matrix* to, float t)
{
    Frame_t* cameraFrame = CameraFrame(self->camera);
    Matrix clean = {{{0.0f, 0.0f, 0.0f, 0.0f},
                     {0.0f, 0.0f, 0.0f, 0.0f},
                     {0.0f, 0.0f, 0.0f, 0.0f},
                     {0.0f, 0.0f, 0.0f, 1.0f}}};
    Matrix_Orthonormalise_0057EF20(&clean, from);
    Matrix_t_operatorAssign_004ADEE0(from, &clean);
    Matrix_Orthonormalise_0057EF20(&clean, to);
    Matrix_t_operatorAssign_004ADEE0(to, &clean);

    Quat_SetFromMatrix_0057F770(&g_SmoothFrom_0076F53C, from);
    Quat_SetFromMatrix_0057F770(&g_SmoothTo_0076F54C, to);
    Quat rotation;
    Quat_Slerp_0057FEC0(&rotation, &g_SmoothFrom_0076F53C, &g_SmoothTo_0076F54C, t);
    Quat_ToMatrix_0057FAB0(&rotation, &cameraFrame->local);
}

// While looking at a ped's face: puts the camera in front of the head, facing the ped, and moves it in
// from 1 m to 0.65 m.
// @fn 0x005B1170 void(ecx)
extern "C" void UpdateLookAtEntity_005B1170(CPlayer* self)
{
    if (AT(uint8_t, self, 0x1374) != 1) {  // lookAtEntityActive
        return;
    }

    float frameTime = FrameTime();
    float distance = (float)(self->lookAtDistance - ((double)frameTime + frameTime));
    self->lookAtDistance = distance;
    if (distance < 0.65f) {
        distance = 0.65f;
    }
    self->lookAtDistance = distance;

    Vec4 head = AT(Vec4, self, 0x1384);  // lookAtPosition
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&position, Row(&EntityFrame(self->lookAtEntity)->local, 2), 1.0f);
    float heading = ((CPed*)self->lookAtEntity)->heading;
    Vec3_Scale_0060D860(&position, &position, self->lookAtDistance);
    Vec3_Add_0060D800(&position, &position, &head);

    Matrix_SetRotateAxisAngle_0057E440(&CameraFrame(self->camera)->local, &g_AxisY_006B3228, (float)(heading + 180.0));
    *Row(&CameraFrame(self->camera)->local, 3) = position;
    Frame_t_MarkDirty_005C0820(CameraFrame(self->camera));
}
