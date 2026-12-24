// Particle effects: infos and their interpolated keys, memory pools, systems and culling.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/FxEmitterBP_c.h"
#include "mh2/classes/FxFrustumInfo_t.h"
#include "mh2/classes/FxInfoSpriteRect_c.h"
#include "mh2/classes/FxInfo_c.h"
#include "mh2/classes/FxInterpInfo255_c.h"
#include "mh2/classes/FxInterpInfo32_c.h"
#include "mh2/classes/FxInterpInfoFloat_c.h"
#include "mh2/classes/FxInterpInfoU255_c.h"
#include "mh2/classes/FxInterpInfo_c.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxMemoryBlock_t.h"
#include "mh2/classes/FxMemoryPool_t.h"
#include "mh2/classes/FxParticle_t.h"
#include "mh2/classes/FxPrimBP_c.h"
#include "mh2/classes/FxPrim_c.h"
#include "mh2/classes/FxPrtMult_t.h"
#include "mh2/classes/FxSphere_t.h"
#include "mh2/classes/FxSystemBP_t.h"
#include "mh2/classes/FxSystem_t.h"

// The common shape of the info classes: the info itself, then its keys (at 8).
struct FxInfoWithFloatKeys : FxInfo_c {
    FxInterpInfoFloat_c keys;
};
MH2_SIZE(FxInfoWithFloatKeys, 0x1C);

struct FxInfoWithU255Keys : FxInfo_c {
    FxInterpInfoU255_c keys;
};
MH2_SIZE(FxInfoWithU255Keys, 0x1C);

struct FxInfoWith255Keys : FxInfo_c {
    FxInterpInfo255_c keys;
};
MH2_SIZE(FxInfoWith255Keys, 0x1C);

// What FxSystem_t_GetBoundingBox collects.
struct FxBounds {
    float minX, maxX;
    float minY, maxY;
    float minZ, maxZ;
};
MH2_SIZE(FxBounds, 0x18);

// Argument of the compiler-made deleting destructors.
enum { DELETE_FREE_MEMORY = 1, DELETE_ARRAY = 2 };

extern "C" {
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x005751C0 void(ecx)
void Sub_005751C0(FxInfo_c* self);
// @abi 0x00579450 void(ecx)
void Sub_00579450(FxInterpInfo_c* self);
// @abi 0x005795D0 void(ecx)
void Sub_005795D0(FxInterpInfoFloat_c* self);
// @abi 0x005799F0 void(ecx)
void Sub_005799F0(FxInterpInfoU255_c* self);
// @abi 0x00579B70 void(ecx)
void Sub_00579B70(FxInterpInfo32_c* self);
// @abi 0x00579CF0 void(ecx)
void Sub_00579CF0(FxInterpInfo255_c* self);
// @abi 0x00572BD0 void(ecx)
void Sub_00572BD0(FxEmitterBP_c* self);
// @abi 0x0057DA60 eax(s0,s1,s2)
word_t FxReadFile_0057DA60(word_t file, void* buffer, word_t size);
// @abi 0x00579E50 eax(ecx,s0)
void* FxMemoryPool_t_AllocWords_00579E50(FxMemoryPool_t* self, int32_t count);
// @abi 0x00575BF0 eax(ecx,s0)
void* FxMemoryPool_t_AllocDwords_00575BF0(FxMemoryPool_t* self, int32_t count);
// @abi 0x0057A350 eax(s0,s1,s2,s3)
int32_t FxManager_t_ShouldCreate_0057A350(FxSystemBP_t* blueprint, const Matrix* matrix, Matrix* parentMatrix, word_t a4);
// @abi 0x0057A4A0 void(ecx,s0)
void FxManager_t_ReturnParticle_0057A4A0(FxManager_t* self, FxParticle_t* particle);
// @abi 0x0057CF60 eax(ecx)
FxSystem_t* FxSystem_t_FxSystem_t_0057CF60(void* memory);
// @abi 0x0057D000 void(ecx,s0,s1,s2,s3)
void FxSystem_t_Init_0057D000(FxSystem_t* self, FxSystemBP_t* blueprint, const Matrix* matrix, Matrix* parentMatrix, int32_t a4);
// @abi 0x0057A1E0 void(ecx,s0)
void List_t_AddItem_0057A1E0(void* list, void* item);
// @abi 0x0057A220 void(ecx,s0)
void List_t_RemoveItem_0057A220(void* list, void* item);
// @abi 0x0057A280 eax(ecx)
void* List_t_RemoveHead_0057A280(void* list);
// @abi 0x0057B3B0 void(s0)
void DetachFxFromEntities_0057B3B0(FxSystem_t* system);
// @abi 0x004ADEE0 eax(ecx,s0)
Matrix* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(float* out, const float* a, const float* b);
// @abi 0x0057C750 st0(ecx,s0)
float PlaneDistance_0057C750(const float* point, const FxPlane_t* plane);

void FxSystem_t_DeletePrims_0057C9A0(FxSystem_t* self);
void FxSystem_t_Exit_0057CFC0(FxSystem_t* self);

extern uint8_t vt_FxInterpInfo_c_00667D64[];
extern uint8_t vt_FxInterpInfoFloat_c_00667D74[];
extern uint8_t vt_FxInterpInfoU255_c_00667D84[];
extern uint8_t vt_FxInterpInfo32_c_00667D94[];
extern uint8_t vt_FxInterpInfo255_c_00667DA4[];

// pools[0] holds uint16 values, pools[1] int16, pools[2] float.
extern FxManager_t g_FxManager_0076BF38;
}

// Destroys one sprite rectangle info or an array of them.
// For an array the element count is stored just before it; returns the start of the memory.
// @fn 0x00578E60 eax(ecx,s0:b)
extern "C" void* FxInfoSpriteRect_c_VectorDeletingDtor_00578E60(FxInfoWith255Keys* self, uint8_t flags)
{
    if (flags & DELETE_ARRAY) {
        int32_t* count = (int32_t*)self - 1;
        for (int32_t i = *count - 1; i >= 0; i--) {
            Sub_00579CF0(&self[i].keys);
            Sub_005751C0(&self[i]);
        }
        if (flags & DELETE_FREE_MEMORY) {
            Mem_Free_00580EF0(count);
        }
        return count;
    }

    Sub_00579CF0(&self->keys);
    Sub_005751C0(self);
    if (flags & DELETE_FREE_MEMORY) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destroys one info with float keys or an array of them; shared by all such classes.
// For an array the element count is stored just before it; returns the start of the memory.
// @fn 0x00578EF0 eax(ecx,s0:b)
extern "C" void* FxInfoInterpFloatVectorDeletingDtor_00578EF0(FxInfoWithFloatKeys* self, uint8_t flags)
{
    if (flags & DELETE_ARRAY) {
        int32_t* count = (int32_t*)self - 1;
        for (int32_t i = *count - 1; i >= 0; i--) {
            Sub_005795D0(&self[i].keys);
            Sub_005751C0(&self[i]);
        }
        if (flags & DELETE_FREE_MEMORY) {
            Mem_Free_00580EF0(count);
        }
        return count;
    }

    Sub_005795D0(&self->keys);
    Sub_005751C0(self);
    if (flags & DELETE_FREE_MEMORY) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destroys one info with U255 keys or an array of them; shared by all such classes.
// For an array the element count is stored just before it; returns the start of the memory.
// @fn 0x00578F80 eax(ecx,s0:b)
extern "C" void* FxInfoInterpU255VectorDeletingDtor_00578F80(FxInfoWithU255Keys* self, uint8_t flags)
{
    if (flags & DELETE_ARRAY) {
        int32_t* count = (int32_t*)self - 1;
        for (int32_t i = *count - 1; i >= 0; i--) {
            Sub_005799F0(&self[i].keys);
            Sub_005751C0(&self[i]);
        }
        if (flags & DELETE_FREE_MEMORY) {
            Mem_Free_00580EF0(count);
        }
        return count;
    }

    Sub_005799F0(&self->keys);
    Sub_005751C0(self);
    if (flags & DELETE_FREE_MEMORY) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Moves the infos the predicate accepts to the front; returns the first one of the rest.
// @fn 0x00579320 eax(s0,s1,s2)
extern "C" FxInfo_c** PartitionInfos_00579320(FxInfo_c** first, FxInfo_c** last, void* predicate)
{
    while (true) {
        while (first != last && CallThis<bool>(predicate, *first)) {
            first++;
        }
        if (first == last) {
            return first;
        }
        do {
            last--;
            if (first == last) {
                return first;
            }
        } while (!CallThis<bool>(predicate, *last));

        FxInfo_c* rejected = *first;
        *first = *last;
        *last = rejected;
        first++;
    }
}

// @fn 0x00579430 eax(ecx)
extern "C" FxInterpInfo_c* FxInterpInfo_c_FxInterpInfo_c_00579430(FxInterpInfo_c* self)
{
    self->vtable = (void**)vt_FxInterpInfo_c_00667D64;
    self->looped = 0;
    self->times = nullptr;
    return self;
}

// @fn 0x005795B0 eax(ecx)
extern "C" FxInterpInfoFloat_c* FxInterpInfoFloat_c_FxInterpInfoFloat_c_005795B0(FxInterpInfoFloat_c* self)
{
    FxInterpInfo_c_FxInterpInfo_c_00579430(self);
    self->values = nullptr;
    self->currentKey = 0;
    self->vtable = (void**)vt_FxInterpInfoFloat_c_00667D74;
    return self;
}

// @fn 0x005799D0 eax(ecx)
extern "C" FxInterpInfoU255_c* FxInterpInfoU255_c_FxInterpInfoU255_c_005799D0(FxInterpInfoU255_c* self)
{
    FxInterpInfo_c_FxInterpInfo_c_00579430(self);
    self->values = nullptr;
    self->currentKey = 0;
    self->vtable = (void**)vt_FxInterpInfoU255_c_00667D84;
    return self;
}

// @fn 0x00579B50 eax(ecx)
extern "C" FxInterpInfo32_c* FxInterpInfo32_c_FxInterpInfo32_c_00579B50(FxInterpInfo32_c* self)
{
    FxInterpInfo_c_FxInterpInfo_c_00579430(self);
    self->values = nullptr;
    self->currentKey = 0;
    self->vtable = (void**)vt_FxInterpInfo32_c_00667D94;
    return self;
}

// @fn 0x00579CD0 eax(ecx)
extern "C" FxInterpInfo255_c* FxInterpInfo255_c_FxInterpInfo255_c_00579CD0(FxInterpInfo255_c* self)
{
    FxInterpInfo_c_FxInterpInfo_c_00579430(self);
    self->values = nullptr;
    self->currentKey = 0;
    self->vtable = (void**)vt_FxInterpInfo255_c_00667DA4;
    return self;
}

// @fn 0x00579F40 eax(ecx,s0:b)
extern "C" FxInterpInfo_c* FxInterpInfo_c_ScalarDeletingDtor_00579F40(FxInterpInfo_c* self, uint8_t flags)
{
    Sub_00579450(self);
    if (flags & DELETE_FREE_MEMORY) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Reads what all key lists share: loop flag, key count, key times and channel count.
// @fn 0x00579F60 void(ecx,s0)
extern "C" void FxInterpInfo_c_LoadKeys_00579F60(FxInterpInfo_c* self, word_t file)
{
    FxReadFile_0057DA60(file, &self->looped, 4);
    FxReadFile_0057DA60(file, &self->numKeys, 1);
    self->times = (uint16_t*)FxMemoryPool_t_AllocWords_00579E50(&g_FxManager_0076BF38.pools[0], self->numKeys);
    FxReadFile_0057DA60(file, self->times, self->numKeys * 2);
    FxReadFile_0057DA60(file, &self->numChannels, 1);
}

// @fn 0x00579FC0 eax(ecx,s0:b)
extern "C" FxInterpInfoFloat_c* FxInterpInfoFloat_c_ScalarDeletingDtor_00579FC0(FxInterpInfoFloat_c* self, uint8_t flags)
{
    Sub_005795D0(self);
    if (flags & DELETE_FREE_MEMORY) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Reads the keys, then one array of floats per channel.
// @fn 0x00579FE0 void(ecx,s0)
extern "C" void FxInterpInfoFloat_c_Load_00579FE0(FxInterpInfoFloat_c* self, word_t file)
{
    int32_t ignored;  // the first word of the block is read and not used
    FxReadFile_0057DA60(file, &ignored, 4);
    FxInterpInfo_c_LoadKeys_00579F60(self, file);

    for (int32_t channel = 0; channel < self->numChannels; channel++) {
        self->values[channel] = (float*)FxMemoryPool_t_AllocDwords_00575BF0(&g_FxManager_0076BF38.pools[2], self->numKeys);
        FxReadFile_0057DA60(file, self->values[channel], self->numKeys * 4);
    }
}

// @fn 0x0057A050 eax(ecx,s0:b)
extern "C" FxInterpInfoU255_c* FxInterpInfoU255_c_ScalarDeletingDtor_0057A050(FxInterpInfoU255_c* self, uint8_t flags)
{
    Sub_005799F0(self);
    if (flags & DELETE_FREE_MEMORY) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Reads the keys, then one array of uint16 values per channel.
// @fn 0x0057A070 void(ecx,s0)
extern "C" void FxInterpInfoU255_c_Load_0057A070(FxInterpInfoU255_c* self, word_t file)
{
    int32_t ignored;  // the first word of the block is read and not used
    FxReadFile_0057DA60(file, &ignored, 4);
    FxInterpInfo_c_LoadKeys_00579F60(self, file);

    for (int32_t channel = 0; channel < self->numChannels; channel++) {
        self->values[channel] = (uint16_t*)FxMemoryPool_t_AllocWords_00579E50(&g_FxManager_0076BF38.pools[0], self->numKeys);
        FxReadFile_0057DA60(file, self->values[channel], self->numKeys * 2);
    }
}

// @fn 0x0057A0E0 eax(ecx,s0:b)
extern "C" FxInterpInfo32_c* FxInterpInfo32_c_ScalarDeletingDtor_0057A0E0(FxInterpInfo32_c* self, uint8_t flags)
{
    Sub_00579B70(self);
    if (flags & DELETE_FREE_MEMORY) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Reads the keys, then one array of int16 values per channel. FxInterpInfo255_c uses it too.
// @fn 0x0057A100 void(ecx,s0)
extern "C" void FxInterpInfo32_c_Load_0057A100(FxInterpInfo32_c* self, word_t file)
{
    int32_t ignored;  // the first word of the block is read and not used
    FxReadFile_0057DA60(file, &ignored, 4);
    FxInterpInfo_c_LoadKeys_00579F60(self, file);

    for (int32_t channel = 0; channel < self->numChannels; channel++) {
        self->values[channel] = (int16_t*)FxMemoryPool_t_AllocWords_00579E50(&g_FxManager_0076BF38.pools[1], self->numKeys);
        FxReadFile_0057DA60(file, self->values[channel], self->numKeys * 2);
    }
}

// @fn 0x0057A170 eax(ecx,s0:b)
extern "C" FxInterpInfo255_c* FxInterpInfo255_c_ScalarDeletingDtor_0057A170(FxInterpInfo255_c* self, uint8_t flags)
{
    Sub_00579CF0(self);
    if (flags & DELETE_FREE_MEMORY) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Creates a running effect from its blueprint and adds it to the list of systems.
// @fn 0x0057A360 eax(ecx,s0,s1,s2,s3)
extern "C" FxSystem_t* FxManager_t_CreateFxSystemFromBP_0057A360(
    FxManager_t* self, FxSystemBP_t* blueprint, const Matrix* matrix, Matrix* parentMatrix, word_t a4)
{
    if (!blueprint) {
        return nullptr;
    }
    if (!FxManager_t_ShouldCreate_0057A350(blueprint, matrix, parentMatrix, a4)) {
        return nullptr;
    }

    void* memory = Mem_Alloc_00580ED0(sizeof(FxSystem_t));
    FxSystem_t* system = memory ? FxSystem_t_FxSystem_t_0057CF60(memory) : nullptr;
    FxSystem_t_Init_0057D000(system, blueprint, matrix, parentMatrix, -1);
    List_t_AddItem_0057A1E0(&self->systemsHead, system);
    return system;
}

// Takes a particle from the free list, null when there is none or creation is refused.
// @fn 0x0057A4B0 eax(ecx,s0:b)
extern "C" FxParticle_t* FxManager_t_GetParticle_0057A4B0(FxManager_t* self, bool refuse)
{
    if (refuse) {
        return nullptr;
    }
    return (FxParticle_t*)List_t_RemoveHead_0057A280(&self->freeParticlesHead);
}

// The second name (such as "MAX_FLOAT_STORE") is not used.
// @fn 0x0057A690 void(ecx,s0,s1)
extern "C" void FxMemoryPool_t_Init_0057A690(FxMemoryPool_t* self, const char* typeName, const char* limitName)
{
    (void)limitName;
    self->fullBlocks = nullptr;
    self->partialBlocks = nullptr;

    char* out = self->typeName;
    char c;
    do {
        c = *typeName++;
        *out++ = c;
    } while (c != 0);
}

// Frees all blocks of a pool of plain values.
// @fn 0x0057A4D0 void(ecx)
extern "C" void FxMemoryPool_t_FreeRaw_0057A4D0(FxMemoryPool_t* self)
{
    while (self->fullBlocks) {
        Mem_Free_00580EF0(self->fullBlocks->data);
        FxMemoryBlock_t* next = self->fullBlocks->next;
        Mem_Free_00580EF0(self->fullBlocks);
        self->fullBlocks = next;
    }
    while (self->partialBlocks) {
        Mem_Free_00580EF0(self->partialBlocks->data);
        FxMemoryBlock_t* next = self->partialBlocks->next;
        Mem_Free_00580EF0(self->partialBlocks);
        self->partialBlocks = next;
    }
    self->numAllocated = 0;
}

// Frees all blocks of a pool of objects with a virtual destructor. The element count is
// stored just before each array; an empty array has no first object to ask, so it is freed directly.
// @fn 0x0057A6C0 void(ecx)
extern "C" void FxMemoryPool_t_FreeWithVirtualDtor_0057A6C0(FxMemoryPool_t* self)
{
    while (self->fullBlocks) {
        if (void* objects = self->fullBlocks->data) {
            int32_t* count = (int32_t*)objects - 1;
            if (*count != 0) {
                CallThis<void>(VFUNC(objects, 0x0), objects, (int32_t)(DELETE_ARRAY | DELETE_FREE_MEMORY));
            } else {
                Mem_Free_00580EF0(count);
            }
        }
        FxMemoryBlock_t* next = self->fullBlocks->next;
        Mem_Free_00580EF0(self->fullBlocks);
        self->fullBlocks = next;
    }
    while (self->partialBlocks) {
        if (void* objects = self->partialBlocks->data) {
            int32_t* count = (int32_t*)objects - 1;
            if (*count != 0) {
                CallThis<void>(VFUNC(objects, 0x0), objects, (int32_t)(DELETE_ARRAY | DELETE_FREE_MEMORY));
            } else {
                Mem_Free_00580EF0(count);
            }
        }
        FxMemoryBlock_t* next = self->partialBlocks->next;
        Mem_Free_00580EF0(self->partialBlocks);
        self->partialBlocks = next;
    }
    self->numAllocated = 0;
}

// Frees all blocks of a pool of objects that need no destructor but have a count before the array.
// @fn 0x0057AB80 void(ecx)
extern "C" void FxMemoryPool_t_FreeWithHeader_0057AB80(FxMemoryPool_t* self)
{
    while (self->fullBlocks) {
        if (void* objects = self->fullBlocks->data) {
            Mem_Free_00580EF0((int32_t*)objects - 1);
        }
        FxMemoryBlock_t* next = self->fullBlocks->next;
        Mem_Free_00580EF0(self->fullBlocks);
        self->fullBlocks = next;
    }
    while (self->partialBlocks) {
        if (void* objects = self->partialBlocks->data) {
            Mem_Free_00580EF0((int32_t*)objects - 1);
        }
        FxMemoryBlock_t* next = self->partialBlocks->next;
        Mem_Free_00580EF0(self->partialBlocks);
        self->partialBlocks = next;
    }
    self->numAllocated = 0;
}

// Gives the system's particles back, unlinks it from everything and deletes it.
// @fn 0x0057B880 void(ecx,s0)
extern "C" void FxManager_t_DestroyFxSystem_0057B880(FxManager_t* self, FxSystem_t* system)
{
    for (int32_t i = 0; i < system->blueprint->numPrims; i++) {
        FxParticle_t* particle = system->blueprint->prims[i]->particlesHead;
        while (particle) {
            FxParticle_t* next = particle->next;
            if (particle->system == system) {
                List_t_RemoveItem_0057A220(&system->blueprint->prims[i]->particlesHead, particle);
                FxManager_t_ReturnParticle_0057A4A0(&g_FxManager_0076BF38, particle);
            }
            particle = next;
        }
    }

    List_t_RemoveItem_0057A220(&self->systemsHead, system);
    DetachFxFromEntities_0057B3B0(system);
    FxSystem_t_DeletePrims_0057C9A0(system);
    FxSystem_t_Exit_0057CFC0(system);
    Mem_Free_00580EF0(system);
}

// Destroys every running system and frees the arrays used for sorting them.
// @fn 0x0057B920 void(ecx)
extern "C" void FxManager_t_DestroyAllFxSystems_0057B920(FxManager_t* self)
{
    FxSystem_t* system = self->systemsHead;
    while (system) {
        FxSystem_t* next = system->next;
        FxManager_t_DestroyFxSystem_0057B880(self, system);
        system = next;
    }

    Mem_Free_00580EF0(self->sortEntries);
    Mem_Free_00580EF0(self->sortPointers);
    self->sortEntries = nullptr;
    self->sortPointers = nullptr;
    self->sortCapacity = 0;
}

// Updates the particles of every emitter; always returns 0.
// @fn 0x0057C7A0 eax(ecx,s0)
extern "C" int32_t FxSystemBP_t_Update_0057C7A0(FxSystemBP_t* self, float timeStep)
{
    for (int32_t i = 0; i < self->numPrims; i++) {
        FxPrimBP_c* prim = self->prims[i];
        CallThis<void>(VFUNC(prim, 0xC), prim, timeStep);
    }
    return 0;
}

// @fn 0x0057C7E0 void(ecx,s0)
extern "C" void FxSystemBP_t_Render_0057C7E0(FxSystemBP_t* self, word_t renderArg)
{
    for (int32_t i = 0; i < self->numPrims; i++) {
        FxPrimBP_c* prim = self->prims[i];
        CallThis<void>(VFUNC(prim, 0x10), prim, renderArg);
    }
}

// Starts the effect, from the beginning unless playStatus is 2, and lets it delete itself at the
// end if it is one that plays only once.
// @fn 0x0057C810 void(ecx)
extern "C" void FxSystem_t_PlayAndKill_0057C810(FxSystem_t* self)
{
    if (self->playStatus != 2) {
        self->time = 0.0f;
        for (int32_t i = 0; i < self->blueprint->numPrims; i++) {
            FxPrim_c* prim = self->prims[i];
            CallThis<void>(VFUNC(prim, 0xC), prim);
        }
    }
    self->playStatus = 0;
    self->killStatus = self->blueprint->playMode == 0 ? 1 : 0;
}

// Stops the effect and rewinds it.
// @fn 0x0057C870 void(ecx)
extern "C" void FxSystem_t_Stop_0057C870(FxSystem_t* self)
{
    self->time = 0.0f;
    self->playStatus = 1;
    for (int32_t i = 0; i < self->blueprint->numPrims; i++) {
        FxPrim_c* prim = self->prims[i];
        CallThis<void>(VFUNC(prim, 0xC), prim);
    }
}

// Like FxSystem_t_PlayAndKill, but leaves killStatus alone for effects that do not play just once.
// @fn 0x0057C8C0 void(ecx)
extern "C" void FxSystem_t_PlayAndKill2_0057C8C0(FxSystem_t* self)
{
    if (self->playStatus != 2) {
        self->time = 0.0f;
        for (int32_t i = 0; i < self->blueprint->numPrims; i++) {
            FxPrim_c* prim = self->prims[i];
            CallThis<void>(VFUNC(prim, 0xC), prim);
        }
    }
    self->playStatus = 0;
    if (self->blueprint->playMode == 0) {
        self->killStatus = 1;
    }
}

// Adds a particle by hand to every emitter of the system. The new particle is moved ahead by timeStep at once.
// @fn 0x0057C920 void(ecx,s0,s1,s2,s3,s4)
extern "C" void FxSystem_t_AddParticle_0057C920(
    FxSystem_t* self, const Vec4* position, const Vec4* velocity, float timeStep, const FxPrtMult_t* multipliers, int32_t isLocalSpace)
{
    for (int32_t i = 0; i < self->blueprint->numPrims; i++) {
        FxPrim_c* prim = self->prims[i];
        CallThis<void>(VFUNC(prim, 0x14), prim, position, velocity, timeStep, multipliers, isLocalSpace);
    }
}

// @fn 0x0057C9A0 void(ecx)
extern "C" void FxSystem_t_DeletePrims_0057C9A0(FxSystem_t* self)
{
    for (int32_t i = 0; i < self->blueprint->numPrims; i++) {
        FxPrim_c* prim = self->prims[i];
        if (prim->blueprint && prim->system && prim) {
            CallThis<void>(VFUNC(prim, 0x0), prim, (int32_t)DELETE_FREE_MEMORY);
        }
    }
    Mem_Free_00580EF0(self->prims);
}

// The system's matrix in the world: its own, times the parent's if it has one.
// @fn 0x0057CA00 void(ecx,s0)
extern "C" void FxSystem_t_GetCompositeMatrix_0057CA00(FxSystem_t* self, Matrix* out)
{
    if (self->parentMatrix) {
        Matrix_Multiply_00403418(out, &self->localMatrix, self->parentMatrix);
    } else {
        Matrix_t_operatorAssign_004ADEE0(out, &self->localMatrix);
    }
}

// Calls back for each particle of this system and returns how many there were. The callback gets
// the particle, 0 and a pointer to the extra argument (the original took a variable list).
// @fn 0x0057CA40 eax(ecx,s0,s1)
extern "C" int32_t FxSystem_t_ForAllParticles_0057CA40(FxSystem_t* self, void* callback, void* argument)
{
    int32_t count = 0;
    for (int32_t i = 0; i < self->blueprint->numPrims; i++) {
        for (FxParticle_t* particle = self->blueprint->prims[i]->particlesHead; particle; particle = particle->next) {
            if (self->blueprint->prims[i]->skipInForAllParticles == 0 && particle->system == self) {
                CallC<void>(callback, particle, (int32_t)0, &argument);
                count++;
            }
        }
    }
    return count;
}

// Callback for FxSystem_t_ForAllParticles: grows the bounds to hold the particle.
// @fn 0x0057CAB0 void(s0,s1,s2)
extern "C" void CalcBoundsCallback_0057CAB0(FxParticle_t* particle, int32_t kind, FxBounds** argument)
{
    if (kind != 0) {
        return;
    }
    FxBounds* bounds = *argument;
    const float* position = particle->position;
    if (bounds->minX > position[0]) {
        bounds->minX = position[0];
    }
    if (bounds->maxX < position[0]) {
        bounds->maxX = position[0];
    }
    if (bounds->minY > position[1]) {
        bounds->minY = position[1];
    }
    if (bounds->maxY < position[1]) {
        bounds->maxY = position[1];
    }
    if (bounds->minZ > position[2]) {
        bounds->minZ = position[2];
    }
    if (bounds->maxZ < position[2]) {
        bounds->maxZ = position[2];
    }
}

// Destroys one emitter blueprint or an array of them.
// For an array the element count is stored just before it; returns the start of the memory.
// @fn 0x0057CDD0 eax(ecx,s0:b)
extern "C" void* FxEmitterBP_c_VectorDeletingDtor_0057CDD0(FxEmitterBP_c* self, uint8_t flags)
{
    if (flags & DELETE_ARRAY) {
        int32_t* count = (int32_t*)self - 1;
        for (int32_t i = *count - 1; i >= 0; i--) {
            Sub_00572BD0(&self[i]);
        }
        if (flags & DELETE_FREE_MEMORY) {
            Mem_Free_00580EF0(count);
        }
        return count;
    }

    Sub_00572BD0(self);
    if (flags & DELETE_FREE_MEMORY) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x0057CE60 eax(ecx,s0)
extern "C" int32_t FxSphere_t_Intersects_0057CE60(const FxSphere_t* self, const FxSphere_t* other)
{
    float offset[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(offset, other->centre, self->centre);

    float reach = (float)((double)other->radius + self->radius);
    double x = offset[0], y = offset[1], z = offset[2];
    float distanceSquared = (float)(y * y + x * x + z * z);
    return distanceSquared < (double)reach * reach ? 1 : 0;
}

// Is any of the sphere inside the view? Starts with the plane that rejected it last time.
// @fn 0x0057CEF0 eax(ecx,s0)
extern "C" int32_t FxFrustumInfo_t_IsCollision_0057CEF0(const FxFrustumInfo_t* self, FxSphere_t* sphere)
{
    // The frustum begins with its own bounding sphere.
    if (!FxSphere_t_Intersects_0057CE60((const FxSphere_t*)self, sphere)) {
        return 0;
    }
    for (int32_t i = 0; i < 4; i++) {
        int32_t plane = (int32_t)(((uint32_t)sphere->lastFailedPlane + i) & 3);
        if (sphere->radius < PlaneDistance_0057C750(sphere->centre, &self->planes[plane])) {
            sphere->lastFailedPlane = plane;
            return 0;
        }
    }
    return 1;
}

// Frees the bounding sphere, and the parent matrix if the system made its own copy.
// @fn 0x0057CFC0 void(ecx)
extern "C" void FxSystem_t_Exit_0057CFC0(FxSystem_t* self)
{
    self->blueprint = nullptr;
    if (self->boundingSphere) {
        Mem_Free_00580EF0(self->boundingSphere);
    }
    if (self->ownsParentMatrix && self->parentMatrix) {
        Mem_Free_00580EF0(self->parentMatrix);
    }
    NullStub_004E1150();
}
