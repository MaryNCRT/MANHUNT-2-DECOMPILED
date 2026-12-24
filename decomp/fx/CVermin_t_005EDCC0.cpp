// The flight and bouncing of debris (cartridge cases, flares, arrows), and the crows: when they
// appear, how they fly away, and the drawing of them with their shadows.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CDebris_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CShot.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Crow_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/PtrListNode_t.h"

enum {
    MAX_CROWS = 6,
    NUM_CROW_PLACES = 6,
    SHADOW_VERTICES = 12,  // per crow: two wings of three pairs of corners
    SHADOW_INDICES = 24,   // for one wing: four triangles, each from both sides
};

enum { kDebris_Flare = 10, kDebris_Arrow = 11, kDebris_BloodEmitter = 12 };  // CDebris_t::type
enum { CROW_SITTING = 0, CROW_TO_TARGET = 1, CROW_FLYING_AWAY = 2 };        // Crow_t::state
enum { HIT_ENTITY = 8 };                                                   // ColResult_t::hitKind
enum { kClass_Ped = 7, kClass_Hunter = 0x1F };  // CEntity::classFlags; 1F is a hunter (?)
enum { kLightFlags_Lit = 3 };
enum { kPrimitive_Triangles = 1 };
enum { kState_TextureAddress = 2, kState_Fog = 21 };
enum { kBlend_SourceAlpha = 5, kBlend_InverseSourceAlpha = 6 };

struct ShadowVertex {
    Vec3 position;
    uint8_t red, green, blue, alpha;
    float u, v;
};
MH2_SIZE(ShadowVertex, 0x18);

extern "C" {
// Vectors and matrices
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const void* a, const void* b);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const void* a, const void* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const void* v, float scale);
// @abi 0x004952D0 eax(s0,s1,s2)
Vec4* Vec4Scale_004952D0(Vec4* out, float scale, const void* v);
// @abi 0x0043E9D0 eax(s0,s1)
Vec4* Vec3Negate_0043E9D0(Vec4* out, const void* v);
// @abi 0x004F73A0 eax(ecx,s0)
void* Vec3Subtract_004F73A0(void* self, const void* other);
// @abi 0x00414C40 eax(ecx,s0)
void* Vec3AddAssign_00414C40(void* self, const void* other);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(void* self, const void* source);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x0044FB10 eax(ecx,s0,s1)
Vec4* CrossProduct_0044FB10(const void* self, Vec4* out, const void* other);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const void* v, const Matrix* matrix);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const void* v, const Matrix* matrix);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* v, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00476DE0 eax(ecx)
void* Sub_00476DE0(Matrix* self);  // constructor: all zero but the last element, which is 1
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x0057EF20 void(ecx,s0)
void Matrix_Orthonormalise_0057EF20(Matrix* self, const Matrix* source);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* source);

// Numbers
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00401040 st0()
float RandomFloat_00401040();
// @abi 0x0057DC70 st0(s0,s1)
float RandomFloatInRange_0057DC70(float min, float max);
// @abi 0x004D0DA0 st0(s0,s1)
float Float_Max_004D0DA0(float a, float b);
// @abi 0x00489140 st0(s0,s1)
float FloatMin_00489140(float a, float b);
// @abi 0x004890D0 st0(s0,s1)
float Atan2Safe_004890D0(float y, float x);
// @abi 0x004892F0 st0()
float GetFrameDelta_004892F0();

// Memory, models and entities
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x005BB600 eax(ecx,s0)
Frame_t* FindFrame_005BB600(Clump_t* self, const char* name);
// @abi 0x005BC300 eax(ecx,s0)
Clump_t* ModelList_t_CloneByName_005BC300(ModelList_t* self, const char* name);
// @abi 0x005BC140 eax(s0)
int32_t Clump_t_Destroy_005BC140(Clump_t* clump);
// @abi 0x005BBD50 void(ecx,s0,s1:b,s2,s3)
void Clump_t_RenderLit_005BBD50(Clump_t* self, int32_t alpha, uint8_t lights, int32_t a3, int32_t a4);
// @abi 0x004E1920 eax(s0,s1,s2)
CEntity* CreateEntityAt_004E1920(const char* name, const char* typeName, const void* position);

// Collision
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const void* start, const void* end);
// @abi 0x00434A8C eax(ecx,s0,s1,s2,s3,s4:b)
int32_t ColLine_t_HitAll_00434A8C(
    ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes, int32_t boundsOnly, uint8_t filterByMaterial);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004DD7E0 void()
void SortQueryResults_004DD7E0();
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x00414C80 void(ecx)
void ColResult_t_Reset_00414C80(ColResult_t* self);
// @abi 0x004DEBD0 ax(ecx)
uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self);
// @abi 0x005BC5B0 st0(ecx)
float Sub_005BC5B0(MaterialType_t* self);  // a value from 0 to 1 per material; hardness (?)
// @abi 0x004F9C30 eax(ecx,s0,s1,s2,s3)
int32_t CPed_TestHitZones_004F9C30(CPed* self, int32_t shapeKind, void* shape, int32_t* hitBone, int32_t useAimSpread);
// @abi 0x0042B0B6 al(ecx,s0,s1,s2)
bool CShot_ProcessPedHit_0042B0B6(CShot* self, CPed* ped, int32_t boneId, const void* shape);
// @abi 0x005FEBF0 al(ecx,s0,s1)
bool CShot_ProcessWorldHit_005FEBF0(CShot* self, ColResult_t* hit, float holeSize);

// Sound, debris and crows
// @abi 0x004C5400 eax(s0,s1,s2)
word_t cDMAudio_PlayOneShot_004C5400(int32_t soundEntityId, int32_t sound, float volume);
// @abi 0x005ED660 eax(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13:b)
CDebris_t* CDebris_t_CDebris_t_005ED660(CDebris_t* self, int32_t type, const void* source, Clump_t* clump,
    const Vec4* position, const Matrix* matrix, const Vec4* velocity, const Vec4* maxSpin, float radius, float bounce,
    float field5C, float restTimer, float renderDelay, word_t updateCallback, bool visible);
// @abi 0x005ECCB0 void(ecx)
void CDebris_t_Destructor_005ECCB0(CDebris_t* self);
// @abi 0x005EDA00 void(ecx,s0,s1)
void CDebris_t_CreateFlareLight_005EDA00(CDebris_t* self, float lifetime, float fadeTime);
// @abi 0x005ECBA0 void(ecx,s0,s1)
void CDebris_t_AttachFx_005ECBA0(CDebris_t* self, const char* unused, const char* fxName);
// @abi 0x005ED0F0 void(ecx)
void CDebris_t_EmitFlareSparks_005ED0F0(CDebris_t* self);
// @abi 0x005F4140 eax(s0)
int32_t CEffectManager_t_AddDebris_005F4140(CDebris_t* debris);
// @abi 0x005EE860 void(s0,s1)
void CVermin_t_AddCrow_005EE860(const Vec4* position, float radius);
// @abi 0x005EE960 void(ecx)
void Crow_t_FlyAway_005EE960(Crow_t* self);
// @abi 0x005EEE80 void(ecx)
void Crow_t_PickRandomTarget_005EEE80(Crow_t* self);

// Drawing
// @abi 0x004E2940 eax(ecx,s0)
Matrix* GetScreenMatrix_004E2940(Camera_t* self, Matrix* out);
// @abi 0x00608A80 void(s0,s1,s2)
void CIm_t_SetTexture3D_00608A80(void* texture, const Matrix* matrix, word_t a3);
// @abi 0x00608C10 void(s0,s1,s2,s3,s4,s5:b,s6:b,s7:b,s8:b)
void CIm_t_AddVertex3D_00608C10(
    float x, float y, float z, float u, float v, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();
// @abi 0x006094C0 void()
void PushBlendState_006094C0();
// @abi 0x006094F0 eax()
word_t PopBlendState_006094F0();
// @abi 0x00609480 eax(s0,s1)
word_t SetBlendFunc_00609480(word_t sourceBlend, word_t destBlend);
// @abi 0x00609600 void(s0,s1)
void PushSetRenderState_00609600(word_t state, word_t value);
// @abi 0x006095E0 void()
void PopAllRenderStates_006095E0();

extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern int16_t g_MaterialTypes_0077E918[];              // material id to material type
extern uint8_t g_MaterialStopsFilteredLine_0066A7F8[];  // per material type

extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern uint32_t g_GameTimeMs_006ECE6C;
extern uint32_t g_ClockUnknown_006ECE74;
extern ModelList_t g_ModelList_006ECE38;
extern PtrListNode_t* g_EntityListHead_00757628;
extern PtrListNode_t* g_EntityListIter_00757630;
extern LinkedListNode_t* g_WorldEntityList_007575F0;
extern float g_UnderCoverAmount_007960CC;
extern uint8_t g_LightningActive_00796136;

extern int32_t g_MaxCrows_007942A8;
extern int32_t g_NumCrows_007942B8;
extern Crow_t* g_Crows_007942BC;

extern int32_t g_LightsChanged_00788BE0;
extern Light_t* g_WorldLight_00788BE8;
extern Light_t* g_EntityLight_00788BEC;
extern Light_t* g_WorldLight_00788BF4;
extern int32_t g_ImPrimitive_0079D10C;
extern void* g_CrowShadowTexture_0075BF8C;
extern const int32_t g_CrowShadowIndices_006D84A0[SHADOW_INDICES];
extern const float g_CrowShadowV_006D8500[6];
extern const float g_CrowShadowU_006D8518[6];
extern const float g_CrowShadowZ_006D8530[6];
}

// ---------------------------------------------------------------------------------------------
// Debris

static Frame_t* RootFrame(void* clump)
{
    return ((Clump_t*)clump)->rootFrame;
}

static MaterialType_t* MaterialTypeOf(ColResult_t* hit)
{
    int16_t material = (int16_t)ColResult_t_GetMaterial_004DEBD0(hit);
    return (MaterialType_t*)&g_MaterialTypes_0077E918[material];
}

// Keeps an arrow where it sticks in something that moves: at attachPosition, along attachDirection.
static void FollowAttachment(CDebris_t* self, Matrix* matrix, float deltaTime)
{
    Vec4 buffer;
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    const Matrix* parent = GetSyncedMatrix_0044FB40((Frame_t*)self->attachedEntity);
    Vec3_RotateBy_00580390(&offset, self->attachPosition, parent);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    parent = GetSyncedMatrix_0044FB40((Frame_t*)self->attachedEntity);
    Vec3_RotateBy_00580390(&direction, self->attachDirection, parent);
    Vec3Normalise_0041A840(&direction);
    parent = GetSyncedMatrix_0044FB40((Frame_t*)self->attachedEntity);
    *(Vec4*)matrix->m[3] = *VectorAdd_004308D0(&buffer, parent->m[3], &offset);

    Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec4 side;
    CrossProduct_0044FB10(&up, &side, &direction);
    Vec3Normalise_0041A840(&side);
    up = *CrossProduct_0044FB10(&direction, &buffer, &side);
    Vec3Normalise_0041A840(&up);
    *(Vec4*)matrix->m[2] = *Vec3Negate_0043E9D0(&buffer, &side);
    *(Vec4*)matrix->m[1] = *Vec3Negate_0043E9D0(&buffer, &up);
    *(Vec4*)matrix->m[0] = *Vec3Negate_0043E9D0(&buffer, &direction);
    Frame_t_MarkDirty_005C0820(RootFrame(self->clump));

    self->age = (float)((double)deltaTime + self->age);
    Vec4 tip;
    VectorAdd_004308D0(&tip, matrix->m[3], &direction);  // the result is not used
}

// Turns the matrix by the angular velocity over the time step (small angle: M += spin x M).
static void Spin(CDebris_t* self, Matrix* matrix, float deltaTime)
{
    if (!(Vec3_LengthSquared_0060DA30(self->angularVelocity) > 0.0f)) {
        return;
    }
    Matrix cross;
    Matrix change;
    Sub_00476DE0(&cross);
    Sub_00476DE0(&change);
    Vec4 spin;
    VectorScale_00430900(&spin, self->angularVelocity, deltaTime);
    cross.m[0][0] = 0.0f;
    cross.m[0][1] = spin.z;
    cross.m[0][2] = -spin.y;
    cross.m[1][0] = -spin.z;
    cross.m[1][1] = 0.0f;
    cross.m[1][2] = spin.x;
    cross.m[2][0] = spin.y;
    cross.m[2][1] = -spin.x;
    cross.m[2][2] = 0.0f;
    Matrix_Multiply_00403418(&change, &cross, matrix);
    Vec3_Add_0060D800(matrix->m[0], matrix->m[0], change.m[0]);
    Vec3_Add_0060D800(matrix->m[1], matrix->m[1], change.m[1]);
    Vec3_Add_0060D800(matrix->m[2], matrix->m[2], change.m[2]);
    Matrix_Orthonormalise_0057EF20(matrix, matrix);
}

// What the debris ran into on its way from the previous position, or null. A flare that was shot
// damages the peds and entities it hits; one that hits a hunter (?) is used up by it.
static ColResult_t* FindContact(CDebris_t* self, const float* position)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, self->previousPosition, position);

    uint32_t ignoreMask = 1;
    if (self->type == kDebris_Flare) {
        ignoreMask = 0x4040011;
        if (AT(uint8_t, self, 0x30) != 0 && AT(uint8_t, self, 0x31) == 0) {
            ignoreMask = 0x4040211;
        }
    }
    if (!(0.0f < line.LengthSquared) || ColLine_t_HitAll_00434A8C(&line, ~ignoreMask, 1, 1, 0, 0) == 0) {
        return nullptr;
    }

    SortQueryResults_004DD7E0();
    for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
        // The original also tests the address of the table entry for null, which it never is.
        const MaterialType_t* materialType = MaterialTypeOf(g_QueryResults_00705268[i]);
        if (g_MaterialStopsFilteredLine_0066A7F8[*(const int16_t*)materialType] == 0) {
            continue;
        }

        ColResult_t* hit = g_QueryResults_00705268[i];
        AT(float, hit, 0x1C) = 0.0f;  // w of the normal
        if (self->type == kDebris_Flare && hit->hitKind == HIT_ENTITY) {
            CEntity* entity = hit->entity;
            if (!entity) {
                continue;
            }
            CShot* shot = AT(CShot*, self, 0xE4);
            if (shot) {
                if ((entity->classFlags & kClass_Ped) == kClass_Ped) {
                    int32_t bone = 0;
                    if (CPed_TestHitZones_004F9C30((CPed*)entity, 0, &line, &bone, g_Player_00789490 == nullptr) != 0) {
                        CShot_ProcessPedHit_0042B0B6(AT(CShot*, self, 0xE4), (CPed*)entity, bone, nullptr);
                        if ((entity->classFlags & kClass_Hunter) == kClass_Hunter) {
                            self->pickedUp = 1;
                            continue;
                        }
                    }
                } else {
                    CShot_ProcessWorldHit_005FEBF0(shot, hit, 0.0f);
                }
            }
        }
        // The first solid result decides, even if it has no shape.
        return hit && hit->hitShape ? hit : nullptr;
    }
    return nullptr;
}

// Fourth contact in a row: lays the debris flat on the surface for good. An arrow that is not
// stuck in anything becomes an arrow that can be picked up.
static void ComeToRest(CDebris_t* self, Matrix* matrix, ColResult_t* hit)
{
    self->active = 0;
    Matrix flat;
    Sub_00476DE0(&flat);
    Vec4_t_Set_00414BF0(flat.m[1], &hit->normal);
    Vec3_Cross_0060D910(flat.m[2], matrix->m[0], &hit->normal);
    Vec3_Cross_0060D910(flat.m[0], flat.m[1], flat.m[2]);
    Vec4 lift;
    Vec4 position;
    VectorScale_00430900(&lift, &hit->normal, AT(float, self, 0x54));
    Vec4_t_Set_00414BF0(flat.m[3], VectorAdd_004308D0(&position, &hit->point, &lift));
    Matrix_t_operatorAssign_004ADEE0(matrix, &flat);
    Matrix_Orthonormalise_0057EF20(matrix, matrix);

    if (self->type == kDebris_Arrow && !self->attachedEntity) {
        Vec4 along;
        Vec4 above;
        Vec4 sum;
        Vec4 arrowPosition;
        VectorScale_00430900(&along, &AT(Vec4, self, 0x8C), 0.3f);
        VectorScale_00430900(&above, &hit->normal, 0.3f);
        VectorAdd_004308D0(&sum, &hit->point, &above);
        VectorAdd_004308D0(&arrowPosition, &sum, &along);
        CreateEntityAt_004E1920("ct_ammo_arrow_(CT)", "ct_ammo_arrow_(CT)", &arrowPosition);
        self->pickedUp = 1;
    }
}

// The burst of light and sparks where a shot flare first hits something: a second flare that lies
// there for a second. As in the original, running out of memory crashes here.
static void CreateFlareBounce(CDebris_t* self, ColResult_t* hit)
{
    Frame_t* frame = RootFrame(self->clump);
    Vec4 above;
    Vec4 position;
    VectorScale_00430900(&above, &hit->normal, 0.1f);
    VectorAdd_004308D0(&position, &hit->point, &above);
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 maxSpin = {0.0f, 0.0f, 0.0f, 0.0f};

    CDebris_t* flare = (CDebris_t*)Mem_Alloc_00580ED0(sizeof(CDebris_t));
    if (flare) {
        flare = CDebris_t_CDebris_t_005ED660(flare, kDebris_Flare, &AT(uint32_t, self, 0x30), (Clump_t*)self->clump,
            &position, &frame->local, &velocity, &maxSpin, 0.0f, 0.15f, 0.0f, 0.0f, 0.0f, 0, true);
    }
    CDebris_t_CreateFlareLight_005EDA00(flare, 2.0f, 1.0f);
    CDebris_t_AttachFx_005ECBA0(flare, "flarebns", "flarebns");
    flare->restTimer = 1.0f;
    flare->resting = 1;
    if (CEffectManager_t_AddDebris_005F4140(flare) == 0) {
        CDebris_t_Destructor_005ECCB0(flare);
        Mem_Free_00580EF0(flare);
    }
}

// Throws the debris back off the surface, a little at random, and changes its spin.
static void BounceOff(CDebris_t* self, float* position, ColResult_t* hit)
{
    float low = (float)(AT(float, self, 0x58) - (double)0.15f);
    low = Float_Max_004D0DA0(0.0f, low);
    float high = (float)(AT(float, self, 0x58) + (double)0.15f);
    high = FloatMin_00489140(1.0f, high);
    float bounce = RandomFloatInRange_0057DC70(low, high);
    float impact = (float)-((bounce + 1.0) * Vec3_Dot_0060D8E0(self->velocity, &hit->normal));

    Vec4 normal = *(const Vec4*)&hit->normal;
    float x = RandomFloatInRange_0057DC70(-0.1f, 0.1f);
    float y = RandomFloatInRange_0057DC70(-0.1f, 0.1f);
    float z = RandomFloatInRange_0057DC70(-0.1f, 0.1f);
    Vec4 random = {x, y, z, 0.0f};
    Vec3_Add_0060D800(&normal, &normal, &random);
    Vec4 push;
    Vec3AddAssign_00414C40(self->velocity, Vec4Scale_004952D0(&push, impact, &normal));
    Vec4_t_Set_00414BF0(position, self->previousPosition);

    float maxSpin = (float)((double)AT(float, self, 0x5C) * impact);
    float minSpin = -maxSpin;
    x = RandomFloatInRange_0057DC70(minSpin, maxSpin);
    y = RandomFloatInRange_0057DC70(minSpin, maxSpin);
    z = RandomFloatInRange_0057DC70(minSpin, maxSpin);
    random = {x, y, z, 0.0f};
    Vec3AddAssign_00414C40(self->angularVelocity, &random);
}

static void PlayBounceSound(CDebris_t* self, ColResult_t* hit)
{
    switch (self->type) {
    case 0:
    case 1:
    case 2:
    case 3:
    case kDebris_Flare: {
        float contacts = (float)AT(int32_t, self, 0x20);
        if (contacts <= 2.0f) {
            float volume = (float)(1.0 - contacts * 0.5);
            float hardness = Sub_005BC5B0(MaterialTypeOf(hit));
            if (hardness >= 0.5f) {
                volume = (float)((double)hardness * volume);
                cDMAudio_PlayOneShot_004C5400(AT(int32_t, self, 0x34), 14, volume);
            }
        }
        break;
    }
    case 5:
        if (AT(int32_t, self, 0x20) <= 2) {
            cDMAudio_PlayOneShot_004C5400(AT(int32_t, self, 0x34), 22, 1.0f);
        }
        break;
    }
}

static void CallUpdateCallback(CDebris_t* self, ColResult_t* hit)
{
    CallC<void>(AT(void*, self, 0x68), self, hit);
}

static void HandleContact(CDebris_t* self, Matrix* matrix, ColResult_t* hit)
{
    AT(int32_t, self, 0x24) += 1;  // updates in a row with a contact
    AT(int32_t, self, 0x20) += 1;  // contacts altogether
    float hardness = Sub_005BC5B0(MaterialTypeOf(hit));
    float steepness = (float)fabs(hit->normal.y);
    bool mayStick = steepness < 0.3f || hardness <= 0.75f;
    if (self->type == kDebris_Flare) {
        mayStick = false;
    }

    if (AT(int32_t, self, 0x24) == 4) {
        ComeToRest(self, matrix, hit);
        return;
    }

    if (0.0f < self->restTimer && mayStick) {
        // Sticks to a wall or something soft until the rest timer runs out.
        if (AT(void*, self, 0x68) && self->resting == 0) {
            CallUpdateCallback(self, hit);
        }
        Vec4_t_Set_00414BF0(matrix->m[3], &hit->point);
        self->velocity[0] = 0.0f;
        self->velocity[1] = 0.0f;
        self->velocity[2] = 0.0f;
        self->velocity[3] = 0.0f;
        Vec4_t_Set_00414BF0(self->angularVelocity, self->velocity);
        self->resting = 1;
        return;
    }

    if (AT(void*, self, 0x68)) {
        CallUpdateCallback(self, hit);
    }
    if (self->type == kDebris_Flare && AT(CShot*, self, 0xE4) && AT(int32_t, self, 0x20) == 1) {
        CreateFlareBounce(self, hit);
    }
    BounceOff(self, matrix->m[3], hit);
    PlayBounceSound(self, hit);
}

// Moves a piece of debris: gravity, spin, and what happens when it hits something (bounce, stick,
// come to rest, hurt someone). Arrows stuck in something and blood emitters only follow along.
// @fn 0x005EDCC0 void(ecx,s0)
extern "C" void CDebris_t_Update_005EDCC0(CDebris_t* self, float deltaTime)
{
    if (0.0f < self->renderDelay) {
        self->renderDelay = self->renderDelay - deltaTime;
        return;
    }
    if (!(0.0f < self->age)) {
        self->age = (float)((double)deltaTime + self->age);
        return;
    }

    Matrix* matrix = &RootFrame(self->clump)->local;
    float* position = matrix->m[3];
    if (self->resting != 0) {
        float timeLeft = self->restTimer - deltaTime;
        self->restTimer = timeLeft;
        if (timeLeft > 0.0f) {
            return;
        }
        // Falls again, starting a millimetre away from where it stuck.
        self->resting = 0;
        Vec4 movement;
        Vec3Sub_00415CA0(&movement, position, self->previousPosition);
        if (Vec3IsZero_0041A300(&movement) == 0) {
            Vec3Normalise_0041A840(&movement);
            Vec4 step;
            Vec3Subtract_004F73A0(position, VectorScale_00430900(&step, &movement, 0.001f));
        }
    } else if (self->type != kDebris_BloodEmitter || AT(uint8_t, self, 0xDC) == 0) {
        self->velocity[1] = (float)(self->velocity[1] - deltaTime * 13.0);
    }

    if (self->type == kDebris_Arrow && self->attachedEntity) {
        FollowAttachment(self, matrix, deltaTime);
        return;
    }
    if (self->type == kDebris_BloodEmitter && AT(uint8_t, self, 0xDC) != 0) {
        Vec4_t_Set_00414BF0(position, self->emitterPosition);
        Frame_t_MarkDirty_005C0820(RootFrame(self->clump));
        return;
    }

    Vec4 step;
    Vec3_Add_0060D800(position, position, VectorScale_00430900(&step, self->velocity, deltaTime));
    Spin(self, matrix, deltaTime);

    ColResult_t* hit = FindContact(self, position);
    if (hit) {
        HandleContact(self, matrix, hit);
    } else {
        AT(int32_t, self, 0x24) = 0;
    }

    if (self->resting == 0) {
        if (self->hasTrail != 0 && AT(int32_t, self, 0x20) == 0) {
            CDebris_t_EmitFlareSparks_005ED0F0(self);
        }
        self->previousPosition[0] = position[0];
        self->previousPosition[1] = position[1];
        self->previousPosition[2] = position[2];
        self->previousPosition[3] = position[3];
    }
    Frame_t_MarkDirty_005C0820(RootFrame(self->clump));
    self->age = (float)((double)deltaTime + self->age);
}

// ---------------------------------------------------------------------------------------------
// Crows

static const float* CameraRow(int32_t row)
{
    return ((const Frame_t*)g_Camera_00789488->frame)->local.m[row];
}

// The angle a wing has reached in its beat; the period is a power of two, in ms.
static float WingAngle(uint32_t time, uint32_t period)
{
    const double fullTurn = 6.28000020980835;
    uint32_t phase = time & (period - 1);
    return (float)sin((float)(phase * (fullTurn / period)));
}

// Fills in the shadow of a flying crow: two flapping wings, mirrored, twelve corners.
static void BuildCrowShadow(ShadowVertex* vertices, const Crow_t* crow, const Matrix* matrix, uint32_t phaseOffset)
{
    const uint32_t time = g_GameTimeMs_006ECE6C;
    float size = 0.5f;  // the wings unfold in the first 400 ms
    int32_t flyingTime = (int32_t)(time - AT(uint32_t, crow, 0x3C));
    if (flyingTime < 400) {
        size = (float)(flyingTime / 400.0 * 0.5);
    }

    uint32_t period = AT(uint32_t, crow, 0x40);
    float innerAngle = -WingAngle(period / 6 + phaseOffset + time, period);
    float outerAngle = -WingAngle(phaseOffset + time, AT(uint32_t, crow, 0x40));
    float innerX = (float)cos(innerAngle) * size;
    float innerY = (float)sin(innerAngle) * size;
    float outerX = (float)cos(outerAngle) * size;
    float outerY = (float)sin(outerAngle) * size;

    Vec4 toCrow;
    Vec3Sub_00415CA0(&toCrow, crow->position, CameraRow(3));
    float distance = Vec3_Length_0060DA40(&toCrow);
    uint8_t alpha = 255;
    if (distance > 17.99982f) {
        float fade = (float)(1.0 - (distance - (double)17.99982f) / (double)8.99991f);
        alpha = (uint8_t)(int32_t)(Float_Max_004D0DA0(0.0f, fade) * 255.0);
    }

    for (int32_t i = 0; i < 6; i++) {
        Vec4 corner;  // w is never set in the original
        switch (i) {
        case 0:
        case 1:
            corner.x = 0.0f;
            corner.y = 0.0f;
            break;
        case 2:
        case 3:
            corner.x = innerX;
            corner.y = innerY;
            break;
        default:
            corner.x = (float)((double)innerX + outerX);
            corner.y = (float)((double)innerY + outerY);
            break;
        }
        corner.z = g_CrowShadowZ_006D8530[i];
        corner.w = 0.0f;

        for (int32_t side = 0; side < 2; side++) {
            Vec4 world;
            Vec3_TransformBy_00580410(&world, &corner, matrix);
            ShadowVertex* vertex = &vertices[side * 6 + i];
            vertex->position = {world.x, world.y, world.z};
            vertex->u = g_CrowShadowU_006D8518[i];
            vertex->v = g_CrowShadowV_006D8500[i];
            vertex->red = 0;
            vertex->green = 0;
            vertex->blue = 0;
            vertex->alpha = alpha;
            corner.x = -corner.x;
        }
    }
}

// Draws the crows that are on the screen, fading out between 22 and 27 units away, and for the
// flying ones a pair of black flapping wings.
// @fn 0x005EF2E0 void()
extern "C" void CVermin_t_RenderCrows_005EF2E0()
{
    Matrix screenBuffer = {};
    screenBuffer.m[3][3] = 1.0f;
    Vec4 screen = {0.0f, 0.0f, 0.0f, 0.0f};
    int32_t numShadows = 0;
    bool anyShadow = false;
    if (g_NumCrows_007942B8 == 0) {
        return;
    }

    g_WorldLight_00788BE8->flags |= kLightFlags_Lit;
    g_WorldLight_00788BF4->flags &= ~(uint32_t)kLightFlags_Lit;
    g_LightsChanged_00788BE0 = 1;
    Light_t* light = g_EntityLight_00788BEC;
    light->colour[0] = 0.35f;
    light->colour[1] = 0.35f;
    light->colour[2] = 0.35f;
    light->colour[3] = 0.0f;  // whatever was on the stack in the original
    g_ImPrimitive_0079D10C = kPrimitive_Triangles;
    CIm_t_SetTexture3D_00608A80(g_CrowShadowTexture_0075BF8C, nullptr, 0);

    ShadowVertex vertices[MAX_CROWS * SHADOW_VERTICES];
    for (int32_t i = 0; i < MAX_CROWS; i++) {
        Crow_t* crow = &g_Crows_007942BC[i];
        if (crow->active == 0) {
            continue;
        }

        const uint32_t phaseOffset = (uint32_t)i * 100;  // so that they do not flap in step
        Matrix* matrix = &RootFrame(crow->clump)->local;
        matrix->m[3][0] = crow->position[0];
        matrix->m[3][2] = crow->position[2];
        if (crow->state == CROW_TO_TARGET || crow->state == CROW_FLYING_AWAY) {
            float beat = WingAngle(phaseOffset + g_GameTimeMs_006ECE6C, AT(uint32_t, crow, 0x40));
            matrix->m[3][1] = (float)(beat * (double)0.1f + crow->position[1]);
        } else if (g_GameTimeMs_006ECE6C - AT(uint32_t, crow, 0x38) < 2000) {
            uint8_t twitch = (uint8_t)Random_00401000();
            matrix->m[3][1] = (float)(twitch * (double)0.0001f + crow->position[1]);
        } else {
            matrix->m[3][1] = crow->position[1];
        }

        const Matrix* screenMatrix = GetScreenMatrix_004E2940(g_Camera_00789488, &screenBuffer);
        Vec3_TransformBy_00580410(&screen, crow->position, screenMatrix);
        if (!(screen.z > 0.0f)) {
            continue;
        }
        screen.x = screen.x / screen.z;
        screen.y = screen.y / screen.z;
        if (!(screen.x < 1.0f && screen.y < 1.0f && screen.x > 0.0f && screen.y > 0.0f)) {
            continue;
        }

        float heading = crow->heading;
        matrix->m[1][0] = 0.0f;
        matrix->m[1][2] = 0.0f;
        matrix->m[1][1] = 1.0f;
        float cosine = (float)cos(heading);
        matrix->m[0][0] = cosine;
        matrix->m[0][1] = 0.0f;
        float sine = (float)sin(heading);
        matrix->m[0][2] = -sine;
        matrix->m[2][0] = sine;
        matrix->m[2][1] = 0.0f;
        matrix->m[2][2] = cosine;
        Frame_t_MarkDirty_005C0820(RootFrame(crow->clump));

        if (screen.z < 22.0f) {
            Clump_t_RenderLit_005BBD50((Clump_t*)crow->clump, 255, 1, 0, 0);
        } else if (screen.z < 27.0f) {
            int32_t alpha = (int32_t)((1.0 - (screen.z - 22.0) / 5.0) * 255.0);
            Clump_t_RenderLit_005BBD50((Clump_t*)crow->clump, (uint8_t)alpha, 1, 0, 0);
        }

        if (crow->state == CROW_TO_TARGET || crow->state == CROW_FLYING_AWAY) {
            BuildCrowShadow(&vertices[numShadows * SHADOW_VERTICES], crow, matrix, phaseOffset);
            anyShadow = true;
            numShadows++;
        }
    }

    if (!anyShadow) {
        return;
    }
    PushBlendState_006094C0();
    SetBlendFunc_00609480(kBlend_SourceAlpha, kBlend_InverseSourceAlpha);
    PushSetRenderState_00609600(kState_TextureAddress, 0);
    PushSetRenderState_00609600(kState_Fog, 0);
    for (int32_t first = 0; first < numShadows * SHADOW_VERTICES; first += 6) {
        for (int32_t i = 0; i < SHADOW_INDICES; i++) {
            const ShadowVertex* vertex = &vertices[g_CrowShadowIndices_006D84A0[i] + first];
            CIm_t_AddVertex3D_00608C10(vertex->position.x, vertex->position.y, vertex->position.z, vertex->u, vertex->v,
                vertex->red, vertex->green, vertex->blue, vertex->alpha);
        }
    }
    CIm_t_Flush3D_00608AD0();
    PopAllRenderStates_006095E0();
    PopBlendState_006094F0();
}

// True if nothing of the world is in the way between the two points.
static bool IsWayClear(const void* start, const void* end)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, start, end);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    ColResult_t_Reset_00414C80(&result);
    float distance = 1000.0f;
    return ColLine_t_FindWorldHit_004D5BC0(&line, &result, &distance) == 0;
}

// Lets one crow fly past: it starts 27 units from the camera, either anywhere around it or roughly
// ahead, and crosses in front of the camera.
static void AddPassingCrow(const Frame_t* cameraFrame)
{
    int32_t slot = 0;
    while (slot < MAX_CROWS && g_Crows_007942BC[slot].active != 0) {
        slot++;
    }
    if (slot >= MAX_CROWS) {
        return;
    }
    Crow_t* crow = &g_Crows_007942BC[slot];
    const float* cameraPosition = cameraFrame->local.m[3];

    float angle;
    if ((Random_00401000() & 1) != 0) {
        angle = (float)((Random_00401000() & 0xFF) * 0.024531250819563866);
    } else {
        Vec4 ahead = *(const Vec4*)CameraRow(2);
        ahead.y = 0.0f;
        if (ahead.x == 0.0f) {
            ahead.x = 0.01f;
        }
        Vec3Normalise_0041A840(&ahead);
        float aheadAngle = Atan2Safe_004890D0(ahead.x, ahead.z);
        angle = (float)(((Random_00401000() & 0xFF) - 128) * 0.00390625 + aheadAngle);
    }
    float sine = (float)sin(angle);
    crow->position[0] = (float)(sine * 27.0 + cameraPosition[0]);
    float cosine = (float)cos(angle);
    crow->position[2] = (float)(cosine * 27.0 + cameraPosition[2]);
    float height = (float)(RandomFloat_00401040() * 8.0);
    crow->position[1] = (float)((double)height + cameraPosition[1]);

    // Through a point eight units in front of the camera, at the crow's own height.
    Vec4 buffer;
    Vec4 point = *(const Vec4*)cameraPosition;
    Vec4 ahead = *(const Vec4*)CameraRow(2);
    ahead.y = 0.0f;
    Vec3Normalise_0041A840(&ahead);
    Vec3_Add_0060D800(&point, &point, VectorScale_00430900(&buffer, &ahead, 8.0f));
    point.y = crow->position[1];
    Vec4 direction = *Vec3Sub_00415CA0(&buffer, &point, crow->position);
    Vec3Normalise_0041A840(&direction);

    Vec4 end;
    VectorScale_00430900(&buffer, &direction, 100.0f);
    point = *VectorAdd_004308D0(&end, crow->position, &buffer);
    if (!IsWayClear(crow->position, &point)) {
        return;
    }

    crow->active = 1;
    crow->state = CROW_TO_TARGET;
    void* target = Vec4_t_Set_00414BF0(crow->target, VectorScale_00430900(&buffer, &direction, 3.0f));
    Vec4_t_Set_00414BF0(crow->velocity, target);
    crow->heading = Atan2Safe_004890D0(direction.x, direction.z);
    AT(uint32_t, crow, 0x40) = 0x400;
    AT(uint32_t, crow, 0x3C) = 0;
    crow->clump = ModelList_t_CloneByName_005BC300(&g_ModelList_006ECE38, "CJ_CROW");
    g_NumCrows_007942B8++;
}

static CEntity* NextEntity()
{
    PtrListNode_t* node = g_EntityListIter_00757630;
    if (!node) {
        return nullptr;
    }
    CEntity* entity = (CEntity*)node->data;
    g_EntityListIter_00757630 = node->next;
    return entity;
}

// Puts crows on every body (?) that lies under the open sky 22 to 30 units from the camera.
static void AddCrowsAtBodies()
{
    g_EntityListIter_00757630 = g_EntityListHead_00757628;
    for (CEntity* entity = NextEntity(); entity; entity = NextEntity()) {
        if ((entity->classFlags & kClass_Ped) != kClass_Ped || (((CPed*)entity)->pedFlags & 0x4000000) == 0) {
            continue;
        }
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, CameraRow(3), RootFrame(entity->clump)->local.m[3]);
        float distance = Vec3_Length_0060DA40(&offset);
        if (!(distance > 22.0f && distance < 30.0f)) {
            continue;
        }
        const Vec4* position = (const Vec4*)RootFrame(entity->clump)->local.m[3];
        Vec4 sky = *position;
        sky.y = (float)(sky.y + 100.0);
        if (!IsWayClear(position, &sky)) {
            continue;
        }
        while (g_NumCrows_007942B8 < g_MaxCrows_007942A8) {
            CVermin_t_AddCrow_005EE860((const Vec4*)RootFrame(entity->clump)->local.m[3], 0.4f);
        }
    }
}

// Puts crows on the nearest object made for them that is more than 20 units away or behind the
// camera, so that nobody sees them appear.
static void AddCrowsAtNearestPlace()
{
    float nearest = 3.4028234663852886e+38f;
    CEntity* place = nullptr;
    for (LinkedListNode_t* node = g_WorldEntityList_007575F0; node; node = node->next) {
        CEntity* entity = (CEntity*)node->data;
        if (!entity || !entity->typeData || (AT(uint32_t, entity->typeData, 0xB0) & 0x200000) == 0) {
            continue;
        }
        Vec4 offset;
        Vec3Sub_00415CA0(&offset, RootFrame(entity->clump)->local.m[3], CameraRow(3));
        float distanceSq = Vec3_LengthSquared_0060DA30(&offset);
        if (nearest > distanceSq && (distanceSq > 400.0f || Vec3_Dot_0060D8E0(&offset, CameraRow(2)) < 0.0f)) {
            nearest = distanceSq;
            place = entity;
        }
    }
    if (!place) {
        return;
    }

    const char* names[NUM_CROW_PLACES] = {
        "crowplace1", "crowplace2", "crowplace3", "crowplace4", "crowplace5", "crowplace6"};
    Frame_t* frames[NUM_CROW_PLACES];
    int32_t numFrames = 0;
    for (int32_t i = 0; i < NUM_CROW_PLACES; i++) {
        frames[i] = nullptr;
        Frame_t* frame = FindFrame_005BB600((Clump_t*)place->clump, names[i]);
        frames[numFrames] = frame;
        if (frame) {
            numFrames++;
        }
    }

    while (g_NumCrows_007942B8 < g_MaxCrows_007942A8) {
        // Divides by zero if the model has no such frame, as the original does.
        Frame_t* frame = frames[g_NumCrows_007942B8 % numFrames];
        if (frame) {
            if (frame->root->dirty) {
                Frame_t_UpdateIfDirty_005C0880(frame);
            }
            CVermin_t_AddCrow_005EE860((const Vec4*)frame->world.m[3], 0.2f);
        } else {
            CVermin_t_AddCrow_005EE860((const Vec4*)RootFrame(place->clump)->local.m[3], 0.4f);
        }
    }
}

// Looks at one crow per frame: lets it twitch now and then, and removes it when it is more than 30
// units away or flies away behind the camera.
static void CheckOneCrow(const Frame_t* cameraFrame)
{
    uint32_t slot = g_ClockUnknown_006ECE74 % MAX_CROWS;
    Crow_t* crow = &g_Crows_007942BC[slot];
    if (crow->active != 1) {
        return;
    }
    if ((Random_00401000() & 0xF) == 3) {
        AT(uint32_t, &g_Crows_007942BC[slot], 0x38) = g_GameTimeMs_006ECE6C;
    }

    double z = (double)crow->position[2] - cameraFrame->local.m[3][2];
    double x = (double)crow->position[0] - cameraFrame->local.m[3][0];
    if (!(x * x + z * z > 900.0)) {
        if (crow->state != CROW_FLYING_AWAY) {
            return;
        }
        Vec4 screen = {0.0f, 0.0f, 0.0f, 0.0f};
        Matrix screenBuffer = {};
        screenBuffer.m[3][3] = 1.0f;
        const Matrix* screenMatrix = GetScreenMatrix_004E2940(g_Camera_00789488, &screenBuffer);
        Vec3_TransformBy_00580410(&screen, crow->position, screenMatrix);
        if (!(0.0f > screen.z)) {
            return;
        }
    }

    Clump_t* clump = (Clump_t*)crow->clump;
    crow->active = 0;
    if (clump) {
        Clump_t_Destroy_005BC140(clump);
        crow->clump = nullptr;
    }
    g_NumCrows_007942B8--;
}

// Bends the crow's velocity towards the wanted one, moves it and turns it that way.
static void SteerCrow(Crow_t* crow, const Vec4* wanted, float blend)
{
    if (blend > 1.0f) {
        blend = 1.0f;
    }
    Vec4 change = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&change, wanted, blend);
    Vec4 kept = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&kept, crow->velocity, (float)(1.0 - blend));
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&velocity, &kept, &change);
    crow->velocity[0] = velocity.x;
    crow->velocity[1] = velocity.y;
    crow->velocity[2] = velocity.z;
    crow->velocity[3] = velocity.w;

    float delta = GetFrameDelta_004892F0();
    Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&step, crow->velocity, delta);
    Vec3_Add_0060D800(crow->position, crow->position, &step);
    crow->heading = Atan2Safe_004890D0(wanted->x, wanted->z);
}

// Adds crows where they fit (only in the open), removes the ones out of sight, and moves the rest:
// a sitting crow takes off when lightning strikes or the player comes within five units, one that is
// flying away heads for the camera.
// @fn 0x005F0190 void()
extern "C" void CVermin_t_UpdateCrows_005F0190()
{
    const Frame_t* cameraFrame = (const Frame_t*)g_Camera_00789488->frame;
    if (g_UnderCoverAmount_007960CC < (double)0.1f && g_NumCrows_007942B8 < g_MaxCrows_007942A8) {
        if ((uint8_t)g_ClockUnknown_006ECE74 == 6) {
            AddPassingCrow(cameraFrame);
        } else if ((g_ClockUnknown_006ECE74 & 0x7F) == 0x65) {
            AddCrowsAtBodies();
            AddCrowsAtNearestPlace();
        }
    }
    CheckOneCrow(cameraFrame);

    const float* player = RootFrame(g_Player_00789490->clump)->local.m[3];
    const float playerX = player[0];
    const float playerZ = player[2];
    for (int32_t i = 0; i < MAX_CROWS; i++) {
        Crow_t* crow = &g_Crows_007942BC[i];
        if (crow->active != 1) {
            continue;
        }
        switch (crow->state) {
        case CROW_SITTING: {
            float x = playerX - crow->position[0];
            float z = playerZ - crow->position[2];
            float distance = (float)((double)x * x + (double)z * z);
            distance = (float)sqrt(distance);
            if (distance < 5.0f || g_LightningActive_00796136 != 0) {
                if ((Random_00401000() & 1) != 0) {
                    Crow_t_FlyAway_005EE960(crow);
                } else {
                    Crow_t_PickRandomTarget_005EEE80(crow);
                }
                uint32_t time = g_GameTimeMs_006ECE6C;
                AT(uint32_t, crow, 0x3C) = (Random_00401000() & 0x1FF) + time;
            }
            break;
        }
        case CROW_TO_TARGET:
            if (g_GameTimeMs_006ECE6C > AT(uint32_t, crow, 0x3C)) {
                Vec4 wanted = *(const Vec4*)crow->target;
                SteerCrow(crow, &wanted, (float)(GetFrameDelta_004892F0() * 0.5));
            }
            break;
        case CROW_FLYING_AWAY:
            if (g_GameTimeMs_006ECE6C > AT(uint32_t, crow, 0x3C)) {
                const float epsilon = 9.999999747378752e-06f;
                Vec4 wanted = {0.0f, 0.0f, 0.0f, 0.0f};
                Vec3_Sub_0060D830(&wanted, CameraRow(3), crow->position);
                bool isZero = (float)fabs(wanted.x) <= epsilon && (float)fabs(wanted.y) <= epsilon
                    && (float)fabs(wanted.z) <= epsilon;
                if (!isZero) {
                    float scale = (float)(1.0 / Vec3_Length_0060DA40(&wanted));
                    Vec3_Scale_0060D860(&wanted, &wanted, scale);
                }
                Vec3_Scale_0060D860(&wanted, &wanted, 20.0f);
                SteerCrow(crow, &wanted, GetFrameDelta_004892F0());
            }
            break;
        }
    }
}
