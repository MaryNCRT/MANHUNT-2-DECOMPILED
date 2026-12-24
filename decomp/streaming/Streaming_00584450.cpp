// Disc streaming: the CRI file stream, the request queue and manager that feed it, and the
// level sectors (textures and two worlds) that are loaded through it.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/DataStreamManager.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/MaterialMapper.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SectorEntity_t.h"
#include "mh2/classes/SectorInfo_t.h"
#include "mh2/classes/SortedArray_t.h"
#include "mh2/classes/StreamRequestQueue_t.h"
#include "mh2/classes/StreamRequest_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/StreamedLevelSectorManager.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/World_t.h"
#include "mh2/classes/neo_CriDataStream.h"

namespace {

// ISectorReadable's virtual functions, by vtable offset.
enum SectorReadableSlot {
    kDelete = 0x0,          // (int deleteFlag)
    kRead = 0x4,            // (void* dest, int numSectors)
    kSeek = 0x8,            // (int sector)
    kIsDone = 0xC,          // (int* status)
    kWaitUntilDone = 0x10,  // (int* status)
};

const int kNumStreams = 4;
const int kSectorShift = 11;  // 2048 bytes

// One entry of the table at the start of a sector's texture data.
struct TexDictHeader {
    int32_t size;
    uint32_t key;  // tells the dictionaries apart
};

}  // namespace

extern "C" {
extern uint8_t vt_neo_CriDataStream_00668524[];
extern uint8_t vt_DataStreamManager_0066852C[];
extern uint8_t vt_StreamedLevelSector_00668538[];

extern StreamedLevelSectorManager* g_SectorManager_00789464;
extern uint8_t g_IsLevelStreamed_00789461;  // (?)
extern StreamedLevelSector* g_LoadingSector_0076DCE0;
extern Camera_t* g_Camera_00789488;
extern int32_t g_GameTimeMs_006ECE6C;
extern int32_t g_SectorEntityTimeoutMs_006B33A4;
extern PtrList_t g_StaticEntities_007575EC;
extern PtrList_t g_DynamicEntities_00757624;
extern PtrList_t g_Collectables_00758640;

word_t Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
void String_t_Dtor_005FDB40(String_t* self);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
void* CreateSimpleSectorReadable_007D8920(const char* path);

uint16_t SortedArray_t_GetCount_00415560(SortedArray_t* self);
void SearchQueue_t_AdvanceTail_004157B0(StreamRequestQueue_t* self);
void SearchQueue_t_AdvanceHead_00415790(StreamRequestQueue_t* self);
void* cAI_NodeQueue_t_Constructor_00428480(StreamRequestQueue_t* self);
void cAI_NodeQueue_t_Destructor_0045E440(StreamRequestQueue_t* self);
void StreamRequestQueue_t_Init_00584870(StreamRequestQueue_t* self, word_t capacity);
void* CriDataStream_CriDataStream_00584420(neo_CriDataStream* self);

void* MaterialMapper_Construct_005D11D0(MaterialMapper* self);
void MaterialMapper_Destruct_005D12F0(MaterialMapper* self);
void MaterialMapper_FreeTable_005D11F0(MaterialMapper* self);
void MaterialMapper_Build_005D1360(MaterialMapper* self);
void CCharacter_ClearGroundContact_004F62E0(CCharacter* self);
void CEntity_RemoveFromSector_004E7900(CEntity* self, StreamedLevelSector* sector, bool removeFromGrid);
word_t ReturnZero_004E08D0();
void* StreamedTexDictManager_t_GetOrLoad_00586730(StreamedTexDictManager_t* self, word_t key, int32_t size,
                                                  const uint8_t* data);
void StreamedTexDict_t_Release_00586660(void* self);
word_t StreamedLevelSectorManager_GetSectorInfo_00585BF0(StreamedLevelSectorManager* self, word_t index);
void StreamedLevelSectorManager_SetSectorEntityState_00585850(StreamedLevelSectorManager* self, int32_t sector,
                                                              int32_t state);
void StreamedLevelSector_LoadFirstWorld_00584F70(StreamedLevelSector* self, word_t data);
void StreamedLevelSector_AssignEntity_00585230(StreamedLevelSector* self, CEntity* entity);
void StreamedLevelSector_AssignAllEntities_00585360(StreamedLevelSector* self);
void* Matrix_t_operatorAssign_004ADEE0(void* self, uint8_t* other);
void Frame_t_MarkDirty_005C0820(Frame_t* self);
void World_t_ForAllMaterials_005CC5F0(World_t* self, void* callback, void* context);
void World_t_Free_005CF230(World_t* world);
void Sub_005CC210();  // material callback
float SqDistPointToBox_0057FF30(const float* point, const float* box);
uint8_t ReturnFalse_00585040(word_t);
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, uint8_t* start, uint8_t* end);
bool Line_ForAllWorldTriangles_0060ED90(World_t* world, void* sector, ColLine_t* line, void* callback, void* context);
void StreamedLevelSector_PointHitCallback_00585050();  // triangle callback: sets the byte it is given and stops
}
// @abi 0x005FDB40 void(ecx)
// @abi 0x007D8920 eax(s0)
// @abi 0x004157B0 void(ecx)
// @abi 0x00415790 void(ecx)
// @abi 0x00428480 eax(ecx)
// @abi 0x0045E440 void(ecx)
// @abi 0x005D11F0 void(ecx)
// @abi 0x005D1360 void(ecx)
// @abi 0x004E7900 void(ecx,s0,s1:b)
// @abi 0x00586730 eax(ecx,s0,s1,s2)
// @abi 0x00586660 void(ecx)
// @abi 0x00585850 void(ecx,s0,s1)
// @abi 0x00585230 void(ecx,s0)
// @abi 0x005CC5F0 void(ecx,s0,s1)
// @abi 0x005CF230 void(s0)
// @abi 0x0057FF30 st0(s0,s1)
// @abi 0x0060ED90 al(s0,s1,s2,s3,s4)

// Fields the headers do not have yet.
static String_t* StreamFileName(neo_CriDataStream* stream) { return &AT(String_t, stream, 0x10); }
static MaterialMapper* SectorMapper(StreamedLevelSector* sector) { return &AT(MaterialMapper, sector, 0x28); }

// ---- CriDataStream ----

// Deletes the file object.
// @fn 0x00584450 void(ecx)
extern "C" void CriDataStream_Close_00584450(neo_CriDataStream* self)
{
    void* file = self->criFile;
    if (file != nullptr) {
        CallThis<void>(VFUNC(file, kDelete), file, (int32_t)1);
        self->isBusy = false;
        self->criFile = nullptr;
    }
}

// Starts reading sectors, seeking first when the read does not follow on from the last one.
// Returns nothing: DataStreamManager_Update only does "xor al, al" on what is left in eax.
// @fn 0x00584470 void(ecx,s0,s1,s2)
extern "C" void CriDataStream_StartRead_00584470(neo_CriDataStream* self, int32_t sector, int32_t numSectors, void* dest)
{
    if (self->criFile == nullptr) {
        return;
    }
    if (sector != self->currentSector) {
        CallThis<void>(VFUNC(self->criFile, kSeek), self->criFile, sector);
        int32_t status = sector;  // the original reuses the argument's stack slot
        CallThis<void>(VFUNC(self->criFile, kWaitUntilDone), self->criFile, &status);
    }
    CallThis<void>(VFUNC(self->criFile, kRead), self->criFile, dest, numSectors);
    self->currentSector = sector + numSectors;
    self->isBusy = true;
}

// Waits for the read in progress, if any.
// @fn 0x005844C0 void(ecx)
extern "C" void CriDataStream_Stop_005844C0(neo_CriDataStream* self)
{
    if (self->criFile != nullptr && self->isBusy) {
        int32_t status;
        CallThis<void>(VFUNC(self->criFile, kWaitUntilDone), self->criFile, &status);
        self->isBusy = false;
    }
}

// Returns nothing, as above.
// @fn 0x005844F0 void(ecx)
extern "C" void CriDataStream_ClearBusy_005844F0(neo_CriDataStream* self)
{
    self->isBusy = false;
}

// True when a read was started and has finished; false when there is none.
// @fn 0x00584500 al(ecx)
extern "C" uint8_t CriDataStream_IsReadDone_00584500(neo_CriDataStream* self)
{
    if (self->criFile == nullptr || !self->isBusy) {
        return 0;
    }
    int32_t status;
    return CallThis<uint8_t>(VFUNC(self->criFile, kIsDone), self->criFile, &status);
}

// Destructor.
// @fn 0x00584530 void(ecx)
extern "C" void CriDataStream_Dtor_00584530(neo_CriDataStream* self)
{
    self->vtable = (void**)vt_neo_CriDataStream_00668524;
    if (self->criFile != nullptr) {
        CriDataStream_Close_00584450(self);
    }
    String_t_Dtor_005FDB40(StreamFileName(self));
}

// Opens a file by name, closing the previous one. The original uses the new object before it
// checks that it was created.
// @fn 0x00584550 al(ecx,s0)
extern "C" bool CriDataStream_Open_00584550(neo_CriDataStream* self, const char* name)
{
    if (self->criFile != nullptr) {
        CriDataStream_Close_00584450(self);
    }
    char path[256];
    sprintf(path, "%s", name);
    void* file = CreateSimpleSectorReadable_007D8920(path);
    self->criFile = file;
    self->currentSector = 0;
    int32_t status;
    CallThis<void>(VFUNC(file, kWaitUntilDone), file, &status);
    self->currentSector = 0;
    if (self->criFile == nullptr) {
        return false;
    }
    CStrId_t_SetString_005FDD60(StreamFileName(self), name);
    return true;
}

// @fn 0x005845F0 eax(ecx,s0:b)
extern "C" void* CriDataStream_ScalarDeletingDtor_005845F0(neo_CriDataStream* self, uint8_t flags)
{
    CriDataStream_Dtor_00584530(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- StreamRequestQueue_t: a ring of requests ----

// Puts a request at the head of the queue; 0 when full.
// @fn 0x00584700 eax(ecx,s0:9)
extern "C" int32_t StreamRequestQueue_t_PushFront_00584700(StreamRequestQueue_t* self, StreamRequest_t request)
{
    if (self->count == self->capacity) {
        return 0;
    }
    if (self->readIndex == 0) {
        self->readIndex = (uint16_t)(self->capacity - 1);
    } else {
        self->readIndex = (uint16_t)(self->readIndex - 1);
    }
    self->items[self->readIndex] = request;
    self->count++;
    return 1;
}

// The request `index` places from the head.
// @fn 0x00584760 eax(ecx,s0:w)
extern "C" StreamRequest_t* StreamRequestQueue_t_GetAt_00584760(StreamRequestQueue_t* self, uint16_t index)
{
    return &self->items[(uint16_t)((self->readIndex + index) % self->capacity)];
}

// @fn 0x005847B0 void(ecx,s0:w)
extern "C" void StreamRequestQueue_t_AllocItems_005847B0(StreamRequestQueue_t* self, uint16_t count)
{
    if (self->items == nullptr) {
        self->items = (StreamRequest_t*)Mem_Alloc_00580ED0(count * sizeof(StreamRequest_t));
    }
}

// Puts a request at the end of the queue; 0 when full.
// @fn 0x005848A0 eax(ecx,s0:9)
extern "C" int32_t StreamRequestQueue_t_PushBack_005848A0(StreamRequestQueue_t* self, StreamRequest_t request)
{
    if (self->count == self->capacity) {
        return 0;
    }
    self->items[self->writeIndex] = request;
    SearchQueue_t_AdvanceTail_004157B0(self);
    self->count++;
    return 1;
}

// Takes the request at the head of the queue; 0 when empty.
// @fn 0x005848F0 eax(ecx,s0)
extern "C" int32_t StreamRequestQueue_t_PopFront_005848F0(StreamRequestQueue_t* self, StreamRequest_t* out)
{
    if (self->count == 0) {
        return 0;
    }
    StreamRequest_t request = self->items[self->readIndex];
    SearchQueue_t_AdvanceHead_00415790(self);
    self->count--;
    *out = request;
    return 1;
}

// ---- DataStreamManager ----

// Allocates the shared read buffer, aligned to 64 bytes.
// @fn 0x00584610 void(ecx)
extern "C" void DataStreamManager_AllocBuffer_00584610(DataStreamManager* self)
{
    if (self->requiredBufferSize > 0) {
        word_t memory = Mem_Alloc_00580ED0((word_t)(self->requiredBufferSize + 63));
        self->bufferAlloc = (void*)memory;
        self->buffer = (void*)((memory + 63) & ~(word_t)63);
        self->bufferSize = self->requiredBufferSize;
    }
}

// Makes sure the read buffer will hold `size` bytes, rounded up to whole sectors.
// @fn 0x00584650 void(ecx,s0)
extern "C" void DataStreamManager_RequireBufferSize_00584650(DataStreamManager* self, int32_t size)
{
    int32_t rounded = (int32_t)(((uint32_t)size + 0x7FF) & 0xFFFFF800);
    int32_t current = self->requiredBufferSize;
    self->requiredBufferSize = rounded > current ? rounded : current;
}

// Opens a file on the first free stream and returns the stream's index, or -1.
// @fn 0x00584680 eax(ecx,s0)
extern "C" int32_t DataStreamManager_OpenStream_00584680(DataStreamManager* self, const char* name)
{
    for (int32_t i = 0; i < kNumStreams; i++) {
        if (!self->streamInUse[i]) {
            bool opened = CriDataStream_Open_00584550(&self->streams[i], name);
            self->streamInUse[i] = opened;
            return opened ? i : -1;
        }
    }
    return -1;
}

// @fn 0x005846D0 void(ecx,s0)
extern "C" void DataStreamManager_CloseStream_005846D0(DataStreamManager* self, int32_t streamIndex)
{
    CriDataStream_Close_00584450(&self->streams[streamIndex]);
    self->streamInUse[streamIndex] = false;
    self->nextRequestId[streamIndex] = 0;
}

// Cancels a request: waits for it when it is being read now, else marks it in the queue.
// @fn 0x005847E0 void(ecx,s0,s1)
extern "C" void DataStreamManager_CancelRequests_005847E0(DataStreamManager* self, int32_t requestId, int32_t streamIndex)
{
    if (self->streamInUse[streamIndex] && self->streams[streamIndex].isBusy && self->currentRequest.id == requestId) {
        CriDataStream_Stop_005844C0(&self->streams[streamIndex]);
        return;
    }
    // The count is read by a getter shared with SortedArray_t (same offset).
    SortedArray_t* counted = (SortedArray_t*)&self->queue;
    for (int32_t i = 0; i < (int32_t)SortedArray_t_GetCount_00415560(counted); i++) {
        StreamRequest_t* request = StreamRequestQueue_t_GetAt_00584760(&self->queue, (uint16_t)i);
        if ((uint8_t)request->streamIndex == streamIndex && request->id == requestId) {
            request->isCancelled = true;
        }
    }
}

// Destructor.
// @fn 0x00584950 void(ecx)
extern "C" void DataStreamManager_Dtor_00584950(DataStreamManager* self)
{
    self->vtable = (void**)vt_DataStreamManager_0066852C;
    for (int32_t i = 0; i < kNumStreams; i++) {
        if (self->streamInUse[i]) {
            DataStreamManager_CloseStream_005846D0(self, i);
        }
    }
    cAI_NodeQueue_t_Destructor_0045E440(&self->queue);
    Mem_Free_00580EF0(self->bufferAlloc);
    self->bufferAlloc = nullptr;
    self->buffer = nullptr;
    for (int32_t i = kNumStreams - 1; i >= 0; i--) {
        CriDataStream_Dtor_00584530(&self->streams[i]);
    }
}

// @fn 0x005849D0 void(ecx,s0)
extern "C" void DataStreamManager_Init_005849D0(DataStreamManager* self, word_t queueCapacity)
{
    StreamRequestQueue_t_Init_00584870(&self->queue, queueCapacity);
    for (int32_t i = 0; i < kNumStreams; i++) {
        self->streamInUse[i] = false;
        self->nextRequestId[i] = 0;
    }
}

// Queues a read of `size` bytes at `offset` (both cut down to whole sectors) and returns the
// request's id, or -1. Without a destination the shared buffer is used.
// @fn 0x00584BC0 eax(ecx,s0,s1,s2,s3,s4,s5,s6:b)
extern "C" int32_t DataStreamManager_QueueRead_00584BC0(DataStreamManager* self, uint32_t offset, uint32_t size,
                                                        int32_t streamIndex, void* callback, void* callbackArg,
                                                        void* dest, bool atFront)
{
    if (!self->streamInUse[streamIndex]) {
        return -1;
    }
    if (dest == nullptr) {
        dest = self->buffer;
    }
    int32_t id = self->nextRequestId[streamIndex];
    self->nextRequestId[streamIndex] = id + 1;

    StreamRequest_t request;
    request.id = id;
    request.startSector = offset >> kSectorShift;
    request.numSectors = size >> kSectorShift;
    request.destStart = dest;
    request.dest = dest;
    request.callback = callback;
    request.callbackArg = callbackArg;
    request.streamIndex = (int8_t)streamIndex;
    request.isCancelled = false;
    request.startTime = 0;

    int32_t queued = atFront ? StreamRequestQueue_t_PushFront_00584700(&self->queue, request)
                             : StreamRequestQueue_t_PushBack_005848A0(&self->queue, request);
    return queued != 0 ? id : -1;
}

// Queues a read ahead of everything else. A read in progress is stopped and queued again, so
// that it carries on after the urgent one.
// @fn 0x00584C90 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t DataStreamManager_QueueUrgentRead_00584C90(DataStreamManager* self, uint32_t offset, uint32_t size,
                                                              int32_t streamIndex, void* callback, void* callbackArg,
                                                              void* dest)
{
    for (int32_t i = 0; i < kNumStreams; i++) {
        neo_CriDataStream* stream = &self->streams[i];
        if (self->streamInUse[i] && stream->isBusy && !CriDataStream_IsReadDone_00584500(stream)) {
            CriDataStream_Stop_005844C0(stream);
            StreamRequestQueue_t_PushFront_00584700(&self->queue, self->currentRequest);
        }
    }
    return DataStreamManager_QueueRead_00584BC0(self, offset, size, streamIndex, callback, callbackArg, dest, true);
}

// @fn 0x00584D20 eax(ecx,s0:b)
extern "C" void* DataStreamManager_ScalarDeletingDtor_00584D20(DataStreamManager* self, uint8_t flags)
{
    DataStreamManager_Dtor_00584950(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Constructor: room for 256 requests.
// @fn 0x00584D40 eax(ecx)
extern "C" void* DataStreamManager_DataStreamManager_00584D40(DataStreamManager* self)
{
    self->vtable = (void**)vt_DataStreamManager_0066852C;
    cAI_NodeQueue_t_Constructor_00428480(&self->queue);
    for (int32_t i = 0; i < kNumStreams; i++) {
        CriDataStream_CriDataStream_00584420(&self->streams[i]);
    }
    self->bufferAlloc = nullptr;
    self->buffer = nullptr;
    self->bufferSize = 0;
    self->requiredBufferSize = 0;
    DataStreamManager_Init_005849D0(self, 256);
    return self;
}

// ---- Level sectors ----

// Starts the timeout of an active entity.
// @fn 0x00584DC0 void(ecx)
extern "C" void SectorEntity_t_StartTimeout_00584DC0(SectorEntity_t* self)
{
    if (self->isActive) {
        self->timeoutTime = g_GameTimeMs_006ECE6C + g_SectorEntityTimeoutMs_006B33A4;
    }
}

// Constructor.
// @fn 0x00584DE0 eax(ecx)
extern "C" void* StreamedLevelSector_StreamedLevelSector_00584DE0(StreamedLevelSector* self)
{
    self->vtable = (void**)vt_StreamedLevelSector_00668538;
    self->sectorIndex = -1;
    self->requestIds[0] = -1;
    self->requestIds[1] = -1;
    self->requestIds[2] = -1;
    AT(void*, self, 0x14) = nullptr;
    AT(int32_t, self, 0x18) = 0;
    self->firstWorld = nullptr;
    self->secondWorld = nullptr;
    self->state = 0;
    MaterialMapper_Construct_005D11D0(SectorMapper(self));
    self->startEntityTimeout = false;
    self->numTexDicts = 0;
    for (int32_t i = 0; i < 96; i++) {
        self->texDicts[i] = nullptr;
    }
    return self;
}

// Takes an entity out of this sector, and characters off its ground.
// @fn 0x00584E30 void(ecx,s0)
extern "C" void StreamedLevelSector_DetachEntity_00584E30(StreamedLevelSector* self, CEntity* entity)
{
    // 1F4: the sector a character stands on
    if ((entity->classFlags & 3) == 3 && AT(StreamedLevelSector*, entity, 0x1F4) == self) {
        CCharacter_ClearGroundContact_004F62E0((CCharacter*)entity);
    }
    if (entity->sectorId == self->sectorIndex) {
        CEntity_RemoveFromSector_004E7900(entity, self, true);
    }
}

// Reads a world from memory. The stream functions it uses (open, find chunk, read, close) are all
// the same stub in this version, so it always returns null. The original also passes them
// arguments, which the stub does not read: (1, 0, {size, data}), (stream, 1, 0, 0), (stream) and
// (stream, {size, data}).
// @fn 0x00584EB0 eax(s0,s1)
extern "C" World_t* ReadWorldFromMemory_00584EB0(void* /*data*/, uint32_t /*size*/)
{
    World_t* world = nullptr;
    word_t stream = ReturnZero_004E08D0();  // open
    if (stream != 0) {
        if (ReturnZero_004E08D0() != 0) {  // find chunk
            world = (World_t*)ReturnZero_004E08D0();  // read
        }
        ReturnZero_004E08D0();  // close
    }
    return world;
}

// Loads the texture dictionaries: a count, a size and key for each, then their data.
// @fn 0x00584F10 void(ecx,s0)
extern "C" void StreamedLevelSector_LoadTextures_00584F10(StreamedLevelSector* self, const int32_t* data)
{
    StreamedTexDictManager_t* texDicts = g_SectorManager_00789464->texDictManager;
    int32_t count = data[0];
    const TexDictHeader* headers = (const TexDictHeader*)(data + 1);
    const uint8_t* texData = (const uint8_t*)(headers + count);
    for (int32_t i = 0; i < count; i++) {
        int32_t size = headers[i].size;
        void* texDict = StreamedTexDictManager_t_GetOrLoad_00586730(texDicts, headers[i].key, size, texData);
        self->texDicts[self->numTexDicts] = texDict;
        self->numTexDicts++;
        texData += size;
    }
}

// @fn 0x00584FC0 al(ecx,s0,s1)
extern "C" bool StreamedLevelSector_OnTexturesLoaded_00584FC0(StreamedLevelSector* self, word_t, const int32_t* data)
{
    if (self->state == 1) {
        self->state = 2;
        StreamedLevelSector_LoadTextures_00584F10(self, data);
    }
    return true;
}

// @fn 0x00584FE0 al(ecx,s0,s1)
extern "C" bool StreamedLevelSector_OnFirstWorldLoaded_00584FE0(StreamedLevelSector* self, word_t, word_t data)
{
    if (self->state == 2) {
        self->state = 3;
        StreamedLevelSector_LoadFirstWorld_00584F70(self, data);
    }
    return true;
}

// Whether a sphere (centre, then radius at 10) touches the first world's bounding box.
// @fn 0x00585060 eax(ecx,s0)
extern "C" int32_t StreamedLevelSector_IntersectsSphere_00585060(StreamedLevelSector* self, const float* sphere)
{
    World_t* world = (World_t*)self->firstWorld;
    float distanceSquared = SqDistPointToBox_0057FF30(sphere, world->boxMin);
    float radius = sphere[4];
    float radiusSquared = radius * radius;
    return radiusSquared >= distanceSquared ? 1 : 0;
}

// Reads the second world; its data starts with a flag. Then the material mapper is
// built for the first world.
// @fn 0x005850E0 void(ecx,s0)
extern "C" void StreamedLevelSector_LoadSecondWorld_005850E0(StreamedLevelSector* self, int32_t* data)
{
    int32_t setMaterials = data[0];
    SectorInfo_t* info = (SectorInfo_t*)StreamedLevelSectorManager_GetSectorInfo_00585BF0(
        g_SectorManager_00789464, (word_t)self->sectorIndex);
    uint32_t size = info->secondWorldSize;
    self->secondWorld = nullptr;
    g_LoadingSector_0076DCE0 = self;
    World_t* world = ReadWorldFromMemory_00584EB0(data + 1, size);
    self->secondWorld = world;
    if (setMaterials == 0) {
        // Copies the camera frame's matrix out and back, which only marks it as changed.
        Frame_t* frame = (Frame_t*)g_Camera_00789488->frame;
        Matrix saved;
        Matrix_t_operatorAssign_004ADEE0(&saved, (uint8_t*)&frame->local);
        Matrix_t_operatorAssign_004ADEE0(&frame->local, (uint8_t*)&saved);
        Frame_t_MarkDirty_005C0820(frame);
    } else {
        World_t_ForAllMaterials_005CC5F0(world, (void*)&Sub_005CC210, nullptr);
    }
    SectorMapper(self)->world = (World_t*)self->firstWorld;
    MaterialMapper_Build_005D1360(SectorMapper(self));
}

// Whether the point is above the sector's world: tests a vertical line from the point to
// the bottom of the world. The quick test before it always says no in this version, so the
// result is always false.
// @fn 0x00585210 al(ecx,s0)
extern "C" uint8_t StreamedLevelSector_ContainsPoint_00585210(StreamedLevelSector* self, const Vec3* point)
{
    if (ReturnFalse_00585040((word_t)point) == 0) {
        return 0;
    }
    World_t* world = (World_t*)self->firstWorld;
    Vec4 start = {point->x, point->y, point->z, 0.0f};
    Vec4 end = {point->x, (float)((double)world->boxMin[1] - (double)0.1f), point->z, 0.0f};
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, (uint8_t*)&start, (uint8_t*)&end);
    uint8_t hit = 0;
    Line_ForAllWorldTriangles_0060ED90((World_t*)self->firstWorld, self, &line, (void*)&StreamedLevelSector_PointHitCallback_00585050, &hit);
    return hit;
}

// Gives this sector the entities of a list that have none and stand in it.
// @fn 0x00585330 void(ecx,s0)
extern "C" void StreamedLevelSector_AssignEntitiesInList_00585330(StreamedLevelSector* self, PtrList_t* list)
{
    for (PtrListNode_t* node = list->head; node != nullptr; node = node->next) {
        CEntity* entity = (CEntity*)node->data;
        if (entity->sectorId == -1) {
            StreamedLevelSector_AssignEntity_00585230(self, entity);
        }
    }
}

// @fn 0x00585390 void(ecx,s0)
extern "C" void StreamedLevelSector_DetachEntitiesInList_00585390(StreamedLevelSector* self, PtrList_t* list)
{
    for (PtrListNode_t* node = list->head; node != nullptr; node = node->next) {
        StreamedLevelSector_DetachEntity_00584E30(self, (CEntity*)node->data);
    }
}

// @fn 0x005853C0 void(ecx)
extern "C" void StreamedLevelSector_DetachAllEntities_005853C0(StreamedLevelSector* self)
{
    StreamedLevelSector_DetachEntitiesInList_00585390(self, &g_StaticEntities_007575EC);
    StreamedLevelSector_DetachEntitiesInList_00585390(self, &g_DynamicEntities_00757624);
    StreamedLevelSector_DetachEntitiesInList_00585390(self, &g_Collectables_00758640);
}

// Lets go of the sector's entities, worlds and textures.
// @fn 0x00585400 void(ecx)
extern "C" void StreamedLevelSector_Unload_00585400(StreamedLevelSector* self)
{
    StreamedLevelSector_DetachAllEntities_005853C0(self);
    MaterialMapper_FreeTable_005D11F0(SectorMapper(self));
    if (self->secondWorld != nullptr) {
        if (self->secondWorld != self->firstWorld) {
            World_t_Free_005CF230((World_t*)self->secondWorld);
        }
        self->secondWorld = nullptr;
    }
    if (self->firstWorld != nullptr) {
        World_t_Free_005CF230((World_t*)self->firstWorld);
        self->firstWorld = nullptr;
    }
    for (int32_t i = 0; i < self->numTexDicts; i++) {
        StreamedTexDict_t_Release_00586660(self->texDicts[i]);
        self->texDicts[i] = nullptr;
    }
    self->numTexDicts = 0;
}

// The last part has arrived: the sector is ready and takes its entities.
// @fn 0x00585450 al(ecx,s0,s1)
extern "C" bool StreamedLevelSector_OnSecondWorldLoaded_00585450(StreamedLevelSector* self, word_t, int32_t* data)
{
    if (self->state == 3) {
        self->state = 4;
        StreamedLevelSector_LoadSecondWorld_005850E0(self, data);
        StreamedLevelSector_AssignAllEntities_00585360(self);
        if (self->startEntityTimeout) {
            StreamedLevelSectorManager_SetSectorEntityState_00585850(g_SectorManager_00789464,
                                                                     self->sectorIndex, 1);
        }
        self->startEntityTimeout = false;
    }
    return true;
}

// Destructor.
// @fn 0x00585640 void(ecx)
extern "C" void StreamedLevelSector_Dtor_00585640(StreamedLevelSector* self)
{
    self->vtable = (void**)vt_StreamedLevelSector_00668538;
    if (g_IsLevelStreamed_00789461) {
        StreamedLevelSector_Unload_00585400(self);
    }
    if (AT(void*, self, 0x14) != nullptr) {
        Mem_Free_00580EF0(AT(void*, self, 0x14));
        AT(void*, self, 0x14) = nullptr;
    }
    MaterialMapper_Destruct_005D12F0(SectorMapper(self));
}
