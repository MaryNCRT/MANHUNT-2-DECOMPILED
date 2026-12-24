// Drawing of the on-screen debug text lines.
#include "mh2/types.h"

namespace {
constexpr int32_t kNumDebugLines = 26;
constexpr float kDebugTextScale = 0.7f;
constexpr int32_t kDebugFont = 1;
} // namespace

extern "C" {
extern int32_t g_DebugLinesShown_0075B388;
extern int32_t g_DebugLineUsed_0075B38C[kNumDebugLines];
extern int32_t g_DebugLineRightAligned_0075B45C[kNumDebugLines];
extern char* g_DebugLineText_0075B4C4[kNumDebugLines];

// @abi 0x005440E0 st0(s0,s1,s2,s3:b)
float GetTextWidth8_005440E0(const char* text, float scale, int32_t font, bool scaleForLanguage);
// @abi 0x0053F490 void(s0,s1,s2,s3)
void SetTextColour_0053F490(word_t red, word_t green, word_t blue, word_t alpha);
// @abi 0x0053EC60 st0(s0,s1)
float GetFontHeight_0053EC60(word_t font, float scale);
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                               void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
// @abi 0x0042942B void(s0,s1,s2,s3,s4,s5,s6)
void Print8__0042942B(const char* text, float x, float y, float scaleX, float scaleY, float a6, int32_t font);
}

// Draws every debug line in use, white on a translucent box. Line 0 is always shown, centred on a
// dark red box; the others only when the debug lines are switched on, at the left or right edge on black.
// @fn 0x00545070 void()
extern "C" void DebugLines_Draw_00545070()
{
    for (int32_t line = 0; line < kNumDebugLines; line++) {
        if (!g_DebugLineUsed_0075B38C[line])
            continue;

        float textWidth = GetTextWidth8_005440E0(g_DebugLineText_0075B4C4[line], kDebugTextScale, kDebugFont, false);
        float x = (float)(0.5 - textWidth * 0.5);
        float y = (float)(line * (double)0.038f + (double)0.01f);
        int32_t boxRed = 128;
        if (line > 0) {
            if (!g_DebugLinesShown_0075B388)
                return;
            x = g_DebugLineRightAligned_0075B45C[line] ? 0.954f : 0.042f;
            boxRed = 0;
        }

        SetTextColour_0053F490(255, 255, 255, 255);
        float boxHeight = GetFontHeight_0053EC60(kDebugFont, kDebugTextScale);
        float boxWidth = (float)(textWidth + (double)0.02f);
        if (!g_DebugLineRightAligned_0075B45C[line]) {
            CIm_t_DrawSprite_0042041B((float)(x - (double)0.01f), y, boxWidth, boxHeight, boxRed, 0, 0, 112, nullptr, false, 0, 0);
        } else {
            CIm_t_DrawSprite_0042041B((float)(x - (double)0.01f - textWidth), y, boxWidth, boxHeight, boxRed, 0, 0, 112, nullptr, false, 0, 0);
            x = x - textWidth;
        }
        Print8__0042942B(g_DebugLineText_0075B4C4[line], x, y, kDebugTextScale, kDebugTextScale, 0.0f, kDebugFont);
    }
}
