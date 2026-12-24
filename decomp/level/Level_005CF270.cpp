// Draws the sky box around the camera and places the sun's light.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/crt.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LevelSettings_t.h"

enum {
    kState_DepthTest = 6,
    kState_DepthWrite = 8,
    kState_Fog = 21,
    kState_Lighting = 31,

    kTypeDontLight = 0x100,  // DONT_LIGHT in the type data file
};

extern "C" {
extern CEntity* g_Skybox_00757544;
extern Camera_t* g_Camera_00789488;
extern LevelSettings_t g_LevelSettings_00789510;
extern bool g_SunlightCreated_0078B2A4;
extern const char* g_SunlightName_006D490C;  // "SUNLIGHT"

int32_t SetRenderState_0060BFC0(int32_t state, word_t value);
Camera_t* Camera_t_BeginScene_005B80D0(Camera_t* self, int32_t unused);
void Matrix_SetIdentity_0057E390(void* self);
void Matrix_SetTranslate_0057E480(Matrix* self, const Vec4* position);
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec3* axis, float angle);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
void Frame_t_MarkDirty_005C0820(Frame_t* self);
void Clump_t_ShowAllAtomics_005BBFA0(Clump_t* self);
void Clump_t_Render_005BC0F0(Clump_t* self, uint32_t lights, int32_t a2);
void CreateSunlight_005CEF20(CEntity* sky);
void CCoronas_t_RegisterLevelLights_005E9820();
CEntity* FindEntityByName_004EC530(const char* name);
void CCoronas_t_UpdateFromLight_005E8950(const CEntityLight* light);
}
// @abi 0x0060BFC0 eax(s0,s1)
// @abi 0x005B80D0 eax(ecx,s0)
// @abi 0x0057E390 void(ecx)
// @abi 0x0057E480 void(ecx,s0)
// @abi 0x0057F6A0 void(ecx,s0,s1)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x005C0820 void(ecx)
// @abi 0x005BBFA0 void(ecx)
// @abi 0x005BC0F0 void(ecx,s0,s1)
// @abi 0x005CEF20 void(s0)
// @abi 0x005E9820 void()
// @abi 0x004EC530 eax(s0)
// @abi 0x005E8950 void(s0)

static float ToRadians(float degrees)
{
    return (float)((double)degrees * (double)3.14159274f / 180.0);
}

static Frame_t* RootFrame(CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame;
}

static const Vec4* CameraPosition()
{
    return (const Vec4*)((Frame_t*)g_Camera_00789488->frame)->local.m[3];
}

// Draws the sky box centred just below the camera, behind everything else (no depth, fog or lighting).
// If the level sets a light direction and wants the flare, also moves the sun's light to its place in the sky,
// creating it the first time.
// @fn 0x005CF270 void()
extern "C" void RenderSkybox_005CF270()
{
    CEntity* sky = g_Skybox_00757544;
    if (sky == nullptr) {
        return;
    }

    SetRenderState_0060BFC0(kState_DepthTest, 0);
    SetRenderState_0060BFC0(kState_DepthWrite, 0);
    SetRenderState_0060BFC0(kState_Fog, 0);
    SetRenderState_0060BFC0(kState_Lighting, 0);

    // A far clip of its own, so that the level's does not cut the box off.
    Camera_t* camera = g_Camera_00789488;
    float savedFarClip = camera->farClip;
    camera->farClip = 1000.0f;
    Camera_t_BeginScene_005B80D0(camera, 0);

    Matrix_SetIdentity_0057E390(&RootFrame(sky)->local);
    Vec4 position = {0.0f, -0.05f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&position, &position, CameraPosition());
    Matrix_SetTranslate_0057E480(&RootFrame(sky)->local, &position);
    Vec4 axis = {1.0f, 0.0f, 0.0f, 0.0f};
    Matrix_Rotate_0057F6A0(&RootFrame(sky)->local, (const Vec3*)&axis, 0.0f);
    Frame_t_MarkDirty_005C0820(RootFrame(sky));

    Clump_t_ShowAllAtomics_005BBFA0((Clump_t*)sky->clump);
    bool lit = (((CTypeData*)sky->typeData)->flags & kTypeDontLight) == 0;
    Clump_t_Render_005BC0F0((Clump_t*)sky->clump, lit, 0);

    camera->farClip = savedFarClip;
    Camera_t_BeginScene_005B80D0(camera, 0);
    SetRenderState_0060BFC0(kState_DepthWrite, 1);
    SetRenderState_0060BFC0(kState_DepthTest, 1);

    if (!g_LevelSettings_00789510.hasLightDirection || g_LevelSettings_00789510.enableSkyboxFlare == 0) {
        return;
    }

    float azimuth = ToRadians(g_LevelSettings_00789510.lightAzimuth);
    Vec4 toSun;
    toSun.w = 0.0f;
    toSun.x = (float)cos(azimuth);
    toSun.y = (float)sin(ToRadians(g_LevelSettings_00789510.lightInclination));
    toSun.z = (float)sin(azimuth);
    Vec3_Scale_0060D860(&toSun, &toSun, g_LevelSettings_00789510.skyboxFlareDistance);

    Vec4 cameraPosition = *CameraPosition();
    Vec4 sunPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sunPosition, &cameraPosition, &toSun);

    if (!g_SunlightCreated_0078B2A4) {
        CreateSunlight_005CEF20(sky);
        CCoronas_t_RegisterLevelLights_005E9820();
    }
    CEntityLight* sun = (CEntityLight*)FindEntityByName_004EC530(g_SunlightName_006D490C);
    if (sun != nullptr) {
        sun->position[0] = sunPosition.x;
        sun->position[1] = sunPosition.y;
        sun->position[2] = sunPosition.z;
        sun->position[3] = sunPosition.w;
        CCoronas_t_UpdateFromLight_005E8950(sun);
    }
}
