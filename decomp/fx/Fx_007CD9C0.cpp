// Particle effect blueprints, emitters and infos, plus the blood effects that use them.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BloodSplatConfig_t.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CollectableEffect_t.h"
#include "mh2/classes/ExecutionBloodFx_t.h"
#include "mh2/classes/FxEmissionInfo_t.h"
#include "mh2/classes/FxEmitterBP_c.h"
#include "mh2/classes/FxEmitter_c.h"
#include "mh2/classes/FxInfoManager_t.h"
#include "mh2/classes/FxInfo_c.h"
#include "mh2/classes/FxInterpInfo255_c.h"
#include "mh2/classes/FxInterpInfo32_c.h"
#include "mh2/classes/FxInterpInfoFloat_c.h"
#include "mh2/classes/FxInterpInfoU255_c.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxParticle_t.h"
#include "mh2/classes/FxPrimBP_c.h"
#include "mh2/classes/FxPrim_c.h"
#include "mh2/classes/FxRenderInfo_t.h"
#include "mh2/classes/FxSystemBP_t.h"

// The common shape of the info classes: the info itself, then its keys (at 8).
struct FxInfoWithFloatKeys : FxInfo_c {
    FxInterpInfoFloat_c keys;
};
MH2_SIZE(FxInfoWithFloatKeys, 0x1C);

struct FxInfoWithU255Keys : FxInfo_c {
    FxInterpInfoU255_c keys;
};
MH2_SIZE(FxInfoWithU255Keys, 0x1C);

struct FxInfoWith32Keys : FxInfo_c {
    FxInterpInfo32_c keys;
};
MH2_SIZE(FxInfoWith32Keys, 0x1C);

struct FxInfoWith255Keys : FxInfo_c {
    FxInterpInfo255_c keys;
};
MH2_SIZE(FxInfoWith255Keys, 0x1C);

// What the movement infos change; the particle's position and velocity are copied in and out.
struct FxMovementInfo {
    float position[4];
    Vec3 velocity;
    float velocityW;
};
MH2_SIZE(FxMovementInfo, 0x20);

// Room for the channels of any info.
enum { MAX_CHANNELS = 16 };

// Argument of the compiler-made deleting destructors.
enum { DELETE_FREE_MEMORY = 1, DELETE_ARRAY = 2 };

// Bits and values of FxInfo_c::type.
enum { FXINFO_RENDER = 0x4000, FXINFO_ANIM_TEXTURE = 0x4080 };

// Byte offsets in the info classes' vtable.
enum { VT_INFO_GET_VALUE = 0xC, VT_INFO_IS_CONSTANT = 0x10 };
// Byte offsets in the key classes' vtable.
enum { VT_KEYS_LOAD = 4, VT_KEYS_SLOT2 = 8 };

enum { STATE_DEPTH_TEST = 6, STATE_DEPTH_WRITE = 8, STATE_FOG = 21, STATE_CULL_MODE = 41 };
enum { CULL_NONE = 1, CULL_BACK = 2 };

extern "C" {
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x0048BF40 eax(ecx)
BloodSplatConfig_t* BloodSplatConfig_t_BloodSplatConfig_t_0048BF40(void* memory);
// @abi 0x004DF8C0 st0(ecx)
float FloatRange_t_GetRandom_004DF8C0(const float* range);
// @abi 0x0057DBB0 eax(s0,s1)
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
// @abi 0x005E6190 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b,s14,s15)
int32_t CDecals_t_Add_005E6190(const Vec4* position, const Vec4* direction, void* entity, float minSize,
                               float maxSize, float minAngle, float maxAngle, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, float depth, int32_t type, bool a14, float a15, float a16);
// @abi 0x005ECC60 void(ecx,s0)
void CDebris_t_SetEmitterPosition_005ECC60(CDebris_t* self, const float* values);
// @abi 0x005ECC90 void(ecx,s0:b)
void Sub_005ECC90(CDebris_t* self, uint8_t on);
// @abi 0x005EDCC0 void(ecx,s0)
void CDebris_t_Update_005EDCC0(CDebris_t* self, float seconds);
// @abi 0x005F4140 eax(s0)
int32_t CEffectManager_t_AddDebris_005F4140(CDebris_t* debris);
// @abi 0x00523FA0 eax(s0,s1,s2)
CDebris_t* CreateBloodEmitter_00523FA0(void* weapon, const Matrix* matrix, void* clump);
// @abi 0x0057AEB0 void(ecx)
void FxManager_t_Init_0057AEB0(FxManager_t* self);
// @abi 0x0057B230 void(ecx,s0)
void FxManager_t_LoadFxProject_0057B230(FxManager_t* self, const char* path);
// @abi 0x0060BFC0 eax(s0,s1)
word_t SetRenderState_0060BFC0(word_t state, word_t value);
// @abi 0x0057C7E0 void(ecx,s0)
void FxSystemBP_t_Render_0057C7E0(FxSystemBP_t* self, word_t camera);
// @abi 0x0057DA60 eax(s0,s1,s2)
word_t FxReadFile_0057DA60(word_t file, void* buffer, word_t size);
// @abi 0x0057C4F0 void(ecx,s0,s1)
void FxPrimBP_c_Load_0057C4F0(FxPrimBP_c* self, word_t file, word_t a2);
// @abi 0x0057C4C0 eax(ecx)
void* FxPrim_c_FxPrim_c_0057C4C0(FxPrim_c* self);
// @abi 0x0057C4E0 void(ecx)
void Sub_0057C4E0(FxPrim_c* self);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();
// @abi 0x00609AF0 void(s0,s1,s2)
void CIm_t_BeginTriangles3D_00609AF0(void* texture, const Matrix* matrix, word_t a3);
// @abi 0x00572F00 void(s0,s1,s2,s3,s4,s5)
void FxEmitterBP_c_RenderParticle_00572F00(FxParticle_t* particle, void* texture, const Matrix* cameraMatrix, float maxViewAngle,
                                           FxInfoManager_t* infos, FxRenderInfo_t* constantInfo);
// @abi 0x00574D00 void(ecx,s0,s1)
void FxEmitter_c_CreateParticles_00574D00(FxEmitter_c* self, float time, float deltaTime);
// @abi 0x00579B80 void(ecx,s0,s1)
void FxInterpInfo32_c_GetVal_00579B80(FxInterpInfo32_c* self, float* values, float time);
// @abi 0x005795E0 void(ecx,s0,s1)
void FxInterpInfoFloat_c_GetVal_005795E0(FxInterpInfoFloat_c* self, float* values, float time);
// @abi 0x00579A00 void(ecx,s0,s1)
void FxInterpInfoU255_c_GetVal_00579A00(FxInterpInfoU255_c* self, float* values, float time);
// @abi 0x00579D00 void(ecx,s0,s1)
void FxInterpInfo255_c_GetVal_00579D00(FxInterpInfo255_c* self, float* values, float time);
// @abi 0x00579B70 void(ecx)
void Sub_00579B70(FxInterpInfo32_c* self);
// @abi 0x005751C0 void(ecx)
void Sub_005751C0(FxInfo_c* self);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);

extern uint8_t vt_FxEmitter_c_00667AA8[];
extern uint8_t vt_FxInfo_c_00667AF4[];

extern BloodSplatConfig_t* g_BloodSplatConfig_0076DFBC;
extern float g_FrameTime_006ECE68;  // seconds
extern FxManager_t g_FxManager_0076BF38;
extern const Vec3* g_WindDirection_0076BF64;
extern const float* g_WindStrength_0076BF68;
}

// Returns the blood splat settings, creating them on first use.
// @fn 0x007CD9C0 eax()
extern "C" BloodSplatConfig_t* BloodSplatConfig_t_GetSingleton_007CD9C0()
{
    if (!g_BloodSplatConfig_0076DFBC) {
        void* memory = Mem_Alloc_00580ED0(0xCDBC);
        g_BloodSplatConfig_0076DFBC = memory ? BloodSplatConfig_t_BloodSplatConfig_t_0048BF40(memory) : nullptr;
    }
    return g_BloodSplatConfig_0076DFBC;
}

// Steps the last letter of a blood drop effect's name: '<' to 'L', then round again.
// @fn 0x004B3DD0 al(ecx)
extern "C" char NextBloodDropSuffix_004B3DD0(char* suffix)
{
    if (*suffix == 'L') {
        *suffix = '<';
    } else {
        *suffix = (char)(*suffix + 1);
    }
    return *suffix;
}

// Picks a random alpha, offset (x, y) and scale (x, y, z) for one ghost image.
// @fn 0x004DF900 void(ecx,s0)
extern "C" void CollectableEffect_t_GetRandomJitter_004DF900(const CollectableEffect_t* self, float* jitter)
{
    jitter[0] = FloatRange_t_GetRandom_004DF8C0(self->jitterAlpha);
    jitter[1] = FloatRange_t_GetRandom_004DF8C0(self->jitterX);
    jitter[2] = FloatRange_t_GetRandom_004DF8C0(self->jitterY);
    if (self->jitterScaleUniform) {
        float scale = FloatRange_t_GetRandom_004DF8C0(self->jitterScaleX);
        jitter[3] = scale;
        jitter[4] = scale;
        jitter[5] = scale;
    } else {
        jitter[3] = FloatRange_t_GetRandom_004DF8C0(self->jitterScaleX);
        jitter[4] = FloatRange_t_GetRandom_004DF8C0(self->jitterScaleY);
        jitter[5] = FloatRange_t_GetRandom_004DF8C0(self->jitterScaleZ);
    }
}

// A blood particle hit something: leaves a decal there, larger the faster it flew.
// @fn 0x00522E10 void(s0,s1)
extern "C" void BloodSpurtHitCallback_00522E10(const Vec3* velocity, const Vec4* position)
{
    float speed = Vec3_Length_0060DA40(velocity);
    if (8.0f < speed) {
        speed = 8.0f;
    }
    int32_t type = RandomIntInRange_0057DBB0(0, 3) + 9;
    float size = (float)((double)speed * 0.05f);
    // -1 means the default: full red, green and blue, and the decal type's own alpha and depth.
    CDecals_t_Add_005E6190(position, nullptr, nullptr, size, size, 0.0f, 0.0f, -1, -1, -1, -1, -1.0f, type, true, 1.0f, 90.0f);
}

// Moves the emitter along with the weapon and runs it for this frame.
// @fn 0x005240F0 void(ecx,s0)
extern "C" void ExecutionBloodFx_t_Update_005240F0(ExecutionBloodFx_t* self, const Matrix* matrix)
{
    if (!self->active || !self->emitter || !matrix) {
        return;
    }
    // The position row; the callee's name may be wrong, it only copies four floats to CDebris_t + 0xCC.
    CDebris_t_SetEmitterPosition_005ECC60((CDebris_t*)self->emitter, matrix->m[3]);
    float seconds = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    CDebris_t_Update_005EDCC0((CDebris_t*)self->emitter, seconds);
}

// Switches the emitter off and hands it to the effect manager.
// @fn 0x00524170 void(ecx)
extern "C" void ExecutionBloodFx_t_Stop_00524170(ExecutionBloodFx_t* self)
{
    if (!self->emitter || !self->active) {
        return;
    }
    Sub_005ECC90((CDebris_t*)self->emitter, 0);
    if (CEffectManager_t_AddDebris_005F4140((CDebris_t*)self->emitter)) {
        self->active = false;
    }
}

// @fn 0x005241A0 void(ecx,s0,s1,s2)
extern "C" void ExecutionBloodFx_t_Start_005241A0(ExecutionBloodFx_t* self, void* weapon, const Matrix* matrix, void* clump)
{
    if (self->active) {
        return;
    }
    CDebris_t* emitter = CreateBloodEmitter_00523FA0(weapon, matrix, clump);
    self->emitter = emitter;
    if (emitter) {
        self->active = true;
        Sub_005ECC90(emitter, 1);
    }
}

// @fn 0x00572B40 eax(s0)
extern "C" int32_t Fx_t_Init_00572B40(const char* projectPath)
{
    FxManager_t_Init_0057AEB0(&g_FxManager_0076BF38);
    FxManager_t_LoadFxProject_0057B230(&g_FxManager_0076BF38, projectPath);
    return 1;
}

// Draws the particles of every effect blueprint.
// @fn 0x00572BA0 void(s0)
extern "C" void Fx_t_Render_00572BA0(word_t camera)
{
    SetRenderState_0060BFC0(STATE_DEPTH_TEST, 1);
    SetRenderState_0060BFC0(STATE_DEPTH_WRITE, 0);
    SetRenderState_0060BFC0(STATE_FOG, 0);
    SetRenderState_0060BFC0(STATE_CULL_MODE, CULL_NONE);

    for (FxSystemBP_t* blueprint = (FxSystemBP_t*)g_FxManager_0076BF38.blueprintsHead; blueprint; blueprint = blueprint->next) {
        FxSystemBP_t_Render_0057C7E0(blueprint, camera);
    }

    SetRenderState_0060BFC0(STATE_DEPTH_WRITE, 1);
    SetRenderState_0060BFC0(STATE_DEPTH_TEST, 1);
    SetRenderState_0060BFC0(STATE_FOG, 1);
    SetRenderState_0060BFC0(STATE_CULL_MODE, CULL_BACK);
}

// @fn 0x00572BE0 eax(ecx,s0,s1)
extern "C" int32_t FxEmitterBP_c_Load_00572BE0(FxEmitterBP_c* self, word_t file, word_t a2)
{
    int32_t ignored;  // the first word of the block is read and not used
    FxReadFile_0057DA60(file, &ignored, 4);
    FxReadFile_0057DA60(file, &self->lodStart, 2);
    FxReadFile_0057DA60(file, &self->lodEnd, 2);
    FxPrimBP_c_Load_0057C4F0(self, file, a2);
    return 1;
}

// @fn 0x00572C30 eax(ecx,s0)
extern "C" int32_t FxPrimBP_c_HasInfoType_00572C30(const FxPrimBP_c* self, int32_t type)
{
    for (int32_t i = 0; i < self->infoManager.numInfos; i++) {
        if ((int16_t)self->infoManager.infos[i]->type == type) {
            return 1;
        }
    }
    return 0;
}

// @fn 0x00572E40 eax()
extern "C" FxEmitter_c* FxEmitterBP_c_CreateInstance_00572E40()
{
    FxEmitter_c* emitter = (FxEmitter_c*)Mem_Alloc_00580ED0(0x14);
    if (!emitter) {
        return nullptr;
    }
    FxPrim_c_FxPrim_c_0057C4C0(emitter);
    emitter->vtable = (void**)vt_FxEmitter_c_00667AA8;
    return emitter;
}

// @fn 0x00572E70 eax(ecx,s0:b)
extern "C" FxEmitter_c* FxEmitter_c_ScalarDeletingDtor_00572E70(FxEmitter_c* self, uint8_t flags)
{
    Sub_0057C4E0(self);
    if (flags & DELETE_FREE_MEMORY) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Draws particles that share a texture; starts a new triangle batch if the texture changes.
// Particles more than maxViewAngle degrees off the camera's direction are left out by the callee.
// @fn 0x00573A30 void(s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" void FxEmitterBP_c_RenderParticleBatch_00573A30(void* texture, void** currentTexture, FxParticle_t** particles, int32_t count,
                                                           const Matrix* cameraMatrix, float maxViewAngle, FxInfoManager_t* infos,
                                                           FxRenderInfo_t* constantInfo)
{
    if (texture != *currentTexture) {
        if (*currentTexture) {
            CIm_t_Flush3D_00608AD0();
        }
        *currentTexture = texture;
        CIm_t_BeginTriangles3D_00609AF0(texture, nullptr, 0);
    }
    FxParticle_t** end = particles + count;
    for (; particles != end; particles++) {
        FxEmitterBP_c_RenderParticle_00572F00(*particles, texture, cameraMatrix, maxViewAngle, infos, constantInfo);
    }
}

// @fn 0x00575150 void(ecx,s0,s1)
extern "C" void FxEmitter_c_Update_00575150(FxEmitter_c* self, float time, float deltaTime)
{
    if (self->enabled) {
        FxEmitter_c_CreateParticles_00574D00(self, time, deltaTime);
    }
}

// Render infos, except the animated texture, which is handled on its own.
// @fn 0x00575190 eax(ecx)
extern "C" int32_t FxInfo_c_IsRenderInfo_00575190(const FxInfo_c* self)
{
    return (self->type & FXINFO_RENDER) && self->type != FXINFO_ANIM_TEXTURE;
}

// @fn 0x005751B0 eax(ecx)
extern "C" FxInfo_c* FxInfo_c_FxInfo_c_005751B0(FxInfo_c* self)
{
    self->vtable = (void**)vt_FxInfo_c_00667AF4;
    return self;
}

// @fn 0x005752B0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoManager_t_ProcessMovementInfo_005752B0(FxInfoManager_t* self, float time, float deltaTime, float length,
                                                             int32_t constantRate, FxMovementInfo* out)
{
    for (FxInfo_c** it = self->firstMovement; it != self->firstRender;) {
        FxInfo_c* info = *it++;
        CallThis<void>(VFUNC(info, VT_INFO_GET_VALUE), info, time, deltaTime, length, constantRate, out);
    }
}

// Applies the render infos that change over time; the constant ones are applied once per emitter.
// @fn 0x005753B0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoManager_t_ProcessRenderInfo_005753B0(FxInfoManager_t* self, float time, float deltaTime, float length,
                                                           int32_t constantRate, FxRenderInfo_t* out)
{
    for (FxInfo_c** it = self->firstRender; it != self->firstAnimTexture;) {
        FxInfo_c* info = *it++;
        if (!CallThis<int32_t>(VFUNC(info, VT_INFO_IS_CONSTANT), info)) {
            CallThis<void>(VFUNC(info, VT_INFO_GET_VALUE), info, time, deltaTime, length, constantRate, out);
        }
    }
}

// @fn 0x00575410 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoManager_t_ProcessAnimTexInfo_00575410(FxInfoManager_t* self, float time, float deltaTime, float length,
                                                            int32_t constantRate, FxRenderInfo_t* out)
{
    out->textureIndex = 1;
    if (self->firstAnimTexture != self->infos + self->numInfos) {
        FxInfo_c* info = *self->firstAnimTexture;
        CallThis<void>(VFUNC(info, VT_INFO_GET_VALUE), info, time, deltaTime, length, constantRate, out);
    }
}

// The GetValue functions below (vtable slot 3) read an info's keys at a time and store the result.
// The effect files have z up; y and z are swapped (and one negated) on the way.

// @fn 0x00575530 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoEmSize_c_GetValue_00575530(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                                 int32_t constantRate, FxEmissionInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);
    out->sizeRadius = values[0];
    out->sizeMin[0] = values[1];
    out->sizeMax[0] = values[2];
    out->sizeMin[1] = values[5];
    out->sizeMax[1] = values[6];
    out->sizeMin[2] = -values[3];
    out->sizeMax[2] = -values[4];
}

// @fn 0x00575590 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoEmSpeed_c_GetValue_00575590(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                                  int32_t constantRate, FxEmissionInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);
    out->speed = values[0];
    out->speedBias = values[1];
}

// @fn 0x005755C0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoEmDir_c_GetValue_005755C0(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                                int32_t constantRate, FxEmissionInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);
    out->direction[0] = values[0];
    out->direction[1] = values[2];
    out->direction[2] = -values[1];
}

// @fn 0x00575600 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoEmAngle_c_GetValue_00575600(FxInfoWithFloatKeys* self, float time, float deltaTime, float length,
                                                  int32_t constantRate, FxEmissionInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfoFloat_c_GetVal_005795E0(&self->keys, values, time);
    out->angleMin = values[0];
    out->angleMax = values[1];
}

// @fn 0x00575630 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoEmLife_c_GetValue_00575630(FxInfoWithU255Keys* self, float time, float deltaTime, float length,
                                                 int32_t constantRate, FxEmissionInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfoU255_c_GetVal_00579A00(&self->keys, values, time);
    out->life = values[0];
    out->lifeBias = values[1];
}

// @fn 0x00575660 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoEmPos_c_GetValue_00575660(FxInfoWithFloatKeys* self, float time, float deltaTime, float length,
                                                int32_t constantRate, FxEmissionInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfoFloat_c_GetVal_005795E0(&self->keys, values, time);
    out->position[0] = values[0];
    out->position[1] = values[2];
    out->position[2] = -values[1];
}

// @fn 0x005756A0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoForce_c_GetValue_005756A0(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                                int32_t constantRate, FxMovementInfo* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);
    out->velocity.x = (float)((double)values[0] * deltaTime + out->velocity.x);
    out->velocity.y = (float)((double)values[2] * deltaTime + out->velocity.y);
    out->velocity.z = (float)(out->velocity.z - (double)values[1] * deltaTime);
}

// @fn 0x005756F0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoFriction_c_GetValue_005756F0(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                                   int32_t constantRate, FxMovementInfo* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);
    float frames = (float)(deltaTime * 50.0);  // the friction is per 1/50 second
    float scale = (float)pow(values[0], frames);
    Vec3_Scale_0060D860(&out->velocity, &out->velocity, scale);
}

// @fn 0x00575760 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoWind_c_GetValue_00575760(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                               int32_t constantRate, FxMovementInfo* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);
    float strength = (float)((double)*g_WindStrength_0076BF68 * values[0] * deltaTime);
    out->velocity.x = (float)((double)g_WindDirection_0076BF64->x * strength + out->velocity.x);
    out->velocity.y = (float)((double)g_WindDirection_0076BF64->y * strength + out->velocity.y);
    out->velocity.z = (float)((double)g_WindDirection_0076BF64->z * strength + out->velocity.z);
}

// @fn 0x005757D0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoColour_c_GetValue_005757D0(FxInfoWithU255Keys* self, float time, float deltaTime, float length,
                                                 int32_t constantRate, FxRenderInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfoU255_c_GetVal_00579A00(&self->keys, values, time);
    for (int32_t i = 0; i < 4; i++) {
        out->colour[i] = (uint8_t)(int32_t)values[i];
    }
}

// @fn 0x005758A0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoSize_c_GetValue_005758A0(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                               int32_t constantRate, FxRenderInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);
    out->sizeX = values[0];
    out->sizeY = values[1];
}

// @fn 0x005758D0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoSpriteRect_c_GetValue_005758D0(FxInfoWith255Keys* self, float time, float deltaTime, float length,
                                                     int32_t constantRate, FxRenderInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo255_c_GetVal_00579D00(&self->keys, values, time);
    for (int32_t i = 0; i < 4; i++) {
        out->spriteRect[i] = values[i];
    }
}

// @fn 0x00575910 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoRotate_c_GetValue_00575910(FxInfoWithFloatKeys* self, float time, float deltaTime, float length,
                                                 int32_t constantRate, FxRenderInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfoFloat_c_GetVal_005795E0(&self->keys, values, time);
    out->hasRotation = 1;
    out->rotation += values[0];
}

// @fn 0x00575950 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoRotateOffset_c_GetValue_00575950(FxInfoWithFloatKeys* self, float time, float deltaTime, float length,
                                                       int32_t constantRate, FxRenderInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfoFloat_c_GetVal_005795E0(&self->keys, values, time);
    out->rotateOffset[0] = values[0];
    out->hasRotation = 1;
    out->rotateOffset[1] = values[1];
}

// @fn 0x00575990 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoTexCoords_c_GetValue_00575990(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                                    int32_t constantRate, FxRenderInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);
    out->hasTexCoords = 1;
    for (int32_t i = 0; i < 8; i++) {
        out->texCoords[i] = values[i];
    }
}

// @fn 0x005759F0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoDir_c_GetValue_005759F0(FxInfoWithFloatKeys* self, float time, float deltaTime, float length,
                                              int32_t constantRate, FxRenderInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfoFloat_c_GetVal_005795E0(&self->keys, values, time);
    out->direction[0] = values[0];
    out->direction[1] = values[2];
    out->hasDirection = 1;
    out->direction[2] = -values[1];
    if (Vec3_Length_0060DA40((const Vec3*)out->direction) < 0.001f) {
        out->useVelocityDirection = 1;
    }
}

// @fn 0x00575A70 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoAnimTexture_c_GetValue_00575A70(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                                      int32_t constantRate, FxRenderInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);
    out->textureIndex = (uint8_t)(int32_t)values[0];
}

// Passes the call on to the keys. Slot 2 is an empty function with one argument in the key classes
// seen, so what it was for is unknown.
// @fn 0x00575E50 void(ecx,s0)
extern "C" void FxInfo_c_ForwardInterpSlot2_00575E50(FxInfoWith32Keys* self, word_t a1)
{
    CallThis<void>(VFUNC(&self->keys, VT_KEYS_SLOT2), &self->keys, a1);
}

// @fn 0x00576650 void(ecx,s0)
extern "C" void FxInfo_c_Load_00576650(FxInfoWith32Keys* self, word_t file)
{
    CallThis<void>(VFUNC(&self->keys, VT_KEYS_LOAD), &self->keys, file);
}

// Destroys one info with int16 keys or an array of them; shared by all such classes.
// For an array the element count is stored just before it; returns the start of the memory.
// @fn 0x00578DD0 eax(ecx,s0:b)
extern "C" void* FxInfoInterp32VectorDeletingDtor_00578DD0(FxInfoWith32Keys* self, uint8_t flags)
{
    if (flags & DELETE_ARRAY) {
        int32_t* count = (int32_t*)self - 1;
        for (int32_t i = *count - 1; i >= 0; i--) {
            Sub_00579B70(&self[i].keys);
            Sub_005751C0(&self[i]);
        }
        if (flags & DELETE_FREE_MEMORY) {
            Mem_Free_00580EF0(count);
        }
        return count;
    }

    Sub_00579B70(&self->keys);
    Sub_005751C0(self);
    if (flags & DELETE_FREE_MEMORY) {
        Mem_Free_00580EF0(self);
    }
    return self;
}
