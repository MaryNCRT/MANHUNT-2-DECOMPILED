// HUD: the radar, the turning and the cursor trail of free aim, the balance mini game (QTE) and the
// curve shown while throwing a lure.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FreeAim_t.h"
#include "mh2/classes/LureTrajectory_t.h"
#include "mh2/classes/QteGame_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/neo_HudItem.h"

enum {
    kDifficultyHardcore = 1,

    kButtonLookUpDown = 8,  // bit of the button masks (?)

    kNumTrailPoints = 7,
    kNumRingPoints = 50,
    kNumQteSpeeds = 4,

    // QteGame_t::state
    kQteStarting = 1,
    kQteShrinking = 2,
    kQteHolding = 3,
    kQteFailed = 4,
    kQteWon = 5,

    kNumLureSegments = 18,
    kNumLureSteps = 36,  // every second one becomes a point of the curve
};

static const float NEARLY_ZERO = 1e-5f;
static const float DEGREES_PER_RADIAN = 57.29578f;
static const float LURE_CURVE_HALF_WIDTH = 0.12f;

// One corner of the lure curve's ribbon.
struct LureVertex {
    float u, v;
    uint32_t colour;
    float x, y, z;
};
MH2_SIZE(LureVertex, 0x18);

extern "C" {
word_t SaveProfile_t_GetDifficulty_00547CC0();
word_t GetInvertAim_00547D10();
bool HudItem_ShouldDraw_0055AD50(neo_HudItem* self);
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
void CIm_t_BeginTriangles2D_006099A0(void* texture);
int32_t CIm_t_DrawTriangle2D_006089A0(float x1, float y1, float x2, float y2, float x3, float y3, float u1, float v1,
                                      float u2, float v2, float u3, float v3, int32_t r1, int32_t g1, int32_t b1,
                                      int32_t a1, int32_t r2, int32_t g2, int32_t b2, int32_t a2, int32_t r3,
                                      int32_t g3, int32_t b3, int32_t a3);
void CIm_t_Flush2DDefault_00608990();
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
float ACos_004226E0(float x);
float Map_ScaleLength_0054CC10(float length, float scale);
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool keepReference,
                                  bool centreVertically);
void MapView_t_Set_0054CF40(word_t a1, float centreX, float centreY, float width, float height, float radiusX,
                            float radiusY, float angle);
void Map_Draw_0054FB60();
int32_t CPed_IsHoldingScopedWeapon_004F89E0(CPed* self);
float RandomFloatInRange_0057DC70(float min, float max);
void QteGame_t_ShowHudElements_005974C0(int32_t visible);
void QteGame_t_CheckFail_00596CA0(QteGame_t* self);
uint32_t Clock_t_GetElapsedMs_004B1840();
int32_t GetTableValue_6CDA00_00589B20(int32_t index);
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
void Vec3_Scale_0060D860(Vec4* out, const Vec4* v, float scale);
float Vec3_Length_0060DA40(const Vec4* v);
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
Vec4* RotateVecByQuat_005FC610(Vec4* out, const Quat* rotation, const Vec4* v);
void Quat_t_SetAxisAngle_00494080(Quat* self, const Vec3* axis, float degrees);
void Quat_SetProduct_0057FBC0(Quat* self, const Quat* a, const Quat* b);
void Quat_ToMatrix_0057FAB0(const Quat* self, Matrix* out);
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
void* Matrix_t_operatorAssign_004ADEE0(void* self, const Matrix* source);
void LureTrajectory_GetThrowVelocity_005FC720(const CPlayerTypeData* typeData, const Quat* rotation, Vec4* out);

extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern void* g_RadarTexture_0075C180;
extern float g_MaxNoiseRadius_006A5688;

// Where the radar is on the screen.
extern float g_NoiseAreaX_0075D06C;
extern float g_NoiseAreaY_0075D070;
extern float g_NoiseAreaWidth_0075D074;
extern float g_NoiseAreaHeight_0075D078;

extern int32_t g_InputEnabled_006B17C4;
extern Vec2 g_MouseDelta_0076BE64;
extern uint32_t g_ButtonsDown_0076BE8C;
extern uint8_t g_ButtonsIgnored_0076BE9C;  // low byte; buttons that do not count until they are released
extern float g_CrosshairX_0075B11C;     // 0 to 1
extern float g_CrosshairY_0075B120;
extern float g_MaxAimPitchInput_006CE0DC;
extern float g_AimPitchInputSpeed_006CE0E0;

// Settings of the balance mini game.
extern float g_QtePulseSpeed_006CFC58;
extern float g_QteEndTime_006CFC5C;           // seconds the end animation takes
extern float g_QteEndCursorShrink_006CFC60;   // per second
extern float g_QteEndGrowSpeed_006CFC64;      // per second
extern float g_QteHoldTime_006CFC68;          // seconds to hold out once the circle is smallest
extern float g_QteMinRadius_006CFC6C;
extern float g_QteStartInsideTime_006CFC70;   // the circle starts to shrink after this time near the middle,
extern float g_QteMaxStartTime_006CFC74;      // or after this time in any case
extern float g_QteStartRadius_006CFC78;
extern float g_QteShrinkSpeeds_006CFC7C[kNumQteSpeeds];
extern float g_QteSpeedRadii_006CFC8C[kNumQteSpeeds];  // descending
extern float g_QteMouseScale_006CFC9C;

extern const Vec3 g_AxisX_006B3218;
extern const Vec3 g_AxisY_006B3228;

void QteGame_t_UpdateWander_005975B0(QteGame_t* self, float timeStep);
void LureTrajectory_t_BuildRibbon_005FC880(LureTrajectory_t* self, const Vec4* points, const Vec4* worldPoints,
                                           uint32_t count);
}
// @abi 0x00547CC0 eax()
// @abi 0x00547D10 eax()
// @abi 0x0055AD50 al(ecx)
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x006099A0 void(s0)
// @abi 0x006089A0 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23)
// @abi 0x00608990 void()
// @abi 0x005C0880 void(ecx)
// @abi 0x004226E0 st0(s0)
// @abi 0x0054CC10 st0(s0,s1)
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
// @abi 0x0054CF40 void(s0,s1,s2,s3,s4,s5,s6,s7)
// @abi 0x0054FB60 void()
// @abi 0x004F89E0 eax(ecx)
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x005974C0 void(s0)
// @abi 0x00596CA0 void(ecx)
// @abi 0x004B1840 eax()
// @abi 0x00589B20 eax(s0)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)
// @abi 0x00580410 void(ecx,s0,s1)
// @abi 0x005FC610 eax(s0,s1,s2)
// @abi 0x00494080 void(ecx,s0,s1)
// @abi 0x0057FBC0 void(ecx,s0,s1)
// @abi 0x0057FAB0 void(ecx,s0)
// @abi 0x0057F450 void(ecx,s0,s1:b)
// @abi 0x004ADEE0 eax(ecx,s0)
// @abi 0x005FC720 void(s0,s1,s2)

// Makes a vector's length 1, unless all its parts are nearly 0.
static void NormaliseUnlessZero(Vec4* v)
{
    if (fabs(v->x) > NEARLY_ZERO || fabs(v->y) > NEARLY_ZERO || fabs(v->z) > NEARLY_ZERO) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

static float Length2D(float x, float y)
{
    return (float)sqrt((float)((double)x * x + (double)y * y));
}

// How far the mouse moved; nothing while input is off.
static Vec2 GetMouseDelta()
{
    if (g_InputEnabled_006B17C4 == 0) {
        return {0.0f, 0.0f};
    }
    return g_MouseDelta_0076BE64;
}

// ---- Radar --------------------------------------------------------------------------------------

// Draws the radar's background and the map on it, turned the way the camera looks. There is no
// radar on the harder difficulty.
// @fn 0x00566060 void(ecx)
extern "C" void Radar_Render_00566060(neo_HudItem* self)
{
    if ((int32_t)SaveProfile_t_GetDifficulty_00547CC0() >= kDifficultyHardcore) {
        return;
    }
    if (!HudItem_ShouldDraw_0055AD50(self)) {
        return;
    }
    CIm_t_DrawSprite_0042041B(self->x, self->y, self->width, self->height, 255, 255, 255, 255, g_RadarTexture_0075C180,
                              true, 0, 0);

    Frame_t* frame = (Frame_t*)g_Camera_00789488->frame;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    Vec4 forward = AT(Vec4, frame->world.m[2], 0);
    Vec3_Scale_0060D860(&forward, &forward, 10.0f);
    forward.y = 0.0f;
    if (forward.x != 0.0f || forward.z != 0.0f) {
        NormaliseUnlessZero(&forward);
    }

    // The angle to the z axis, 0 to 360 degrees.
    float cosine = (float)((double)forward.y * 0.0 + (double)forward.x * 0.0 + forward.z);
    if (cosine > 1.0f) {
        cosine = 1.0f;
    } else if (cosine < -1.0f) {
        cosine = -1.0f;
    }
    float angle = 0.0f;
    if (forward.x >= 0.0f) {
        angle = (float)(ACos_004226E0(cosine) * (double)DEGREES_PER_RADIAN);
    } else if (forward.x < 0.0f) {
        angle = (float)(360.0 - ACos_004226E0(cosine) * (double)DEGREES_PER_RADIAN);
    }

    float radius = Map_ScaleLength_0054CC10(g_MaxNoiseRadius_006A5688 + g_MaxNoiseRadius_006A5688, 1.0f);
    float x = 0.0f;
    float y = 0.0f;
    float width = self->width;
    float height = self->height;
    AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, false, false);

    g_NoiseAreaX_0075D06C = self->x;
    g_NoiseAreaY_0075D070 = self->y;
    g_NoiseAreaWidth_0075D074 = width;
    g_NoiseAreaHeight_0075D078 = height;
    MapView_t_Set_0054CF40(0, (float)(width * 0.5 + self->x), (float)(height * 0.5 + self->y),
                           (float)(width - (double)0.01f), (float)(height - (double)0.01f), radius, radius, angle);
    Map_Draw_0054FB60();
}

// ---- Free aim -----------------------------------------------------------------------------------

// Whether the player's current body animation lets the crosshair turn him.
static bool CanTurnInAnimation(const CPedBodyAnim_t* bodyAnim)
{
    int32_t anim = bodyAnim->animIds[bodyAnim->currentState];
    switch (anim) {
    case 1991:
    case 1992:
    case 1993:
    case 1994:
    case 1995:
    case 1996:
    case 1997:
    case 1998:
        return true;
    default:
        return anim >= 1999;
    }
}

// Works out how fast free aim turns the player (+20, from the crosshair's distance to the middle)
// and looks up or down (+24, from the mouse while the button is held).
// @fn 0x00592200 void(ecx,s0:b)
extern "C" void FreeAim_t_UpdateTurnInput_00592200(FreeAim_t* self, bool freeAiming)
{
    float& turnInput = AT(float, self, 0x20);
    float& pitchInput = AT(float, self, 0x24);
    bool& pitchUsed = AT(bool, self, 0xC4);

    CPlayer* player = g_Player_00789490;
    float mouseY = (float)(GetMouseDelta().y * (double)-0.2f);
    double fromCentre = g_CrosshairX_0075B11C - 0.5;
    float turn = (float)(fromCentre + fromCentre);
    if (GetInvertAim_00547D10() != 0) {
        mouseY = -mouseY;
    }

    bool pitchAllowed = g_SaveProfile_007604B0->advancedGun != 0 ||
                        (g_InputEnabled_006B17C4 != 0 && !(g_ButtonsIgnored_0076BE9C & kButtonLookUpDown) &&
                         (g_ButtonsDown_0076BE8C & kButtonLookUpDown));

    pitchUsed = false;
    if (AT(uint8_t, self, 0x94) != 0 && freeAiming && pitchAllowed &&
        CPed_IsHoldingScopedWeapon_004F89E0((CPed*)player) == 0) {
        float amount = (float)fabs(mouseY);
        if (amount > 1.0f) {
            amount = 1.0f;
        }
        if (amount > 0.0f) {
            if (mouseY < 0.0f) {
                pitchInput = (float)((double)amount * g_AimPitchInputSpeed_006CE0E0 * 0.1 + pitchInput);
                if (pitchInput > g_MaxAimPitchInput_006CE0DC) {
                    pitchInput = g_MaxAimPitchInput_006CE0DC;
                }
            } else if (mouseY > 0.0f) {
                pitchInput = (float)(pitchInput - (double)amount * g_AimPitchInputSpeed_006CE0E0 * 0.1);
                if (pitchInput < -g_MaxAimPitchInput_006CE0DC) {
                    pitchInput = -g_MaxAimPitchInput_006CE0DC;
                }
            }
        }
        pitchUsed = true;
    } else {
        pitchInput = 0.0f;
    }

    if (CPed_IsHoldingScopedWeapon_004F89E0((CPed*)player) == 0 &&
        CanTurnInAnimation((const CPedBodyAnim_t*)player->m_pBodyAnim)) {
        turnInput = turn;
    } else {
        turnInput = 0.0f;
    }
}

// Remembers the last positions of the crosshair and works out the sides of a trail through them,
// which gets thinner towards its end. The trail itself is not drawn: nothing is put between Begin
// and Flush, so of all this only the moved first point stays.
// @fn 0x00592740 void(ecx)
extern "C" void FreeAim_t_DrawTrail_00592740(FreeAim_t* self)
{
    if (self->reticleCount == 0) {
        return;
    }
    Vec2* trail = (Vec2*)self->cursorTrail;
    for (int32_t i = kNumTrailPoints - 1; i > 0; i--) {
        trail[i] = trail[i - 1];
    }
    trail[0].x = g_CrosshairX_0075B11C;
    trail[0].y = g_CrosshairY_0075B120;

    Vec2 sides[kNumTrailPoints] = {};
    for (uint32_t i = 0; i < kNumTrailPoints; i++) {
        // The last point uses the segment before it.
        uint32_t segment = i == kNumTrailPoints - 1 ? kNumTrailPoints - 2 : i;
        Vec2* point = &trail[segment];
        const Vec2* next = &trail[segment + 1];
        Vec2* side = &sides[i];
        side->x = point->x - next->x;
        side->y = point->y - next->y;
        float length = Length2D(side->x, side->y);

        bool tooShort;
        if (i == 0) {
            tooShort = length < 0.005f;
            if (!tooShort) {
                // Pull the first point back a little, out of the crosshair.
                side->x /= length;
                side->y /= length;
                point->x -= (float)(side->x * (double)0.005f);
                point->y -= (float)(side->y * (double)0.005f);
                side->x = point->x - next->x;
                side->y = point->y - next->y;
                length = Length2D(side->x, side->y);
                tooShort = length < 0.001f;
            }
        } else {
            tooShort = length < 0.001f;
            if (!tooShort) {
                float dx = point->x - trail[0].x;
                float dy = point->y - trail[0].y;
                tooShort = (float)((double)dx * dx + (double)dy * dy) < 2.5e-5f;
            }
        }
        if (tooShort) {
            side->y = 0.0f;
            side->x = 0.0f;
        } else if (side->x != 0.0f && side->y != 0.0f) {
            // An exactly level or upright segment keeps its length, a slip of the original.
            side->x /= length;
            side->y /= length;
        }

        // Turn the direction by 90 degrees and give it the width at this point.
        float alongX = side->x;
        float halfWidth = (float)((double)0.012f - (double)i * (double)0.005f / 6.0);
        side->x = halfWidth * -side->y;
        side->y = halfWidth * alongX;
    }

    CIm_t_BeginTriangles2D_006099A0(nullptr);
    CIm_t_Flush2DDefault_00608990();
}

// ---- Balance mini game --------------------------------------------------------------------------

// Draws a ring around a point, blending from the inner to the outer colour. Colours are 0xAABBGGRR.
// @fn 0x00596D10 void(ecx,s0,s1,s2,s3,s4)
extern "C" void QteGame_t_DrawRing_00596D10(QteGame_t* self, const Vec2* centre, float innerRadius, float outerRadius,
                                            uint32_t innerColour, uint32_t outerColour)
{
    CIm_t_BeginTriangles2D_006099A0(nullptr);
    int32_t outerRed = outerColour & 0xFF;
    int32_t outerGreen = (outerColour >> 8) & 0xFF;
    int32_t outerBlue = (outerColour >> 16) & 0xFF;
    int32_t outerAlpha = outerColour >> 24;
    int32_t innerRed = innerColour & 0xFF;
    int32_t innerGreen = (innerColour >> 8) & 0xFF;
    int32_t innerBlue = (innerColour >> 16) & 0xFF;
    int32_t innerAlpha = innerColour >> 24;

    const Vec2* points = (const Vec2*)self->circlePoints;
    for (int32_t i = 0; i < kNumRingPoints; i++) {
        const Vec2* point = &points[i];
        const Vec2* next = &points[i + 1 == kNumRingPoints ? 0 : i + 1];
        Vec2 innerOffset = {point->x * innerRadius, point->y * innerRadius};
        Vec2 outerOffset = {point->x * outerRadius, point->y * outerRadius};
        Vec2 nextInnerOffset = {next->x * innerRadius, next->y * innerRadius};
        Vec2 nextOuterOffset = {next->x * outerRadius, next->y * outerRadius};
        Vec2 inner = {centre->x + innerOffset.x, centre->y + innerOffset.y};
        Vec2 outer = {centre->x + outerOffset.x, centre->y + outerOffset.y};
        Vec2 nextInner = {centre->x + nextInnerOffset.x, centre->y + nextInnerOffset.y};
        Vec2 nextOuter = {centre->x + nextOuterOffset.x, centre->y + nextOuterOffset.y};

        CIm_t_DrawTriangle2D_006089A0(inner.x, inner.y, outer.x, outer.y, nextInner.x, nextInner.y,
                                      0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                      innerRed, innerGreen, innerBlue, innerAlpha,
                                      outerRed, outerGreen, outerBlue, outerAlpha,
                                      innerRed, innerGreen, innerBlue, innerAlpha);
        CIm_t_DrawTriangle2D_006089A0(nextInner.x, nextInner.y, nextOuter.x, nextOuter.y, outer.x, outer.y,
                                      0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                      innerRed, innerGreen, innerBlue, innerAlpha,
                                      outerRed, outerGreen, outerBlue, outerAlpha,
                                      outerRed, outerGreen, outerBlue, outerAlpha);
    }
    CIm_t_Flush2DDefault_00608990();
}

// Turns the circle's drift around on one axis and keeps it going that way.
static void BounceWander(QteGame_t* self, float* velocity)
{
    *velocity = (float)(*velocity * -1.0);
    self->desiredVelocityX = self->velocityX;
    self->desiredVelocityY = self->velocityY;
}

// Lets the circle drift about: every 1 to 1.5 seconds it picks a new direction, steers towards it,
// and it bounces off the edges of its area.
// @fn 0x005975B0 void(ecx,s0)
extern "C" void QteGame_t_UpdateWander_005975B0(QteGame_t* self, float timeStep)
{
    const float LIMIT = 0.35f;

    float timer = timeStep + self->wanderTimer;
    self->wanderTimer = timer;
    if (RandomFloatInRange_0057DC70(1.0f, 1.5f) < timer) {
        self->wanderTimer = 0.0f;
        float x = RandomFloatInRange_0057DC70(-1.0f, 1.0f);
        float y = RandomFloatInRange_0057DC70(-1.0f, 1.0f);
        self->desiredVelocityX = x;
        self->desiredVelocityY = y;
        float length = Length2D(x, y);
        self->desiredVelocityX /= length;
        self->desiredVelocityY /= length;
        self->desiredVelocityX = (float)(self->desiredVelocityX * (double)0.12f);
        self->desiredVelocityY = (float)(self->desiredVelocityY * (double)0.12f);
    }

    float changeX = self->desiredVelocityX - self->velocityX;
    float changeY = self->desiredVelocityY - self->velocityY;
    float squared = (float)((double)changeX * changeX + (double)changeY * changeY);
    if (squared > NEARLY_ZERO) {
        float length = (float)sqrt(squared);
        changeX /= length;
        changeY /= length;
        float step = (float)((double)0.07f * timeStep);
        changeX *= step;
        changeY *= step;
        self->velocityX += changeX;
        self->velocityY += changeY;
    }

    float moveX = self->velocityX * timeStep;
    float moveY = self->velocityY * timeStep;
    self->targetX += moveX;
    self->targetY += moveY;

    if (self->targetX < -LIMIT) {
        self->targetX = -LIMIT;
        BounceWander(self, &self->velocityX);
    }
    if (self->targetX > LIMIT) {
        self->targetX = LIMIT;
        BounceWander(self, &self->velocityX);
    }
    if (self->targetY < -LIMIT) {
        self->targetY = -LIMIT;
        BounceWander(self, &self->velocityY);
    }
    if (self->targetY > LIMIT) {
        self->targetY = LIMIT;
        BounceWander(self, &self->velocityY);
    }
}

// How fast the circle shrinks: a speed for each radius of a table, blended in between.
static float GetQteShrinkSpeed(float radius)
{
    uint32_t index = 0;
    for (uint32_t i = 0; i < kNumQteSpeeds; i++) {
        if (g_QteSpeedRadii_006CFC8C[i] > radius) {
            index = i;
        }
    }
    if (index > 0 && index < kNumQteSpeeds - 1) {
        float fraction = (float)(((double)g_QteSpeedRadii_006CFC8C[index] - radius) /
                                 ((double)g_QteSpeedRadii_006CFC8C[index] - g_QteSpeedRadii_006CFC8C[index + 1]));
        return (float)((double)fraction * g_QteShrinkSpeeds_006CFC7C[index + 1] +
                       (1.0 - fraction) * g_QteShrinkSpeeds_006CFC7C[index]);
    }
    return g_QteShrinkSpeeds_006CFC7C[index];
}

// The end animation: the circle grows in a new colour while the cursor shrinks away. True once it is over.
static bool UpdateQteEnd(QteGame_t* self, int32_t colourIndex, float timeStep)
{
    AT(int32_t, self, 0x3D) = GetTableValue_6CDA00_00589B20(colourIndex);
    AT(uint8_t, self, 0x40) = 100;  // the colour's alpha
    self->radius = (float)((double)timeStep * g_QteEndGrowSpeed_006CFC64 + self->radius);
    self->cursorRadius = (float)(self->cursorRadius - (double)g_QteEndCursorShrink_006CFC60 * timeStep);
    if (self->cursorRadius < 0.0f) {
        self->cursorRadius = 0.0f;
    }
    self->stateTime = timeStep + self->stateTime;
    return g_QteEndTime_006CFC5C < self->stateTime;
}

// Runs the balance mini game for a frame: the mouse moves the cursor, which must stay inside a
// circle that shrinks and then drifts about.
// @fn 0x005978D0 void(ecx)
extern "C" void QteGame_t_Process_005978D0(QteGame_t* self)
{
    if (!self->started) {
        QteGame_t_ShowHudElements_005974C0(0);
        self->started = true;
    }

    Vec2 mouse = GetMouseDelta();
    mouse.y = (float)(mouse.y * -1.0);
    float moveX = g_QteMouseScale_006CFC9C * mouse.x;
    float moveY = g_QteMouseScale_006CFC9C * mouse.y;
    self->inputX += moveX;
    self->inputY += moveY;
    self->cursorX = self->inputX;
    self->cursorY = self->inputY;

    float shrinkSpeed = GetQteShrinkSpeed(self->radius);

    float now = (float)(Clock_t_GetElapsedMs_004B1840() / 1000.0);
    float timeStep = now - self->lastTime;
    self->lastTime = now;
    if (timeStep > 0.06666667f) {
        timeStep = 0.06666667f;
    }

    if (self->state == kQteStarting) {
        self->targetY = 0.0f;
        self->targetX = 0.0f;
        float radius = g_QteStartRadius_006CFC78;
        self->radius = radius;
        self->stateTime = timeStep + self->stateTime;
        float dx = self->cursorX - self->targetX;
        float dy = self->cursorY - self->targetY;
        float squared = (float)((double)dx * dx + (double)dy * dy);
        if (squared > radius * 0.5 * radius * 0.5) {
            self->insideTime = 0.0f;
        } else {
            self->insideTime += timeStep;
        }
        if (g_QteMaxStartTime_006CFC74 < self->stateTime || g_QteStartInsideTime_006CFC70 < self->insideTime) {
            self->state = kQteShrinking;
        }
    }
    if (self->state == kQteShrinking) {
        self->radius = (float)(self->radius - (double)shrinkSpeed * timeStep);
        if (self->radius <= g_QteMinRadius_006CFC6C) {
            self->radius = g_QteMinRadius_006CFC6C;
            self->state = kQteHolding;
            self->stateTime = 0.0f;
        }
        QteGame_t_CheckFail_00596CA0(self);
    }
    if (self->state == kQteHolding) {
        QteGame_t_UpdateWander_005975B0(self, timeStep);
        self->stateTime = timeStep + self->stateTime;
        if (g_QteHoldTime_006CFC68 < self->stateTime) {
            self->state = kQteWon;
            self->stateTime = 0.0f;
        } else {
            QteGame_t_CheckFail_00596CA0(self);
        }
    }
    if (self->state == kQteWon) {
        if (UpdateQteEnd(self, 2, timeStep)) {
            QteGame_t_ShowHudElements_005974C0(1);
            AT(uint8_t, self, 0x41) = 1;  // finished
            self->started = false;
        }
    }
    if (self->state == kQteFailed) {
        // Unlike after winning, "started" stays set.
        if (UpdateQteEnd(self, 1, timeStep)) {
            AT(uint8_t, self, 0x41) = 1;
            QteGame_t_ShowHudElements_005974C0(1);
        }
    }

    // A value that goes up and down between 0 and 0.75.
    if (self->state != kQteStarting) {
        float& pulse = AT(float, self, 0x30);
        uint8_t& pulseRising = AT(uint8_t, self, 0x3C);
        if (pulseRising == 0) {
            if (pulse > 0.0f) {
                pulse = (float)(pulse - (double)g_QtePulseSpeed_006CFC58 * timeStep);
                if (pulse <= 0.0f) {
                    pulse = 0.0f;
                    pulseRising = 1;
                }
            }
        } else if (pulse < 0.75f) {
            pulse = (float)((double)g_QtePulseSpeed_006CFC58 * timeStep + pulse);
            if (pulse >= 0.75f) {
                pulse = 0.75f;
                pulseRising = 0;
            }
        }
    }
}

// ---- Lure curve ---------------------------------------------------------------------------------

// The colour at a step along the curve. The original blends each part from 255 to 255, so this is
// always white; for a curve of a single point the alpha is 0.
static uint32_t GetRibbonColour(uint32_t step, uint32_t count)
{
    if (count == 1) {
        return 0x00FFFFFF;
    }
    float fraction = (float)((double)step / (double)count);
    if (fraction > 1.0f) {
        fraction = 1.0f;
    }
    uint32_t part = (uint8_t)(0xFF + (uint8_t)(int32_t)(fraction * 0.0));
    return part << 24 | part << 16 | part << 8 | part;
}

// Puts a pair of vertices to the left and right of a point.
static void SetRibbonPair(LureTrajectory_t* self, uint32_t step, const Vec4* point, uint32_t colour)
{
    LureVertex* left = &((LureVertex*)self->ribbonVertices)[2 * step];
    LureVertex* right = left + 1;
    right->x = point->x;
    left->x = point->x;
    right->y = point->y;
    left->y = point->y;
    right->z = point->z;
    left->z = point->z;
    left->x = (float)(left->x - (double)LURE_CURVE_HALF_WIDTH);
    right->x = (float)(right->x + (double)LURE_CURVE_HALF_WIDTH);
    left->colour = colour;
    right->colour = colour;
}

// Makes the ribbon from the points of the curve. Steps past the last point repeat it; the very last
// pair uses points[count], so there must be one point more than count.
// @fn 0x005FC880 void(ecx,s0,s1,s2)
extern "C" void LureTrajectory_t_BuildRibbon_005FC880(LureTrajectory_t* self, const Vec4* points,
                                                      const Vec4* /*worldPoints*/, uint32_t count)
{
    SetRibbonPair(self, 0, &points[0], 0xFFFFFFFF);
    uint32_t step = 1;
    for (; step < count; step++) {
        SetRibbonPair(self, step, &points[step], GetRibbonColour(step, count));
    }
    for (; step < kNumLureSegments - 1; step++) {
        SetRibbonPair(self, step, &points[count - 1], GetRibbonColour(step, count));
    }
    if (step < kNumLureSegments) {
        SetRibbonPair(self, step, &points[count], 0xFFFFFFFF);
    }
}

static const Vec4* GetPosition(const CEntity* entity)
{
    const Frame_t* frame = *(Frame_t**)entity->clump;
    return &AT(const Vec4, frame->local.m[3], 0);
}

// Works out the path of a lure thrown the way the player aims, in steps of 0.05 seconds, and builds
// the curve from it in the player's hand space. Also moves the target marker's vertices into that
// space, and shows the curve only when the target is more than 4.5 metres away.
// @fn 0x005FCBE0 void(ecx)
extern "C" void LureTrajectory_t_Update_005FCBE0(LureTrajectory_t* self)
{
    CPed* player = (CPed*)self->player;
    if (player == nullptr) {
        return;
    }
    Vec4 localCurve[kNumLureSegments] = {};
    Vec4 worldCurve[kNumLureSegments] = {};
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Matrix worldToHand = {};
    worldToHand.m[3][3] = 1.0f;
    Matrix handToWorld = {};
    handToWorld.m[3][3] = 1.0f;

    float heading = player->turnDelta + player->heading;
    float pitch = AT(float, player, 0x334);
    Vec4 position = {-0.3f, 1.38279f, -0.2408f, 0.0f};  // the hand, from the player's position
    const Vec4* playerPosition = GetPosition((const CEntity*)player);
    Quat pitchRotation;
    Quat_t_SetAxisAngle_00494080(&pitchRotation, &g_AxisX_006B3218, pitch);
    Quat headingRotation;
    Quat_t_SetAxisAngle_00494080(&headingRotation, &g_AxisY_006B3228, heading);
    Quat rotation;
    Quat_SetProduct_0057FBC0(&rotation, &headingRotation, &pitchRotation);
    Vec4 rotated;
    position = *RotateVecByQuat_005FC610(&rotated, &rotation, &position);
    Vec3_Add_0060D800(&position, &position, playerPosition);

    Quat_ToMatrix_0057FAB0(&rotation, &handToWorld);
    AT(Vec4, handToWorld.m[3], 0) = position;
    Matrix_Invert_0057F450(&worldToHand, &handToWorld, false);
    Matrix_t_operatorAssign_004ADEE0(&self->matrix, &handToWorld);

    LureTrajectory_GetThrowVelocity_005FC720((const CPlayerTypeData*)((CEntity*)self->player)->typeData, &rotation,
                                             &velocity);
    int32_t numPoints = 0;
    for (int32_t i = 0; i < kNumLureSteps; i++) {
        Vec4 step = velocity;
        Vec3_Scale_0060D860(&step, &step, 0.05f);
        Vec3_Add_0060D800(&position, &position, &step);
        velocity.y = (float)(velocity.y - (double)0.05f * 25.0);  // gravity
        if ((i & 1) == 0) {
            worldCurve[numPoints] = position;
            Vec3_TransformBy_00580410(&localCurve[numPoints], &worldCurve[numPoints], &worldToHand);
            numPoints++;
        }
    }
    AT(Vec4, self, 0x5E4) = worldCurve[0];
    AT(Vec4, self, 0x5F4) = worldCurve[kNumLureSegments - 1];
    LureTrajectory_t_BuildRibbon_005FC880(self, localCurve, worldCurve, kNumLureSegments - 1);

    // Lift the target marker a little towards the player.
    const Vec4* target = &AT(const Vec4, self, 0x604);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, GetPosition((const CEntity*)self->player), target);
    offset.w = 0.0f;
    NormaliseUnlessZero(&offset);
    Vec3_Scale_0060D860(&offset, &offset, 0.1f);
    LureVertex* targetVertices = &AT(LureVertex, self, 0x3A0);
    for (uint32_t i = 0; i < AT(uint32_t, self, 0x618); i++) {
        LureVertex* vertex = &targetVertices[i];
        Vec4 corner = {vertex->x, vertex->y, vertex->z, 0.0f};
        Vec3_Add_0060D800(&corner, &corner, &offset);
        Vec3_TransformBy_00580410(&corner, &corner, &worldToHand);
        vertex->x = corner.x;
        vertex->y = corner.y;
        vertex->z = corner.z;
    }

    Vec4 toTarget = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toTarget, target, GetPosition((const CEntity*)self->player));
    self->showCurve = Vec3_Length_0060DA40(&toTarget) > 4.5f;
}
