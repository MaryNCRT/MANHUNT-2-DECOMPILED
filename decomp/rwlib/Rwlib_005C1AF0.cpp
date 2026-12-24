// Lights and materials on their way to the shaders: aiming the character light, handing one
// light to a shader slot, choosing the shader for a material, and sampling the prelit colour
// of the world geometry.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CharDamage_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/Lit_SingleTexture_UVAnim.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/Shader.h"
#include "mh2/classes/ShaderManager_t.h"
#include "mh2/classes/WorldSector_t.h"

// A slot of the strongest-first light list built by Light_t_SetupLights.
struct SortedLight {
    Light_t* light;
    float distance;
    float intensity;
    bool isUsed;
};
MH2_SIZE(SortedLight, 0x10);

// The depth write setting a material replaced, so it can be put back after drawing.
struct SavedZWriteState {
    bool isChanged;
    uint8_t zWrite;
};

// One triangle of a world sector.
struct SectorTriangle {
    uint16_t vertex[3];
    uint16_t unknown;
};
MH2_SIZE(SectorTriangle, 8);

enum { kLightDirectional = 0, kLightSpot1 = 1, kLightSpot2 = 2, kLightPoint = 3, kLightAmbient = 4 };
enum { kShaderUnlit = 0, kShaderLit = 1, kShaderLitDamage = 3, kShaderLitUvAnim = 9 };
enum { kRenderStateZWrite = 8 };
enum { kMaterialZWriteTag = 0x7B };  // '{'

// Shader vtable offsets.
enum { kShader_Begin = 0x28, kShader_SetTextures = 0x34, kShader_SetTexture = 0x38 };

extern "C" {
extern Light_t* g_EntityLight_00788BEC;
extern Camera_t* g_Camera_00789488;
extern float g_EntityLightAngle_006D3208;
extern float g_LightSpecular_006D320C;

// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec4* self);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(Vec4* self);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float angle);

// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);

// @abi 0x0060D7D0 eax()
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// Shared with the AI requests: returns the word at +C, here shaders[1].
// @abi 0x00426330 eax(ecx)
Shader* AISpeechRequest_t_GetPriority_00426330(ShaderManager_t* self);
// @abi 0x0060D520 eax(ecx,s0,s1)
Shader* ShaderManager_t_SetShader_0060D520(ShaderManager_t* self, int32_t index, int32_t skinned);
// The light setters are methods of the shader, but none of them looks at it.
// @abi 0x00607C40 al(s0,s1)
uint8_t Shader_SetLightPosition_00607C40(const Vec4* position, int32_t index);
// @abi 0x00607C80 al(s0,s1)
uint8_t Shader_ReturnFalse_00607C80(const Vec4* direction, int32_t index);
// @abi 0x00607C90 al(s0,s1)
uint8_t Shader_SetLightColour_00607C90(const Vec4* colour, int32_t index);
// @abi 0x005D1710 void(ecx,s0)
void Lit_SingleTexture_UVAnim_SetUvAnimMatrix_005D1710(Lit_SingleTexture_UVAnim* self, Material_t* material);

// @abi 0x0060B790 eax(s0,s1)
int32_t GetRenderState_0060B790(int32_t state, void* value);
// @abi 0x0060BFC0 eax(s0,s1)
int32_t SetRenderState_0060BFC0(int32_t state, word_t value);
// @abi 0x005C28A0 al(ecx)
bool Material_t_HasUvAnimator_005C28A0(Material_t* self);
// @abi 0x005B8D00 eax()
CharDamage_t* CharDamage_t_GetInstance_005B8D00();
// @abi 0x005B9240 eax(ecx)
word_t CharDamage_t_GetCurrentSurface_005B9240(CharDamage_t* self);
}

static Vec4* Row(Matrix* matrix, int32_t row)
{
    return (Vec4*)matrix->m[row];
}

static void NormaliseUnlessZero(Vec4* v)
{
    const float tiny = 1e-05f;
    if (!(__builtin_fabsf(v->x) <= tiny) || !(__builtin_fabsf(v->y) <= tiny) || !(__builtin_fabsf(v->z) <= tiny)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
        Vec3_Scale_0060D860(v, v, scale);
    }
}

// Turns the light used for characters the way the camera looks (kept level), then tilts it by
// the given angle around its own X axis.
// @fn 0x005C1AF0 void(s0)
extern "C" void AimEntityLight_005C1AF0(float degrees)
{
    Frame_t* frame = g_EntityLight_00788BEC->frame;

    Vec4 forward = *Row(&g_Camera_00789488->viewMatrix, 2);
    forward.y = 0.0f;
    NormaliseUnlessZero(&forward);

    Vec4 worldUp = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec4 right = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&right, &worldUp, &forward);
    NormaliseUnlessZero(&right);

    Vec4 up = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&up, &forward, &right);
    NormaliseUnlessZero(&up);

    *Row(&frame->local, 2) = forward;
    *Row(&frame->local, 1) = up;
    *Row(&frame->local, 0) = right;

    Vec4 xAxis = {1.0f, 0.0f, 0.0f, 0.0f};
    Matrix_Rotate_0057F6A0(&frame->local, &xAxis, degrees);
    Frame_t_MarkDirty_005C0820(frame);
    g_EntityLightAngle_006D3208 = degrees;
}

// Multiplies the colour by the brightness kept in its fourth component.
static void ApplyBrightness(Vec4* colour)
{
    float brightness = colour->w;
    colour->x = brightness * colour->x;
    colour->y = brightness * colour->y;
    colour->z = brightness * colour->z;
}

// Hands one light of the sorted list to shader slot `index`; an unused entry clears the slot.
// Ambient lights take no slot, they are added to `ambient`. Returns the index, or 0 if the
// slot got no light. The light mask and the lit point are passed but never read.
// @fn 0x005C1E50 eax(s0,s1,s2,s3,s4)
extern "C" int32_t Light_t_SetShaderLight_005C1E50(const SortedLight* sorted, int32_t index, uint32_t /*lightMask*/,
                                                   Vec4* ambient, const Vec4* /*point*/)
{
    if (!sorted->isUsed) {
        AISpeechRequest_t_GetPriority_00426330(ShaderManager_t_GetInstance_0060D7D0());
        Vec4 off = {0.0f, 0.0f, 0.0f, 0.0f};
        Shader_ReturnFalse_00607C80(&off, index);
        off.w = 1e-11f;  // one over the range
        Shader_SetLightPosition_00607C40(&off, index);
        off.w = 0.0f;
        Shader_SetLightColour_00607C90(&off, index);
        return 0;
    }

    const Light_t* light = sorted->light;
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 colour = {light->colour[0], light->colour[1], light->colour[2], light->colour[3]};

    switch (light->type) {
    case kLightDirectional: {
        AISpeechRequest_t_GetPriority_00426330(ShaderManager_t_GetInstance_0060D7D0());
        ApplyBrightness(&colour);
        colour.w = 0.0f;
        Shader_SetLightColour_00607C90(&colour, index);

        Frame_t* frame = light->frame;
        if (frame->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(frame);
        }
        const Vec4* forward = Row(&frame->world, 2);
        direction.x = forward->x;
        direction.y = forward->y;
        direction.z = forward->z;
        direction.w = 1000.0f;
        Shader_ReturnFalse_00607C80(&direction, index);

        // The shaders only know point lights: put it very far away, against its direction.
        Vec3_Scale_0060D860(&position, &direction, -1000000.0f);
        position.w = 1.0f;
        Shader_SetLightPosition_00607C40(&position, index);
        return index;
    }

    case kLightSpot1:
    case kLightSpot2:
    case kLightPoint: {
        AISpeechRequest_t_GetPriority_00426330(ShaderManager_t_GetInstance_0060D7D0());
        float range = sorted->distance + sorted->distance;
        if (!(range > 0.0001f)) {
            range = 0.0001f;
        }
        range = range / light->radius;

        Frame_t* frame = light->frame;
        if (frame->root->dirty) {
            Frame_t_UpdateIfDirty_005C0880(frame);
        }
        const Vec4* framePosition = Row(&frame->world, 3);
        position.x = framePosition->x;
        position.y = framePosition->y;
        position.z = framePosition->z;
        position.w = 1.0f / range;
        Shader_SetLightPosition_00607C40(&position, index);

        ApplyBrightness(&colour);
        colour.w = g_LightSpecular_006D320C;
        Shader_SetLightColour_00607C90(&colour, index);

        direction.w = light->radius;
        if (light->type != kLightPoint && !(light->coneAngle <= 0.0f)) {
            const Vec4* forward = Row(GetSyncedMatrix_0044FB40(light->frame), 2);
            direction.x = forward->x;
            direction.y = forward->y;
            direction.z = forward->z;
        } else {
            // Bug in the original: `position` is a copy of the frame's position, so the difference
            // is always zero and the light always points straight down.
            Vec4 away;
            Vec3Sub_00415CA0(&away, &position, framePosition);
            if (Vec3IsZero_0041A300(&away) == 0) {
                Vec3Normalise_0041A840(&away);
            } else {
                away.y = -1.0f;
            }
            direction.x = away.x;
            direction.y = away.y;
            direction.z = away.z;
        }
        Shader_ReturnFalse_00607C80(&direction, index);
        return index;
    }

    case kLightAmbient:
        ambient->x += colour.x;
        ambient->y += colour.y;
        ambient->z += colour.z;
        break;
    }
    return 0;
}

// The material's texture, or null while it is still only a name.
static void* ResolvedTexture(const Material_t* material)
{
    return material->isResolved ? material->texture : nullptr;
}

static Shader* UseShader(int32_t index, int32_t skinned)
{
    return ShaderManager_t_SetShader_0060D520(ShaderManager_t_GetInstance_0060D7D0(), index, skinned);
}

// Starts the shader that fits the material and gives it the texture. A material tagged '{' also
// forces depth writes on or off; `saved` receives what is needed to undo that afterwards.
// @fn 0x005C2900 eax(ecx,s0,s1,s2)
extern "C" Shader* Material_t_SelectShader_005C2900(Material_t* self, SavedZWriteState* saved, int32_t skinned,
                                                    uint32_t vertexFlags)
{
    // An override shader replaces everything; `saved` is not touched then.
    Shader* shader = ShaderManager_t_GetInstance_0060D7D0()->override;
    if (shader != nullptr) {
        CallThis<void>(VFUNC(shader, kShader_Begin), shader, 0, skinned);
        return shader;
    }

    bool forcesZWrite = false;
    uint8_t zWrite = 0;
    if (AT(uint8_t, self, 0x5) == kMaterialZWriteTag) {
        if (AT(uint8_t, self, 0x6) == 0) {
            forcesZWrite = true;
            zWrite = 0;
        } else if (AT(uint8_t, self, 0x7) == 0) {
            forcesZWrite = true;
            zWrite = 1;
        }
    }

    saved->isChanged = false;
    if (forcesZWrite) {
        GetRenderState_0060B790(kRenderStateZWrite, &saved->zWrite);
        if (saved->zWrite != zWrite) {
            SetRenderState_0060BFC0(kRenderStateZWrite, zWrite);
            saved->isChanged = true;
        }
    }

    if (ResolvedTexture(self) == nullptr) {
        return UseShader(kShaderUnlit, skinned);
    }

    if (Material_t_HasUvAnimator_005C28A0(self)) {
        shader = UseShader(kShaderLitUvAnim, 0);
        Lit_SingleTexture_UVAnim_SetUvAnimMatrix_005D1710((Lit_SingleTexture_UVAnim*)shader, self);
    } else if (CharDamage_t_GetCurrentSurface_005B9240(CharDamage_t_GetInstance_005B8D00()) != 0 &&
               (vertexFlags & 0xF00) > 0x100) {
        // Characters with a damage surface, on geometry with more than one set of texture coordinates.
        shader = UseShader(kShaderLitDamage, skinned);
        void* texture = ResolvedTexture(self);
        word_t damage = CharDamage_t_GetCurrentSurface_005B9240(CharDamage_t_GetInstance_005B8D00());
        CallThis<void>(VFUNC(shader, kShader_SetTextures), shader, texture, damage);
        return shader;
    } else {
        shader = UseShader(kShaderLit, skinned);
    }
    CallThis<void>(VFUNC(shader, kShader_SetTexture), shader, ResolvedTexture(self));
    return shader;
}

// A triangle edge that crosses the scan line, by vertex index.
struct CrossingEdge {
    uint32_t low;   // vertex with the smaller z
    uint32_t high;  // vertex with the larger z
};

// True if one vertex lies below z and the other above it; fills in the edge then. A z level with
// `a` also counts when `b` is below, but not when `b` is above.
static bool FindCrossing(const Vec4* vertices, uint32_t a, uint32_t b, float z, CrossingEdge* edge)
{
    if (vertices[a].z < z) {
        if (vertices[b].z > z) {
            edge->low = a;
            edge->high = b;
            return true;
        }
    } else if (vertices[b].z < z) {
        edge->low = b;
        edge->high = a;
        return true;
    }
    return false;
}

// Blends one 8-bit channel of two packed colours and cuts it back to 8 bits.
static uint8_t BlendChannel(uint32_t low, uint32_t high, int32_t shift, double lowWeight, double highWeight)
{
    double lowPart = (double)((low >> shift) & 0xFF) * lowWeight;
    double highPart = (double)((high >> shift) & 0xFF) * highWeight;
    return (uint8_t)(int32_t)(highPart + lowPart);
}

// Interpolates the prelit vertex colours of a triangle at a point, seen from above: first along
// the two edges that cross the point's z, then between those along x. Dark grey if the point's z
// does not cross two edges. Returns `colour`.
// @fn 0x005CFE00 eax(ecx,s0,s1,s2)
extern "C" Vec4* WorldSector_t_GetColourAtPoint_005CFE00(WorldSector_t* self, Vec4* colour, int32_t triangle,
                                                         const Vec3* point)
{
    const SectorTriangle* corners = (const SectorTriangle*)self->triangles + triangle;
    const Vec4* vertices = (const Vec4*)self->vertices;
    uint32_t a = corners->vertex[0];
    uint32_t b = corners->vertex[1];
    uint32_t c = corners->vertex[2];

    CrossingEdge edges[2];
    uint32_t numEdges = 0;
    if (FindCrossing(vertices, a, b, point->z, &edges[numEdges])) {
        numEdges++;
    }
    if (FindCrossing(vertices, b, c, point->z, &edges[numEdges])) {
        numEdges++;
    }
    if (numEdges < 2 && FindCrossing(vertices, c, a, point->z, &edges[numEdges])) {
        numEdges++;
    }

    if (numEdges != 2) {
        // The original also copies a fourth component it never set; it is left alone here.
        colour->x = 0.2f;
        colour->y = 0.2f;
        colour->z = 0.2f;
        return colour;
    }

    const uint32_t* prelit = self->prelitColours;
    float edgeX[2];
    uint8_t edgeColour[2][3];
    for (int32_t i = 0; i < 2; i++) {
        const Vec4* low = &vertices[edges[i].low];
        const Vec4* high = &vertices[edges[i].high];
        float t = (float)(((double)point->z - low->z) / ((double)high->z - low->z));
        double rest = 1.0 - t;
        for (int32_t channel = 0; channel < 3; channel++) {
            edgeColour[i][channel] =
                BlendChannel(prelit[edges[i].low], prelit[edges[i].high], channel * 8, rest, t);
        }
        edgeX[i] = (float)(((double)high->x - low->x) * t + low->x);
    }

    float u = (float)(((double)point->x - edgeX[0]) / ((double)edgeX[1] - edgeX[0]));
    double rest = 1.0 - u;
    const double scale = 1.0 / 256.0;
    colour->x = (float)((edgeColour[1][0] * (double)u + edgeColour[0][0] * rest) * scale);
    colour->y = (float)((edgeColour[1][1] * (double)u + edgeColour[0][1] * rest) * scale);
    colour->z = (float)((edgeColour[1][2] * (double)u + edgeColour[0][2] * rest) * scale);
    colour->w = 1.0f;
    return colour;
}
