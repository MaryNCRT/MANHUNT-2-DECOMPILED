// Loading the level's animation groups, and the aim twist: turning a ped's spine bones so that the
// upper body follows the aim.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/BoneAxisMap_t.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CAnimGroup_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedAimTwist_t.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPedTorsoAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/String_t.h"

namespace {

constexpr double PI = 3.1415927410125732;  // the float value of pi, stored as a double
constexpr uint32_t CLASS_PLAYER = 0x20F;
constexpr int32_t ROOT_BONE_ID = 1000;
constexpr int32_t NUM_TWIST_BONES = 5;

// How far a bone may turn from the body's direction, in degrees.
struct TwistLimits {
    float minYaw;
    float maxYaw;
    float minPitch;  // the two pitch limits are applied with the opposite sign
    float maxPitch;
};

}  // namespace

extern "C" {
extern CAnimGroup_t* g_AnimGroups_006EB568;
extern int32_t g_NumAnimGroups_006EB56C;
extern CAnimGroup_t* g_PlayerAnimGroup_006EB570;
extern CAnimGroup_t* g_GenHunterAnimGroup_006EB574;

extern float g_MaxAimTwistYaw_00699190;
extern int32_t g_AimTwistBones_00699CE4[NUM_TWIST_BONES];
extern CPlayer* g_Player_00789490;

// Shared by the aim twist functions while one ped is worked on.
extern float g_AimTwistPitchDone_00758768;  // radians
extern float g_AimTwistYawDone_0075876C;    // radians
extern CPed* g_AimTwistPed_00758770;
extern Vec4 g_AimTwistUpAxis_00758774;
extern Vec4 g_AimTwistSideAxis_00758784;
// The axes of the bone turned last (the root bone's to begin with).
extern Vec4 g_AimTwistAxisX_00758794;
extern Vec4 g_AimTwistAxisY_007587A4;
extern Vec4 g_AimTwistAxisZ_007587B4;

BufferedStream* File_Open_0053BD00(const char* path);
void* Mem_Alloc_00580ED0(uint32_t size);
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
CAnimGroup_t* CAnimGroup_t_CAnimGroup_004A3F00(CAnimGroup_t* self);
void CAnimGroup_t_Load_004AF3C0(BufferedStream* stream, CAnimGroup_t* group, bool skipUnpack);
void CAnimGroup_t_BuildAnimTables_007D22A0(CAnimGroup_t* group);

void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
bool CPlayer_IsFreeAiming_00599290(CPlayer* self);
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
int32_t CPedBodyAnim_t_IsWallCrouchAnim_007CD380(CPedBodyAnim_t* self);

void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
void Matrix_SetIdentity_0057E390(Matrix* self);
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
float CalcPitch_00512D90(const Vec3* direction);
Vec4* NormalizeFlat_00512ED0(Vec4* out, Vec4* direction);
void ClampFloat_004202B0(float* value, float min, float max);
void AccelerateTowards_00512F20(float* value, float* speed, float target, float acceleration, float tolerance);
bool IsNearlyEqual_00512EA0(float a, float b, float tolerance);

Vec4* BoneAxisMap_t_GetAxisX_00513090(BoneAxisMap_t* self, Vec4* out, const Matrix* matrix);
Vec4* BoneAxisMap_t_GetAxisY_005130F0(BoneAxisMap_t* self, Vec4* out, const Matrix* matrix);
Vec4* BoneAxisMap_t_GetAxisZ_00513150(BoneAxisMap_t* self, Vec4* out, const Matrix* matrix);
void CPedAimTwist_t_SetTargetFromPed_00512E70(CPedAimTwist_t* self, CPed* ped);
float CPedAimTwist_t_GetTwistRate_00512E40();
void CPedAimTwist_t_CalcBoneDirection_005131B0(Matrix* out, Matrix bone, float upAngle, float sideAngle);
void RotateBone_00512D30(CEntity* entity, int32_t boneId, const Matrix* matrix, int32_t unused1, int32_t unused2);

// Getters for a matrix's rows; the compiler merged them with other small functions.
void* Sub_00401120(void* matrix);  // row 0
void* Sub_00401130(void* matrix);  // row 1
void* Sub_00401110(void* matrix);  // row 2
}
// @abi 0x0053BD00 eax(s0)
// @abi 0x00580ED0 eax(s0)
// @abi 0x004149D0 void(s0,s1,s2,s3)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x004A3F00 eax(ecx)
// @abi 0x004AF3C0 void(s0,s1,s2:b)
// @abi 0x007D22A0 void(s0)
// @abi 0x004F7E00 eax(ecx,s0)
// @abi 0x004F8A20 eax(ecx)
// @abi 0x00599290 al(ecx)
// @abi 0x00402B00 eax(ecx)
// @abi 0x007CD380 eax(ecx)
// @abi 0x005C0880 void(ecx)
// @abi 0x0057E390 void(ecx)
// @abi 0x004ADEE0 eax(ecx,s0)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x00512D90 st0(s0)
// @abi 0x00512ED0 eax(s0,s1)
// @abi 0x004202B0 void(s0,s1,s2)
// @abi 0x00512F20 void(s0,s1,s2,s3,s4)
// @abi 0x00512EA0 al(s0,s1,s2)
// @abi 0x00513090 eax(ecx,s0,s1)
// @abi 0x005130F0 eax(ecx,s0,s1)
// @abi 0x00513150 eax(ecx,s0,s1)
// @abi 0x00512E70 void(ecx,s0)
// @abi 0x00512E40 st0()
// @abi 0x005131B0 void(s0,s1:16,s17,s18)
// @abi 0x00512D30 void(s0,s1,s2,s3,s4)
// @abi 0x00401110 eax(ecx)
// @abi 0x00401120 eax(ecx)
// @abi 0x00401130 eax(ecx)

namespace {

inline void ReadFile(BufferedStream* file, void* data, int32_t size)
{
    CallThis<void>(VFUNC(file, 0xC), file, data, size);
}

// new CAnimGroup_t[count]: the count is kept in front of the array, and a size that overflows asks for
// the largest one instead.
CAnimGroup_t* NewAnimGroups(int32_t count)
{
    uint64_t arraySize = (uint64_t)(uint32_t)count * sizeof(CAnimGroup_t);
    uint32_t size = arraySize > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)arraySize;
    size = size > 0xFFFFFFFFu - 4 ? 0xFFFFFFFFu : size + 4;

    int32_t* allocation = (int32_t*)Mem_Alloc_00580ED0(size);
    if (allocation == nullptr) {
        return nullptr;
    }
    CAnimGroup_t* groups = (CAnimGroup_t*)(allocation + 1);
    *allocation = count;
    VectorConstructorIterator_004149D0(groups, sizeof(CAnimGroup_t), count, (void*)CAnimGroup_t_CAnimGroup_004A3F00);
    return groups;
}

const Matrix* UpdatedWorldMatrix(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return &frame->world;
}

// The angle in degrees, with its sign turned round.
inline float NegatedDegrees(float radians)
{
    return (float)-(radians * 180.0 / PI);
}

inline float ClampAngle(float angle, float min, float max)
{
    if (min > angle) {
        return min;
    }
    if (max < angle) {
        return max;
    }
    return angle;
}

}  // namespace

// Loads all animation groups of a level from its animation file; 0 when the file cannot be opened.
// @fn 0x004AF620 eax(s0)
extern "C" int32_t LoadAnimGroups_004AF620(const char* path)
{
    BufferedStream* file = File_Open_0053BD00(path);
    if (file == nullptr) {
        char message[128];
        sprintf(message, "Could not open animations file %s", path);  // never shown
        return 0;
    }

    char tag[4];
    int32_t numGroups;
    ReadFile(file, tag, 4);
    ReadFile(file, &numGroups, 4);

    g_AnimGroups_006EB568 = NewAnimGroups(numGroups);
    g_NumAnimGroups_006EB56C = numGroups;
    g_PlayerAnimGroup_006EB570 = nullptr;
    g_GenHunterAnimGroup_006EB574 = nullptr;

    for (int32_t i = 0; i < numGroups; i++) {
        int32_t nameSize;
        char name[52];
        ReadFile(file, tag, 4);
        ReadFile(file, &nameSize, 4);
        ReadFile(file, name, nameSize);
        CStrId_t_SetString_005FDD60((String_t*)&g_AnimGroups_006EB568[i], name);  // the name is the first field

        CAnimGroup_t* group = &g_AnimGroups_006EB568[i];
        if (strcmp(name, "PlayerAnims") == 0) {
            g_PlayerAnimGroup_006EB570 = group;
        } else if (strcmp(name, "GenHunterAnims") == 0) {
            g_GenHunterAnimGroup_006EB574 = group;
        }
        CAnimGroup_t_Load_004AF3C0(file, group, false);
    }
    for (int32_t i = 0; i < numGroups; i++) {
        CAnimGroup_t_BuildAnimTables_007D22A0(&g_AnimGroups_006EB568[i]);
    }

    CallThis<void>(VFUNC(file, 0x18), file);  // close
    return 1;
}

// Turns one bone by its share of the yaw and pitch (degrees) that are still to be done, within the
// limits if there are any, and takes what it turned off the two angles.
// @fn 0x005133D0 void(ecx,s0,s1,s2,s3,s4,s5,s6,s7:b,s8)
extern "C" void CPedAimTwist_t_TwistBoneTo_005133D0(CPedAimTwist_t* /*self*/, CPed* ped, const Matrix* /*unused*/,
    int32_t boneId, const TwistLimits* limits, float share, float* yawLeft, float* pitchLeft, bool isLastBone,
    BoneAxisMap_t* axisMap)
{
    const Matrix* world = UpdatedWorldMatrix((Frame_t*)CPed_GetBoneNode_004F7E00(ped, boneId));

    // Where the bone points now, relative to the bone before it.
    Vec4 direction;
    BoneAxisMap_t_GetAxisX_00513090(axisMap, &direction, world);
    const Vec3* forward = (const Vec3*)&direction;
    float alongZ = Vec3_Dot_0060D8E0(forward, (const Vec3*)&g_AimTwistAxisZ_007587B4);
    float alongX = Vec3_Dot_0060D8E0(forward, (const Vec3*)&g_AimTwistAxisX_00758794);
    float alongY = Vec3_Dot_0060D8E0(forward, (const Vec3*)&g_AimTwistAxisY_007587A4);
    float zSquared = (float)((double)alongZ * alongZ);
    float xSquared = (float)((double)alongX * alongX);
    float flatSquared = (float)((double)zSquared + xSquared);
    float flatLength = (float)sqrt(flatSquared);

    float yawRadians = 0.0f;
    if (alongZ != 0.0f || alongX != 0.0f) {
        yawRadians = (float)atan2(alongZ, alongX);
    }
    float yaw = NegatedDegrees(yawRadians);

    float pitchRadians = 0.0f;
    if (alongY != 0.0f || flatLength != 0.0f) {
        pitchRadians = (float)atan2(alongY, flatLength);
    }
    float pitch = NegatedDegrees(pitchRadians);
    float worldPitch = (float)((double)CalcPitch_00512D90(forward) + g_AimTwistPitchDone_00758768);

    float yawShare = (float)((double)share * *yawLeft);
    float newYaw = (float)((double)yawShare + yaw);
    float pitchShare = (float)((double)share * *pitchLeft);
    float newPitch = (float)((double)pitchShare + pitch);
    if (limits != nullptr) {
        newYaw = ClampAngle(newYaw, limits->minYaw, limits->maxYaw);
        newPitch = ClampAngle(newPitch, -limits->maxPitch, -limits->minPitch);
    }

    float pitchStep = (float)((double)newPitch - pitch);
    float yawStep = (float)((double)newYaw - yaw);
    if (limits != nullptr) {
        // The steeper the bone points, the less it turns sideways.
        worldPitch = (float)(pitchStep * PI / 180.0 + worldPitch);
        float flatness = (float)cos(worldPitch);
        yawStep = flatness >= 0.0f ? (float)((double)flatness * yawStep) : 0.0f;
    }

    *yawLeft = (float)((double)*yawLeft - yawStep);
    *pitchLeft = (float)((double)*pitchLeft - pitchStep);
    g_AimTwistYawDone_0075876C = (float)(yawStep * PI / 180.0 + g_AimTwistYawDone_0075876C);
    g_AimTwistPitchDone_00758768 = (float)(pitchStep * PI / 180.0 + g_AimTwistPitchDone_00758768);

    Matrix rotation = {};
    rotation.m[3][3] = 1.0f;

    // The next bone is measured against this one as it was before turning.
    Vec4 axis;
    g_AimTwistAxisX_00758794 = *BoneAxisMap_t_GetAxisX_00513090(axisMap, &axis, world);
    g_AimTwistAxisY_007587A4 = *BoneAxisMap_t_GetAxisY_005130F0(axisMap, &axis, world);
    g_AimTwistAxisZ_007587B4 = *BoneAxisMap_t_GetAxisZ_00513150(axisMap, &axis, world);

    Matrix bone;
    Matrix_t_operatorAssign_004ADEE0(&bone, world);
    CPedAimTwist_t_CalcBoneDirection_005131B0(&rotation, bone, yawStep, pitchStep);
    RotateBone_00512D30(g_AimTwistPed_00758770, boneId, &rotation, isLastBone, isLastBone);
}

// Spreads the ped's twist over the spine bones, and keeps only the part that they could do.
// @fn 0x00513830 void(ecx,s0)
extern "C" void CPedAimTwist_t_ApplyTwist_00513830(CPedAimTwist_t* self, BoneAxisMap_t* axisMap)
{
    // How much each bone takes part. Turned into its share of what the bones before it have left over:
    // 1/3, 1/2, 1, 0, 0.
    float shares[NUM_TWIST_BONES] = {1.0f, 1.0f, 1.0f, 0.0f, 0.0f};
    float remaining = 3.0f;
    int32_t firstBone = -1;
    int32_t lastBone = 0;
    for (int32_t i = 0; i < NUM_TWIST_BONES; i++) {
        float weight = shares[i];
        if (weight > 9.999999747378752e-06f) {
            shares[i] = weight / remaining;
            remaining -= weight;
            if (firstBone == -1) {
                firstBone = i;
            }
            lastBone = i;
        }
    }

    float yawLeft = AT(float, self, 0x18);
    float pitchLeft = AT(float, self, 0x24);
    Frame_t* root = (Frame_t*)CPed_GetBoneNode_004F7E00(g_AimTwistPed_00758770, ROOT_BONE_ID);
    if (root == nullptr) {
        return;
    }

    Matrix world = *UpdatedWorldMatrix(root);
    g_AimTwistUpAxis_00758774 = {0.0f, 1.0f, 0.0f, 0.0f};
    // This also flattens the row in our copy of the matrix, which becomes the Z axis below.
    Vec4 side;
    g_AimTwistSideAxis_00758784 = *NormalizeFlat_00512ED0(&side, (Vec4*)world.m[2]);
    g_AimTwistAxisX_00758794 = *(const Vec4*)world.m[0];
    g_AimTwistAxisY_007587A4 = *(const Vec4*)world.m[1];
    g_AimTwistAxisZ_007587B4 = *(const Vec4*)world.m[2];
    g_AimTwistYawDone_0075876C = 0.0f;
    g_AimTwistPitchDone_00758768 = 0.0f;

    Matrix identity = {};
    identity.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&identity);

    const TwistLimits limits = {-60.0f, 60.0f, -60.0f, 60.0f};
    for (int32_t i = firstBone; i <= lastBone; i++) {
        CPedAimTwist_t_TwistBoneTo_005133D0(self, g_AimTwistPed_00758770, &identity, g_AimTwistBones_00699CE4[i],
            &limits, shares[i], &yawLeft, &pitchLeft, i == NUM_TWIST_BONES - 1, axisMap);
    }
    if (lastBone < NUM_TWIST_BONES - 1) {
        RotateBone_00512D30(g_AimTwistPed_00758770, g_AimTwistBones_00699CE4[lastBone + 1], &identity, 1, 1);
    }

    AT(float, self, 0x18) = (float)((double)AT(float, self, 0x18) - yawLeft);
    AT(float, self, 0x24) = (float)((double)AT(float, self, 0x24) - pitchLeft);
}

// Per-frame step: moves the twist towards the ped's aim and turns the spine. Only for the player while he
// aims freely; otherwise the twist is reset.
// @fn 0x00513C50 void(ecx,s0)
extern "C" void CPedAimTwist_t_Update_00513C50(CPedAimTwist_t* self, CPed* ped)
{
    float& yaw = AT(float, self, 0x18);
    float& targetYaw = AT(float, self, 0x1C);
    float& yawSpeed = AT(float, self, 0x20);
    float& pitch = AT(float, self, 0x24);
    float& targetPitch = AT(float, self, 0x28);
    float& pitchSpeed = AT(float, self, 0x2C);

    g_AimTwistPed_00758770 = ped;
    bool isFreeAiming = false;
    if (ped->classFlags == CLASS_PLAYER) {
        isFreeAiming = CPlayer_IsFreeAiming_00599290((CPlayer*)ped);
    }
    if (ped->m_pTorsoAnim->disabled != 0 || (ped->pedFlags & 4) == 0 || !isFreeAiming) {
        yaw = 0.0f;
        targetYaw = 0.0f;
        pitch = 0.0f;
        targetPitch = 0.0f;
        return;
    }

    // Throwing takes a different set of bone axes, except at a wall.
    uint32_t pedFlags = ped->pedFlags;
    int32_t pedState = ped->pedState;
    bool holdsThrowable = CPed_IsHoldingThrowable_004F8A20(ped) != 0;
    bool isThrowing = false;
    if (pedState == 8 && (pedFlags & 0x200) != 0 && (pedFlags & 0x4000) != 0 && holdsThrowable &&
        g_AimTwistPed_00758770->m_pTorsoAnim->stateDone != 0) {
        CPedBodyAnim_t* playerBody = g_Player_00789490->m_pBodyAnim;
        isThrowing = CPedBodyAnim_t_IsInWallState_00402B00(playerBody) == 0 &&
                     (uint8_t)CPedBodyAnim_t_IsWallCrouchAnim_007CD380(playerBody) == 0;
    }

    CPedAimTwist_t_SetTargetFromPed_00512E70(self, ped);
    if (targetYaw == 0.0f && targetPitch == 0.0f) {
        return;
    }

    float scale = AT(float, self, 0x30);
    float pitchAcceleration = (float)((double)CPedAimTwist_t_GetTwistRate_00512E40() * scale);
    targetYaw = (float)((double)targetYaw * scale);
    targetPitch = (float)((double)targetPitch * scale);
    ClampFloat_004202B0(&targetYaw, -g_MaxAimTwistYaw_00699190, g_MaxAimTwistYaw_00699190);
    AccelerateTowards_00512F20(&yaw, &yawSpeed, targetYaw, (float)(scale * 260.0), 0.01f);
    AccelerateTowards_00512F20(&pitch, &pitchSpeed, targetPitch, pitchAcceleration, 0.01f);
    float newYaw = (float)((double)yaw * scale);
    yaw = newYaw;
    float newPitch = (float)((double)pitch * scale);
    pitch = newPitch;

    if ((g_AimTwistPed_00758770->flags & 0x11) == 0) {
        return;
    }
    if (IsNearlyEqual_00512EA0(newYaw, 0.0f, 1.0f) && IsNearlyEqual_00512EA0(newPitch, 0.0f, 1.0f)) {
        return;
    }

    BoneAxisMap_t axisMap;
    axisMap.getAxisY = (void*)Sub_00401120;
    if (isThrowing) {
        AT(int32_t, &axisMap, 0x0) = 1;
        AT(int32_t, &axisMap, 0x4) = 4;  // negates Z
        axisMap.getAxisX = (void*)Sub_00401130;
        axisMap.getAxisZ = (void*)Sub_00401110;
        CPedAimTwist_t_ApplyTwist_00513830(self, &axisMap);
        AT(float, g_AimTwistPed_00758770, 0x330) = pitch;
    } else {
        AT(int32_t, &axisMap, 0x0) = 0;
        AT(int32_t, &axisMap, 0x4) = 5;  // negates X and Z
        axisMap.getAxisX = (void*)Sub_00401110;
        axisMap.getAxisZ = (void*)Sub_00401130;
        CPedAimTwist_t_ApplyTwist_00513830(self, &axisMap);
    }
}
