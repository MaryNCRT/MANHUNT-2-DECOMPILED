// Weather and light cones: the rain streaks, the per frame weather update, and the triangles of a
// light cone.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/Frame_t.h"

enum { NUM_WEATHER_TYPES = 7, WEATHER_SEQUENCE_LENGTH = 64, NUM_ART_FILTERS = 5, ART_INDOORS = 0 };

// Numbered as in CWeather_t_ParseType.
enum {
    WEATHER_RAINY = 2,
    WEATHER_THUNDERSTORM = 3,
    WEATHER_FOGGY = 4,
    WEATHER_CLEAR = 5,
    WEATHER_THUNDER_NO_RAIN = 6,
};

const double PI = 3.1415927410125732;  // pi as a float

// A light cone is 16 segments around its axis. Its outline is 4 points: the edge of the end disc
// and 3 more on the bulge over it, 22.5 degrees apart; the tip of the bulge closes it.
enum { CONE_SEGMENTS = 16, CONE_OUTLINE_POINTS = 4, CONE_VERTICES = CONE_SEGMENTS * 24 };

// One corner of a light cone triangle.
struct ConeVertex {
    float x, y, z;
    uint32_t colour;
    float u, v;
};
MH2_SIZE(ConeVertex, 0x18);

// The triangles of one of the nested cones a light is drawn with.
struct ConeMesh {
    ConeVertex vertices[CONE_VERTICES];
    bool cameraInside;
    uint8_t padding[3];
};
MH2_SIZE(ConeMesh, 0x2404);

extern "C" {
// @abi 0x00401000 eax()
int32_t Random_00401000();

// Vectors and matrices
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const void* axis, float degrees);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
// @abi 0x00414A50 eax(ecx)
void* Vec4Zero_00414A50(void* self);

// Collision
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D5630 eax(ecx)
int32_t ColLine_t_TestWorld_004D5630(ColLine_t* self);

// Weather, sound and drawing
// @abi 0x005F56C0 eax(s0:w)
int32_t CWeather_t_GetTypeGroup_005F56C0(int16_t type);
// @abi 0x005F63C0 void(s0:b)
void CWeather_t_CheckUnderCover_005F63C0(bool fromCamera);
// @abi 0x005F7600 void(s0)
void CWeather_t_ApplyRainVolumeOverride_005F7600(float* amount);
// @abi 0x005F64B0 void()
void CWeather_t_SpawnRainSplashes_005F64B0();
// @abi 0x004C5860 void()
void cDMAudio_TriggerThunder_004C5860();
// @abi 0x00608CE0 void(s0,s1,s2,s3)
void CIm_t_AddVertex3DPacked_00608CE0(const Vec4* point, float u, float v, uint32_t colour);

extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern const Vec4 g_AxisX_006B3218;
extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_AxisZ_006B3238;
extern float g_FrameTime_006ECE68;  // seconds
extern uint32_t g_GameTimeMs_006ECE6C;
extern int32_t g_ClockUnknown_006ECE74;  // frames since the clock was reset

// Which weather it is
extern int16_t g_WeatherType_00796178;
extern int16_t g_OldWeatherType_00796134;  // the weather before the last change
extern int16_t g_ForcedWeather_0079625C;   // -1: none
extern float g_WeatherBlend_00796180;      // from the old type to the current one, 0 to 1
extern int32_t g_WeatherSequenceIndex_00796218;
extern int16_t g_WeatherSequence_006D8D68[WEATHER_SEQUENCE_LENGTH];
extern uint8_t g_AvoidWeather_00796050[NUM_WEATHER_TYPES];  // set by the level setting AVOID

// Being under a roof
extern uint8_t g_CoverCheckRequested_0079617B;
extern uint8_t g_UnderCover_0079617A;
extern uint8_t g_UnderCover_00796057;
extern float g_WeatherReverbScale_00796254;  // half for the camera, half for the player
extern float g_UnderCoverAmount_007960CC;  // follows the target

// Lightning and thunder
extern uint8_t g_LightningActive_00796136;
extern uint8_t g_LightningFlash_00796137;
extern int32_t g_LightningStartFrame_00796138;
extern uint32_t g_LightningSwitchTime_00796074;  // ms
extern int32_t g_LightningFrames_007961A0;       // length of the last lightning, at most 20
extern uint32_t g_ThunderSoundTime_00796260;     // ms; 0: none is due

// How much of each kind of weather there is, 0 to 1
extern float g_RainyAmount_00796214;
extern float g_RainAmount_007960D0;
extern float g_RainAmountOutdoors_007960D4;  // as if nothing were under cover
extern float g_RainStrength_006D8D34;
extern float g_CloudCover_0079617C;
extern float g_FogAmount_00796258;
extern float g_WindStrength_00796158;
extern float g_WeatherWind_006D8D1C[NUM_WEATHER_TYPES - 1];  // (?) no entry for the last type
extern uint8_t g_RainColour_006D8D58[3];

// Settings of every weather type and art filter
extern int32_t g_LiveSkyRed_007961A4[NUM_WEATHER_TYPES];
extern int32_t g_LiveSkyGreen_00796094[NUM_WEATHER_TYPES];
extern int32_t g_LiveSkyBlue_007961F8[NUM_WEATHER_TYPES];
extern int32_t g_LiveCloudRed_0079613C[NUM_WEATHER_TYPES];
extern int32_t g_LiveCloudGreen_00796184[NUM_WEATHER_TYPES];
extern int32_t g_LiveCloudBlue_007961DC[NUM_WEATHER_TYPES];
extern float g_LiveFogStart_0079621C[NUM_WEATHER_TYPES];
extern float g_LiveFarClip_00796238[NUM_WEATHER_TYPES];
extern float g_LiveArtFilterRadius_0075B1D4[NUM_ART_FILTERS];
extern int32_t g_LiveArtFilterRed_0075B1E8[NUM_ART_FILTERS];
extern int32_t g_LiveArtFilterGreen_0075B1FC[NUM_ART_FILTERS];
extern int32_t g_LiveArtFilterBlue_0075B210[NUM_ART_FILTERS];

// (?) What the level uses under cover
extern uint8_t g_IndoorSkyColour_00789534[3];
extern float g_IndoorFogStart_00789540;
extern float g_IndoorFarClip_00789548;

// The settings now
extern float g_WeatherFarClip_006D8D38;
extern float g_WeatherFogStart_006D8D3C;
extern int32_t g_SkyColour_006D8D40[3];
extern int32_t g_CloudColour_006D8D4C[3];
extern float g_ArtFilterRadius_0075B224;
extern int32_t g_ArtFilterRed_0075B228;
extern int32_t g_ArtFilterGreen_0075B22C;
extern int32_t g_ArtFilterBlue_0075B230;
}

// ---- Helpers --------------------------------------------------------------------------------------

static const Vec4* CameraPosition()
{
    return (const Vec4*)((const Frame_t*)g_Camera_00789488->frame)->local.m[3];
}

static const Vec4* PlayerPosition()
{
    return (const Vec4*)((const Clump_t*)g_Player_00789490->clump)->rootFrame->local.m[3];
}

static bool IsTiny(float value)
{
    return (float)fabs(value) <= 1e-05f;
}

static void NormaliseUnlessZero(Vec4* v)
{
    if (!IsTiny(v->x) || !IsTiny(v->y) || !IsTiny(v->z)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

static Vec4 Sum(const void* a, const void* b)
{
    Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sum, a, b);
    return sum;
}

static Vec4 Difference(const void* a, const void* b)
{
    Vec4 difference = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&difference, a, b);
    return difference;
}

static Vec4 Scaled(const void* v, float scale)
{
    Vec4 scaled = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&scaled, v, scale);
    return scaled;
}

static uint8_t ToByte(double value)
{
    return (uint8_t)(int32_t)value;
}

// Rounds towards zero and keeps the low 32 bits, as the original's conversions do.
static inline int32_t ToInt(double value) { return (int32_t)(int64_t)value; }

// ---- Rain -----------------------------------------------------------------------------------------

// Adds a rain drop to the 3D batch: a diamond that faces the camera, leaning a little towards it
// at the top, with the texture turned by the angle in degrees. The texture repeats less far away.
// @fn 0x005F6800 void(s0:4,s4,s5,s6)
extern "C" void CWeather_t_RenderRainStreak_005F6800(Vec4 position, float angle, int32_t alpha, float distance)
{
    // From the camera to the drop, level.
    Vec4 forward = {0.0f, 0.0f, 0.0f, 0.0f};
    forward.x = position.x - CameraPosition()->x;
    forward.z = position.z - CameraPosition()->z;
    NormaliseUnlessZero(&forward);

    Vec4 side = {-forward.z, 0.0f, forward.x, 0.0f};
    if (side.x == 0.0f && forward.x == 0.0f) {
        side.x = 1.0f;
    }
    float squared = (float)((double)side.x * side.x + (double)forward.x * forward.x);
    float length = (float)sqrt(squared);
    Vec3_Scale_0060D860(&side, &side, length == 0.0f ? 0.0f : (float)(1.0 / length));

    Vec4 up = g_AxisY_006B3228;
    Vec4 tilt = Scaled(&forward, 0.1f);
    Vec3_Sub_0060D830(&up, &up, &tilt);
    NormaliseUnlessZero(&up);
    Vec3_Scale_0060D860(&side, &side, 3.0f);
    Vec3_Scale_0060D860(&up, &up, 6.0f);

    float repeat;
    if (distance < 8.0f) {
        repeat = 1.0f;
    } else if (distance > 16.0f) {
        repeat = 0.5f;
    } else {
        repeat = (float)(1.0 - (distance - 8.0) * 0.125 * 0.5);
    }
    const float size = (float)(repeat * 4.0);

    Vec4 corners[5];
    corners[0] = Sum(&position, &up);
    corners[1] = Difference(&position, &side);
    corners[2] = position;
    corners[3] = Sum(&position, &side);
    corners[4] = Difference(&position, &up);

    const float half = (float)(size * 0.5);
    const Vec2 texture[5] = {{half, 0.0f - half}, {0.0f, 0.0f}, {half, 0.0f}, {size, 0.0f}, {half, half}};
    const float radians = (float)(angle * PI / 180.0);
    const float cosine = (float)cos(radians);
    const float sine = (float)sin(radians);
    Vec2 turned[5];
    for (int32_t i = 0; i < 5; i++) {
        turned[i].x = (float)((double)texture[i].x * cosine - (double)texture[i].y * sine);
        turned[i].y = (float)((double)texture[i].y * cosine + (double)texture[i].x * sine);
    }

    // Fades by getting darker; the alpha in the high byte stays 0.
    const double fade = alpha / 255.0;
    const uint8_t red = ToByte(g_RainColour_006D8D58[0] * fade);
    const uint8_t green = ToByte(g_RainColour_006D8D58[1] * fade);
    const uint8_t blue = ToByte(g_RainColour_006D8D58[2] * fade);
    const uint32_t colour = (uint32_t)blue << 16 | (uint32_t)green << 8 | red;

    const int32_t triangles[12] = {0, 1, 2, 0, 2, 3, 1, 4, 2, 2, 4, 3};
    for (int32_t i = 0; i < 12; i++) {
        int32_t corner = triangles[i];
        CIm_t_AddVertex3DPacked_00608CE0(&corners[corner], turned[corner].x, turned[corner].y, colour);
    }
}

// ---- Weather update -------------------------------------------------------------------------------

// The next type of the sequence that the level does not avoid. As in the original this never ends
// if the level avoids every type in the sequence.
static void AdvanceWeatherSequence()
{
    int32_t index = g_WeatherSequenceIndex_00796218;
    do {
        index = (index + 1) % WEATHER_SEQUENCE_LENGTH;
        g_WeatherType_00796178 = g_WeatherSequence_006D8D68[index];
    } while (g_AvoidWeather_00796050[g_WeatherType_00796178]);
    g_WeatherSequenceIndex_00796218 = index;
}

// Looks for a roof within 100 units over the player or the camera, each once in 8 frames.
static void UpdateCoverTarget()
{
    const int32_t phase = g_ClockUnknown_006ECE74 & 7;
    const bool checkPlayer = phase == 0;
    const bool checkCamera = phase == 3;
    if (!checkPlayer && !checkCamera) {
        return;
    }

    Vec4 start;
    if (checkPlayer) {
        start = *PlayerPosition();
        start.y = (float)(start.y + 2.0);
    } else {
        start = *CameraPosition();
    }
    Vec4 end = {start.x, (float)(start.y + 100.0), start.z, start.w};
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    const uint8_t covered = ColLine_t_TestWorld_004D5630(&line) != 0;
    if (checkPlayer) {
        g_UnderCover_00796057 = covered;
    } else {
        g_UnderCover_0079617A = covered;
    }

    float playerPart = g_UnderCover_00796057 ? 0.5f : 0.0f;
    float cameraPart = g_UnderCover_0079617A ? 0.5f : 0.0f;
    g_WeatherReverbScale_00796254 = cameraPart + playerPart;
    CWeather_t_ApplyRainVolumeOverride_005F7600(&g_WeatherReverbScale_00796254);
}

// Moves the amount of cover towards its target by a quarter a second.
static void ApproachCoverTarget()
{
    const float target = g_WeatherReverbScale_00796254;
    const float current = g_UnderCoverAmount_007960CC;
    const float deltaTime = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    float next;
    if (current < target) {
        next = (float)(deltaTime * 0.25 + current);
        if (next > target) {
            next = target;
        }
    } else {
        next = (float)(current - deltaTime * 0.25);
        if (next < target) {
            next = target;
        }
    }
    g_UnderCoverAmount_007960CC = next;
}

// Starts, flickers and ends the lightning during a thunderstorm. When one ends its thunder is set
// to follow, the later the shorter the lightning was, up to 3 seconds.
static void UpdateLightning()
{
    const int16_t type = g_WeatherType_00796178;
    const bool thundery = type == WEATHER_THUNDERSTORM || type == WEATHER_THUNDER_NO_RAIN;
    if (!thundery || g_OldWeatherType_00796134 != type) {
        g_LightningFlash_00796137 = 0;
        g_LightningActive_00796136 = 0;
        return;
    }

    if (!g_LightningActive_00796136) {
        if ((Random_00401000() & 0xFFFF) < 200) {
            g_LightningActive_00796136 = 1;
            g_LightningStartFrame_00796138 = g_ClockUnknown_006ECE74;
            g_LightningFlash_00796137 = 1;
            g_LightningSwitchTime_00796074 = g_GameTimeMs_006ECE6C;
        } else {
            g_LightningFlash_00796137 = 0;
        }
    } else if ((Random_00401000() & 0xFF) < 32) {
        int32_t frames = g_ClockUnknown_006ECE74 - g_LightningStartFrame_00796138;
        g_LightningActive_00796136 = 0;
        if (frames > 20) {
            frames = 20;
        }
        g_LightningFrames_007961A0 = frames;
        g_ThunderSoundTime_00796260 = (uint32_t)((20 - frames) * 150) + g_GameTimeMs_006ECE6C;
        g_LightningFlash_00796137 = 0;
    } else if (g_GameTimeMs_006ECE6C - g_LightningSwitchTime_00796074 > 50) {
        const uint8_t before = g_LightningFlash_00796137;
        g_LightningFlash_00796137 = Random_00401000() & 1;
        if (g_LightningFlash_00796137 != before) {
            g_LightningSwitchTime_00796074 = g_GameTimeMs_006ECE6C;
        }
    }
}

// The table has no entry for thunder without rain: the original reads the rain strength behind it.
static float WindOfType(int16_t type)
{
    return type == WEATHER_THUNDER_NO_RAIN ? g_RainStrength_006D8D34 : g_WeatherWind_006D8D1C[type];
}

// Works out how much rain, cloud, fog and wind there is.
static void UpdateAmounts()
{
    const int16_t type = g_WeatherType_00796178;
    const int16_t old = g_OldWeatherType_00796134;
    const float blend = g_WeatherBlend_00796180;
    const double rest = 1.0 - blend;
    const double open = 1.0 - g_UnderCoverAmount_007960CC;

    if (old == WEATHER_RAINY) {
        g_RainyAmount_00796214 = type == WEATHER_RAINY ? 1.0f : (float)rest;
    } else {
        g_RainyAmount_00796214 = type == WEATHER_RAINY ? blend : 0.0f;
    }

    float rain = old == WEATHER_RAINY || old == WEATHER_THUNDERSTORM ? (float)rest : 0.0f;
    if (type == WEATHER_RAINY || type == WEATHER_THUNDERSTORM) {
        rain = (float)((double)rain + blend);
    }
    g_RainAmountOutdoors_007960D4 = rain;
    rain = (float)(rain * open);
    if (type == WEATHER_RAINY) {
        rain = (float)(rain * 0.5);
    }
    g_RainAmount_007960D0 = (float)((double)g_RainStrength_006D8D34 * rain);

    float cloud = old == WEATHER_CLEAR ? 0.0f : (float)rest;
    if (type != WEATHER_CLEAR) {
        cloud = (float)((double)cloud + blend);
    }
    g_CloudCover_0079617C = cloud < 0.25f ? (float)(cloud * 4.0) : 1.0f;

    float fog = old == WEATHER_FOGGY ? (float)rest : 0.0f;
    if (type == WEATHER_FOGGY) {
        fog = (float)((double)fog + blend);
    }
    g_FogAmount_00796258 = fog;

    float wind = (float)(WindOfType(old) * rest + (double)WindOfType(type) * blend);
    g_WindStrength_00796158 = (float)(open * wind);
}

// Works out the view distance, the colours and the art filter: between those of the old and the
// current weather type, and then between that and the indoor ones by the amount of cover.
// The original jumps to this code, at 005F60B0, from the end of the update.
static void BlendSettings()
{
    const int16_t type = g_WeatherType_00796178;
    const int16_t old = g_OldWeatherType_00796134;
    const float cover = g_UnderCoverAmount_007960CC;
    const double open = 1.0 - cover;
    const float openFloat = (float)open;
    const float blend = g_WeatherBlend_00796180;
    const double rest = 1.0 - blend;

    auto mix = [&](const auto* values) { return (double)values[type] * blend + values[old] * rest; };
    auto mixInt = [&](const int32_t* values) { return ToInt(mix(values)); };

    const float farClip = (float)mix(g_LiveFarClip_00796238);
    g_WeatherFarClip_006D8D38 = (float)((double)farClip * openFloat + (double)g_IndoorFarClip_00789548 * cover);
    const float fogStart = (float)mix(g_LiveFogStart_0079621C);
    g_WeatherFogStart_006D8D3C = (float)((double)fogStart * openFloat + (double)g_IndoorFogStart_00789540 * cover);

    const double indoorRed = (double)g_IndoorSkyColour_00789534[0] * cover;
    const double indoorGreen = (double)g_IndoorSkyColour_00789534[1] * cover;
    const double indoorBlue = (double)g_IndoorSkyColour_00789534[2] * cover;
    g_SkyColour_006D8D40[0] = ToInt((double)mixInt(g_LiveSkyRed_007961A4) * openFloat + indoorRed);
    g_SkyColour_006D8D40[1] = ToInt((double)mixInt(g_LiveSkyGreen_00796094) * openFloat + indoorGreen);
    g_SkyColour_006D8D40[2] = ToInt((double)mixInt(g_LiveSkyBlue_007961F8) * openFloat + indoorBlue);
    // The original's mistake: the clouds get the indoor red in all three channels.
    g_CloudColour_006D8D4C[0] = ToInt((double)mixInt(g_LiveCloudRed_0079613C) * openFloat + indoorRed);
    g_CloudColour_006D8D4C[1] = ToInt((double)mixInt(g_LiveCloudGreen_00796184) * openFloat + indoorRed);
    g_CloudColour_006D8D4C[2] = ToInt((double)mixInt(g_LiveCloudBlue_007961DC) * openFloat + indoorRed);

    if (g_LightningFlash_00796137 && cover < 0.5f) {
        g_SkyColour_006D8D40[2] = 255;
        g_SkyColour_006D8D40[1] = 255;
        g_SkyColour_006D8D40[0] = 255;
    }

    const int32_t oldFilter = CWeather_t_GetTypeGroup_005F56C0(old);
    const int32_t filter = CWeather_t_GetTypeGroup_005F56C0(type);
    auto mixFilter = [&](const auto* values) { return (double)values[filter] * blend + values[oldFilter] * rest; };
    g_ArtFilterRadius_0075B224 = (float)mixFilter(g_LiveArtFilterRadius_0075B1D4);
    g_ArtFilterRed_0075B228 = ToInt(mixFilter(g_LiveArtFilterRed_0075B1E8));
    g_ArtFilterGreen_0075B22C = ToInt(mixFilter(g_LiveArtFilterGreen_0075B1FC));
    g_ArtFilterBlue_0075B230 = ToInt(mixFilter(g_LiveArtFilterBlue_0075B210));

    g_ArtFilterRadius_0075B224 =
        (float)((double)g_LiveArtFilterRadius_0075B1D4[ART_INDOORS] * cover + g_ArtFilterRadius_0075B224 * open);
    g_ArtFilterRed_0075B228 =
        ToInt((double)g_LiveArtFilterRed_0075B1E8[ART_INDOORS] * cover + g_ArtFilterRed_0075B228 * open);
    g_ArtFilterGreen_0075B22C =
        ToInt((double)g_LiveArtFilterGreen_0075B1FC[ART_INDOORS] * cover + g_ArtFilterGreen_0075B22C * open);
    g_ArtFilterBlue_0075B230 =
        ToInt((double)g_LiveArtFilterBlue_0075B210[ART_INDOORS] * cover + g_ArtFilterBlue_0075B230 * open);
}

// Runs the weather for a frame. The type changes every 32768 ms of game time and blends over from
// the old one during all of that time.
// @fn 0x005F7840 void()
extern "C" void CWeather_t_Update_005F7840()
{
    if (g_CoverCheckRequested_0079617B) {
        g_CoverCheckRequested_0079617B = 0;
        CWeather_t_CheckUnderCover_005F63C0(true);
    }

    const float blend = (float)((g_GameTimeMs_006ECE6C & 0x7FFF) * 3.0517578125e-05);  // 1 / 32768
    if (g_WeatherBlend_00796180 > blend) {  // it started again from 0
        g_OldWeatherType_00796134 = g_WeatherType_00796178;
        if (g_ForcedWeather_0079625C >= 0) {
            g_WeatherType_00796178 = g_ForcedWeather_0079625C;
        } else {
            AdvanceWeatherSequence();
        }
    }
    g_WeatherBlend_00796180 = blend;

    UpdateCoverTarget();
    ApproachCoverTarget();
    UpdateLightning();
    if (g_ThunderSoundTime_00796260 != 0 && g_ThunderSoundTime_00796260 < g_GameTimeMs_006ECE6C) {
        cDMAudio_TriggerThunder_004C5860();
        g_ThunderSoundTime_00796260 = 0;
    }
    UpdateAmounts();
    CWeather_t_SpawnRainSplashes_005F64B0();
    BlendSettings();
}

// ---- Light cones ----------------------------------------------------------------------------------

static void SetVertex(ConeVertex* vertex, const Vec4& position, uint32_t colour)
{
    vertex->colour = colour;
    vertex->u = 0.0f;
    vertex->v = 0.0f;
    vertex->x = position.x;
    vertex->y = position.y;
    vertex->z = position.z;
}

// Builds the triangles of a cone from apex to the disc of the given radius around end, with a
// rounded cap over the disc, and notes whether the camera is inside. The colour fades to black away
// from the apex, at the same alpha. False, with nothing built, if the cone has no size.
// @fn 0x005F9E70 al(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8)
extern "C" bool LightCone_t_BuildVertices_005F9E70(ConeMesh* self, const Vec4* apex, const Vec4* end,
                                                   const Vec4* endNormal, float radius, float red, float green,
                                                   float blue, float alpha, float intensity)
{
    (void)endNormal;  // not used
    if ((float)fabs(radius) < 1.1920928955078125e-07) {
        return false;
    }
    const Vec4 axis = Difference(end, apex);
    if (Vec3IsZero_0041A300(&axis)) {
        return false;
    }
    const float lengthSquared = Vec3_LengthSquared_0060DA30(&axis);
    const float length = Vec3_Length_0060DA40(&axis);
    const Vec4 direction = Scaled(&axis, (float)(1.0 / length));
    const Vec4* camera = CameraPosition();

    // Any direction across the axis, as long as the radius.
    const float alongX = (float)fabs(Vec3_Dot_0060D8E0(&direction, &g_AxisX_006B3218));
    const float alongZ = (float)fabs(Vec3_Dot_0060D8E0(&direction, &g_AxisZ_006B3238));
    const Vec4 reference = alongZ > alongX ? g_AxisX_006B3218 : g_AxisZ_006B3238;
    Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&side, &direction, &reference);
    NormaliseUnlessZero(&side);
    Vec3_Scale_0060D860(&side, &side, radius);

    // The camera is inside if it is no further from the apex than the end is, and closer to the
    // axis than the edge.
    const Vec4 edge = Sum(end, &side);
    Vec4 toCamera = Difference(camera, apex);
    Vec3_Length_0060DA40(&toCamera);  // the original does not use it
    if (Vec3IsZero_0041A300(&toCamera) || lengthSquared < Vec3_LengthSquared_0060DA30(&toCamera)) {
        self->cameraInside = false;
    } else {
        Vec4 toEdge = Difference(&edge, apex);
        Vec3Normalise_0041A840(&toCamera);
        Vec3Normalise_0041A840(&toEdge);
        float cosCamera = Vec3_Dot_0060D8E0(&direction, &toCamera);
        float cosEdge = Vec3_Dot_0060D8E0(&direction, &toEdge);
        self->cameraInside = cosEdge < cosCamera;
    }

    const float opacity = (float)((double)alpha * intensity);
    const uint32_t farColour = (uint32_t)ToByte(opacity * 255.0) << 24;
    const uint32_t apexColour = farColour | (uint32_t)ToByte(blue * 255.0) << 16 |
                                (uint32_t)ToByte(green * 255.0) << 8 | ToByte(red * 255.0);

    // The outline, from the edge of the disc up over the cap, relative to the apex.
    Vec4 outline[CONE_OUTLINE_POINTS];
    VectorConstructorIterator_004149D0(outline, sizeof(Vec4), CONE_OUTLINE_POINTS, (void*)&Vec4Zero_00414A50);
    const Vec4 capHeight = Scaled(&direction, radius);
    float angle = 0.0f;
    for (int32_t i = 0; i < CONE_OUTLINE_POINTS; i++) {
        const Vec4 along = Scaled(&capHeight, (float)sin(angle));
        const Vec4 outward = Scaled(&side, (float)cos(angle));
        const Vec4 onDisc = Sum(&axis, &outward);
        outline[i] = Sum(&onDisc, &along);
        angle = (float)(angle + 0.39269909262657166);  // 22.5 degrees
    }
    const Vec4 relativeEdge = Sum(&axis, &side);
    Vec3_Length_0060DA40(&relativeEdge);  // the original does not use it

    // The two outlines a segment lies between. The nearer one then turns by two segments and
    // becomes the further one of the next segment.
    Matrix oneSegment = {};
    oneSegment.m[3][3] = 1.0f;
    Matrix twoSegments = {};
    twoSegments.m[3][3] = 1.0f;
    Matrix_SetRotateAxisAngle_0057E440(&oneSegment, &direction, 22.5f);
    Matrix_SetRotateAxisAngle_0057E440(&twoSegments, &direction, 45.0f);
    Vec4 outlines[2][CONE_OUTLINE_POINTS] = {};
    for (int32_t i = 0; i < CONE_OUTLINE_POINTS; i++) {
        outlines[0][i] = outline[i];
    }
    for (int32_t i = 0; i < CONE_OUTLINE_POINTS; i++) {
        Vec4 turned = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_RotateBy_00580390(&turned, &outline[i], &oneSegment);
        outlines[1][i] = turned;
    }

    ConeVertex* vertex = self->vertices;
    for (int32_t segment = 0; segment < CONE_SEGMENTS; segment++) {
        Vec4* nearLine = outlines[segment & 1];
        const Vec4* farLine = outlines[(segment & 1) ^ 1];

        Vec4 nearPoint = Sum(&nearLine[0], apex);
        Vec4 farPoint = Sum(&farLine[0], apex);
        SetVertex(vertex++, *apex, apexColour);
        SetVertex(vertex++, nearPoint, farColour);
        SetVertex(vertex++, farPoint, farColour);

        for (int32_t i = 1; i < CONE_OUTLINE_POINTS; i++) {
            const Vec4 nextNear = Sum(&nearLine[i], apex);
            const Vec4 nextFar = Sum(&farLine[i], apex);
            SetVertex(vertex++, nearPoint, farColour);
            SetVertex(vertex++, nextFar, farColour);
            SetVertex(vertex++, farPoint, farColour);
            SetVertex(vertex++, nearPoint, farColour);
            SetVertex(vertex++, nextNear, farColour);
            SetVertex(vertex++, nextFar, farColour);
            nearPoint = nextNear;
            farPoint = nextFar;
        }

        const Vec4 tip = Sum(end, &capHeight);
        SetVertex(vertex++, farPoint, farColour);
        SetVertex(vertex++, nearPoint, farColour);
        SetVertex(vertex++, tip, farColour);

        for (int32_t i = 0; i < CONE_OUTLINE_POINTS; i++) {
            Vec4 turned = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_RotateBy_00580390(&turned, &nearLine[i], &twoSegments);
            nearLine[i] = turned;
        }
    }
    return true;
}
