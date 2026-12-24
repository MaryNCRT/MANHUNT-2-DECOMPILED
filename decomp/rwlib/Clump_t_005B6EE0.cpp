// The render library's clumps and atomics. A clump is one model: a frame tree plus a circular
// list of atomics, each of which draws one geometry at one frame.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Geometry_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/MaterialList_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextureAnimLink_t.h"
#include "mh2/classes/TextureAnim_t.h"
#include "mh2/classes/UvAnimator_t.h"

// Head of a clump's circular atomic list; atomics start with the same two links.
struct AtomicListNode {
    AtomicListNode* next;
    AtomicListNode* prev;
};

// An axis-aligned box as Clump_t_ComputeBounds fills it.
struct ClumpBounds {
    Vec4 min;
    Vec4 max;
};
MH2_SIZE(ClumpBounds, 0x20);

// What Clump_t_SetUvAnimMaterialCB needs to know about the atomic it works for.
struct UvAnimRequest {
    Atomic_t* atomic;
    TextureAnimLink_t* link;
};

enum { kAtomicVisible = 1, kAtomicUvAnimated = 4 };

extern "C" {
extern FixedPool_t g_AtomicPool_0077D680;
extern FixedPool_t g_ClumpPool_0077E8D4;
extern FixedPool_t g_FramePool_00788BC4;
// Results of the two searches by name.
extern Frame_t* g_FoundFrame_0077E8C8;
extern Atomic_t* g_FoundAtomic_0077E8CC;

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x005811B0 eax(ecx,s0)
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
// @abi 0x005810C0 al(ecx,s0)
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);

// @abi 0x005C0900 eax(ecx)
Frame_t* Frame_t_Construct_005C0900(Frame_t* self);
// @abi 0x005C09A0 eax(ecx,s0)
Frame_t* Frame_t_CopyFrom_005C09A0(Frame_t* self, const Frame_t* other);
// @abi 0x005C07A0 eax(ecx)
char* Frame_t_GetName_005C07A0(Frame_t* self);
// @abi 0x005C07F0 al(ecx,s0,s1)
bool Frame_t_ForAllChildren_005C07F0(Frame_t* self, void* callback, void* data);
// @abi 0x005C0A60 void(ecx,s0)
void Frame_t_SetPosition_005C0A60(Frame_t* self, const Vec3* position);
// @abi 0x005C0B70 void(s0)
void Frame_t_DestroyHierarchy_005C0B70(Frame_t* frame);
// @abi 0x005C0750 void(ecx)
void Frame_t_Destruct_005C0750(Frame_t* self);
// @abi 0x00478B80 void(ecx)
void Hierarchy_t_Destruct_00478B80(Hierarchy_t* self);

// @abi 0x005C0C30 eax(s0)
int32_t Geometry_t_Release_005C0C30(Geometry_t* geometry);
// Shared with MemoryBufferedStream: returns the word at +8, here the geometry's skin data.
// @abi 0x0053AC60 eax(ecx)
void* MemoryBufferedStream_GetSize_0053AC60(Geometry_t* self);
// @abi 0x005C0BB0 eax(ecx,s0,s1)
MaterialList_t* MaterialList_t_ForAllMaterials_005C0BB0(MaterialList_t* self, void* callback, void* data);
// @abi 0x005C2660 eax(ecx)
const char* Material_t_GetTextureName_005C2660(Material_t* self);
// @abi 0x005C28D0 eax(ecx)
UvAnimator_t* Material_t_GetUvAnimator_005C28D0(Material_t* self);
// @abi 0x005C2D80 void(ecx,s0)
void Material_t_SetUvAnimator_005C2D80(Material_t* self, UvAnimator_t* animator);
// Shared with CInstanceDataWriter_t: stores its argument at +0, here the animation settings.
// @abi 0x00588CA0 eax(ecx,s0)
UvAnimator_t* CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(UvAnimator_t* self, TextureAnim_t* anim);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);

// @abi 0x004AB520 eax(ecx)
CAnimBlendClumpData_t* CAnimBlendClumpData_t_CAnimBlendClumpData_004AB520(CAnimBlendClumpData_t* self);
// @abi 0x0045FD50 void(ecx)
void CAnimBlendClumpData_t_FreeFrames_0045FD50(CAnimBlendClumpData_t* self);

// Shared with InventorySlot_t: stores its argument at +18, here the atomic's flags.
// @abi 0x0055AF50 void(ecx,s0)
void InventorySlot_t_SetGlow_0055AF50(Atomic_t* self, uint32_t flags);
// @abi 0x005B6F80 void(ecx,s0:b)
void Atomic_t_UpdateSkin_005B6F80(Atomic_t* self, bool a1);
// Resolves the materials of the atomic's geometry and creates its mesh buffers.
// @abi 0x005B6F70 eax(ecx)
void* Atomic_t_Instance_005B6F70(Atomic_t* self);
// @abi 0x005BBD00 eax(ecx)
Clump_t* Clump_t_Construct_005BBD00(Clump_t* self);
// @abi 0x005BC000 void(ecx,s0)
void Clump_t_AddAtomic_005BC000(Clump_t* self, Atomic_t* atomic);
// @abi 0x005BBD50 void(ecx,s0,s1:b,s2,s3)
void Clump_t_RenderLit_005BBD50(Clump_t* self, int32_t a1, uint8_t lights, int32_t a3, int32_t a4);

// Callbacks only passed on by address; those with one argument ignore the data word.
// @abi 0x005B6F40 eax(s0)
Atomic_t* ReturnArgument_005B6F40(Atomic_t* atomic);
// @abi 0x005BB6E0 eax(s0,s1)
Atomic_t* Atomic_t_SetHierarchyCB_005BB6E0(Atomic_t* atomic, Hierarchy_t* hierarchy);
// @abi 0x005BB720 eax(s0,s1)
Atomic_t* Clump_t_GetFirstAtomicCB_005BB720(Atomic_t* atomic, Atomic_t** result);
// @abi 0x005BB730 eax(s0)
Atomic_t* Clump_t_HideAtomicCB_005BB730(Atomic_t* atomic);
// @abi 0x005BB750 eax(s0)
Atomic_t* Clump_t_ShowAtomicCB_005BB750(Atomic_t* atomic);
// @abi 0x005BB7A0 eax(s0)
int32_t Clump_t_DestroyAtomicCB_005BB7A0(Atomic_t* atomic);
// @abi 0x005BB7C0 eax(s0)
Atomic_t* Clump_t_ReleaseAtomicGeometryCB_005BB7C0(Atomic_t* atomic);
// @abi 0x005BBA60 eax(s0,s1)
Atomic_t* Clump_t_AccumulateBoundsCB_005BBA60(Atomic_t* atomic, ClumpBounds* bounds);
}

// Allocates a frame from the frame pool and constructs it.
static Frame_t* NewFrame()
{
    void* memory = FixedPool_t_Alloc_005811B0(&g_FramePool_00788BC4, 0xC0);
    return memory ? Frame_t_Construct_005C0900((Frame_t*)memory) : nullptr;
}

// Allocates a clump from the clump pool and constructs it.
static Clump_t* NewClump()
{
    void* memory = FixedPool_t_Alloc_005811B0(&g_ClumpPool_0077E8D4, 0x1C);
    return memory ? Clump_t_Construct_005BBD00((Clump_t*)memory) : nullptr;
}

// Sets the frame an atomic is drawn at.
// @fn 0x005B6EE0 void(ecx,s0)
extern "C" void Atomic_t_SetFrame_005B6EE0(Atomic_t* self, Frame_t* frame)
{
    if (self->frame) {
        self->frame = nullptr;
    }
    self->frame = frame;
}

// Sets the geometry an atomic draws and keeps the reference counts. Setting null does not drop
// the reference to the old geometry.
// @fn 0x005B6F10 void(ecx,s0)
extern "C" void Atomic_t_SetGeometry_005B6F10(Atomic_t* self, Geometry_t* geometry)
{
    if (geometry) {
        if (self->geometry) {
            self->geometry->refCount--;
            self->geometry = nullptr;
        }
        geometry->refCount++;
    }
    self->geometry = geometry;
}

// Drops the atomic's reference to its geometry; the pointer stays.
// @fn 0x005B6F50 eax(s0)
extern "C" int32_t Atomic_t_ReleaseGeometry_005B6F50(Atomic_t* atomic)
{
    if (atomic->geometry) {
        Geometry_t_Release_005C0C30(atomic->geometry);
    }
    return 1;
}

// Allocates an empty atomic; prev is left unset until it is put in a clump's list.
// @fn 0x005B71B0 eax()
extern "C" Atomic_t* Atomic_t_Create_005B71B0()
{
    auto* atomic = (Atomic_t*)FixedPool_t_Alloc_005811B0(&g_AtomicPool_0077D680, 0x1C);
    if (!atomic) {
        return nullptr;
    }
    atomic->next = nullptr;
    atomic->frame = nullptr;
    atomic->geometry = nullptr;
    atomic->clump = nullptr;
    atomic->hierarchy = nullptr;
    atomic->flags = 3;
    return atomic;
}

// Copies an atomic: a frame of its own, the same geometry (one more reference), the same flags.
// @fn 0x005B71D0 eax(ecx)
extern "C" Atomic_t* Atomic_t_Clone_005B71D0(Atomic_t* self)
{
    Atomic_t* clone = Atomic_t_Create_005B71B0();
    Frame_t* frame = NewFrame();
    Frame_t_CopyFrom_005C09A0(frame, self->frame);
    Atomic_t_SetFrame_005B6EE0(clone, frame);
    Atomic_t_SetGeometry_005B6F10(clone, self->geometry);
    InventorySlot_t_SetGlow_0055AF50(clone, self->flags);
    return clone;
}

// Releases an atomic's geometry, takes it out of its clump's list and frees it. The null check
// comes after the first use, as in the original.
// @fn 0x005B7230 eax(s0)
extern "C" int32_t Atomic_t_Destroy_005B7230(Atomic_t* atomic)
{
    Atomic_t_ReleaseGeometry_005B6F50(atomic);
    if (atomic) {
        auto* node = (AtomicListNode*)atomic;
        if (node->next) {
            node->next->prev = node->prev;
            node->prev->next = node->next;
            node->next = nullptr;
        }
        FixedPool_t_Free_005810C0(&g_AtomicPool_0077D680, atomic);
    }
    return 1;
}

// Draws one atomic of a clump.
// @fn 0x005BB520 eax(s0,s1)
extern "C" Atomic_t* UpdateAtomicCallback_005BB520(Atomic_t* atomic, void* data)
{
    Atomic_t_UpdateSkin_005B6F80(atomic, data != nullptr);
    return atomic;
}

// Gives a clump its animation blend data.
// @fn 0x005BB540 void(ecx)
extern "C" void Clump_t_CreateAnimData_005BB540(Clump_t* self)
{
    auto* data = (CAnimBlendClumpData_t*)Mem_Alloc_00580ED0(0x14);
    if (data) {
        data = CAnimBlendClumpData_t_CAnimBlendClumpData_004AB520(data);
    }
    self->extraData = data;
}

// Depth-first search for a frame by name. Only the part after the first '_' of the frame's name
// counts; a name without '_' is compared whole.
// @fn 0x005BB570 al(s0,s1)
extern "C" bool MatchFrameNameSuffixCallback_005BB570(Frame_t* frame, const char* name)
{
    const char* suffix = Frame_t_GetName_005C07A0(frame);
    while (*suffix != '\0' && *suffix != '_') {
        suffix++;
    }
    if (*suffix != '\0') {
        suffix++;
    } else {
        suffix = Frame_t_GetName_005C07A0(frame);
    }

    if (strcmp(suffix, name) == 0) {
        g_FoundFrame_0077E8C8 = frame;
        return false;
    }
    Frame_t_ForAllChildren_005C07F0(frame, (void*)&MatchFrameNameSuffixCallback_005BB570, (void*)name);
    return true;
}

// Finds a frame below the clump's root by name (see the callback), or null. A match in a nested
// frame does not stop the search of its parents' siblings, so the last such match wins.
// @fn 0x005BB600 eax(ecx,s0)
extern "C" Frame_t* FindFrame_005BB600(Clump_t* self, const char* name)
{
    Frame_t* root = self->rootFrame;
    g_FoundFrame_0077E8C8 = nullptr;
    Frame_t_ForAllChildren_005C07F0(root, (void*)&MatchFrameNameSuffixCallback_005BB570, (void*)name);
    return g_FoundFrame_0077E8C8;
}

// Stops at the atomic whose frame has exactly this name.
// @fn 0x005BB630 eax(s0,s1)
extern "C" Atomic_t* MatchFrameNameCallback_005BB630(Atomic_t* atomic, const char* name)
{
    if (strcmp(Frame_t_GetName_005C07A0(atomic->frame), name) == 0) {
        g_FoundAtomic_0077E8CC = atomic;
        return nullptr;
    }
    return atomic;
}

// Stops at the first atomic whose geometry has skin data and hands that data back.
// @fn 0x005BB680 eax(s0,s1)
extern "C" Atomic_t* FindSkinnedAtomicCallback_005BB680(Atomic_t* atomic, void** result)
{
    if (atomic->geometry) {
        void* skinData = MemoryBufferedStream_GetSize_0053AC60(atomic->geometry);
        if (skinData) {
            *result = skinData;
            return nullptr;
        }
    }
    return atomic;
}

// Depth-first search for a frame that carries a bone hierarchy.
// @fn 0x005BB6B0 al(s0,s1)
extern "C" bool Frame_t_FindHierarchyCB_005BB6B0(Frame_t* frame, Hierarchy_t** result)
{
    if (frame->hierarchy) {
        *result = frame->hierarchy;
        return false;
    }
    Frame_t_ForAllChildren_005C07F0(frame, (void*)&Frame_t_FindHierarchyCB_005BB6B0, result);
    return true;
}

// The bone hierarchy found below a clump's root frame, or null.
// @fn 0x005BB700 eax(ecx)
extern "C" Hierarchy_t* Frame_t_FindHierarchy_005BB700(Clump_t* self)
{
    Hierarchy_t* hierarchy = nullptr;
    Frame_t_ForAllChildren_005C07F0(self->rootFrame, (void*)&Frame_t_FindHierarchyCB_005BB6B0, &hierarchy);
    return hierarchy;
}

// Shows the chosen atomic and hides every other one.
// @fn 0x005BB770 eax(s0,s1)
extern "C" Atomic_t* Clump_t_ShowOnlyAtomicCB_005BB770(Atomic_t* atomic, Atomic_t* shown)
{
    if (shown == atomic) {
        InventorySlot_t_SetGlow_0055AF50(atomic, atomic->flags | kAtomicVisible);
    } else {
        InventorySlot_t_SetGlow_0055AF50(atomic, atomic->flags & ~(uint32_t)kAtomicVisible);
    }
    return atomic;
}

// Sets the root of a clump's frame tree; the old one is not freed.
// @fn 0x005BB7E0 void(ecx,s0)
extern "C" void Clump_t_SetFrame_005BB7E0(Clump_t* self, Frame_t* frame)
{
    if (self->rootFrame) {
        self->rootFrame = nullptr;
    }
    self->rootFrame = frame;
}

// Starts a texture animation on a material that uses the animated texture, unless it already
// has one, and marks the atomic as animated.
// @fn 0x005BB960 eax(s0,s1)
extern "C" Material_t* Clump_t_SetUvAnimMaterialCB_005BB960(Material_t* material, UvAnimRequest* request)
{
    Atomic_t* atomic = request->atomic;
    TextureAnimLink_t* link = request->link;

    const char* textureName = Material_t_GetTextureName_005C2660(material);
    if (String_t_Equals_005FDA80((String_t*)&link->name, textureName)
        && !Material_t_GetUvAnimator_005C28D0(material)) {
        auto* animator = (UvAnimator_t*)Mem_Alloc_00580ED0(4);
        if (animator) {
            animator = CInstanceDataWriter_t_CInstanceDataWriter_t_00588CA0(animator, link->anim);
        }
        Material_t_SetUvAnimator_005C2D80(material, animator);
        InventorySlot_t_SetGlow_0055AF50(atomic, atomic->flags | kAtomicUvAnimated);
    }
    return material;
}

// Applies one texture animation to all materials of an atomic.
// @fn 0x005BB9D0 eax(s0,s1)
extern "C" Atomic_t* Clump_t_SetUvAnimAtomicCB_005BB9D0(Atomic_t* atomic, TextureAnimLink_t* link)
{
    UvAnimRequest request;
    request.atomic = atomic;
    request.link = link;
    // A geometry starts with its material list.
    MaterialList_t_ForAllMaterials_005C0BB0((MaterialList_t*)atomic->geometry,
                                            (void*)&Clump_t_SetUvAnimMaterialCB_005BB960, &request);
    return atomic;
}

// Unlinks everything from an atomic list and leaves it empty.
// @fn 0x005BBC20 void(ecx)
extern "C" void Clump_t_ClearAtomicList_005BBC20(AtomicListNode* list)
{
    AtomicListNode* node = list->next;
    while (node != list) {
        AtomicListNode* next = node->next;
        node->next = nullptr;
        node = next;
    }
    list->next = list;
    list->prev = list;
}

// Calls callback(atomic, data) for each atomic until one returns null. The next atomic is read
// first, so the callback may destroy the one it gets.
// @fn 0x005BBC40 eax(ecx,s0,s1)
extern "C" Clump_t* Clump_t_ForAllAtomics_005BBC40(Clump_t* self, void* callback, void* data)
{
    auto* list = (AtomicListNode*)&self->atomicListHead;
    AtomicListNode* node = list->next;
    while (node != list) {
        AtomicListNode* next = node->next;
        if (!CallC<word_t>(callback, node, data)) {
            break;
        }
        node = next;
    }
    return self;
}

// Drops the geometry references of all atomics. Returns 0 when there is no clump.
// @fn 0x005BBC90 eax(s0)
extern "C" int32_t Clump_t_ReleaseAllGeometry_005BBC90(Clump_t* clump)
{
    if (!clump) {
        return 0;
    }
    Clump_t_ForAllAtomics_005BBC40(clump, (void*)&Clump_t_ReleaseAtomicGeometryCB_005BB7C0, nullptr);
    return 1;
}

// Makes all atomics of a freshly loaded clump ready to draw.
// @fn 0x005BBCB0 void(ecx)
extern "C" void Clump_t_InstanceAtomics_005BBCB0(Clump_t* self)
{
    auto* list = (AtomicListNode*)&self->atomicListHead;
    for (AtomicListNode* node = list->next; node != list; node = node->next) {
        Atomic_t_Instance_005B6F70((Atomic_t*)node);
    }
}

// Applies a list of texture animations to a clump.
// @fn 0x005BBCD0 void(ecx,s0)
extern "C" void Clump_t_ApplyUvAnimList_005BBCD0(Clump_t* self, TextureAnimLink_t* links)
{
    for (TextureAnimLink_t* link = links; link; link = link->next) {
        Clump_t_ForAllAtomics_005BBC40(self, (void*)&Clump_t_SetUvAnimAtomicCB_005BB9D0, link);
    }
}

// The atomic whose frame has this name, or null.
// @fn 0x005BBD20 eax(ecx,s0)
extern "C" Atomic_t* Clump_t_FindAtomicByName_005BBD20(Clump_t* self, const char* name)
{
    g_FoundAtomic_0077E8CC = nullptr;
    Clump_t_ForAllAtomics_005BBC40(self, (void*)&MatchFrameNameCallback_005BB630, (void*)name);
    return g_FoundAtomic_0077E8CC;
}

// Does nothing to each atomic: what was done with the value was compiled out. The caller passes
// a float of the type data (+F4).
// @fn 0x005BBEA0 void(ecx,s0)
extern "C" void Clump_t_ForAllAtomicsNoOpValue_005BBEA0(Clump_t* self, float value)
{
    Clump_t_ForAllAtomics_005BBC40(self, (void*)&ReturnArgument_005B6F40, &value);
}

// The skin data of the first skinned atomic, or null.
// @fn 0x005BBEC0 eax(ecx)
extern "C" void* Clump_t_GetSkinData_005BBEC0(Clump_t* self)
{
    void* skinData = nullptr;
    Clump_t_ForAllAtomics_005BBC40(self, (void*)&FindSkinnedAtomicCallback_005BB680, &skinData);
    return skinData;
}

// Finds the clump's bone hierarchy and gives it to all atomics.
// @fn 0x005BBEE0 void(ecx)
extern "C" void Clump_t_AttachHierarchy_005BBEE0(Clump_t* self)
{
    Hierarchy_t* hierarchy = Frame_t_FindHierarchy_005BB700(self);
    self->hierarchy = hierarchy;
    if (hierarchy) {
        Clump_t_ForAllAtomics_005BBC40(self, (void*)&Atomic_t_SetHierarchyCB_005BB6E0, hierarchy);
    }
}

// Computes the box around all atomics, starting from an inside-out one.
// @fn 0x005BBF00 eax(ecx,s0)
extern "C" ClumpBounds* Clump_t_ComputeBounds_005BBF00(Clump_t* self, ClumpBounds* bounds)
{
    bounds->max = {-100000.0f, -100000.0f, -100000.0f, 0.0f};
    bounds->min = {100000.0f, 100000.0f, 100000.0f, 0.0f};
    Clump_t_ForAllAtomics_005BBC40(self, (void*)&Clump_t_AccumulateBoundsCB_005BBA60, bounds);
    return bounds;
}

// Does nothing to each atomic: the original work was compiled out.
// @fn 0x005BBF90 void(ecx)
extern "C" void Clump_t_ForAllAtomicsNoOp_005BBF90(Clump_t* self)
{
    Clump_t_ForAllAtomics_005BBC40(self, (void*)&ReturnArgument_005B6F40, nullptr);
}

// @fn 0x005BBFA0 void(ecx)
extern "C" void Clump_t_ShowAllAtomics_005BBFA0(Clump_t* self)
{
    Clump_t_ForAllAtomics_005BBC40(self, (void*)&Clump_t_ShowAtomicCB_005BB750, nullptr);
}

// Shows one atomic and hides the others.
// @fn 0x005BBFB0 void(ecx,s0)
extern "C" void Clump_t_ShowOnlyAtomic_005BBFB0(Clump_t* self, Atomic_t* shown)
{
    Clump_t_ForAllAtomics_005BBC40(self, (void*)&Clump_t_ShowOnlyAtomicCB_005BB770, shown);
}

// @fn 0x005BBFD0 void(ecx)
extern "C" void Clump_t_HideAllAtomics_005BBFD0(Clump_t* self)
{
    Clump_t_ForAllAtomics_005BBC40(self, (void*)&Clump_t_HideAtomicCB_005BB730, nullptr);
}

// The first atomic of a clump, or null.
// @fn 0x005BBFE0 eax(ecx)
extern "C" Atomic_t* Clump_t_GetFirstAtomic_005BBFE0(Clump_t* self)
{
    Atomic_t* atomic = nullptr;
    Clump_t_ForAllAtomics_005BBC40(self, (void*)&Clump_t_GetFirstAtomicCB_005BB720, &atomic);
    return atomic;
}

// Copies an atomic into another clump. The frame tree was cloned just before, which left each
// source frame's root pointing at its clone: that clone replaces the atomic's own new frame.
// @fn 0x005BC020 eax(s0,s1)
extern "C" Atomic_t* Clump_t_CloneAtomicCB_005BC020(Atomic_t* atomic, Clump_t* newClump)
{
    Atomic_t* clone = Atomic_t_Clone_005B71D0(atomic);
    Frame_t* ownFrame = clone->frame;
    if (ownFrame) {
        Frame_t_Destruct_005C0750(ownFrame);
        FixedPool_t_Free_005810C0(&g_FramePool_00788BC4, ownFrame);
    }
    Atomic_t_SetFrame_005B6EE0(clone, atomic->frame->root);
    Clump_t_AddAtomic_005BC000(newClump, clone);
    return atomic;
}

// Allocates an empty clump.
// @fn 0x005BC070 eax()
extern "C" Clump_t* Clump_t_Create_005BC070()
{
    return NewClump();
}

// Allocates a clump without atomics, with a new root frame at a position.
// @fn 0x005BC090 eax(s0)
extern "C" Clump_t* Clump_t_CreateWithFrame_005BC090(const Vec3* position)
{
    Clump_t* clump = NewClump();
    Clump_t_SetFrame_005BB7E0(clump, NewFrame());
    Frame_t_SetPosition_005C0A60(clump->rootFrame, position);
    return clump;
}

// Draws a clump. Only the low byte of lights is tested (0 = unlit), but the word is passed on
// whole.
// @fn 0x005BC0F0 void(ecx,s0,s1)
extern "C" void Clump_t_Render_005BC0F0(Clump_t* self, uint32_t lights, int32_t a2)
{
    Clump_t_RenderLit_005BBD50(self, 0xFF, (uint8_t)lights, a2, 0);
}

// Destroys a clump with its atomics, animation data and frames.
// @fn 0x005BC140 eax(s0)
extern "C" int32_t Clump_t_Destroy_005BC140(Clump_t* clump)
{
    Clump_t_ForAllAtomics_005BBC40(clump, (void*)&Clump_t_DestroyAtomicCB_005BB7A0, nullptr);

    auto* animData = (CAnimBlendClumpData_t*)clump->extraData;
    if (animData) {
        CAnimBlendClumpData_t_FreeFrames_0045FD50(animData);
        Mem_Free_00580EF0(animData);
    }
    if (clump->rootFrame) {
        Frame_t_DestroyHierarchy_005C0B70(clump->rootFrame);
        clump->rootFrame = nullptr;
    }
    Clump_t_ClearAtomicList_005BBC20((AtomicListNode*)&clump->atomicListHead);
    FixedPool_t_Free_005810C0(&g_ClumpPool_0077E8D4, clump);
    return 1;
}

// Unlinks a frame from its parent's list of children and frees its bone hierarchy. Its own
// children are not touched.
// @fn 0x005C0750 void(ecx)
extern "C" void Frame_t_Destruct_005C0750(Frame_t* self)
{
    Frame_t* parent = self->parent;
    if (parent) {
        if (parent->child == self) {
            parent->child = self->next;
        } else {
            Frame_t* previous = parent->child;
            while (previous->next != self) {
                previous = previous->next;
            }
            previous->next = self->next;
        }
    }

    Hierarchy_t* hierarchy = self->hierarchy;
    if (hierarchy) {
        Hierarchy_t_Destruct_00478B80(hierarchy);
        Mem_Free_00580EF0(hierarchy);
        self->hierarchy = nullptr;
    }
}

// Copies a name into the frame; the length is not checked against the 32 bytes there.
// @fn 0x005C07B0 void(ecx,s0)
extern "C" void Frame_t_SetName_005C07B0(Frame_t* self, const char* name)
{
    char* out = Frame_t_GetName_005C07A0(self);
    char c;
    do {
        c = *name++;
        *out++ = c;
    } while (c != '\0');
}
