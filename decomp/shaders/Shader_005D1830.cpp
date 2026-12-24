// The effect wrapper (Shader): its constructor, which loads the compiled effect file, and the upload
// of the light arrays. Also the parameter lookup of the post-processing shader.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/PostProcess.h"
#include "mh2/classes/Shader.h"

// Byte offsets in the vtable of ID3DXEffect
enum {
    kEffect_GetParameterByName = 0x24,
    kEffect_SetVector = 0x88,
};

static const int kSeekSet = 0;
static const int kSeekEnd = 2;

extern "C" {
extern uint8_t vt_Shader_0066D294[];

// The lights of the current object, one component per vector and one light per vector element.
extern Vec4 g_LightPosX_0079C064;
extern Vec4 g_LightPosY_0079C074;
extern Vec4 g_LightPosZ_0079C084;
extern Vec4 g_LightColR_0079C094;
extern Vec4 g_LightColG_0079C0A4;
extern Vec4 g_LightColB_0079C0B4;
extern Vec4 g_LightOneOverRange_006DA258;
extern Vec4 g_LightSpecular_0079C0C4;

void* fopen(const char* path, const char* mode);
int fseek(void* file, long offset, int origin);
long ftell(void* file);
size_t fread(void* buffer, size_t size, size_t count, void* file);

void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x006081D0 al(ecx)
bool Shader_Create_006081D0(void* self);
}

// The handle of an effect parameter.
static void* FindParameter(void* effect, const char* name)
{
    return CallStd<void*>(VFUNC(effect, kEffect_GetParameterByName), effect, (void*)nullptr, name);
}

static void SetVector(Shader* self, void* parameter, const Vec4* value)
{
    CallStd<int32_t>(VFUNC(self->effect, kEffect_SetVector), self->effect, parameter, value);
}

// Creates the effect and looks up its own parameters.
// @fn 0x005D1830 al(ecx)
extern "C" bool PostProcess_CacheParameters_005D1830(PostProcess* self)
{
    Shader_Create_006081D0(self);
    self->hBackBufferTex = FindParameter(self->effect, "oBackBufferTex");
    self->hFrontBufferTex = FindParameter(self->effect, "oFrontBufferTex");
    self->hGammaTex = FindParameter(self->effect, "oGammaTex");
    self->hGamma = FindParameter(self->effect, "fGamma");
    self->hBlend = FindParameter(self->effect, "fBlend");
    self->hMotionBlurSample = FindParameter(self->effect, "fMotionBlurSamplePoint");
    self->hBrightPairSample = FindParameter(self->effect, "fBrightPairSamplePoint");
    self->hBaseColorSample = FindParameter(self->effect, "fBaseColorSamplePoint");
    self->hBrightColorSample = FindParameter(self->effect, "fBrightColorSamplePoint");
    return true;
}

// Hands the four lights to the effect, if the effect is a lit one.
// @fn 0x00607CD0 al(ecx)
extern "C" bool Shader_CommitLights_00607CD0(Shader* self)
{
    if (self->hLightPosX != nullptr) {
        SetVector(self, self->hLightPosX, &g_LightPosX_0079C064);
        SetVector(self, self->hLightPosY, &g_LightPosY_0079C074);
        SetVector(self, self->hLightPosZ, &g_LightPosZ_0079C084);
        SetVector(self, self->hLightColR, &g_LightColR_0079C094);
        SetVector(self, self->hLightColG, &g_LightColG_0079C0A4);
        SetVector(self, self->hLightColB, &g_LightColB_0079C0B4);
        SetVector(self, self->hLightOneOverRange, &g_LightOneOverRange_006DA258);
        SetVector(self, self->hLightSpecular, &g_LightSpecular_0079C0C4);
    }
    return true;
}

// Loads .\shaders\<name>.fxo into memory and creates the effect from it.
// Original bugs: the file is never closed, and when it cannot be opened `source`, `sourceSize` and
// `effect` stay uninitialised.
// @fn 0x00414B51 eax(ecx,s0)
extern "C" Shader* Shader_Shader_00414B51(Shader* self, const char* name)
{
    self->ambientAlpha = 1.0f;
    self->vtable = (void**)vt_Shader_0066D294;

    char path[1024] = ".\\shaders\\";
    char extension[] = ".fxo";
    // The directory is read from the buffer that is being written, as in the original.
    sprintf(path, "%s%s%s", path, name, extension);

    void* file = fopen(path, "rb");
    if (file != nullptr) {
        fseek(file, 0, kSeekEnd);
        self->sourceSize = (uint32_t)ftell(file);
        fseek(file, 0, kSeekSet);
        self->source = Mem_Alloc_00580ED0(self->sourceSize);
        fread(self->source, self->sourceSize, 1, file);
        self->effect = nullptr;
        Shader_Create_006081D0(self);
    }
    return self;
}
