// Particle effects: loading emitter blueprints, starting systems, creating and drawing particles,
// and the glows (coronas).
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CollectableEffect_t.h"
#include "mh2/classes/FloatRange_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxEmitterBP_c.h"
#include "mh2/classes/FxEmitter_c.h"
#include "mh2/classes/FxInterpInfoFloat_c.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxParticle_t.h"
#include "mh2/classes/FxPrtMult_t.h"
#include "mh2/classes/FxRenderInfo_t.h"
#include "mh2/classes/FxSortEntry_t.h"
#include "mh2/classes/FxSphere_t.h"
#include "mh2/classes/FxSystemBP_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/ViewFrustum_t.h"

// The emission values as the emitters keep them (the same layout as in CreateBloodEmitter_00523FA0.cpp).
struct EmissionValues {
    float rate;
    float sizeRadius;
    Vec4 sizeMin;
    Vec4 sizeMax;
    float speed;
    float speedBias;
    Vec4 direction;
    float angleMin;
    float angleMax;
    float life;
    float lifeBias;
    Vec4 position;
};
MH2_SIZE(EmissionValues, 0x60);

enum { STATE_SOURCE_BLEND = 10, STATE_DEST_BLEND = 11, STATE_ALPHA_BLEND = 12 };

enum { MAX_PARTICLES = 8000 };
enum { NUM_EMITTER_TEXTURES = 4, PARTICLE_BATCH_SIZE = 64, TEXTURE_NAME_SIZE = 32 };

// FxInfo_c::type of the info that gives each particle a random place in a colour range.
enum { INFO_COLOUR_RANGE = 0x4100 };

enum { POOL_INT16 = 1 };  // index in FxManager_t::pools

enum { CHEAT_COMICAL_WEAPONS = 0x20 };  // also uses the effects and sounds whose names end in _X (?)

// Byte offsets in vtables.
enum { VT_PRIM_BP_CREATE_INSTANCE = 8, VT_PRIM_INIT = 4 };

extern "C" {
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x0053B390 void(ecx,s0)
void CIniFileHandler_ReadBool2_0053B390(CIniFileHandler* self, bool* result);
// @abi 0x004DF970 void(ecx,s0)
void FloatRange_t_Read_004DF970(FloatRange_t* self, CIniFileHandler* ini);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00401040 st0()
float RandomFloat_00401040();
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* out, const Matrix* a, const Matrix* b);

// @abi 0x0060BFC0 eax(s0,s1)
word_t SetRenderState_0060BFC0(word_t state, word_t value);
// @abi 0x00609CD0 void(s0,s1,s2,s3,s4,s5,s6,s7)
void CIm_t_DrawRotatedBillboard_00609CD0(const Vec4* position, float size, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                                         void* texture, Camera_t* camera);
// @abi 0x00609AF0 void(s0,s1,s2)
void CIm_t_BeginTriangles3D_00609AF0(void* texture, const Matrix* matrix, word_t a3);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();

// @abi 0x00572E90 eax(ecx)
void* FxRenderInfo_t_FxRenderInfo_t_00572E90(FxRenderInfo_t* self);
// @abi 0x00575300 void(ecx,s0,s1,s2,s3)
void FxInfoManager_t_ProcessConstRenderInfo_00575300(FxInfoManager_t* self, float deltaTime, float length, int32_t constantRate,
                                                     FxRenderInfo_t* out);
// @abi 0x00575410 void(ecx,s0,s1,s2,s3,s4)
void FxInfoManager_t_ProcessAnimTexInfo_00575410(FxInfoManager_t* self, float time, float deltaTime, float length, int32_t constantRate,
                                                 FxRenderInfo_t* out);
// @abi 0x005751F0 void(ecx,s0,s1,s2,s3,s4)
void FxInfoManager_t_ProcessEmissionInfo_005751F0(FxInfoManager_t* self, float time, float deltaTime, float length, int32_t constantRate,
                                                  EmissionValues* out);
// @abi 0x00572F00 void(s0,s1,s2,s3,s4,s5)
void FxEmitterBP_c_RenderParticle_00572F00(FxParticle_t* particle, void* texture, const Matrix* cameraMatrix, float maxViewAngle,
                                           FxInfoManager_t* infos, FxRenderInfo_t* constantInfo);
// @abi 0x00573A30 void(s0,s1,s2,s3,s4,s5,s6,s7)
void FxEmitterBP_c_RenderParticleBatch_00573A30(void* texture, void** currentTexture, FxParticle_t** particles, int32_t count,
                                                const Matrix* cameraMatrix, float maxViewAngle, FxInfoManager_t* infos,
                                                FxRenderInfo_t* constantInfo);
// @abi 0x0057C380 void(ecx,s0)
void FxPrimBP_c_GetMatrix_0057C380(FxPrimBP_c* self, Matrix* out);
// @abi 0x00572C30 eax(ecx,s0)
int32_t FxPrimBP_c_HasInfoType_00572C30(const FxPrimBP_c* self, int32_t type);
// @abi 0x0057DA90 eax(ecx)
void* FxPrtMult_t_FxPrtMult_t_0057DA90(FxPrtMult_t* self);
// @abi 0x004135F6 void(ecx,s0,s1,s2,s3,s4,s5)
void FxEmitter_c_CreateParticle_004135F6(FxEmitter_c* self, const EmissionValues* emission, Matrix* matrix, const Vec4* velocity,
                                         float deltaTime, const FxPrtMult_t* multipliers, int32_t isLocalSpace);

// @abi 0x0057A1E0 void(ecx,s0)
void List_t_AddItem_0057A1E0(void* list, void* item);
// @abi 0x0057A690 void(ecx,s0,s1)
void FxMemoryPool_t_Init_0057A690(FxMemoryPool_t* self, const char* typeName, const char* limitName);
// @abi 0x00579E50 eax(ecx,s0)
void* FxMemoryPool_t_AllocWords_00579E50(FxMemoryPool_t* self, int32_t count);
// @abi 0x0057A770 eax(ecx)
void* FxParticle_t_FxParticle_t_0057A770(FxParticle_t* self);
// @abi 0x0057DA60 eax(s0,s1,s2)
word_t FxReadFile_0057DA60(word_t file, void* buffer, word_t size);
// @abi 0x005CA6A0 eax(s0)
void* TextureDictionary_t_FindInCurrent_005CA6A0(const char* name);
// @abi 0x00579370 void(ecx,s0)
void FxInfoManager_t_Load_00579370(FxInfoManager_t* self, word_t file);
// @abi 0x0057CE40 eax(ecx)
void* FxSphere_t_FxSphere_t_0057CE40(FxSphere_t* self);
// @abi 0x0057A190 eax(s0)
uint32_t UppercaseCrc32_0057A190(const char* text);
// @abi 0x004B3DD0 al(ecx)
char NextBloodDropSuffix_004B3DD0(char* suffix);
// @abi 0x0042D540 void(s0,s1)
void cAudioManager_PlayBloodDrop_0042D540(const float* position, const char* sample);

extern int32_t g_ActiveCheats_0076BE40;
extern int32_t g_Paused_0078949C;
extern FxManager_t g_FxManager_0076BF38;
extern ViewFrustum_t g_ViewFrustum_0077D6B0;
extern int32_t g_FxBlendModes_006B2C64[];   // blend factor in the effect files -> SetRenderState value
extern float g_CoronaNearRange_006A3CEC;    // 3.4
extern float g_CoronaFarRange_006A3CF0;     // 10
extern void* g_CoronaTexture_0075BF24;
extern char g_BloodDropSuffix_006955CC;
}

// Reads one "collectableeffect" record of levelsetup.ini: how the picture of a collectable shakes and fades.
// @fn 0x004DF9B0 al(ecx,s0)
extern "C" bool CollectableEffect_t_LoadRecord_004DF9B0(CollectableEffect_t* self, CIniFileHandler* ini)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, 0x100);
    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        if (key.length == 0 || String_t_Equals_005FDA80(&key, "#")) {
            continue;
        }
        if (String_t_Equals_005FDA80(&key, "PROBABILITY")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &self->probability);
        } else if (String_t_Equals_005FDA80(&key, "GHOSTS")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &self->ghosts);
        } else if (String_t_Equals_005FDA80(&key, "DURATION")) {
            FloatRange_t_Read_004DF970((FloatRange_t*)self->duration, ini);
        } else if (String_t_Equals_005FDA80(&key, "JITTER_ALPHA")) {
            FloatRange_t_Read_004DF970((FloatRange_t*)self->jitterAlpha, ini);
        } else if (String_t_Equals_005FDA80(&key, "JITTER_X")) {
            FloatRange_t_Read_004DF970((FloatRange_t*)self->jitterX, ini);
        } else if (String_t_Equals_005FDA80(&key, "JITTER_Y")) {
            FloatRange_t_Read_004DF970((FloatRange_t*)self->jitterY, ini);
        } else if (String_t_Equals_005FDA80(&key, "JITTER_SCALE_UNIFORM")) {
            CIniFileHandler_ReadBool2_0053B390(ini, &self->jitterScaleUniform);
        } else if (String_t_Equals_005FDA80(&key, "JITTER_SCALE_X")) {
            FloatRange_t_Read_004DF970((FloatRange_t*)self->jitterScaleX, ini);
        } else if (String_t_Equals_005FDA80(&key, "JITTER_SCALE_Y")) {
            FloatRange_t_Read_004DF970((FloatRange_t*)self->jitterScaleY, ini);
        } else if (String_t_Equals_005FDA80(&key, "JITTER_SCALE_Z")) {
            FloatRange_t_Read_004DF970((FloatRange_t*)self->jitterScaleZ, ini);
        } else if (String_t_Equals_005FDA80(&key, "HIDE_ORIGINAL")) {
            CIniFileHandler_ReadBool2_0053B390(ini, &self->hideOriginal);
        } else if (String_t_Equals_005FDA80(&key, "ORIGINAL_ALPHA")) {
            FloatRange_t_Read_004DF970((FloatRange_t*)self->originalAlpha, ini);
        } else if (String_t_Equals_005FDA80(&key, "LIGHT")) {
            CIniFileHandler_ReadBool2_0053B390(ini, &self->light);
        } else {
            // The message is built but never shown. A long key overruns the buffer, as in the original.
            char message[108];
            sprintf(message, "%s is not a valid entry in record: collectableeffect (levelsetup.ini)\n", key.text);
        }
    }
    String_t_Dtor_005FDB40(&key);
    return true;
}

// ---------------------------------------------------------------- coronas

// scaled = original * fraction / range, but never brighter than the original; faint channels become 0.
static void FadeCoronaColour(Vec4* scaled, const Vec4* original, float fraction, float range)
{
    *scaled = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(scaled, original, fraction);
    Vec4 divided = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&divided, scaled, (float)(1.0 / range));

    scaled->x = original->x < divided.x ? original->x : divided.x;
    scaled->y = original->y < divided.y ? original->y : divided.y;
    scaled->z = original->z < divided.z ? original->z : divided.z;
    if (scaled->x < 1.0f) {
        scaled->x = 0.0f;
    }
    if (scaled->y < 1.0f) {
        scaled->y = 0.0f;
    }
    if (scaled->z < 1.0f) {
        scaled->z = 0.0f;
    }
}

// Draws a glow facing the camera. It fades out closer than 4 units and further than 40, and flickers
// unless the game is paused.
// @fn 0x00541540 void(s0:4,s4,s5,s6,s7,s8)
extern "C" void DrawCorona_00541540(Vec4 position, float size, int32_t red, int32_t green, int32_t blue, float distance)
{
    const float FADE_NEAR = 4.0f;
    const float FADE_FAR = 40.0f;

    Vec4 colour = {(float)red, (float)green, (float)blue, 0.0f};
    if (distance < FADE_NEAR || distance > FADE_FAR) {
        float range;
        float beyond;
        if (distance < FADE_NEAR) {
            range = g_CoronaNearRange_006A3CEC;
            beyond = (float)((double)FADE_NEAR - distance);
        } else {
            range = g_CoronaFarRange_006A3CF0;
            beyond = (float)((double)distance - FADE_FAR);
        }
        Vec4 faded;
        FadeCoronaColour(&faded, &colour, (float)((double)range - beyond), range);
        red = (int32_t)faded.x;
        green = (int32_t)faded.y;
        blue = (int32_t)faded.z;
    }

    if (red == 0 && green == 0 && blue == 0) {
        return;
    }
    int32_t alpha = 80;
    if (!g_Paused_0078949C) {
        alpha = (int32_t)(RandomFloat_00401040() * 60.0 + 50.0);
    }
    CIm_t_DrawRotatedBillboard_00609CD0(&position, size, red, green, blue, alpha, g_CoronaTexture_0075BF24, nullptr);
}

// ---------------------------------------------------------------- emitters

// The render info's constructor (00572E90), which the compiler put inline in the function below.
static void ConstructRenderInfo(FxRenderInfo_t* info)
{
    info->flatMatrix = {};
    info->flatMatrix.m[3][3] = 1.0f;
    info->direction[0] = 0.0f;
    info->direction[1] = 0.0f;
    info->direction[2] = 0.0f;
    AT(float, info, 0xA8) = 0.0f;  // the direction's fourth component
}

// Draws the emitter's particles. If it has no animated texture info they are drawn in batches of 64 for
// each of the four textures; if it has one, all are drawn one by one with the first texture. That looks
// the wrong way round, but it is what the original does.
// @fn 0x00573AA0 void(ecx,s0)
extern "C" void FxEmitterBP_c_Render_00573AA0(FxEmitterBP_c* self, Camera_t* camera)
{
    if (self->numParticles == 0) {
        return;
    }

    SetRenderState_0060BFC0(STATE_ALPHA_BLEND, self->alphaOn);
    if (self->alphaOn) {
        SetRenderState_0060BFC0(STATE_SOURCE_BLEND, g_FxBlendModes_006B2C64[(int8_t)self->srcBlend]);
        SetRenderState_0060BFC0(STATE_DEST_BLEND, g_FxBlendModes_006B2C64[(int8_t)self->dstBlend]);
    } else {
        SetRenderState_0060BFC0(STATE_SOURCE_BLEND, g_FxBlendModes_006B2C64[1]);
        SetRenderState_0060BFC0(STATE_DEST_BLEND, g_FxBlendModes_006B2C64[0]);
    }

    const Matrix* cameraMatrix = &((Frame_t*)camera->frame)->local;
    void* currentTexture = nullptr;
    float maxViewAngle = g_ViewFrustum_0077D6B0.fovY;
    if (maxViewAngle < g_ViewFrustum_0077D6B0.fovX) {
        maxViewAngle = g_ViewFrustum_0077D6B0.fovX;
    }

    FxInfoManager_t* infos = &self->infoManager;
    FxRenderInfo_t constantInfo;
    FxRenderInfo_t_FxRenderInfo_t_00572E90(&constantInfo);
    FxInfoManager_t_ProcessConstRenderInfo_00575300(infos, 0.0f, 0.0f, 0, &constantInfo);

    if (infos->firstAnimTexture != infos->infos + infos->numInfos) {
        void* texture = self->textures[0];
        if (!texture) {
            return;
        }
        CIm_t_BeginTriangles3D_00609AF0(texture, nullptr, 0);
        for (FxParticle_t* particle = self->particlesHead; particle; particle = particle->next) {
            FxEmitterBP_c_RenderParticle_00572F00(particle, texture, cameraMatrix, maxViewAngle, infos, &constantInfo);
        }
        CIm_t_Flush3D_00608AD0();
        return;
    }

    FxParticle_t* batches[NUM_EMITTER_TEXTURES][PARTICLE_BATCH_SIZE];
    int32_t counts[NUM_EMITTER_TEXTURES] = {0, 0, 0, 0};
    for (FxParticle_t* particle = self->particlesHead; particle; particle = particle->next) {
        FxRenderInfo_t info;
        info.textureIndex = 1;
        ConstructRenderInfo(&info);
        float ageFraction = 0.0f;
        if (particle->lifetime != 0.0f) {
            ageFraction = (float)((double)particle->age / particle->lifetime);
        }
        FxInfoManager_t_ProcessAnimTexInfo_00575410(infos, ageFraction, 0.0f, 0.0f, 0, &info);

        int32_t texture = (int8_t)info.textureIndex - 1;
        int32_t count = counts[texture];
        batches[texture][count++] = particle;
        if (count == PARTICLE_BATCH_SIZE) {
            FxEmitterBP_c_RenderParticleBatch_00573A30(self->textures[texture], &currentTexture, batches[texture], PARTICLE_BATCH_SIZE,
                                                       cameraMatrix, maxViewAngle, infos, &constantInfo);
            count = 0;
        }
        counts[texture] = count;
    }
    for (int32_t texture = 0; texture < NUM_EMITTER_TEXTURES; texture++) {
        if (counts[texture] != 0) {
            FxEmitterBP_c_RenderParticleBatch_00573A30(self->textures[texture], &currentTexture, batches[texture], counts[texture],
                                                       cameraMatrix, maxViewAngle, infos, &constantInfo);
        }
    }
    if (currentTexture) {
        CIm_t_Flush3D_00608AD0();
    }
}

// 0 to just under 1 in steps of 0.0001.
static float RandomFraction()
{
    return (float)((uint32_t)Random_00401000() % 10000 * (double)0.0001f + 0.0);
}

// Emits the particles due since the last update. The rate drops from full at the blueprint's lodStart
// distance from the camera to nothing at lodEnd; the fraction of a particle left over is kept.
// @fn 0x00574D00 void(ecx,s0,s1)
extern "C" void FxEmitter_c_CreateParticles_00574D00(FxEmitter_c* self, float time, float deltaTime)
{
    EmissionValues emission;
    emission.sizeMin = {0.0f, 0.0f, 0.0f, 0.0f};
    emission.sizeMax = {0.0f, 0.0f, 0.0f, 0.0f};
    emission.direction = {0.0f, 0.0f, 0.0f, 0.0f};
    emission.position = {0.0f, 0.0f, 0.0f, 0.0f};
    FxInfoManager_t_ProcessEmissionInfo_005751F0(&self->blueprint->infoManager, time, deltaTime, self->system->blueprint->length,
                                                 self->system->useConstTime, &emission);

    FxSystem_t* system = self->system;
    const FxEmitterBP_c* blueprint = (const FxEmitterBP_c*)self->blueprint;
    float rateMult = (float)(system->rateMult / 1000.0);
    float lodStart = (float)(blueprint->lodStart * (1.0 / 256.0));
    float lodEnd = (float)(blueprint->lodEnd * (1.0 / 256.0));
    float lodFactor;
    if (lodStart > system->cameraDistance) {
        lodFactor = 1.0f;
    } else if (lodEnd < system->cameraDistance) {
        lodFactor = 0.0f;
    } else {
        lodFactor = (float)(1.0 - ((double)system->cameraDistance - lodStart) / ((double)lodEnd - lodStart));
    }

    float numDue = (float)((double)emission.rate * lodFactor * rateMult + self->emissionCounter);
    self->emissionCounter = numDue;
    if (numDue < 1.0f) {
        return;
    }

    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    Matrix systemMatrix = {};
    systemMatrix.m[3][3] = 1.0f;
    if (system->parentMatrix) {
        Matrix_Multiply_00403418(&systemMatrix, &system->localMatrix, system->parentMatrix);
    } else {
        Matrix_t_operatorAssign_004ADEE0(&systemMatrix, &system->localMatrix);
    }
    Matrix emitterMatrix = {};
    emitterMatrix.m[3][3] = 1.0f;
    FxPrimBP_c_GetMatrix_0057C380(self->blueprint, &emitterMatrix);
    Matrix_Multiply_00403418(&matrix, &emitterMatrix, &systemMatrix);

    for (int32_t i = 0; i < (int32_t)self->emissionCounter; i++) {
        FxPrtMult_t multipliers;
        if (FxPrimBP_c_HasInfoType_00572C30(self->blueprint, INFO_COLOUR_RANGE)) {
            FxPrtMult_t_FxPrtMult_t_0057DA90(&multipliers);
            multipliers.red = RandomFraction();
            multipliers.green = RandomFraction();
            multipliers.blue = RandomFraction();
        } else {
            FxPrtMult_t_FxPrtMult_t_0057DA90(&multipliers);
        }
        int32_t isLocalSpace = (self->system->flags & 1) ? -1 : 0;
        FxEmitter_c_CreateParticle_004135F6(self, &emission, &matrix, nullptr, deltaTime, &multipliers, isLocalSpace);
    }
    self->emissionCounter = (float)((double)self->emissionCounter - (int32_t)self->emissionCounter);
}

// ---------------------------------------------------------------- interpolated keys

// The area under one channel's curve from (time - deltaTime) to time. The value before the first key is
// not defined (the original reads the key before it); after the last key the last value holds.
// @fn 0x005796F0 st0(ecx,s0,s1,s2)
extern "C" float FxInterpInfoFloat_c_GetValIntegrated_005796F0(FxInterpInfoFloat_c* self, int32_t channel, float time, float deltaTime)
{
    const double TIME_SCALE = 1.0 / 256.0;

    if (self->numKeys == 1) {
        return (float)((double)self->values[channel][0] * deltaTime);
    }

    float start = (float)((double)time - deltaTime);
    if (start < 0.0f) {
        start = 0.0f;
    }

    // The value at the start of the interval.
    float value = 0.0f;
    int32_t numKeys = self->numKeys;
    int32_t key = 0;
    for (; key < numKeys; key++) {
        float keyTime = (float)(self->times[key] * TIME_SCALE);
        if (keyTime > start) {
            float previousTime = (float)(self->times[key - 1] * TIME_SCALE);
            double span = (double)keyTime - previousTime;
            float fraction = 0.0f;
            if (span != 0.0) {
                fraction = (float)(((double)start - previousTime) / span);
            }
            const float* values = &self->values[channel][key];
            value = (float)(((double)values[0] - values[-1]) * fraction + values[-1]);
            break;
        }
    }
    if (key == numKeys) {
        return (float)((double)deltaTime * self->values[channel][key - 1]);
    }

    // Add up the trapezoids between the keys, and the last one up to `time`.
    float sum = 0.0f;
    for (; key < numKeys; key++) {
        float keyTime = (float)(self->times[key] * TIME_SCALE);
        float previousTime = (float)(self->times[key - 1] * TIME_SCALE);
        const float* values = &self->values[channel][key];
        if (time == keyTime) {
            double average = ((double)values[0] - value) * 0.5 + value;
            sum = (float)(average * ((double)keyTime - start) + sum);
            break;
        }
        if (keyTime < time) {
            double average = ((double)values[0] - value) * 0.5 + value;
            sum = (float)(average * ((double)keyTime - start) + sum);
            value = values[0];
            start = keyTime;
        } else if (keyTime > time) {
            double span = (double)keyTime - previousTime;
            float fraction = 0.0f;
            if (span != 0.0) {
                fraction = (float)(((double)time - previousTime) / span);
            }
            float endValue = (float)(((double)values[0] - values[-1]) * fraction + values[-1]);
            double average = ((double)endValue - value) * 0.5 + value;
            sum = (float)(average * ((double)time - start) + sum);
            break;
        }
    }
    if (key == numKeys) {
        // Past the last key. `start` is already that key's time, so this adds nothing; the original has
        // the key's time here where `time` was surely meant.
        double average = ((double)self->values[channel][key - 1] - value) * 0.5 + value;
        return (float)((self->times[key - 1] * TIME_SCALE - start) * average + sum);
    }
    return sum;
}

// ---------------------------------------------------------------- sorting

static void SwapEntries(FxSortEntry_t** a, FxSortEntry_t** b)
{
    FxSortEntry_t* old = *a;
    *a = *b;
    *b = old;
}

// Sorts the systems from near to far: a quicksort that leaves runs of up to five entries alone,
// then an insertion sort. The smallest entry is put first so that the insertion needs no bounds check.
// @fn 0x0057AC10 void(s0,s1)
extern "C" void SortByCameraDistance_0057AC10(FxSortEntry_t** entries, int32_t count)
{
    struct Range {
        FxSortEntry_t** first;
        FxSortEntry_t** last;
    };
    const int32_t SMALL_RUN = 4;

    FxSortEntry_t** last = entries + count - 1;
    if (count > SMALL_RUN) {
        Range pending[31];
        int32_t numPending = 0;
        FxSortEntry_t** low = entries;
        FxSortEntry_t** high = last;
        for (;;) {
            // Median of three.
            FxSortEntry_t** pivot = low + (high - low) / 2;
            if ((*low)->cameraDistance > (*pivot)->cameraDistance) {
                SwapEntries(pivot, low);
            }
            if ((*pivot)->cameraDistance > (*high)->cameraDistance) {
                SwapEntries(pivot, high);
                if ((*low)->cameraDistance > (*pivot)->cameraDistance) {
                    SwapEntries(pivot, low);
                }
            }

            FxSortEntry_t** left = low + 1;
            FxSortEntry_t** right = high - 1;
            do {
                while ((*pivot)->cameraDistance > (*left)->cameraDistance) {
                    left++;
                }
                while ((*right)->cameraDistance > (*pivot)->cameraDistance) {
                    right--;
                }
                if (left < right) {
                    SwapEntries(left, right);
                    if (pivot == left) {
                        pivot = right;
                    } else if (pivot == right) {
                        pivot = left;
                    }
                    left++;
                    right--;
                } else if (left == right) {
                    left++;
                    right--;
                    break;
                }
            } while (left <= right);

            // Go on with the smaller part and keep the larger one for later.
            ptrdiff_t leftSize = right - low;
            ptrdiff_t rightSize = high - left;
            if (leftSize > SMALL_RUN && rightSize > SMALL_RUN) {
                if (leftSize > rightSize) {
                    pending[numPending++] = {low, right};
                    low = left;
                } else {
                    pending[numPending++] = {left, high};
                    high = right;
                }
            } else if (leftSize > SMALL_RUN) {
                high = right;
            } else if (rightSize > SMALL_RUN) {
                low = left;
            } else if (numPending > 0) {
                numPending--;
                low = pending[numPending].first;
                high = pending[numPending].last;
            } else {
                break;
            }
        }
    }

    FxSortEntry_t** searchEnd = last < entries + SMALL_RUN ? last : entries + SMALL_RUN;
    FxSortEntry_t** nearest = entries;
    for (FxSortEntry_t** entry = entries + 1; entry <= searchEnd; entry++) {
        if ((*nearest)->cameraDistance > (*entry)->cameraDistance) {
            nearest = entry;
        }
    }
    if (nearest != entries) {
        SwapEntries(nearest, entries);
    }

    for (FxSortEntry_t** entry = entries + 2; entry <= last; entry++) {
        FxSortEntry_t* moving = *entry;
        FxSortEntry_t** place = entry;
        while (place[-1]->cameraDistance > moving->cameraDistance) {
            place--;
        }
        if (place != entry) {
            for (FxSortEntry_t** hole = entry; hole > place; hole--) {
                hole[0] = hole[-1];
            }
            *place = moving;
        }
    }
}

// ---------------------------------------------------------------- manager

// Allocates the particles and names the pools the blueprints are allocated from.
// @fn 0x0057AEB0 eax(ecx)
extern "C" int32_t FxManager_t_Init_0057AEB0(FxManager_t* self)
{
    static const char* const POOLS[36][2] = {
        {"uint16", "MAX_UINT16_STORE"},
        {"int16", "MAX_INT16_STORE"},
        {"float", "MAX_FLOAT_STORE"},
        {"uint16*", "MAX_UINT16PTR_STORE"},
        {"int16*", "MAX_INT16PTR_STORE"},
        {"float*", "MAX_FLOATPTR_STORE"},
        {"FxInfo_c*", "MAX_FXINFOPTR_STORE"},
        {"FxPrimBP_c*", "MAX_FXPRIMBPPTR_STORE"},
        {"FxSystemBP_c", "MAX_FXSYSTEMBP_STORE"},
        {"FxEmitterBP_c", "MAX_FXEMITTERBP_STORE"},
        {"FxSphere_c", "MAX_FXSPHERE_STORE"},
        {"FxInfoEmRate_c", "MAX_FXINFOE_RATE_STORE"},
        {"FxInfoEmSize_c", "MAX_FXINFOE_SIZE_STORE"},
        {"FxInfoEmSpeed_c", "MAX_FXINFOE_SPEED_STORE"},
        {"FxInfoEmDir_c", "MAX_FXINFOE_DIR_STORE"},
        {"FxInfoEmAngle_c", "MAX_FXINFOE_ANGLE_STORE"},
        {"FxInfoEmLife_c", "MAX_FXINFOE_LIFE_STORE"},
        {"FxInfoEmPos_c", "MAX_FXINFOE_POS_STORE"},
        {"FxInfoNoise_c", "MAX_FXINFOM_NOISE_STORE"},
        {"FxInfoForce_c", "MAX_FXINFOM_FORCE_STORE"},
        {"FxInfoFriction_c", "MAX_FXINFOM_FRICTION_STORE"},
        {"FxInfoAttractPt_c", "MAX_FXINFOM_ATTRACTPT_STORE"},
        {"FxInfoAttractLine_c", "MAX_FXINFOM_ATTRACTLINE_STORE"},
        {"FxInfoGroundCollide_c", "MAX_FXINFOM_GROUND_STORE"},
        {"FxInfoWind_c", "MAX_FXINFOM_WIND_STORE"},
        {"FxInfoJitter_c", "MAX_FXINFOM_JITTER_STORE"},
        {"FxInfoColour_c", "MAX_FXINFOR_COLOUR_STORE"},
        {"FxInfoSize_c", "MAX_FXINFOR_SIZE_STORE"},
        {"FxInfoSpriteRect_c", "MAX_FXINFOR_SPRITERECT_STORE"},
        {"FxInfoRotate_c", "MAX_FXINFOR_ROTATE_STORE"},
        {"FxInfoRotateOffset_c", "MAX_FXINFOR_ROTATEOFFSET_STORE"},
        {"FxInfoTexCoords_c", "MAX_FXINFOR_TEXCOORDS_STORE"},
        {"FxInfoFlat_c", "MAX_FXINFOR_FLAT_STORE"},
        {"FxInfoDir_c", "MAX_FXINFOR_DIR_STORE"},
        {"FxInfoAnimTexture_c", "MAX_FXINFOR_ANIMTEX_STORE"},
        {"FxInfoColourRange_c", "MAX_FXINFOR_COLRANGE_STORE"},
    };

    // new FxParticle_t[MAX_PARTICLES]: the count is kept in front of the array
    FxParticle_t* particles = nullptr;
    int32_t* memory = (int32_t*)Mem_Alloc_00580ED0(4 + MAX_PARTICLES * sizeof(FxParticle_t));
    if (memory) {
        *memory = MAX_PARTICLES;
        particles = (FxParticle_t*)(memory + 1);
        VectorConstructorIterator_004149D0(particles, sizeof(FxParticle_t), MAX_PARTICLES, (void*)FxParticle_t_FxParticle_t_0057A770);
    }
    self->particles = particles;
    for (int32_t i = 0; i < MAX_PARTICLES; i++) {
        List_t_AddItem_0057A1E0(&self->freeParticlesHead, &self->particles[i]);
    }

    self->sortEntries = nullptr;
    self->sortPointers = nullptr;
    self->sortCapacity = 0;
    for (int32_t i = 0; i < 36; i++) {
        FxMemoryPool_t_Init_0057A690(&self->pools[i], POOLS[i][0], POOLS[i][1]);
    }
    return 1;
}

// ---------------------------------------------------------------- blueprints and systems

// Reads the part of a blueprint that all primitives share: blending, matrix, textures and infos.
// @fn 0x0057C4F0 eax(ecx,s0,s1)
extern "C" int32_t FxPrimBP_c_Load_0057C4F0(FxPrimBP_c* self, word_t file, word_t a2)
{
    FxReadFile_0057DA60(file, &self->skipInForAllParticles, 1);
    FxReadFile_0057DA60(file, &self->srcBlend, 1);
    FxReadFile_0057DA60(file, &self->dstBlend, 1);
    FxReadFile_0057DA60(file, &self->alphaOn, 4);

    // In the file the pointers are 4-byte flags that say whether the data follows.
    FxReadFile_0057DA60(file, &self->packedMatrix, 4);
    if (self->packedMatrix) {
        self->packedMatrix = (int16_t*)FxMemoryPool_t_AllocWords_00579E50(&g_FxManager_0076BF38.pools[POOL_INT16], 12);
        FxReadFile_0057DA60(file, self->packedMatrix, 24);

        // Three axes and a position, three values each. An identity matrix is not kept.
        float values[12];
        for (int32_t i = 0; i < 12; i++) {
            values[i] = (float)(self->packedMatrix[i] / 32767.0);
        }
        if (values[0] == 1.0f && values[1] == 0.0f && values[2] == 0.0f && values[3] == 0.0f && values[4] == 1.0f && values[5] == 0.0f &&
            values[6] == 0.0f && values[7] == 0.0f && values[8] == 1.0f && values[9] == 0.0f && values[10] == 0.0f && values[11] == 0.0f) {
            self->packedMatrix = nullptr;
        }
    }

    for (int32_t i = 0; i < NUM_EMITTER_TEXTURES; i++) {
        FxReadFile_0057DA60(file, &self->textures[i], 4);
    }
    char names[NUM_EMITTER_TEXTURES][TEXTURE_NAME_SIZE];
    for (int32_t i = 0; i < NUM_EMITTER_TEXTURES; i++) {
        if (self->textures[i]) {
            int32_t length;
            FxReadFile_0057DA60(file, &length, 4);
            FxReadFile_0057DA60(file, names[i], length);
            self->textures[i] = TextureDictionary_t_FindInCurrent_005CA6A0(names[i]);
        }
    }
    for (int32_t i = 1; i < NUM_EMITTER_TEXTURES; i++) {
        if (!self->textures[i]) {
            self->textures[i] = self->textures[0];
        }
    }

    FxInfoManager_t_Load_00579370(&self->infoManager, file);
    return 1;
}

// Returns the name in the list that the system's blueprint has, or null.
static const char* FindBlueprintName(const FxSystem_t* system, const char* const* names, int32_t count)
{
    for (int32_t i = 0; i < count; i++) {
        uint32_t hash = UppercaseCrc32_0057A190(names[i]);
        if (system->blueprint->nameHash == hash) {
            return names[i];
        }
    }
    return nullptr;
}

// Sets up a system from its blueprint and creates its emitters. Blood effects that start inside the
// world also get their dripping sound here, or the suffix of the sound to play later.
// @fn 0x0057D000 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t FxSystem_t_Init_0057D000(FxSystem_t* self, FxSystemBP_t* blueprint, const Matrix* matrix, Matrix* parentMatrix,
                                            int32_t a4)
{
    static const char* const LATER_NAMES[] = {"LBLOODA", "LBLOODF", "BURNFLA"};
    static const char* const LATER_NAMES_X[] = {"LBLOODA_X", "LBLOODF_X", "BURNFLA"};
    static const char* const DROP_NAMES[] = {"LBLOOD2", "LBLOOD4", "LBLOOD7", "LBLOODJ", "LBLOOD8", "LBLOODK", "LBLOODP"};
    static const char* const DROP_NAMES_X[] = {"LBLOOD2_X", "LBLOOD4_X", "LBLOOD7_X", "LBLOODJ_X", "LBLOOD8_X", "LBLOODK_X", "LBLOODP_X"};
    const float WORLD_LIMIT = 50000.0f;

    self->blueprint = blueprint;
    Matrix_t_operatorAssign_004ADEE0(&self->localMatrix, matrix);
    self->time = 0.0f;
    self->flags &= ~3u;
    AT(float, self, 0x70) = 0.0f;
    AT(float, self, 0x74) = 0.0f;
    AT(float, self, 0x78) = 0.0f;
    self->parentMatrix = parentMatrix;
    self->playStatus = 1;
    self->killStatus = 0;
    self->useConstTime = 0;
    self->constTime = 0;
    self->rateMult = 1000;
    self->timeMult = 1000;
    self->ownsParentMatrix = 0;
    self->boundingSphere = nullptr;
    self->bloodSlot = 0;

    if (blueprint->boundingSphere) {
        FxSphere_t* sphere = (FxSphere_t*)Mem_Alloc_00580ED0(sizeof(FxSphere_t));
        if (sphere) {
            sphere = (FxSphere_t*)FxSphere_t_FxSphere_t_0057CE40(sphere);
        }
        self->boundingSphere = sphere;
        *sphere = *blueprint->boundingSphere;
    }

    const float* position = parentMatrix ? self->parentMatrix->m[3] : matrix->m[3];
    if (position[0] > -WORLD_LIMIT && position[0] < WORLD_LIMIT && position[1] > -WORLD_LIMIT && position[1] < WORLD_LIMIT &&
        position[2] > -WORLD_LIMIT && position[2] < WORLD_LIMIT) {
        bool comical = g_ActiveCheats_0076BE40 == CHEAT_COMICAL_WEAPONS;
        if (FindBlueprintName(self, comical ? LATER_NAMES_X : LATER_NAMES, 3)) {
            self->bloodSlot = (uint8_t)NextBloodDropSuffix_004B3DD0(&g_BloodDropSuffix_006955CC);
        } else {
            const char* sample = FindBlueprintName(self, comical ? DROP_NAMES_X : DROP_NAMES, 7);
            if (sample) {
                cAudioManager_PlayBloodDrop_0042D540(parentMatrix ? parentMatrix->m[3] : matrix->m[3], sample);
            }
        }
    }

    // new FxPrim_c*[numPrims], with the compiler's overflow check
    uint64_t size = (uint64_t)(uint32_t)(int32_t)blueprint->numPrims * sizeof(FxPrim_c*);
    self->prims = (FxPrim_c**)Mem_Alloc_00580ED0(size > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)size);
    for (int32_t i = 0; i < blueprint->numPrims; i++) {
        FxPrimBP_c* primBlueprint = blueprint->prims[i];
        FxPrim_c* prim = CallThis<FxPrim_c*>(VFUNC(primBlueprint, VT_PRIM_BP_CREATE_INSTANCE), primBlueprint);
        self->prims[i] = prim;
        CallThis<void>(VFUNC(self->prims[i], VT_PRIM_INIT), self->prims[i], blueprint->prims[i], self);
    }
    return 1;
}
