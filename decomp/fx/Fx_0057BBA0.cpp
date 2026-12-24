// The per-frame update of the particle systems, the search for the point where a shot hits a
// character's body, and new splats of blood on the screen.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BloodSplatConfig_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CharDamage_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxSortEntry_t.h"
#include "mh2/classes/FxSphere_t.h"
#include "mh2/classes/FxSystemBP_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/HitZone_t.h"
#include "mh2/classes/ScreenSplatPool_t.h"
#include "mh2/classes/SearchSphere_t.h"

// One splat of blood on the screen, linked into either the active or the free list.
struct ScreenSplat_t {
    float x;
    float y;
    float unk_8[2];
    int16_t age;  // frames
    uint8_t unk_12[0x2];
    float size;
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t alpha;
    ScreenSplat_t* next;
    ScreenSplat_t* prev;
};
MH2_OFFSET(ScreenSplat_t, size, 0x14);
MH2_OFFSET(ScreenSplat_t, next, 0x1C);
MH2_SIZE(ScreenSplat_t, 0x24);

// The part of ScreenSplatPool_t that new splats are made from, at 0xE5C.
struct ScreenSplatSettings {
    float lastRandom[4];  // where the last randomly placed group was; only x and y are used
    float minSize;        // sizes are in units of 1 / sizeDivisor
    float sizeRange;
    float sizeDivisor;
    float spreadX;  // how far the splats of a group are apart
    float spreadY;
    int32_t splatsPerGroup;
    float slideSpeed;
    int32_t red;
    int32_t green;
    int32_t blue;
    int32_t alpha;
    float slideScale;
    int32_t minAlpha;
    float cameraRadius;  // blood within this distance of the camera lands on the screen
    float marginX;
    float marginY;
    float randomStepDivisor;
};
MH2_OFFSET(ScreenSplatSettings, minSize, 0xE6C - 0xE5C);
MH2_OFFSET(ScreenSplatSettings, splatsPerGroup, 0xE80 - 0xE5C);
MH2_OFFSET(ScreenSplatSettings, red, 0xE88 - 0xE5C);
MH2_OFFSET(ScreenSplatSettings, cameraRadius, 0xEA0 - 0xE5C);
MH2_OFFSET(ScreenSplatSettings, randomStepDivisor, 0xEAC - 0xE5C);

// A rectangle in the texture of a character, as fractions of its size.
struct BodyTextureArea {
    float left, top, right, bottom;
};

enum {
    kCheatFunnySounds = 0x20,  // g_ActiveCheats

    kImpactEffect = 2,      // (?) impact type for CPed_ReactToImpact
    kFireDamage = 5,
    kFireDamageInterval = 700,  // ms

    kNumLoudEffects = 3,
    kNumFireEffects = 10,

    // Bone ids with a part of the body texture of their own.
    kBoneHeadFrame = 1001,
    kBone_3EA = 0x3EA,
    kBone_3FB = 0x3FB,
    kBone_3FC = 0x3FC,
    kBone_3FD = 0x3FD,
    kBone_415 = 0x415,
    kBone_420 = 0x420,
    kBone_431 = 0x431,
    kBone_432 = 0x432,
    kBone_433 = 0x433,
    kBone_448 = 0x448,
};

extern "C" {
extern CPlayer* g_Player_00789490;
extern Camera_t* g_Camera_00789488;
extern Camera_t* g_FrontendCamera_0075B6F0;
extern int32_t g_ActiveCheats_0076BE40;
extern uint32_t g_GameTimeMs_006ECE6C;
extern float g_LastFireDamageTime_0076BF34;  // ms
extern float g_HitPointScale_006CF6BC;
extern uint32_t g_ScreenSplatReduction_006D2AF8;

// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);

// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);

// @abi 0x0057A7A0 void(ecx,s0)
void FxManager_t_CalcFrustumInfo_0057A7A0(FxManager_t* self, const Camera_t* camera);
// @abi 0x0057C7A0 eax(ecx,s0)
int32_t FxSystemBP_t_Update_0057C7A0(FxSystemBP_t* self, float timeStep);
// @abi 0x0057CE40 eax(ecx)
void* FxSphere_t_FxSphere_t_0057CE40(FxSphere_t* self);
// @abi 0x0057CE60 eax(ecx,s0)
int32_t FxSphere_t_Intersects_0057CE60(const FxSphere_t* self, const FxSphere_t* other);
// @abi 0x0057A2B0 eax(ecx)
void* FxSortEntry_t_FxSortEntry_t_0057A2B0(FxSortEntry_t* self);
// @abi 0x0057AC10 void(s0,s1)
void SortByCameraDistance_0057AC10(FxSortEntry_t** entries, int32_t count);
// @abi 0x0057D7F0 eax(ecx,s0,s1)
int32_t FxSystem_t_Update_0057D7F0(FxSystem_t* self, float cameraDistance, float deltaTime);
// @abi 0x0057B880 void(ecx,s0)
void FxManager_t_DestroyFxSystem_0057B880(FxManager_t* self, FxSystem_t* system);
// @abi 0x0057CA00 void(ecx,s0)
void FxSystem_t_GetCompositeMatrix_0057CA00(FxSystem_t* self, Matrix* out);
// @abi 0x0057CA30 eax(ecx)
word_t FxSystem_t_GetPlayStatus_0057CA30(FxSystem_t* self);
// @abi 0x0057A190 eax(s0)
uint32_t UppercaseCrc32_0057A190(const char* text);
// The original also passes g_BloodDropSuffix_006955CC in ecx, which is not used.
// @abi 0x004B3DF0 void(s0,s1,s2:b)
void cAudioManager_PlayBloodSplat_004B3DF0(const char* effect, const Vec4* position, uint8_t bloodSlot);
// @abi 0x00503330 eax(ecx,s0,s1,s2,s3)
int32_t CPed_ReactToImpact_00503330(CPed* self, uint32_t damage, int32_t impactType, const Vec4* point,
                                    const Vec4* direction);

// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005230B0 void(ecx,s0)
void CPedHead_GetMouthSphere_005230B0(CPedHead* self, CSphere_t* out);
// @abi 0x004F9C00 eax(ecx,s0)
HitZone_t* CPed_GetHitZoneData_004F9C00(CPed* self, int32_t boneId);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x00595B80 st0(s0,s1)
float BloodSplatConfig_t_AngleToUnit_00595B80(float x, float y);
// @abi 0x005B8D00 eax()
CharDamage_t* CharDamage_t_GetInstance_005B8D00();
// @abi 0x0042E79E void(ecx,s0,s1,s2,s3,s4)
void CharDamage_t_AddDamage_0042E79E(CharDamage_t* self, void* entity, float u, float v, const char* textureName,
                                     int32_t angle);

// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004D8540 eax(s0,s1)
int32_t Sphere_TestSphere_004D8540(const ColSphere_t* a, const ColSphere_t* b);
// @abi 0x004E2940 eax(ecx,s0)
Matrix* GetScreenMatrix_004E2940(const Camera_t* self, Matrix* out);
// @abi 0x005B73A0 eax(ecx)
ScreenSplat_t* ScreenSplatPool_t_PopFree_005B73A0(ScreenSplatPool_t* self);
// @abi 0x005B7350 void(ecx,s0)
void ScreenSplatPool_t_MoveToActive_005B7350(ScreenSplatPool_t* self, ScreenSplat_t* splat);
}

static const Vec4* Translation(const Matrix* matrix)
{
    return (const Vec4*)matrix->m[3];
}

// ---------------------------------------------------------------- particle systems

// The size of an array for new[]; it sticks at 0xFFFFFFFF when it overflows.
static uint32_t ArrayBytes(uint32_t count, uint32_t stride)
{
    uint64_t bytes = (uint64_t)count * stride;
    return bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes;
}

static Matrix CompositeMatrix(FxSystem_t* system)
{
    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    FxSystem_t_GetCompositeMatrix_0057CA00(system, &matrix);
    return matrix;
}

static void SetCentre(FxSphere_t* sphere, const Vec4* centre)
{
    sphere->centre[0] = centre->x;
    sphere->centre[1] = centre->y;
    sphere->centre[2] = centre->z;
    sphere->centre[3] = centre->w;
}

static const Vec4* PlayerPosition()
{
    return Translation(&((Clump_t*)g_Player_00789490->clump)->rootFrame->local);
}

static bool IsInsideWorld(const Vec4* position)
{
    const float LIMIT = 50000.0f;
    return position->x > -LIMIT && position->x < LIMIT && position->y > -LIMIT && position->y < LIMIT &&
           position->z > -LIMIT && position->z < LIMIT;
}

static bool IsEffect(const FxSystem_t* system, const char* name)
{
    uint32_t hash = UppercaseCrc32_0057A190(name);
    return system->blueprint != nullptr && system->blueprint->nameHash == hash;
}

// The sounds of dripping blood and of burning.
static void PlayEffectSound(const FxSystem_t* system)
{
    static const char* const NORMAL_NAMES[kNumLoudEffects] = {"LBLOODA", "LBLOODF", "BURNFLA"};
    static const char* const FUNNY_NAMES[kNumLoudEffects] = {"LBLOODA_X", "LBLOODF_X", "BURNFLA"};

    const char* const* names = g_ActiveCheats_0076BE40 == kCheatFunnySounds ? FUNNY_NAMES : NORMAL_NAMES;
    for (int32_t i = 0; i < kNumLoudEffects; i++) {
        if (!IsEffect(system, names[i])) {
            continue;
        }
        const Vec4* position = Translation(system->parentMatrix ? system->parentMatrix : &system->localMatrix);
        if (IsInsideWorld(position)) {
            cAudioManager_PlayBloodSplat_004B3DF0(names[i], position, system->bloodSlot);
        }
    }
}

// Burns the player if the system is a fire that touches one of the two spheres around him.
static void BurnPlayer(FxSystem_t* system, const FxSphere_t* playerLow, const FxSphere_t* playerHigh)
{
    static const char* const FIRE_NAMES[kNumFireEffects] = {
        "burn01", "burn02", "burn03", "burn04", "burn05", "burn06", "burn07", "burn08", "burnfla", "burnhay",
    };

    for (int32_t i = 0; i < kNumFireEffects; i++) {
        if (!IsEffect(system, FIRE_NAMES[i])) {
            continue;
        }
        Matrix matrix = CompositeMatrix(system);
        FxSphere_t fire;
        FxSphere_t_FxSphere_t_0057CE40(&fire);
        SetCentre(&fire, Translation(&matrix));
        fire.radius = 0.75f;
        if (FxSphere_t_Intersects_0057CE60(playerLow, &fire) != 0 ||
            FxSphere_t_Intersects_0057CE60(playerHigh, &fire) != 0) {
            Vec4 zero = {};
            CPed_ReactToImpact_00503330((CPed*)g_Player_00789490, kFireDamage, kImpactEffect, &zero, &zero);
            g_LastFireDamageTime_0076BF34 = (float)g_GameTimeMs_006ECE6C;
        }
        return;
    }
}

// Updates the blueprints, then all particle systems in order of their distance to the camera.
// Also plays the sounds that go with some of them, and lets fire hurt the player.
// @fn 0x0057BBA0 void(ecx,s0,s1)
extern "C" void FxManager_t_Update_0057BBA0(FxManager_t* self, const Camera_t* camera, float timeStep)
{
    FxManager_t_CalcFrustumInfo_0057A7A0(self, camera);
    for (FxSystemBP_t* blueprint = (FxSystemBP_t*)self->blueprintsHead; blueprint; blueprint = blueprint->next) {
        FxSystemBP_t_Update_0057C7A0(blueprint, timeStep);
    }

    FxSphere_t playerLow;
    FxSphere_t_FxSphere_t_0057CE40(&playerLow);
    SetCentre(&playerLow, PlayerPosition());
    playerLow.centre[1] = (float)(playerLow.centre[1] + 0.5);
    playerLow.radius = 0.4f;

    FxSphere_t playerHigh;
    FxSphere_t_FxSphere_t_0057CE40(&playerHigh);
    SetCentre(&playerHigh, PlayerPosition());
    playerHigh.centre[1] = (float)(playerHigh.centre[1] + (double)1.2f);
    playerHigh.radius = playerLow.radius;

    int32_t count = self->numSystems;
    if (count != 0 && (self->sortEntries == nullptr || count > self->sortCapacity)) {
        Mem_Free_00580EF0(self->sortEntries);
        Mem_Free_00580EF0(self->sortPointers);
        self->sortCapacity = count;
        void* entries = Mem_Alloc_00580ED0(ArrayBytes((uint32_t)count, sizeof(FxSortEntry_t)));
        if (entries) {
            VectorConstructorIterator_004149D0(entries, sizeof(FxSortEntry_t), count,
                                               (void*)FxSortEntry_t_FxSortEntry_t_0057A2B0);
        }
        self->sortEntries = entries;
        self->sortPointers =
            (void**)Mem_Alloc_00580ED0(ArrayBytes((uint32_t)self->sortCapacity, sizeof(FxSortEntry_t*)));
    }

    FxSystem_t* nextSystem = self->systemsHead;
    for (int32_t i = 0; i < count; i++) {
        const Frame_t* cameraFrame = (const Frame_t*)camera->frame;
        Matrix matrix = CompositeMatrix(nextSystem);
        Vec4 toCamera = {};
        Vec3_Sub_0060D830(&toCamera, Translation(&cameraFrame->local), Translation(&matrix));
        ((FxSortEntry_t*)self->sortEntries)[i].system = nextSystem;
        float distance = Vec3_Length_0060DA40(&toCamera);
        FxSortEntry_t* entry = &((FxSortEntry_t*)self->sortEntries)[i];
        entry->cameraDistance = distance;
        self->sortPointers[i] = entry;
        nextSystem = nextSystem->next;
    }
    if (count != 0) {
        SortByCameraDistance_0057AC10((FxSortEntry_t**)self->sortPointers, count);
    }

    for (int32_t i = 0; i < count; i++) {
        const FxSortEntry_t* entry = (const FxSortEntry_t*)self->sortPointers[i];
        FxSystem_t* system = entry->system;
        if (FxSystem_t_Update_0057D7F0(system, entry->cameraDistance, timeStep) != 0) {
            FxManager_t_DestroyFxSystem_0057B880(self, system);
            continue;
        }
        PlayEffectSound(system);
        float sinceDamage = (float)((double)g_GameTimeMs_006ECE6C - g_LastFireDamageTime_0076BF34);
        if (sinceDamage > (float)kFireDamageInterval && FxSystem_t_GetPlayStatus_0057CA30(system) == 0) {
            BurnPlayer(system, &playerLow, &playerHigh);
        }
    }
}

// ---------------------------------------------------------------- blood on characters

// Finds where a ray from `origin` along `direction` meets the sphere around the bone, and puts a
// gunshot wound at the matching place of the ped's texture. The place comes from the angle around
// the bone and the position along it.
// @fn 0x00595E70 void(ecx,s0,s1,s2,s3)
extern "C" void BloodSplatConfig_t_TraceHitOnBody_00595E70(BloodSplatConfig_t* self, CPed* ped, int32_t boneId,
                                                           const Vec4* origin, const Vec4* direction)
{
    Vec4* hitPoint = &AT(Vec4, self, 0xCD58);
    Vec4* rayDirection = &AT(Vec4, self, 0xCD78);
    Vec4* fromOrigin = &AT(Vec4, self, 0xCD88);
    float* radiusSquared = &AT(float, self, 0xCD98);

    Frame_t* bone = CPed_GetBoneNode_004F7E00(ped, boneId);
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    *rayDirection = *direction;

    // The head has no hit zone; it gets a sphere half as large again as the one of the mouth.
    CSphere_t headSphere = {};
    const void* centre;
    float sphereRadiusSquared;
    if (boneId == kBoneHeadFrame) {
        CPedHead_GetMouthSphere_005230B0((CPedHead*)ped->head, &headSphere);
        headSphere.radius = (float)(headSphere.radius * 1.5);
        headSphere.radiusSquared = (float)((double)headSphere.radius * headSphere.radius);
        centre = &headSphere.centre;
        sphereRadiusSquared = headSphere.radiusSquared;
    } else {
        const HitZone_t* zone = CPed_GetHitZoneData_004F9C00(ped, boneId);
        if (!zone) {
            return;
        }
        centre = zone->position;
        sphereRadiusSquared = zone->radiusSquared;
    }

    // Ray against sphere: the nearer of the two solutions.
    Vec4 difference = {};
    Vec3_Sub_0060D830(&difference, centre, origin);
    *fromOrigin = difference;
    *radiusSquared = sphereRadiusSquared;
    float along = Vec3_Dot_0060D8E0(rayDirection, fromOrigin);
    float directionSquared = Vec3_Dot_0060D8E0(rayDirection, rayDirection);
    float distanceSquared = Vec3_Dot_0060D8E0(fromOrigin, fromOrigin);
    float discriminant =
        (float)((double)along * along - ((double)distanceSquared - *radiusSquared) * directionSquared);
    if (discriminant < 0.0f) {
        return;
    }
    float root = (float)sqrt(discriminant);
    float distance = (float)(((double)along - root) / directionSquared);
    Vec4 step = {};
    Vec3_Scale_0060D860(&step, rayDirection, distance);
    Vec4 point = {};
    Vec3_Add_0060D800(&point, origin, &step);
    *hitPoint = point;

    // The hit point as seen from the bone.
    float radius = (float)sqrt(*radiusSquared);
    Matrix toBone = {};
    toBone.m[3][3] = 1.0f;
    Matrix_Invert_0057F450(&toBone, &bone->world, false);
    Vec4 local = {};
    Vec3_TransformBy_00580410(&local, hitPoint, &toBone);
    self->hitBoneId = boneId;
    AT(CPed*, self, 0xCDB0) = ped;
    Vec4 scaled = {};
    Vec3_Scale_0060D860(&scaled, &local, g_HitPointScale_006CF6BC);
    AT(Vec4, self, 0xCDA0) = scaled;
    if (AT(uint8_t, self, 0xCD54) != 0) {
        NullStub_004E1150();  // was a debug drawing: hit point, 0.1f, colour -1, 1, 1
    }

    static const BodyTextureArea AREAS[] = {
        {0.021484375f, 0.009765625f, 0.4453125f, 0.2421875f},
        {0.017578125f, 0.234375f, 0.44921875f, 0.30078125f},
        {0.041015625f, 0.37890625f, 0.158203125f, 0.68359375f},
        {0.306640625f, 0.369140625f, 0.412109375f, 0.677734375f},
        {0.751953125f, 0.40234375f, 0.96875f, 0.546875f},
        {0.775390625f, 0.546875f, 0.974609375f, 0.673828125f},
        {0.52734375f, 0.40234375f, 0.712890625f, 0.546875f},
        {0.517578125f, 0.546875f, 0.712890625f, 0.658203125f},
    };

    float inverseRadius = radius == 0.0f ? 0.0f : (float)(1.0 / radius);
    Vec3_Scale_0060D860(&local, &local, inverseRadius);

    float around;
    float lengthwise = (float)(local.x * 0.5 + 0.5);
    const BodyTextureArea* area;
    switch (boneId) {
    case kBone_448:
        area = &AREAS[0];
        around = BloodSplatConfig_t_AngleToUnit_00595B80(-local.y, -local.z);
        lengthwise = (float)(1.0 - (local.x * 0.5 + 0.5));
        break;
    case kBone_415:
        area = &AREAS[1];
        around = BloodSplatConfig_t_AngleToUnit_00595B80(-local.y, -local.z);
        lengthwise = (float)(1.0 - (local.x * 0.5 + 0.5));
        break;
    case kBone_3FC:
        area = &AREAS[2];
        around = BloodSplatConfig_t_AngleToUnit_00595B80(-local.y, local.z);
        break;
    case kBone_3FD:
        area = &AREAS[2];
        around = BloodSplatConfig_t_AngleToUnit_00595B80(-local.z, -local.y);
        break;
    case kBone_432:
        area = &AREAS[3];
        around = BloodSplatConfig_t_AngleToUnit_00595B80(local.y, -local.z);
        break;
    case kBone_433:
        area = &AREAS[3];
        around = BloodSplatConfig_t_AngleToUnit_00595B80(-local.z, -local.y);
        break;
    case kBone_3EA:
        area = &AREAS[4];
        around = BloodSplatConfig_t_AngleToUnit_00595B80(local.y, -local.z);
        break;
    case kBone_3FB:
        area = &AREAS[5];
        around = BloodSplatConfig_t_AngleToUnit_00595B80(local.y, -local.z);
        break;
    case kBone_420:
        area = &AREAS[6];
        around = BloodSplatConfig_t_AngleToUnit_00595B80(-local.y, local.z);
        break;
    case kBone_431:
        area = &AREAS[7];
        around = BloodSplatConfig_t_AngleToUnit_00595B80(-local.y, local.z);
        break;
    default:
        AT(int32_t, self, 0xCD50) = 0;
        return;
    }

    float width = (float)((double)area->right - area->left);
    float height = (float)((double)area->bottom - area->top);
    float u = (float)((double)width * around + area->left);
    float v = (float)((double)height * lengthwise + area->top);
    if (u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f) {
        CharDamage_t_AddDamage_0042E79E(CharDamage_t_GetInstance_005B8D00(), ped, u, v, "gunshot1", 0);
    }
    AT(int32_t, self, 0xCD50) = 0;
}

// ---------------------------------------------------------------- blood on the screen

// A random number from -3000 to 2999.
static double RandomOffset()
{
    return (uint32_t)Random_00401000() % 6000 - 3000.0;
}

// Puts a group of splats on the screen if the blood at `position` is close enough to the camera.
// They land where the blood is seen, or at a random place if that is not on the screen.
// `fewerInView` makes the group smaller, unless it is at the left of the screen with y of at least 0.5.
// Returns false if the blood is too far away or there is no free splat.
// @fn 0x005B78B0 al(ecx,s0,s1,s2)
extern "C" bool ScreenSplatPool_t_AddSplat_005B78B0(ScreenSplatPool_t* self, const Vec4* position, float radius,
                                                    int32_t fewerInView)
{
    ScreenSplatSettings* settings = &AT(ScreenSplatSettings, self, 0xE5C);
    if (self->freeFirst == nullptr) {
        return false;
    }
    const Camera_t* camera = g_Camera_00789488;
    if (camera == nullptr) {
        camera = g_FrontendCamera_0075B6F0;
    }
    const Vec4* cameraPosition = Translation(&((const Frame_t*)camera->frame)->local);

    SearchSphere_t bloodSphere;
    SearchSphere_t_Constructor_0043EA00(&bloodSphere, position, radius);
    SearchSphere_t cameraSphere;
    SearchSphere_t_Constructor_0043EA00(&cameraSphere, cameraPosition, settings->cameraRadius);
    if (Sphere_TestSphere_004D8540((const ColSphere_t*)&cameraSphere, (const ColSphere_t*)&bloodSphere) == 0) {
        return false;
    }

    // The point on the sphere around the camera that is towards the blood.
    const float EPSILON = 0.00001f;
    Vec4 toBlood = {};
    Vec3_Sub_0060D830(&toBlood, position, cameraPosition);
    if (!(fabs(toBlood.x) <= EPSILON && fabs(toBlood.y) <= EPSILON && fabs(toBlood.z) <= EPSILON)) {
        float inverseLength = (float)(1.0 / Vec3_Length_0060DA40(&toBlood));
        Vec3_Scale_0060D860(&toBlood, &toBlood, inverseLength);
    }
    Vec3_Scale_0060D860(&toBlood, &toBlood, settings->cameraRadius);
    Vec4 point = {};
    Vec3_Add_0060D800(&point, cameraPosition, &toBlood);

    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    Vec4 projected = {};
    Vec3_TransformBy_00580410(&projected, &point, GetScreenMatrix_004E2940(camera, &matrix));

    float x = 0.0f;
    float y = 0.0f;
    bool onScreen = false;
    if (projected.z > 0.0f) {
        x = (float)((double)projected.x / projected.z);
        y = (float)((double)projected.y / projected.z);
        onScreen = x > 0.0 - settings->marginX && x < settings->marginX + 1.0 && y > 0.0 - settings->marginY &&
                   y < settings->marginY + 1.0;
    }
    if (!onScreen) {
        // A small step from the last random place, or near the middle when that leaves the screen.
        x = (float)(RandomOffset() / settings->randomStepDivisor + settings->lastRandom[0]);
        y = (float)(RandomOffset() / settings->randomStepDivisor + settings->lastRandom[1]);
        if (x < settings->marginX || x > 1.0 - settings->marginX) {
            x = (float)(RandomOffset() / settings->randomStepDivisor + 0.5);
        }
        if (y < settings->marginY || y > 1.0 - settings->marginY) {
            y = (float)(RandomOffset() / settings->randomStepDivisor + 0.5);
        }
        settings->lastRandom[0] = x;
        settings->lastRandom[1] = y;
        settings->lastRandom[2] = 0.0f;
        settings->lastRandom[3] = 0.0f;
    }

    // The settings are changed for this one group and put back at the end.
    bool fewer = fewerInView != 0 && (x > 0.25f || y < 0.5f);
    float oldSizeRange = settings->sizeRange;
    int32_t oldSplatsPerGroup = settings->splatsPerGroup;
    if (fewer) {
        settings->splatsPerGroup = (int32_t)((uint32_t)oldSplatsPerGroup / g_ScreenSplatReduction_006D2AF8);
        settings->sizeRange = (float)((double)settings->sizeRange / g_ScreenSplatReduction_006D2AF8);
    }

    for (int32_t i = 0; i < settings->splatsPerGroup; i++) {
        uint32_t random = (uint32_t)Random_00401000();
        uint32_t randomSize = random % (uint32_t)(int64_t)settings->sizeRange;
        float sizeUnits = (float)((double)randomSize + settings->minSize);
        float size = (float)((double)sizeUnits / settings->sizeDivisor);

        // Smaller splats land further from the middle of the group.
        double spread = 2.0 - size;
        float offsetX = (float)RandomOffset();
        float splatX = (float)(offsetX / 3000.0 * settings->spreadX * spread + x);
        float offsetY = (float)RandomOffset();
        float splatY = (float)(offsetY / 3000.0 * settings->spreadY * spread + y);
        if (splatX < settings->marginX || splatX > 1.0 - settings->marginX || splatY < settings->marginY ||
            splatY > 1.0 - settings->marginY) {
            continue;
        }

        ScreenSplat_t* splat = ScreenSplatPool_t_PopFree_005B73A0(self);
        if (splat == nullptr) {
            break;
        }
        ScreenSplatPool_t_MoveToActive_005B7350(self, splat);
        splat->x = splatX;
        splat->age = 0;
        splat->y = splatY;
        splat->unk_8[0] = 0.0f;
        splat->unk_8[1] = 0.0f;
        splat->size = size;
        splat->red = (uint8_t)settings->red;
        splat->green = (uint8_t)settings->green;
        splat->blue = (uint8_t)settings->blue;
        splat->alpha = (uint8_t)settings->alpha;
    }

    if (fewer) {
        settings->sizeRange = oldSizeRange;
        settings->splatsPerGroup = oldSplatsPerGroup;
    }
    return true;
}
