// Light cones: the visible beam of a searchlight or torch, and what it shines on.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/LightConeConfig_t.h"
#include "mh2/classes/LightCone_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/String_t.h"

// Bits of CEntity::classFlags tested here.
enum {
    CLASS_HUNTER = 0x1F,
    CLASS_PLAYER = 0x20F,
    CLASS_LIGHT = 0x401,
    CLASS_COLLECTABLE = 0x1001,
};

// LightCone_t::ownerKind
enum {
    OWNER_OTHER = 0,
    OWNER_LIGHT = 1,
    OWNER_COLLECTABLE = 2,
};

// Classes that line queries leave out.
const uint32_t PED_CLASSES = 0x210;  // hunters and the player
const uint32_t PLAYER_CLASS = 0x200;
const int32_t HIT_ENTITY = 8;          // ColResult_t::hitKind
const int32_t EVENT_LIT_BY_TORCH = 0x62;
const int32_t FORCED_SIGHT_LEVEL = 2;
const int32_t NUM_LIGHT_CONE_BUCKETS = 16;
const double DEGREES_PER_HALF_TURN = 180.0;
const double HALF_TURN = 3.1415927410125732;  // pi as a float

// std::vector of the original's C++ library.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

// Entry of the map from entities to their light cones.
struct WordPair {
    word_t value;
    word_t key;
};

extern "C" {
extern StdVector<WordPair> g_LightCones_00796F90[NUM_LIGHT_CONE_BUCKETS];  // the PtrHashMap_t
// The vector at 00797090, seen through its begin and end pointers.
extern LightConeConfig_t* g_LightConeConfigsBegin_00797094;
extern LightConeConfig_t* g_LightConeConfigsEnd_00797098;
extern CEntity* g_LastTorchLitEntity_00796F88;  // what the player's torch pointed at last
extern int32_t g_IgnoreStreaming_00704FF4;      // treat the whole world as loaded
extern CPlayer* g_Player_00789490;
extern CEntity* g_ForcedSightEntity_006E6D70;  // hunter that is made to see the player
extern int32_t g_ForcedSightLevel_006E6D6C;

// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x004308D0 eax(s0,s1,s2)
void* VectorAdd_004308D0(void* out, const void* a, const void* b);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);

// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);

// @abi 0x004DD7B0 void()
void ClearQueryResults_004DD7B0();
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D56C0 eax(ecx,s0,s1)
int32_t ColLine_t_HitWorldClosest_004D56C0(ColLine_t* self, ColResult_t* result, float* distance);
// Despite its name it returns non-zero when the line hits something.
// @abi 0x004D6730 eax(ecx,s0)
int32_t ColLine_t_TestLineClear_004D6730(ColLine_t* self, uint32_t mask);
// @abi 0x004D6490 eax(ecx,s0,s1,s2,s3,s4,s5,s6:b)
int32_t ColLine_t_FindClosestHitEx_004D6490(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                            ColResult_t* result, float* distance, int32_t boundsOnly,
                                            uint8_t filterByMaterial);

// @abi 0x004F9A80 eax(ecx)
const Vec4* CPed_GetHeadBonePosition_004F9A80(CPed* self);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x0052D0E0 void(ecx,s0)
void CEntityLight_SetRadius_0052D0E0(CEntityLight* self, float radius);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, String_t* other);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x005F9970 eax(s0)
int32_t HashKey_005F9970(const word_t* key);
// @abi 0x007D21D0 void(ecx,s0)
void VectorPushBack8_007D21D0(StdVector<WordPair>* self, const WordPair* value);
}

static Vec4& AsVec4(void* v)
{
    return *(Vec4*)v;
}

static bool IsNearlyZero(const Vec4& v)
{
    const float epsilon = 1e-05f;
    return fabs(v.x) <= epsilon && fabs(v.y) <= epsilon && fabs(v.z) <= epsilon;
}

static void Normalise(void* v)
{
    Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
}

static float ToDegrees(double radians)
{
    return (float)(radians * DEGREES_PER_HALF_TURN / HALF_TURN);
}

// How strongly the cone lights a point: 1 on its axis, 0 at its edge, negative outside the angle,
// and -1 for a point beyond the end of the cone.
// @fn 0x005F9B40 st0(ecx,s0)
extern "C" float LightCone_t_GetIntensityAtPoint_005F9B40(LightCone_t* self, const Vec4* point)
{
    if (Vec3_LengthSquared_0060DA30(self->direction) == 0.0f) {
        return -1.0f;
    }

    Vec4 toPoint = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toPoint, point, self->position);
    float distance = Vec3_Length_0060DA40(&toPoint);
    if (distance == 0.0f) {
        return -1.0f;
    }
    if (!IsNearlyZero(toPoint)) {
        Normalise(&toPoint);
    }

    Vec4 axis = AsVec4(self->direction);
    if (!IsNearlyZero(axis)) {
        Normalise(&axis);
    }

    float cosAngle = Vec3_Dot_0060D8E0(&axis, &toPoint);
    // The cone ends in a flat disc, so its reach grows towards the edge.
    float reach = (float)((double)Vec3_Length_0060DA40(self->direction) / cosAngle);
    if (reach < distance) {
        return -1.0f;
    }
    float degrees = ToDegrees(ACos_004226E0(cosAngle));
    return (float)(1.0 - degrees / (self->angle * 0.5));
}

// Places the cone at its owner, cuts it off where it hits the world, and handles what it shines on:
// a hunter's torch makes him see the player, the player's torch sends an event to the entity it hits.
// @fn 0x005FAB30 void(ecx)
extern "C" void LightCone_t_Update_005FAB30(LightCone_t* self)
{
    Vec4* position = &AsVec4(self->position);
    Vec4* direction = &AsVec4(self->direction);
    Vec4* endNormal = &AT(Vec4, self, 0x24);    // surface normal at the end of the cone
    uint8_t* hitsWorld = &AT(uint8_t, self, 0x58);

    Matrix combined = {};
    combined.m[3][3] = 1.0f;
    Matrix* matrix = self->matrix;
    if (self->localMatrix) {
        Matrix_Multiply_00403418(&combined, self->localMatrix, matrix);
        matrix = &combined;
    }

    *position = AsVec4(matrix->m[3]);
    Vec4 axis = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&axis, matrix->m[2]);
    Vec4 scaled = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&scaled, &axis, self->length);
    *direction = scaled;
    if (self->ownerKind == OWNER_LIGHT) {
        Vec4 reversed = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&reversed, direction);
        *direction = reversed;
    }

    Vec4 opposite = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&opposite, direction);
    *endNormal = opposite;
    *hitsWorld = 0;

    if (AT(uint8_t, self, 0x1)) {  // stopped by the world
        ClearQueryResults_004DD7B0();
        Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
        g_IgnoreStreaming_00704FF4 = 1;
        Vec3_Add_0060D800(&end, position, direction);
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, position, &end);
        ColResult_t result;
        ColResult_t_Constructor_004DEB10(&result);
        float distance = self->length * self->length;
        if (ColLine_t_HitWorldClosest_004D56C0(&line, &result, &distance)) {
            Vec4 toHit = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&toHit, &result.point, position);
            *direction = toHit;
            *endNormal = AsVec4(&result.normal);
            *hitsWorld = 1;
        }
        g_IgnoreStreaming_00704FF4 = 0;
    }

    if (!Vec3IsZero_0041A300(endNormal)) {
        Normalise(endNormal);
    }

    if (self->ownerKind == OWNER_LIGHT) {
        CEntityLight* owner = (CEntityLight*)self->entity;
        // The original has no way out for a missing light here: it would read from address 0.
        const Light_t* light = (const Light_t*)owner->light;
        const float* colour = light ? light->colour : nullptr;
        for (int i = 0; i < 4; i++) {
            AT(float, self, 0x64 + i * 4) = colour[i];
        }
        light = (const Light_t*)owner->light;
        self->angle = ToDegrees(light ? light->coneAngle : 0.0f);
        if (*hitsWorld) {
            CEntityLight_SetRadius_0052D0E0(owner, Vec3_Length_0060DA40(direction));
        }
    } else if (self->ownerKind == OWNER_COLLECTABLE) {
        CEntity* holder = (CEntity*)((CCollectable*)self->entity)->owner;
        uint32_t classFlags = (uint32_t)holder->classFlags;
        if ((classFlags & CLASS_HUNTER) == CLASS_HUNTER) {
            const Vec4* head = CPed_GetHeadBonePosition_004F9A80(g_Player_00789490);
            if (LightCone_t_GetIntensityAtPoint_005F9B40(self, head) > 0.0f) {
                ClearQueryResults_004DD7B0();
                g_IgnoreStreaming_00704FF4 = 1;
                ColLine_t line;
                ColLine_t_ColLine_t_00415CF0(&line, position, head);
                if (ColLine_t_TestLineClear_004D6730(&line, PED_CLASSES) == 0) {
                    g_ForcedSightEntity_006E6D70 = holder;
                    g_ForcedSightLevel_006E6D6C = FORCED_SIGHT_LEVEL;
                }
                g_IgnoreStreaming_00704FF4 = 0;
            }
        } else if (classFlags == CLASS_PLAYER) {
            Vec4 end;
            VectorAdd_004308D0(&end, position, direction);
            ColLine_t line;
            ColLine_t_ColLine_t_00415CF0(&line, position, &end);
            float distance = 100.0f;
            ColResult_t result;
            ColResult_t_Constructor_004DEB10(&result);
            if (!ColLine_t_FindClosestHitEx_004D6490(&line, PLAYER_CLASS, 1, 1, &result, &distance, 1, 0) ||
                result.hitKind != HIT_ENTITY) {
                g_LastTorchLitEntity_00796F88 = nullptr;
                return;
            }
            if (result.entity && result.entity != g_LastTorchLitEntity_00796F88) {
                g_LastTorchLitEntity_00796F88 = result.entity;
                TriggerEntityEvent_005DFCC0(result.entity, EVENT_LIT_BY_TORCH);
            }
        }
    }
}

static uint32_t NumLightConeConfigs()
{
    if (!g_LightConeConfigsBegin_00797094) {
        return 0;
    }
    return (uint32_t)(g_LightConeConfigsEnd_00797098 - g_LightConeConfigsBegin_00797094);
}

// Constructor. The look comes from the configuration called `configName`, if there is one. A light entity
// supplies its own angle and length. `localMatrix` (may be null) is copied and applied before `matrix`.
// @fn 0x005FC110 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" LightCone_t* LightCone_t_LightCone_t_005FC110(LightCone_t* self, CEntity* entity, Matrix* matrix,
                                                          const char* configName, float length, float angle,
                                                          const Matrix* localMatrix)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    LightConeConfig_t* config = &AT(LightConeConfig_t, self, 0x5C);  // the cone's own copy

    self->enabled = 0;
    AT(uint8_t, self, 0x1) = 1;  // stopped by the world
    AsVec4(self->position) = zero;
    AsVec4(self->direction) = zero;
    AT(Vec4, self, 0x24) = zero;
    self->entity = entity;
    self->angle = angle;
    self->matrix = matrix;
    self->localMatrix = nullptr;
    self->length = length;
    self->ownerKind = OWNER_OTHER;
    AT(float, self, 0x3C) = length;
    AT(float, self, 0x40) = length;
    String_t_String_t_005FDA60(&config->name);

    if (localMatrix) {
        Matrix* copy = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
        if (copy) {
            *copy = {};
            copy->m[3][3] = 1.0f;
        }
        Matrix_SetIdentity_0057E390(copy);
        self->localMatrix = copy;
        Matrix_Assign_0057E6F0(copy, localMatrix);
    }

    CEntity* owner = (CEntity*)self->entity;
    uint32_t classFlags = (uint32_t)owner->classFlags;
    if ((classFlags & CLASS_LIGHT) == CLASS_LIGHT) {
        const Light_t* light = (const Light_t*)((CEntityLight*)owner)->light;
        self->angle = ToDegrees(light ? light->coneAngle : 0.0f);
        self->ownerKind = OWNER_LIGHT;
        self->length = light ? light->radius : 0.0f;
    } else if ((classFlags & CLASS_COLLECTABLE) == CLASS_COLLECTABLE) {
        self->ownerKind = OWNER_COLLECTABLE;
    }

    config->colour[0] = 0.8f;
    config->colour[1] = 1.0f;
    config->colour[2] = 1.0f;
    config->colour[3] = 0.75f;
    AT(float, config, 0x18) = 0.1f;
    AT(float, config, 0x1C) = 0.01f;
    AT(float, config, 0x20) = 0.5f;
    AT(float, config, 0x24) = 0.0f;

    if (configName) {
        // No early exit: the last configuration of that name counts.
        for (uint32_t i = 0; i < NumLightConeConfigs(); i++) {
            if (!String_t_Equals_005FDA80(&g_LightConeConfigsBegin_00797094[i].name, configName)) {
                continue;
            }
            if (i >= NumLightConeConfigs()) {
                _invalid_parameter_noinfo_00618954();  // checked vector access
            }
            LightConeConfig_t* source = &g_LightConeConfigsBegin_00797094[i];
            String_t_AssignString_005FDD40(&config->name, &source->name);
            for (int j = 0; j < 4; j++) {
                config->colour[j] = source->colour[j];
            }
            for (int offset = 0x18; offset < 0x28; offset += 4) {
                AT(float, config, offset) = AT(float, source, offset);
            }
        }
    }

    int32_t hash = HashKey_005F9970((const word_t*)&self->entity);
    uint32_t bucket = (hash < 0 ? 0u - (uint32_t)hash : (uint32_t)hash) & (NUM_LIGHT_CONE_BUCKETS - 1);
    WordPair entry = {(word_t)self, (word_t)self->entity};
    VectorPushBack8_007D21D0(&g_LightCones_00796F90[bucket], &entry);
    return self;
}
