// Coronas, particle effects, debris and vermin: registering and drawing the coronas of the level's
// lights, making, moving and drawing the particles of an effect, and a few parts of flares, crows and rats.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CParticleEffect.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Corona_t.h"
#include "mh2/classes/Crow_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/Particle_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/Rat_t.h"
#include "mh2/classes/String_t.h"

// Working values CCoronas_t_RenderCorona fills in for the corona being drawn.
struct CoronaRenderState {
    uint8_t unk_0[0x24];
    Vec4 screenPosition;
    Vec4 unkVector34;
    uint8_t unk_44[0x1C];
    Vec4 unkVector60;
};
MH2_SIZE(CoronaRenderState, 0x70);

// A corner of a particle's quad.
struct ParticleVertex {
    Vec3 position;
    uint8_t colour[4];
    float u, v;
};
MH2_SIZE(ParticleVertex, 0x18);

// One of the sparks a flare leaves behind (CDebris_t::trail).
struct FlareSpark {
    Vec4 position;
    float angle;  // degrees
    float random;  // 0 to 1
    float age;
    bool active;
    uint8_t unk_1D[0x3];
};
MH2_SIZE(FlareSpark, 0x20);

enum {
    kNumCoronas = 96,

    kClassLight = 0x401,  // CEntity::classFlags of a CEntityLight

    kCoronaSprite = 0x1,  // Corona_t::flags
    kCoronaUnk4 = 0x4,
    kCoronaFlickers = 0x20,
    kCoronaLensFlare = 0x40,
    kCoronaLightFog = 0x80,

    kParticleDead = 2,  // Particle_t::state

    kEffectParticle = 0,  // CSpecialEffect::type

    // CSpecialEffect and CParticleEffect virtual functions
    kVfReadParameter = 0x18,
    kVfBuildQuads = 0x14,
    kVfSpawnParticle = 0x1C,

    kDebrisArrow = 0xB,  // CDebris_t::type
    kItemCrossbow = 0x83,  // the weapon that takes the arrows
    kFrontEndSoundPickup = 5,

    kNumFlareSparks = 256,
    kSparksPerUpdate = 4,

    kBankEnvironment = 5,
    kDecalRatBlood = 1,  // (?)
};

extern "C" {
extern PtrList_t g_StaticEntities_007575EC;
extern void* g_LevelLightCoronaTexture_0075BF20;
extern void* g_DebrisCoronaTexture_0075C068;
extern int32_t g_NightVisionFilterEnabled_0075B168;  // ENABLE_FILTER_NIGHTVISION
extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern int32_t g_Paused_0078949C;
extern TextureDictionary_t* g_CurrentTextureDictionary_007897B0;
extern float g_CoronaAnimation_00791CF8;  // grows by 1.5 every frame that is not paused
extern Corona_t g_Coronas_00791D00[kNumCoronas];
extern Vec4 g_ExpansionOne_00794290;  // a static of UpdateParticleExpansion: 1, 1, 1
extern uint32_t g_ExpansionOneGuard_007942A0;
extern int32_t g_NumRats_007942AC;
extern uint8_t g_RatWasKilled_007942B1;
extern int32_t g_NumCrows_007942B8;
extern Crow_t* g_Crows_007942BC;
extern Vec4 g_KilledRatPosition_007942D0;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern ModelList_t g_ModelList_006ECE38;
extern FxManager_t g_FxManager_0076BF38;
extern uint8_t vt_CSpecialEffect_0066C944[];
extern uint8_t vt_CParticleEffect_0066CA38[];

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00401040 st0()
float RandomFloat_00401040();
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec3* self);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x005EA510 void(s0,s1,s2)
void RandomVecInBox_005EA510(const Vec4* min, const Vec4* max, Vec4* out);

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B6F0 void(ecx,s0)
void CIniFileHandler_ReadCString_0053B6F0(CIniFileHandler* self, char* text);
// @abi 0x005CA510 eax(ecx,s0)
Texture_t* TextureDictionary_t_FindTexture_005CA510(TextureDictionary_t* self, const char* name);

// @abi 0x005E8820 void()
void CCoronas_t_Init_005E8820();
// @abi 0x005E8870 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10)
void CCoronas_t_SetSpriteParams_005E8870(int32_t red, int32_t green, int32_t blue, float farDistance,
                                         float minIntensity, float maxIntensity, float minWidth, float width,
                                         float minHeight, float height, void* texture);
// @abi 0x005E8BF0 eax(s0,s1)
int32_t CCoronas_t_IsFlickeredOff_005E8BF0(int32_t slot, uint32_t seed);
// @abi 0x005E8D40 eax(s0,s1,s2,s3:w)
int32_t CCoronas_t_Register_005E8D40(CEntityLight* light, const Vec4* position, uint32_t flags, uint16_t seed);
// @abi 0x005E9610 void(s0,s1,s2,s3,s4)
void CCoronas_t_RenderSingle_005E9610(
    const Vec4* position, const uint8_t* colour, float size, void* texture, Camera_t* camera);
// @abi 0x005E99B0 void(s0,s1)
void CCoronas_t_RenderCorona_005E99B0(Camera_t* camera, Corona_t* corona);
// @abi 0x00541400 void(s0,s1:4,s5,s6,s7,s8)
void AddCorona_00541400(void* clump, Vec4 offset, float size, int32_t red, int32_t green, int32_t blue);

// @abi 0x005EA420 void(s0,s1)
void CParticleEffect_GeneratePositionFixed_005EA420(CParticleEffect* self, Vec4* out);
// @abi 0x005EB160 st0(s0)
float CParticleEffect_GenerateTimeRandom_005EB160(CParticleEffect* self);
// @abi 0x005EB180 st0(s0)
float CParticleEffect_GenerateDelayRandom_005EB180(CParticleEffect* self);
// @abi 0x005EBB20 void(s0,s1)
void CParticleEffect_GenerateVelocityCone_005EBB20(CParticleEffect* self, Vec4* out);
// @abi 0x005EB7B0 void(ecx,s0)
void CParticleEffect_UpdateParticles_005EB7B0(CParticleEffect* self, float deltaTime);
// @abi 0x00637190 void()
void Sub_00637190();  // the static destructor of g_ExpansionOne, empty

// @abi 0x005726F0 eax(ecx,s0)
CWeaponCollectable* CInventory_FindItemByTypeId2_005726F0(void* self, int32_t type);
// @abi 0x00421A6F eax(ecx)
CWeaponCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CPlayer* self);
// @abi 0x004A7700 eax(ecx)
int32_t CPedTorsoAnim_t_IsReloading_004A7700(CPedTorsoAnim_t* self);
// @abi 0x00603830 eax(ecx,s0)
int32_t CAmmoWeapon_AddReserveAmmo_00603830(CAmmoWeapon* self, uint32_t ammo);
// @abi 0x004C5540 void(s0,s1)
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
// @abi 0x00420776 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayEnvSoundAtPosition_00420776(
    const float* position, int32_t bank, const char* sample, int32_t volume, int32_t radius);

// @abi 0x005BC300 eax(ecx,s0)
Clump_t* ModelList_t_CloneByName_005BC300(ModelList_t* self, const char* name);
// @abi 0x005BC140 eax(s0)
int32_t Clump_t_Destroy_005BC140(Clump_t* clump);
// @abi 0x0057A950 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystem_0057A950(
    FxManager_t* self, const char* name, Matrix* matrix, Matrix* parentMatrix, word_t a4);
// @abi 0x0057C8C0 void(ecx)
void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self);
// @abi 0x005E6190 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b,s14,s15)
int32_t CDecals_t_Add_005E6190(const Vec4* position, const Vec4* direction, void* entity, float minSize,
                               float maxSize, float minAngle, float maxAngle, int32_t red, int32_t green,
                               int32_t blue, int32_t alpha, float depth, int32_t type, bool a13, float a14,
                               float a15);
}

static const Vec4* ClumpPosition(const void* clump)
{
    return (const Vec4*)((const Clump_t*)clump)->rootFrame->local.m[3];
}

static const float* LightColour(const CEntityLight* light)
{
    const Light_t* source = (const Light_t*)light->light;
    return source != nullptr ? source->colour : nullptr;
}

static Particle_t* GetParticle(const CParticleEffect* effect, uint32_t index)
{
    return ((Particle_t**)effect->particles)[index];
}

static void Normalise(Vec3* v)
{
    if (Vec3IsZero_0041A300(v) == 0) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

// 0 to 1
static float RandomTenBits()
{
    return (float)((uint32_t)(Random_00401000() & 0x3FF) / 1023.0);
}

static int32_t RandomByte()
{
    return Random_00401000() & 0xFF;
}

// ---- coronas ----

// Starts the coronas over and gives every light of the level one.
// @fn 0x005E9820 void()
extern "C" void CCoronas_t_RegisterLevelLights_005E9820()
{
    PtrList_t* list = &g_StaticEntities_007575EC;

    CCoronas_t_Init_005E8820();
    list->cursor = list->head;
    while (list->cursor != nullptr && list->cursor->data != nullptr) {
        CEntityLight* light = (CEntityLight*)list->cursor->data;
        if ((light->classFlags & kClassLight) == kClassLight && light->light != nullptr) {
            const float* colour = ((const Light_t*)light->light)->colour;
            Vec4 position = {light->position[0], light->position[1], light->position[2], light->position[3]};
            float size = (float)(light->lensFlareSize * 6.0);
            float minSize = (float)(light->lensFlareSize * (double)0.2f);
            CCoronas_t_SetSpriteParams_005E8870((int32_t)(colour[0] * 255.0), (int32_t)(colour[1] * 255.0),
                                                (int32_t)(colour[2] * 255.0), 60.0f, 0.0f,
                                                (float)(uint32_t)light->lensFlareIntensity, minSize, size, minSize,
                                                size, g_LevelLightCoronaTexture_0075BF20);

            uint32_t flags = kCoronaSprite | kCoronaUnk4;
            if (light->flickering) {
                flags |= kCoronaFlickers;
            }
            if (light->hasLensFlare) {
                flags |= kCoronaLensFlare;
            }
            if (light->lightFog) {
                flags |= kCoronaLightFog;
            }
            CCoronas_t_Register_005E8D40(light, &position, flags, light->randomSeed);
        }
        if (list->cursor == nullptr) {
            break;
        }
        list->cursor = list->cursor->next;
    }
}

// Draws the coronas of all lights that are on, in the light's present colour.
// @fn 0x005EA2A0 void(s0)
extern "C" void CCoronas_t_Render_005EA2A0(Camera_t* camera)
{
    CoronaRenderState state;

    for (int32_t i = 0; i < kNumCoronas; i++) {
        Corona_t* corona = &g_Coronas_00791D00[i];
        if (corona->active == 0 || (corona->flags & 3) == 0) {
            continue;
        }
        if ((uint8_t)CCoronas_t_IsFlickeredOff_005E8BF0(i, corona->seed) != 0) {
            continue;
        }
        const CEntityLight* light = (const CEntityLight*)corona->light;
        if (light == nullptr) {
            continue;
        }
        bool lit = light->isRealLight ? light->isOn : light->visible;
        if (!lit) {
            continue;
        }

        const float* colour = LightColour(light);  // the original does not check for a missing light either
        AT(int32_t, corona, 0x34) = (int32_t)(colour[0] * 255.0);
        AT(int32_t, corona, 0x38) = (int32_t)(colour[1] * 255.0);
        AT(int32_t, corona, 0x3C) = (int32_t)(colour[2] * 255.0);

        state.screenPosition = {0.0f, 0.0f, 0.0f, 0.0f};
        state.unkVector34 = {0.0f, 0.0f, 0.0f, 0.0f};
        state.unkVector60 = {0.0f, 0.0f, 0.0f, 0.0f};
        AT(CoronaRenderState*, corona, 0x60) = &state;
        CCoronas_t_RenderCorona_005E99B0(camera, corona);
    }

    if (g_Paused_0078949C == 0) {
        g_CoronaAnimation_00791CF8 = (float)(g_CoronaAnimation_00791CF8 + 1.5);
    }
}

// ---- particle effects ----

// Brings dead particles back to life, one each time the creation delay has passed.
// @fn 0x005EA780 void(ecx,s0)
extern "C" void CParticleEffect_EmitParticles_005EA780(CParticleEffect* self, float deltaTime)
{
    self->creationTimer = self->creationTimer - deltaTime;
    while (self->creationTimer < 0.0f) {
        // look for a dead particle, starting after the last one used
        Particle_t** particles = (Particle_t**)self->particles;
        uint32_t tried = 0;
        do {
            const Particle_t* particle = particles[self->nextParticle];
            if (!(particle->timeLeft > 0.0f) && particle->state == kParticleDead) {
                break;
            }
            tried++;
            self->nextParticle = (self->nextParticle + 1) % self->numParticles;
        } while (tried <= self->numParticles);

        const Particle_t* particle = particles[self->nextParticle];
        if (particle->timeLeft <= 0.0f && particle->state == kParticleDead) {
            CallThis<void>(VFUNC(self, kVfSpawnParticle), self, self->nextParticle);
            void* creationDelay = self->creationDelayMethod;
            self->deadParticles--;
            self->creationTimer = CallC<float>(creationDelay, self) + self->creationTimer;
            self->nextParticle = (self->nextParticle + 1) % self->numParticles;
        } else {
            // all alive: try again next time
            self->creationTimer = deltaTime + self->creationTimer;
        }
    }
}

// Fades a particle from the start colour to the end colour over its life.
// @fn 0x005EA910 void(ecx,s0,s1)
extern "C" void CParticleEffect_UpdateParticleColour_005EA910(CParticleEffect* self, uint32_t index, float deltaTime)
{
    const Particle_t* particle = GetParticle(self, index);
    double left = (double)particle->timeLeft / particle->totalTime;

    uint8_t colour[4];
    for (int32_t i = 0; i < 4; i++) {
        int32_t difference = self->startColour[i] - self->endColour[i];
        colour[i] = (uint8_t)(int32_t)(difference * left + self->endColour[i]);
    }

    for (int32_t corner = 0; corner < 4; corner++) {
        ParticleVertex* vertex = (ParticleVertex*)self->vertices + index * 4 + corner;
        for (int32_t i = 0; i < 4; i++) {
            vertex->colour[i] = colour[i];
        }
    }
}

// Reads the effect's section of the effect file. Returns 0 if its texture is not given or not found.
// @fn 0x005EAB80 eax(ecx)
extern "C" int32_t CParticleEffect_LoadFromIni_005EAB80(CParticleEffect* self)
{
    String_t key;
    char textureName[200];
    char maskName[200];  // read but never used

    String_t_String_t_005FDDF0(&key, 0x20);
    textureName[0] = '\0';
    maskName[0] = '\0';
    while (CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, &key)) {
        if (String_t_Equals_005FDA80(&key, "TEXTURE_FILE")) {
            CIniFileHandler_ReadCString_0053B6F0(&g_IniFileHandler_006ECD10, textureName);
        } else if (String_t_Equals_005FDA80(&key, "TEXTURE_MASK_FILE")) {
            CIniFileHandler_ReadCString_0053B6F0(&g_IniFileHandler_006ECD10, maskName);
        } else {
            CallThis<void>(VFUNC(self, kVfReadParameter), self, &key);
        }
    }

    int32_t loaded = 0;
    if (textureName[0] != '\0') {
        self->texture = TextureDictionary_t_FindTexture_005CA510(g_CurrentTextureDictionary_007897B0, textureName);
        loaded = self->texture != nullptr;
    }
    String_t_Dtor_005FDB40(&key);
    return loaded;
}

// The number of a blend mode in the effect file; an unknown name counts as BLENDSRCCOLOUR.
// @fn 0x005EACA0 eax(s0)
extern "C" int32_t CParticleEffect_ParseBlendMode_005EACA0(String_t* name)
{
    if (String_t_Equals_005FDA80(name, "BLENDZERO")) {
        return 1;
    }
    if (String_t_Equals_005FDA80(name, "BLENDONE")) {
        return 2;
    }
    if (String_t_Equals_005FDA80(name, "BLENDSRCCOLOUR")) {
        return 3;
    }
    if (String_t_Equals_005FDA80(name, "BLENDINVSRCCOLOUR")) {
        return 4;
    }
    if (String_t_Equals_005FDA80(name, "BLENDSRCALPHA")) {
        return 5;
    }
    if (String_t_Equals_005FDA80(name, "BLENDINVSRCALPHA")) {
        return 6;
    }
    if (String_t_Equals_005FDA80(name, "BLENDDESTALPHA")) {
        return 7;
    }
    if (String_t_Equals_005FDA80(name, "BLENDINVDESTCOLOUR")) {
        return 10;
    }
    if (String_t_Equals_005FDA80(name, "BLENDSRCALPHASAT")) {
        return 11;
    }
    if (String_t_Equals_005FDA80(name, "BLENDDESTCOLOUR")) {
        return 9;
    }
    return String_t_Equals_005FDA80(name, "BLENDINVDESTALPHA") ? 8 : 3;
}

// A vector of the given length in a random direction.
// @fn 0x005EADC0 void(s0,s1)
extern "C" void RandomVecInSphere_005EADC0(float radius, Vec3* out)
{
    out->x = (float)(RandomTenBits() - 0.5);
    out->y = (float)(RandomTenBits() - 0.5);
    out->z = (float)(RandomTenBits() - 0.5);
    Normalise(out);
    Vec3_Scale_0060D860(out, out, radius);
}

// A random position in the effect's box, which is centred on its position.
// @fn 0x005EB060 void(s0,s1)
extern "C" void CParticleEffect_GeneratePositionBox_005EB060(CParticleEffect* self, Vec4* out)
{
    Vec4 centre = {self->position[0], self->position[1], self->position[2], 0.0f};
    if (self->parentMatrix != nullptr) {
        centre = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_TransformBy_00580410(&centre, (const Vec4*)self->position, self->parentMatrix);
    }

    double halfX = self->dimensions[0] * 0.5;
    double halfY = self->dimensions[1] * 0.5;
    double halfZ = self->dimensions[2] * 0.5;
    Vec4 min = {(float)(centre.x - halfX), (float)(centre.y - halfY), (float)(centre.z - halfZ), 0.0f};
    Vec4 max = {(float)(centre.x + halfX), (float)(centre.y + halfY), (float)(centre.z + halfZ), 0.0f};
    RandomVecInBox_005EA510(&min, &max, out);
}

// A vector of the length `speed` along the direction, moved by `radius` in a random direction that
// leans towards it. Leaves the direction normalised.
// @fn 0x005EB460 void(s0,s1,s2,s3)
extern "C" void RandomVecInCone_005EB460(Vec3* direction, float speed, float radius, Vec3* out)
{
    Vec3_Scale_0060D860(direction, direction, 0.5f);
    float random = RandomTenBits();
    out->x = (float)(random + (direction->x - 0.5));
    random = RandomTenBits();
    out->y = (float)(random + (direction->y - 0.5));
    random = RandomTenBits();
    out->z = (float)(random + (direction->z - 0.5));
    Normalise(out);
    Vec3_Scale_0060D860(out, out, radius);

    Normalise(direction);
    Vec4 along = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&along, direction, speed);
    Vec3_Add_0060D800(out, out, &along);
}

// Slows a particle down, adds the effect's own motion to its velocity and moves it.
// @fn 0x005EB5D0 void(ecx,s0,s1)
extern "C" void CParticleEffect_UpdateParticleMotion_005EB5D0(CParticleEffect* self, uint32_t index, float deltaTime)
{
    float* velocity = GetParticle(self, index)->velocity;
    Vec3_Scale_0060D860(velocity, velocity, (float)(1.0 - self->resistance));

    Vec4 acceleration = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&acceleration, self->motion, deltaTime);
    velocity = GetParticle(self, index)->velocity;
    Vec3_Add_0060D800(velocity, velocity, &acceleration);

    Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&step, GetParticle(self, index)->velocity, deltaTime);
    float* position = GetParticle(self, index)->position;
    Vec3_Add_0060D800(position, position, &step);
}

// Sizes a particle: it starts at the effect's size and ends at that size times the expansion.
// @fn 0x005EB6A0 void(ecx,s0)
extern "C" void CParticleEffect_UpdateParticleExpansion_005EB6A0(CParticleEffect* self, uint32_t index)
{
    if ((g_ExpansionOneGuard_007942A0 & 1) == 0) {
        g_ExpansionOneGuard_007942A0 |= 1;
        g_ExpansionOne_00794290 = {1.0f, 1.0f, 1.0f, 0.0f};
        atexit(Sub_00637190);
    }

    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, &g_ExpansionOne_00794290, self->expansion);

    const Particle_t* particle = GetParticle(self, index);
    float left = particle->timeLeft / particle->totalTime;
    Vec4 remaining = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&remaining, &difference, left);

    Vec4 scale = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&scale, self->expansion, &remaining);
    GetParticle(self, index)->width = self->width * scale.x;
    GetParticle(self, index)->height = self->height * scale.y;
}

// One step of the effect: new particles, the movement of the old ones, and the effect's own time.
// @fn 0x005EB840 void(ecx,s0)
extern "C" void CParticleEffect_Update_005EB840(CParticleEffect* self, float deltaTime)
{
    if (self->stopping == 0 && self->loop != 0) {
        CParticleEffect_EmitParticles_005EA780(self, deltaTime);
    }

    if (self->maxTime > self->elapsed) {
        CParticleEffect_UpdateParticles_005EB7B0(self, deltaTime);
        self->elapsed = deltaTime + self->elapsed;
    } else {
        self->elapsed = 0.0f;
        if (self->loop == 0) {
            for (uint32_t i = 0; i < self->numParticles; i++) {
                CallThis<void>(VFUNC(self, kVfSpawnParticle), self, i);
            }
        }
    }

    // a duration of -1 never ends
    if (self->duration != -1.0f) {
        if (self->duration > 0.0f) {
            self->duration = self->duration - deltaTime;
        } else {
            self->duration = -1.0f;
            self->stopping = 1;
        }
    }
    CallThis<void>(VFUNC(self, kVfBuildQuads), self);
}

// Places the corners of every particle's quad so that it faces the camera.
// @fn 0x005EB920 void(ecx)
extern "C" void CParticleEffect_BuildQuads_005EB920(CParticleEffect* self)
{
    const Matrix* camera = &((const Frame_t*)g_Camera_00789488->frame)->local;
    ParticleVertex* vertices = (ParticleVertex*)self->vertices;

    for (uint32_t i = 0; i < self->numParticles; i++, vertices += 4) {
        Vec4 right = {camera->m[0][0], camera->m[0][1], camera->m[0][2], camera->m[0][3]};
        Vec4 up = {camera->m[1][0], camera->m[1][1], camera->m[1][2], camera->m[1][3]};
        Vec3_Scale_0060D860(&up, &up, GetParticle(self, i)->height);
        Vec3_Scale_0060D860(&right, &right, GetParticle(self, i)->width);

        const float* centre = GetParticle(self, i)->position;
        vertices[0].position = {(float)((double)centre[0] + right.x + up.x), (float)((double)centre[1] + right.y + up.y),
                                (float)((double)centre[2] + right.z + up.z)};
        vertices[1].position = {(float)((double)centre[0] + right.x - up.x), (float)((double)centre[1] + right.y - up.y),
                                (float)((double)centre[2] + right.z - up.z)};
        vertices[2].position = {(float)((double)centre[0] - right.x - up.x), (float)((double)centre[1] - right.y - up.y),
                                (float)((double)centre[2] - right.z - up.z)};
        vertices[3].position = {(float)((double)centre[0] - right.x + up.x), (float)((double)centre[1] - right.y + up.y),
                                (float)((double)centre[2] - right.z + up.z)};
    }
}

// A random position in a cone that starts at the effect's position.
// @fn 0x005EBBA0 void(s0,s1)
extern "C" void CParticleEffect_GeneratePositionCone_005EBBA0(CParticleEffect* self, Vec4* out)
{
    if (self->parentMatrix != nullptr) {
        Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_RotateBy_00580390(&direction, (const Vec4*)self->direction, self->parentMatrix);
        Vec3_TransformBy_00580410(&position, (const Vec4*)self->position, self->parentMatrix);
        RandomVecInCone_005EB460((Vec3*)&direction, self->speed, self->radius, (Vec3*)out);
        Vec3_Add_0060D800(out, out, &position);
        return;
    }
    RandomVecInCone_005EB460((Vec3*)self->direction, self->speed, self->radius, (Vec3*)out);
    Vec3_Add_0060D800(out, out, self->position);
}

static void SetVector(float* v, float x, float y, float z, float w)
{
    v[0] = x;
    v[1] = y;
    v[2] = z;
    v[3] = w;
}

static void SetEffectDefaults(CParticleEffect* self, int32_t type)
{
    self->vtable = (void**)vt_CSpecialEffect_0066C944;
    String_t_String_t_005FDA60(&self->name);
    self->type = type;
    self->vtable = (void**)vt_CParticleEffect_0066CA38;

    self->minCreationDelay = -1.0f;
    self->maxCreationDelay = -1.0f;
    self->duration = 0.0f;
    self->minTime = 0.0f;
    self->maxTime = 0.0f;
    self->elapsed = 0.0f;
    self->numParticles = 0;
    self->texture = nullptr;
    self->width = 1.0f;
    self->height = 1.0f;
    self->speed = 1.0f;
    SetVector(self->direction, 0.0f, 0.0f, 1.0f, 0.0f);
    SetVector(self->position, 0.0f, 0.0f, 0.0f, 0.0f);
    self->parentMatrix = nullptr;
    SetVector(self->dimensions, 0.0f, 0.0f, 0.0f, 0.0f);
    self->radius = 10.0f;
    SetVector(self->expansion, 1.0f, 1.0f, 1.0f, 0.0f);
    SetVector(self->rotation, 0.0f, 0.0f, 0.0f, 0.0f);
    for (int32_t i = 0; i < 4; i++) {
        self->startColour[i] = 0xFF;
        self->endColour[i] = 0xFF;
    }
    self->fadeDelay = 0.0f;
    SetVector(self->motion, 0.0f, 0.0f, 0.0f, 0.0f);
    self->resistance = 0.0f;
    self->loop = 0;
    self->stopping = 0;
    self->deadParticles = 0;
    AT(float, self, 0xC0) = 141.0f;
    AT(float, self, 0xC4) = 100.0f;
    AT(float, self, 0xC8) = 130.0f;
    AT(float, self, 0xD0) = 145.0f;
    AT(float, self, 0xD4) = 105.0f;
    AT(float, self, 0xD8) = 139.0f;
    self->nextParticle = 0;
    self->pauseCycle = 0.0f;
    self->pauseLength = 0.0f;
    self->srcBlend = 5;  // BLENDSRCALPHA
    self->destBlend = 2;  // BLENDONE
    self->particles = nullptr;
    self->pauseStart = 0.0f;
    self->pauseEnd = 0.0f;
    self->vertices = nullptr;
    self->aliveState = 0;
    // creationTimer is left as it was
    self->velocityMethod = (void*)CParticleEffect_GenerateVelocityCone_005EBB20;
    self->positionMethod = (void*)CParticleEffect_GeneratePositionFixed_005EA420;
    self->creationDelayMethod = (void*)CParticleEffect_GenerateDelayRandom_005EB180;
    self->timeMethod = (void*)CParticleEffect_GenerateTimeRandom_005EB160;
}

// The constructor for the classes made from it, which give their own type.
// @fn 0x005EBC60 eax(ecx,s0)
extern "C" CParticleEffect* CParticleEffect_CParticleEffect_005EBC60(CParticleEffect* self, int32_t type)
{
    SetEffectDefaults(self, type);
    return self;
}

// The constructor of a plain particle effect.
// @fn 0x005EBE30 eax(ecx)
extern "C" CParticleEffect* CParticleEffect_CParticleEffect_005EBE30(CParticleEffect* self)
{
    SetEffectDefaults(self, kEffectParticle);
    return self;
}

// ---- debris ----

// Draws the corona of the light a flare carries, in the light's colour.
// @fn 0x005ECAB0 void(ecx)
extern "C" void CDebris_t_RenderLightCorona_005ECAB0(CDebris_t* self)
{
    const CEntityLight* light = (const CEntityLight*)self->light;
    if (light == nullptr || !light->isOn) {
        return;
    }

    const float* lightColour = LightColour(light);  // the original does not check for a missing light either
    uint8_t colour[4];
    colour[0] = (uint8_t)(int32_t)(lightColour[0] * 255.0);
    colour[1] = (uint8_t)(int32_t)(lightColour[1] * 255.0);
    colour[2] = (uint8_t)(int32_t)(lightColour[2] * 255.0);
    colour[3] = 0xFF;
    CCoronas_t_RenderSingle_005E9610(
        ClumpPosition(self->clump), colour, 1.0f, g_DebrisCoronaTexture_0075C068, g_Camera_00789488);
}

// Marks an arrow lying around with a corona, and gives it back to a player who stands near it.
// @fn 0x005ECD30 void(ecx)
extern "C" void CDebris_t_CheckPlayerPickup_005ECD30(CDebris_t* self)
{
    if (self->active != 0 || self->type != kDebrisArrow || self->attachedEntity != nullptr) {
        return;
    }

    if (g_NightVisionFilterEnabled_0075B168 == 0) {
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        AddCorona_00541400(self->clump, offset, 0.8f, 60, 30, 0);
    }

    const Vec4* arrowPosition = ClumpPosition(self->clump);
    CPlayer* player = g_Player_00789490;
    Vec4 chestOffset = {0.0f, 1.3f, 0.0f, 0.0f};
    Vec4 chest = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&chest, ClumpPosition(player->clump), &chestOffset);
    Vec4 distance = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&distance, &chest, arrowPosition);
    if (!(Vec3_LengthSquared_0060DA30(&distance) < 1.959999918937683)) {  // 1.4 squared
        return;
    }

    CWeaponCollectable* item = CInventory_FindItemByTypeId2_005726F0(player->inventory, kItemCrossbow);
    if (item == nullptr) {
        return;
    }
    CAmmoWeapon* weapon = (CAmmoWeapon*)item->primaryShot;
    if (item == CCharacter_GetCurrentInventoryItem_00421A6F(player) &&
        CPedTorsoAnim_t_IsReloading_004A7700(player->m_pTorsoAnim) != 0) {
        return;
    }
    if (CAmmoWeapon_AddReserveAmmo_00603830(weapon, 1) != 0) {
        cDMAudio_PlayFrontEndSound_004C5540(kFrontEndSoundPickup, -1.0f);
        self->pickedUp = 1;
    }
}

// Leaves a few sparks along the way a burning flare has come since the last update.
// @fn 0x005ED0F0 void(ecx)
extern "C" void CDebris_t_EmitFlareSparks_005ED0F0(CDebris_t* self)
{
    if ((double)self->lightFadeTime + self->lightTime < AT(float, self, 0x7C)) {
        return;
    }

    Vec4 movement = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&movement, ClumpPosition(self->clump), self->previousPosition);
    if (Vec3IsZero_0041A300((const Vec3*)&movement) != 0) {
        return;
    }

    for (int32_t n = 0; n < kSparksPerUpdate; n++) {
        Vec4 jitter = {0.0f, 0.0f, 0.0f, 0.0f};
        jitter.x = (float)(RandomByte() * (double)0.15f / 255.0);
        jitter.y = (float)(RandomByte() * (double)0.15f / 255.0);
        jitter.z = (float)(RandomByte() * (double)0.15f / 255.0);

        Vec4 along = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&along, &movement, (float)(n * 0.25));
        Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&point, self->previousPosition, &along);
        Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&position, &point, &jitter);

        for (int32_t i = 0; i < kNumFlareSparks; i++) {
            FlareSpark* spark = (FlareSpark*)self->trail + i;
            if (!spark->active) {
                spark->active = true;
                spark->position = position;
                float angle = (float)(RandomByte() * 360.0 / 255.0);
                ((FlareSpark*)self->trail)[i].angle = angle;
                float random = (float)(RandomByte() / 255.0);
                ((FlareSpark*)self->trail)[i].random = random;
                ((FlareSpark*)self->trail)[i].age = 0.0f;
                break;
            }
        }
    }
}

// ---- crows and rats ----

// Puts a new crow within a square of twice the radius around the position. The caller makes sure
// that one of the six is free.
// @fn 0x005EE860 void(s0,s1)
extern "C" void CVermin_t_AddCrow_005EE860(const Vec4* position, float radius)
{
    int32_t slot = 0;
    while (g_Crows_007942BC[slot].active != 0) {
        slot++;
    }
    Crow_t* crow = &g_Crows_007942BC[slot];

    SetVector(crow->position, position->x, position->y, position->z, position->w);
    float low = -radius;
    float offset = (float)((double)RandomFloat_00401040() * ((double)radius - low) + low);
    crow->position[0] = crow->position[0] + offset;
    crow->position[1] = (float)(crow->position[1] + (double)0.2f);
    offset = (float)((double)RandomFloat_00401040() * ((double)radius - low) + low);
    crow->position[2] = crow->position[2] + offset;

    crow->heading = (float)(RandomFloat_00401040() * (double)6.28f);
    AT(int32_t, crow, 0x40) = 0x200;
    AT(int32_t, crow, 0x3C) = 0;
    crow->active = 1;
    crow->state = 0;
    crow->clump = ModelList_t_CloneByName_005BC300(&g_ModelList_006ECE38, "CJ_CROW");
    g_NumCrows_007942B8++;
}

// Kills a rat: a splat, some blood, and its place is free again.
// @fn 0x005EED00 void(ecx)
extern "C" void Rat_t_Kill_005EED00(Rat_t* self)
{
    cDMAudio_PlayEnvSoundAtPosition_00420776(self->position, kBankEnvironment, "BRAIN_SPLAT", 40, 20);

    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (matrix != nullptr) {
        for (int32_t row = 0; row < 4; row++) {
            SetVector(matrix->m[row], 0.0f, 0.0f, 0.0f, 0.0f);
        }
        matrix->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(matrix);
    Matrix_SetIdentity_0057E390(matrix);
    matrix->m[3][0] = self->position[0];
    matrix->m[3][1] = self->position[1];
    matrix->m[3][2] = self->position[2];
    FxSystem_t* blood = FxManager_t_CreateFxSystem_0057A950(&g_FxManager_0076BF38, "FXRAT1", matrix, nullptr, 0);
    if (blood != nullptr) {
        FxSystem_t_PlayAndKill2_0057C8C0(blood);
    }
    Mem_Free_00580EF0(matrix);

    CDecals_t_Add_005E6190((const Vec4*)self->position, nullptr, nullptr, 0.7f, 0.9f, 0.0f, 359.0f, -1, -1, -1, -1,
                           -1.0f, kDecalRatBlood, true, 1.0f, 90.0f);

    g_RatWasKilled_007942B1 = 1;
    g_KilledRatPosition_007942D0 = {self->position[0], self->position[1], self->position[2], self->position[3]};
    self->active = 0;
    if (self->clump != nullptr) {
        Clump_t_Destroy_005BC140((Clump_t*)self->clump);
        self->clump = nullptr;
    }
    g_NumRats_007942AC--;
}
