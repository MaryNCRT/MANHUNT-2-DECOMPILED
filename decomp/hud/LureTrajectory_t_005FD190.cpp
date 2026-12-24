// HUD: draws the curve shown while the player aims a lure or another throwable.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/ImVertex_t.h"
#include "mh2/classes/LureTrajectory_t.h"
#include "mh2/classes/Texture_t.h"

enum {
    kState_TextureAddress = 2,
    kState_DepthTest = 6,
    kState_DepthWrite = 8,
    kState_AlphaBlend = 12,
    kState_Fog = 21,
    kState_CullMode = 41,
};

enum { kCull_None = 1, kCull_Clockwise = 2 };

enum {
    kNumLureVertices = 36,   // two for each of the 18 points of the curve
    kNumLureTriangles = 17,
};

// A vertex as the ribbon keeps it; the renderer wants the fields in another order.
struct LureVertex {
    float u;
    float v;
    uint32_t colour;
    Vec3 position;
};

extern "C" {

extern Texture_t* g_LureCurveTexture_007970A0;

// @abi 0x004F8A20 eax(ecx)
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
// @abi 0x007CD380 eax(ecx)
int32_t CPedBodyAnim_t_IsWallCrouchAnim_007CD380(CPedBodyAnim_t* self);
// @abi 0x00402B00 eax(ecx)
int32_t CPedBodyAnim_t_IsInWallState_00402B00(CPedBodyAnim_t* self);
// @abi 0x0060BFC0 void(s0,s1)
void SetRenderState_0060BFC0(int32_t state, word_t value);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* source);
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x00609AF0 void(s0,s1,s2)
void CIm_t_BeginTriangles3D_00609AF0(void* texture, const Matrix* matrix, word_t a3);
// @abi 0x00608DB0 void(s0)
void CIm_t_AddVertices3D_00608DB0(const ImVertex_t* vertices);
// @abi 0x00608AD0 void()
void CIm_t_Flush3D_00608AD0();

}

// Draws the throwing curve while the player aims with a throwable in hand, away from walls.
// Returns whether it got as far as setting up the drawing.
// The 17 triangles are taken from vertices i, i+1, i+2, so they cover only the first 19 of the
// 36 vertices: the original stops halfway along the ribbon.
// @fn 0x005FD190 al(ecx)
extern "C" bool LureTrajectory_t_Render_005FD190(LureTrajectory_t* self)
{
    if (self->player == nullptr || CPed_IsHoldingThrowable_004F8A20((CPed*)self->player) == 0) {
        return false;
    }
    CPed* player = (CPed*)self->player;
    if (AT(int32_t, player, 0x544) == 0) {  // the aim input
        return false;
    }
    CPedBodyAnim_t* bodyAnim = player->m_pBodyAnim;
    if ((uint8_t)CPedBodyAnim_t_IsWallCrouchAnim_007CD380(bodyAnim) != 0
        || CPedBodyAnim_t_IsInWallState_00402B00(bodyAnim) != 0) {
        return false;
    }

    SetRenderState_0060BFC0(kState_AlphaBlend, 1);
    SetRenderState_0060BFC0(kState_CullMode, kCull_None);
    SetRenderState_0060BFC0(kState_DepthWrite, 0);
    SetRenderState_0060BFC0(kState_DepthTest, 1);
    SetRenderState_0060BFC0(kState_Fog, 0);

    Matrix matrix;
    Matrix_t_operatorAssign_004ADEE0(&matrix, &self->matrix);

    if (self->showCurve != 0) {
        const LureVertex* ribbon = (const LureVertex*)self->ribbonVertices;
        ImVertex_t vertices[kNumLureVertices];
        for (int32_t i = 0; i < kNumLureVertices; i++) {
            vertices[i].position = ribbon[i].position;
            vertices[i].colour = ribbon[i].colour;
            vertices[i].u = ribbon[i].u;
            vertices[i].v = ribbon[i].v;
        }

        if (g_LureCurveTexture_007970A0 != nullptr) {
            NullStub_004E1150();  // an empty method of the texture
        }
        SetRenderState_0060BFC0(kState_TextureAddress, 1);
        CIm_t_BeginTriangles3D_00609AF0(g_LureCurveTexture_007970A0, &matrix, 2);
        for (int32_t i = 0; i < kNumLureTriangles; i++) {
            CIm_t_AddVertices3D_00608DB0(&vertices[i]);
        }
        CIm_t_Flush3D_00608AD0();
    }

    SetRenderState_0060BFC0(kState_TextureAddress, 1);
    SetRenderState_0060BFC0(kState_DepthWrite, 1);
    SetRenderState_0060BFC0(kState_CullMode, kCull_Clockwise);
    return true;
}
