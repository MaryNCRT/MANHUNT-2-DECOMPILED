// Particle effects: creates the info objects of a primitive from their type number.
#include "mh2/call.h"
#include "mh2/classes/FxInfoAnimTexture_c.h"
#include "mh2/classes/FxInfoAttractLine_c.h"
#include "mh2/classes/FxInfoAttractPt_c.h"
#include "mh2/classes/FxInfoColour_c.h"
#include "mh2/classes/FxInfoColourRange_c.h"
#include "mh2/classes/FxInfoDir_c.h"
#include "mh2/classes/FxInfoEmAngle_c.h"
#include "mh2/classes/FxInfoEmDir_c.h"
#include "mh2/classes/FxInfoEmLife_c.h"
#include "mh2/classes/FxInfoEmPos_c.h"
#include "mh2/classes/FxInfoEmRate_c.h"
#include "mh2/classes/FxInfoEmSize_c.h"
#include "mh2/classes/FxInfoEmSpeed_c.h"
#include "mh2/classes/FxInfoFlat_c.h"
#include "mh2/classes/FxInfoForce_c.h"
#include "mh2/classes/FxInfoFriction_c.h"
#include "mh2/classes/FxInfoGroundCollide_c.h"
#include "mh2/classes/FxInfoJitter_c.h"
#include "mh2/classes/FxInfoNoise_c.h"
#include "mh2/classes/FxInfoRotate_c.h"
#include "mh2/classes/FxInfoRotateOffset_c.h"
#include "mh2/classes/FxInfoSize_c.h"
#include "mh2/classes/FxInfoSpriteRect_c.h"
#include "mh2/classes/FxInfoTexCoords_c.h"
#include "mh2/classes/FxInfoWind_c.h"
#include "mh2/classes/FxInfo_c.h"

// A block of objects that are handed out one after another.
template <typename T>
struct FxInfoBlock {
    T* objects;
    uint16_t capacity;
    uint16_t numUsed;
    FxInfoBlock* next;
};

// Hands out objects of one info class. Objects are never given back one by one here.
template <typename T>
struct FxInfoPool {
    FxInfoBlock<T>* fullBlocks;
    FxInfoBlock<T>* openBlocks;  // blocks with room left
    uint8_t unknown[0x40];       // not touched here (?)
    int32_t numAllocated;
};
MH2_SIZE(FxInfoBlock<FxInfo_c>, 0xC);
MH2_SIZE(FxInfoPool<FxInfo_c>, 0x4C);

static const int32_t OBJECTS_PER_BLOCK = 16;

extern "C" {
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);

// @abi 0x00575DD0 eax(ecx)
void* FxInfoEmRate_c_FxInfoEmRate_c_00575DD0(FxInfoEmRate_c* self);
// @abi 0x00575E10 eax(ecx)
void* FxInfoEmSize_c_FxInfoEmSize_c_00575E10(FxInfoEmSize_c* self);
// @abi 0x00575E60 eax(ecx)
void* FxInfoEmSpeed_c_FxInfoEmSpeed_c_00575E60(FxInfoEmSpeed_c* self);
// @abi 0x00575EA0 eax(ecx)
void* FxInfoEmDir_c_FxInfoEmDir_c_00575EA0(FxInfoEmDir_c* self);
// @abi 0x00575EE0 eax(ecx)
void* FxInfoEmAngle_c_FxInfoEmAngle_c_00575EE0(FxInfoEmAngle_c* self);
// @abi 0x00575F20 eax(ecx)
void* FxInfoEmLife_c_FxInfoEmLife_c_00575F20(FxInfoEmLife_c* self);
// @abi 0x00575F60 eax(ecx)
void* FxInfoEmPos_c_FxInfoEmPos_c_00575F60(FxInfoEmPos_c* self);
// @abi 0x00575FA0 eax(ecx)
void* FxInfoNoise_c_FxInfoNoise_c_00575FA0(FxInfoNoise_c* self);
// @abi 0x005761B0 eax(ecx)
void* FxInfoForce_c_FxInfoForce_c_005761B0(FxInfoForce_c* self);
// @abi 0x005761F0 eax(ecx)
void* FxInfoFriction_c_FxInfoFriction_c_005761F0(FxInfoFriction_c* self);
// @abi 0x00576230 eax(ecx)
void* FxInfoAttractPt_c_FxInfoAttractPt_c_00576230(FxInfoAttractPt_c* self);
// @abi 0x005763C0 eax(ecx)
void* FxInfoAttractLine_c_FxInfoAttractLine_c_005763C0(FxInfoAttractLine_c* self);
// @abi 0x00576590 eax(ecx)
void* FxInfoGroundCollide_c_FxInfoGroundCollide_c_00576590(FxInfoGroundCollide_c* self);
// @abi 0x005765D0 eax(ecx)
void* FxInfoWind_c_FxInfoWind_c_005765D0(FxInfoWind_c* self);
// @abi 0x00576610 eax(ecx)
void* FxInfoJitter_c_FxInfoJitter_c_00576610(FxInfoJitter_c* self);
// @abi 0x005767D0 eax(ecx)
void* FxInfoColour_c_FxInfoColour_c_005767D0(FxInfoColour_c* self);
// @abi 0x00576810 eax(ecx)
void* FxInfoSize_c_FxInfoSize_c_00576810(FxInfoSize_c* self);
// @abi 0x00576850 eax(ecx)
void* FxInfoSpriteRect_c_FxInfoSpriteRect_c_00576850(FxInfoSpriteRect_c* self);
// @abi 0x00576890 eax(ecx)
void* FxInfoRotate_c_FxInfoRotate_c_00576890(FxInfoRotate_c* self);
// @abi 0x005768D0 eax(ecx)
void* FxInfoRotateOffset_c_FxInfoRotateOffset_c_005768D0(FxInfoRotateOffset_c* self);
// @abi 0x00576920 eax(ecx)
void* FxInfoTexCoords_c_FxInfoTexCoords_c_00576920(FxInfoTexCoords_c* self);
// @abi 0x00576960 eax(ecx)
void* FxInfoFlat_c_FxInfoFlat_c_00576960(FxInfoFlat_c* self);
// @abi 0x00576AB0 eax(ecx)
void* FxInfoDir_c_FxInfoDir_c_00576AB0(FxInfoDir_c* self);
// @abi 0x00576AF0 eax(ecx)
void* FxInfoAnimTexture_c_FxInfoAnimTexture_c_00576AF0(FxInfoAnimTexture_c* self);
// @abi 0x00576B30 eax(ecx)
void* FxInfoColourRange_c_FxInfoColourRange_c_00576B30(FxInfoColourRange_c* self);

extern FxInfoPool<FxInfoEmRate_c> g_FxInfoEmRatePool_0076C324;
extern FxInfoPool<FxInfoEmSize_c> g_FxInfoEmSizePool_0076C370;
extern FxInfoPool<FxInfoEmSpeed_c> g_FxInfoEmSpeedPool_0076C3BC;
extern FxInfoPool<FxInfoEmDir_c> g_FxInfoEmDirPool_0076C408;
extern FxInfoPool<FxInfoEmAngle_c> g_FxInfoEmAnglePool_0076C454;
extern FxInfoPool<FxInfoEmLife_c> g_FxInfoEmLifePool_0076C4A0;
extern FxInfoPool<FxInfoEmPos_c> g_FxInfoEmPosPool_0076C4EC;
extern FxInfoPool<FxInfoNoise_c> g_FxInfoNoisePool_0076C538;
extern FxInfoPool<FxInfoForce_c> g_FxInfoForcePool_0076C584;
extern FxInfoPool<FxInfoFriction_c> g_FxInfoFrictionPool_0076C5D0;
extern FxInfoPool<FxInfoAttractPt_c> g_FxInfoAttractPtPool_0076C61C;
extern FxInfoPool<FxInfoAttractLine_c> g_FxInfoAttractLinePool_0076C668;
extern FxInfoPool<FxInfoGroundCollide_c> g_FxInfoGroundCollidePool_0076C6B4;
extern FxInfoPool<FxInfoWind_c> g_FxInfoWindPool_0076C700;
extern FxInfoPool<FxInfoJitter_c> g_FxInfoJitterPool_0076C74C;
extern FxInfoPool<FxInfoColour_c> g_FxInfoColourPool_0076C798;
extern FxInfoPool<FxInfoSize_c> g_FxInfoSizePool_0076C7E4;
extern FxInfoPool<FxInfoSpriteRect_c> g_FxInfoSpriteRectPool_0076C830;
extern FxInfoPool<FxInfoRotate_c> g_FxInfoRotatePool_0076C87C;
extern FxInfoPool<FxInfoRotateOffset_c> g_FxInfoRotateOffsetPool_0076C8C8;
extern FxInfoPool<FxInfoTexCoords_c> g_FxInfoTexCoordsPool_0076C914;
extern FxInfoPool<FxInfoFlat_c> g_FxInfoFlatPool_0076C960;
extern FxInfoPool<FxInfoDir_c> g_FxInfoDirPool_0076C9AC;
extern FxInfoPool<FxInfoAnimTexture_c> g_FxInfoAnimTexturePool_0076C9F8;
extern FxInfoPool<FxInfoColourRange_c> g_FxInfoColourRangePool_0076CA44;
}

// new T[count] with a variable count: the count is kept in the word before the array.
// The size becomes all ones when it does not fit in 32 bits.
template <typename T, void* (*Constructor)(T*)>
static inline T* NewInfos(int32_t count)
{
    uint64_t size = (uint64_t)(uint32_t)count * sizeof(T) + 4;
    uint32_t* cookie = (uint32_t*)Mem_Alloc_00580ED0(size > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)size);
    if (!cookie) {
        return nullptr;
    }
    *cookie = (uint32_t)count;
    VectorConstructorIterator_004149D0(cookie + 1, sizeof(T), count, (void*)Constructor);
    return (T*)(cookie + 1);
}

// new T[OBJECTS_PER_BLOCK], where the compiler wrote out the loop.
template <typename T, void* (*Constructor)(T*)>
static inline T* NewInfoBlock()
{
    uint32_t* cookie = (uint32_t*)Mem_Alloc_00580ED0(OBJECTS_PER_BLOCK * sizeof(T) + 4);
    if (!cookie) {
        return nullptr;
    }
    *cookie = OBJECTS_PER_BLOCK;
    T* objects = (T*)(cookie + 1);
    for (int32_t i = 0; i < OBJECTS_PER_BLOCK; i++) {
        Constructor(&objects[i]);
    }
    return objects;
}

// Takes `count` neighbouring objects from the pool. The original has one copy of this per class
// (0x00576B70 to 0x00578C70), entered by a jump from CreateInfo and always with a count of 1.
template <typename T, void* (*Constructor)(T*)>
static inline T* AllocInfos(FxInfoPool<T>* pool, int32_t count)
{
    pool->numAllocated += count;

    // A large request gets a block of its own, which is full at once.
    if (count >= OBJECTS_PER_BLOCK) {
        FxInfoBlock<T>* block = (FxInfoBlock<T>*)Mem_Alloc_00580ED0(sizeof(FxInfoBlock<T>));
        block->objects = NewInfos<T, Constructor>(count);
        block->numUsed = (uint16_t)count;
        block->capacity = (uint16_t)count;
        block->next = pool->fullBlocks;
        pool->fullBlocks = block;
        return block->objects;
    }

    FxInfoBlock<T>* previous = nullptr;
    FxInfoBlock<T>* block = pool->openBlocks;
    while (block && block->numUsed + count > block->capacity) {
        previous = block;
        block = block->next;
    }

    if (!block) {
        block = (FxInfoBlock<T>*)Mem_Alloc_00580ED0(sizeof(FxInfoBlock<T>));
        block->objects = NewInfoBlock<T, Constructor>();
        block->numUsed = (uint16_t)count;
        block->capacity = OBJECTS_PER_BLOCK;
        block->next = pool->openBlocks;
        pool->openBlocks = block;
        return block->objects;
    }

    // This request fills the block: move it to the full ones.
    if (block->numUsed + count == block->capacity) {
        if (previous) {
            previous->next = block->next;
        } else {
            pool->openBlocks = block->next;
        }
        block->next = pool->fullBlocks;
        pool->fullBlocks = block;
    }
    block->numUsed += (uint16_t)count;
    return &block->objects[block->numUsed - count];
}

// Makes an info of the class that belongs to `type`; null for an unknown type.
// A member of FxInfoManager_t that does not use its `this`.
// @fn 0x00579010 eax(s0)
extern "C" FxInfo_c* FxInfoManager_t_CreateInfo_00579010(int32_t type)
{
    switch (type) {
    // Emission
    case 0x1001:
        return AllocInfos<FxInfoEmRate_c, FxInfoEmRate_c_FxInfoEmRate_c_00575DD0>(&g_FxInfoEmRatePool_0076C324, 1);
    case 0x1004:
        return AllocInfos<FxInfoEmSize_c, FxInfoEmSize_c_FxInfoEmSize_c_00575E10>(&g_FxInfoEmSizePool_0076C370, 1);
    case 0x1008:
        return AllocInfos<FxInfoEmSpeed_c, FxInfoEmSpeed_c_FxInfoEmSpeed_c_00575E60>(&g_FxInfoEmSpeedPool_0076C3BC, 1);
    case 0x1010:
        return AllocInfos<FxInfoEmDir_c, FxInfoEmDir_c_FxInfoEmDir_c_00575EA0>(&g_FxInfoEmDirPool_0076C408, 1);
    case 0x1020:
        return AllocInfos<FxInfoEmAngle_c, FxInfoEmAngle_c_FxInfoEmAngle_c_00575EE0>(&g_FxInfoEmAnglePool_0076C454, 1);
    case 0x1040:
        return AllocInfos<FxInfoEmLife_c, FxInfoEmLife_c_FxInfoEmLife_c_00575F20>(&g_FxInfoEmLifePool_0076C4A0, 1);
    case 0x1080:
        return AllocInfos<FxInfoEmPos_c, FxInfoEmPos_c_FxInfoEmPos_c_00575F60>(&g_FxInfoEmPosPool_0076C4EC, 1);
    // Movement
    case 0x2001:
        return AllocInfos<FxInfoNoise_c, FxInfoNoise_c_FxInfoNoise_c_00575FA0>(&g_FxInfoNoisePool_0076C538, 1);
    case 0x2002:
        return AllocInfos<FxInfoForce_c, FxInfoForce_c_FxInfoForce_c_005761B0>(&g_FxInfoForcePool_0076C584, 1);
    case 0x2004:
        return AllocInfos<FxInfoFriction_c, FxInfoFriction_c_FxInfoFriction_c_005761F0>(&g_FxInfoFrictionPool_0076C5D0, 1);
    case 0x2008:
        return AllocInfos<FxInfoAttractPt_c, FxInfoAttractPt_c_FxInfoAttractPt_c_00576230>(&g_FxInfoAttractPtPool_0076C61C, 1);
    case 0x2010:
        return AllocInfos<FxInfoAttractLine_c, FxInfoAttractLine_c_FxInfoAttractLine_c_005763C0>(&g_FxInfoAttractLinePool_0076C668, 1);
    case 0x2020:
        return AllocInfos<FxInfoGroundCollide_c, FxInfoGroundCollide_c_FxInfoGroundCollide_c_00576590>(&g_FxInfoGroundCollidePool_0076C6B4, 1);
    case 0x2040:
        return AllocInfos<FxInfoWind_c, FxInfoWind_c_FxInfoWind_c_005765D0>(&g_FxInfoWindPool_0076C700, 1);
    case 0x2080:
        return AllocInfos<FxInfoJitter_c, FxInfoJitter_c_FxInfoJitter_c_00576610>(&g_FxInfoJitterPool_0076C74C, 1);
    // Render
    case 0x4001:
        return AllocInfos<FxInfoColour_c, FxInfoColour_c_FxInfoColour_c_005767D0>(&g_FxInfoColourPool_0076C798, 1);
    case 0x4002:
        return AllocInfos<FxInfoSize_c, FxInfoSize_c_FxInfoSize_c_00576810>(&g_FxInfoSizePool_0076C7E4, 1);
    case 0x4004:
        return AllocInfos<FxInfoSpriteRect_c, FxInfoSpriteRect_c_FxInfoSpriteRect_c_00576850>(&g_FxInfoSpriteRectPool_0076C830, 1);
    case 0x4008:
        return AllocInfos<FxInfoRotate_c, FxInfoRotate_c_FxInfoRotate_c_00576890>(&g_FxInfoRotatePool_0076C87C, 1);
    case 0x4010:
        return AllocInfos<FxInfoTexCoords_c, FxInfoTexCoords_c_FxInfoTexCoords_c_00576920>(&g_FxInfoTexCoordsPool_0076C914, 1);
    case 0x4020:
        return AllocInfos<FxInfoFlat_c, FxInfoFlat_c_FxInfoFlat_c_00576960>(&g_FxInfoFlatPool_0076C960, 1);
    case 0x4040:
        return AllocInfos<FxInfoDir_c, FxInfoDir_c_FxInfoDir_c_00576AB0>(&g_FxInfoDirPool_0076C9AC, 1);
    case 0x4080:
        return AllocInfos<FxInfoAnimTexture_c, FxInfoAnimTexture_c_FxInfoAnimTexture_c_00576AF0>(&g_FxInfoAnimTexturePool_0076C9F8, 1);
    case 0x4100:
        return AllocInfos<FxInfoColourRange_c, FxInfoColourRange_c_FxInfoColourRange_c_00576B30>(&g_FxInfoColourRangePool_0076CA44, 1);
    case 0x4200:
        return AllocInfos<FxInfoRotateOffset_c, FxInfoRotateOffset_c_FxInfoRotateOffset_c_005768D0>(&g_FxInfoRotateOffsetPool_0076C8C8, 1);
    default:
        return nullptr;
    }
}
