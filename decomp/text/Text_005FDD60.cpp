// Text drawing helpers: wide/narrow string conversion, font and colour state, measuring and
// printing strings, level titles, and the two status lines of the message screen.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/String_t.h"

// Text is stored as 16-bit characters.
typedef uint16_t wchar16;

struct TextColour {
    int32_t red;
    int32_t green;
    int32_t blue;
    int32_t alpha;
};
MH2_SIZE(TextColour, 0x10);

enum {
    kNumFonts = 4,
    kNumFrontendColours = 43,
    kMaxNarrowText = 0x100,   // longest string the 8-bit helpers accept
    kWideBufferChars = 258,
    kLevelKeyChars = 12,
};

extern "C" {
// @abi 0x005FDCF0 void(ecx,s0,s1)
void String_t_Assign_005FDCF0(String_t* self, int32_t length, const char* text);
void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, int32_t priority);
// @abi 0x0058B2B0 eax(ecx,s0,s1,s2)
int32_t CTextOverlay_SetText_0058B2B0(CTextOverlay* self, const wchar16* text, int32_t playSound, int32_t displayTimeMs);
// @abi 0x0056B730 eax(ecx,s0,s1)
wchar16* CText_GetText_0056B730(CText* self, const char* key, word_t a2);
word_t SetCurrentTagText_004C36E0(word_t isTagText);
void SetPaletteEntry_0053E510(TextColour* palette, int32_t index, int32_t red, int32_t green, int32_t blue, int32_t alpha);
void SetTextColour_0053F490(int32_t red, int32_t green, int32_t blue, int32_t alpha);
// @abi 0x00580E30 eax()
Heap_t* GetHeap_00580E30();
// @abi 0x00580D80 void(ecx,s0)
void Heap_t_Free_00580D80(Heap_t* self, void* block);
word_t Sub_00547DC0();
// @abi 0x0053FD20 void(s0,s1,s2:b)
void PrintChar_0053FD20(const wchar16* character, int32_t measureMode, bool drawMissing);
// @abi 0x0053FF40 eax(s0,s1,s2,s3)
int32_t ParsePrintCommand_0053FF40(wchar16* text, int32_t* index, int32_t length, int32_t measuring);
// @abi 0x00543340 st0(s0,s1,s2,s3,s4,s5:b,s6:b)
float MeasureText_00543340(const wchar16* text, int32_t start, int32_t end, float scale, int32_t font, bool scaleForLanguage, bool a7);
// @abi 0x00544180 void(s0,s1,s2,s3,s4,s5,s6,s7:b)
void PrintText_00544180(const wchar16* text, float x, float y, float scaleX, float scaleY, float a6, int32_t font, bool scaleForLanguage);
// @abi 0x00609AE0 void(s0)
void CIm_t_BeginQuads2D_00609AE0(void* texture);
// @abi 0x00608730 void(s0,s1)
void CIm_t_Flush2D_00608730(word_t a1, word_t a2);
// @abi 0x00547320 al(s0,s1,s2,s3)
bool GetLevelTextKeys_00547320(int32_t level, char* numberKey, char* nameKey, int32_t keySize);
// @abi 0x0056BA10 void(s0,s1,s2)
void WideStrConcat_0056BA10(const wchar16* first, const wchar16* second, wchar16* out);
// @abi 0x0056B9A0 eax(s0,s1)
wchar16* AsciiToWide_0056B9A0(const char* text, int32_t length);
int vsprintf(char* out, const char* format, __builtin_va_list args);

extern CTextOverlay* g_SubtitleOverlay_006F9D70;
extern CText g_LevelText_0075FC88;
extern CText g_GlobalText_0075FC9C;
extern int32_t g_SubtitlesEnabled_007605E4;
extern int32_t g_Language_007605DC;
extern int32_t g_LevelSettings_00789510;
extern int32_t g_Unknown_007894A4;
extern float g_AspectScale_0075A944;

extern const char* g_FrontendColourNames_006A3CF8[kNumFrontendColours];
extern TextColour g_Palette_0075AE30[kNumFrontendColours];
extern TextColour g_TextCornerColours_0075B650[4];
extern bool g_InlineColoursEnabled_006A320C;

extern void* g_FontGlyphs_0075ADA0[kNumFonts];
extern void* g_FontCharMaps_0075ADB0[kNumFonts];
extern int32_t g_FontForStyle_0075ADE0[];
extern void* g_FontTextures_0075BFEC[kNumFonts];
extern int32_t g_CurrentFont_0075AD9C;
extern int32_t g_TextDrawingOff_0075B630;
extern int32_t g_TextStyle_0075B64C;

extern const char* g_ScriptCursor_0075B0E0;
extern int32_t g_SkippingSpaces_0075B560;

extern char g_TextScratch_00759840[];
extern wchar16 g_LevelTitle_0075A998[];
extern wchar16 g_EmptyLevelName_0075CA08[];
extern char g_StatusLine1_0075CAD0[];
extern char g_StatusLine2_0075CCD0[];
extern int32_t g_ShowStatusLine1_0075CD30;
extern int32_t g_ShowStatusLine2_0075CD34;
}

// Replaces the string with a copy of a zero-terminated one.
// @fn 0x005FDD60 eax(ecx,s0)
extern "C" String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text)
{
    String_t_Assign_005FDCF0(self, (int32_t)strlen(text), text);
    return self;
}

// Takes the current subtitle off the screen.
// @fn 0x007D50B0 void()
extern "C" void SubtitleManager_t_ClearCurrent_007D50B0()
{
    CTextOverlay* overlay = g_SubtitleOverlay_006F9D70;
    overlay->isActive = 0;
    CTextOverlay_SetPriority_0058A0E0(overlay, 0);
}

// Shows the level text with this key as a subtitle, if subtitles are on.
// @fn 0x004212F0 eax(s0)
extern "C" int32_t ShowSubtitle_004212F0(const char* key)
{
    if (g_SubtitlesEnabled_007605E4 == 0 || key == nullptr || *key == '\0') {
        return 0;
    }
    const wchar16* text = CText_GetText_0056B730(&g_LevelText_0075FC88, key, 0);
    if (text == nullptr) {
        return 0;
    }
    SetCurrentTagText_004C36E0(1);
    return CTextOverlay_SetText_0058B2B0(g_SubtitleOverlay_006F9D70, text, 0, -1);
}

// Languages 1 to 4 have longer words than English and get smaller text.
// @fn 0x0053D900 st0()
extern "C" float GetLanguageTextScale_0053D900()
{
    switch (g_Language_007605DC) {
    case 1:
    case 2:
    case 3:
    case 4:
        return 0.75f;
    default:
        return 0.9f;
    }
}

// Sets the palette colour with this FE_COL_* name; false when there is no such name.
// @fn 0x0053E540 al(s0,s1,s2,s3,s4)
extern "C" bool SetFrontendColourByName_0053E540(const char* name, int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    for (int32_t i = 0; i < kNumFrontendColours; i++) {
        if (strcmp(g_FrontendColourNames_006A3CF8[i], name) == 0) {
            SetPaletteEntry_0053E510(g_Palette_0075AE30, i, red, green, blue, alpha);
            return true;
        }
    }
    return false;
}

// Frees the glyph and character map tables of every font. The pointers are left as they are.
// @fn 0x0053EC00 void()
extern "C" void FreeFonts_0053EC00()
{
    for (int32_t font = 0; font < kNumFonts; font++) {
        void* glyphs = g_FontGlyphs_0075ADA0[font];
        if (glyphs != nullptr) {
            Heap_t_Free_00580D80(GetHeap_00580E30(), glyphs);
        }
        void* charMap = g_FontCharMaps_0075ADB0[font];
        if (charMap != nullptr) {
            Heap_t_Free_00580D80(GetHeap_00580E30(), charMap);
        }
    }
}

// @fn 0x0053EC40 al()
extern "C" bool Sub_0053EC40()
{
    if (g_LevelSettings_00789510 == 0 || g_Unknown_007894A4 != 0) {
        return false;
    }
    return (int32_t)Sub_00547DC0() != 0;
}

// Joins two bytes into a 16-bit character.
// @fn 0x0053EC80 ax(s0:b,s1:b)
extern "C" wchar16 MakeWideChar_0053EC80(uint8_t low, uint8_t high)
{
    return (wchar16)(low | (high << 8));
}

// Number of characters before the terminator.
// @fn 0x0053EC90 eax(s0)
extern "C" int32_t WideStrLen_0053EC90(const wchar16* text)
{
    int32_t length = 0;
    while (text[length] != 0) {
        length++;
    }
    return length;
}

// Widens an 8-bit string.
// @fn 0x0053ECB0 void(s0,s1)
extern "C" void CharToWide_0053ECB0(wchar16* out, const char* text)
{
    int32_t length = (int32_t)strlen(text);
    for (int32_t i = 0; i < length; i++) {
        out[i] = MakeWideChar_0053EC80((uint8_t)text[i], 0);
    }
    out[length] = 0;
}

// Narrows a wide string; characters that do not fit in a byte become 1.
// @fn 0x0053ED10 void(s0,s1)
extern "C" void WideToChar_0053ED10(char* out, const wchar16* text)
{
    int32_t length = WideStrLen_0053EC90(text);
    for (int32_t i = 0; i < length; i++) {
        if (text[i] > 0xFF) {
            out[i] = 1;
        } else {
            out[i] = (char)text[i];
        }
    }
    out[length] = '\0';
}

// Copies a wide string with its terminator.
// @fn 0x0053ED60 void(s0,s1)
extern "C" void WideStrCpy_0053ED60(wchar16* out, const wchar16* text)
{
    int32_t length = WideStrLen_0053EC90(text);
    for (int32_t i = 0; i < length; i++) {
        out[i] = text[i];
    }
    out[length] = 0;
}

// Moves the script cursor past the current word and the spaces after it.
// @fn 0x0053F310 void()
extern "C" void TextScript_SkipToken_0053F310()
{
    g_SkippingSpaces_0075B560 = 0;
    while (*g_ScriptCursor_0075B0E0 != ' ' && *g_ScriptCursor_0075B0E0 != '\0') {
        g_ScriptCursor_0075B0E0++;
    }
    g_SkippingSpaces_0075B560 = 1;
    while (*g_ScriptCursor_0075B0E0 == ' ') {
        g_ScriptCursor_0075B0E0++;
    }
    g_SkippingSpaces_0075B560 = 0;
}

// Picks a palette colour for each corner of the characters drawn next.
// @fn 0x0053F3B0 void(s0,s1,s2,s3)
extern "C" void SetTextColourIndices_0053F3B0(int32_t corner0, int32_t corner1, int32_t corner2, int32_t corner3)
{
    g_TextCornerColours_0075B650[0] = g_Palette_0075AE30[corner0];
    g_TextCornerColours_0075B650[1] = g_Palette_0075AE30[corner1];
    g_TextCornerColours_0075B650[2] = g_Palette_0075AE30[corner2];
    g_TextCornerColours_0075B650[3] = g_Palette_0075AE30[corner3];
}

// Horizontal text shadow offset, made smaller when the aspect scale is below 1.
// @fn 0x0053FA00 st0()
extern "C" float GetTextShadowOffsetX_0053FA00()
{
    if (g_AspectScale_0075A944 <= 1.0f) {
        return (float)((double)g_AspectScale_0075A944 * -0.003f);
    }
    return -0.003f;
}

// Vertical text shadow offset, made larger when the aspect scale is above 1.
// @fn 0x0053FA40 st0()
extern "C" float GetTextShadowOffsetY_0053FA40()
{
    if (g_AspectScale_0075A944 > 1.0f) {
        return (float)((double)g_AspectScale_0075A944 * 0.003f);
    }
    return 0.003f;
}

// Colour change from a print command inside a string: one palette colour for all corners.
// @fn 0x0053FF20 void(s0)
extern "C" void SetInlineTextColour_0053FF20(int32_t colour)
{
    if (g_InlineColoursEnabled_006A320C) {
        SetTextColourIndices_0053F3B0(colour, colour, colour, colour);
    }
}

// Prints characters up to the terminator, without looking for print commands.
// @fn 0x00543410 void(s0,s1)
extern "C" void PrintUntilNull_00543410(const wchar16* text, int32_t measureMode)
{
    for (int32_t i = 0; text[i] != 0; i++) {
        PrintChar_0053FD20(&text[i], measureMode, true);
    }
}

// Prints `length` characters and carries out the ~commands~ between them. Changes the string:
// backquotes and curly quotes become ', carets become spaces.
// Returns 0 when a print command failed, which also stops the printing.
// @fn 0x00543440 eax(s0,s1)
extern "C" int32_t PrintChars_00543440(int32_t length, wchar16* text)
{
    int32_t result = 1;
    int32_t i = 0;
    while (i < length) {
        if (text[i] == '`' || text[i] == 0xFF92) {  // 0xFF92: a sign-extended Windows-1252 quote
            text[i] = '\'';
        }
        if (text[i] == '^') {
            text[i] = ' ';
        }
        if (text[i] == '~') {
            result = ParsePrintCommand_0053FF40(text, &i, length, 0);  // moves i past the command
        }
        if (result == 0 || i >= length) {
            break;
        }
        PrintChar_0053FD20(&text[i], 0, false);
        i++;
    }
    return result;
}

// Width of a wide string on screen.
// @fn 0x00543F30 st0(s0,s1,s2,s3:b)
extern "C" float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage)
{
    int32_t length = WideStrLen_0053EC90(text);
    return MeasureText_00543340(text, 0, length, scale, font, scaleForLanguage, false);
}

// Draws a wide string with the current text state. A string that starts with a newline is not drawn.
// @fn 0x00543F60 void(s0)
extern "C" void PrintWideString_00543F60(wchar16* text)
{
    if (text[0] == '\n') {
        return;
    }
    int32_t length = WideStrLen_0053EC90(text);
    int32_t font = g_FontForStyle_0075ADE0[g_TextStyle_0075B64C];
    g_CurrentFont_0075AD9C = font;
    void* texture = nullptr;
    if (font >= 0 && font < kNumFonts) {
        texture = g_FontTextures_0075BFEC[font];
    }
    if (g_TextDrawingOff_0075B630 != 0) {
        // PrintChar only moves the text position then, so no quads are needed.
        PrintChars_00543440(length, text);
    } else if (texture != nullptr) {
        CIm_t_BeginQuads2D_00609AE0(texture);
        PrintChars_00543440(length, text);
        CIm_t_Flush2D_00608730(0, 0);
    }
}

// Width of an 8-bit string on screen. Too long a string is reported but still converted.
// @fn 0x005440E0 st0(s0,s1,s2,s3:b)
extern "C" float GetTextWidth8_005440E0(const char* text, float scale, int32_t font, bool scaleForLanguage)
{
    wchar16 wide[kWideBufferChars];
    g_CurrentFont_0075AD9C = g_FontForStyle_0075ADE0[font];
    if (strlen(text) > kMaxNarrowText) {
        sprintf(g_TextScratch_00759840, "Function \"GetTextWidth8\" : String too long! => \"%s\"", text);
    }
    CharToWide_0053ECB0(wide, text);
    return GetTextWidth_00543F30(wide, scale, font, scaleForLanguage);
}

// Prints an 8-bit string. Too long a string is reported but still converted.
// @fn 0x0042942B void(s0,s1,s2,s3,s4,s5,s6)
extern "C" void Print8__0042942B(const char* text, float x, float y, float scaleX, float scaleY, float a6, int32_t font)
{
    wchar16 wide[kWideBufferChars];
    if (strlen(text) > kMaxNarrowText) {
        sprintf(g_TextScratch_00759840, "Function \"Print8_\" : String too long! => \"%s\"", text);
    }
    CharToWide_0053ECB0(wide, text);
    PrintText_00544180(wide, x, y, scaleX, scaleY, a6, font, false);
}

// Looks up both parts of a level's name; either output may be null.
// A name of "-" (or starting with it) means the level has none.
// @fn 0x00547490 void(s0,s1,s2)
extern "C" void GetLevelNameText_00547490(int32_t level, wchar16** outNumber, wchar16** outName)
{
    char numberKey[kLevelKeyChars];
    char nameKey[kLevelKeyChars];
    GetLevelTextKeys_00547320(level, numberKey, nameKey, kLevelKeyChars);
    if (outNumber != nullptr) {
        *outNumber = CText_GetText_0056B730(&g_GlobalText_0075FC9C, numberKey, 0);
    }
    if (outName != nullptr) {
        wchar16* name = CText_GetText_0056B730(&g_GlobalText_0075FC9C, nameKey, 0);
        *outName = name;
        if (name[0] == '-') {
            *outName = g_EmptyLevelName_0075CA08;
        }
    }
}

// Builds "number name" for a level in a static buffer.
// @fn 0x00547510 eax(s0)
extern "C" wchar16* BuildLevelTitle_00547510(int32_t level)
{
    wchar16* number = nullptr;
    wchar16* name = nullptr;
    GetLevelNameText_00547490(level, &number, &name);
    wchar16 space[2] = {' ', 0};
    WideStrCpy_0053ED60(g_LevelTitle_0075A998, number);
    if (name[0] != '-') {
        WideStrConcat_0056BA10(number, space, g_LevelTitle_0075A998);
        WideStrConcat_0056BA10(g_LevelTitle_0075A998, name, g_LevelTitle_0075A998);
    }
    return g_LevelTitle_0075A998;
}

// printf to the screen.
// @fn 0x005492A0 void(s0,s1,s2,s3,s4,s5)
extern "C" void PrintfText_005492A0(float x, float y, float scaleX, float scaleY, int32_t font, const char* format, ...)
{
    __builtin_va_list args;
    __builtin_va_start(args, format);
    vsprintf(g_TextScratch_00759840, format, args);
    __builtin_va_end(args);
    const wchar16* wide = AsciiToWide_0056B9A0(g_TextScratch_00759840, (int32_t)strlen(g_TextScratch_00759840));
    PrintText_00544180(wide, x, y, scaleX, scaleY, 0.0f, font, false);
}

// Draws the first status message centred, once per request.
// The message itself is used as the format string, as in the original.
// @fn 0x00549360 void()
extern "C" void DrawStatusLine1_00549360()
{
    if (g_ShowStatusLine1_0075CD30 == 0) {
        return;
    }
    double width = GetTextWidth8_005440E0(g_StatusLine1_0075CAD0, 0.8f, 1, false);
    float x = (float)(0.5 - width * 0.5);
    SetTextColour_0053F490(255, 200, 200, 255);
    PrintfText_005492A0(x, 0.95f, 0.8f, 0.7f, 1, g_StatusLine1_0075CAD0);
    g_ShowStatusLine1_0075CD30 = 0;
}

// Draws the second status message centred, once per request.
// The message itself is used as the format string, as in the original.
// @fn 0x00549400 void()
extern "C" void DrawStatusLine2_00549400()
{
    if (g_ShowStatusLine2_0075CD34 == 0) {
        return;
    }
    double width = GetTextWidth8_005440E0(g_StatusLine2_0075CCD0, 1.0f, 1, false);
    float x = (float)(0.5 - width * 0.5);
    SetTextColour_0053F490(196, 50, 50, 255);
    PrintfText_005492A0(x, 0.91f, 1.0f, 0.7f, 1, g_StatusLine2_0075CCD0);
    g_ShowStatusLine2_0075CD34 = 0;
}
