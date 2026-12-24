// Layered menu backgrounds and pages of the front end: the drifting background layers with their
// TV inset and flashes, the page effects, the parsing of their menu file keywords, the tiled
// texture animation and the word-wrapped menu text.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/FlexTextPart_t.h"
#include "mh2/classes/KeyFrameAnimPlayer_t.h"
#include "mh2/classes/KeyFrameAnim_t.h"
#include "mh2/classes/KeyFrame_t.h"
#include "mh2/classes/LayeredBackground.h"
#include "mh2/classes/LayeredBackgroundManager_t.h"
#include "mh2/classes/LayeredPage.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/PageEffectSettings_t.h"
#include "mh2/classes/RandomOverlay.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TexAnimator.h"
#include "mh2/classes/TextureManager_t.h"
#include "mh2/classes/TvLayerInset.h"
#include "mh2/classes/neo_FlexText.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_Page.h"
#include "mh2/classes/neo_Picture.h"

// Text is stored as 16-bit characters.
typedef uint16_t wchar16;

// One of the three layers of a LayeredBackground.
struct BackgroundLayer {
    String_t textureName;
    Vec4 restPosition;  // z is the distance from the camera
    Vec4 position;      // drifts around restPosition
    Vec2 size;
    Vec2 driftRange;
    float driftSpeed;
    float time;  // grows by 0.02 each frame
    void* texture;
};
MH2_SIZE(BackgroundLayer, 0x44);

// A std::vector<Vec2>.
struct Vec2Vector {
    uint32_t unused;
    Vec2* begin;
    Vec2* end;
    Vec2* capacityEnd;
};
MH2_SIZE(Vec2Vector, 0x10);

// A word of a FlexText: the characters from `start` up to `end` of one of its parts.
struct FlexTextWord {
    int32_t part;
    int32_t start;
    int32_t end;
    float width;
};
MH2_SIZE(FlexTextWord, 0x10);

// One line of a FlexText after its words have been laid out.
struct FlexTextLine {
    int32_t firstWord;
    int32_t endWord;
    bool endsParagraph;
    uint8_t unk_9[3];
    float wordsWidth;  // without the spaces between the words
};
MH2_SIZE(FlexTextLine, 0x10);

enum {
    kLayerCount = 3,
    kInsetLayer = 1,  // the TV inset belongs to the middle layer
    kPageRows = 25,
    kPageColumns = 5,
    kPageTypeLayered = 2,
    kState_Lighting = 31,  // SetRenderState

    // LayeredPage effectMode
    kEffectNormal = 0,
    kEffectAlphaGhost = 1,
    kEffectBoldGhost = 2,
    kEffectWarp = 3,

    // EFFECTTYPE of the menu files
    kSettingsNone = 0,
    kSettingsWarp = 1,
    kSettingsBoldGhost = 2,
    kSettingsAlphaGhost = 3,
    kSettingsRandomOverlay = 4,

    // TexAnimator direction
    kTilesHorizontal = 0,
    kTilesVertical = 1,
    kTilesDiagonal = 2,

    // neo_FlexText horizontalAlign and verticalAlign
    kAlignFar = 1,  // right or bottom
    kAlignCentre = 2,
    kAlignJustify = 3,

    kMaxPartChars = 0x200,
    kMaxWords = 0x80,
    kMaxLines = 12,
    kMaxWordChars = 0x40,

    // Byte offsets of virtual functions.
    OVERLAY_DRAW = 0x0,
    PAGE_UPDATE = 0x4,
    PAGE_DRAW = 0x8,
    PAGE_ALIGN_ITEMS = 0x3C,
    PAGE_RENDER_BUTTON_INFO = 0x40,
    ITEM_RENDER = 0xC,
    INSET_DRAW = 0x8,
    ANIMATOR_UV_HORIZONTAL = 0x4,
    ANIMATOR_UV_VERTICAL = 0x8,
    ANIMATOR_UV_DIAGONAL = 0xC,
    FLEXTEXT_DRAW_WORD = 0x2C,
    FLEXTEXT_GET_PART_TEXT = 0x30,
};

extern "C" {
float RandomFloat_00401040();
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
Matrix* GetScreenMatrix_004E2940(Camera_t* self, Matrix* out);
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
void CIniFileHandler_ReadThreeStrings_0053BE80(CIniFileHandler* self, String_t* a, String_t* b, String_t* c);
void CIniFileHandler_ReadQuotedString_0053BF40(CIniFileHandler* self, String_t* string);
void CIniFileHandler_ReadStringFloat2_0053C020(CIniFileHandler* self, String_t* string, float* a, float* b);
void CIniFileHandler_ReadStringTwoVec2_0053C2E0(CIniFileHandler* self, String_t* string, Vec2* a, Vec2* b);
void CIniFileHandler_ReadLayerLine_0053CC90(CIniFileHandler* self, String_t* string, float* value1, float* value2, Vec2* pair);
int32_t RandomRangeInt_0053D300(int32_t min, int32_t max);
void SetTextColour_0053F490(word_t red, word_t green, word_t blue, word_t alpha);
void DrawMouseCursor_00543240();
float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);
void DrawLayerInsetPicture_005500D0(neo_Picture* picture, const Vec4* layerPosition, const Vec2* uvTopLeft,
                                    const Vec2* uvBottomRight, const Vec2* viewWindow, const BackgroundLayer* layer,
                                    float scale);
void TvLayerInset_AddFlashPicture_00550750(TvLayerInset* self, String_t* textureName, const Vec2* position, const Vec2* size);
void LayeredBackground_LoadTextures_005507F0(LayeredBackground* self);
void LayeredBackground_UpdateScroll_00550880(LayeredBackground* self);
void LayeredBackground_CreateTvInset_00550990(LayeredBackground* self);
void LayeredBackground_CreateEyeInset_005509D0(LayeredBackground* self, String_t* textureName, const Vec2* position,
                                               const Vec2* size);
void ParseEnableFlag_005514F0(bool* flag, String_t* word);
KeyFrameAnim_t* LayeredPage_GetTransitionAnim_00551620(LayeredPage* self);
void LayeredPage_SelectBackground_00551670(LayeredPage* self);
void LayeredPage_DrawItemWithEffect_00551730(LayeredPage* self, const uint32_t* effectMode, neo_Item* item);
int32_t LayeredPage_IsEntering_00551800(LayeredPage* self);
int32_t LayeredPage_IsLeaving_00551820(LayeredPage* self);
void LayeredPage_UpdateTransition_00551A70(LayeredPage* self);
KeyFrame_t* KeyFrameAnimPlayer_t_Evaluate_00552240(KeyFrameAnimPlayer_t* self);
void vector_Vec2_push_back_00552E40(Vec2Vector* self, const Vec2* value);
void JitterPosition_00553610(Vec2* position);
int32_t FlexText_SplitWords_00558800(neo_FlexText* self, FlexTextWord* words, int32_t capacity);
int32_t FlexText_BreakLines_005589D0(neo_FlexText* self, FlexTextLine* lines, int32_t capacity, float spaceWidth,
                                     const FlexTextWord* words, int32_t wordCount);
float FlexText_MeasureLine_00558AE0(neo_FlexText* self, const FlexTextLine* lines, int32_t lineCount, int32_t index,
                                    float spaceWidth);
float FlexText_GetLineHeight_00558B60(neo_FlexText* self, const FlexTextLine* lines, int32_t lineCount);
float FlexText_GetLineAdvance_00558C90(neo_FlexText* self, const FlexTextLine* lines, int32_t index, float lineHeight);
float FlexText_GetTextHeight_00558CD0(neo_FlexText* self, const FlexTextLine* lines, int32_t lineCount, float lineHeight);
neo_Picture* Picture_Create_0055CA50(const String_t* name, const Vec2* position, const Vec2* size);
void MenuManager_t_SetPage_00562230(MenuManager_t* self, word_t page);
word_t MenuManager_t_GetPage_00562500(MenuManager_t* self, word_t page);
int32_t Page_ParseItem_00564E80(neo_Page* self, String_t* token, CIniFileHandler* file);
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
int32_t CopyWideN_0058A080(wchar16* out, const wchar16* text, int32_t count);
void* String_t_String_t_005FDA60(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
void CIm_t_DrawBillboardUV_0060A040(const Vec4* position, const Vec2* size, int32_t red, int32_t green, int32_t blue,
                                    int32_t alpha, void* texture, Camera_t* camera);
void CIm_t_DrawSpriteUV_0060AEC0(float x, float y, float width, float height, float left, float top, float right, float bottom,
                                 int32_t red, int32_t green, int32_t blue, int32_t alpha, void* texture, word_t flushArg1,
                                 word_t flushArg2);
int32_t SetRenderState_0060BFC0(uint32_t state, word_t value);

extern const wchar16 g_Space_006A6034[];  // " "
extern uint8_t g_DrawLayeredPages_006A57E4;  // (?)
extern float g_FrameTime_006ECE68;  // seconds
extern int32_t g_TextEffect_0075B690;
extern float g_TextEffectOffsetX_0075B694;
extern float g_TextEffectOffsetY_0075B698;
extern Camera_t* g_FrontendCamera_0075B6F0;
extern TextureManager_t g_TextureManager_0075BDB8;
extern uint8_t g_HideButtonInfo_0075EE49;  // (?) skips the page's button info
extern uint8_t g_HideRandomOverlay_0075EE4A;
}
// @abi 0x00401040 st0()
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x004E2940 eax(ecx,s0)
// @abi 0x0053B190 al(ecx,s0)
// @abi 0x0053B260 eax(ecx,s0)
// @abi 0x0053B4C0 eax(ecx,s0,s1)
// @abi 0x0053B8F0 void(ecx,s0)
// @abi 0x0053BE80 void(ecx,s0,s1,s2)
// @abi 0x0053BF40 void(ecx,s0)
// @abi 0x0053C020 void(ecx,s0,s1,s2)
// @abi 0x0053C2E0 void(ecx,s0,s1,s2)
// @abi 0x0053CC90 void(ecx,s0,s1,s2,s3)
// @abi 0x0053D300 eax(s0,s1)
// @abi 0x0053F490 void(s0,s1,s2,s3)
// @abi 0x00543240 void()
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
// @abi 0x005500D0 void(s0,s1,s2,s3,s4,s5,s6)
// @abi 0x00550750 void(ecx,s0,s1,s2)
// @abi 0x005507F0 void(ecx)
// @abi 0x00550880 void(ecx)
// @abi 0x00550990 void(ecx)
// @abi 0x005509D0 void(ecx,s0,s1,s2)
// @abi 0x005514F0 void(s0,s1)
// @abi 0x00551620 eax(ecx)
// @abi 0x00551670 void(ecx)
// @abi 0x00551730 void(ecx,s0,s1)
// @abi 0x00551800 eax(ecx)
// @abi 0x00551820 eax(ecx)
// @abi 0x00551A70 void(ecx)
// @abi 0x00552240 eax(ecx)
// @abi 0x00552E40 void(ecx,s0)
// @abi 0x00553610 void(s0)
// @abi 0x00558800 eax(ecx,s0,s1)
// @abi 0x005589D0 eax(ecx,s0,s1,s2,s3,s4)
// @abi 0x00558AE0 st0(ecx,s0,s1,s2,s3)
// @abi 0x00558B60 st0(ecx,s0,s1)
// @abi 0x00558C90 st0(ecx,s0,s1,s2)
// @abi 0x00558CD0 st0(ecx,s0,s1,s2)
// @abi 0x0055CA50 eax(s0,s1,s2)
// @abi 0x00562230 void(ecx,s0)
// @abi 0x00562500 eax(ecx,s0)
// @abi 0x00564E80 eax(ecx,s0,s1)
// @abi 0x00580410 void(ecx,s0,s1)
// @abi 0x0058A080 eax(s0,s1,s2)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x005FDDF0 eax(ecx,s0)
// @abi 0x005FDE50 eax(ecx,s0)
// @abi 0x0060A040 void(s0,s1,s2,s3,s4,s5,s6,s7)
// @abi 0x0060AEC0 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14)
// @abi 0x0060BFC0 eax(s0,s1)

// The length of the last frame, never zero.
static float GetFrameSeconds()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
}

// A random number from 0 up to max.
static float RandomUpTo(float max)
{
    return (float)((double)RandomFloat_00401040() * max);
}

// Counts a flash of the TV inset: when its timer has run out, picks a picture and turns the flash
// off, or on with the given probability in percent.
static void UpdateFlash(TvLayerInset* self, float* timer, int32_t* picture, bool* visible, const float* probability)
{
    if (!(*timer < 0.0f)) {
        return;
    }
    *picture = RandomRangeInt_0053D300(0, self->flashPictureCount);
    if (*visible) {
        float time = RandomUpTo(self->timeOff);
        *visible = false;
        *timer = time;
    } else {
        *timer = RandomUpTo(self->timeOn);
        float roll = RandomUpTo(100.0f);
        *visible = *probability > roll;
    }
}

// Draws the TV picture on the middle layer, and over it up to two pictures flashing at random.
// The picture "a00" is TV noise: its texture coordinates move on by a quarter each frame.
// @fn 0x00550280 void(ecx,s0,s1:4,s5,s6,s7)
extern "C" void TvLayerInset_Draw_00550280(TvLayerInset* self, int32_t layerIndex, Vec4 layerPosition, const Vec2* viewWindow,
                                           const BackgroundLayer* layer, float scale)
{
    if (layerIndex != kInsetLayer) {
        return;
    }

    float seconds = GetFrameSeconds();
    self->flashTimer1 -= seconds;
    self->flashTimer2 -= seconds;

    const Vec2 wholeTopLeft = {0.0f, 0.0f};
    const Vec2 wholeBottomRight = {1.0f, 1.0f};

    bool isNoise = false;
    if (self->picture != nullptr &&
        String_t_Equals_005FDA80((String_t*)&((neo_Picture*)self->picture)->pictureName, "a00")) {
        self->u0 = 0.0f;
        self->u1 = 1.0f;
        self->v0 = (float)(self->v0 + 0.25);
        self->v1 = (float)(self->v1 + 0.25);
        isNoise = true;
    } else {
        self->u0 = 0.0f;
        self->v0 = 0.0f;
        self->u1 = 1.0f;
        self->v1 = 0.25f;
    }

    if (self->picture != nullptr) {
        const Vec2* topLeft = isNoise ? (const Vec2*)&self->u0 : &wholeTopLeft;
        const Vec2* bottomRight = isNoise ? (const Vec2*)&self->u1 : &wholeBottomRight;
        DrawLayerInsetPicture_005500D0((neo_Picture*)self->picture, &layerPosition, topLeft, bottomRight, viewWindow, layer,
                                       scale);
    }

    UpdateFlash(self, &self->flashTimer1, &self->flashPicture1, &self->flashVisible1, &self->displayProbability1);
    UpdateFlash(self, &self->flashTimer2, &self->flashPicture2, &self->flashVisible2, &self->displayProbability2);

    void** pictures = self->flashPictures;
    if (self->flashVisible1) {
        neo_Picture* picture = (neo_Picture*)pictures[self->flashPicture1];
        if (picture != nullptr) {
            DrawLayerInsetPicture_005500D0(picture, &layerPosition, &wholeTopLeft, &wholeBottomRight, viewWindow, layer, scale);
        }
    }
    if (self->flashVisible2) {
        neo_Picture* picture = (neo_Picture*)pictures[self->flashPicture2];
        if (picture != nullptr) {
            DrawLayerInsetPicture_005500D0(picture, &layerPosition, &wholeTopLeft, &wholeBottomRight, viewWindow, layer, scale);
        }
    }
}

// Reads a LAYERn line: texture name, distance, drift speed and drift range.
static void ReadLayer(CIniFileHandler* file, BackgroundLayer* layer)
{
    CIniFileHandler_ReadLayerLine_0053CC90(file, &layer->textureName, &layer->restPosition.z, &layer->driftSpeed,
                                           &layer->driftRange);
}

// Reads the next background from the menu file, keyword by keyword, and counts it.
// @fn 0x00550A60 void(ecx,s0)
extern "C" void LayeredBackgroundManager_t_ParseBackground_00550A60(LayeredBackgroundManager_t* self, CIniFileHandler* file)
{
    LayeredBackground* background = &((LayeredBackground*)self->backgrounds)[self->count];
    BackgroundLayer* layers = &AT(BackgroundLayer, background, 0x80);

    String_t key;
    String_t_String_t_005FDDF0(&key, 0x100);
    while (CIniFileHandler_ReadKey_0053B190(file, &key)) {
        float value;  // stays unset when the file has no number
        if (String_t_Equals_005FDA80(&key, "NAME")) {
            String_t name;
            String_t_String_t_005FDA60(&name);
            CIniFileHandler_ReadString_0053B8F0(file, &name);
            String_t_AssignString_005FDD40(&background->backgroundName, &name);
            String_t_Dtor_005FDB40(&name);
        }
        if (String_t_Equals_005FDA80(&key, "SIZEMULT")) {
            CIniFileHandler_ReadFloat_0053B260(file, &value);
            background->sizeMultiplier = value;
        }
        if (String_t_Equals_005FDA80(&key, "LAYER1MULTX")) {
            CIniFileHandler_ReadFloat_0053B260(file, &value);
            AT(float, background, 0x150) = value;
        }

        if (String_t_Equals_005FDA80(&key, "LAYER1")) {
            ReadLayer(file, &layers[0]);
        } else if (String_t_Equals_005FDA80(&key, "LAYER2")) {
            ReadLayer(file, &layers[1]);
        } else if (String_t_Equals_005FDA80(&key, "LAYER3")) {
            ReadLayer(file, &layers[2]);
        } else if (String_t_Equals_005FDA80(&key, "LAYER_BW")) {
            String_t textureName;
            float first;
            float second;
            String_t_String_t_005FDA60(&textureName);
            CIniFileHandler_ReadStringFloat2_0053C020(file, &textureName, &first, &second);
            String_t_AssignString_005FDD40(&background->blackWhiteTextureName, &textureName);
            AT(float, background, 0x16C) = first;
            AT(float, background, 0x170) = second;
            String_t_Dtor_005FDB40(&textureName);
        } else if (String_t_Equals_005FDA80(&key, "TV_INSET_CREATE")) {
            LayeredBackground_CreateTvInset_00550990(background);
        } else if (String_t_Equals_005FDA80(&key, "TV_FLASH_INSET")) {
            String_t textureName;
            String_t_String_t_005FDA60(&textureName);
            Vec2 position = {0.0f, 0.0f};
            Vec2 size = {0.0f, 0.0f};
            CIniFileHandler_ReadStringTwoVec2_0053C2E0(file, &textureName, &position, &size);
            if (background->inset != nullptr) {
                TvLayerInset_AddFlashPicture_00550750((TvLayerInset*)background->inset, &textureName, &position, &size);
            }
            String_t_Dtor_005FDB40(&textureName);
        } else if (String_t_Equals_005FDA80(&key, "TV_FLASH_TIME_ON")) {
            CIniFileHandler_ReadFloat_0053B260(file, &value);
            if (background->inset != nullptr) {
                ((TvLayerInset*)background->inset)->timeOn = value;
            }
        } else if (String_t_Equals_005FDA80(&key, "TV_FLASH_TIME_OFF")) {
            CIniFileHandler_ReadFloat_0053B260(file, &value);
            if (background->inset != nullptr) {
                ((TvLayerInset*)background->inset)->timeOff = value;
            }
        } else if (String_t_Equals_005FDA80(&key, "TV_FLASH_DISPLAY_PROBABILITY1")) {
            CIniFileHandler_ReadFloat_0053B260(file, &value);
            if (background->inset != nullptr) {
                ((TvLayerInset*)background->inset)->displayProbability1 = value;
            }
        } else if (String_t_Equals_005FDA80(&key, "TV_FLASH_DISPLAY_PROBABILITY2")) {
            CIniFileHandler_ReadFloat_0053B260(file, &value);
            if (background->inset != nullptr) {
                ((TvLayerInset*)background->inset)->displayProbability2 = value;
            }
        } else if (String_t_Equals_005FDA80(&key, "EYE_INSET")) {
            String_t textureName;
            String_t_String_t_005FDA60(&textureName);
            Vec2 position = {0.0f, 0.0f};
            Vec2 size = {0.0f, 0.0f};
            CIniFileHandler_ReadStringTwoVec2_0053C2E0(file, &textureName, &position, &size);
            LayeredBackground_CreateEyeInset_005509D0(background, &textureName, &position, &size);
            String_t_Dtor_005FDB40(&textureName);
        }
    }
    self->count++;
    String_t_Dtor_005FDB40(&key);
}

// Gives a coordinate of a layer its new value, kept within `range` of its rest position.
static void SetLayerCoordinate(float* position, float rest, float range, float value)
{
    *position = value;
    float min = rest - range;
    float max = range + rest;
    if (min > *position) {
        *position = min;
    } else if (max < *position) {
        *position = max;
    }
}

static void DrawLayerPicture(const Vec4* position, const Vec2* size, void* texture)
{
    CIm_t_DrawBillboardUV_0060A040(position, size, 255, 255, 255, 255, texture, g_FrontendCamera_0075B6F0);
}

// Draws the three layers from the back to the front, each trembling around its place and moved
// by the scroll. The black-and-white picture and the black and white flashes go over the rearmost
// layer; the inset draws itself on the layer it belongs to.
// @fn 0x00550F70 void(ecx)
extern "C" void LayeredBackground_Draw_00550F70(LayeredBackground* self)
{
    static const float kLayerScroll[kLayerCount] = {1.8f, 0.9f, 0.7f};
    const double kStep = 0.02f;

    if (g_TextureManager_0075BDB8.dictionary1 == nullptr) {  // gui_pc.tex is not loaded
        return;
    }
    LayeredBackground_UpdateScroll_00550880(self);
    LayeredBackground_LoadTextures_005507F0(self);

    float roll = RandomFloat_00401040();
    float randomX = (float)((double)roll + roll - 1.0);  // -1 to 1
    float randomY = (float)((double)RandomFloat_00401040() * 2.0 - 1.0);

    float seconds = GetFrameSeconds();
    AT(float, self, 0x168) -= seconds;
    self->blackoutTimer -= seconds;
    self->whiteoutTimer -= seconds;

    BackgroundLayer* layers = &AT(BackgroundLayer, self, 0x80);
    for (int32_t i = 0; i < kLayerCount; i++) {
        BackgroundLayer* layer = &layers[kLayerCount - 1 - i];
        layer->time = (float)(layer->time + kStep);

        float offsetX = self->pageOffsetX;
        float offsetY = self->pageOffsetY;
        offsetX = (float)((double)kLayerScroll[kLayerCount - 1 - i] * self->scroll + offsetX);

        float driftedX = (float)((double)layer->driftSpeed * randomX * kStep + layer->position.x);
        float driftedY = (float)((double)layer->driftSpeed * randomY * kStep + layer->position.y);
        layer->position.z = layer->restPosition.z;
        SetLayerCoordinate(&layer->position.x, layer->restPosition.x, layer->driftRange.x, driftedX);
        SetLayerCoordinate(&layer->position.y, layer->restPosition.y, layer->driftRange.y, driftedY);

        const Vec2* viewWindow = &g_FrontendCamera_0075B6F0->viewWindow;
        Vec4 position;
        position.x = layer->position.x + offsetX;
        position.y = offsetY + layer->position.y;
        position.z = layer->position.z;
        // position.w stays unset

        layer->size.x = (float)(viewWindow->x * 2.0 * layer->restPosition.z);
        layer->size.y = (float)(viewWindow->y * 2.0 * layer->restPosition.z);
        // The front layer has a multiplier of its own (LAYER1MULTX).
        float multiplier = i == kLayerCount - 1 ? AT(float, self, 0x150) : self->sizeMultiplier;
        layer->size.x = multiplier * layer->size.x;
        layer->size.y = multiplier * layer->size.y;

        DrawLayerPicture(&position, &layer->size, layer->texture);

        if (i == 0) {
            if (self->showBlackWhite) {
                DrawLayerPicture(&position, &layer->size, self->blackWhiteTexture);
            }
            if (self->blackoutTimer < 0.0f) {
                if (self->showBlackout) {
                    DrawLayerPicture(&position, &layer->size, self->blackoutTexture);
                }
                self->blackoutTimer = RandomUpTo(1.0f);
                self->showBlackout = RandomUpTo(2.0f) > 1.0f;
            }
            if (self->whiteoutTimer > 0.0f) {
                DrawLayerPicture(&position, &layer->size, self->whiteoutTexture);
            }
        }

        if (self->inset != nullptr) {
            float scale = i == kLayerCount - 1 ? AT(float, self, 0x150) : self->sizeMultiplier;
            CallThis<void>(VFUNC(self->inset, INSET_DRAW), self->inset, i, position, viewWindow, layer, scale);
        }
    }
}

// Whether the page's transition has played to its end.
static bool IsTransitionOver(LayeredPage* self)
{
    return self->transitionAnim != nullptr && self->transitionTime > self->transitionAnim->duration;
}

// The page that enters while this one leaves, if it is a layered page; otherwise null.
static LayeredPage* GetEnteringPage(LayeredPage* self)
{
    if (LayeredPage_GetTransitionAnim_00551620(self) == nullptr || !(uint8_t)LayeredPage_IsLeaving_00551820(self)) {
        return nullptr;
    }
    LayeredPage* page = (LayeredPage*)MenuManager_t_GetPage_00562500((MenuManager_t*)self->manager, self->targetPage);
    return page->pageType == kPageTypeLayered ? page : nullptr;
}

// Changes the text effect at random times, suspends the effects for three seconds when the
// selection moves, and runs the transition to the next page.
// @fn 0x00551BC0 void(ecx)
extern "C" void LayeredPage_UpdateEffects_00551BC0(LayeredPage* self)
{
    if (self->selectionChanged) {
        self->selectionChanged = false;
        if (RandomUpTo(100.0f) < 25.0f) {
            float time = RandomUpTo(0.1f);
            self->background->whiteoutTimer = time;
        }
        self->effectsTimeLeft = 3.0f;
    }

    self->effectTimer -= GetFrameSeconds();
    self->effectsTimeLeft -= GetFrameSeconds();

    if (self->effectTimer < 0.0f) {
        float roll = RandomUpTo(100.0f);
        if (self->background != nullptr) {
            self->background->showBlackWhite = false;
        }
        if (roll > 0.0f) {
            self->effectMode = kEffectNormal;
            self->effectTimer = RandomUpTo(2.0f);
        }
        if (roll > 30.0f) {
            self->effectTimer = 0.05f;
            self->effectMode = kEffectAlphaGhost;
        }
        if (roll > 50.0f) {
            self->effectMode = kEffectBoldGhost;
            self->effectTimer = 0.05f;
        }
        if (roll > 80.0f) {
            self->effectTimer = 0.1f;
            self->effectMode = kEffectWarp;
            if (self->background != nullptr) {
                self->background->showBlackWhite = true;
            }
        }
    }

    LayeredPage_UpdateTransition_00551A70(self);
    if (self->manager != nullptr && IsTransitionOver(self)) {
        if (self->active && (uint8_t)LayeredPage_IsLeaving_00551820(self)) {
            MenuManager_t_SetPage_00562230((MenuManager_t*)self->manager, self->targetPage);
        }
        if ((uint8_t)LayeredPage_IsEntering_00551800(self)) {
            self->transitionDone = true;
        }
        self->transition = 0;
        return;
    }

    LayeredPage* entering = GetEnteringPage(self);
    if (entering != nullptr) {
        CallThis<void>(VFUNC(entering, PAGE_UPDATE), entering);
    }
}

// Draws the page: background, overlay, title and items with the current effect, all moved by the
// transition; then the page that is entering, if this one is on its way out.
// @fn 0x00552340 void(ecx)
extern "C" void LayeredPage_Draw_00552340(LayeredPage* self)
{
    if (g_DrawLayeredPages_006A57E4 == 0) {
        return;
    }
    if (AT(bool, self, 0x2DC)) {  // start with a black screen
        CIm_t_DrawSprite_0042041B(0.0f, 0.0f, 1.0f, 1.0f, 0, 0, 0, 255, nullptr, false, 0, 0);
    }

    LayeredPage_SelectBackground_00551670(self);
    const KeyFrame_t* frame = KeyFrameAnimPlayer_t_Evaluate_00552240((KeyFrameAnimPlayer_t*)&self->transitionAnim);
    float offsetX = frame->offsetX;
    float offsetY = frame->offsetY;

    if (self->backgroundSelected) {
        SetRenderState_0060BFC0(kState_Lighting, 0);
        if (self->openMode != 0) {
            self->background->pageOffsetX = offsetX;
            self->background->pageOffsetY = offsetY;
        }
        CallThis<void>(VFUNC(self->background, ITEM_RENDER), self->background);
        if (self->overlay != nullptr && g_HideRandomOverlay_0075EE4A == 0) {
            CallThis<void>(VFUNC(self->overlay, OVERLAY_DRAW), self->overlay);
        }

        // Project the offset to the screen: the items move as far as something 5 away from the camera.
        Matrix screen = {};
        screen.m[3][3] = 1.0f;
        const Matrix* screenMatrix = GetScreenMatrix_004E2940(g_FrontendCamera_0075B6F0, &screen);
        Vec4 point = {offsetX, offsetY, 5.0f, 1.0f};
        Vec3_TransformBy_00580410(&point, &point, screenMatrix);
        point.x = point.x / point.z;
        point.y = point.y / point.z;
        Vec2* itemOffset = &AT(Vec2, self, 0x26C);
        itemOffset->x = (float)(point.x - 0.5);
        itemOffset->y = (float)(point.y - 0.5);
        JitterPosition_00553610(itemOffset);

        const uint32_t* effectMode = (const uint32_t*)&self->effectMode;
        if (self->title != nullptr) {
            LayeredPage_DrawItemWithEffect_00551730(self, effectMode, (neo_Item*)self->title);
        }
        if (self->linesHeader != nullptr && self->transitionDone) {
            LayeredPage_DrawItemWithEffect_00551730(self, effectMode, (neo_Item*)self->linesHeader);
        }
        CallThis<void>(VFUNC(self, PAGE_ALIGN_ITEMS), self);
        for (int32_t i = 0; i < kPageRows * kPageColumns; i++) {
            neo_Item* item = (neo_Item*)self->items[i];
            if (item != nullptr) {
                LayeredPage_DrawItemWithEffect_00551730(self, effectMode, item);
            }
        }
        if (g_HideButtonInfo_0075EE49 == 0) {
            CallThis<void>(VFUNC(self, PAGE_RENDER_BUTTON_INFO), self);
        }
        DrawMouseCursor_00543240();
    }

    if (IsTransitionOver(self)) {
        return;
    }
    LayeredPage* entering = GetEnteringPage(self);
    if (entering != nullptr) {
        // It must not black out what this page has drawn.
        AT(bool, entering, 0x2DC) = false;
        CallThis<void>(VFUNC(entering, PAGE_DRAW), entering);
        AT(bool, entering, 0x2DC) = true;
    }
}

// Reads a picture line of the menu file: texture name, position and size.
static neo_Picture* ReadPicture(CIniFileHandler* file, String_t* name, Vec2* position, Vec2* size)
{
    CIniFileHandler_ReadStringTwoVec2_0053C2E0(file, name, position, size);
    return Picture_Create_0055CA50(name, position, size);
}

// Reads one keyword of the menu file; returns what the base page made of it (0 = not its own).
// @fn 0x00553210 eax(ecx,s0,s1)
extern "C" int32_t LayeredPage_ParseToken_00553210(LayeredPage* self, String_t* token, CIniFileHandler* file)
{
    int32_t result = Page_ParseItem_00564E80(self, token, file);
    if (result != 0) {
        return result;
    }

    String_t text;
    String_t_String_t_005FDA60(&text);
    Vec2 position = {0.0f, 0.0f};
    Vec2 size = {0.0f, 0.0f};

    if (String_t_Equals_005FDA80(token, "TITLE")) {
        self->title = ReadPicture(file, &text, &position, &size);
    } else if (String_t_Equals_005FDA80(token, "RANDOMPOS")) {
        Vec2 overlayPosition = {0.0f, 0.0f};
        CIniFileHandler_ReadFloat2_0053B4C0(file, &overlayPosition.x, &overlayPosition.y);
        vector_Vec2_push_back_00552E40(&AT(Vec2Vector, self->overlay, 0x8), &overlayPosition);
    } else if (String_t_Equals_005FDA80(token, "LINESHEADER")) {
        self->linesHeader = ReadPicture(file, &text, &position, &size);
    } else if (String_t_Equals_005FDA80(token, "LAYEREDBACKGROUND")) {
        String_t* names = self->backgroundNames;
        CIniFileHandler_ReadString_0053B8F0(file, &names[self->backgroundCount]);
        self->backgroundCount++;
    } else if (String_t_Equals_005FDA80(token, "MODIFIER")) {
        String_t kind;
        String_t name;
        String_t state;
        String_t_String_t_005FDE50(&kind, "");
        String_t_String_t_005FDE50(&name, "");
        String_t_String_t_005FDE50(&state, "");
        CIniFileHandler_ReadThreeStrings_0053BE80(file, &kind, &name, &state);
        if (String_t_Equals_005FDA80(&kind, "EFFECT")) {
            if (String_t_Equals_005FDA80(&name, "ALPHAGHOST")) {
                ParseEnableFlag_005514F0(&self->alphaGhostEnabled, &state);
            }
            if (String_t_Equals_005FDA80(&name, "BOLDGHOST")) {
                ParseEnableFlag_005514F0(&self->boldGhostEnabled, &state);
            }
            if (String_t_Equals_005FDA80(&name, "WARPING")) {
                ParseEnableFlag_005514F0(&self->warpEnabled, &state);
            }
        }
        String_t_Dtor_005FDB40(&state);
        String_t_Dtor_005FDB40(&name);
        String_t_Dtor_005FDB40(&kind);
    }
    String_t_Dtor_005FDB40(&text);
    return result;
}

// Reads the settings of one effect; EFFECTTYPE says which one they are for.
// @fn 0x00554A90 void(ecx,s0)
extern "C" void PageEffectSettings_t_ParseEffect_00554A90(PageEffectSettings_t* self, CIniFileHandler* file)
{
    Vec2 offset = {0.0f, 0.0f};
    float sizeMin = 0.0f;
    float sizeMax = 0.0f;
    float timeMin = 0.0f;
    float timeMax = 0.0f;
    float alpha = 0.0f;
    float exposureTime = 0.1f;
    int32_t effect = kSettingsNone;

    String_t key;
    String_t_String_t_005FDDF0(&key, 0x100);
    // The textures are taken in the order they come in, whatever their number. The original does
    // not check that there are at most five.
    String_t* nextTexture = self->overlayTextures;
    while (CIniFileHandler_ReadKey_0053B190(file, &key)) {
        if (String_t_Equals_005FDA80(&key, "EFFECTTYPE")) {
            String_t name;
            String_t_String_t_005FDA60(&name);
            CIniFileHandler_ReadQuotedString_0053BF40(file, &name);
            if (String_t_Equals_005FDA80(&name, "TEXT_WARP")) {
                effect = kSettingsWarp;
            } else if (String_t_Equals_005FDA80(&name, "TEXT_BOLD_DUP")) {
                effect = kSettingsBoldGhost;
            } else if (String_t_Equals_005FDA80(&name, "TEXT_ALPHA_DUP")) {
                effect = kSettingsAlphaGhost;
            } else if (String_t_Equals_005FDA80(&name, "RANDOM_OVERLAY")) {
                effect = kSettingsRandomOverlay;
            }
            String_t_Dtor_005FDB40(&name);
        } else if (String_t_Equals_005FDA80(&key, "OFFSET")) {
            CIniFileHandler_ReadFloat2_0053B4C0(file, &offset.x, &offset.y);
        } else if (String_t_Equals_005FDA80(&key, "ALPHAMOD")) {
            CIniFileHandler_ReadFloat_0053B260(file, &alpha);
        } else if (String_t_Equals_005FDA80(&key, "SIZERANGE")) {
            CIniFileHandler_ReadFloat2_0053B4C0(file, &sizeMin, &sizeMax);
        } else if (String_t_Equals_005FDA80(&key, "TIMERANGE")) {
            CIniFileHandler_ReadFloat2_0053B4C0(file, &timeMin, &timeMax);
        } else if (String_t_Equals_005FDA80(&key, "EXPOSURETIME")) {
            CIniFileHandler_ReadFloat_0053B260(file, &exposureTime);
        } else if (String_t_Equals_005FDA80(&key, "TEX1") || String_t_Equals_005FDA80(&key, "TEX2") ||
                   String_t_Equals_005FDA80(&key, "TEX3") || String_t_Equals_005FDA80(&key, "TEX4") ||
                   String_t_Equals_005FDA80(&key, "TEX5")) {
            CIniFileHandler_ReadQuotedString_0053BF40(file, nextTexture);
            nextTexture++;
        }
    }

    switch (effect) {
    case kSettingsWarp:
        self->warpOffset = offset;
        self->warpAlpha = alpha;
        break;
    case kSettingsBoldGhost:
        self->boldGhostOffset = offset;
        break;
    case kSettingsAlphaGhost:
        self->alphaGhostOffset = offset;
        self->alphaGhostAlpha = alpha;
        break;
    case kSettingsRandomOverlay:
        self->overlaySizeMin = sizeMin;
        self->overlaySizeMax = sizeMax;
        self->overlayTimeMin = timeMin;
        self->overlayTimeMax = timeMax;
        self->overlayExposureTime = exposureTime;
        break;
    }
    String_t_Dtor_005FDB40(&key);
}

// Advances the animation and draws its current frame in every tile of the rectangle. Each tile
// goes on in the texture where the one before it ended.
// @fn 0x00555000 void(ecx)
extern "C" void TexAnimator_Draw_00555000(TexAnimator* self)
{
    if (!self->enabled) {
        return;
    }
    self->time = self->time + GetFrameSeconds();
    float framesPlayed = (float)((double)self->fps * self->time);
    uint32_t frame = (uint32_t)(int64_t)framesPlayed % self->frameCount;

    float left = 0.0f;  // the original leaves these unset for an unknown direction
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
    switch (self->direction) {
    case kTilesHorizontal:
        CallThis<void>(VFUNC(self, ANIMATOR_UV_HORIZONTAL), self, &left, &top, &right, &bottom, frame, self->frameSize);
        break;
    case kTilesVertical:
        CallThis<void>(VFUNC(self, ANIMATOR_UV_VERTICAL), self, &left, &top, &right, &bottom, frame, self->frameSize);
        break;
    case kTilesDiagonal:
        CallThis<void>(VFUNC(self, ANIMATOR_UV_DIAGONAL), self, &left, &top, &right, &bottom, frame, self->frameSize);
        break;
    }

    float tileWidth = (float)(((double)self->x1 - self->x0) / self->tilesX);
    float tileHeight = (float)(((double)self->y1 - self->y0) / self->tilesY);
    float frameWidth = right - left;
    float frameHeight = bottom - top;

    for (uint32_t row = 0; row < self->tilesY; row++) {
        float rowNumber = (float)row;
        double v = (double)rowNumber * frameHeight;
        double y = (double)tileHeight * rowNumber;
        for (uint32_t column = 0; column < self->tilesX; column++) {
            float columnNumber = (float)column;
            double u = (double)columnNumber * frameWidth;
            CIm_t_DrawSpriteUV_0060AEC0((float)((double)tileWidth * columnNumber + self->x0), (float)(self->y0 + y), tileWidth,
                                        tileHeight, (float)(left + u), (float)(top + v), (float)(right + u),
                                        (float)(bottom + v), 255, 255, 255, 255, self->texture, 0, 0);
        }
    }
}

// Splits the text into lines that fit the box and draws it word by word, aligned in the box.
// @fn 0x00558E80 void(ecx)
extern "C" void FlexText_Render_00558E80(neo_FlexText* self)
{
    FlexTextLine lines[kMaxLines];
    FlexTextWord words[kMaxWords];
    wchar16 wordText[kMaxWordChars + 4];
    wchar16 partText[kMaxPartChars];

    float x = self->x + self->pageOffsetX;
    float y = self->y + self->pageOffsetY;
    SetTextColour_0053F490(self->red, self->green, self->blue, self->alpha);

    int32_t wordCount = FlexText_SplitWords_00558800(self, words, kMaxWords);
    float spaceWidth = GetTextWidth_00543F30(g_Space_006A6034, self->scaleX, self->font, true);
    int32_t lineCount = FlexText_BreakLines_005589D0(self, lines, kMaxLines, spaceWidth, words, wordCount);
    float lineHeight = FlexText_GetLineHeight_00558B60(self, lines, lineCount);

    float lineY = y;
    if (self->verticalAlign == kAlignFar) {
        double boxBottom = (double)self->boxHeight + y;
        lineY = (float)(boxBottom - FlexText_GetTextHeight_00558CD0(self, lines, lineCount, lineHeight));
    } else if (self->verticalAlign == kAlignCentre) {
        double boxHeight = self->boxHeight;
        lineY = (float)((boxHeight - FlexText_GetTextHeight_00558CD0(self, lines, lineCount, lineHeight)) * 0.5 + y);
    }

    for (int32_t i = 0; i < lineCount; i++) {
        const FlexTextLine* line = &lines[i];

        // Justified text spreads the free width over the gaps, except in the last line.
        float gapWidth = spaceWidth;
        if (self->horizontalAlign == kAlignJustify && i < lineCount - 1) {
            int32_t wordsInLine = line->endWord - line->firstWord;
            gapWidth = wordsInLine > 1 ? (float)(((double)self->boxWidth - line->wordsWidth) / (wordsInLine - 1)) : 0.0f;
        }

        float wordX = x;
        if (self->horizontalAlign == kAlignFar) {
            double boxRight = (double)x + self->boxWidth;
            wordX = (float)(boxRight - FlexText_MeasureLine_00558AE0(self, lines, lineCount, i, spaceWidth));
        } else if (self->horizontalAlign == kAlignCentre) {
            double boxWidth = self->boxWidth;
            wordX = (float)((boxWidth - FlexText_MeasureLine_00558AE0(self, lines, lineCount, i, spaceWidth)) * 0.5 + x);
        }

        int32_t loadedPart = -1;
        int32_t endWord = line->endWord;
        for (int32_t w = line->firstWord; w < endWord; w++) {
            const FlexTextWord* word = &words[w];
            if (word->part != loadedPart) {
                int32_t part = word->part;
                const FlexTextPart_t* parts = &AT(FlexTextPart_t, self, 0x80);
                CallThis<void>(VFUNC(self, FLEXTEXT_GET_PART_TEXT), self, &parts[part], partText, (int32_t)kMaxPartChars);
                loadedPart = part;
            }

            int32_t length = word->end - word->start;
            if (length > kMaxWordChars) {
                length = kMaxWordChars;
            }
            CopyWideN_0058A080(wordText, &partText[word->start], length);
            wordText[length] = 0;

            g_TextEffectOffsetX_0075B694 = 0.003f;
            g_TextEffectOffsetY_0075B698 = 0.003f;
            g_TextEffect_0075B690 = self->textEffect;
            CallThis<void>(VFUNC(self, FLEXTEXT_DRAW_WORD), self, wordText, wordX, lineY);
            g_TextEffect_0075B690 = 0;
            wordX = (float)((double)word->width + gapWidth + wordX);
        }

        lineY = (float)((double)FlexText_GetLineAdvance_00558C90(self, lines, i, lineHeight) + lineY);
    }
}
