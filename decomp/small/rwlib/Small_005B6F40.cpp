// Small straight-line functions of the rwlib code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/Texture_t.h"

extern "C" {
void MaterialList_t_ResolveTextures_005C2E50(void*);
uint8_t* Geometry_t_GetMeshData_005C0BA0(void*);
word_t Mesh_t_CreateBuffers_00607310(void*);
void ColArchetype_t_SetLines_004D0990(void*, word_t);
void InventorySlot_t_SetGlow_0055AF50(void*, word_t);
void Atomic_t_Destroy_005B7230(word_t);
void Atomic_t_ReleaseGeometry_005B6F50(word_t);
uint8_t* Clump_t_Create_005BC070();
word_t Frame_t_CloneHierarchy_005C0B20(void*);
void Clump_t_CloneAtomicCB_005BC020();
void Clump_t_ForAllAtomics_005BBC40(void*, word_t, void*);
void Frame_t_SetAsRoot_005C08F0(void*);
void Mem_Free_00580EF0(word_t);
void Texture_t_SetMaskName_005CA5A0(void*, word_t);
uint8_t Texture_t_DestroyRaster_005CA810(void*);
void WorldSector_t_DestroyInstance_005CFDE0(void*);
void WorldSector_t_Instance_005CFAB0(void*);
void WorldSector_t_Render_005CFAC0(void*, word_t);
void FixedPool_t_InitWithHeapFallback_005811F0(void*, word_t, word_t);
void StaticDtorAtomicPool_00636D10();
void StaticDtorClumpPool_00636DA0();
void StaticDtorFramePool_00636E00();
void StaticDtorMaterialAuxMap_00636E10();
extern uint8_t g_0063DD60[];
extern uint8_t g_006D4910[];
extern uint8_t g_AtomicPool_0077D680[];
extern uint8_t g_ClumpPool_0077E8D4[];
extern uint8_t g_FramePool_00788BC4[];
extern uint8_t g_LightsChanged_00788BE0[];
extern uint8_t g_00788BE4[];
extern uint8_t g_UvAnimTimeSeed_0078B214[];
extern uint8_t g_WorldCamera_0078B218[];
extern uint8_t g_StaticLights_0078C71C[];
extern uint8_t g_DynamicLights_0078C72C[];
}
// @abi 0x005C2E50 void(ecx)
// @abi 0x005C0BA0 eax(ecx)
// @abi 0x00607310 eax(ecx)
// @abi 0x004D0990 void(ecx,s0)
// @abi 0x0055AF50 void(ecx,s0)
// @abi 0x005B7230 eax(s0)
// @abi 0x005B6F50 eax(s0)
// @abi 0x005BC070 eax()
// @abi 0x005C0B20 eax(ecx)
// @abi 0x005BC020 eax(s0,s1)
// @abi 0x005BBC40 eax(ecx,s0,s1)
// @abi 0x005C08F0 void(ecx)
// @abi 0x00580EF0 void(s0)
// @abi 0x005CA5A0 void(ecx,s0)
// @abi 0x005CA810 al(ecx)
// @abi 0x005CFDE0 eax(ecx)
// @abi 0x005CFAB0 void(ecx)
// @abi 0x005CFAC0 void(ecx,s0)
// @abi 0x005811F0 eax(ecx,s0,s1)
// @abi 0x00636D10 void()
// @abi 0x00636DA0 void()
// @abi 0x00636E00 void()
// @abi 0x00636E10 void()

// @fn 0x005B6F40 eax(s0)
extern "C" word_t ReturnArgument_005B6F40(word_t a1)
{
    return a1;
}

// @fn 0x005B6F70 eax(ecx)
extern "C" word_t Atomic_t_Instance_005B6F70(Atomic_t* self)
{
    uint8_t* v1 = ((uint8_t*)self->geometry);
    AT(word_t, v1, 0xC) = 0;
    AT(word_t, v1, 0x10) = 1;
    MaterialList_t_ResolveTextures_005C2E50(v1);
    uint8_t* v3 = Geometry_t_GetMeshData_005C0BA0(v1);
    return Mesh_t_CreateBuffers_00607310(v3);
}

// @fn 0x005BB6E0 void(s0,s1)
extern "C" void Atomic_t_SetHierarchyCB_005BB6E0(uint8_t* a1, word_t a2)
{
    ColArchetype_t_SetLines_004D0990(a1, a2);
}

// @fn 0x005BB720 eax(s0,s1)
extern "C" word_t Clump_t_GetFirstAtomicCB_005BB720(word_t a1, uint8_t* a2)
{
    AT(word_t, a2, 0x0) = a1;
    return 0;
}

// @fn 0x005BB730 void(s0)
extern "C" void Clump_t_HideAtomicCB_005BB730(uint8_t* a1)
{
    InventorySlot_t_SetGlow_0055AF50(a1, (AT(word_t, a1, 0x18) & -2));
}

// @fn 0x005BB750 void(s0)
extern "C" void Clump_t_ShowAtomicCB_005BB750(uint8_t* a1)
{
    InventorySlot_t_SetGlow_0055AF50(a1, (AT(word_t, a1, 0x18) | 1));
}

// @fn 0x005BB7A0 eax(s0)
extern "C" word_t Clump_t_DestroyAtomicCB_005BB7A0(word_t a1)
{
    Atomic_t_Destroy_005B7230(a1);
    return 1;
}

// @fn 0x005BB7C0 void(s0)
extern "C" void Clump_t_ReleaseAtomicGeometryCB_005BB7C0(word_t a1)
{
    Atomic_t_ReleaseGeometry_005B6F50(a1);
}

// @fn 0x005BB950 void(ecx)
extern "C" void Sub_005BB950(void* self)
{
    AT(word_t, self, 0x4) = 0;
}

// @fn 0x005BBD00 eax(ecx)
extern "C" void* Clump_t_Construct_005BBD00(Clump_t* self)
{
    self->rootFrame = nullptr;
    self->world = nullptr;
    self->entity = nullptr;
    self->extraData = nullptr;
    self->hierarchy = nullptr;
    AT(uint8_t*, ((uint8_t*)self + 0x14), 0x4) = ((uint8_t*)self + 0x14);
    AT(uint8_t*, ((uint8_t*)self + 0x14), 0x0) = ((uint8_t*)self + 0x14);
    return self;
}

// @fn 0x005BC000 void(ecx,s0)
extern "C" void Clump_t_AddAtomic_005BC000(Clump_t* self, uint8_t* a1)
{
    AT(word_t, a1, 0x4) = AT(word_t, ((uint8_t*)self + 0x14), 0x4);
    AT(uint8_t*, a1, 0x0) = ((uint8_t*)self + 0x14);
    AT(uint8_t*, AT(uint8_t*, ((uint8_t*)self + 0x14), 0x4), 0x0) = a1;
    AT(uint8_t*, ((uint8_t*)self + 0x14), 0x4) = a1;
    AT(void*, a1, 0x10) = self;
}

// @fn 0x005BC110 eax(ecx)
extern "C" void* Clump_t_Clone_005BC110(Clump_t* self)
{
    uint8_t* v1 = Clump_t_Create_005BC070();
    uint8_t* v2 = ((uint8_t*)self->rootFrame);
    AT(word_t, v1, 0x0) = Frame_t_CloneHierarchy_005C0B20(v2);
    Clump_t_ForAllAtomics_005BBC40(self, (word_t)&Clump_t_CloneAtomicCB_005BC020, v1);
    Frame_t_SetAsRoot_005C08F0(((uint8_t*)self->rootFrame));
    return v1;
}

// @fn 0x005C07A0 eax(ecx)
extern "C" void* Frame_t_GetName_005C07A0(Frame_t* self)
{
    return (uint8_t*)self + 0x18;
}

// @fn 0x005C07D0 void(ecx,s0)
extern "C" void Frame_t_AddChild_005C07D0(Frame_t* self, uint8_t* a1)
{
    AT(void*, a1, 0x8) = self;
    AT(word_t, a1, 0xC) = ((word_t)self->root);
    AT(word_t, a1, 0x4) = ((word_t)self->child);
    self->child = (Frame_t*)a1;
}

// @fn 0x005C0820 void(ecx)
extern "C" void Frame_t_MarkDirty_005C0820(Frame_t* self)
{
    AT(uint8_t, ((uint8_t*)self->root), 0x38) = 1;
}

// @fn 0x005C0C60 eax(ecx,s0)
extern "C" void* Light_t_Construct_005C0C60(Light_t* self, word_t a1)
{
    self->coneAngle = AT(float, g_0063DD60, 0);
    self->frame = nullptr;
    self->radius = 1.0f;
    self->world = nullptr;
    AT(float, self, 0x10) = 1.0f;
    self->type = a1;
    AT(float, self, 0x14) = 1.0f;
    self->flags = 0;
    AT(float, self, 0x18) = 1.0f;
    self->isOn = 1;
    AT(float, self, 0x1C) = 1.0f;
    AT(word_t, g_LightsChanged_00788BE0, 0) = 0;
    AT(uint8_t, g_00788BE4, 0) = (uint8_t)((((word_t)self->type) == 5));
    return self;
}

// @fn 0x005CA4D0 void(s0)
extern "C" void TextureDictionary_t_Free_005CA4D0(word_t a1)
{
    Mem_Free_00580EF0(a1);
}

// @fn 0x005CA640 void(ecx,s0)
extern "C" void Texture_t_SetD3DTexture_005CA640(Texture_t* self, word_t a1)
{
    AT(word_t, self, 0x2C) = a1;
}

// @fn 0x005CA690 eax(ecx)
extern "C" void* Texture_t_GetPixels_005CA690(Texture_t* self)
{
    return ((uint8_t*)self->pixels) + 0x80;
}

// @fn 0x005CA850 eax(ecx)
extern "C" void* Texture_t_Construct_005CA850(Texture_t* self)
{
    self->next = nullptr;
    self->width = 0;
    self->height = 0;
    self->depth = 0;
    self->pitch = 0;
    self->flags = 0;
    self->mipLevels = (uint8_t)((uint8_t)0);
    AT(uint8_t, self, 0x5D) = (uint8_t)0;
    self->pixels = nullptr;
    self->filter = (uint8_t)((uint8_t)0);
    AT(uint8_t, self, 0x8) = (uint8_t)0;
    AT(uint8_t, self, 0x28) = (uint8_t)0;
    return self;
}

// @fn 0x005CBCF0 void(s0)
extern "C" void Texture_t_ClearMaskNameCB_005CBCF0(uint8_t* a1)
{
    Texture_t_SetMaskName_005CA5A0(a1, 0);
}

// @fn 0x005CBF10 void(s0)
extern "C" void Texture_t_DestroyRasterCB_005CBF10(uint8_t* a1)
{
    Texture_t_DestroyRaster_005CA810(a1);
}

// @fn 0x005CC1E0 void(s0)
extern "C" void UvAnimator_t_SetTimeSeed_005CC1E0(word_t a1)
{
    AT(word_t, g_UvAnimTimeSeed_0078B214, 0) = (((a1 >> 16) ^ (a1 << 16)) ^ a1);
}

// @fn 0x005CC200 al(s0)
extern "C" uint8_t World_t_DestroySectorCB_005CC200(uint8_t* a1)
{
    WorldSector_t_DestroyInstance_005CFDE0(a1);
    return 1;
}

// @fn 0x005CC210 al(s0)
extern "C" uint8_t Sub_005CC210(uint8_t* a1)
{
    AT(word_t, a1, 0x5) = AT(word_t, g_006D4910, 0);
    return 1;
}

// @fn 0x005CC240 al(s0)
extern "C" uint8_t World_t_InstanceSectorCB_005CC240(uint8_t* a1)
{
    WorldSector_t_Instance_005CFAB0(a1);
    return 1;
}

// @fn 0x005CC2E0 void(s0)
extern "C" void World_t_ClearCamera_005CC2E0(word_t a1)
{
    AT(word_t, g_WorldCamera_0078B218, 0) = 0;
}

// @fn 0x005CC320 al(s0,s1)
extern "C" uint8_t World_t_RenderSectorCB_005CC320(uint8_t* a1, word_t a2)
{
    WorldSector_t_Render_005CFAC0(a1, a2);
    return 1;
}

// @fn 0x005CD060 eax()
extern "C" void* World_t_GetDynamicLightList_005CD060()
{
    return g_DynamicLights_0078C72C;
}

// @fn 0x005CD070 eax()
extern "C" void* World_t_GetStaticLightList_005CD070()
{
    return g_StaticLights_0078C71C;
}

// @fn 0x005CD080 eax(ecx)
extern "C" void* VisiblePortal_t_Construct_005CD080(void* self)
{
    AT(float, self, 0x14) = 0.0f;
    AT(word_t, self, 0x94) = 0;
    AT(float, self, 0x10) = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    AT(float, self, 0x8) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
    AT(float, self, 0x1C) = 0.0f;
    AT(float, self, 0x18) = 0.0f;
    AT(float, self, 0x34) = 0.0f;
    AT(float, self, 0x30) = 0.0f;
    AT(float, self, 0x2C) = 0.0f;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    AT(float, self, 0x3C) = 0.0f;
    AT(float, self, 0x40) = 0.0f;
    AT(float, self, 0x44) = 1.0f;
    AT(float, self, 0x60) = 0.0f;
    AT(float, self, 0x5C) = 0.0f;
    AT(float, self, 0x58) = 0.0f;
    AT(float, self, 0x54) = 0.0f;
    AT(float, self, 0x70) = 0.0f;
    AT(float, self, 0x6C) = 0.0f;
    AT(float, self, 0x68) = 0.0f;
    AT(float, self, 0x64) = 0.0f;
    AT(float, self, 0x80) = 0.0f;
    AT(float, self, 0x7C) = 0.0f;
    AT(float, self, 0x78) = 0.0f;
    AT(float, self, 0x74) = 0.0f;
    AT(float, self, 0x90) = 0.0f;
    AT(float, self, 0x8C) = 0.0f;
    AT(float, self, 0x88) = 0.0f;
    AT(float, self, 0x84) = 0.0f;
    return self;
}

// @fn 0x00634CD0 eax()
extern "C" word_t StaticInitAtomicPool_00634CD0()
{
    FixedPool_t_InitWithHeapFallback_005811F0(g_AtomicPool_0077D680, 28, 0x190);
    word_t v2 = (word_t)atexit(StaticDtorAtomicPool_00636D10);
    return v2;
}

// @fn 0x00634E10 eax()
extern "C" word_t StaticInitClumpPool_00634E10()
{
    FixedPool_t_InitWithHeapFallback_005811F0(g_ClumpPool_0077E8D4, 28, 0x3E8);
    word_t v2 = (word_t)atexit(StaticDtorClumpPool_00636DA0);
    return v2;
}

// @fn 0x00634E90 eax()
extern "C" word_t StaticInitFramePool_00634E90()
{
    FixedPool_t_InitWithHeapFallback_005811F0(g_FramePool_00788BC4, 192, 0xBB8);
    word_t v2 = (word_t)atexit(StaticDtorFramePool_00636E00);
    return v2;
}

// @fn 0x00634EB0 eax()
extern "C" word_t StaticInitMaterialAuxMap_00634EB0()
{
    word_t v1 = (word_t)atexit(StaticDtorMaterialAuxMap_00636E10);
    return v1;
}
