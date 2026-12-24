// The sorted key/value array and the ring buffer the path finding graph works with, two list
// getters, and pieces of std::vector, std::string and std::bad_alloc that the compiler generated.
//
// A sorted array keeps its entries in ascending key order in memory. Its Descending flag only
// turns round which end is the front and which way the cursor walks. Keys are bytes or floats,
// depending on the user.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/List_t.h"
#include "mh2/classes/SearchQueue_t.h"
#include "mh2/classes/SortedArray_t.h"

// ---- Types ------------------------------------------------------------------------------------

struct SortedEntry {
    union {
        uint8_t byteKey;
        float floatKey;
    };
    word_t value;
};
MH2_OFFSET(SortedEntry, value, 0x4);
MH2_SIZE(SortedEntry, 0x8);

// Node of List_t; only the item is used here.
struct ListNode {
    void* item;
};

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
    word_t first;
    word_t key;
    word_t third;
    word_t fourth;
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

// A std::string with a smaller capacity keeps its text in place.
enum : uint32_t { kStringInPlace = 16 };

// Below this many entries a sorted array is searched from the start, otherwise by halving.
enum { kLinearSearchBelow = 12 };

// ---- Other functions and data -------------------------------------------------------------------

extern "C" {
// @abi 0x004156B0 void(ecx)
void SortedArray_t_Reset_004156B0(SortedArray_t* self);
// @abi 0x00415770 void(ecx,s0)
void SortedArray_t_GetCurrent_00415770(SortedArray_t* self, word_t* outValue);
// @abi 0x004169A0 void(ecx,s0:b,s1,s2,s3)
void SortedArray_t_FindIndexByte_004169A0(SortedArray_t* self, uint8_t key, uint16_t* outIndex, uint32_t from, uint32_t to);
// @abi 0x004B5970 void(ecx,s0:w,s1:w)
void SortedArray_t_ShiftDown_004B5970(SortedArray_t* self, uint16_t from, uint16_t to);
// @abi 0x007A9820 void(ecx,s0:w,s1:w)
void SortedArray_t_ShiftUp_007A9820(SortedArray_t* self, uint16_t from, uint16_t to);

// @abi 0x00582780 void(s0,s1)
void ConstructVec4_00582780(Vec4* dest, const Vec4* value);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x00618642 eax(ecx,s0)
StdException* exception_00618642(StdException* self, const char* const* message);
// @abi 0x006186E8 void(ecx)
void exception_Dtor_006186E8(StdException* self);
// @abi 0x00618964 void(s0,s1)
void _CxxThrowException_00618964(void* object, const void* throwInfo);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x00631B2E void()
void string_Xran_00631B2E();
// @abi 0x006185D6 eax(s0,s1,s2,s3)
int32_t _memmove_s_006185D6(void* dest, uint32_t destSize, const void* source, uint32_t count);

extern uint8_t vt_std_bad_alloc_0063BC58[];
extern uint8_t g_ThrowInfoBadAlloc_00681288[];
}

static inline SortedEntry* EntriesOf(const SortedArray_t* self)
{
    return (SortedEntry*)self->Entries;
}

// ---- Sorted array: cursor -----------------------------------------------------------------------

// Moves the cursor to an entry. Returns 0 if there is no such entry.
// @fn 0x004154B0 eax(ecx,s0:w)
extern "C" int32_t SortedArray_t_SetCursor_004154B0(SortedArray_t* self, uint16_t index)
{
    if (index >= self->Count) {
        return 0;
    }
    self->Cursor = index;
    return 1;
}

// Moves the cursor to the first entry in the array's order. Returns 0 if the array is empty.
// @fn 0x007A9790 eax(ecx)
extern "C" int32_t SortedArray_t_First_007A9790(SortedArray_t* self)
{
    if (self->Count == 0) {
        self->Cursor = 0;
        return 0;
    }
    self->Cursor = self->Descending ? (uint16_t)(self->Count - 1) : (uint16_t)0;
    return 1;
}

// Moves the cursor one entry on in the array's order. Returns 0 if it is at the end already.
// @fn 0x007A9730 eax(ecx)
extern "C" int32_t SortedArray_t_Next_007A9730(SortedArray_t* self)
{
    if (self->Count == 0) {
        self->Cursor = 0;
        return 0;
    }
    if (self->Descending) {
        if (self->Cursor == 0) {
            return 0;
        }
        self->Cursor--;
    } else {
        if (self->Cursor == self->Count - 1) {
            return 0;
        }
        self->Cursor++;
    }
    return 1;
}

// Reads the byte key at the cursor. Returns 0 if the cursor is not on an entry.
// @fn 0x00415520 eax(ecx,s0)
extern "C" int32_t SortedArray_t_GetCurrentKeyByte_00415520(SortedArray_t* self, uint8_t* outKey)
{
    if (self->Count == 0 || self->Cursor >= self->Count) {
        return 0;
    }
    *outKey = EntriesOf(self)[self->Cursor].byteKey;
    return 1;
}

// Reads the float key at the cursor. Returns 0 if the cursor is not on an entry.
// @fn 0x004155A0 eax(ecx,s0)
extern "C" int32_t SortedArray_t_GetCurrentKeyFloat_004155A0(SortedArray_t* self, float* outKey)
{
    if (self->Count == 0 || self->Cursor >= self->Count) {
        return 0;
    }
    *outKey = EntriesOf(self)[self->Cursor].floatKey;
    return 1;
}

// Reads the value at the cursor. Returns 0 if the array is empty.
// @fn 0x00416760 eax(ecx,s0)
extern "C" int32_t SortedArray_t_TryGetCurrent_00416760(SortedArray_t* self, word_t* outValue)
{
    if (self->Count == 0) {
        return 0;
    }
    SortedArray_t_GetCurrent_00415770(self, outValue);
    return 1;
}

// Reads the first value in the array's order; the array must not be empty.
// @fn 0x00415740 void(ecx,s0)
extern "C" void SortedArray_t_GetFront_00415740(SortedArray_t* self, word_t* outValue)
{
    if (self->Descending) {
        *outValue = EntriesOf(self)[self->Count - 1].value;
    } else {
        *outValue = EntriesOf(self)[0].value;
    }
}

// ---- Sorted array: set-up and clean-up ------------------------------------------------------------

// Allocates the entries, unless there are some already.
// @fn 0x007A97D0 void(ecx,s0:w)
extern "C" void SortedArray_t_AllocEntries_007A97D0(SortedArray_t* self, uint16_t capacity)
{
    if (!self->Entries && capacity != 0) {
        self->Entries = Mem_Alloc_00580ED0(capacity * sizeof(SortedEntry));
    }
}

// Frees the entries.
// @fn 0x0041A540 void(ecx)
extern "C" void SortedArray_t_FreeEntries_0041A540(SortedArray_t* self)
{
    if (self->Capacity != 0 && self->Entries) {
        Mem_Free_00580EF0(self->Entries);
        self->Entries = nullptr;
    }
}

// Constructs an empty array without storage.
// @fn 0x0041F150 eax(ecx)
extern "C" SortedArray_t* SortedArray_t_SortedArray_t_0041F150(SortedArray_t* self)
{
    self->Descending = 0;
    self->IsInitialised = 0;
    SortedArray_t_Reset_004156B0(self);
    return self;
}

// Sets the capacity and the order, and allocates the entries.
// @fn 0x00446430 void(ecx,s0:w,s1)
extern "C" void SortedArray_t_Init_00446430(SortedArray_t* self, uint16_t capacity, int32_t descending)
{
    SortedArray_t_Reset_004156B0(self);
    self->Descending = descending;
    self->Capacity = capacity;
    self->IsInitialised = 1;
    SortedArray_t_AllocEntries_007A97D0(self, capacity);
}

// Frees the entries and marks the array as not set up.
// @fn 0x00416750 void(ecx)
extern "C" void SortedArray_t_Term_00416750(SortedArray_t* self)
{
    SortedArray_t_FreeEntries_0041A540(self);
    self->IsInitialised = 0;
}

// ---- Sorted array: inserting ----------------------------------------------------------------------

// Tells if a byte key may go in: always while there is room, and into a full array only if the
// key is no worse than the one that would drop out.
// @fn 0x004157D0 eax(ecx,s0:b)
extern "C" int32_t SortedArray_t_CanInsertByte_004157D0(SortedArray_t* self, uint8_t key)
{
    if (self->Count != self->Capacity) {
        return 1;
    }
    if (self->Descending) {
        return key >= EntriesOf(self)[0].byteKey;
    }
    return key <= EntriesOf(self)[self->Capacity - 1].byteKey;
}

// The same for a float key.
// @fn 0x00415930 eax(ecx,s0)
extern "C" int32_t SortedArray_t_CanInsertFloat_00415930(SortedArray_t* self, float key)
{
    if (self->Count != self->Capacity) {
        return 1;
    }
    if (self->Descending) {
        return EntriesOf(self)[0].floatKey <= key;
    }
    return EntriesOf(self)[self->Capacity - 1].floatKey >= key;
}

// Finds where a byte key belongs by looking at each entry of from..to (to = 0: up to the last).
// Among equal keys a new one goes in front, or behind them if the array is descending.
// @fn 0x00415810 void(ecx,s0:b,s1,s2:w,s3:w)
extern "C" void SortedArray_t_LinearFindByte_00415810(SortedArray_t* self, uint8_t key, uint16_t* outIndex,
                                                      uint16_t from, uint16_t to)
{
    if (to == 0 && self->Count > 0) {
        to = (uint16_t)(self->Count - 1);
    }
    for (uint16_t i = from; i <= to; i++) {
        uint8_t entryKey = EntriesOf(self)[i].byteKey;
        if (key < entryKey || (key == entryKey && !self->Descending)) {
            *outIndex = i;
            return;
        }
    }
    *outIndex = self->Count;
}

// The same for a float key.
// @fn 0x00415980 void(ecx,s0,s1,s2:w,s3:w)
extern "C" void SortedArray_t_LinearFindFloat_00415980(SortedArray_t* self, float key, uint16_t* outIndex,
                                                       uint16_t from, uint16_t to)
{
    if (to == 0 && self->Count > 0) {
        to = (uint16_t)(self->Count - 1);
    }
    for (uint16_t i = from; i <= to; i++) {
        float entryKey = EntriesOf(self)[i].floatKey;
        if (entryKey > key || (entryKey == key && !self->Descending)) {
            *outIndex = i;
            return;
        }
    }
    *outIndex = self->Count;
}

// Finds where a byte key belongs. Returns 0 if the array has no room for it.
// @fn 0x004C2940 eax(ecx,s0:b,s1)
extern "C" int32_t SortedArray_t_GetInsertIndexByte_004C2940(SortedArray_t* self, uint8_t key, uint16_t* outIndex)
{
    *outIndex = 0;
    if (self->Capacity == 0 || !SortedArray_t_CanInsertByte_004157D0(self, key)) {
        return 0;
    }
    if (self->Count == 0) {
        *outIndex = 0;
    } else if (self->Count >= kLinearSearchBelow) {
        SortedArray_t_FindIndexByte_004169A0(self, key, outIndex, 0, 0);
    } else {
        SortedArray_t_LinearFindByte_00415810(self, key, outIndex, 0, 0);
    }
    return 1;
}

// Opens a gap for a new entry and returns its index. A full descending array drops its lowest
// entry, so the gap is one lower than asked for; a full ascending one drops its highest.
static inline uint16_t MakeGap(SortedArray_t* self, uint16_t index)
{
    if (self->Count == self->Capacity && self->Descending) {
        index--;
        SortedArray_t_ShiftDown_004B5970(self, 0, index);
    } else {
        SortedArray_t_ShiftUp_007A9820(self, index, self->Count);
    }
    return index;
}

// Puts an entry with a byte key at an index, moving others out of the way.
// @fn 0x0042D200 void(ecx,s0,s1:b,s2:w)
extern "C" void SortedArray_t_InsertAtByte_0042D200(SortedArray_t* self, word_t value, uint8_t key, uint16_t index)
{
    index = MakeGap(self, index);
    EntriesOf(self)[index].byteKey = key;
    EntriesOf(self)[index].value = value;
    if (self->Count != self->Capacity) {
        self->Count++;
    }
}

// The same with a float key.
// @fn 0x004168E0 void(ecx,s0,s1,s2:w)
extern "C" void SortedArray_t_InsertAtFloat_004168E0(SortedArray_t* self, word_t value, float key, uint16_t index)
{
    index = MakeGap(self, index);
    EntriesOf(self)[index].floatKey = key;
    EntriesOf(self)[index].value = value;
    if (self->Count != self->Capacity) {
        self->Count++;
    }
}

// ---- Sorted array: removing -----------------------------------------------------------------------

// Removes the first entry in the array's order; the array must not be empty.
// @fn 0x007A9AD0 void(ecx)
extern "C" void SortedArray_t_RemoveFront_007A9AD0(SortedArray_t* self)
{
    if (!self->Descending) {
        SortedArray_t_ShiftDown_004B5970(self, 0, (uint16_t)(self->Count - 1));
    } else if (self->Count != 1 && self->Cursor == self->Count - 1) {
        self->Cursor--;  // it was on the entry that goes
    }
    self->Count--;
}

// Removes the entry at the cursor; the array must not be empty.
// @fn 0x007A9B30 void(ecx)
extern "C" void SortedArray_t_RemoveCurrent_007A9B30(SortedArray_t* self)
{
    SortedArray_t_ShiftDown_004B5970(self, self->Cursor, (uint16_t)(self->Count - 1));
    if (self->Cursor != 0 && self->Count != 1 && (self->Cursor == self->Count - 1 || self->Descending)) {
        self->Cursor--;
    }
    self->Count--;
}

// Takes out the first value in the array's order. Returns 0 if the array is empty.
// @fn 0x004CBB90 eax(ecx,s0)
extern "C" int32_t SortedArray_t_PopFront_004CBB90(SortedArray_t* self, word_t* outValue)
{
    if (self->Count == 0) {
        return 0;
    }
    SortedArray_t_GetFront_00415740(self, outValue);
    SortedArray_t_RemoveFront_007A9AD0(self);
    return 1;
}

// Takes out the value at the cursor. Returns 0 if the array is empty.
// @fn 0x007AA1A0 eax(ecx,s0)
extern "C" int32_t SortedArray_t_PopCurrent_007AA1A0(SortedArray_t* self, word_t* outValue)
{
    if (self->Count == 0) {
        return 0;
    }
    SortedArray_t_GetCurrent_00415770(self, outValue);
    SortedArray_t_RemoveCurrent_007A9B30(self);
    return 1;
}

// ---- Ring buffer ----------------------------------------------------------------------------------

// Moves the reading end on by one, back to the start after the last slot.
// @fn 0x00415790 void(ecx)
extern "C" void SearchQueue_t_AdvanceHead_00415790(SearchQueue_t* self)
{
    self->Head++;
    if (self->Head == self->Capacity) {
        self->Head = 0;
    }
}

// Moves the writing end on by one, back to the start after the last slot.
// @fn 0x004157B0 void(ecx)
extern "C" void SearchQueue_t_AdvanceTail_004157B0(SearchQueue_t* self)
{
    self->Tail++;
    if (self->Tail == self->Capacity) {
        self->Tail = 0;
    }
}

// Takes out the oldest item. Returns 0 if the queue is empty.
// @fn 0x004592D0 eax(ecx,s0)
extern "C" int32_t SearchQueue_t_Pop_004592D0(SearchQueue_t* self, word_t* outItem)
{
    if (self->Count == 0) {
        return 0;
    }
    word_t item = ((word_t*)self->Items)[self->Head];
    SearchQueue_t_AdvanceHead_00415790(self);
    self->Count--;
    *outItem = item;
    return 1;
}

// Adds an item. Returns 0 if the queue is full.
// @fn 0x004CFF80 eax(ecx,s0)
extern "C" int32_t SearchQueue_t_Push_004CFF80(SearchQueue_t* self, word_t item)
{
    if (self->Count == self->Capacity) {
        return 0;
    }
    ((word_t*)self->Items)[self->Tail] = item;
    SearchQueue_t_AdvanceTail_004157B0(self);
    self->Count++;
    return 1;
}

// ---- Linked list ----------------------------------------------------------------------------------

// Returns the item of the first node, or null.
// @fn 0x00415490 eax(ecx)
extern "C" void* List_t_GetHead_00415490(List_t* self)
{
    return self->Head ? ((ListNode*)self->Head)->item : nullptr;
}

// Returns the item of the node the list is at, or null.
// @fn 0x004154A0 eax(ecx)
extern "C" void* List_t_GetCurrent_004154A0(List_t* self)
{
    return self->Current ? ((ListNode*)self->Current)->item : nullptr;
}

// ---- std::allocator and std::bad_alloc --------------------------------------------------------------

// Allocates an array, or throws std::bad_alloc if its size does not fit in 32 bits.
static inline void* AllocateArray(uint32_t count, uint32_t elementSize)
{
    if (count > 0 && 0xFFFFFFFFu / count < elementSize) {
        const char* message = nullptr;
        StdException error;
        exception_00618642(&error, &message);
        error.vtable = vt_std_bad_alloc_0063BC58;
        _CxxThrowException_00618964(&error, g_ThrowInfoBadAlloc_00681288);
        return nullptr;  // never reached
    }
    return Mem_Alloc_00580ED0(count * elementSize);
}

// Allocates 16-byte elements. The second word is the library's placement hint, always unused.
// @fn 0x004155D0 eax(s0,s1)
extern "C" Vec4* AllocateN16_004155D0(uint32_t count, word_t /*hint*/)
{
    return (Vec4*)AllocateArray(count, sizeof(Vec4));
}

// Allocates bytes.
// @fn 0x00415630 eax(s0,s1)
extern "C" char* AllocateN1_00415630(uint32_t count, word_t /*hint*/)
{
    return (char*)AllocateArray(count, 1);
}

// std::allocator<char>::allocate.
// @fn 0x00408720 eax(s0)
extern "C" char* Allocate_00408720(uint32_t count)
{
    return AllocateN1_00415630(count, 0);
}

// Destroys a std::bad_alloc and frees it if bit 0 of the flags is set.
// @fn 0x00414BC0 eax(ecx,s0:b)
extern "C" StdException* bad_alloc_ScalarDeletingDtor_00414BC0(StdException* self, uint8_t flags)
{
    self->vtable = vt_std_bad_alloc_0063BC58;
    exception_Dtor_006186E8(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- std::vector ------------------------------------------------------------------------------------

// Number of elements in a vector of words.
// @fn 0x0044B4B4 eax(ecx)
extern "C" int32_t vector_size_0044B4B4(const StdVector<word_t>* self)
{
    return self->first ? (int32_t)(self->last - self->first) : 0;
}

// Returns a checked iterator behind the last element.
// @fn 0x007AA080 eax(ecx,s0)
extern "C" StdVectorIterator<word_t>* vector_end_007AA080(StdVector<word_t>* self, StdVectorIterator<word_t>* result)
{
    word_t* last = self->last;
    result->container = nullptr;
    if (self->first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    result->container = self;
    result->position = last;
    return result;
}

// iterator::operator*: the element it is at, checked against the end of the vector.
// @fn 0x00436010 eax(ecx)
extern "C" word_t* VectorIteratorDereference_00436010(const StdVectorIterator<word_t>* self)
{
    if (!self->container) {
        _invalid_parameter_noinfo_00618954();
    }
    if (self->position >= self->container->last) {
        _invalid_parameter_noinfo_00618954();
    }
    return self->position;
}

// Fills a range of 16-byte elements with one value.
// @fn 0x00417C30 void(s0,s1,s2)
extern "C" void FillN16_00417C30(Vec4* first, Vec4* last, const Vec4* value)
{
    for (; first != last; first++) {
        *first = *value;
    }
}

// Copy-constructs a range of 16-byte elements in raw storage; returns the end of the copy.
// The original's exception frame only guards against a throwing copy, which cannot happen.
// @fn 0x007A9D30 eax(s0,s1,s2,s3)
extern "C" Vec4* UninitializedCopy16_007A9D30(const Vec4* first, const Vec4* last, Vec4* dest, void* /*allocator*/)
{
    for (; first != last; first++) {
        ConstructVec4_00582780(dest, first);
        dest++;
    }
    return dest;
}

// Moves a value up from a hole in the heap to where it belongs (smallest key on top). The last
// word is the comparison object, not used.
// @fn 0x007A9B90 void(s0,s1,s2,s3:4,s7)
extern "C" void _Push_heap_007A9B90(HeapEntry* first, int32_t hole, int32_t top, HeapEntry value, word_t /*compare*/)
{
    int32_t parent = (hole - 1) / 2;
    while (top < hole && value.key < first[parent].key) {
        first[hole] = first[parent];
        hole = parent;
        parent = (hole - 1) / 2;
    }
    first[hole] = value;
}

// ---- std::string ------------------------------------------------------------------------------------

static inline char* TextOf(StdString* string)
{
    return string->capacity >= kStringInPlace ? string->text.heap : string->text.inPlace;
}

// Removes up to count characters from a position on.
// @fn 0x007AA0C0 eax(ecx,s0,s1)
extern "C" StdString* string_erase_007AA0C0(StdString* self, uint32_t from, uint32_t count)
{
    if (self->length < from) {
        string_Xran_00631B2E();  // throws std::out_of_range
    }
    uint32_t available = self->length - from;
    if (count > available) {
        count = available;
    }
    if (count > 0) {
        char* text = TextOf(self);
        _memmove_s_006185D6(text + from, self->capacity - from, text + from + count, available - count);
        self->length -= count;
        TextOf(self)[self->length] = 0;
    }
    return self;
}
