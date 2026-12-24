// CIniFileHandler: the reader for the longest menu item line, that of a brightness slider.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/String_t.h"

extern "C" {
void CIniFileHandler_ReadQuotedString_0053BF40(CIniFileHandler* self, String_t* string);
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);
}
// @abi 0x0053BF40 void(ecx,s0)
// @abi 0x0053B4C0 eax(ecx,s0,s1)

static inline bool AtBlank(const CIniFileHandler* self)
{
    char c = self->line[self->tokenPosition];
    return c == ' ' || c == '\t';
}

static inline void SkipBlanks(CIniFileHandler* self)
{
    while (AtBlank(self)) {
        self->tokenPosition++;
    }
}

// Reads an "x,y" pair and moves to the blank that ends it. Like the original it does not
// stop at the end of the line.
static inline void ReadPair(CIniFileHandler* self, Vec2* pair)
{
    CIniFileHandler_ReadFloat2_0053B4C0(self, &pair->x, &pair->y);
    SkipBlanks(self);
    while (!AtBlank(self)) {
        self->tokenPosition++;
    }
}

// Reads a SLIDER_BRIGHT line: name, position, text key, five more pairs and the next page.
// @fn 0x0053C890 void(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8)
extern "C" void CIniFileHandler_ReadLongItemLine_0053C890(CIniFileHandler* self, String_t* name, Vec2* position,
                                                          String_t* textKey, Vec2* barPosition,
                                                          Vec2* sampleBoxPosition, Vec2* sampleBoxSize,
                                                          Vec2* secondBoxPosition, Vec2* secondBoxSize,
                                                          String_t* nextPageName)
{
    CIniFileHandler_ReadQuotedString_0053BF40(self, name);
    SkipBlanks(self);
    ReadPair(self, position);
    CIniFileHandler_ReadQuotedString_0053BF40(self, textKey);
    SkipBlanks(self);
    ReadPair(self, barPosition);
    ReadPair(self, sampleBoxPosition);
    ReadPair(self, sampleBoxSize);
    ReadPair(self, secondBoxPosition);
    ReadPair(self, secondBoxSize);
    CIniFileHandler_ReadQuotedString_0053BF40(self, nextPageName);
}
