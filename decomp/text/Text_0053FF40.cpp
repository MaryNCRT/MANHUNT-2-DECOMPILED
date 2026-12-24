// On-screen text: the ~commands~ inside strings (colours, key names, special characters) and
// the drawing of a CTextOverlay box.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTextOverlay.h"

// Text is stored as 16-bit characters.
typedef uint16_t wchar16;

enum {
    kMaxCommandChars = 32,
    kDefaultColour = -1,  // in the colour table: back to the default text colour
    kLineChars = 512,
    kMaxLineWords = 32,
};

// A print command and the number that goes with it.
struct PrintCommand {
    const char* name;
    int32_t value;
};

// A command that prints two ordinary characters: the shoulder buttons.
struct ButtonCommand {
    const char* name;
    wchar16 letters[2];
};

// One word of a justified line: characters [start, end) of the line and its place in it.
struct WordSpan {
    int32_t start;
    int32_t end;
    float x;
};
MH2_SIZE(WordSpan, 0xC);

// Palette indices for SetInlineTextColour.
static const PrintCommand kColourCommands[] = {
    {"black", 0}, {"white", 1}, {"grey", 2}, {"grey2", 3}, {"grey3", 4}, {"grey4", 5}, {"red", 6},
    {"red2", 7}, {"red3", 8}, {"red4", 9}, {"orange", 10}, {"orange2", 11}, {"orange3", 12}, {"orange4", 13},
    {"green", 14}, {"green2", 15}, {"green3", 16}, {"green4", 17}, {"blue", 18}, {"blue2", 19}, {"blue3", 20},
    {"blue4", 21}, {"yellow", 22}, {"yellow2", 23}, {"yellow3", 24}, {"yellow4", 25}, {"magenta", 26},
    {"magenta2", 27}, {"magenta3", 28}, {"magenta4", 29}, {"cyan", 30}, {"cyan2", 31}, {"cyan3", 32},
    {"cyan4", 33}, {"colour", kDefaultColour}, {"colour_pickup", 34}, {"colour_location", 35},
    {"colour_person", 36}, {"colour_location2", 37}, {"colour_location3", 38}, {"colour_location4", 39},
    {"colour_person2", 40}, {"colour_person3", 41}, {"colour_person4", 42},
};

// Actions of PlayerConfig_t; the command prints the name of the key bound to it.
static const PrintCommand kActionCommands[] = {
    {"ACTION_USE", 0}, {"ACTION_LOOKBACK", 2}, {"ACTION_RELOAD", 3}, {"ACTION_PICKUP", 4}, {"ACTION_DROP", 5},
    {"ACTION_RECENTRE", 6}, {"ACTION_FIRE1", 7}, {"ACTION_FIRE2", 8}, {"ACTION_PUNCH", 9},
    {"ACTION_SHOOT", 10}, {"ACTION_JUMP", 11}, {"ACTION_GRAPPLE", 12}, {"ACTION_GRAPPLE_BLOCK", 13},
    {"ACTION_BLOCK", 14}, {"ACTION_INVENT_DISPLAY", 15}, {"ACTION_INVENT_SWAP", 16},
    {"ACTION_MOVE_FORWARD", 17}, {"ACTION_MOVE_BACKWARDS", 18}, {"ACTION_MOVE_LEFT", 19},
    {"ACTION_MOVE_RIGHT", 20}, {"ACTION_PEEKL", 21}, {"ACTION_PEEKR", 22}, {"ACTION_FREEPEEK", 23},
    {"ACTION_MENU", 24}, {"ACTION_ZOOMIN", 25}, {"ACTION_ZOOMOUT", 26}, {"ACTION_SPRINT", 27},
    {"ACTION_SNEAK", 28}, {"ACTION_RUN", 29}, {"ACTION_PEEK", 30}, {"ACTION_ZOOMAIM", 31},
    {"ACTION_LOCKON", 32}, {"ACTION_MONKEYAIM", 33}, {"ACTION_FREEAIM", 34}, {"ACTION_HEADSHOT", 35},
    {"ACTION_BODYSHOT", 36}, {"ACTION_TURN180", 37}, {"ACTION_LOOKAROUND", 38},
    {"ACTION_INVENTORY_SLOT1", 39}, {"ACTION_INVENTORY_SLOT2", 40}, {"ACTION_INVENTORY_SLOT3", 41},
    {"ACTION_INVENTORY_SLOT4", 42}, {"ACTION_INVENTORY_SLOT_UP", 43}, {"ACTION_INVENTORY_SLOT_DOWN", 44},
    {"ACTION_CRAWL", 45}, {"ACTION_CROUCH", 46}, {"ACTION_CLIMB", 47}, {"ACTION_EXECUTE", 53},
    {"ACTION_WALLSQUASH", 1}, {"ACTION_TOGGLE_TORCH", 48}, {"ACTION_SWITCH_TARGET_LEFT", 49},
    {"ACTION_SWITCH_TARGET_RIGHT", 50}, {"ACTION_GETUP", 51}, {"ACTION_STRAFEMODIFIER", 52},
};

static const ButtonCommand kButtonCommands[] = {
    {"l1", {'L', '1'}}, {"l2", {'L', '2'}}, {"r1", {'R', '1'}}, {"r2", {'R', '2'}},
};

// Characters of the font.
static const PrintCommand kSymbolCommands[] = {
    {"TM", 0xFE}, {"(C)", 0xFB}, {"(R)", 0xFA}, {"star", 0xF8}, {"star2", 0xF9},
    {"left", 2}, {"right", 1}, {"up", 3}, {"down", 4}, {"nbsp", ' '},
};
static const wchar16 kUnknownCommandSymbol = 0xF6;

extern "C" {
// @abi 0x0053FF20 void(s0)
void SetInlineTextColour_0053FF20(int32_t colour);
// @abi 0x0053FA80 void()
void SetDefaultTextColour_0053FA80();
// @abi 0x0041EF6C void(s0,s1)
void PlayerConfig_t_DrawKeyName_0041EF6C(int32_t action, int32_t measureMode);
// @abi 0x0053FD20 void(s0,s1,s2:b)
void PrintChar_0053FD20(const wchar16* character, int32_t measureMode, bool drawMissing);
// @abi 0x0058AA50 eax(ecx,s0)
int32_t CTextOverlay_LayoutText_0058AA50(CTextOverlay* self, const char* text);
// @abi 0x0058AB80 eax(ecx,s0)
int32_t CTextOverlay_LayoutTextWide_0058AB80(CTextOverlay* self, const wchar16* text);
// @abi 0x0058A4A0 eax(ecx,s0)
int32_t CTextOverlay_Start_0058A4A0(CTextOverlay* self, int32_t displayTimeMs);
// @abi 0x0053F5B0 void(s0,s1,s2,s3)
void Sub_0053F5B0(float* width, float* x, float* height, float* y);
// @abi 0x0053EC60 st0(s0,s1)
float GetFontHeight_0053EC60(word_t style, float scale);
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool keepReference, bool centreVertically);
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                               void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
// @abi 0x0053F490 void(s0,s1,s2,s3)
void SetTextColour_0053F490(word_t red, word_t green, word_t blue, word_t alpha);
// @abi 0x0058A080 eax(s0,s1,s2)
int32_t CopyWideN_0058A080(wchar16* out, const wchar16* text, int32_t count);
// @abi 0x00544180 void(s0,s1,s2,s3,s4,s5,s6,s7:b)
void PrintText_00544180(wchar16* text, float x, float y, float scaleX, float scaleY, float a6, int32_t style, bool scaleForLanguage);
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);

extern int32_t g_InlineCommandsDraw_0075B634;  // 0 while measuring and for the shadow or outline pass
extern char g_TextScratch_00759840[];
extern uint32_t g_MemoryStickNumber_0076B318;  // what ~memstick~ prints (free or needed space?)
extern bool g_DrawingDiscMessage_007064DD;     // the disc check is drawing its own message
extern CPlayer* g_Player_00789490;
extern bool g_ExecutionTimeValid_0076E5B2;     // an execution is running
extern bool g_0076DE4E;                        // lets overlays be drawn during an execution
extern int32_t g_TextEffect_0075B690;          // 0 none, 1 shadow, 2 outline
extern float g_TextEffectOffsetX_0075B694;
extern float g_TextEffectOffsetY_0075B698;
}

// Prints a number of up to five digits without leading zeros; prints nothing for 0.
static void PrintNumber(uint32_t number, int32_t measureMode)
{
    bool started = false;
    for (uint32_t unit = 10000; unit != 0; unit /= 10) {
        uint32_t digit = number / unit;
        number -= digit * unit;
        if (digit != 0) {
            started = true;
        }
        if (started) {
            wchar16 character = (wchar16)(digit + '0');
            PrintChar_0053FD20(&character, measureMode, true);
        }
    }
}

// Carries out one print command. Colours are left alone while measuring.
static void RunPrintCommand(const char* name, int32_t measureMode)
{
    for (const PrintCommand& command : kColourCommands) {
        if (_stricmp(name, command.name) == 0) {
            if (g_InlineCommandsDraw_0075B634 != 0) {
                if (command.value == kDefaultColour) {
                    SetDefaultTextColour_0053FA80();
                } else {
                    SetInlineTextColour_0053FF20(command.value);
                }
            }
            return;
        }
    }
    for (const PrintCommand& command : kActionCommands) {
        if (_stricmp(name, command.name) == 0) {
            PlayerConfig_t_DrawKeyName_0041EF6C(command.value, measureMode);
            return;
        }
    }
    for (const ButtonCommand& command : kButtonCommands) {
        if (_stricmp(name, command.name) == 0) {
            wchar16 character = command.letters[0];
            PrintChar_0053FD20(&character, measureMode, true);
            character = command.letters[1];
            PrintChar_0053FD20(&character, measureMode, true);
            return;
        }
    }
    if (_stricmp(name, "memstick") == 0) {
        PrintNumber(g_MemoryStickNumber_0076B318, measureMode);
        return;
    }
    if (_stricmp(name, "savename") == 0) {
        return;  // known, but prints nothing on PC
    }
    for (const PrintCommand& command : kSymbolCommands) {
        if (_stricmp(name, command.name) == 0) {
            wchar16 character = (wchar16)command.value;
            PrintChar_0053FD20(&character, measureMode, true);
            return;
        }
    }
    wchar16 character = kUnknownCommandSymbol;
    PrintChar_0053FD20(&character, measureMode, true);
    sprintf(g_TextScratch_00759840, "Unknown print command \"%s\"", name);
}

// Carries out the ~command~ at text[*index], and any that follow it directly, and moves *index
// past them. An empty command (~~) is skipped and ends the run. Returns 0, with *index still at
// the command, when the closing ~ is missing.
// The name's length is not checked: more than 31 characters overflow the buffer, as in the original.
// @fn 0x0053FF40 eax(s0,s1,s2,s3)
extern "C" int32_t ParsePrintCommand_0053FF40(const wchar16* text, int32_t* index, int32_t length, int32_t measureMode)
{
    char name[kMaxCommandChars];
    for (;;) {
        int32_t nameLength = 0;
        int32_t pos = *index + 1;
        for (; pos < length && text[pos] != '~'; pos++) {
            name[nameLength++] = (char)text[pos];
        }
        if (pos >= length) {
            // The original also passes the unfinished name, which the format does not use.
            sprintf(g_TextScratch_00759840, "Print function command string error!", name);
            return 0;
        }
        name[nameLength] = '\0';
        if (nameLength <= 0) {
            *index += nameLength + 2;
            return 1;
        }

        RunPrintCommand(name, measureMode);

        // The next character is read even when it is past `length`.
        *index += nameLength + 2;
        if (text[*index] != '~') {
            return 1;
        }
    }
}

// Draws the background box, a border around the rectangle on all sides.
static void DrawBox(float* x, float* y, float width, float height, float border, int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    float borderX = border;
    float borderY = border;
    AdjustRectForAspect_0053F5F0(x, y, &borderX, &borderY, false, false);
    CIm_t_DrawSprite_0042041B((float)((double)*x - borderX), (float)((double)*y - borderY),
                              (float)((double)borderX * 2.0 + width), (float)((double)borderY * 2.0 + height),
                              red, green, blue, alpha, nullptr, false, 0, 0);
}

// Height from the top of the first line that has text to the bottom of the last one; 0 without text.
static float UsedTextHeight(const CTextOverlay* self)
{
    int32_t first = -1;
    int32_t last = -1;
    for (uint32_t i = 0; i < self->numVisibleLines; i++) {
        if (self->lines[i * kLineChars] != 0) {
            if (first == -1) {
                first = (int32_t)i;
            }
            last = (int32_t)i;
        }
    }
    if (first < 0) {
        return 0.0f;
    }
    double fontHeight = GetFontHeight_0053EC60(self->font, self->fontScaleY);
    return (float)(((double)self->linePositions[last * 2 + 1] - self->linePositions[first * 2 + 1]) + fontHeight);
}

// Draws the overlay: its shadow and background boxes, then the visible lines. A text that is
// still set by pointer is laid out and started again first. Nothing is drawn while an execution
// runs, except for the disc message.
// @fn 0x0058ACB0 void(ecx)
extern "C" void CTextOverlay_Render_0058ACB0(CTextOverlay* self)
{
    if (self->isActive == 0) {
        return;
    }
    if (!g_DrawingDiscMessage_007064DD && g_Player_00789490 != nullptr && g_ExecutionTimeValid_0076E5B2 && !g_0076DE4E) {
        return;
    }

    if (self->narrowText != nullptr) {
        CTextOverlay_LayoutText_0058AA50(self, self->narrowText);
        CTextOverlay_Start_0058A4A0(self, self->timeLeftMs);
    } else if (self->wideText != nullptr) {
        CTextOverlay_LayoutTextWide_0058AB80(self, (const wchar16*)self->wideText);
        CTextOverlay_Start_0058A4A0(self, self->timeLeftMs);
    }

    float screenWidth, screenX, screenHeight, screenY;
    Sub_0053F5B0(&screenWidth, &screenX, &screenHeight, &screenY);  // only the origin is used

    float usedHeight = 0.0f;
    if (self->centreVertically) {
        usedHeight = UsedTextHeight(self);
    }

    float width = self->boxWidth;
    float height = self->boxHeight;
    if (self->typewriter == 0 && self->scrollByLine == 0) {
        height = (float)((double)(uint32_t)(self->lastLine + 1) * ((double)self->lineGap * self->fontHeight));
    }
    float x = (float)((double)self->linePositions[0] + screenX);
    float y = (float)((double)self->linePositions[1] + screenY);

    // The header's borderY is used in both directions here.
    if (AT(int32_t, self, 0x63E0) != 0) {  // a larger, fainter black box behind the background
        float border = (float)((double)self->borderY * 1.2f);
        int32_t alpha = (uint8_t)(int32_t)(self->backgroundColour[3] * 0.25);
        DrawBox(&x, &y, width, height, border, 0, 0, 0, alpha);
    }
    if (self->backgroundEnabled) {
        const uint8_t* colour = self->backgroundColour;
        DrawBox(&x, &y, width, height, self->borderY, colour[0], colour[1], colour[2], colour[3]);
    }

    SetTextColour_0053F490(self->textColour[0], self->textColour[1], self->textColour[2], self->textColour[3]);
    g_TextEffect_0075B690 = self->textEffect;
    g_TextEffectOffsetX_0075B694 = 0.002f;
    g_TextEffectOffsetY_0075B698 = 0.002f;

    float originY = screenY;
    if (self->centreVertically) {
        originY = (float)(((double)self->boxHeight - usedHeight) * 0.5 + screenY);
    }

    for (uint32_t line = 0; line < self->numVisibleLines; line++) {
        float scaleX = self->fontScaleX;
        float scaleY = self->fontScaleY;
        const float* position = &self->linePositions[line * 2];

        if (self->justify != 0) {
            // Word by word, each at the place JustifyLines gave it.
            float lineX = position[0];
            float lineY = position[1];
            const WordSpan* span = &AT(WordSpan, self, 0x5494) + line * kMaxLineWords;
            for (int32_t i = 0; i < kMaxLineWords; i++, span++) {
                if (span->start == 0 && span->end == 0) {
                    break;
                }
                wchar16 word[kLineChars];
                int32_t length = span->end - span->start;
                CopyWideN_0058A080(word, (const wchar16*)&self->lines[(int32_t)line * kLineChars + span->start], length);
                word[length] = 0;
                PrintText_00544180(word, (float)((double)lineX + screenX + span->x), (float)((double)lineY + originY),
                                   scaleX, scaleY, 0.0f, self->font, false);
            }
        } else {
            wchar16* text = (wchar16*)&self->visibleLines[line * kLineChars];
            if (text[0] == 0) {
                break;
            }
            float lineX = position[0];
            float lineY = position[1];
            if (self->alignCenter) {
                lineX = (float)(0.5 - (double)GetTextWidth_00543F30(text, self->fontScaleX, self->font, false) * 0.5);
            }
            float halfBorder = (float)(self->borderY * 0.5);
            PrintText_00544180(text, (float)((double)lineX + screenX), (float)((double)lineY + originY - halfBorder),
                               scaleX, scaleY, 0.0f, self->font, false);
        }
    }
    g_TextEffect_0075B690 = 0;
}
