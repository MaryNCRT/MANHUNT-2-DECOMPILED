// Particle effects: key interpolation, memory pools, blueprints, and creating and updating systems.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/FxEmitterBP_c.h"
#include "mh2/classes/FxInterpInfo255_c.h"
#include "mh2/classes/FxInterpInfo32_c.h"
#include "mh2/classes/FxInterpInfoFloat_c.h"
#include "mh2/classes/FxInterpInfoU255_c.h"
#include "mh2/classes/FxInterpInfo_c.h"
#include "mh2/classes/FxManager_t.h"
#include "mh2/classes/FxMemoryBlock_t.h"
#include "mh2/classes/FxMemoryPool_t.h"
#include "mh2/classes/FxPrimBP_c.h"
#include "mh2/classes/FxPrim_c.h"
#include "mh2/classes/FxSphere_t.h"
#include "mh2/classes/FxSystemBP_t.h"
#include "mh2/classes/FxSystem_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/cGEN_Timer_t.h"

enum { PLAY_ONCE = 0, PLAY_HOLD = 1, PLAY_LOOP = 2 };              // FxSystemBP_t::playMode
enum { KILL_ON_END = 1, KILL_NOW = 2, KILL_DEAD = 3 };             // FxSystem_t::killStatus
enum { CLASS_PED_BITS = 7 };                                       // CEntity::classFlags

extern "C" {
void* fopen(const char* path, const char* mode);
int fclose(void* file);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x004E08D0 eax()
word_t ReturnZero_004E08D0();
// @abi 0x00631D23 eax(s0)
char* _strupr_00631D23(char* text);
// @abi 0x0057A190 eax(s0)
uint32_t UppercaseCrc32_0057A190(const char* text);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x00569A90 eax(ecx)
void* cGEN_Timer_t_Ctor_00569A90(void* self);
// @abi 0x004E1A10 void(ecx,s0)
void CEntity_RemoveDecal_004E1A10(CEntity* self, void* decal);
// @abi 0x004F90E0 void(ecx,s0)
void CPed_ClearFootprintFxRef_004F90E0(CPed* self, void* fx);
// @abi 0x0057A1E0 void(ecx,s0)
void List_t_AddItem_0057A1E0(void* list, void* item);
// @abi 0x0057A350 eax(s0,s1,s2,s3)
int32_t FxManager_t_ShouldCreate_0057A350(FxSystemBP_t* blueprint, const Matrix* matrix, Matrix* parentMatrix, word_t a4);
// @abi 0x0057A760 eax(ecx)
void* FxMemoryPool_t_FxMemoryPool_t_0057A760(FxMemoryPool_t* self);
// @abi 0x0057AA70 void(ecx,s0,s1)
void FxManager_t_LoadFxSystemBP_0057AA70(FxManager_t* self, const char* path, void* file);
// @abi 0x0057C780 eax(ecx)
void* FxSystemBP_t_FxSystemBP_t_0057C780(FxSystemBP_t* self);
// @abi 0x00572BB0 eax(ecx)
void* FxEmitterBP_c_FxEmitterBP_c_00572BB0(FxEmitterBP_c* self);
// @abi 0x0057CE40 eax(ecx)
void* FxSphere_t_FxSphere_t_0057CE40(FxSphere_t* self);
// @abi 0x0057CF60 eax(ecx)
FxSystem_t* FxSystem_t_FxSystem_t_0057CF60(void* memory);
// @abi 0x0057D000 void(ecx,s0,s1,s2,s3)
void FxSystem_t_Init_0057D000(FxSystem_t* self, FxSystemBP_t* blueprint, const Matrix* matrix, Matrix* parentMatrix, int32_t a4);
// @abi 0x0057C870 void(ecx)
void FxSystem_t_Stop_0057C870(FxSystem_t* self);
// @abi 0x0057D7A0 eax(ecx)
int32_t FxSystem_t_IsVisible_0057D7A0(FxSystem_t* self);
// @abi 0x0057DA60 eax(s0,s1,s2)
word_t FxReadFile_0057DA60(void* file, void* buffer, word_t size);
// @abi 0x0057DAF0 void(s0)
void FxSetCurrentTexDictionary_0057DAF0(word_t dictionary);
// @abi 0x0057DB20 void(s0,s1)
void FxLoadTexDictionary_0057DB20(word_t dictionary, const char* path);

extern bool g_PlainBloodFx_006B26E5;  // toggled in 0056F12D; when false the "_x" blood effects are used (?)
extern PtrList_t g_StaticEntities_007575EC;
extern PtrList_t g_DynamicEntities_00757624;
extern PtrList_t g_Collectables_00758640;
}

// ---------------------------------------------------------------- interpolated keys

// Finds the key the time falls before and the times on either side of it.
// currentKey is then 0 < key < numKeys, or numKeys when the time is past the last key.
// Looped infos also wrap the time (in place) to the length of the keys.
// @fn 0x00579460 void(ecx,s0,s1,s2)
extern "C" void FxInterpInfo_c_GetKeyInfo_00579460(FxInterpInfo_c* self, float* time, float* prevTime, float* nextTime)
{
    const double TIME_SCALE = 1.0 / 256.0;

    float lastTime = (float)(self->times[self->numKeys - 1] * TIME_SCALE);
    if (self->looped) {
        int32_t loops = (int32_t)((double)*time / lastTime);
        *time = (float)((double)*time - (double)lastTime * loops);
    } else if (lastTime < *time) {
        self->currentKey = self->numKeys;
        return;
    }

    *prevTime = 0.0f;
    *nextTime = 0.0f;

    // Usually the key is still the one found last time.
    int8_t current = self->currentKey;
    if (current != 0 && current < self->numKeys) {
        *prevTime = (float)(self->times[current - 1] * TIME_SCALE);
        float next = (float)(self->times[self->currentKey] * TIME_SCALE);
        *nextTime = next;
        if (*time >= *prevTime && *time < next) {
            return;
        }
    }

    self->currentKey = 0;
    *prevTime = (float)(self->times[0] * TIME_SCALE);
    for (int32_t key = 1; key < self->numKeys; key++) {
        float next = (float)(self->times[key] * TIME_SCALE);
        *nextTime = next;
        if (*time < next) {
            self->currentKey = (int8_t)key;
            return;
        }
        *prevTime = next;
    }
    self->currentKey = self->numKeys;
}

// How each class of info stores its values.
static inline double UnpackKey(const FxInterpInfoFloat_c*, float value) { return value; }
static inline double UnpackKey(const FxInterpInfoU255_c*, uint16_t value) { return value * (1.0 / 256.0); }
static inline double UnpackKey(const FxInterpInfo32_c*, int16_t value) { return value / 1000.0; }
static inline double UnpackKey(const FxInterpInfo255_c*, int16_t value) { return value * (1.0 / 128.0); }

// Writes the value of every channel at the given time, blending between the two nearest keys.
template <class Info> static inline void GetInterpolatedValues(Info* self, float* values, float time)
{
    if (self->numKeys == 1) {
        for (int32_t i = 0; i < self->numChannels; i++) {
            values[i] = (float)UnpackKey(self, self->values[i][0]);
        }
        return;
    }

    float prevTime, nextTime;
    FxInterpInfo_c_GetKeyInfo_00579460(self, &time, &prevTime, &nextTime);
    if (self->currentKey == 0) {
        return;
    }

    if (self->currentKey < self->numKeys) {
        double span = (double)nextTime - prevTime;
        float fraction = span == 0.0 ? 0.0f : (float)(((double)time - prevTime) / span);
        for (int32_t i = 0; i < self->numChannels; i++) {
            const auto* key = &self->values[i][self->currentKey];
            double previous = UnpackKey(self, key[-1]);
            values[i] = (float)((UnpackKey(self, key[0]) - previous) * fraction + previous);
        }
    } else {
        for (int32_t i = 0; i < self->numChannels; i++) {
            values[i] = (float)UnpackKey(self, self->values[i][self->numKeys - 1]);
        }
    }
}

// @fn 0x005795E0 void(ecx,s0,s1)
extern "C" void FxInterpInfoFloat_c_GetVal_005795E0(FxInterpInfoFloat_c* self, float* values, float time)
{
    GetInterpolatedValues(self, values, time);
}

// @fn 0x00579A00 void(ecx,s0,s1)
extern "C" void FxInterpInfoU255_c_GetVal_00579A00(FxInterpInfoU255_c* self, float* values, float time)
{
    GetInterpolatedValues(self, values, time);
}

// @fn 0x00579B80 void(ecx,s0,s1)
extern "C" void FxInterpInfo32_c_GetVal_00579B80(FxInterpInfo32_c* self, float* values, float time)
{
    GetInterpolatedValues(self, values, time);
}

// @fn 0x00579D00 void(ecx,s0,s1)
extern "C" void FxInterpInfo255_c_GetVal_00579D00(FxInterpInfo255_c* self, float* values, float time)
{
    GetInterpolatedValues(self, values, time);
}

// ---------------------------------------------------------------- memory pools

// Size of an array as operator new[] works it out: too large becomes 0xFFFFFFFF.
static inline uint32_t ArrayBytes(int32_t count, uint32_t itemSize, uint32_t headerSize)
{
    uint64_t bytes = (uint64_t)(uint32_t)count * itemSize;
    if (bytes > 0xFFFFFFFFu) {
        bytes = 0xFFFFFFFFu;
    }
    bytes += headerSize;
    return bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes;
}

// Reserves items in the first block with room for them; null if there is none.
// The new items are the last ones in use. A block that is now full moves to the list of full blocks.
static inline FxMemoryBlock_t* ReserveInPartialBlock(FxMemoryPool_t* pool, int32_t count)
{
    FxMemoryBlock_t* previous = nullptr;
    for (FxMemoryBlock_t* block = pool->partialBlocks; block; block = block->next) {
        if (block->used + count <= block->capacity) {
            if (block->used + count == block->capacity) {
                if (previous) {
                    previous->next = block->next;
                } else {
                    pool->partialBlocks = block->next;
                }
                block->next = pool->fullBlocks;
                pool->fullBlocks = block;
            }
            block->used = (uint16_t)(block->used + count);
            return block;
        }
        previous = block;
    }
    return nullptr;
}

static inline void* AddFullBlock(FxMemoryPool_t* pool, FxMemoryBlock_t* block, void* data, int32_t count)
{
    block->data = data;
    block->used = (uint16_t)count;
    block->capacity = (uint16_t)count;
    block->next = pool->fullBlocks;
    pool->fullBlocks = block;
    return block->data;
}

static inline void* AddPartialBlock(FxMemoryPool_t* pool, FxMemoryBlock_t* block, void* data, int32_t count, uint16_t capacity)
{
    block->used = (uint16_t)count;
    block->data = data;
    block->capacity = capacity;
    block->next = pool->partialBlocks;
    pool->partialBlocks = block;
    return block->data;
}

// Gives out items without a constructor. Requests of a whole block or more get their own block.
template <class T, int32_t ITEMS_PER_BLOCK> static inline T* AllocPlainItems(FxMemoryPool_t* pool, int32_t count)
{
    pool->numAllocated += count;
    if (count >= ITEMS_PER_BLOCK) {
        FxMemoryBlock_t* block = (FxMemoryBlock_t*)Mem_Alloc_00580ED0(sizeof(FxMemoryBlock_t));
        void* data = Mem_Alloc_00580ED0(ArrayBytes(count, sizeof(T), 0));
        return (T*)AddFullBlock(pool, block, data, count);
    }
    if (FxMemoryBlock_t* partial = ReserveInPartialBlock(pool, count)) {
        return (T*)partial->data + (partial->used - count);
    }
    FxMemoryBlock_t* block = (FxMemoryBlock_t*)Mem_Alloc_00580ED0(sizeof(FxMemoryBlock_t));
    void* data = Mem_Alloc_00580ED0(ITEMS_PER_BLOCK * sizeof(T));
    return (T*)AddPartialBlock(pool, block, data, count, ITEMS_PER_BLOCK);
}

// The same for classes: every block is an array of constructed objects with its count in front.
template <class T, void* (*Construct)(T*)> static inline T* AllocObjects(FxMemoryPool_t* pool, int32_t count)
{
    const int32_t OBJECTS_PER_BLOCK = 16;

    pool->numAllocated += count;
    if (count >= OBJECTS_PER_BLOCK) {
        FxMemoryBlock_t* block = (FxMemoryBlock_t*)Mem_Alloc_00580ED0(sizeof(FxMemoryBlock_t));
        int32_t* header = (int32_t*)Mem_Alloc_00580ED0(ArrayBytes(count, sizeof(T), sizeof(int32_t)));
        T* objects = nullptr;
        if (header) {
            objects = (T*)(header + 1);
            *header = count;
            VectorConstructorIterator_004149D0(objects, sizeof(T), count, (void*)Construct);
        }
        return (T*)AddFullBlock(pool, block, objects, count);
    }
    if (FxMemoryBlock_t* partial = ReserveInPartialBlock(pool, count)) {
        return (T*)partial->data + (partial->used - count);
    }
    FxMemoryBlock_t* block = (FxMemoryBlock_t*)Mem_Alloc_00580ED0(sizeof(FxMemoryBlock_t));
    int32_t* header = (int32_t*)Mem_Alloc_00580ED0(OBJECTS_PER_BLOCK * sizeof(T) + sizeof(int32_t));
    T* objects = nullptr;
    if (header) {
        *header = OBJECTS_PER_BLOCK;
        objects = (T*)(header + 1);
        for (int32_t i = 0; i < OBJECTS_PER_BLOCK; i++) {
            Construct(&objects[i]);
        }
    }
    return (T*)AddPartialBlock(pool, block, objects, count, OBJECTS_PER_BLOCK);
}

// @fn 0x00579E50 eax(ecx,s0)
extern "C" void* FxMemoryPool_t_AllocWords_00579E50(FxMemoryPool_t* self, int32_t count)
{
    return AllocPlainItems<uint16_t, 512>(self, count);
}

// @fn 0x0057CB80 eax(ecx,s0)
extern "C" void* FxMemoryPool_t_AllocPointers_0057CB80(FxMemoryPool_t* self, int32_t count)
{
    return AllocPlainItems<void*, 64>(self, count);
}

// @fn 0x0057A530 eax(ecx,s0)
extern "C" FxSystemBP_t* FxMemoryPool_t_AllocSystemBP_0057A530(FxMemoryPool_t* self, int32_t count)
{
    return AllocObjects<FxSystemBP_t, FxSystemBP_t_FxSystemBP_t_0057C780>(self, count);
}

// @fn 0x0057CC70 eax(ecx,s0)
extern "C" FxEmitterBP_c* FxMemoryPool_t_AllocEmitterBP_0057CC70(FxMemoryPool_t* self, int32_t count)
{
    return AllocObjects<FxEmitterBP_c, FxEmitterBP_c_FxEmitterBP_c_00572BB0>(self, count);
}

// @fn 0x0057D5F0 eax(ecx,s0)
extern "C" FxSphere_t* FxMemoryPool_t_AllocSphere_0057D5F0(FxMemoryPool_t* self, int32_t count)
{
    return AllocObjects<FxSphere_t, FxSphere_t_FxSphere_t_0057CE40>(self, count);
}

static inline void FreeSystemBPBlocks(FxMemoryBlock_t** list)
{
    while (*list) {
        if ((*list)->data) {
            int32_t* header = (int32_t*)(*list)->data - 1;
            for (int32_t i = *header - 1; i >= 0; i--) {
                NullStub_004E1150();  // the blueprint's destructor is empty
            }
            Mem_Free_00580EF0(header);
        }
        FxMemoryBlock_t* block = *list;
        FxMemoryBlock_t* next = block->next;
        Mem_Free_00580EF0(block);
        *list = next;
    }
}

// Destroys all system blueprints and frees their blocks.
// @fn 0x0057AAC0 void(ecx)
extern "C" void FxMemoryPool_t_FreeSystemBPs_0057AAC0(FxMemoryPool_t* self)
{
    FreeSystemBPBlocks(&self->fullBlocks);
    FreeSystemBPBlocks(&self->partialBlocks);
    self->numAllocated = 0;
}

// ---------------------------------------------------------------- the manager

// Finds a system blueprint by name. While the flag below is off, the "LBLOOD" effects are
// replaced by their "_x" versions.
// @fn 0x0057A3E0 eax(ecx,s0)
extern "C" FxSystemBP_t* FxManager_t_FindFxSystemBP_0057A3E0(FxManager_t* self, const char* name)
{
    char upperName[32];
    strncpy(upperName, name, sizeof(upperName) - 1);
    upperName[sizeof(upperName) - 1] = '\0';
    _strupr_00631D23(upperName);

    uint32_t hash;
    if (!g_PlainBloodFx_006B26E5 && strstr(upperName, "LBLOOD")) {
        char otherName[32];  // no length check in the original either
        sprintf(otherName, "%s_x", name);
        hash = UppercaseCrc32_0057A190(otherName);
    } else {
        hash = UppercaseCrc32_0057A190(name);
    }

    for (FxSystemBP_t* blueprint = (FxSystemBP_t*)self->blueprintsHead; blueprint; blueprint = blueprint->next) {
        if (blueprint->nameHash == hash) {
            return blueprint;
        }
    }
    return nullptr;
}

// Works out a sphere around the camera's view volume and copies four of its clip planes.
// @fn 0x0057A7A0 void(ecx,s0)
extern "C" void FxManager_t_CalcFrustumInfo_0057A7A0(FxManager_t* self, const Camera_t* camera)
{
    const double RAD_TO_DEG = 57.29582595825195;
    const double DEG_TO_RAD = 0.017453279346227646;

    const uint8_t* frame = (const uint8_t*)camera->frame;  // its world matrix is at 0x40

    // Half the angle between opposite corners of the view, and the distance to a far corner.
    float width = camera->viewWindow.x;
    float height = camera->viewWindow.y;
    float slopeSq = (float)((double)width * width + (double)height * height);
    float slope = (float)sqrt(slopeSq);
    float halfAngle = (float)atan2(slope, 1.0);
    halfAngle = (float)(halfAngle * RAD_TO_DEG);
    float cornerScaleSq = (float)((double)slope * slope + 1.0);
    float cornerScale = (float)sqrt(cornerScaleSq);
    float cornerDistance = (float)((double)cornerScale * camera->farClip);

    // The circle through the camera and the far corners (law of sines).
    float apex = (float)(180.0 - ((double)halfAngle + halfAngle));
    apex = (float)(apex * DEG_TO_RAD);
    float sinApex = (float)sin(apex);
    double ratio = (double)cornerDistance / sinApex;
    float corner = (float)(halfAngle * DEG_TO_RAD);
    float sinCorner = (float)sin(corner);
    float radius = (float)(sinCorner * ratio);

    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&centre, frame + 0x60, radius);     // along the view direction
    Vec3_Add_0060D800(&centre, &centre, frame + 0x70);      // from the camera position
    self->frustumCentre[0] = centre.x;
    self->frustumCentre[1] = centre.y;
    self->frustumCentre[2] = centre.z;
    self->frustumCentre[3] = centre.w;
    self->frustumRadius = radius;

    const Vec4* cameraPlanes = &AT(const Vec4, camera, 0x80);
    for (int32_t i = 0; i < 4; i++) {
        float* plane = &self->frustumPlanes[i * 5];
        plane[0] = cameraPlanes[i].x;
        plane[1] = cameraPlanes[i].y;
        plane[2] = cameraPlanes[i].z;
        plane[3] = cameraPlanes[i].w;
        plane[4] = cameraPlanes[i].w;  // the distance
    }
}

// Creates an unrotated system at a position; returns null without a blueprint.
// @fn 0x0057A980 eax(ecx,s0,s1,s2,s3)
extern "C" FxSystem_t* FxManager_t_CreateFxSystemFromBPAtPos_0057A980(FxManager_t* self, FxSystemBP_t* blueprint, const Vec3* position,
                                                                      Matrix* parentMatrix, word_t a4)
{
    if (!blueprint) {
        return nullptr;
    }

    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&matrix);
    matrix.m[3][0] = position->x;
    matrix.m[3][1] = position->y;
    matrix.m[3][2] = position->z;
    if (!FxManager_t_ShouldCreate_0057A350(blueprint, &matrix, parentMatrix, a4)) {
        return nullptr;
    }

    void* memory = Mem_Alloc_00580ED0(sizeof(FxSystem_t));
    FxSystem_t* system = memory ? FxSystem_t_FxSystem_t_0057CF60(memory) : nullptr;
    FxSystem_t_Init_0057D000(system, blueprint, &matrix, parentMatrix, -1);
    List_t_AddItem_0057A1E0(&self->systemsHead, system);
    return system;
}

// Loads an effects project and the texture dictionary of the same name (extension TEX).
// Returns 1, or 0 if the file cannot be opened.
// @fn 0x0057B230 eax(ecx,s0)
extern "C" int32_t FxManager_t_LoadFxProject_0057B230(FxManager_t* self, const char* path)
{
    char texturePath[128];
    int32_t length = 0;
    do {
        texturePath[length] = path[length];
    } while (path[length++] != '\0');
    texturePath[strlen(texturePath) - 3] = 'T';
    texturePath[strlen(texturePath) - 2] = 'E';
    texturePath[strlen(texturePath) - 1] = 'X';

    // The original passes a string (at 00668378) that the stub ignores.
    word_t dictionary = ReturnZero_004E08D0();
    self->texDictionary = (int32_t)dictionary;
    FxLoadTexDictionary_0057DB20(dictionary, texturePath);
    NullStub_004E1150();
    NullStub_004E1150();
    FxSetCurrentTexDictionary_0057DAF0((word_t)self->texDictionary);

    void* file = fopen(path, "rb");
    if (!file) {
        return 0;
    }
    int32_t version;  // read and ignored (?)
    int32_t numSystems;
    FxReadFile_0057DA60(file, &version, 4);
    FxReadFile_0057DA60(file, &numSystems, 4);
    for (int32_t i = 0; i < numSystems; i++) {
        FxManager_t_LoadFxSystemBP_0057AA70(self, path, file);
    }
    fclose(file);
    NullStub_004E1150();
    return 1;
}

// Steps the list's own cursor; returns the entity it was on, null at the end.
static inline CEntity* NextEntity(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    list->cursor = node->next;
    return (CEntity*)node->data;
}

static inline void DetachFxFromList(PtrList_t* list, FxSystem_t* system)
{
    list->cursor = list->head;
    while (CEntity* entity = NextEntity(list)) {
        CEntity_RemoveDecal_004E1A10(entity, system);
        if ((entity->classFlags & CLASS_PED_BITS) == CLASS_PED_BITS) {
            CPed_ClearFootprintFxRef_004F90E0((CPed*)entity, system);
        }
    }
}

// Makes every entity forget a system that is about to be destroyed.
// @fn 0x0057B3B0 void(s0)
extern "C" void DetachFxFromEntities_0057B3B0(FxSystem_t* system)
{
    DetachFxFromList(&g_DynamicEntities_00757624, system);
    DetachFxFromList(&g_StaticEntities_007575EC, system);
    DetachFxFromList(&g_Collectables_00758640, system);
}

// @fn 0x0057B4D0 eax(ecx)
extern "C" FxManager_t* FxManager_t_FxManager_t_0057B4D0(FxManager_t* self)
{
    // The three lists share the timer's constructor: it clears three words.
    cGEN_Timer_t_Ctor_00569A90(&self->blueprintsHead);
    cGEN_Timer_t_Ctor_00569A90(&self->systemsHead);
    cGEN_Timer_t_Ctor_00569A90(&self->freeParticlesHead);

    FxSphere_t_FxSphere_t_0057CE40((FxSphere_t*)self->frustumCentre);
    for (int32_t i = 0; i < 4; i++) {
        float* plane = &self->frustumPlanes[i * 5];  // the distance (plane[4]) is not set
        plane[0] = 0.0f;
        plane[1] = 0.0f;
        plane[2] = 0.0f;
        plane[3] = 0.0f;
    }
    for (int32_t i = 0; i < 36; i++) {
        FxMemoryPool_t_FxMemoryPool_t_0057A760(&self->pools[i]);
    }
    self->particles = nullptr;
    self->sortEntries = nullptr;
    self->sortPointers = nullptr;
    self->sortCapacity = 0;
    return self;
}

// ---------------------------------------------------------------- blueprints and systems

// Unpacks the emitter's matrix (identity if it has none). The fourth column is left alone.
// @fn 0x0057C380 void(ecx,s0)
extern "C" void FxPrimBP_c_GetMatrix_0057C380(FxPrimBP_c* self, Matrix* out)
{
    for (int32_t row = 0; row < 4; row++) {
        for (int32_t column = 0; column < 3; column++) {
            if (self->packedMatrix) {
                out->m[row][column] = (float)(self->packedMatrix[row * 3 + column] / 32767.0);
            } else {
                out->m[row][column] = row == column ? 1.0f : 0.0f;
            }
        }
    }
}

// Advances a system and its emitters. Returns 1 when the system is dead and can be deleted.
// @fn 0x0057D7F0 eax(ecx,s0,s1)
extern "C" int32_t FxSystem_t_Update_0057D7F0(FxSystem_t* self, float cameraDistance, float deltaTime)
{
    self->cameraDistance = cameraDistance;
    if (self->killStatus == KILL_DEAD) {
        return 1;
    }
    if (self->killStatus == KILL_NOW) {
        self->killStatus = KILL_DEAD;
        return 0;
    }

    // Only effects that do not end by themselves may be skipped when far away or out of view.
    if (self->blueprint->playMode != PLAY_ONCE) {
        float cullDistance = (float)(self->blueprint->cullDistance * (1.0 / 256.0));
        if (!(cullDistance > cameraDistance) || !FxSystem_t_IsVisible_0057D7A0(self)) {
            return 0;
        }
    }
    if (self->playStatus != 0) {
        return 0;
    }

    deltaTime = (float)(self->timeMult / 1000.0 * deltaTime);
    if (self->useConstTime) {
        self->time = (float)(self->constTime * (1.0 / 256.0));
    } else {
        self->time = (float)((double)self->time + deltaTime);
    }

    const FxSystemBP_t* blueprint = self->blueprint;
    if (blueprint->length < self->time) {
        if (blueprint->playMode == PLAY_ONCE) {
            if (self->killStatus == KILL_ON_END) {
                FxSystem_t_Stop_0057C870(self);
                self->killStatus = KILL_NOW;
            } else {
                FxSystem_t_Stop_0057C870(self);
            }
        } else if (blueprint->playMode == PLAY_HOLD) {
            self->time = blueprint->length;
        } else if (blueprint->playMode == PLAY_LOOP) {
            self->time = self->time - blueprint->length;
        }
    }

    for (int32_t i = 0; i < self->blueprint->numPrims; i++) {
        FxPrim_c* prim = self->prims[i];
        CallThis<void>(VFUNC(prim, 0x8), prim, self->time, deltaTime);  // Update
    }
    return 0;
}
