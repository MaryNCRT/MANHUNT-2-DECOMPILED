// Container helpers: searching the sorted key/value array and moving its entries, the append of the
// linked lists, the iterator of the entity list and the search that fills it along a line, the name
// lookup of the string hash map, and pieces of std::vector, std::string, std::list and std::pop_heap
// that the compiler generated.
//
// The library helpers of the original also forward words nobody reads (the allocator, a repeated
// argument, an empty tag object); those are left out of the calls. Where the original has an
// exception frame, its handler only cleans up after a throwing copy or allocation; that part is not
// written out.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/PedSpaceTriangle_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/SortedArray_t.h"
#include "mh2/classes/StringHashMap_t.h"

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

// 16-byte heap element, ordered by its second word; the smallest key is on top.
struct HeapEntry {
    word_t first;
    word_t key;
    word_t third;
    word_t fourth;
};
MH2_SIZE(HeapEntry, 0x10);

struct WordPair {
    word_t first;
    word_t second;
};
MH2_SIZE(WordPair, 0x8);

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

// What a bucket of StringHashMap_t holds.
struct NamedEntry {
    void* value;
    const char* name;
};
MH2_SIZE(NamedEntry, 0x8);

enum : uint32_t {
    kStringInPlace = 16,             // a std::string with a smaller capacity keeps its text in place
    kStringToEnd = 0xFFFFFFFFu,      // std::string::npos
    kMaxStringLength = 0xFFFFFFFEu,  // std::string::max_size
    kMaxVectorWords = 0x3FFFFFFF,    // std::vector::max_size for 4-byte elements
    kMaxVectorShorts = 0x7FFFFFFF    // the same for 2-byte elements
};

// ---- Other functions ----------------------------------------------------------------------------

extern "C" {
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x0061855B eax(s0,s1,s2,s3)
int32_t _memcpy_s_0061855B(void* dest, uint32_t destSize, const void* source, uint32_t count);

// @abi 0x007A9B90 void(s0,s1,s2,s3:4,s7)
void _Push_heap_007A9B90(HeapEntry* first, int32_t hole, int32_t top, HeapEntry value, word_t compare);

// @abi 0x00408720 eax(s0)
char* Allocate_00408720(uint32_t count);
// @abi 0x007AA0C0 eax(ecx,s0,s1)
StdString* string_erase_007AA0C0(StdString* self, uint32_t from, uint32_t count);
// @abi 0x00545B00 void(s0,s1)
void string_copyConstruct_00545B00(StdString* dest, const StdString* source);
// @abi 0x00631B2E void()
void string_Xran_00631B2E();
// @abi 0x00631AEF void()
void string_Xlen_00631AEF();

// @abi 0x004195E0 void()
void vector__Xlen_004195E0();
// @abi 0x004A18B0 eax(s0,s1)
word_t* AllocateArray4_004A18B0(uint32_t count, word_t hint);
// @abi 0x00533AB0 eax(s0,s1)
uint16_t* Alloc16_00533AB0(uint32_t count, word_t hint);
// Both work for any element type; they return result.
// @abi 0x007AA080 eax(ecx,s0)
void* vector_end_007AA080(void* self, void* result);
// @abi 0x007AA9C0 eax(ecx,s0)
void* vector_begin_007AA9C0(void* self, void* result);
// @abi 0x0044AA40 void(ecx)
void vector_clear_0044AA40(StdVector<word_t>* self);
// @abi 0x007AA710 al(ecx,s0)
bool vector__Buy_007AA710(StdVector<word_t>* self, uint32_t count);
// @abi 0x007AA5E0 eax(s0,s1,s2,s3,s4)
word_t* MoveBackN4_007AA5E0(void* firstContainer, const word_t* first, void* lastContainer, const word_t* last, word_t* dest);
// @abi 0x004A35D0 eax(s0,s1,s2)
word_t* MoveN4_004A35D0(const word_t* first, const word_t* last, word_t* dest);
// @abi 0x0054F650 eax(s0,s1,s2)
word_t* ptrUninitializedCopy_0054F650(const word_t* first, const word_t* last, word_t* dest);
// @abi 0x00535170 eax(ecx,s0:2,s2:2,s4)
uint16_t* UninitCopyRange16_00535170(StdVector<uint16_t>* self, StdVectorIterator<uint16_t> first,
    StdVectorIterator<uint16_t> last, uint16_t* dest);
// @abi 0x007D01F0 void(s0,s1,s2,s3)
void UninitializedFillSpheres_007D01F0(CSphere_t* dest, uint32_t count, const CSphere_t* value, void* allocator);

// @abi 0x00419890 void(ecx,s0,s1,s2,s3)
void vector__Insert_n_00419890(StdVector<Vec4>* self, StdVector<Vec4>* container, Vec4* position, uint32_t count,
    const Vec4* value);
// @abi 0x004A4120 void(ecx,s0,s1,s2,s3)
void VectorInsertN4_004A4120(StdVector<word_t>* self, StdVector<word_t>* container, word_t* position, uint32_t count,
    const word_t* value);
// @abi 0x004A4370 void(ecx,s0,s1,s2,s3)
void VectorInsertNPlane_004A4370(StdVector<PedSpaceTriangle_t>* self, StdVector<PedSpaceTriangle_t>* container,
    PedSpaceTriangle_t* position, uint32_t count, const PedSpaceTriangle_t* value);
// @abi 0x004A45F0 void(ecx,s0,s1,s2,s3)
void VectorInsertNSphere_004A45F0(StdVector<CSphere_t>* self, StdVector<CSphere_t>* container, CSphere_t* position,
    uint32_t count, const CSphere_t* value);
// @abi 0x004AEDB0 void(ecx,s0,s1,s2,s3)
void VectorInsertN8_004AEDB0(StdVector<WordPair>* self, StdVector<WordPair>* container, WordPair* position,
    uint32_t count, const WordPair* value);
// @abi 0x005468E0 void(ecx,s0,s1,s2,s3)
void string_insertN_005468E0(StdVector<StdString>* self, StdVector<StdString>* container, StdString* position,
    uint32_t count, const StdString* value);

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004E7C00 void(ecx,s0)
void EntityList_t_CollectInSphere_004E7C00(EntityList_t* self, const ColSphere_t* sphere);

// @abi 0x00537A40 eax(s0)
int32_t HashString_00537A40(const char* const* text);
}

// ---- Sorted array -------------------------------------------------------------------------------
// The entries are always in ascending key order; Descending only decides on which side of equal keys
// a new one goes.

static inline SortedEntry* EntriesOf(const SortedArray_t* self)
{
    return (SortedEntry*)self->Entries;
}

// Moves the entries after from, up to and including to, one place towards the start. This closes
// the gap at from.
// @fn 0x004B5970 void(ecx,s0:w,s1:w)
extern "C" void SortedArray_t_ShiftDown_004B5970(SortedArray_t* self, uint16_t from, uint16_t to)
{
    uint16_t count = self->Count;
    if (count == 0 || from >= to || from >= count || to >= count) {
        return;
    }

    for (uint32_t i = from + 1u; i <= to; i++) {
        SortedEntry* entries = EntriesOf(self);
        entries[i - 1] = entries[i];
    }

    // The cursor stays on its entry.
    uint16_t cursor = self->Cursor;
    if (cursor != 0 && cursor > from && cursor <= to) {
        self->Cursor = (uint16_t)(cursor - 1);
    }
}

// Moves the entries from from up to to one place towards the end, which opens a gap at from. The
// entry at to is overwritten.
// @fn 0x007A9820 void(ecx,s0:w,s1:w)
extern "C" void SortedArray_t_ShiftUp_007A9820(SortedArray_t* self, uint16_t from, uint16_t to)
{
    uint16_t count = self->Count;
    if (count == 0 || from >= count) {
        return;
    }
    if (to > count) {
        to = count;
    }
    if (to >= self->Capacity) {
        to = (uint16_t)(self->Capacity - 1);
    }
    if (from >= to) {
        return;
    }

    for (uint32_t i = to; i > from; i--) {
        SortedEntry* entries = EntriesOf(self);
        entries[i] = entries[i - 1];
    }

    // The cursor stays on its entry, unless it is on the last place already.
    uint16_t cursor = self->Cursor;
    if (cursor != self->Capacity - 1 && cursor >= from && cursor < to) {
        self->Cursor = (uint16_t)(cursor + 1);
    }
}

// Binary search for a byte key between low and high. Returns the index of an equal key, or where the
// key belongs. The caller has made sure that no key is below the first entry: high would wrap round.
// @fn 0x007A9930 ax(ecx,s0:b,s1:w,s2:w,s3)
extern "C" uint16_t SortedArray_t_BinaryFindByte_007A9930(SortedArray_t* self, uint8_t key, uint16_t low, uint16_t high,
    int32_t* outFound)
{
    const SortedEntry* entries = EntriesOf(self);
    while (low < high) {
        uint16_t middle = (uint16_t)((low + high) >> 1);
        uint8_t middleKey = entries[middle].byteKey;
        if (key == middleKey) {
            *outFound = 1;
            return middle;
        }
        if (key > middleKey) {
            low = (uint16_t)(middle + 1);
        } else {
            high = (uint16_t)(middle - 1);
        }
    }

    int32_t found = key == entries[low].byteKey;
    *outFound = found;
    if (found || key < EntriesOf(self)[low].byteKey) {
        return low;
    }
    return (uint16_t)(low + 1);
}

// The same for a float key.
// @fn 0x00415B90 ax(ecx,s0,s1:w,s2:w,s3)
extern "C" uint16_t SortedArray_t_BinaryFindFloat_00415B90(SortedArray_t* self, float key, uint16_t low, uint16_t high,
    int32_t* outFound)
{
    const SortedEntry* entries = EntriesOf(self);
    while (low < high) {
        uint16_t middle = (uint16_t)((low + high) >> 1);
        float middleKey = entries[middle].floatKey;
        if (middleKey == key) {
            *outFound = 1;
            return middle;
        }
        if (middleKey < key) {
            low = (uint16_t)(middle + 1);
        } else {
            high = (uint16_t)(middle - 1);
        }
    }

    int32_t found = entries[low].floatKey == key;
    *outFound = found;
    if (found || EntriesOf(self)[low].floatKey > key) {
        return low;
    }
    return (uint16_t)(low + 1);
}

// Finds where a byte key belongs: before equal keys in an ascending array, after them in a
// descending one. The last two arguments are not used.
// @fn 0x004169A0 void(ecx,s0:b,s1,s2,s3)
extern "C" void SortedArray_t_FindIndexByte_004169A0(SortedArray_t* self, uint8_t key, uint16_t* outIndex,
    uint32_t /*from*/, uint32_t /*to*/)
{
    *outIndex = 0;
    uint16_t count = self->Count;
    int32_t found = 0;
    if (count == 0) {
        *outIndex = 0;
        return;
    }

    // Before the first or after the last entry?
    uint8_t firstKey = EntriesOf(self)[0].byteKey;
    if (key < firstKey || (key == firstKey && !self->Descending)) {
        *outIndex = 0;
        return;
    }
    uint8_t lastKey = EntriesOf(self)[count - 1].byteKey;
    if (key > lastKey || (key == lastKey && self->Descending)) {
        *outIndex = count;
        return;
    }

    *outIndex = SortedArray_t_BinaryFindByte_007A9930(self, key, 0, (uint16_t)(count - 1), &found);
    if (self->Descending) {
        while (*outIndex < self->Count && EntriesOf(self)[*outIndex].byteKey == key) {
            ++*outIndex;
        }
    } else {
        while (*outIndex > 0 && EntriesOf(self)[*outIndex - 1].byteKey >= key) {
            --*outIndex;
        }
    }
}

// The same for a float key.
// @fn 0x00416A90 void(ecx,s0,s1,s2,s3)
extern "C" void SortedArray_t_FindIndexFloat_00416A90(SortedArray_t* self, float key, uint16_t* outIndex,
    uint32_t /*from*/, uint32_t /*to*/)
{
    *outIndex = 0;
    uint16_t count = self->Count;
    int32_t found = 0;
    if (count == 0) {
        *outIndex = 0;
        return;
    }

    // Before the first or after the last entry?
    float firstKey = EntriesOf(self)[0].floatKey;
    if (firstKey > key || (firstKey == key && !self->Descending)) {
        *outIndex = 0;
        return;
    }
    float lastKey = EntriesOf(self)[count - 1].floatKey;
    if (lastKey < key || (lastKey == key && self->Descending)) {
        *outIndex = count;
        return;
    }

    *outIndex = SortedArray_t_BinaryFindFloat_00415B90(self, key, 0, (uint16_t)(count - 1), &found);
    if (self->Descending) {
        while (*outIndex < self->Count && EntriesOf(self)[*outIndex].floatKey == key) {
            ++*outIndex;
        }
    } else {
        while (*outIndex > 0 && EntriesOf(self)[*outIndex - 1].floatKey >= key) {
            --*outIndex;
        }
    }
}

// ---- Heap -----------------------------------------------------------------------------------------

// Moves the hole at hole down to the bottom of the heap, then puts value in from there.
// @fn 0x007A9C20 void(s0,s1,s2,s3:4,s7)
extern "C" void _Adjust_heap_007A9C20(HeapEntry* first, int32_t hole, int32_t bottom, HeapEntry value, word_t compare)
{
    int32_t top = hole;
    int32_t child = 2 * hole + 2;
    while (child < bottom) {
        if (first[child - 1].key < first[child].key) {
            child--;
        }
        first[hole] = first[child];
        hole = child;
        child = 2 * child + 2;
    }
    if (child == bottom) {  // the last parent has only one child
        first[hole] = first[bottom - 1];
        hole = bottom - 1;
    }
    _Push_heap_007A9B90(first, hole, top, value, compare);
}

// ---- std::string ------------------------------------------------------------------------------------

static inline char* TextOf(StdString* self)
{
    return self->capacity >= kStringInPlace ? self->text.heap : self->text.inPlace;
}

static inline const char* TextOf(const StdString* self)
{
    return self->capacity >= kStringInPlace ? self->text.heap : self->text.inPlace;
}

// Gives the string storage for at least newSize characters and keeps the first oldLength of its
// text. The capacity grows by at least a half.
// @fn 0x00417A80 void(ecx,s0,s1)
extern "C" void string__Copy_00417A80(StdString* self, uint32_t newSize, uint32_t oldLength)
{
    uint32_t newCapacity = newSize | 15;
    if (newCapacity > kMaxStringLength) {
        newCapacity = newSize;
    } else {
        uint32_t half = self->capacity / 2;
        if (newCapacity / 3 < half && self->capacity <= kMaxStringLength - half) {
            newCapacity = self->capacity + half;
        }
    }

    char* storage = Allocate_00408720(newCapacity + 1);
    if (oldLength > 0) {
        _memcpy_s_0061855B(storage, newCapacity + 1, TextOf(self), oldLength);
    }
    if (self->capacity >= kStringInPlace) {
        Mem_Free_00580EF0(self->text.heap);
    }
    self->text.inPlace[0] = 0;
    self->text.heap = storage;
    self->capacity = newCapacity;
    self->length = oldLength;
    TextOf(self)[oldLength] = 0;
}

// Assigns at most count characters of other, starting at from.
// @fn 0x007AA2E0 eax(ecx,s0,s1,s2)
extern "C" StdString* string_assign_007AA2E0(StdString* self, const StdString* other, uint32_t from, uint32_t count)
{
    if (other->length < from) {
        string_Xran_00631B2E();
    }
    uint32_t newLength = other->length - from;
    if (count < newLength) {
        newLength = count;
    }

    if (self == other) {
        string_erase_007AA0C0(self, from + newLength, kStringToEnd);
        string_erase_007AA0C0(self, 0, from);
        return self;
    }

    if (newLength > kMaxStringLength) {
        string_Xlen_00631AEF();
    }
    if (self->capacity < newLength) {
        string__Copy_00417A80(self, newLength, self->length);
    } else if (newLength == 0) {
        self->length = 0;
        TextOf(self)[0] = 0;
        return self;
    }
    if (newLength > 0) {
        const char* source = TextOf(other) + from;
        _memcpy_s_0061855B(TextOf(self), self->capacity, source, newLength);
        self->length = newLength;
        TextOf(self)[newLength] = 0;
    }
    return self;
}

// Moves a range of strings into raw storage: each new one is constructed empty and then swapped with
// its source. Returns the end of the moved strings.
// @fn 0x00545F80 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" StdString* string_uninitializedCopy_00545F80(StdString* first, StdString* last, StdString* dest,
    void* /*allocator*/, StdString* /*destTag*/, uint8_t /*tag*/)
{
    StdString empty;
    empty.capacity = kStringInPlace - 1;
    empty.length = 0;
    empty.text.inPlace[0] = 0;

    for (; first != last; first++, dest++) {
        string_copyConstruct_00545B00(dest, &empty);

        StdString::Text text = dest->text;
        dest->text = first->text;
        first->text = text;

        uint32_t length = dest->length;
        dest->length = first->length;
        first->length = length;

        uint32_t capacity = dest->capacity;
        dest->capacity = first->capacity;
        first->capacity = capacity;
    }

    if (empty.capacity >= kStringInPlace) {
        Mem_Free_00580EF0(empty.text.heap);
    }
    return dest;
}

// ---- std::vector: inserting one element ---------------------------------------------------------------

// Number of elements from first to last. The original shifts where the size is a power of two and
// divides otherwise.
template <class T> static inline int32_t CountOf(const T* first, const T* last)
{
    ptrdiff_t bytes = (const uint8_t*)last - (const uint8_t*)first;
    if constexpr ((sizeof(T) & (sizeof(T) - 1)) == 0) {
        return (int32_t)(bytes >> __builtin_ctz((unsigned)sizeof(T)));
    } else {
        return (int32_t)(bytes / (ptrdiff_t)sizeof(T));
    }
}

// Index of an insert position, 0 in an empty vector. The checks are the library's iterator checks.
template <class T>
static inline int32_t CheckedIndex(const StdVector<T>* self, const StdVector<T>* container, const T* position)
{
    const T* first = self->first;
    if (!first || CountOf(first, self->last) == 0) {
        return 0;
    }
    if (first > self->last) {
        _invalid_parameter_noinfo_00618954();
    }
    if (!container || container != self) {
        _invalid_parameter_noinfo_00618954();
    }
    return CountOf(first, position);
}

// Makes result an iterator to the element at index.
template <class T>
static inline StdVectorIterator<T>* CheckedIterator(StdVector<T>* self, StdVectorIterator<T>* result, int32_t index)
{
    T* first = self->first;
    if (first > self->last) {
        _invalid_parameter_noinfo_00618954();
    }
    T* position = first + index;
    if (position > self->last || position < self->first) {
        _invalid_parameter_noinfo_00618954();
    }
    result->position = position;
    result->container = self;
    return result;
}

// Inserts one element before position; result becomes an iterator to it. The same for all of these.
// @fn 0x004AF010 eax(ecx,s0,s1,s2,s3)
extern "C" StdVectorIterator<Vec4>* vector_insert_004AF010(StdVector<Vec4>* self, StdVectorIterator<Vec4>* result,
    StdVector<Vec4>* container, Vec4* position, const Vec4* value)
{
    int32_t index = CheckedIndex(self, container, position);
    vector__Insert_n_00419890(self, container, position, 1, value);
    return CheckedIterator(self, result, index);
}

// @fn 0x007D0540 eax(ecx,s0,s1,s2,s3)
extern "C" StdVectorIterator<word_t>* VectorInsert4_007D0540(StdVector<word_t>* self, StdVectorIterator<word_t>* result,
    StdVector<word_t>* container, word_t* position, const word_t* value)
{
    int32_t index = CheckedIndex(self, container, position);
    VectorInsertN4_004A4120(self, container, position, 1, value);
    return CheckedIterator(self, result, index);
}

// @fn 0x007D0610 eax(ecx,s0,s1,s2,s3)
extern "C" StdVectorIterator<PedSpaceTriangle_t>* VectorInsertPlane_007D0610(StdVector<PedSpaceTriangle_t>* self,
    StdVectorIterator<PedSpaceTriangle_t>* result, StdVector<PedSpaceTriangle_t>* container, PedSpaceTriangle_t* position,
    const PedSpaceTriangle_t* value)
{
    int32_t index = CheckedIndex(self, container, position);
    VectorInsertNPlane_004A4370(self, container, position, 1, value);
    return CheckedIterator(self, result, index);
}

// @fn 0x007D06E0 eax(ecx,s0,s1,s2,s3)
extern "C" StdVectorIterator<CSphere_t>* VectorInsertSphere_007D06E0(StdVector<CSphere_t>* self,
    StdVectorIterator<CSphere_t>* result, StdVector<CSphere_t>* container, CSphere_t* position, const CSphere_t* value)
{
    int32_t index = CheckedIndex(self, container, position);
    VectorInsertNSphere_004A45F0(self, container, position, 1, value);
    return CheckedIterator(self, result, index);
}

// @fn 0x007D20F0 eax(ecx,s0,s1,s2,s3)
extern "C" StdVectorIterator<WordPair>* VectorInsert8_007D20F0(StdVector<WordPair>* self,
    StdVectorIterator<WordPair>* result, StdVector<WordPair>* container, WordPair* position, const WordPair* value)
{
    int32_t index = CheckedIndex(self, container, position);
    VectorInsertN8_004AEDB0(self, container, position, 1, value);
    return CheckedIterator(self, result, index);
}

// @fn 0x00546C20 eax(ecx,s0,s1,s2,s3)
extern "C" StdVectorIterator<StdString>* string_insert_00546C20(StdVector<StdString>* self,
    StdVectorIterator<StdString>* result, StdVector<StdString>* container, StdString* position, const StdString* value)
{
    int32_t index = CheckedIndex(self, container, position);
    string_insertN_005468E0(self, container, position, 1, value);
    return CheckedIterator(self, result, index);
}

// Appends one sphere, growing the storage if it is full.
// @fn 0x007D0890 void(ecx,s0)
extern "C" void VectorPushBackSphere_007D0890(StdVector<CSphere_t>* self, const CSphere_t* value)
{
    CSphere_t* first = self->first;
    uint32_t size = first ? (uint32_t)CountOf(first, self->last) : 0;
    if (first && size < (uint32_t)CountOf(first, self->end)) {
        CSphere_t* slot = self->last;
        UninitializedFillSpheres_007D01F0(slot, 1, value, self);
        self->last = slot + 1;
        return;
    }

    CSphere_t* position = self->last;
    if (first > position) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<CSphere_t> inserted;
    VectorInsertSphere_007D06E0(self, &inserted, self, position, value);
}

// ---- std::vector: copying and reserving -----------------------------------------------------------------

template <class T> static inline uint32_t SizeOf(const StdVector<T>* self)
{
    return self->first ? (uint32_t)CountOf(self->first, self->last) : 0;
}

template <class T> static inline uint32_t CapacityOf(const StdVector<T>* self)
{
    return self->first ? (uint32_t)CountOf(self->first, self->end) : 0;
}

template <class T> static inline StdVectorIterator<T>* Begin(const StdVector<T>* self, StdVectorIterator<T>* result)
{
    return (StdVectorIterator<T>*)vector_begin_007AA9C0((void*)self, result);
}

template <class T> static inline StdVectorIterator<T>* End(const StdVector<T>* self, StdVectorIterator<T>* result)
{
    return (StdVectorIterator<T>*)vector_end_007AA080((void*)self, result);
}

// Copy constructor of a vector of words.
// @fn 0x0041B510 eax(ecx,s0)
extern "C" StdVector<word_t>* vector_CopyCtor_0041B510(StdVector<word_t>* self, const StdVector<word_t>* other)
{
    uint32_t count = SizeOf(other);
    self->first = nullptr;
    self->last = nullptr;
    self->end = nullptr;
    if (count == 0) {
        return self;
    }
    if (count > kMaxVectorWords) {
        vector__Xlen_004195E0();
    }

    word_t* storage = AllocateArray4_004A18B0(count, 0);
    self->first = storage;
    self->last = storage;
    self->end = storage + count;

    StdVectorIterator<word_t> endResult;
    StdVectorIterator<word_t> beginResult;
    StdVectorIterator<word_t>* end = End(other, &endResult);
    StdVectorIterator<word_t>* begin = Begin(other, &beginResult);
    self->last = MoveBackN4_007AA5E0(begin->container, begin->position, end->container, end->position, self->first);
    return self;
}

// Assignment of a vector of words. Reuses the storage if it is large enough.
// @fn 0x007AAB80 eax(ecx,s0)
extern "C" StdVector<word_t>* vector_Assign_007AAB80(StdVector<word_t>* self, const StdVector<word_t>* other)
{
    if (self == other) {
        return self;
    }

    uint32_t count = SizeOf(other);
    if (count == 0) {
        vector_clear_0044AA40(self);
        return self;
    }

    uint32_t size = SizeOf(self);
    if (count <= size) {
        MoveN4_004A35D0(other->first, other->last, self->first);
        self->last = self->first + SizeOf(other);
    } else if (count <= CapacityOf(self)) {
        // Overwrite the existing elements, then add the rest behind them.
        const word_t* rest = other->first + size;
        MoveN4_004A35D0(other->first, rest, self->first);
        self->last = ptrUninitializedCopy_0054F650(rest, other->last, self->last);
    } else {
        if (self->first) {
            Mem_Free_00580EF0(self->first);
        }
        if (vector__Buy_007AA710(self, SizeOf(other))) {
            self->last = ptrUninitializedCopy_0054F650(other->first, other->last, self->first);
        }
    }
    return self;
}

// Makes room for count 16-bit elements.
// @fn 0x005354B0 void(ecx,s0)
extern "C" void vector_u16_t_Reserve_005354B0(StdVector<uint16_t>* self, uint32_t count)
{
    if (count > kMaxVectorShorts) {
        vector__Xlen_004195E0();
    }
    if (CapacityOf(self) >= count) {
        return;
    }

    uint16_t* storage = Alloc16_00533AB0(count, 0);
    StdVectorIterator<uint16_t> endResult;
    StdVectorIterator<uint16_t> beginResult;
    StdVectorIterator<uint16_t>* end = End(self, &endResult);
    StdVectorIterator<uint16_t>* begin = Begin(self, &beginResult);
    UninitCopyRange16_00535170(self, *begin, *end, storage);

    uint32_t size = SizeOf(self);
    if (self->first) {
        Mem_Free_00580EF0(self->first);
    }
    self->end = storage + count;
    self->last = storage + size;
    self->first = storage;
}

// ---- Linked lists -----------------------------------------------------------------------------------------

static inline PtrListNode_t* NewListNode()
{
    PtrListNode_t* node = (PtrListNode_t*)Mem_Alloc_00580ED0(sizeof(PtrListNode_t));
    if (node) {
        node->prev = nullptr;
        node->next = nullptr;
    }
    return node;
}

// Adds a node with data at the end of the list and returns it. Like the original this does not
// survive a failed allocation.
// @fn 0x007B7970 eax(ecx,s0)
extern "C" PtrListNode_t* cLinkedList_t_Append_007B7970(PtrList_t* self, void* data)
{
    if (self->count == 0) {
        PtrListNode_t* node = NewListNode();
        self->tail = node;
        self->head = node;
        node->data = data;
    } else {
        PtrListNode_t* oldTail = self->tail;
        PtrListNode_t* node = NewListNode();
        self->tail = node;
        node->prev = oldTail;
        oldTail->next = self->tail;
        self->tail->data = data;
    }
    self->count++;
    return self->tail;
}

// std::list::remove: takes out every element equal to *value. The library also checks that its
// iterators belong to this list, which always holds here.
// @fn 0x007D8410 void(ecx,s0)
extern "C" void List_Remove_007D8410(StdList* self, void* const* value)
{
    StdListNode* end = self->head;
    void* wanted = *value;  // read once: value may point into a node that goes away
    StdListNode* node = end->next;
    while (node != end) {
        if (node == self->head) {
            _invalid_parameter_noinfo_00618954();
        }
        if (node->value != wanted) {
            if (node == self->head) {
                _invalid_parameter_noinfo_00618954();
            }
            node = node->next;
            continue;
        }

        if (node == self->head) {
            _invalid_parameter_noinfo_00618954();
        }
        StdListNode* next = node->next;
        if (node != self->head) {
            node->prev->next = next;
            node->next->prev = node->prev;
            Mem_Free_00580EF0(node);
            self->size--;
        }
        node = next;
    }
}

// ---- Entity list -------------------------------------------------------------------------------------------

// True when the list's iterator is at the end, with the library's checks of both iterators.
static inline bool IteratorAtEnd(const EntityList_t* self)
{
    CEntity** end = self->end;
    if (self->begin > end) {
        _invalid_parameter_noinfo_00618954();
    }
    if (!self->iterOwner || self->iterOwner != self) {
        _invalid_parameter_noinfo_00618954();
    }
    return self->iterPos == end;
}

static inline void CheckIteratorInside(const EntityList_t* self)
{
    if (!self->iterOwner) {
        _invalid_parameter_noinfo_00618954();
    }
    if (self->iterPos >= ((const EntityList_t*)self->iterOwner)->end) {
        _invalid_parameter_noinfo_00618954();
    }
}

// Moves the list's iterator on and returns the entity it is at then, null at the end.
// @fn 0x007D8A30 eax(ecx)
extern "C" CEntity* EntityList_t_Next_007D8A30(EntityList_t* self)
{
    if (!IteratorAtEnd(self)) {
        CheckIteratorInside(self);
        self->iterPos++;
    }
    if (IteratorAtEnd(self)) {
        return nullptr;
    }
    CheckIteratorInside(self);
    return *self->iterPos;
}

// Collects the entities near a line: those in the sphere around its middle that reaches its ends.
// @fn 0x004E8720 void(ecx,s0)
extern "C" void EntityList_t_CollectAlongLine_004E8720(EntityList_t* self, const ColLine_t* line)
{
    Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sum, &line->Start, &line->End);
    Vec4 middle = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&middle, &sum, 0.5f);

    Vec4 centre = middle;
    Vec4 start = AT(const Vec4, line, 0x0);
    Vec4 toMiddle = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toMiddle, &centre, &start);
    float radius = Vec3_Length_0060DA40(&toMiddle);

    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, &middle, radius);
    EntityList_t_CollectInSphere_004E7C00(self, (const ColSphere_t*)&sphere);
}

// ---- String hash map ------------------------------------------------------------------------------------------

// Finds the entry with this name, null if there is none.
// @fn 0x00539D70 eax(ecx,s0)
extern "C" NamedEntry* StringHashMap_t_Find_00539D70(StringHashMap_t* self, const char* const* name)
{
    // The bucket is the absolute value of the hash modulo 16.
    int32_t hash = HashString_00537A40(name);
    uint32_t magnitude = hash < 0 ? 0u - (uint32_t)hash : (uint32_t)hash;
    vector_t* bucket = &self->buckets[magnitude & 15];

    // All the checks are the library's iterator checks.
    NamedEntry* entry = (NamedEntry*)bucket->first;
    if (entry > (NamedEntry*)bucket->last) {
        _invalid_parameter_noinfo_00618954();
    }
    NamedEntry* last = (NamedEntry*)bucket->last;
    if ((NamedEntry*)bucket->first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    for (; entry != last; entry++) {
        if (entry >= (NamedEntry*)bucket->last) {
            _invalid_parameter_noinfo_00618954();
        }
        bool isWanted = strcmp(entry->name, *name) == 0;
        if (entry >= (NamedEntry*)bucket->last) {
            _invalid_parameter_noinfo_00618954();
        }
        if (isWanted) {
            return entry;
        }
    }
    return nullptr;
}
