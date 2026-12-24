// On-screen text: drawing and measuring characters, the text script reader, the .gxt text file
// loader, and the CTextOverlay boxes that show subtitles, hints and system messages.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CSubtitleText.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cGEN_CharArray.h"
#include "mh2/classes/cGEN_String.h"

// Text is stored as 16-bit characters.
typedef uint16_t wchar16;

// One entry of the TKEY chunk, sorted by key.
struct TextKey {
    word_t text;
    char key[12];
    int32_t duration;  // milliseconds, for subtitles
};
MH2_SIZE(TextKey, 0x14);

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

struct TextChunkHeader {
    char tag[4];
    int32_t size;
};
MH2_SIZE(TextChunkHeader, 0x8);

struct FontGlyph {
    int32_t unk_0;
    float width;
    float left;
    float top;
    float right;
    float bottom;
};
MH2_SIZE(FontGlyph, 0x18);

struct TextColour {
    int32_t red;
    int32_t green;
    int32_t blue;
    int32_t alpha;
};
MH2_SIZE(TextColour, 0x10);

// Everything the character printer works from; PrintText saves and restores it as one block.
struct TextPrintState {
    int32_t drawingOff;        // characters only move the position
    int32_t unk_4;             // switched off for measuring and for the shadow or outline pass
    float x;
    float y;
    float scaleX;
    float scaleY;
    float measuredWidth;
    int32_t style;             // index into g_FontForStyle
    TextColour corners[4];
    int32_t effect;            // TextEffect
    float effectOffsetX;
    float effectOffsetY;
    TextColour effectColour;
    int32_t unk_7C[17];
};
MH2_OFFSET(TextPrintState, corners, 0x20);
MH2_OFFSET(TextPrintState, effect, 0x60);
MH2_OFFSET(TextPrintState, effectColour, 0x6C);
MH2_SIZE(TextPrintState, 0xC0);

struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

enum TextEffect {
    kTextEffectNone = 0,
    kTextEffectShadow = 1,
    kTextEffectOutline = 2,
};

// How PrintChar treats a character.
enum MeasureMode {
    kDrawCharacter = 0,
    kMeasureForAspect = 1,     // width corrected for the aspect ratio
    kMeasurePlain = 2,
};

enum {
    kNumFonts = 4,
    kScriptBufferSize = 80000,
    kOverlayLines = 10,
    kLineChars = 512,
    kLastWrapLine = 32,
    kLayoutFailed = 0xFFFF,
    kBonusLevel = 20,
    kKeyNameSize = 0x40,
};

extern "C" {
// @abi 0x0056B730 eax(ecx,s0,s1)
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
// @abi 0x0056B530 eax(ecx,s0,s1)
wchar16* CText_Find_0056B530(CText* self, const char* key, int32_t* outDuration);
// @abi 0x0056B4F0 eax(ecx,s0)
wchar16* CText_GetMissingKeyText_0056B4F0(CText* self, const char* key);
// @abi 0x0056AC50 void(ecx,s0,s1,s2)
void TextTable_t_ReadKeys_0056AC50(TextKeyTable* self, uint32_t size, const uint8_t* file, int32_t* position);
// @abi 0x0056AD80 void(ecx,s0,s1,s2)
void TextTable_t_ReadData_0056AD80(TextDataTable* self, uint32_t size, const uint8_t* file, int32_t* position);
// @abi 0x0056ACC0 void(ecx,s0)
void TextTable_t_RelocateKeys_0056ACC0(TextKeyTable* self, word_t textBase);
// @abi 0x004C36E0 eax(s0)
word_t SetCurrentTagText_004C36E0(word_t isTagText);

// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool a5, bool a6);
// @abi 0x0060AD50 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23,s24,s25,s26,s27)
int32_t CIm_t_AddSpriteUV_0060AD50(float x, float y, float width, float height,
                                   float u1, float v1, float u2, float v2, float u3, float v3, float u4, float v4,
                                   int32_t r1, int32_t g1, int32_t b1, int32_t a1,
                                   int32_t r2, int32_t g2, int32_t b2, int32_t a2,
                                   int32_t r3, int32_t g3, int32_t b3, int32_t a3,
                                   int32_t r4, int32_t g4, int32_t b4, int32_t a4);
// @abi 0x0053FF40 eax(s0,s1,s2,s3)
int32_t ParsePrintCommand_0053FF40(const wchar16* text, int32_t* index, int32_t length, int32_t measuring);
// @abi 0x0053D900 st0()
float GetLanguageTextScale_0053D900();
// @abi 0x0053F490 void(s0,s1,s2,s3)
void SetTextColour_0053F490(int32_t red, int32_t green, int32_t blue, int32_t alpha);
// @abi 0x00543F60 void(s0)
void PrintWideString_00543F60(wchar16* text);
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);
// @abi 0x0053EC60 st0(s0,s1)
float GetFontHeight_0053EC60(word_t font, float scale);

// @abi 0x0053BD00 eax(s0)
BufferedStream* File_Open_0053BD00(const char* path);
// @abi 0x0053BCC0 eax(s0,s1)
BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);
// @abi 0x0053CC10 al(s0)
bool FileExists_0053CC10(const char* path);
// @abi 0x0053ABA0 void(s0)
void NormalizePathSlashes_0053ABA0(char* path);
// @abi 0x0053CF10 eax()
String_t* Paths_GetLevelFolder_0053CF10();
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00580E30 eax()
Heap_t* GetHeap_00580E30();
// @abi 0x00580C30 eax(ecx,s0)
void* Heap_t_Alloc_00580C30(Heap_t* self, uint32_t size);
// @abi 0x00580D80 void(ecx,s0)
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
// @abi 0x0053EC80 ax(s0:b,s1:b)
wchar16 MakeWideChar_0053EC80(uint8_t low, uint8_t high);
// @abi 0x0053F310 void()
void TextScript_SkipToken_0053F310();

// @abi 0x0056AA60 eax(ecx)
void* cGEN_CharArray_Ctor_0056AA60(cGEN_CharArray* self);
// @abi 0x0056AAE0 void(ecx,s0)
void cGEN_CharArray_Allocate_0056AAE0(cGEN_CharArray* self, int32_t size);
// @abi 0x0056AB20 void(ecx)
void cGEN_CharArray_Free_0056AB20(cGEN_CharArray* self);
// @abi 0x0056AB40 void(ecx)
void cGEN_CharArray_Dtor_0056AB40(cGEN_CharArray* self);
// @abi 0x00569740 ax(ecx)
uint16_t cGEN_String_GetLength_00569740(cGEN_String* self);
// @abi 0x005696A0 eax(ecx,s0:w)
int32_t cGEN_String_Resize_005696A0(cGEN_String* self, uint16_t size);

// @abi 0x005FDEC0 eax(s0,s1,s2)
String_t* ConcatStringCString_005FDEC0(String_t* result, const String_t* left, const char* right);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FE000 eax(ecx,s0)
String_t* String_t_AppendCString_005FE000(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);

// @abi 0x00547D70 eax()
word_t GetSubtitles_00547D70();
// @abi 0x00547C00 void()
void Goals_RefreshText_00547C00();
// @abi 0x005C3200 eax(s0)
int32_t GetLevelNameType_005C3200(const char* name);

// @abi 0x0058B2B0 eax(ecx,s0,s1,s2)
int32_t CTextOverlay_SetText_0058B2B0(CTextOverlay* self, const wchar16* text, int32_t playSound, int32_t displayTimeMs);
// @abi 0x0058A0E0 void(ecx,s0)
void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, word_t priority);
// @abi 0x0042855D eax(ecx)
int32_t CTextOverlay_Init_0042855D(CTextOverlay* self);
// @abi 0x0058A0C0 eax(ecx,s0,s1)
int32_t CTextOverlay_FitsWidth_0058A0C0(CTextOverlay* self, const wchar16* word, float width);
// @abi 0x0058A790 void(ecx)
void CTextOverlay_JustifyLines_0058A790(CTextOverlay* self);
// @abi 0x00589FE0 eax(s0,s1)
wchar16* AppendWide_00589FE0(wchar16* text, const wchar16* extra);
// @abi 0x0058A030 eax(s0,s1)
wchar16* CopyWide512_0058A030(wchar16* out, const wchar16* text);
// @abi 0x0056B9E0 eax(s0)
int32_t WideStrLenChecked_0056B9E0(const wchar16* text);
// @abi 0x0056BAC0 eax(s0)
int32_t WideStrSizeBytes_0056BAC0(const wchar16* text);

// @abi 0x0053D680 void()
void CreateFrontendCamera_0053D680();
// @abi 0x005436E0 eax(ecx)
int32_t Frontend_Init_005436E0(void* self);
// @abi 0x004202E6 eax()
int32_t AlwaysTrue_004202E6();
// @abi 0x004C36A0 void()
void InitSubtitleOverlay_004C36A0();
// @abi 0x005897F0 al()
bool LoadTextOverlaySettings_005897F0();

extern CText g_LevelText_0075FC88;
extern CTextOverlay* g_SubtitleOverlay_006F9D70;
extern CTextOverlay g_TextOverlayA_006B3FB8;
extern CTextOverlay g_TextOverlayB_006BA3B8;
extern CTextOverlay g_SubtitleOverlay_006C07B8;
extern CTextOverlay g_SystemOverlay_006C6BB8;     // controller, disc and save messages
extern uint8_t g_FrontendCamera_0076DE44[];
extern int32_t g_Unknown_0076DE30;
extern int32_t g_Unknown_0076DE34;

extern TextPrintState g_TextDrawingOff_0075B630;
extern int32_t g_CurrentFont_0075AD9C;
extern FontGlyph* g_FontGlyphs_0075ADA0[kNumFonts];
extern int32_t* g_FontCharMaps_0075ADB0[kNumFonts];
extern int32_t g_FontLastChar_0075ADC0[kNumFonts];
extern int32_t g_FontFirstChar_0075ADD0[kNumFonts];
extern int32_t g_FontForStyle_0075ADE0[];
extern float g_FontHeights_0075AE10[kNumFonts];
extern float g_JitterAmount_0075A93C;

extern const char* g_ScriptPath_0075B0E4;
extern char* g_ScriptCursor_0075B0E0;
extern char* g_ScriptBuffer_0075A524;
extern uint8_t* g_ScriptWideBuffer_00759C40;
extern int32_t g_ScriptIsUnicode_0075B720;

extern int32_t g_Language_007605DC;
extern int32_t g_LevelNumber_006ECBA0;
extern const char* g_LevelName_007895E4;
extern LevelName g_LevelNames_006EBF90[];
extern LevelName g_LevelFolders_006EB580[];
extern String_t g_SubtitleFolder_0075955C;
extern char g_MouseRightKeys_0075FCE0[7][kKeyNameSize];

// Defined below, used before that.
int32_t CText_LoadFile_0056AED0(CText* self, const char* path);
int32_t CTextOverlay_SetPositionAndSize_00589B80(CTextOverlay* self, float x, float y, float width, float height, int32_t a5);
int32_t CTextOverlay_AddWord_0058A530(CTextOverlay* self, wchar16* word, uint32_t line);
int32_t CTextOverlay_AddHyphenatedWord_0058A6A0(CTextOverlay* self, const wchar16* word, uint32_t line);
}

static inline bool IsDigit(char c)
{
    return c >= '0' && c <= '9';
}

// True for a level name that starts like "A05_".
static inline bool HasLevelNumber(const char* name)
{
    return (name[0] == 'A' || name[0] == 'a') && IsDigit(name[1]) && IsDigit(name[2]) && name[3] == '_';
}

static inline wchar16* OverlayLine(CTextOverlay* self, uint32_t line)
{
    return (wchar16*)self->lines + line * kLineChars;
}

static inline void SetColourBytes(uint8_t* colour, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    colour[0] = red;
    colour[1] = green;
    colour[2] = blue;
    colour[3] = alpha;
}

// Shows one part of a multi-part subtitle: the text key is the tag plus the part's digit ('1' for
// part 0). The parts of FAL12A skip number 2. The tag has to fit a 32-character buffer.
// @fn 0x007D50E0 void(s0,s1:b)
extern "C" void ShowSubtitleFromTag_007D50E0(const char* tag, uint8_t part)
{
    if (tag == nullptr || part > 9) {
        return;
    }
    uint32_t length = (uint32_t)strlen(tag);
    if (length == 0) {
        return;
    }
    char key[32];
    memcpy(key, tag, length + 1);
    char digit = (char)(part + '1');
    if (strcmp(tag, "FAL12A") == 0) {
        if (digit == '2') {
            digit = '3';
        } else if (digit == '3') {
            digit = '4';
        }
    }
    key[length] = digit;
    key[length + 1] = '\0';

    const wchar16* text = CText_GetText_0056B730(&g_LevelText_0075FC88, key, nullptr);
    SetCurrentTagText_004C36E0(0);
    g_SubtitleOverlay_006F9D70 = &g_SubtitleOverlay_006C07B8;
    CTextOverlay_SetText_0058B2B0(&g_SubtitleOverlay_006C07B8, text, 0, -1);
}

// Draws one character and moves the position past it, or only adds its width to the measured
// width. Characters the font does not have are skipped; `drawMissing` leaves out the check for
// gaps inside the font's range, which then uses the glyph before the first one.
// @fn 0x0053FD20 void(s0,s1,s2:b)
extern "C" void PrintChar_0053FD20(const wchar16* character, int32_t measureMode, bool drawMissing)
{
    TextPrintState& state = g_TextDrawingOff_0075B630;
    int32_t c = *character;
    int32_t font = g_CurrentFont_0075AD9C;
    if (c < g_FontFirstChar_0075ADD0[font] || c > g_FontLastChar_0075ADC0[font]) {
        return;
    }
    int32_t glyphIndex = g_FontCharMaps_0075ADB0[font][c];
    if (!drawMissing && glyphIndex == -1) {
        return;
    }
    const FontGlyph* glyph = &g_FontGlyphs_0075ADA0[font][glyphIndex];
    float height = (float)((double)g_FontHeights_0075AE10[font] * state.scaleY);
    float width = (float)((double)glyph->width * state.scaleX * 0.75f);
    if (measureMode != kMeasurePlain) {
        AdjustRectForAspect_0053F5F0(&state.x, &state.y, &width, &height, false, false);
    }
    if (measureMode == kMeasureForAspect || measureMode == kMeasurePlain) {
        state.measuredWidth += width;
        return;
    }

    if (state.drawingOff == 0) {
        const TextColour* corner = state.corners;
        int32_t added = CIm_t_AddSpriteUV_0060AD50(
            state.x, state.y, width, height,
            glyph->left, glyph->top, glyph->right, glyph->top,
            glyph->right, glyph->bottom, glyph->left, glyph->bottom,
            corner[0].red, corner[0].green, corner[0].blue, corner[0].alpha,
            corner[1].red, corner[1].green, corner[1].blue, corner[1].alpha,
            corner[2].red, corner[2].green, corner[2].blue, corner[2].alpha,
            corner[3].red, corner[3].green, corner[3].blue, corner[3].alpha);
        if (added == 0) {
            return;
        }
    }
    state.x += width;
}

// Loads a text script, turns comments (# to the end of the line, outside quotes) and all white
// space into spaces, and calls `parse`, which reads it through the script cursor.
// A UTF-16 file is narrowed first; characters from 0x80 up become 1.
// @fn 0x00541F90 eax(s0,s1)
extern "C" int32_t TextScript_Parse_00541F90(const char* path, void* parse)
{
    uint8_t* wide = nullptr;
    g_ScriptPath_0075B0E4 = path;
    BufferedStream* file = File_Open_0053BD00(path);
    char* text = (char*)Mem_Alloc_00580ED0(kScriptBufferSize);
    int32_t size = CallThis<int32_t>(VFUNC(file, 0xC), file, text, (int32_t)kScriptBufferSize);
    CallThis<void>(VFUNC(file, 0x4), file);
    CallThis<void>(VFUNC(file, 0x18), file);
    g_ScriptCursor_0075B0E0 = text;
    g_ScriptBuffer_0075A524 = text;

    int32_t length = size;
    if ((uint8_t)text[0] == 0xFF && (uint8_t)text[1] == 0xFE) {
        g_ScriptIsUnicode_0075B720 = 1;
        wide = (uint8_t*)Heap_t_Alloc_00580C30(GetHeap_00580E30(), kScriptBufferSize);
        g_ScriptWideBuffer_00759C40 = wide;
        // Two bytes of mark at the start; four more at the end are dropped as well.
        int32_t wideBytes = size - 6;
        for (int32_t i = 0; i < wideBytes; i++) {
            wide[i] = (uint8_t)text[i + 2];
        }
        length = wideBytes / 2;
        for (int32_t i = 0; i < length; i++) {
            wchar16 c = MakeWideChar_0053EC80(wide[i * 2], wide[i * 2 + 1]);
            text[i] = c < 0x80 ? (char)c : 1;
        }
    }
    text[length] = ' ';

    // These two passes cover the size of the file, also when the text became shorter.
    bool inComment = false;
    bool inQuotes = false;
    for (int32_t i = 0; i < size; i++) {
        char c = text[i];
        if (inQuotes) {
            if (inComment) {
                text[i] = ' ';
            } else if (c == '"' && text[i - 1] != '\\') {
                inQuotes = false;
            }
        } else if (c == '#') {
            inComment = true;
            text[i] = ' ';
        } else if (c == '\n' || c == '\r') {
            inComment = false;
        } else if (inComment) {
            text[i] = ' ';
        } else if (c == '"') {
            inQuotes = true;
        }
    }
    for (int32_t i = 0; i < size; i++) {
        if (text[i] == '\n' || text[i] == '\r' || text[i] == '\t') {
            text[i] = ' ';
        }
    }

    if (text[0] == ' ') {
        TextScript_SkipToken_0053F310();
    }
    CallC<void>(parse);
    if (g_ScriptIsUnicode_0075B720 != 0) {
        Heap_t_Free_00580D80(GetHeap_00580E30(), wide);
    }
    Mem_Free_00580EF0(text);
    g_ScriptIsUnicode_0075B720 = 0;
    return 1;
}

// Width on screen of the characters from `start` up to `end`, leaving out ~commands~.
// @fn 0x00543340 st0(s0,s1,s2,s3,s4,s5:b,s6:b)
extern "C" float MeasureText_00543340(const wchar16* text, int32_t start, int32_t end, float scale, int32_t style,
                                      bool scaleForLanguage, bool plainWidth)
{
    TextPrintState& state = g_TextDrawingOff_0075B630;
    bool saved = state.unk_4 != 0;
    state.measuredWidth = 0.0f;
    state.unk_4 = 0;
    g_CurrentFont_0075AD9C = g_FontForStyle_0075ADE0[style];
    if (scaleForLanguage) {
        scale = (float)((double)GetLanguageTextScale_0053D900() * scale);
    }
    state.scaleX = scale;

    for (int32_t i = start; i < end; i++) {
        if (text[i] == '~') {
            ParsePrintCommand_0053FF40(text, &i, end, 1);  // moves i past the command
        }
        if (i < end) {
            PrintChar_0053FD20(&text[i], plainWidth ? kMeasurePlain : kMeasureForAspect, true);
        }
    }
    state.unk_4 = saved;
    return state.measuredWidth;
}

// Prints a string at a position, with the current shadow or outline under it.
// @fn 0x00544180 void(s0,s1,s2,s3,s4,s5,s6,s7:b)
extern "C" void PrintText_00544180(wchar16* text, float x, float y, float scaleX, float scaleY, float a6,
                                   int32_t style, bool scaleForLanguage)
{
    TextPrintState& state = g_TextDrawingOff_0075B630;
    float unit = g_JitterAmount_0075A93C;
    if (state.effect != kTextEffectNone) {
        TextPrintState saved = state;
        state.scaleX = scaleX;
        state.scaleY = scaleY;
        state.style = style;
        state.unk_4 = 0;
        SetTextColour_0053F490(state.effectColour.red, state.effectColour.green,
                               state.effectColour.blue, state.effectColour.alpha);
        if (state.effect == kTextEffectShadow) {
            state.x = (float)((double)state.effectOffsetX + x);
            state.y = (float)((double)state.effectOffsetY + y);
            PrintWideString_00543F60(text);
        } else if (state.effect == kTextEffectOutline) {
            // One copy at each corner of the outline. An offset of less than half a unit gives
            // a step of 0, and then the original never leaves the loop.
            float offsetX = state.effectOffsetX;
            float offsetY = state.effectOffsetY;
            int32_t stepX = (int32_t)((double)offsetX * 2.0 / unit);
            int32_t stepY = (int32_t)((double)offsetY * 2.0 / unit);
            for (int32_t ix = 0; ix <= stepX; ix += stepX) {
                float copyX = (float)((double)ix * unit + x - offsetX);
                for (int32_t iy = 0; iy <= stepY; iy += stepY) {
                    state.x = copyX;
                    state.y = (float)((double)unit * iy + y - offsetY);
                    PrintWideString_00543F60(text);
                }
            }
        }
        state = saved;
    }

    state.x = x;
    state.style = style;
    state.y = y;
    state.scaleX = scaleX;
    state.scaleY = scaleY;
    if (scaleForLanguage) {
        float languageScale = GetLanguageTextScale_0053D900();
        state.scaleX = (float)((double)languageScale * scaleX);
        state.scaleY = (float)((double)languageScale * scaleY);
    }
    PrintWideString_00543F60(text);
}

// Builds the text keys for a level's number and name. The number comes from a level name like
// "A05_...", else it is the level index. "A20_E1..." is a bonus episode, "A05_2..." a second part.
// False if a key did not fit (not noticed when it is far too long: _snprintf gives -1 then).
// @fn 0x00547320 al(s0,s1,s2,s3)
extern "C" bool GetLevelTextKeys_00547320(int32_t level, char* numberKey, char* nameKey, int32_t keySize)
{
    const char* name = g_LevelNames_006EBF90[level].text;
    numberKey[keySize - 1] = '\0';
    nameKey[keySize - 1] = '\0';

    bool isSecondPart = false;
    int32_t number = level;
    if (HasLevelNumber(name)) {
        char digits[4];
        digits[3] = '\0';
        strncpy(digits, name + 1, 3);
        number = atoi(digits);
        isSecondPart = name[4] == '2';
    }

    bool fits = true;
    int32_t maxChars = keySize - 1;
    if (number == kBonusLevel && HasLevelNumber(name) && (name[4] == 'E' || name[4] == 'e') && IsDigit(name[5])) {
        int32_t episode = name[5] - '0';
        if (_snprintf(numberKey, maxChars, "LVL_E%d", episode) >= maxChars) {
            fits = false;
        }
        if (_snprintf(nameKey, maxChars, "LVL_E%dA", episode) >= maxChars) {
            return false;
        }
        return fits;
    }
    if (_snprintf(numberKey, maxChars, isSecondPart ? "LVL_%dB" : "LVL_%d", number) >= maxChars) {
        fits = false;
    }
    if (_snprintf(nameKey, maxChars, "LVL_%dA", number) >= maxChars) {
        return false;
    }
    return fits;
}

// Makes room for `size` characters, or gives room back when the buffer is much too large.
// The text is kept, cut off if it no longer fits.
// @fn 0x00569820 void(ecx,s0)
extern "C" void cGEN_String_Reserve_00569820(cGEN_String* self, uint32_t size)
{
    if ((uint16_t)size >= self->shrinkBelow && (uint16_t)size <= self->capacity) {
        return;
    }
    cGEN_CharArray saved;
    cGEN_CharArray_Ctor_0056AA60(&saved);
    if (self->data != nullptr) {
        cGEN_CharArray_Allocate_0056AAE0(&saved, cGEN_String_GetLength_00569740(self) + 1);
        memcpy(saved.data, self->data, strlen(self->data) + 1);
    }
    int32_t resized = cGEN_String_Resize_005696A0(self, (uint16_t)size);
    if (saved.data != nullptr) {
        if (resized != 0) {
            strncpy(self->data, saved.data, self->capacity);
            self->data[self->capacity - 1] = '\0';
            self->length = (uint16_t)strlen(self->data);
        }
        cGEN_CharArray_Free_0056AB20(&saved);
    }
    cGEN_CharArray_Dtor_0056AB40(&saved);
}

// Binary search for a key between two indices (16 bits, both included). Null if it is not there.
// @fn 0x0056ACF0 eax(s0,s1,s2,s3)
extern "C" TextKey* TextTable_t_FindKey_0056ACF0(const char* key, TextKey* keys, uint32_t first, uint32_t last)
{
    int16_t low = (int16_t)first;
    int16_t high = (int16_t)last;
    while (low <= high) {
        uint16_t middle = (uint16_t)((low + high) / 2);
        int32_t order = strcmp(key, keys[middle].key);
        if (order == 0) {
            return &keys[middle];
        }
        if (order < 0) {
            high = (int16_t)(middle - 1);
        } else {
            low = (int16_t)(middle + 1);
        }
    }
    return nullptr;
}

// Reads the TKEY (keys) and TDAT (characters) chunks of a .gxt file. True if there is text.
// The file is not closed when there is no memory for it.
// @fn 0x0056AED0 eax(ecx,s0)
extern "C" int32_t CText_LoadFile_0056AED0(CText* self, const char* path)
{
    BufferedStream* file = RawFile_Open_0053BCC0(path, 1);
    if (file == nullptr) {
        return 0;
    }
    int32_t size = CallThis<int32_t>(VFUNC(file, 0x8), file);
    uint8_t* buffer = (uint8_t*)Mem_Alloc_00580ED0((uint32_t)size);
    if (buffer == nullptr) {
        return 0;
    }
    int32_t bytesRead = CallThis<int32_t>(VFUNC(file, 0xC), file, buffer, size);
    CallThis<void>(VFUNC(file, 0x18), file);
    if (size != bytesRead) {
        Mem_Free_00580EF0(buffer);
        return 0;
    }

    TextKeyTable* keys = (TextKeyTable*)&self->keys;
    TextDataTable* data = (TextDataTable*)&self->data;
    int32_t position = 0;
    while (position < bytesRead) {
        TextChunkHeader header;
        for (uint32_t i = 0; i < sizeof(header); i++) {
            ((uint8_t*)&header)[i] = buffer[position];
            position++;
        }
        if (header.size == 0) {
            continue;
        }
        if (strncmp(header.tag, "TKEY", 4) == 0) {
            TextTable_t_ReadKeys_0056AC50(keys, (uint32_t)header.size, buffer, &position);
        } else if (strncmp(header.tag, "TDAT", 4) == 0) {
            TextTable_t_ReadData_0056AD80(data, (uint32_t)header.size, buffer, &position);
        } else {
            position += header.size;
        }
    }
    if (self->data != nullptr) {
        TextTable_t_RelocateKeys_0056ACC0(keys, (word_t)self->data);
    }
    Mem_Free_00580EF0(buffer);
    return self->data != nullptr;
}

// Loads the subtitles of a movie: <folder><name>/<language>_PC.gxt. With subtitles switched off
// this does nothing unless `force` is set.
// @fn 0x0056B1A0 eax(ecx,s0,s1:b)
extern "C" int32_t CSubtitleText_Load_0056B1A0(CSubtitleText* self, const char* name, bool force)
{
    if (GetSubtitles_00547D70() == 0 && !force) {
        return 0;
    }
    String_t folder;
    String_t path;
    ConcatStringCString_005FDEC0(&path, ConcatStringCString_005FDEC0(&folder, &g_SubtitleFolder_0075955C, name), "/");
    String_t_Dtor_005FDB40(&folder);
    switch (g_Language_007605DC) {
    case 0:
        String_t_AppendCString_005FE000(&path, "US");
        break;
    case 1:
        String_t_AppendCString_005FE000(&path, "GER");
        break;
    case 2:
        String_t_AppendCString_005FE000(&path, "FRE");
        break;
    case 3:
        String_t_AppendCString_005FE000(&path, "ITA");
        break;
    case 4:
        String_t_AppendCString_005FE000(&path, "SPA");
        break;
    case 6:
        String_t_AppendCString_005FE000(&path, "RUS");
        break;
    default:
        break;
    }
    String_t_AppendCString_005FE000(&path, "_PC");
    String_t_AppendCString_005FE000(&path, ".gxt");
    NormalizePathSlashes_0053ABA0(path.text);
    if (!FileExists_0053CC10(path.text)) {
        String_t_Dtor_005FDB40(&path);
        return 0;
    }
    int32_t loaded = CText_LoadFile_0056AED0((CText*)self, path.text);
    String_t_Dtor_005FDB40(&path);
    return loaded;
}

// Loads the current level's text in the current language: <level folder><level>_<language>.GXT.
// @fn 0x0056B3F0 eax(ecx)
extern "C" int32_t CText_LoadLevelText_0056B3F0(CText* self)
{
    g_TextOverlayA_006B3FB8.isActive = 0;
    CTextOverlay_SetPriority_0058A0E0(&g_TextOverlayA_006B3FB8, 0);

    String_t path;
    String_t_String_t_005FDE20(&path, Paths_GetLevelFolder_0053CF10());
    String_t_AppendCString_005FE000(&path, g_LevelFolders_006EB580[g_LevelNumber_006ECBA0].text);
    switch (g_Language_007605DC) {
    case 0:
        String_t_AppendCString_005FE000(&path, "_US");
        break;
    case 1:
        String_t_AppendCString_005FE000(&path, "_G");
        break;
    case 2:
        String_t_AppendCString_005FE000(&path, "_F");
        break;
    case 3:
        String_t_AppendCString_005FE000(&path, "_I");
        break;
    case 4:
        String_t_AppendCString_005FE000(&path, "_S");
        break;
    case 6:
        String_t_AppendCString_005FE000(&path, "_R");
        break;
    default:
        break;
    }
    String_t_AppendCString_005FE000(&path, ".GXT");
    int32_t loaded = CText_LoadFile_0056AED0(self, path.text);
    if (loaded != 0) {
        Goals_RefreshText_00547C00();
    } else {
        GetLevelNameType_005C3200(g_LevelName_007895E4);  // result unused
    }
    String_t_Dtor_005FDB40(&path);
    return loaded;
}

// The name of the right mouse button. Each language has its own text key for it.
// Original bug: it builds the name of the "_PC" version of the key, then looks up the plain key twice.
// @fn 0x0056B7B0 eax(ecx)
extern "C" wchar16* CText_GetMouseRightText_0056B7B0(CText* self)
{
    memcpy(g_MouseRightKeys_0075FCE0[0], "MRIGHT", sizeof("MRIGHT"));
    memcpy(g_MouseRightKeys_0075FCE0[1], "A_FWD", sizeof("A_FWD"));
    memcpy(g_MouseRightKeys_0075FCE0[2], "PCRMB", sizeof("PCRMB"));
    memcpy(g_MouseRightKeys_0075FCE0[3], "A_STRFL", sizeof("A_STRFL"));
    memcpy(g_MouseRightKeys_0075FCE0[4], "A_STRFL", sizeof("A_STRFL"));
    memcpy(g_MouseRightKeys_0075FCE0[6], "A_GUNAM", sizeof("A_GUNAM"));
    const char* key = g_MouseRightKeys_0075FCE0[(uint8_t)g_Language_007605DC];

    char pcKey[16];
    _snprintf(pcKey, sizeof(pcKey), "%s_PC", key);
    wchar16* text = CText_Find_0056B530(self, key, nullptr);
    if (text != nullptr && *text != 0) {
        return text;
    }
    text = CText_Find_0056B530(self, key, nullptr);
    if (text != nullptr && *text != 0) {
        return text;
    }
    return CText_GetMissingKeyText_0056B4F0(self, key);
}

// Starts the frontend and gives the four text overlays their layouts; the settings file can
// change them afterwards. False if one of the steps failed.
// @fn 0x005898C0 eax()
extern "C" int32_t InitTextOverlays_005898C0()
{
    CreateFrontendCamera_0053D680();
    if (Frontend_Init_005436E0(g_FrontendCamera_0076DE44) == 0) {
        return 0;
    }

    CTextOverlay* overlay = &g_TextOverlayA_006B3FB8;
    if (CTextOverlay_Init_0042855D(overlay) == 0) {
        return 0;
    }
    overlay->fontScaleX = 0.71f;
    overlay->fontScaleY = 0.71f;
    overlay->lineGap = 0.85f;
    overlay->alignCenter = false;
    overlay->minDisplayTimeMs = 4000;
    CTextOverlay_SetPositionAndSize_00589B80(overlay, 0.074f, 0.09f, 0.4f, 0.25f, 0);

    overlay = &g_TextOverlayB_006BA3B8;
    if (CTextOverlay_Init_0042855D(overlay) == 0) {
        return 0;
    }
    overlay->updateFrequencyMs = 2500;

    overlay = &g_SubtitleOverlay_006C07B8;
    if (CTextOverlay_Init_0042855D(overlay) == 0) {
        return 0;
    }
    overlay->borderX = 0.0f;
    overlay->borderY = 0.0f;
    SetColourBytes(overlay->backgroundColour, 0, 0, 0, 80);
    SetColourBytes(overlay->textColour, 225, 225, 225, 255);
    overlay->alignCenter = true;
    overlay->backgroundEnabled = false;
    CTextOverlay_SetPositionAndSize_00589B80(overlay, 0.27f, 0.707f, 0.43f, 0.2f, 0);
    overlay->fontScaleX = 0.72f;
    overlay->fontScaleY = 0.72f;
    overlay->updateFrequencyMs = 10000;
    overlay->lineGap = 0.85f;
    overlay->font = 2;
    overlay->textEffect = kTextEffectOutline;

    overlay = &g_SystemOverlay_006C6BB8;
    if (CTextOverlay_Init_0042855D(overlay) == 0) {
        return 0;
    }
    CTextOverlay_SetPositionAndSize_00589B80(overlay, 0.2f, 0.3f, 0.6f, 0.4f, 0);
    overlay->fontScaleX = 0.72f;
    overlay->fontScaleY = 0.72f;
    SetColourBytes(overlay->backgroundColour, 0, 0, 0, 255);
    overlay->alignCenter = true;
    overlay->centreVertically = true;
    SetColourBytes(overlay->textColour, 255, 255, 255, 255);
    overlay->font = 1;

    if (AlwaysTrue_004202E6() == 0) {
        return 0;
    }
    g_Unknown_0076DE30 = 0;
    g_Unknown_0076DE34 = 0;
    InitSubtitleOverlay_004C36A0();
    LoadTextOverlaySettings_005897F0();
    return 1;
}

// Sets the overlay's box in screen fractions, and from it the text area inside the borders and
// the positions of the ten lines. The last argument is not used.
// @fn 0x00589B80 eax(ecx,s0,s1,s2,s3,s4)
extern "C" int32_t CTextOverlay_SetPositionAndSize_00589B80(CTextOverlay* self, float x, float y, float width, float height,
                                                            int32_t a5)
{
    self->boxX = x;
    self->boxY = y;
    self->boxWidth = width;
    self->boxHeight = height;
    self->textX = (float)((double)self->borderX + x);
    self->textY = (float)((double)self->borderY + y);
    self->textWidth = (float)(width - (double)self->borderX * 2.0);
    self->textHeight = (float)(height - (double)self->borderY * 2.0);
    self->fontHeight = GetFontHeight_0053EC60((word_t)self->font, self->fontScaleY);
    for (int32_t line = 0; line < kOverlayLines; line++) {
        self->linePositions[line * 2] = self->textX;
        self->linePositions[line * 2 + 1] = (float)((double)self->fontHeight * self->lineGap * line + self->textY);
    }
    return 1;
}

// Builds the visible lines with one more character of the last line, and moves on to the next
// line or page at the end of a line. False when all lines have been shown.
// Original bug: it looks for the end of the first visible line, not of the line being typed.
// @fn 0x00589E70 eax(ecx)
extern "C" int32_t CTextOverlay_TypewriterStep_00589E70(CTextOverlay* self)
{
    wchar16* visible = (wchar16*)self->visibleLines;
    for (int32_t i = 0; i < kOverlayLines; i++) {
        visible[i * kLineChars] = 0;
    }
    uint32_t line = 0;
    for (; line != self->numVisibleLines - 1; line++) {
        memcpy(visible + line * kLineChars, OverlayLine(self, self->firstVisibleLine + line), kLineChars * sizeof(wchar16));
    }
    memcpy(visible + line * kLineChars, OverlayLine(self, self->firstVisibleLine + line),
           (uint32_t)self->typewriterColumn * sizeof(wchar16));
    visible[line * kLineChars + self->typewriterColumn] = 0;

    self->typewriterColumn++;
    if (OverlayLine(self, self->firstVisibleLine)[self->typewriterColumn] != 0) {
        return 1;
    }
    self->typewriterColumn = 1;
    if (self->numVisibleLines < kOverlayLines) {
        self->numVisibleLines++;
        return 1;
    }
    if (self->scrollByLine != 0) {
        self->firstVisibleLine++;
        return self->firstVisibleLine <= self->lastLine;
    }
    self->firstVisibleLine += kOverlayLines;
    if (self->firstVisibleLine > self->lastLine) {
        return 0;
    }
    self->numVisibleLines = 1;
    return 1;
}

// How long to show the text: the time set for this text (used once), or else a time per
// character with a minimum.
// @fn 0x0058A190 eax(ecx)
extern "C" uint32_t CTextOverlay_CalcDisplayTime_0058A190(CTextOverlay* self)
{
    uint32_t fixedTime = (uint32_t)self->updateFrequencyMs;
    if (fixedTime != 0) {
        self->updateFrequencyMs = 0;
        return fixedTime;
    }
    uint32_t characters = 0;
    for (uint32_t line = 0; line < kOverlayLines; line++) {
        const wchar16* text = OverlayLine(self, line);
        if (text[0] == 0) {
            break;
        }
        for (int32_t i = 0; i < kLineChars && text[i] != 0; i++) {
            characters++;
        }
    }
    uint32_t time = (uint32_t)self->timePerCharMs * characters;
    return time < self->minDisplayTimeMs ? self->minDisplayTimeMs : time;
}

// Gives the overlay its default layout, colours and timing. False while it is showing a text.
// @fn 0x0058A260 eax(ecx)
extern "C" int32_t CTextOverlay_InitDefaults_0058A260(CTextOverlay* self)
{
    if (self->isActive != 0) {
        return 0;
    }
    CTextOverlay_SetPriority_0058A0E0(self, 0);
    self->fontScaleX = 0.83f;
    self->fontScaleY = 0.83f;
    self->font = 1;
    AT(float, self, 0x63DC) = 0.75f;
    self->backgroundEnabled = true;
    AT(float, self, 0x430) = 0.11f;
    AT(float, self, 0x434) = 0.11f;
    self->borderY = 0.017f;
    self->borderX = 0.017f;
    CTextOverlay_SetPositionAndSize_00589B80(self, 0.03f, 0.05f, 0.4f, 0.25f, 0);

    SetColourBytes(self->backgroundColour, 0, 0, 0, 160);
    self->updateFrequencyMs = 0;
    self->isActive = 0;
    self->lastLine = 0;
    self->typewriter = 0;
    self->typewriterDone = 0;
    self->typewriterColumn = 0;
    self->numVisibleLines = 0;
    self->scrollByLine = 0;
    AT(int32_t, self, 0x63E0) = 0;
    self->justify = 0;
    self->alignCenter = false;
    self->centreVertically = false;
    self->narrowText = nullptr;
    self->wideText = nullptr;
    self->textEffect = kTextEffectNone;
    SetColourBytes(self->textColour, 225, 225, 225, 225);
    self->typewriterDelayMs = 200;
    self->timePerCharMs = 64;
    self->minDisplayTimeMs = 3000;
    return 1;
}

// Adds a word to a line, or to the next line when it does not fit. A word wider than the text
// area is hyphenated; a word that only fits without its trailing space loses the space.
// Returns the line the word ended up on. The limit of 32 lines is far above the ten that exist.
// @fn 0x0058A530 eax(ecx,s0,s1)
extern "C" int32_t CTextOverlay_AddWord_0058A530(CTextOverlay* self, wchar16* word, uint32_t line)
{
    wchar16* lineText = OverlayLine(self, line);
    float lineWidth = GetTextWidth_00543F30(lineText, self->fontScaleX, self->font, false);
    float wordWidth = GetTextWidth_00543F30(word, self->fontScaleX, self->font, false);
    if (CTextOverlay_FitsWidth_0058A0C0(self, word, (float)((double)wordWidth + lineWidth))) {
        AppendWide_00589FE0(lineText, word);
        return (int32_t)line;
    }
    if (self->textWidth < wordWidth) {
        return CTextOverlay_AddHyphenatedWord_0058A6A0(self, word, line);
    }

    int32_t last = WideStrLenChecked_0056B9E0(word) - 1;
    if (last > 0 && word[last] == ' ') {
        word[last] = 0;
        wordWidth = GetTextWidth_00543F30(word, self->fontScaleX, self->font, false);
        if (CTextOverlay_FitsWidth_0058A0C0(self, word, (float)((double)wordWidth + lineWidth))) {
            AppendWide_00589FE0(lineText, word);
            return (int32_t)line;
        }
        word[last] = ' ';
    }

    line++;
    if (line > kLastWrapLine) {
        return 0;
    }
    AppendWide_00589FE0(OverlayLine(self, line), word);
    return (int32_t)line;
}

// Puts as much of a long word on this line as fits with a dash, and the rest on the next line.
// Returns the line of the end of the word, or 0xFFFF if not even two characters fit.
// Original bugs: the dash replaces a character, which is lost, and the search starts from the
// size in bytes instead of the number of characters.
// @fn 0x0058A6A0 eax(ecx,s0,s1)
extern "C" int32_t CTextOverlay_AddHyphenatedWord_0058A6A0(CTextOverlay* self, const wchar16* word, uint32_t line)
{
    wchar16 part[kLineChars];
    CopyWide512_0058A030(part, word);
    int32_t cut = WideStrSizeBytes_0056BAC0(part);
    if (cut > kLineChars) {
        cut = kLineChars - 1;
    }
    for (cut -= 2; cut > 1; cut--) {
        part[cut] = '-';
        part[cut + 1] = 0;
        if (self->textWidth > GetTextWidth_00543F30(part, self->fontScaleX, self->font, false)) {
            AppendWide_00589FE0(OverlayLine(self, line), part);
            return CTextOverlay_AddWord_0058A530(self, (wchar16*)word + cut + 1, line + 1);
        }
    }
    return kLayoutFailed;
}

// Splits an 8-bit string into words and wraps them into the overlay's lines.
// @fn 0x0058AA50 eax(ecx,s0)
extern "C" int32_t CTextOverlay_LayoutText_0058AA50(CTextOverlay* self, const char* text)
{
    if (text == nullptr || *text == '\0') {
        return 0;
    }
    for (uint32_t i = 0; i < kOverlayLines; i++) {
        OverlayLine(self, i)[0] = 0;
    }

    wchar16 word[kLineChars];
    int32_t line = 0;
    int32_t i = 0;
    int32_t length = 0;
    while (text[i] == ' ') {  // leading spaces go with the first word
        word[length++] = ' ';
        i++;
    }
    do {
        if (text[i] != ' ' && text[i] != '\0') {
            word[length++] = (wchar16)(int8_t)text[i];
            i++;
            continue;
        }
        while (text[i] == ' ') {
            word[length++] = ' ';
            i++;
        }
        word[length] = 0;
        length = 0;
        line = CTextOverlay_AddWord_0058A530(self, word, (uint32_t)line);
        if (line == kLayoutFailed) {
            return 0;
        }
    } while (text[i] != '\0');

    word[length] = 0;
    self->lastLine = (uint32_t)CTextOverlay_AddWord_0058A530(self, word, (uint32_t)line);
    if (self->justify != 0) {
        CTextOverlay_JustifyLines_0058A790(self);
    }
    return 1;
}
