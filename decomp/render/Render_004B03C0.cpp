// One frame of the game's outer states (menus, level loading, movies), the camera's view frustum,
// the base pose of skinned models, and loading and saving of light entities.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/BinkTextureSet_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/CInstanceData_t.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/HierarchyBone_t.h"
#include "mh2/classes/HierarchyKey_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/Rect2D_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/ViewFrustum_t.h"

enum AppState {
    APP_STATE_FRONTEND = 1,
    APP_STATE_START_LEVEL = 2,
    APP_STATE_PLAYING = 4,
    APP_STATE_LEVEL_PROGRESSION = 8,
    APP_STATE_MOVIE = 12,
};

// Byte offsets in the vtables of Direct3D 9 objects.
enum {
    kUnknown_Release = 0x08,
    kDevice_GetBackBuffer = 0x48,
    kDevice_SetRenderTarget = 0x94,
    kDevice_Clear = 0xAC,
};

enum {
    kClearAll = 7,  // target, depth and stencil
};

enum {
    kClassPlayer = 0x20F,
    kClassPedBits = 7,
};

// Bits of HierarchyBone_t::flags, which describe the tree in the order of the bone array.
enum {
    kBonePopParent = 1,   // the last child: go back to the parent on the stack
    kBonePushParent = 2,  // more children of the same parent follow
};

const double kPi = 3.1415927410125732;
const double kDegreesToRadians = 0.01745299994945526;  // the original's rounded constant
const double kWideAspect = 1.7777777910232544;         // 16:9
const int32_t kMaxBoneDepth = 128;

// The start of a Bink movie handle.
struct BinkMovie {
    uint32_t width;
    uint32_t height;
};

struct Camera_t;
struct ScreenSplatPool_t;
struct Texture_t;
struct CAnimBlendClumpData_t;

extern "C" {
extern int32_t g_AppState_006EC990;
extern int32_t g_MultisampleSetting_007604E4;  // 0 is off
extern bool g_StereoMode_007604F8;
extern Camera_t* g_FrontendCamera_0075B6F0;
extern Camera_t* g_Camera_00789488;
extern ScreenSplatPool_t g_ScreenSplatPool_0077D788;
extern int32_t g_SystemOverlayActive_006CCF50;
extern int32_t g_MessageScreen_0075CD2C;
extern BinkMovie* g_Movie_0079E708;
extern BinkTextureSet_t* g_MovieTextures_0079E604;
extern int32_t g_ScreenWidth_0079BF3C;
extern int32_t g_ScreenHeight_0079BF40;
extern int32_t g_LightsChanged_00788BE0;
extern int32_t g_FullPoseBones_00697E60[21];    // bone ids that get a base pose for full animations
extern int32_t g_PartialPoseBones_00697EB4[8];  // the same for partial animations

// @abi 0x00606C90 eax()
Texture_t* CVideo_t_GetCurrentBackBuffer_00606C90();
// @abi 0x005CA650 al(ecx)
bool Texture_t_SetRenderTarget_005CA650(Texture_t* self);
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x005C5C20 void(s0,s1:b)
void Render_005C5C20(Camera_t* camera, bool a2);
// @abi 0x00605DD0 al(s0,s1)
bool CColourRamp_t_SetDefaultRamp_00605DD0(const char* textureName, int32_t slice);
// @abi 0x00605C90 al(s0,s1,s2)
bool CColourRamp_t_SetRamp_00605C90(const char* textureName, int32_t slice, float fadeTime);
// @abi 0x00589B30 eax(s0)
word_t GetTablePtr_6CDA00_00589B30(word_t a1);
// @abi 0x00545B30 void(s0,s1)
void Frontend_RenderFrame_00545B30(Camera_t* camera, int32_t offscreen);
// @abi 0x005B7440 void(ecx)
void ScreenSplatPool_t_Render_005B7440(ScreenSplatPool_t* self);
// @abi 0x0060B610 void(s0)
void Begin2D_0060B610(int32_t action);
// @abi 0x005B80D0 eax(ecx,s0)
int32_t Camera_t_BeginScene_005B80D0(Camera_t* self, int32_t clear);
// @abi 0x0060CEA0 void()
void Begin2DMode_0060CEA0();
// @abi 0x0054BCF0 void()
void MessageScreen_Update_0054BCF0();
// @abi 0x00549D30 al()
bool IsMessageScreenDialog_00549D30();
// @abi 0x00547C80 void()
void DrawBlackScreen_00547C80();
// @abi 0x00547C70 void()
void Sub_00547C70();
// @abi 0x0060CEB0 eax()
word_t End2DMode_0060CEB0();
// @abi 0x0054A770 al(s0:b)
bool CheckDiscStatus_0054A770(bool showAlways);
// @abi 0x005B7720 void()
void ClearCurrentCamera_005B7720();
// @abi 0x005B7700 void()
void Camera_t_EndScene_005B7700();
// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();
// @abi 0x004B1870 void()
void Clock_t_Tick_004B1870();
// @abi 0x006150B0 void(s0,s1,s2,s3,s4,s5)
void BinkTextures_Draw_006150B0(BinkTextureSet_t* self, float x, float y, float scaleX, float scaleY, float alpha);
// @abi 0x00613E00 void()
void SetDefault2DRenderStates_00613E00();
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x0060EE60 eax(s0,s1)
Rect2D_t* Subtitles_DrawAndMeasure_0060EE60(Rect2D_t* bounds, int32_t draw);

// These work on the x, y and z of vectors stored as three or four floats.
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* a);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec3* self);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x00422760 st0(ecx,s0)
float AngleBetweenVectorsDeg_00422760(const void* a, const void* b);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004A17C0 eax(ecx,s0)
CSphere_t* CSphere_t_operatorAssign_004A17C0(CSphere_t* self, CSphere_t* other);

// @abi 0x005BBEE0 void(ecx)
void Clump_t_AttachHierarchy_005BBEE0(Clump_t* self);
// @abi 0x004ABE80 void(s0,s1)
void InitClumpFrames_004ABE80(Clump_t* clump, Clump_t* target);
// @abi 0x005BBEC0 eax(ecx)
void* Clump_t_GetSkinData_005BBEC0(Clump_t* self);
// @abi 0x005C9F00 eax(ecx,s0)
Matrix* SkinMatrices_t_GetBoneMatrix_005C9F00(void* self, word_t index);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x0057F770 void(ecx,s0)
void Quat_SetFromMatrix_0057F770(Quat* self, const Matrix* matrix);
// Takes the clump, in spite of its name.
// @abi 0x005BB830 eax(ecx,s0)
HierarchyKey_t* Hierarchy_t_GetBoneKey_005BB830(Clump_t* self, word_t index);
// @abi 0x005BB8E0 void(s0,s1,s2)
void Hierarchy_t_PackBoneKey_005BB8E0(HierarchyKey_t* key, const Quat* rotation, const float* translation);
// @abi 0x004AB540 void(ecx,s0,s1,s2,s3,s4)
void CAnimBlendClumpData_t_SetFrame_004AB540(CAnimBlendClumpData_t* self, int32_t index, const Quat* rotation,
                                             const float* position, int32_t useForFull, int32_t useForPartial);

// The Write functions return the number of bytes written.
// @abi 0x004E1B80 eax(ecx,s0)
int32_t CEntity_SaveSettings_004E1B80(CEntity* self, void** cursor);
// @abi 0x00588CA0 eax(ecx,s0)
void* CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(CInstanceDataWriter_t* self, void** cursor);
// @abi 0x005877A0 eax(ecx,s0,s1)
int32_t CInstanceDataWriter_t_WriteIntParam_005877A0(CInstanceDataWriter_t* self, const char* name, uint32_t value);
// @abi 0x00587820 eax(ecx,s0,s1:b)
int32_t CInstanceDataWriter_t_WriteBoolParam_00587820(CInstanceDataWriter_t* self, const char* name, bool value);
// @abi 0x005877E0 eax(ecx,s0,s1)
int32_t CInstanceDataWriter_t_WriteFloatParam_005877E0(CInstanceDataWriter_t* self, const char* name, float value);

// The Get functions leave the value alone if the parameter is missing.
// @abi 0x004E1A70 void(ecx,s0)
void CEntity_LoadSettings_004E1A70(CEntity* self, CInstanceData_t* settings);
// @abi 0x00586DE0 al(ecx,s0,s1)
bool CInstanceData_t_GetInt_00586DE0(CInstanceData_t* self, const char* name, void* value);
// @abi 0x00586D50 al(ecx,s0,s1)
bool CInstanceData_t_GetBool_00586D50(CInstanceData_t* self, const char* name, bool* value);
// @abi 0x00586E80 al(ecx,s0,s1)
bool CInstanceData_t_GetFloat_00586E80(CInstanceData_t* self, const char* name, float* value);
// @abi 0x0052D810 void(ecx,s0)
void CEntityLight_SetLightType_0052D810(CEntityLight* self, int32_t type);
// @abi 0x0052D100 void(ecx,s0)
void CEntityLight_SetConeAngle_0052D100(CEntityLight* self, float degrees);
// @abi 0x0052D0E0 void(ecx,s0)
void CEntityLight_SetRadius_0052D0E0(CEntityLight* self, float radius);
// @abi 0x00403201 void(ecx,s0)
void CEntityLight_SetColour_00403201(CEntityLight* self, const Vec4* colour);
}

// ---------------------------------------------------------------------------------------------
// The frame outside the game proper

static void RenderFrontend()
{
    CColourRamp_t_SetDefaultRamp_00605DD0("FE_startramps", 7);
    CColourRamp_t_SetRamp_00605C90(nullptr, 0, 0.0f);
    GetTablePtr_6CDA00_00589B30(0);
    Frontend_RenderFrame_00545B30(g_FrontendCamera_0075B6F0, 0);
    ScreenSplatPool_t_Render_005B7440(&g_ScreenSplatPool_0077D788);
    Camera_t_EndScene_005B7700();
}

static float ElapsedSeconds()
{
    return (float)(Clock_t_GetElapsedMs_004B1840() / 1000.0);
}

// Draws the message screens shown while a level starts. Screens 26 and 27 then hold everything
// up until about two seconds (counted from the last whole second) have passed.
static void RenderLevelStart()
{
    Begin2D_0060B610(0);
    Camera_t_BeginScene_005B80D0(g_FrontendCamera_0075B6F0, 1);
    Begin2DMode_0060CEA0();
    MessageScreen_Update_0054BCF0();
    if (!IsMessageScreenDialog_00549D30() && g_SystemOverlayActive_006CCF50 != 1) {
        DrawBlackScreen_00547C80();
    } else {
        Sub_00547C70();
    }
    End2DMode_0060CEB0();
    CheckDiscStatus_0054A770(false);
    ClearCurrentCamera_005B7720();
    Camera_t_EndScene_005B7700();

    int32_t startSecond = (int32_t)(int64_t)ElapsedSeconds();
    while (g_MessageScreen_0075CD2C == 26 || g_MessageScreen_0075CD2C == 27) {
        if (!((double)ElapsedSeconds() - startSecond < 2.0)) {
            break;
        }
        Clock_t_Tick_004B1870();
    }
    Begin2D_0060B610(1);
}

// Draws the current movie picture across the width of the screen, centred vertically, with its
// subtitles. On screens narrower than 16:9 the height shrinks to keep the picture's shape.
static void RenderMovie()
{
    BinkMovie* movie = g_Movie_0079E708;
    if (movie == nullptr) {
        return;
    }
    float screenWidth = (float)g_ScreenWidth_0079BF3C;
    float screenHeight = (float)g_ScreenHeight_0079BF40;
    float aspect = (float)((double)screenWidth / screenHeight);
    if (!(kWideAspect > aspect)) {
        aspect = (float)kWideAspect;
    }
    float squeeze = (float)(aspect / kWideAspect);

    float scaleX = (float)((double)screenWidth / movie->width);
    float movieHeight = (float)movie->height;
    float scaleY = (float)((double)screenHeight / movieHeight);
    if (squeeze > 1.0f) {
        scaleX = (float)((double)squeeze * scaleX);
    } else {
        scaleY = (float)((double)squeeze * scaleY);
    }
    float y = (float)((screenHeight - (double)movieHeight * scaleY) * 0.5);
    BinkTextures_Draw_006150B0(g_MovieTextures_0079E604, 0.0f, y, scaleX, scaleY, 1.0f);

    SetDefault2DRenderStates_00613E00();
    Begin2DMode_0060CEA0();
    NullStub_004E1150();
    Rect2D_t subtitleBounds;
    Subtitles_DrawAndMeasure_0060EE60(&subtitleBounds, 1);
    End2DMode_0060CEB0();
    SetDefault2DRenderStates_00613E00();
}

// Selects the render target, clears it and draws what the state of the application asks for.
// Movies, and everything when antialiasing or stereo is on, go straight to the back buffer.
// @fn 0x004B03C0 void()
extern "C" void RenderFrame_004B03C0()
{
    if (g_MultisampleSetting_007604E4 > 0 || g_StereoMode_007604F8 || g_AppState_006EC990 == APP_STATE_MOVIE) {
        void* backBuffer;
        void* device = GetD3DDevice_00404010();
        CallStd<int32_t>(VFUNC(device, kDevice_GetBackBuffer), device, (uint32_t)0, (uint32_t)0, (uint32_t)0,
                         &backBuffer);
        device = GetD3DDevice_00404010();
        CallStd<int32_t>(VFUNC(device, kDevice_SetRenderTarget), device, (uint32_t)0, backBuffer);
        CallStd<uint32_t>(VFUNC(backBuffer, kUnknown_Release), backBuffer);
    } else {
        Texture_t_SetRenderTarget_005CA650(CVideo_t_GetCurrentBackBuffer_00606C90());
    }

    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, kDevice_Clear), device, (uint32_t)0, (void*)nullptr, (uint32_t)kClearAll,
                     (uint32_t)0, 1.0f, (uint32_t)0);

    switch (g_AppState_006EC990) {
    case APP_STATE_FRONTEND:
    case APP_STATE_LEVEL_PROGRESSION:
        RenderFrontend();
        break;
    case APP_STATE_START_LEVEL:
        RenderLevelStart();
        break;
    case APP_STATE_PLAYING:
        Render_005C5C20(g_Camera_00789488, false);
        break;
    case APP_STATE_MOVIE:
        RenderMovie();
        break;
    }
}

// ---------------------------------------------------------------------------------------------
// View frustum. In camera space y points up and z forward; x is taken to point left (?).

static Vec4 Scaled(const void* a, float scale)
{
    Vec4 out = {};
    Vec3_Scale_0060D860(&out, a, scale);
    return out;
}

static Vec4 Negated(const void* a)
{
    Vec4 out = {};
    Vec3_Negate_0060D8C0(&out, a);
    return out;
}

static Vec4 Sum(const void* a, const void* b)
{
    Vec4 out = {};
    Vec3_Add_0060D800(&out, a, b);
    return out;
}

static Vec4 Difference(const void* a, const void* b)
{
    Vec4 out = {};
    Vec3_Sub_0060D830(&out, a, b);
    return out;
}

static float TanHalfAngle(float degrees)
{
    float halfAngle = (float)(degrees * kPi / 180.0 * 0.5);
    return (float)tan(halfAngle);
}

static void NormalisePlane(Vec3* normal)
{
    if (!Vec3IsZero_0041A300(normal)) {
        float inverseLength = (float)(1.0 / Vec3_Length_0060DA40(normal));
        Vec3_Scale_0060D860(normal, normal, inverseLength);
    }
}

static void NormalisePlanes(ViewFrustum_t* self)
{
    NormalisePlane(&self->plane2);
    NormalisePlane(&self->plane1);
    NormalisePlane(&self->plane3);
    NormalisePlane(&self->plane0);
}

// Sets the angles of view (in degrees) and the length, and works out the side planes in camera
// space: 0 is the top, 1 the bottom, 2 the left and 3 the right one, seen along the view.
// @fn 0x00433756 void(ecx,s0,s1,s2)
extern "C" void ViewFrustum_t_Set_00433756(ViewFrustum_t* self, float fovX, float fovY, float distance)
{
    self->distance = distance;
    self->fovX = fovX;
    self->fovY = fovY;
    self->tanHalfFovX = (float)((double)TanHalfAngle(fovX) * distance);
    self->tanHalfFovY = (float)((double)TanHalfAngle(fovY) * distance);

    Vec4 axis = {0.0f, 0.0f, 1.0f, 0.0f};
    Vec4 forward = Scaled(&axis, distance);
    axis = {1.0f, 0.0f, 0.0f, 0.0f};
    Vec4 right = Scaled(&axis, -self->tanHalfFovX);
    axis = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec4 up = Scaled(&axis, self->tanHalfFovY);

    Vec4 left = Negated(&right);
    Vec4 side = Sum(&left, &up);
    Vec4 topLeft = Sum(&side, &forward);
    side = Sum(&right, &up);
    Vec4 topRight = Sum(&side, &forward);
    side = Difference(&right, &up);
    Vec4 bottomRight = Sum(&side, &forward);
    left = Negated(&right);
    side = Difference(&left, &up);
    Vec4 bottomLeft = Sum(&side, &forward);

    Vec3_Cross_0060D910(&self->plane2, &topLeft, &bottomLeft);
    Vec3_Cross_0060D910(&self->plane1, &bottomLeft, &bottomRight);
    Vec3_Cross_0060D910(&self->plane3, &bottomRight, &topRight);
    Vec3_Cross_0060D910(&self->plane0, &topRight, &topLeft);
    NormalisePlanes(self);
}

// Works out the side planes in world space from the camera's matrix.
// @fn 0x004D3740 void(ecx)
extern "C" void ViewFrustum_t_UpdatePlanes_004D3740(ViewFrustum_t* self)
{
    Vec4 forward = Scaled(self->matrix->m[2], self->distance);
    Vec4 right = Scaled(self->matrix->m[0], -self->tanHalfFovX);
    Vec4 up = Scaled(self->matrix->m[1], self->tanHalfFovY);

    Vec4 topLeft = Difference(&up, &right);
    Vec3_Add_0060D800(&topLeft, &topLeft, &forward);
    Vec4 topRight = Sum(&up, &right);
    Vec3_Add_0060D800(&topRight, &topRight, &forward);
    Vec4 bottomRight = Difference(&right, &up);
    Vec3_Add_0060D800(&bottomRight, &bottomRight, &forward);
    Vec4 bottomLeft = Difference(&forward, &up);
    Vec3_Sub_0060D830(&bottomLeft, &bottomLeft, &right);

    Vec3_Cross_0060D910(&self->plane2, &topLeft, &bottomLeft);
    Vec3_Cross_0060D910(&self->plane1, &bottomLeft, &bottomRight);
    Vec3_Cross_0060D910(&self->plane3, &bottomRight, &topRight);
    Vec3_Cross_0060D910(&self->plane0, &topRight, &topLeft);
    NormalisePlanes(self);

    // Each plane's distance from the origin, in the order 2, 3, 0, 1, kept twice.
    float* planeDistances = &AT(float, self, 0x70);
    float* planeDistancesCopy = &AT(float, self, 0x80);
    planeDistances[0] = Vec3_Dot_0060D8E0(&self->plane2, self->matrix->m[3]);
    planeDistances[1] = Vec3_Dot_0060D8E0(&self->plane3, self->matrix->m[3]);
    planeDistances[2] = Vec3_Dot_0060D8E0(&self->plane0, self->matrix->m[3]);
    planeDistances[3] = Vec3_Dot_0060D8E0(&self->plane1, self->matrix->m[3]);
    planeDistancesCopy[0] = planeDistances[0];
    planeDistancesCopy[1] = planeDistances[1];
    planeDistancesCopy[2] = planeDistances[2];
    planeDistancesCopy[3] = planeDistances[3];
}

// The vectors from the eye to the middle of the far side, and from there to its edges.
struct FrustumExtents {
    Vec4 forward;
    Vec4 right;
    Vec4 up;
};

static void GetExtents(const ViewFrustum_t* self, FrustumExtents* extents)
{
    float tanX = TanHalfAngle(self->fovX);
    float halfWidth = (float)((double)self->distance * tanX);
    float tanY = TanHalfAngle(self->fovY);
    float halfHeight = (float)((double)self->distance * tanY);
    extents->forward = Scaled(self->matrix->m[2], self->distance);
    extents->right = Scaled(self->matrix->m[0], -halfWidth);
    extents->up = Scaled(self->matrix->m[1], halfHeight);
}

// Works out the sphere through the eye and the four far corners. Its centre lies on the line of
// sight; the triangle eye, corner, centre has two sides as long as the radius.
// @fn 0x004D3C30 void(ecx,s0)
extern "C" void ViewFrustum_t_UpdateCorners_004D3C30(ViewFrustum_t* self, CSphere_t* sphere)
{
    Vec4 position = *(const Vec4*)self->matrix->m[3];
    FrustumExtents extents;
    GetExtents(self, &extents);

    Vec4 side = Sum(&extents.right, &extents.up);
    Vec4 toCorner = Sum(&side, &extents.forward);
    Vec4 corner = Sum(&toCorner, &position);
    Vec4 eye = position;
    Sum(&eye, &extents.forward);  // the middle of the far side; not used
    Vec4 edge = Difference(&corner, &eye);
    Vec4 direction = extents.forward;

    float edgeLength = Vec3_Length_0060DA40(&edge);
    float inverseLength = edgeLength == 0.0f ? 0.0f : (float)(1.0 / edgeLength);
    Vec3_Scale_0060D860(&edge, &edge, inverseLength);

    const float epsilon = 1e-05f;
    bool isZero = fabs(direction.x) <= epsilon && fabs(direction.y) <= epsilon && fabs(direction.z) <= epsilon;
    if (!isZero) {
        inverseLength = (float)(1.0 / Vec3_Length_0060DA40(&direction));
        Vec3_Scale_0060D860(&direction, &direction, inverseLength);
    }

    // The law of sines in that triangle
    float angle = AngleBetweenVectorsDeg_00422760(&edge, &direction);
    float centreAngle = (float)(180.0 - ((double)angle + angle));
    centreAngle = (float)(centreAngle * kDegreesToRadians);
    float sinCentre = (float)sin(centreAngle);
    float eyeAngle = (float)(angle * kDegreesToRadians);
    float sinEye = (float)sin(eyeAngle);
    float radius = (float)((double)edgeLength / sinCentre * sinEye);

    Vec4 toCentre = Scaled(&direction, radius);
    Vec4 centre = Sum(&eye, &toCentre);
    SearchSphere_t result;
    CSphere_t_operatorAssign_004A17C0(sphere,
                                      (CSphere_t*)SearchSphere_t_Constructor_0043EA00(&result, &centre, radius));
}

// Returns the eye position and the four far corners in world space.
// @fn 0x004D42D0 void(ecx,s0,s1,s2,s3,s4)
extern "C" void ViewFrustum_t_GetCorners_004D42D0(ViewFrustum_t* self, Vec4* eye, Vec4* topLeft, Vec4* topRight,
                                                  Vec4* bottomRight, Vec4* bottomLeft)
{
    *eye = *(const Vec4*)self->matrix->m[3];
    FrustumExtents extents;
    GetExtents(self, &extents);

    Vec4 left = Negated(&extents.right);
    Vec4 side = Sum(&left, &extents.up);
    Vec4 toCorner = Sum(&side, &extents.forward);
    *topLeft = Sum(&toCorner, eye);

    side = Sum(&extents.right, &extents.up);
    toCorner = Sum(&side, &extents.forward);
    *topRight = Sum(&toCorner, eye);

    side = Difference(&extents.right, &extents.up);
    toCorner = Sum(&side, &extents.forward);
    *bottomRight = Sum(&toCorner, eye);

    left = Negated(&extents.right);
    side = Difference(&left, &extents.up);
    toCorner = Sum(&side, &extents.forward);
    *bottomLeft = Sum(&toCorner, eye);
}

// ---------------------------------------------------------------------------------------------
// Skinned models

// Whether a bone is in a list of bones with a base pose. The player uses the whole list, other
// characters only the two bones named.
template <int32_t N>
static bool HasBasePose(const int32_t (&bones)[N], int32_t boneId, bool isPlayer, int32_t boneA, int32_t boneB)
{
    for (int32_t i = 0; i < N; i++) {
        if (bones[i] == boneId && (isPlayer || boneId == boneA || boneId == boneB)) {
            return true;
        }
    }
    return false;
}

// Works out each bone's resting place relative to its parent from the skin's inverse bone
// matrices, and stores it in the skeleton's keys and in the animation data. The name is a wrong
// guess: no boxes are involved. The root bone (0) is left alone.
// @fn 0x004E36D0 void(s0,s1,s2)
extern "C" void BuildSkinBoneBoxes_004E36D0(CEntity* entity, Clump_t* clump, Clump_t* target)
{
    bool isPlayer = entity != nullptr && entity->classFlags == kClassPlayer;
    bool isPed = entity != nullptr && (entity->classFlags & kClassPedBits) == kClassPedBits;

    Clump_t_AttachHierarchy_005BBEE0(clump);
    Hierarchy_t* hierarchy = clump->hierarchy;
    if (hierarchy == nullptr) {
        return;
    }
    InitClumpFrames_004ABE80(clump, target);
    CAnimBlendClumpData_t* animData = (CAnimBlendClumpData_t*)clump->extraData;
    void* skin = Clump_t_GetSkinData_005BBEC0(clump);
    if (skin == nullptr) {
        return;
    }

    int32_t parentStack[kMaxBoneDepth];
    int32_t* stackTop = parentStack;  // the first entry stays unused
    int32_t parent = 0;
    for (int32_t i = 1; i < hierarchy->numBones; i++) {
        Matrix boneToModel = {};
        boneToModel.m[3][3] = 1.0f;
        Matrix boneToParent = {};
        boneToParent.m[3][3] = 1.0f;
        int32_t boneId = clump->hierarchy->bones[i].id;

        Matrix_Invert_0057F450(&boneToModel, SkinMatrices_t_GetBoneMatrix_005C9F00(skin, i), false);
        Matrix_Multiply_00403418(&boneToParent, &boneToModel, SkinMatrices_t_GetBoneMatrix_005C9F00(skin, parent));
        Quat rotation;
        Quat_SetFromMatrix_0057F770(&rotation, &boneToParent);
        rotation.x = -rotation.x;
        rotation.y = -rotation.y;
        rotation.z = -rotation.z;
        const float* translation = boneToParent.m[3];
        Hierarchy_t_PackBoneKey_005BB8E0(Hierarchy_t_GetBoneKey_005BB830(clump, i), &rotation, translation);

        bool useForFull = false;
        bool useForPartial = false;
        if (isPed) {
            useForPartial = HasBasePose(g_PartialPoseBones_00697EB4, boneId, isPlayer, 1003, 1057);
            if (!useForPartial) {
                useForFull = HasBasePose(g_FullPoseBones_00697E60, boneId, isPlayer, 1023, 1077);
            }
        }
        CAnimBlendClumpData_t_SetFrame_004AB540(animData, i, &rotation, translation, useForFull, useForPartial);

        uint16_t flags = AT(uint16_t, &hierarchy->bones[i], 0x2);
        if (flags & kBonePushParent) {
            *++stackTop = parent;
        }
        if (flags & kBonePopParent) {
            parent = *stackTop--;
        } else {
            parent = i;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Light entities

// Writes the light's settings and returns the number of bytes written.
// @fn 0x0052D130 eax(ecx,s0)
extern "C" int32_t CEntityLight_SaveSettings_0052D130(CEntityLight* self, void** cursor)
{
    int32_t bytes = CEntity_SaveSettings_004E1B80(self, cursor);
    CInstanceDataWriter_t writer;
    CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(&writer, cursor);

    const Light_t* light = (const Light_t*)self->light;
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Light Type", light ? light->type : 6);
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Is Real Light", self->isRealLight);
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Switch On By Default", self->onByDefault);

    light = (const Light_t*)self->light;
    float coneAngle = light ? light->coneAngle : 0.0f;
    uint32_t coneDegrees = (uint32_t)(int64_t)(coneAngle * 180.0 / kPi);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Cone Angle", coneDegrees);
    light = (const Light_t*)self->light;
    float radius = light ? light->radius : 0.0f;
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Attenuation Radius", (uint32_t)(int64_t)radius);

    bytes += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "Colour: Red", self->colour[0]);
    bytes += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "Colour: Green", self->colour[1]);
    bytes += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "Colour: Blue", self->colour[2]);
    uint32_t affects = self->affectsMaskDefault;
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Affects Objects", (affects & 1) != 0);
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Affects Map", (affects & 2) != 0);
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Creates Character Shadows",
                                                          self->createsCharacterShadows);
    // The original's slip: loading looks for "Has Lensflare", so this setting is lost.
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Has Lens Flare", self->hasLensFlare);
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Light Fog", self->lightFog);
    bytes += CInstanceDataWriter_t_WriteFloatParam_005877E0(&writer, "Lensflare Size", self->lensFlareSize);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Lensflare Intensity", self->lensFlareIntensity);
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Has Searchlight Cone", self->hasSearchlightCone);

    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Light Effect Type", self->effectType);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Effect Duration", self->effectDuration);
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Switch Off After Duration",
                                                          self->switchOffAfterDuration);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Flicker/Strobe On Time in ms", self->flickerOnTime);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Flicker/Strobe Off Time in ms",
                                                         self->flickerOffTime);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Fade In Time in ms", self->fadeInTime);
    bytes += CInstanceDataWriter_t_WriteIntParam_005877A0(&writer, "Fade Out Time", self->fadeOutTime);
    bytes += CInstanceDataWriter_t_WriteBoolParam_00587820(&writer, "Fade Continously", self->fadeContinuously);
    NullStub_004E1150();  // the writer's empty destructor
    return bytes;
}

// Reads the light's settings, in the current form ("Light Type") or an older one ("Type").
// A light without a radius affects nothing.
// The original does not give coneDegrees, radius, value, colour, affectsObjects and affectsMap a
// value first: if the level leaves them out, they are whatever was on the stack (for
// affectsObjects, the low byte of the `settings` pointer, whose place it shares).
// @fn 0x0052D950 void(ecx,s0)
extern "C" void CEntityLight_LoadSettings_0052D950(CEntityLight* self, CInstanceData_t* settings)
{
    int32_t type = -1;
    uint32_t coneDegrees;
    uint32_t radius;
    int32_t value;
    Vec4 colour;
    uint8_t affectsObjects = (uint8_t)(uintptr_t)settings;
    bool affectsMap;

    CEntity_LoadSettings_004E1A70(self, settings);
    if (CInstanceData_t_GetInt_00586DE0(settings, "Light Type", &type)) {
        CEntityLight_SetLightType_0052D810(self, type);
        CInstanceData_t_GetBool_00586D50(settings, "Is Real Light", &self->isRealLight);
        CInstanceData_t_GetBool_00586D50(settings, "Switch On By Default", &self->onByDefault);
        CInstanceData_t_GetInt_00586DE0(settings, "Cone Angle", &coneDegrees);
        CEntityLight_SetConeAngle_0052D100(self, (float)coneDegrees);
        CInstanceData_t_GetInt_00586DE0(settings, "Attenuation Radius", &radius);
        CEntityLight_SetRadius_0052D0E0(self, (float)radius);
        CInstanceData_t_GetFloat_00586E80(settings, "Colour: Red", &colour.x);
        CInstanceData_t_GetFloat_00586E80(settings, "Colour: Green", &colour.y);
        CInstanceData_t_GetFloat_00586E80(settings, "Colour: Blue", &colour.z);
        CInstanceData_t_GetBool_00586D50(settings, "Affects Objects", (bool*)&affectsObjects);
        CInstanceData_t_GetBool_00586D50(settings, "Affects Map", &affectsMap);
        CInstanceData_t_GetBool_00586D50(settings, "Creates Character Shadows", &self->createsCharacterShadows);
        CInstanceData_t_GetBool_00586D50(settings, "Has Lensflare", &self->hasLensFlare);
        CInstanceData_t_GetBool_00586D50(settings, "Light Fog", &self->lightFog);
        CInstanceData_t_GetFloat_00586E80(settings, "Lensflare Size", &self->lensFlareSize);
        CInstanceData_t_GetInt_00586DE0(settings, "Lensflare Intensity", &self->lensFlareIntensity);
        CInstanceData_t_GetBool_00586D50(settings, "Has Searchlight Cone", &self->hasSearchlightCone);

        CInstanceData_t_GetInt_00586DE0(settings, "Light Effect Type", &value);
        self->effectType = value;
        // Without a duration, the effect type is taken for it.
        CInstanceData_t_GetInt_00586DE0(settings, "Effect Duration", &value);
        self->effectDuration = value;
        self->effectTimeLeft = value;
        AT(int32_t, self, 0x1D8) = 0;
        CInstanceData_t_GetBool_00586D50(settings, "Switch Off After Duration", &self->switchOffAfterDuration);
        CInstanceData_t_GetInt_00586DE0(settings, "Flicker/Strobe On Time in ms", &self->flickerOnTime);
        CInstanceData_t_GetInt_00586DE0(settings, "Flicker/Strobe Off Time in ms", &self->flickerOffTime);
        CInstanceData_t_GetInt_00586DE0(settings, "Fade In Time in ms", &self->fadeInTime);
        CInstanceData_t_GetInt_00586DE0(settings, "Fade Out Time", &self->fadeOutTime);
        CInstanceData_t_GetBool_00586D50(settings, "Fade Continously", &self->fadeContinuously);
    } else if (CInstanceData_t_GetInt_00586DE0(settings, "Type", &type)) {
        CEntityLight_SetLightType_0052D810(self, type);
        CInstanceData_t_GetInt_00586DE0(settings, "Cone Angle", &coneDegrees);
        g_LightsChanged_00788BE0 = 1;
        ((Light_t*)self->light)->coneAngle = (float)(coneDegrees * kPi / 180.0);
        CInstanceData_t_GetInt_00586DE0(settings, "Radius", &radius);
        g_LightsChanged_00788BE0 = 1;
        ((Light_t*)self->light)->radius = (float)radius;
        CInstanceData_t_GetFloat_00586E80(settings, "Colour: Red", &colour.x);
        CInstanceData_t_GetFloat_00586E80(settings, "Colour: Green", &colour.y);
        CInstanceData_t_GetFloat_00586E80(settings, "Colour: Blue", &colour.z);
        CInstanceData_t_GetBool_00586D50(settings, "Entity Light", (bool*)&affectsObjects);
        CInstanceData_t_GetBool_00586D50(settings, "Scene Light", &affectsMap);
        CInstanceData_t_GetBool_00586D50(settings, "Shadows", &self->createsCharacterShadows);
        CInstanceData_t_GetBool_00586D50(settings, "Static", &self->isStatic);
        CInstanceData_t_GetBool_00586D50(settings, "Flickering", &self->flickering);
        CInstanceData_t_GetBool_00586D50(settings, "Lens Flare", &self->hasLensFlare);
        CInstanceData_t_GetBool_00586D50(settings, "Light Fog", &self->lightFog);
        CInstanceData_t_GetFloat_00586E80(settings, "Size", &self->lensFlareSize);
        CInstanceData_t_GetInt_00586DE0(settings, "Intensity", &self->lensFlareIntensity);
    }

    colour.w = 1.0f;
    CEntityLight_SetColour_00403201(self, &colour);

    self->affectsMask = 0;
    if (affectsObjects != 0) {
        self->affectsMask = 1;
    }
    if (affectsMap) {
        self->affectsMask |= 2;
    }
    if (radius == 0) {
        self->affectsMask = 0;
    }
    self->affectsMaskDefault = self->affectsMask;

    if (self->lensFlareSize > 10.0f) {
        self->lensFlareSize = 1.0f;
    }
    if ((uint32_t)self->lensFlareIntensity > 256) {
        self->lensFlareIntensity = 196;
    }
}
