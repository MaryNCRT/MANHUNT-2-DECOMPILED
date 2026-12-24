// Collects the world triangles a decal lies on, and lays out the patches of fog on the ground.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriHit_t.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/WorldSector_t.h"

enum {
    MATERIAL_IGNORED = 0x10,

    kFogPatchVertices = 9,
};

// The triangle a world callback is given; ColTriHit_t::point points to it.
struct HitTriangle {
    Vec4 plane;
    int32_t index;
    const Vec4* vertices[3];
};
MH2_OFFSET(HitTriangle, index, 0x10);
MH2_OFFSET(HitTriangle, vertices, 0x14);

// A triangle as the world keeps it.
struct WorldTriangle {
    uint16_t vertices[3];
    uint16_t material;
};
MH2_SIZE(WorldTriangle, 8);

// Colour of a world vertex.
struct VertexColour {
    uint8_t red, green, blue, alpha;
};
MH2_SIZE(VertexColour, 4);

// One corner of a triangle, as decals and particles keep it (EffectVertex_t).
struct FxVertex {
    Vec3 position;
    uint8_t red, green, blue, alpha;
    float u, v;
};
MH2_SIZE(FxVertex, 0x18);

// The whole of a CFogPatch_t: a quad with a smaller one inside it.
struct FogPatchData {
    Vec4 points[kFogPatchVertices];  // the corners, the inner corners, the centre
    Vec2 texCoords[kFogPatchVertices - 1];  // of points 1 to 8; point 0 has 0, 0
    int32_t spritesU;  // sprites along the side from point 0 to point 1
    int32_t spritesV;  // from point 0 to point 2
    int32_t alpha;
};
MH2_OFFSET(FogPatchData, texCoords, 0x90);
MH2_OFFSET(FogPatchData, spritesU, 0xD0);
MH2_SIZE(FogPatchData, 0xDC);

// Colour of a decal's corner while it is worked out, 0 to 255.
struct DecalColour {
    uint32_t red, green, blue;
};

extern "C" {
extern uint8_t g_MaterialStopsFilteredLine_0066A7F8[];  // per material type
extern MaterialType_t g_MaterialTypes_0077E918[];  // material id to material type

// The decal being added, set by CDecals_t_Add.
extern int32_t g_DecalUseWorldColours_006D7C44;  // lit like the world's vertices, not in the colour given
extern float g_DecalColourScale_006D7C48;  // of the world's vertex colours
extern float g_DecalParameter_0078FC98;  // below 1 it widens the texture, above 1 it makes it taller
extern uint8_t g_DecalAlpha_0078FC9C;
extern uint8_t g_DecalGreen_0078FC9D;
extern uint8_t g_DecalBlue_0078FC9E;
extern uint8_t g_DecalRed_0078FC9F;
extern float g_DecalAngle_007900E4;  // degrees
extern float g_DecalLight_007900EC[4];  // colour of the world light, 0 to 255 (the last as it is)
extern const Vec4* g_DecalDirection_007900FC;
extern float g_DecalSize_00790100;
extern FxVertex* g_DecalVertices_00790108;  // where the next corner goes
extern int32_t g_DecalGreyColours_00790114;  // use the brightness of the world's colours only
extern Vec4 g_DecalPosition_0079011C;

extern int32_t g_NumFogPatches_00790140;
extern FogPatchData g_FogPatches_00790148[];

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
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec3* self);
// Compass angle of a unit direction: 0 along +z, 90 along +x.
// @abi 0x0057DF10 void(s0,s1:3)
void AcosToDegrees360_0057DF10(float* outDegrees, Vec3 direction);
// @abi 0x005BC720 ax(s0,s1,s2)
uint16_t MaterialManager_t_GetTriangleMaterial_005BC720(
    StreamedLevelSector* levelSector, WorldSector_t* worldSector, const WorldTriangle* triangle);
// Whether the material takes decals (?)
// @abi 0x005BC580 al(ecx)
uint8_t Sub_005BC580(const MaterialType_t* self);
}

// These leave w at 0.
static inline Vec4 Add(const Vec4& a, const Vec4& b)
{
    Vec4 out = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&out, &a, &b);
    return out;
}

static inline Vec4 Subtract(const Vec4& a, const Vec4& b)
{
    Vec4 out = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&out, &a, &b);
    return out;
}

static inline Vec4 Scale(const Vec4& a, float scale)
{
    Vec4 out = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&out, &a, scale);
    return out;
}

static inline Vec4 Cross(const Vec4& a, const Vec4& b)
{
    Vec4 out = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&out, &a, &b);
    return out;
}

// ---------------------------------------------------------------- decals

// Twice the area of a triangle once one of the axes has been flattened.
static inline float FlattenedArea(const Vec4 corners[3], float Vec4::* flatAxis)
{
    Vec4 edge1 = Subtract(corners[1], corners[0]);
    edge1.*flatAxis = 0.0f;
    Vec4 edge2 = Subtract(corners[2], corners[0]);
    edge2.*flatAxis = 0.0f;
    const Vec4 cross = Cross(edge1, edge2);
    return Vec3_Length_0060DA40(&cross);
}

// A channel of a world colour, scaled and with the world light added, at most 255.
static inline float LightenChannel(uint32_t channel, float light)
{
    const float scaled = (float)((double)channel * g_DecalColourScale_006D7C48);
    const float value = (float)((double)scaled + light);
    return value > 255.0f ? 255.0f : value;
}

static inline uint32_t ToChannel(float value)
{
    return (uint32_t)(int64_t)value;
}

// The colours of a triangle's corners in the world, made ready for the decal.
static inline void WorldColours(const ColTriHit_t* hit, DecalColour colours[3])
{
    const WorldSector_t* sector = (const WorldSector_t*)hit->sector;
    const HitTriangle* triangle = (const HitTriangle*)hit->point;
    const WorldTriangle* indices = (const WorldTriangle*)sector->triangles + triangle->index;
    const VertexColour* prelit = (const VertexColour*)sector->prelitColours;

    for (int32_t i = 0; i < 3; i++) {
        const VertexColour* colour = &prelit[indices->vertices[i]];
        colours[i] = {colour->red, colour->green, colour->blue};
    }
    if (g_DecalColourScale_006D7C48 != 1.0f) {
        for (int32_t i = 0; i < 3; i++) {
            colours[i].red = ToChannel(LightenChannel(colours[i].red, g_DecalLight_007900EC[0]));
            colours[i].green = ToChannel(LightenChannel(colours[i].green, g_DecalLight_007900EC[1]));
            colours[i].blue = ToChannel(LightenChannel(colours[i].blue, g_DecalLight_007900EC[2]));
        }
    }
    if (g_DecalGreyColours_00790114 != 0) {
        for (int32_t i = 0; i < 3; i++) {
            const uint32_t grey = (colours[i].blue + colours[i].green + colours[i].red) / 3;
            colours[i] = {grey, grey, grey};
        }
    }
}

// Turns a texture coordinate around the middle of the decal by the decal's angle.
static inline void RotateTexCoord(Vec2* uv)
{
    const float squared = (float)((double)uv->y * uv->y + (double)uv->x * uv->x);
    const float length = (float)sqrt(squared);
    Vec4 direction = {uv->x, 0.0f, uv->y, 0.0f};
    if (uv->x != 0.0f || uv->y != 0.0f) {
        Vec3Normalise_0041A840((Vec3*)&direction);
    }
    float degrees;
    AcosToDegrees360_0057DF10(&degrees, Vec3{direction.x, direction.y, direction.z});
    const float angle = (float)(((double)degrees + g_DecalAngle_007900E4) * 0.017453f);
    const float cosine = (float)cos(angle);
    uv->x = (float)(-(double)cosine * length);
    const float sine = (float)sin(angle);
    uv->y = (float)((double)sine * length);
}

// Called for each world triangle near a decal that is being added: adds the triangle to the decal,
// a little above the surface, with the texture projected along the axis the triangle faces most.
// Nothing is actually cut off here: whole triangles are kept, and their texture coordinates may
// lie outside 0 to 1.
// `minFacing` is the smallest cosine between the triangle's normal and the decal's direction.
// Always returns true, to go on with the next triangle.
// @fn 0x005E5050 al(s0,s1,s2)
extern "C" bool CDecals_t_ClipTriangleCB_005E5050(ColSphere_t* sphere, ColTriHit_t* hit, const float* minFacing)
{
    (void)sphere;
    const float smallestFacing = minFacing ? *minFacing : 0.0f;

    const int16_t* hitMaterial = (const int16_t*)hit->material;
    if (hitMaterial && *hitMaterial == MATERIAL_IGNORED) {
        return true;
    }
    const HitTriangle* triangle = (const HitTriangle*)hit->point;
    const Vec4 plane = triangle->plane;
    if (g_DecalDirection_007900FC && Vec3_Dot_0060D8E0(&plane, g_DecalDirection_007900FC) <= smallestFacing) {
        return true;
    }

    WorldSector_t* sector = (WorldSector_t*)hit->sector;
    const int16_t material = (int16_t)MaterialManager_t_GetTriangleMaterial_005BC720(
        (StreamedLevelSector*)hit->world, sector, (const WorldTriangle*)sector->triangles + triangle->index);
    const MaterialType_t* materialType = &g_MaterialTypes_0077E918[material];
    if (g_MaterialStopsFilteredLine_0066A7F8[AT(int16_t, materialType, 0)] == 0 || !Sub_005BC580(materialType)) {
        return true;
    }

    DecalColour colours[3];
    if (g_DecalUseWorldColours_006D7C44 != 0) {
        WorldColours(hit, colours);
    } else {
        for (int32_t i = 0; i < 3; i++) {
            colours[i] = {g_DecalRed_0078FC9F, g_DecalGreen_0078FC9D, g_DecalBlue_0078FC9E};
        }
    }

    Vec4 corners[3] = {*triangle->vertices[0], *triangle->vertices[1], *triangle->vertices[2]};
    const float perUnit = (float)(1.0 / g_DecalSize_00790100);

    // Project along the axis that leaves the largest triangle.
    const float areaXY = FlattenedArea(corners, &Vec4::z);
    const float areaXZ = FlattenedArea(corners, &Vec4::y);
    const float areaYZ = FlattenedArea(corners, &Vec4::x);
    float Vec4::* axisU = &Vec4::x;
    float Vec4::* axisV = &Vec4::y;
    if (areaXY < areaYZ && areaXZ < areaYZ) {
        axisU = &Vec4::z;
    } else if (areaXY < areaXZ) {
        axisV = &Vec4::z;
    }

    // Texture coordinates, from the decal's middle for now.
    const Vec4* centre = &g_DecalPosition_0079011C;
    Vec2 texCoords[3];
    for (int32_t i = 0; i < 3; i++) {
        texCoords[i].x = (float)(((double)(corners[i].*axisU) - centre->*axisU) * perUnit);
        texCoords[i].y = (float)-(((double)(corners[i].*axisV) - centre->*axisV) * perUnit);
    }
    if (g_DecalAngle_007900E4 != 0.0f) {
        for (int32_t i = 0; i < 3; i++) {
            RotateTexCoord(&texCoords[i]);
        }
    }
    const float stretch = g_DecalParameter_0078FC98;
    for (int32_t i = 0; i < 3; i++) {
        if (stretch < 1.0f) {
            texCoords[i].x = (float)((double)texCoords[i].x * stretch);
        } else if (stretch > 1.0f) {
            texCoords[i].y = (float)((double)texCoords[i].y / stretch);
        }
        texCoords[i].x = (float)(texCoords[i].x + 0.5);
        texCoords[i].y = (float)(texCoords[i].y + 0.5);
    }

    // Lift it off the surface.
    const Vec4 lift = Scale(plane, 0.01f);
    for (int32_t i = 0; i < 3; i++) {
        corners[i] = Add(corners[i], lift);
    }

    for (int32_t i = 0; i < 3; i++) {
        FxVertex* vertex = g_DecalVertices_00790108;
        vertex->position = {corners[i].x, corners[i].y, corners[i].z};
        vertex->red = (uint8_t)colours[i].red;
        vertex->green = (uint8_t)colours[i].green;
        vertex->blue = (uint8_t)colours[i].blue;
        vertex->alpha = g_DecalAlpha_0078FC9C;
        vertex->u = texCoords[i].x;
        vertex->v = texCoords[i].y;
        g_DecalVertices_00790108 = vertex + 1;
    }
    return true;
}

// ---------------------------------------------------------------- fog patches

// How many sprites fit along a side of a fog patch, at least one.
static inline int32_t SpritesAlong(float length)
{
    const int32_t count = (int32_t)(length / 3.5);
    return count < 1 ? 1 : count;
}

// How far the inner corners are from the edge: a third of the side, at most 2.5.
static inline float InsetOf(float length)
{
    const float inset = (float)(length / 3.0);
    return inset > 2.5f ? 2.5f : inset;
}

// The patch being filled. The original works out its address again after every call.
static inline FogPatchData* CurrentPatch() { return &g_FogPatches_00790148[g_NumFogPatches_00790140]; }

// Sets point `inner` to the inner corner next to `corner`, given the corners at the other end of its two sides.
static inline FogPatchData* SetInnerCorner(
    FogPatchData* patch, int32_t inner, int32_t corner, int32_t alongU, int32_t alongV, float fractionU, float fractionV)
{
    const Vec4 insetV = Scale(Subtract(patch->points[alongV], patch->points[corner]), fractionV);
    patch = CurrentPatch();
    const Vec4 insetU = Scale(Subtract(patch->points[alongU], patch->points[corner]), fractionU);
    const Vec4 point = Add(Add(CurrentPatch()->points[corner], insetU), insetV);
    patch = CurrentPatch();
    patch->points[inner] = point;
    return patch;
}

// Adds a fog patch with the given corners (0-1 and 2-3 are opposite sides) and opacity.
// There is no check for a full list; it holds 32.
// @fn 0x005E6870 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12)
extern "C" void CFogPatch_t_AddQuad_005E6870(float x0, float y0, float z0, float x1, float y1, float z1, float x2,
    float y2, float z2, float x3, float y3, float z3, int32_t alpha)
{
    FogPatchData* patch = CurrentPatch();
    Vec4* points = patch->points;
    patch->alpha = alpha;
    // The corners' w is left as it was.
    points[0].x = x0;
    points[0].y = y0;
    points[0].z = z0;
    points[1].x = x1;
    points[1].y = y1;
    points[1].z = z1;
    points[2].x = x2;
    points[2].y = y2;
    points[2].z = z2;
    points[3].x = x3;
    points[3].y = y3;
    points[3].z = z3;

    // Make all patches go round the same way.
    const Vec4 side1 = Subtract(points[1], points[0]);
    points = CurrentPatch()->points;
    const Vec4 side2 = Subtract(points[2], points[0]);
    const Vec4 normal = Cross(side1, side2);
    points = CurrentPatch()->points;
    if (normal.y > 0.0f) {
        const Vec4 swapped = points[1];
        points[1] = points[2];
        points[2] = swapped;
    }

    const Vec4 sideU = Subtract(points[0], points[1]);
    const float lengthU = Vec3_Length_0060DA40(&sideU);
    points = CurrentPatch()->points;
    const Vec4 sideV = Subtract(points[0], points[2]);
    const float lengthV = Vec3_Length_0060DA40(&sideV);
    patch = CurrentPatch();
    patch->spritesU = SpritesAlong(lengthU);
    patch->spritesV = SpritesAlong(lengthV);
    const float fractionV = (float)((double)InsetOf(lengthV) / lengthV);
    const float fractionU = (float)((double)InsetOf(lengthU) / lengthU);

    patch = SetInnerCorner(patch, 4, 0, 1, 2, fractionU, fractionV);
    patch = SetInnerCorner(patch, 5, 1, 0, 3, fractionU, fractionV);
    patch = SetInnerCorner(patch, 6, 2, 3, 0, fractionU, fractionV);
    patch = SetInnerCorner(patch, 7, 3, 2, 1, fractionU, fractionV);
    Vec4 sum = Add(patch->points[4], patch->points[5]);
    sum = Add(sum, CurrentPatch()->points[6]);
    sum = Add(sum, CurrentPatch()->points[7]);
    const Vec4 centre = Scale(sum, 0.25f);
    const int32_t number = g_NumFogPatches_00790140;
    patch = &g_FogPatches_00790148[number];
    points = patch->points;
    points[8] = centre;

    // The texture lies flat on the ground and repeats every 12 metres.
    for (int32_t i = 1; i < kFogPatchVertices; i++) {
        Vec2* texCoord = &patch->texCoords[i - 1];
        texCoord->x = (float)((double)points[i].x - points[0].x);
        texCoord->y = (float)((double)points[i].z - points[0].z);
        texCoord->x = (float)((double)texCoord->x * 0.083333336f);
        texCoord->y = (float)((double)texCoord->y * 0.083333336f);
    }
    g_NumFogPatches_00790140 = number + 1;
}
