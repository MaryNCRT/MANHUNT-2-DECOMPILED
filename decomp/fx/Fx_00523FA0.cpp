// Particle effects: emitters, their infos (emission, movement and render), and the queued coronas.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxEmissionInfo_t.h"
#include "mh2/classes/FxEmitterBP_c.h"
#include "mh2/classes/FxEmitter_c.h"
#include "mh2/classes/FxInfoManager_t.h"
#include "mh2/classes/FxInfo_c.h"
#include "mh2/classes/FxInterpInfo32_c.h"
#include "mh2/classes/FxInterpInfoFloat_c.h"
#include "mh2/classes/FxInterpInfoU255_c.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxMemoryBlock_t.h"
#include "mh2/classes/FxMemoryPool_t.h"
#include "mh2/classes/FxParticle_t.h"
#include "mh2/classes/FxPrtMult_t.h"
#include "mh2/classes/FxRenderInfo_t.h"
#include "mh2/classes/FxSystemBP_t.h"
#include "mh2/classes/FxSystem_t.h"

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

// What the movement infos change; the particle's position and velocity are copied in and out.
struct FxMovementInfo {
    Vec4 position;
    Vec4 velocity;
    const Matrix* matrix;  // of the particle's system
};
MH2_SIZE(FxMovementInfo, 0x24);

// The emission values as the emitters keep them: the vectors have a fourth component, which makes
// this one float longer than FxEmissionInfo_t.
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

// A glow to draw at the end of the frame.
struct CoronaRequest {
    Vec4 position;
    float size;
    int32_t red;
    int32_t green;
    int32_t blue;
    float distance;  // to the camera
};
MH2_SIZE(CoronaRequest, 0x24);

// Who a piece of debris comes from; the constructor copies it to CDebris_t + 0x30.
struct DebrisSource {
    bool isWeapon;
    bool isPlayersWeapon;
    bool unknown2;
    int32_t entityId;
};
MH2_SIZE(DebrisSource, 8);

enum { MAX_QUEUED_CORONAS = 32 };

// Room for the channels of any info.
enum { MAX_CHANNELS = 16 };

// Byte offsets in the info classes' vtable.
enum { VT_INFO_LOAD = 4, VT_INFO_GET_VALUE = 0xC, VT_INFO_IS_CONSTANT = 0x10 };

// CEntity::classFlags, all bits set.
enum { CLASS_PLAYER = 0x20F, CLASS_WEAPON = 0x3001 };

enum { DEBRIS_BLOOD_EMITTER = 12 };

enum {
    STATE_TEXTURE_ADDRESS = 2,
    STATE_DEPTH_TEST = 6,
    STATE_DEPTH_WRITE = 8,
    STATE_9 = 9,  // SetRenderState ignores it
    STATE_ALPHA_BLEND = 12,
    STATE_FOG = 21,
    STATE_CULL_MODE = 41
};
enum { BLEND_ONE = 2, BLEND_SRC_ALPHA = 5 };
enum { CULL_NONE = 1 };

// FxSystem_t::playStatus and killStatus.
enum { FX_NOT_UPDATED = 2 };
enum { FX_KILL_NOW = 2, FX_KILL_3 = 3 };

extern "C" {
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x004E1150 void()
void NullStub_004E1150();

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
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00575CE0 void(s0,s1,s2,s3)
void ClosestPointOnSegment_00575CE0(void* out, const void* a, const void* b, const void* point);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* out, const Matrix* a, const Matrix* b);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x005ED660 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b)
CDebris_t* CDebris_t_CDebris_t_005ED660(void* memory, int32_t type, const DebrisSource* source, void* clump,
                                        const Vec4* position, const Matrix* matrix, const Vec4* velocity,
                                        const Vec4* maxAngularVelocity, float radius, float bounce, float field5C,
                                        float restTimer, float renderDelay, word_t updateCallback, bool visible);

// @abi 0x006094C0 void()
void PushBlendState_006094C0();
// @abi 0x006094F0 eax()
word_t PopBlendState_006094F0();
// @abi 0x00609480 eax(s0,s1)
word_t SetBlendFunc_00609480(word_t source, word_t destination);
// @abi 0x00609600 void(s0,s1)
void PushSetRenderState_00609600(word_t state, word_t value);
// @abi 0x006095E0 void()
void PopAllRenderStates_006095E0();
// @abi 0x00541540 void(s0:4,s4,s5,s6,s7,s8)
void DrawCorona_00541540(Vec4 position, float size, int32_t red, int32_t green, int32_t blue, float distance);

// @abi 0x0057DB00 void()
void FxDestroyTexDictionary_0057DB00();
// @abi 0x0057B920 void(ecx)
void FxManager_t_DestroyAllFxSystems_0057B920(FxManager_t* self);
// @abi 0x0057A2A0 void(ecx)
void List_t_Clear_0057A2A0(void* list);
// @abi 0x0057A220 void(ecx,s0)
void List_t_RemoveItem_0057A220(void* list, void* item);
// @abi 0x0057A4A0 void(ecx,s0)
void FxManager_t_ReturnParticle_0057A4A0(FxManager_t* self, FxParticle_t* particle);
// @abi 0x0057A4D0 void(ecx)
void FxMemoryPool_t_FreeRaw_0057A4D0(FxMemoryPool_t* self);
// @abi 0x0057AAC0 void(ecx)
void FxMemoryPool_t_FreeSystemBPs_0057AAC0(FxMemoryPool_t* self);
// @abi 0x0057A6C0 void(ecx)
void FxMemoryPool_t_FreeWithVirtualDtor_0057A6C0(FxMemoryPool_t* self);
// @abi 0x0057AB80 void(ecx)
void FxMemoryPool_t_FreeWithHeader_0057AB80(FxMemoryPool_t* self);
// @abi 0x0057CB80 eax(ecx,s0)
void* FxMemoryPool_t_AllocPointers_0057CB80(FxMemoryPool_t* self, int32_t count);

// @abi 0x0057CA00 void(ecx,s0)
void FxSystem_t_GetCompositeMatrix_0057CA00(FxSystem_t* self, Matrix* out);
// @abi 0x0057C380 void(ecx,s0)
void FxPrimBP_c_GetMatrix_0057C380(FxPrimBP_c* self, Matrix* out);
// @abi 0x004135F6 void(ecx,s0,s1,s2,s3,s4,s5)
void FxEmitter_c_CreateParticle_004135F6(FxEmitter_c* self, const EmissionValues* emission, Matrix* matrix,
                                         const Vec4* velocity, float deltaTime, const FxPrtMult_t* multipliers,
                                         int32_t isLocalSpace);
// @abi 0x005752B0 void(ecx,s0,s1,s2,s3,s4)
void FxInfoManager_t_ProcessMovementInfo_005752B0(FxInfoManager_t* self, float time, float deltaTime, float length,
                                                  int32_t constantRate, FxMovementInfo* out);
// @abi 0x00579B80 void(ecx,s0,s1)
void FxInterpInfo32_c_GetVal_00579B80(FxInterpInfo32_c* self, float* values, float time);
// @abi 0x005795E0 void(ecx,s0,s1)
void FxInterpInfoFloat_c_GetVal_005795E0(FxInterpInfoFloat_c* self, float* values, float time);
// @abi 0x005796F0 st0(ecx,s0,s1,s2)
float FxInterpInfoFloat_c_GetValIntegrated_005796F0(FxInterpInfoFloat_c* self, int32_t channel, float time, float deltaTime);
// @abi 0x00579A00 void(ecx,s0,s1)
void FxInterpInfoU255_c_GetVal_00579A00(FxInterpInfoU255_c* self, float* values, float time);

// @abi 0x0057DA60 eax(s0,s1,s2)
word_t FxReadFile_0057DA60(word_t file, void* buffer, word_t size);
// A member of FxInfoManager_t that does not use its `this`.
// @abi 0x00579010 eax(s0)
FxInfo_c* FxInfoManager_t_CreateInfo_00579010(int32_t type);
// @abi 0x00579320 eax(s0,s1,s2)
FxInfo_c** PartitionInfos_00579320(FxInfo_c** first, FxInfo_c** last, void* predicate);
// @abi 0x00575170 eax(ecx)
word_t FxInfo_c_IsEmissionInfo_00575170(FxInfo_c* self);
// @abi 0x00575180 eax(ecx)
word_t FxInfo_c_IsMovementInfo_00575180(FxInfo_c* self);
// Defined in BloodSplatConfig_t_GetSingleton_007CD9C0.cpp.
// @abi 0x00575190 eax(ecx)
int32_t FxInfo_c_IsRenderInfo_00575190(const FxInfo_c* self);

extern int32_t g_NumQueuedCoronas_0075B74C;
extern CoronaRequest g_QueuedCoronas_0075B938[MAX_QUEUED_CORONAS];
extern Camera_t* g_Camera_00789488;
extern FxManager_t g_FxManager_0076BF38;
}

// FxManager_t::pools, by what is known of their contents.
enum { POOL_POINTERS = 6, POOL_7 = 7, POOL_SYSTEM_BPS = 8, POOL_9 = 9, POOL_10 = 10, POOL_FIRST_INFO = 11, POOL_COUNT = 36 };

static inline Matrix MakeIdentityRowW()
{
    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    return matrix;
}

// Scales v to length 1 unless every component is (nearly) zero.
static inline void NormaliseIfNotZero(Vec4* v)
{
    const float EPSILON = 0.00001f;
    bool nearZero = __builtin_fabsf(v->x) <= EPSILON && __builtin_fabsf(v->y) <= EPSILON && __builtin_fabsf(v->z) <= EPSILON;
    if (!nearZero) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

// From -1 up to (not including) 1, in 10000 steps.
static inline float RandomSigned()
{
    return (float)(((uint32_t)Random_00401000() % 10000) * (double)0.0002f - 1.0);
}

static inline Vec4 RandomDirection()
{
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    direction.x = RandomSigned();
    direction.y = RandomSigned();
    direction.z = RandomSigned();
    NormaliseIfNotZero(&direction);
    return direction;
}

// Creates the emitter for blood that drips from a weapon during an execution. Null without a clump.
// @fn 0x00523FA0 eax(s0,s1,s2)
extern "C" CDebris_t* CreateBloodEmitter_00523FA0(CWeaponCollectable* weapon, const Matrix* matrix, void* clump)
{
    if (!clump) {
        return nullptr;
    }

    // One unit along x from the weapon.
    Vec4 position = *(const Vec4*)((Clump_t*)weapon->clump)->rootFrame->local.m[3];
    const Vec4 offset = {1.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&position, &position, &offset);

    const Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    const Vec4 maxAngularVelocity = {0.0f, 0.0f, 0.0f, 0.0f};

    DebrisSource source;
    source.isWeapon = (weapon->classFlags & CLASS_WEAPON) == CLASS_WEAPON;
    source.isPlayersWeapon = false;
    source.unknown2 = false;
    source.entityId = 0;
    if (source.isWeapon) {
        const CEntity* ped = (const CEntity*)((CWeapon*)weapon->primaryShot)->ped;
        source.isPlayersWeapon = (ped->classFlags & CLASS_PLAYER) == CLASS_PLAYER;
    }
    source.entityId = weapon->soundEntityId;

    void* memory = Mem_Alloc_00580ED0(0xEC);
    if (!memory) {
        return nullptr;
    }
    return CDebris_t_CDebris_t_005ED660(memory, DEBRIS_BLOOD_EMITTER, &source, clump, &position, matrix, &velocity,
                                        &maxAngularVelocity, 0.007f, 0.25f, 0.0f, 0.0f, 0.0f, 0, true);
}

// Queues a glow at an offset (in world axes) from a clump, if it is within 50 units of the camera.
// @fn 0x00541400 void(s0,s1:4,s5,s6,s7,s8)
extern "C" void AddCorona_00541400(const Clump_t* clump, Vec4 offset, float size, int32_t red, int32_t green, int32_t blue)
{
    Frame_t* frame = clump->rootFrame;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    Vec4 position = *(const Vec4*)frame->world.m[3];
    Vec3_Add_0060D800(&position, &position, &offset);

    Vec4 cameraPosition = *(const Vec4*)((Frame_t*)g_Camera_00789488->frame)->local.m[3];
    Vec4 toCorona = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toCorona, &position, &cameraPosition);
    float distance = Vec3_Length_0060DA40(&toCorona);

    if (distance < 50.0f && g_NumQueuedCoronas_0075B74C < MAX_QUEUED_CORONAS) {
        CoronaRequest* corona = &g_QueuedCoronas_0075B938[g_NumQueuedCoronas_0075B74C++];
        corona->position = position;
        corona->size = size;
        corona->red = red;
        corona->green = green;
        corona->blue = blue;
        corona->distance = distance;
    }
}

// Draws the queued glows with additive blending and empties the queue.
// @fn 0x005434E0 void()
extern "C" void DrawCoronas_005434E0()
{
    if (g_NumQueuedCoronas_0075B74C == 0) {
        return;
    }

    PushBlendState_006094C0();
    SetBlendFunc_00609480(BLEND_ONE, BLEND_ONE);
    PushSetRenderState_00609600(STATE_ALPHA_BLEND, 1);
    PushSetRenderState_00609600(STATE_FOG, 0);
    PushSetRenderState_00609600(STATE_CULL_MODE, CULL_NONE);
    PushSetRenderState_00609600(STATE_DEPTH_WRITE, 0);
    PushSetRenderState_00609600(STATE_DEPTH_TEST, 1);
    PushSetRenderState_00609600(STATE_TEXTURE_ADDRESS, 1);
    PushSetRenderState_00609600(STATE_9, 0);
    SetBlendFunc_00609480(BLEND_SRC_ALPHA, BLEND_ONE);

    for (int32_t i = 0; i < g_NumQueuedCoronas_0075B74C; i++) {
        const CoronaRequest* corona = &g_QueuedCoronas_0075B938[i];
        DrawCorona_00541540(corona->position, corona->size, corona->red, corona->green, corona->blue, corona->distance);
    }

    PopBlendState_006094F0();
    PopAllRenderStates_006095E0();
    g_NumQueuedCoronas_0075B74C = 0;
}

// Shuts the effect manager down: destroys the systems, then frees the particles and every pool.
// @fn 0x00572B70 void()
extern "C" void Fx_t_Exit_00572B70()
{
    FxManager_t* manager = &g_FxManager_0076BF38;

    FxDestroyTexDictionary_0057DB00();
    FxManager_t_DestroyAllFxSystems_0057B920(manager);
    List_t_Clear_0057A2A0(&manager->blueprintsHead);

    // delete[]: the element count is stored in front of the array.
    if (manager->particles) {
        int32_t* count = (int32_t*)manager->particles - 1;
        for (int32_t i = *count - 1; i >= 0; i--) {
            NullStub_004E1150();  // the particle's empty destructor
        }
        Mem_Free_00580EF0(count);
    }
    manager->particles = nullptr;
    List_t_Clear_0057A2A0(&manager->freeParticlesHead);

    Mem_Free_00580EF0(manager->sortEntries);
    void** sortPointers = manager->sortPointers;
    manager->sortEntries = nullptr;
    Mem_Free_00580EF0(sortPointers);
    manager->sortPointers = nullptr;

    for (int32_t i = 0; i < POOL_POINTERS; i++) {
        FxMemoryPool_t_FreeRaw_0057A4D0(&manager->pools[i]);
    }
    FxMemoryPool_t_FreeSystemBPs_0057AAC0(&manager->pools[POOL_SYSTEM_BPS]);
    FxMemoryPool_t_FreeWithVirtualDtor_0057A6C0(&manager->pools[POOL_9]);
    FxMemoryPool_t_FreeRaw_0057A4D0(&manager->pools[POOL_7]);
    FxMemoryPool_t_FreeRaw_0057A4D0(&manager->pools[POOL_POINTERS]);
    FxMemoryPool_t_FreeWithHeader_0057AB80(&manager->pools[POOL_10]);
    for (int32_t i = POOL_FIRST_INFO; i < POOL_COUNT; i++) {
        FxMemoryPool_t_FreeWithVirtualDtor_0057A6C0(&manager->pools[i]);
    }
}

// Rotates v so that its y axis points along `direction`. The other two axes are arbitrary: they come
// from the cross product with a fixed vector.
// @fn 0x00572CA0 void(s0,s1,s2)
extern "C" void RotateVectorToDirection_00572CA0(Vec4* out, const Vec4* v, const Vec4* direction)
{
    const Vec4 reference = {0.4243f, 0.5657f, 0.7071f, 0.0f};
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&right, direction, &reference);
    NormaliseIfNotZero(&right);

    Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&up, direction, &right);

    const Matrix basis = {{
        {right.x, right.y, right.z, 0.0f},
        {direction->x, direction->y, direction->z, 0.0f},
        {up.x, up.y, up.z, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
    Vec3_RotateBy_00580390(out, v, &basis);
}

// Ages and moves a particle. Returns 1 when its life is over (it is then not moved).
// @fn 0x00573DA0 eax(ecx,s0,s1,s2)
extern "C" int32_t FxEmitterBP_c_UpdateParticle_00573DA0(FxEmitterBP_c* self, float deltaTime, FxParticle_t* particle,
                                                         const Matrix* systemMatrix)
{
    const FxSystem_t* system = particle->system;
    deltaTime = (float)(system->timeMult / 1000.0 * deltaTime);
    float age = (float)((double)particle->age + deltaTime);
    particle->age = age;
    if (particle->lifetime <= age) {
        return 1;
    }

    for (int32_t i = 0; i < 3; i++) {
        particle->position[i] = (float)((double)particle->velocity[i] * deltaTime + particle->position[i]);
    }

    FxMovementInfo movement;
    movement.position = *(const Vec4*)particle->position;
    movement.velocity = *(const Vec4*)particle->velocity;
    movement.matrix = systemMatrix;
    FxInfoManager_t_ProcessMovementInfo_005752B0(&self->infoManager, system->time, deltaTime, 0.0f, 0, &movement);
    *(Vec4*)particle->position = movement.position;
    *(Vec4*)particle->velocity = movement.velocity;
    return 0;
}

// Updates all particles of this emitter blueprint and gives dead ones back to the manager.
// Returns how many particles there were before.
// @fn 0x00574670 eax(ecx,s0)
extern "C" int32_t FxEmitterBP_c_Update_00574670(FxEmitterBP_c* self, float deltaTime)
{
    int32_t numParticles = self->numParticles;
    if (numParticles == 0) {
        return 0;
    }

    Matrix matrix = MakeIdentityRowW();
    FxSystem_t* matrixSystem = nullptr;  // whose matrix that is
    FxParticle_t* particle = self->particlesHead;
    while (particle) {
        FxSystem_t* system = particle->system;
        if (system->killStatus == FX_KILL_3) {
            system->killStatus = FX_KILL_NOW;  // it still has particles
        }
        if (system->playStatus != FX_NOT_UPDATED) {
            if (matrixSystem != system) {
                matrixSystem = system;
                FxSystem_t_GetCompositeMatrix_0057CA00(system, &matrix);
            }
            if (FxEmitterBP_c_UpdateParticle_00573DA0(self, deltaTime, particle, &matrix)) {
                FxParticle_t* next = particle->next;
                List_t_RemoveItem_0057A220(&self->particlesHead, particle);
                FxManager_t_ReturnParticle_0057A4A0(&g_FxManager_0076BF38, particle);
                particle = next;
                continue;
            }
        }
        particle = particle->next;
    }
    return numParticles;
}

// Sets the emission values to their defaults and lets the emission infos change them.
// @fn 0x005751F0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoManager_t_ProcessEmissionInfo_005751F0(FxInfoManager_t* self, float time, float deltaTime, float length,
                                                             int32_t constantRate, EmissionValues* out)
{
    // The vectors' fourth components are left alone.
    out->rate = (float)(deltaTime * 10.0);
    out->sizeRadius = 0.0f;
    out->sizeMin.x = 0.0f;
    out->sizeMin.y = 0.0f;
    out->sizeMin.z = 0.0f;
    out->sizeMax.x = 0.0f;
    out->sizeMax.y = 0.0f;
    out->sizeMax.z = 0.0f;
    out->speed = 0.0f;
    out->speedBias = 0.0f;
    out->direction.x = 0.0f;
    out->direction.y = 0.0f;
    out->direction.z = 1.0f;
    out->life = 1.0f;
    out->angleMin = 0.0f;
    out->angleMax = 0.0f;
    out->lifeBias = 0.0f;
    out->position.x = 0.0f;
    out->position.y = 0.0f;
    out->position.z = 0.0f;

    for (FxInfo_c** it = self->infos; it != self->firstMovement;) {
        FxInfo_c* info = *it++;
        CallThis<void>(VFUNC(info, VT_INFO_GET_VALUE), info, time, deltaTime, length, constantRate, out);
    }

    if ((double)out->direction.x + out->direction.y + out->direction.z == 0.0) {
        out->direction.z = 1.0f;
    }
}

// Creates one particle; `local` places it relative to the effect system's parent.
static inline void AddParticle(FxEmitter_c* self, const EmissionValues* emission, const Matrix* local, const Vec4* velocity,
                               float deltaTime, const FxPrtMult_t* multipliers, int32_t isLocalSpace)
{
    Matrix world = MakeIdentityRowW();
    if (self->system->parentMatrix) {
        Matrix_Multiply_00403418(&world, local, self->system->parentMatrix);
    } else {
        Matrix_t_operatorAssign_004ADEE0(&world, local);
    }

    Matrix emitterMatrix = MakeIdentityRowW();
    FxPrimBP_c_GetMatrix_0057C380(self->blueprint, &emitterMatrix);
    Matrix matrix = MakeIdentityRowW();
    Matrix_Multiply_00403418(&matrix, &emitterMatrix, &world);
    FxEmitter_c_CreateParticle_004135F6(self, emission, &matrix, velocity, deltaTime, multipliers, isLocalSpace);
}

// The emission values at the start of the effect.
static inline void GetStartEmission(FxEmitter_c* self, EmissionValues* emission)
{
    const FxSystem_t* system = self->system;
    FxInfoManager_t_ProcessEmissionInfo_005751F0(&self->blueprint->infoManager, 0.0f, 0.0f, system->blueprint->length,
                                                 system->useConstTime, emission);
}

// @fn 0x00574760 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxEmitter_c_AddParticleAtPos_00574760(FxEmitter_c* self, const Vec3* position, const Vec4* velocity,
                                                      float deltaTime, const FxPrtMult_t* multipliers, int32_t isLocalSpace)
{
    EmissionValues emission = {};
    GetStartEmission(self, &emission);

    Matrix local = MakeIdentityRowW();
    Matrix_SetIdentity_0057E390(&local);
    local.m[3][0] = position->x;
    local.m[3][1] = position->y;
    local.m[3][2] = position->z;
    AddParticle(self, &emission, &local, velocity, deltaTime, multipliers, isLocalSpace);
}

// @fn 0x00574A30 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxEmitter_c_AddParticleAtMatrix_00574A30(FxEmitter_c* self, const Matrix* matrix, const Vec4* velocity,
                                                         float deltaTime, const FxPrtMult_t* multipliers, int32_t isLocalSpace)
{
    EmissionValues emission = {};
    GetStartEmission(self, &emission);

    Matrix local = MakeIdentityRowW();
    Matrix_SetIdentity_0057E390(&local);
    Matrix_t_operatorAssign_004ADEE0(&local, matrix);
    AddParticle(self, &emission, &local, velocity, deltaTime, multipliers, isLocalSpace);
}

// Sets the render values to their defaults and applies the render infos that do not change over time.
// @fn 0x00575300 void(ecx,s0,s1,s2,s3)
extern "C" void FxInfoManager_t_ProcessConstRenderInfo_00575300(FxInfoManager_t* self, float deltaTime, float length,
                                                                int32_t constantRate, FxRenderInfo_t* out)
{
    out->sizeX = 0.1f;
    out->sizeY = 0.1f;
    for (int32_t i = 0; i < 4; i++) {
        out->colour[i] = 255;
    }
    out->spriteRect[0] = 0.5f;
    out->spriteRect[1] = -0.5f;
    out->spriteRect[2] = 0.5f;
    out->spriteRect[3] = -0.5f;
    out->hasColourRange = 0;
    out->hasRotation = 0;
    out->isFlat = 0;
    out->rotation = 0.0f;
    out->hasTexCoords = 0;
    out->hasDirection = 0;
    out->useVelocityDirection = 0;

    for (FxInfo_c** it = self->firstRender; it != self->firstAnimTexture;) {
        FxInfo_c* info = *it++;
        if (CallThis<int32_t>(VFUNC(info, VT_INFO_IS_CONSTANT), info)) {
            CallThis<void>(VFUNC(info, VT_INFO_GET_VALUE), info, 0.0f, deltaTime, length, constantRate, out);
        }
    }
}

// The GetValue functions below (vtable slot 3) read an info's keys at a time and apply the result.
// The effect files have z up; y and z are swapped (and one negated) on the way.

// How many particles to emit in this time step.
// @fn 0x00575460 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoEmRate_c_GetValue_00575460(FxInfoWithFloatKeys* self, float time, float deltaTime, float length,
                                                 int32_t constantRate, EmissionValues* out)
{
    float previousTime = (float)((double)time - deltaTime);
    float values[MAX_CHANNELS];
    FxInterpInfoFloat_c_GetVal_005795E0(&self->keys, values, time);
    if (constantRate) {
        out->rate = (float)((double)values[0] * deltaTime);
        return;
    }

    if (previousTime < 0.0f) {
        // The effect has looped during this step: add the end of the last loop and the start of this one.
        out->rate = FxInterpInfoFloat_c_GetValIntegrated_005796F0(&self->keys, 0, length, -previousTime);
        float sinceStart = (float)((double)previousTime + deltaTime);
        out->rate = (float)((double)FxInterpInfoFloat_c_GetValIntegrated_005796F0(&self->keys, 0, time, sinceStart) + out->rate);
    } else {
        out->rate = FxInterpInfoFloat_c_GetValIntegrated_005796F0(&self->keys, 0, time, deltaTime);
    }
}

// @fn 0x00575AA0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoColourRange_c_GetValue_00575AA0(FxInfoWithU255Keys* self, float time, float deltaTime, float length,
                                                      int32_t constantRate, FxRenderInfo_t* out)
{
    // Lowest and highest red, green and blue in turn, then alpha.
    float values[MAX_CHANNELS];
    FxInterpInfoU255_c_GetVal_00579A00(&self->keys, values, time);
    out->hasColourRange = 0xFF;
    out->colour[0] = (uint8_t)(int32_t)values[0];
    out->colour[1] = (uint8_t)(int32_t)values[2];
    out->colour[2] = (uint8_t)(int32_t)values[4];
    out->colour[3] = (uint8_t)(int32_t)values[6];
    out->colourMax[0] = (uint8_t)(int32_t)values[1];
    out->colourMax[1] = (uint8_t)(int32_t)values[3];
    out->colourMax[2] = (uint8_t)(int32_t)values[5];
}

// Gives out `count` four-byte items. Requests of a whole block or more get their own block.
// @fn 0x00575BF0 eax(ecx,s0)
extern "C" void* FxMemoryPool_t_AllocDwords_00575BF0(FxMemoryPool_t* self, int32_t count)
{
    const int32_t ITEMS_PER_BLOCK = 512;

    self->numAllocated += count;
    if (count >= ITEMS_PER_BLOCK) {
        FxMemoryBlock_t* block = (FxMemoryBlock_t*)Mem_Alloc_00580ED0(sizeof(FxMemoryBlock_t));
        // As operator new[] does it: a size that does not fit becomes 0xFFFFFFFF.
        uint64_t bytes = (uint64_t)(uint32_t)count * 4;
        void* data = Mem_Alloc_00580ED0(bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes);
        block->used = (uint16_t)count;
        block->capacity = (uint16_t)count;
        block->data = data;
        block->next = self->fullBlocks;
        self->fullBlocks = block;
        return block->data;
    }

    FxMemoryBlock_t* previous = nullptr;
    for (FxMemoryBlock_t* block = self->partialBlocks; block; block = block->next) {
        if (block->used + count <= block->capacity) {
            if (block->used + count == block->capacity) {
                // Now full: move it to the other list.
                if (previous) {
                    previous->next = block->next;
                } else {
                    self->partialBlocks = block->next;
                }
                block->next = self->fullBlocks;
                self->fullBlocks = block;
            }
            block->used = (uint16_t)(block->used + count);
            return (int32_t*)block->data + (block->used - count);
        }
        previous = block;
    }

    FxMemoryBlock_t* block = (FxMemoryBlock_t*)Mem_Alloc_00580ED0(sizeof(FxMemoryBlock_t));
    void* data = Mem_Alloc_00580ED0(ITEMS_PER_BLOCK * 4);
    block->used = (uint16_t)count;
    block->data = data;
    block->capacity = ITEMS_PER_BLOCK;
    block->next = self->partialBlocks;
    self->partialBlocks = block;
    return block->data;
}

// Turns a moving particle a little in a random direction; its speed stays the same.
// @fn 0x00575FE0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoNoise_c_GetValue_00575FE0(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                                int32_t constantRate, FxMovementInfo* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);

    Vec4 noise = RandomDirection();
    Vec3_Scale_0060D860(&noise, &noise, (float)((double)values[0] * deltaTime));

    Vec4* velocity = &out->velocity;
    float speed = Vec3_Length_0060DA40(velocity);
    if (0.0f < speed) {
        Vec3_Add_0060D800(velocity, velocity, &noise);
        if (!Vec3IsZero_0041A300(velocity)) {
            Vec3_Scale_0060D860(velocity, velocity, (float)(1.0 / Vec3_Length_0060DA40(velocity)));
        }
        Vec3_Scale_0060D860(velocity, velocity, speed);
    }
}

// Speeds the particle up towards a target, unless it is already very close.
static inline void PullTowards(FxMovementInfo* movement, const Vec4* target, float strength, float deltaTime)
{
    Vec4 pull = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&pull, target, &movement->position);
    float distance = Vec3_Length_0060DA40(&pull);
    NormaliseIfNotZero(&pull);
    if (distance > 0.1f) {
        Vec3_Scale_0060D860(&pull, &pull, (float)((double)strength * deltaTime));
        Vec3_Add_0060D800(&movement->velocity, &movement->velocity, &pull);
    }
}

// The point (channels 0 to 2) is relative to the effect system.
// @fn 0x00576270 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoAttractPt_c_GetValue_00576270(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                                    int32_t constantRate, FxMovementInfo* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);

    Vec4 point = {values[0], values[2], -values[1], 0.0f};
    Vec3_TransformBy_00580410(&point, &point, out->matrix);
    PullTowards(out, &point, values[3], deltaTime);
}

// Unlike the point above, the line's ends (channels 0 to 2 and 3 to 5) are not transformed.
// @fn 0x00576400 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoAttractLine_c_GetValue_00576400(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                                      int32_t constantRate, FxMovementInfo* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);

    const Vec4 start = {values[0], values[2], -values[1], 0.0f};
    const Vec4 end = {values[3], values[5], -values[4], 0.0f};
    Vec4 closest = {0.0f, 0.0f, 0.0f, 0.0f};
    ClosestPointOnSegment_00575CE0(&closest, &start, &end, &out->position);
    PullTowards(out, &closest, values[6], deltaTime);
}

// @fn 0x00576660 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoJitter_c_GetValue_00576660(FxInfoWith32Keys* self, float time, float deltaTime, float length,
                                                 int32_t constantRate, FxMovementInfo* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfo32_c_GetVal_00579B80(&self->keys, values, time);

    Vec4 offset = RandomDirection();
    Vec3_Scale_0060D860(&offset, &offset, (float)((double)values[0] * deltaTime));
    Vec3_Add_0060D800(&out->position, &out->position, &offset);
}

// The rotation of particles that lie flat instead of facing the camera.
// @fn 0x005769A0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxInfoFlat_c_GetValue_005769A0(FxInfoWithFloatKeys* self, float time, float deltaTime, float length,
                                               int32_t constantRate, FxRenderInfo_t* out)
{
    float values[MAX_CHANNELS];
    FxInterpInfoFloat_c_GetVal_005795E0(&self->keys, values, time);

    out->isFlat = 1;
    Matrix* flat = &out->flatMatrix;
    for (int32_t row = 0; row < 3; row++) {
        for (int32_t column = 0; column < 3; column++) {
            flat->m[row][column] = values[row * 3 + column];
        }
    }

    // From z up to y up.
    Matrix swapAxes = MakeIdentityRowW();
    Matrix_SetIdentity_0057E390(&swapAxes);
    *(Vec4*)swapAxes.m[1] = {0.0f, 0.0f, -1.0f, 0.0f};
    *(Vec4*)swapAxes.m[2] = {0.0f, 1.0f, 0.0f, 0.0f};
    Matrix_Multiply_00403418(flat, flat, &swapAxes);
}

// Reads the infos and sorts them by kind: emission, movement, render, then the animated texture.
// @fn 0x00579370 void(ecx,s0)
extern "C" void FxInfoManager_t_Load_00579370(FxInfoManager_t* self, word_t file)
{
    int32_t ignored;  // the first word of the block is read and not used
    FxReadFile_0057DA60(file, &ignored, 4);
    FxReadFile_0057DA60(file, &self->numInfos, 4);

    if (self->numInfos != 0) {
        self->infos = (FxInfo_c**)FxMemoryPool_t_AllocPointers_0057CB80(&g_FxManager_0076BF38.pools[POOL_POINTERS], self->numInfos);
        // An 8-bit counter: more than 127 infos would go wrong, as in the original.
        for (int8_t i = 0; i < self->numInfos; i++) {
            int16_t type;
            FxReadFile_0057DA60(file, &type, 2);
            self->infos[i] = FxInfoManager_t_CreateInfo_00579010(type);
            FxInfo_c* info = self->infos[i];
            CallThis<void>(VFUNC(info, VT_INFO_LOAD), info, file);
        }
    }

    FxInfo_c** end = self->infos + self->numInfos;
    self->firstMovement = PartitionInfos_00579320(self->infos, end, (void*)FxInfo_c_IsEmissionInfo_00575170);
    self->firstRender = PartitionInfos_00579320(self->firstMovement, end, (void*)FxInfo_c_IsMovementInfo_00575180);
    self->firstAnimTexture = PartitionInfos_00579320(self->firstRender, end, (void*)FxInfo_c_IsRenderInfo_00575190);
}
