// CIniFileHandler value readers, and a few methods of the file streams.
//
// Each reader parses the current line from the token position. Only SkipBlanks and the
// readers that take a word plus something else move the position; the others leave that to
// their callers. A value that does not parse is left as it was, unless noted.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CompressedMemoryStream.h"
#include "mh2/classes/WindowsBufferedStream.h"

extern "C" {
// C library, not in mh2/crt.h yet
int feof(void* file);
int fseek(void* file, long offset, int origin);
long ftell(void* file);
size_t fread(void* buffer, size_t size, size_t count, void* file);

void Sub_0053AF10(CIniFileHandler* self);  // destructor
void CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
void CIniFileHandler_ReadCString_0053B6F0(CIniFileHandler* self, char* text);
void CStrId_t_SetString_005FDD60(void* self, const char* text);
void Mem_Free_00580EF0(void* memory);
}

enum { kSeekStart = 0, kSeekEnd = 2 };

static inline const char* CurrentToken(const CIniFileHandler* self)
{
    return self->line + self->tokenPosition;
}

static inline bool IsBlank(char c)
{
    return c == ' ' || c == '\t';
}

// Moves past leading blanks and the word after them, to the blank that ends the word.
// Like the original it does not stop at the end of the line.
static inline void SkipWord(CIniFileHandler* self)
{
    while (IsBlank(*CurrentToken(self))) {
        self->tokenPosition++;
    }
    while (!IsBlank(*CurrentToken(self))) {
        self->tokenPosition++;
    }
}

// Reads a flag written as a number or as TRUE / FALSE.
// @fn 0x0053B390 void(ecx,s0)
extern "C" void CIniFileHandler_ReadBool2_0053B390(CIniFileHandler* self, bool* result)
{
    // The original never sets this; its stack slot holds the (non-zero) self pointer, so
    // an empty line or an unknown word reads as true.
    int32_t value = 1;
    if (sscanf(CurrentToken(self), "%d", &value) == 0) {
        sscanf(CurrentToken(self), "%s", self->buffer);
        if (strcmp(self->buffer, "FALSE") == 0) {
            value = 0;
        } else if (strcmp(self->buffer, "TRUE") == 0) {
            value = 1;
        }
    }
    *result = value != 0;
}

// Reads three numbers as flags. A number that is missing leaves its flag to chance.
// @fn 0x0053B430 void(ecx,s0,s1,s2)
extern "C" void CIniFileHandler_ReadBool3_0053B430(CIniFileHandler* self, bool* a, bool* b, bool* c)
{
    int32_t values[3];
    sscanf(CurrentToken(self), "%d,%d,%d", &values[0], &values[1], &values[2]);
    *a = values[0] != 0;
    *b = values[1] != 0;
    *c = values[2] != 0;
}

// Reads a vector. Returns the number of values read plus the two commas.
// @fn 0x0053B490 eax(ecx,s0,s1,s2)
extern "C" int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z)
{
    return sscanf(CurrentToken(self), "%f,%f,%f", x, y, z) + 2;
}

// Reads two floats. Returns the number of characters used, 0 if they did not both parse.
// @fn 0x0053B4C0 eax(ecx,s0,s1)
extern "C" int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b)
{
    int32_t charactersUsed = 0;
    sscanf(CurrentToken(self), "%f,%f%n", a, b, &charactersUsed);
    return charactersUsed;
}

// @fn 0x0053B500 void(ecx,s0,s1,s2,s3)
extern "C" void CIniFileHandler_ReadInt4_0053B500(CIniFileHandler* self, int32_t* a, int32_t* b, int32_t* c, int32_t* d)
{
    sscanf(CurrentToken(self), "%d,%d,%d,%d", a, b, c, d);
}

// Reads four numbers into bytes, for example a colour. A missing number leaves its byte to chance.
// @fn 0x0053B530 void(ecx,s0,s1,s2,s3)
extern "C" void CIniFileHandler_ReadByte4_0053B530(CIniFileHandler* self, uint8_t* a, uint8_t* b, uint8_t* c, uint8_t* d)
{
    int32_t values[4];
    sscanf(CurrentToken(self), "%d,%d,%d,%d", &values[0], &values[1], &values[2], &values[3]);
    *a = (uint8_t)values[0];
    *b = (uint8_t)values[1];
    *c = (uint8_t)values[2];
    *d = (uint8_t)values[3];
}

// Reads three integers. Unlike ReadInt4, a missing number overwrites its result with garbage.
// @fn 0x0053B590 void(ecx,s0,s1,s2)
extern "C" void CIniFileHandler_ReadInt3_0053B590(CIniFileHandler* self, int32_t* a, int32_t* b, int32_t* c)
{
    int32_t values[3];
    sscanf(CurrentToken(self), "%d,%d,%d", &values[0], &values[1], &values[2]);
    *a = values[0];
    *b = values[1];
    *c = values[2];
}

// @fn 0x0053B5E0 void(ecx,s0,s1)
extern "C" void CIniFileHandler_ReadFloatPair_0053B5E0(CIniFileHandler* self, float* a, float* b)
{
    sscanf(CurrentToken(self), "%f,%f", a, b);
}

// @fn 0x0053B610 void(ecx,s0,s1,s2)
extern "C" void CIniFileHandler_ReadFloat3_0053B610(CIniFileHandler* self, float* a, float* b, float* c)
{
    sscanf(CurrentToken(self), "%f,%f,%f", a, b, c);
}

// @fn 0x0053B640 void(ecx,s0,s1,s2,s3)
extern "C" void CIniFileHandler_ReadFloat4_0053B640(CIniFileHandler* self, float* a, float* b, float* c, float* d)
{
    sscanf(CurrentToken(self), "%f,%f,%f,%f", a, b, c, d);
}

// Reads twelve floats and an integer.
// @fn 0x0053B670 void(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12)
extern "C" void CIniFileHandler_ReadFloat12Int_0053B670(CIniFileHandler* self,
    float* f0, float* f1, float* f2, float* f3, float* f4, float* f5,
    float* f6, float* f7, float* f8, float* f9, float* f10, float* f11, int32_t* number)
{
    sscanf(CurrentToken(self), "%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%d",
        f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, number);
}

// @fn 0x0053B6D0 void(ecx,s0)
extern "C" void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value)
{
    sscanf(CurrentToken(self), "%d", value);
}

// Reads one word into a buffer of the caller's, with no length limit.
// @fn 0x0053B6F0 void(ecx,s0)
extern "C" void CIniFileHandler_ReadCString_0053B6F0(CIniFileHandler* self, char* text)
{
    sscanf(CurrentToken(self), "%s", text);
}

// Reads two words separated by blanks.
// @fn 0x0053B710 void(ecx,s0,s1)
extern "C" void CIniFileHandler_ReadCString2_0053B710(CIniFileHandler* self, char* first, char* second)
{
    CIniFileHandler_ReadCString_0053B6F0(self, first);
    SkipWord(self);
    CIniFileHandler_ReadCString_0053B6F0(self, second);
}

// Reads three words separated by blanks.
// @fn 0x0053B770 void(ecx,s0,s1,s2)
extern "C" void CIniFileHandler_ReadCString3_0053B770(CIniFileHandler* self, char* first, char* second, char* third)
{
    CIniFileHandler_ReadCString_0053B6F0(self, first);
    SkipWord(self);
    CIniFileHandler_ReadCString_0053B6F0(self, second);
    SkipWord(self);
    CIniFileHandler_ReadCString_0053B6F0(self, third);
}

// Reads a word and the integer after it.
// @fn 0x0053B830 void(ecx,s0,s1)
extern "C" void CIniFileHandler_ReadCStringInt_0053B830(CIniFileHandler* self, char* text, int32_t* value)
{
    CIniFileHandler_ReadCString_0053B6F0(self, text);
    SkipWord(self);
    CIniFileHandler_ReadInt_0053B6D0(self, value);
}

// Reads a word and the float after it.
// @fn 0x0053B890 void(ecx,s0,s1)
extern "C" void CIniFileHandler_ReadCStringFloat_0053B890(CIniFileHandler* self, char* text, float* value)
{
    CIniFileHandler_ReadCString_0053B6F0(self, text);
    SkipWord(self);
    CIniFileHandler_ReadFloat_0053B260(self, value);
}

// Reads one word into a string object, by way of the handler's own buffer.
// @fn 0x0053B8F0 void(ecx,s0)
extern "C" void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string)
{
    sscanf(CurrentToken(self), "%s", self->buffer);
    CStrId_t_SetString_005FDD60(string, self->buffer);
}

// Reads the nine floats of a camera spline key (a VECPAIR line): the time, two vectors and two
// more numbers. The vectors go to key[1..3] and key[5..7] with x negated and y and z swapped.
// @fn 0x0053B920 void(ecx,s0)
extern "C" void CIniFileHandler_ReadSplineKey_0053B920(CIniFileHandler* self, float* key)
{
    sscanf(CurrentToken(self), "%f %f %f %f %f %f %f %f %f",
        &key[0], &key[1], &key[3], &key[2], &key[5], &key[7], &key[6], &key[9], &key[11]);
    key[1] = -key[1];
    key[5] = -key[5];
}

// Reads three pairs of floats.
// @fn 0x0053B970 void(ecx,s0,s1,s2)
extern "C" void CIniFileHandler_ReadFloatPair3_0053B970(CIniFileHandler* self, float* first, float* second, float* third)
{
    sscanf(CurrentToken(self), "%f,%f %f,%f %f,%f",
        &first[0], &first[1], &second[0], &second[1], &third[0], &third[1]);
}

// Moves the token position past spaces and tabs.
// @fn 0x0053B9B0 void(ecx)
extern "C" void CIniFileHandler_SkipBlanks_0053B9B0(CIniFileHandler* self)
{
    while (IsBlank(*CurrentToken(self))) {
        self->tokenPosition++;
    }
}

// @fn 0x0053BA50 al(ecx)
extern "C" bool CompressedMemoryStream_IsEOF_0053BA50(CompressedMemoryStream* self)
{
    return self->position >= self->size;
}

// A stream without a file counts as ended.
// @fn 0x0053BBB0 al(ecx)
extern "C" bool WindowsBufferedStream_IsEOF_0053BBB0(WindowsBufferedStream* self)
{
    if (self->file == nullptr) {
        return true;
    }
    return feof(self->file) != 0;
}

// Finds the file's size by seeking to its end, then goes back to where it was.
// @fn 0x0053BBD0 eax(ecx)
extern "C" int32_t WindowsBufferedStream_GetSize_0053BBD0(WindowsBufferedStream* self)
{
    if (self->file == nullptr) {
        return 0;
    }
    int32_t position = (int32_t)ftell(self->file);
    fseek(self->file, 0, kSeekEnd);
    int32_t size = (int32_t)ftell(self->file);
    fseek(self->file, position, kSeekStart);
    return size;
}

// Returns the number of bytes read.
// @fn 0x0053BC20 eax(ecx,s0,s1)
extern "C" uint32_t WindowsBufferedStream_Read_0053BC20(WindowsBufferedStream* self, void* buffer, uint32_t size)
{
    if (self->file == nullptr) {
        return 0;
    }
    return (uint32_t)fread(buffer, 1, size, self->file);
}

// Goes to a position counted from the start of the file. Does not check that a file is open.
// @fn 0x0053BC50 void(ecx,s0)
extern "C" void WindowsBufferedStream_Seek_0053BC50(WindowsBufferedStream* self, int32_t position)
{
    fseek(self->file, position, kSeekStart);
}

// Deletes the stream through its virtual destructor (slot 0).
// @fn 0x0053BC70 void(ecx)
extern "C" void BufferedStream_Close_0053BC70(BufferedStream* self)
{
    if (self != nullptr) {
        CallThis<void>(VFUNC(self, 0x0), self, (int32_t)1);
    }
}

// Destroys the handler, and frees it when bit 0 of the flags is set.
// @fn 0x0053BDC0 eax(ecx,s0:b)
extern "C" CIniFileHandler* CIniFileHandler_ScalarDeletingDtor_0053BDC0(CIniFileHandler* self, uint8_t flags)
{
    Sub_0053AF10(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}
