// Animation data: the blend state kept per clump, animation hierarchies (one animation: a key
// sequence per bone plus its events), the compressed key formats, bone tables, and the groups
// (.ifp blocks) animations are loaded and looked up in. Also the small CEntityAnim helpers that
// start animations and set how they fade.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CAnimBlendClumpData_t.h"
#include "mh2/classes/CAnimBlendFrameData_t.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAnimBlendNode_t.h"
#include "mh2/classes/CAnimBlendSequence_t.h"
#include "mh2/classes/CAnimGroup_t.h"
#include "mh2/classes/CEntityAnim.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/CompressedMemoryStream.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/HierarchyBone_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/String_t.h"

namespace {

constexpr int32_t ROOT_BONE_ID = 1000;
constexpr int32_t NUM_HASH_BUCKETS = 64;
constexpr uint32_t PLAYER_AND_PED_FLAGS = 7;  // CEntity::classFlags bits every CPed has

// CAnimBlendAssociation::flags
enum AssociationFlags : uint16_t {
    ANIM_LINKED = 0x01,
    ANIM_PLAYING = 0x02,
    ANIM_PARTIAL = 0x20,   // moves only part of the body; kept behind the full-body ones
    ANIM_MOVEMENT = 0x40,  // moves in step with the others that have this flag
};

// CAnimBlendNode_t::flags
enum NodeFlags : uint8_t {
    NODE_REVERSED = 0x01,
    NODE_HAS_TRANSLATION = 0x02,
    NODE_FLAG_4 = 0x04,  // set everywhere except in level type 1 (?)
};

// Key format, the top three bits of CAnimBlendSequence_t::info.
enum KeyType : uint32_t {
    KEY_TRANSLATION = 1,     // keys have a translation, not only a rotation
    KEY_FIXED_TIME = 2,      // one time step, stored once at the start
    KEY_FIXED_ROTATION = 4,  // one rotation, stored once (only with KEY_TRANSLATION)
};

// A key after decoding.
struct DecodedKey {
    Vec3 translation;
    uint8_t unk_C[0x4];
    Quat rotation;
    float deltaTime;
};
MH2_SIZE(DecodedKey, 0x24);

// Header of a hierarchy's event list; the events (0xA0 bytes each) follow it.
struct AnimEventHeader {
    int32_t unk_0[3];
    int32_t numEvents;
};
MH2_SIZE(AnimEventHeader, 0x10);
constexpr int32_t EVENT_SIZE = 0xA0;

// One bucket of a group's name table: a std::vector of entries.
struct HashBucket {
    word_t allocator;
    void* begin;
    void* end;
    void* capacityEnd;
};
MH2_SIZE(HashBucket, 0x10);

struct HashEntry {
    void* value;
    const char* name;
};

}  // namespace

extern "C" {
extern int32_t g_NumBlendQuats_006EB48C;
extern Quat g_BlendQuats_006EB490[];
extern float g_BlendWeights_006EB468[];
extern DecodedKey g_DecodedKey_006EB520;
extern void* g_KeyDecoders_00693ED4[8];
extern int32_t g_GameState_006D3834;
extern float g_AnimTranslationScale_0069447C;
extern float g_InvAnimTranslationScale_006EB578;
extern float g_KeyTimeScale_00694484;
extern CAnimGroup_t* g_AnimGroups_006EB568;
extern int32_t g_NumAnimGroups_006EB56C;
extern String_t g_PathAllAnimsPc_00759584;
extern String_t g_PathIfp_007595F4;

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
Heap_t* GetHeap_00580E30();
void* Heap_t_Alloc_00580C30(Heap_t* self, uint32_t size);
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
void* Vec4Zero_00414A50(void* self);
char* _strupr_00631D23(char* text);

void* String_t_String_t_005FDA60(String_t* self);
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);
String_t* Paths_GetLevelFolder_0053CF10();

void CAnimBlendAssociation_Unlink_004AA9E0(CAnimBlendAssociation* self);
void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float time);
void CAnimBlendAssociation_SyncTime_004AAB50(CAnimBlendAssociation* self, CAnimBlendAssociation* other);
void CAnimBlendClumpData_t_RemoveAssociation_004AB660(CAnimBlendClumpData_t* self, CAnimBlendAssociation* association);
// The linker merged every "set the float at +0x18"; here it sets blendAmount.
void TvGlitch_t_SetHeight_0054FEA0(CAnimBlendAssociation* self, float blendAmount);
void Clump_t_CreateAnimData_005BB540(Clump_t* self);
int32_t Hierarchy_t_FindBoneIndex_005BB800(Clump_t* clump, int32_t boneId);
void Hierarchy_t_operatorAssign_007D1780(Hierarchy_t* self, const Hierarchy_t* other);
void* CompressedMemoryStream_CompressedMemoryStream_0053B9D0(CompressedMemoryStream* self, void* source,
    int32_t compressedSize, int32_t size);
void CompressedMemoryStream_Dtor_0053CB40(CompressedMemoryStream* self);
void CAnimBlendHierarchy_t_LoadSequences_004ACDC0(CAnimBlendHierarchy_t* self, void* stream);
void DecodeQuat16_004AD940(Quat* out, const int16_t* packed);
void CPed_RemoveAnimsUsing_00501CC0(CPed* self, CAnimBlendHierarchy_t* hierarchy);
HashEntry* FindInHashBucket_007D1D10(HashBucket* table, const char** name);
int32_t LoadAnimGroups_004AF620(const char* path);
}
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580C30 eax(ecx,s0)
// @abi 0x004149D0 void(s0,s1,s2,s3)
// @abi 0x00631D23 eax(s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDE20 eax(ecx,s0)
// @abi 0x005FE050 eax(ecx,s0)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x004AA9E0 void(ecx)
// @abi 0x004AAB80 void(ecx,s0)
// @abi 0x004AAB50 void(ecx,s0)
// @abi 0x004AB660 void(ecx,s0)
// @abi 0x0054FEA0 void(ecx,s0)
// @abi 0x005BB540 void(ecx)
// @abi 0x005BB800 eax(ecx,s0)
// @abi 0x007D1780 void(ecx,s0)
// @abi 0x0053B9D0 eax(ecx,s0,s1,s2)
// @abi 0x0053CB40 void(ecx)
// @abi 0x004ACDC0 void(ecx,s0)
// @abi 0x004AD940 void(s0,s1)
// @abi 0x00501CC0 void(ecx,s0)
// @abi 0x007D1D10 eax(ecx,s0)
// @abi 0x004AF620 eax(s0)

// Size of an array for operator new[]; all ones when it does not fit in 32 bits.
static inline uint32_t ArrayBytes(uint32_t count, uint32_t stride)
{
    uint64_t bytes = (uint64_t)count * stride;
    return bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes;
}

// new T[count] for a T with a constructor: the count is kept in the word before the array.
static inline void* NewArray(uint32_t count, uint32_t stride, void* constructor)
{
    uint32_t bytes = ArrayBytes(count, stride);
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(bytes > 0xFFFFFFFBu ? 0xFFFFFFFFu : bytes + 4);
    if (!block) {
        return nullptr;
    }
    *block = count;
    VectorConstructorIterator_004149D0(block + 1, stride, (int32_t)count, constructor);
    return block + 1;
}

// delete[] for such an array of elements without a destructor.
static inline void DeleteArray(void* array)
{
    if (array) {
        Mem_Free_00580EF0((uint32_t*)array - 1);
    }
}

static inline uint32_t KeyTypeOf(const CAnimBlendSequence_t* sequence)
{
    return sequence->info >> 29;
}

static inline int32_t NumKeys(const CAnimBlendSequence_t* sequence)
{
    return (sequence->info >> 14) & 0x7FFF;
}

static inline CAnimBlendClumpData_t* ClumpData(const CEntityAnim* self)
{
    return (CAnimBlendClumpData_t*)((Clump_t*)self->clump)->extraData;
}

// ---- Blending ----

// Adds a rotation and its weight to the list the frame update blends together.
// @fn 0x004AB6F0 void(s0,s1)
extern "C" void AddBlendQuat_004AB6F0(const Quat* rotation, float weight)
{
    if (weight > 0.0f) {
        int32_t index = g_NumBlendQuats_006EB48C;
        Quat& blendQuat = g_BlendQuats_006EB490[index];
        blendQuat.x = rotation->x;
        g_NumBlendQuats_006EB48C = index + 1;
        blendQuat.y = rotation->y;
        blendQuat.z = rotation->z;
        blendQuat.w = rotation->w;
        g_BlendWeights_006EB468[index] = weight;
    }
}

// Links an animation into the clump's list (partial ones at the end, others at the front),
// starts it at startTime and gives it its blend amount and extra flags.
// @fn 0x004AB7B0 eax(ecx,s0,s1:w,s2,s3)
extern "C" CAnimBlendAssociation* CAnimBlendClumpData_t_AddAssociation_004AB7B0(CAnimBlendClumpData_t* self,
    CAnimBlendAssociation* association, uint16_t flags, float startTime, float blendAmount)
{
    CAnimBlendClumpData_t_RemoveAssociation_004AB660(self, association);

    CAnimBlendAssociation* first = (CAnimBlendAssociation*)self->firstAssociation;
    if ((association->flags & ANIM_PARTIAL) && first) {
        CAnimBlendAssociation* last = first;
        while (last->next) {
            last = (CAnimBlendAssociation*)last->next;
        }
        // The original's general "insert after" also copies last->next, which is always null here.
        association->prev = last;
        last->next = association;
    } else {
        if (association->next) {
            ((CAnimBlendAssociation*)association->next)->prev = first;
        }
        if (first) {
            if (association->next) {
                first->next = association->next;
            }
            first->prev = association;
        }
        association->next = first;
        self->firstAssociation = association;
    }

    CAnimBlendAssociation_Start_004AAB80(association, startTime);
    TvGlitch_t_SetHeight_0054FEA0(association, blendAmount);
    association->flags |= flags;
    return association;
}

// @fn 0x0045FD50 void(ecx)
extern "C" void CAnimBlendClumpData_t_FreeFrames_0045FD50(CAnimBlendClumpData_t* self)
{
    if (self->frames) {
        DeleteArray(self->frames);
        self->frames = nullptr;
    }
}

// Replaces the per-bone blend frames with numFrames fresh ones that belong to no bone yet.
// @fn 0x007D1370 void(ecx,s0)
extern "C" void CAnimBlendClumpData_t_AllocFrames_007D1370(CAnimBlendClumpData_t* self, int32_t numFrames)
{
    DeleteArray(self->frames);
    self->frames = NewArray((uint32_t)numFrames, sizeof(CAnimBlendFrameData_t), (void*)Vec4Zero_00414A50);
    self->numFrames = (int16_t)numFrames;
    for (int32_t i = 0; i < numFrames; i++) {
        ((CAnimBlendFrameData_t*)self->frames)[i].flags = 0;
        ((CAnimBlendFrameData_t*)self->frames)[i].boneIndex = 0xFF;
    }
}

// Gives a clump its blend data: one frame per bone, the root bone's index, and for each bone the
// index of the same bone in another clump (when there is one).
// @fn 0x004ABE80 void(s0,s1)
extern "C" void InitClumpFrames_004ABE80(Clump_t* clump, Clump_t* target)
{
    Clump_t_CreateAnimData_005BB540(clump);
    Hierarchy_t* hierarchy = clump->hierarchy;
    CAnimBlendClumpData_t* data = (CAnimBlendClumpData_t*)clump->extraData;
    if (!hierarchy) {
        return;
    }

    CAnimBlendClumpData_t_AllocFrames_007D1370(data, hierarchy->numBones);
    CAnimBlendFrameData_t* frames = (CAnimBlendFrameData_t*)data->frames;
    for (int32_t i = 0; i < hierarchy->numBones; i++) {
        int32_t boneId = hierarchy->bones[i].id;
        if (boneId == ROOT_BONE_ID) {
            data->rootFrame = (int16_t)i;
            if (!target) {
                return;  // the root was all there was to find
            }
        }
        if (target) {
            frames[i].boneIndex = (uint8_t)Hierarchy_t_FindBoneIndex_005BB800(target, boneId);
        }
    }
}

// ---- Animation hierarchies ----

// Makes room for the animation's compressed keys; the caller reads them in.
// @fn 0x007D15A0 void(ecx,s0,s1)
extern "C" void CAnimBlendHierarchy_t_AllocCompressed_007D15A0(CAnimBlendHierarchy_t* self, int32_t compressedSize, int32_t size)
{
    void* data = Heap_t_Alloc_00580C30(GetHeap_00580E30(), (uint32_t)compressedSize);
    self->compressedSize = compressedSize;
    self->compressedData = data;
    self->uncompressedSize = size;
}

// Drops one user of a compressed animation; the last one frees the unpacked keys.
// @fn 0x004ACAF0 void(ecx)
extern "C" void CAnimBlendHierarchy_t_Release_004ACAF0(CAnimBlendHierarchy_t* self)
{
    if (!self->compressedData || --self->refCount != 0) {
        return;
    }
    Mem_Free_00580EF0(self->sequences);
    self->sequences = nullptr;
    if (self->keyFrameData) {
        Heap_t_Free_00580D80(GetHeap_00580E30(), self->keyFrameData);
        self->keyFrameData = nullptr;
    }
}

// Allocates the event list and copies its header; the caller reads the events in.
// @fn 0x0048F890 void(ecx,s0)
extern "C" void CAnimBlendHierarchy_t_AllocEvents_0048F890(CAnimBlendHierarchy_t* self, const AnimEventHeader* header)
{
    uint32_t bytes = (uint32_t)header->numEvents * EVENT_SIZE + sizeof(AnimEventHeader);
    AnimEventHeader* copy = (AnimEventHeader*)Heap_t_Alloc_00580C30(GetHeap_00580E30(), bytes);
    self->eventHeader = copy;
    copy->unk_0[0] = header->unk_0[0];
    copy->unk_0[1] = header->unk_0[1];
    copy->unk_0[2] = header->unk_0[2];
    copy->numEvents = header->numEvents;
    self->events = (AnimEventHeader*)self->eventHeader + 1;
}

// @fn 0x004ACB90 eax(ecx)
extern "C" int32_t CAnimBlendHierarchy_t_GetNumEvents_004ACB90(CAnimBlendHierarchy_t* self)
{
    return self->eventHeader ? ((AnimEventHeader*)self->eventHeader)->numEvents : 0;
}

// @fn 0x004ACBA0 eax(ecx,s0)
extern "C" void* CAnimBlendHierarchy_t_GetEvent_004ACBA0(CAnimBlendHierarchy_t* self, int32_t index)
{
    AnimEventHeader* header = (AnimEventHeader*)self->eventHeader;
    if (!header || index >= header->numEvents) {
        return nullptr;
    }
    return (uint8_t*)self->events + index * EVENT_SIZE;
}

// @fn 0x004ACBD0 void(ecx)
extern "C" void CAnimBlendHierarchy_t_Destructor_CAnimBlendHierarchy_004ACBD0(CAnimBlendHierarchy_t* self)
{
    for (int32_t i = 0; i < CAnimBlendHierarchy_t_GetNumEvents_004ACB90(self); i++) {
        void* event = CAnimBlendHierarchy_t_GetEvent_004ACBA0(self, i);
        int32_t type = AT(int32_t, event, 0x4C);
        // Only these two types own a block of matrices.
        if ((type == 1 || type == 2) && AT(void*, event, 0x78)) {
            Mem_Free_00580EF0(AT(void*, event, 0x78));
            AT(void*, event, 0x78) = nullptr;
        }
    }

    Mem_Free_00580EF0(self->sequences);
    self->sequences = nullptr;
    if (self->eventHeader) {
        Heap_t_Free_00580D80(GetHeap_00580E30(), self->eventHeader);
    }
    if (self->keyFrameData) {
        Heap_t_Free_00580D80(GetHeap_00580E30(), self->keyFrameData);
    }
    if (self->compressedData) {
        Heap_t_Free_00580D80(GetHeap_00580E30(), self->compressedData);
    }
    String_t_Dtor_005FDB40((String_t*)self);  // the name
}

// The key sequence that moves the given bone, or null.
// @fn 0x004ACC90 eax(ecx,s0)
extern "C" CAnimBlendSequence_t* CAnimBlendHierarchy_t_FindSequence_004ACC90(CAnimBlendHierarchy_t* self, int32_t boneId)
{
    CAnimBlendSequence_t* sequences = (CAnimBlendSequence_t*)self->sequences;
    for (int32_t i = 0; i < self->numSequences; i++) {
        if ((int32_t)(sequences[i].info & 0x3FFF) == boneId) {
            return &sequences[i];
        }
    }
    return nullptr;
}

// Adds a user of a compressed animation; the first one unpacks its keys.
// @fn 0x007D15F0 void(ecx)
extern "C" void CAnimBlendHierarchy_t_AddRef_007D15F0(CAnimBlendHierarchy_t* self)
{
    if (self->compressedData && self->refCount++ == 0) {
        CompressedMemoryStream stream;
        CompressedMemoryStream_CompressedMemoryStream_0053B9D0(&stream, self->compressedData, self->compressedSize,
            self->uncompressedSize);
        CAnimBlendHierarchy_t_LoadSequences_004ACDC0(self, &stream);
        CompressedMemoryStream_Dtor_0053CB40(&stream);
    }
}

// ---- Keys ----

// Decodes a key (clamped to the last one) into a buffer shared by all callers.
// @fn 0x004AD130 eax(ecx,s0)
extern "C" DecodedKey* CAnimBlendSequence_t_GetKeyFrame_004AD130(CAnimBlendSequence_t* self, int32_t index)
{
    int32_t last = NumKeys(self) - 1;
    CallC<void>(g_KeyDecoders_00693ED4[KeyTypeOf(self)], &g_DecodedKey_006EB520, index > last ? last : index, self->keyFrames);
    if (index >= last) {
        g_DecodedKey_006EB520.deltaTime = self->lastDeltaTime;
    }
    return &g_DecodedKey_006EB520;
}

// @fn 0x004AD190 void(ecx,s0)
extern "C" void CAnimBlendNode_t_SetSequence_004AD190(CAnimBlendNode_t* self, CAnimBlendSequence_t* sequence)
{
    self->sequence = sequence;
    if (!sequence) {
        self->flags &= (uint8_t)~(NODE_HAS_TRANSLATION | NODE_FLAG_4);
        return;
    }
    if (KeyTypeOf(sequence) & KEY_TRANSLATION) {
        self->flags |= NODE_HAS_TRANSLATION;
    } else {
        self->flags &= (uint8_t)~NODE_HAS_TRANSLATION;
    }
    if (g_GameState_006D3834 != 1) {
        self->flags |= NODE_FLAG_4;
    } else {
        self->flags &= (uint8_t)~NODE_FLAG_4;
    }
}

// Turns a node's playing direction around; the time left to the next key becomes the time
// already spent since it.
// @fn 0x004AD1D0 void(ecx,s0)
extern "C" void CAnimBlendNode_t_SetReversed_004AD1D0(CAnimBlendNode_t* self, int32_t reversed)
{
    bool isReversed = (self->flags & NODE_REVERSED) != 0;
    if ((reversed != 0) == isReversed) {
        return;
    }
    DecodedKey* key = CAnimBlendSequence_t_GetKeyFrame_004AD130((CAnimBlendSequence_t*)self->sequence, self->frameA);
    self->remainingTime = key->deltaTime - self->remainingTime;
    if (reversed) {
        self->flags |= NODE_REVERSED;
    } else {
        self->flags &= (uint8_t)~NODE_REVERSED;
    }
}

static inline float UnpackTranslation(int16_t value)
{
    return (float)((double)value * g_InvAnimTranslationScale_006EB578);
}

static inline float UnpackTime(int16_t value)
{
    return (float)((double)value * g_KeyTimeScale_00694484);
}

// The decoders below are the entries of g_KeyDecoders. Packed keys are 16-bit words:
// time step, rotation (4), translation (3), less whatever the format stores only once.

// Each key complete: time, rotation, translation.
// @fn 0x004AD9A0 void(s0,s1,s2)
extern "C" void DecodeKeyQuatTrans_004AD9A0(DecodedKey* out, int32_t index, const int16_t* data)
{
    const int16_t* key = data + index * 8;
    DecodeQuat16_004AD940(&out->rotation, key + 1);
    out->translation.x = UnpackTranslation(key[5]);
    out->translation.y = UnpackTranslation(key[6]);
    out->translation.z = UnpackTranslation(key[7]);
    out->deltaTime = index == 0 ? 0.0f : UnpackTime(key[0]);
}

// Each key: time, rotation.
// @fn 0x004ADA30 void(s0,s1,s2)
extern "C" void DecodeKeyQuat_004ADA30(DecodedKey* out, int32_t index, const int16_t* data)
{
    const int16_t* key = data + index * 5;
    DecodeQuat16_004AD940(&out->rotation, key + 1);
    out->deltaTime = index == 0 ? 0.0f : UnpackTime(key[0]);
}

// One time step for all, then rotation and translation per key.
// @fn 0x004ADA80 void(s0,s1,s2)
extern "C" void DecodeKeyQuatTransFixedDt_004ADA80(DecodedKey* out, int32_t index, const int16_t* data)
{
    if (index == 0) {
        DecodeKeyQuatTrans_004AD9A0(out, 0, data);
        return;
    }
    const int16_t* key = data + 1 + index * 7;
    DecodeQuat16_004AD940(&out->rotation, key);
    out->translation.x = UnpackTranslation(key[4]);
    out->translation.y = UnpackTranslation(key[5]);
    out->translation.z = UnpackTranslation(key[6]);
    out->deltaTime = UnpackTime(data[0]);
}

// One time step and one rotation for all, then a translation per key.
// @fn 0x004ADB10 void(s0,s1,s2)
extern "C" void DecodeKeyTransFixedQuatDt_004ADB10(DecodedKey* out, int32_t index, const int16_t* data)
{
    if (index == 0) {
        DecodeKeyQuatTrans_004AD9A0(out, 0, data);
        return;
    }
    const int16_t* key = data + 5 + index * 3;
    out->translation.x = UnpackTranslation(key[0]);
    out->translation.y = UnpackTranslation(key[1]);
    out->translation.z = UnpackTranslation(key[2]);
    out->deltaTime = UnpackTime(data[0]);
    DecodeQuat16_004AD940(&out->rotation, data + 1);
}

// One time step for all, then a rotation per key.
// @fn 0x004ADBA0 void(s0,s1,s2)
extern "C" void DecodeKeyQuatFixedDt_004ADBA0(DecodedKey* out, int32_t index, const int16_t* data)
{
    if (index == 0) {
        DecodeKeyQuat_004ADA30(out, 0, data);
        return;
    }
    DecodeQuat16_004AD940(&out->rotation, data + 1 + index * 4);
    out->deltaTime = UnpackTime(data[0]);
}

// The first key complete, then time and translation per key; the rotation never changes.
// @fn 0x004ADBF0 void(s0,s1,s2)
extern "C" void DecodeKeyTransFixedQuat_004ADBF0(DecodedKey* out, int32_t index, const int16_t* data)
{
    if (index == 0) {
        DecodeKeyQuatTrans_004AD9A0(out, 0, data);
        return;
    }
    const int16_t* key = data + 4 + index * 4;
    out->translation.x = UnpackTranslation(key[1]);
    out->translation.y = UnpackTranslation(key[2]);
    out->translation.z = UnpackTranslation(key[3]);
    out->deltaTime = UnpackTime(key[0]);
    DecodeQuat16_004AD940(&out->rotation, data + 1);
}

// Bytes taken by all keys of the sequence.
// @fn 0x004ADDB0 eax(ecx)
extern "C" int32_t CAnimBlendSequence_t_GetDataSize_004ADDB0(CAnimBlendSequence_t* self)
{
    int32_t numKeys = NumKeys(self);
    uint32_t type = KeyTypeOf(self);
    if (!(type & KEY_TRANSLATION)) {
        return (type & KEY_FIXED_TIME) ? numKeys * 8 + 2 : numKeys * 10;
    }
    if (type & KEY_FIXED_ROTATION) {
        return (type & KEY_FIXED_TIME) ? numKeys * 6 + 10 : numKeys * 8 + 8;
    }
    return (type & KEY_FIXED_TIME) ? numKeys * 14 + 2 : numKeys * 16;
}

// Where the packed key starts. Key 0 always includes the values that are stored only once.
// @fn 0x004ADE10 eax(ecx,s0)
extern "C" void* CAnimBlendSequence_t_GetKeyPointer_004ADE10(CAnimBlendSequence_t* self, int32_t index)
{
    uint32_t type = KeyTypeOf(self);
    int32_t offset;
    if (index == 0) {
        offset = 0;
    } else if (!(type & KEY_TRANSLATION)) {
        offset = (type & KEY_FIXED_TIME) ? index * 8 + 2 : index * 10;
    } else if (type & KEY_FIXED_TIME) {
        offset = (type & KEY_FIXED_ROTATION) ? index * 6 + 10 : index * 14 + 2;
    } else {
        offset = (type & KEY_FIXED_ROTATION) ? index * 8 + 8 : index * 16;
    }
    return (uint8_t*)self->keyFrames + offset;
}

// ---- Bone tables ----

// Index of the bone with this id, or -1.
// @fn 0x0042BB60 eax(ecx,s0)
extern "C" int32_t Hierarchy_t_FindBoneIndexById_0042BB60(Hierarchy_t* self, int32_t boneId)
{
    for (int32_t i = 0; i < self->numBones; i++) {
        if (self->bones[i].id == boneId) {
            return i;
        }
    }
    return -1;
}

// Frees the bone, key and matrix arrays (the pointers are left as they are).
// @fn 0x00478B80 void(ecx)
extern "C" void Hierarchy_t_Destruct_00478B80(Hierarchy_t* self)
{
    Mem_Free_00580EF0(self->bones);
    DeleteArray(self->keys);
    DeleteArray(self->matrices);
}

// Copy constructor.
// @fn 0x007D19B0 eax(ecx,s0)
extern "C" Hierarchy_t* Hierarchy_t_Hierarchy_t_007D19B0(Hierarchy_t* self, const Hierarchy_t* other)
{
    self->numBones = 0;
    AT(uint8_t, self, 0x4) = 0;
    AT(int32_t, self, 0x8) = 0;
    self->bones = nullptr;
    self->keys = nullptr;
    self->matrices = nullptr;
    Hierarchy_t_operatorAssign_007D1780(self, other);
    return self;
}

// ---- Animation groups ----

// @fn 0x004A3F90 eax(s0)
extern "C" CAnimGroup_t* FindAnimGroup_004A3F90(const char* name)
{
    for (int32_t i = 0; i < g_NumAnimGroups_006EB56C; i++) {
        CAnimGroup_t* group = &g_AnimGroups_006EB568[i];
        if (String_t_Equals_005FDA80((String_t*)group, name)) {
            return group;
        }
    }
    return nullptr;
}

// Takes every animation of the group off the peds in the list, before the group goes away.
// @fn 0x007D19E0 void(s0,s1,s2)
extern "C" void StopGroupAnimsOnPeds_007D19E0(CAnimGroup_t* group, CPed** entities, int32_t numEntities)
{
    for (int32_t anim = 0; anim < group->numAnims; anim++) {
        for (int32_t i = 0; i < numEntities; i++) {
            CPed* ped = entities[i];
            if ((ped->classFlags & PLAYER_AND_PED_FLAGS) == PLAYER_AND_PED_FLAGS) {
                CPed_RemoveAnimsUsing_00501CC0(ped, (CAnimBlendHierarchy_t*)group->hierarchies + anim);
            }
        }
    }
}

// Looks an animation up by name, whatever its case.
// @fn 0x007D1E80 eax(s0,s1)
extern "C" CAnimBlendHierarchy_t* CAnimGroup_t_FindHierarchyByName_007D1E80(const char* name, CAnimGroup_t* group)
{
    char upperName[128];
    char* out = upperName;
    while ((*out++ = *name++) != '\0') {
    }
    _strupr_00631D23(upperName);

    const char* key = upperName;
    HashEntry* entry = FindInHashBucket_007D1D10(&AT(HashBucket, group, 0x18), &key);
    return entry ? (CAnimBlendHierarchy_t*)entry->value : nullptr;
}

// Frees one of a group's two name tables, last bucket first.
// @fn 0x004CBDC0 void(ecx)
extern "C" void CAnimGroup_t_FreeHashBuckets_004CBDC0(HashBucket* table)
{
    for (int32_t i = NUM_HASH_BUCKETS - 1; i >= 0; i--) {
        if (table[i].begin) {
            Mem_Free_00580EF0(table[i].begin);
        }
        table[i].begin = nullptr;
        table[i].end = nullptr;
        table[i].capacityEnd = nullptr;
    }
}

// @fn 0x004AED50 void(ecx)
extern "C" void CAnimGroup_t_Destructor_CAnimGroup_004AED50(CAnimGroup_t* self)
{
    CAnimBlendHierarchy_t* hierarchies = (CAnimBlendHierarchy_t*)self->hierarchies;
    if (hierarchies) {
        int32_t count = ((int32_t*)hierarchies)[-1];  // kept there by new[]
        for (int32_t i = count - 1; i >= 0; i--) {
            CAnimBlendHierarchy_t_Destructor_CAnimBlendHierarchy_004ACBD0(&hierarchies[i]);
        }
        DeleteArray(hierarchies);
    }
    CAnimGroup_t_FreeHashBuckets_004CBDC0(&AT(HashBucket, self, 0x418));
    CAnimGroup_t_FreeHashBuckets_004CBDC0(&AT(HashBucket, self, 0x18));
    String_t_Dtor_005FDB40((String_t*)self);  // the name
}

static inline void InitHashBuckets(HashBucket* table)
{
    for (int32_t i = 0; i < NUM_HASH_BUCKETS; i++) {
        table[i].begin = nullptr;
        table[i].end = nullptr;
        table[i].capacityEnd = nullptr;
    }
}

// @fn 0x004A3F00 eax(ecx)
extern "C" CAnimGroup_t* CAnimGroup_t_CAnimGroup_004A3F00(CAnimGroup_t* self)
{
    String_t_String_t_005FDA60((String_t*)self);  // the name
    self->numAnims = 0;
    self->hierarchies = nullptr;
    self->bodyTable = nullptr;
    self->torsoTable = nullptr;
    InitHashBuckets(&AT(HashBucket, self, 0x18));
    InitHashBuckets(&AT(HashBucket, self, 0x418));
    return self;
}

// Loads the level's own animation file; false when it could not be opened.
// @fn 0x007D2450 eax()
extern "C" int32_t LoadAnimFile_007D2450()
{
    String_t path;
    String_t_String_t_005FDE20(&path, Paths_GetLevelFolder_0053CF10());
    String_t_AppendString_005FE050(&path, &g_PathAllAnimsPc_00759584);
    String_t_AppendString_005FE050(&path, &g_PathIfp_007595F4);
    int32_t loaded = LoadAnimGroups_004AF620(path.text);
    String_t_Dtor_005FDB40(&path);
    return loaded != 0;
}

// How many steps per unit key translations are stored in; the coarser one reaches further.
// @fn 0x004AF880 void(s0:b)
extern "C" void SetAnimTranslationScale_004AF880(bool coarse)
{
    g_AnimTranslationScale_0069447C = coarse ? 1024.0f : 2048.0f;
    g_InvAnimTranslationScale_006EB578 = (float)(1.0 / g_AnimTranslationScale_0069447C);
}

// ---- Entity animations ----

// Blends the animation to a target amount, at the speed of a full blend in the given time.
// @fn 0x004AF8F0 void(ecx,s0,s1,s2)
extern "C" void CEntityAnim_SetBlendTo_004AF8F0(CEntityAnim* self, CAnimBlendAssociation* anim, float time, float target)
{
    (void)self;
    anim->blendTarget = target;
    anim->blendDelta = (float)(1.0 / time);
}

// Blends the animation out so that it is gone after the given time.
// @fn 0x004AF910 void(ecx,s0,s1,s2)
extern "C" void CEntityAnim_SetFadeOut_004AF910(CEntityAnim* self, CAnimBlendAssociation* anim, float time, float target)
{
    (void)self;
    anim->blendTarget = target;
    if (anim->blendAmount > 0.0f) {
        anim->blendDelta = (float)(-1.0 / time * anim->blendAmount);
    } else {
        anim->blendDelta = -1.0f;
    }
}

// Unlinks the clump's animations that are (or are not) partial.
static inline void RemoveAnims(CAnimBlendClumpData_t* data, bool partial)
{
    CAnimBlendAssociation* anim = (CAnimBlendAssociation*)data->firstAssociation;
    while (anim) {
        CAnimBlendAssociation* next = (CAnimBlendAssociation*)anim->next;
        if (((anim->flags & ANIM_PARTIAL) != 0) == partial) {
            if (anim == data->firstAssociation) {
                data->firstAssociation = next;
            }
            CAnimBlendAssociation_Unlink_004AA9E0(anim);
        }
        anim = next;
    }
}

// @fn 0x004AF960 void(ecx)
extern "C" void CEntityAnim_RemoveNonPartialAnims_004AF960(CEntityAnim* self)
{
    RemoveAnims(ClumpData(self), false);
}

// @fn 0x004AF970 void(ecx)
extern "C" void CEntityAnim_RemovePartialAnims_004AF970(CEntityAnim* self)
{
    RemoveAnims(ClumpData(self), true);
}

// Starts an animation on the entity. A movement animation picks up the step of another one
// that is already playing; anything else starts from the beginning.
// @fn 0x004AF980 void(ecx,s0,s1,s2:w)
extern "C" void CEntityAnim_StartAnim_004AF980(CEntityAnim* self, CAnimBlendAssociation* anim, float blend, uint16_t flags)
{
    CAnimBlendClumpData_t_AddAssociation_004AB7B0(ClumpData(self), anim, flags, 0.0f, blend);
    anim->flags |= ANIM_LINKED;
    anim->blendDelta = 0.0f;

    if (anim->flags & ANIM_MOVEMENT) {
        CAnimBlendAssociation* other = (CAnimBlendAssociation*)ClumpData(self)->firstAssociation;
        for (; other; other = (CAnimBlendAssociation*)other->next) {
            if (other != anim && (other->flags & ANIM_MOVEMENT)) {
                CAnimBlendAssociation_SyncTime_004AAB50(anim, other);
                anim->flags |= ANIM_PLAYING;
                return;
            }
        }
    }
    CAnimBlendAssociation_Start_004AAB80(anim, 0.0f);
}
