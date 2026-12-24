// Container helpers: assigning text to a std::string, the "too long" error of std::vector and its
// insertion of several equal elements for five element types, and the entity list's reserve and the
// two searches that fill it with the entities near a sphere.
//
// The original's exception frames only free the new storage after a throwing copy; the copies here
// cannot throw, so that part is not written out.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/math.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/PedSpaceTriangle_t.h"

// ---- Types ------------------------------------------------------------------------------------

// MSVC 2005 std::vector.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

// Checked iterator of the same library.
template <class T> struct StdVectorIterator {
    StdVector<T>* container;
    T* position;
};

struct WordPair {
    word_t first;
    word_t second;
};
MH2_SIZE(WordPair, 0x8);

// MSVC 2005 std::string.
struct StdString {
    uint32_t allocator;
    union {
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

enum : uint32_t {
    kStringInPlace = 16,             // a std::string with a smaller capacity keeps its text in place
    kStringToEnd = 0xFFFFFFFFu,      // std::string::npos
    kMaxStringLength = 0xFFFFFFFEu,  // std::string::max_size
    kMaxVectorWords = 0x3FFFFFFF     // std::vector::max_size for 4-byte elements
};

enum { kGridSize = 32 };

// ---- Other functions and data -------------------------------------------------------------------

extern "C" {
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x0061855B eax(s0,s1,s2,s3)
int32_t _memcpy_s_0061855B(void* dest, uint32_t destSize, const void* source, uint32_t count);

// @abi 0x007AA2E0 eax(ecx,s0,s1,s2)
StdString* string_assign_007AA2E0(StdString* self, const StdString* other, uint32_t from, uint32_t count);
// @abi 0x00417A80 void(ecx,s0,s1)
void string__Copy_00417A80(StdString* self, uint32_t newSize, uint32_t oldLength);
// @abi 0x00631AEF void()
void string_Xlen_00631AEF();
// @abi 0x00618631 eax(ecx)
StdException* exception_Ctor_00618631(StdException* self);
// @abi 0x00618964 void(s0,s1)
void _CxxThrowException_00618964(void* object, const void* throwInfo);

// 16-byte elements
// @abi 0x004155D0 eax(s0,s1)
Vec4* AllocateN16_004155D0(uint32_t count, word_t hint);
// @abi 0x007AA670 eax(ecx,s0,s1,s2)
Vec4* UninitializedCopy16_007AA670(StdVector<Vec4>* self, const Vec4* first, const Vec4* last, Vec4* dest);
// @abi 0x005833B0 eax(ecx,s0,s1,s2)
Vec4* UninitFillVec4Ret_005833B0(StdVector<Vec4>* self, Vec4* dest, uint32_t count, const Vec4* value);
// @abi 0x00417C30 void(s0,s1,s2)
void FillN16_00417C30(Vec4* first, Vec4* last, const Vec4* value);
// @abi 0x00438C80 eax(s0,s1,s2)
Vec4* vector_CopyBackward16_00438C80(const Vec4* first, const Vec4* last, Vec4* destEnd);

// Words
// @abi 0x004A18B0 eax(s0,s1)
word_t* AllocateArray4_004A18B0(uint32_t count, word_t hint);
// @abi 0x0054F650 eax(s0,s1,s2)
word_t* ptrUninitializedCopy_0054F650(const word_t* first, const word_t* last, word_t* dest);
// @abi 0x004A4010 eax(s0,s1,s2)
word_t* FillN4_004A4010(word_t* first, uint32_t count, const word_t* value);
// @abi 0x0041B170 void(s0,s1,s2)
void FillN4_0041B170(word_t* first, word_t* last, const word_t* value);
// @abi 0x007AAB30 eax(s0,s1,s2)
word_t* MoveBackwardN4_007AAB30(const word_t* first, const word_t* last, word_t* destEnd);
// @abi 0x007AA080 eax(ecx,s0)
StdVectorIterator<word_t>* vector_end_007AA080(StdVector<word_t>* self, StdVectorIterator<word_t>* result);
// @abi 0x007AA9C0 eax(ecx,s0)
StdVectorIterator<word_t>* vector_begin_007AA9C0(StdVector<word_t>* self, StdVectorIterator<word_t>* result);
// @abi 0x007AA5E0 eax(s0,s1,s2,s3,s4)
word_t* MoveBackN4_007AA5E0(void* firstContainer, const word_t* first, void* lastContainer, const word_t* last, word_t* dest);
// @abi 0x004ACA20 void(ecx,s0)
void VectorPushBack4_004ACA20(StdVector<word_t>* self, const word_t* value);

// Triangles
// @abi 0x004A1910 eax(s0,s1)
PedSpaceTriangle_t* AllocateArray32_004A1910(uint32_t count, word_t hint);
// @abi 0x00461460 eax(ecx,s0,s1,s2)
PedSpaceTriangle_t* UninitCopyPlanesWrapper_00461460(StdVector<PedSpaceTriangle_t>* self, const PedSpaceTriangle_t* first,
                                                     const PedSpaceTriangle_t* last, PedSpaceTriangle_t* dest);
// @abi 0x0041E580 eax(ecx,s0,s1,s2)
PedSpaceTriangle_t* FillNPlanes_0041E580(StdVector<PedSpaceTriangle_t>* self, PedSpaceTriangle_t* dest, uint32_t count,
                                         const PedSpaceTriangle_t* value);
// @abi 0x004A1970 void(s0,s1,s2)
void FillPedSpaceTriangles_004A1970(PedSpaceTriangle_t* first, PedSpaceTriangle_t* last, const PedSpaceTriangle_t* value);
// @abi 0x004A3E70 eax(s0,s1,s2)
PedSpaceTriangle_t* MoveBackwardPedSpaceTriangles_004A3E70(const PedSpaceTriangle_t* first, const PedSpaceTriangle_t* last,
                                                           PedSpaceTriangle_t* destEnd);

// Spheres
// @abi 0x005F9980 eax(ecx)
int32_t vector_t_Size_005F9980(const void* self);
// @abi 0x005F99A0 eax(s0,s1)
void* AllocateArray28_005F99A0(uint32_t count, word_t hint);
// @abi 0x00489C70 eax(ecx,s0,s1,s2)
CSphere_t* UninitCopySpheresWrapper_00489C70(StdVector<CSphere_t>* self, const CSphere_t* first, const CSphere_t* last,
                                             CSphere_t* dest);
// @abi 0x00441320 eax(ecx,s0,s1,s2)
CSphere_t* FillNSpheres_00441320(StdVector<CSphere_t>* self, CSphere_t* dest, uint32_t count, const CSphere_t* value);
// @abi 0x004A19C0 void(s0,s1,s2)
void FillSpheres_004A19C0(CSphere_t* first, CSphere_t* last, const CSphere_t* value);
// @abi 0x00436770 eax(s0,s1,s2)
CSphere_t* CopyBackwardSpheresWrapper_00436770(const CSphere_t* first, const CSphere_t* last, CSphere_t* destEnd);

// Pairs of words
// @abi 0x0053F9A0 eax(s0,s1)
void* allocator_8_allocate_0053F9A0(uint32_t count, const void* hint);
// @abi 0x005C2870 eax(ecx,s0,s1,s2)
WordPair* VectorUninitCopyWrap_005C2870(void* self, const WordPair* first, const WordPair* last, WordPair* dest);
// @abi 0x007D1E30 eax(ecx,s0,s1,s2)
WordPair* FillN8_007D1E30(StdVector<WordPair>* self, WordPair* dest, uint32_t count, const WordPair* value);
// @abi 0x00539D40 void(s0,s1,s2)
void Fill8_00539D40(WordPair* first, WordPair* last, const WordPair* value);
// @abi 0x005123D0 eax(s0,s1,s2)
WordPair* CopyBackwardPairs_005123D0(const WordPair* first, const WordPair* last, WordPair* destEnd);

// @abi 0x004E24B0 void(s0,s1,s2,s3,s4)
void Grid_GetCellRange_004E24B0(const CSphere_t* sphere, int32_t* minX, int32_t* minZ, int32_t* maxX, int32_t* maxZ);
// @abi 0x007D8A30 eax(ecx)
CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);

extern uint8_t vt_std_logic_error_0063BC74[];
extern uint8_t vt_std_length_error_0063BD08[];
extern uint8_t g_ThrowInfoLengthError_006813C0[];

extern uint32_t g_QueryId_00706510;  // an entity whose queryId equals it was already looked at
extern EntityList_t g_EntityGrid_00706520[kGridSize * kGridSize];
}

// ---- std::string ----------------------------------------------------------------------------------

static inline char* TextOf(StdString* self)
{
    return self->capacity >= kStringInPlace ? self->text.heap : self->text.inPlace;
}

// Assigns length characters of text, which may be a part of the string itself.
// @fn 0x007AA460 eax(ecx,s0,s1)
extern "C" StdString* string_assign_007AA460(StdString* self, const char* text, uint32_t length)
{
    uintptr_t source = (uintptr_t)text;
    uintptr_t own = (uintptr_t)TextOf(self);
    if (source >= own && source < own + self->length) {
        return string_assign_007AA2E0(self, self, (uint32_t)(source - own), length);
    }

    if (length > kMaxStringLength) {
        string_Xlen_00631AEF();
    }
    if (self->capacity < length) {
        string__Copy_00417A80(self, length, self->length);
    } else if (length == 0) {
        self->length = 0;
        TextOf(self)[0] = 0;
        return self;
    }
    if (length > 0) {
        _memcpy_s_0061855B(TextOf(self), self->capacity, text, length);
        self->length = length;
        TextOf(self)[length] = 0;
    }
    return self;
}

// ---- std::vector: inserting several equal elements ---------------------------------------------------

// Throws std::length_error.
// @fn 0x004195E0 void()
extern "C" void vector__Xlen_004195E0()
{
    StdString message;
    message.capacity = kStringInPlace - 1;
    message.length = 0;
    message.text.inPlace[0] = '\0';
    string_assign_007AA460(&message, "vector<T> too long", 18);

    StdLogicError error;
    exception_Ctor_00618631(&error.base);
    error.base.vtable = vt_std_logic_error_0063BC74;
    error.message.capacity = kStringInPlace - 1;
    error.message.length = 0;
    error.message.text.inPlace[0] = '\0';
    string_assign_007AA2E0(&error.message, &message, 0, kStringToEnd);
    error.base.vtable = vt_std_length_error_0063BD08;
    _CxxThrowException_00618964(&error, g_ThrowInfoLengthError_006813C0);
}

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
//   Copy          copies a range into raw storage and returns the end of the copy
//   FillRaw       puts count copies of a value into raw storage and returns their end
//   Fill          overwrites a range with a value
//   CopyBackward  copies a range to the place that ends at destEnd, last element first
struct Vec4Helpers {
    static Vec4* Allocate(uint32_t count) { return AllocateN16_004155D0(count, 0); }
    static Vec4* Copy(StdVector<Vec4>* self, const Vec4* first, const Vec4* last, Vec4* dest)
    {
        return UninitializedCopy16_007AA670(self, first, last, dest);
    }
    static Vec4* FillRaw(StdVector<Vec4>* self, Vec4* dest, uint32_t count, const Vec4* value)
    {
        return UninitFillVec4Ret_005833B0(self, dest, count, value);
    }
    static void Fill(Vec4* first, Vec4* last, const Vec4* value) { FillN16_00417C30(first, last, value); }
    static void CopyBackward(const Vec4* first, const Vec4* last, Vec4* destEnd)
    {
        vector_CopyBackward16_00438C80(first, last, destEnd);
    }
    static uint32_t Size(const StdVector<Vec4>* self) { return SizeOf(self); }
};

struct WordHelpers {
    static word_t* Allocate(uint32_t count) { return AllocateArray4_004A18B0(count, 0); }
    static word_t* Copy(StdVector<word_t>*, const word_t* first, const word_t* last, word_t* dest)
    {
        return ptrUninitializedCopy_0054F650(first, last, dest);
    }
    static word_t* FillRaw(StdVector<word_t>*, word_t* dest, uint32_t count, const word_t* value)
    {
        return FillN4_004A4010(dest, count, value);
    }
    static void Fill(word_t* first, word_t* last, const word_t* value) { FillN4_0041B170(first, last, value); }
    static void CopyBackward(const word_t* first, const word_t* last, word_t* destEnd)
    {
        MoveBackwardN4_007AAB30(first, last, destEnd);
    }
    static uint32_t Size(const StdVector<word_t>* self) { return SizeOf(self); }
};

struct TriangleHelpers {
    typedef PedSpaceTriangle_t T;
    static T* Allocate(uint32_t count) { return AllocateArray32_004A1910(count, 0); }
    static T* Copy(StdVector<T>* self, const T* first, const T* last, T* dest)
    {
        return UninitCopyPlanesWrapper_00461460(self, first, last, dest);
    }
    static T* FillRaw(StdVector<T>* self, T* dest, uint32_t count, const T* value)
    {
        return FillNPlanes_0041E580(self, dest, count, value);
    }
    static void Fill(T* first, T* last, const T* value) { FillPedSpaceTriangles_004A1970(first, last, value); }
    static void CopyBackward(const T* first, const T* last, T* destEnd)
    {
        MoveBackwardPedSpaceTriangles_004A3E70(first, last, destEnd);
    }
    static uint32_t Size(const StdVector<T>* self) { return SizeOf(self); }
};

struct SphereHelpers {
    static CSphere_t* Allocate(uint32_t count) { return (CSphere_t*)AllocateArray28_005F99A0(count, 0); }
    static CSphere_t* Copy(StdVector<CSphere_t>* self, const CSphere_t* first, const CSphere_t* last, CSphere_t* dest)
    {
        return UninitCopySpheresWrapper_00489C70(self, first, last, dest);
    }
    static CSphere_t* FillRaw(StdVector<CSphere_t>* self, CSphere_t* dest, uint32_t count, const CSphere_t* value)
    {
        return FillNSpheres_00441320(self, dest, count, value);
    }
    static void Fill(CSphere_t* first, CSphere_t* last, const CSphere_t* value)
    {
        FillSpheres_004A19C0(first, last, value);
    }
    static void CopyBackward(const CSphere_t* first, const CSphere_t* last, CSphere_t* destEnd)
    {
        CopyBackwardSpheresWrapper_00436770(first, last, destEnd);
    }
    // Not inlined in the original at the one place that uses this.
    static uint32_t Size(const StdVector<CSphere_t>* self) { return (uint32_t)vector_t_Size_005F9980(self); }
};

struct PairHelpers {
    static WordPair* Allocate(uint32_t count) { return (WordPair*)allocator_8_allocate_0053F9A0(count, nullptr); }
    static WordPair* Copy(StdVector<WordPair>* self, const WordPair* first, const WordPair* last, WordPair* dest)
    {
        return VectorUninitCopyWrap_005C2870(self, first, last, dest);
    }
    static WordPair* FillRaw(StdVector<WordPair>* self, WordPair* dest, uint32_t count, const WordPair* value)
    {
        return FillN8_007D1E30(self, dest, count, value);
    }
    static void Fill(WordPair* first, WordPair* last, const WordPair* value) { Fill8_00539D40(first, last, value); }
    static void CopyBackward(const WordPair* first, const WordPair* last, WordPair* destEnd)
    {
        CopyBackwardPairs_005123D0(first, last, destEnd);
    }
    static uint32_t Size(const StdVector<WordPair>* self) { return SizeOf(self); }
};

// std::vector::_Insert_n: inserts count copies of *value before position. Storage that is too small
// grows by a half, or to the size needed if that is more.
template <class Helpers, class T>
static inline void InsertN(StdVector<T>* self, T* position, uint32_t count, const T* value)
{
    const uint32_t maxSize = 0xFFFFFFFFu / sizeof(T);
    T inserted = *value;  // value may point into the vector
    uint32_t capacity = CapacityOf(self);
    if (count == 0) {
        return;
    }
    if (maxSize - SizeOf(self) < count) {
        vector__Xlen_004195E0();
    }

    if (capacity < SizeOf(self) + count) {
        // Build the new contents in new storage.
        capacity = maxSize - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
        if (capacity < SizeOf(self) + count) {
            capacity = Helpers::Size(self) + count;
        }
        T* storage = Helpers::Allocate(capacity);
        T* next = Helpers::Copy(self, self->first, position, storage);
        next = Helpers::FillRaw(self, next, count, &inserted);
        Helpers::Copy(self, position, self->last, next);

        uint32_t newSize = count + SizeOf(self);
        if (self->first) {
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
        Helpers::FillRaw(self, self->last, count - (uint32_t)CountOf(position, self->last), &inserted);
        self->last += count;
        Helpers::Fill(position, self->last - count, &inserted);
    } else {
        T* tail = oldLast - count;
        self->last = Helpers::Copy(self, tail, oldLast, oldLast);
        Helpers::CopyBackward(position, tail, oldLast);
        Helpers::Fill(position, position + count, &inserted);
    }
}

// Inserts count copies of a 16-byte vector.
// @fn 0x00419890 void(ecx,s0,s1,s2,s3)
extern "C" void vector__Insert_n_00419890(StdVector<Vec4>* self, StdVector<Vec4>* /*container*/, Vec4* position,
                                          uint32_t count, const Vec4* value)
{
    InsertN<Vec4Helpers>(self, position, count, value);
}

// Inserts count copies of a word.
// @fn 0x004A4120 void(ecx,s0,s1,s2,s3)
extern "C" void VectorInsertN4_004A4120(StdVector<word_t>* self, StdVector<word_t>* /*container*/, word_t* position,
                                        uint32_t count, const word_t* value)
{
    InsertN<WordHelpers>(self, position, count, value);
}

// Inserts count copies of a triangle.
// @fn 0x004A4370 void(ecx,s0,s1,s2,s3)
extern "C" void VectorInsertNPlane_004A4370(StdVector<PedSpaceTriangle_t>* self,
                                            StdVector<PedSpaceTriangle_t>* /*container*/, PedSpaceTriangle_t* position,
                                            uint32_t count, const PedSpaceTriangle_t* value)
{
    InsertN<TriangleHelpers>(self, position, count, value);
}

// Inserts count copies of a sphere.
// @fn 0x004A45F0 void(ecx,s0,s1,s2,s3)
extern "C" void VectorInsertNSphere_004A45F0(StdVector<CSphere_t>* self, StdVector<CSphere_t>* /*container*/,
                                             CSphere_t* position, uint32_t count, const CSphere_t* value)
{
    InsertN<SphereHelpers>(self, position, count, value);
}

// Inserts count copies of a pair of words.
// @fn 0x004AEDB0 void(ecx,s0,s1,s2,s3)
extern "C" void VectorInsertN8_004AEDB0(StdVector<WordPair>* self, StdVector<WordPair>* /*container*/, WordPair* position,
                                        uint32_t count, const WordPair* value)
{
    InsertN<PairHelpers>(self, position, count, value);
}

// ---- Entity list -------------------------------------------------------------------------------------

// Makes room for count entities.
// @fn 0x007D8B50 void(ecx,s0)
extern "C" void EntityList_t_Reserve_007D8B50(EntityList_t* self, uint32_t count)
{
    StdVector<word_t>* vector = (StdVector<word_t>*)self;
    if (count > kMaxVectorWords) {
        vector__Xlen_004195E0();
    }
    if (CapacityOf(vector) >= count) {
        return;
    }

    word_t* storage = AllocateArray4_004A18B0(count, 0);
    StdVectorIterator<word_t> endResult;
    StdVectorIterator<word_t> beginResult;
    StdVectorIterator<word_t>* end = vector_end_007AA080(vector, &endResult);
    StdVectorIterator<word_t>* begin = vector_begin_007AA9C0(vector, &beginResult);
    MoveBackN4_007AA5E0(begin->container, begin->position, end->container, end->position, storage);

    uint32_t size = SizeOf(vector);
    if (vector->first) {
        Mem_Free_00580EF0(vector->first);
    }
    vector->end = storage + count;
    vector->last = storage + size;
    vector->first = storage;
}

// Puts the list's iterator at the start and returns the entity there, null if the list is empty.
// Includes the library's checks of its iterators.
static inline CEntity* FirstEntity(EntityList_t* list)
{
    CEntity** begin = list->begin;
    if (begin > list->end) {
        _invalid_parameter_noinfo_00618954();
    }
    list->iterPos = begin;

    CEntity** end = list->end;
    bool valid = list->begin <= end;
    list->iterOwner = list;
    if (!valid) {
        _invalid_parameter_noinfo_00618954();
    }
    if (!list->iterOwner || list->iterOwner != list) {
        _invalid_parameter_noinfo_00618954();
    }
    if (list->iterPos == end) {
        return nullptr;
    }

    if (!list->iterOwner) {
        _invalid_parameter_noinfo_00618954();
    }
    if (list->iterPos >= ((EntityList_t*)list->iterOwner)->end) {
        _invalid_parameter_noinfo_00618954();
    }
    return *list->iterPos;
}

// The box around a sphere.
struct SearchBox {
    float minX, maxX;
    float minY, maxY;
    float minZ, maxZ;
};

static inline SearchBox BoxAround(const CSphere_t* sphere)
{
    SearchBox box;
    box.minX = sphere->centre.x - sphere->radius;
    box.maxX = sphere->radius + sphere->centre.x;
    box.minY = sphere->centre.y - sphere->radius;
    box.maxY = sphere->radius + sphere->centre.y;
    box.minZ = sphere->centre.z - sphere->radius;
    box.maxZ = sphere->radius + sphere->centre.z;
    return box;
}

// Whether the box around the entity's bounding sphere touches the search box.
static inline bool TouchesBox(const CEntity* entity, const SearchBox& box)
{
    double radius = entity->boundRadius;
    double x = entity->boundCentre.x;
    if (box.maxX < x - radius || box.minX > x + radius) {
        return false;
    }
    double z = entity->boundCentre.z;
    if (box.maxZ < z - radius || box.minZ > z + radius) {
        return false;
    }
    double y = entity->boundCentre.y;
    return !(box.maxY < y - radius || box.minY > y + radius);
}

static inline void AddEntity(EntityList_t* list, CEntity* entity)
{
    word_t value = (word_t)entity;
    VectorPushBack4_004ACA20((StdVector<word_t>*)list, &value);
}

// Adds the entities with enabled collision that are near a sphere (box against box), from the grid
// cells it touches. An entity in several cells is added once.
// @fn 0x004E7C00 void(ecx,s0)
extern "C" void EntityList_t_CollectInSphere_004E7C00(EntityList_t* self, const CSphere_t* sphere)
{
    EntityList_t_Reserve_007D8B50(self, 256);
    int32_t minX, minZ, maxX, maxZ;
    Grid_GetCellRange_004E24B0(sphere, &minX, &minZ, &maxX, &maxZ);
    const SearchBox box = BoxAround(sphere);

    for (int32_t x = minX; x <= maxX; x++) {
        for (int32_t z = minZ; z <= maxZ; z++) {
            EntityList_t* cell = &g_EntityGrid_00706520[x * kGridSize + z];
            for (CEntity* entity = FirstEntity(cell); entity; entity = EntityList_t_Next_007D8A30(cell)) {
                if (entity->queryId == g_QueryId_00706510) {
                    continue;
                }
                entity->queryId = g_QueryId_00706510;
                const CColData* collision = (const CColData*)entity->collisionObject;
                if (collision && collision->disabled == 0 && TouchesBox(entity, box)) {
                    AddEntity(self, entity);
                }
            }
        }
    }
    g_QueryId_00706510++;
}

// The same without looking at the entities' collision; an optional filter, called with the entity as
// its this pointer, can turn entities down by returning 0.
// @fn 0x004E7E50 void(ecx,s0,s1)
extern "C" void EntityList_t_CollectInSphereFiltered_004E7E50(EntityList_t* self, const CSphere_t* sphere, void* filter)
{
    EntityList_t_Reserve_007D8B50(self, 512);
    int32_t minX, minZ, maxX, maxZ;
    Grid_GetCellRange_004E24B0(sphere, &minX, &minZ, &maxX, &maxZ);
    const SearchBox box = BoxAround(sphere);

    for (int32_t x = minX; x <= maxX; x++) {
        for (int32_t z = minZ; z <= maxZ; z++) {
            EntityList_t* cell = &g_EntityGrid_00706520[x * kGridSize + z];
            for (CEntity* entity = FirstEntity(cell); entity; entity = EntityList_t_Next_007D8A30(cell)) {
                if (entity->queryId == g_QueryId_00706510 || !TouchesBox(entity, box)) {
                    continue;
                }
                if (filter && CallThis<int32_t>(filter, entity) == 0) {
                    continue;
                }
                entity->queryId = g_QueryId_00706510;
                AddEntity(self, entity);
            }
        }
    }
    g_QueryId_00706510++;
}
