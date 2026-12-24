// Pieces around the renderer: Direct3D capability checks, light entities, the shadow plane, screen
// size, texture lookup for the menus, entity fading, and small camera wrappers.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/FadedEntityRenderer_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/ScreenInfo_t.h"
#include "mh2/classes/TextureDictionary_t.h"
#include "mh2/classes/TextureManager_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/World_t.h"
#include "mh2/classes/neo_CShadowPlane.h"
#include "mh2/classes/neo_EntityFadeController.h"

// What DXUTGetDeviceSettings returns by value; only the field used here is named.
struct DXUTDeviceSettings {
    uint8_t unk_0[0xC];
    uint32_t adapterFormat;  // D3DFORMAT
    uint8_t unk_10[0x50];
};
MH2_SIZE(DXUTDeviceSettings, 0x60);

// The start of D3DCAPS9
struct DeviceCaps {
    uint32_t deviceType;
    uint32_t adapterOrdinal;
};

struct BoundingSphere {
    Vec4 centre;
    float radius;
};
MH2_SIZE(BoundingSphere, 0x14);

enum {
    kMaxChangedLights = 32,
    kMaxNearLights = 10,
    kMaxContextIcons = 16,
    kLightType_None = 6,
    kLight_AffectsAll = 3,       // Light_t::flags: 1 objects, 2 map
    kEntityFlag_Removed = 2,
    kEntityClass_PedHead = 0x1000001,
    kState_DepthTest = 6,
    kState_DepthWrite = 8,
    kState_AlphaTest = 14,
};

extern "C" {
extern void* g_ActiveLightList_00706508;  // light list of the entity being drawn
extern int32_t g_ActiveLightsPresent_0070650C;
extern int32_t g_LightsChanged_00788BE0;
extern Light_t* g_EntityLight_00788BEC;
extern uint8_t g_IsLevelStreamed_00789461;
extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern int32_t g_ScreenWidth_0079BF3C;
extern int32_t g_ScreenHeight_0079BF40;

// Lights whose set of lit hunters has to be worked out again this frame
extern CEntityLight* g_ChangedLights_00759088[kMaxChangedLights];
extern uint32_t g_NumChangedLights_00759160;
// Lights that are on this frame, with their distance to the camera
extern CEntityLight* g_NearLights_00759108[kMaxNearLights];
extern float g_NearLightDistances_00759130[kMaxNearLights];
extern uint32_t g_NumNearLights_0075915C;
extern Vec4 g_LightViewPoint_00759164;  // four units in front of the camera

extern FadedEntityRenderer_t g_FadedEntityRenderer_0076DCEC;
extern uint32_t g_FadedEntityRendererGuard_0076DD18;
extern uint8_t vt_CEntityLight_00661174[];

// @abi 0x0041E650 eax()
void* DXUTGetD3D9Object_0041E650();
// @abi 0x007A6A10 eax()
const DeviceCaps* DXUTGetD3D9DeviceCaps_007A6A10();
// @abi 0x007A6F00 eax(s0)
DXUTDeviceSettings* DXUTGetDeviceSettings_007A6F00(DXUTDeviceSettings* result);

// @abi 0x004D40A0 eax(ecx,s0,s1)
int32_t ViewFrustum_t_ContainsSphere_004D40A0(ViewFrustum_t* self, const BoundingSphere* sphere, float* nearest);
// @abi 0x004D41B0 eax(ecx,s0,s1)
int32_t ViewFrustum_t_ContainsPoint_004D41B0(ViewFrustum_t* self, const Vec3* point, float* nearest);
// @abi 0x005B7730 eax(s0)
int32_t TestSphereFrustumPlanes_005B7730(const BoundingSphere* sphere);
// @abi 0x00522BD0 void(ecx,s0)
void SetViewWindow_00522BD0(Camera_t* self, const Vec2* window);
// @abi 0x00606C40 al()
bool CVideo_t_IsInScene_00606C40();
// @abi 0x00606C60 void()
void CVideo_t_RunPostEffects_00606C60();

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x005C0C60 eax(ecx,s0)
Light_t* Light_t_Construct_005C0C60(Light_t* self, word_t frame);
// @abi 0x005C31C0 eax(s0:b)
World_t* GetWorld_005C31C0(bool mainWorld);
// @abi 0x005CF800 void(ecx,s0)
void World_t_AddLight_005CF800(World_t* self, Light_t* light);
// @abi 0x005CF530 void(ecx,s0)
void World_t_RemoveLight_005CF530(World_t* self, Light_t* light);
// @abi 0x0052DDA0 void(ecx)
void CEntityLight_UpdateEffect_0052DDA0(CEntityLight* self);
// @abi 0x0052E6E0 void(ecx)
void CEntityLight_BuildAffectedHunters_0052E6E0(CEntityLight* self);
// @abi 0x0052E960 void(ecx)
void CEntityLight_Dtor_0052E960(CEntityLight* self);

// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* v, float scale);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);

// @abi 0x004E36D0 void(s0,s1,s2)
void BuildSkinBoneBoxes_004E36D0(CEntity* entity, Clump_t* clump, void* clumpData);
// @abi 0x004E6750 eax(ecx,s0)
CEntity* CEntity_Constructor_004E6750(CEntity* self, void* typeData);
// @abi 0x004E4B20 void(ecx)
void CEntity_PreUpdate_004E4B20(CEntity* self);
// @abi 0x004E5D90 void(ecx)
void CEntity_Render_004E5D90(CEntity* self);
// @abi 0x004E8280 void(ecx)
void CEntity_UpdateSectorAndGrid_004E8280(CEntity* self);
// @abi 0x004E8350 void(ecx,s0)
void CEntity_PlaceInWorld_004E8350(CEntity* self, void* placement);
// @abi 0x004EC530 eax(s0)
CEntity* FindEntityByName_004EC530(const char* name);
// @abi 0x004F7020 void(ecx,s0:b)
void CCharacter_UpdateLightingFromGround_004F7020(CCharacter* self, bool force);

// @abi 0x00418050 void()
void Graph_ClearDynamicLightNodes_00418050();
// @abi 0x00414ED0 eax()
PtrList_t* Graph_GetDynamicLightNodes_00414ED0();
// @abi 0x00417F70 void()
void Graph_UpdateDynamicLights_00417F70();
// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(LinkedList_t* self, LinkedListNode_t* node);

// @abi 0x00588CA0 eax(ecx,s0)
void* CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(CInstanceDataWriter_t* self, void* cursor);
// @abi 0x00587760 eax(ecx,s0,s1)
int32_t CInstanceDataWriter_t_WriteStringParam_00587760(CInstanceDataWriter_t* self, const char* name,
                                                        const char* value);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x0053A990 void(ecx)
void CShadowPlane_Dtor_0053A990(neo_CShadowPlane* self);

// @abi 0x00404BFC eax()
int32_t SaveProfile_t_GetWidescreen_00404BFC();
// @abi 0x005C3A70 void()
void SetGameViewWindow_005C3A70();
// @abi 0x005C3B30 void()
void SetFullViewWindow_005C3B30();
// @abi 0x005CA510 eax(ecx,s0)
Texture_t* TextureDictionary_t_FindTexture_005CA510(TextureDictionary_t* self, const char* name);

// @abi 0x00584070 void(ecx)
void EntityFadeController_Dtor_00584070(neo_EntityFadeController* self);
// @abi 0x005841A0 st0(ecx)
float EntityFadeController_GetAlpha_005841A0(neo_EntityFadeController* self);
// @abi 0x0060B610 void(s0)
void Begin2D_0060B610(int32_t a1);
// @abi 0x0060BFC0 void(s0,s1)
void SetRenderState_0060BFC0(int32_t state, word_t value);
// @abi 0x005BBD50 void(ecx,s0,s1:b,s2,s3)
void Clump_t_RenderLit_005BBD50(Clump_t* self, int32_t alpha, uint8_t lights, int32_t a3, int32_t a4);
// @abi 0x00587A90 eax(ecx)
void* FadedEntityRenderer_t_FadedEntityRenderer_t_00587A90(FadedEntityRenderer_t* self);
void StaticDtorFadedEntityRenderer_00636B10();
}

static inline Light_t* LightOf(CEntityLight* entity)
{
    return (Light_t*)entity->light;
}

static inline const float* PositionOf(const Frame_t* frame)
{
    return frame->local.m[3];
}

// ---------------------------------------------------------------------------------------------
// Direct3D capability checks
// ---------------------------------------------------------------------------------------------

// Whether resources of this type can use the format on the current adapter.
// @fn 0x00403142 al(s0,s1)
extern "C" bool IsDeviceFormatSupported_00403142(uint32_t resourceType, uint32_t format)
{
    void* d3d = DXUTGetD3D9Object_0041E650();
    if (d3d == nullptr) {
        return false;
    }
    const DeviceCaps* caps = DXUTGetD3D9DeviceCaps_007A6A10();
    DXUTDeviceSettings result;
    DXUTDeviceSettings settings = *DXUTGetDeviceSettings_007A6F00(&result);
    // IDirect3D9::CheckDeviceFormat
    return CallStd<int32_t>(VFUNC(d3d, 0x28), d3d, caps->adapterOrdinal, caps->deviceType, settings.adapterFormat,
                            (uint32_t)0, resourceType, format) >= 0;
}

// Whether the current adapter can do this kind of multisampling in full screen.
// @fn 0x0040A510 al(s0)
extern "C" bool IsMultiSampleTypeSupported_0040A510(uint32_t multiSampleType)
{
    void* d3d = DXUTGetD3D9Object_0041E650();
    if (d3d == nullptr) {
        return false;
    }
    const DeviceCaps* caps = DXUTGetD3D9DeviceCaps_007A6A10();
    DXUTDeviceSettings result;
    DXUTDeviceSettings settings = *DXUTGetDeviceSettings_007A6F00(&result);
    // IDirect3D9::CheckDeviceMultiSampleType, not windowed, quality levels not wanted
    return CallStd<int32_t>(VFUNC(d3d, 0x2C), d3d, caps->adapterOrdinal, caps->deviceType, settings.adapterFormat,
                            (int32_t)0, multiSampleType, (void*)nullptr) >= 0;
}

// ---------------------------------------------------------------------------------------------
// View frustum
// ---------------------------------------------------------------------------------------------

// @fn 0x004D4770 eax(ecx,s0)
extern "C" int32_t ViewFrustum_t_IsSphereVisible_004D4770(ViewFrustum_t* self, const BoundingSphere* sphere)
{
    float nearest = 3.4028234663852886e+38f;
    return ViewFrustum_t_ContainsSphere_004D40A0(self, sphere, &nearest);
}

// @fn 0x004D4790 eax(ecx,s0)
extern "C" int32_t ViewFrustum_t_IsPointVisible_004D4790(ViewFrustum_t* self, const Vec3* point)
{
    float nearest = 3.4028234663852886e+38f;
    return ViewFrustum_t_ContainsPoint_004D41B0(self, point, &nearest);
}

// ---------------------------------------------------------------------------------------------
// Lights
// ---------------------------------------------------------------------------------------------

// @fn 0x004E2460 void()
extern "C" void ResetActiveLights_004E2460()
{
    g_ActiveLightList_00706508 = nullptr;
    g_ActiveLightsPresent_0070650C = 0;
}

// @fn 0x004E39A0 void(ecx,s0,s1)
extern "C" void BuildSkinBoneBoxesThunk_004E39A0(CEntity* self, Clump_t* clump, void* clumpData)
{
    BuildSkinBoneBoxes_004E36D0(self, clump, clumpData);
}

// Makes a light of type 0 (directional).
// @fn 0x0052D040 eax()
extern "C" Light_t* Light_Create_0052D040()
{
    Light_t* light = (Light_t*)Mem_Alloc_00580ED0(sizeof(Light_t));
    if (light == nullptr) {
        return nullptr;
    }
    return Light_t_Construct_005C0C60(light, 0);
}

// @fn 0x0052D060 eax(ecx)
extern "C" int32_t CEntityLight_GetLightType_0052D060(CEntityLight* self)
{
    Light_t* light = LightOf(self);
    if (light == nullptr) {
        return kLightType_None;
    }
    return light->type;
}

// Sets the light's colour now and keeps it as the colour the effects work from.
// @fn 0x00403201 void(ecx,s0)
extern "C" void CEntityLight_SetColour_00403201(CEntityLight* self, const Vec4* colour)
{
    Light_t* light = LightOf(self);
    if (light != nullptr) {
        g_LightsChanged_00788BE0 = 1;
        *(Vec4*)light->colour = *colour;
    }
    *(Vec4*)self->colour = *colour;
}

// @fn 0x0052D0E0 void(ecx,s0)
extern "C" void CEntityLight_SetRadius_0052D0E0(CEntityLight* self, float radius)
{
    Light_t* light = LightOf(self);
    if (light != nullptr) {
        g_LightsChanged_00788BE0 = 1;
        light->radius = radius;
    }
}

// The angle is given in degrees; the light keeps radians.
// @fn 0x0052D100 void(ecx,s0)
extern "C" void CEntityLight_SetConeAngle_0052D100(CEntityLight* self, float degrees)
{
    Light_t* light = LightOf(self);
    if (light != nullptr) {
        g_LightsChanged_00788BE0 = 1;
        light->coneAngle = (float)(degrees * 3.1415927410125732 / 180.0);
    }
}

// Switches the light on, fading in from black if it was off. Does nothing once the
// entity is damaged: 0xF0, useLowDetail in the header, also holds the damage state.
// @fn 0x0052D410 void(ecx)
extern "C" void CEntityLight_TurnOn_0052D410(CEntityLight* self)
{
    if (self->useLowDetail > 0) {
        return;
    }
    self->fadingIn = true;
    self->fadingOut = false;
    if (!self->isOn) {
        Light_t* light = LightOf(self);
        light->colour[0] = 0.0f;
        light->colour[1] = 0.0f;
        light->colour[2] = 0.0f;
        light->colour[3] = 0.0f;
    }
    self->isOn = true;
    if (self->coneEffect != nullptr) {
        AT(bool, self->coneEffect, 0) = true;
    }
    if (!g_IsLevelStreamed_00789461) {
        World_t_AddLight_005CF800(GetWorld_005C31C0(true), LightOf(self));
    }
    CEntityLight_UpdateEffect_0052DDA0(self);
}

// Starts fading the light out.
// @fn 0x0052D490 void(ecx)
extern "C" void CEntityLight_TurnOff_0052D490(CEntityLight* self)
{
    self->fadingOut = true;
    self->fadingIn = false;
    if (!g_IsLevelStreamed_00789461) {
        Light_t* light = LightOf(self);
        if (light->world != nullptr) {
            World_t_RemoveLight_005CF530(light->world, light);
        }
    }
    CEntityLight_UpdateEffect_0052DDA0(self);
}

// Empties the per-frame light lists and works out the point in front of the camera.
// @fn 0x0052D4D0 void()
extern "C" void BeginLightFrame_0052D4D0()
{
    g_NumNearLights_0075915C = 0;
    g_NumChangedLights_00759160 = 0;
    g_LightViewPoint_00759164 = *(const Vec4*)((Frame_t*)g_Camera_00789488->frame)->local.m[3];
    Vec4 forward = *(const Vec4*)((Frame_t*)g_Camera_00789488->frame)->local.m[2];
    Vec3_Scale_0060D860(&forward, &forward, 4.0f);
    Vec3_Add_0060D800(&g_LightViewPoint_00759164, &g_LightViewPoint_00759164, &forward);
}

// @fn 0x0052D570 void(ecx)
extern "C" void CEntityLight_AddToChangedList_0052D570(CEntityLight* self)
{
    if (g_NumChangedLights_00759160 < kMaxChangedLights) {
        g_ChangedLights_00759088[g_NumChangedLights_00759160] = self;
        g_NumChangedLights_00759160++;
    }
}

// @fn 0x0052E620 eax(ecx,s0)
extern "C" CEntityLight* CEntityLight_CEntityLight_0052E620(CEntityLight* self, void* typeData)
{
    CEntity_Constructor_004E6750(self, typeData);
    self->vtable = (void**)vt_CEntityLight_00661174;
    self->light = nullptr;
    self->parent = nullptr;
    for (int32_t i = 3; i >= 0; i--) {
        self->parentOffset[i] = 0.0f;
    }
    self->isRealLight = false;
    self->isOn = false;
    self->wasOn = false;
    (&AT(uint8_t, self, 0x229))[0] = 0;
    self->onByDefault = false;
    self->hasSearchlightCone = false;
    for (int32_t i = 3; i >= 0; i--) {
        self->position[i] = 0.0f;
    }
    self->affectedValid = 0;
    PtrList_t* hunters = (PtrList_t*)self->affectedHunters;
    hunters->count = 0;
    hunters->head = nullptr;
    hunters->tail = nullptr;
    hunters->cursor = nullptr;
    self->visible = true;
    self->coneEffect = nullptr;
    // all the effect settings, from effectType up to parent
    memset(&self->effectType, 0, offsetof(CEntityLight, parent) - offsetof(CEntityLight, effectType));
    return self;
}

// The hunters this light shines on; the list is built the first time it is asked for.
// @fn 0x0052E8B0 eax(ecx)
extern "C" PtrList_t* CEntityLight_GetAffectedHunters_0052E8B0(CEntityLight* self)
{
    if (self->affectedValid == 0) {
        CEntityLight_BuildAffectedHunters_0052E6E0(self);
    }
    return (PtrList_t*)self->affectedHunters;
}

static bool ListContains(const PtrList_t* list, const void* data)
{
    for (const PtrListNode_t* node = list->head; node != nullptr; node = node->next) {
        if (node->data == data) {
            return true;
        }
    }
    return false;
}

// Merges what the changed lights shine on into the path graph's list of lit nodes, updates the
// graph and empties the list of changed lights.
// @fn 0x0052E8D0 void()
extern "C" void UpdateHuntersInChangedLights_0052E8D0()
{
    if (g_NumChangedLights_00759160 == 0) {
        return;
    }
    if (g_Player_00789490 != nullptr) {
        CCharacter_UpdateLightingFromGround_004F7020((CCharacter*)g_Player_00789490, false);
    }
    Graph_ClearDynamicLightNodes_00418050();
    PtrList_t* litNodes = Graph_GetDynamicLightNodes_00414ED0();
    for (uint32_t i = 0; i < g_NumChangedLights_00759160; i++) {
        PtrList_t* affected = CEntityLight_GetAffectedHunters_0052E8B0(g_ChangedLights_00759088[i]);
        for (PtrListNode_t* node = affected->head; node != nullptr; node = node->next) {
            void* data = node->data;
            if (!ListContains(litNodes, data)) {
                PtrList_t_PushFront_00556F10(litNodes, data);
            }
        }
    }
    Graph_UpdateDynamicLights_00417F70();
    g_NumChangedLights_00759160 = 0;
}

// @fn 0x0052EA50 void(ecx)
extern "C" void CEntityLight_PreUpdate_0052EA50(CEntityLight* self)
{
    CEntityLight_UpdateEffect_0052DDA0(self);
    if (self->isOn) {
        LightOf(self)->flags = self->affectsMask;
        if (g_IsLevelStreamed_00789461 && g_NumNearLights_0075915C < kMaxNearLights) {
            g_NearLights_00759108[g_NumNearLights_0075915C] = self;
            Vec4 toCamera = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Sub_0060D830(&toCamera, PositionOf((Frame_t*)g_Camera_00789488->frame),
                              PositionOf(((Clump_t*)self->clump)->rootFrame));
            float distance = Vec3_Length_0060DA40(&toCamera);
            g_NearLightDistances_00759130[g_NumNearLights_0075915C] = distance;
            g_NumNearLights_0075915C++;
        }
    } else {
        LightOf(self)->flags = 0;
    }
    CEntityLight_AddToChangedList_0052D570(self);
    CEntityLight_BuildAffectedHunters_0052E6E0(self);
    UpdateHuntersInChangedLights_0052E8D0();
    CEntity_PreUpdate_004E4B20(self);
}

// @fn 0x0052ED50 eax(ecx,s0:b)
extern "C" CEntityLight* CEntityLight_ScalarDeletingDtor_0052ED50(CEntityLight* self, uint8_t flags)
{
    CEntityLight_Dtor_0052E960(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---------------------------------------------------------------------------------------------
// Shadow plane: a flat shadow that is only as strong as the light it reacts to
// ---------------------------------------------------------------------------------------------

// @fn 0x0053A9B0 void(ecx,s0)
extern "C" void CShadowPlane_Spawn_0053A9B0(neo_CShadowPlane* self, void* placement)
{
    self->light = (CEntityLight*)FindEntityByName_004EC530(self->lightName);
    // The message is built whether or not the light was found, and never shown.
    char message[256];
    sprintf(message, "[ANDREAS] No light associated with shadowplane %s", self->name);
    CEntity_PlaceInWorld_004E8350(self, placement);
}

// Draws the plane without its own light shining on it, faded by how bright that light is.
// @fn 0x0053AA20 void(ecx)
extern "C" void CShadowPlane_Render_0053AA20(neo_CShadowPlane* self)
{
    if (self->flags & kEntityFlag_Removed) {
        return;
    }
    CEntityLight* lightEntity = self->light;
    if (lightEntity == nullptr || (LightOf(lightEntity)->flags & kLight_AffectsAll) == 0) {
        self->fadeAlpha = 0;
        return;
    }
    const float* colour = LightOf(lightEntity)->colour;
    float brightness = (float)(((double)colour[1] + colour[0] + colour[2]) / 3.0);
    float exponent = (float)(-brightness * 3.0);
    float darkness = (float)exp(exponent);
    float strength = (float)(1.0 - darkness);
    self->fadeAlpha = (int32_t)(strength * 200.0);

    LightOf(lightEntity)->flags &= ~(uint32_t)kLight_AffectsAll;
    CEntity_Render_004E5D90(self);
    LightOf(self->light)->flags |= kLight_AffectsAll;
}

// @fn 0x0053AB20 eax(ecx,s0)
extern "C" int32_t CShadowPlane_SaveSettings_0053AB20(neo_CShadowPlane* self, void* cursor)
{
    CInstanceDataWriter_t writer;
    CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(&writer, cursor);
    int32_t bytes = CInstanceDataWriter_t_WriteStringParam_00587760(&writer, "React_to_Light", self->lightName);
    NullStub_004E1150();  // the writer's empty destructor
    return bytes;
}

// @fn 0x0053AB60 eax(ecx,s0:b)
extern "C" neo_CShadowPlane* CShadowPlane_ScalarDeletingDtor_0053AB60(neo_CShadowPlane* self, uint8_t flags)
{
    CShadowPlane_Dtor_0053A990(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---------------------------------------------------------------------------------------------
// Screen
// ---------------------------------------------------------------------------------------------

// Sets the camera's view window from the widescreen option.
// @fn 0x00547DE0 void()
extern "C" void ApplyWidescreen_00547DE0()
{
    if (SaveProfile_t_GetWidescreen_00404BFC() == 0) {
        SetGameViewWindow_005C3A70();
    }
    if (SaveProfile_t_GetWidescreen_00404BFC() == 1) {
        SetFullViewWindow_005C3B30();
    }
}

// @fn 0x005678B0 void(ecx,s0)
extern "C" void ScreenInfo_t_SetTarget_005678B0(ScreenInfo_t* self, void* target)
{
    self->target = target;
    self->width = (float)g_ScreenWidth_0079BF3C;
    self->height = (float)g_ScreenHeight_0079BF40;
    AT(int32_t, self, offsetof(ScreenInfo_t, aspect) + 4) = 32;
    self->inverseWidth = (float)(1.0 / self->width);
    self->inverseHeight = (float)(1.0 / self->height);
    self->aspect = (float)((double)g_ScreenHeight_0079BF40 / g_ScreenWidth_0079BF3C);
}

// @fn 0x00567900 void(ecx,s0)
extern "C" void ScreenInfo_t_Init_00567900(ScreenInfo_t* self, void* target)
{
    ScreenInfo_t_SetTarget_005678B0(self, target);
    // two copies of the same pair, a position in 640-wide screen units (?)
    int32_t* pairs = &AT(int32_t, self, offsetof(ScreenInfo_t, aspect) + 8);
    pairs[2] = 636;
    pairs[0] = 636;
    pairs[3] = 50;
    pairs[1] = 50;
}

// @fn 0x0042EC26 eax()
extern "C" int32_t GetScreenWidth_0042EC26()
{
    return g_ScreenWidth_0079BF3C;
}

// ---------------------------------------------------------------------------------------------
// Texture manager
// ---------------------------------------------------------------------------------------------

// Looks the texture up in the three dictionaries in turn and stores what it finds. The folder is
// not used, and the mask name only goes into a message that is never shown.
// @fn 0x00421A41 void(ecx,s0,s1,s2,s3)
extern "C" void TextureManager_t_LoadTexture_00421A41(TextureManager_t* self, Texture_t** texture, const char* folder,
                                                      const char* name, const char* maskName)
{
    (void)folder;
    // the first dictionary is not checked for null, unlike the others
    *texture = TextureDictionary_t_FindTexture_005CA510((TextureDictionary_t*)self->dictionary0, name);
    if (*texture == nullptr) {
        if (self->dictionary1 != nullptr) {
            *texture = TextureDictionary_t_FindTexture_005CA510((TextureDictionary_t*)self->dictionary1, name);
        }
        if (*texture == nullptr && self->dictionary2 != nullptr) {
            *texture = TextureDictionary_t_FindTexture_005CA510((TextureDictionary_t*)self->dictionary2, name);
        }
    }
    char message[256];
    if (maskName != nullptr) {
        sprintf(message, "Texture loaded : \"%s\" \"%s\"", name, maskName);
    } else {
        sprintf(message, "Texture loaded : \"%s\"", name);
    }
}

// The picture for one kind of context button, or null.
// @fn 0x00569540 eax(ecx,s0)
extern "C" Texture_t* TextureManager_t_GetContextIcon_00569540(TextureManager_t* self, uint32_t icon)
{
    if (icon >= kMaxContextIcons) {
        return nullptr;
    }
    Texture_t** contextIcons = &AT(Texture_t*, self, 0x388);
    return contextIcons[icon];
}

// @fn 0x00569630 eax(ecx,s0)
extern "C" Texture_t* TextureManager_t_FindTexture_00569630(TextureManager_t* self, const char* name)
{
    Texture_t* texture = nullptr;
    if (self->dictionary0 != nullptr) {
        texture = TextureDictionary_t_FindTexture_005CA510((TextureDictionary_t*)self->dictionary0, name);
    }
    if (texture == nullptr && self->dictionary1 != nullptr) {
        texture = TextureDictionary_t_FindTexture_005CA510((TextureDictionary_t*)self->dictionary1, name);
    }
    if (texture == nullptr && self->dictionary2 != nullptr) {
        texture = TextureDictionary_t_FindTexture_005CA510((TextureDictionary_t*)self->dictionary2, name);
    }
    return texture;
}

// ---------------------------------------------------------------------------------------------
// Entity fading
// ---------------------------------------------------------------------------------------------

// @fn 0x00584140 void(ecx,s0,s1)
extern "C" void EntityFadeController_StartFade_00584140(neo_EntityFadeController* self, float targetAlpha,
                                                        float duration)
{
    if (self->entity == nullptr) {
        return;
    }
    self->isFading = true;
    self->targetAlpha = targetAlpha;
    if (self->targetAlpha < 0.0f) {
        self->targetAlpha = 0.0f;
    } else if (self->targetAlpha > 1.0f) {
        self->targetAlpha = 1.0f;
    }
    self->delta = self->targetAlpha - self->alpha;
    self->duration = duration;
}

// @fn 0x005841B0 eax(ecx,s0:b)
extern "C" neo_EntityFadeController* EntityFadeController_ScalarDeletingDtor_005841B0(neo_EntityFadeController* self,
                                                                                      uint8_t flags)
{
    EntityFadeController_Dtor_00584070(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Draws the current entity see-through, lit by its own ambient colour.
// @fn 0x00587890 void(ecx,s0)
extern "C" void FadedEntityRenderer_t_DrawEntity_00587890(FadedEntityRenderer_t* self, float alpha)
{
    CEntity_UpdateSectorAndGrid_004E8280((CEntity*)self->currentEntity);
    CallThis<void>(VFUNC(self->currentEntity, 0x34), self->currentEntity);

    CEntity* entity = (CEntity*)self->currentEntity;
    Light_t* light = g_EntityLight_00788BEC;
    g_LightsChanged_00788BE0 = 1;
    *(Vec4*)light->colour = *(const Vec4*)&entity->ambientColour;

    Begin2D_0060B610(0);
    SetRenderState_0060BFC0(kState_DepthTest, 1);
    SetRenderState_0060BFC0(kState_DepthWrite, 1);
    SetRenderState_0060BFC0(kState_AlphaTest, 0);
    uint8_t alphaByte = (uint8_t)(int32_t)(alpha * 255.0);
    entity = (CEntity*)self->currentEntity;
    Clump_t_RenderLit_005BBD50((Clump_t*)entity->clump, alphaByte, 1, 0, 0);
    Begin2D_0060B610(1);
}

// How visible the current entity is: from its fade controller, or for a ped's head, that of the ped.
// @fn 0x00587960 void(ecx)
extern "C" void FadedEntityRenderer_t_CalcAlpha_00587960(FadedEntityRenderer_t* self)
{
    CEntity* entity = (CEntity*)self->currentEntity;
    neo_EntityFadeController* controller = entity->fadeController;
    if (controller == nullptr && entity->classFlags == kEntityClass_PedHead) {
        CEntity* owner = (CEntity*)((CPedHead*)entity)->ownerPed;
        if (owner != nullptr) {
            controller = owner->fadeController;
        }
    }
    self->alpha = controller != nullptr ? EntityFadeController_GetAlpha_005841A0(controller) : 1.0f;
}

// Draws the entities that were put off because they are fading, then empties the list.
// @fn 0x005879D0 void(ecx)
extern "C" void FadedEntityRenderer_t_RenderAll_005879D0(FadedEntityRenderer_t* self)
{
    if (!self->hasPending || self->listCount == 0) {
        return;
    }
    LinkedList_t* list = (LinkedList_t*)&self->listCount;
    LinkedListNode_t* node = list->head;
    g_EntityLight_00788BEC->flags |= kLight_AffectsAll;
    for (; node != nullptr; node = node->next) {
        self->currentEntity = node->data;
        FadedEntityRenderer_t_CalcAlpha_00587960(self);
        if (self->alpha != 0.0f) {
            FadedEntityRenderer_t_DrawEntity_00587890(self, self->alpha);
        }
    }
    g_EntityLight_00788BEC->flags &= ~(uint32_t)kLight_AffectsAll;
    self->hasPending = false;

    list->iter = list->head;
    while (list->head != nullptr) {
        LinkedList_t_Remove_004EBA80(list, list->head);
    }
    list->count = 0;
    list->head = nullptr;
    list->tail = nullptr;
    list->iter = nullptr;
}

// The one instance, constructed the first time it is asked for.
// @fn 0x00587AC0 eax()
extern "C" FadedEntityRenderer_t* FadedEntityRenderer_t_GetInstance_00587AC0()
{
    if ((g_FadedEntityRendererGuard_0076DD18 & 1) == 0) {
        g_FadedEntityRendererGuard_0076DD18 |= 1;
        FadedEntityRenderer_t_FadedEntityRenderer_t_00587A90(&g_FadedEntityRenderer_0076DCEC);
        atexit(StaticDtorFadedEntityRenderer_00636B10);
    }
    return &g_FadedEntityRenderer_0076DCEC;
}

// ---------------------------------------------------------------------------------------------
// Camera
// ---------------------------------------------------------------------------------------------

// Sets the view window from its width and the aspect ratio (width / height).
// @fn 0x005B76D0 void(ecx,s0,s1,s2)
extern "C" void Camera_t_SetViewWindow_005B76D0(Camera_t* self, word_t unused, float width, float aspect)
{
    (void)unused;
    Vec2 window;
    window.x = width;
    window.y = width / aspect;
    SetViewWindow_00522BD0(self, &window);
}

// @fn 0x005B7700 void()
extern "C" void Camera_t_EndScene_005B7700()
{
    if (CVideo_t_IsInScene_00606C40()) {
        CVideo_t_RunPostEffects_00606C60();
    }
}

// 0 outside the view, 1 inside, 2 across its edge.
// @fn 0x005B77F0 eax(s0,s1)
extern "C" int32_t Camera_t_TestSphereFrustum_005B77F0(const Vec4* centre, float radius)
{
    BoundingSphere sphere;
    sphere.centre = *centre;
    sphere.radius = radius;
    return TestSphereFrustumPlanes_005B7730(&sphere);
}
