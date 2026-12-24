// Drawing light cones: the visible beam of a searchlight or torch, and the glow at its source.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LightCone_t.h"

// Render states, as SetRenderState numbers them.
enum {
    STATE_DEPTH_TEST = 6,
    STATE_DEPTH_WRITE = 8,
    STATE_SOURCE_BLEND = 10,
    STATE_DEST_BLEND = 11,
    STATE_ALPHA_BLEND = 12,
    STATE_ALPHA_TEST = 14,
    STATE_FOG = 21,
    STATE_LIGHTING = 31,
    STATE_STENCIL = 34,
    STATE_STENCIL_FAIL = 35,
    STATE_STENCIL_DEPTH_FAIL = 36,
    STATE_STENCIL_PASS = 37,
    STATE_STENCIL_FUNCTION = 38,
    STATE_STENCIL_REFERENCE = 39,
    STATE_STENCIL_WRITE_MASK = 40,
    STATE_CULL_MODE = 41,
};

// Their values are Direct3D's.
enum { BLEND_ONE = 2, BLEND_SOURCE_ALPHA = 5 };
enum { CULL_NONE = 1, CULL_CLOCKWISE = 2, CULL_COUNTERCLOCKWISE = 3 };
enum { COMPARE_EQUAL = 3, COMPARE_GREATER_EQUAL = 7, COMPARE_ALWAYS = 8 };
enum { STENCIL_KEEP = 1, STENCIL_ZERO = 2, STENCIL_REPLACE = 3, STENCIL_INCREMENT = 4 };

enum { NUM_CONE_SHELLS = 8, NUM_CONE_TRIANGLES = 128 };

const double DEGREES_PER_HALF_TURN = 180.0;
const double HALF_TURN = 3.1415927410125732;  // pi as a float

// One corner of a light cone triangle.
struct ConeVertex {
    float x, y, z;
    uint32_t colour;
    float u, v;
};
MH2_SIZE(ConeVertex, 0x18);

// The triangles of one cone.
struct ConeMesh {
    ConeVertex vertices[NUM_CONE_TRIANGLES * 3];
    bool cameraInside;
    uint8_t unk_2401[3];
};
MH2_SIZE(ConeMesh, 0x2404);

extern "C" {
extern Camera_t* g_Camera_00789488;
extern void* g_DebrisCoronaTexture_0075C068;

// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0041D879 void(s0,s1)
void SetWorldMatrix_0041D879(const Matrix* matrix, uint32_t index);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);

// @abi 0x00609580 void(s0)
void PushRenderState_00609580(word_t state);
// @abi 0x006095E0 void()
void PopAllRenderStates_006095E0();
// @abi 0x0060BFC0 eax(s0,s1)
int32_t SetRenderState_0060BFC0(uint32_t state, word_t value);
// @abi 0x00609480 eax(s0,s1)
word_t SetBlendFunc_00609480(word_t source, word_t dest);
// @abi 0x0060CEA0 void()
void Begin2DMode_0060CEA0();
// @abi 0x0060CEB0 eax()
word_t End2DMode_0060CEB0();

// @abi 0x005F9E70 al(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8)
bool LightCone_t_BuildVertices_005F9E70(ConeMesh* mesh, const Vec4* position, const Vec4* end, const Vec4* endNormal,
                                        float radius, float red, float green, float blue, float alpha,
                                        float intensity);
// @abi 0x005F9830 void(s0,s1,s2:b,s3)
void LightCone_t_RenderTriangles_005F9830(const ConeVertex* vertices, int32_t numTriangles, bool useGrey,
                                          int32_t grey);
// @abi 0x005E9610 void(s0,s1,s2,s3,s4)
void CCoronas_t_RenderSingle_005E9610(const Vec4* position, const uint8_t* colour, float size, void* texture,
                                      Camera_t* camera);
}

static bool IsNearlyZero(const Vec4& v)
{
    const float epsilon = 1e-05f;
    return fabs(v.x) <= epsilon && fabs(v.y) <= epsilon && fabs(v.z) <= epsilon;
}

static void NormaliseUnlessZero(Vec4* v)
{
    if (!IsNearlyZero(*v)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

static uint8_t ToColourByte(float channel)
{
    return (uint8_t)(int32_t)(channel * 255.0);
}

// Draws the beam as eight cones inside each other, each a little wider than the last. The stencil
// buffer keeps their overlapping sides from adding up. If the camera is in front of the light, a
// corona is drawn near the source, larger the more directly the light points at the camera.
// @fn 0x005FAFA0 void(ecx)
extern "C" void LightCone_t_Render_005FAFA0(LightCone_t* self)
{
    const Vec4* position = (const Vec4*)self->position;
    const Vec4* direction = (const Vec4*)self->direction;
    const Vec4* endNormal = &AT(Vec4, self, 0x24);
    const float* colour = &AT(float, self, 0x64);

    Matrix world = {};
    world.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&world);
    SetWorldMatrix_0041D879(&world, 0);

    PushRenderState_00609580(STATE_CULL_MODE);
    PushRenderState_00609580(STATE_DEPTH_TEST);
    PushRenderState_00609580(STATE_DEPTH_WRITE);
    PushRenderState_00609580(STATE_ALPHA_TEST);
    PushRenderState_00609580(STATE_ALPHA_BLEND);
    PushRenderState_00609580(STATE_SOURCE_BLEND);
    PushRenderState_00609580(STATE_DEST_BLEND);
    PushRenderState_00609580(STATE_FOG);
    PushRenderState_00609580(STATE_LIGHTING);

    SetRenderState_0060BFC0(STATE_ALPHA_BLEND, 1);
    SetRenderState_0060BFC0(STATE_SOURCE_BLEND, BLEND_SOURCE_ALPHA);
    SetRenderState_0060BFC0(STATE_DEST_BLEND, BLEND_ONE);
    SetRenderState_0060BFC0(STATE_FOG, 0);
    SetRenderState_0060BFC0(STATE_LIGHTING, 0);
    SetRenderState_0060BFC0(STATE_DEPTH_TEST, 1);
    SetRenderState_0060BFC0(STATE_DEPTH_WRITE, 0);
    SetRenderState_0060BFC0(STATE_ALPHA_TEST, 0);
    SetRenderState_0060BFC0(STATE_CULL_MODE, CULL_CLOCKWISE);
    SetRenderState_0060BFC0(STATE_STENCIL, 1);
    SetRenderState_0060BFC0(STATE_STENCIL_FUNCTION, COMPARE_ALWAYS);
    SetRenderState_0060BFC0(STATE_STENCIL_WRITE_MASK, 0xFFFFFFFF);
    SetRenderState_0060BFC0(STATE_STENCIL_REFERENCE, 1);
    SetRenderState_0060BFC0(STATE_STENCIL_PASS, STENCIL_KEEP);
    SetRenderState_0060BFC0(STATE_STENCIL_FAIL, STENCIL_KEEP);
    SetRenderState_0060BFC0(STATE_STENCIL_DEPTH_FAIL, STENCIL_REPLACE);

    float length = Vec3_Length_0060DA40(direction);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, direction, position);

    // Not cleared: a cone that BuildVertices gives up on is drawn with whatever is on the stack (72 KB).
    ConeMesh shells[NUM_CONE_SHELLS];
    float widening = 1.0f;
    for (int32_t i = 0; i < NUM_CONE_SHELLS; i++) {
        float halfAngle = (float)((double)widening * self->angle * 0.5 * HALF_TURN / DEGREES_PER_HALF_TURN);
        float slope = (float)tan(halfAngle);
        float radius = (float)((double)slope * length);
        LightCone_t_BuildVertices_005F9E70(&shells[i], position, &end, endNormal, radius, colour[0], colour[1], colour[2],
                                           colour[3], AT(float, self, 0x74));
        widening = (float)(widening + 0.025000005960464478);
    }

    SetRenderState_0060BFC0(STATE_STENCIL_REFERENCE, 1);
    for (int32_t i = 0; i < NUM_CONE_SHELLS; i++) {
        const ConeMesh* shell = &shells[i];

        // Mark the pixels where the scene hides this side of the cone.
        SetRenderState_0060BFC0(STATE_DEPTH_TEST, 1);
        SetRenderState_0060BFC0(STATE_CULL_MODE, CULL_CLOCKWISE);
        SetRenderState_0060BFC0(STATE_STENCIL_FUNCTION, COMPARE_GREATER_EQUAL);
        SetRenderState_0060BFC0(STATE_STENCIL_PASS, STENCIL_KEEP);
        SetRenderState_0060BFC0(STATE_STENCIL_FAIL, STENCIL_KEEP);
        SetRenderState_0060BFC0(STATE_STENCIL_DEPTH_FAIL, STENCIL_REPLACE);
        LightCone_t_RenderTriangles_005F9830(shell->vertices, NUM_CONE_TRIANGLES, true, 0);

        // Add a grey to the marked pixels, darker for the wider cones: 40, 35, ... 5.
        SetRenderState_0060BFC0(STATE_DEPTH_TEST, 1);
        SetRenderState_0060BFC0(STATE_CULL_MODE, CULL_COUNTERCLOCKWISE);
        SetBlendFunc_00609480(BLEND_ONE, BLEND_ONE);
        SetRenderState_0060BFC0(STATE_STENCIL_FUNCTION, COMPARE_EQUAL);
        SetRenderState_0060BFC0(STATE_STENCIL_PASS, STENCIL_INCREMENT);
        SetRenderState_0060BFC0(STATE_STENCIL_FAIL, STENCIL_KEEP);
        SetRenderState_0060BFC0(STATE_STENCIL_DEPTH_FAIL, STENCIL_ZERO);
        if (shell->cameraInside) {
            SetRenderState_0060BFC0(STATE_CULL_MODE, CULL_NONE);
            SetRenderState_0060BFC0(STATE_DEPTH_TEST, 0);
        } else {
            SetRenderState_0060BFC0(STATE_CULL_MODE, CULL_COUNTERCLOCKWISE);
            SetRenderState_0060BFC0(STATE_DEPTH_TEST, 1);
        }
        int32_t grey = (NUM_CONE_SHELLS - i) * 40 / NUM_CONE_SHELLS;
        LightCone_t_RenderTriangles_005F9830(shell->vertices, NUM_CONE_TRIANGLES, true, grey);
    }

    // Clear the stencil marks again with the widest cone, drawn black.
    SetRenderState_0060BFC0(STATE_DEPTH_TEST, 1);
    SetRenderState_0060BFC0(STATE_CULL_MODE, CULL_NONE);
    SetRenderState_0060BFC0(STATE_STENCIL_FUNCTION, COMPARE_ALWAYS);
    SetRenderState_0060BFC0(STATE_STENCIL_PASS, STENCIL_ZERO);
    SetRenderState_0060BFC0(STATE_STENCIL_FAIL, STENCIL_ZERO);
    SetRenderState_0060BFC0(STATE_STENCIL_DEPTH_FAIL, STENCIL_ZERO);
    LightCone_t_RenderTriangles_005F9830(shells[NUM_CONE_SHELLS - 1].vertices, NUM_CONE_TRIANGLES, true, 0);

    // The narrowest cone in the light's own colour.
    SetBlendFunc_00609480(BLEND_SOURCE_ALPHA, BLEND_ONE);
    SetRenderState_0060BFC0(STATE_STENCIL, 0);
    SetRenderState_0060BFC0(STATE_CULL_MODE, CULL_NONE);
    SetRenderState_0060BFC0(STATE_DEPTH_TEST, 1);
    LightCone_t_RenderTriangles_005F9830(shells[0].vertices, NUM_CONE_TRIANGLES, false, 0);
    PopAllRenderStates_006095E0();

    Camera_t* camera = g_Camera_00789488;
    Vec4 cameraPosition = *(const Vec4*)((const Frame_t*)camera->frame)->local.m[3];
    Vec4 toCamera = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toCamera, &cameraPosition, position);
    NormaliseUnlessZero(&toCamera);
    Vec4 axis = *direction;
    NormaliseUnlessZero(&axis);

    float facing = Vec3_Dot_0060D8E0(&axis, &toCamera);
    if (!(facing > 0.0f)) {
        return;
    }

    float smallest = AT(float, self, 0x78);
    float largest = AT(float, self, 0x7C);
    float size = (float)(((double)largest - smallest) * facing + smallest);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &axis, 0.3f);
    Vec4 glowPosition = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&glowPosition, position, &offset);

    void* texture = g_DebrisCoronaTexture_0075C068;
    uint8_t glowColour[4];
    for (int32_t i = 0; i < 4; i++) {
        glowColour[i] = ToColourByte(colour[i]);
    }
    Begin2DMode_0060CEA0();
    CCoronas_t_RenderSingle_005E9610(&glowPosition, glowColour, size, texture, camera);
    End2DMode_0060CEB0();
}
