// Debug text: 26 printf lines drawn over the game, plus a triangle counter, the deleting
// destructor of cDBG_Debug and the print-out of a camera key.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/CameraVecPair_t.h"
#include "mh2/classes/Geometry_t.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/Mesh_t.h"
#include "mh2/classes/cDBG_Debug.h"

static const int32_t kNumDebugLines = 26;
static const uint32_t kDebugLineSize = 0x200;
static const int32_t kDebugLineLife = 80;  // updates

extern "C" {
int vsprintf(char* out, const char* format, __builtin_va_list args);
// @abi 0x00580E30 eax()
Heap_t* GetHeap_00580E30();
// @abi 0x00580C30 eax(ecx,s0)
void* Heap_t_Alloc_00580C30(Heap_t* self, uint32_t size);
// @abi 0x00580D80 void(ecx,s0)
void Heap_t_Free_00580D80(Heap_t* self, void* memory);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x005C0BA0 eax(ecx)
void* Geometry_t_GetMeshData_005C0BA0(Geometry_t* self);
// @abi 0x0056ABA0 void(ecx)
void cDBG_Debug_Dtor_0056ABA0(cDBG_Debug* self);

extern int32_t g_DebugLineUsed_0075B38C[kNumDebugLines];
extern int32_t g_DebugLineLife_0075B3F4[kNumDebugLines];
extern int32_t g_DebugLineRightAligned_0075B45C[kNumDebugLines];
extern char* g_DebugLineText_0075B4C4[kNumDebugLines];
extern uint32_t g_TriangleCount_0075B930;
}

// Formats text into a debug line; the line's buffer is made at its first use.
// @fn 0x0053D7D0 void(s0,s1,s2,s3,s4)
extern "C" void DebugLines_SetV_0053D7D0(const char* format, __builtin_va_list* args, int32_t line, int32_t life,
                                         int32_t rightAligned)
{
    g_DebugLineUsed_0075B38C[line] = 1;
    g_DebugLineLife_0075B3F4[line] = life;
    g_DebugLineRightAligned_0075B45C[line] = rightAligned;
    if (!g_DebugLineText_0075B4C4[line])
        g_DebugLineText_0075B4C4[line] = (char*)Heap_t_Alloc_00580C30(GetHeap_00580E30(), kDebugLineSize);
    vsprintf(g_DebugLineText_0075B4C4[line], format, *args);
}

// Removes all debug lines and frees their buffers.
// @fn 0x0053D830 void()
extern "C" void DebugLines_Clear_0053D830()
{
    for (int32_t i = 0; i < kNumDebugLines; i++) {
        char* text = g_DebugLineText_0075B4C4[i];
        if (text)
            Heap_t_Free_00580D80(GetHeap_00580E30(), text);
        g_DebugLineUsed_0075B38C[i] = 0;
        g_DebugLineLife_0075B3F4[i] = 0;
        g_DebugLineRightAligned_0075B45C[i] = 0;
        g_DebugLineText_0075B4C4[i] = nullptr;
    }
}

// Ages all debug lines by one update and removes the expired ones.
// @fn 0x0053D880 void()
extern "C" void DebugLines_Update_0053D880()
{
    for (int32_t i = 0; i < kNumDebugLines; i++) {
        g_DebugLineLife_0075B3F4[i]--;
        if (g_DebugLineLife_0075B3F4[i] > 0)
            continue;
        char* text = g_DebugLineText_0075B4C4[i];
        if (text)
            Heap_t_Free_00580D80(GetHeap_00580E30(), text);
        g_DebugLineUsed_0075B38C[i] = 0;
        g_DebugLineLife_0075B3F4[i] = 0;
        g_DebugLineRightAligned_0075B45C[i] = 0;
        g_DebugLineText_0075B4C4[i] = nullptr;
    }
}

// printf to a debug line (0 to 24). Line 0 of the 26 is never used from here.
// @fn 0x0053D8D0 void(s0,s1)
extern "C" void DebugLines_Print_0053D8D0(uint32_t line, const char* format, ...)
{
    if (line >= (uint32_t)(kNumDebugLines - 1))
        return;
    __builtin_va_list args;
    __builtin_va_start(args, format);
    DebugLines_SetV_0053D7D0(format, &args, (int32_t)line + 1, kDebugLineLife, 0);
    __builtin_va_end(args);
}

// Callback for Clump_t_ForAllAtomics: adds the atomic's triangles to the count. A mesh without
// indices has three vertices per triangle.
// @fn 0x0053E470 eax(s0)
extern "C" Atomic_t* CountAtomicTrianglesCB_0053E470(Atomic_t* atomic)
{
    const Mesh_t* mesh = (const Mesh_t*)Geometry_t_GetMeshData_005C0BA0(atomic->geometry);
    uint32_t numIndices = (uint32_t)mesh->numIndices;
    if (numIndices > 0)
        g_TriangleCount_0075B930 += numIndices / 3;
    else
        g_TriangleCount_0075B930 += (uint32_t)mesh->numVertices / 3;
    return atomic;
}

// @fn 0x0056ABB0 eax(ecx,s0:b)
extern "C" cDBG_Debug* cDBG_Debug_ScalarDeletingDtor_0056ABB0(cDBG_Debug* self, uint8_t flags)
{
    cDBG_Debug_Dtor_0056ABA0(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// Shows the values of a camera key on debug lines 10 to 14: duration, position, look-at point,
// roll and THR (?).
// @fn 0x005B7270 void(ecx)
extern "C" void PrintCameraKey_005B7270(CameraVecPair_t* key)
{
    DebugLines_Print_0053D8D0(10, "DUR %3.2f", key->duration);
    DebugLines_Print_0053D8D0(11, "POS %3.2f %3.2f %3.2f", key->offset[0], key->offset[1], key->offset[2]);
    DebugLines_Print_0053D8D0(12, "LOK %3.2f %3.2f %3.2f", key->lookAt[0], key->lookAt[1], key->lookAt[2]);
    DebugLines_Print_0053D8D0(13, "ROL %3.2f", AT(float, key, 0x2C));
    DebugLines_Print_0053D8D0(14, "THR %3.2f", AT(float, key, 0x24));
}
