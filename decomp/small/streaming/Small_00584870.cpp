// Small straight-line functions of the streaming code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/Neo_StreamedAnimation.h"
#include "mh2/classes/Neo_StreamedAnimationManager.h"
#include "mh2/classes/StreamRequestQueue_t.h"
#include "mh2/classes/StreamedLevelSectorManager.h"

extern "C" {
void StreamRequestQueue_t_Reset_00584790(void*);
void StreamRequestQueue_t_AllocItems_005847B0(void*, uint16_t);
void StreamedLevelSectorCore_StreamedLevelSectorCore_00585680(void*);
void StreamedAnimation_LoadedCallback_005860F0();
word_t DataStreamManager_QueueUrgentRead_00584C90(void*, word_t, word_t, word_t, word_t, void*, word_t);
void DataStreamManager_Update_00584A10(void*);
void Sub_00586020(void*);
extern uint8_t vt_StreamedLevelSectorManager_0066854C[];
extern uint8_t vt_Neo_StreamedAnimationManager_00668568[];
extern uint8_t g_DataStreamManager_0078946C[];
}
// @abi 0x00584790 void(ecx)
// @abi 0x005847B0 void(ecx,s0:w)
// @abi 0x00585680 eax(ecx)
// @abi 0x005860F0 eax(s0,s1,s2)
// @abi 0x00584C90 eax(ecx,s0,s1,s2,s3,s4,s5)
// @abi 0x00584A10 eax(ecx)
// @abi 0x00586020 void(ecx)

// @fn 0x00584870 void(ecx,s0)
extern "C" void StreamRequestQueue_t_Init_00584870(StreamRequestQueue_t* self, word_t a1)
{
    StreamRequestQueue_t_Reset_00584790(self);
    self->capacity = (uint16_t)((uint16_t)a1);
    AT(word_t, self, 0x0) = 1;
    StreamRequestQueue_t_AllocItems_005847B0(self, (uint16_t)a1);
}

// @fn 0x00585700 eax(ecx)
extern "C" void* StreamedLevelSectorManager_StreamedLevelSectorManager_00585700(StreamedLevelSectorManager* self)
{
    StreamedLevelSectorCore_StreamedLevelSectorCore_00585680(self);
    self->entityGroups = nullptr;
    self->currentSector = 0;
    self->sectorToSlot = nullptr;
    self->slots = nullptr;
    self->texDictManager = nullptr;
    self->globalTexDict = nullptr;
    self->vtable = (void**)vt_StreamedLevelSectorManager_0066854C;
    self->streamIndex = -1;
    return self;
}

// @fn 0x00585BF0 eax(ecx,s0)
extern "C" word_t StreamedLevelSectorManager_GetSectorInfo_00585BF0(StreamedLevelSectorManager* self, word_t a1)
{
    return (a1 * 0x118) + ((word_t)self->sectorInfo);
}

// @fn 0x00586110 void(ecx,s0,s1)
extern "C" void StreamedAnimation_RequestLoad_00586110(Neo_StreamedAnimation* self, uint8_t* a1, word_t a2)
{
    self->directoryEntry = (void*)a1;
    word_t v1 = AT(word_t, a1, 0x0);
    uint8_t* v3 = AT(uint8_t*, g_DataStreamManager_0078946C, 0);
    self->dataSize = (int32_t)(AT(word_t, a1, 0x4));
    uint8_t* v4 = AT(uint8_t*, a1, 0x4);
    self->requestId = (int32_t)(DataStreamManager_QueueUrgentRead_00584C90(v3, v1, ((word_t)(v4 + 0x7FF) & 0xFFFFF800), a2, (word_t)&StreamedAnimation_LoadedCallback_005860F0, self, 0));
    self->isActive = 1;
    self->isFinished = 0;
    DataStreamManager_Update_00584A10(v3);
}

// @fn 0x005861D0 void(ecx)
extern "C" void Sub_005861D0(Neo_StreamedAnimationManager* self)
{
    self->vtable = (void**)vt_Neo_StreamedAnimationManager_00668568;
    Sub_00586020(((uint8_t*)self + 0x4));
}
