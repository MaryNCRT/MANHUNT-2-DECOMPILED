// Disc streaming: the read pump, loading and unloading of level sectors, and the directory of
// streamed execution animations.
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/DataStreamManager.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Neo_StreamedAnimation.h"
#include "mh2/classes/Neo_StreamedAnimationManager.h"
#include "mh2/classes/SectorEntityGroup_t.h"
#include "mh2/classes/SectorEntity_t.h"
#include "mh2/classes/SectorInfo_t.h"
#include "mh2/classes/StreamRequestQueue_t.h"
#include "mh2/classes/StreamRequest_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/StreamedLevelSectorCore.h"
#include "mh2/classes/StreamedLevelSectorManager.h"
#include "mh2/classes/StreamedTexDictManager_t.h"
#include "mh2/classes/neo_CriDataStream.h"

namespace {

const int kNumStreams = 4;
const uint32_t kSectorSize = 0x800;
const uint32_t kMaxSectorsPerRead = 16;  // longer requests are read in pieces of 32 KB

// CEntity::classFlags
const uint32_t kClassPlayer = 0x20F;
const uint32_t kClassPedHead = 0x1000001;
const uint32_t kClassLight = 0x401;

const int32_t kPlayerPositionBone = 0x448;

// StreamedLevelSector::state
enum {
    kSectorEmpty = 0,
    kSectorLoadingTextures = 1,
    kSectorLoadingFirstWorld = 2,
    kSectorLoadingSecondWorld = 3,
    kSectorReady = 4,
    kSectorCancelled = 5,
};

const int32_t kEntitiesHide = 2;  // for SetSectorEntityState

// Byte offsets in BufferedStream's vtable.
enum {
    kFileRead = 0xC,
    kFileClose = 0x18,
};

const int kNumStreamedAnimations = 1;
const int kAnimsPerGroup = 4;

// One entry of the streamed animation directory.
struct AnimDirectoryEntry {
    uint32_t offset;
    uint32_t size;
};

}  // namespace

extern "C" {
extern uint8_t vt_StreamedLevelSectorManager_0066854C[];

extern DataStreamManager* g_DataStreamManager_0078946C;
extern StreamedLevelSectorManager* g_SectorManager_00789464;
extern Camera_t* g_Camera_00789488;

void Mem_Free_00580EF0(void* memory);
uint32_t Clock_t_GetElapsedMs_004B1840();

uint8_t CriDataStream_IsReadDone_00584500(neo_CriDataStream* self);
void CriDataStream_StartRead_00584470(neo_CriDataStream* self, int32_t sector, int32_t numSectors, void* dest);
void CriDataStream_ClearBusy_005844F0(neo_CriDataStream* self);
int32_t StreamRequestQueue_t_PopFront_005848F0(StreamRequestQueue_t* self, StreamRequest_t* out);
int32_t DataStreamManager_QueueRead_00584BC0(DataStreamManager* self, uint32_t offset, uint32_t size,
                                             int32_t streamIndex, void* callback, void* callbackArg, void* dest,
                                             bool atFront);
void DataStreamManager_CancelRequests_005847E0(DataStreamManager* self, int32_t requestId, int32_t streamIndex);
void DataStreamManager_RequireBufferSize_00584650(DataStreamManager* self, int32_t size);

void* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
void CEntity_SetSector_004E2260(CEntity* self, StreamedLevelSector* sector);
void CEntity_UpdateAmbientLight_0041CDE6(CEntity* self);
void Grid_Update_004E81B0(CEntity* entity);

uint8_t StreamedLevelSector_ContainsPoint_00585210(StreamedLevelSector* self, const Vec3* point);
void StreamedLevelSector_Unload_00585400(StreamedLevelSector* self);
void StreamedLevelSector_TexturesLoadedCallback_00585000();
void StreamedLevelSector_FirstWorldLoadedCallback_00585020();
void StreamedLevelSector_SecondWorldLoadedCallback_005854A0();

bool TextureDictionary_t_Destroy_005CA550(void* dictionary, word_t unused);
void StreamedLevelSectorCore_Destructor_005856A0(StreamedLevelSectorCore* self);
void StreamedLevelSectorManager_SetSectorEntityState_00585850(StreamedLevelSectorManager* self, int32_t sector,
                                                              int32_t state);
void SectorEntity_t_Hide_00584DB0(SectorEntity_t* self);
void* StreamedLevelSectorManager_GetCurrentWorld_00585A00(StreamedLevelSectorManager* self, bool second);
void StreamedLevelSectorManager_UnloadUnneededSectors_00585CF0(StreamedLevelSectorManager* self, int32_t newSector);
void StreamedLevelSectorManager_LoadSectorAndNeighbours_00585970(StreamedLevelSectorManager* self, int32_t sector);
bool StreamedLevelSectorManager_IsEverythingReady_00585B10(StreamedLevelSectorManager* self);
void StreamedLevelSectorManager_UpdateStreams_00585840();
void World_t_SetCamera_005CC2C0(Camera_t* camera);
void World_t_ClearCamera_005CC2E0(Camera_t* camera);

BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);
bool IsSupportedVersion_00586210(int32_t version);
void aAI_EntityInterface_NullStub_ret4_004670B0(uint8_t unused);

void StreamedAnimation_StopUsers_00585F50(Neo_StreamedAnimation* self);
void StreamedAnimation_Unload_00585FA0(Neo_StreamedAnimation* self);
void StreamedAnimation_RequestLoad_00586110(Neo_StreamedAnimation* self, uint8_t* directoryEntry, word_t streamIndex);
}
// @abi 0x004F7E00 eax(ecx,s0)
// @abi 0x005C0880 void(ecx)
// @abi 0x0041CDE6 void(ecx)
// @abi 0x004E81B0 void(s0)
// @abi 0x005CC2C0 void(s0)
// @abi 0x005CC2E0 void(s0)
// @abi 0x0053BCC0 eax(s0,s1)
// @abi 0x005CA550 al(s0,s1)
// @abi 0x004670B0 void(s0:b)

// Keeps the disc reads going: reads the next piece of a request that is under way, tells the
// owner when it is complete, and starts the next request when all streams are idle.
// @fn 0x00584A10 void(ecx)
extern "C" void DataStreamManager_Update_00584A10(DataStreamManager* self)
{
    StreamRequest_t* current = &self->currentRequest;
    for (int i = 0; i < kNumStreams; i++) {
        neo_CriDataStream* stream = &self->streams[i];
        if (!self->streamInUse[i] || !stream->isBusy || !CriDataStream_IsReadDone_00584500(stream)) {
            continue;
        }
        uint32_t numLeft = current->numSectors;
        if (numLeft == 0) {
            CallC<void>(current->callback, current->id, current->callbackArg, current->destStart);
            CriDataStream_ClearBusy_005844F0(stream);
            continue;
        }
        current->dest = (uint8_t*)current->dest + kMaxSectorsPerRead * kSectorSize;
        current->startSector += kMaxSectorsPerRead;
        if (numLeft > kMaxSectorsPerRead) {
            CriDataStream_StartRead_00584470(stream, (int32_t)current->startSector, kMaxSectorsPerRead, current->dest);
            current->numSectors -= kMaxSectorsPerRead;
        } else {
            CriDataStream_StartRead_00584470(stream, (int32_t)current->startSector, (int32_t)numLeft, current->dest);
            current->numSectors = 0;
        }
    }

    for (int i = 0; i < kNumStreams; i++) {
        if (self->streamInUse[i] && self->streams[i].isBusy) {
            return;
        }
    }

    StreamRequest_t request;
    do {
        if (StreamRequestQueue_t_PopFront_005848F0(&self->queue, &request) == 0) {
            return;
        }
    } while (request.isCancelled);

    *current = request;
    current->startTime = Clock_t_GetElapsedMs_004B1840();
    neo_CriDataStream* stream = &self->streams[(uint8_t)request.streamIndex];
    if (request.numSectors > kMaxSectorsPerRead) {
        CriDataStream_StartRead_00584470(stream, (int32_t)request.startSector, kMaxSectorsPerRead, request.dest);
        current->numSectors -= kMaxSectorsPerRead;
    } else {
        CriDataStream_StartRead_00584470(stream, (int32_t)request.startSector, (int32_t)request.numSectors,
                                         request.dest);
        current->numSectors = 0;
    }
}

// The frame's position in the world, brought up to date first.
static const Vec3* WorldPosition(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    return (const Vec3*)frame->world.m[3];
}

// Puts the entity in this sector if it stands in it, and lights it if it has no light yet.
// A head that is no longer on its ped is left out.
// @fn 0x00585230 void(ecx,s0)
extern "C" void StreamedLevelSector_AssignEntity_00585230(StreamedLevelSector* self, CEntity* entity)
{
    uint32_t classFlags = entity->classFlags;
    Frame_t* frame = AT(Frame_t*, entity, 0x148);
    const Vec3* position;
    if ((classFlags & kClassPlayer) == kClassPlayer) {
        position = WorldPosition((Frame_t*)CPed_GetBoneNode_004F7E00((CPed*)entity, kPlayerPositionBone));
    } else if ((classFlags & kClassPedHead) == kClassPedHead) {
        CPed* owner = (CPed*)((CPedHead*)entity)->ownerPed;
        if ((CEntity*)owner->head != entity) {
            return;
        }
        position = &owner->boundCentre;
    } else if ((classFlags & kClassLight) == kClassLight) {
        position = (const Vec3*)((Clump_t*)entity->clump)->rootFrame->local.m[3];
    } else if (frame != nullptr) {
        position = WorldPosition(frame);
    } else {
        position = &entity->boundCentre;
    }

    if (!StreamedLevelSector_ContainsPoint_00585210(self, position)) {
        return;
    }
    CEntity_SetSector_004E2260(entity, self);
    if (entity->ambientColour.x < 0.01f && entity->ambientColour.y < 0.01f && entity->ambientColour.z < 0.01f) {
        CEntity_UpdateAmbientLight_0041CDE6(entity);
    }
    Grid_Update_004E81B0(entity);
}

static uint32_t RoundUpToSectors(uint32_t size)
{
    return (size + kSectorSize - 1) & ~(kSectorSize - 1);
}

// Queues the reads of the sector's three parts, which follow each other in the file.
// @fn 0x00585590 void(ecx,s0,s1,s2)
extern "C" void StreamedLevelSector_RequestLoad_00585590(StreamedLevelSector* self, int32_t streamIndex,
                                                         int32_t sector, SectorInfo_t* info)
{
    DataStreamManager* streams = g_DataStreamManager_0078946C;
    self->sectorIndex = sector;

    uint32_t offset = info->fileOffset;
    uint32_t size = RoundUpToSectors(info->texturesSize);
    self->requestIds[0] = DataStreamManager_QueueRead_00584BC0(
        streams, offset, size, streamIndex, (void*)&StreamedLevelSector_TexturesLoadedCallback_00585000, self, nullptr,
        false);

    offset += size;
    size = RoundUpToSectors(info->firstWorldSize);
    self->requestIds[1] = DataStreamManager_QueueRead_00584BC0(
        streams, offset, size, streamIndex, (void*)&StreamedLevelSector_FirstWorldLoadedCallback_00585020, self,
        nullptr, false);

    offset += size;
    size = RoundUpToSectors(info->secondWorldSize);
    self->requestIds[2] = DataStreamManager_QueueRead_00584BC0(
        streams, offset, size, streamIndex, (void*)&StreamedLevelSector_SecondWorldLoadedCallback_005854A0, self,
        nullptr, false);

    self->state = kSectorLoadingTextures;
}

// delete[] of an array whose length is stored just before its first element.
static void DeleteArray(void* array)
{
    int32_t* block = (int32_t*)array - 1;
    if (*block != 0) {
        CallThis<void>(VFUNC(array, 0), array, (int32_t)3);  // 1 free the memory, 2 it is an array
    } else {
        Mem_Free_00580EF0(block);
    }
}

// @fn 0x00585730 void(ecx)
extern "C" void StreamedLevelSectorManager_Destructor_00585730(StreamedLevelSectorManager* self)
{
    self->vtable = (void**)vt_StreamedLevelSectorManager_0066854C;
    if (self->entityGroups != nullptr) {
        DeleteArray(self->entityGroups);
        self->entityGroups = nullptr;
    }
    if (self->sectorToSlot != nullptr) {
        Mem_Free_00580EF0(self->sectorToSlot);
        self->sectorToSlot = nullptr;
    }
    if (self->slots != nullptr) {
        DeleteArray(self->slots);
        self->slots = nullptr;
    }
    if (self->texDictManager != nullptr) {
        CallThis<void>(VFUNC(self->texDictManager, 0), self->texDictManager, (int32_t)1);
        self->texDictManager = nullptr;
    }
    if (self->globalTexDict != nullptr) {
        TextureDictionary_t_Destroy_005CA550(self->globalTexDict, 0);
        self->globalTexDict = nullptr;
    }
    StreamedLevelSectorCore_Destructor_005856A0(self);
}

// Empties a slot: cancels the reads that have not arrived yet, or frees a sector that is ready.
// (005854C0, which the original jumps to from the function below.)
static void ReleaseSector(StreamedLevelSector* sector, int32_t streamIndex)
{
    DataStreamManager* streams = g_DataStreamManager_0078946C;
    switch (sector->state) {
    case kSectorLoadingTextures:
        DataStreamManager_CancelRequests_005847E0(streams, sector->requestIds[0], streamIndex);
        DataStreamManager_CancelRequests_005847E0(streams, sector->requestIds[1], streamIndex);
        DataStreamManager_CancelRequests_005847E0(streams, sector->requestIds[2], streamIndex);
        sector->state = kSectorCancelled;
        break;
    case kSectorLoadingFirstWorld:
        DataStreamManager_CancelRequests_005847E0(streams, sector->requestIds[1], streamIndex);
        DataStreamManager_CancelRequests_005847E0(streams, sector->requestIds[2], streamIndex);
        sector->state = kSectorCancelled;
        StreamedLevelSector_Unload_00585400(sector);
        break;
    case kSectorLoadingSecondWorld:
        DataStreamManager_CancelRequests_005847E0(streams, sector->requestIds[2], streamIndex);
        sector->state = kSectorCancelled;
        StreamedLevelSector_Unload_00585400(sector);
        break;
    case kSectorReady:
        sector->state = kSectorEmpty;
        StreamedLevelSector_Unload_00585400(sector);
        break;
    }

    if (sector->startEntityTimeout) {
        StreamedLevelSectorManager_SetSectorEntityState_00585850(g_SectorManager_00789464,
                                                                 sector->sectorIndex, kEntitiesHide);
    }
    sector->sectorIndex = -1;
    sector->startEntityTimeout = false;
}

// @fn 0x005858D0 void(ecx,s0)
extern "C" void StreamedLevelSectorManager_UnloadSlot_005858D0(StreamedLevelSectorManager* self, int32_t slot)
{
    self->sectorToSlot[self->slots[slot].sectorIndex] = -1;
    ReleaseSector(&self->slots[slot], self->streamIndex);
}

// Back to the start of the level: hides the sector entities, restores the sector table from its
// untouched copy, and loads the start sector, waiting until it is there.
// @fn 0x00585D40 void(ecx)
extern "C" void StreamedLevelSectorManager_Reset_00585D40(StreamedLevelSectorManager* self)
{
    for (int32_t i = 0; i < self->numSectors; i++) {
        SectorEntityGroup_t* group = &self->entityGroups[i];
        SectorEntity_t* entity = group->entities;
        for (int32_t numLeft = group->numEntities; numLeft > 0; numLeft--) {
            SectorEntity_t_Hide_00584DB0(entity);
            entity++;
        }
    }
    for (int32_t i = 0; i < self->numSectors; i++) {
        self->sectorInfo[i] = self->sectorInfoOriginal[i];
    }

    int32_t startSector = self->startSector;
    if (startSector == self->currentSector) {
        return;
    }

    // The world is fetched for both camera calls, but neither uses it.
    Camera_t* camera = g_Camera_00789488;
    StreamedLevelSectorManager_GetCurrentWorld_00585A00(self, true);
    World_t_ClearCamera_005CC2E0(camera);

    StreamedLevelSectorManager_UnloadUnneededSectors_00585CF0(self, startSector);
    StreamedLevelSectorManager_LoadSectorAndNeighbours_00585970(self, startSector);
    self->currentSector = startSector;
    while (!StreamedLevelSectorManager_IsEverythingReady_00585B10(self)) {
        StreamedLevelSectorManager_UpdateStreams_00585840();
    }

    camera = g_Camera_00789488;
    StreamedLevelSectorManager_GetCurrentWorld_00585A00(self, true);
    World_t_SetCamera_005CC2C0(camera);
}

static AnimDirectoryEntry* DirectoryEntry(Neo_StreamedAnimationManager* self, int32_t group, int32_t index)
{
    return (AnimDirectoryEntry*)self->directory + (group * kAnimsPerGroup + index);
}

static void ReadWord(BufferedStream* file, void* dest)
{
    CallThis<void>(VFUNC(file, kFileRead), file, dest, (int32_t)4);
}

// Reads where each streamed animation is in the file and how big it is. Some groups have four
// animations, the others only one. Makes the shared read buffer big enough for the largest.
// @fn 0x00586230 al(ecx,s0)
extern "C" bool StreamedAnimationManager_LoadDirectory_00586230(Neo_StreamedAnimationManager* self, const char* path)
{
    uint32_t largestSize = 0;
    int32_t numFullGroups = 0;
    int32_t numSingleGroups = 0;
    BufferedStream* file = RawFile_Open_0053BCC0(path, 1);
    if (file == nullptr) {
        return false;
    }

    int32_t version;
    ReadWord(file, &version);
    if (!IsSupportedVersion_00586210(version)) {
        CallThis<void>(VFUNC(file, kFileClose), file);
        return false;
    }

    ReadWord(file, &numFullGroups);
    ReadWord(file, &numSingleGroups);
    int32_t group;
    for (int32_t i = 0; i < numFullGroups; i++) {
        ReadWord(file, &group);
        for (int32_t j = 0; j < kAnimsPerGroup; j++) {
            ReadWord(file, &DirectoryEntry(self, group, j)->offset);
            ReadWord(file, &DirectoryEntry(self, group, j)->size);
            uint32_t size = DirectoryEntry(self, group, j)->size;
            if (size > largestSize) {
                largestSize = size;
            }
        }
    }
    for (int32_t i = 0; i < numSingleGroups; i++) {
        ReadWord(file, &group);
        ReadWord(file, &DirectoryEntry(self, group, 0)->offset);
        ReadWord(file, &DirectoryEntry(self, group, 0)->size);
        uint32_t size = DirectoryEntry(self, group, 0)->size;
        if (size > largestSize) {
            largestSize = size;
        }
    }

    if (largestSize > 0) {
        DataStreamManager_RequireBufferSize_00584650(g_DataStreamManager_0078946C, (int32_t)largestSize);
        aAI_EntityInterface_NullStub_ret4_004670B0(largestSize + 0x2000);  // does nothing in this version
    }
    CallThis<void>(VFUNC(file, kFileClose), file);
    return true;
}

// Has an animation streamed in and returns the index of the StreamedAnimation that will hold it.
// One that is already loaded and finished playing is used again; otherwise it goes to a free
// place, or to one whose animation has finished. -1 when the directory has no such animation or
// there is no place for it.
// @fn 0x005864A0 eax(ecx,s0,s1)
extern "C" int32_t StreamedAnimationManager_RequestAnimation_005864A0(Neo_StreamedAnimationManager* self,
                                                                      int32_t group, int32_t index)
{
    AnimDirectoryEntry* entry = DirectoryEntry(self, group, index);
    if (entry->size == 0) {
        return -1;
    }

    Neo_StreamedAnimation* animations = &self->animation;
    for (int32_t i = 0; i < kNumStreamedAnimations; i++) {
        Neo_StreamedAnimation* animation = &animations[i];
        if (animation->isActive && animation->directoryEntry == entry && animation->isFinished) {
            StreamedAnimation_StopUsers_00585F50(animation);
            animation->isFinished = false;
            return i;
        }
    }
    for (int32_t i = 0; i < kNumStreamedAnimations; i++) {
        if (!animations[i].isActive) {
            StreamedAnimation_RequestLoad_00586110(&animations[i], (uint8_t*)entry, (word_t)self->streamIndex);
            return i;
        }
    }
    for (int32_t i = 0; i < kNumStreamedAnimations; i++) {
        if (animations[i].isActive && animations[i].isFinished) {
            StreamedAnimation_Unload_00585FA0(&animations[i]);
            StreamedAnimation_RequestLoad_00586110(&animations[i], (uint8_t*)entry, (word_t)self->streamIndex);
            return i;
        }
    }
    return -1;
}
