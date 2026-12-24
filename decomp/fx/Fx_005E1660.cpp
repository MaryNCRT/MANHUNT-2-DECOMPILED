// Glass, decals, fog patches, coronas, particle effects and debris: the small functions that set
// these systems up, tear them down and keep their entries.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CFogPatch_t.h"
#include "mh2/classes/CParticleEffect.h"
#include "mh2/classes/CSpecialEffect.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColTriHit_t.h"
#include "mh2/classes/Corona_t.h"
#include "mh2/classes/DecalType_t.h"
#include "mh2/classes/Decal_t.h"
#include "mh2/classes/EffectVertex_t.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/GlassShard_t.h"
#include "mh2/classes/Particle_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cAI_SoundManager_t.h"

// The look of the coronas drawn as sprites, filled in by CCoronas_t_SetSpriteParams.
struct CoronaSpriteParams {
    uint8_t unk_0[0x4];
    int32_t red;
    int32_t green;
    int32_t blue;
    float farDistance;   // not drawn beyond it; never more than the camera's far clip
    float minIntensity;  // the intensity falls with the distance, but not below this
    float maxIntensity;
    float minWidth;  // the size is divided by the distance, but does not fall below the minimum
    float width;
    float minHeight;
    float height;
    void* texture;
};
MH2_SIZE(CoronaSpriteParams, 0x30);

// Constructed as false and 0.5.
struct LightChangeState {
    bool flag;  // cleared whenever debris lets go of its light
    float value;
};

enum {
    kNumGlassPanes = 5,
    kNumDecals = 130,
    kNumDecalTypes = 39,
    kNumCoronas = 96,

    kBankMaterial = 4,  // sound banks
    kBankEnvironment = 5,
    kAiSoundGlassBreak = 0x14,

    kCoronaTemporary = 0x10,  // Corona_t::flags
    kCoronaFlickers = 0x20,

    kParticleDead = 2,  // Particle_t::state

    kDeleteMemory = 1,  // flags of the deleting destructors
    kDeleteArray = 2,
};

extern "C" {
extern GlassShard_t* g_GlassPanes_0078FBAC[kNumGlassPanes];
extern DecalType_t g_DecalTypes_0078FCA0[kNumDecalTypes];
extern int32_t g_DecalTriangleCount_007900E8;
extern int32_t g_NextDecal_00790104;  // the entry CDecals_t_Add fills
extern Decal_t* g_Decals_00790118;
extern CoronaSpriteParams g_CoronaSprite_00791CC8;
extern Corona_t g_Coronas_00791D00[kNumCoronas];
extern int32_t g_EffectDestBlend_00794284;  // what the last effect was drawn with
extern int32_t g_EffectSrcBlend_00794288;
extern void* g_EffectTexture_0079428C;
extern int32_t g_Paused_0078949C;
extern Camera_t* g_Camera_00789488;
extern uint8_t g_FrameRandom_006ECE60;  // low byte of a random number the timer draws every frame
extern uint32_t g_GameTimeMs_006ECE6C;
extern cAI_SoundManager_t g_AiSoundManager_006E4B28;
extern FxManager_t g_FxManager_0076BF38;
extern uint8_t vt_CSpecialEffect_0066C944[];
extern uint8_t vt_CParticleEffect_0066CA38[];

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);

// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
int32_t Vec3IsZero_0041A300(const Vec3* self);
float Vec3_Length_0060DA40(const Vec3* v);
// @abi 0x005EADC0 void(s0,s1)
void RandomVecInSphere_005EADC0(float radius, Vec4* out);
// @abi 0x005EA510 void(s0,s1,s2)
void RandomVecInBox_005EA510(const Vec4* min, const Vec4* max, Vec4* out);
// Also normalises the direction it is given.
// @abi 0x005EB460 void(s0,s1,s2,s3)
void RandomVecInCone_005EB460(Vec4* direction, float speed, float radius, Vec4* out);

// @abi 0x004C5950 void(s0,s1)
void cDMAudio_SetReservedSample_004C5950(int32_t sample, int32_t bank);
// @abi 0x00420776 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayEnvSoundAtPosition_00420776(
    const Vec4* position, int32_t bank, const char* sample, int32_t volume, int32_t radius);
// @abi 0x007AF940 void(ecx,s0,s1,s2,s3)
void cAI_SoundManager_t_TriggerSound_007AF940(
    cAI_SoundManager_t* self, int32_t sound, CEntity* source, int32_t a3, int32_t a4);

// @abi 0x0041C966 eax(ecx,s0)
void* GlassShard_t_DeletingDestructor_0041C966(GlassShard_t* self, int32_t flags);
// @abi 0x005E4400 void()
void CDecals_t_InitTypes_005E4400();
void CCoronas_t_RemoveSlot_005E8B60(int32_t slot);
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool a5, bool a6);

// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();
void SetEffectRenderCache_005EA4A0(void* texture, int32_t srcBlend, int32_t destBlend);
word_t SetBlendFunc_00609480(int32_t srcBlend, int32_t destBlend);
// @abi 0x00609AF0 void(s0,s1,s2)
void CIm_t_BeginTriangles3D_00609AF0(void* texture, int32_t a2, int32_t a3);
// @abi 0x00609220 void(s0)
void CIm_t_AddQuad3D_00609220(const EffectVertex_t* vertices);

void CParticleEffect_KillParticle_005EA880(CParticleEffect* self, uint32_t index);
// @abi 0x005EB5D0 void(ecx,s0,s1)
void CParticleEffect_UpdateParticleMotion_005EB5D0(CParticleEffect* self, uint32_t index, float deltaTime);
// @abi 0x005EA910 void(ecx,s0,s1)
void CParticleEffect_UpdateParticleColour_005EA910(CParticleEffect* self, uint32_t index, float deltaTime);
// @abi 0x005EB6A0 void(ecx,s0)
void CParticleEffect_UpdateParticleExpansion_005EB6A0(CParticleEffect* self, uint32_t index);
// @abi 0x005EC080 void(ecx,s0)
void CParticleEffect_AllocateParticles_005EC080(CParticleEffect* self, uint32_t count);
// @abi 0x005F44A0 void(s0)
void CEffectManager_t_AddToSecondList_005F44A0(CParticleEffect* effect);

// @abi 0x005BC140 void(s0)
void Clump_t_Destroy_005BC140(void* clump);
// @abi 0x004EC530 eax(s0)
CEntity* FindEntityByName_004EC530(const char* name);
// @abi 0x004E4A00 void(ecx)
void CEntity_OnRemoved_004E4A00(CEntity* self);
// @abi 0x00403076 eax()
EntityShadowManager* EntityShadowManager_GetInstance_00403076();
void EntityShadowManager_ForceLightUpdate_005BE400(EntityShadowManager* self);
LightChangeState* GetLightChangeState_004031D8();
// @abi 0x0057A3E0 eax(ecx,s0)
FxSystemBP_t* FxManager_t_FindFxSystemBP_0057A3E0(FxManager_t* self, const char* name);
// @abi 0x0057A980 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystemFromBPAtPos_0057A980(
    FxManager_t* self, FxSystemBP_t* blueprint, const Vec4* position, Matrix* parentMatrix, int32_t a4);
void FxSystem_t_PlayAndKill_0057C810(FxSystem_t* self);
word_t FxSystem_t_Kill_0057D780(FxSystem_t* self);
}

// ---- glass ----

// Plays the sound of breaking glass, or of a bottle, and lets the hunters hear it.
// @fn 0x005E1660 void(s0,s1,s2:b)
extern "C" void CGlass_t_PlayBreakSound_005E1660(const Vec4* position, CEntity* source, bool isPane)
{
    if (isPane) {
        cDMAudio_SetReservedSample_004C5950(12, kBankMaterial);
        cDMAudio_PlayEnvSoundAtPosition_00420776(position, kBankEnvironment, "GLASS_BREAK", -1, -1);
    } else {
        cDMAudio_PlayEnvSoundAtPosition_00420776(position, kBankMaterial, "BOTTLE", -1, -1);
    }
    cAI_SoundManager_t_TriggerSound_007AF940(&g_AiSoundManager_006E4B28, kAiSoundGlassBreak, source, 0, 1);
}

// Frees the shards of all broken panes.
// @fn 0x005E2720 void()
extern "C" void CGlass_t_DeletePanes_005E2720()
{
    for (int32_t i = 0; i < kNumGlassPanes; i++) {
        if (g_GlassPanes_0078FBAC[i] != nullptr) {
            GlassShard_t_DeletingDestructor_0041C966(g_GlassPanes_0078FBAC[i], kDeleteMemory | kDeleteArray);
            g_GlassPanes_0078FBAC[i] = nullptr;
        }
    }
}

// ---- decals ----

// Frees every decal's vertices and then the decals.
// @fn 0x0042E95E void()
extern "C" void CDecals_t_Shutdown_0042E95E()
{
    if (g_Decals_00790118 == nullptr) {
        return;
    }
    for (int32_t i = 0; i < kNumDecals; i++) {
        if (g_Decals_00790118[i].vertices != nullptr) {
            Mem_Free_00580EF0(g_Decals_00790118[i].vertices);
            g_Decals_00790118[i].vertices = nullptr;
        }
    }
    Mem_Free_00580EF0(g_Decals_00790118);
    g_Decals_00790118 = nullptr;
}

// Fades a decal out over the last frames of its life.
// @fn 0x005E4320 void(s0)
extern "C" void CDecals_t_UpdateAlpha_005E4320(int32_t index)
{
    Decal_t* decal = &g_Decals_00790118[index];
    int32_t alpha = decal->life * 10;
    if (alpha > decal->alpha) {
        alpha = decal->alpha;
    }

    uint8_t* vertex = (uint8_t*)decal->vertices;
    for (int32_t i = 0; i < decal->triangleCount * 3; i++) {
        AT(uint8_t, vertex, 0xF) = (uint8_t)alpha;
        vertex += sizeof(EffectVertex_t);
    }
}

// Marks a decal as free; its vertices stay allocated.
// @fn 0x005E4380 void(s0)
extern "C" void CDecals_t_RemoveEntry_005E4380(int32_t index)
{
    if (g_Decals_00790118 == nullptr) {
        return;
    }
    Decal_t* decal = &g_Decals_00790118[index];
    g_DecalTypes_0078FCA0[decal->type].activeCount--;
    decal->active = 0;
}

// Removes all decals, unused ones too, so the counts per type can go below zero.
// @fn 0x005E43C0 void()
extern "C" void CDecals_t_RemoveAll_005E43C0()
{
    for (int32_t i = 0; i < kNumDecals; i++) {
        CDecals_t_RemoveEntry_005E4380(i);
    }
}

// Called for each world triangle near a new decal: counts those the decal will be drawn on.
// Triangles of material 16 are left out.
// @fn 0x005E43E0 al(s0,s1,s2)
extern "C" bool CDecals_t_CountTriangleCB_005E43E0(ColSphere_t* sphere, ColTriHit_t* hit, void* userData)
{
    const int16_t* material = (const int16_t*)hit->material;
    if (material != nullptr && *material == 16) {
        return true;
    }
    g_DecalTriangleCount_007900E8++;
    return true;
}

// @fn 0x005E4B00 eax(s0)
extern "C" void* CDecals_t_GetTypeTexture_005E4B00(int32_t type)
{
    return g_DecalTypes_0078FCA0[type].texture;
}

// @fn 0x005E4B20 st0(s0)
extern "C" float CDecals_t_GetTypeMinSize_005E4B20(int32_t type)
{
    return g_DecalTypes_0078FCA0[type].minSize;
}

// @fn 0x005E4B40 st0(s0)
extern "C" float CDecals_t_GetTypeMaxSize_005E4B40(int32_t type)
{
    return g_DecalTypes_0078FCA0[type].maxSize;
}

// @fn 0x005E4B60 st0(s0)
extern "C" float CDecals_t_GetTypeDepth_005E4B60(int32_t type)
{
    return g_DecalTypes_0078FCA0[type].depth;
}

// @fn 0x005E4B80 eax(s0)
extern "C" int32_t CDecals_t_GetTypeAlpha_005E4B80(int32_t type)
{
    return g_DecalTypes_0078FCA0[type].alpha;
}

// Allocates the decals and fills in the table of types.
// @fn 0x005E4BA0 void()
extern "C" void CDecals_t_Init_005E4BA0()
{
    g_Decals_00790118 = (Decal_t*)Mem_Alloc_00580ED0(kNumDecals * sizeof(Decal_t));
    g_NextDecal_00790104 = 0;
    for (int32_t i = 0; i < kNumDecals; i++) {
        g_Decals_00790118[i].active = 0;
        AT(int32_t, &g_Decals_00790118[i], 0x14) = 0;
        g_Decals_00790118[i].vertices = nullptr;
    }

    CDecals_t_InitTypes_005E4400();
    for (int32_t type = 0; type < kNumDecalTypes; type++) {
        g_DecalTypes_0078FCA0[type].activeCount = 0;
    }
}

// Ages the decals by one frame and removes those whose life is over.
// @fn 0x005E4C00 void()
extern "C" void CDecals_t_Update_005E4C00()
{
    if (g_Decals_00790118 == nullptr || g_Paused_0078949C != 0) {
        return;
    }
    for (int32_t i = 0; i < kNumDecals; i++) {
        if (g_Decals_00790118[i].active == 0) {
            continue;
        }
        g_Decals_00790118[i].life--;
        CDecals_t_UpdateAlpha_005E4320(i);
        if (g_Decals_00790118[i].life <= 0) {
            CDecals_t_RemoveEntry_005E4380(i);
            if (g_Decals_00790118[i].vertices != nullptr) {
                Mem_Free_00580EF0(g_Decals_00790118[i].vertices);
                g_Decals_00790118[i].vertices = nullptr;
            }
        }
    }
}

// ---- fog patches ----

// Zeroes the patch's thirteen vectors; the last 12 bytes are left alone.
// @fn 0x005E6790 eax(ecx)
extern "C" CFogPatch_t* CFogPatch_t_CFogPatch_t_005E6790(CFogPatch_t* self)
{
    Vec4* vectors = (Vec4*)self;
    for (int32_t i = 0; i < 13; i++) {
        vectors[i] = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    }
    return self;
}

// ---- coronas ----

// Empties all corona slots.
// @fn 0x005E8820 void()
extern "C" void CCoronas_t_Init_005E8820()
{
    for (int32_t i = 0; i < kNumCoronas; i++) {
        Corona_t* corona = &g_Coronas_00791D00[i];
        corona->light = nullptr;
        AT(int32_t, corona, 0x4) = 0;
        corona->active = 0;
        corona->flags = 0;
        AT(int32_t, corona, 0x28) = 0;
        AT(int32_t, corona, 0x2C) = 0;
    }
}

// Returns the first unused slot, or -1 when all are taken.
// @fn 0x005E8850 eax()
extern "C" int32_t CCoronas_t_FindFreeSlot_005E8850()
{
    for (int32_t i = 0; i < kNumCoronas; i++) {
        if (g_Coronas_00791D00[i].active == 0) {
            return i;
        }
    }
    return -1;
}

// Sets the look of the coronas registered next.
// @fn 0x005E8870 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10)
extern "C" void CCoronas_t_SetSpriteParams_005E8870(int32_t red, int32_t green, int32_t blue, float farDistance,
                                                    float minIntensity, float maxIntensity, float minWidth,
                                                    float width, float minHeight, float height, void* texture)
{
    float cameraFar = AT(float, g_Camera_00789488, 0xF4);  // its far clip
    if (cameraFar < farDistance) {
        farDistance = cameraFar;
    }

    CoronaSpriteParams* params = &g_CoronaSprite_00791CC8;
    params->farDistance = farDistance;
    params->minIntensity = minIntensity;
    params->maxIntensity = maxIntensity;
    params->green = green;
    params->minWidth = minWidth;
    params->width = width;
    params->blue = blue;
    params->red = red;
    params->minHeight = minHeight;
    params->height = height;
    params->texture = texture;

    // Both sizes are corrected for the shape of the screen.
    float x = 0.0f;
    float y = 0.0f;
    AdjustRectForAspect_0053F5F0(&x, &y, &params->minWidth, &params->minHeight, false, false);
    AdjustRectForAspect_0053F5F0(&x, &y, &params->width, &params->height, false, false);
}

// Drops the coronas that were registered for one frame only.
// @fn 0x005E8B80 void()
extern "C" void CCoronas_t_RemoveTemporary_005E8B80()
{
    for (int32_t i = 0; i < kNumCoronas; i++) {
        if (g_Coronas_00791D00[i].flags & kCoronaTemporary) {
            CCoronas_t_RemoveSlot_005E8B60(i);
        }
    }
}

// Whether a flickering light is lit right now. In about a quarter of each 8 second period, shifted
// by the seed, it is lit in only one frame out of four, at random; otherwise it is always lit.
// @fn 0x005E8BB0 al(s0:w)
extern "C" bool IsFlickerOn_005E8BB0(uint16_t seed)
{
    uint32_t phase = (seed * 1900u + g_GameTimeMs_006ECE6C) & 0x1FFF;
    if (phase < 2000 && ((g_FrameRandom_006ECE60 + seed) & 3) != 0) {
        return false;
    }
    return true;
}

// Whether the corona flickers and is dark right now.
// @fn 0x005E8BF0 eax(s0,s1)
extern "C" int32_t CCoronas_t_IsFlickeredOff_005E8BF0(int32_t slot, uint32_t seed)
{
    if ((g_Coronas_00791D00[slot].flags & kCoronaFlickers) && !IsFlickerOn_005E8BB0((uint16_t)seed)) {
        return 1;
    }
    return 0;
}

// ---- particle effects ----

// The deleting destructor of CSpecialEffect.
// @fn 0x005EA3F0 eax(ecx,s0:b)
extern "C" CSpecialEffect* CSpecialEffect_ScalarDeletingDestructor_005EA3F0(CSpecialEffect* self, uint8_t flags)
{
    self->vtable = (void**)vt_CSpecialEffect_0066C944;
    String_t_Dtor_005FDB40(&self->name);
    if (flags & kDeleteMemory) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// METHOD_POSITION USE_VALUE: every particle starts at the effect's position.
// @fn 0x005EA420 void(s0,s1)
extern "C" void CParticleEffect_GeneratePositionFixed_005EA420(CParticleEffect* self, Vec4* out)
{
    const Vec4* position = (const Vec4*)self->position;
    if (self->parentMatrix != nullptr) {
        Vec3_TransformBy_00580410(out, position, self->parentMatrix);
        return;
    }
    out->x = position->x;
    out->y = position->y;
    out->z = position->z;
    out->w = position->w;
}

// Starts a looping effect over: all particles dead, and the next pause worked out again.
// @fn 0x005EA620 void(ecx)
extern "C" void CParticleEffect_Restart_005EA620(CParticleEffect* self)
{
    if (self->loop == 0) {
        return;
    }

    if (self->minCreationDelay == -1.0f) {
        // No delay given: spread the particles over their life time.
        float count = (float)self->numParticles;
        self->minCreationDelay = (float)((double)self->minTime / count);
        self->maxCreationDelay = (float)((double)self->maxTime / count);
    }

    // The original's index is 16 bits wide: with more than 65535 particles this would never end.
    for (uint16_t i = 0; i < self->numParticles; i++) {
        ((Particle_t**)self->particles)[i]->state = kParticleDead;
        ((Particle_t**)self->particles)[i]->timeLeft = 0.0f;
    }

    if (self->pauseLength != 0.0f) {
        float now = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
        float start = (float)((double)now + self->pauseCycle);
        self->pauseStart = start;
        self->pauseEnd = (float)((double)start + self->pauseLength);
    }
}

// Brings one particle to life, using the effect's methods for its position, velocity and life time.
// @fn 0x005EA6F0 void(ecx,s0)
extern "C" void CParticleEffect_SpawnParticle_005EA6F0(CParticleEffect* self, int32_t index)
{
    CallC<void>(self->positionMethod, self, (void*)((Particle_t**)self->particles)[index]->position);
    CallC<void>(self->velocityMethod, self, (void*)((Particle_t**)self->particles)[index]->velocity);
    float lifeTime = CallC<float>(self->timeMethod, self);

    // The original looks the particle up again for every field.
    ((Particle_t**)self->particles)[index]->totalTime = lifeTime;
    Particle_t* particle = ((Particle_t**)self->particles)[index];
    particle->timeLeft = particle->totalTime;
    ((Particle_t**)self->particles)[index]->state = self->aliveState;
    ((Particle_t**)self->particles)[index]->width = self->width;
    ((Particle_t**)self->particles)[index]->height = self->height;
}

// Draws all quads, first flushing what is queued if the texture or the blending changes.
// @fn 0x005EAAE0 void(ecx,s0)
extern "C" void CParticleEffect_Render_005EAAE0(CParticleEffect* self, word_t unused)
{
    if (self->texture != g_EffectTexture_0079428C || self->srcBlend != g_EffectSrcBlend_00794288 ||
        self->destBlend != g_EffectDestBlend_00794284) {
        if (g_EffectSrcBlend_00794288 != 0) {
            CIm_t_Flush3D_00608AD0();
        }
        SetEffectRenderCache_005EA4A0(self->texture, self->srcBlend, self->destBlend);
        SetBlendFunc_00609480(self->srcBlend, self->destBlend);
        CIm_t_BeginTriangles3D_00609AF0(self->texture, 0, 0);
    }

    for (uint32_t i = 0; i < self->numParticles; i++) {
        CIm_t_AddQuad3D_00609220((EffectVertex_t*)self->vertices + i * 4);
    }
}

// METHOD_VELOCITY USE_VALUE: every particle flies along the effect's direction.
// @fn 0x005EAEA0 void(s0,s1)
extern "C" void CParticleEffect_GenerateVelocityFixed_005EAEA0(CParticleEffect* self, Vec4* out)
{
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    if (self->parentMatrix != nullptr) {
        Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_RotateBy_00580390(&direction, (const Vec4*)self->direction, self->parentMatrix);
        Vec3_Scale_0060D860((Vec3*)&velocity, (const Vec3*)&direction, self->speed);
    } else {
        Vec3_Scale_0060D860((Vec3*)&velocity, (const Vec3*)self->direction, self->speed);
    }
    out->x = velocity.x;
    out->y = velocity.y;
    out->z = velocity.z;
    out->w = velocity.w;
}

// METHOD_VELOCITY RANDOM_BOX. The original takes the box around the effect's position,
// the same one it uses to place particles, not one around a velocity.
// @fn 0x005EAF80 void(s0,s1)
extern "C" void CParticleEffect_GenerateVelocityBox_005EAF80(CParticleEffect* self, Vec4* out)
{
    double halfX = self->dimensions[0] * 0.5;
    double halfY = self->dimensions[1] * 0.5;
    double halfZ = self->dimensions[2] * 0.5;

    Vec4 min;
    min.x = (float)(self->position[0] - halfX);
    min.y = (float)(self->position[1] - halfY);
    min.z = (float)(self->position[2] - halfZ);
    min.w = 0.0f;

    Vec4 max;
    max.x = (float)(self->position[0] + halfX);
    max.y = (float)(self->position[1] + halfY);
    max.z = (float)(self->position[2] + halfZ);
    max.w = 0.0f;

    RandomVecInBox_005EA510(&min, &max, out);
}

// METHOD_POSITION RANDOM_SPHERE: a random place around the effect's position.
// @fn 0x005EB000 void(s0,s1)
extern "C" void CParticleEffect_GeneratePositionSphere_005EB000(CParticleEffect* self, Vec4* out)
{
    RandomVecInSphere_005EADC0(self->dimensions[0], out);
    const Vec4* position = (const Vec4*)self->position;
    if (self->parentMatrix != nullptr) {
        // The original's bug: the transformed position is thrown away and the local one is added.
        Vec4 worldPosition = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_TransformBy_00580410(&worldPosition, position, self->parentMatrix);
    }
    Vec3_Add_0060D800((Vec3*)out, (const Vec3*)out, (const Vec3*)position);
}

// Whether the effect was told to stop and its duration is over (-1).
// @fn 0x005EB440 eax(ecx)
extern "C" int32_t CParticleEffect_IsFinished_005EB440(CParticleEffect* self)
{
    return self->duration <= -1.0f && self->stopping == 1;
}

// Moves, colours and resizes the living particles, and kills those whose time is up.
// @fn 0x005EB7B0 void(ecx,s0)
extern "C" void CParticleEffect_UpdateParticles_005EB7B0(CParticleEffect* self, float deltaTime)
{
    for (uint32_t i = 0; i < self->numParticles; i++) {
        Particle_t* particle = ((Particle_t**)self->particles)[i];
        if (particle->state != self->aliveState) {
            continue;
        }
        if (particle->timeLeft <= 0.0f) {
            CParticleEffect_KillParticle_005EA880(self, i);
            continue;
        }
        CParticleEffect_UpdateParticleMotion_005EB5D0(self, i, deltaTime);
        CParticleEffect_UpdateParticleColour_005EA910(self, i, deltaTime);
        CParticleEffect_UpdateParticleExpansion_005EB6A0(self, i);
        ((Particle_t**)self->particles)[i]->timeLeft -= deltaTime;
    }
}

// METHOD_VELOCITY RANDOM_CONE: a random direction in a cone around the effect's direction.
// @fn 0x005EBB20 void(s0,s1)
extern "C" void CParticleEffect_GenerateVelocityCone_005EBB20(CParticleEffect* self, Vec4* out)
{
    if (self->parentMatrix != nullptr) {
        Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_RotateBy_00580390(&direction, (const Vec4*)self->direction, self->parentMatrix);
        RandomVecInCone_005EB460(&direction, self->speed, self->radius, out);
        return;
    }
    RandomVecInCone_005EB460((Vec4*)self->direction, self->speed, self->radius, out);
}

// The destructor of CParticleEffect: frees the particles, their list and the vertices.
// @fn 0x005EC000 void(ecx)
extern "C" void CParticleEffect_Destructor_005EC000(CParticleEffect* self)
{
    self->vtable = (void**)vt_CParticleEffect_0066CA38;
    if (self->particles != nullptr) {
        for (uint32_t i = 0; i < self->numParticles; i++) {
            Particle_t* particle = ((Particle_t**)self->particles)[i];
            if (particle != nullptr) {
                Mem_Free_00580EF0(particle);
            }
        }
        Mem_Free_00580EF0(self->particles);
    }
    if (self->vertices != nullptr) {
        Mem_Free_00580EF0(self->vertices);
        self->vertices = nullptr;
    }
    self->vtable = (void**)vt_CSpecialEffect_0066C944;
    String_t_Dtor_005FDB40(&self->name);
}

// Allocates the particles, hands the effect to the effect manager and picks the first delay.
// @fn 0x005ECA30 void(ecx)
extern "C" void CParticleEffect_Start_005ECA30(CParticleEffect* self)
{
    CParticleEffect_AllocateParticles_005EC080(self, self->numParticles);
    CEffectManager_t_AddToSecondList_005F44A0(self);
    self->creationTimer = CallC<float>(self->creationDelayMethod, self);
}

// ---- debris ----

// Removes the light the debris carries, if it still exists.
// @fn 0x005ECA60 void(ecx)
extern "C" void CDebris_t_DestroyLight_005ECA60(CDebris_t* self)
{
    if (self->light != nullptr && FindEntityByName_004EC530(self->lightName) != nullptr) {
        CEntity_OnRemoved_004E4A00((CEntity*)self->light);
        self->light = nullptr;
        self->lightTypeData = nullptr;
        EntityShadowManager_ForceLightUpdate_005BE400(EntityShadowManager_GetInstance_00403076());
    }
    GetLightChangeState_004031D8()->flag = false;
}

// Starts the named effect at the debris; the first argument is not used.
// @fn 0x005ECBA0 void(ecx,s0,s1)
extern "C" void CDebris_t_AttachFx_005ECBA0(CDebris_t* self, word_t unused, const char* fxName)
{
    Vec4 position = *(const Vec4*)((Clump_t*)self->clump)->rootFrame->local.m[3];
    FxSystemBP_t* blueprint = FxManager_t_FindFxSystemBP_0057A3E0(&g_FxManager_0076BF38, fxName);
    if (blueprint == nullptr) {
        return;
    }
    FxSystem_t* fxSystem =
        FxManager_t_CreateFxSystemFromBPAtPos_0057A980(&g_FxManager_0076BF38, blueprint, &position, nullptr, 0);
    self->fxSystem = fxSystem;
    if (fxSystem != nullptr) {
        FxSystem_t_PlayAndKill_0057C810(fxSystem);
    }
}

// @fn 0x005ECC10 void(ecx)
extern "C" void CDebris_t_KillFx_005ECC10(CDebris_t* self)
{
    if (self->fxSystem != nullptr) {
        FxSystem_t_Kill_0057D780((FxSystem_t*)self->fxSystem);
        self->fxSystem = nullptr;
    }
}

// @fn 0x00417546 eax(ecx)
extern "C" void* CDebris_t_GetOwner_00417546(CDebris_t* self)
{
    return self->owner;
}

// The destructor of CDebris_t: lets go of its model, light, effect and trail.
// @fn 0x005ECCB0 void(ecx)
extern "C" void CDebris_t_Destructor_005ECCB0(CDebris_t* self)
{
    Clump_t_Destroy_005BC140(self->clump);
    if (self->light != nullptr && FindEntityByName_004EC530(self->lightName) != nullptr) {
        CEntity_OnRemoved_004E4A00((CEntity*)self->light);
        self->light = nullptr;
        EntityShadowManager_ForceLightUpdate_005BE400(EntityShadowManager_GetInstance_00403076());
    }
    CDebris_t_KillFx_005ECC10(self);
    if (self->hasTrail && self->trail != nullptr) {
        Mem_Free_00580EF0((uint8_t*)self->trail - 4);  // the array's count comes first
    }
    GetLightChangeState_004031D8()->flag = false;
    String_t_Dtor_005FDB40((String_t*)&self->lightName);
}

// Sticks the debris to an entity, at a position and pointing from there to a second one.
// @fn 0x005ED590 void(ecx,s0,s1,s2,s3)
extern "C" void CDebris_t_AttachToMatrix_005ED590(
    CDebris_t* self, void* owner, void* entity, const Vec4* position, const Vec4* target)
{
    self->attachedEntity = entity;
    self->attachPosition[0] = position->x;
    self->attachPosition[1] = position->y;
    self->attachPosition[2] = position->z;
    self->attachPosition[3] = position->w;

    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830((Vec3*)&difference, (const Vec3*)target, (const Vec3*)position);
    self->attachDirection[0] = difference.x;
    self->attachDirection[1] = difference.y;
    self->attachDirection[2] = difference.z;
    self->attachDirection[3] = difference.w;

    Vec3* direction = (Vec3*)self->attachDirection;
    if (Vec3IsZero_0041A300(direction) == 0) {
        Vec3_Scale_0060D860(direction, direction, (float)(1.0 / Vec3_Length_0060DA40(direction)));
    }

    self->alpha = 1.0f;
    self->owner = owner;
}
