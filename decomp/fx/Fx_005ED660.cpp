// Debris (cartridge cases, flares, blood emitters and the like), the movement of the crows and
// rats, and the drawing of debris, vermin, blowing newspapers and all running effects.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CCombat_t.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CEntityLightTypeData.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Crow_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/Rat_t.h"
#include "mh2/classes/RubbishSheet_t.h"
#include "mh2/classes/String_t.h"

enum {
    MAX_RATS = 16,
    NUM_TRAIL_POINTS = 256,
    NUM_NEWSPAPERS = 4,
    SHEETS_PER_NEWSPAPER = 8,
};

enum {
    kState_TextureAddress = 2,  // the game's own numbering of the render states
    kState_DepthTest = 6,
    kState_DepthWrite = 8,
    kState_AlphaBlend = 12,
    kState_AlphaTest = 14,
    kState_Fog = 21,
    kState_CullMode = 41,
};

enum {
    kBlend_One = 2,
    kBlend_SourceAlpha = 5,
    kBlend_InverseSourceAlpha = 6,
};

enum { kPrimitive_Triangles = 1 };
enum { kLightClassId = 0x401, kLightType_Point = 3 };
enum { kLightFlags_Lit = 3 };  // Light_t::flags: 1 objects, 2 map (?)
enum { kDebris_Flare = 10, kDebris_BloodEmitter = 12 };  // CDebris_t::type
enum { kSheet_AtRest = 1 };  // RubbishSheet_t::state
enum { kRatMove_Forced = 2 };  // Rat_t state: goes there however bright it is

// First argument block of the CDebris_t constructor.
struct DebrisSource {
    uint32_t flags;  // three bytes: is a weapon, owner is the player, (?)
    int32_t soundEntityId;
};

// One puff of the trail a piece of debris leaves (CDebris_t::trail, 256 of them).
struct TrailPoint {
    Vec4 position;
    float rotation;
    float size;
    float age;
    bool active;
};
MH2_SIZE(TrailPoint, 0x20);

// The whole of a Rat_t.
struct RatData {
    Vec4 position;
    Vec4 startPosition;
    Vec4 targetPosition;
    Vec4 colour;  // light it is drawn with
    Vec4 startColour;
    Vec4 targetColour;  // colour of the ground at the target
    float heading;  // radians
    float targetHeading;
    Clump_t* clump;
    uint32_t moveStartTime;  // ms
    uint32_t twitchStartTime;  // ms; it trembles for two seconds from then on (?)
    uint8_t state;
    bool active;
};
MH2_OFFSET(RatData, clump, 0x68);
MH2_OFFSET(RatData, active, 0x75);
MH2_SIZE(RatData, 0x78);

// The part of a RubbishSheet_t that is drawn.
struct SheetData {
    Vec3 restPosition;
    Vec3 movingPosition;
};

struct ImVertex {
    Vec3 position;
    uint8_t red, green, blue, alpha;
    float u, v;
};
MH2_SIZE(ImVertex, 0x18);

extern "C" {
// Memory, strings, lists and random numbers
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x0041AFC0 eax(ecx)
void* List_t_GetNext_0041AFC0(PtrList_t* self);
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00401040 st0()
float RandomFloat_00401040();
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();

// Vectors, matrices and frames
// @abi 0x00414A50 eax(ecx)
void* Vec4Zero_00414A50(void* self);
// @abi 0x0057DE70 al(s0,s1,s2)
bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* v);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// These three clear all four floats of `out`, then work on three, and return `out`.
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
// @abi 0x004308D0 eax(s0,s1,s2)
void* VectorAdd_004308D0(void* out, const void* a, const void* b);
// @abi 0x00430900 eax(s0,s1,s2)
void* VectorScale_00430900(void* out, const void* a, float scale);
// @abi 0x00414C60 eax(ecx,s0)
void* Vec3ScaleAssign_00414C60(void* self, float scale);
// @abi 0x00489140 st0(s0,s1)
float FloatMin_00489140(float a, float b);
// @abi 0x004890D0 st0(s0,s1)
float Atan2Safe_004890D0(float y, float x);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* other);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec4* axis, float degrees);
// @abi 0x0057EF20 void(ecx,s0)
void Matrix_Orthonormalise_0057EF20(Matrix* self, const Matrix* source);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);

// Collision
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D59C0 eax(ecx)
int32_t ColLine_t_HitWorldAll_004D59C0(ColLine_t* self);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x00414C80 void(ecx)
void ColResult_t_Reset_00414C80(ColResult_t* self);
// @abi 0x004DD7B0 void()
void ClearQueryResults_004DD7B0();
// @abi 0x00403036 al(s0,s1,s2,s3)
bool FindGroundY_00403036(float x, float* y, float z, Vec4* colour);

// Render states and drawing
// @abi 0x006094C0 void()
void PushBlendState_006094C0();
// @abi 0x006094F0 eax()
word_t PopBlendState_006094F0();
// @abi 0x00609480 eax(s0,s1)
word_t SetBlendFunc_00609480(word_t sourceBlend, word_t destBlend);
// @abi 0x0060BFC0 eax(s0,s1)
word_t SetRenderState_0060BFC0(word_t state, word_t value);
// @abi 0x00609600 void(s0,s1)
void PushSetRenderState_00609600(word_t state, word_t value);
// @abi 0x006095E0 void()
void PopAllRenderStates_006095E0();
// @abi 0x004E2940 eax(ecx,s0)
Matrix* GetScreenMatrix_004E2940(Camera_t* camera, Matrix* out);
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(
    float* x, float* y, float* width, float* height, bool keepReference, bool centreVertically);
// @abi 0x00608960 void(s0)
void CIm_t_SetRotation_00608960(float angle);
// @abi 0x00608970 void(s0,s1)
void CIm_t_SetDepthFromDistance_00608970(float distance, const Camera_t* camera);
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
    int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
// @abi 0x00608A80 void(s0,s1,s2)
void CIm_t_SetTexture3D_00608A80(void* texture, const Matrix* matrix, word_t a3);
// @abi 0x00608C10 void(s0,s1,s2,s3,s4,s5:b,s6:b,s7:b,s8:b)
void CIm_t_AddVertex3D_00608C10(
    float x, float y, float z, float u, float v, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();
// @abi 0x005BC110 eax(ecx)
Clump_t* Clump_t_Clone_005BC110(Clump_t* self);
// @abi 0x005BC0F0 void(ecx,s0,s1)
void Clump_t_Render_005BC0F0(Clump_t* self, uint32_t lights, int32_t a2);
// @abi 0x005BBD50 void(ecx,s0,s1:b,s2,s3)
void Clump_t_RenderLit_005BBD50(Clump_t* self, int32_t alpha, uint8_t lights, int32_t a3, int32_t a4);

// Lights
// @abi 0x004ED3A0 eax(ecx,s0)
CTypeData* CTypeData_Constructor_004ED3A0(CTypeData* self, uint32_t classId);
// @abi 0x0052E620 eax(ecx,s0)
CEntityLight* CEntityLight_CEntityLight_0052E620(CEntityLight* self, void* typeData);
// @abi 0x004E1D10 void(ecx,s0)
void CEntity_SetName_004E1D10(CEntity* self, word_t name);
// @abi 0x0052D810 void(ecx,s0)
void CEntityLight_SetLightType_0052D810(CEntityLight* self, int32_t type);
// @abi 0x0052D100 void(ecx,s0)
void CEntityLight_SetConeAngle_0052D100(CEntityLight* self, float degrees);
// @abi 0x0052D0E0 void(ecx,s0)
void CEntityLight_SetRadius_0052D0E0(CEntityLight* self, float radius);
// @abi 0x00403201 void(ecx,s0)
void CEntityLight_SetColour_00403201(CEntityLight* self, const Vec4* colour);
// @abi 0x0052D410 void(ecx)
void CEntityLight_TurnOn_0052D410(CEntityLight* self);
// @abi 0x00403076 eax()
EntityShadowManager* EntityShadowManager_GetInstance_00403076();
// @abi 0x005BE400 void(ecx)
void EntityShadowManager_ForceLightUpdate_005BE400(EntityShadowManager* self);

// Debris, vermin and effects
// @abi 0x0045EC60 eax(ecx)
int32_t cAI_GoalDefinition_t_GetType_0045EC60(void* self);  // shared code: reads the int at 2C
// @abi 0x005ECAB0 void(ecx)
void CDebris_t_RenderLightCorona_005ECAB0(CDebris_t* self);
// @abi 0x005EF2E0 void()
void CVermin_t_RenderCrows_005EF2E0();
// @abi 0x005F37D0 void()
void CEffectManager_t_SetRenderStates_005F37D0();
// @abi 0x005EA480 void()
void ResetEffectRenderCache_005EA480();
// @abi 0x0053D940 void(s0,s1)
void DrawFlickeringBeam_0053D940(const Vec4* start, const Vec4* end);

// Peds and weapons
// @abi 0x00496050 eax(ecx)
int32_t CCombat_t_HasMeleeWeapon_00496050(CCombat_t* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x004F6700 eax(ecx)
void* CCharacter_GetCurrentWeapon_004F6700(CCharacter* self);
// @abi 0x00526AA0 eax(ecx)
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x007CF630 eax(ecx)
Matrix* GetFrameMatrixAt230_007CF630(CCollectable* self);
// @abi 0x00603920 void(ecx)
void CAmmoWeapon_DestroyFlashEffect_00603920(CAmmoWeapon* self);

extern uint8_t vt_CEntityLightTypeData_0065B95C[];

extern Camera_t* g_Camera_00789488;
extern int32_t g_Paused_0078949C;
extern uint32_t g_GameTimeMs_006ECE6C;
extern uint8_t g_PlainBloodFx_006B26E5;
extern PtrList_t g_TypeDataList_00757604;
extern PtrList_t g_Hunters_00758834;
extern int32_t g_NumFlareLights_007942A4;  // numbers the names

extern int32_t g_LightsChanged_00788BE0;
extern Light_t* g_WorldLight_00788BE8;
extern Light_t* g_EntityLight_00788BEC;
extern Light_t* g_WorldLight_00788BF4;

extern int32_t g_ImPrimitive_0079D10C;
extern void* g_FogTexture_0075BF78;
extern void* g_NewspaperTextures_0075BF7C[NUM_NEWSPAPERS];

extern int32_t g_NumRats_007942AC;
extern RatData g_Rats_007942F0[MAX_RATS];
extern String_t g_RatModelName_00794A70;
extern const float g_RatScales_006D8548[5];

extern RubbishSheet_t g_RubbishSheets_007953D8[NUM_NEWSPAPERS * SHEETS_PER_NEWSPAPER];
extern int32_t g_RubbishAlpha_00795EAC;
extern const uint16_t g_QuadIndices_006D8564[6];
// Red, green and blue of the eight sheets of a newspaper, for three kinds of paper.
extern const uint8_t g_SheetColours_006D8708[3][3][SHEETS_PER_NEWSPAPER];

extern PtrList_t g_StartedEffects_00796020;
extern PtrList_t g_Debris_00796040;
}

// Steps a list's own cursor: returns the data under it and moves on, or null at the end.
static void* NextInList(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    void* data = node->data;
    list->cursor = node->next;
    return data;
}

static void* FirstInList(PtrList_t* list)
{
    list->cursor = list->head;
    return NextInList(list);
}

// Where a world position is on the screen; z is the depth, x and y are not divided by it yet.
static void TransformToScreen(Vec4* screen, const Vec4* position)
{
    Matrix buffer = {};
    buffer.m[3][3] = 1.0f;
    const Matrix* screenMatrix = GetScreenMatrix_004E2940(g_Camera_00789488, &buffer);
    Vec3_TransformBy_00580410(screen, position, screenMatrix);
}

// ---------------------------------------------------------------------------------------------
// Debris

// Makes a piece of debris: a copy of the clump at the given matrix and position, with a velocity
// and a random spin of at most `maxSpin` around each axis. A flare also gets a smoke trail.
// @fn 0x005ED660 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b)
extern "C" CDebris_t* CDebris_t_CDebris_t_005ED660(CDebris_t* self, int32_t type, const DebrisSource* source,
    Clump_t* clump, const Vec4* position, const Matrix* matrix, const Vec4* velocity, const Vec4* maxSpin,
    float radius, float bounce, float field5C, float restTimer, float renderDelay, word_t updateCallback, bool visible)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};

    self->velocity[0] = velocity->x;
    self->velocity[1] = velocity->y;
    self->velocity[2] = velocity->z;
    self->velocity[3] = velocity->w;
    *(Vec4*)self->angularVelocity = zero;
    self->type = type;
    AT(int32_t, self, 0x20) = 0;
    AT(int32_t, self, 0x24) = 0;
    self->resting = 0;
    AT(uint32_t, self, 0x30) = source->flags;
    AT(int32_t, self, 0x34) = source->soundEntityId;
    *(Vec4*)self->previousPosition = zero;
    self->active = 1;
    self->age = 0.0f;
    AT(word_t, self, 0x68) = updateCallback;
    AT(float, self, 0x54) = radius;
    self->light = nullptr;
    self->lightTypeData = nullptr;
    AT(float, self, 0x58) = bounce;
    AT(float, self, 0x5C) = field5C;
    self->restTimer = restTimer;
    self->renderDelay = renderDelay;
    String_t_String_t_005FDE50((String_t*)&self->lightName, "");

    Vec4* lightOffset = &AT(Vec4, self, 0x8C);
    self->fxSystem = nullptr;
    *lightOffset = zero;
    self->attachedEntity = nullptr;
    *(Vec4*)self->attachPosition = zero;
    *(Vec4*)self->attachDirection = zero;
    self->owner = nullptr;
    self->alpha = 1.0f;
    *(Vec4*)self->emitterPosition = zero;
    self->pickedUp = 0;
    self->hasTrail = 0;
    self->trail = nullptr;
    AT(word_t, self, 0xE4) = 0;
    self->visible = visible;

    Clump_t* copy = Clump_t_Clone_005BC110(clump);
    self->clump = copy;
    Matrix_t_operatorAssign_004ADEE0(&copy->rootFrame->local, matrix);

    self->previousPosition[0] = position->x;
    self->previousPosition[1] = position->y;
    self->previousPosition[2] = position->z;
    self->previousPosition[3] = position->w;
    float* framePosition = ((Clump_t*)self->clump)->rootFrame->local.m[3];
    framePosition[0] = self->previousPosition[0];
    framePosition[1] = self->previousPosition[1];
    framePosition[2] = self->previousPosition[2];
    framePosition[3] = self->previousPosition[3];

    float spinX = RandomFloatInRange_0057DC70(-maxSpin->x, maxSpin->x);
    float spinY = RandomFloatInRange_0057DC70(-maxSpin->y, maxSpin->y);
    float spinZ = RandomFloatInRange_0057DC70(-maxSpin->z, maxSpin->z);
    self->angularVelocity[0] = spinX;
    self->angularVelocity[1] = spinY;
    self->angularVelocity[2] = spinZ;
    self->angularVelocity[3] = 0.0f;

    // The light sits behind the debris: one unit against the velocity.
    Vec4 backwards = zero;
    Vec3_Negate_0060D8C0(&backwards, self->velocity);
    *lightOffset = backwards;
    if (Vec3_LengthSquared_0060DA30(lightOffset) > 0.0f && !Vec3IsZero_0041A300(lightOffset)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(lightOffset));
        Vec3_Scale_0060D860(lightOffset, lightOffset, scale);
    }

    if (self->type == kDebris_Flare) {
        self->hasTrail = 1;
        // An array with its count in front, as operator new[] makes it.
        int32_t* block = (int32_t*)Mem_Alloc_00580ED0(sizeof(int32_t) + NUM_TRAIL_POINTS * sizeof(TrailPoint));
        TrailPoint* points = nullptr;
        if (block) {
            points = (TrailPoint*)(block + 1);
            *block = NUM_TRAIL_POINTS;
            VectorConstructorIterator_004149D0(
                points, sizeof(TrailPoint), NUM_TRAIL_POINTS, (void*)Vec4Zero_00414A50);
        }
        self->trail = points;
    }
    return self;
}

// Draws the smoke trail as glowing sprites that grow and fade with age; faded ones are dropped.
static void RenderTrail(CDebris_t* self)
{
    SetBlendFunc_00609480(kBlend_One, kBlend_One);
    SetRenderState_0060BFC0(kState_DepthTest, 1);
    void* texture = g_FogTexture_0075BF78;

    for (int32_t i = 0; i < NUM_TRAIL_POINTS; i++) {
        TrailPoint* point = (TrailPoint*)self->trail + i;
        if (!point->active) {
            continue;
        }

        Vec4 screen = {0.0f, 0.0f, 0.0f, 0.0f};
        float lifetime = (float)((double)self->lightFadeTime + self->lightTime);
        float brightness = (float)(1.0 - (double)point->age / lifetime);
        if (brightness < 0.0) {
            brightness = 0.0f;
        }
        brightness = (float)(brightness * 0.30000001192092896);
        if (brightness < 9.999999747378752e-05) {
            point->active = false;
            continue;
        }

        TransformToScreen(&screen, &point->position);
        float depth = screen.z;
        if (depth > 1.0f) {
            float x = (float)((double)screen.x / depth);
            float y = (float)((double)screen.y / depth);
            float width = (float)(point->size * 0.10000000149011612 + 0.30000001192092896
                + point->age * 0.07999999821186066);
            width = (float)((double)width / depth);
            float height = width;
            AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, false, false);
            CIm_t_SetRotation_00608960(point->rotation);
            CIm_t_SetDepthFromDistance_00608970(depth, g_Camera_00789488);
            int32_t grey = (int32_t)(brightness * 255.0);
            CIm_t_DrawSprite_0042041B((float)(x - width * 0.5), (float)(y - height * 0.5), width, height, grey, grey,
                grey, 255, texture, false, 0, 0);
        }
        point->rotation = (float)(point->rotation + 1.2999999523162842);
        point->age = (float)((double)GetFrameDelta_004892F0() + point->age);
    }
    SetBlendFunc_00609480(kBlend_SourceAlpha, kBlend_InverseSourceAlpha);
}

// Draws the clump, faded by the debris' alpha, the glow of its light and its trail.
// @fn 0x005ED940 void(ecx)
extern "C" void CDebris_t_Render_005ED940(CDebris_t* self)
{
    if (!self->visible) {
        return;
    }
    if (!g_PlainBloodFx_006B26E5) {
        int32_t type = cAI_GoalDefinition_t_GetType_0045EC60(self);
        if (type == kDebris_BloodEmitter || (type >= 4 && type <= 6)) {
            return;
        }
    }
    if (self->renderDelay <= 0.0f) {
        Clump_t* clump = (Clump_t*)self->clump;
        if (self->alpha < 1.0f) {
            Clump_t_RenderLit_005BBD50(clump, (uint8_t)(int32_t)(self->alpha * 255.0), 1, 0, 0);
        } else {
            Clump_t_Render_005BC0F0(clump, 1, 0);
        }
    }
    CDebris_t_RenderLightCorona_005ECAB0(self);
    if (self->hasTrail) {
        RenderTrail(self);
    }
}

// Gives a burning flare its light, which lasts `lifetime` seconds and then fades out. The type
// data all these lights share is made the first time.
// @fn 0x005EDA00 void(ecx,s0,s1)
extern "C" void CDebris_t_CreateFlareLight_005EDA00(CDebris_t* self, float lifetime, float fadeTime)
{
    self->lightTypeData = nullptr;
    String_t typeName;
    String_t_String_t_005FDE50(&typeName, "EC_FLAREGUNLIGHT");
    for (PtrListNode_t* node = g_TypeDataList_00757604.head; node; node = node->next) {
        CTypeData* typeData = (CTypeData*)node->data;
        if (String_t_Equals_005FDA80((String_t*)&typeData->name, typeName.text)) {
            self->lightTypeData = typeData;
            break;
        }
    }

    if (!self->lightTypeData) {
        CEntityLightTypeData* typeData = (CEntityLightTypeData*)Mem_Alloc_00580ED0(sizeof(CEntityLightTypeData));
        if (typeData) {
            CTypeData_Constructor_004ED3A0(typeData, kLightClassId);
            typeData->vtable = (void**)vt_CEntityLightTypeData_0065B95C;
            float* values = (float*)((CTypeData*)typeData + 1);
            for (int32_t i = 0; i < 8; i++) {
                values[i] = 0.0f;
            }
        }
        // As in the original, running out of memory is not handled.
        self->lightTypeData = typeData;
        String_t_AssignString_005FDD40((String_t*)&typeData->name, &typeName);
        PtrList_t_PushFront_00556F10(&g_TypeDataList_00757604, self->lightTypeData);
    }

    CEntityLight* light = (CEntityLight*)Mem_Alloc_00580ED0(sizeof(CEntityLight));
    if (light) {
        light = CEntityLight_CEntityLight_0052E620(light, self->lightTypeData);
    }
    self->light = light;
    char lightName[64];
    _snprintf(lightName, sizeof(lightName), "DynamicFlareGunLight%02d", g_NumFlareLights_007942A4);
    g_NumFlareLights_007942A4++;
    CStrId_t_SetString_005FDD60((String_t*)&self->lightName, lightName);
    CEntity_SetName_004E1D10((CEntityLight*)self->light, (word_t)lightName);

    light = (CEntityLight*)self->light;
    CallThis<void>(VFUNC(light, 0xC), light, self->clump);
    CEntityLight_SetLightType_0052D810((CEntityLight*)self->light, kLightType_Point);
    ((CEntityLight*)self->light)->isRealLight = true;
    CEntityLight_SetConeAngle_0052D100((CEntityLight*)self->light, 0.0f);
    CEntityLight_SetRadius_0052D0E0((CEntityLight*)self->light, 10.0f);
    Vec4 colour = {1.0f, 0.8f, 0.9f, 1.0f};
    CEntityLight_SetColour_00403201((CEntityLight*)self->light, &colour);

    light = (CEntityLight*)self->light;
    light->affectsMask = 3;
    light->affectsMaskDefault = 3;
    light->hasLensFlare = false;
    light->lightFog = false;
    light->lensFlareSize = 1.0f;
    light->lensFlareIntensity = 196;
    light->hasSearchlightCone = false;
    light->effectType = 0;
    light->effectTimeLeft = 0;
    light->effectDuration = 0;
    light->flickerOnTime = 0;
    light->flickerOffTime = 0;
    AT(int32_t, light, 0x1D8) = 0;
    light->switchOffAfterDuration = false;
    AT(uint8_t, light, 0x229) = 1;
    light->fadeOutTime = (uint32_t)(int64_t)(fadeTime * 1000.0);
    light->createsCharacterShadows = true;
    CallThis<void>(VFUNC(light, 0x40), light, &((Clump_t*)self->clump)->rootFrame->local);
    CEntityLight_TurnOn_0052D410((CEntityLight*)self->light);

    AT(float, self, 0x7C) = 0.0f;  // age of the light
    self->lightTime = lifetime;
    self->lightFadeTime = fadeTime;
    EntityShadowManager_ForceLightUpdate_005BE400(EntityShadowManager_GetInstance_00403076());
    String_t_Dtor_005FDB40(&typeName);
}

// ---------------------------------------------------------------------------------------------
// Crows and rats

// Sends a rat to a target, if the ground there is at most one unit higher or lower and the way is
// clear. Unless forced it refuses ground that is bright and not darker than where it is now.
// Returns whether it goes. The target and its colour are changed even when it does not.
// @fn 0x005EE9F0 al(ecx,s0:4,s4:b)
extern "C" bool Rat_t_MoveTo_005EE9F0(Rat_t* self, Vec4 target, uint8_t state)
{
    RatData* rat = (RatData*)self;
    if (Vec4NearlyEqual_0057DE70(&target, &rat->startPosition, 9.999999747378752e-06f)) {
        return false;
    }
    rat->startPosition = rat->position;
    rat->startColour = rat->colour;
    rat->targetPosition = target;
    rat->targetPosition.y = (float)(rat->targetPosition.y + 1.0);
    if (!FindGroundY_00403036(
            rat->targetPosition.x, &rat->targetPosition.y, rat->targetPosition.z, &rat->targetColour)) {
        return false;
    }
    float climb = (float)((double)rat->startPosition.y - rat->targetPosition.y);
    if (!((float)fabs(climb) < 1.0f)) {
        return false;
    }
    if (state != kRatMove_Forced) {
        double targetLight = (double)rat->targetColour.y + rat->targetColour.x + rat->targetColour.z;
        if (!(targetLight < 1.7000000476837158)) {
            double currentLight = (double)rat->colour.y + rat->colour.x + rat->colour.z;
            if (!(currentLight > targetLight)) {
                return false;
            }
        }
    }

    Vec4 start = rat->position;
    Vec4 end = rat->targetPosition;
    if (String_t_Equals_005FDA80(&g_RatModelName_00794A70, "CJ_RAT")) {
        start.y = (float)(start.y + 0.30000001192092896);
        end.y = (float)(end.y + 0.30000001192092896);
    }

    // Look 0.2 units further than the target.
    Vec4 way = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&way, &end, &start);
    float length = Vec3_Length_0060DA40(&way);
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, &end, &start);
    Vec4 longer = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&longer, &delta, (float)((length + 0.20000000298023224) / length));
    Vec4 newEnd = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&newEnd, &start, &longer);
    end = newEnd;

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    ColResult_t_Reset_00414C80(&result);
    float distance = 1000.0f;
    if (ColLine_t_FindWorldHit_004D5BC0(&line, &result, &distance)) {
        return false;
    }

    rat->state = state;
    rat->moveStartTime = g_GameTimeMs_006ECE6C;
    rat->targetHeading = Atan2Safe_004890D0((float)((double)rat->targetPosition.x - rat->startPosition.x),
        (float)((double)rat->targetPosition.z - rat->startPosition.z));
    return true;
}

// The ColLine_t constructor and ColLine_t_UpdateDirection, compiled in place in the original.
static void SetLine(ColLine_t* line, const Vec4* start, const Vec4* end)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, line, 0x00) = *start;
    AT(Vec4, line, 0x10) = *end;
    AT(Vec4, line, 0x20) = zero;  // Delta
    AT(Vec4, line, 0x30) = zero;  // Direction
    Vec3_Sub_0060D830(&line->Delta, &line->End, &line->Start);
    line->LengthSquared = Vec3_LengthSquared_0060DA30(&line->Delta);
    line->Length = (float)sqrt(line->LengthSquared);
    if (line->Length > 0.0f) {
        Vec3_Scale_0060D860(&line->Direction, &line->Delta, (float)(1.0 / line->Length));
    }
}

// ColResult_t_Reset, compiled in place in the original.
static void ResetResult(ColResult_t* result)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, result, 0x00) = zero;  // point
    AT(Vec4, result, 0x10) = zero;  // normal
    result->distance = 3.4028234663852886e+38f;
    result->queryShape = nullptr;
    result->queryShapeType = 0;
    result->hitShape = nullptr;
    result->hitShapeType = 0;
    result->entity = nullptr;
    result->hitKind = 0;
    result->noResponse = 0;
    result->worldSector = nullptr;
    result->triangleIndex = -1;
    result->blocked = 0;
    result->worldAtomic = nullptr;
}

// Picks a random way up and out for a crow, with nothing in it for 30 units; after ten failures
// it takes the eleventh, whatever is there. The crow is then flying, with a random velocity.
// @fn 0x005EEE80 void(ecx)
extern "C" void Crow_t_PickRandomTarget_005EEE80(Crow_t* self)
{
    const double fullTurn = 6.28000020980835;
    const float epsilon = 9.999999747378752e-06f;
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);

    int32_t tries = 0;
    float distance;
    ColLine_t line;
    do {
        tries++;
        float angle = (float)(RandomFloat_00401040() * fullTurn + 0.0);
        float z = (float)cos(angle);
        float y = (float)(RandomFloat_00401040() * 0.40000002086162567 + 0.20000000298023224);
        float x = (float)sin(angle);
        direction = {x, y, z, 0.0f};
        bool isZero = (float)fabs(x) <= epsilon && (float)fabs(y) <= epsilon && (float)fabs(z) <= epsilon;
        if (!isZero) {
            float scale = (float)(1.0 / Vec3_Length_0060DA40(&direction));
            Vec3_Scale_0060D860(&direction, &direction, scale);
        }

        Vec4 start = *(const Vec4*)self->position;
        Vec4 way = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&way, &direction, 30.0f);
        Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&end, self->position, &way);
        SetLine(&line, &start, &end);
        ResetResult(&result);
        distance = 1000.0f;
    } while (tries <= 10 && ColLine_t_FindWorldHit_004D5BC0(&line, &result, &distance));

    Vec4 target = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&target, &direction, 10.0f);
    self->target[0] = target.x;
    self->target[1] = target.y;
    self->target[2] = target.z;
    self->target[3] = target.w;

    int32_t randomZ = Random_00401000();
    int32_t randomX = Random_00401000();
    self->velocity[0] = (float)(((randomX & 0xFF) - 128) * 0.029999999329447746);
    self->velocity[1] = 1.0f;
    self->velocity[2] = (float)(((randomZ & 0xFF) - 128) * 0.029999999329447746);
    self->velocity[3] = 0.0f;
    self->state = 1;
}

// Draws the crows, then every rat on the screen within 27 units, fading over the last five.
// @fn 0x005EFCD0 void()
extern "C" void CVermin_t_Render_005EFCD0()
{
    PushSetRenderState_00609600(kState_Fog, 0);
    CVermin_t_RenderCrows_005EF2E0();
    Vec4 screen = {0.0f, 0.0f, 0.0f, 0.0f};
    if (g_NumRats_007942AC == 0) {
        return;
    }

    g_WorldLight_00788BE8->flags |= kLightFlags_Lit;
    g_WorldLight_00788BF4->flags &= ~(uint32_t)kLightFlags_Lit;
    g_EntityLight_00788BEC->flags |= kLightFlags_Lit;
    for (uint32_t i = 0; i < MAX_RATS; i++) {
        RatData* rat = &g_Rats_007942F0[i];
        if (!rat->active) {
            continue;
        }

        Matrix* matrix = &rat->clump->rootFrame->local;
        g_LightsChanged_00788BE0 = 1;
        *(Vec4*)g_EntityLight_00788BEC->colour = rat->colour;
        matrix->m[3][0] = rat->position.x;
        matrix->m[3][2] = rat->position.z;
        matrix->m[3][1] = (float)(rat->position.y + 0.10000000149011612);
        if (g_Paused_0078949C == 0 && g_GameTimeMs_006ECE6C - rat->twitchStartTime < 2000) {
            float* height = &rat->clump->rootFrame->local.m[3][1];
            uint8_t twitch = (uint8_t)Random_00401000();
            *height = (float)(twitch * 9.999999747378752e-05 + *height);
        }

        TransformToScreen(&screen, &rat->position);
        if (!(screen.z > 0.0f)) {
            continue;
        }
        screen.x = (float)((double)screen.x / screen.z);
        screen.y = (float)((double)screen.y / screen.z);
        if (!(screen.x < 1.1f && screen.y < 1.1f && screen.x > -0.10000000149011612
                && screen.y > -0.10000000149011612)) {
            continue;
        }

        // A running rat wags from side to side.
        float heading = rat->heading;
        if (rat->state == 1 || rat->state == 2) {
            if (g_GameTimeMs_006ECE6C & 0x80) {
                heading = (float)(heading + 0.10000000149011612);
            } else {
                heading = (float)(heading - 0.10000000149011612);
            }
        }
        float scale = g_RatScales_006D8548[i % 5];
        matrix->m[1][0] = 0.0f;
        matrix->m[1][1] = scale;
        matrix->m[1][2] = 0.0f;
        float cosine = (float)cos(heading);
        cosine = (float)((double)cosine * scale);
        matrix->m[0][0] = cosine;
        matrix->m[0][1] = 0.0f;
        float sine = (float)sin(heading);
        matrix->m[0][2] = (float)(-(double)scale * sine);
        matrix->m[2][0] = (float)((double)scale * sine);
        matrix->m[2][1] = 0.0f;
        matrix->m[2][2] = cosine;
        Matrix_Orthonormalise_0057EF20(matrix, matrix);
        Frame_t_MarkDirty_005C0820(rat->clump->rootFrame);

        if (screen.z < 22.0f) {
            Clump_t_RenderLit_005BBD50(rat->clump, 255, 1, 0, 0);
        } else if (screen.z < 27.0) {
            int32_t alpha = (int32_t)((1.0 - (screen.z - 22.0) / 5.0) * 255.0);
            Clump_t_RenderLit_005BBD50(rat->clump, (uint8_t)alpha, 1, 0, 0);
        }
    }
    g_EntityLight_00788BEC->flags &= ~(uint32_t)kLightFlags_Lit;
}

// ---------------------------------------------------------------------------------------------
// Rubbish blowing about

// Draws the newspaper sheets as flat quads, eight for each of the four textures. They fade out
// between 16 and 19 units from the camera; size and colour follow from the number of the sheet.
// @fn 0x005F1F50 void()
extern "C" void CRubbish_t_Render_005F1F50()
{
    PushBlendState_006094C0();
    PushSetRenderState_00609600(kState_TextureAddress, 1);
    SetBlendFunc_00609480(kBlend_SourceAlpha, kBlend_InverseSourceAlpha);
    PushSetRenderState_00609600(kState_DepthTest, 1);
    PushSetRenderState_00609600(kState_DepthWrite, 0);
    PushSetRenderState_00609600(kState_AlphaBlend, 1);
    PushSetRenderState_00609600(kState_Fog, 0);
    PushSetRenderState_00609600(kState_CullMode, 1);
    PushSetRenderState_00609600(kState_AlphaTest, 0);

    for (int32_t paper = 0; paper < NUM_NEWSPAPERS; paper++) {
        g_ImPrimitive_0079D10C = kPrimitive_Triangles;
        CIm_t_SetTexture3D_00608A80(g_NewspaperTextures_0075BF7C[paper], nullptr, 0);

        float halfLength;
        float halfWidth;
        const uint8_t(*colours)[SHEETS_PER_NEWSPAPER];
        switch (paper) {
        case 0:
            halfLength = 0.15f;
            halfWidth = 0.07f;
            colours = g_SheetColours_006D8708[1];
            break;
        case 1:
            halfLength = 0.23f;
            halfWidth = 0.17f;
            colours = g_SheetColours_006D8708[2];
            break;
        default:
            halfLength = 0.15f;
            halfWidth = 0.15f;
            colours = g_SheetColours_006D8708[0];
            break;
        }

        int32_t firstSheet = paper * SHEETS_PER_NEWSPAPER;
        for (int32_t i = firstSheet; i < firstSheet + SHEETS_PER_NEWSPAPER; i++) {
            const RubbishSheet_t* sheet = &g_RubbishSheets_007953D8[i];
            if (sheet->state == 0) {
                continue;
            }
            const SheetData* data = (const SheetData*)sheet;
            const Vec3 position = sheet->state == kSheet_AtRest ? data->restPosition : data->movingPosition;

            const float* cameraPosition = ((Frame_t*)g_Camera_00789488->frame)->local.m[3];
            double toSheetZ = (double)position.z - cameraPosition[2];
            double toSheetX = (double)position.x - cameraPosition[0];
            float distance = (float)(toSheetX * toSheetX + toSheetZ * toSheetZ);
            distance = (float)sqrt(distance);
            if (!(distance < 19.0f)) {
                continue;
            }
            int32_t fade = 100;  // percent
            if (!(distance < 16.0f)) {
                fade = (int32_t)(int64_t)(100.0 - (distance - 16.0) * 100.0 / 3.0);
            }
            uint8_t alpha = (uint8_t)((uint32_t)(g_RubbishAlpha_00795EAC * fade) >> 8);

            float lengthScale = (float)((i & 3) * 0.10000000149011612 + 0.699999988079071);
            float widthScale = (float)((i / 2 & 3) * 0.10000000149011612 + 0.699999988079071);
            float sine = (float)sin(sheet->heading);
            double length = (double)lengthScale * halfLength;
            float alongX = (float)(length * sine);
            float cosine = (float)cos(sheet->heading);
            float alongZ = (float)(length * cosine);
            float acrossX = (float)((double)widthScale * halfWidth * cosine);
            float acrossZ = (float)(-(double)halfWidth * widthScale * sine);
            const double alongY = 0.0;  // the sheets lie flat
            const double acrossY = 0.0;

            uint8_t red = colours[0][i & 7];
            uint8_t green = colours[1][i & 7];
            uint8_t blue = colours[2][i & 7];
            double frontX = (double)alongX + position.x;
            double frontY = position.y + alongY;
            double frontZ = (double)alongZ + position.z;
            double backX = (double)position.x - alongX;
            double backY = position.y - alongY;
            double backZ = (double)position.z - alongZ;
            const ImVertex vertices[4] = {
                {{(float)(frontX + acrossX), (float)(frontY + acrossY), (float)(frontZ + acrossZ)},
                    red, green, blue, alpha, 0.0f, 0.0f},
                {{(float)(frontX - acrossX), (float)(frontY - acrossY), (float)(frontZ - acrossZ)},
                    red, green, blue, alpha, 1.0f, 0.0f},
                {{(float)(backX + acrossX), (float)(backY + acrossY), (float)(backZ + acrossZ)},
                    red, green, blue, alpha, 0.0f, 1.0f},
                {{(float)(backX - acrossX), (float)(backY - acrossY), (float)(backZ - acrossZ)},
                    red, green, blue, alpha, 1.0f, 1.0f},
            };
            for (int32_t corner = 0; corner < 6; corner++) {
                const ImVertex* vertex = &vertices[(uint8_t)g_QuadIndices_006D8564[corner]];
                CIm_t_AddVertex3D_00608C10(vertex->position.x, vertex->position.y, vertex->position.z, vertex->u,
                    vertex->v, vertex->red, vertex->green, vertex->blue, vertex->alpha);
            }
        }
        CIm_t_Flush3D_00608AD0();
    }
    PopBlendState_006094F0();
    PopAllRenderStates_006095E0();
}

// ---------------------------------------------------------------------------------------------
// Effect manager

// Whether a hunter stands with his gun drawn, in a state in which its aiming beam may show.
static bool IsAimingGun(CAutoPed* ped)
{
    CCombat_t* combat = (CCombat_t*)ped->m_pAim;
    if (CCombat_t_HasMeleeWeapon_00496050(combat) || combat->weaponDrawn == 0) {
        return false;
    }
    if (((CCombat_t*)ped->m_pAim)->needsReload != 0 || (ped->flags & 0x800)) {
        return false;
    }
    int32_t bodyState = ped->m_pBodyAnim->currentState;
    if (bodyState >= 0x27 && bodyState <= 0x2F) {
        return false;
    }
    return (ped->autoPedFlags & 2) && (ped->autoPedFlags & 1) && ped->m_pTorsoAnim->m_state != 0x14
        && bodyState != 0xD;
}

// Draws the beam of a scoped gun from its muzzle towards the point the hunter aims at, unless the
// world is in the way.
static void RenderAimingBeam(CAutoPed* ped, const Vec4* muzzle)
{
    const Vec4* shotEnd = &AT(Vec4, CCharacter_GetCurrentWeapon_004F6700(ped), 0x78);  // (?)
    const Vec4* aimPoint = ped->m_pAim ? &AT(Vec4, ped->m_pAim, 4) : nullptr;

    // Aim a twentieth of the way from the hunter's aim to where the gun points.
    Vec4 difference, step, beamTarget, direction, toShotEnd;
    const void* correction =
        VectorScale_00430900(&step, Vec3Sub_00415CA0(&difference, shotEnd, aimPoint), 0.05f);
    VectorAdd_004308D0(&beamTarget, aimPoint, correction);
    Vec3Sub_00415CA0(&direction, &beamTarget, muzzle);
    float targetDistance = Vec3_Length_0060DA40(&direction);
    float shotDistance = Vec3_Length_0060DA40(Vec3Sub_00415CA0(&toShotEnd, shotEnd, muzzle));
    float beamLength = FloatMin_00489140(targetDistance, shotDistance);
    Vec3Normalise_0041A840(&direction);

    // The beam starts a little in front of the muzzle, at its height.
    Vec4 offset = {direction.x, 0.0f, direction.z, direction.w};
    Vec3ScaleAssign_00414C60(&offset, FloatMin_00489140(0.45f, targetDistance));
    Vec4 beamStart, beamEnd;
    VectorAdd_004308D0(&beamStart, muzzle, &offset);
    Vec3ScaleAssign_00414C60(&direction, beamLength);
    VectorAdd_004308D0(&beamEnd, muzzle, &direction);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &beamStart, &beamEnd);
    ClearQueryResults_004DD7B0();
    if (!ColLine_t_HitWorldAll_004D59C0(&line)) {
        DrawFlickeringBeam_0053D940(&beamStart, &beamEnd);
    }
}

// Draws all running effects, then the debris in a light of its own, then the beams of the
// hunters' scoped guns.
// @fn 0x005F3930 void(s0)
extern "C" void CEffectManager_t_Render_005F3930(word_t camera)
{
    CEffectManager_t_SetRenderStates_005F37D0();
    if (g_StartedEffects_00796020.count > 0) {
        PushBlendState_006094C0();
        ResetEffectRenderCache_005EA480();
        for (void* effect = FirstInList(&g_StartedEffects_00796020); effect;
             effect = NextInList(&g_StartedEffects_00796020)) {
            CallThis<void>(VFUNC(effect, 0x8), effect, camera);
        }
        CIm_t_Flush3D_00608AD0();
        PopAllRenderStates_006095E0();
        PopBlendState_006094F0();
    }

    Frame_t* lightFrame = g_EntityLight_00788BEC->frame;
    const Vec4 axis = {0.99f, 0.0f, 0.1f, 0.0f};
    Matrix_SetRotateAxisAngle_0057E440(&lightFrame->local, &axis, 75.0f);
    Frame_t_MarkDirty_005C0820(lightFrame);
    Light_t* light = g_EntityLight_00788BEC;
    g_LightsChanged_00788BE0 = 1;
    light->colour[0] = 0.3f;
    light->colour[1] = 0.3f;
    light->colour[2] = 0.3f;
    light->colour[3] = 0.0f;
    g_EntityLight_00788BEC->flags |= kLightFlags_Lit;
    for (void* debris = FirstInList(&g_Debris_00796040); debris; debris = NextInList(&g_Debris_00796040)) {
        CDebris_t_Render_005ED940((CDebris_t*)debris);
    }
    g_EntityLight_00788BEC->flags &= ~(uint32_t)kLightFlags_Lit;

    CAutoPed* ped = (CAutoPed*)FirstInList(&g_Hunters_00758834);
    while (ped) {
        if (!IsAimingGun(ped)) {
            ped = (CAutoPed*)NextInList(&g_Hunters_00758834);
            continue;
        }
        CCollectable* item = CCharacter_GetCurrentInventoryItem_00421A6F(ped);
        if (item && (item->classFlags & 0x3001) == 0x3001 && CCollectable_IsScopedWeapon_00526AA0(item)
            && CCollectable_GetType_00526960(item) != 0x83) {
            if (ped->actState == 0x1B || ped->tranqHits != 0) {  // dead or drugged
                CAmmoWeapon_DestroyFlashEffect_00603920((CAmmoWeapon*)CCharacter_GetCurrentWeapon_004F6700(ped));
            } else {
                const Matrix* muzzleMatrix =
                    GetFrameMatrixAt230_007CF630(CCharacter_GetCurrentInventoryItem_00421A6F(ped));
                Vec4 muzzle = AT(Vec4, muzzleMatrix, 0x30);
                if (Vec3_LengthSquared_0060DA30(&muzzle) > 0.0f) {
                    RenderAimingBeam(ped, &muzzle);
                }
            }
        }
        ped = (CAutoPed*)List_t_GetNext_0041AFC0(&g_Hunters_00758834);
    }
}
