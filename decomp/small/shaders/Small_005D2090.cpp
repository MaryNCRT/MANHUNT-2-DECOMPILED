// Small straight-line functions of the shaders code: getters, setters, wrappers.
// Written by tools/autooracle/lift.py from the machine code.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/Unlit_SingleTexture.h"

extern "C" {
void Shader_Shader_00414B51(void*, word_t);
extern uint8_t g_0066C174[];
extern uint8_t vt_Unlit_SingleTexture_0066C18C[];
extern uint8_t g_CachedTechniqueShader_0079C05C[];
extern uint8_t g_CachedTechnique_0079C060[];
}
// @abi 0x00414B51 eax(ecx,s0)

// @fn 0x005D2090 eax(ecx)
extern "C" void* Unlit_SingleTexture_Construct_005D2090(Unlit_SingleTexture* self)
{
    Shader_Shader_00414B51(self, (word_t)g_0066C174);
    self->vtable = (void**)vt_Unlit_SingleTexture_0066C18C;
    self->texture = nullptr;
    return self;
}

// @fn 0x00607A20 eax()
extern "C" word_t Shader_ResetTechniqueCache_00607A20()
{
    AT(word_t, g_CachedTechniqueShader_0079C05C, 0) = 0;
    AT(word_t, g_CachedTechnique_0079C060, 0) = 0;
    return 1;
}
