// Container helpers: the pieces of std::vector, std::list and the std algorithms that the compiler
// generated for CPedSpace, the animation hierarchies, the entity grid and the sound lists, and the
// game's own linked lists (LinkedList_t, PtrList_t).
//
// The library helpers of the original also forward words nobody reads (the allocator, a repeated
// argument, an empty tag object); those are left out of the calls. Where the original has an
// exception frame, its handler only cleans up after a throwing copy; that part is not written out.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/CPedAct.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/HierarchyKey_t.h"
#include "mh2/classes/LinkedListIterator_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/LinkedList_t.h"
#include "mh2/classes/PedSpaceTriangle_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"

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

// std::list of pointers; the head node is a sentinel, its next is the first element.
struct StdListNode {
    StdListNode* next;
    StdListNode* prev;
    void* value;
};
MH2_SIZE(StdListNode, 0xC);

struct StdList {
    void* container;  // iterator debugging word, not used here
    StdListNode* head;
    uint32_t size;
};
MH2_OFFSET(StdList, head, 0x4);
MH2_OFFSET(StdList, size, 0x8);

struct WordPair {
    word_t first;
    word_t second;
};
MH2_SIZE(WordPair, 0x8);

struct StdException {
    void* vtable;
    const char* what;
    int32_t ownsWhat;
};
MH2_SIZE(StdException, 0xC);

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

struct StdLogicError {
    StdException base;
    StdString message;
};
MH2_OFFSET(StdLogicError, message, 0xC);
MH2_SIZE(StdLogicError, 0x28);

enum : uint32_t {
    kStringInPlaceCapacity = 15,
    kStringToEnd = 0xFFFFFFFFu,  // std::string::npos
    kMaxListSize = 0x3FFFFFFF    // std::list::max_size for 4-byte elements
};

// ---- Other functions and data -------------------------------------------------------------------

extern "C" {
// @abi 0x004A1A60 eax(s0,s1,s2)
PedSpaceTriangle_t* CopyPedSpaceTriangles_004A1A60(const PedSpaceTriangle_t* first, const PedSpaceTriangle_t* last,
                                                   PedSpaceTriangle_t* dest);
// @abi 0x004A1B70 eax(s0,s1,s2)
PedSpaceTriangle_t* CopyBackwardPedSpaceTriangles_004A1B70(const PedSpaceTriangle_t* first, const PedSpaceTriangle_t* last,
                                                           PedSpaceTriangle_t* destEnd);
// @abi 0x004A2DB0 void(s0,s1)
void ConstructPedSpaceTriangle_004A2DB0(PedSpaceTriangle_t* dest, const PedSpaceTriangle_t* source);
// @abi 0x004A1AD0 eax(s0,s1,s2)
CSphere_t* CopySpheres_004A1AD0(const CSphere_t* first, const CSphere_t* last, CSphere_t* dest);
// @abi 0x004A1BE0 eax(s0,s1,s2)
CSphere_t* CopyBackwardSpheres_004A1BE0(const CSphere_t* first, const CSphere_t* last, CSphere_t* destEnd);
// @abi 0x004A2DF0 void(s0,s1)
void ConstructSphere_004A2DF0(CSphere_t* dest, const CSphere_t* source);
// @abi 0x004EA650 void(s0,s1)
void CopyPair_004EA650(WordPair* dest, const WordPair* source);

// @abi 0x007D0540 void(ecx,s0,s1,s2,s3)
void VectorInsert4_007D0540(StdVector<word_t>* self, StdVectorIterator<word_t>* result, StdVector<word_t>* container,
                            word_t* position, const word_t* value);
// @abi 0x007D0610 void(ecx,s0,s1,s2,s3)
void VectorInsertPlane_007D0610(StdVector<PedSpaceTriangle_t>* self, StdVectorIterator<PedSpaceTriangle_t>* result,
                                StdVector<PedSpaceTriangle_t>* container, PedSpaceTriangle_t* position,
                                const PedSpaceTriangle_t* value);
// @abi 0x007D20F0 void(ecx,s0,s1,s2,s3)
void VectorInsert8_007D20F0(StdVector<WordPair>* self, StdVectorIterator<WordPair>* result, StdVector<WordPair>* container,
                            WordPair* position, const WordPair* value);

// @abi 0x007AA2E0 eax(ecx,s0,s1,s2)
StdString* string_assign_007AA2E0(StdString* self, const StdString* other, uint32_t from, uint32_t count);
// @abi 0x007AA460 eax(ecx,s0,s1)
StdString* string_assign_007AA460(StdString* self, const char* text, uint32_t length);
// @abi 0x00618631 eax(ecx)
StdException* exception_Ctor_00618631(StdException* self);
// @abi 0x00618642 eax(ecx,s0)
StdException* exception_00618642(StdException* self, const char* const* message);
// @abi 0x00618964 void(s0,s1)
void _CxxThrowException_00618964(void* object, const void* throwInfo);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

extern uint8_t vt_std_bad_alloc_0063BC58[];
extern uint8_t vt_std_logic_error_0063BC74[];
extern uint8_t vt_std_length_error_0063BD08[];
extern uint8_t g_ThrowInfoBadAlloc_00681288[];
extern uint8_t g_ThrowInfoLengthError_006813C0[];
}

// ---- std::vector of PedSpaceTriangle_t ------------------------------------------------------------

// Copies a range; returns the end of the copy.
// @fn 0x007CFF80 eax(s0,s1,s2)
extern "C" PedSpaceTriangle_t* MovePedSpaceTriangles_007CFF80(const PedSpaceTriangle_t* first, const PedSpaceTriangle_t* last,
                                                              PedSpaceTriangle_t* dest)
{
    CopyPedSpaceTriangles_004A1A60(first, last, dest);
    return dest + (last - first);
}

// Copies a range to the storage that ends at destEnd, last element first; returns the new start.
// @fn 0x004A3E70 eax(s0,s1,s2)
extern "C" PedSpaceTriangle_t* MoveBackwardPedSpaceTriangles_004A3E70(const PedSpaceTriangle_t* first,
                                                                      const PedSpaceTriangle_t* last, PedSpaceTriangle_t* destEnd)
{
    CopyBackwardPedSpaceTriangles_004A1B70(first, last, destEnd);
    return destEnd - (last - first);
}

// Copies a range into raw storage; returns the end of the copy.
// @fn 0x007D0050 eax(s0,s1,s2,s3)
extern "C" PedSpaceTriangle_t* UninitializedCopyPlanes_007D0050(const PedSpaceTriangle_t* first, const PedSpaceTriangle_t* last,
                                                                PedSpaceTriangle_t* dest, void* /*allocator*/)
{
    for (; first != last; first++, dest++) {
        ConstructPedSpaceTriangle_004A2DB0(dest, first);
    }
    return dest;
}

// Copies a range into raw storage; returns the end of the copy.
// @fn 0x00461460 eax(ecx,s0,s1,s2)
extern "C" PedSpaceTriangle_t* UninitCopyPlanesWrapper_00461460(StdVector<PedSpaceTriangle_t>* self, const PedSpaceTriangle_t* first,
                                                                const PedSpaceTriangle_t* last, PedSpaceTriangle_t* dest)
{
    return UninitializedCopyPlanes_007D0050(first, last, dest, self);
}

// Fills raw storage with copies of one triangle.
// @fn 0x007D0170 void(s0,s1,s2,s3)
extern "C" void UninitializedFillPlanes_007D0170(PedSpaceTriangle_t* dest, uint32_t count, const PedSpaceTriangle_t* value,
                                                 void* /*allocator*/)
{
    for (; count > 0; count--, dest++) {
        ConstructPedSpaceTriangle_004A2DB0(dest, value);
    }
}

// Fills raw storage with copies of one triangle; returns the end of the filled part.
// @fn 0x0041E580 eax(ecx,s0,s1,s2)
extern "C" PedSpaceTriangle_t* FillNPlanes_0041E580(StdVector<PedSpaceTriangle_t>* self, PedSpaceTriangle_t* dest, uint32_t count,
                                                    const PedSpaceTriangle_t* value)
{
    UninitializedFillPlanes_007D0170(dest, count, value, self);
    return dest + count;
}

// Appends one triangle, growing the storage if it is full.
// @fn 0x007D07D0 void(ecx,s0)
extern "C" void VectorPushBackPlane_007D07D0(StdVector<PedSpaceTriangle_t>* self, const PedSpaceTriangle_t* value)
{
    PedSpaceTriangle_t* first = self->first;
    uint32_t size = first ? (uint32_t)(self->last - first) : 0;
    if (first && size < (uint32_t)(self->end - first)) {
        PedSpaceTriangle_t* slot = self->last;
        UninitializedFillPlanes_007D0170(slot, 1, value, self);
        self->last = slot + 1;
        return;
    }

    PedSpaceTriangle_t* position = self->last;
    if (first > position) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<PedSpaceTriangle_t> inserted;
    VectorInsertPlane_007D0610(self, &inserted, self, position, value);
}

// ---- std::vector of CSphere_t -----------------------------------------------------------------------

// Copies a range; returns the end of the copy.
// @fn 0x007CFFE0 eax(s0,s1,s2)
extern "C" CSphere_t* MoveSpheres_007CFFE0(const CSphere_t* first, const CSphere_t* last, CSphere_t* dest)
{
    CopySpheres_004A1AD0(first, last, dest);
    return dest + (last - first);
}

// Copies a range to the storage that ends at destEnd, last element first; returns the new start.
// @fn 0x007CFEB0 eax(s0,s1,s2)
extern "C" CSphere_t* MoveBackwardSpheres_007CFEB0(const CSphere_t* first, const CSphere_t* last, CSphere_t* destEnd)
{
    CopyBackwardSpheres_004A1BE0(first, last, destEnd);
    return destEnd - (last - first);
}

// Copies a range to the storage that ends at destEnd, last element first; returns the new start.
// @fn 0x00436770 eax(s0,s1,s2)
extern "C" CSphere_t* CopyBackwardSpheresWrapper_00436770(const CSphere_t* first, const CSphere_t* last, CSphere_t* destEnd)
{
    return MoveBackwardSpheres_007CFEB0(first, last, destEnd);
}

// Copies a range into raw storage; returns the end of the copy.
// @fn 0x007D00E0 eax(s0,s1,s2,s3)
extern "C" CSphere_t* UninitializedCopySpheres_007D00E0(const CSphere_t* first, const CSphere_t* last, CSphere_t* dest,
                                                        void* /*allocator*/)
{
    for (; first != last; first++, dest++) {
        ConstructSphere_004A2DF0(dest, first);
    }
    return dest;
}

// Copies a range into raw storage; returns the end of the copy.
// @fn 0x00489C70 eax(ecx,s0,s1,s2)
extern "C" CSphere_t* UninitCopySpheresWrapper_00489C70(StdVector<CSphere_t>* self, const CSphere_t* first, const CSphere_t* last,
                                                        CSphere_t* dest)
{
    return UninitializedCopySpheres_007D00E0(first, last, dest, self);
}

// Fills raw storage with copies of one sphere.
// @fn 0x007D01F0 void(s0,s1,s2,s3)
extern "C" void UninitializedFillSpheres_007D01F0(CSphere_t* dest, uint32_t count, const CSphere_t* value, void* /*allocator*/)
{
    for (; count > 0; count--, dest++) {
        ConstructSphere_004A2DF0(dest, value);
    }
}

// Fills raw storage with copies of one sphere; returns the end of the filled part.
// @fn 0x00441320 eax(ecx,s0,s1,s2)
extern "C" CSphere_t* FillNSpheres_00441320(StdVector<CSphere_t>* self, CSphere_t* dest, uint32_t count, const CSphere_t* value)
{
    UninitializedFillSpheres_007D01F0(dest, count, value, self);
    return dest + count;
}

// ---- std::vector of words (pointers) ------------------------------------------------------------------

// Frees the storage of a vector, whatever its element type, and leaves it empty.
// @fn 0x007CFF20 void(ecx)
extern "C" void VectorFree_007CFF20(StdVector<word_t>* self)
{
    if (self->first) {
        Mem_Free_00580EF0(self->first);
    }
    self->first = nullptr;
    self->last = nullptr;
    self->end = nullptr;
}

// Fills `count` words with one value; returns the end of the filled part.
// @fn 0x004A4010 eax(s0,s1,s2)
extern "C" word_t* FillN4_004A4010(word_t* first, uint32_t count, const word_t* value)
{
    word_t* dest = first;
    for (uint32_t left = count; left > 0; left--) {
        *dest++ = *value;
    }
    return first + count;
}

// Appends one word, growing the storage if it is full.
// @fn 0x004ACA20 void(ecx,s0)
extern "C" void VectorPushBack4_004ACA20(StdVector<word_t>* self, const word_t* value)
{
    word_t* first = self->first;
    uint32_t size = first ? (uint32_t)(self->last - first) : 0;
    if (first && size < (uint32_t)(self->end - first)) {
        word_t* slot = self->last;
        *slot = *value;
        self->last = slot + 1;
        return;
    }

    word_t* position = self->last;
    if (first > position) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<word_t> inserted;
    VectorInsert4_007D0540(self, &inserted, self, position, value);
}

// std::remove_copy to a checked iterator: copies the words that differ from *value to `dest` and
// returns the iterator behind the last one copied.
// @fn 0x004E5B50 eax(s0,s1,s2,s3,s4,s5)
extern "C" StdVectorIterator<word_t>* Vector_RemoveCopy_004E5B50(StdVectorIterator<word_t>* result, const word_t* first,
                                                                 const word_t* last, StdVector<word_t>* container, word_t* dest,
                                                                 const word_t* value)
{
    for (; first != last; first++) {
        if (*first == *value) {
            continue;
        }
        // Checks of the iterator's ++ and then of its *.
        word_t* slot = dest;
        if (!container) {
            _invalid_parameter_noinfo_00618954();
        }
        if (dest >= container->last) {
            _invalid_parameter_noinfo_00618954();
        }
        dest++;
        if (!container) {
            _invalid_parameter_noinfo_00618954();
        }
        if (slot >= container->last) {
            _invalid_parameter_noinfo_00618954();
        }
        *slot = *first;
    }
    result->position = dest;
    result->container = container;
    return result;
}

// std::remove on checked iterators: closes the gaps left by the words equal to *value and returns
// the iterator behind the words that stay.
// @fn 0x004E66C0 eax(s0,s1,s2,s3,s4,s5)
extern "C" StdVectorIterator<word_t>* Vector_Remove_004E66C0(StdVectorIterator<word_t>* result, StdVector<word_t>* firstContainer,
                                                             word_t* first, StdVector<word_t>* lastContainer, word_t* last,
                                                             const word_t* value)
{
    word_t* found = first;
    while (found != last && *found != *value) {
        found++;
    }

    if (!firstContainer || firstContainer != lastContainer) {
        _invalid_parameter_noinfo_00618954();
    }
    if (found == last) {
        result->container = firstContainer;
        result->position = found;
        return result;
    }
    if (!firstContainer) {
        _invalid_parameter_noinfo_00618954();
    }
    if (found >= firstContainer->last) {
        _invalid_parameter_noinfo_00618954();
    }
    Vector_RemoveCopy_004E5B50(result, found + 1, last, firstContainer, found, value);
    return result;
}

// Finds an int in a range; returns `last` if it is not there.
// @fn 0x00509520 eax(s0,s1,s2)
extern "C" const int32_t* FindInt_00509520(const int32_t* first, const int32_t* last, const int32_t* value)
{
    while (first != last && *first != *value) {
        first++;
    }
    return first;
}

// ---- std::vector of two-word elements -------------------------------------------------------------------

// Fills raw storage with copies of one pair.
// @fn 0x007D1C80 void(s0,s1,s2,s3)
extern "C" void UninitializedFill8_007D1C80(WordPair* dest, uint32_t count, const WordPair* value, void* /*allocator*/)
{
    for (; count > 0; count--, dest++) {
        CopyPair_004EA650(dest, value);
    }
}

// Fills raw storage with copies of one pair; returns the end of the filled part.
// @fn 0x007D1E30 eax(ecx,s0,s1,s2)
extern "C" WordPair* FillN8_007D1E30(StdVector<WordPair>* self, WordPair* dest, uint32_t count, const WordPair* value)
{
    UninitializedFill8_007D1C80(dest, count, value, self);
    return dest + count;
}

// Appends one pair, growing the storage if it is full.
// @fn 0x007D21D0 void(ecx,s0)
extern "C" void VectorPushBack8_007D21D0(StdVector<WordPair>* self, const WordPair* value)
{
    WordPair* first = self->first;
    uint32_t size = first ? (uint32_t)(self->last - first) : 0;
    if (first && size < (uint32_t)(self->end - first)) {
        WordPair* slot = self->last;
        UninitializedFill8_007D1C80(slot, 1, value, self);
        self->last = slot + 1;
        return;
    }

    WordPair* position = self->last;
    if (first > position) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<WordPair> inserted;
    VectorInsert8_007D20F0(self, &inserted, self, position, value);
}

// Copies a range to the storage that ends at destEnd, last pair first; returns the new start.
// @fn 0x005123D0 eax(s0,s1,s2)
extern "C" WordPair* CopyBackwardPairs_005123D0(const WordPair* first, const WordPair* last, WordPair* destEnd)
{
    while (last != first) {
        --last;
        --destEnd;
        destEnd->first = last->first;
        destEnd->second = last->second;
    }
    return destEnd;
}

// ---- Arrays of a hierarchy (matrices and keys) ------------------------------------------------------------

// Copies a range of matrices; returns the end of the copy.
// @fn 0x004ADF50 eax(s0,s1,s2)
extern "C" Matrix* CopyMatrices_004ADF50(const Matrix* first, const Matrix* last, Matrix* dest)
{
    for (; first != last; first++, dest++) {
        *dest = *first;
    }
    return dest;
}

// Copies a range of matrices; returns the end of the copy.
// @fn 0x007D16C0 eax(s0,s1,s2)
extern "C" Matrix* MoveMatrices_007D16C0(const Matrix* first, const Matrix* last, Matrix* dest)
{
    CopyMatrices_004ADF50(first, last, dest);
    return dest + (last - first);
}

// Copies a range of 0x20-byte hierarchy keys; returns the end of the copy.
// @fn 0x004AE390 eax(s0,s1,s2)
extern "C" HierarchyKey_t* CopyStructs20_004AE390(const HierarchyKey_t* first, const HierarchyKey_t* last, HierarchyKey_t* dest)
{
    for (; first != last; first++, dest++) {
        *dest = *first;
    }
    return dest;
}

// Copies a range of 0x20-byte hierarchy keys; returns the end of the copy.
// @fn 0x007D1720 eax(s0,s1,s2)
extern "C" HierarchyKey_t* MoveStructs20_007D1720(const HierarchyKey_t* first, const HierarchyKey_t* last, HierarchyKey_t* dest)
{
    CopyStructs20_004AE390(first, last, dest);
    return dest + (last - first);
}

// ---- std::list of pointers -----------------------------------------------------------------------------------

// Copy constructs a pointer in raw storage.
// @fn 0x004CFA20 void(s0,s1)
extern "C" void ConstructPointer_004CFA20(void** dest, void* const* source)
{
    if (dest) {
        *dest = *source;
    }
}

// Allocates a list node and links it one way: its neighbours are not changed yet.
// @fn 0x007D8350 eax(ecx,s0,s1,s2)
extern "C" StdListNode* List_BuyNode_007D8350(StdList* /*self*/, StdListNode* next, StdListNode* prev, void* const* value)
{
    // The original tests the address of each field for null, but would crash on a null node anyway.
    StdListNode* node = (StdListNode*)Mem_Alloc_00580ED0(sizeof(StdListNode));
    node->next = next;
    node->prev = prev;
    ConstructPointer_004CFA20(&node->value, value);
    return node;
}

// Frees every node of the list, the sentinel too.
// @fn 0x004CFAF0 void(ecx)
extern "C" void List_Destroy_004CFAF0(StdList* self)
{
    StdListNode* node = self->head->next;
    self->head->next = self->head;
    self->head->prev = self->head;
    self->size = 0;
    while (node != self->head) {
        StdListNode* next = node->next;
        Mem_Free_00580EF0(node);
        node = next;
    }
    Mem_Free_00580EF0(self->head);
    self->head = nullptr;
}

// Adds to the list's element count, or throws std::length_error if it would get too large.
// @fn 0x007D8520 void(ecx,s0)
extern "C" void List_IncSize_007D8520(StdList* self, uint32_t count)
{
    if (kMaxListSize - self->size < count) {
        StdString message;
        message.capacity = kStringInPlaceCapacity;
        message.length = 0;
        message.text.inPlace[0] = '\0';
        string_assign_007AA460(&message, "list<T> too long", 16);

        StdLogicError error;
        exception_Ctor_00618631(&error.base);
        error.base.vtable = vt_std_logic_error_0063BC74;
        error.message.capacity = kStringInPlaceCapacity;
        error.message.length = 0;
        error.message.text.inPlace[0] = '\0';
        string_assign_007AA2E0(&error.message, &message, 0, kStringToEnd);
        error.base.vtable = vt_std_length_error_0063BD08;
        _CxxThrowException_00618964(&error, g_ThrowInfoLengthError_006813C0);
        return;  // never reached
    }
    self->size += count;
}

// ---- 16-bit elements --------------------------------------------------------------------------------------------

// Allocates an array of 16-bit values, or throws std::bad_alloc if its size does not fit in 32 bits.
// The second word is the library's placement hint, always unused.
// @fn 0x00533AB0 eax(s0,s1)
extern "C" uint16_t* Alloc16_00533AB0(uint32_t count, word_t /*hint*/)
{
    if (count > 0 && 0xFFFFFFFFu / count < sizeof(uint16_t)) {
        const char* message = nullptr;
        StdException error;
        exception_00618642(&error, &message);
        error.vtable = vt_std_bad_alloc_0063BC58;
        _CxxThrowException_00618964(&error, g_ThrowInfoBadAlloc_00681288);
        return nullptr;  // never reached
    }
    return (uint16_t*)Mem_Alloc_00580ED0(count * (uint32_t)sizeof(uint16_t));
}

// Copy constructs a 16-bit value in raw storage.
// @fn 0x005344D0 void(s0,s1)
extern "C" void Construct16_005344D0(uint16_t* dest, const uint16_t* source)
{
    if (dest) {
        *dest = *source;
    }
}

// ---- Entity list ---------------------------------------------------------------------------------------------------

// Moves the list's own iterator to the start; returns the first entity, null if the list is empty.
// @fn 0x007D8970 eax(ecx)
extern "C" CEntity* EntityList_t_First_007D8970(EntityList_t* self)
{
    CEntity** begin = self->begin;
    if (begin > self->end) {
        _invalid_parameter_noinfo_00618954();
    }
    self->iterPos = begin;

    CEntity** end = self->end;
    self->iterOwner = self;
    if (self->begin > end) {
        _invalid_parameter_noinfo_00618954();
    }

    if (!self->iterOwner || self->iterOwner != self) {
        _invalid_parameter_noinfo_00618954();
    }
    if (self->iterPos == end) {
        return nullptr;
    }
    if (!self->iterOwner) {
        _invalid_parameter_noinfo_00618954();
    }
    if (self->iterPos >= ((EntityList_t*)self->iterOwner)->end) {
        _invalid_parameter_noinfo_00618954();
    }
    return *self->iterPos;
}

// ---- Linked lists ----------------------------------------------------------------------------------------------------

// Takes a node out of the list and frees it. A list iterator on that node moves to the next one.
// @fn 0x004EBA80 void(ecx,s0)
extern "C" void LinkedList_t_Remove_004EBA80(LinkedList_t* self, LinkedListNode_t* node)
{
    self->count--;
    if (node == self->iter) {
        self->iter = self->iter->next;
    }
    if (node == self->head) {
        self->head = node->next;
    }
    if (node == self->tail) {
        self->tail = node->prev;
    }
    if (node->prev) {
        node->prev->next = node->next;
    }
    if (node->next) {
        node->next->prev = node->prev;
    }
    Mem_Free_00580EF0(node);
}

// Removes the iterator's current node from its list, remembering the neighbours to go on from.
// @fn 0x004E60A0 void(ecx)
extern "C" void LinkedListIterator_t_RemoveCurrent_004E60A0(LinkedListIterator_t* self)
{
    LinkedListNode_t* node = self->current;
    if (node) {
        self->prev = node->prev;
        self->next = node->next;
        LinkedList_t_Remove_004EBA80(self->list, node);
        self->current = nullptr;
    }
}

// Finds the act of the given type in a chain of acts, null if there is none.
// @fn 0x0051D390 eax(s0,s1)
extern "C" CPedAct* FindInList_0051D390(CPedAct* first, int32_t type)
{
    for (CPedAct* act = first; act; act = act->subAct) {
        if (act->m_type == type) {
            return act;
        }
    }
    return nullptr;
}

// Moves a node from this list to the end of another one; returns the node (the other list's tail).
// @fn 0x0052D590 eax(ecx,s0,s1)
extern "C" PtrListNode_t* PtrList_t_MoveNodeTo_0052D590(PtrList_t* self, PtrListNode_t* node, PtrList_t* dest)
{
    if (node == self->cursor) {
        self->cursor = self->cursor->next;
    }
    if (node == self->head) {
        self->head = node->next;
    }
    if (node == self->tail) {
        self->tail = node->prev;
    }
    if (node->prev) {
        node->prev->next = node->next;
    }
    if (node->next) {
        node->next->prev = node->prev;
    }
    self->count--;

    if (dest->count == 0) {
        dest->tail = node;
        dest->head = node;
        node->next = nullptr;
        node->prev = nullptr;
    } else {
        PtrListNode_t* oldTail = dest->tail;
        dest->tail = node;
        node->next = nullptr;
        dest->tail->prev = oldTail;
        oldTail->next = dest->tail;
    }
    dest->count++;
    return dest->tail;
}

// Whether the node is in the list.
// @fn 0x0052D620 eax(ecx,s0)
extern "C" int32_t PtrList_t_Contains_0052D620(PtrList_t* self, PtrListNode_t* node)
{
    for (PtrListNode_t* it = self->head; it; it = it->next) {
        if (it == node) {
            return 1;
        }
        if (it == self->tail) {
            break;
        }
    }
    return 0;
}
