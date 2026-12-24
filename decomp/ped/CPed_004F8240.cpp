// CPed: turning, shots against hit zones, lining up with a wall, aim obstruction, drawing,
// starting attacks, and the blend to another matrix with its separate collision matrix.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/Bouquet_t.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CCharColData.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/CWeaponCollectableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HitZone_t.h"
#include "mh2/classes/JitterEffect_t.h"
#include "mh2/classes/MaterialList_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/String_t.h"

struct HitZoneBone {
    int32_t boneId;
    float radius;
};

extern "C" {
extern HitZoneBone g_HitZoneBones_006992D0[10];
extern float g_MaxAimTwistYaw_00699190;
extern float g_FrameTime_006ECE68;
extern const Vec4 g_AxisX_006B3218;
extern CPlayer* g_Player_00789490;
extern int32_t g_ActiveCheats_0076BE40;
extern int32_t g_DrawHitZones_0076E5CC;  // the drawing itself is compiled out
extern Vec4 g_ObstructPoint_00758754;    // reach of the held weapon used by the obstruction test
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern ColResult_t** g_SphereContacts_00705140;
extern void* g_MarkerTarget_00758708;
extern uint8_t g_Marker_00758714;
extern uint8_t g_Marker_00758724;
extern uint8_t g_Marker_00758725;

// @abi 0x00489120 st0(s0)
float Sign_00489120(float x);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x0057DB80 st0(s0)
float SinF_0057DB80(int32_t degrees);
// @abi 0x0057DBB0 eax(s0,s1)
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x0043DB80 eax(ecx,s0)
Vec4* Vec3DivideScalar_0043DB80(Vec4* self, float divisor);
// @abi 0x00414C40 eax(ecx,s0)
void* Vec3AddAssign_00414C40(Vec4* self, const Vec4* other);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(Vec4* self, const Vec4* other);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const Vec4* a, float scale);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x004F7490 void(ecx,s0,s1)
void QuatBlend_GetMatrix_004F7490(const Quat* self, Matrix* out, float t);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x004DD890 void(s0,s1,s2,s3)
void EmptyFunction_004DD890(word_t red, word_t green, word_t blue, word_t a4);

// @abi 0x004D8540 eax(s0,s1)
int32_t Sphere_TestSphere_004D8540(const ColSphere_t* a, const ColSphere_t* b);
// @abi 0x004D7D00 eax(s0,s1)
int32_t Line_TestSphere_004D7D00(ColLine_t* line, ColSphere_t* sphere);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00494630 eax(ecx,s0)
ColLine_t* CopyStruct48_00494630(ColLine_t* self, const ColLine_t* other);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// Despite its name it returns non-zero when the line hits something.
// @abi 0x004D6730 eax(ecx,s0)
word_t ColLine_t_TestLineClear_004D6730(ColLine_t* self, word_t mask);
// @abi 0x004D63A0 eax(ecx,s0,s1,s2,s3,s4:b)
int32_t ColLine_t_TestAll_004D63A0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                   int32_t boundsOnly, uint8_t filterByMaterial);
// @abi 0x00434A8C eax(ecx,s0,s1,s2,s3,s4:b)
int32_t ColLine_t_HitAll_00434A8C(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                  int32_t boundsOnly, uint8_t filterByMaterial);
// @abi 0x004DD7E0 void()
void SortQueryResults_004DD7E0();
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x004DB490 void()
void ClearSphereContacts_004DB490();
// @abi 0x00434A82 eax()
uint32_t GetSphereContactCount_00434A82();
// @abi 0x004DCB40 eax(ecx,s0,s1)
int32_t ColSphereList_t_Collide_004DCB40(ColSphereList_t* self, uint32_t skipClasses, ColSphere_t* bounds);
// @abi 0x004D0DF0 void(ecx,s0)
void CColData_SetMatrix_004D0DF0(CColData* self, Matrix* matrix);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004D2FB0 void(ecx)
void CColData_SavePreviousPosition_004D2FB0(CColData* self);
// @abi 0x004D29C0 eax(ecx)
int32_t CCharColData_CheckStandingRoom_004D29C0(CCharColData* self);
// Shared by the linker with every getter of the word at +0x38; here CColData::ignoreEntities.
// @abi 0x0046BAC0 eax(ecx)
word_t AiGoal_t_GetType_0046BAC0(void* self);

// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x005BBFE0 eax(ecx)
Atomic_t* Clump_t_GetFirstAtomic_005BBFE0(Clump_t* self);
// @abi 0x005BBFA0 void(ecx)
void Clump_t_ShowAllAtomics_005BBFA0(Clump_t* self);
// @abi 0x005C2E30 eax(ecx,s0)
Material_t* MaterialList_t_GetMaterial_005C2E30(MaterialList_t* self, uint32_t index);
// Turns the light used for characters to the camera's direction, tilted by an angle.
// @abi 0x005C1AF0 void(s0)
void AimEntityLight_005C1AF0(float degrees);
// @abi 0x005F7F20 void(ecx)
void JitterEffect_t_Render_005F7F20(JitterEffect_t* self);
// @abi 0x005841A0 st0(ecx)
float EntityFadeController_GetAlpha_005841A0(neo_EntityFadeController* self);
// @abi 0x00402FB6 void(s0)
void AddTransparentEntity_00402FB6(CEntity* entity);
// @abi 0x00433BA7 void(ecx)
void CEntity_RenderReflection_00433BA7(CEntity* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);

// @abi 0x00420320 eax(ecx)
int32_t CPedBodyAnim_t_IsMoving_00420320(CPedBodyAnim_t* self);
// @abi 0x004757C0 eax(ecx)
int32_t CPedBodyAnim_t_IsRunning_004757C0(CPedBodyAnim_t* self);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);
// @abi 0x007C1630 eax(ecx)
int32_t IsValue150InRange_007C1630(CPedBodyAnim_t* self);
// @abi 0x00489CE0 void(ecx,s0)
void CPedBodyAnim_t_SetHoldTimer_00489CE0(CPedBodyAnim_t* self, float seconds);

// @abi 0x004F6CB0 void(ecx)
void CCharacter_Render_004F6CB0(CCharacter* self);
// @abi 0x00421A6F eax(ecx)
CCollectable* CCharacter_GetCurrentInventoryItem_00421A6F(CCharacter* self);
// @abi 0x00526960 eax(ecx)
int32_t CCollectable_GetType_00526960(CCollectable* self);
// @abi 0x00526AA0 eax(ecx)
int32_t CCollectable_IsScopedWeapon_00526AA0(CCollectable* self);
// @abi 0x00529360 void(ecx,s0)
void CWeaponCollectable_AttackAtPosition_00529360(CWeaponCollectable* self, int32_t testOnly);
// @abi 0x00603560 void(ecx,s0)
void CWeapon_SetDirection_00603560(CWeapon* self, const Vec4* direction);
// @abi 0x005230B0 void(ecx,s0)
void CPedHead_GetMouthSphere_005230B0(CPedHead* self, ColSphere_t* out);
// @abi 0x00599DE0 st0(ecx)
float CPlayer_GetAimSpread_00599DE0(CPlayer* self);
// @abi 0x005A5E50 eax(ecx,s0)
int32_t CPlayer_GetAimPosition_005A5E50(CPlayer* self, Vec4* position);
// @abi 0x00596C10 eax(ecx,s0)
void* Bouquet_t_GetItemForEntity_00596C10(Bouquet_t* self, CEntity* entity);

// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x00430B41 eax(ecx)
int32_t CPed_IsCrouching_00430B41(CPed* self);
// @abi 0x004F89A0 eax(ecx)
int32_t CPed_HasFirearm_004F89A0(CPed* self);
// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x004FAF20 void(ecx,s0)
void CPed_SetHeadingFromMatrix_004FAF20(CPed* self, const Matrix* matrix);
// @abi 0x004FF260 void(ecx,s0)
void CPed_EndMatrixBlend_004FF260(CPed* self, int32_t blendBack);
}

enum {
    kClassPedBits = 7,
    kClassPlayer = 0x20F,
    kClassWeapon = 0x3001,

    // CPedBodyAnim_t states
    kBodyWallFirst = 0x31,
    kBodyWallFire = 0x37,

    // CPed::pedFlags
    kPedIgnoresPlayer = 0x10,  // (?) ground attacks do not depend on the state of the player
    kPedSeparateCollision = 0x80,
    kPedSeparateCollisionHeld = 0x100,  // (?) set when the caller of the start asks for it
    kPedAimingZoomed = 0x200,
    kPedAimObstructed = 0x1000000,
    kPedAimNotAtPed = 0x2000000,  // (?)

    // CPed::flags308
    kAimHitsClass60001 = 4,  // (?) an entity with class bits 60001 is in front of the weapon
    kAimHitsPed = 8,
    kAttackTarget = 0x20,  // (?) the target at +F60 decides whether to attack

    kBoneHead = 1001,
};

static inline Matrix* LocalMatrix(CEntity* entity) { return &((Clump_t*)entity->clump)->rootFrame->local; }
static inline Vec4* Row(Matrix* matrix, int32_t row) { return (Vec4*)matrix->m[row]; }
static inline CColData* Collision(CEntity* entity) { return (CColData*)entity->collisionObject; }

static void SetRadius(ColSphere_t* sphere, float radius)
{
    sphere->radius = radius;
    sphere->radiusSq = (float)((double)radius * radius);
}

// Moves a hit zone to the bone of the model that is drawn now.
static void MoveZoneToBone(CPed* ped, int32_t zone)
{
    HitZone_t* hitZone = ped->hitZones[zone];
    Frame_t* bone;
    if (ped->useLowDetail == 0) {
        bone = ((Frame_t**)ped->boneNodes)[hitZone->boneIndex];
    } else {
        bone = ((Frame_t**)ped->lowDetailBoneNodes)[hitZone->lowDetailBoneIndex];
    }
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    *(Vec4*)ped->hitZones[zone]->position = *Row(&bone->world, 3);
}

// Scales the vector to length 1 unless it is nearly zero.
static void NormaliseUnlessZero(Vec4* v)
{
    const float epsilon = 0.00001f;
    if (!((float)fabs(v->x) <= epsilon && (float)fabs(v->y) <= epsilon && (float)fabs(v->z) <= epsilon)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

// Turns the ped by some degrees. The player first collects the turn in turnDelta: up to a limit
// only the aim follows, past it the body turns too. Everyone else turns at once.
// @fn 0x004F8240 void(ecx,s0)
extern "C" void CPed_Turn_004F8240(CPed* self, float degrees)
{
    if (AT(int32_t, self, 0x3D4) != 0 || self->matrixBlendActive != 0 || self->matrixBlend > 0.0f) {
        return;
    }

    if ((self->pedFlags & 0x800) == 0) {
        if (self->classFlags == kClassPlayer && (self->pedFlags & 0x4000) == 0) {
            float total = (float)((double)self->turnDelta + degrees);
            total = (float)fabs(total);
            if (total > g_MaxAimTwistYaw_00699190) {
                if (self->m_pBodyAnim->m_prevState != 0x42) {
                    self->turnDelta = (float)((double)Sign_00489120(degrees) * g_MaxAimTwistYaw_00699190);
                }
                float heading = (float)((double)degrees + self->heading);
                self->heading = heading;
                if (heading < 0.0f) {
                    self->heading = (float)(heading + 360.0);
                } else if (heading >= 360.0f) {
                    self->heading = (float)(heading - 360.0);
                }
            } else if (CPedBodyAnim_t_IsMoving_00420320(self->m_pBodyAnim) == 0) {
                self->turnDelta = (float)((double)self->turnDelta + degrees);
            } else if ((float)fabs(self->turnAnimSpeed) > 0.2f) {
                double half = degrees * 0.5;
                self->turnDelta = (float)(self->turnDelta + half);
                self->heading = (float)(half + self->heading);
            } else {
                self->heading = (float)((double)self->heading + degrees);
            }
        } else {
            float heading = (float)((double)self->turnDelta + degrees + self->heading);
            self->heading = heading;
            if (heading < 0.0f) {
                self->heading = (float)(heading + 360.0);
            } else if (heading >= 360.0f) {
                self->heading = (float)(heading - 360.0);
            }
            self->turnDelta = 0.0f;
        }
    }

    // Firing from a wall: keep the angle from the wall's heading, within -180 to 180.
    if (self->m_pBodyAnim->currentState == kBodyWallFire) {
        float fromWall = (float)((double)self->heading - AT(float, self, 0x3A4));
        AT(float, self, 0x3A8) = fromWall;
        AT(int32_t, self, 0x3AC) = 0;
        if (fromWall > 180.0f) {
            AT(float, self, 0x3A8) = (float)(fromWall - 360.0);
        } else if (fromWall < -180.0f) {
            AT(float, self, 0x3A8) = (float)(fromWall + 360.0);
        }
    }
}

// Tests a shot against the mouth and the ten hit zones. shapeKind 0: `shape` is a ColLine_t,
// 1: a sphere. Stores the bone that was hit (0x448 for the head when +EFC is 0). With
// useAimSpread the zones grow with the player's aim spread (lines only).
// @fn 0x004F9C30 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CPed_TestHitZones_004F9C30(CPed* self, int32_t shapeKind, void* shape, int32_t* hitBone,
                                              int32_t useAimSpread)
{
    // Quick test against a sphere round the whole ped.
    ColSphere_t bounds = {};
    Frame_t* middle = CPed_GetBoneNode_004F7E00(self, 0x415);
    if (middle->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(middle);
    }
    AT(Vec4, &bounds, 0) = *Row(&middle->world, 3);
    bounds.radius = 1.5f;
    bounds.radiusSq = 2.25f;
    if (shapeKind == 0) {
        if (Line_TestSphere_004D7D00((ColLine_t*)shape, &bounds) == 0) {
            return 0;
        }
    } else if (shapeKind == 1) {
        if (Sphere_TestSphere_004D8540(&bounds, (ColSphere_t*)shape) == 0) {
            return 0;
        }
    }

    ColSphere_t mouth = {};
    for (int32_t zone = -1; zone < 10; zone++) {
        ColSphere_t* sphere;
        if (zone == -1) {
            if (self->head == nullptr) {
                continue;
            }
            CPedHead_GetMouthSphere_005230B0(self->head, &mouth);
            sphere = &mouth;
            if (CPedBodyAnim_t_IsRunning_004757C0(self->m_pBodyAnim) != 0) {
                SetRadius(&mouth, (float)(mouth.radius * 1.5));
            }
        } else {
            if (self->hitZones[zone] == nullptr) {
                continue;
            }
            MoveZoneToBone(self, zone);
            sphere = (ColSphere_t*)self->hitZones[zone];
        }

        if (shapeKind == 0) {
            float radius = sphere->radius;
            if (useAimSpread != 0) {
                SetRadius(sphere, (float)((double)CPlayer_GetAimSpread_00599DE0(g_Player_00789490) * radius));
            }
            int32_t hit = Line_TestSphere_004D7D00((ColLine_t*)shape, sphere);
            SetRadius(sphere, radius);
            if (hit != 0) {
                if (zone >= 0) {
                    *hitBone = g_HitZoneBones_006992D0[zone].boneId;
                } else {
                    *hitBone = kBoneHead;
                    if (AT(uint8_t, self, 0xEFC) == 0) {
                        *hitBone = 0x448;
                    }
                }
                return 1;
            }
        } else if (shapeKind == 1) {
            const ColSphere_t* other = (const ColSphere_t*)shape;
            Vec4 between = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&between, other, sphere);
            float distance = Vec3_Length_0060DA40(&between);
            if ((double)sphere->radius + other->radius > distance) {
                *hitBone = zone >= 0 ? g_HitZoneBones_006992D0[zone].boneId : (int32_t)kBoneHead;
                return 1;
            }
        }
    }
    return 0;
}

// Turns the ped step by step to the wall's normal (+364) and, unless keepPosition is set, moves it
// 2 cm towards the wall position (+374).
// @fn 0x004FC120 void(ecx,s0)
extern "C" void CPed_AlignToWall_004FC120(CPed* self, int32_t keepPosition)
{
    const Vec4* wallNormal = &AT(Vec4, self, 0x364);
    const Vec4 backwards = {0.0f, 0.0f, -1.0f, 0.0f};

    float cosine = Vec3_Dot_0060D8E0(wallNormal, &backwards);
    if (cosine < -1.0f) {
        cosine = -1.0f;
    } else if (cosine > 1.0f) {
        cosine = 1.0f;
    }
    float heading = (float)(ACos_004226E0(cosine) * 180.0 / 3.1415927410125732);
    if (Vec3_Dot_0060D8E0(wallNormal, &g_AxisX_006B3218) > 0.0f) {
        heading = (float)(360.0 - heading);
    }

    float difference = (float)((double)heading - self->heading);
    if (difference > 180.0f) {
        difference = (float)(difference - 360.0);
    } else if (difference < -180.0f) {
        difference = (float)(difference + 360.0);
    }

    // Half of what is left, at least one degree; the last bit in one go.
    float left = (float)fabs(difference);
    float step = left > 5.0f ? (float)(left * 0.5) : 1.0f;
    if (!(step > left)) {
        float direction = difference < 0.0f ? -1.0f : 1.0f;
        heading = (float)((double)step * direction + self->heading);
    }
    CallThis<void>(VFUNC(self, 0x1C0), self, heading, (int32_t)1);  // SetHeading

    if (keepPosition != 0) {
        return;
    }
    Vec4 toWall = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toWall, &AT(Vec4, self, 0x374), Row(LocalMatrix(self), 3));
    toWall.y = 0.0f;
    float distance = Vec3_Length_0060DA40(&toWall);
    if (distance > 0.02f) {
        NormaliseUnlessZero(&toWall);
        Vec4 move = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&move, &toWall, 0.02f);
        Vec4* position = Row(LocalMatrix(self), 3);
        Vec3_Add_0060D800(position, position, &move);
    }
}

// Tests whether something is in the way of the held weapon and notes it in the ped flags. The
// line runs from the chest bone 0x447 to the weapon's obstruct point, tilted by the pitch (+330).
// @fn 0x004FC3E0 void(ecx)
extern "C" void CPed_UpdateAimObstruction_004FC3E0(CPed* self)
{
    CPed_SetPedFlag_004F95C0(self, kPedAimObstructed, 0);
    CPed_SetPedFlag_004F95C0(self, kPedAimNotAtPed, 0);
    self->flags308 &= ~(uint32_t)(kAimHitsClass60001 | kAimHitsPed);
    if (CCharacter_GetCurrentInventoryItem_00421A6F(self) == nullptr) {
        return;
    }

    // On a wall only after the step out to fire has finished.
    const CPedBodyAnim_t* body = self->m_pBodyAnim;
    if (body->currentState >= kBodyWallFirst && body->currentState <= kBodyWallFire) {
        if (body->currentState != kBodyWallFire) {
            return;
        }
        const CAnimBlendAssociation* anim = (const CAnimBlendAssociation*)body->m_pCurAnim;
        if (!(((const CAnimBlendHierarchy_t*)anim->hierarchy)->totalTime <= anim->currentTime)) {
            return;
        }
        if (body->requestedState != kBodyWallFire) {
            return;
        }
    }

    if (CCharacter_GetCurrentInventoryItem_00421A6F(self) != nullptr
        && CCollectable_GetType_00526960(CCharacter_GetCurrentInventoryItem_00421A6F(self)) == 0x6E) {
        return;
    }
    if ((self->pedFlags & kPedAimingZoomed) != 0
        && CCollectable_IsScopedWeapon_00526AA0(CCharacter_GetCurrentInventoryItem_00421A6F(self)) != 0) {
        return;
    }
    int32_t torsoState = self->m_pTorsoAnim->m_state;
    if (torsoState == 4 || torsoState == 5) {
        return;
    }
    if (self->classFlags == kClassPlayer && CPed_IsCrouching_00430B41(self) != 0) {
        return;
    }

    uint8_t* typeData = (uint8_t*)CCharacter_GetCurrentInventoryItem_00421A6F(self)->typeData;
    if ((self->pedFlags & kPedAimingZoomed) != 0) {
        g_ObstructPoint_00758754 = AT(Vec4, typeData, 0x5CC);  // obstructPointZoom
    } else {
        g_ObstructPoint_00758754 = AT(Vec4, typeData, 0x5BC);  // obstructPoint
    }
    const Vec4& reach = g_ObstructPoint_00758754;

    float radians = (float)(AT(float, self, 0x330) * 3.1415927410125732 / 180.0);
    float cosine = (float)cos(radians);
    float sine = (float)sin(radians);
    Matrix* matrix = LocalMatrix(self);
    Frame_t* bone = CPed_GetBoneNode_004F7E00(self, 0x447);
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }

    // start = bone + right * x + (up * cos) * y + (forward * sin) * y
    Vec4 forwardSine, forwardPart, upCosine, upPart, rightPart, sideways, raised, start;
    VectorScale_00430900(&forwardSine, Row(matrix, 2), sine);
    VectorScale_00430900(&forwardPart, &forwardSine, reach.y);
    VectorScale_00430900(&upCosine, Row(matrix, 1), cosine);
    VectorScale_00430900(&upPart, &upCosine, reach.y);
    VectorScale_00430900(&rightPart, Row(matrix, 0), reach.x);
    VectorAdd_004308D0(&sideways, Row(&bone->world, 3), &rightPart);
    VectorAdd_004308D0(&raised, &sideways, &upPart);
    VectorAdd_004308D0(&start, &raised, &forwardPart);

    // end = start - (up * sin) * z + (forward * cos) * z
    matrix = LocalMatrix(self);
    Vec4 forwardCosine, forwardReach, upSine, upReach, lowered, end;
    VectorScale_00430900(&forwardCosine, Row(matrix, 2), cosine);
    VectorScale_00430900(&forwardReach, &forwardCosine, reach.z);
    VectorScale_00430900(&upSine, Row(matrix, 1), sine);
    VectorScale_00430900(&upReach, &upSine, reach.z);
    Vec3Sub_00415CA0(&lowered, &start, &upReach);
    VectorAdd_004308D0(&end, &lowered, &forwardReach);

    MarkIgnoreEntity_004D1040(self);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    int32_t obstructed;
    if (CPed_HasFirearm_004F89A0(self) != 0) {
        obstructed = ColLine_t_HitAll_00434A8C(&line, 0x7000, 1, 1, 0, 0);
        SortQueryResults_004DD7E0();
        if (self->classFlags == kClassPlayer
            && ((((CPlayer*)self)->playerFlags & 1) != 0 || (self->pedFlags & kPedAimingZoomed) != 0)) {
            CPed_SetPedFlag_004F95C0(self, kPedAimNotAtPed, 1);
        }

        // The nearest hit decides; peds that are dead or falling (body states 27 to 2F) do not count.
        uint32_t count = g_QueryResultCount_0070526C;
        for (uint32_t i = 0; i < count; i++) {
            const ColResult_t* result = g_QueryResults_00705268[i];
            obstructed = 1;
            if (result->hitKind != 8) {
                break;
            }
            CEntity* entity = result->entity;
            if ((entity->classFlags & kClassPedBits) == kClassPedBits) {
                if (entity->health <= 0.0f || IsValue150InRange_007C1630(((CPed*)entity)->m_pBodyAnim) != 0) {
                    obstructed = 0;
                    continue;
                }
                self->flags308 |= kAimHitsPed;
                CPed_SetPedFlag_004F95C0(self, kPedAimNotAtPed, 0);
            } else if ((entity->classFlags & 0x60001) == 0x60001) {
                self->flags308 |= kAimHitsClass60001;
                CPed_SetPedFlag_004F95C0(self, kPedAimNotAtPed, 0);
            }
            break;
        }
    } else {
        obstructed = ColLine_t_TestAll_004D63A0(&line, 0x43210, 1, 0, 0, 0);
    }
    CPed_SetPedFlag_004F95C0(self, kPedAimObstructed, obstructed);
    PopIgnoreEntity_004D1030();
}

// Shows a hit zone at the size the aim spread gives it. The debug drawing is compiled out.
static void DrawHitZone(ColSphere_t* sphere)
{
    float radius = sphere->radius;
    SetRadius(sphere, (float)((double)CPlayer_GetAimSpread_00599DE0(g_Player_00789490) * radius));
    EmptyFunction_004DD890(0xFF, 0xFF, 0xFF, 2);
}

// Draws the ped with its held item and head. With a jitter effect the effect is drawn instead; it
// sets `active` and draws the ped through this function again, which then takes the normal way.
// Also notes for the target marker whether the ped is the player's target.
// @fn 0x004FCA60 void(ecx)
extern "C" void CPed_Render_004FCA60(CPed* self)
{
    if (self->jitterEffect != nullptr && !self->jitterEffect->active) {
        JitterEffect_t_Render_005F7F20(self->jitterEffect);
        return;
    }

    uint8_t* typeData = (uint8_t*)self->typeData;
    if (AT(uint32_t, typeData, 0x13EC) > 1) {  // several skin textures
        Atomic_t* atomic = Clump_t_GetFirstAtomic_005BBFE0((Clump_t*)self->clump);
        Material_t* material = MaterialList_t_GetMaterial_005C2E30((MaterialList_t*)atomic->geometry, 0);
        uint32_t variant = (uint32_t)self->textureVariant;
        void** textures = &AT(void*, self->typeData, 0x13DC);
        material->texture = textures[variant < 4 ? variant : 0];
    }
    if ((self->pedFlags & 0x400000) != 0) {
        return;
    }

    if (self->classFlags != kClassPlayer) {
        AimEntityLight_005C1AF0(50.0f);
    }
    CCharacter_Render_004F6CB0(self);

    CPlayer* player = g_Player_00789490;
    if (player->target == self && (player->playerFlags & 1) != 0 && player->lockMode != 1) {
        if (CPed_IsCrouching_00430B41(player) != 0) {
            g_Marker_00758724 = 1;
            if (self != player->executionTarget) {
                g_Marker_00758724 = 0;
            }
        } else {
            g_Marker_00758724 = 0;
        }
        g_Marker_00758725 = 0;
        g_Marker_00758714 = 1;
        g_MarkerTarget_00758708 = self;
    }
    Vec4 aimPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    if (CPlayer_GetAimPosition_005A5E50(player, &aimPosition) != 0
        && (g_Player_00789490->target == nullptr || (g_Player_00789490->pedFlags & kPedAimObstructed) != 0)) {
        g_Marker_00758714 = 1;
        g_Marker_00758724 = 0;
        g_Marker_00758725 = 1;
    }

    if ((self->flags & 0x800) == 0) {
        bool showItem = true;
        CEntity* item = CCharacter_GetCurrentInventoryItem_00421A6F(self);
        if (item != nullptr && String_t_Equals_005FDA80((String_t*)&item->name, "fists")) {
            showItem = false;
        }
        if (self->fadeController != nullptr
            && EntityFadeController_GetAlpha_005841A0(self->fadeController) < 1.0f) {
            showItem = false;
        }
        if (item != nullptr && showItem) {
            bool opaque = (uint8_t)self->fadeAlpha >= 0x80 && (uint8_t)item->fadeAlpha >= 0x80;
            if (self->classFlags == kClassPlayer && g_ActiveCheats_0076BE40 == 0x20
                && ((CPlayer*)self)->bouquetReady) {
                // Cheat: the player carries flowers instead.
                Bouquet_t* bouquet = (Bouquet_t*)((CPlayer*)self)->bouquetItems;
                item = (CEntity*)Bouquet_t_GetItemForEntity_00596C10(bouquet, item);
            }
            Clump_t_ShowAllAtomics_005BBFA0((Clump_t*)item->clump);
            item->fadeAlpha = (uint8_t)self->fadeAlpha;
            if (opaque) {
                CallThis<void>(VFUNC(item, 0x30), item);  // Render
            } else {
                AddTransparentEntity_00402FB6(item);
            }
            CEntity_RenderReflection_00433BA7(item);
        }

        if (self->head != nullptr) {
            AimEntityLight_005C1AF0(-10.0f);
            self->head->fadeAlpha = (uint8_t)self->fadeAlpha;
            *(Vec4*)&self->head->ambientColour = *(Vec4*)&self->ambientColour;
            CallThis<void>(VFUNC(self->head, 0x30), self->head);  // Render
        }
    }

    if (self->classFlags != kClassPlayer && g_DrawHitZones_0076E5CC != 0 && (self->flags & 0x11) != 0) {
        for (int32_t zone = 0; zone < 10; zone++) {
            if (self->hitZones[zone] != nullptr) {
                MoveZoneToBone(self, zone);
                ColSphere_t* sphere = (ColSphere_t*)self->hitZones[zone];
                float radius = sphere->radius;
                DrawHitZone(sphere);
                SetRadius(sphere, radius);
            }
        }
        if (self->head != nullptr) {
            ColSphere_t mouth = {};
            CPedHead_GetMouthSphere_005230B0(self->head, &mouth);
            DrawHitZone(&mouth);
        }
    }
}

// Attack on a ped that is down or dying, or with attackObjects on an object whose type data has
// flag 80. Tests what the held weapon would hit and picks the attack: 1 for a victim in body state
// 2A or 2B, otherwise 2 or 3 (3 is the player's), 4 when something of class 60001 blocks the aim.
// With startAttack the attack is started (virtual 1CC) and its result returned, else 1 is.
// @fn 0x004FDC50 eax(ecx,s0,s1)
extern "C" int32_t CPed_TryGroundAttack_004FDC50(CPed* self, int32_t attackObjects, int32_t startAttack)
{
    // While the torso is attacking already it may go on; else the ped must be free to act.
    bool busyAttacking = false;
    switch (self->m_pTorsoAnim->m_state) {
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 0x15:
    case 0x16:
    case 0x17:
        busyAttacking = true;
        break;
    }
    if (!busyAttacking) {
        int32_t bodyState = self->m_pBodyAnim->currentState;
        if (bodyState != 0x1D && bodyState != 0x1E
            && CallThis<int32_t>(VFUNC(self, 0x1D8), self, (int32_t)1, (int32_t)1) == 0) {
            return 0;
        }
    }
    if (self->pedState == 6 || self->pedState == 5) {
        return 0;
    }
    int32_t torsoState = self->m_pTorsoAnim->m_state;
    if (torsoState == 1 || torsoState == 2) {
        return 0;
    }

    CWeaponCollectable* item = (CWeaponCollectable*)CCharacter_GetCurrentInventoryItem_00421A6F(self);
    bool holdsWeapon = item != nullptr && (item->classFlags & kClassWeapon) == kClassWeapon;
    int32_t attack = 0;

    if (attackObjects == 0 && (self->pedFlags & kPedAimObstructed) != 0) {
        if ((self->flags308 & kAimHitsClass60001) == 0) {
            return 0;
        }
        if (holdsWeapon) {
            CWeapon_SetDirection_00603560((CWeapon*)item->thirdShot, Row(LocalMatrix(self), 2));
        }
        attack = 4;
    } else {
        if (attackObjects == 0 && CPed_HasFirearm_004F89A0(self) != 0) {
            return 0;
        }
        CWeapon* weapon = holdsWeapon ? (CWeapon*)item->secondaryShot : nullptr;
        if (weapon != nullptr) {
            if (attackObjects == 0) {
                if ((self->flags308 & kAttackTarget) != 0) {
                    CPed* target = ((CAutoPed*)self)->target;
                    if (target != nullptr && CPedBodyAnim_t_IsFallenOrDying_00427261(target->m_pBodyAnim) == 0) {
                        return 0;
                    }
                } else if (self->classFlags != kClassPlayer && (self->pedFlags & kPedIgnoresPlayer) == 0
                           && CPedBodyAnim_t_IsFallenOrDying_00427261(g_Player_00789490->m_pBodyAnim) == 0) {
                    return 0;
                }
            }

            CWeaponCollectable_AttackAtPosition_00529360(item, 1);
            CEntity* hit = (CEntity*)weapon->testHitEntity;
            if (hit != nullptr && attackObjects != 0) {
                if ((AT(uint8_t, hit->typeData, 0xB0) & 0x80) != 0
                    && (hit->physics == nullptr || Collision(hit)->useBoxTest == 0)) {
                    attack = 2;
                }
            } else if (hit != nullptr && (hit->classFlags & kClassPedBits) == kClassPedBits) {
                CPed* victim = (CPed*)hit;
                if (self->classFlags == kClassPlayer && victim->health <= 0.0f) {
                    if ((((CPlayer*)self)->playerFlags & 0x20000) != 0) {
                        return 0;
                    }
                    if (CPed_IsHoldingThrowable_004F8A20(self) != 0) {
                        return 0;
                    }
                }
                if (CPedBodyAnim_t_IsFallenOrDying_00427261(victim->m_pBodyAnim) != 0) {
                    const CPedBodyAnim_t* body = victim->m_pBodyAnim;
                    if ((self->classFlags == kClassPlayer || (self->flags308 & kAttackTarget) != 0)
                        && victim->tranqHits == 0
                        && (body->currentState == 0x2A
                            || (body->currentState == 0x2B && body->animIds[0x2B] != 0x5B4))) {
                        attack = 1;
                    } else if (self->classFlags == kClassPlayer) {
                        attack = 3;
                    } else {
                        attack = RandomIntInRange_0057DBB0(0, 1) + 2;
                    }
                }
            }
        }
    }

    if (attack != 0) {
        if (startAttack == 0) {
            return 1;
        }
        return CallThis<int32_t>(VFUNC(self, 0x1CC), self, attack);
    }

    // Nothing to hit: 1 only for a ped whose opponent is the player, while the player is down.
    if (self->classFlags == kClassPlayer || (self->pedFlags & kPedIgnoresPlayer) != 0) {
        return 0;
    }
    return CPedBodyAnim_t_IsFallenOrDying_00427261(g_Player_00789490->m_pBodyAnim) != 0;
}

// Tests whether the ped can stand at the matrix: its collision spheres touch nothing but dead
// peds, nothing is between its place now and there, and there is ground below it.
// @fn 0x0041F061 eax(ecx,s0)
extern "C" int32_t CPed_TestMatrixFits_0041F061(CPed* self, Matrix* matrix)
{
    if (Collision(self)->disabled) {
        return 1;
    }

    Matrix* oldMatrix = Collision(self)->matrix;
    CColData_SetMatrix_004D0DF0(Collision(self), matrix);
    CColData_UpdateFromMatrix_004D1FE0(Collision(self));
    ClearSphereContacts_004DB490();
    MarkIgnoreEntity_004D1040(self);
    int32_t touches;
    if (self->classFlags != kClassPlayer && self->health <= 0.0f) {
        ColArchetype_t* shapes = Collision(self)->instance;
        touches = ColSphereList_t_Collide_004DCB40(shapes->spheres, 0x3210, shapes->boundSphere);
    } else {
        ColArchetype_t* shapes = Collision(self)->instance;
        touches = ColSphereList_t_Collide_004DCB40(shapes->spheres, 0x3000, shapes->boundSphere);
        if (touches == 0 && (self->classFlags & kClassPlayer) == kClassPlayer) {
            touches = CCharColData_CheckStandingRoom_004D29C0((CCharColData*)self->collisionObject);
        }
    }
    PopIgnoreEntity_004D1030();
    CColData_SetMatrix_004D0DF0(Collision(self), oldMatrix);
    CColData_UpdateFromMatrix_004D1FE0(Collision(self));

    if (touches != 0) {
        uint32_t i = 0;
        while (i < GetSphereContactCount_00434A82()) {
            const ColResult_t* contact = g_SphereContacts_00705140[i];
            if (contact == nullptr || contact->hitKind != 8
                || (contact->entity->classFlags & kClassPedBits) != kClassPedBits
                || !(contact->entity->health <= 0.0001f)) {
                break;
            }
            i++;
        }
        if (i < GetSphereContactCount_00434A82()) {
            return 0;
        }
    }

    // From the old place to the new one, 1.2 m above the ground.
    Vec4* position = Row(matrix, 3);
    Vec4 from = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 to = {0.0f, 0.0f, 0.0f, 0.0f};
    const Vec4 chestHeight = {0.0f, 1.2f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&from, Row(oldMatrix, 3), &chestHeight);
    Vec3_Add_0060D800(&to, position, &chestHeight);
    ColLine_t line;  // the lengths stay unset until UpdateDirection
    AT(Vec4, &line, 0x20) = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, &line, 0x30) = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, &line, 0x00) = from;
    AT(Vec4, &line, 0x10) = to;
    ColLine_t_UpdateDirection_00414CD0(&line);
    if (line.Length < 0.00001f) {
        return 1;
    }
    if (ColLine_t_TestLineClear_004D6730(&line, 0xFFFFFFFE) != 0) {
        return 0;
    }
    if ((self->pedFlags & 8) != 0) {
        return 1;
    }

    // Ground below: from 0.7 m above to 0.7 m under the new position.
    Vec4 above = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 below = {0.0f, 0.0f, 0.0f, 0.0f};
    const Vec4 up = {0.0f, 0.7f, 0.0f, 0.0f};
    const Vec4 down = {0.0f, -0.7f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&above, position, &up);
    Vec3_Add_0060D800(&below, position, &down);
    ColLine_t groundLine;
    CopyStruct48_00494630(&line, ColLine_t_ColLine_t_00415CF0(&groundLine, &above, &below));
    return ColLine_t_TestLineClear_004D6730(&line, 0xFBFFFFFE) != 0;
}

static inline float FrameTimeAboveZero()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

// Advances the blend between blendFromMatrix and blendToMatrix: forwards while it is active, else
// back to the start. At either end the collision, physics and heading take over the new place.
// @fn 0x004FEEF0 void(ecx)
extern "C" void CPed_UpdateMatrixBlend_004FEEF0(CPed* self)
{
    if (self->matrixBlendActive == 0 && !(self->matrixBlend > 0.0f)) {
        return;
    }

    bool finished = false;
    bool backAtStart = false;
    if (self->matrixBlendActive != 0) {
        if (self->matrixBlend < 1.0f) {
            float blend = (float)((double)FrameTimeAboveZero() / self->blendTime + self->matrixBlend);
            self->matrixBlend = blend;
            if (blend >= 1.0f) {
                self->matrixBlend = 1.0f;
                Matrix_t_operatorAssign_004ADEE0(LocalMatrix(self), self->blendToMatrix);
                if (Collision(self)->matrix != self->blendToMatrix && !Collision(self)->disabled) {
                    return;
                }
                finished = true;
            }
        }
    } else {
        float blend = (float)(self->matrixBlend - (double)FrameTimeAboveZero() / self->blendTime);
        self->matrixBlend = blend;
        if (blend <= 0.0f) {
            self->matrixBlend = 0.0f;
            *Row(LocalMatrix(self), 3) = *Row(self->blendFromMatrix, 3);
            finished = true;
            backAtStart = true;
        } else {
            CPedBodyAnim_t_SetHoldTimer_00489CE0(self->m_pBodyAnim, 1.0f);
        }
    }

    if (finished) {
        CColData_SetMatrix_004D0DF0(Collision(self), LocalMatrix(self));
        if (!Collision(self)->disabled) {
            CColData_UpdateFromMatrix_004D1FE0(Collision(self));
            CallThis<void>(VFUNC(self->physics, 0x28), self->physics);
            CColData_SavePreviousPosition_004D2FB0(Collision(self));
            if (backAtStart && !Collision(self)->disabled) {
                Collision(self)->useBoxTest = 0;
                CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);
            }
        }
        CPedBodyAnim_t_SetHoldTimer_00489CE0(self->m_pBodyAnim, 0.0f);
        self->matrixBlend = 0.0f;
        self->matrixBlendActive = 0;
        CPed_SetHeadingFromMatrix_004FAF20(self, nullptr);
        return;
    }

    // Ease in and out: 0 to 1 along half a cosine wave.
    float degrees = (float)(self->matrixBlend * 180.0);
    degrees = (float)floor(degrees);
    float t = (float)((1.0 - SinF_0057DB80((int32_t)degrees + 90)) * 0.5);
    if (self->matrixBlendActive != 0) {
        QuatBlend_GetMatrix_004F7490(&self->blendFrom, LocalMatrix(self), t);
    }

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, Row(self->blendToMatrix, 3), Row(self->blendFromMatrix, 3));
    float distance = Vec3_Length_0060DA40(&direction);
    if (distance > 0.0f) {
        Vec3DivideScalar_0043DB80(&direction, distance);
    }
    Vec4 part = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&part, &direction, t);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &part, distance);
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&position, Row(self->blendFromMatrix, 3), &offset);
    *Row(LocalMatrix(self), 3) = position;
}

// Gives the ped a copy of its matrix for collision and physics, so that the drawn body can leave
// it. Only done when there is ground below the head; `hold` also sets flag 100 and clears +444 and
// +450. A ped whose collision is off only gets the flags.
// @fn 0x004FF370 void(ecx,s0)
extern "C" void CPed_StartSeparateCollisionMatrix_004FF370(CPed* self, int32_t hold)
{
    if ((self->pedFlags & kPedSeparateCollision) != 0) {
        if (hold != 0 && (self->pedFlags & kPedSeparateCollisionHeld) == 0) {
            CPed_SetPedFlag_004F95C0(self, kPedSeparateCollisionHeld, 1);
            AT(int32_t, self, 0x450) = 0;
            AT(int32_t, self, 0x444) = 0;
        }
        return;
    }

    CPed_EndMatrixBlend_004FF260(self, 1);
    if (self->collisionMatrix == nullptr) {
        Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
        if (matrix != nullptr) {
            *matrix = {};
            matrix->m[3][3] = 1.0f;
        }
        Matrix_SetIdentity_0057E390(matrix);
        self->collisionMatrix = matrix;
        Matrix_SetIdentity_0057E390(matrix);
    }
    Matrix_t_operatorAssign_004ADEE0(self->collisionMatrix, LocalMatrix(self));
    if (hold != 0) {
        AT(int32_t, self, 0x450) = 0;
        AT(int32_t, self, 0x444) = 0;
    }

    if (Collision(self)->disabled || AiGoal_t_GetType_0046BAC0(Collision(self)) != 0) {
        if (hold != 0) {
            CPed_SetPedFlag_004F95C0(self, kPedSeparateCollision, 1);
            CPed_SetPedFlag_004F95C0(self, kPedSeparateCollisionHeld, 1);
        }
        return;
    }
    if (self->head == nullptr || self->head->hidden != 0) {
        return;
    }

    // From just in front of the head to 1.5 m below the ped's position.
    Vec4 start = *Row(GetSyncedMatrix_0044FB40(CPed_GetBoneNode_004F7E00(self, kBoneHead)), 3);
    Vec4 forward;
    Vec3AddAssign_00414C40(&start, VectorScale_00430900(&forward, Row(LocalMatrix(self), 2), 0.1f));
    ColResult_t unusedResult;
    ColResult_t_Constructor_004DEB10(&unusedResult);
    Vec4 end = start;
    end.y = (float)(Row(LocalMatrix(self), 3)->y - 1.5);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);

    MarkIgnoreEntity_004D1040(self);
    if (ColLine_t_TestLineClear_004D6730(&line, 0xFBFFFFFE) != 0) {
        CColData_SetMatrix_004D0DF0(Collision(self), self->collisionMatrix);
        ((CCharacterPhysics*)self->physics)->entityMatrix = self->collisionMatrix;
        CallThis<void>(VFUNC(self->physics, 0x44), self->physics);
        CPed_SetPedFlag_004F95C0(self, kPedSeparateCollision, 1);
        Vec4_t_Set_00414BF0(&AT(Vec4, self, 0x42C), Row(self->collisionMatrix, 3));
        if (hold != 0) {
            CPed_SetPedFlag_004F95C0(self, kPedSeparateCollisionHeld, 1);
        }
        CallThis<void>(VFUNC(self->physics, 0x3C), self->physics);
    }
    PopIgnoreEntity_004D1030();
}
