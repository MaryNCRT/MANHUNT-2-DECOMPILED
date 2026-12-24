// Effects: the effect manager's update, streak and trail particles, the weather's settings file,
// rain drops and their splashes, and the jitter effect that draws ghosts of an entity.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/CollectableEffect_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CStreakEffect.h"
#include "mh2/classes/CTrailEffect.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxPrtMult_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/JitterEffect_t.h"
#include "mh2/classes/Particle_t.h"
#include "mh2/classes/PedSpaceTriangle_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/RainDrop_t.h"
#include "mh2/classes/String_t.h"

enum { NUM_WEATHER_TYPES = 7, NUM_ART_FILTERS = 5, MAX_RAIN_DROPS = 25 };
enum { ART_INDOORS = 0, ART_CLOUDY = 1, ART_RAINY = 2, ART_FOGGY = 3, ART_CLEAR = 4 };
enum { RAIN_VOLUME_COVERED_BOX = 1, RAIN_VOLUME_OPEN_BOX = 2, RAIN_VOLUME_OPEN_SPHERE = 3 };
enum { ENTITY_REMOVED = 2, ENTITY_VISIBLE_MASK = 0x11 };  // CEntity::flags

// One corner of a camera facing quad, as the effects draw them.
struct QuadVertex {
    float x, y, z;
    uint32_t colour;
    float u, v;
};
MH2_SIZE(QuadVertex, 0x18);

// What CollectableEffect_t_GetRandomJitter fills in: how one ghost differs from the entity.
struct GhostJitter {
    float alpha;
    float x, y;  // along the camera's right and up
    Vec4 scale;  // w is not used
};
MH2_SIZE(GhostJitter, 0x1C);

// std::vector<PedSpaceTriangle_t> as it lies in CPedSpace at 28.
struct TriangleVector {
    uint8_t unk_0[4];
    PedSpaceTriangle_t* begin;
    PedSpaceTriangle_t* end;
};

extern "C" {
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00401040 st0()
float RandomFloat_00401040();
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);
// @abi 0x004DF8C0 st0(ecx)
float FloatRange_t_GetRandom_004DF8C0(const float* range);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();

// Vectors and matrices
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x005F7E10 void(s0,s1,s2,s3)
void LerpVec4_005F7E10(const Vec4* a, const Vec4* b, float t, Vec4* out);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const void* v, const Matrix* matrix);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const void* axis, float degrees);
// @abi 0x0057F5B0 void(ecx,s0)
void Matrix_Scale_0057F5B0(Matrix* self, const void* scale);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);

// Strings, ini files and lists
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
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
// @abi 0x0053B590 void(ecx,s0,s1,s2)
void CIniFileHandler_ReadInt3_0053B590(CIniFileHandler* self, int32_t* a, int32_t* b, int32_t* c);
// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);  // moves the cursor on if it was there

// Debris and particles
// @abi 0x00417546 eax(ecx)
void* CDebris_t_GetOwner_00417546(CDebris_t* self);
// @abi 0x005EDCC0 void(ecx,s0)
void CDebris_t_Update_005EDCC0(CDebris_t* self, float deltaTime);
// @abi 0x005ECE90 void(ecx)
void CDebris_t_UpdateAttached_005ECE90(CDebris_t* self);
// @abi 0x005ECC50 al(ecx)
bool CDebris_t_WasPickedUp_005ECC50(CDebris_t* self);
// @abi 0x005ECD30 void(ecx)
void CDebris_t_CheckPlayerPickup_005ECD30(CDebris_t* self);
// @abi 0x005ECCB0 void(ecx)
void CDebris_t_Destructor_005ECCB0(CDebris_t* self);
// @abi 0x0053E0C0 eax()
int32_t IsScopeOverlayShown_0053E0C0();
// @abi 0x005EA6F0 void(ecx,s0)
void CParticleEffect_SpawnParticle_005EA6F0(CParticleEffect* self, int32_t index);
// @abi 0x005EB5D0 void(ecx,s0,s1)
void CParticleEffect_UpdateParticleMotion_005EB5D0(CParticleEffect* self, uint32_t index, float deltaTime);
// @abi 0x004DF900 void(ecx,s0)
void CollectableEffect_t_GetRandomJitter_004DF900(const CollectableEffect_t* self, float* jitter);

// The Fx system
// @abi 0x0057DAB0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
void* FxPrtMult_t_SetUp_0057DAB0(FxPrtMult_t* self, float red, float green, float blue, float alpha, float size,
                                 float a6, float life);
// @abi 0x0057A950 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystem_0057A950(FxManager_t* self, const char* name, const Matrix* matrix,
                                                word_t a3, word_t a4);
// @abi 0x0057C920 void(ecx,s0,s1,s2,s3,s4)
void FxSystem_t_AddParticle_0057C920(FxSystem_t* self, const Vec4* position, const Vec4* velocity, float timeStep,
                                     const FxPrtMult_t* multipliers, int32_t isLocalSpace);
void Sub_00637240();  // the static destructor of g_SplashVelocity, empty

// Weather
// @abi 0x005F5710 void()
void CWeather_t_InterpolateSettings_005F5710();
// @abi 0x005F5AC0 void(ecx,s0,s1)
void RainDrop_t_Spawn_005F5AC0(RainDrop_t* self, const Vec4* centre, float height);
// @abi 0x005F6800 void(s0:4,s4,s5,s6)
void CWeather_t_RenderRainStreak_005F6800(Vec4 position, float angle, int32_t alpha, float distance);

// Drawing
// @abi 0x00608A80 void(s0,s1,s2)
void CIm_t_SetTexture3D_00608A80(void* texture, const Matrix* matrix, word_t a3);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();
// @abi 0x006094C0 void()
void PushBlendState_006094C0();
// @abi 0x006094F0 eax()
word_t PopBlendState_006094F0();
// @abi 0x00609480 eax(s0,s1)
word_t SetBlendFunc_00609480(word_t source, word_t dest);
// @abi 0x00609600 void(s0,s1)
void PushSetRenderState_00609600(word_t state, word_t value);
// @abi 0x006095E0 void()
void PopAllRenderStates_006095E0();

extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern FxManager_t g_FxManager_0076BF38;
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_LevelNumber_006ECBA0;
extern int32_t g_ImPrimitive_0079D10C;

extern PtrList_t g_StartedEffects_00796020;
extern PtrList_t g_Debris_00796040;

// Weather settings from the ini file, one per weather type (cloudy, windy, rainy, thunderstorm,
// foggy, clear, thunder without rain).
extern String_t g_WeatherIniPath_007597CC;
extern uint8_t g_WeatherIniRead_00796268;
extern int32_t g_ConfigCloudBlue_00796058[NUM_WEATHER_TYPES];
extern int32_t g_ConfigCloudRed_00796078[NUM_WEATHER_TYPES];
extern int32_t g_ConfigCloudGreen_007960B0[NUM_WEATHER_TYPES];
extern float g_ConfigFarClip_007960DC[NUM_WEATHER_TYPES];
extern int32_t g_ConfigSkyGreen_007960FC[NUM_WEATHER_TYPES];
extern int32_t g_ConfigSkyRed_00796118[NUM_WEATHER_TYPES];
extern int32_t g_ConfigSkyBlue_0079615C[NUM_WEATHER_TYPES];
extern float g_ConfigFogStart_007961C0[NUM_WEATHER_TYPES];
// The art filter's settings, by ART_INDOORS and so on.
extern float g_ConfigArtFilterRadius_0075B184[NUM_ART_FILTERS];
extern int32_t g_ConfigArtFilterRed_0075B198[NUM_ART_FILTERS];
extern int32_t g_ConfigArtFilterGreen_0075B1AC[NUM_ART_FILTERS];
extern int32_t g_ConfigArtFilterBlue_0075B1C0[NUM_ART_FILTERS];

// The weather now. It changes from the old type to the type while the blend runs from 0 to 1.
extern int16_t g_WeatherType_00796178;
extern int16_t g_OldWeatherType_00796134;
extern float g_WeatherBlend_00796180;
extern int32_t g_WeatherSequenceIndex_00796218;
extern int16_t g_ForcedWeather_0079625C;  // -1: none
extern uint32_t g_ThunderSoundTime_00796260;  // (?) ms; 0: none is due
extern uint8_t g_UnderCover_00796057;
extern uint8_t g_UnderCover_0079617A;
extern uint8_t g_CoverCheckRequested_0079617B;

// Rain
extern float g_RainAmount_007960D0;  // 0 to 1
extern void* g_RainTexture_0075BF98;
extern RainDrop_t g_RainDrops_00796270[MAX_RAIN_DROPS];
extern FxSystem_t* g_RainFx_00796264;
extern String_t g_RainFxName_0079684C;
extern Vec4 g_SplashVelocity_00796854;  // (?) a static that is cleared and not used
extern FxPrtMult_t g_SplashMultipliers_00796864;
extern uint32_t g_SplashStaticsGuard_00796880;

// One volume of one level that changes the rain inside it.
extern uint8_t g_RainVolumeLevel_006D8DE8;
extern uint8_t g_RainVolumeKind_006D8DE9;
extern Vec3 g_RainVolumeMin_006D8DEC;  // or the sphere's centre
extern Vec3 g_RainVolumeMax_006D8DF8;
extern float g_RainVolumeRadius_006D8E04;
}

// ---- Helpers --------------------------------------------------------------------------------------

static Frame_t* ClumpFrame(const void* clump)
{
    return *(Frame_t* const*)clump;
}

static const Vec4* FrameRow(const void* frame, int32_t row)
{
    return (const Vec4*)((const Frame_t*)frame)->local.m[row];
}

static bool IsTiny(float value)
{
    return (float)fabs(value) <= 1e-05f;
}

static void NormaliseUnlessZero(Vec4* v)
{
    if (!IsTiny(v->x) || !IsTiny(v->y) || !IsTiny(v->z)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

static void SetCorner(QuadVertex* vertex, const Vec4& position)
{
    vertex->x = position.x;
    vertex->y = position.y;
    vertex->z = position.z;
}

// ---- Effect manager -------------------------------------------------------------------------------

static void NextInList(PtrList_t* list)
{
    if (list->cursor) {
        list->cursor = list->cursor->next;
    }
}

// True if the debris is 50 or more units from the camera and the player is not looking through a
// scope.
static bool IsDebrisOutOfSight(const CDebris_t* debris, const Vec4* cameraPosition)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, cameraPosition, FrameRow(ClumpFrame(debris->clump), 3));
    return Vec3_LengthSquared_0060DA30(&offset) >= 2500.0f && IsScopeOverlayShown_0053E0C0() != 1;
}

// Updates the running effects and deletes the finished ones, then does the same for the debris.
// @fn 0x005F4210 void(s0)
extern "C" void CEffectManager_t_Update_005F4210(float deltaTime)
{
    PtrList_t* effects = &g_StartedEffects_00796020;
    effects->cursor = effects->head;
    while (effects->cursor && effects->cursor->data) {
        void* effect = effects->cursor->data;
        CallThis<void>(VFUNC(effect, 0x4), effect, deltaTime);
        if (CallThis<int32_t>(VFUNC(effect, 0xC), effect)) {  // finished
            LinkedList_t_Remove_004EBA80(effects, effects->cursor);
            CallThis<void>(VFUNC(effect, 0x0), effect, (int32_t)1);  // deleting destructor
        } else {
            NextInList(effects);
        }
    }

    Vec4 cameraPosition = *FrameRow(g_Camera_00789488->frame, 3);
    PtrList_t* list = &g_Debris_00796040;
    list->cursor = list->head;
    while (list->cursor && list->cursor->data) {
        CDebris_t* debris = (CDebris_t*)list->cursor->data;
        bool remove;
        if (CDebris_t_GetOwner_00417546(debris)) {
            remove = IsDebrisOutOfSight(debris, &cameraPosition);
        } else if (debris->active) {
            CDebris_t_Update_005EDCC0(debris, deltaTime);
            CDebris_t_UpdateAttached_005ECE90(debris);
            remove = CDebris_t_WasPickedUp_005ECC50(debris);
        } else {
            CDebris_t_UpdateAttached_005ECE90(debris);
            CDebris_t_CheckPlayerPickup_005ECD30(debris);
            remove = IsDebrisOutOfSight(debris, &cameraPosition) || CDebris_t_WasPickedUp_005ECC50(debris);
        }

        if (remove) {
            LinkedList_t_Remove_004EBA80(list, list->cursor);
            CDebris_t_Destructor_005ECCB0(debris);
            Mem_Free_00580EF0(debris);
        } else {
            NextInList(list);
        }
    }
}

// ---- Streak and trail effects ---------------------------------------------------------------------

// Builds each particle's quad: stretched along its velocity by its width, and turned to the camera.
// Particles that fly straight at the camera or away from it get none.
// @fn 0x005F47B0 void(ecx)
extern "C" void CStreakEffect_BuildQuads_005F47B0(CStreakEffect* self)
{
    const Vec4* cameraPosition = FrameRow(g_Camera_00789488->frame, 3);
    QuadVertex* vertex = (QuadVertex*)self->vertices;
    Vec4 toParticle = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 tip = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 corners[4] = {};

    for (uint32_t i = 0; i < self->numParticles; i++) {
        Particle_t* particle = ((Particle_t**)self->particles)[i];
        Vec4 direction = {particle->velocity[0], particle->velocity[1], particle->velocity[2], particle->velocity[3]};
        NormaliseUnlessZero(&direction);

        const float* position = ((Particle_t**)self->particles)[i]->position;
        Vec3_Sub_0060D830(&toParticle, position, cameraPosition);
        NormaliseUnlessZero(&toParticle);

        Vec3_Cross_0060D910(&side, &direction, &toParticle);
        if (Vec3_LengthSquared_0060DA30(&side) < 0.001f) {
            continue;
        }
        NormaliseUnlessZero(&side);
        Vec3_Scale_0060D860(&side, &side, ((Particle_t**)self->particles)[i]->height);
        Vec3_Scale_0060D860(&tip, &direction, ((Particle_t**)self->particles)[i]->width);
        Vec3_Add_0060D800(&tip, &tip, position);

        Vec3_Add_0060D800(&corners[2], position, &side);
        Vec3_Sub_0060D830(&corners[3], position, &side);
        Vec3_Add_0060D800(&corners[1], &tip, &side);
        Vec3_Sub_0060D830(&corners[0], &tip, &side);
        for (int32_t corner = 0; corner < 4; corner++) {
            SetCorner(&vertex[corner], corners[corner]);
        }
        vertex += 4;
    }
}

// Starts a particle at a random part of its speed, puts one copy of it per trail along the path it
// takes from here, each one step behind the one before, and moves the particle itself to the front.
// @fn 0x005F4D10 void(ecx,s0)
extern "C" void CTrailEffect_SpawnParticle_005F4D10(CTrailEffect* self, int32_t index)
{
    float leadTime = (float)((double)self->numTrails * self->stepTime);
    CParticleEffect_SpawnParticle_005EA6F0(self, index);

    float speedScale = RandomFloatInRange_0057DC70(0.01f, 2.0f);
    float* velocity = ((Particle_t**)self->particles)[index]->velocity;
    Vec3_Scale_0060D860(velocity, velocity, speedScale);

    float time = leadTime;
    for (uint32_t trail = 0; trail < self->numTrails; trail++) {
        const Particle_t* particle = ((Particle_t**)self->particles)[index];
        Particle_t* copy = ((Particle_t**)self->trailParticles)[self->numParticles * trail + index];
        for (int32_t axis = 0; axis < 4; axis++) {
            copy->position[axis] = particle->position[axis];
        }
        for (int32_t axis = 0; axis < 4; axis++) {
            copy->velocity[axis] = particle->velocity[axis];
        }
        copy->totalTime = particle->timeLeft;
        copy->timeLeft = copy->totalTime;
        copy->width = self->width;
        copy->height = self->height;
        copy->state = self->aliveState;
        time -= self->stepTime;

        // The same motion as CParticleEffect_UpdateParticleMotion.
        Vec3_Scale_0060D860(copy->velocity, copy->velocity, (float)(1.0 - self->resistance));
        Vec4 acceleration = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&acceleration, self->motion, time);
        Vec3_Add_0060D800(copy->velocity, copy->velocity, &acceleration);
        Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&step, copy->velocity, time);
        Vec3_Add_0060D800(copy->position, copy->position, &step);
    }
    CParticleEffect_UpdateParticleMotion_005EB5D0(self, index, leadTime);
}

// ---- Weather settings -----------------------------------------------------------------------------

// The index of a section of the weather file, -1 if it is not known.
static int32_t WeatherSectionIndex(const char* section)
{
    static const char* const names[] = {"CLOUDY", "WINDY", "RAINY",         "THUNDERSTORM",
                                        "FOGGY",  "CLEAR", "THUNDERNORAIN", "ARTFILTER"};
    for (int32_t i = 0; i < 8; i++) {
        if (strcmp(section, names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

static void ReadArtFilterKey(const String_t* key, const char* radiusKey, const char* colourKey, int32_t filter)
{
    if (strcmp(key->text, radiusKey) == 0) {
        CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, &g_ConfigArtFilterRadius_0075B184[filter]);
    }
    if (strcmp(key->text, colourKey) == 0) {
        CIniFileHandler_ReadInt3_0053B590(&g_IniFileHandler_006ECD10, &g_ConfigArtFilterRed_0075B198[filter],
                                          &g_ConfigArtFilterGreen_0075B1AC[filter],
                                          &g_ConfigArtFilterBlue_0075B1C0[filter]);
    }
}

// Resets the weather and, the first time, reads the weather settings file. Returns 0 if the file
// cannot be opened (a later call then no longer tries).
// @fn 0x005F5C60 eax()
extern "C" int32_t CWeather_t_Init_005F5C60()
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;

    g_WeatherBlend_00796180 = 0.0f;
    g_WeatherType_00796178 = 0;
    g_OldWeatherType_00796134 = 0;
    g_WeatherSequenceIndex_00796218 = 0;
    g_ForcedWeather_0079625C = -1;
    g_ThunderSoundTime_00796260 = 0;
    g_UnderCover_0079617A = 0;
    g_UnderCover_00796057 = 0;
    g_CoverCheckRequested_0079617B = 1;

    if (!g_WeatherIniRead_00796268) {
        String_t section;
        String_t key;
        String_t unused;
        String_t_String_t_005FDDF0(&section, 0x100);
        String_t_String_t_005FDDF0(&key, 0x100);
        String_t_String_t_005FDA60(&unused);

        g_WeatherIniRead_00796268 = 1;
        if (!CIniFileHandler_Open_0053BDE0(ini, &g_WeatherIniPath_007597CC, 0)) {
            String_t_Dtor_005FDB40(&unused);
            String_t_Dtor_005FDB40(&key);
            String_t_Dtor_005FDB40(&section);
            return 0;
        }

        while (CIniFileHandler_ReadSectionHeader_0053B0A0(ini, &section)) {
            // As in the original, the weather keys are not checked against the section: in an
            // unknown section or ARTFILTER they would be written outside the arrays.
            int32_t type = WeatherSectionIndex(section.text);
            while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
                if (strcmp(key.text, "FARCLIP") == 0) {
                    CIniFileHandler_ReadFloat_0053B260(ini, g_ConfigFarClip_007960DC + type);
                }
                if (strcmp(key.text, "FOGSTART") == 0) {
                    CIniFileHandler_ReadFloat_0053B260(ini, g_ConfigFogStart_007961C0 + type);
                }
                if (strcmp(key.text, "SKY") == 0) {
                    CIniFileHandler_ReadInt3_0053B590(ini, g_ConfigSkyRed_00796118 + type,
                                                      g_ConfigSkyGreen_007960FC + type,
                                                      g_ConfigSkyBlue_0079615C + type);
                }
                if (strcmp(key.text, "CLOUDS") == 0) {
                    CIniFileHandler_ReadInt3_0053B590(ini, g_ConfigCloudRed_00796078 + type,
                                                      g_ConfigCloudGreen_007960B0 + type,
                                                      g_ConfigCloudBlue_00796058 + type);
                }
                ReadArtFilterKey(&key, "ARTFILTERRAD_INDOORS", "ARTFILTER_INDOORS", ART_INDOORS);
                ReadArtFilterKey(&key, "ARTFILTERRAD_CLOUDY", "ARTFILTER_CLOUDY", ART_CLOUDY);
                ReadArtFilterKey(&key, "ARTFILTERRAD_RAINY", "ARTFILTER_RAINY", ART_RAINY);
                ReadArtFilterKey(&key, "ARTFILTERRAD_FOGGY", "ARTFILTER_FOGGY", ART_FOGGY);
                ReadArtFilterKey(&key, "ARTFILTERRAD_CLEAR", "ARTFILTER_CLEAR", ART_CLEAR);
            }
        }
        CIniFileHandler_Close_0053AFA0(ini);
        String_t_Dtor_005FDB40(&unused);
        String_t_Dtor_005FDB40(&key);
        String_t_Dtor_005FDB40(&section);
    }
    CWeather_t_InterpolateSettings_005F5710();
    return 1;
}

// ---- Rain -----------------------------------------------------------------------------------------

static uint32_t TriangleCount(const TriangleVector* triangles)
{
    return triangles->begin ? (uint32_t)(triangles->end - triangles->begin) : 0;
}

// Adds up to ten splashes, by how hard it rains, at random points of the floor triangles near the
// player.
// @fn 0x005F64B0 void()
extern "C" void CWeather_t_SpawnRainSplashes_005F64B0()
{
    if ((g_SplashStaticsGuard_00796880 & 1) == 0) {
        g_SplashStaticsGuard_00796880 |= 1;
        FxPrtMult_t_SetUp_0057DAB0(&g_SplashMultipliers_00796864, 1.0f, 1.0f, 1.0f, 1.0f, 0.6f, 0.0f, 1.0f);
    }
    if ((g_SplashStaticsGuard_00796880 & 2) == 0) {
        g_SplashStaticsGuard_00796880 |= 2;
        g_SplashVelocity_00796854 = {0.0f, 0.0f, 0.0f, 0.0f};
        atexit(Sub_00637240);
    }

    uint32_t numSplashes = (uint32_t)(int64_t)(g_RainAmount_007960D0 * 10.0);
    if (numSplashes == 0) {
        return;
    }

    if (!g_RainFx_00796264) {
        // As in the original, running out of memory here is not handled.
        Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
        if (matrix) {
            *matrix = {};
            matrix->m[3][3] = 1.0f;
        }
        Matrix_SetIdentity_0057E390(matrix);
        Matrix_SetIdentity_0057E390(matrix);
        g_RainFx_00796264 =
            FxManager_t_CreateFxSystem_0057A950(&g_FxManager_0076BF38, g_RainFxName_0079684C.text, matrix, 0, 0);
        if (matrix) {
            Mem_Free_00580EF0(matrix);
        }
        if (!g_RainFx_00796264) {
            return;
        }
    }

    // CAutoPed::pedSpace, and the floor triangles in it.
    const TriangleVector* triangles = &AT(TriangleVector, AT(void*, g_Player_00789490, 0xF58), 0x28);
    uint32_t numTriangles = TriangleCount(triangles);
    for (uint32_t i = 0; i < numSplashes; i++) {
        if (numTriangles == 0) {
            continue;
        }
        uint32_t index = (uint32_t)Random_00401000() % numTriangles;
        if (index >= TriangleCount(triangles)) {
            _invalid_parameter_noinfo_00618954();
        }
        const PedSpaceTriangle_t* triangle = &triangles->begin[index];

        // A weighted mean of the corners. The original does not guard against three zero weights.
        int32_t weight0 = Random_00401000() & 0xFF;
        int32_t weight1 = Random_00401000() & 0xFF;
        int32_t weight2 = Random_00401000() & 0xFF;
        float total = (float)(weight2 + weight1 + weight0);
        float share0 = (float)weight0 / total;
        float share1 = (float)weight1 / total;
        float share2 = (float)weight2 / total;

        Vec4 part2 = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&part2, triangle->v2, share2);
        Vec4 part1 = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&part1, triangle->v1, share1);
        Vec4 part0 = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&part0, triangle->v0, share0);
        Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&sum, &part0, &part1);
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&position, &sum, &part2);
        position.y = (float)(position.y + (double)0.05f);
        FxSystem_t_AddParticle_0057C920(g_RainFx_00796264, &position, nullptr, 0.0f, &g_SplashMultipliers_00796864, 0);
    }
}

// Starts a drop around the point 6 units in front of the camera. It starts above that point by 10
// units plus the point's own height over the player, so a high camera gets its drops from higher up.
static void RespawnRainDrop(RainDrop_t* drop, const Vec4* cameraPosition, const Vec4* cameraForward)
{
    Vec4 ahead = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&ahead, cameraForward, 12.0f);
    Vec4 halfWay = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&halfWay, &ahead, 0.5f);
    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&centre, cameraPosition, &halfWay);
    float playerY = FrameRow(ClumpFrame(g_Player_00789490->clump), 3)->y;
    RainDrop_t_Spawn_005F5AC0(drop, &centre, (float)((double)centre.y - playerY + 10.0));
}

// Moves and draws the rain drops around the camera, and starts new ones for those that ended.
// @fn 0x005F7060 void()
extern "C" void CWeather_t_RenderRain_005F7060()
{
    int32_t rainAlpha = (int32_t)(g_RainAmount_007960D0 * 255.0);
    if (rainAlpha == 0) {
        return;
    }

    Vec4 cameraPosition = *FrameRow(g_Camera_00789488->frame, 3);
    Vec4 cameraForward = *FrameRow(g_Camera_00789488->frame, 2);
    bool statesPushed = false;
    g_ImPrimitive_0079D10C = 1;
    CIm_t_SetTexture3D_00608A80(g_RainTexture_0075BF98, nullptr, 0);

    for (int32_t i = 0; i < MAX_RAIN_DROPS; i++) {
        RainDrop_t* drop = &g_RainDrops_00796270[i];
        if (drop->startTime == 0) {
            if (g_RainAmount_007960D0 != 0.0f) {
                RespawnRainDrop(drop, &cameraPosition, &cameraForward);
            }
            continue;
        }

        float age = (float)((g_GameTimeMs_006ECE6C - drop->startTime) * 0.0009765625);  // about seconds
        if (drop->lifetime < age) {
            drop->startTime = 0;
            continue;
        }

        if (!statesPushed) {
            statesPushed = true;
            PushBlendState_006094C0();
            SetBlendFunc_00609480(2, 2);
            PushSetRenderState_00609600(0x8, 0);
            PushSetRenderState_00609600(0xC, 1);
            PushSetRenderState_00609600(0x15, 0);
            PushSetRenderState_00609600(0x29, 1);
        }

        // Fades in and out over half a second.
        int32_t alpha = rainAlpha;
        if (age < 0.5f) {
            alpha = (int32_t)((double)age * rainAlpha * 2.0);
        } else if (drop->lifetime - 0.5 < age) {
            alpha = (int32_t)(((double)drop->lifetime - age) * rainAlpha * 2.0);
        }

        Matrix lean = {};
        lean.m[3][3] = 1.0f;
        float angle = AT(float, drop, 0x38);  // degrees
        Matrix_SetRotateAxisAngle_0057E440(&lean, &cameraForward, -angle);
        Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_RotateBy_00580390(&velocity, drop->velocity, &lean);
        Vec4 fallen = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&fallen, &velocity, age);
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&position, drop->position, &fallen);
        float* current = drop->unkVector20;  // where the drop is now
        current[0] = position.x;
        current[1] = position.y;
        current[2] = position.z;
        current[3] = position.w;

        Vec4 fromCamera = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&fromCamera, current, &cameraPosition);
        float distance = Vec3_Length_0060DA40(&fromCamera);
        if (Vec3_Dot_0060D8E0(&fromCamera, &cameraForward) < 0.0f) {  // behind the camera
            RespawnRainDrop(drop, &cameraPosition, &cameraForward);
        }
        // Still drawn at the old place, but with the angle of the new drop.
        CWeather_t_RenderRainStreak_005F6800({current[0], current[1], current[2], current[3]}, AT(float, drop, 0x38),
                                             alpha, distance);
    }

    CIm_t_Flush3D_00608AD0();
    if (statesPushed) {
        PopBlendState_006094F0();
        PopAllRenderStates_006095E0();
    }
}

static bool IsInRainBox(const Vec4& p)
{
    const Vec3& min = g_RainVolumeMin_006D8DEC;
    const Vec3& max = g_RainVolumeMax_006D8DF8;
    return min.x < p.x && max.x > p.x && min.y < p.y && max.y > p.y && min.z < p.z && max.z > p.z;
}

// Changes how much the player is under cover if he is in the level's rain volume: a box that sets
// it to 1 or 0, or a sphere that limits it to 0 in the middle up to 1 at the edge.
// @fn 0x005F7600 void(s0)
extern "C" void CWeather_t_ApplyRainVolumeOverride_005F7600(float* amount)
{
    Vec4 player = *FrameRow(ClumpFrame(g_Player_00789490->clump), 3);
    if (g_RainVolumeLevel_006D8DE8 != g_LevelNumber_006ECBA0) {
        return;
    }

    switch (g_RainVolumeKind_006D8DE9) {
    case RAIN_VOLUME_COVERED_BOX:
        if (IsInRainBox(player)) {
            *amount = 1.0f;
        }
        break;
    case RAIN_VOLUME_OPEN_BOX:
        if (IsInRainBox(player)) {
            *amount = 0.0f;
        }
        break;
    case RAIN_VOLUME_OPEN_SPHERE: {
        Vec4 centre = {g_RainVolumeMin_006D8DEC.x, g_RainVolumeMin_006D8DEC.y, g_RainVolumeMin_006D8DEC.z, 0.0f};
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &player, &centre);
        float distance = Vec3_Length_0060DA40(&offset);
        float radius = g_RainVolumeRadius_006D8E04;
        if (radius > distance) {
            float limit = (float)(1.0 - ((double)radius - distance) / radius);
            *amount = limit > *amount ? *amount : limit;
        }
        break;
    }
    }
}

// ---- Jitter effect --------------------------------------------------------------------------------

// Read again after every virtual call, as in the original.
static const CollectableEffect_t* EffectOf(const JitterEffect_t* self)
{
    return (const CollectableEffect_t*)self->effect;
}

static CEntity* EntityOf(const JitterEffect_t* self)
{
    return (CEntity*)self->entity;
}

static uint32_t& EntityRenderFlags(CEntity* entity)
{
    return AT(uint32_t, entity, 0xFC);  // 1: use the tint, 2 (?)
}

static Vec4* EntityTint(CEntity* entity)
{
    return &AT(Vec4, entity, 0x100);
}

// Draws the entity, tinted by the effect's colour and at a random opacity, and then its ghosts:
// the same entity again with a random opacity, offset on the screen and scale.
// @fn 0x005F7F20 void(ecx)
extern "C" void JitterEffect_t_Render_005F7F20(JitterEffect_t* self)
{
    CEntity* const entity = (CEntity*)self->entity;
    self->active = 1;
    const uint8_t fade = (uint8_t)entity->fadeAlpha;
    // The ambient colour; the word at E0 after it is saved too.
    Vec4* const ambient = &AT(Vec4, entity, 0xD4);
    const Vec4 savedAmbient = *ambient;
    Matrix savedMatrix;
    Matrix_t_operatorAssign_004ADEE0(&savedMatrix, &ClumpFrame(entity->clump)->local);

    self->alpha = 0.0f;
    if (!EffectOf(self) || !EffectOf(self)->hideOriginal) {
        if (!EffectOf(self)) {
            self->alpha = 1.0f;
        } else {
            self->alpha = FloatRange_t_GetRandom_004DF8C0(EffectOf(self)->originalAlpha);
            float opacity = FloatRange_t_GetRandom_004DF8C0(EffectOf(self)->originalAlpha);
            EntityOf(self)->fadeAlpha = (uint8_t)(int32_t)((double)opacity * fade);
        }

        // Mostly grey, now and then up to a sixteenth of the effect's colour.
        float random = (float)(RandomFloat_00401040() * 0.5);
        float strength = (float)((double)random * random * random * random);
        const Vec4* colour = (const Vec4*)self->colour;
        Vec4* tint = EntityTint(EntityOf(self));
        float rest = (float)(1.0 - strength);
        tint->w = (float)((double)colour->w * strength + rest);
        double grey = rest * 0.5;
        tint->x = (float)((double)colour->x * strength + grey);
        tint->y = (float)((double)colour->y * strength + grey);
        tint->z = (float)((double)colour->z * strength + grey);

        if (!EffectOf(self) || !EffectOf(self)->light) {
            EntityRenderFlags(EntityOf(self)) |= 3;
        }
        CallThis<void>(VFUNC(EntityOf(self), 0x30), EntityOf(self));  // Render
        if (!EffectOf(self) || !EffectOf(self)->light) {
            EntityRenderFlags(EntityOf(self)) &= ~3u;
        }
        EntityOf(self)->fadeAlpha = fade;
    }

    if (EffectOf(self) && EffectOf(self)->ghosts > 0 && !(EntityOf(self)->flags & ENTITY_REMOVED) &&
        (EntityOf(self)->flags & ENTITY_VISIBLE_MASK)) {
        const Vec4 cameraRight = *FrameRow(g_Camera_00789488->frame, 0);
        const Vec4 cameraUp = *FrameRow(g_Camera_00789488->frame, 1);
        for (int32_t i = 0; i < EffectOf(self)->ghosts; i++) {
            GhostJitter jitter = {};
            CollectableEffect_t_GetRandomJitter_004DF900(EffectOf(self), &jitter.alpha);
            EntityOf(self)->fadeAlpha = (uint8_t)(int32_t)((double)jitter.alpha * fade);
            self->alpha = (float)((1.0 - self->alpha) * jitter.alpha + self->alpha);

            float* position = ClumpFrame(EntityOf(self)->clump)->local.m[3];
            Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&right, &cameraRight, jitter.x);
            Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&up, &cameraUp, jitter.y);
            Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&offset, &up, &right);
            Vec3_Sub_0060D830(position, position, &offset);
            Matrix_Scale_0057F5B0(&ClumpFrame(EntityOf(self)->clump)->local, &jitter.scale);
            Frame_t_MarkDirty_005C0820(ClumpFrame(EntityOf(self)->clump));
            CallThis<void>(VFUNC(EntityOf(self), 0x50), EntityOf(self), (int32_t)0);

            if (!EffectOf(self)->light) {
                const Vec4 white = {1.0f, 1.0f, 1.0f, 1.0f};
                Vec4* tint = EntityTint(EntityOf(self));
                float t = RandomFloat_00401040();
                LerpVec4_005F7E10((const Vec4*)self->colour, &white, t, tint);
                EntityRenderFlags(EntityOf(self)) |= 1;
            }
            CallThis<void>(VFUNC(EntityOf(self), 0x30), EntityOf(self));  // Render
            if (!EffectOf(self)->light) {
                EntityRenderFlags(EntityOf(self)) &= ~1u;
            }

            *ambient = savedAmbient;
            EntityOf(self)->fadeAlpha = fade;
            Matrix_t_operatorAssign_004ADEE0(&ClumpFrame(EntityOf(self)->clump)->local, &savedMatrix);
        }
        Frame_t_MarkDirty_005C0820(ClumpFrame(EntityOf(self)->clump));
        CallThis<void>(VFUNC(EntityOf(self), 0x50), EntityOf(self), (int32_t)0);
    }

    self->active = 0;
    if (self->alpha > 1.0f) {
        self->alpha = 1.0f;
    }
}
