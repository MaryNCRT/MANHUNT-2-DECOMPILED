// The effect wrapper (Shader): setting the parameters of a loaded ID3DXEffect, and the shader
// manager, which owns one Shader per kind and tracks which one is drawing.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/Shader.h"
#include "mh2/classes/ShaderManager_t.h"

static const int32_t kNumShaders = 14;
static const int32_t kNoShader = 14;
static const uint32_t kMaxBones = 64;
static const uint32_t kBoneBytes = 0x30;  // a bone is a 4x3 matrix in the shader

// Byte offsets in the vtable of ID3DXEffect
enum {
    kEffect_SetVector = 0x88,
    kEffect_SetMatrix = 0x98,
    kEffect_SetMatrixArray = 0xA0,
    kEffect_SetRawValue = 0x138,
};

// Byte offsets in the vtable of Shader
enum {
    kShader_Create = 0x04,
    kShader_OnLostDevice = 0x08,
    kShader_Begin = 0x20,
    kShader_End = 0x24,
    kShader_SelectTechnique = 0x28,
};

extern "C" {
extern uint8_t vt_Shader_0066D294[];

extern Shader* g_CachedTechniqueShader_0079C05C;
extern word_t g_CachedTechnique_0079C060;
extern Matrix g_BoneMatrices_0079C0D8[kMaxBones];
extern uint32_t g_BoneMatricesGuard_0079D0D8;
extern ShaderManager_t g_ShaderManager_0079E538;
extern uint32_t g_ShaderManagerGuard_0079E584;

void Mem_Free_00580EF0(void* memory);
// @abi 0x00607980 al(ecx)
bool Shader_Release_00607980(Shader* self);
void MatrixTranspose_0060BEE0(const Matrix* source, Matrix* dest);
void MatrixCopy_0060BF50(const Matrix* source, Matrix* dest);
void* ShaderManager_t_ShaderManager_t_0060D7C0(ShaderManager_t* self);

Matrix* imp_D3DXMatrixInverse(Matrix* out, float* determinant, const Matrix* in);
Matrix* imp_D3DXMatrixTranspose(Matrix* out, const Matrix* in);

void ShaderManager_t_EndCurrent_0060D4F0(ShaderManager_t* self);
Shader* ShaderManager_t_SetShader_0060D520(ShaderManager_t* self, int32_t index, int32_t skinned);
void StaticDtorShaderManager_00637420();
}

// Sets a four-float parameter of the effect; true when that worked.
static bool SetVector(Shader* self, void* parameter, const Vec4* value)
{
    return CallStd<int32_t>(VFUNC(self->effect, kEffect_SetVector), self->effect, parameter, value) == 0;
}

// Sets a matrix parameter of the effect; true when that worked.
static bool SetMatrix(Shader* self, void* parameter, const Matrix* value)
{
    return CallStd<int32_t>(VFUNC(self->effect, kEffect_SetMatrix), self->effect, parameter, value) == 0;
}

// Selects technique 0, in its plain or skinned version.
// @fn 0x00607A00 al(ecx,s0)
extern "C" bool Shader_SelectDefaultTechnique_00607A00(Shader* self, int32_t skinned)
{
    CallThis<void>(VFUNC(self, kShader_SelectTechnique), self, 0, skinned);
    return true;
}

// Sets the world matrix and its inverse transpose (for normals).
// @fn 0x00607A30 eax(ecx,s0)
extern "C" int32_t Shader_SetWorldMatrix_00607A30(Shader* self, const Matrix* matrix)
{
    Matrix world;
    Matrix inverseTranspose;

    MatrixCopy_0060BF50(matrix, &world);
    imp_D3DXMatrixInverse(&inverseTranspose, nullptr, &world);
    imp_D3DXMatrixTranspose(&inverseTranspose, &inverseTranspose);
    return SetMatrix(self, self->hWorld, &world) && SetMatrix(self, self->hWorldInverseTranspose, &inverseTranspose);
}

// @fn 0x00607AC0 eax(ecx,s0)
extern "C" int32_t Shader_SetWorldViewProjection_00607AC0(Shader* self, const Matrix* matrix)
{
    return SetMatrix(self, self->hWorldViewProjection, matrix);
}

// Sets all bone matrices, through a static buffer. The count is not checked against its size.
// @fn 0x00607AF0 al(ecx,s0,s1)
extern "C" bool Shader_SetBoneMatrices_00607AF0(Shader* self, const Matrix* bones, uint32_t count)
{
    // The buffer is a function-local static whose constructor does nothing.
    if ((g_BoneMatricesGuard_0079D0D8 & 1) == 0) {
        g_BoneMatricesGuard_0079D0D8 |= 1;
    }
    for (uint32_t i = 0; i < count; i++) {
        MatrixCopy_0060BF50(&bones[i], &g_BoneMatrices_0079C0D8[i]);
    }
    CallStd<int32_t>(VFUNC(self->effect, kEffect_SetMatrixArray), self->effect, self->hBoneMatrices,
                     &g_BoneMatrices_0079C0D8[0], count);
    return true;
}

// @fn 0x00607B60 eax(ecx,s0,s1)
extern "C" int32_t Shader_SetViewMatrices_00607B60(Shader* self, const Matrix* view, const Matrix* inverseView)
{
    return SetMatrix(self, self->hView, view) && SetMatrix(self, self->hInverseView, inverseView);
}

// Sets one bone of the bone array, transposed so that its first three rows are the 4x3 part.
// @fn 0x00607BB0 eax(ecx,s0,s1)
extern "C" int32_t Shader_SetBoneMatrix_00607BB0(Shader* self, const Matrix* matrix, uint32_t bone)
{
    Matrix transposed;

    MatrixTranspose_0060BEE0(matrix, &transposed);
    return CallStd<int32_t>(VFUNC(self->effect, kEffect_SetRawValue), self->effect, self->hBoneMatrices, &transposed,
                            bone * kBoneBytes, kBoneBytes) == 0;
}

// Sets the ambient light and remembers its alpha.
// @fn 0x00607C10 eax(ecx,s0)
extern "C" int32_t Shader_SetLightAmbient_00607C10(Shader* self, const Vec4* colour)
{
    self->ambientAlpha = colour->w;
    return SetVector(self, self->hLightAmbient, colour);
}

// @fn 0x00607DA0 eax(ecx,s0,s1,s2)
extern "C" int32_t Shader_SetFogAttributes_00607DA0(Shader* self, float x, float y, float z)
{
    Vec4 attributes;  // the original leaves w unset too

    attributes.x = x;
    attributes.y = y;
    attributes.z = z;
    return SetVector(self, self->hFogAttributes, &attributes);
}

// Sets the fog colour from bytes: the lowest is x, the next y, then z. The top byte is ignored.
// @fn 0x00607DE0 eax(ecx,s0)
extern "C" int32_t Shader_SetFogColour_00607DE0(Shader* self, uint32_t colour)
{
    Vec4 value;

    value.x = (float)((colour & 0xFF) / 255.0);
    value.y = (float)(((colour >> 8) & 0xFF) / 255.0);
    value.z = (float)(((colour >> 16) & 0xFF) / 255.0);
    value.w = 1.0f;
    return SetVector(self, self->hFogColour, &value);
}

// @fn 0x00607E60 eax(ecx,s0,s1,s2)
extern "C" int32_t Shader_SetDiffuseTransform_00607E60(Shader* self, float x, float y, float z)
{
    Vec4 transform = {x, y, z, 0.0f};

    return SetVector(self, self->hDiffuseTransform, &transform);
}

// Sets the alpha test values, given as four numbers from 0 to 255.
// @fn 0x00607EB0 eax(ecx,s0)
extern "C" int32_t Shader_SetAlphaTest_00607EB0(Shader* self, const uint32_t* values)
{
    Vec4 scaled;

    scaled.x = (float)(values[0] / 255.0);
    scaled.y = (float)(values[1] / 255.0);
    scaled.z = (float)(values[2] / 255.0);
    scaled.w = (float)(values[3] / 255.0);
    return SetVector(self, self->hAlphaTest, &scaled);
}

// @fn 0x00607F40 eax(ecx,s0,s1)
extern "C" int32_t Shader_SetTexCoordOffset_00607F40(Shader* self, float u, float v)
{
    Vec4 offset = {u, v, 0.0f, 0.0f};

    return SetVector(self, self->hTexCoordOffset, &offset);
}

// Destructor: releases the effect, frees its source and forgets it in the technique cache.
// @fn 0x00608190 void(ecx)
extern "C" void Shader_Destruct_00608190(Shader* self)
{
    self->vtable = (void**)vt_Shader_0066D294;
    Shader_Release_00607980(self);
    if (self->source != nullptr) {
        Mem_Free_00580EF0(self->source);
    }
    if (g_CachedTechniqueShader_0079C05C == self) {
        g_CachedTechniqueShader_0079C05C = nullptr;
        g_CachedTechnique_0079C060 = 0;
    }
}

// @fn 0x00608660 eax(ecx,s0:b)
extern "C" Shader* Shader_ScalarDeletingDtor_00608660(Shader* self, uint8_t flags)
{
    Shader_Destruct_00608190(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Creates every shader's effect. Always returns false.
// @fn 0x0060D490 al(ecx)
extern "C" bool ShaderManager_t_CreateAll_0060D490(ShaderManager_t* self)
{
    for (int32_t i = 0; i < kNumShaders; i++) {
        if (self->shaders[i] != nullptr) {
            CallThis<void>(VFUNC(self->shaders[i], kShader_Create), self->shaders[i]);
        }
    }
    return false;
}

// Tells every shader that the device is lost. Always returns false.
// @fn 0x0060D4C0 al(ecx)
extern "C" bool ShaderManager_t_OnLostDevice_0060D4C0(ShaderManager_t* self)
{
    for (int32_t i = 0; i < kNumShaders; i++) {
        if (self->shaders[i] != nullptr) {
            CallThis<void>(VFUNC(self->shaders[i], kShader_OnLostDevice), self->shaders[i]);
        }
    }
    return false;
}

// Ends the shader in use, if any; afterwards none is current.
// @fn 0x0060D4F0 void(ecx)
extern "C" void ShaderManager_t_EndCurrent_0060D4F0(ShaderManager_t* self)
{
    if (self->current != nullptr) {
        CallThis<void>(VFUNC(self->current, kShader_End), self->current);
    }
    self->current = nullptr;
    self->currentIndex = kNoShader;
}

// Switches to a shader (or to the override, when one is set) and begins it. Returns the shader
// in use. The new index is not stored, and EndCurrent resets currentIndex to "none", so asking
// for the shader already in use ends and restarts it.
// @fn 0x0060D520 eax(ecx,s0,s1)
extern "C" Shader* ShaderManager_t_SetShader_0060D520(ShaderManager_t* self, int32_t index, int32_t skinned)
{
    if (self->currentIndex != index) {
        if (self->current != nullptr) {
            ShaderManager_t_EndCurrent_0060D4F0(self);
        }
        if (self->overrideId != kNoShader) {
            index = self->overrideId;
        }
        Shader* shader = self->shaders[index];
        self->current = shader;
        CallThis<void>(VFUNC(shader, kShader_Begin), shader, skinned);
    }
    return self->current;
}

// Makes one shader replace all others until this is called with 14 (none). Returns that shader.
// @fn 0x0060D560 eax(ecx,s0)
extern "C" Shader* ShaderManager_t_SetOverrideShader_0060D560(ShaderManager_t* self, int32_t index)
{
    Shader* previous = self->override;
    if (previous != nullptr) {
        self->overrideId = kNoShader;
        CallThis<void>(VFUNC(previous, kShader_End), previous);
        self->override = nullptr;
    }
    if (index == kNoShader) {
        return nullptr;
    }
    self->overrideId = index;
    self->override = ShaderManager_t_SetShader_0060D520(self, index, 0);
    return self->override;
}

// The one shader manager, constructed on first use.
// @fn 0x0060D7D0 eax()
extern "C" ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0()
{
    if ((g_ShaderManagerGuard_0079E584 & 1) == 0) {
        g_ShaderManagerGuard_0079E584 |= 1;
        ShaderManager_t_ShaderManager_t_0060D7C0(&g_ShaderManager_0079E538);
        atexit(StaticDtorShaderManager_00637420);
    }
    return &g_ShaderManager_0079E538;
}

// Ends the current shader when the program exits.
// @fn 0x00637420 void()
extern "C" void StaticDtorShaderManager_00637420()
{
    ShaderManager_t_EndCurrent_0060D4F0(&g_ShaderManager_0079E538);
}
