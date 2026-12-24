// Drawing an entity, the scripted helicopter's searchlight, flight and gun, and the turning of the
// searchlights placed in a level.
#include "mh2/crt.h"
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/FadedEntityRenderer_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HeliDetector_t.h"
#include "mh2/classes/HeliSearchlight_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/SearchLight_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/neo_CHelicopter.h"
#include "mh2/classes/neo_EntityFadeController.h"

enum EntityFlags : uint32_t {
    kEntityNotDrawn = 0x800,         // also keeps it out of the entity grid
    kEntityPlaced = 0x100000,        // set when it is created; the first draw updates its matrices and clears it
};

enum TypeFlags : uint32_t {
    kTypeDontLight = 0x100,
    kTypeAdditiveBlend = 0x4000000,
    kTypeNoDepthWrite = 0x8000000,
};

// Sets of class bits, as CEntity::classFlags holds them.
enum EntityClass : uint32_t {
    kClassCharacter = 0x3,
    kClassPed = 0x7,
    kClassPlayer = 0x20F,
    kClassCollectable = 0x1001,
    kClassWeapon = 0x3001,
    kClassDoor = 0x60001,
    kClassPedHead = 0x1000001,
};

enum RenderState {
    kState_DepthWrite = 8,
    kState_SourceBlend = 10,
    kState_DestBlend = 11,
    kState_AlphaBlend = 12,
    kState_DepthBias = 32,  // a float, passed as its bits
};

enum { kBlend_One = 2 };

enum { kLight_AffectsAll = 3 };  // bit 0 objects, bit 1 the map

enum HeliSearchlightMode {
    kHeliLight_Off = 0,
    kHeliLight_Point = 1,
    kHeliLight_FollowEntity = 2,
    kHeliLight_LookAt = 3,  // the target is relative to the helicopter and its flight direction
};

enum SearchLightMode {
    kSearchLight_TurnToPlayer = 1,
    kSearchLight_TurnToTarget = 2,
    kSearchLight_LockedOnPlayer = 3,
    kSearchLight_Frozen = 4,
};

enum { kEventHeliLightReachedTarget = 0x5E };

extern "C" {
extern CPlayer* g_Player_00789490;
extern Light_t* g_EntityLight_00788BEC;
extern Light_t* g_WorldLight_00788BF4;
extern int32_t g_LightsChanged_00788BE0;
extern bool g_DrawReflections_00789462;  // (?)
extern float g_FrameTime_006ECE68;       // seconds
extern const char* g_HeliShotTypeName_0069FDAC;
extern const Vec4 g_AxisX_006B3218;
extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_AxisZ_006B3238;

// @abi 0x004E3EE0 void(ecx)
void CEntity_UpdateWindSway_004E3EE0(CEntity* self);
// @abi 0x00584080 void(ecx)
void EntityFadeController_Update_00584080(neo_EntityFadeController* self);
// @abi 0x005841A0 st0(ecx)
float EntityFadeController_GetAlpha_005841A0(neo_EntityFadeController* self);
// @abi 0x00587AC0 eax()
FadedEntityRenderer_t* FadedEntityRenderer_t_GetInstance_00587AC0();
// @abi 0x005879A0 eax(ecx,s0)
word_t FadedEntityRenderer_t_AddEntity_005879A0(FadedEntityRenderer_t* self, CEntity* entity);
// @abi 0x004E46D0 void(ecx)
void CEntity_ActivateLights_004E46D0(CEntity* self);
// @abi 0x004E2460 void()
void ResetActiveLights_004E2460();
// @abi 0x0060B790 eax(s0,s1)
int32_t GetRenderState_0060B790(int32_t state, void* value);
// @abi 0x0060BFC0 eax(s0,s1)
int32_t SetRenderState_0060BFC0(int32_t state, word_t value);
// @abi 0x00609640 void(s0:b)
void SetAdditiveFogColour_00609640(bool additive);
// @abi 0x0060A240 void()
void ToggleCullMode_0060A240();
// @abi 0x005BBFB0 void(ecx,s0)
void Clump_t_ShowOnlyAtomic_005BBFB0(Clump_t* self, void* shown);
// @abi 0x005BBD50 void(ecx,s0,s1:b,s2,s3)
void Clump_t_RenderLit_005BBD50(Clump_t* self, int32_t alpha, uint8_t lights, word_t unused, word_t unused2);
// @abi 0x00433BA7 void(ecx)
void CEntity_RenderReflection_00433BA7(CEntity* self);

// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);
// @abi 0x004DF850 st0(s0,s1)
float RandomRange_004DF850(float min, float max);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);  // radians
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* a);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// These three also set out->w to 0, and return out.
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const void* a, const void* b);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const void* a, const void* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const void* a, float scale);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(void* self, const Vec4* source);

// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);

// @abi 0x004EC530 eax(s0)
CEntity* FindEntityByName_004EC530(const char* name);
// @abi 0x005DFCC0 eax(s0,s1)
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);
// @abi 0x0048BEC0 eax(ecx)
int32_t CPedBodyAnim_t_IsExecuteDeath_0048BEC0(CPedBodyAnim_t* self);
// @abi 0x007CD8D0 eax(ecx)
int32_t CPedBodyAnim_t_IsExecuteDamage_007CD8D0(CPedBodyAnim_t* self);
// @abi 0x005981B0 eax(ecx)
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
// @abi 0x00605470 eax(s0,s1,s2)
int32_t CWeaponManager_t_CreateExplosion_00605470(const String_t* typeName, const Vec4* position, const Vec4* direction);
// @abi 0x00420776 eax(s0,s1,s2,s3,s4)
int32_t cDMAudio_PlayEnvSoundAtPosition_00420776(const float* position, int32_t bank, const char* sample,
    int32_t volume, int32_t radius);
// @abi 0x004F7020 void(ecx,s0:b)
void CCharacter_UpdateLightingFromGround_004F7020(CCharacter* self, bool force);

// @abi 0x005BB950 void(ecx)
void Sub_005BB950(HeliSearchlight_t* self);
// @abi 0x00538580 al(ecx,s0)
bool HeliSearchlight_t_IsEntityInBeam_00538580(HeliSearchlight_t* self, CEntity* entity);
// @abi 0x00538770 void(ecx,s0)
void CHelicopter_UpdateOrientation_00538770(neo_CHelicopter* self, const Vec4* lookAt);
// @abi 0x00537820 void(ecx,s0,s1:b,s2:b)
void CHelicopter_FlyTo_00537820(neo_CHelicopter* self, const Vec4* position, uint8_t snap, uint8_t slowAtTarget);
// @abi 0x0053A0E0 void(ecx)
void CHelicopter_UpdatePath_0053A0E0(neo_CHelicopter* self);
// @abi 0x00539170 void(ecx)
void CHelicopter_UpdateMovement_00539170(neo_CHelicopter* self);
// @abi 0x00539110 void(ecx)
void CHelicopter_UpdateDetection_00539110(neo_CHelicopter* self);
// @abi 0x00537710 void(ecx)
void CHelicopter_SpinRotor_00537710(neo_CHelicopter* self);

// @abi 0x005F91A0 al(ecx,s0)
bool SearchLight_t_MoveTargetTowards_005F91A0(SearchLight_t* self, const Vec4* position);

// Defined below.
void HeliSearchlight_t_AimLight_00537BA0(HeliSearchlight_t* self, const Vec4* position);
void HeliSearchlight_t_Update_005380A0(HeliSearchlight_t* self);
void CHelicopter_UpdateFlight_00538E10(neo_CHelicopter* self);
}

static inline Frame_t* FrameOf(const CEntity* entity) { return ((Clump_t*)entity->clump)->rootFrame; }
static inline Vec4* PositionOf(const CEntity* entity) { return (Vec4*)FrameOf(entity)->local.m[3]; }
static inline CTypeData* TypeDataOf(const CEntity* entity) { return (CTypeData*)entity->typeData; }
static inline bool HasAllBits(uint32_t value, uint32_t bits) { return (value & bits) == bits; }

static inline HeliSearchlight_t* SearchlightOf(neo_CHelicopter* heli) { return (HeliSearchlight_t*)heli->searchlight; }
static inline HeliDetector_t* DetectorOf(neo_CHelicopter* heli) { return (HeliDetector_t*)heli->detector; }

static inline float FrameTime() { return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f; }

static inline word_t FloatBits(float value)
{
    uint32_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

// Makes the vector unit length unless every axis is within 0.00001 of zero (an inlined copy of
// Vec3Normalise).
static inline void NormaliseUnlessZero(Vec4* v)
{
    const float epsilon = 1e-05f;
    if (!((float)fabs(v->x) <= epsilon && (float)fabs(v->y) <= epsilon && (float)fabs(v->z) <= epsilon)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

// ---- Drawing an entity ----------------------------------------------------------------------------

// Draws the entity with its own light colour, blending and depth settings. One that is fading in or
// out is put on the list of faded entities instead, and drawn later.
// @fn 0x004E5D90 void(ecx)
extern "C" void CEntity_Render_004E5D90(CEntity* self)
{
    if (self->flags & kEntityNotDrawn) {
        return;
    }
    CEntity_UpdateWindSway_004E3EE0(self);
    if (!TypeDataOf(self)->hasModel) {
        return;
    }
    if (self->flags & kEntityPlaced) {
        CallThis<void>(VFUNC(self, 0x50), self, (int32_t)0);  // matrix update
        self->flags &= ~(uint32_t)kEntityPlaced;
    }

    g_WorldLight_00788BF4->flags &= ~(uint32_t)kLight_AffectsAll;
    Light_t* light = g_EntityLight_00788BEC;
    g_LightsChanged_00788BE0 = 1;
    *(Vec4*)light->colour = *(const Vec4*)&self->ambientColour;

    if (self->fadeController && self->fadeController->isFading) {
        EntityFadeController_Update_00584080(self->fadeController);
        FadedEntityRenderer_t_AddEntity_005879A0(FadedEntityRenderer_t_GetInstance_00587AC0(), self);
        return;
    }
    if (self->classFlags == kClassPedHead) {
        // A head fades with its ped.
        const CEntity* owner = (const CEntity*)((CPedHead*)self)->ownerPed;
        if (owner && owner->fadeController && EntityFadeController_GetAlpha_005841A0(owner->fadeController) < 1.0f) {
            FadedEntityRenderer_t_AddEntity_005879A0(FadedEntityRenderer_t_GetInstance_00587AC0(), self);
            return;
        }
    }

    if (self->hasLights) {
        CEntity_ActivateLights_004E46D0(self);
    }

    int32_t savedSourceBlend;
    int32_t savedDestBlend;
    uint8_t savedAlphaBlend;
    if (TypeDataOf(self)->flags & kTypeAdditiveBlend) {
        GetRenderState_0060B790(kState_SourceBlend, &savedSourceBlend);
        GetRenderState_0060B790(kState_DestBlend, &savedDestBlend);
        GetRenderState_0060B790(kState_AlphaBlend, &savedAlphaBlend);
        SetRenderState_0060BFC0(kState_SourceBlend, kBlend_One);
        SetRenderState_0060BFC0(kState_DestBlend, kBlend_One);
        SetRenderState_0060BFC0(kState_AlphaBlend, 1);
        SetAdditiveFogColour_00609640(true);
    }
    if (TypeDataOf(self)->depthoffset != 0.0f) {
        SetRenderState_0060BFC0(kState_DepthBias, FloatBits(TypeDataOf(self)->depthoffset));
    }
    uint8_t savedDepthWrite = 0;
    if (TypeDataOf(self)->flags & kTypeNoDepthWrite) {
        GetRenderState_0060B790(kState_DepthWrite, &savedDepthWrite);
        SetRenderState_0060BFC0(kState_DepthWrite, 0);
    }

    if (self->fadeAlpha > 0) {
        bool isLit = (TypeDataOf(self)->flags & kTypeDontLight) == 0;
        if (!HasAllBits(self->classFlags, kClassCharacter) && !HasAllBits(self->classFlags, kClassPlayer)
            && (uint32_t)self->numLods > 1) {
            Clump_t_ShowOnlyAtomic_005BBFB0((Clump_t*)self->clump, self->lodAtomics[self->useLowDetail]);
        }
        Clump_t_RenderLit_005BBD50((Clump_t*)self->clump, (uint8_t)self->fadeAlpha, isLit, 0,
            (word_t)&AT(uint8_t, self, 0xFC));

        if (g_DrawReflections_00789462) {
            uint32_t classFlags = self->classFlags;
            if (HasAllBits(classFlags, kClassPed) || HasAllBits(classFlags, kClassPedHead)
                || HasAllBits(classFlags, kClassCollectable) || HasAllBits(classFlags, kClassWeapon)
                || HasAllBits(classFlags, kClassDoor)) {
                ToggleCullMode_0060A240();
                CEntity_RenderReflection_00433BA7(self);
                ToggleCullMode_0060A240();
            }
        }
    }

    ResetActiveLights_004E2460();
    if (TypeDataOf(self)->depthoffset != 0.0f) {
        SetRenderState_0060BFC0(kState_DepthBias, FloatBits(0.0f));
    }
    if (TypeDataOf(self)->flags & kTypeAdditiveBlend) {
        SetRenderState_0060BFC0(kState_SourceBlend, (uint32_t)savedSourceBlend);
        SetRenderState_0060BFC0(kState_DestBlend, (uint32_t)savedDestBlend);
        SetRenderState_0060BFC0(kState_AlphaBlend, savedAlphaBlend);
        SetAdditiveFogColour_00609640(false);
    }
    if (TypeDataOf(self)->flags & kTypeNoDepthWrite) {
        SetRenderState_0060BFC0(kState_DepthWrite, savedDepthWrite);
    }
}

// ---- The helicopter's searchlight -----------------------------------------------------------------

// Turns the light towards a position. With jitter set, the aim wanders around it: a random walk that
// turns back when it gets further than jitterMax away.
// @fn 0x00537BA0 void(ecx,s0)
extern "C" void HeliSearchlight_t_AimLight_00537BA0(HeliSearchlight_t* self, const Vec4* position)
{
    if (!self->light) {
        return;
    }

    Vec4 aim = *position;
    if (self->jitterMax > 0.0f && (self->mode == kHeliLight_Point || self->mode == kHeliLight_LookAt)) {
        float randomX = RandomFloatInRange_0057DC70(-self->jitterRange, self->jitterRange);
        float randomZ = RandomFloatInRange_0057DC70(-self->jitterRange, self->jitterRange);
        float frameTime = FrameTime();
        Vec4 kick = {randomX * frameTime, 0.0f, randomZ * frameTime, 0.0f};
        Vec4 newVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&newVelocity, self->jitterVelocity, &kick);
        Vec4 newOffset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&newOffset, self->jitterOffset, &newVelocity);

        Vec4* velocity = (Vec4*)self->jitterVelocity;
        if (self->jitterMax > Vec3_Length_0060DA40(&newOffset)) {
            *(Vec4*)self->jitterOffset = newOffset;
            *velocity = newVelocity;
        } else {
            Vec4 reversed = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Negate_0060D8C0(&reversed, velocity);
            *velocity = reversed;
        }

        float speed = Vec3_Length_0060DA40(velocity);
        if (self->jitterSpeedMax < speed) {
            Vec3_Scale_0060D860(velocity, velocity, self->jitterSpeedMax / speed);
        }
        Vec3_Add_0060D800(&aim, &aim, self->jitterOffset);
    }

    // The position comes from the entity's frame, the rotation goes to the frame of the light itself.
    Frame_t* lightFrame = ((Light_t*)self->light->light)->frame;
    Vec4 lightPosition = *PositionOf(self->light);

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &aim, &lightPosition);
    direction.w = 0.0f;
    NormaliseUnlessZero(&direction);

    Vec4 other = {-direction.y, direction.z, direction.x, 0.0f};  // parallel only along (1, 1, -1)
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&right, &other, &direction);
    NormaliseUnlessZero(&right);

    Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&up, &direction, &right);
    NormaliseUnlessZero(&up);

    *(Vec4*)lightFrame->local.m[2] = direction;
    *(Vec4*)lightFrame->local.m[1] = up;
    *(Vec4*)lightFrame->local.m[0] = right;

    AT(Vec4, self, 0x90) = *position;  // where it is aimed now
    AT(Vec4, self, 0x18) = *position;  // the smoothed aim Update works on
}

// Works out where the light should point (a place, a named entity, or a place relative to the
// helicopter), swings the beam there at a limited speed, and updates the light.
// @fn 0x005380A0 void(ecx)
extern "C" void HeliSearchlight_t_Update_005380A0(HeliSearchlight_t* self)
{
    if (self->mode == kHeliLight_Off) {
        return;
    }

    if (self->mode == kHeliLight_FollowEntity) {
        CEntity* entity = FindEntityByName_004EC530(self->targetName);
        if (entity) {
            *(Vec4*)self->target = *PositionOf(entity);
        } else {
            Sub_005BB950(self);
        }
    }

    Vec4 aim = *(const Vec4*)self->target;
    if (self->mode == kHeliLight_LookAt) {
        Vec4 lightPosition = *PositionOf(self->light);
        Vec4* forward = &AT(Vec4, self, 0x7C);  // the direction of flight
        forward->y = 0.0f;
        if (Vec3_LengthSquared_0060DA30(forward) == 0.0f) {
            aim = lightPosition;
            aim.y = (float)(lightPosition.y - 10.0);  // straight down
        } else {
            Vec3Normalise_0041A840(forward);
            Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Cross_0060D910(&side, forward, &g_AxisY_006B3228);
            Vec4 upPart = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&upPart, &g_AxisY_006B3228, self->target[1]);
            Vec4 sidePart = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&sidePart, &side, self->target[0]);
            Vec4 forwardPart = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&forwardPart, forward, self->target[2]);

            Vec4 ahead = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&ahead, &lightPosition, &forwardPart);
            Vec4 beside = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&beside, &ahead, &sidePart);
            Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&point, &beside, &upPart);
            aim = point;
        }
    }

    if (self->changed) {
        // The beam is still on its way to a new target.
        const Vec4* current = &AT(Vec4, self, 0x90);
        Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&delta, &aim, current);
        if (!Vec3IsZero_0041A300(&delta) && Vec3_Length_0060DA40(&delta) > 0.1f) {
            float distance = Vec3_Length_0060DA40(&delta);
            Vec3_Scale_0060D860(&delta, &delta, (float)(1.0 / distance));

            // A speed above 1000 means: 1000 less, and without smoothing.
            double speed = AT(float, self, 0x4C);
            bool isSmooth = speed <= 1000.0;
            if (!isSmooth) {
                speed -= 1000.0;
            }
            float step = (float)((double)GetFrameDelta_004892F0() * (float)speed * 500.0);
            if (step > distance) {
                step = distance;
            }

            Vec4* velocity = &AT(Vec4, self, 0x28);
            Vec4 wanted, newPart, oldPart, sum;
            const Vec4* added = VectorScale_00430900(&newPart, VectorScale_00430900(&wanted, &delta, step), 0.1f);
            *velocity = *VectorAdd_004308D0(&sum, VectorScale_00430900(&oldPart, velocity, 0.9f), added);

            if (isSmooth) {
                Vec4* smoothAim = &AT(Vec4, self, 0x18);
                Vec4 moved, smoothPart, currentPart, blended;
                Vec4_t_Set_00414BF0(smoothAim, VectorAdd_004308D0(&moved, smoothAim, velocity));
                const Vec4* pull = VectorScale_00430900(&smoothPart, smoothAim, 0.05f);
                aim = *VectorAdd_004308D0(&blended, VectorScale_00430900(&currentPart, current, 0.95f), pull);
            } else {
                Vec4 move, next;
                aim = *VectorAdd_004308D0(&next, current, VectorScale_00430900(&move, &delta, step));
            }
        } else if (self->mode == kHeliLight_Point) {
            TriggerEntityEvent_005DFCC0((CEntity*)self->owner, kEventHeliLightReachedTarget);
            self->changed = false;
        }
    }

    if (self->changed || self->jitterMax > 0.0f || ((neo_CHelicopter*)self->owner)->positionSet) {
        HeliSearchlight_t_AimLight_00537BA0(self, &aim);
    }
    CallThis<void>(VFUNC(self->light, 0x20), self->light);
}

// ---- The helicopter -------------------------------------------------------------------------------

// Turns the helicopter, hangs the searchlight under it, and flies back over the place that is lit
// when the beam gets further from straight down than maxTurnAngle allows.
// @fn 0x00538E10 void(ecx)
extern "C" void CHelicopter_UpdateFlight_00538E10(neo_CHelicopter* self)
{
    HeliSearchlight_t* searchlight = SearchlightOf(self);
    const Vec4* litPosition = &AT(Vec4, searchlight, 0x90);

    Vec4 lookAt;
    if (searchlight->mode == kHeliLight_Off || searchlight->mode == kHeliLight_LookAt) {
        lookAt = *(const Vec4*)self->targetPosition;
    } else {
        lookAt = *litPosition;
    }
    CHelicopter_UpdateOrientation_00538770(self, &lookAt);

    Frame_t* mount = FrameOf(self);
    if (self->spotlightBone) {
        mount = (Frame_t*)self->spotlightBone;
    }
    if (mount->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(mount);
    }
    Vec4 lightPosition = *(const Vec4*)mount->world.m[3];
    lightPosition.y = (float)(lightPosition.y - (double)1.15f);

    CEntityLight* light = searchlight->light;
    *PositionOf(light) = lightPosition;
    light->visibleSector = nullptr;
    Frame_t_MarkDirty_005C0820(FrameOf(searchlight->light));
    *(Vec4*)searchlight->light->position = lightPosition;
    HeliSearchlight_t_Update_005380A0(searchlight);

    if (!(self->maxTurnAngle < 180.0f) || searchlight->mode == kHeliLight_Off) {
        return;
    }
    Vec4 down = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&down, &g_AxisY_006B3228);
    Vec4 beam = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&beam, litPosition, &lightPosition);
    NormaliseUnlessZero(&beam);
    float cosine = Vec3_Dot_0060D8E0(&down, &beam);
    float angle = (float)(ACos_004226E0(cosine) * 180.0 / (double)3.14159274f);
    if (self->maxTurnAngle < angle) {
        Vec4 lightOffset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&lightOffset, PositionOf(searchlight->light), self->currentPosition);
        Vec4 destination = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&destination, litPosition, &lightOffset);
        destination.y = self->currentPosition[1];  // keeps its height
        CHelicopter_FlyTo_00537820(self, &destination, 0, 1);
    }
}

// Whether the player is in the middle of an execution, which the helicopter does not interrupt.
static bool IsPlayerExecuting(CPlayer* player)
{
    bool isVictimDying = false;
    const CPed* victim = (const CPed*)player->executionTarget;
    if (victim) {
        CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)victim->m_pBodyAnim;
        isVictimDying = CPedBodyAnim_t_IsExecuteDeath_0048BEC0(bodyAnim) != 0
            || CPedBodyAnim_t_IsExecuteDamage_007CD8D0(bodyAnim) != 0;
    }
    return CPlayer_IsExecuting_005981B0(player) != 0 || isVictimDying;
}

// Fires at the detector's target while it is in the beam, at fixed intervals. The lower the
// detector's tolerance (its accuracy), the wider the shots scatter. Returns 1 after a shot.
static int32_t UpdateGun(neo_CHelicopter* self)
{
    float* fireTimer = &AT(float, self, 0x2D8);
    if (*fireTimer > 0.0f) {
        *fireTimer -= FrameTime();
        return 0;
    }
    *fireTimer = AT(float, self, 0x2DC);  // time between shots

    const HeliDetector_t* detector = DetectorOf(self);
    if (!detector->enabled || !self->approachOption) {
        return 0;
    }
    CEntity* target = (CEntity*)detector->target;
    if (!target || !HeliSearchlight_t_IsEntityInBeam_00538580(SearchlightOf(self), target)) {
        return 0;
    }
    if (target->classFlags == kClassPlayer && IsPlayerExecuting((CPlayer*)target)) {
        return 0;
    }

    Vec4 muzzle = *PositionOf(SearchlightOf(self)->light);
    muzzle.y = (float)(muzzle.y + (double)1.15f);
    Vec4 chestOffset = {0.0f, 1.5f, 0.0f, 0.0f};
    Vec4 aim;
    VectorAdd_004308D0(&aim, PositionOf(target), &chestOffset);

    float spread = (float)(1.0 - detector->tolerance);
    float scatterX = RandomRange_004DF850(-spread, spread) * 2.0f;
    float scatterY = RandomRange_004DF850(-spread, spread) * 2.0f;
    float scatterZ = RandomRange_004DF850(-spread, spread) * 2.0f;
    Vec4 scatter = {scatterX, scatterY, scatterZ, 0.0f};
    Vec3_Add_0060D800(&aim, &aim, &scatter);

    Vec4 direction;
    Vec3Sub_00415CA0(&direction, &aim, &muzzle);
    Vec3Normalise_0041A840(&direction);

    String_t shotType;
    String_t_String_t_005FDE50(&shotType, g_HeliShotTypeName_0069FDAC);
    int32_t fired = CWeaponManager_t_CreateExplosion_00605470(&shotType, &muzzle, &direction);
    String_t_Dtor_005FDB40(&shotType);
    cDMAudio_PlayEnvSoundAtPosition_00420776(&muzzle.x, 8, "HELI_FIRE", -1, -1);
    return fired;
}

// One step of everything the helicopter does. An entity named after the class itself is left alone.
// The original leaves the gun's result in eax, but nobody uses it.
// @fn 0x0053A3E0 void(ecx)
extern "C" void CHelicopter_UpdateAll_0053A3E0(neo_CHelicopter* self)
{
    if (String_t_Equals_005FDA80((String_t*)&self->name, "EC_HELICOPTER")) {
        return;
    }
    self->positionSet = false;
    CHelicopter_UpdatePath_0053A0E0(self);
    CHelicopter_UpdateMovement_00539170(self);
    CHelicopter_UpdateFlight_00538E10(self);
    CHelicopter_UpdateDetection_00539110(self);
    CHelicopter_SpinRotor_00537710(self);
    UpdateGun(self);
}

// ---- Searchlights placed in the level -------------------------------------------------------------

// Moves the point the light is aimed at according to its mode, turns the light entity towards it,
// and updates the light that falls on the player.
// @fn 0x005F92C0 void(ecx)
extern "C" void SearchLight_t_Update_005F92C0(SearchLight_t* self)
{
    switch (self->mode) {
    case kSearchLight_TurnToPlayer: {
        Vec4 playerPosition = *PositionOf(g_Player_00789490);
        if (SearchLight_t_MoveTargetTowards_005F91A0(self, &playerPosition)) {
            self->mode = kSearchLight_LockedOnPlayer;
        }
        break;
    }
    case kSearchLight_TurnToTarget:
        if (SearchLight_t_MoveTargetTowards_005F91A0(self, (const Vec4*)self->target)) {
            self->mode = kSearchLight_Frozen;
        }
        break;
    case kSearchLight_LockedOnPlayer:
        *(Vec4*)self->aimPosition = *PositionOf(g_Player_00789490);
        break;
    }

    if (self->mode < kSearchLight_TurnToPlayer || self->mode > kSearchLight_Frozen) {
        return;
    }

    if (self->entity) {
        // The light shines along the x axis of its entity.
        Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&direction, self->aimPosition, &AT(Vec4, self, 0x8));  // minus the light's position
        float alongX = (float)fabs(Vec3_Dot_0060D8E0(&direction, &g_AxisX_006B3218));
        float alongZ = (float)fabs(Vec3_Dot_0060D8E0(&direction, &g_AxisZ_006B3238));
        Vec4 reference = alongZ > alongX ? g_AxisX_006B3218 : g_AxisZ_006B3238;
        Vec3Normalise_0041A840(&direction);

        Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Cross_0060D910(&side, &direction, &reference);
        Vec3Normalise_0041A840(&side);
        Vec4 third = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Cross_0060D910(&third, &direction, &side);
        Vec3Normalise_0041A840(&third);

        Matrix* matrix = &FrameOf((const CEntity*)self->entity)->local;
        *(Vec4*)matrix->m[2] = third;
        *(Vec4*)matrix->m[1] = side;
        *(Vec4*)matrix->m[0] = direction;
        Frame_t_MarkDirty_005C0820(FrameOf((const CEntity*)self->entity));
    }
    CCharacter_UpdateLightingFromGround_004F7020((CCharacter*)g_Player_00789490, true);
}
