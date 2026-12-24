// Container code the compiler generated from the C++ library: std::vector's insertion of several
// equal elements for seven element types, and insert/erase of a node in the red-black tree behind
// the entity parameter map of CInstanceData_t.
//
// The original's exception frames only clean up after a throwing copy or allocation; that part is
// not written out. The unused container arguments belong to the library's checked iterators.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/CutsceneCamKey_t.h"
#include "mh2/classes/KeyFrame_t.h"
#include "mh2/classes/String_t.h"

// ---- Types ------------------------------------------------------------------------------------

// MSVC 2005 std::vector.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

// A path of the path search: a vector of words.
typedef StdVector<word_t> Path;
MH2_SIZE(Path, 0x10);

// MSVC 2005 std::string.
struct StdString {
    uint32_t allocator;
    union Text {
        char inPlace[16];
        char* heap;  // used when capacity is 16 or more
    } text;
    uint32_t length;
    uint32_t capacity;
};
MH2_OFFSET(StdString, text, 0x4);
MH2_OFFSET(StdString, length, 0x14);
MH2_OFFSET(StdString, capacity, 0x18);
MH2_SIZE(StdString, 0x1C);

struct StdException {
    void* vtable;
    const char* what;
    int32_t ownsWhat;
};
MH2_SIZE(StdException, 0xC);

struct StdLogicError {
    StdException base;
    StdString message;
};
MH2_OFFSET(StdLogicError, message, 0xC);
MH2_SIZE(StdLogicError, 0x28);

// What the parameter map stores: std::pair of a name hash and a typed value.
struct InstanceParameter {
    uint32_t nameHash;
    int32_t type;
    word_t value;
};
MH2_SIZE(InstanceParameter, 0xC);

// Node of the parameter map. The head node is the nil of the tree: its parent is the root, its
// left and right are the first and the last node.
struct InstanceMapNode {
    InstanceMapNode* left;
    InstanceMapNode* parent;
    InstanceMapNode* right;
    InstanceParameter parameter;
    uint8_t color;
    bool isNil;
};
MH2_OFFSET(InstanceMapNode, parameter, 0xC);
MH2_OFFSET(InstanceMapNode, color, 0x18);
MH2_OFFSET(InstanceMapNode, isNil, 0x19);
MH2_SIZE(InstanceMapNode, 0x1C);

struct InstanceMap {
    void* container;  // iterator debugging word, not used here
    InstanceMapNode* head;
    uint32_t size;
};
MH2_SIZE(InstanceMap, 0xC);

struct InstanceMapIterator {
    InstanceMap* container;
    InstanceMapNode* node;
};
MH2_SIZE(InstanceMapIterator, 0x8);

enum : uint8_t { kNodeRed = 0, kNodeBlack = 1 };

enum : uint32_t {
    kStringInPlace = 16,         // a std::string with a smaller capacity keeps its text in place
    kStringToEnd = 0xFFFFFFFFu,  // std::string::npos
    kMaxMapSize = 0x15555554     // a map of this size takes no more nodes
};

// ---- Other functions and data -------------------------------------------------------------------

extern "C" {
extern uint8_t vt_std_logic_error_0063BC74[];
extern uint8_t vt_std_length_error_0063BD08[];
extern uint8_t vt_std_out_of_range_00667A44[];
extern uint8_t g_ThrowInfoLengthError_006813C0[];
extern uint8_t g_ThrowInfoOutOfRange_006821E0[];

// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x004195E0 void()
void vector__Xlen_004195E0();
// @abi 0x007AA460 eax(ecx,s0,s1)
StdString* string_assign_007AA460(StdString* self, const char* text, uint32_t length);
// @abi 0x007AA2E0 eax(ecx,s0,s1,s2)
StdString* string_assign_007AA2E0(StdString* self, const StdString* other, uint32_t from, uint32_t count);
// @abi 0x00618631 eax(ecx)
StdException* exception_Ctor_00618631(StdException* self);
// @abi 0x00618964 void(s0,s1)
void _CxxThrowException_00618964(void* object, const void* throwInfo);

// 16-bit values
// @abi 0x00533AB0 eax(s0,s1)
uint16_t* Alloc16_00533AB0(uint32_t count, word_t hint);
// @abi 0x005351A0 eax(ecx,s0,s1,s2)
uint16_t* UninitCopy16Thunk_005351A0(StdVector<uint16_t>* self, const uint16_t* first, const uint16_t* last,
    uint16_t* dest);
// @abi 0x005350C0 eax(ecx,s0,s1,s2)
uint16_t* UninitFillN16_005350C0(StdVector<uint16_t>* self, uint16_t* dest, uint32_t count, const uint16_t* value);
// @abi 0x004CC0B0 void(s0,s1,s2)
void vector_FillU16_004CC0B0(uint16_t* first, uint16_t* last, const uint16_t* value);
// @abi 0x00534B80 eax(s0,s1,s2)
uint16_t* CopyBackward16_00534B80(const uint16_t* first, const uint16_t* last, uint16_t* destEnd);

// String_t
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x0053F9A0 eax(s0,s1)
String_t* allocator_8_allocate_0053F9A0(uint32_t count, const void* hint);
// @abi 0x00545A90 eax(ecx,s0,s1,s2)
String_t* vector_String_t_ucopy_00545A90(StdVector<String_t>* self, const String_t* first, const String_t* last,
    String_t* dest);
// @abi 0x00544FD0 eax(ecx,s0,s1,s2)
String_t* vector_String_t_ufill_00544FD0(StdVector<String_t>* self, String_t* dest, uint32_t count,
    const String_t* value);
// @abi 0x00545010 void(s0,s1)
void vector_String_t_destroyRange_00545010(String_t* first, String_t* last);
// @abi 0x00543610 void(s0,s1,s2)
void vector_String_t_fill_00543610(String_t* first, String_t* last, const String_t* value);
// @abi 0x00544000 eax(s0,s1,s2)
String_t* vector_String_t_copyBackward_00544000(const String_t* first, const String_t* last, String_t* destEnd);

// std::string
// @abi 0x0053F900 eax(ecx)
int32_t string_size_0053F900(const StdVector<StdString>* self);
// @abi 0x0053F930 eax(s0,s1)
StdString* string_allocate_0053F930(uint32_t count, const void* hint);
// @abi 0x00546360 eax(ecx,s0,s1,s2)
StdString* string_ucopy_00546360(StdVector<StdString>* self, const StdString* first, const StdString* last,
    StdString* dest);
// @abi 0x00546320 eax(ecx,s0,s1,s2)
StdString* string_ufill_00546320(StdVector<StdString>* self, StdString* dest, uint32_t count, const StdString* value);
// @abi 0x00545AC0 void(s0,s1,s2,s3:b)
void string_destroyRange_00545AC0(StdString* first, StdString* last, void* allocator, uint8_t tag);
// @abi 0x00545EB0 void(s0,s1,s2)
void string_fill_00545EB0(StdString* first, StdString* last, const StdString* value);
// @abi 0x00546390 eax(s0,s1,s2)
StdString* string_moveBackward_00546390(StdString* first, StdString* last, StdString* destEnd);

// Key frames
// Works for any vector of 20-byte elements.
// @abi 0x004CB710 eax(ecx)
int32_t vector_Size_004CB710(const StdVector<KeyFrame_t>* self);
// @abi 0x00551880 eax(s0,s1)
KeyFrame_t* allocator_KeyFrame_t_allocate_00551880(uint32_t count, const void* hint);
// @abi 0x00552660 eax(ecx,s0,s1,s2)
KeyFrame_t* vector_KeyFrame_t_ucopy_00552660(void* self, KeyFrame_t* first, KeyFrame_t* last, KeyFrame_t* dest);
// @abi 0x005525E0 eax(ecx,s0,s1,s2)
KeyFrame_t* vector_KeyFrame_t_ufill_005525E0(void* self, KeyFrame_t* dest, uint32_t count, const KeyFrame_t* value);
// @abi 0x00551FD0 eax(s0,s1,s2)
KeyFrame_t* vector_KeyFrame_t_moveBackward_00551FD0(KeyFrame_t* first, KeyFrame_t* last, KeyFrame_t* destEnd);

// Vec2
// @abi 0x00552690 eax(ecx,s0,s1,s2)
Vec2* vector_Vec2_ucopy_00552690(StdVector<Vec2>* self, Vec2* first, Vec2* last, Vec2* dest);
// @abi 0x00552620 eax(ecx,s0,s1,s2)
Vec2* vector_Vec2_ufill_00552620(StdVector<Vec2>* self, Vec2* dest, uint32_t count, const Vec2* value);
// @abi 0x00551E20 void(s0,s1,s2)
void vector_Vec2_fill_00551E20(Vec2* first, Vec2* last, const Vec2* value);
// @abi 0x00552000 eax(s0,s1,s2)
Vec2* vector_Vec2_copyBackward_00552000(Vec2* first, Vec2* last, Vec2* destEnd);

// Cutscene camera keys
// @abi 0x00581210 eax(ecx)
int32_t vector_SizeCamKey_00581210(const StdVector<CutsceneCamKey_t>* self);
// @abi 0x005812D0 eax(s0,s1)
CutsceneCamKey_t* AllocateCamKeys_005812D0(uint32_t count, const void* hint);
// @abi 0x00583490 eax(ecx,s0,s1,s2)
CutsceneCamKey_t* UninitCopyCamKeysWrap_00583490(StdVector<CutsceneCamKey_t>* self, const CutsceneCamKey_t* first,
    const CutsceneCamKey_t* last, CutsceneCamKey_t* dest);
// @abi 0x005833F0 eax(ecx,s0,s1,s2)
CutsceneCamKey_t* UninitFillCamKeysRet_005833F0(StdVector<CutsceneCamKey_t>* self, CutsceneCamKey_t* dest,
    uint32_t count, const CutsceneCamKey_t* value);
// @abi 0x005826F0 void(s0,s1,s2)
void FillCamKeys_005826F0(CutsceneCamKey_t* first, CutsceneCamKey_t* last, const CutsceneCamKey_t* value);
// @abi 0x005832F0 eax(s0,s1,s2)
CutsceneCamKey_t* MoveBackwardCamKeysWrap_005832F0(CutsceneCamKey_t* first, CutsceneCamKey_t* last,
    CutsceneCamKey_t* destEnd);

// Paths
// @abi 0x0041B510 eax(ecx,s0)
Path* vector_CopyCtor_0041B510(Path* self, const Path* other);
// @abi 0x004155D0 eax(s0,s1)
Vec4* AllocateN16_004155D0(uint32_t count, word_t hint);
// @abi 0x00588290 eax(ecx,s0,s1,s2)
Path* UninitMovePathsWrap2_00588290(StdVector<Path>* self, Path* first, Path* last, Path* dest);
// @abi 0x00588470 eax(ecx,s0,s1,s2)
Path* UninitFillPathsRet_00588470(StdVector<Path>* self, Path* dest, uint32_t count, const Path* value);
// @abi 0x0044F420 void(s0,s1)
void DestroyVectorRange_0044F420(Path* first, Path* last);
// @abi 0x00587F60 void(s0,s1,s2)
void FillPaths_00587F60(Path* first, Path* last, const Path* value);
// @abi 0x005882C0 eax(s0,s1,s2)
Path* MoveBackwardPaths_005882C0(Path* first, Path* last, Path* destEnd);

// Parameter map
// @abi 0x005868D0 void(ecx)
void MapIteratorIncrement_005868D0(InstanceMapIterator* self);
// @abi 0x005868B0 eax(s0)
InstanceMapNode* MapNodeMin_005868B0(InstanceMapNode* node);
// @abi 0x00586890 eax(s0)
InstanceMapNode* MapNodeMax_00586890(InstanceMapNode* node);
// @abi 0x00586A10 void(ecx,s0)
void MapRotateLeft_00586A10(InstanceMap* self, InstanceMapNode* node);
// @abi 0x00586A60 void(ecx,s0)
void MapRotateRight_00586A60(InstanceMap* self, InstanceMapNode* node);
// @abi 0x00586B50 eax(s0,s1,s2,s3,s4:b)
InstanceMapNode* MapCreateNode_00586B50(InstanceMapNode* left, InstanceMapNode* parent, InstanceMapNode* right,
    const InstanceParameter* parameter, uint8_t color);
}

// ---- std::vector: inserting several equal elements ----------------------------------------------

// Number of elements between two addresses. Like the original it shifts where the element size is a
// power of two, so stray bytes are dropped (a C++ pointer difference may assume there are none).
template <class T> static inline int32_t CountOf(const T* first, const T* last)
{
    int32_t bytes = (int32_t)((uintptr_t)last - (uintptr_t)first);
    const int32_t size = (int32_t)sizeof(T);
    return (size & (size - 1)) == 0 ? bytes >> __builtin_ctz(size) : bytes / size;
}

template <class T> static inline uint32_t SizeOf(const StdVector<T>* self)
{
    return self->first ? (uint32_t)CountOf(self->first, self->last) : 0;
}

template <class T> static inline uint32_t CapacityOf(const StdVector<T>* self)
{
    return self->first ? (uint32_t)CountOf(self->first, self->end) : 0;
}

// The library's helpers for each element type:
//   Allocate      raw storage for a number of elements
//   Copy          copies (or moves) a range into raw storage and returns the end of the copy
//   FillRaw       puts count copies of a value into raw storage and returns their end
//   Fill          overwrites a range with a value
//   CopyBackward  copies a range to the place that ends at destEnd, last element first
//   Destroy       destroys the elements of a range
//   Size          size(); a call in the original for some types, inlined for the others
struct ShortHelpers {
    typedef uint16_t T;
    static T* Allocate(uint32_t count) { return Alloc16_00533AB0(count, 0); }
    static T* Copy(StdVector<T>* self, T* first, T* last, T* dest)
    {
        return UninitCopy16Thunk_005351A0(self, first, last, dest);
    }
    static T* FillRaw(StdVector<T>* self, T* dest, uint32_t count, const T* value)
    {
        return UninitFillN16_005350C0(self, dest, count, value);
    }
    static void Fill(T* first, T* last, const T* value) { vector_FillU16_004CC0B0(first, last, value); }
    static void CopyBackward(T* first, T* last, T* destEnd) { CopyBackward16_00534B80(first, last, destEnd); }
    static void Destroy(StdVector<T>*, T*, T*) {}
    static uint32_t Size(const StdVector<T>* self) { return SizeOf(self); }
};

struct TextHelpers {
    typedef String_t T;
    static T* Allocate(uint32_t count) { return allocator_8_allocate_0053F9A0(count, nullptr); }
    static T* Copy(StdVector<T>* self, T* first, T* last, T* dest)
    {
        return vector_String_t_ucopy_00545A90(self, first, last, dest);
    }
    static T* FillRaw(StdVector<T>* self, T* dest, uint32_t count, const T* value)
    {
        return vector_String_t_ufill_00544FD0(self, dest, count, value);
    }
    static void Fill(T* first, T* last, const T* value) { vector_String_t_fill_00543610(first, last, value); }
    static void CopyBackward(T* first, T* last, T* destEnd)
    {
        vector_String_t_copyBackward_00544000(first, last, destEnd);
    }
    static void Destroy(StdVector<T>*, T* first, T* last) { vector_String_t_destroyRange_00545010(first, last); }
    static uint32_t Size(const StdVector<T>* self) { return SizeOf(self); }
};

struct StdStringHelpers {
    typedef StdString T;
    static T* Allocate(uint32_t count) { return string_allocate_0053F930(count, nullptr); }
    static T* Copy(StdVector<T>* self, T* first, T* last, T* dest)
    {
        return string_ucopy_00546360(self, first, last, dest);
    }
    static T* FillRaw(StdVector<T>* self, T* dest, uint32_t count, const T* value)
    {
        return string_ufill_00546320(self, dest, count, value);
    }
    static void Fill(T* first, T* last, const T* value) { string_fill_00545EB0(first, last, value); }
    static void CopyBackward(T* first, T* last, T* destEnd) { string_moveBackward_00546390(first, last, destEnd); }
    // The tag is an uninitialized empty object in the original; nobody reads it.
    static void Destroy(StdVector<T>* self, T* first, T* last) { string_destroyRange_00545AC0(first, last, self, 0); }
    static uint32_t Size(const StdVector<T>* self) { return (uint32_t)string_size_0053F900(self); }
};

struct KeyFrameHelpers {
    typedef KeyFrame_t T;
    static T* Allocate(uint32_t count) { return allocator_KeyFrame_t_allocate_00551880(count, nullptr); }
    static T* Copy(StdVector<T>* self, T* first, T* last, T* dest)
    {
        return vector_KeyFrame_t_ucopy_00552660(self, first, last, dest);
    }
    static T* FillRaw(StdVector<T>* self, T* dest, uint32_t count, const T* value)
    {
        return vector_KeyFrame_t_ufill_005525E0(self, dest, count, value);
    }
    static void Fill(T* first, T* last, const T* value)
    {
        for (; first != last; first++) {
            *first = *value;
        }
    }
    static void CopyBackward(T* first, T* last, T* destEnd)
    {
        vector_KeyFrame_t_moveBackward_00551FD0(first, last, destEnd);
    }
    static void Destroy(StdVector<T>*, T*, T*) {}
    static uint32_t Size(const StdVector<T>* self) { return (uint32_t)vector_Size_004CB710(self); }
};

struct Vec2Helpers {
    typedef Vec2 T;
    static T* Allocate(uint32_t count) { return (Vec2*)allocator_8_allocate_0053F9A0(count, nullptr); }
    static T* Copy(StdVector<T>* self, T* first, T* last, T* dest)
    {
        return vector_Vec2_ucopy_00552690(self, first, last, dest);
    }
    static T* FillRaw(StdVector<T>* self, T* dest, uint32_t count, const T* value)
    {
        return vector_Vec2_ufill_00552620(self, dest, count, value);
    }
    static void Fill(T* first, T* last, const T* value) { vector_Vec2_fill_00551E20(first, last, value); }
    static void CopyBackward(T* first, T* last, T* destEnd) { vector_Vec2_copyBackward_00552000(first, last, destEnd); }
    static void Destroy(StdVector<T>*, T*, T*) {}
    static uint32_t Size(const StdVector<T>* self) { return SizeOf(self); }
};

struct CamKeyHelpers {
    typedef CutsceneCamKey_t T;
    static T* Allocate(uint32_t count) { return AllocateCamKeys_005812D0(count, nullptr); }
    static T* Copy(StdVector<T>* self, T* first, T* last, T* dest)
    {
        return UninitCopyCamKeysWrap_00583490(self, first, last, dest);
    }
    static T* FillRaw(StdVector<T>* self, T* dest, uint32_t count, const T* value)
    {
        return UninitFillCamKeysRet_005833F0(self, dest, count, value);
    }
    static void Fill(T* first, T* last, const T* value) { FillCamKeys_005826F0(first, last, value); }
    static void CopyBackward(T* first, T* last, T* destEnd) { MoveBackwardCamKeysWrap_005832F0(first, last, destEnd); }
    static void Destroy(StdVector<T>*, T*, T*) {}
    static uint32_t Size(const StdVector<T>* self) { return (uint32_t)vector_SizeCamKey_00581210(self); }
};

struct PathHelpers {
    typedef Path T;
    static T* Allocate(uint32_t count)
    {
        // The allocator counts in 16 bytes: one path in the original, two of them in a 64-bit build.
        const uint32_t unitsPerPath = sizeof(Path) / sizeof(Vec4);
        return (Path*)AllocateN16_004155D0(count * unitsPerPath, 0);
    }
    static T* Copy(StdVector<T>* self, T* first, T* last, T* dest)
    {
        return UninitMovePathsWrap2_00588290(self, first, last, dest);
    }
    static T* FillRaw(StdVector<T>* self, T* dest, uint32_t count, const T* value)
    {
        return UninitFillPathsRet_00588470(self, dest, count, value);
    }
    static void Fill(T* first, T* last, const T* value) { FillPaths_00587F60(first, last, value); }
    static void CopyBackward(T* first, T* last, T* destEnd) { MoveBackwardPaths_005882C0(first, last, destEnd); }
    static void Destroy(StdVector<T>*, T* first, T* last) { DestroyVectorRange_0044F420(first, last); }
    static uint32_t Size(const StdVector<T>* self) { return SizeOf(self); }
};

// std::vector::_Insert_n: inserts count copies of *value before position. Storage that is too small
// grows by a half, or to the size needed if that is more. value must not point into the vector: the
// callers pass their own copy.
template <class Helpers, class T>
static inline void InsertN(StdVector<T>* self, T* position, uint32_t count, const T* value)
{
    const uint32_t maxSize = 0xFFFFFFFFu / sizeof(T);
    uint32_t capacity = CapacityOf(self);
    if (count == 0) {
        return;
    }
    if (maxSize - SizeOf(self) < count) {
        vector__Xlen_004195E0();  // throws std::length_error
    }

    if (capacity < SizeOf(self) + count) {
        // Build the new contents in new storage.
        capacity = maxSize - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
        if (capacity < SizeOf(self) + count) {
            capacity = Helpers::Size(self) + count;
        }
        T* storage = Helpers::Allocate(capacity);
        T* next = Helpers::Copy(self, self->first, position, storage);
        next = Helpers::FillRaw(self, next, count, value);
        Helpers::Copy(self, position, self->last, next);

        uint32_t newSize = count + SizeOf(self);
        if (self->first) {
            Helpers::Destroy(self, self->first, self->last);
            Mem_Free_00580EF0(self->first);
        }
        self->end = storage + capacity;
        self->last = storage + newSize;
        self->first = storage;
        return;
    }

    T* oldLast = self->last;
    if ((uint32_t)CountOf(position, oldLast) < count) {
        // The new elements reach past the old end.
        Helpers::Copy(self, position, oldLast, position + count);
        Helpers::FillRaw(self, self->last, count - (uint32_t)CountOf(position, self->last), value);
        self->last += count;
        Helpers::Fill(position, self->last - count, value);
    } else {
        T* tail = oldLast - count;
        self->last = Helpers::Copy(self, tail, oldLast, oldLast);
        Helpers::CopyBackward(position, tail, oldLast);
        Helpers::Fill(position, position + count, value);
    }
}

// Inserts count copies of a 16-bit value.
// @fn 0x00535270 void(ecx,s0,s1,s2,s3)
extern "C" void vector_u16_t_InsertN_00535270(StdVector<uint16_t>* self, StdVector<uint16_t>* /*container*/,
    uint16_t* position, uint32_t count, const uint16_t* value)
{
    uint16_t inserted = *value;
    InsertN<ShortHelpers>(self, position, count, &inserted);
}

// Inserts count copies of a String_t.
// @fn 0x00545C20 void(ecx,s0,s1,s2,s3)
extern "C" void vector_String_t_insertN_00545C20(StdVector<String_t>* self, StdVector<String_t>* /*container*/,
    String_t* position, uint32_t count, const String_t* value)
{
    String_t inserted;
    String_t_String_t_005FDE20(&inserted, value);
    InsertN<TextHelpers>(self, position, count, &inserted);
    String_t_Dtor_005FDB40(&inserted);
}

// Destroys a range of std::strings; a member of their vector.
// @fn 0x00546210 void(ecx,s0,s1)
extern "C" void string_destroy_00546210(StdVector<StdString>* self, StdString* first, StdString* last)
{
    // The tag is an empty object that happens to hold the low byte of last; nobody reads it.
    string_destroyRange_00545AC0(first, last, self, (uint8_t)(uintptr_t)last);
}

// Inserts count copies of a std::string.
// @fn 0x005468E0 void(ecx,s0,s1,s2,s3)
extern "C" void string_insertN_005468E0(StdVector<StdString>* self, StdVector<StdString>* /*container*/,
    StdString* position, uint32_t count, const StdString* value)
{
    StdString inserted;
    inserted.capacity = kStringInPlace - 1;
    inserted.length = 0;
    inserted.text.inPlace[0] = '\0';
    string_assign_007AA2E0(&inserted, value, 0, kStringToEnd);

    InsertN<StdStringHelpers>(self, position, count, &inserted);

    if (inserted.capacity >= kStringInPlace) {
        Mem_Free_00580EF0(inserted.text.heap);
    }
}

// Inserts count copies of a key frame.
// @fn 0x005526C0 void(ecx,s0,s1,s2,s3)
extern "C" void vector_KeyFrame_t_insertN_005526C0(StdVector<KeyFrame_t>* self, StdVector<KeyFrame_t>* /*container*/,
    KeyFrame_t* position, uint32_t count, const KeyFrame_t* value)
{
    KeyFrame_t inserted = *value;
    InsertN<KeyFrameHelpers>(self, position, count, &inserted);
}

// Inserts count copies of a Vec2.
// @fn 0x00552A00 void(ecx,s0,s1,s2,s3)
extern "C" void vector_Vec2_insertN_00552A00(StdVector<Vec2>* self, StdVector<Vec2>* /*container*/, Vec2* position,
    uint32_t count, const Vec2* value)
{
    Vec2 inserted = *value;
    InsertN<Vec2Helpers>(self, position, count, &inserted);
}

// Inserts count copies of a cutscene camera key.
// @fn 0x005834C0 void(ecx,s0,s1,s2,s3)
extern "C" void vector_InsertNCamKeys_005834C0(StdVector<CutsceneCamKey_t>* self,
    StdVector<CutsceneCamKey_t>* /*container*/, CutsceneCamKey_t* position, uint32_t count,
    const CutsceneCamKey_t* value)
{
    CutsceneCamKey_t inserted = *value;
    InsertN<CamKeyHelpers>(self, position, count, &inserted);
}

// Inserts count copies of a path.
// @fn 0x005884B0 void(ecx,s0,s1,s2,s3)
extern "C" void vector_InsertNPaths_005884B0(StdVector<Path>* self, StdVector<Path>* /*container*/, Path* position,
    uint32_t count, const Path* value)
{
    Path inserted;
    vector_CopyCtor_0041B510(&inserted, value);
    InsertN<PathHelpers>(self, position, count, &inserted);
    if (inserted.first) {
        Mem_Free_00580EF0(inserted.first);
    }
}

// ---- The entity parameter map ---------------------------------------------------------------------

// Throws std::length_error or std::out_of_range, whichever the vtable and throw info belong to.
static inline void ThrowLogicError(const char* text, uint32_t length, void* vtable, const void* throwInfo)
{
    StdString message;
    message.capacity = kStringInPlace - 1;
    message.length = 0;
    message.text.inPlace[0] = '\0';
    string_assign_007AA460(&message, text, length);

    StdLogicError error;
    exception_Ctor_00618631(&error.base);
    error.base.vtable = vt_std_logic_error_0063BC74;
    error.message.capacity = kStringInPlace - 1;
    error.message.length = 0;
    error.message.text.inPlace[0] = '\0';
    string_assign_007AA2E0(&error.message, &message, 0, kStringToEnd);
    error.base.vtable = vtable;
    _CxxThrowException_00618964(&error, throwInfo);
}

// Puts replacement where node hangs in the tree.
static inline void ReplaceInParent(InstanceMap* self, InstanceMapNode* node, InstanceMapNode* replacement)
{
    if (self->head->parent == node) {
        self->head->parent = replacement;
    } else if (node->parent->left == node) {
        node->parent->left = replacement;
    } else {
        node->parent->right = replacement;
    }
}

// Removes a node from the map and frees it. Returns, through result, an iterator to the next node.
// @fn 0x00586FB0 eax(ecx,s0,s1,s2)
extern "C" InstanceMapIterator* MapEraseIterator_00586FB0(InstanceMap* self, InstanceMapIterator* result,
    InstanceMap* container, InstanceMapNode* node)
{
    if (node->isNil) {
        ThrowLogicError("invalid map/set<T> iterator", 27, vt_std_out_of_range_00667A44,
            g_ThrowInfoOutOfRange_006821E0);
        return result;  // never reached
    }

    InstanceMapIterator next = {container, node};
    MapIteratorIncrement_005868D0(&next);

    // The node that really leaves its place in the tree: the erased one, or, if that has two
    // children, its successor, which then takes over the place of the erased one.
    InstanceMapNode* moved = node;
    InstanceMapNode* child;   // takes the place of moved; may be the nil node
    InstanceMapNode* parent;  // of child, whose own link is not set when it is nil
    if (node->left->isNil) {
        child = node->right;
    } else if (node->right->isNil) {
        child = node->left;
    } else {
        moved = next.node;
        child = moved->right;
    }

    if (moved == node) {
        parent = node->parent;
        if (!child->isNil) {
            child->parent = parent;
        }
        ReplaceInParent(self, node, child);

        InstanceMapNode* head = self->head;
        if (head->left == node) {
            head->left = child->isNil ? parent : MapNodeMin_005868B0(child);
        }
        head = self->head;
        if (head->right == node) {
            head->right = child->isNil ? parent : MapNodeMax_00586890(child);
        }
    } else {
        node->left->parent = moved;
        moved->left = node->left;
        if (moved == node->right) {
            parent = moved;
        } else {
            parent = moved->parent;
            if (!child->isNil) {
                child->parent = parent;
            }
            parent->left = child;
            moved->right = node->right;
            node->right->parent = moved;
        }
        ReplaceInParent(self, node, moved);
        moved->parent = node->parent;

        uint8_t color = moved->color;
        moved->color = node->color;
        node->color = color;
    }

    if (node->color == kNodeBlack) {
        // A black node is gone from the paths through child: recolor and rotate to make up for it.
        while (child != self->head->parent && child->color == kNodeBlack) {
            if (child == parent->left) {
                InstanceMapNode* sibling = parent->right;
                if (sibling->color == kNodeRed) {
                    sibling->color = kNodeBlack;
                    parent->color = kNodeRed;
                    MapRotateLeft_00586A10(self, parent);
                    sibling = parent->right;
                }
                if (!sibling->isNil) {
                    if (sibling->left->color != kNodeBlack || sibling->right->color != kNodeBlack) {
                        if (sibling->right->color == kNodeBlack) {
                            sibling->left->color = kNodeBlack;
                            sibling->color = kNodeRed;
                            MapRotateRight_00586A60(self, sibling);
                            sibling = parent->right;
                        }
                        sibling->color = parent->color;
                        parent->color = kNodeBlack;
                        sibling->right->color = kNodeBlack;
                        MapRotateLeft_00586A10(self, parent);
                        break;
                    }
                    sibling->color = kNodeRed;
                }
            } else {
                InstanceMapNode* sibling = parent->left;
                if (sibling->color == kNodeRed) {
                    sibling->color = kNodeBlack;
                    parent->color = kNodeRed;
                    MapRotateRight_00586A60(self, parent);
                    sibling = parent->left;
                }
                if (!sibling->isNil) {
                    if (sibling->right->color != kNodeBlack || sibling->left->color != kNodeBlack) {
                        if (sibling->left->color == kNodeBlack) {
                            sibling->right->color = kNodeBlack;
                            sibling->color = kNodeRed;
                            MapRotateLeft_00586A10(self, sibling);
                            sibling = parent->left;
                        }
                        sibling->color = parent->color;
                        parent->color = kNodeBlack;
                        sibling->left->color = kNodeBlack;
                        MapRotateRight_00586A60(self, parent);
                        break;
                    }
                    sibling->color = kNodeRed;
                }
            }
            child = parent;
            parent = parent->parent;
        }
        child->color = kNodeBlack;
    }

    Mem_Free_00580EF0(node);
    if (self->size > 0) {
        self->size--;
    }
    *result = next;
    return result;
}

// Turns node's right child into its parent; MapRotateLeft_00586A10, inlined at one place.
static inline void RotateLeft(InstanceMap* self, InstanceMapNode* node)
{
    InstanceMapNode* pivot = node->right;
    node->right = pivot->left;
    if (!pivot->left->isNil) {
        pivot->left->parent = node;
    }
    pivot->parent = node->parent;
    ReplaceInParent(self, node, pivot);
    pivot->left = node;
    node->parent = pivot;
}

// Adds a node for the parameter as the left or right child of parent (the head node for an empty
// map) and rebalances the tree. Returns, through result, an iterator to the new node.
// @fn 0x00587260 eax(ecx,s0,s1:b,s2,s3)
extern "C" InstanceMapIterator* MapInsertNode_00587260(InstanceMap* self, InstanceMapIterator* result, bool addLeft,
    InstanceMapNode* parent, const InstanceParameter* parameter)
{
    if (self->size >= kMaxMapSize) {
        ThrowLogicError("map/set<T> too long", 19, vt_std_length_error_0063BD08, g_ThrowInfoLengthError_006813C0);
        return result;  // never reached
    }

    InstanceMapNode* added = MapCreateNode_00586B50(self->head, parent, self->head, parameter, kNodeRed);
    self->size++;
    if (parent == self->head) {
        self->head->parent = added;
        self->head->left = added;
        self->head->right = added;
    } else if (addLeft) {
        parent->left = added;
        if (parent == self->head->left) {
            self->head->left = added;
        }
    } else {
        parent->right = added;
        if (parent == self->head->right) {
            self->head->right = added;
        }
    }

    // A red node must not have a red parent.
    InstanceMapNode* node = added;
    while (node->parent->color == kNodeRed) {
        InstanceMapNode* nodeParent = node->parent;
        InstanceMapNode* grandparent = nodeParent->parent;
        bool parentIsLeft = nodeParent == grandparent->left;
        InstanceMapNode* uncle = parentIsLeft ? grandparent->right : grandparent->left;
        if (uncle->color == kNodeRed) {
            nodeParent->color = kNodeBlack;
            uncle->color = kNodeBlack;
            grandparent->color = kNodeRed;
            node = grandparent;
        } else if (parentIsLeft) {
            if (node == nodeParent->right) {
                node = nodeParent;
                MapRotateLeft_00586A10(self, node);
            }
            node->parent->color = kNodeBlack;
            node->parent->parent->color = kNodeRed;
            MapRotateRight_00586A60(self, node->parent->parent);
        } else {
            if (node == nodeParent->left) {
                node = nodeParent;
                MapRotateRight_00586A60(self, node);
            }
            node->parent->color = kNodeBlack;
            node->parent->parent->color = kNodeRed;
            RotateLeft(self, node->parent->parent);
        }
    }
    self->head->parent->color = kNodeBlack;

    result->node = added;
    result->container = self;
    return result;
}
