// CPed: the constructor, and tilting the model to the slope of the ground while it lies or walks there.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CHeadDriver.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedAimTwist_t.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedPushback_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HierarchyBone_t.h"
#include "mh2/classes/HierarchyKey_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/HitZone_t.h"
#include "mh2/classes/String_t.h"

struct HitZoneBone {
    int32_t boneId;
    float radius;
};

extern "C" {
extern uint8_t vt_CPed_0065EBBC[];
extern uint8_t vt_CHeadDriver_0065EAB0[];
extern int32_t g_GameState_006D3834;  // 1 while playing
extern Quat g_IdentityQuatX_0076CAA0;
extern HitZoneBone g_HitZoneBones_006992D0[10];
extern int32_t g_HolsterBones_00699320[];  // six bone ids, one per inventory slot
extern FixedPool_t g_FramePool_00788BC4;

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
// @abi 0x004308D0 eax(s0,s1,s2)
void* VectorAdd_004308D0(void* out, const void* a, const void* b);
// @abi 0x00489120 st0(s0)
float Sign_00489120(float x);
// @abi 0x004D0DA0 st0(s0,s1)
float Float_Max_004D0DA0(float a, float b);
// @abi 0x00489140 st0(s0,s1)
float FloatMin_00489140(float a, float b);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(void* self, const void* other);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const void* axis, float angle);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x00401040 st0()
float RandomFloat_00401040();
// @abi 0x0057DBB0 eax(s0,s1)
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);

// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00494630 eax(ecx,s0)
ColLine_t* CopyStruct48_00494630(ColLine_t* self, const ColLine_t* other);
// @abi 0x004D1040 void(s0)
void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004D1030 void()
void PopIgnoreEntity_004D1030();
// @abi 0x004D6490 eax(ecx,s0,s1,s2,s3,s4,s5,s6:b)
int32_t ColLine_t_FindClosestHitEx_004D6490(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                            ColResult_t* result, float* distance, int32_t boundsOnly,
                                            uint8_t filterByMaterial);
// Angle in degrees of the slope through three ground points.
// @abi 0x004FF7D0 st0(ecx,s0,s1,s2)
float CPed_CalcSlopeAngle_004FF7D0(CPed* self, const Vec4* from, const Vec4* centre, const Vec4* to);

// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// Reads the word at 2C; shared with other classes, here it is CColData::useBoxTest.
// @abi 0x0046BAC0 eax(ecx)
word_t AiGoal_t_GetType_0046BAC0(void* self);
// @abi 0x004E60D0 void(ecx)
void CEntity_SetDynamic_004E60D0(CEntity* self);
// @abi 0x00427261 eax(ecx)
int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(CPedBodyAnim_t* self);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x005811B0 eax(ecx,s0)
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
// @abi 0x005C0900 eax(ecx)
Frame_t* Frame_t_Construct_005C0900(Frame_t* self);
// @abi 0x005BC110 eax(ecx)
Clump_t* Clump_t_Clone_005BC110(Clump_t* self);
// @abi 0x005BB840 eax(ecx,s0)
HierarchyKey_t* Hierarchy_t_FindBoneKey_005BB840(Clump_t* clump, int32_t boneId);
// @abi 0x005BBA00 void(ecx,s0,s1)
void Hierarchy_t_AttachFrameToBone_005BBA00(Clump_t* clump, Frame_t* frame, int32_t boneId);
// @abi 0x004ADEA0 void(ecx,s0:b)
void Sub_004ADEA0(Hierarchy_t* self, uint8_t a1);
// @abi 0x004E39A0 void(ecx,s0,s1)
void BuildSkinBoneBoxesThunk_004E39A0(CEntity* self, Clump_t* clump, void* clumpData);

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FDD60 eax(ecx,s0)
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0053CD70 eax(s0,s1,s2)
String_t* MakeRandomNumberedName_0053CD70(String_t* out, const String_t* name, int32_t count);

// @abi 0x00410435 eax(s0)
void* FindTypeData_00410435(const char* name);
// @abi 0x004E12A0 eax(s0)
CEntity* CreateEntity_004E12A0(void* typeData);
// @abi 0x004E4D70 void(ecx)
void CEntity_AddToCollectableList_004E4D70(CEntity* self);
// @abi 0x00522E00 void(ecx,s0)
void CPedHead_SetOwnerPed_00522E00(CPedHead* self, CPed* owner);
// @abi 0x004F61D0 eax(ecx,s0)
CCharacter* CCharacter_Ctor_004F61D0(CCharacter* self, void* typeData);
// @abi 0x00518360 eax(ecx)
CObstacleProbe_t* CObstacleProbe_t_Ctor_00518360(CObstacleProbe_t* self);
// @abi 0x005180F0 void(ecx,s0)
void CObstacleProbe_t_SetPed_005180F0(CObstacleProbe_t* self, CPed* ped);
// @abi 0x005184C0 void(ecx)
void CObstacleProbe_t_CreateShapes_005184C0(CObstacleProbe_t* self);
// @abi 0x005014C0 void(ecx,s0)
void CPed_CreateCollisionShapes_005014C0(CPed* self, void* oldShape);
// @abi 0x0048F040 eax(ecx,s0)
CPedBodyAnim_t* CPedBodyAnim_t_CPedBodyAnim_t_0048F040(CPedBodyAnim_t* self, CPed* ped);
// @abi 0x004933B0 eax(ecx,s0)
CPedTorsoAnim_t* CPedTorsoAnim_t_Init_004933B0(CPedTorsoAnim_t* self, CPed* ped);
// @abi 0x0041F300 eax(ecx,s0)
int32_t CPedTorsoAnim_t_RequestDefault_0041F300(CPedTorsoAnim_t* self, int32_t skipBlend);
// @abi 0x004BE460 void(s0)
void HandleInit_004BE460(uint32_t* handle);
// @abi 0x00494160 eax(ecx)
void* CCompDriver_CCompDriver_00494160(CCompDriver* self);
// @abi 0x00448BE0 void(ecx,s0,s1,s2)
void CHeadDriver_Init_00448BE0(CHeadDriver* self, int32_t boneId, CPed* ped, void* owner);
// @abi 0x004F8500 void(ecx)
void CPed_ResetPedState_004F8500(CPed* self);
// @abi 0x00513350 eax(ecx,s0)
CPedAimTwist_t* CPedAimTwist_t_Ctor_00513350(CPedAimTwist_t* self, CPed* ped);
// @abi 0x00513F20 eax(ecx,s0)
CPedPushback_t* CPedPushback_t_Ctor_00513F20(CPedPushback_t* self, CPed* ped);
}

static const float kNoHit = 3.4028234663852886e+38f;
static const uint32_t kGroundMask = 0xFBFFFFFE;
static const uint32_t kPedUsesCollisionMatrix = 0x80;
static const uint32_t kClassPlayer = 0x20F;
static const int32_t kNumHitZones = 10;
static const int32_t kNumHolsters = 6;

static inline Frame_t* RootFrame(CPed* self)
{
    return ((Clump_t*)self->clump)->rootFrame;
}

// Row of a matrix: 0 right, 2 forward, 3 position.
static inline Vec4* Row(Matrix* matrix, int row)
{
    return (Vec4*)matrix->m[row];
}

static inline Vec4* RootPosition(CPed* self)
{
    return Row(&RootFrame(self)->local, 3);
}

// Vertical line from `above` over to `below` under the point (heights relative to it).
static inline ColLine_t* MakeVerticalLine(ColLine_t* line, const Vec4* point, float above, float below)
{
    Vec4 up = {0.0f, above, 0.0f, 0.0f};
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, point, &up);
    Vec4 down = {0.0f, below, 0.0f, 0.0f};
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, point, &down);
    return ColLine_t_ColLine_t_00415CF0(line, &start, &end);
}

// The caller pops the ignored ped again.
static inline void ProbeGround(CPed* self, ColLine_t* line, ColResult_t* result)
{
    float distance = kNoHit;
    MarkIgnoreEntity_004D1040(self);
    ColLine_t_FindClosestHitEx_004D6490(line, kGroundMask, 1, 0, result, &distance, 0, 0);
}

// out = the root's position plus (or minus) a scaled direction
static inline void PointBeside(CPed* self, Vec4* out, const Vec4* direction, float scale, bool add)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, direction, scale);
    *out = {0.0f, 0.0f, 0.0f, 0.0f};
    if (add) {
        Vec3_Add_0060D800(out, RootPosition(self), &offset);
    } else {
        Vec3_Sub_0060D830(out, RootPosition(self), &offset);
    }
}

// Probes the ground under the ped, at two points along its body (0.8 out on the side where bone 1001 is, 1.2 out
// on the opposite side) and at two points left and right of it, and stores the pitch (43C) and roll (448) of the ground in degrees.
// @fn 0x004FFA90 void(ecx)
extern "C" void CPed_CalcGroundSlope_004FFA90(CPed* self)
{
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 nearPoint;
    Vec4 farPoint;
    AT(float, self, 0x43C) = 0.0f;
    AT(float, self, 0x448) = 0.0f;

    ColLine_t line;
    MakeVerticalLine(&line, RootPosition(self), 1.0f, -1.5f);
    ProbeGround(self, &line, &result);
    PopIgnoreEntity_004D1030();
    if (result.hitShape) {
        centre = *(Vec4*)&result.point;
    }

    // does the body lie forwards or backwards of the root?
    Frame_t* root = RootFrame(self);
    Frame_t* bone = CPed_GetBoneNode_004F7E00(self, 0x3E9);
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    Vec4 toBone = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toBone, Row(&bone->world, 3), Row(&root->local, 3));
    toBone.y = 0.0f;
    bool bodyInFront = Vec3_Dot_0060D8E0(&toBone, Row(&RootFrame(self)->local, 2)) > 0.0f;
    PointBeside(self, &nearPoint, Row(&RootFrame(self)->local, 2), 0.8f, bodyInFront);
    PointBeside(self, &farPoint, Row(&RootFrame(self)->local, 2), 1.2f, !bodyInFront);

    ColLine_t newLine;
    line = *MakeVerticalLine(&newLine, &nearPoint, 1.0f, -1.5f);
    ProbeGround(self, &line, &result);
    PopIgnoreEntity_004D1030();
    if (result.hitShape) {
        nearPoint = *(Vec4*)&result.point;
        CopyStruct48_00494630(&line, MakeVerticalLine(&newLine, &farPoint, 1.5f, -1.5f));
        ProbeGround(self, &line, &result);
        if (result.hitShape) {
            farPoint = *(Vec4*)&result.point;
            float slope = CPed_CalcSlopeAngle_004FF7D0(self, &farPoint, &centre, &nearPoint);
            AT(float, self, 0x43C) = slope;
            if (!bodyInFront) {
                AT(float, self, 0x43C) = -slope;
            }
        }
        PopIgnoreEntity_004D1030();
    }

    Vec4 rightPoint;
    Vec4 leftPoint;
    PointBeside(self, &rightPoint, Row(((CColData*)self->collisionObject)->matrix, 0), 0.3f, true);
    PointBeside(self, &leftPoint, Row(((CColData*)self->collisionObject)->matrix, 0), 0.3f, false);
    ColLine_t rightLine;
    MakeVerticalLine(&rightLine, &rightPoint, 2.0f, -2.0f);
    ColLine_t leftLine;
    MakeVerticalLine(&leftLine, &leftPoint, 2.0f, -2.0f);
    ProbeGround(self, &rightLine, &result);
    PopIgnoreEntity_004D1030();
    AT(float, self, 0x448) = 0.0f;
    if (result.hitShape) {
        rightPoint = *(Vec4*)&result.point;
        ProbeGround(self, &leftLine, &result);
        if (result.hitShape) {
            leftPoint = *(Vec4*)&result.point;
            AT(float, self, 0x448) = CPed_CalcSlopeAngle_004FF7D0(self, &rightPoint, &centre, &leftPoint);
        }
        PopIgnoreEntity_004D1030();
    }
}

// Remembers which way the model tilts (`direction`: 0 not yet, 1 increasing, -1 decreasing). While the wanted angle
// moves against that direction by 10 degrees or less it is held at the current one, against jitter.
static inline void HoldTiltDirection(float* wanted, float current, int32_t* direction, float delta)
{
    if (*direction == 0) {
        *direction = (int32_t)Sign_00489120(delta);
    } else if (*direction == 1) {
        if (delta < -10.0f) {
            *direction = -1;
        } else if (delta < 0.0f) {
            *wanted = current;
        }
    } else if (*direction == -1) {
        if (delta > 10.0f) {
            *direction = 1;
        } else if (delta > 0.0f) {
            *wanted = current;
        }
    }
}

// Moves the current angle at most 5 degrees towards the wanted one.
static inline void StepTilt(float* current, float wanted)
{
    if (wanted < *current) {
        *current = Float_Max_004D0DA0(wanted, (float)(*current - 5.0));
    } else if (wanted > *current) {
        *current = FloatMin_00489140(wanted, (float)(*current + 5.0));
    }
}

static inline float AbsFloat(float x)
{
    return __builtin_fabsf(x);
}

// While the ped collides with its own matrix (lying, falling), moves the model by what that matrix moved
// since the last frame; then tilts the model smoothly to the ground. With `placeOnly` set the matrix is
// put at the body bone instead and the model is not tilted.
// @fn 0x0042B011 void(ecx,s0)
extern "C" void CPed_UpdateModelOffset_0042B011(CPed* self, int32_t placeOnly)
{
    if (g_GameState_006D3834 != 1) {
        return;
    }
    Frame_t* bone = CPed_GetBoneNode_004F7E00(self, 0x3E9);
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    Vec3 bonePosition = *(Vec3*)Row(&bone->world, 3);

    if (self->pedFlags & kPedUsesCollisionMatrix) {
        CColData* collision = (CColData*)self->collisionObject;
        bool noCollision = collision->disabled || AiGoal_t_GetType_0046BAC0(collision) != 0;
        if (placeOnly) {
            if (!noCollision) {
                self->collisionMatrix->m[3][0] = bonePosition.x;
                self->collisionMatrix->m[3][2] = bonePosition.z;
                AT(Vec4, self, 0x42C) = *Row(self->collisionMatrix, 3);
            }
        } else {
            ColResult_t unused;
            ColResult_t_Constructor_004DEB10(&unused);
            if (!noCollision && !(self->pedFlags & 0x4000000)) {
                Vec4 moved;
                Vec3Sub_00415CA0(&moved, Row(self->collisionMatrix, 3), &AT(Vec4, self, 0x42C));
                CEntity_SetDynamic_004E60D0(self);
                if (Vec3_Length_0060DA40(&moved) > 9.999999747378752e-06f) {
                    Vec4 position;
                    VectorAdd_004308D0(&position, RootPosition(self), &moved);
                    *RootPosition(self) = position;
                }
            }
        }
    }

    bool nearGround = false;
    if (self->pedFlags & 0x100) {
        float height = AbsFloat(bonePosition.y - RootPosition(self)->y);
        nearGround = !(height > 1.0f) || AT(int32_t, self, 0x444) != 0;
    }
    if (nearGround) {
        CPed_CalcGroundSlope_004FFA90(self);
    } else if (self->health > 9.999999747378752e-05 && !CPedBodyAnim_t_IsFallenOrDying_00427261(self->m_pBodyAnim)) {
        AT(float, self, 0x43C) = 0.0f;
        AT(float, self, 0x448) = 0.0f;
    }

    if (placeOnly || self->carryPartner || !self->collisionMatrix) {
        return;
    }
    Matrix* collisionMatrix = self->collisionMatrix;
    float* wantedPitch = &AT(float, self, 0x43C);
    float* pitch = &AT(float, self, 0x440);
    float* wantedRoll = &AT(float, self, 0x448);
    float* roll = &AT(float, self, 0x44C);
    const double kFlat = 9.999999747378752e-05;
    if (!(AbsFloat(*wantedPitch) > kFlat) && !(AbsFloat(*wantedRoll) > kFlat) &&
        !(AbsFloat(*pitch - *wantedPitch) > kFlat) && !(AbsFloat(*roll - *wantedRoll) > kFlat)) {
        return;
    }

    if (self->pedFlags & kPedUsesCollisionMatrix) {
        float pitchDelta = *wantedPitch - *pitch;
        float rollDelta = *wantedRoll - *roll;
        HoldTiltDirection(wantedPitch, *pitch, &AT(int32_t, self, 0x444), pitchDelta);
        HoldTiltDirection(wantedRoll, *roll, &AT(int32_t, self, 0x450), rollDelta);
    }
    StepTilt(pitch, *wantedPitch);
    StepTilt(roll, *wantedRoll);

    // take over the collision matrix's rotation, tilted, but keep the model's position
    Vec4 position = *RootPosition(self);
    Matrix_t_operatorAssign_004ADEE0(&RootFrame(self)->local, collisionMatrix);
    Vec4 right = {1.0f, 0.0f, 0.0f, 0.0f};
    Matrix_Rotate_0057F6A0(&RootFrame(self)->local, &right, -*pitch);
    Vec4 forward = {0.0f, 0.0f, 1.0f, 0.0f};
    Matrix_Rotate_0057F6A0(&RootFrame(self)->local, &forward, -*roll);
    *RootPosition(self) = position;
}

// Clears the floats from offset `first` up to and including `last`.
static inline void ZeroFloats(void* object, int first, int last)
{
    for (int offset = first; offset <= last; offset += 4) {
        AT(float, object, offset) = 0.0f;
    }
}

static inline Matrix* NewMatrix()
{
    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (matrix) {
        ZeroFloats(matrix, 0x0, 0x38);
        matrix->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(matrix);  // also when there was no memory
    return matrix;
}

static inline Frame_t* NewFrame()
{
    Frame_t* frame = (Frame_t*)FixedPool_t_Alloc_005811B0(&g_FramePool_00788BC4, sizeof(Frame_t));
    return frame ? Frame_t_Construct_005C0900(frame) : nullptr;
}

// Array of one frame pointer per bone; asks for the impossible size FFFFFFFF on overflow, as new[] does.
static inline Frame_t** NewFrameArray(uint32_t count)
{
    uint64_t size = (uint64_t)count * sizeof(Frame_t*);
    return (Frame_t**)Mem_Alloc_00580ED0(size > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)size);
}

// Index of the hit zone that belongs to the bone, kNumHitZones when none does.
static inline int32_t FindHitZone(int32_t boneId)
{
    int32_t zone = 0;
    while (zone < kNumHitZones && g_HitZoneBones_006992D0[zone].boneId != boneId) {
        zone++;
    }
    return zone;
}

static inline bool IsHolsterBone(int32_t boneId)
{
    for (int32_t slot = 0; slot < kNumHolsters; slot++) {
        if (g_HolsterBones_00699320[slot] == boneId) {
            return true;
        }
    }
    return false;
}

// Other bones of the full model that need a frame of their own.
static inline bool NeedsFrame(int32_t boneId, uint32_t classFlags)
{
    switch (boneId) {
    case 0x3E8:
    case 0x3E9:
    case 0x3EB:
    case 0x400:
    case 0x410:
    case 0x421:
    case 0x436:
    case 0x446:
    case 0x447:
        return true;
    case 0x40F:
    case 0x445:
        return classFlags == kClassPlayer;
    default:
        return false;
    }
}

// The same for the low detail model.
static inline bool NeedsLowDetailFrame(int32_t boneId, uint32_t classFlags)
{
    switch (boneId) {
    case 0x3E9:
    case 0x410:
    case 0x446:
    case 0x415:
    case 0x433:
        return true;
    case 0x447:
        return classFlags == kClassPlayer;
    case 0x3FD:
        return classFlags != kClassPlayer;
    default:
        return false;
    }
}

// Sets every field to its start value.
static inline void ClearFields(CPed* self)
{
    AT(int32_t, self, 0x21C) = 0;
    AT(int32_t, self, 0x220) = 0;
    AT(uint8_t, self, 0x224) = 0;
    AT(uint8_t, self, 0x225) = 0;
    AT(int32_t, self, 0x228) = 0;
    AT(int32_t, self, 0x22C) = 0;
    AT(int32_t, self, 0x25C) = 0;
    AT(int32_t, self, 0x260) = 0;
    AT(float, self, 0x278) = -99999.0f;
    AT(float, self, 0x27C) = -99999.0f;
    AT(float, self, 0x280) = -99999.0f;
    AT(float, self, 0x284) = 0.0f;
    self->heading = 0.0f;
    AT(int32_t, self, 0x294) = 0;
    AT(int32_t, self, 0x298) = 0;
    self->deathTimer = 240.0f;
    AT(uint8_t, self, 0x29C) = 0;
    AT(uint8_t, self, 0x29D) = 0;
    self->lastAttacker = nullptr;
    self->scale314 = 0.0f;
    self->stateBeforeClimb = 0;
    AT(float, self, 0x318) = 0.0f;
    AT(uint8_t, self, 0x2A8) = 0;
    AT(float, self, 0x31C) = 0.0f;
    AT(uint8_t, self, 0x2A9) = 0;
    AT(float, self, 0x330) = 0.0f;
    AT(int32_t, self, 0x2AC) = 0;
    AT(float, self, 0x334) = 0.0f;
    self->lowDetailClump = nullptr;
    self->turnDelta = 0.0f;
    self->head = nullptr;
    self->headDriver = nullptr;
    self->m_pBodyAnim = nullptr;
    self->m_pTorsoAnim = nullptr;
    AT(int32_t, self, 0x2C4) = 0;
    AT(int32_t, self, 0x2D0) = 0;
    self->boneNodes = nullptr;
    self->lowDetailBoneNodes = nullptr;
    self->pedFlags = 0;
    self->flags308 = 0;
    self->useable = nullptr;
    self->grapplePartner = nullptr;
    AT(int32_t, self, 0x32C) = 0;
    self->carryPartner = nullptr;
    for (int i = 0; i < 4; i++) {
        self->moveVelocity[i] = 0.0f;
    }
    ZeroFloats(self, 0x354, 0x3A8);
    AT(int32_t, self, 0x3AC) = 0;
    self->moveStartTime = 0;
    AT(float, self, 0x3B8) = 0.0f;
    AT(int32_t, self, 0x3B4) = 0;
    self->matrixBlend = 0.0f;
    self->pedState = 0;
    self->moveMode = 0;
    self->prevMoveMode = 0;
    self->wantedSlot = 0;
    AT(int32_t, self, 0x3CC) = 0;
    self->matrixBlendActive = 0;
    AT(int32_t, self, 0x3D4) = 0;
    self->blendFrom = g_IdentityQuatX_0076CAA0;
    self->blendTo = g_IdentityQuatX_0076CAA0;
    AT(uint8_t, self, 0x408) = 0;
    AT(float, self, 0x400) = 0.0f;
    AT(float, self, 0x404) = 0.0f;
    self->blendFromMatrix = nullptr;
    self->tranqEndTime = 0.0f;
    self->blendToMatrix = nullptr;
    self->textureVariant = 0;
    AT(uint8_t, self, 0x418) = 2;
    self->tranqHits = 0;
    AT(int32_t, self, 0x420) = 0;
    AT(int32_t, self, 0x424) = 0;
    self->collisionMatrix = nullptr;
    ZeroFloats(self, 0x42C, 0x440);
    AT(int32_t, self, 0x444) = 0;
    AT(float, self, 0x448) = 0.0f;
    AT(float, self, 0x44C) = 0.0f;
    AT(int32_t, self, 0x450) = 0;
    AT(int32_t, self, 0x454) = 0;
    self->footprintIndex = 0;
    self->executionState = 0;
    ZeroFloats(self, 0x46C, 0x480);
    self->combatStanceTimer = 0.0f;
    AT(float, self, 0x48C) = 0.0f;
    self->moveX = 0.0f;
    self->moveY = 0.0f;
    ZeroFloats(self, 0x498, 0x4B4);
    self->turnAnimSpeed = 0.0f;
    ZeroFloats(self, 0x4BC, 0x4C4);
    AT(float, self, 0x678) = 0.0f;
    self->hardAttackHoldStart = 0.0f;
    ZeroFloats(self, 0x680, 0x688);
    AT(HierarchyKey_t*, self, 0x68C) = nullptr;
    AT(float, self, 0x694) = 0.0f;
    self->headSwapped = false;
    AT(int32_t, self, 0x69C) = 0;
    self->savedHead = nullptr;
    self->headSwappedByAll = false;
    AT(uint8_t, self, 0x6A8) = 0;
    AT(int32_t, self, 0x6AC) = 0x13;
    AT(int32_t, self, 0x690) = -1;
    AT(int16_t, self, 0x6A6) = -1;
    self->collisionShape = 0;
    AT(int32_t, self, 0x6F0) = 0;
    ZeroFloats(self, 0x6F4, 0x720);
    self->forcedStandAnim = 0;
    AT(uint8_t, self, 0x728) = 0;
    AT(uint8_t, self, 0x729) = 0;
    CObstacleProbe_t_Ctor_00518360(&self->obstacleProbe);
    self->lastProbeSwitch = 0;
    self->weaponFlagNote = 0;
    AT(uint8_t, self, 0xEFC) = 1;
    AT(int32_t, self, 0xF00) = 0;
    self->fallTime = 0.0f;
    self->aimTwist = nullptr;
    self->jitterEffect = nullptr;
    self->pushback = nullptr;
    AT(int32_t, self, 0xF14) = 0x81F;
    AT(int32_t, self, 0xF18) = 0;
    ZeroFloats(self, 0xF24, 0xF30);
    AT(int32_t, self, 0xF34) = 0;
}

// Creates the head entity named in the type data; with more than one to choose from, a random one.
static inline void CreateHead(CPed* self)
{
    CPedTypeData* typeData = (CPedTypeData*)self->typeData;
    if (typeData->headLen == 0 || typeData->head == nullptr) {
        self->head = nullptr;
        return;
    }
    const String_t* headName = (const String_t*)&typeData->head;
    String_t name;
    String_t_String_t_005FDA60(&name);
    if ((uint32_t)typeData->headSelection > 1) {
        String_t baseName;
        String_t_String_t_005FDE20(&baseName, headName);
        String_t numberedName;
        String_t_AssignString_005FDD40(
            &name, MakeRandomNumberedName_0053CD70(&numberedName, &baseName, typeData->headSelection));
        String_t_Dtor_005FDB40(&numberedName);
        String_t_Dtor_005FDB40(&baseName);
    } else {
        CStrId_t_SetString_005FDD60(&name, typeData->headLen != 0 ? typeData->head : nullptr);
    }
    CPedHead* head = (CPedHead*)CreateEntity_004E12A0(FindTypeData_00410435(name.text));
    self->head = head;
    CPedHead_SetOwnerPed_00522E00(head, self);
    CEntity_AddToCollectableList_004E4D70(self->head);
    String_t_Dtor_005FDB40(&name);
}

// Gives the bones the game asks for a frame, and creates the hit zones.
static inline void CreateBoneFrames(CPed* self)
{
    Clump_t* clump = (Clump_t*)self->clump;
    self->boneNodes = NewFrameArray((uint32_t)clump->hierarchy->numBones);
    AT(HierarchyKey_t*, self, 0x68C) = Hierarchy_t_FindBoneKey_005BB840((Clump_t*)self->clump, 0x447);
    for (int32_t zone = 0; zone < kNumHitZones; zone++) {
        self->hitZones[zone] = nullptr;
    }

    for (int32_t bone = 0; bone < ((Clump_t*)self->clump)->hierarchy->numBones; bone++) {
        ((Frame_t**)self->boneNodes)[bone] = nullptr;
        int32_t boneId = ((Clump_t*)self->clump)->hierarchy->bones[bone].id;
        int32_t zoneIndex = FindHitZone(boneId);
        if (zoneIndex < kNumHitZones) {
            HitZone_t* zone = (HitZone_t*)Mem_Alloc_00580ED0(sizeof(HitZone_t));
            if (zone) {
                ZeroFloats(zone, 0x0, 0x24);  // the two bone indices stay unset
            }
            self->hitZones[zoneIndex] = zone;
            float radius = g_HitZoneBones_006992D0[zoneIndex].radius;
            zone->radius = radius;
            zone->radiusSquared = radius * radius;
            zone->boneIndex = bone;
            ((Frame_t**)self->boneNodes)[bone] = NewFrame();
            ((Clump_t*)self->clump)->hierarchy->bones[bone].attachedFrame = ((Frame_t**)self->boneNodes)[bone];
        } else if (IsHolsterBone(boneId) || NeedsFrame(boneId, self->classFlags)) {
            ((Frame_t**)self->boneNodes)[bone] = NewFrame();
            Hierarchy_t_AttachFrameToBone_005BBA00((Clump_t*)self->clump, ((Frame_t**)self->boneNodes)[bone], boneId);
        }
    }
    Sub_004ADEA0(((Clump_t*)self->clump)->hierarchy, 1);
}

static inline void CreateLowDetailBoneFrames(CPed* self)
{
    if (self->lowDetailClump == nullptr || self->classFlags == kClassPlayer) {
        self->lowDetailBoneNodes = nullptr;
        return;
    }
    self->lowDetailBoneNodes = NewFrameArray((uint32_t)((Clump_t*)self->lowDetailClump)->hierarchy->numBones);
    for (int32_t bone = 0; bone < ((Clump_t*)self->lowDetailClump)->hierarchy->numBones; bone++) {
        ((Frame_t**)self->lowDetailBoneNodes)[bone] = nullptr;
        int32_t boneId = ((Clump_t*)self->lowDetailClump)->hierarchy->bones[bone].id;
        int32_t zoneIndex = FindHitZone(boneId);
        if (zoneIndex < kNumHitZones) {
            self->hitZones[zoneIndex]->lowDetailBoneIndex = bone;
            ((Frame_t**)self->lowDetailBoneNodes)[bone] = NewFrame();
            ((Clump_t*)self->lowDetailClump)->hierarchy->bones[bone].attachedFrame =
                ((Frame_t**)self->lowDetailBoneNodes)[bone];
        } else if (NeedsLowDetailFrame(boneId, self->classFlags)) {
            ((Frame_t**)self->lowDetailBoneNodes)[bone] = NewFrame();
            Hierarchy_t_AttachFrameToBone_005BBA00((Clump_t*)self->lowDetailClump,
                                                   ((Frame_t**)self->lowDetailBoneNodes)[bone], boneId);
        }
    }
    Sub_004ADEA0(((Clump_t*)self->lowDetailClump)->hierarchy, 1);
}

static inline CHeadDriver* NewHeadDriver()
{
    CHeadDriver* driver = (CHeadDriver*)Mem_Alloc_00580ED0(sizeof(CHeadDriver));
    if (driver) {
        CCompDriver_CCompDriver_00494160(driver);
        driver->vtable = (void**)vt_CHeadDriver_0065EAB0;
        driver->active = false;
        ZeroFloats(driver, 0x40, 0x5C);
    }
    return driver;
}

// Builds a ped from its type data: collision shapes, low detail model, head, animation, bone frames,
// hit zones, fists and helpers.
// @fn 0x00501D10 eax(ecx,s0)
extern "C" CPed* CPed_Ctor_00501D10(CPed* self, CPedTypeData* typeData)
{
    CCharacter_Ctor_004F61D0(self, typeData);
    self->vtable = (void**)vt_CPed_0065EBBC;
    ClearFields(self);
    CPed_CreateCollisionShapes_005014C0(self, nullptr);
    AT(int32_t, self, 0x288) = 0;
    AT(int32_t, self, 0x28C) = 0;
    AT(int32_t, self, 0x290) = 0;
    self->matrixBlend = 0.0f;

    Clump_t* lowDetailModel = AT(Clump_t*, typeData, 0x19C);
    if (lowDetailModel) {
        Clump_t* clone = Clump_t_Clone_005BC110(lowDetailModel);
        self->lowDetailClump = clone;
        clone->entity = self;
        BuildSkinBoneBoxesThunk_004E39A0(self, (Clump_t*)self->lowDetailClump, self->clump);
    }

    self->blendFromMatrix = NewMatrix();
    Matrix_SetIdentity_0057E390(self->blendFromMatrix);
    self->blendToMatrix = NewMatrix();
    Matrix_SetIdentity_0057E390(self->blendToMatrix);

    CreateHead(self);

    CPedBodyAnim_t* bodyAnim = (CPedBodyAnim_t*)Mem_Alloc_00580ED0(sizeof(CPedBodyAnim_t));
    self->m_pBodyAnim = bodyAnim ? CPedBodyAnim_t_CPedBodyAnim_t_0048F040(bodyAnim, self) : nullptr;
    CPedTorsoAnim_t* torsoAnim = (CPedTorsoAnim_t*)Mem_Alloc_00580ED0(sizeof(CPedTorsoAnim_t));
    self->m_pTorsoAnim = torsoAnim ? CPedTorsoAnim_t_Init_004933B0(torsoAnim, self) : nullptr;

    AT(int16_t, self, 0x244) = 100;
    AT(int32_t, self, 0x258) = -1;
    for (int i = 0; i < 4; i++) {
        self->speechHandles[i] = 0;
    }
    AT(uint32_t, self, 0x264) = 0;
    AT(uint32_t, self, 0x268) = 0;
    for (int i = 0; i < 4; i++) {
        HandleInit_004BE460(&self->speechHandles[i]);
    }
    HandleInit_004BE460(&AT(uint32_t, self, 0x264));
    HandleInit_004BE460(&AT(uint32_t, self, 0x268));
    AT(uint8_t, self, 0x26C) = 0x31;
    AT(float, self, 0x270) = 0.0f;
    AT(uint8_t, self, 0xEF5) = 0;
    AT(int32_t, self, 0x274) = 0;
    self->events328 = 0;
    self->movingNoisily = 0;
    self->soundHandle = 0;

    if (g_GameState_006D3834 == 1) {
        CEntity* fists = CreateEntity_004E12A0(FindTypeData_00410435("fists"));
        CallThis<int32_t>(VFUNC(fists, 0x78), fists, (void*)self, 1, 1, 0);  // give them to the ped
    }
    CPedTorsoAnim_t_RequestDefault_0041F300(self->m_pTorsoAnim, 0);

    CreateBoneFrames(self);
    CreateLowDetailBoneFrames(self);

    uint32_t variant = (uint32_t)RandomIntInRange_0057DBB0(1, AT(int32_t, self->typeData, 0x13EC)) - 1;
    self->textureVariant = (int32_t)variant;
    if (self->head) {
        self->head->skinVariant = variant < 4 ? variant : 0;
    }

    self->headDriver = NewHeadDriver();
    Frame_t* headBone = CPed_GetBoneNode_004F7E00(self, 0x410);
    CHeadDriver_Init_00448BE0(self->headDriver, 0x3E9, self, headBone);

    CPed_ResetPedState_004F8500(self);
    self->prevMoveMode = self->moveMode;
    self->moveMode = 0;
    self->bloodPoolRadius = 0.01f;
    float size = (float)((double)RandomFloat_00401040() * 0.40000009536743164 + 1.7999999523162842);
    self->bloodPoolMaxRadius = (float)(size * 0.699999988079071);
    AT(float, self, 0x238) = 0.0f;
    self->bloodPoolId = -1;
    AT(int32_t, self, 0x240) = 2;
    for (int i = 0; i < 54; i++) {
        self->prevInputs[i] = 0;
        self->inputs[i] = 0;
    }
    AT(int32_t, self, 0x21C) = 0;
    AT(int32_t, self, 0x220) = 0;
    CObstacleProbe_t_SetPed_005180F0(&self->obstacleProbe, self);
    CObstacleProbe_t_CreateShapes_005184C0(&self->obstacleProbe);
    self->forcedStandAnim = 0x820;  // none
    self->weaponFlagNote = 0;

    CPedAimTwist_t* aimTwist = (CPedAimTwist_t*)Mem_Alloc_00580ED0(sizeof(CPedAimTwist_t));
    self->aimTwist = aimTwist ? CPedAimTwist_t_Ctor_00513350(aimTwist, self) : nullptr;
    CPedPushback_t* pushback = (CPedPushback_t*)Mem_Alloc_00580ED0(sizeof(CPedPushback_t));
    self->pushback = pushback ? CPedPushback_t_Ctor_00513F20(pushback, self) : nullptr;
    for (int i = 0; i < 4; i++) {
        self->footprintFx[i] = nullptr;
    }
    return self;
}
