// Files: resource chunks and their loader, opening a sector reader, the line and key readers of
// CIniFileHandler, the inflating stream, the paths of the player's model, and the parameter
// blocks of a level's entities.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CInstanceDataWriter_t.h"
#include "mh2/classes/CInstanceData_t.h"
#include "mh2/classes/ChunkHeader_t.h"
#include "mh2/classes/CompressedMemoryStream.h"
#include "mh2/classes/SimpleSectorReadable.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/z_stream.h"

// What the SectorFile functions work on: a handle that holds the open stream.
struct SectorFile {
    BufferedStream* stream;
};

// A class that can appear in a resource file: the id written there, and where to find the word
// (the vtable, presumably) that takes its place in memory.
struct ResourceClass {
    word_t id;
    const word_t* replacement;
};

// What a parameter holds.
enum InstanceValueType : int32_t {
    kValueString = 0,
    kValueInt = 1,
    kValueFloat = 2,
    kValueBool = 3,
    kValueUnknown = 4,
};

struct InstanceValue {
    int32_t type;  // InstanceValueType
    union {
        const char* text;
        int32_t integer;
        float number;
        uint8_t flag;
        uint32_t word;
    } data;
};

// What the parameter map stores.
struct InstanceParameter {
    uint32_t nameHash;
    InstanceValue value;
};

// Node of the parameter map (a std::map keyed by name hash). The head node is the end.
struct InstanceMapNode {
    InstanceMapNode* left;
    InstanceMapNode* parent;
    InstanceMapNode* right;
    InstanceParameter parameter;
    uint8_t color;
    bool isHead;
};
MH2_OFFSET(InstanceMapNode, parameter, 0xC);
MH2_OFFSET(InstanceMapNode, isHead, 0x19);

// The std::map itself, at 0xC in CInstanceData_t.
struct InstanceMap {
    word_t allocator;
    InstanceMapNode* head;
    int32_t size;
};

// Checked iterator: remembers which map it belongs to.
struct InstanceMapIterator {
    InstanceMap* map;
    InstanceMapNode* node;
};

struct InstanceMapInsertResult {
    InstanceMapIterator position;
    bool inserted;
};

extern "C" {
void FMOD_File_SetDiskBusy_006158AE(int32_t busy);
char* _strupr_00631D23(char* text);
int32_t inflate_006117C0(z_stream* stream, int32_t flush);
void _invalid_parameter_noinfo_00618954();

int32_t FindSubstring_004D0110(const char* text, const char* pattern);
Heap_t* GetHeap_00580E30();
void* Heap_t_Alloc_00580C30(Heap_t* self, uint32_t size);
void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);

bool SectorFile_Open_004CFEB0(const char* path, SectorFile* file);
int32_t SectorFile_GetSize_004CFF20(SectorFile* file);
void RegisterReader_004CFF30(SimpleSectorReadable* reader);
BufferedStream* File_Open_0053BD00(const char* path);

String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
void String_t_Dtor_005FDB40(String_t* self);
void String_t_SetCharAt_005FDC50(String_t* self, int32_t index, char c);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
String_t* ConcatStringString_005FDE90(String_t* result, const String_t* left, const String_t* right);
String_t* ConcatStringCString_005FDEC0(String_t* result, const String_t* left, const char* right);

void CIniFileHandler_ReadQuotedString_0053BF40(CIniFileHandler* self, String_t* string);
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);

void Paths_SetCashModel_0053CE70(String_t path);
void Paths_SetCashTexture_0053CEB0(String_t path);
void Paths_SetCashName3_0053CEF0(String_t name);

uint32_t HashStringUpper_005890A0(const char* text);
char* CInstanceData_t_ReadString_00586810(CInstanceData_t* self);
InstanceMapNode* MapCreateHead_00586BF0();
InstanceMapIterator* MapFind_00586CE0(InstanceMap* self, InstanceMapIterator* result, const uint32_t* nameHash);
InstanceMapInsertResult* MapInsertUnique_00587520(InstanceMap* self, InstanceMapInsertResult* result,
    const InstanceParameter* parameter);

extern bool g_DiskBusy_00704F58;  // FMOD has been told to keep off the disk
extern String_t g_CharPakFolder_007597B4;
extern const word_t g_ResourceFunctions_0079FD38[];  // by the index a resource file uses
extern const ResourceClass* g_ResourceClasses_0079FE38[];
}
// @abi 0x00631D23 eax(s0)
// @abi 0x006117C0 eax(s0,s1)
// @abi 0x00580C30 eax(ecx,s0)
// @abi 0x00580ED0 eax(s0)
// @abi 0x0053BD00 eax(s0)
// @abi 0x00587520 eax(ecx,s0,s1)

// ---- Resource chunks ----

// Turns the offsets of a freshly loaded resource into pointers, and the class ids and function
// indexes in it into the addresses they stand for. All offsets count from the start of the
// file, whose 0x20 byte header is not part of `data`.
// The search for a class does not end if the id is unknown.
// @fn 0x00401140 void(s0,s1)
extern "C" void ChunkHeader_t_ResolveChunk_00401140(ChunkHeader_t* header, void* data)
{
    uint8_t* base = (uint8_t*)data - 0x20;

    const word_t* offsets = (const word_t*)(base + header->RelocTable);
    for (const word_t* offset = offsets; offset != offsets + header->RelocCount; offset++) {
        *(word_t*)(base + *offset) += (word_t)base;
    }

    // These two tables have just been relocated themselves, so they hold pointers.
    word_t** classWords = (word_t**)(base + header->ClassTable);
    for (word_t** entry = classWords; entry != classWords + header->ClassIdCount; entry++) {
        word_t* word = *entry;
        word_t id = *word;
        const ResourceClass** resourceClass = g_ResourceClasses_0079FE38;
        while ((*resourceClass)->id != id) {
            resourceClass++;
        }
        *word = *(*resourceClass)->replacement;
    }

    word_t** functionWords = classWords + header->ClassIdCount;
    for (word_t** entry = functionWords; entry != functionWords + header->FunctionIndexCount; entry++) {
        word_t* word = *entry;
        *word = g_ResourceFunctions_0079FD38[(int32_t)*word];
    }
}

// ---- Streams ----

// Slots of the stream vtables
static inline uint32_t StreamRead(BufferedStream* stream, void* buffer, uint32_t size)
{
    return CallThis<uint32_t>(VFUNC(stream, 0x0C), stream, buffer, size);
}

static inline void StreamClose(BufferedStream* stream)
{
    CallThis<void>(VFUNC(stream, 0x18), stream);
}

// Reads a resource file: the header into `header`, the rest into new memory, which is returned.
// The memory comes from `allocator` if there is one. Returns null if the file is missing or
// shorter than its header says.
// @fn 0x0053CB60 eax(s0,s1,s2)
extern "C" void* LoadFileWithHeader_0053CB60(const char* fileName, ChunkHeader_t* header, void* allocator)
{
    BufferedStream* stream = File_Open_0053BD00(fileName);
    if (!stream) {
        return nullptr;
    }

    void* data = nullptr;
    uint32_t bytesRead = StreamRead(stream, header, 0x20);
    if (bytesRead >= 0x20) {
        uint32_t dataSize = AT(uint32_t, header, 0x8) - 0x20;
        if (allocator) {
            data = CallThis<void*>(VFUNC(allocator, 0x04), allocator, dataSize);
        } else {
            data = Mem_Alloc_00580ED0(dataSize);
        }
        bytesRead += StreamRead(stream, data, dataSize);
    }
    StreamClose(stream);

    if (bytesRead >= 0x20 && bytesRead >= AT(uint32_t, header, 0x8)) {
        return data;
    }
    if (data) {
        if (allocator) {
            CallThis<void>(VFUNC(allocator, 0x08), allocator, data);
        } else {
            Mem_Free_00580EF0(data);
        }
    }
    return nullptr;
}

// Reads and unpacks up to `size` bytes; returns how many were read. Unpacks 4 KB at a time into
// a buffer inside the stream.
// Does not look at what inflate returns, so it can hang on damaged data.
// @fn 0x0053BA80 eax(ecx,s0,s1)
extern "C" int32_t CompressedMemoryStream_Read_0053BA80(CompressedMemoryStream* self, void* buffer, int32_t size)
{
    const uint32_t kBlockSize = 0x1000;
    uint8_t* block = &AT(uint8_t, self, 0x8);
    uint8_t*& readPointer = AT(uint8_t*, self, 0x1018);
    z_stream* zip = (z_stream*)self->zstream;
    uint8_t* out = (uint8_t*)buffer;
    int32_t total = 0;

    while (size > 0) {
        if (self->available == 0) {
            if (zip->avail_in == 0) {
                break;
            }
            uint32_t bytesLeft = self->size - self->position;
            zip->next_out = block;
            zip->avail_out = kBlockSize;
            if (bytesLeft < kBlockSize) {
                zip->avail_out = bytesLeft;
            }
            while (zip->avail_out != 0 && zip->avail_in != 0) {
                inflate_006117C0(zip, 0);
            }
            readPointer = block;
            // For the last, shorter block this counts too much: avail_out did not start at 4 KB.
            self->available = (int32_t)(kBlockSize - zip->avail_out);
        }

        int32_t count = size <= self->available ? size : self->available;
        if (count == 1) {
            *out = *readPointer;
        } else {
            memcpy(out, readPointer, (uint32_t)count);
        }
        self->position += count;
        readPointer += count;
        self->available -= count;
        total += count;
        out += count;
        size -= count;
    }
    return total;
}

// Opens the file and enters the reader in the table of open ones. A "host0:" in the path means
// its first six characters are dropped. Backslashes become slashes, and everything from the last
// colon on is made upper case.
// @fn 0x007D8760 void(ecx,s0)
extern "C" void SimpleSectorReadable_Open_007D8760(SimpleSectorReadable* self, const char* path)
{
    if (FindSubstring_004D0110(path, "host0:") != -1) {
        path += 6;
    }
    char* out = self->path;  // the length is not checked
    do {
        *out++ = *path;
    } while (*path++ != '\0');

    char* colon = nullptr;
    for (char* c = self->path; *c != '\0'; c++) {
        if (*c == '\\') {
            *c = '/';
        } else if (*c == ':') {
            colon = c;
        }
    }
    if (colon) {
        _strupr_00631D23(colon);
    }

    self->file = Heap_t_Alloc_00580C30(GetHeap_00580E30(), sizeof(SectorFile));
    FMOD_File_SetDiskBusy_006158AE(1);
    g_DiskBusy_00704F58 = true;
    SectorFile_Open_004CFEB0(self->path, (SectorFile*)self->file);
    self->fileSize = (uint32_t)SectorFile_GetSize_004CFF20((SectorFile*)self->file);
    FMOD_File_SetDiskBusy_006158AE(0);
    g_DiskBusy_00704F58 = false;
    self->state = -2;  // nothing read yet
    self->position = 0;
    RegisterReader_004CFF30(self);
}

// ---- CIniFileHandler ----

static inline const char* CurrentToken(const CIniFileHandler* self)
{
    return &AT(const char, self, 0x8) + self->tokenPosition;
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

// Moves to the next blank. Like the original it does not stop at the end of the line.
static inline void SkipToBlank(CIniFileHandler* self)
{
    while (!IsBlank(*CurrentToken(self))) {
        self->tokenPosition++;
    }
}

// Moves past leading blanks and the word after them, to the blank that ends the word.
static inline void SkipWord(CIniFileHandler* self)
{
    SkipBlanks(self);
    SkipToBlank(self);
}

// Sets the length of a string whose characters were written directly.
static inline void UpdateLength(String_t* string)
{
    string->length = (int16_t)strlen(string->text);
    if (string->length > string->capacity) {
        string->length = string->capacity;
    }
}

// Reads the next line that is not a comment (#) or a lone carriage return, and returns it. A
// line longer than 256 characters is split, and loses the character at the split. Returns null
// at the end of the file, and also for a line that ends there.
// @fn 0x0053AFD0 eax(ecx)
extern "C" char* CIniFileHandler_ReadLine_0053AFD0(CIniFileHandler* self)
{
    if (self->readPosition >= self->fileSize - 1) {
        return nullptr;
    }

    char* line = &AT(char, self, 0x8);
    bool found = false;
    do {
        int32_t length = 0;
        for (;;) {
            char c = self->buffer[self->readPosition];
            if (c == '\0' || c == '\n' || length >= 256) {
                break;
            }
            line[length++] = c;
            self->readPosition++;
        }
        line[length] = '\0';  // one past the array for a line of 256
        self->readPosition++;
        AT(int32_t, self, 0x124)++;  // line number
        if (line[0] != '#' && line[0] != '\r') {
            found = true;
        }
        if (self->readPosition >= self->fileSize - 1) {
            return nullptr;
        }
    } while (!found);

    self->tokenPosition = 0;
    return line;
}

// Goes to the next "RECORD name" line and gives the name. False if there is none.
// @fn 0x0053B0A0 al(ecx,s0)
extern "C" bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name)
{
    if (self->readPosition >= self->fileSize - 1) {
        return false;
    }
    while (CIniFileHandler_ReadLine_0053AFD0(self)) {
        self->tokenPosition = 0;
        char keyword[64];
        keyword[0] = '\0';
        sscanf(&AT(const char, self, 0x8), "%s%s", keyword, name->text);
        UpdateLength(name);
        if (strcmp(keyword, "RECORD") == 0) {
            return true;
        }
    }
    return false;
}

// Reads the next line and gives its first word, leaving the token position behind it. False at
// the END of the record or of the file.
// @fn 0x0053B190 al(ecx,s0)
extern "C" bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key)
{
    if (!CIniFileHandler_ReadLine_0053AFD0(self)) {
        return false;
    }
    self->tokenPosition = 0;
    SkipBlanks(self);

    int32_t length = 0;
    for (;;) {
        char c = *CurrentToken(self);
        if (IsBlank(c) || c == '\r') {
            break;
        }
        self->tokenPosition++;
        String_t_SetCharAt_005FDC50(key, length++, c);
    }
    String_t_SetCharAt_005FDC50(key, length, '\0');
    UpdateLength(key);
    return !String_t_Equals_005FDA80(key, "END");
}

// @fn 0x0053C120 void(ecx,s0,s1,s2,s3)
extern "C" void CIniFileHandler_ReadStringVec2StringToken_0053C120(CIniFileHandler* self, String_t* string1,
    Vec2* pair, String_t* string2, String_t* word)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, string1);
    SkipBlanks(self);
    CIniFileHandler_ReadFloat2_0053B4C0(self, &pair->x, &pair->y);
    SkipWord(self);
    CIniFileHandler_ReadQuotedString_0053BF40(self, string2);
    SkipToBlank(self);
    CIniFileHandler_ReadString_0053B8F0(self, word);
}

// @fn 0x0053C3E0 void(ecx,s0,s1,s2,s3)
extern "C" void CIniFileHandler_ReadStringVec2TwoStrings_0053C3E0(CIniFileHandler* self, String_t* string1,
    Vec2* pair, String_t* string2, String_t* string3)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, string1);
    SkipBlanks(self);
    CIniFileHandler_ReadFloat2_0053B4C0(self, &pair->x, &pair->y);
    SkipWord(self);
    CIniFileHandler_ReadQuotedString_0053BF40(self, string2);
    SkipBlanks(self);
    CIniFileHandler_ReadQuotedString_0053BF40(self, string3);
}

// @fn 0x0053C4B0 void(ecx,s0,s1,s2,s3)
extern "C" void CIniFileHandler_ReadStringVec2StringVec2_0053C4B0(CIniFileHandler* self, String_t* string1,
    Vec2* pair1, String_t* string2, Vec2* pair2)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, string1);
    SkipBlanks(self);
    CIniFileHandler_ReadFloat2_0053B4C0(self, &pair1->x, &pair1->y);
    SkipWord(self);
    CIniFileHandler_ReadQuotedString_0053BF40(self, string2);
    SkipBlanks(self);
    CIniFileHandler_ReadFloat2_0053B4C0(self, &pair2->x, &pair2->y);
}

// Reads string, pair, string, pair, string, string, pair, pair.
// @fn 0x0053C690 void(ecx,s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" void CIniFileHandler_ReadKeyBindingLine_0053C690(CIniFileHandler* self, String_t* string1, Vec2* pair1,
    String_t* string2, Vec2* pair2, String_t* string3, String_t* string4, Vec2* pair3, Vec2* pair4)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, string1);
    SkipBlanks(self);
    CIniFileHandler_ReadFloat2_0053B4C0(self, &pair1->x, &pair1->y);
    SkipWord(self);
    CIniFileHandler_ReadQuotedString_0053BF40(self, string2);
    SkipBlanks(self);
    CIniFileHandler_ReadFloat2_0053B4C0(self, &pair2->x, &pair2->y);
    SkipWord(self);
    CIniFileHandler_ReadQuotedString_0053BF40(self, string3);
    SkipBlanks(self);
    CIniFileHandler_ReadQuotedString_0053BF40(self, string4);
    SkipBlanks(self);
    CIniFileHandler_ReadFloat2_0053B4C0(self, &pair3->x, &pair3->y);
    SkipWord(self);
    CIniFileHandler_ReadFloat2_0053B4C0(self, &pair4->x, &pair4->y);
}

// Reads a string, two numbers and a pair.
// After each number the original moves on by what ReadFloat returns, which is the count of
// values read (1) and not their length, so only one-character numbers are passed correctly.
// @fn 0x0053CC90 void(ecx,s0,s1,s2,s3)
extern "C" void CIniFileHandler_ReadLayerLine_0053CC90(CIniFileHandler* self, String_t* string, float* value1,
    float* value2, Vec2* pair)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, string);
    SkipBlanks(self);
    int32_t valuesRead = CIniFileHandler_ReadFloat_0053B260(self, value1);
    self->tokenPosition += valuesRead;
    SkipBlanks(self);
    valuesRead = CIniFileHandler_ReadFloat_0053B260(self, value2);
    self->tokenPosition += valuesRead;
    SkipBlanks(self);

    float x, y;  // left to chance if they do not parse
    CIniFileHandler_ReadFloat2_0053B4C0(self, &x, &y);
    pair->x = x;
    pair->y = y;
}

// ---- Paths ----

// Builds <character folder><name>_<platform><extension> and hands it to one of the setters, which
// destroys it.
static inline void SetCashPath(void (*setPath)(String_t), const String_t* name, const String_t* platform,
    const char* extension)
{
    String_t path, pathWithUnderscore, pathWithPlatform, fullPath;
    const String_t* left = ConcatStringString_005FDE90(&path, &g_CharPakFolder_007597B4, name);
    left = ConcatStringCString_005FDEC0(&pathWithUnderscore, left, "_");
    left = ConcatStringString_005FDE90(&pathWithPlatform, left, platform);
    ConcatStringCString_005FDEC0(&fullPath, left, extension);
    setPath(fullPath);
    String_t_Dtor_005FDB40(&pathWithPlatform);
    String_t_Dtor_005FDB40(&pathWithUnderscore);
    String_t_Dtor_005FDB40(&path);
}

// Sets the name of the player's model, and from it the paths of the model and its textures.
// The strings passed by value are destroyed by the function that gets them.
// @fn 0x0053CFF0 void(s0:2)
extern "C" void Paths_BuildCashNames_0053CFF0(String_t name)
{
    String_t platform;
    String_t_String_t_005FDE50(&platform, "PC");

    String_t nameCopy;
    String_t_String_t_005FDE20(&nameCopy, &name);
    Paths_SetCashName3_0053CEF0(nameCopy);

    SetCashPath(Paths_SetCashModel_0053CE70, &name, &platform, ".mdl");
    SetCashPath(Paths_SetCashTexture_0053CEB0, &name, &platform, ".tex");

    String_t_Dtor_005FDB40(&platform);
    String_t_Dtor_005FDB40(&name);
}

// ---- Entity parameters ----

static inline InstanceMap* ParameterMap(CInstanceData_t* self)
{
    return &AT(InstanceMap, self, 0xC);
}

// Reads the next 4 bytes of the block.
static inline uint32_t ReadWord(CInstanceData_t* self)
{
    uint32_t* cursor = (uint32_t*)self->cursor;
    uint32_t word = *cursor;
    self->cursor = cursor + 1;
    return word;
}

// Reads a type tag and the value after it. False if the tag is unknown or the block ends.
// @fn 0x00586940 al(ecx,s0)
extern "C" bool CInstanceData_t_ReadValue_00586940(CInstanceData_t* self, InstanceValue* value)
{
    const char* tag = CInstanceData_t_ReadString_00586810(self);
    if (!tag) {
        return false;
    }
    if (strcmp(tag, "str") == 0) {
        value->type = kValueString;
        value->data.text = CInstanceData_t_ReadString_00586810(self);
        return value->data.text != nullptr;
    }

    value->data.word = ReadWord(self);
    if (strcmp(tag, "int") == 0) {
        value->type = kValueInt;
        return true;
    }
    if (strcmp(tag, "flo") == 0) {
        value->type = kValueFloat;
        return true;
    }
    if (strcmp(tag, "boo") == 0) {
        value->type = kValueBool;
        return true;
    }
    value->type = kValueUnknown;
    return false;
}

// Reads an integer parameter; one of another type reads as -1.
// Returns false, leaving `value` alone, if there is no such parameter.
// @fn 0x00586DE0 al(ecx,s0,s1)
extern "C" bool CInstanceData_t_GetInt_00586DE0(CInstanceData_t* self, const char* name, int32_t* value)
{
    InstanceMap* map = ParameterMap(self);
    uint32_t nameHash = HashStringUpper_005890A0(name);
    InstanceMapIterator storage;
    InstanceMapIterator found = *MapFind_00586CE0(map, &storage, &nameHash);

    // The checks are those of the library's checked iterators: comparing with end(), then
    // dereferencing.
    const InstanceMapNode* end = map->head;
    if (!found.map || found.map != map) {
        _invalid_parameter_noinfo_00618954();
    }
    if (found.node == end) {
        return false;
    }
    if (!found.map) {
        _invalid_parameter_noinfo_00618954();
    }
    if (found.node == found.map->head) {
        _invalid_parameter_noinfo_00618954();
    }

    const InstanceValue& parameter = found.node->parameter.value;
    *value = parameter.type == kValueInt ? parameter.data.integer : -1;
    return true;
}

// Reads a block of parameters (name hash, type tag, value) into the map. Stops at the first one
// that is not valid. The strings stay in the block, which must live as long as this object.
// @fn 0x00587620 eax(ecx,s0,s1)
extern "C" CInstanceData_t* CInstanceData_t_CInstanceData_t_00587620(CInstanceData_t* self, void* buffer, int32_t size)
{
    self->buffer = buffer;
    self->cursor = buffer;
    self->size = size;

    InstanceMap* map = ParameterMap(self);
    map->head = MapCreateHead_00586BF0();
    map->head->isHead = true;
    map->head->parent = map->head;
    map->head->left = map->head;
    map->head->right = map->head;
    map->size = 0;

    const uint8_t* end = (const uint8_t*)self->buffer + self->size;
    while ((const uint8_t*)self->cursor < end) {
        uint32_t nameHash = ReadWord(self);
        InstanceValue value;
        if (!CInstanceData_t_ReadValue_00586940(self, &value)) {
            break;
        }
        InstanceParameter parameter;
        parameter.nameHash = nameHash;
        parameter.value = value;
        InstanceMapInsertResult result;
        MapInsertUnique_00587520(map, &result, &parameter);
    }
    return self;
}

// Writes the text with its final zero, then moves the cursor to a multiple of 4 bytes from where
// it started; the bytes skipped are not written. Returns the bytes used.
// @fn 0x005876D0 eax(ecx,s0)
extern "C" int32_t CInstanceDataWriter_t_WriteString_005876D0(CInstanceDataWriter_t* self, const char* text)
{
    int32_t written = 0;
    for (uint32_t i = 0; i < strlen(text); i++) {
        *(char*)*self->cursor = text[i];
        *self->cursor = (char*)*self->cursor + 1;
        written++;
    }
    *(char*)*self->cursor = '\0';
    *self->cursor = (char*)*self->cursor + 1;
    written++;

    int32_t extra = written % 4;
    if (extra != 0) {
        *self->cursor = (char*)*self->cursor + (4 - extra);
        written += 4 - extra;
    }
    return written;
}
