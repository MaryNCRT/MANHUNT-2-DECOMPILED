// Text support: the frontend palette, the font file, the overlays' settings file, the paging,
// timing and justifying of CTextOverlay boxes, and the drawing of cutscene subtitles.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CScreenStringsOverlay.h"
#include "mh2/classes/CSubtitleText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/Rect2D_t.h"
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

struct FontGlyph {
    int32_t unk_0;
    float width;
    float left;
    float top;
    float right;
    float bottom;
};
MH2_SIZE(FontGlyph, 0x18);

// A word of a justified line.
struct WordSpan {
    int32_t start;
    int32_t end;  // one past the last character; 0 ends the line's list
    float x;      // from the left edge of the line
};
MH2_SIZE(WordSpan, 0xC);

enum TextEffect {
    kTextEffectNone = 0,
    kTextEffectShadow = 1,
    kTextEffectOutline = 2,
};

enum FontStyle {
    kFontDefault = 1,
    kFontFrontend = 2,  // also "debug"
    kFontLoading = 3,
};

enum {
    kNumFonts = 4,
    kNumFrontendColours = 43,
    kOverlayLines = 10,
    kLineChars = 512,
    kMaxLineBytes = 0x400,
    kMaxLineWords = 32,
    kNumScreenStrings = 128,
    kScreenStringStride = 0x14,
    kMessagePriority = 2,
    kSoundMessageClosed = 8,
    kSubtitleChars = 512,
    kSubtitleLines = 5,
    kSubtitleWordChars = 128,
    kSubtitleFont = 2,
};

extern "C" {
// @abi 0x0053E510 void(s0,s1,s2,s3,s4,s5)
void SetPaletteEntry_0053E510(TextColour* palette, word_t index, word_t red, word_t green, word_t blue, word_t alpha);
// @abi 0x0053BCC0 eax(s0,s1)
BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00580E30 eax()
Heap_t* GetHeap_00580E30();
// @abi 0x00580D80 void(ecx,s0)
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
// @abi 0x00580C30 eax(ecx,s0)
void* Heap_t_Alloc_00580C30(Heap_t* self, int32_t size);

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDB10 eax(ecx,s0)
int32_t String_t_Compare_005FDB10(String_t* self, const char* other);

// @abi 0x0053BDE0 al(ecx,s0,s1)
bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053AFA0 void(ecx)
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B390 void(ecx,s0)
void CIniFileHandler_ReadBool2_0053B390(CIniFileHandler* self, bool* result);
// @abi 0x0053B4C0 eax(ecx,s0,s1)
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);
// @abi 0x0053B530 void(ecx,s0,s1,s2,s3)
void CIniFileHandler_ReadByte4_0053B530(CIniFileHandler* self, uint8_t* a, uint8_t* b, uint8_t* c, uint8_t* d);
// @abi 0x0053B5E0 void(ecx,s0,s1)
void CIniFileHandler_ReadFloatPair_0053B5E0(CIniFileHandler* self, float* a, float* b);
// @abi 0x0053B640 void(ecx,s0,s1,s2,s3)
void CIniFileHandler_ReadFloat4_0053B640(CIniFileHandler* self, float* a, float* b, float* c, float* d);
// @abi 0x0053B8F0 void(ecx,s0)
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);

// @abi 0x00589B80 eax(ecx,s0,s1,s2,s3,s4)
int32_t CTextOverlay_SetPositionAndSize_00589B80(CTextOverlay* self, float x, float y, float width, float height, int32_t a5);
// @abi 0x0058ACB0 void(ecx)
void CTextOverlay_Render_0058ACB0(CTextOverlay* self);
// @abi 0x0058A0E0 void(ecx,s0)
void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, word_t priority);
// @abi 0x0058B2B0 eax(ecx,s0,s1,s2)
int32_t CTextOverlay_SetText_0058B2B0(CTextOverlay* self, const wchar16* text, int32_t playSound, int32_t displayTimeMs);
// @abi 0x00589E70 eax(ecx)
int32_t CTextOverlay_TypewriterStep_00589E70(CTextOverlay* self);
// @abi 0x0058A190 eax(ecx)
uint32_t CTextOverlay_CalcDisplayTime_0058A190(CTextOverlay* self);

// @abi 0x004E08D0 eax()
word_t ReturnZero_004E08D0();
// @abi 0x00562DF0 eax()
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x004B1840 eax()
uint32_t Clock_t_GetElapsedMs_004B1840();
// @abi 0x004C36D0 eax()
word_t IsSubtitleActive_004C36D0();
// @abi 0x004C5540 void(s0,s1)
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);

// @abi 0x0056BAC0 eax(s0)
int32_t WideStrSizeBytes_0056BAC0(const wchar16* text);
// @abi 0x0056B9E0 eax(s0)
int32_t WideStrLenChecked_0056B9E0(const wchar16* text);
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);
// @abi 0x005440E0 st0(s0,s1,s2,s3:b)
float GetTextWidth8_005440E0(const char* text, float scale, int32_t font, bool scaleForLanguage);
// @abi 0x0053EC60 st0(s0,s1)
float GetFontHeight_0053EC60(word_t font, float scale);
// @abi 0x0053F490 void(s0,s1,s2,s3)
void SetTextColour_0053F490(word_t red, word_t green, word_t blue, word_t alpha);
// @abi 0x0042942B void(s0,s1,s2,s3,s4,s5,s6)
void Print8__0042942B(const char* text, float x, float y, float scaleX, float scaleY, float a6, int32_t font);

// @abi 0x0056B5E0 eax(ecx)
wchar16* CSubtitleText_Update_0056B5E0(CSubtitleText* self);
// @abi 0x0060EDD0 void(ecx,s0,s1,s2,s3)
void Rect2D_t_Include_0060EDD0(Rect2D_t* self, float left, float top, float right, float bottom);
// @abi 0x00609600 void(s0,s1)
void PushSetRenderState_00609600(word_t state, word_t value);
// @abi 0x006095E0 void()
void PopAllRenderStates_006095E0();

extern TextColour g_Palette_0075AE30[kNumFrontendColours];

// The loaded fonts. Everything but the two buffers is copied from font.dat as it is.
extern int32_t g_NumFonts_0075AD98;
extern FontGlyph* g_FontGlyphs_0075ADA0[kNumFonts];
extern int32_t* g_FontCharMaps_0075ADB0[kNumFonts];
extern int32_t g_FontLastChar_0075ADC0[kNumFonts];
extern int32_t g_FontFirstChar_0075ADD0[kNumFonts];
extern int32_t g_FontForStyle_0075ADE0[kNumFonts];
extern int32_t g_FontNumGlyphs_0075ADF0[kNumFonts];
extern int32_t g_FontUnknown_0075AE00[kNumFonts];
extern float g_FontHeights_0075AE10[kNumFonts];

extern CTextOverlay g_TextOverlayA_006B3FB8;       // hints and game messages
extern CTextOverlay g_TextOverlayB_006BA3B8;
extern CTextOverlay g_SubtitleOverlay_006C07B8;
extern CTextOverlay g_SystemOverlay_006C6BB8;      // controller, disc and save messages
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern String_t g_TextOverlaySettingsPath_00759564;
extern String_t g_String_0075980C;
extern CSubtitleText g_SubtitleText_0075FCB0;
extern CPlayer* g_Player_00789490;
extern bool g_ExecutionTimeValid_0076E5B2;         // an execution is running
extern int32_t g_Paused_0078949C;
extern int32_t g_Unknown_0078FB4C;
extern bool g_Unknown_0076DE4D;
extern int32_t g_DebugLinesHidden_0075B384;
extern int32_t g_0076DE38;
extern int32_t g_0076DE48;

extern uint8_t vt_CScreenStringsOverlay_006687D8[];
}

static inline wchar16* OverlayLine(CTextOverlay* self, uint32_t line)
{
    return (wchar16*)self->lines + line * kLineChars;
}

// The words of a line, found by JustifyLines.
static inline WordSpan* LineSpans(CTextOverlay* self, int32_t line)
{
    return &AT(WordSpan, self, 0x5494) + line * kMaxLineWords;
}

// Forgets the fonts and sets the first 37 frontend (FE_COL) colours, all of them opaque.
// @fn 0x0053E5C0 void()
extern "C" void InitFrontendPalette_0053E5C0()
{
    static const uint8_t colours[][3] = {
        // black to grey
        {0, 0, 0}, {255, 255, 255}, {200, 200, 200}, {150, 150, 150}, {100, 100, 100}, {50, 50, 50},
        // red
        {150, 20, 0}, {255, 0, 0}, {128, 0, 0}, {64, 0, 0},
        // orange
        {190, 70, 0}, {224, 96, 0}, {192, 64, 0}, {160, 32, 0},
        // green
        {0, 150, 0}, {0, 192, 0}, {0, 128, 0}, {0, 64, 0},
        // blue
        {64, 64, 210}, {0, 0, 192}, {0, 0, 128}, {0, 0, 64},
        // yellow
        {180, 180, 0}, {192, 192, 0}, {128, 128, 0}, {64, 64, 0},
        // magenta
        {255, 0, 255}, {192, 0, 192}, {128, 0, 128}, {64, 0, 64},
        // cyan
        {0, 255, 255}, {0, 192, 192}, {0, 128, 128}, {0, 64, 64},
        // three more, all plain blue
        {0, 0, 255}, {0, 0, 255}, {0, 0, 255},
    };

    g_NumFonts_0075AD98 = 0;
    for (int32_t font = 0; font < kNumFonts; font++) {
        g_FontGlyphs_0075ADA0[font] = nullptr;
        g_FontCharMaps_0075ADB0[font] = nullptr;
    }
    for (uint32_t i = 0; i < sizeof(colours) / sizeof(colours[0]); i++) {
        SetPaletteEntry_0053E510(g_Palette_0075AE30, i, colours[i][0], colours[i][1], colours[i][2], 255);
    }
}

// Reads a 32-bit value of the font file and moves on.
template <class T> static inline void ReadValue(const uint8_t*& cursor, T* out)
{
    *out = AT(T, cursor, 0);
    cursor += sizeof(T);
}

// Loads all fonts of a font file. Each starts with the marker "<FONT>", then come six values, the
// character map and the glyphs. Neither the number of fonts nor the sizes are checked.
// Returns 0 if the file is empty.
// @fn 0x0053E9D0 eax(s0)
extern "C" int32_t LoadFonts_0053E9D0(const char* path)
{
    const char marker[] = "<FONT>";
    BufferedStream* stream = RawFile_Open_0053BCC0(path, 1);
    int32_t size = CallThis<int32_t>(VFUNC(stream, 0x8), stream);
    if (size <= 0) {
        CallThis<void>(VFUNC(stream, 0x18), stream);
        return 0;
    }
    uint8_t* file = (uint8_t*)Mem_Alloc_00580ED0((word_t)size);
    CallThis<void>(VFUNC(stream, 0xC), stream, file, size);
    CallThis<void>(VFUNC(stream, 0x18), stream);

    const int32_t markerLength = (int32_t)sizeof(marker) - 1;
    const uint8_t* end = file + size;
    const uint8_t* cursor = file;
    int32_t font = 0;
    int32_t matched = 0;
    for (;;) {
        bool matches = *cursor++ == (uint8_t)marker[matched];
        if (cursor >= end) {
            break;
        }
        // A mismatch starts over with the next byte, even if this one was a '<'.
        matched = matches ? matched + 1 : 0;
        if (matched != markerLength) {
            continue;
        }
        matched = 0;

        ReadValue(cursor, &g_FontLastChar_0075ADC0[font]);
        ReadValue(cursor, &g_FontFirstChar_0075ADD0[font]);
        ReadValue(cursor, &g_FontForStyle_0075ADE0[font]);
        ReadValue(cursor, &g_FontNumGlyphs_0075ADF0[font]);
        ReadValue(cursor, &g_FontUnknown_0075AE00[font]);
        ReadValue(cursor, &g_FontHeights_0075AE10[font]);

        if (g_FontCharMaps_0075ADB0[font] != nullptr) {
            Heap_t_Free_00580D80(GetHeap_00580E30(), g_FontCharMaps_0075ADB0[font]);
        }
        int32_t mapSize = (g_FontLastChar_0075ADC0[font] + 1) * (int32_t)sizeof(int32_t);
        g_FontCharMaps_0075ADB0[font] = (int32_t*)Heap_t_Alloc_00580C30(GetHeap_00580E30(), mapSize);
        memcpy(g_FontCharMaps_0075ADB0[font], cursor, (uint32_t)mapSize);
        cursor += mapSize;

        if (g_FontGlyphs_0075ADA0[font] != nullptr) {
            Heap_t_Free_00580D80(GetHeap_00580E30(), g_FontGlyphs_0075ADA0[font]);
        }
        int32_t glyphsSize = g_FontNumGlyphs_0075ADF0[font] * (int32_t)sizeof(FontGlyph);
        g_FontGlyphs_0075ADA0[font] = (FontGlyph*)Heap_t_Alloc_00580C30(GetHeap_00580E30(), glyphsSize);
        memcpy(g_FontGlyphs_0075ADA0[font], cursor, (uint32_t)glyphsSize);
        cursor += glyphsSize;
        font++;
    }
    g_NumFonts_0075AD98 = font;
    Mem_Free_00580EF0(file);
    return 1;
}

// Reads the settings of one overlay up to the end of its section. Unknown keys are ignored.
// @fn 0x00589180 void(s0,s1)
extern "C" void ParseTextOverlaySettings_00589180(CIniFileHandler* ini, CTextOverlay* overlay)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, 256);
    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        if (String_t_Compare_005FDB10(&key, "ALIGNCENTER") == 0) {
            bool alignCenter;
            CIniFileHandler_ReadBool2_0053B390(ini, &alignCenter);
            overlay->alignCenter = alignCenter;
        } else if (String_t_Compare_005FDB10(&key, "BORDEREXTENTS") == 0) {
            // Original bug: the borders are fractions of the screen, but lose their fraction here.
            float borderX;
            float borderY;
            CIniFileHandler_ReadFloat2_0053B4C0(ini, &borderX, &borderY);
            overlay->borderX = (float)(int32_t)borderX;
            overlay->borderY = (float)(int32_t)borderY;
        } else if (String_t_Compare_005FDB10(&key, "BACKGROUNDENABLED") == 0) {
            bool enabled;
            CIniFileHandler_ReadBool2_0053B390(ini, &enabled);
            overlay->backgroundEnabled = enabled;
        } else if (String_t_Compare_005FDB10(&key, "BACKGROUNDCOLOR") == 0) {
            alignas(uint32_t) uint8_t colour[4];  // copied as one word
            CIniFileHandler_ReadByte4_0053B530(ini, &colour[0], &colour[1], &colour[2], &colour[3]);
            memcpy(overlay->backgroundColour, colour, sizeof(colour));
        } else if (String_t_Compare_005FDB10(&key, "TEXTCOLOR") == 0) {
            alignas(uint32_t) uint8_t colour[4];  // copied as one word
            CIniFileHandler_ReadByte4_0053B530(ini, &colour[0], &colour[1], &colour[2], &colour[3]);
            memcpy(overlay->textColour, colour, sizeof(colour));
        } else if (String_t_Compare_005FDB10(&key, "FONTSCALE") == 0) {
            float scaleX;
            float scaleY;
            CIniFileHandler_ReadFloatPair_0053B5E0(ini, &scaleX, &scaleY);
            overlay->fontScaleX = scaleX;
            overlay->fontScaleY = scaleY;
        } else if (String_t_Compare_005FDB10(&key, "DISPLAYTIMEMS") == 0) {
            float timeMs;
            CIniFileHandler_ReadFloat_0053B260(ini, &timeMs);
            overlay->minDisplayTimeMs = (uint32_t)(int64_t)timeMs;
        } else if (String_t_Compare_005FDB10(&key, "LINEGAP") == 0) {
            float lineGap;
            CIniFileHandler_ReadFloat_0053B260(ini, &lineGap);
            overlay->lineGap = lineGap;
        } else if (String_t_Compare_005FDB10(&key, "POSITIONANDSIZE") == 0) {
            float x;
            float y;
            float width;
            float height;
            CIniFileHandler_ReadFloat4_0053B640(ini, &x, &y, &width, &height);
            CTextOverlay_SetPositionAndSize_00589B80(overlay, x, y, width, height, 0);
        } else if (String_t_Compare_005FDB10(&key, "UPDATEFREQUENCY") == 0) {
            float timeMs;
            CIniFileHandler_ReadFloat_0053B260(ini, &timeMs);
            overlay->updateFrequencyMs = (int32_t)(int64_t)timeMs;
        } else if (String_t_Compare_005FDB10(&key, "FONT") == 0) {
            String_t value;
            String_t_String_t_005FDA60(&value);
            CIniFileHandler_ReadString_0053B8F0(ini, &value);
            if (String_t_Compare_005FDB10(&value, "FONT_TYPE_DEBUG") == 0) {
                overlay->font = kFontFrontend;
            }
            if (String_t_Compare_005FDB10(&value, "FONT_TYPE_DEFAULT") == 0) {
                overlay->font = kFontDefault;
            } else if (String_t_Compare_005FDB10(&value, "FONT_TYPE_FRONTEND") == 0) {
                overlay->font = kFontFrontend;
            } else if (String_t_Compare_005FDB10(&value, "FONT_TYPE_LOADING") == 0) {
                overlay->font = kFontLoading;
            }
            String_t_Dtor_005FDB40(&value);
        } else if (String_t_Compare_005FDB10(&key, "TEXTEFFECT") == 0) {
            String_t value;
            String_t_String_t_005FDA60(&value);
            CIniFileHandler_ReadString_0053B8F0(ini, &value);
            if (String_t_Compare_005FDB10(&value, "NONE") == 0) {
                overlay->textEffect = kTextEffectNone;
            } else if (String_t_Compare_005FDB10(&value, "SHADOW") == 0) {
                overlay->textEffect = kTextEffectShadow;
            } else if (String_t_Compare_005FDB10(&value, "OUTLINE") == 0) {
                overlay->textEffect = kTextEffectOutline;
            }
            String_t_Dtor_005FDB40(&value);
        }
    }
    String_t_Dtor_005FDB40(&key);
}

// Draws the text overlays, unless a menu is open. While the game is paused two more flags (?)
// can hold them back. The second overlay is hidden while the first one shows a text.
// @fn 0x005896A0 void()
extern "C" void RenderTextOverlays_005896A0()
{
    if (ReturnZero_004E08D0() == 0 && g_Paused_0078949C != 0 && g_Unknown_0078FB4C == 0 && !g_Unknown_0076DE4D) {
        return;
    }
    if (MenuManager_t_GetInstance_00562DF0()->active) {
        return;
    }
    CTextOverlay_Render_0058ACB0(&g_TextOverlayA_006B3FB8);
    if (g_TextOverlayA_006B3FB8.isActive == 0) {
        CTextOverlay_Render_0058ACB0(&g_TextOverlayB_006BA3B8);
    }
    CTextOverlay_Render_0058ACB0(&g_SubtitleOverlay_006C07B8);
    CTextOverlay_Render_0058ACB0(&g_SystemOverlay_006C6BB8);
}

// What is left of some timed job: it copies a string for nothing, reads the clock twice, counts
// the call and clears the request flag 0076DE38. Callers pass an argument that is not used.
// @fn 0x00589710 void(s0)
extern "C" void Sub_00589710(int32_t)
{
    String_t copy;
    String_t_String_t_005FDE20(&copy, &g_String_0075980C);
    Clock_t_GetElapsedMs_004B1840();
    int32_t saved = g_DebugLinesHidden_0075B384;
    g_DebugLinesHidden_0075B384 = 1;
    Clock_t_GetElapsedMs_004B1840();
    g_0076DE48++;
    g_DebugLinesHidden_0075B384 = saved;
    g_0076DE38 = 0;
    String_t_Dtor_005FDB40(&copy);
}

// Shows a message in the main overlay, with sound. False if a subtitle or a priority 1 text is
// on the screen, or the text could not be shown.
// @fn 0x00589790 eax(s0)
extern "C" int32_t ShowMessage_00589790(const wchar16* text)
{
    if (IsSubtitleActive_004C36D0() != 0 || g_TextOverlayA_006B3FB8.priority == 1) {
        return 0;
    }
    CTextOverlay_SetPriority_0058A0E0(&g_TextOverlayA_006B3FB8, kMessagePriority);
    return CTextOverlay_SetText_0058B2B0(&g_TextOverlayA_006B3FB8, text, 1, -1);
}

// Destroys the 128 strings, last one first.
// @fn 0x00589B40 void(ecx)
extern "C" void CScreenStringsOverlay_Dtor_00589B40(CScreenStringsOverlay* self)
{
    self->vtable = (void**)vt_CScreenStringsOverlay_006687D8;
    for (int32_t i = kNumScreenStrings - 1; i >= 0; i--) {
        String_t_Dtor_005FDB40(&AT(String_t, self, 0x14 + i * kScreenStringStride));
    }
}

// @fn 0x005897D0 eax(ecx,s0:b)
extern "C" CScreenStringsOverlay* CScreenStringsOverlay_ScalarDeletingDtor_005897D0(CScreenStringsOverlay* self, uint8_t flags)
{
    CScreenStringsOverlay_Dtor_00589B40(self);
    if ((flags & 1) != 0) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Reads the overlays' settings file. False if it cannot be opened.
// @fn 0x005897F0 al()
extern "C" bool LoadTextOverlaySettings_005897F0()
{
    CIniFileHandler* ini = &g_IniFileHandler_006ECD10;
    if (!CIniFileHandler_Open_0053BDE0(ini, &g_TextOverlaySettingsPath_00759564, 0)) {
        return false;
    }
    String_t section;
    String_t_String_t_005FDDF0(&section, 256);
    while (CIniFileHandler_ReadSectionHeader_0053B0A0(ini, &section)) {
        if (String_t_Compare_005FDB10(&section, "TEXTOVERLAY") == 0) {
            ParseTextOverlaySettings_00589180(ini, &g_TextOverlayA_006B3FB8);
        } else if (String_t_Compare_005FDB10(&section, "PRODUCEROVERLAY") == 0) {
            ParseTextOverlaySettings_00589180(ini, &g_SubtitleOverlay_006C07B8);
        } else if (String_t_Compare_005FDB10(&section, "PERIPHERALOVERLAY") == 0) {
            ParseTextOverlaySettings_00589180(ini, &g_SystemOverlay_006C6BB8);
        }
    }
    CIniFileHandler_Close_0053AFA0(ini);
    String_t_Dtor_005FDB40(&section);
    return true;
}

// Copies the next lines into view and moves on: by a line until ten are visible, then by a line
// or by a page. False when all lines have been shown.
// @fn 0x00589DC0 eax(ecx)
extern "C" int32_t CTextOverlay_NextPage_00589DC0(CTextOverlay* self)
{
    if (self->firstVisibleLine > self->lastLine) {
        return 0;
    }
    wchar16* visible = (wchar16*)self->visibleLines;
    for (int32_t i = 0; i < kOverlayLines; i++) {
        visible[i * kLineChars] = 0;
    }
    for (uint32_t i = 0; i < self->numVisibleLines; i++) {
        memcpy(visible + i * kLineChars, OverlayLine(self, self->firstVisibleLine + i), kLineChars * sizeof(wchar16));
    }
    if (self->numVisibleLines < kOverlayLines) {
        self->numVisibleLines++;
    } else if (self->scrollByLine != 0) {
        self->firstVisibleLine++;
    } else {
        self->firstVisibleLine += kOverlayLines;
    }
    return 1;
}

// True if the text starts with "~!~", which stands for "no text".
// @fn 0x00589FA0 eax(s0)
extern "C" int32_t IsNoTextMarker_00589FA0(const wchar16* text)
{
    return text[0] == '~' && text[1] == '!' && text[2] == '~';
}

// Adds `extra` to the end of a text in a buffer of 512 characters, terminator included.
// Null, and no change, if it does not fit.
// @fn 0x00589FE0 eax(s0,s1)
extern "C" wchar16* AppendWide_00589FE0(wchar16* text, const wchar16* extra)
{
    uint32_t length = (uint32_t)WideStrSizeBytes_0056BAC0(text) - (uint32_t)sizeof(wchar16);
    uint32_t extraSize = (uint32_t)WideStrSizeBytes_0056BAC0(extra);  // with the terminator
    if (extraSize + length > kMaxLineBytes) {
        return nullptr;
    }
    memcpy((uint8_t*)text + (int32_t)length, extra, extraSize);
    return text;
}

// Copies a text of up to 512 characters. Null, and no copy, if it is longer.
// Original bug: it also measures what `out` held before, and fails if that is too long.
// @fn 0x0058A030 eax(s0,s1)
extern "C" wchar16* CopyWide512_0058A030(wchar16* out, const wchar16* text)
{
    uint32_t oldSize = (uint32_t)WideStrLenChecked_0056B9E0(out) * 2;
    uint32_t size = (uint32_t)WideStrLenChecked_0056B9E0(text) * 2;
    if (oldSize > kMaxLineBytes || size > kMaxLineBytes) {
        return nullptr;
    }
    memcpy(out, text, size + sizeof(wchar16));
    return out;
}

// Copies at most `count` characters, with a terminator only if the text is shorter than that.
// Returns the number copied. (A text of more than 513 characters has the length -1 here.)
// @fn 0x0058A080 eax(s0,s1,s2)
extern "C" int32_t CopyWideN_0058A080(wchar16* out, const wchar16* text, int32_t count)
{
    int32_t length = WideStrLenChecked_0056B9E0(text);
    if (length >= count) {
        length = count;
    }
    memcpy(out, text, (uint32_t)length * 2);
    if (length < count) {
        out[length] = 0;
    }
    return length;
}

// Whether a line of this width fits into the box. The word itself is not used.
// @fn 0x0058A0C0 eax(ecx,s0,s1)
extern "C" int32_t CTextOverlay_FitsWidth_0058A0C0(CTextOverlay* self, const wchar16*, float width)
{
    return self->boxWidth > width;
}

// Width on screen of one word of a line.
// @fn 0x0058A0F0 st0(ecx,s0,s1,s2)
extern "C" float WordSpan_t_MeasureWidth_0058A0F0(const WordSpan* self, const wchar16* line, float scale, int32_t font)
{
    wchar16 word[kLineChars];
    int32_t length = self->end - self->start;
    CopyWideN_0058A080(word, line + self->start, length);
    word[length] = 0;
    return GetTextWidth_00543F30(word, scale, font, false);
}

// Number of lines before the first empty one.
// @fn 0x0058A170 eax(ecx)
extern "C" int32_t CTextOverlay_CountLines_0058A170(CTextOverlay* self)
{
    int32_t count = 0;
    while (count < kOverlayLines && *OverlayLine(self, (uint32_t)count) != 0) {
        count++;
    }
    return count;
}

// Runs the overlay's timers: types the next character, or shows the next page when the current
// one has been up long enough. After the last page the overlay closes, with a sound if asked for.
// The page time stands still during an execution.
// @fn 0x0058A3D0 void(ecx,s0,s1)
extern "C" void CTextOverlay_Update_0058A3D0(CTextOverlay* self, int32_t timeStepMs, int32_t playSound)
{
    if (self->isActive == 0) {
        return;
    }
    if (self->typewriter != 0 && self->typewriterDone == 0) {
        self->typewriterTimeLeft -= timeStepMs;
        if (self->typewriterTimeLeft < 0) {
            if (CTextOverlay_TypewriterStep_00589E70(self) == 0) {
                self->typewriterDone = 1;
            }
            self->typewriterTimeLeft = self->typewriterDelayMs;
        }
        return;
    }

    if (g_Player_00789490 == nullptr || !g_ExecutionTimeValid_0076E5B2) {
        self->timeLeftMs -= timeStepMs;
    }
    if (self->timeLeftMs > 0) {
        return;
    }
    // With an update time of -1 the last page stays up.
    if (CTextOverlay_NextPage_00589DC0(self) == 0 && self->updateFrequencyMs != -1) {
        self->isActive = 0;
        CTextOverlay_SetPriority_0058A0E0(self, 0);
        if (playSound != 0) {
            cDMAudio_PlayFrontEndSound_004C5540(kSoundMessageClosed, -1.0f);
        }
    }
    self->timeLeftMs = self->updateFrequencyMs;
}

// Starts showing the text that has been laid out. A time of 0 or less means a time that suits
// the length of the text.
// @fn 0x0058A4A0 eax(ecx,s0)
extern "C" int32_t CTextOverlay_Start_0058A4A0(CTextOverlay* self, int32_t displayTimeMs)
{
    self->isActive = 1;
    self->firstVisibleLine = 0;
    if (self->scrollByLine == 0 && self->typewriter == 0) {
        self->numVisibleLines = kOverlayLines;
    } else {
        self->numVisibleLines = 1;
    }
    self->typewriterColumn = 1;
    self->typewriterDone = 0;
    if (self->typewriter != 0) {
        CTextOverlay_TypewriterStep_00589E70(self);
    } else {
        CTextOverlay_NextPage_00589DC0(self);
    }
    if (displayTimeMs <= 0) {
        displayTimeMs = (int32_t)CTextOverlay_CalcDisplayTime_0058A190(self);
    }
    self->timeLeftMs = displayTimeMs;
    return 1;
}

// Splits each line into words and spreads them over the width of the box. The last line keeps
// normal spaces. The number of words is not checked: more than 32 run into the next line's.
// @fn 0x0058A790 void(ecx)
extern "C" void CTextOverlay_JustifyLines_0058A790(CTextOverlay* self)
{
    for (int32_t line = 0; line < kOverlayLines; line++) {
        WordSpan* first = LineSpans(self, line);
        first->start = 0;
        first->end = 0;
    }

    for (int32_t line = 0; line < CTextOverlay_CountLines_0058A170(self); line++) {
        const wchar16* text = OverlayLine(self, (uint32_t)line);
        WordSpan* spans = LineSpans(self, line);
        int32_t numWords = 0;
        int32_t pos = 0;
        for (;;) {
            while (text[pos] == ' ') {
                pos++;
            }
            if (text[pos] == 0) {
                break;
            }
            WordSpan* span = &spans[numWords++];
            span->start = pos;
            while (text[pos] != ' ' && text[pos] != 0) {
                pos++;
            }
            span->x = 0.0f;
            span->end = pos;
        }

        if (numWords > 1) {
            float wordsWidth = 0.0f;
            for (int32_t i = 0; i < numWords; i++) {
                wordsWidth = (float)((double)WordSpan_t_MeasureWidth_0058A0F0(&spans[i], text, self->fontScaleX, self->font) +
                                     wordsWidth);
            }
            float gap;
            if (line < CTextOverlay_CountLines_0058A170(self) - 1) {
                gap = (float)(((double)self->boxWidth - wordsWidth) / (numWords - 1));
            } else {
                const wchar16 space[2] = {' ', 0};
                gap = GetTextWidth_00543F30(space, self->fontScaleX, self->font, false);
            }
            spans[0].x = 0.0f;
            for (int32_t i = 0; i < numWords - 1; i++) {
                float width = WordSpan_t_MeasureWidth_0058A0F0(&spans[i], text, self->fontScaleX, self->font);
                spans[i + 1].x = (float)((double)spans[i].x + width + gap);
            }
        }
        if (numWords < kMaxLineWords) {
            spans[numWords].end = 0;
            spans[numWords].start = 0;
        }
    }
}

// Splits a subtitle into lines, at "~NL~" and where a line gets wider than 0.85 of the screen;
// the text is cut up in place. Returns the number of lines.
// Original bugs, all kept:
// - `lines` has room for five, but the sixth is stored too, over the start of `word`. If the
//   text ends in that line it is counted as well, and the caller draws from a garbage pointer
//   (unless the last word is the one that started the line: then nothing overwrote the pointer).
// - the last word is measured without its last character.
// - the word that starts a new line is counted twice in that line's width.
// - the length of a word is not checked against the size of `word`.
static int32_t SplitSubtitle(char* text, char** lines, char* word)
{
    char* cursor = text;
    float lineWidth = 0.0f;
    int32_t lineIndex = 0;
    lines[0] = text;
    for (;;) {
        char* next = cursor + 1;
        char* space = strchr(next, ' ');
        char* lineBreak = strstr(next, "~NL~");
        if (lineBreak == nullptr) {
            lineBreak = strstr(next, "~nl~");
        }
        if (lineBreak != nullptr && (space == nullptr || space > lineBreak)) {
            *lineBreak = '\0';
            cursor = lineBreak + 4;
            lineWidth = 0.0f;
            if (lineIndex >= kSubtitleLines) {
                return lineIndex;
            }
            lines[++lineIndex] = cursor;
            continue;
        }

        bool isLastWord = space == nullptr;
        uint32_t length = isLastWord ? (uint32_t)strlen(next) : (uint32_t)(space - cursor);
        memcpy(word, cursor, length);
        word[length] = '\0';
        float wordWidth = GetTextWidth8_005440E0(word, 0.8f, kSubtitleFont, false);
        double newWidth = (double)wordWidth + lineWidth;
        if (newWidth >= (double)0.85f) {
            // The word goes to a new line; its leading space ends the old one.
            *cursor = '\0';
            lineWidth = wordWidth;
            cursor = next;
            if (lineIndex >= kSubtitleLines) {
                return lineIndex;
            }
            lines[++lineIndex] = cursor;
        } else {
            cursor = space;
            lineWidth = (float)newWidth;
        }
        if (isLastWord) {
            return lineIndex + 1;
        }
    }
}

// Advances the cutscene subtitles and works out the screen area of the current one, centred at
// the bottom of the screen. Draws it too if `draw` is set, with a small shadow. A line "-" is
// left empty.
// @fn 0x0060EE60 eax(s0,s1)
extern "C" Rect2D_t* Subtitles_DrawAndMeasure_0060EE60(Rect2D_t* bounds, int32_t draw)
{
    // The word buffer lies right behind the five line pointers, see SplitSubtitle.
    char* lines[kSubtitleLines + kSubtitleWordChars / 4];
    char* word = (char*)&lines[kSubtitleLines];
    char text[kSubtitleChars];

    const wchar16* wide = CSubtitleText_Update_0056B5E0(&g_SubtitleText_0075FCB0);
    memset(text, 0, sizeof(text));
    for (int32_t i = 0; i < kSubtitleChars; i++) {
        text[i] = (char)wide[i];
        if (wide[i] == 0) {
            break;
        }
    }
    text[kSubtitleChars - 1] = '\0';

    int32_t numLines = 0;
    if (text[0] != '\0') {
        numLines = SplitSubtitle(text, lines, word);
    }

    float lineHeight = GetFontHeight_0053EC60(kSubtitleFont, 1.0f);
    float y = 0.82f;
    if (numLines > 2) {
        y = (float)((double)0.82f - (double)(numLines - 2) * lineHeight);
    }

    PushSetRenderState_00609600(6, 0);
    PushSetRenderState_00609600(12, 1);
    PushSetRenderState_00609600(10, 5);
    PushSetRenderState_00609600(11, 6);
    PushSetRenderState_00609600(41, 1);
    PushSetRenderState_00609600(21, 0);

    bounds->minX = 0.0f;
    bounds->valid = 0;
    bounds->minY = 0.0f;
    bounds->maxX = 0.0f;
    bounds->maxY = 0.0f;
    // An empty area: any rectangle included in it replaces the limits.
    bounds->minX = 10000000.0f;
    bounds->minY = 10000000.0f;
    bounds->maxX = -10000000.0f;
    bounds->maxY = -10000000.0f;

    for (int32_t i = 0; i < numLines; i++) {
        const char* line = lines[i];
        bool isDash = line[0] == '-' && line[1] == '\0';
        if (line[0] != '\0' && !isDash) {
            float width = GetTextWidth8_005440E0(line, 0.8f, kSubtitleFont, false);
            float margin = (float)(lineHeight * 0.5);
            float x = (float)(0.5 - width * 0.5);
            if (draw != 0) {
                SetTextColour_0053F490(0, 0, 0, 255);
                Print8__0042942B(line, (float)(x + 0.002), (float)(y + 0.002), 0.8f, 1.0f, 0.0f, kSubtitleFont);
                SetTextColour_0053F490(210, 210, 210, 255);
                Print8__0042942B(line, x, y, 0.8f, 1.0f, 0.0f, kSubtitleFont);
            }
            Rect2D_t_Include_0060EDD0(bounds, (float)((double)x - margin), y, (float)((double)x + margin + width),
                                      (float)((double)y + lineHeight));
        }
        y = (float)((double)y + lineHeight);
    }
    PopAllRenderStates_006095E0();
    return bounds;
}
