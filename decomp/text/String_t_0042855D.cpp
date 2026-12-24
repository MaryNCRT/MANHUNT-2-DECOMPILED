// The game's string class String_t, and a few small text helpers that sit beside it: overlay
// start-up, the subtitle bounding box, and the static text objects' construction and destruction.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/Rect2D_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextTable_t.h"

// One slot of the on-screen string list (at +8 in CScreenStringsOverlay). Only the string is known so far.
struct ScreenString_t {
    uint8_t unk_0[0xC];
    String_t text;
};
MH2_OFFSET(ScreenString_t, text, 0xC);
MH2_SIZE(ScreenString_t, 0x14);

extern "C" {
int32_t CTextOverlay_InitDefaults_0058A260(CTextOverlay* self);
int32_t CTextOverlay_SetText_0058B2B0(CTextOverlay* self, const int16_t* text, int32_t playSound, int32_t displayTimeMs);
int16_t* CText_GetText_0056B730(CText* self, const char* key, int32_t a2);
void TextTable_t_Free_0056AC20(TextTable_t* self);
word_t Mem_Alloc_00580ED0(word_t size);
void* String_t_String_t_005FDA60(String_t* self);
void String_t_Dtor_005FDB40(String_t* self);
void String_t_Append_005FDF40(String_t* self, int32_t length, const char* text);
void StaticDtorScreenStrings_00636B70();

extern CText g_LevelText_0075FC88;
extern CText g_GlobalText_0075FC9C;
extern ScreenString_t g_ScreenStrings_006CCFC0[128];
extern char g_EmptyString_00797F4C[];  // what a String_t without a buffer points at; [0] is the terminator
extern uint8_t vt_CText_00665598[];
}
// @abi 0x0058A260 eax(ecx)
// @abi 0x0058B2B0 eax(ecx,s0,s1,s2)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x0056AC20 void(ecx)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005FDF40 void(ecx,s0,s1)

// Marks the overlay inactive and gives it its default settings. True if that worked.
// @fn 0x0042855D eax(ecx)
extern "C" int32_t CTextOverlay_Init_0042855D(CTextOverlay* self)
{
    self->isActive = 0;
    return CTextOverlay_InitDefaults_0058A260(self) != 0;
}

// Shows the localised text stored under a key. False if the key has no text.
// @fn 0x0058B360 eax(ecx,s0,s1)
extern "C" int32_t CTextOverlay_SetTextByKey_0058B360(CTextOverlay* self, const char* key, int32_t playSound)
{
    const int16_t* text = CText_GetText_0056B730(&g_GlobalText_0075FC9C, key, 0);
    if (text == nullptr || *text == 0) {
        return 0;
    }
    CTextOverlay_SetText_0058B2B0(self, text, playSound, -1);
    return 1;
}

// True if the string equals a C string. The comparison also ends, as equal, once it has gone
// past the stored length and its terminator.
// @fn 0x005FDA80 al(ecx,s0)
extern "C" bool String_t_Equals_005FDA80(String_t* self, const char* other)
{
    const char* text = self->text;
    int32_t i = 0;
    do {
        char c = other[i];
        if (text[i] != c) {
            return false;
        }
        i++;
        if (c == '\0') {
            break;
        }
    } while (i <= self->length + 1);
    return true;
}

// True if the string starts with the first `count` characters of a C string.
// Original bug: it compares count + 1 characters.
// @fn 0x005FDAC0 al(ecx,s0,s1)
extern "C" bool String_t_EqualsN_005FDAC0(String_t* self, const char* other, int32_t count)
{
    if (count > self->length) {
        return false;
    }
    const char* text = self->text;
    int32_t i = 0;
    do {
        if (text[i] != other[i]) {
            return false;
        }
        i++;
    } while (i <= count);
    return true;
}

// strcmp against a C string: -1, 0 or 1.
// @fn 0x005FDB10 eax(ecx,s0)
extern "C" int32_t String_t_Compare_005FDB10(String_t* self, const char* other)
{
    const uint8_t* a = (const uint8_t*)self->text;
    const uint8_t* b = (const uint8_t*)other;
    while (*a == *b) {
        if (*a == 0) {
            return 0;
        }
        a++;
        b++;
    }
    return *a < *b ? -1 : 1;
}

// Index of the first occurrence of a character (the terminator counts), or -1.
// @fn 0x005FDB80 eax(ecx,s0:b)
extern "C" int32_t String_t_IndexOf_005FDB80(String_t* self, char c)
{
    int32_t length = self->length;
    for (int32_t i = 0; i <= length; i++) {
        if (self->text[i] == c) {
            return i;
        }
    }
    return -1;
}

// First occurrence of a C string inside the string, or null.
// @fn 0x005FDBB0 eax(ecx,s0)
extern "C" char* String_t_Find_005FDBB0(String_t* self, const char* what)
{
    return strstr(self->text, what);
}

// Converts to upper case, terminator included.
// @fn 0x005FDBD0 void(ecx)
extern "C" void String_t_ToUpper_005FDBD0(String_t* self)
{
    for (int32_t i = 0; i <= self->length; i++) {
        char upper = (char)toupper((signed char)self->text[i]);
        self->text[i] = upper;
    }
}

// Converts to lower case, terminator included.
// @fn 0x005FDC10 void(ecx)
extern "C" void String_t_ToLower_005FDC10(String_t* self)
{
    for (int32_t i = 0; i <= self->length; i++) {
        char lower = (char)tolower((signed char)self->text[i]);
        self->text[i] = lower;
    }
}

// Writes one character. Writing past the end moves the length to that index
// (so the character just written is not counted, and no terminator is added).
// @fn 0x005FDC50 void(ecx,s0,s1:b)
extern "C" void String_t_SetCharAt_005FDC50(String_t* self, int32_t index, char c)
{
    self->text[index] = c;
    if (index > self->length) {
        self->length = (int16_t)index;
    }
}

// Cuts the string down to at most maxLength characters.
// @fn 0x005FDC70 void(ecx,s0)
extern "C" void String_t_Truncate_005FDC70(String_t* self, int32_t maxLength)
{
    if (self->length > maxLength) {
        self->length = (int16_t)maxLength;
        self->text[maxLength] = g_EmptyString_00797F4C[0];
    }
}

// Replaces the buffer with an empty one that holds at least `length` characters, in blocks
// of 32 bytes. A length of 0 only frees the old buffer.
// @fn 0x005FDC90 void(ecx,s0)
extern "C" void String_t_Allocate_005FDC90(String_t* self, int32_t length)
{
    if (length == 0) {
        String_t_Dtor_005FDB40(self);
        return;
    }
    if (self->capacity != 0) {
        String_t_Dtor_005FDB40(self);
    }
    uint32_t size = ((uint32_t)length + 32) & ~31u;
    self->text = (char*)Mem_Alloc_00580ED0(size);
    self->length = 0;
    self->capacity = (int16_t)(size - 1);
    self->text[0] = g_EmptyString_00797F4C[0];
    self->text[length] = g_EmptyString_00797F4C[0];
}

// Copies `length` characters in, growing the buffer if it is too small.
// @fn 0x005FDCF0 void(ecx,s0,s1)
extern "C" void String_t_Assign_005FDCF0(String_t* self, int32_t length, const char* text)
{
    if (self->capacity < length) {
        String_t_Dtor_005FDB40(self);
        String_t_Allocate_005FDC90(self, length);
    }
    memcpy(self->text, text, (uint32_t)length);
    self->length = (int16_t)length;
    self->text[length] = g_EmptyString_00797F4C[0];
}

// Replaces the string with two pieces of text joined together.
// @fn 0x005FDD90 void(ecx,s0,s1,s2,s3)
extern "C" void String_t_AssignConcat_005FDD90(String_t* self, int32_t lengthA, const char* textA, int32_t lengthB, const char* textB)
{
    String_t_Dtor_005FDB40(self);
    int32_t total = lengthA + lengthB;
    if (total == 0) {
        return;
    }
    String_t_Allocate_005FDC90(self, total);
    memcpy(self->text, textA, (uint32_t)lengthA);
    memcpy(self->text + lengthA, textB, (uint32_t)lengthB);
    self->length = (int16_t)total;
    self->text[(int16_t)total] = g_EmptyString_00797F4C[0];
}

// Constructor from a C string.
// @fn 0x005FDE50 eax(ecx,s0)
extern "C" String_t* String_t_String_t_005FDE50(String_t* self, const char* text)
{
    self->text = g_EmptyString_00797F4C;
    self->length = 0;
    self->capacity = 0;
    String_t_Assign_005FDCF0(self, (int32_t)strlen(text), text);
    return self;
}

// operator+(String_t, const char*): builds the joined string in `result`.
// @fn 0x005FDEC0 eax(s0,s1,s2)
extern "C" String_t* ConcatStringCString_005FDEC0(String_t* result, const String_t* left, const char* right)
{
    String_t_String_t_005FDA60(result);
    int32_t rightLength = (int32_t)strlen(right);
    String_t_AssignConcat_005FDD90(result, left->length, left->text, rightLength, right);
    return result;
}

// operator+(const char*, String_t): builds the joined string in `result`.
// @fn 0x005FDF00 eax(s0,s1,s2)
extern "C" String_t* ConcatCStringString_005FDF00(String_t* result, const char* left, const String_t* right)
{
    String_t_String_t_005FDA60(result);
    int32_t leftLength = (int32_t)strlen(left);
    String_t_AssignConcat_005FDD90(result, leftLength, left, right->length, right->text);
    return result;
}

// operator+=(const char*)
// @fn 0x005FE000 eax(ecx,s0)
extern "C" String_t* String_t_AppendCString_005FE000(String_t* self, const char* text)
{
    String_t_Append_005FDF40(self, (int32_t)strlen(text), text);
    return self;
}

// operator+=(char)
// @fn 0x005FE030 eax(ecx,s0:b)
extern "C" String_t* String_t_AppendChar_005FE030(String_t* self, char c)
{
    String_t_Append_005FDF40(self, 1, &c);
    return self;
}

// Grows the rectangle so that it covers the given one, and marks it valid.
// @fn 0x0060EDD0 void(ecx,s0,s1,s2,s3)
extern "C" void Rect2D_t_Include_0060EDD0(Rect2D_t* self, float left, float top, float right, float bottom)
{
    self->valid = 1;
    self->minX = self->minX > left ? left : self->minX;
    self->minY = self->minY > top ? top : self->minY;
    self->maxX = self->maxX < right ? right : self->maxX;
    self->maxY = self->maxY < bottom ? bottom : self->maxY;
}

// Static constructor of the on-screen string list: 128 empty strings with room for 256 characters.
// @fn 0x00634970 void()
extern "C" void StaticInitScreenStrings_00634970()
{
    for (int32_t i = 0; i < 128; i++) {
        String_t* text = &g_ScreenStrings_006CCFC0[i].text;
        String_t_String_t_005FDA60(text);
        String_t_Allocate_005FDC90(text, 256);
    }
    atexit(StaticDtorScreenStrings_00636B70);
}

// Static destructor of the global text. The tables are freed twice, once by the CText
// destructor's body and once by the destructors of its members; the second time does nothing.
// @fn 0x00636940 void()
extern "C" void StaticDtorGlobalText_00636940()
{
    CText* text = &g_GlobalText_0075FC9C;
    TextTable_t* keys = (TextTable_t*)&text->keys;
    TextTable_t* data = (TextTable_t*)&text->data;
    text->vtable = (void**)vt_CText_00665598;
    TextTable_t_Free_0056AC20(data);
    TextTable_t_Free_0056AC20(keys);
    TextTable_t_Free_0056AC20(data);
    TextTable_t_Free_0056AC20(keys);
}

// Static destructor of the level text; the same as for the global text.
// @fn 0x00636980 void()
extern "C" void StaticDtorLevelText_00636980()
{
    CText* text = &g_LevelText_0075FC88;
    TextTable_t* keys = (TextTable_t*)&text->keys;
    TextTable_t* data = (TextTable_t*)&text->data;
    text->vtable = (void**)vt_CText_00665598;
    TextTable_t_Free_0056AC20(data);
    TextTable_t_Free_0056AC20(keys);
    TextTable_t_Free_0056AC20(data);
    TextTable_t_Free_0056AC20(keys);
}
