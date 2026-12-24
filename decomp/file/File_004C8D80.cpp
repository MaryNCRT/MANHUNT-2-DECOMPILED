// Files: opening, the sector reader that streams through FMOD's "disk busy" flag, the
// buffered streams, and the string readers of CIniFileHandler.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CompressedMemoryStream.h"
#include "mh2/classes/ISectorReadable.h"
#include "mh2/classes/MemoryBufferedStream.h"
#include "mh2/classes/SimpleSectorReadable.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/WindowsBufferedStream.h"

// What the SectorFile functions work on: a handle that holds the open stream.
struct SectorFile {
    BufferedStream* stream;
};

// Called when a read ends, with the number of bytes read.
typedef void (*SectorReadCallback)(int32_t bytesRead, SectorFile* file);

extern "C" {
// C library, not in mh2/crt.h yet
void* fopen(const char* path, const char* mode);
int fclose(void* file);

void FMOD_File_SetDiskBusy_006158AE(int32_t busy);

Heap_t* GetHeap_00580E30();
void* Heap_t_Alloc_00580C30(Heap_t* self, uint32_t size);
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
void* Mem_Alloc_00580ED0(size_t size);
void Mem_Free_00580EF0(void* memory);

String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);

word_t SimpleSectorReadable_Close_Part_007D8F20(SectorFile** file);
void SimpleSectorReadable_SetReadResult_004CFFF0(SimpleSectorReadable* self, int32_t bytesRead);
void SimpleSectorReadable_Open_007D8760(SimpleSectorReadable* self, const char* path);

BufferedStream* File_Open_0053BD00(const char* path);
void CIniFileHandler_TerminateBuffer_0053AF80(CIniFileHandler* self);
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, String_t* string);
void CIniFileHandler_SkipBlanks_0053B9B0(CIniFileHandler* self);
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);
void CIniFileHandler_ReadFloatPair3_0053B970(CIniFileHandler* self, float* first, float* second, float* third);
void CompressedMemoryStream_Dtor_0053CB40(CompressedMemoryStream* self);

// Defined below
BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);
void SimpleSectorReadable_Close_007D8670(SimpleSectorReadable* self);
void SimpleSectorReadable_Destructor_004AB6B0(SimpleSectorReadable* self);

extern uint8_t vt_ISectorReadable_0065B704[];
extern uint8_t vt_SimpleSectorReadable_0065B71C[];
extern uint8_t vt_BufferedStream_00661CFC[];
extern uint8_t vt_MemoryBufferedStream_00661D1C[];
extern uint8_t vt_WindowsBufferedStream_00661E48[];

// The open sector readers and, at the same index, the file of each.
extern SimpleSectorReadable* g_SectorReaders_00704ED8[32];
extern SectorFile* g_SectorReaderFiles_00704E58[32];
extern bool g_DiskBusy_00704F58;  // FMOD has been told to keep off the disk
}
// @abi 0x00580C30 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x007D8760 void(ecx,s0)
// @abi 0x0053BD00 eax(s0)

enum { kMaxSectorReaders = 32, kSectorShift = 11 };

// SimpleSectorReadable::state
enum { kReadNone = -2, kReadError = -1, kReadBusy = 0, kReadDone = 1 };

// Slots of the stream vtables
static inline int32_t StreamGetSize(BufferedStream* stream)
{
    return CallThis<int32_t>(VFUNC(stream, 0x08), stream);
}

static inline int32_t StreamRead(BufferedStream* stream, void* buffer, int32_t size)
{
    return CallThis<int32_t>(VFUNC(stream, 0x0C), stream, buffer, size);
}

static inline void StreamSeek(BufferedStream* stream, uint32_t position)
{
    CallThis<void>(VFUNC(stream, 0x14), stream, position);
}

static inline void StreamClose(BufferedStream* stream)
{
    CallThis<void>(VFUNC(stream, 0x18), stream);
}

static inline const char* CurrentToken(const CIniFileHandler* self)
{
    return self->line + self->tokenPosition;
}

static inline bool IsBlank(char c)
{
    return c == ' ' || c == '\t';
}

static inline void SkipBlanks(CIniFileHandler* self)
{
    while (IsBlank(*CurrentToken(self))) {
        self->tokenPosition++;
    }
}

// Moves past leading blanks and the word after them, to the blank that ends the word.
// Like the original it does not stop at the end of the line.
static inline void SkipWord(CIniFileHandler* self)
{
    SkipBlanks(self);
    while (!IsBlank(*CurrentToken(self))) {
        self->tokenPosition++;
    }
}

// Tells whether the file can be opened.
// @fn 0x004C8D80 al(s0)
extern "C" bool CanOpenFile_004C8D80(const char* path)
{
    BufferedStream* stream = RawFile_Open_0053BCC0(path, 1);
    if (stream == nullptr) {
        return false;
    }
    StreamClose(stream);
    return true;
}

// @fn 0x004CFE90 eax(ecx,s0:b)
extern "C" ISectorReadable* ISectorReadable_DeletingDtor_004CFE90(ISectorReadable* self, uint8_t flags)
{
    self->vtable = (void**)vt_ISectorReadable_0065B704;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x004CFED0 al(s0)
extern "C" bool SectorFile_Close_004CFED0(SectorFile* file)
{
    StreamClose(file->stream);
    return true;
}

// Reads from a position in the file, then reports the result to the callback. Despite the
// name the read is finished when this returns. False if nothing was read.
// @fn 0x004CFEE0 al(s0,s1,s2,s3,s4)
extern "C" bool SectorFile_ReadAsync_004CFEE0(SectorFile* file, void* buffer, uint32_t size, uint32_t position,
    SectorReadCallback callback)
{
    StreamSeek(file->stream, position);
    int32_t bytesRead = StreamRead(file->stream, buffer, (int32_t)size);
    CallC<void>((void*)callback, bytesRead, file);
    return bytesRead > 0;
}

// @fn 0x004CFF20 eax(s0)
extern "C" int32_t SectorFile_GetSize_004CFF20(SectorFile* file)
{
    return StreamGetSize(file->stream);
}

// Puts the reader in the first free slot; does nothing if all 32 are taken.
// @fn 0x004CFF30 void(s0)
extern "C" void RegisterReader_004CFF30(SimpleSectorReadable* reader)
{
    for (uint32_t i = 0; i < kMaxSectorReaders; i++) {
        if (g_SectorReaders_00704ED8[i] == nullptr && g_SectorReaderFiles_00704E58[i] == nullptr) {
            g_SectorReaders_00704ED8[i] = reader;
            g_SectorReaderFiles_00704E58[i] = (SectorFile*)reader->file;
            return;
        }
    }
}

// Takes the reader out of the table. If no read is in progress its file is closed and freed
// here; otherwise the file stays in the table.
// @fn 0x007D8670 void(s0)
extern "C" void SimpleSectorReadable_Close_007D8670(SimpleSectorReadable* self)
{
    for (uint32_t i = 0; i < kMaxSectorReaders; i++) {
        if (g_SectorReaders_00704ED8[i] != self) {
            continue;
        }
        g_SectorReaders_00704ED8[i] = nullptr;
        if (self->state != kReadBusy) {
            SectorFile** file = &g_SectorReaderFiles_00704E58[i];
            FMOD_File_SetDiskBusy_006158AE(1);
            g_DiskBusy_00704F58 = true;
            SectorFile_Close_004CFED0(*file);
            FMOD_File_SetDiskBusy_006158AE(0);
            SectorFile* memory = *file;
            g_DiskBusy_00704F58 = false;
            Heap_t_Free_00580D80(GetHeap_00580E30(), memory);
            SimpleSectorReadable_Close_Part_007D8F20(file);  // clears the slot
        }
        return;
    }
}

// If the last read is done, frees the disk for FMOD and gives the number of sectors read.
static inline bool FinishRead(SimpleSectorReadable* self, uint32_t* sectorsRead)
{
    volatile int32_t* state = &self->state;
    if (*state == kReadDone) {
        if (g_DiskBusy_00704F58) {
            FMOD_File_SetDiskBusy_006158AE(0);
        }
        g_DiskBusy_00704F58 = false;
        *sectorsRead = self->currentSector;
    }
    return *state == kReadDone;
}

// Tells whether the last read is done, without waiting.
// @fn 0x004D0030 al(ecx,s0)
extern "C" bool SimpleSectorReadable_PollRead_004D0030(SimpleSectorReadable* self, uint32_t* sectorsRead)
{
    return FinishRead(self, sectorsRead);
}

// Waits for the last read to end. True if it went well, or if nothing was read since Open (then
// sectorsRead is not set).
// @fn 0x004D0080 al(ecx,s0)
extern "C" bool SimpleSectorReadable_WaitRead_004D0080(SimpleSectorReadable* self, uint32_t* sectorsRead)
{
    volatile int32_t* state = &self->state;
    if (*state == kReadNone) {
        return true;
    }
    while (*state == kReadBusy) {
    }
    return FinishRead(self, sectorsRead);
}

// @fn 0x004AB6B0 void(ecx)
extern "C" void SimpleSectorReadable_Destructor_004AB6B0(SimpleSectorReadable* self)
{
    self->vtable = (void**)vt_SimpleSectorReadable_0065B71C;
    SimpleSectorReadable_Close_007D8670(self);
    self->vtable = (void**)vt_ISectorReadable_0065B704;
}

// Passes the result of a read on to the reader that owns the file.
// @fn 0x004D0190 void(s0,s1)
extern "C" void ReadCallback_004D0190(int32_t bytesRead, SectorFile* file)
{
    for (uint32_t i = 0; i < kMaxSectorReaders; i++) {
        SimpleSectorReadable* reader = g_SectorReaders_00704ED8[i];
        if (reader != nullptr && reader->file == file) {
            SimpleSectorReadable_SetReadResult_004CFFF0(reader, bytesRead);
            return;
        }
    }
}

// Reads the next sectors of the file. The last read is cut short at the end of the file,
// rounded up to 16 bytes.
// @fn 0x004D01D0 al(ecx,s0,s1)
extern "C" bool SimpleSectorReadable_ReadSectors_004D01D0(SimpleSectorReadable* self, void* buffer, uint32_t sectorCount)
{
    if (self->state == kReadBusy) {
        uint32_t sectorsRead;
        CallThis<bool>(VFUNC(self, 0x10), self, &sectorsRead);  // WaitRead
    }
    uint32_t bytesLeft = self->fileSize - self->position;
    uint32_t bytes = sectorCount << kSectorShift;
    uint32_t bytesToRead = bytes;
    self->state = kReadBusy;
    if (bytesLeft < bytes) {
        bytesToRead = (bytesLeft + 15) & ~15u;
    }
    FMOD_File_SetDiskBusy_006158AE(1);
    g_DiskBusy_00704F58 = true;
    if (!SectorFile_ReadAsync_004CFEE0((SectorFile*)self->file, buffer, bytesToRead, self->position,
            ReadCallback_004D0190)) {
        FMOD_File_SetDiskBusy_006158AE(0);
        g_DiskBusy_00704F58 = false;
        return false;
    }
    self->position += bytes;
    self->currentSector = sectorCount;
    return true;
}

// @fn 0x007D88F0 eax(ecx,s0)
extern "C" SimpleSectorReadable* SimpleSectorReadable_Constructor_007D88F0(SimpleSectorReadable* self, const char* path)
{
    self->vtable = (void**)vt_SimpleSectorReadable_0065B71C;
    SimpleSectorReadable_Open_007D8760(self, path);
    return self;
}

// @fn 0x004D0390 eax(ecx,s0:b)
extern "C" SimpleSectorReadable* SimpleSectorReadable_DeletingDtor_004D0390(SimpleSectorReadable* self, uint8_t flags)
{
    SimpleSectorReadable_Destructor_004AB6B0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x007D8920 eax(s0)
extern "C" SimpleSectorReadable* CreateSimpleSectorReadable_007D8920(const char* path)
{
    void* memory = Mem_Alloc_00580ED0(sizeof(SimpleSectorReadable));
    if (memory == nullptr) {
        return nullptr;
    }
    return SimpleSectorReadable_Constructor_007D88F0((SimpleSectorReadable*)memory, path);
}

// @fn 0x0053AB80 eax(ecx,s0:b)
extern "C" BufferedStream* BufferedStream_ScalarDeletingDtor_0053AB80(BufferedStream* self, uint8_t flags)
{
    self->vtable = (void**)vt_BufferedStream_00661CFC;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Turns every backslash of the path into a slash.
// @fn 0x0053ABA0 void(s0)
extern "C" void NormalizePathSlashes_0053ABA0(char* path)
{
    strchr(path, ':');  // the original looks for a drive letter and ignores the answer
    for (; *path != '\0'; path++) {
        if (*path == '\\') {
            *path = '/';
        }
    }
}

// @fn 0x0053AC50 al(ecx)
extern "C" bool MemoryBufferedStream_IsEOF_0053AC50(MemoryBufferedStream* self)
{
    return self->position >= self->size;
}

// Copies up to size bytes and returns how many there were.
// @fn 0x0053AC70 eax(ecx,s0,s1)
extern "C" int32_t MemoryBufferedStream_Read_0053AC70(MemoryBufferedStream* self, void* buffer, int32_t size)
{
    int32_t bytesLeft = (int32_t)(self->size - self->position);
    if (size > bytesLeft) {
        size = bytesLeft;
    }
    memcpy(buffer, (uint8_t*)self->data + self->position, (uint32_t)size);
    self->position += size;
    return size;
}

// Makes a stream that reads from memory. The data is not copied.
// @fn 0x0053ACC0 eax(s0,s1)
extern "C" MemoryBufferedStream* MemoryBufferedStream_Create_0053ACC0(void* data, uint32_t size)
{
    MemoryBufferedStream* stream = (MemoryBufferedStream*)Mem_Alloc_00580ED0(sizeof(MemoryBufferedStream));
    if (stream == nullptr) {
        return nullptr;
    }
    stream->vtable = (void**)vt_MemoryBufferedStream_00661D1C;
    stream->data = data;
    stream->size = size;
    stream->position = 0;
    return stream;
}

// Goes back to the start of the file.
// @fn 0x0053AF20 void(ecx)
extern "C" void CIniFileHandler_Rewind_0053AF20(CIniFileHandler* self)
{
    self->readPosition = 0;
    self->tokenPosition = 0;
    AT(int32_t, self, 0x124) = -1;
}

// Allocates the file buffer, aligned to 64 bytes, with room for a terminator.
// @fn 0x0053AF40 eax(ecx,s0)
extern "C" int32_t CIniFileHandler_AllocBuffer_0053AF40(CIniFileHandler* self, int32_t size)
{
    void* memory = Heap_t_Alloc_00580C30(GetHeap_00580E30(), (uint32_t)size + 0x41);
    self->allocation = memory;
    if (memory == nullptr) {
        return 0;
    }
    self->buffer = (char*)(((uintptr_t)memory + 0x3F) & ~(uintptr_t)0x3F);
    return 1;
}

// Frees the file buffer.
// @fn 0x0053AFA0 void(ecx)
extern "C" void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self)
{
    void* memory = self->allocation;
    if (memory != nullptr) {
        Heap_t_Free_00580D80(GetHeap_00580E30(), memory);
        self->allocation = nullptr;
    }
}

// Returns how many values sscanf read.
// @fn 0x0053B260 eax(ecx,s0)
extern "C" int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value)
{
    return sscanf(CurrentToken(self), "%f", value);
}

// Reads four numbers into the bytes of a colour. One that is missing is left to chance.
// @fn 0x0053B280 void(ecx,s0)
extern "C" void CIniFileHandler_ReadColour_0053B280(CIniFileHandler* self, uint8_t* colour)
{
    int32_t values[4];
    sscanf(CurrentToken(self), "%d,%d,%d,%d", &values[0], &values[1], &values[2], &values[3]);
    colour[0] = (uint8_t)values[0];
    colour[1] = (uint8_t)values[1];
    colour[2] = (uint8_t)values[2];
    colour[3] = (uint8_t)values[3];
}

// Reads a flag written as a number or as TRUE / FALSE. Any other word leaves it to chance.
// @fn 0x0053B2E0 void(ecx,s0)
extern "C" void CIniFileHandler_ReadBool_0053B2E0(CIniFileHandler* self, int32_t* result)
{
    int32_t value;  // the original does not set it either
    if (sscanf(CurrentToken(self), "%d", &value) == 0) {
        sscanf(CurrentToken(self), "%s", self->buffer);
        String_t word;
        String_t_String_t_005FDE50(&word, self->buffer);
        if (String_t_Equals_005FDA80(&word, "FALSE")) {
            value = 0;
        } else if (String_t_Equals_005FDA80(&word, "TRUE")) {
            value = 1;
        }
        String_t_Dtor_005FDB40(&word);
    }
    *result = value != 0;
}

// @fn 0x0053BC80 eax(ecx,s0:b)
extern "C" WindowsBufferedStream* WindowsBufferedStream_ScalarDeletingDtor_0053BC80(WindowsBufferedStream* self, uint8_t flags)
{
    self->vtable = (void**)vt_WindowsBufferedStream_00661E48;
    if (self->file != nullptr) {
        fclose(self->file);
    }
    self->vtable = (void**)vt_BufferedStream_00661CFC;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Opens a file for reading, as it is on disk. The mode is not used in this version. If there
// is no memory for the stream the file stays open.
// @fn 0x0053BCC0 eax(s0,s1)
extern "C" BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode)
{
    (void)mode;
    void* file = fopen(path, "rb");
    if (file == nullptr) {
        return nullptr;
    }
    WindowsBufferedStream* stream = (WindowsBufferedStream*)Mem_Alloc_00580ED0(sizeof(WindowsBufferedStream));
    if (stream == nullptr) {
        return nullptr;
    }
    stream->file = file;
    stream->vtable = (void**)vt_WindowsBufferedStream_00661E48;
    return stream;
}

// Loads the whole file into the buffer and closes it. The second argument is not used.
// @fn 0x0053BDE0 al(ecx,s0,s1)
extern "C" bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused)
{
    (void)unused;
    self->stream = nullptr;
    self->readPosition = 0;
    self->tokenPosition = 0;
    AT(int32_t, self, 0x124) = -1;
    self->stream = File_Open_0053BD00(path->text);
    if (self->stream == nullptr) {
        return false;
    }
    int32_t size = StreamGetSize(self->stream);
    if (!CIniFileHandler_AllocBuffer_0053AF40(self, size)) {
        StreamClose(self->stream);
        return false;
    }
    self->fileSize = StreamRead(self->stream, self->buffer, size);
    StreamClose(self->stream);
    CIniFileHandler_TerminateBuffer_0053AF80(self);
    return true;
}

// Reads three words.
// @fn 0x0053BE80 void(ecx,s0,s1,s2)
extern "C" void CIniFileHandler_ReadThreeStrings_0053BE80(CIniFileHandler* self, String_t* a, String_t* b, String_t* c)
{
    CIniFileHandler_ReadString_0053B8F0(self, a);
    SkipWord(self);
    CIniFileHandler_ReadString_0053B8F0(self, b);
    SkipWord(self);
    CIniFileHandler_ReadString_0053B8F0(self, c);
}

// Reads one word, or several between double quotes, and moves the token position past it.
// Blanks in a row inside the quotes become one space. The length is not checked.
// @fn 0x0053BF40 void(ecx,s0)
extern "C" void CIniFileHandler_ReadQuotedString_0053BF40(CIniFileHandler* self, String_t* string)
{
    char text[260];
    char* out = text;
    bool inQuotes = false;

    CIniFileHandler_SkipBlanks_0053B9B0(self);
    for (;;) {
        char c = *CurrentToken(self);
        if (c == '\0' || c == '\n' || c == '\r') {
            break;
        }
        if (c == '"') {
            inQuotes = !inQuotes;
            self->tokenPosition++;
            if (!inQuotes) {
                break;
            }
        } else if (IsBlank(c)) {
            if (!inQuotes) {
                break;
            }
            *out++ = ' ';
            CIniFileHandler_SkipBlanks_0053B9B0(self);
        } else {
            *out++ = c;
            self->tokenPosition++;
        }
    }
    *out = '\0';
    CStrId_t_SetString_005FDD60(string, text);
}

// @fn 0x0053C020 void(ecx,s0,s1,s2)
extern "C" void CIniFileHandler_ReadStringFloat2_0053C020(CIniFileHandler* self, String_t* string, float* a, float* b)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, string);
    SkipBlanks(self);
    sscanf(CurrentToken(self), "%f %f", a, b);
}

// @fn 0x0053C080 void(ecx,s0,s1,s2)
extern "C" void CIniFileHandler_ReadStringVec2String_0053C080(CIniFileHandler* self, String_t* first, Vec2* pair, String_t* second)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, first);
    SkipBlanks(self);
    CIniFileHandler_ReadFloat2_0053B4C0(self, &pair->x, &pair->y);
    SkipWord(self);
    CIniFileHandler_ReadQuotedString_0053BF40(self, second);
}

// @fn 0x0053C200 void(ecx,s0,s1)
extern "C" void CIniFileHandler_ReadTwoStrings_0053C200(CIniFileHandler* self, String_t* a, String_t* b)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, a);
    SkipBlanks(self);
    CIniFileHandler_ReadQuotedString_0053BF40(self, b);
}

// @fn 0x0053C240 void(ecx,s0,s1,s2,s3)
extern "C" void CIniFileHandler_ReadFourStrings_0053C240(CIniFileHandler* self, String_t* a, String_t* b, String_t* c, String_t* d)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, a);
    SkipBlanks(self);
    CIniFileHandler_ReadQuotedString_0053BF40(self, b);
    SkipBlanks(self);
    CIniFileHandler_ReadQuotedString_0053BF40(self, c);
    SkipBlanks(self);
    CIniFileHandler_ReadQuotedString_0053BF40(self, d);
}

// @fn 0x0053C2E0 void(ecx,s0,s1,s2)
extern "C" void CIniFileHandler_ReadStringTwoVec2_0053C2E0(CIniFileHandler* self, String_t* string, Vec2* a, Vec2* b)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, string);
    SkipBlanks(self);
    CIniFileHandler_ReadFloat2_0053B4C0(self, &a->x, &a->y);
    SkipWord(self);
    CIniFileHandler_ReadFloat2_0053B4C0(self, &b->x, &b->y);
}

// Reads a string and a pair of floats, and moves past both (ReadFloat2 returns their length).
static inline void ReadStringAndPair(CIniFileHandler* self, String_t* string, Vec2* pair)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, string);
    CIniFileHandler_SkipBlanks_0053B9B0(self);
    int32_t length = CIniFileHandler_ReadFloat2_0053B4C0(self, &pair->x, &pair->y);
    self->tokenPosition += length;
}

// Reads three times a string and a pair, then one more string.
// @fn 0x0053C590 void(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" void CIniFileHandler_ReadThreeStringVec2String_0053C590(CIniFileHandler* self, String_t* string1, Vec2* pair1,
    String_t* string2, Vec2* pair2, String_t* string3, Vec2* pair3, String_t* string4)
{
    ReadStringAndPair(self, string1, pair1);
    ReadStringAndPair(self, string2, pair2);
    ReadStringAndPair(self, string3, pair3);
    CIniFileHandler_ReadQuotedString_0053BF40(self, string4);
    CIniFileHandler_SkipBlanks_0053B9B0(self);
}

// The same as CanOpenFile, but for the mode it passes on.
// @fn 0x0053CC10 al(s0)
extern "C" bool FileExists_0053CC10(const char* path)
{
    BufferedStream* stream = RawFile_Open_0053BCC0(path, 0);
    if (stream == nullptr) {
        return false;
    }
    StreamClose(stream);
    return true;
}

// Reads a string and three pairs of floats.
// @fn 0x0053CC40 void(ecx,s0,s1,s2,s3)
extern "C" void CIniFileHandler_ReadStringAndTriple_0053CC40(CIniFileHandler* self, String_t* string, float* first,
    float* second, float* third)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, string);
    SkipBlanks(self);
    CIniFileHandler_ReadFloatPair3_0053B970(self, first, second, third);
}

// @fn 0x0053CD50 eax(ecx,s0:b)
extern "C" CompressedMemoryStream* CompressedMemoryStream_ScalarDeletingDtor_0053CD50(CompressedMemoryStream* self, uint8_t flags)
{
    CompressedMemoryStream_Dtor_0053CB40(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}
