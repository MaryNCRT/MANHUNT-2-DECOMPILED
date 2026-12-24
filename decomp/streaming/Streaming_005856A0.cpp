// Level streaming: which sectors of a streamed level are in memory, the pool of texture
// dictionaries they share, and the execution animations streamed in for the player.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendHierarchy_t.h"
#include "mh2/classes/CAnimGroup_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/MemoryBufferedStream.h"
#include "mh2/classes/Neo_StreamedAnimation.h"
#include "mh2/classes/Neo_StreamedAnimationManager.h"
#include "mh2/classes/SectorEntityGroup_t.h"
#include "mh2/classes/SectorEntity_t.h"
#include "mh2/classes/SectorInfo_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/StreamedLevelSectorCore.h"
#include "mh2/classes/StreamedLevelSectorManager.h"
#include "mh2/classes/StreamedTexDictManager_t.h"
#include "mh2/classes/StreamedTexDictPool_t.h"
#include "mh2/classes/StreamedTexDict_t.h"

extern "C" {
void* Mem_Alloc_00580ED0(int32_t size);
void Mem_Free_00580EF0(void* memory);
word_t ReturnZero_004E08D0();

void StreamedLevelSector_Dtor_00585640(StreamedLevelSector* self);
void StreamedLevelSector_RequestLoad_00585590(StreamedLevelSector* self, int32_t streamIndex, int32_t sector, SectorInfo_t* info);
bool StreamedLevelSector_ContainsPoint_00585210(StreamedLevelSector* self, const Vec3* point);
void StreamedLevelSectorManager_Destructor_00585730(StreamedLevelSectorManager* self);
void StreamedLevelSectorManager_UnloadSlot_005858D0(StreamedLevelSectorManager* self, int32_t slot);
void StreamedLevelSectorManager_UpdateStreams_00585840();
void SectorEntity_t_ShowNow_00584DA0(SectorEntity_t* self);
void SectorEntity_t_Hide_00584DB0(SectorEntity_t* self);
void SectorEntity_t_StartTimeout_00584DC0(SectorEntity_t* self);
void World_t_SetCamera_005CC2C0(void* camera);
void World_t_ClearCamera_005CC2E0(void* camera);

void StopGroupAnimsOnPeds_007D19E0(CAnimGroup_t* group, void** peds, int32_t numPeds);
void FlushDeletedAnims_004AA840();
void CAnimBlendHierarchy_t_AddRef_007D15F0(CAnimBlendHierarchy_t* self);
void CAnimBlendHierarchy_t_Release_004ACAF0(CAnimBlendHierarchy_t* self);
CAnimGroup_t* CAnimGroup_t_CAnimGroup_004A3F00(CAnimGroup_t* self);
void CAnimGroup_t_Destructor_CAnimGroup_004AED50(CAnimGroup_t* self);
void CAnimGroup_t_Load_004AF3C0(MemoryBufferedStream* stream, CAnimGroup_t* group, bool skipUnpack);
void CAnimGroup_t_BindStreamedAnims_004AE9D0(CAnimGroup_t* group);
void CAnimGroup_t_UnbindStreamedAnims_004AEAA0(CAnimGroup_t* group);
void* CStrId_t_SetString_005FDD60(void* self, const char* text);
MemoryBufferedStream* MemoryBufferedStream_Create_0053ACC0(void* data, int32_t size);

void Sub_00586020(Neo_StreamedAnimation* self);
void Sub_005861D0(Neo_StreamedAnimationManager* self);
void* StreamedAnimation_StreamedAnimation_00585E90(Neo_StreamedAnimation* self);
void* ListItem_t_ListItem_t_0057A1D0(void* self);
void BuildLevelFilePath_005C3C50(char* path, int32_t pathSize, const char* fileName);
bool StreamedAnimationManager_LoadDirectory_00586230(Neo_StreamedAnimationManager* self, const char* path);
void StreamedAnimationManager_OpenStream_005861E0(Neo_StreamedAnimationManager* self, const char* path);

void TextureDictionary_t_Destroy_005CA550(void* texDict, int32_t a2);
void* StreamedTexDict_t_Load_00586630(StreamedTexDict_t* self, int32_t id, int32_t size, void* data);

extern uint8_t vt_StreamedLevelSectorCore_00668540[];
extern uint8_t vt_Neo_StreamedAnimationManager_00668568[];
extern bool g_IsLevelStreamed_00789461;
extern StreamedLevelSectorManager* g_SectorManager_00789464;
extern void* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
}
// @abi 0x00585640 void(ecx)
// @abi 0x00585590 void(ecx,s0,s1,s2)
// @abi 0x00585210 al(ecx,s0)
// @abi 0x00585730 void(ecx)
// @abi 0x005858D0 void(ecx,s0)
// @abi 0x00584DC0 void(ecx)
// @abi 0x005CC2C0 void(s0)
// @abi 0x007D19E0 void(s0,s1,s2)
// @abi 0x004AA840 void()
// @abi 0x007D15F0 void(ecx)
// @abi 0x004ACAF0 void(ecx)
// @abi 0x004A3F00 eax(ecx)
// @abi 0x004AED50 void(ecx)
// @abi 0x004AF3C0 void(s0,s1,s2:b)
// @abi 0x004AE9D0 void(s0)
// @abi 0x004AEAA0 void(s0)
// @abi 0x0053ACC0 eax(s0,s1)
// @abi 0x005C3C50 void(s0,s1,s2)
// @abi 0x00586230 al(ecx,s0)
// @abi 0x005CA550 void(s0,s1)

// StreamedLevelSector::state; 1 to 3 while loading. Unloading a sector that is still loading
// cancels its reads and leaves the slot in state 5, which is as free as an empty one.
enum { SECTOR_EMPTY = 0, SECTOR_READY = 4, SECTOR_CANCELLED = 5 };

// Frees the sector table and its untouched copy.
// @fn 0x005856A0 void(ecx)
extern "C" void StreamedLevelSectorCore_Destructor_005856A0(StreamedLevelSectorCore* self)
{
    self->vtable = (void**)vt_StreamedLevelSectorCore_00668540;
    if (self->sectorInfo) {
        Mem_Free_00580EF0(self->sectorInfo);
        self->sectorInfo = nullptr;
    }
    if (self->sectorInfoOriginal) {
        Mem_Free_00580EF0(self->sectorInfoOriginal);
        self->sectorInfoOriginal = nullptr;
    }
}

// @fn 0x005856E0 eax(ecx,s0:b)
extern "C" void* StreamedLevelSectorCore_ScalarDeletingDtor_005856E0(StreamedLevelSectorCore* self, uint8_t flags)
{
    StreamedLevelSectorCore_Destructor_005856A0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Flag 2: self is the first element of a new[] array, whose length is stored just before it.
// @fn 0x005857D0 eax(ecx,s0:b)
extern "C" void* StreamedLevelSector_VectorDeletingDtor_005857D0(StreamedLevelSector* self, uint8_t flags)
{
    if (flags & 2) {
        int32_t* block = (int32_t*)self - 1;
        for (int32_t i = *block - 1; i >= 0; i--) {
            StreamedLevelSector_Dtor_00585640(&self[i]);
        }
        if (flags & 1) {
            Mem_Free_00580EF0(block);
        }
        return block;
    }

    StreamedLevelSector_Dtor_00585640(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Shows (0), times out (1) or hides (2) every entity that stands in the given sector.
// @fn 0x00585850 void(ecx,s0,s1)
extern "C" void StreamedLevelSectorManager_SetSectorEntityState_00585850(StreamedLevelSectorManager* self, int32_t sector, int32_t state)
{
    for (int32_t i = 0; i < self->numSectors; i++) {
        SectorEntityGroup_t* group = &self->entityGroups[i];
        int32_t numEntities = group->numEntities;
        SectorEntity_t* entity = group->entities;
        for (; numEntities > 0; numEntities--, entity++) {
            if (entity->sector != sector) {
                continue;
            }
            switch (state) {
            case 0:
                SectorEntity_t_ShowNow_00584DA0(entity);
                break;
            case 1:
                SectorEntity_t_StartTimeout_00584DC0(entity);
                break;
            case 2:
                SectorEntity_t_Hide_00584DB0(entity);
                break;
            }
        }
    }
}

// Starts loading a sector into the first free slot.
// Original bug: with no free slot it goes on with slot -1, in front of the array.
// @fn 0x00585900 void(ecx,s0)
extern "C" void StreamedLevelSectorManager_LoadSector_00585900(StreamedLevelSectorManager* self, int32_t sector)
{
    int32_t slot = -1;
    for (int32_t i = 0; i < self->numSlots; i++) {
        int32_t state = self->slots[i].state;
        if (state == SECTOR_EMPTY || state == SECTOR_CANCELLED) {
            slot = i;
            break;
        }
    }
    self->sectorToSlot[sector] = slot;
    StreamedLevelSector_RequestLoad_00585590(&self->slots[slot], self->streamIndex, sector, &self->sectorInfo[sector]);
}

// Requests the sector, then its near and far neighbours, leaving out those that already have a slot.
// @fn 0x00585970 void(ecx,s0)
extern "C" void StreamedLevelSectorManager_LoadSectorAndNeighbours_00585970(StreamedLevelSectorManager* self, int32_t sector)
{
    if (self->sectorToSlot[sector] == -1) {
        StreamedLevelSectorManager_LoadSector_00585900(self, sector);
    }
    for (int32_t i = 0; i < self->sectorInfo[sector].numNearSectors; i++) {
        int32_t neighbour = self->sectorInfo[sector].nearSectors[i];
        if (self->sectorToSlot[neighbour] == -1) {
            StreamedLevelSectorManager_LoadSector_00585900(self, neighbour);
        }
    }
    for (int32_t i = 0; i < self->sectorInfo[sector].numFarSectors; i++) {
        int32_t neighbour = self->sectorInfo[sector].farSectors[i];
        if (self->sectorToSlot[neighbour] == -1) {
            StreamedLevelSectorManager_LoadSector_00585900(self, neighbour);
        }
    }
}

// First or second world of the current sector, null while it is still loading.
// @fn 0x00585A00 eax(ecx,s0:b)
extern "C" void* StreamedLevelSectorManager_GetCurrentWorld_00585A00(StreamedLevelSectorManager* self, uint8_t second)
{
    StreamedLevelSector* slot = &self->slots[self->sectorToSlot[self->currentSector]];
    if (slot->state != SECTOR_READY) {
        return nullptr;
    }
    return second != 0 ? slot->secondWorld : slot->firstWorld;
}

// True when the current sector and all its near neighbours are loaded.
// @fn 0x00585A40 al(ecx)
extern "C" bool StreamedLevelSectorManager_AreNearSectorsReady_00585A40(StreamedLevelSectorManager* self)
{
    if (self->slots[self->sectorToSlot[self->currentSector]].state != SECTOR_READY) {
        return false;
    }
    SectorInfo_t* info = &self->sectorInfo[self->currentSector];
    for (int32_t i = 0; i < info->numNearSectors; i++) {
        if (self->slots[self->sectorToSlot[info->nearSectors[i]]].state != SECTOR_READY) {
            return false;
        }
    }
    return true;
}

// True when all far neighbours of the current sector are loaded.
// @fn 0x00585AB0 al(ecx)
extern "C" bool StreamedLevelSectorManager_AreFarSectorsReady_00585AB0(StreamedLevelSectorManager* self)
{
    SectorInfo_t* info = &self->sectorInfo[self->currentSector];
    for (int32_t i = 0; i < info->numFarSectors; i++) {
        if (self->slots[self->sectorToSlot[info->farSectors[i]]].state != SECTOR_READY) {
            return false;
        }
    }
    return true;
}

// @fn 0x00585B10 al(ecx)
extern "C" bool StreamedLevelSectorManager_IsEverythingReady_00585B10(StreamedLevelSectorManager* self)
{
    return StreamedLevelSectorManager_AreNearSectorsReady_00585A40(self)
        && StreamedLevelSectorManager_AreFarSectorsReady_00585AB0(self);
}

// Index of the loaded slot whose world contains the point, or -1.
// @fn 0x00585B40 eax(ecx,s0)
extern "C" int32_t StreamedLevelSectorManager_FindSlotAtPoint_00585B40(StreamedLevelSectorManager* self, const Vec3* point)
{
    for (int32_t i = 0; i < self->numSlots; i++) {
        StreamedLevelSector* slot = &self->slots[i];
        if (slot->state == SECTOR_READY && StreamedLevelSector_ContainsPoint_00585210(slot, point)) {
            return i;
        }
    }
    return -1;
}

// @fn 0x00585B90 eax(ecx,s0)
extern "C" StreamedLevelSector* StreamedLevelSectorManager_GetSectorAtPoint_00585B90(StreamedLevelSectorManager* self, const Vec3* point)
{
    int32_t slot = StreamedLevelSectorManager_FindSlotAtPoint_00585B40(self, point);
    return slot >= 0 ? &self->slots[slot] : nullptr;
}

// The slot that holds the sector, or null when it is not fully loaded.
// @fn 0x00585BC0 eax(ecx,s0)
extern "C" StreamedLevelSector* StreamedLevelSectorManager_GetReadySector_00585BC0(StreamedLevelSectorManager* self, int32_t sector)
{
    int32_t slotIndex = self->sectorToSlot[sector];
    if (slotIndex < 0) {
        return nullptr;
    }
    StreamedLevelSector* slot = &self->slots[slotIndex];
    return slot->state == SECTOR_READY ? slot : nullptr;
}

// @fn 0x00585C00 al(ecx,s0,s1)
extern "C" bool StreamedLevelSectorManager_IsFarNeighbour_00585C00(StreamedLevelSectorManager* self, int32_t sector, int32_t other)
{
    SectorInfo_t* info = &self->sectorInfo[sector];
    for (int32_t i = 0; i < info->numFarSectors; i++) {
        if (info->farSectors[i] == other) {
            return true;
        }
    }
    return false;
}

// A sector counts as its own near neighbour.
// @fn 0x00585C40 al(ecx,s0,s1)
extern "C" bool StreamedLevelSectorManager_IsNearNeighbour_00585C40(StreamedLevelSectorManager* self, int32_t sector, int32_t other)
{
    if (sector == other) {
        return true;
    }
    SectorInfo_t* info = &self->sectorInfo[sector];
    for (int32_t i = 0; i < info->numNearSectors; i++) {
        if (info->nearSectors[i] == other) {
            return true;
        }
    }
    return false;
}

// True when `other` must stay in memory while the player is in `sector`.
// @fn 0x00585C90 al(ecx,s0,s1)
extern "C" bool StreamedLevelSectorManager_IsSectorNeeded_00585C90(StreamedLevelSectorManager* self, int32_t sector, int32_t other)
{
    return StreamedLevelSectorManager_IsFarNeighbour_00585C00(self, sector, other)
        || StreamedLevelSectorManager_IsNearNeighbour_00585C40(self, sector, other);
}

// @fn 0x00585CD0 eax(ecx,s0:b)
extern "C" void* StreamedLevelSectorManager_ScalarDeletingDtor_00585CD0(StreamedLevelSectorManager* self, uint8_t flags)
{
    StreamedLevelSectorManager_Destructor_00585730(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Frees every slot whose sector is not needed around the new sector.
// @fn 0x00585CF0 void(ecx,s0)
extern "C" void StreamedLevelSectorManager_UnloadUnneededSectors_00585CF0(StreamedLevelSectorManager* self, int32_t newSector)
{
    for (int32_t i = 0; i < self->numSlots; i++) {
        int32_t sector = self->slots[i].sectorIndex;
        if (sector >= 0 && !StreamedLevelSectorManager_IsSectorNeeded_00585C90(self, newSector, sector)) {
            StreamedLevelSectorManager_UnloadSlot_005858D0(self, i);
        }
    }
}

// Follows the player: when he enters another sector, swaps the sectors around him.
// @fn 0x00585E20 void(ecx)
extern "C" void StreamedLevelSectorManager_Update_00585E20(StreamedLevelSectorManager* self)
{
    int32_t sector = g_Player_00789490->sectorId;
    if (sector < 0) {
        sector = self->currentSector;
    }
    if (sector != self->currentSector) {
        // The world is fetched for both camera calls, but neither uses it.
        void* camera = g_Camera_00789488;
        StreamedLevelSectorManager_GetCurrentWorld_00585A00(self, true);
        World_t_ClearCamera_005CC2E0(camera);

        StreamedLevelSectorManager_UnloadUnneededSectors_00585CF0(self, sector);
        StreamedLevelSectorManager_LoadSectorAndNeighbours_00585970(self, sector);
        self->currentSector = sector;

        camera = g_Camera_00789488;
        StreamedLevelSectorManager_GetCurrentWorld_00585A00(self, true);
        World_t_SetCamera_005CC2C0(camera);
    }
    StreamedLevelSectorManager_UpdateStreams_00585840();
}

// Notes that a ped plays this animation; at most four, each once.
// @fn 0x00585EC0 void(ecx,s0)
extern "C" void StreamedAnimation_AddUser_00585EC0(Neo_StreamedAnimation* self, void* ped)
{
    int32_t numUsers = self->numUsers;
    for (int32_t i = 0; i < numUsers; i++) {
        if (self->users[i] == ped) {
            return;
        }
    }
    if (numUsers < 4) {
        self->users[numUsers] = ped;
        self->numUsers++;
    }
}

// Stops the animation on all its users and forgets them.
// @fn 0x00585F50 void(ecx)
extern "C" void StreamedAnimation_StopUsers_00585F50(Neo_StreamedAnimation* self)
{
    if (self->animBlock) {
        StopGroupAnimsOnPeds_007D19E0((CAnimGroup_t*)self->animBlock, self->users, self->numUsers);
    }
    for (int32_t i = 0; i < self->numUsers; i++) {
        self->users[i] = nullptr;
    }
    self->numUsers = 0;
}

// Stops the animation everywhere and frees its group.
// @fn 0x00585FA0 void(ecx)
extern "C" void StreamedAnimation_Unload_00585FA0(Neo_StreamedAnimation* self)
{
    StreamedAnimation_StopUsers_00585F50(self);
    FlushDeletedAnims_004AA840();

    if (self->animBlock) {
        for (int32_t i = 0; i < ((CAnimGroup_t*)self->animBlock)->numAnims; i++) {
            CAnimGroup_t* group = (CAnimGroup_t*)self->animBlock;
            CAnimBlendHierarchy_t_Release_004ACAF0((CAnimBlendHierarchy_t*)group->hierarchies + i);
        }
    }
    if (self->animBlock) {
        CAnimGroup_t_UnbindStreamedAnims_004AEAA0((CAnimGroup_t*)self->animBlock);
        CAnimGroup_t* group = (CAnimGroup_t*)self->animBlock;
        if (group) {
            CAnimGroup_t_Destructor_CAnimGroup_004AED50(group);
            Mem_Free_00580EF0(group);
        }
        self->animBlock = nullptr;
    }
    self->directoryEntry = nullptr;
    self->isActive = false;
    self->isFinished = false;
}

// @fn 0x00586030 eax(ecx,s0:b)
extern "C" void* StreamedAnimation_ScalarDeletingDtor_00586030(Neo_StreamedAnimation* self, uint8_t flags)
{
    Sub_00586020(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// The file data has arrived: builds an animation group from it and keeps its animations unpacked.
// @fn 0x00586050 al(ecx,s0,s1)
extern "C" bool StreamedAnimation_OnLoaded_00586050(Neo_StreamedAnimation* self, word_t, void* data)
{
    MemoryBufferedStream* stream = MemoryBufferedStream_Create_0053ACC0(data, self->dataSize);

    CAnimGroup_t* group = (CAnimGroup_t*)Mem_Alloc_00580ED0(0x818);
    if (group) {
        group = CAnimGroup_t_CAnimGroup_004A3F00(group);
    }
    self->animBlock = group;
    CStrId_t_SetString_005FDD60(group, "streamed");  // the name is the group's first field
    CAnimGroup_t_Load_004AF3C0(stream, (CAnimGroup_t*)self->animBlock, true);
    CAnimGroup_t_BindStreamedAnims_004AE9D0((CAnimGroup_t*)self->animBlock);
    CallThis<void>(VFUNC(stream, 0x18), stream);  // close

    for (int32_t i = 0; i < ((CAnimGroup_t*)self->animBlock)->numAnims; i++) {
        group = (CAnimGroup_t*)self->animBlock;
        CAnimBlendHierarchy_t_AddRef_007D15F0((CAnimBlendHierarchy_t*)group->hierarchies + i);
    }
    return true;
}

// Zeroes the four offset/size pairs of one directory group. The pair's constructor is the same
// machine code as the list item's.
// @fn 0x00586170 eax(ecx)
extern "C" uint32_t* InitStreamedAnimGroup_00586170(uint32_t* group)
{
    for (int32_t i = 0; i < 4; i++) {
        ListItem_t_ListItem_t_0057A1D0(group + i * 2);
    }
    return group;
}

// @fn 0x00586190 eax(ecx)
extern "C" void* StreamedAnimationManager_StreamedAnimationManager_00586190(Neo_StreamedAnimationManager* self)
{
    self->vtable = (void**)vt_Neo_StreamedAnimationManager_00668568;
    StreamedAnimation_StreamedAnimation_00585E90(&self->animation);
    self->streamIndex = -1;
    for (int32_t i = 0; i < 86; i++) {
        InitStreamedAnimGroup_00586170(&self->directory[i * 8]);
    }
    return self;
}

// @fn 0x00586210 al(s0)
extern "C" bool IsSupportedVersion_00586210(int32_t version)
{
    return version == 1;
}

// Reads the level's directory of streamed animations and opens the file for streaming.
// @fn 0x005863C0 void(ecx)
extern "C" void StreamedAnimationManager_Init_005863C0(Neo_StreamedAnimationManager* self)
{
    char path[256];
    BuildLevelFilePath_005C3C50(path, sizeof(path), "strmanim_pc.bin");
    if (StreamedAnimationManager_LoadDirectory_00586230(self, path)) {
        StreamedAnimationManager_OpenStream_005861E0(self, path);
    }
}

// The functions below take an animation index; negative means "not streamed".

// @fn 0x00586420 void(ecx,s0)
extern "C" void StreamedAnimationManager_MarkFinished_00586420(Neo_StreamedAnimationManager* self, int32_t index)
{
    if (index >= 0) {
        (&self->animation)[index].isFinished = true;
    }
}

// @fn 0x00586440 void(ecx,s0,s1)
extern "C" void StreamedAnimationManager_AddUser_00586440(Neo_StreamedAnimationManager* self, int32_t index, void* ped)
{
    if (index >= 0) {
        StreamedAnimation_AddUser_00585EC0(&(&self->animation)[index], ped);
    }
}

// Forgets a user of the animation (an entity being destroyed); the last user takes its place.
// @fn 0x00586460 void(ecx,s0)
extern "C" void StreamedAnimationManager_RemoveUser_00586460(Neo_StreamedAnimationManager* self, void* entity)
{
    Neo_StreamedAnimation* animation = &self->animation;
    if (!animation->isActive) {
        return;
    }
    int32_t numUsers = animation->numUsers;
    for (int32_t i = 0; i < numUsers; i++) {
        if (animation->users[i] == entity) {
            animation->users[i] = animation->users[numUsers - 1];
            animation->users[animation->numUsers - 1] = nullptr;
            animation->numUsers--;
            return;
        }
    }
}

// @fn 0x00586480 al(ecx,s0)
extern "C" bool StreamedAnimationManager_IsLoaded_00586480(Neo_StreamedAnimationManager* self, int32_t index)
{
    if (index < 0) {
        return true;
    }
    return (&self->animation)[index].animBlock != nullptr;
}

// @fn 0x00586590 eax(ecx,s0:b)
extern "C" void* StreamedAnimationManager_ScalarDeletingDtor_00586590(Neo_StreamedAnimationManager* self, uint8_t flags)
{
    Sub_005861D0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Would read a texture dictionary from memory, but the stream functions are empty in the PC
// version (one shared "return 0"), so the result is always null.
// @fn 0x005865E0 eax(s0,s1)
extern "C" void* ReadTexDictFromMemory_005865E0(void* /*data*/, int32_t /*size*/)
{
    // The original passes arguments that the stub ignores: open(1, 0, &block) with
    // block = { size, data }, then read(stream, 2, 0, 0) and close(stream, &block).
    word_t stream = ReturnZero_004E08D0();
    if (stream) {
        ReturnZero_004E08D0();
        ReturnZero_004E08D0();
    }
    return nullptr;
}

// Drops one reference; the last one destroys the dictionary and frees the entry.
// @fn 0x00586660 void(ecx)
extern "C" void StreamedTexDict_t_Release_00586660(StreamedTexDict_t* self)
{
    if (--self->refCount != 0) {
        return;
    }
    if (self->texDict) {
        TextureDictionary_t_Destroy_005CA550(self->texDict, 0);
        self->texDict = nullptr;
    }
    self->isUsed = false;
}

// @fn 0x00586670 eax(ecx,s0)
extern "C" StreamedTexDict_t* StreamedTexDictPool_t_Find_00586670(StreamedTexDictPool_t* self, int32_t id)
{
    for (int32_t i = 0; i < self->numEntries; i++) {
        StreamedTexDict_t* entry = &self->entries[i];
        if (entry->isUsed && entry->id == id) {
            return entry;
        }
    }
    return nullptr;
}

// Adds a reference to a dictionary already in the pool, or loads it into a free entry.
// Null when the pool is full.
// @fn 0x005866C0 eax(ecx,s0,s1,s2)
extern "C" void* StreamedTexDictPool_t_GetOrLoad_005866C0(StreamedTexDictPool_t* self, int32_t id, int32_t size, void* data)
{
    StreamedTexDict_t* found = StreamedTexDictPool_t_Find_00586670(self, id);
    if (found) {
        found->refCount++;
        return found;
    }
    for (int32_t i = 0; i < self->numEntries; i++) {
        if (!self->entries[i].isUsed) {
            return StreamedTexDict_t_Load_00586630(&self->entries[i], id, size, data);
        }
    }
    return nullptr;
}

// Uses the first pool whose entries are large enough, with 0x1D6 bytes to spare.
// @fn 0x00586730 eax(ecx,s0,s1,s2)
extern "C" void* StreamedTexDictManager_t_GetOrLoad_00586730(StreamedTexDictManager_t* self, int32_t id, int32_t size, void* data)
{
    int32_t neededSize = size + 0x1D6;
    for (int32_t i = 0; i < self->numPools; i++) {
        if (neededSize <= self->pools[i].maxSize) {
            return StreamedTexDictPool_t_GetOrLoad_005866C0(&self->pools[i], id, size, data);
        }
    }
    return nullptr;
}

// Always true in levels that are not streamed.
// @fn 0x00586790 eax(s0)
extern "C" int32_t IsPointInLoadedSector_00586790(const Vec3* point)
{
    if (!g_IsLevelStreamed_00789461) {
        return 1;
    }
    return StreamedLevelSectorManager_GetSectorAtPoint_00585B90(g_SectorManager_00789464, point) != nullptr;
}
