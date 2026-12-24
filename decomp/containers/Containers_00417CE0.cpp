// Container helpers: inserting into the sorted key/value array, walking the linked lists, the AI's
// circular node queue, and pieces of std::vector, std::string and std::logic_error that the compiler
// generated for the path finding graph and for CPedSpace (triangles and spheres near a ped).
//
// The std::vector helpers of the original also forward words nobody reads (the allocator, a
// repeated argument, an empty tag object). Where the original has an exception frame, its handler
// only cleans up after a throwing copy; that part is not written out.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/LinkedListIterator_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/PedSpaceTriangle_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SortedArray_t.h"
#include "mh2/classes/StreamRequestQueue_t.h"
#include "mh2/classes/cAI_NodeQueue_t.h"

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

// 16-byte heap element, ordered by its second word.
struct HeapEntry {
    word_t words[4];
};
MH2_SIZE(HeapEntry, 0x10);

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
    kStringInPlace = 16,          // a std::string with a smaller capacity keeps its text in place
    kStringToEnd = 0xFFFFFFFFu,   // std::string::npos
    kMaxVectorWords = 0x3FFFFFFF  // std::vector::max_size for 4-byte elements
};

// With fewer entries than this a sorted array is searched from the start, otherwise by halving.
enum { kLinearSearchBelow = 12 };

// ---- Other functions and data -------------------------------------------------------------------

extern "C" {
// @abi 0x00415930 eax(ecx,s0)
int32_t SortedArray_t_CanInsertFloat_00415930(SortedArray_t* self, float key);
// @abi 0x00416A90 void(ecx,s0,s1,s2,s3)
void SortedArray_t_FindIndexFloat_00416A90(SortedArray_t* self, float key, uint16_t* outIndex, uint32_t from, uint32_t to);
// @abi 0x00415980 void(ecx,s0,s1,s2:w,s3:w)
void SortedArray_t_LinearFindFloat_00415980(SortedArray_t* self, float key, uint16_t* outIndex, uint16_t from, uint16_t to);
// @abi 0x004168E0 void(ecx,s0,s1,s2:w)
void SortedArray_t_InsertAtFloat_004168E0(SortedArray_t* self, word_t value, float key, uint16_t index);
// @abi 0x004C2940 eax(ecx,s0:b,s1)
int32_t SortedArray_t_GetInsertIndexByte_004C2940(SortedArray_t* self, uint8_t key, uint16_t* outIndex);
// @abi 0x0042D200 void(ecx,s0,s1:b,s2:w)
void SortedArray_t_InsertAtByte_0042D200(SortedArray_t* self, word_t value, uint8_t key, uint16_t index);

// @abi 0x00582810 eax(s0,s1,s2)
Vec4* CopyBackwardVec4_00582810(const Vec4* first, const Vec4* last, Vec4* destEnd);
// @abi 0x007A9D30 eax(s0,s1,s2,s3)
Vec4* UninitializedCopy16_007A9D30(const Vec4* first, const Vec4* last, Vec4* dest, void* allocator);
// @abi 0x00582C20 void(s0,s1,s2,s3,s4,s5:b)
void UninitFillVec4_00582C20(Vec4* dest, uint32_t count, const Vec4* value, void* allocator, const Vec4* valueTag,
                             uint8_t tag);
// @abi 0x004AF010 eax(ecx,s0,s1,s2,s3)
StdVectorIterator<Vec4>* vector_insert_004AF010(StdVector<Vec4>* self, StdVectorIterator<Vec4>* result,
                                                StdVector<Vec4>* container, Vec4* position, const Vec4* value);
// @abi 0x005C2470 eax(ecx,s0,s1,s2,s3,s4)
StdVectorIterator<word_t>* VectorEraseRange_005C2470(StdVector<word_t>* self, StdVectorIterator<word_t>* result,
                                                     StdVector<word_t>* firstContainer, word_t* first,
                                                     StdVector<word_t>* lastContainer, word_t* last);
// @abi 0x007A9B90 void(s0,s1,s2,s3:4,s7)
void _Push_heap_007A9B90(HeapEntry* first, int32_t hole, int32_t top, HeapEntry value, word_t compare);
// @abi 0x004195E0 void()
void vector__Xlen_004195E0();

// @abi 0x007AA2E0 eax(ecx,s0,s1,s2)
StdString* string_assign_007AA2E0(StdString* self, const StdString* other, uint32_t from, uint32_t count);
// @abi 0x007AA460 eax(ecx,s0,s1)
StdString* string_assign_007AA460(StdString* self, const char* text, uint32_t length);

// @abi 0x00618631 eax(ecx)
StdException* exception_Ctor_00618631(StdException* self);
// @abi 0x00618642 eax(ecx,s0)
StdException* exception_00618642(StdException* self, const char* const* message);
// @abi 0x006186E8 void(ecx)
void exception_Dtor_006186E8(StdException* self);
// @abi 0x00618964 void(s0,s1)
void _CxxThrowException_00618964(void* object, const void* throwInfo);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x006185D6 eax(s0,s1,s2,s3)
int32_t _memmove_s_006185D6(void* dest, uint32_t destSize, const void* source, uint32_t count);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x00584790 void(ecx)
void StreamRequestQueue_t_Reset_00584790(StreamRequestQueue_t* self);
// @abi 0x007B7970 eax(ecx,s0)
PtrListNode_t* cLinkedList_t_Append_007B7970(PtrList_t* self, void* data);

extern uint8_t vt_std_bad_alloc_0063BC58[];
extern uint8_t vt_std_logic_error_0063BC74[];
extern uint8_t g_ThrowInfoBadAlloc_00681288[];
}

// ---- Sorted array -------------------------------------------------------------------------------

// Finds where a float key belongs. Returns 0 if the array has no room for it.
// @fn 0x00417CE0 eax(ecx,s0,s1)
extern "C" int32_t SortedArray_t_GetInsertIndexFloat_00417CE0(SortedArray_t* self, float key, uint16_t* outIndex)
{
    *outIndex = 0;
    if (self->Capacity == 0 || !SortedArray_t_CanInsertFloat_00415930(self, key)) {
        return 0;
    }
    if (self->Count == 0) {
        *outIndex = 0;
    } else if (self->Count >= kLinearSearchBelow) {
        SortedArray_t_FindIndexFloat_00416A90(self, key, outIndex, 0, 0);
    } else {
        SortedArray_t_LinearFindFloat_00415980(self, key, outIndex, 0, 0);
    }
    return 1;
}

// Inserts a value under a byte key, if there is room.
// @fn 0x007AA200 void(ecx,s0,s1:b)
extern "C" void SortedArray_t_InsertByteKey_007AA200(SortedArray_t* self, word_t value, uint8_t key)
{
    uint16_t index = 0;
    if (SortedArray_t_GetInsertIndexByte_004C2940(self, key, &index)) {
        SortedArray_t_InsertAtByte_0042D200(self, value, key, index);
    }
}

// Inserts a value under a float key, if there is room.
// @fn 0x00417DD0 void(ecx,s0,s1)
extern "C" void SortedArray_t_InsertFloatKey_00417DD0(SortedArray_t* self, word_t value, float key)
{
    uint16_t index = 0;
    if (SortedArray_t_GetInsertIndexFloat_00417CE0(self, key, &index)) {
        SortedArray_t_InsertAtFloat_004168E0(self, value, key, index);
    }
}

// ---- std::vector of 16-byte elements ------------------------------------------------------------

// Copies a range to the storage that ends at destEnd, last element first; returns the new start.
// @fn 0x00438C80 eax(s0,s1,s2)
extern "C" Vec4* vector_CopyBackward16_00438C80(const Vec4* first, const Vec4* last, Vec4* destEnd)
{
    return CopyBackwardVec4_00582810(first, last, destEnd);
}

// Copies a range into raw storage; returns the end of the copy.
// @fn 0x007AA670 eax(ecx,s0,s1,s2)
extern "C" Vec4* UninitializedCopy16_007AA670(StdVector<Vec4>* self, const Vec4* first, const Vec4* last, Vec4* dest)
{
    return UninitializedCopy16_007A9D30(first, last, dest, self);
}

// Appends one element, growing the storage if it is full.
// @fn 0x00419CE0 void(ecx,s0)
extern "C" void vector_push_back_00419CE0(StdVector<Vec4>* self, const Vec4* value)
{
    Vec4* first = self->first;
    uint32_t size = first ? (uint32_t)(self->last - first) : 0;
    if (first && size < (uint32_t)(self->end - first)) {
        Vec4* slot = self->last;
        UninitFillVec4_00582C20(slot, 1, value, self, value, 0);
        self->last = slot + 1;
        return;
    }

    Vec4* position = self->last;
    if (first > position) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<Vec4> inserted;
    vector_insert_004AF010(self, &inserted, self, position, value);
}

// std::push_heap on checked iterators: moves the last element of the range up to its place.
// @fn 0x0041A64C void(s0,s1,s2,s3,s4)
extern "C" void push_heap_0041A64C(StdVector<HeapEntry>* firstContainer, HeapEntry* first,
                                   StdVector<HeapEntry>* lastContainer, HeapEntry* last, word_t compare)
{
    if (!firstContainer || firstContainer != lastContainer) {
        _invalid_parameter_noinfo_00618954();
    }
    if (first == last) {
        return;
    }
    if (!lastContainer) {
        _invalid_parameter_noinfo_00618954();
    }
    if (last <= lastContainer->first) {
        _invalid_parameter_noinfo_00618954();
    }
    HeapEntry* added = last - 1;
    int32_t hole = (int32_t)(added - first);
    if (hole > 0) {
        _Push_heap_007A9B90(first, hole, 0, *added, compare);
    }
}

// ---- std::vector of words (pointers) --------------------------------------------------------------

// Allocates an array of words, or throws std::bad_alloc if its size does not fit in 32 bits.
// The second word is the library's placement hint, always unused.
// @fn 0x004A18B0 eax(s0,s1)
extern "C" word_t* AllocateArray4_004A18B0(uint32_t count, word_t /*hint*/)
{
    if (count > 0 && 0xFFFFFFFFu / count < sizeof(word_t)) {
        const char* message = nullptr;
        StdException error;
        exception_00618642(&error, &message);
        error.vtable = vt_std_bad_alloc_0063BC58;
        _CxxThrowException_00618964(&error, g_ThrowInfoBadAlloc_00681288);
        return nullptr;  // never reached
    }
    return (word_t*)Mem_Alloc_00580ED0(count * sizeof(word_t));
}

// Gives an empty vector storage for a number of words. Returns false if none were asked for.
// @fn 0x007AA710 al(ecx,s0)
extern "C" bool vector__Buy_007AA710(StdVector<word_t>* self, uint32_t count)
{
    self->first = nullptr;
    self->last = nullptr;
    self->end = nullptr;
    if (count == 0) {
        return false;
    }
    if (count > kMaxVectorWords) {
        vector__Xlen_004195E0();  // throws std::length_error
    }
    word_t* storage = AllocateArray4_004A18B0(count, 0);
    self->first = storage;
    self->last = storage;
    self->end = storage + count;
    return true;
}

// Number of whole words between two addresses. Written as a shift, like the original, so that a stray odd
// byte is dropped (a C++ pointer difference may assume there is none).
static inline int32_t WordCount(const word_t* first, const word_t* last)
{
    return (int32_t)((uintptr_t)last - (uintptr_t)first) >> 2;
}

// Moves a range to dest, which may overlap it; returns the end of the copy. The first and third
// words are the containers of the two checked iterators.
// @fn 0x007AA5E0 eax(s0,s1,s2,s3,s4)
extern "C" word_t* MoveBackN4_007AA5E0(void* /*firstContainer*/, const word_t* first, void* /*lastContainer*/,
                                       const word_t* last, word_t* dest)
{
    int32_t count = WordCount(first, last);
    uint32_t size = (uint32_t)(count * sizeof(word_t));
    if (count != 0) {
        _memmove_s_006185D6(dest, size, first, size);
    }
    return dest + count;
}

// Moves a range to dest, which may overlap it; returns the end of the copy.
// @fn 0x004A35D0 eax(s0,s1,s2)
extern "C" word_t* MoveN4_004A35D0(const word_t* first, const word_t* last, word_t* dest)
{
    int32_t count = WordCount(first, last);
    uint32_t size = (uint32_t)(count * sizeof(word_t));
    if (count > 0) {
        _memmove_s_006185D6(dest, size, first, size);
    }
    return dest + count;
}

// Moves a range so that it ends at destEnd; returns the start of the copy.
// @fn 0x007AAB30 eax(s0,s1,s2)
extern "C" word_t* MoveBackwardN4_007AAB30(const word_t* first, const word_t* last, word_t* destEnd)
{
    int32_t count = WordCount(first, last);
    uint32_t size = (uint32_t)(count * sizeof(word_t));
    word_t* dest = destEnd - count;
    if (count > 0) {
        _memmove_s_006185D6(dest, size, first, size);
    }
    return dest;
}

// Fills a range with one value.
// @fn 0x0041B170 void(s0,s1,s2)
extern "C" void FillN4_0041B170(word_t* first, word_t* last, const word_t* value)
{
    for (; first != last; first++) {
        *first = *value;
    }
}

// Returns a checked iterator to the first element.
// @fn 0x007AA9C0 eax(ecx,s0)
extern "C" StdVectorIterator<word_t>* vector_begin_007AA9C0(StdVector<word_t>* self, StdVectorIterator<word_t>* result)
{
    word_t* first = self->first;
    bool valid = first <= self->last;
    result->container = nullptr;
    if (!valid) {
        _invalid_parameter_noinfo_00618954();
    }
    result->container = self;
    result->position = first;
    return result;
}

// Removes every element and keeps the storage.
// @fn 0x0044AA40 void(ecx)
extern "C" void vector_clear_0044AA40(StdVector<word_t>* self)
{
    word_t* last = self->last;
    if (self->first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    word_t* first = self->first;
    if (first > self->last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<word_t> next;
    VectorEraseRange_005C2470(self, &next, self, first, self, last);
}

// iterator - count, checked against the bounds of the vector.
// @fn 0x007B9F00 eax(ecx,s0,s1)
extern "C" StdVectorIterator<word_t>* VectorIteratorSubtract_007B9F00(const StdVectorIterator<word_t>* self,
                                                                    StdVectorIterator<word_t>* result, int32_t count)
{
    word_t* position = self->position;
    StdVector<word_t>* container = self->container;
    if (!container) {
        _invalid_parameter_noinfo_00618954();
    }
    position -= count;
    if (position > container->last || position < container->first) {
        _invalid_parameter_noinfo_00618954();
    }
    result->position = position;
    result->container = container;
    return result;
}

// Frees a vector's storage and leaves it empty.
static inline void FreeVector(StdVector<word_t>* vector)
{
    if (vector->first) {
        Mem_Free_00580EF0(vector->first);
    }
    vector->first = nullptr;
    vector->last = nullptr;
    vector->end = nullptr;
}

// Destroys one vector inside a vector of vectors.
// @fn 0x00411870 void(s0)
extern "C" void DestroyVectorAt_00411870(StdVector<word_t>* vector)
{
    FreeVector(vector);
}

// Destroys a range of vectors.
// @fn 0x0044F420 void(s0,s1)
extern "C" void DestroyVectorRange_0044F420(StdVector<word_t>* first, StdVector<word_t>* last)
{
    for (; first != last; first++) {
        FreeVector(first);
    }
}

// The same as a member of the outer vector.
// @fn 0x00454010 void(s0,s1)
extern "C" void DestroyVectorRangeWrapper_00454010(StdVector<word_t>* first, StdVector<word_t>* last)
{
    DestroyVectorRange_0044F420(first, last);
}

// ---- std::string and std::logic_error -------------------------------------------------------------

// Makes a string empty without freeing what it held.
static inline void InitString(StdString* string)
{
    string->length = 0;
    string->capacity = kStringInPlace - 1;
    string->text.inPlace[0] = 0;
}

// Constructs a string from C text.
// @fn 0x004966A0 eax(ecx,s0)
extern "C" StdString* string_string_004966A0(StdString* self, const char* text)
{
    InitString(self);
    string_assign_007AA460(self, text, (uint32_t)strlen(text));
    return self;
}

// Constructs a std::logic_error with a message.
// @fn 0x007AA6B0 eax(ecx,s0)
extern "C" StdLogicError* logic_error_logic_error_007AA6B0(StdLogicError* self, const StdString* message)
{
    exception_Ctor_00618631(&self->base);
    self->base.vtable = vt_std_logic_error_0063BC74;
    InitString(&self->message);
    string_assign_007AA2E0(&self->message, message, 0, kStringToEnd);
    return self;
}

// Destroys a std::logic_error.
// @fn 0x00418990 void(ecx)
extern "C" void logic_error_Destructor_00418990(StdLogicError* self)
{
    self->base.vtable = vt_std_logic_error_0063BC74;
    if (self->message.capacity >= kStringInPlace) {
        Mem_Free_00580EF0(self->message.text.heap);
    }
    InitString(&self->message);
    exception_Dtor_006186E8(&self->base);
}

// Returns the message of a std::logic_error.
// @fn 0x00417EC0 eax(ecx)
extern "C" const char* logic_error_what_00417EC0(const StdLogicError* self)
{
    return self->message.capacity >= kStringInPlace ? self->message.text.heap : self->message.text.inPlace;
}

// ---- Linked lists -------------------------------------------------------------------------------

// Returns the item under the list's cursor and moves the cursor on; null at the end.
static inline void* TakeNext(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    void* data = node->data;
    list->cursor = node->next;
    return data;
}

// @fn 0x0041AFC0 eax(ecx)
extern "C" void* List_t_GetNext_0041AFC0(PtrList_t* self)
{
    return TakeNext(self);
}

// Moves an iterator to the next node. Without a current node it continues at the node remembered in
// `next`, once.
// @fn 0x00421390 void(ecx)
extern "C" void AdvanceIterator_00421390(LinkedListIterator_t* self)
{
    if (self->current) {
        self->current = self->current->next;
    } else if (LinkedListNode_t* next = self->next) {
        self->next = nullptr;
        self->current = next;
    }
}

// Appends every item of another list. A null item in it ends the copy.
// @fn 0x007CD120 void(ecx,s0)
extern "C" void ListAppendAll_007CD120(PtrList_t* self, PtrList_t* other)
{
    other->cursor = other->head;
    while (void* data = TakeNext(other)) {
        cLinkedList_t_Append_007B7970(self, data);
    }
}

// ---- AI node queue --------------------------------------------------------------------------------
// The queue has the layout of StreamRequestQueue_t, and the linker merged the two Reset functions.

// Allocates the queue's storage, unless it has some.
// @fn 0x007C6670 void(ecx,s0:w)
extern "C" void cAI_NodeQueue_t_AllocData_007C6670(cAI_NodeQueue_t* self, uint16_t capacity)
{
    if (!self->data) {
        self->data = Mem_Alloc_00580ED0(capacity * sizeof(void*));
    }
}

// Frees the queue's storage.
// @fn 0x00448D20 void(ecx)
extern "C" void cAI_NodeQueue_t_FreeData_00448D20(cAI_NodeQueue_t* self)
{
    if (self->data) {
        Mem_Free_00580EF0(self->data);
        self->data = nullptr;
    }
}

// @fn 0x00428480 eax(ecx)
extern "C" cAI_NodeQueue_t* cAI_NodeQueue_t_Constructor_00428480(cAI_NodeQueue_t* self)
{
    self->initialised = 0;
    StreamRequestQueue_t_Reset_00584790((StreamRequestQueue_t*)self);
    return self;
}

// Empties the queue and gives it room for a number of nodes.
// @fn 0x007C6760 void(ecx,s0:w)
extern "C" void cAI_NodeQueue_t_Init_007C6760(cAI_NodeQueue_t* self, uint16_t capacity)
{
    StreamRequestQueue_t_Reset_00584790((StreamRequestQueue_t*)self);
    self->capacity = capacity;
    self->initialised = 1;
    cAI_NodeQueue_t_AllocData_007C6670(self, capacity);
}

// @fn 0x0045E440 void(ecx)
extern "C" void cAI_NodeQueue_t_Destructor_0045E440(cAI_NodeQueue_t* self)
{
    cAI_NodeQueue_t_FreeData_00448D20(self);
    self->initialised = 0;
}

// ---- std::vector of PedSpaceTriangle_t --------------------------------------------------------------

// Assigns a triangle; only the first of the four bytes at +C is used.
static inline void CopyTriangle(PedSpaceTriangle_t* to, const PedSpaceTriangle_t* from)
{
    to->v0 = from->v0;
    to->v1 = from->v1;
    to->v2 = from->v2;
    to->normal.x = from->normal.x;
    to->normal.y = from->normal.y;
    to->normal.z = from->normal.z;
    to->planeDistance = from->planeDistance;
    to->unk_C[0] = from->unk_C[0];
}

// Allocates an array of 0x20-byte elements, or throws std::bad_alloc if its size does not fit in 32 bits.
// The second word is the library's placement hint, always unused.
// @fn 0x004A1910 eax(s0,s1)
extern "C" PedSpaceTriangle_t* AllocateArray32_004A1910(uint32_t count, word_t /*hint*/)
{
    if (count > 0 && 0xFFFFFFFFu / count < sizeof(PedSpaceTriangle_t)) {
        const char* message = nullptr;
        StdException error;
        exception_00618642(&error, &message);
        error.vtable = vt_std_bad_alloc_0063BC58;
        _CxxThrowException_00618964(&error, g_ThrowInfoBadAlloc_00681288);
        return nullptr;  // never reached
    }
    return (PedSpaceTriangle_t*)Mem_Alloc_00580ED0(count * sizeof(PedSpaceTriangle_t));
}

// Fills a range with one triangle.
// @fn 0x004A1970 void(s0,s1,s2)
extern "C" void FillPedSpaceTriangles_004A1970(PedSpaceTriangle_t* first, PedSpaceTriangle_t* last, const PedSpaceTriangle_t* value)
{
    for (; first != last; first++) {
        CopyTriangle(first, value);
    }
}

// Copies a range; returns the end of the copy.
// @fn 0x004A1A60 eax(s0,s1,s2)
extern "C" PedSpaceTriangle_t* CopyPedSpaceTriangles_004A1A60(const PedSpaceTriangle_t* first, const PedSpaceTriangle_t* last,
                                                              PedSpaceTriangle_t* dest)
{
    for (; first != last; first++, dest++) {
        CopyTriangle(dest, first);
    }
    return dest;
}

// Copies a range to the storage that ends at destEnd, last triangle first; returns the new start.
// @fn 0x004A1B70 eax(s0,s1,s2)
extern "C" PedSpaceTriangle_t* CopyBackwardPedSpaceTriangles_004A1B70(const PedSpaceTriangle_t* first, const PedSpaceTriangle_t* last,
                                                                      PedSpaceTriangle_t* destEnd)
{
    while (last != first) {
        CopyTriangle(--destEnd, --last);
    }
    return destEnd;
}

// Copy constructs a triangle in raw storage.
// @fn 0x004A2DB0 void(s0,s1)
extern "C" void ConstructPedSpaceTriangle_004A2DB0(PedSpaceTriangle_t* dest, const PedSpaceTriangle_t* source)
{
    if (dest) {
        dest->v0 = source->v0;
        dest->v1 = source->v1;
        dest->v2 = source->v2;
        dest->unk_C[0] = source->unk_C[0];  // before the normal here, last in an assignment
        dest->normal.x = source->normal.x;
        dest->normal.y = source->normal.y;
        dest->normal.z = source->normal.z;
        dest->planeDistance = source->planeDistance;
    }
}

// ---- std::vector of CSphere_t -----------------------------------------------------------------------

// The sphere's centre and its copy are 16-byte vectors with an unused fourth word.
static inline Vec4* Centre(CSphere_t* sphere) { return (Vec4*)&sphere->centre; }
static inline const Vec4* Centre(const CSphere_t* sphere) { return (const Vec4*)&sphere->centre; }
static inline Vec4* CentreCopy(CSphere_t* sphere) { return (Vec4*)&sphere->centreCopy; }
static inline const Vec4* CentreCopy(const CSphere_t* sphere) { return (const Vec4*)&sphere->centreCopy; }

// Copies a vector one word at a time.
static inline void CopyWords(Vec4* to, const Vec4* from)
{
    to->x = from->x;
    to->y = from->y;
    to->z = from->z;
    to->w = from->w;
}

// Assigns a sphere: takes over its radius and centre and works out the rest again.
static inline void AssignSphere(CSphere_t* to, const CSphere_t* from)
{
    float radius = from->radius;
    to->radius = radius;
    to->radiusSquared = (float)((double)radius * radius);
    *Centre(to) = *Centre(from);
    *CentreCopy(to) = *Centre(to);
}

// Fills a range with one sphere.
// @fn 0x004A19C0 void(s0,s1,s2)
extern "C" void FillSpheres_004A19C0(CSphere_t* first, CSphere_t* last, const CSphere_t* value)
{
    for (; first != last; first++) {
        AssignSphere(first, value);
    }
}

// Copies a range; returns the end of the copy.
// @fn 0x004A1AD0 eax(s0,s1,s2)
extern "C" CSphere_t* CopySpheres_004A1AD0(const CSphere_t* first, const CSphere_t* last, CSphere_t* dest)
{
    for (; first != last; first++, dest++) {
        AssignSphere(dest, first);
    }
    return dest;
}

// Copies a range to the storage that ends at destEnd, last sphere first; returns the new start.
// @fn 0x004A1BE0 eax(s0,s1,s2)
extern "C" CSphere_t* CopyBackwardSpheres_004A1BE0(const CSphere_t* first, const CSphere_t* last, CSphere_t* destEnd)
{
    while (last != first) {
        AssignSphere(--destEnd, --last);
    }
    return destEnd;
}

// Copy constructs a sphere in raw storage; unlike assignment this copies every field.
// @fn 0x004A2DF0 void(s0,s1)
extern "C" void ConstructSphere_004A2DF0(CSphere_t* dest, const CSphere_t* source)
{
    if (dest) {
        CopyWords(Centre(dest), Centre(source));
        dest->radius = source->radius;
        dest->radiusSquared = source->radiusSquared;
        CopyWords(CentreCopy(dest), CentreCopy(source));
    }
}
