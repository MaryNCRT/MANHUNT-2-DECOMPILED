// Particle effects: the gore of an exploding head, and creating and drawing one particle.
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxEmitterBP_c.h"
#include "mh2/classes/FxEmitter_c.h"
#include "mh2/classes/FxInfoManager_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxParticle_t.h"
#include "mh2/classes/FxPrtMult_t.h"
#include "mh2/classes/FxRenderInfo_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/Hierarchy_t.h"

// The emission values as the emitters keep them (the same layout as in CreateBloodEmitter_00523FA0.cpp).
struct EmissionValues {
    float rate;
    float sizeRadius;  // of a sphere; negative means its surface only, (nearly) zero means the box below
    Vec4 sizeMin;
    Vec4 sizeMax;
    float speed;
    float speedBias;
    Vec4 direction;
    float angleMin;  // degrees
    float angleMax;
    float life;
    float lifeBias;
    Vec4 position;
};
MH2_SIZE(EmissionValues, 0x60);

// Who a piece of debris comes from; the constructor copies it to CDebris_t + 0x30.
struct DebrisSource {
    bool isWeapon;
    bool isPlayers;
    bool isPedHead;
    int32_t entityId;
};
MH2_SIZE(DebrisSource, 8);

// CEntity::classFlags, all bits set.
enum { CLASS_PLAYER = 0x20F, CLASS_PED_HEAD = 0x1000001 };

enum { BONE_HEAD = 0x3E9 };
enum { SOUND_HEAD_EXPLODES = 0x17 };

// CDebris_t::type of the head's pieces.
enum { DEBRIS_HEAD_BIT = 4, DEBRIS_HEAD_BIT_BLEEDING = 5, DEBRIS_HEAD_BIT_SMALL = 6 };

enum { NUM_HEAD_BITS = 13, NUM_RANDOM_HEAD_BITS = 8 };

extern "C" {
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x0057DBB0 eax(s0,s1)
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00422760 st0(ecx,s0)
float AngleBetweenVectorsDeg_00422760(const void* a, const void* b);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x00572CA0 void(s0,s1,s2)
void RotateVectorToDirection_00572CA0(Vec4* out, const Vec4* v, const Vec4* direction);

// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const void* axis, float degrees);
// @abi 0x0057F620 void(ecx,s0,s1)
void Matrix_PreRotate_0057F620(Matrix* self, const void* axis, float angle);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x0042BB60 eax(ecx,s0)
int32_t Hierarchy_t_FindBoneIndexById_0042BB60(Hierarchy_t* self, int32_t boneId);

// @abi 0x004C5400 eax(s0,s1,s2)
word_t cDMAudio_PlayOneShot_004C5400(word_t entityId, word_t sound, float volume);
// @abi 0x0048D3C0 void(s0)
void cAI_Manager_t_StopEntityPerforming_0048D3C0(CEntity* entity);
// @abi 0x004E2150 eax(ecx)
int32_t CEntity_FindFreeDecalSlot_004E2150(CEntity* self);

// @abi 0x005ED660 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b)
CDebris_t* CDebris_t_CDebris_t_005ED660(void* memory, int32_t type, const DebrisSource* source, void* clump,
                                        const Vec4* position, const Matrix* matrix, const Vec4* velocity,
                                        const Vec4* maxAngularVelocity, float radius, float bounce, float field5C,
                                        float restTimer, float renderDelay, word_t updateCallback, bool visible);
// @abi 0x005ECCB0 void(ecx)
void CDebris_t_Destructor_005ECCB0(CDebris_t* self);
// @abi 0x005F4140 eax(s0)
int32_t CEffectManager_t_AddDebris_005F4140(CDebris_t* debris);
// @abi 0x00522E10 void(s0,s1)
void BloodSpurtHitCallback_00522E10(const Vec3* velocity, const Vec4* position);

// @abi 0x0057A950 eax(ecx,s0,s1,s2,s3)
FxSystem_t* FxManager_t_CreateFxSystem_0057A950(FxManager_t* self, const char* name, const Matrix* matrix,
                                                const Matrix* parentMatrix, word_t a4);
// @abi 0x0057C8C0 void(ecx)
void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self);
// @abi 0x0057CA00 void(ecx,s0)
void FxSystem_t_GetCompositeMatrix_0057CA00(FxSystem_t* self, Matrix* out);
// @abi 0x005753B0 void(ecx,s0,s1,s2,s3,s4)
void FxInfoManager_t_ProcessRenderInfo_005753B0(FxInfoManager_t* self, float time, float deltaTime, float length,
                                                int32_t constantRate, FxRenderInfo_t* out);
// @abi 0x0057A4B0 eax(ecx,s0:b)
FxParticle_t* FxManager_t_GetParticle_0057A4B0(FxManager_t* self, bool refuse);
// @abi 0x00573DA0 eax(ecx,s0,s1,s2)
int32_t FxEmitterBP_c_UpdateParticle_00573DA0(FxPrimBP_c* self, float deltaTime, FxParticle_t* particle,
                                              const Matrix* systemMatrix);
// @abi 0x0057A1E0 void(ecx,s0)
void List_t_AddItem_0057A1E0(void* list, void* item);
// @abi 0x00608CE0 void(s0,s1,s2,s3)
void CIm_t_AddVertex3DPacked_00608CE0(const Vec4* point, float u, float v, uint32_t colour);

extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_AxisZ_006B3238;
extern FxManager_t g_FxManager_0076BF38;
extern Clump_t* g_HeadExplodeBits_00758668[4];
extern float g_HeadBitSpeed_0069D9E4;
extern const float g_DefaultTexCoords_006B1E78[8];
}

static inline Matrix MakeIdentityRowW()
{
    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    return matrix;
}

static inline bool IsNearZero(const Vec4& v)
{
    const float EPSILON = 0.00001f;
    return __builtin_fabsf(v.x) <= EPSILON && __builtin_fabsf(v.y) <= EPSILON && __builtin_fabsf(v.z) <= EPSILON;
}

// Scales v to length 1 unless every component is (nearly) zero.
static inline void NormaliseIfNotZero(Vec4* v)
{
    if (!IsNearZero(*v)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

// ---- Exploding head ----

// Starts an effect that ends by itself and notes it with the head. False when the head has no room for more.
static bool StartHeadFx(CPedHead* head, const char* name, const Matrix* matrix, const Matrix* parentMatrix)
{
    int32_t slot = CEntity_FindFreeDecalSlot_004E2150(head);
    if (slot == -1) {
        return false;
    }
    FxSystem_t* system = FxManager_t_CreateFxSystem_0057A950(&g_FxManager_0076BF38, name, matrix, parentMatrix, 0);
    if (system) {
        head->decals[slot] = system;
        FxSystem_t_PlayAndKill2_0057C8C0(system);
    }
    return true;
}

// Blood that sprays from the head towards `direction` and from the body's neck, and smoke with it.
static void StartHeadBloodFx(CPedHead* head, Vec4 direction, int32_t fxKind, Clump_t* bodyClump)
{
    // Turns the effect's z axis to the direction.
    Matrix sprayMatrix = MakeIdentityRowW();
    Vec4 axis = {0.0f, 0.0f, 0.0f, 0.0f};
    if (IsNearZero(direction)) {
        direction.y = 1.0f;
    }
    NormaliseIfNotZero(&direction);
    float cosine = Vec3_Dot_0060D8E0(&direction, &g_AxisZ_006B3238);
    if (cosine < -1.0f) {
        cosine = -1.0f;
    } else if (cosine > 1.0f) {
        cosine = 1.0f;
    }
    float angle = ACos_004226E0(cosine);
    Vec3_Cross_0060D910(&axis, &direction, &g_AxisZ_006B3238);
    NormaliseIfNotZero(&axis);
    Matrix_SetRotateAxisAngle_0057E440(&sprayMatrix, &axis, (float)(angle * 180.0 / (double)3.14159274f));

    const float* headPosition = ((Clump_t*)head->clump)->rootFrame->local.m[3];
    for (int32_t i = 0; i < 4; i++) {
        sprayMatrix.m[3][i] = headPosition[i];
    }

    Matrix neckMatrix = MakeIdentityRowW();
    Matrix_SetIdentity_0057E390(&neckMatrix);
    const Vec4 zAxis = {0.0f, 0.0f, 1.0f, 0.0f};
    Matrix_SetRotateAxisAngle_0057E440(&neckMatrix, &zAxis, -90.0f);

    const Matrix* neckParent = nullptr;
    if (bodyClump) {
        Hierarchy_t* hierarchy = bodyClump->hierarchy;
        int32_t bone = Hierarchy_t_FindBoneIndexById_0042BB60(hierarchy, BONE_HEAD);
        if (bone != -1) {
            neckParent = &hierarchy->matrices[bone];
        } else {
            Frame_t* frame = ((Clump_t*)head->clump)->rootFrame;
            if (frame->root->dirty) {
                Frame_t_UpdateIfDirty_005C0880(frame);
            }
            neckParent = &frame->world;
        }
        StartHeadFx(head, "LBLOODA", &neckMatrix, neckParent);
    }
    if (!StartHeadFx(head, "LBLOOD2", &sprayMatrix, nullptr)) {
        return;
    }
    if (fxKind == 0) {
        // Without a body this is at the world's origin: nothing gives neckMatrix a position.
        StartHeadFx(head, "LSMOKE", &neckMatrix, neckParent);
    }
}

// Throws 13 pieces of the head away from `sourcePosition`: 8 of random kinds and 5 small ones. Callers
// pass a shot's origin; the script command passes the plain vector (0, 1, 0). With each piece of the
// second and third kind, blood effects start too: fxKind 0 = with smoke, 2 = none at all.
// @fn 0x00523100 void(s0,s1:4,s5,s6)
extern "C" void ExplodeHeadFx_00523100(CPedHead* head, Vec4 sourcePosition, int32_t fxKind, Clump_t* bodyClump)
{
    const Vec4 maxSpin = {50.0f, 50.0f, 50.0f, 0.0f};

    if (head->classFlags == CLASS_PED_HEAD) {
        cDMAudio_PlayOneShot_004C5400(((CPed*)head->ownerPed)->soundEntityId, SOUND_HEAD_EXPLODES, 1.0f);
        CPed* ped = (CPed*)head->ownerPed;
        cAI_Manager_t_StopEntityPerforming_0048D3C0(ped);
        ped->events328 = 0;
    }

    Vec4 away = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&away, ((Clump_t*)head->clump)->rootFrame->local.m[3], &sourcePosition);
    NormaliseIfNotZero(&away);
    Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&side, &away, &g_AxisY_006B3228);

    Matrix bitMatrix = MakeIdentityRowW();
    Matrix_SetIdentity_0057E390(&bitMatrix);

    int32_t debrisType;
    float restTimer;
    for (int32_t i = 0; i < NUM_HEAD_BITS; i++) {
        // Away from the source, up, and a little to either side.
        Vec4 velocity = away;
        Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&up, &g_AxisY_006B3228, RandomFloatInRange_0057DC70(1.0f, 1.7f));
        Vec3_Add_0060D800(&velocity, &velocity, &up);
        Vec4 sideways = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&sideways, &side, RandomFloatInRange_0057DC70(-0.4f, 0.4f));
        Vec3_Add_0060D800(&velocity, &velocity, &sideways);
        Vec3_Scale_0060D860(&velocity, &velocity, g_HeadBitSpeed_0069D9E4);

        // Which of the four models.
        uint32_t kind = i < NUM_RANDOM_HEAD_BITS ? (uint32_t)RandomIntInRange_0057DBB0(0, 2) : 3;
        switch (kind) {
        case 0:
            restTimer = RandomFloatInRange_0057DC70(1.5f, 5.0f);
            debrisType = DEBRIS_HEAD_BIT;
            break;
        case 1:
            restTimer = RandomFloatInRange_0057DC70(0.5f, 1.5f);
            debrisType = DEBRIS_HEAD_BIT;
            break;
        case 2:
            debrisType = DEBRIS_HEAD_BIT_BLEEDING;
            restTimer = 0.0f;
            break;
        case 3:
            debrisType = DEBRIS_HEAD_BIT_SMALL;
            restTimer = 0.0f;
            break;
        }

        const CPed* ped = (const CPed*)head->ownerPed;
        DebrisSource source;
        source.isWeapon = false;
        source.isPlayers = (ped->classFlags & CLASS_PLAYER) == CLASS_PLAYER;
        source.isPedHead = head->classFlags == CLASS_PED_HEAD;
        source.entityId = ped->soundEntityId;

        CDebris_t* debris = nullptr;
        void* memory = Mem_Alloc_00580ED0(sizeof(CDebris_t));
        if (memory) {
            const Vec4* position = (const Vec4*)((Clump_t*)head->clump)->rootFrame->local.m[3];
            if (kind == 3) {
                debris = CDebris_t_CDebris_t_005ED660(memory, debrisType, &source, g_HeadExplodeBits_00758668[3], position,
                                                      &bitMatrix, &velocity, &maxSpin, 0.007f, 0.25f, 3.0f, 0.0f, 0.0f, 0,
                                                      true);
            } else {
                debris = CDebris_t_CDebris_t_005ED660(memory, debrisType, &source, g_HeadExplodeBits_00758668[kind], position,
                                                      &bitMatrix, &velocity, &maxSpin, 0.026f, 0.0f, 0.0f, restTimer, 0.0f,
                                                      (word_t)BloodSpurtHitCallback_00522E10, true);
            }
        }
        if (!CEffectManager_t_AddDebris_005F4140(debris) && debris) {
            CDebris_t_Destructor_005ECCB0(debris);
            Mem_Free_00580EF0(debris);
        }

        if ((kind == 1 || kind == 2) && fxKind != 2) {
            StartHeadBloodFx(head, velocity, fxKind, bodyClump);
        }
    }
}

// ---- Drawing a particle ----

// value * mult / 255, rounded towards zero (value may be negative).
static inline uint8_t MultiplyU255(int32_t value, uint8_t mult)
{
    return (uint8_t)(int32_t)(value * (mult / 255.0));
}

// Draws one particle as two triangles. They face the camera, lie in a fixed plane, or stretch along a
// direction, as the effect's infos say; `info` starts with the constant infos' values and is changed.
// Nothing is drawn when the particle is more than maxViewAngle degrees from the view direction.
// @fn 0x00572F00 void(s0,s1,s2,s3,s4,s5)
extern "C" void FxEmitterBP_c_RenderParticle_00572F00(FxParticle_t* particle, void* texture, const Matrix* cameraMatrix,
                                                      float maxViewAngle, FxInfoManager_t* infos, FxRenderInfo_t* info)
{
    (void)texture;
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 normal = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    if (particle->isLocalSpace) {
        // The original has source and result the wrong way round: the particle moves to the system's
        // origin, and `position`, where it is drawn, stays zero.
        Matrix systemMatrix = MakeIdentityRowW();
        FxSystem_t_GetCompositeMatrix_0057CA00(particle->system, &systemMatrix);
        Vec3_TransformBy_00580410((Vec4*)particle->position, &position, &systemMatrix);
    } else {
        position = *(const Vec4*)particle->position;
    }

    const Vec4* cameraForward = (const Vec4*)cameraMatrix->m[2];
    Vec4 fromCamera = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromCamera, &position, cameraMatrix->m[3]);
    NormaliseIfNotZero(&fromCamera);
    if (maxViewAngle < AngleBetweenVectorsDeg_00422760(cameraForward, &fromCamera)) {
        return;
    }

    float lifePart = particle->lifetime == 0.0f ? 0.0f : particle->age / particle->lifetime;
    FxInfoManager_t_ProcessRenderInfo_005753B0(infos, lifePart, 0.0f, 0.0f, 0, info);

    // The rows are the particle's right, up and normal.
    Matrix orientation = MakeIdentityRowW();
    if (info->hasDirection) {
        if (info->useVelocityDirection) {
            up = *(const Vec4*)particle->velocity;
        } else {
            up.x = info->direction[0];
            up.y = info->direction[1];
            up.z = info->direction[2];
        }
        if (Vec3IsZero_0041A300(&up)) {
            up.y = 1.0f;
        }
        NormaliseIfNotZero(&up);
        Vec3_Cross_0060D910(&right, &up, &fromCamera);
        Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Cross_0060D910(&back, &up, &right);
        *(Vec4*)orientation.m[0] = right;
        *(Vec4*)orientation.m[1] = up;
        *(Vec4*)orientation.m[2] = back;
        // `normal` stays zero here, so the rotation below gets no axis.
    } else if (info->isFlat) {
        Matrix_t_operatorAssign_004ADEE0(&orientation, &info->flatMatrix);
        normal = *(const Vec4*)info->flatMatrix.m[2];
    } else {
        Matrix_t_operatorAssign_004ADEE0(&orientation, cameraMatrix);
        normal = *cameraForward;
    }

    if (info->hasRotation) {
        float randomPart = (float)(particle->randomValue / 255.0);
        float base = (float)((double)info->rotation + info->rotateOffset[0]);
        float angle = (float)(((double)info->rotateOffset[1] - info->rotateOffset[0]) * randomPart + base);
        uint8_t rotationMult = AT(uint8_t, particle, 0x31);
        Matrix_PreRotate_0057F620(&orientation, &normal, (float)((double)angle * rotationMult));
    }
    right = *(const Vec4*)orientation.m[0];
    up = *(const Vec4*)orientation.m[1];

    if (particle->sizeMult < 255) {
        info->sizeX = (float)(particle->sizeMult / 255.0 * info->sizeX);
        info->sizeY = (float)(particle->sizeMult / 255.0 * info->sizeY);
    }

    // From the particle's position to the four sides.
    Vec4 toSide0 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 toSide1 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 toSide2 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 toSide3 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&toSide0, &up, info->spriteRect[0] * info->sizeY);
    Vec3_Scale_0060D860(&toSide1, &up, info->spriteRect[1] * info->sizeY);
    Vec3_Scale_0060D860(&toSide2, &right, info->spriteRect[2] * info->sizeX);
    Vec3_Scale_0060D860(&toSide3, &right, info->spriteRect[3] * info->sizeX);

    if (info->hasColourRange == 255) {
        // The multipliers choose a colour between the two; alpha is left alone.
        for (int32_t i = 0; i < 3; i++) {
            info->colour[i] += MultiplyU255(info->colourMax[i] - info->colour[i], particle->colourMult[i]);
        }
    } else {
        for (int32_t i = 0; i < 4; i++) {
            if (particle->colourMult[i] < 255) {
                info->colour[i] = MultiplyU255(info->colour[i], particle->colourMult[i]);
            }
        }
    }

    const float* texCoords = info->hasTexCoords ? info->texCoords : g_DefaultTexCoords_006B1E78;

    Vec4 edge = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&edge, &position, &toSide0);
    Vec4 corner02 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&corner02, &edge, &toSide2);

    edge = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&edge, &position, &toSide1);
    Vec4 corner13 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&corner13, &edge, &toSide3);

    edge = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&edge, &position, &toSide0);
    Vec4 corner03 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&corner03, &edge, &toSide3);

    edge = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&edge, &position, &toSide1);
    Vec4 corner12 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&corner12, &edge, &toSide2);

    uint32_t colour;
    memcpy(&colour, info->colour, sizeof(colour));
    CIm_t_AddVertex3DPacked_00608CE0(&corner02, texCoords[0], texCoords[1], colour);
    CIm_t_AddVertex3DPacked_00608CE0(&corner13, texCoords[4], texCoords[5], colour);
    CIm_t_AddVertex3DPacked_00608CE0(&corner03, texCoords[2], texCoords[3], colour);
    CIm_t_AddVertex3DPacked_00608CE0(&corner13, texCoords[4], texCoords[5], colour);
    CIm_t_AddVertex3DPacked_00608CE0(&corner02, texCoords[0], texCoords[1], colour);
    CIm_t_AddVertex3DPacked_00608CE0(&corner12, texCoords[6], texCoords[7], colour);
}

// ---- Creating a particle ----

// From 0 up to (not including) 1, in 10000 steps.
static inline double RandomFraction()
{
    return (uint32_t)Random_00401000() % 10000 * (double)0.0001f;
}

// From -1 up to (not including) 1, in 10000 steps.
static inline double RandomSigned()
{
    return (uint32_t)Random_00401000() % 10000 * (double)0.0002f - 1.0;
}

static inline uint8_t ToU255(float value)
{
    return (uint8_t)(int32_t)(value * 255.0);
}

// A random place in the emitter's sphere (or on its surface) or box, before its position is added.
static Vec3 RandomPlaceInEmitter(const EmissionValues* emission)
{
    Vec3 place;
    if (__builtin_fabsf(emission->sizeRadius) >= 0.001f) {
        place.x = (float)RandomSigned();
        place.y = (float)RandomSigned();
        place.z = (float)RandomSigned();
        // Without a negative radius, a random part of it.
        bool surfaceOnly = emission->sizeRadius < 0.0f;
        double part = surfaceOnly ? 1.0 : RandomFraction();
        float lengthSquared = (float)((double)place.x * place.x + (double)place.y * place.y + (double)place.z * place.z);
        float length = (float)sqrt(lengthSquared);
        float inverse = (float)(1.0 / length);
        float scale = (float)(part * inverse * emission->sizeRadius);
        place.x = (float)((double)scale * place.x);
        place.y = (float)((double)scale * place.y);
        place.z = (float)((double)scale * place.z);
    } else {
        const Vec4& low = emission->sizeMin;
        const Vec4& high = emission->sizeMax;
        place.x = (float)(((double)high.x - low.x) * RandomFraction() + low.x);
        place.y = (float)(((double)high.y - low.y) * RandomFraction() + low.y);
        place.z = (float)(((double)high.z - low.z) * RandomFraction() + low.z);
    }
    return place;
}

// Sets a random velocity in the emission's cone.
static void SetRandomVelocity(FxParticle_t* particle, const EmissionValues* emission, const Matrix* matrix)
{
    const double RADIANS_PER_DEGREE = (double)0.01745328f;

    float around = (float)(RandomFraction() * (double)6.28318f);
    double angleMin = emission->angleMin * RADIANS_PER_DEGREE;
    double angleMax = emission->angleMax * RADIANS_PER_DEGREE;
    float angle = (float)((angleMax - angleMin) * RandomFraction() + angleMin);

    // In a cone around the y axis.
    Vec4 inCone;
    float sinAngle = (float)sin(angle);
    inCone.x = (float)((double)(float)cos(around) * sinAngle);
    inCone.y = (float)cos(angle);
    inCone.z = (float)((double)(float)sin(around) * sinAngle);
    inCone.w = 0.0f;

    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 worldDirection = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    if (emission->direction.x > 10.0f) {
        // Not a direction but a sign: fly outwards (?). The position is used without normalising it.
        direction.x = particle->position[0];
        direction.y = particle->position[1];
        direction.z = particle->position[2];
    } else {
        direction.x = emission->direction.x;
        direction.y = emission->direction.y;
        direction.z = emission->direction.z;
        Vec3Normalise_0041A840(&direction);
    }
    Vec3_RotateBy_00580390(&worldDirection, &direction, matrix);
    RotateVectorToDirection_00572CA0(&velocity, &inCone, &worldDirection);

    float speed = (float)(RandomSigned() * emission->speedBias + emission->speed);
    particle->velocity[0] = (float)((double)velocity.x * speed);
    particle->velocity[1] = (float)((double)velocity.y * speed);
    particle->velocity[2] = (float)((double)velocity.z * speed);
}

// Creates a particle with random values from the emission values, moves it on by deltaTime and adds it
// to the emitter blueprint's list. `velocity` may be null: then it is random too. Null when there are
// no free particles. A local-space particle resets `matrix` to the identity.
// @fn 0x004135F6 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" FxParticle_t* FxEmitter_c_CreateParticle_004135F6(FxEmitter_c* self, const EmissionValues* emission, Matrix* matrix,
                                                             const Vec4* velocity, float deltaTime,
                                                             const FxPrtMult_t* multipliers, int32_t isLocalSpace)
{
    FxParticle_t* particle = FxManager_t_GetParticle_0057A4B0(&g_FxManager_0076BF38, false);
    if (!particle) {
        return nullptr;
    }

    particle->lifetime = (float)((RandomSigned() * emission->lifeBias + emission->life) * multipliers->life);
    particle->age = 0.0f;
    particle->system = self->system;
    particle->isLocalSpace = isLocalSpace;
    particle->colourMult[0] = ToU255(multipliers->red);
    particle->colourMult[1] = ToU255(multipliers->green);
    particle->colourMult[2] = ToU255(multipliers->blue);
    particle->colourMult[3] = ToU255(multipliers->alpha);
    particle->sizeMult = ToU255(multipliers->size);
    AT(uint8_t, particle, 0x31) = ToU255(AT(float, multipliers, 0x14));  // for the rotation
    particle->randomValue = (uint8_t)(int32_t)(RandomFraction() * 255.0);

    if (particle->isLocalSpace) {
        Matrix_SetIdentity_0057E390(matrix);
    }

    Vec3 place = RandomPlaceInEmitter(emission);
    place.x = (float)((double)emission->position.x + place.x);
    place.y = (float)((double)emission->position.y + place.y);
    place.z = (float)((double)emission->position.z + place.z);
    const float (*m)[4] = matrix->m;
    for (int32_t i = 0; i < 3; i++) {
        particle->position[i] =
            (float)((double)m[0][i] * place.x + m[3][i] + (double)m[1][i] * place.y + (double)m[2][i] * place.z);
    }

    if (velocity) {
        *(Vec4*)particle->velocity = *velocity;
    } else {
        SetRandomVelocity(particle, emission, matrix);
    }

    Matrix systemMatrix = MakeIdentityRowW();
    FxSystem_t_GetCompositeMatrix_0057CA00(self->system, &systemMatrix);
    FxEmitterBP_c_UpdateParticle_00573DA0(self->blueprint, deltaTime, particle, &systemMatrix);

    const float* systemVelocity = &AT(float, self->system, 0x70);
    for (int32_t i = 0; i < 3; i++) {
        particle->velocity[i] = (float)((double)systemVelocity[i] + particle->velocity[i]);
    }
    List_t_AddItem_0057A1E0(&self->blueprint->particlesHead, particle);
    return particle;
}
