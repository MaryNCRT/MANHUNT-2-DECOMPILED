// Localised text: the growable string class cGEN_String, 16-bit character helpers, the text
// tables of a .gxt file (CText), the movie subtitles built on them (CSubtitleText), and the
// per-frame update of the text overlays.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CSubtitleText.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/aGEN_Array.h"
#include "mh2/classes/cGEN_CharArray.h"
#include "mh2/classes/cGEN_String.h"

// Text is stored as 16-bit characters.
typedef uint16_t wchar16;

// One entry of the TKEY chunk, sorted by key. `text` is an offset into the TDAT chunk in the
// file and becomes a pointer once the file is loaded, so the layout only fits 32-bit pointers.
struct TextKey {
    word_t text;
    char key[12];
    int32_t duration;  // milliseconds, for subtitles
};
MH2_SIZE(TextKey, 0x14);

// The two tables inside a CText share this layout: an allocated array and its element count.
struct TextTable {
    void* items;
    int32_t count;
};
MH2_SIZE(TextTable, 0x8);

struct TextKeyTable {
    TextKey* items;
    uint32_t count;
};
MH2_SIZE(TextKeyTable, 0x8);

struct TextDataTable {
    wchar16* items;
    int32_t count;
};
MH2_SIZE(TextDataTable, 0x8);

enum {
    kTextKeyFileSize = 20,
    kNoGrowStep = 0xFFFF,      // cGEN_String::growBy: always allocate the maximum
    kNarrowBufferChars = 255,
    kMaxWideBytes = 0x202,
    kMaxWideChars = 0x202,
    kMissingKeyPrefixChars = 12,
};

extern "C" {
void Mem_Free_00580EF0(void* memory);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);

word_t aGEN_Array_IsAllocated_0056A9C0(aGEN_Array* self);
word_t cGEN_CharArray_Free_0056AB20(cGEN_CharArray* self);
// @abi 0x0056AAE0 void(ecx,s0)
void cGEN_CharArray_Allocate_0056AAE0(cGEN_CharArray* self, int32_t size);
// @abi 0x0056AB40 void(ecx)
void cGEN_CharArray_Dtor_0056AB40(cGEN_CharArray* self);
// @abi 0x00569820 void(ecx,s0)
void cGEN_String_Reserve_00569820(cGEN_String* self, uint32_t size);
void cGEN_String_Shutdown_005699F0(cGEN_String* self);

void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
String_t* String_t_AppendCString_005FE000(String_t* self, const char* text);
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);

// @abi 0x004B1840 eax()
int32_t Clock_t_GetElapsedMs_004B1840();
// @abi 0x004B1870 void()
void Clock_t_Tick_004B1870();

// @abi 0x0056ACF0 eax(s0,s1,s2,s3)
TextKey* TextTable_t_FindKey_0056ACF0(const char* key, TextKey* keys, uint32_t first, uint32_t last);
void* CText_Ctor_0056B540(CText* self);
// @abi 0x0056AED0 eax(ecx,s0)
int32_t CText_LoadFile_0056AED0(CText* self, const char* path);
void CSubtitleText_Dtor_0056B8F0(CSubtitleText* self);
char* GetEmptyString_0056B040(const char* key);

// @abi 0x0058A3D0 void(ecx,s0,s1)
void CTextOverlay_Update_0058A3D0(CTextOverlay* self, int32_t timeStepMs, int32_t playSound);
void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, word_t priority);
void CTextOverlay_Dtor_0058A3C0(CTextOverlay* self);  // the destructor
word_t ReturnZero_004E08D0();
word_t GetCurrentTagText_004C36F0();
void Sub_005BB950(void* self);

extern uint8_t vt_CText_00665598[];
extern uint8_t vt_CSubtitleText_0066736C[];

extern const wchar16 g_EmptyWideString_00663E80[];
extern char g_LanguageLetter_006A9982;                    // 'e', 'f', 'g', 'i', 's' or 'r'
extern wchar16 g_MissingKeyText_006A9984[22];             // "Key Missing:01234567"
extern const wchar16 g_UpperCaseGerman_006A99B0[128];     // characters 0x80 to 0xFF; also Italian and Spanish
extern const wchar16 g_UpperCaseFrench_006A9AB0[128];
extern const wchar16 g_UpperCaseRussian_006A9BB0[128];
extern wchar16 g_WideBuffer_0075FEA0[];
extern char g_NarrowBuffer_007602A8[kNarrowBufferChars + 1];

extern int32_t g_Language_007605DC;
extern String_t g_TextDirectory_0075958C;
extern String_t g_TextFileEnglish_00759704;
extern String_t g_TextFileGerman_007595AC;
extern String_t g_TextFileFrench_007595DC;
extern String_t g_TextFileItalian_007597DC;
extern String_t g_TextFileSpanish_00759674;
extern String_t g_TextFileLanguage6_00759754;

extern CTextOverlay g_TextOverlayA_006B3FB8;
extern CTextOverlay g_TextOverlayB_006BA3B8;
extern CTextOverlay g_SubtitleOverlay_006C07B8;
extern CTextOverlay g_SystemOverlay_006C6BB8;             // controller, disc and save messages
extern uint8_t g_Unknown_006CCFB8[];
extern bool g_Unknown_00696EE8;
extern int32_t g_Unknown_0075B7D0;
extern bool g_Unknown_0076E5B3;                           // like g_Paused, stops the game clock
extern int32_t g_Paused_0078949C;
extern int32_t g_Unknown_0078FB4C;

// Defined below, used before that.
void cGEN_String_ReleaseTemp_00569670(cGEN_String* self);
void cGEN_String_Release_00569960(cGEN_String* self);
void TextTable_t_Free_0056AC20(TextTable* self);
wchar16 ToUpperWide_0056ADF0(wchar16 c);
void WideStrCpy_0056B050(wchar16* out, const wchar16* text);
int32_t WideStrLen_0056B080(const wchar16* text);
int32_t WideStrNCmp_0056B0A0(const wchar16* a, const wchar16* b, int32_t count);
wchar16* CText_GetMissingKeyText_0056B4F0(CText* self, const char* key);
wchar16* CText_Find_0056B530(CText* self, const char* key, int32_t* outDuration);
char* WideToAscii_0056B960(const wchar16* text);
wchar16* AsciiToWide_0056B9A0(const char* text, int32_t length);
int32_t WideStrLenChecked_0056B9E0(const wchar16* text);
}

static inline TextTable* KeysOf(CText* text) { return (TextTable*)&text->keys; }
static inline TextTable* DataOf(CText* text) { return (TextTable*)&text->data; }

// The two character arrays inside a cGEN_String: the text itself and a temporary one.
static inline cGEN_CharArray* CharsOf(cGEN_String* s) { return &AT(cGEN_CharArray, s, 0xC); }
static inline cGEN_CharArray* TempCharsOf(cGEN_String* s) { return &AT(cGEN_CharArray, s, 0x30); }

// Destructor of CText, freeing the object itself when bit 0 of `flags` is set. The tables are
// freed twice, by the destructor's body and by those of its members; the second time does nothing.
// @fn 0x005613E0 eax(ecx,s0:b)
extern "C" CText* CText_ScalarDeletingDtor_005613E0(CText* self, uint8_t flags)
{
    self->vtable = (void**)vt_CText_00665598;
    TextTable_t_Free_0056AC20(DataOf(self));
    TextTable_t_Free_0056AC20(KeysOf(self));
    TextTable_t_Free_0056AC20(DataOf(self));
    TextTable_t_Free_0056AC20(KeysOf(self));
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Frees the temporary character array.
// @fn 0x00569670 void(ecx)
extern "C" void cGEN_String_ReleaseTemp_00569670(cGEN_String* self)
{
    cGEN_CharArray* temp = TempCharsOf(self);
    if (aGEN_Array_IsAllocated_0056A9C0(temp) != 0) {
        cGEN_CharArray_Free_0056AB20(temp);
    }
    AT(int32_t, self, 0x2C) = 0;
    AT(uint16_t, self, 0x48) = 0;
}

// Reallocates the buffer for `size` characters plus the grow step, limited by the maximum.
// The old text is lost. False if the capacity would stay the same.
// @fn 0x005696A0 eax(ecx,s0:w)
extern "C" int32_t cGEN_String_Resize_005696A0(cGEN_String* self, uint16_t size)
{
    uint16_t maximum = self->maximum;
    if (maximum != 0 && self->capacity == maximum && size >= maximum) {
        return 0;
    }

    uint16_t growBy = self->growBy;
    uint16_t oldCapacity = self->capacity;
    if (growBy == kNoGrowStep) {
        self->capacity = maximum;
        self->shrinkBelow = 0;
    } else {
        self->capacity = (uint16_t)(size + growBy);
        if (maximum != 0 && self->capacity >= maximum) {
            self->capacity = maximum;
        }
        // Shrink again once the text is more than two steps below the capacity.
        uint16_t twoSteps = (uint16_t)(growBy * 2);
        if (twoSteps < self->capacity) {
            self->shrinkBelow = (uint16_t)(self->capacity - twoSteps);
        } else {
            self->shrinkBelow = 0;
        }
    }
    if (oldCapacity == self->capacity) {
        return 0;
    }

    if (self->data != nullptr) {
        cGEN_CharArray_Free_0056AB20(CharsOf(self));
    }
    cGEN_CharArray_Allocate_0056AAE0(CharsOf(self), self->capacity);
    return 1;
}

// Copies the text out, with its terminator. The buffer must be large enough.
// @fn 0x00569750 void(ecx,s0)
extern "C" void cGEN_String_CopyTo_00569750(cGEN_String* self, char* out)
{
    const char* from = self->data;
    char c;
    do {
        c = *from++;
        *out++ = c;
    } while (c != '\0');
}

// True if the text is the same as a C string; a null pointer equals nothing.
// @fn 0x00569770 eax(ecx,s0)
extern "C" int32_t cGEN_String_Equals_00569770(cGEN_String* self, const char* text)
{
    if (text == nullptr) {
        return 0;
    }
    uint16_t length = self->length;
    if (length == 0) {
        return *text == '\0';
    }
    if (length != strlen(text)) {
        return 0;
    }
    for (uint16_t i = 0; i < length; i++) {
        if (text[i] != self->data[i]) {
            return 0;
        }
    }
    return 1;
}

// Replaces the text, cutting it to the capacity. Does nothing while locked.
// @fn 0x005698E0 void(ecx,s0)
extern "C" void cGEN_String_SetText_005698E0(cGEN_String* self, const char* text)
{
    if (self->locked != 0 || text == nullptr) {
        return;
    }
    cGEN_String_Reserve_00569820(self, (uint32_t)strlen(text) + 1);
    strncpy(self->data, text, self->capacity);
    self->data[self->capacity - 1] = '\0';
    self->length = (uint16_t)strlen(self->data);
}

// Clears the limits and the lock and frees both character arrays.
// @fn 0x00569960 void(ecx)
extern "C" void cGEN_String_Release_00569960(cGEN_String* self)
{
    self->maximum = 0;
    self->growBy = kNoGrowStep;
    self->locked = 0;
    cGEN_String_ReleaseTemp_00569670(self);
    if (aGEN_Array_IsAllocated_0056A9C0(CharsOf(self)) != 0) {
        cGEN_CharArray_Free_0056AB20(CharsOf(self));
    }
    self->length = 0;
    self->capacity = 0;
    self->shrinkBelow = 0;
}

// @fn 0x00569A10 void(ecx)
extern "C" void cGEN_String_Dtor_00569A10(cGEN_String* self)
{
    if (self->created != 0) {
        cGEN_String_Shutdown_005699F0(self);
    }
    cGEN_CharArray_Dtor_0056AB40(TempCharsOf(self));
    cGEN_CharArray_Dtor_0056AB40(CharsOf(self));
}

// Copies text with A to Z made lower case. Only the low byte of the length counts, so text of
// 256 characters or more is cut short. Null text gives an empty string.
// @fn 0x00569B90 void(s0,s1)
extern "C" void CopyLowercase_00569B90(const char* text, char* out)
{
    if (out == nullptr) {
        return;
    }
    *out = '\0';
    if (text == nullptr) {
        return;
    }
    uint8_t length = (uint8_t)strlen(text);
    for (int32_t i = 0; i < length; i++) {
        char c = text[i];
        out[i] = c;
        if (c >= 'A' && c <= 'Z') {
            out[i] = (char)(c + ('a' - 'A'));
        }
    }
    out[length] = '\0';
}

// Frees a table's array and empties the table.
// @fn 0x0056AC20 void(ecx)
extern "C" void TextTable_t_Free_0056AC20(TextTable* self)
{
    if (self->items != nullptr) {
        Mem_Free_00580EF0(self->items);
        self->items = nullptr;
        self->count = 0;
    }
}

// Reads a TKEY chunk of `size` bytes from `file` at *position, which moves past it. The array
// is only reallocated when it has to grow.
// @fn 0x0056AC50 void(ecx,s0,s1,s2)
extern "C" void TextTable_t_ReadKeys_0056AC50(TextKeyTable* self, uint32_t size, const uint8_t* file, int32_t* position)
{
    uint32_t count = size / kTextKeyFileSize;
    if (count > self->count) {
        Mem_Free_00580EF0(self->items);
        self->items = (TextKey*)Mem_Alloc_00580ED0(count * kTextKeyFileSize);
    }
    self->count = count;
    for (uint32_t i = 0; i < size; i++) {
        ((uint8_t*)self->items)[i] = file[*position];
        *position += 1;
    }
}

// Turns the text offsets of the keys into pointers, given where the text was loaded.
// @fn 0x0056ACC0 void(ecx,s0)
extern "C" void TextTable_t_RelocateKeys_0056ACC0(TextKeyTable* self, word_t textBase)
{
    TextKey* key = self->items;
    if (key == nullptr) {
        return;
    }
    for (uint32_t i = 0; i < self->count; i++) {
        key->text += textBase;
        key++;
    }
}

// Reads a TDAT chunk (16-bit characters) in the same way as ReadKeys.
// @fn 0x0056AD80 void(ecx,s0,s1,s2)
extern "C" void TextTable_t_ReadData_0056AD80(TextDataTable* self, uint32_t size, const uint8_t* file, int32_t* position)
{
    int32_t count = (int32_t)(size / 2);
    if (count > self->count) {
        Mem_Free_00580EF0(self->items);
        self->items = (wchar16*)Mem_Alloc_00580ED0((uint32_t)count * 2);
    }
    self->count = count;
    for (uint32_t i = 0; i < size; i++) {
        ((uint8_t*)self->items)[i] = file[*position];
        *position += 1;
    }
}

// Upper case of a character in the current language. English only changes a to z.
// @fn 0x0056ADF0 ax(s0:w)
extern "C" wchar16 ToUpperWide_0056ADF0(wchar16 c)
{
    const wchar16* accented;
    switch (g_LanguageLetter_006A9982) {
    case 'e':
        accented = nullptr;
        break;
    case 'f':
        accented = g_UpperCaseFrench_006A9AB0;
        break;
    case 'g':
    case 'i':
    case 's':
        accented = g_UpperCaseGerman_006A99B0;
        break;
    case 'r':
        accented = g_UpperCaseRussian_006A9BB0;
        break;
    default:
        return c;
    }
    if (c >= 'a' && c <= 'z') {
        return (wchar16)(c - ('a' - 'A'));
    }
    if (accented != nullptr && c >= 0x80 && c <= 0xFF) {
        return accented[c - 0x80];
    }
    return c;
}

// Makes a string upper case in place and returns it.
// @fn 0x0056AEA0 eax(s0)
extern "C" wchar16* StringToUpperWide_0056AEA0(wchar16* text)
{
    for (wchar16* c = text; *c != 0; c++) {
        *c = ToUpperWide_0056ADF0(*c);
    }
    return text;
}

// @fn 0x0056B050 void(s0,s1)
extern "C" void WideStrCpy_0056B050(wchar16* out, const wchar16* text)
{
    while (*text != 0) {
        *out++ = *text++;
    }
    *out = 0;
}

// @fn 0x0056B080 eax(s0)
extern "C" int32_t WideStrLen_0056B080(const wchar16* text)
{
    int32_t length = 0;
    while (text[length] != 0) {
        length++;
    }
    return length;
}

// Compares at most `count` characters: -1, 0 or 1.
// @fn 0x0056B0A0 eax(s0,s1,s2)
extern "C" int32_t WideStrNCmp_0056B0A0(const wchar16* a, const wchar16* b, int32_t count)
{
    for (int32_t i = 0; i < count; i++) {
        if (a[i] != b[i]) {
            return a[i] < b[i] ? -1 : 1;
        }
        if (a[i] == 0) {
            break;
        }
    }
    return 0;
}

// First place where `wanted` occurs in the text, or null. An empty `wanted` is found at the start.
// @fn 0x0056B0F0 eax(s0,s1)
extern "C" const wchar16* WideStrStr_0056B0F0(const wchar16* text, const wchar16* wanted)
{
    if (*wanted == 0) {
        return text;
    }
    int32_t length = WideStrLen_0056B080(wanted);
    for (; *text != 0; text++) {
        if (*text == *wanted && WideStrNCmp_0056B0A0(text, wanted, length) == 0) {
            return text;
        }
    }
    return nullptr;
}

// Copies text and fills the rest with zeros. Writes one character more than `count`.
// @fn 0x0056B160 void(s0,s1,s2)
extern "C" void WideStrNCpyPad_0056B160(wchar16* out, const wchar16* text, int32_t count)
{
    for (; count >= 0; count--) {
        if (*text != 0) {
            *out = *text++;
        } else {
            *out = 0;
        }
        out++;
    }
}

// Pauses or resumes the subtitles, keeping the time already spent on the current one.
// @fn 0x0056B2C0 void(ecx,s0:b)
extern "C" void CSubtitleText_SetPaused_0056B2C0(CSubtitleText* self, bool paused)
{
    int32_t now = Clock_t_GetElapsedMs_004B1840();
    self->paused = paused;
    if (paused) {
        self->pausedElapsed = now - self->startTime;
    } else {
        self->startTime = now - self->pausedElapsed;
    }
}

// Loads the global text file of the current language. False for a language without one.
// @fn 0x0056B340 eax(ecx)
extern "C" int32_t CText_LoadGlobal_0056B340(CText* self)
{
    String_t path;
    String_t_String_t_005FDE20(&path, &g_TextDirectory_0075958C);
    String_t_AppendCString_005FE000(&path, "/");

    const String_t* fileName;
    switch (g_Language_007605DC) {
    case 0:
        fileName = &g_TextFileEnglish_00759704;
        break;
    case 1:
        fileName = &g_TextFileGerman_007595AC;
        break;
    case 2:
        fileName = &g_TextFileFrench_007595DC;
        break;
    case 3:
        fileName = &g_TextFileItalian_007597DC;
        break;
    case 4:
        fileName = &g_TextFileSpanish_00759674;
        break;
    case 6:
        fileName = &g_TextFileLanguage6_00759754;
        break;
    default:
        String_t_Dtor_005FDB40(&path);
        return 0;
    }
    String_t_AppendString_005FE050(&path, fileName);
    int32_t loaded = CText_LoadFile_0056AED0(self, path.text);
    String_t_Dtor_005FDB40(&path);
    return loaded;
}

// Builds "Key Missing:<key>" in a static buffer. Nothing stops a key of more than 9 characters
// from running past the buffer into the upper-case tables.
// @fn 0x0056B4F0 eax(ecx,s0)
extern "C" wchar16* CText_GetMissingKeyText_0056B4F0(CText* self, const char* key)
{
    const wchar16* wideKey = AsciiToWide_0056B9A0(key, (int32_t)strlen(key));
    WideStrCpy_0056B050(g_MissingKeyText_006A9984 + kMissingKeyPrefixChars, wideKey);
    return g_MissingKeyText_006A9984;
}

// The text stored under a key, or null. The duration (optional) is -1 when there is no such key.
// @fn 0x0056B530 eax(ecx,s0,s1)
extern "C" wchar16* CText_Find_0056B530(CText* self, const char* key, int32_t* outDuration)
{
    TextKey* keys = (TextKey*)self->keys;
    if (keys != nullptr) {
        uint16_t last = (uint16_t)((uint16_t)self->keyCount - 1);
        const TextKey* found = TextTable_t_FindKey_0056ACF0(key, keys, 0, last);
        if (found != nullptr) {
            if (outDuration != nullptr) {
                *outDuration = found->duration;
            }
            return (wchar16*)found->text;
        }
    }
    if (outDuration != nullptr) {
        *outDuration = -1;
    }
    return nullptr;
}

// Starts the subtitles with the pause before the first line.
// @fn 0x0056B5A0 void(ecx)
extern "C" void CSubtitleText_Start_0056B5A0(CSubtitleText* self)
{
    self->finished = false;
    self->inPause = true;
    self->lineIndex = 0;
    self->startTime = Clock_t_GetElapsedMs_004B1840();
    self->currentText = CText_Find_0056B530(self, "PAUSE0", &self->duration);
    if (self->currentText == nullptr) {
        self->finished = true;
        self->currentText = (void*)g_EmptyWideString_00663E80;
    }
}

// Moves on to the next line or pause when the current one is over, and returns the text to show.
// The order is PAUSE0, LINE0, PAUSE1, LINE1 and so on until a key is missing.
// @fn 0x0056B5E0 eax(ecx)
extern "C" wchar16* CSubtitleText_Update_0056B5E0(CSubtitleText* self)
{
    if (self->paused) {
        return (wchar16*)self->currentText;
    }
    Clock_t_Tick_004B1870();
    if (self->finished) {
        return (wchar16*)self->currentText;
    }
    int32_t elapsed = Clock_t_GetElapsedMs_004B1840() - self->startTime;
    if (elapsed <= self->duration) {
        return (wchar16*)self->currentText;
    }

    char key[16];
    self->inPause = !self->inPause;
    if (self->inPause) {
        self->lineIndex++;
        sprintf(key, "PAUSE%d", self->lineIndex);
    } else {
        sprintf(key, "LINE%d", self->lineIndex);
    }
    self->currentText = CText_Find_0056B530(self, key, &self->duration);
    self->startTime = Clock_t_GetElapsedMs_004B1840();
    if (self->currentText == nullptr) {
        self->finished = true;
        self->currentText = (void*)g_EmptyWideString_00663E80;
    } else if (self->inPause) {
        self->currentText = (void*)g_EmptyWideString_00663E80;
    }
    return (wchar16*)self->currentText;
}

// Copies the text of a key into `out`. For a missing key it only builds the "Key Missing" text
// and leaves `out` alone, but still returns true.
// @fn 0x0056B6A0 eax(ecx,s0,s1)
extern "C" int32_t CText_CopyText_0056B6A0(CText* self, const char* key, wchar16* out)
{
    const wchar16* text = CText_Find_0056B530(self, key, nullptr);
    if (text != nullptr && *text != 0) {
        WideStrCpy_0056B050(out, text);
    } else {
        CText_GetMissingKeyText_0056B4F0(self, key);
    }
    return 1;
}

// The text of a key as 8-bit characters in a static buffer; empty if there is none.
// @fn 0x0056B6F0 eax(ecx,s0,s1)
extern "C" char* CText_GetTextAscii_0056B6F0(CText* self, const char* key, int32_t* outDuration)
{
    char* text = WideToAscii_0056B960(CText_Find_0056B530(self, key, outDuration));
    if (text == nullptr || *text == '\0') {
        return GetEmptyString_0056B040(key);
    }
    return text;
}

// The text of a key, preferring the PC version stored under "<key>_PC". A missing key gives the
// "Key Missing" text. (_snprintf leaves the name unterminated for keys of 13 characters or more.)
// @fn 0x0056B730 eax(ecx,s0,s1)
extern "C" wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration)
{
    char pcKey[16];
    _snprintf(pcKey, sizeof(pcKey), "%s_PC", key);
    wchar16* text = CText_Find_0056B530(self, pcKey, outDuration);
    if (text != nullptr && *text != 0) {
        return text;
    }
    text = CText_Find_0056B530(self, key, outDuration);
    if (text != nullptr && *text != 0) {
        return text;
    }
    return CText_GetMissingKeyText_0056B4F0(self, key);
}

// @fn 0x0056B8C0 eax(ecx)
extern "C" CSubtitleText* CSubtitleText_Ctor_0056B8C0(CSubtitleText* self)
{
    CText_Ctor_0056B540(self);
    self->finished = false;
    self->paused = false;
    self->lineIndex = 0;
    self->startTime = 0;
    self->pausedElapsed = 0;
    self->duration = 0;
    self->currentText = nullptr;
    self->vtable = (void**)vt_CSubtitleText_0066736C;
    self->inPause = true;
    return self;
}

// @fn 0x0056B940 eax(ecx,s0:b)
extern "C" CSubtitleText* CSubtitleText_ScalarDeletingDtor_0056B940(CSubtitleText* self, uint8_t flags)
{
    CSubtitleText_Dtor_0056B8F0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Narrows text into a static buffer by dropping the high bytes. It does not stop at the
// terminator: it always reads 255 characters, unless the pointer is null.
// @fn 0x0056B960 eax(s0)
extern "C" char* WideToAscii_0056B960(const wchar16* text)
{
    int32_t i = 0;
    while (text != nullptr && i < kNarrowBufferChars) {
        g_NarrowBuffer_007602A8[i] = (char)*text;
        text++;
        i++;
    }
    g_NarrowBuffer_007602A8[i] = '\0';
    return g_NarrowBuffer_007602A8;
}

// Widens `length` characters into a static buffer. Null if there are more than 256.
// @fn 0x0056B9A0 eax(s0,s1)
extern "C" wchar16* AsciiToWide_0056B9A0(const char* text, int32_t length)
{
    if ((int32_t)((uint32_t)length * 2 + 1) > kMaxWideBytes) {
        return nullptr;
    }
    wchar16* out = g_WideBuffer_0075FEA0;
    for (; length > 0; length--) {
        *out++ = (uint8_t)*text++;
    }
    *out = 0;
    return g_WideBuffer_0075FEA0;
}

// Length of the text; 0 for a null pointer, -1 for 514 characters or more.
// @fn 0x0056B9E0 eax(s0)
extern "C" int32_t WideStrLenChecked_0056B9E0(const wchar16* text)
{
    int32_t length = 0;
    while (text != nullptr && length <= kMaxWideChars && *text != 0) {
        length++;
        text++;
    }
    return length < kMaxWideChars ? length : -1;
}

// Joins two strings into `out`.
// @fn 0x0056BA10 void(s0,s1,s2)
extern "C" void WideStrConcat_0056BA10(const wchar16* first, const wchar16* second, wchar16* out)
{
    while (*first != 0) {
        *out++ = *first++;
    }
    while (*second != 0) {
        *out++ = *second++;
    }
    *out = 0;
}

// Copies at most `count` characters. Two quirks: the first character is copied without a check,
// so empty text does not end the copy, and there is no terminator when the count runs out.
// @fn 0x0056BA80 void(s0,s1,s2)
extern "C" void WideStrNCpy_0056BA80(wchar16* out, const wchar16* text, int32_t count)
{
    for (int32_t i = 0; i < count; i++) {
        *out++ = *text++;
        if (*text == 0) {
            *out = 0;
            return;
        }
    }
}

// Bytes the text takes with its terminator, or -1 if it is too long.
// @fn 0x0056BAC0 eax(s0)
extern "C" int32_t WideStrSizeBytes_0056BAC0(const wchar16* text)
{
    int32_t length = WideStrLenChecked_0056B9E0(text);
    if (length == -1) {
        return -1;
    }
    return length * 2 + 2;
}

// @fn 0x005890E0 eax(ecx,s0:b)
extern "C" CTextOverlay* CTextOverlay_ScalarDeletingDtor_005890E0(CTextOverlay* self, uint8_t flags)
{
    CTextOverlay_Dtor_0058A3C0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Takes all four overlays off the screen.
// @fn 0x005895A0 void()
extern "C" void ResetTextOverlays_005895A0()
{
    g_TextOverlayA_006B3FB8.isActive = 0;
    CTextOverlay_SetPriority_0058A0E0(&g_TextOverlayA_006B3FB8, 0);
    g_TextOverlayB_006BA3B8.isActive = 0;
    CTextOverlay_SetPriority_0058A0E0(&g_TextOverlayB_006BA3B8, 0);
    g_SubtitleOverlay_006C07B8.isActive = 0;
    CTextOverlay_SetPriority_0058A0E0(&g_SubtitleOverlay_006C07B8, 0);
    g_SystemOverlay_006C6BB8.isActive = 0;
    CTextOverlay_SetPriority_0058A0E0(&g_SystemOverlay_006C6BB8, 0);
}

// Advances the overlays by the time step, unless the game is paused.
// @fn 0x005895F0 void(s0)
extern "C" void UpdateTextOverlays_005895F0(int32_t timeStepMs)
{
    if (g_Unknown_0075B7D0 != 0) {
        return;
    }
    if (ReturnZero_004E08D0() == 0 && (g_Paused_0078949C != 0 || g_Unknown_0076E5B3) && g_Unknown_0078FB4C == 0) {
        return;
    }

    CTextOverlay_Update_0058A3D0(&g_TextOverlayA_006B3FB8, timeStepMs, 1);
    CTextOverlay_Update_0058A3D0(&g_TextOverlayB_006BA3B8, timeStepMs, 0);
    if (g_SubtitleOverlay_006C07B8.isActive != 0) {
        if (!g_Unknown_00696EE8 && GetCurrentTagText_004C36F0() == 0) {
            g_SubtitleOverlay_006C07B8.isActive = 0;
            CTextOverlay_SetPriority_0058A0E0(&g_SubtitleOverlay_006C07B8, 0);
        } else {
            CTextOverlay_Update_0058A3D0(&g_SubtitleOverlay_006C07B8, timeStepMs, 1);
        }
    }
    CTextOverlay_Update_0058A3D0(&g_SystemOverlay_006C6BB8, timeStepMs, 0);
    Sub_005BB950(g_Unknown_006CCFB8);
}
