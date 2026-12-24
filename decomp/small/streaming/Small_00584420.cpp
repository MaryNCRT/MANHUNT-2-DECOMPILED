// Small straight-line functions of the streaming code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/Neo_StreamedAnimation.h"
#include "mh2/classes/Neo_StreamedAnimationManager.h"
#include "mh2/classes/SectorEntity_t.h"
#include "mh2/classes/StreamRequestQueue_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/StreamedLevelSectorCore.h"
#include "mh2/classes/StreamedTexDict_t.h"
#include "mh2/classes/neo_CriDataStream.h"

extern "C" {
void String_t_String_t_005FDE50(void*, word_t);
uint8_t* StreamedLevelSectorManager_GetSectorInfo_00585BF0(void*, word_t);
uint8_t* ReadWorldFromMemory_00584EB0(word_t, word_t);
void Sub_005CC210();
void World_t_ForAllMaterials_005CC5F0(void*, word_t, word_t);
uint8_t StreamedLevelSector_OnTexturesLoaded_00584FC0(void*, word_t, word_t);
uint8_t StreamedLevelSector_OnFirstWorldLoaded_00584FE0(void*, word_t, word_t);
void MaterialMapper_Build_005D1360(void*);
void StreamedLevelSector_AssignEntitiesInList_00585330(void*, word_t);
uint8_t StreamedLevelSector_OnSecondWorldLoaded_00585450(void*, word_t, word_t);
void DataStreamManager_Update_00584A10(void*);
void StreamedAnimation_Unload_00585FA0(void*);
uint8_t StreamedAnimation_OnLoaded_00586050(void*, word_t, word_t);
void NormalizePathSlashes_0053ABA0(word_t);
word_t DataStreamManager_OpenStream_00584680(void*, word_t);
word_t ReadTexDictFromMemory_005865E0(word_t, word_t);
extern uint8_t g_EmptyString_0063B731[];
extern uint8_t vt_neo_CriDataStream_00668524[];
extern uint8_t vt_StreamedLevelSectorCore_00668540[];
extern uint8_t vt_Neo_StreamedAnimation_00668554[];
extern uint8_t g_StaticEntities_007575EC[];
extern uint8_t g_DynamicEntities_00757624[];
extern uint8_t g_Collectables_00758640[];
extern uint8_t g_LoadingSector_0076DCE0[];
extern uint8_t g_SectorManager_00789464[];
extern uint8_t g_DataStreamManager_0078946C[];
}
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x00585BF0 eax(ecx,s0)
// @abi 0x00584EB0 eax(s0,s1)
// @abi 0x005CC210 al(s0)
// @abi 0x005CC5F0 void(ecx,s0,s1)
// @abi 0x00584FC0 al(ecx,s0,s1)
// @abi 0x00584FE0 al(ecx,s0,s1)
// @abi 0x005D1360 void(ecx)
// @abi 0x00585330 void(ecx,s0)
// @abi 0x00585450 al(ecx,s0,s1)
// @abi 0x00584A10 eax(ecx)
// @abi 0x00585FA0 void(ecx)
// @abi 0x00586050 al(ecx,s0,s1)
// @abi 0x0053ABA0 void(s0)
// @abi 0x00584680 eax(ecx,s0)
// @abi 0x005865E0 eax(s0,s1)

// @fn 0x00584420 eax(ecx)
extern "C" void* CriDataStream_CriDataStream_00584420(neo_CriDataStream* self)
{
    self->vtable = (void**)vt_neo_CriDataStream_00668524;
    self->criFile = nullptr;
    AT(word_t, self, 0x8) = 0;
    self->currentSector = 0;
    String_t_String_t_005FDE50(((uint8_t*)self + 0x10), (word_t)g_EmptyString_0063B731);
    *(uint8_t*)&self->isBusy = (uint8_t)0;
    return self;
}

// @fn 0x00584790 void(ecx)
extern "C" void StreamRequestQueue_t_Reset_00584790(StreamRequestQueue_t* self)
{
    self->capacity = (uint16_t)((uint16_t)0);
    self->items = nullptr;
    self->writeIndex = (uint16_t)((uint16_t)0);
    self->readIndex = (uint16_t)((uint16_t)0);
    self->count = (uint16_t)((uint16_t)0);
}

// @fn 0x00584DA0 void(ecx)
extern "C" void SectorEntity_t_ShowNow_00584DA0(SectorEntity_t* self)
{
    self->isActive = 1;
    self->timeoutTime = 0;
}

// @fn 0x00584DB0 void(ecx)
extern "C" void SectorEntity_t_Hide_00584DB0(SectorEntity_t* self)
{
    *(uint8_t*)&self->isActive = (uint8_t)0;
    self->timeoutTime = 0;
}

// @fn 0x00584F70 void(ecx,s0)
extern "C" void StreamedLevelSector_LoadFirstWorld_00584F70(StreamedLevelSector* self, word_t a1)
{
    word_t v1 = ((word_t)self->sectorIndex);
    uint8_t* v2 = AT(uint8_t*, g_SectorManager_00789464, 0);
    word_t v4 = AT(word_t, StreamedLevelSectorManager_GetSectorInfo_00585BF0(v2, v1), 0x8);
    self->firstWorld = nullptr;
    self->secondWorld = nullptr;
    AT(void*, g_LoadingSector_0076DCE0, 0) = self;
    uint8_t* v5 = ReadWorldFromMemory_00584EB0(a1, v4);
    self->firstWorld = (void*)v5;
    World_t_ForAllMaterials_005CC5F0(v5, (word_t)&Sub_005CC210, 0);
}

// @fn 0x00585000 al(s0,s1,s2)
extern "C" uint8_t StreamedLevelSector_TexturesLoadedCallback_00585000(word_t a1, uint8_t* a2, word_t a3)
{
    return StreamedLevelSector_OnTexturesLoaded_00584FC0(a2, a1, a3);
}

// @fn 0x00585020 al(s0,s1,s2)
extern "C" uint8_t StreamedLevelSector_FirstWorldLoadedCallback_00585020(word_t a1, uint8_t* a2, word_t a3)
{
    return StreamedLevelSector_OnFirstWorldLoaded_00584FE0(a2, a1, a3);
}

// @fn 0x005850B0 void(ecx,s0,s1)
extern "C" void StreamedLevelSector_SetWorlds_005850B0(StreamedLevelSector* self, word_t a1, word_t a2)
{
    self->firstWorld = (void*)(a2);
    self->secondWorld = (void*)(a1);
    self->sectorIndex = 0;
    self->activeWorld = (void*)(a2);
    MaterialMapper_Build_005D1360(((uint8_t*)self + 0x28));
}

// @fn 0x00585360 void(ecx)
extern "C" void StreamedLevelSector_AssignAllEntities_00585360(StreamedLevelSector* self)
{
    StreamedLevelSector_AssignEntitiesInList_00585330(self, (word_t)g_StaticEntities_007575EC);
    StreamedLevelSector_AssignEntitiesInList_00585330(self, (word_t)g_DynamicEntities_00757624);
    StreamedLevelSector_AssignEntitiesInList_00585330(self, (word_t)g_Collectables_00758640);
}

// @fn 0x005854A0 al(s0,s1,s2)
extern "C" uint8_t StreamedLevelSector_SecondWorldLoadedCallback_005854A0(word_t a1, uint8_t* a2, word_t a3)
{
    return StreamedLevelSector_OnSecondWorldLoaded_00585450(a2, a1, a3);
}

// @fn 0x00585680 eax(ecx)
extern "C" void* StreamedLevelSectorCore_StreamedLevelSectorCore_00585680(StreamedLevelSectorCore* self)
{
    self->vtable = (void**)vt_StreamedLevelSectorCore_00668540;
    self->numSlots = 0;
    AT(word_t, self, 0x8) = 0;
    self->numSectors = 0;
    self->startSector = 0;
    AT(word_t, self, 0x14) = 0;
    self->sectorInfo = nullptr;
    self->sectorInfoOriginal = nullptr;
    return self;
}

// @fn 0x00585840 void()
extern "C" void StreamedLevelSectorManager_UpdateStreams_00585840()
{
    DataStreamManager_Update_00584A10(AT(uint8_t*, g_DataStreamManager_0078946C, 0));
}

// @fn 0x00585E90 eax(ecx)
extern "C" void* StreamedAnimation_StreamedAnimation_00585E90(Neo_StreamedAnimation* self)
{
    self->vtable = (void**)vt_Neo_StreamedAnimation_00668554;
    self->dataSize = 0;
    self->directoryEntry = nullptr;
    self->numUsers = 0;
    self->animBlock = nullptr;
    self->requestId = -1;
    *(uint8_t*)&self->isActive = (uint8_t)0;
    *(uint8_t*)&self->isFinished = (uint8_t)0;
    AT(word_t, self, 0xC) = 0;
    AT(word_t, self, 0x10) = 0;
    AT(word_t, self, 0x14) = 0;
    AT(word_t, self, 0x18) = 0;
    return self;
}

// @fn 0x00586020 void(ecx)
extern "C" void Sub_00586020(Neo_StreamedAnimation* self)
{
    self->vtable = (void**)vt_Neo_StreamedAnimation_00668554;
    StreamedAnimation_Unload_00585FA0(self);
}

// @fn 0x005860F0 al(s0,s1,s2)
extern "C" uint8_t StreamedAnimation_LoadedCallback_005860F0(word_t a1, uint8_t* a2, word_t a3)
{
    return StreamedAnimation_OnLoaded_00586050(a2, a1, a3);
}

// @fn 0x005861E0 void(ecx,s0)
extern "C" void StreamedAnimationManager_OpenStream_005861E0(Neo_StreamedAnimationManager* self, word_t a1)
{
    NormalizePathSlashes_0053ABA0(a1);
    uint8_t* v2 = AT(uint8_t*, g_DataStreamManager_0078946C, 0);
    self->streamIndex = (int32_t)(DataStreamManager_OpenStream_00584680(v2, a1));
}

// @fn 0x00586570 al(ecx,s0,s1)
extern "C" uint8_t StreamedAnimationManager_HasAnimation_00586570(Neo_StreamedAnimationManager* self, word_t a1, word_t a2)
{
    return (uint32_t)AT(word_t, ((uint8_t*)self + ((a2 + (a1 * 4)) * 8)), 0x38) > (uint32_t)0;
}

// @fn 0x00586630 eax(ecx,s0,s1,s2)
extern "C" void* StreamedTexDict_t_Load_00586630(StreamedTexDict_t* self, word_t a1, word_t a2, word_t a3)
{
    self->texDict = (void*)(ReadTexDictFromMemory_005865E0(a3, a2));
    self->refCount = (int32_t)((((word_t)self->refCount) + 1));
    *(uint8_t*)&self->isUsed = (uint8_t)1;
    self->id = a1;
    return self;
}
