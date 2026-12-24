// The game's string-keyed hash map, and std::vector helpers the compiler generated for 16-bit
// values, hash map entries, String_t, std::string and KeyFrame_t.
//
// The std::vector helpers of the original also forward words nobody reads (the allocator, a
// repeated argument, an empty tag object). The uninitialized copies and fills have an exception
// handler in the original that cleans up after a throwing copy; that part is not written out.
#include "mh2/types.h"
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

// Checked iterator of the same library.
template <class T> struct StdVectorIterator {
    StdVector<T>* container;
    T* position;
};

// std::exception, enough of it to throw std::bad_alloc.
struct StdException {
    void* vtable;
    const char* message;
    int32_t ownsMessage;
};
MH2_SIZE(StdException, 0xC);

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

// What a hash map bucket holds.
struct HashEntry {
    word_t value;
    const char* key;
};
MH2_SIZE(HashEntry, 0x8);

enum : uint32_t {
    kStringInPlace = 16,         // a std::string with a smaller capacity keeps its text in place
    kStringToEnd = 0xFFFFFFFFu,  // std::string::npos
    kHashBuckets = 16
};

// StringHashMap_t, seen as its buckets.
struct StringHashBuckets {
    StdVector<HashEntry> buckets[kHashBuckets];
};
MH2_SIZE(StringHashBuckets, 0x100);

// ---- Other functions and data -------------------------------------------------------------------

extern "C" {
extern uint8_t vt_std_bad_alloc_0063BC58[];
extern uint8_t g_ThrowInfoBadAlloc_00681288[];

// @abi 0x005344D0 void(s0,s1)
void Construct16_005344D0(uint16_t* dest, const uint16_t* source);
// @abi 0x00535270 void(ecx,s0,s1,s2,s3)
void vector_u16_t_InsertN_00535270(StdVector<uint16_t>* self, StdVector<uint16_t>* container, uint16_t* position,
    uint32_t count, const uint16_t* value);
// @abi 0x00545C20 void(ecx,s0,s1,s2,s3)
void vector_String_t_insertN_00545C20(StdVector<String_t>* self, StdVector<String_t>* container, String_t* position,
    uint32_t count, const String_t* value);
// @abi 0x00545F80 eax(s0,s1,s2,s3,s4,s5:b)
StdString* string_uninitializedCopy_00545F80(const StdString* first, const StdString* last, StdString* dest,
    void* allocator, StdString* destTag, uint8_t tag);
// @abi 0x007D21D0 void(ecx,s0)
void VectorPushBack8_007D21D0(StdVector<HashEntry>* self, const HashEntry* entry);
// @abi 0x007AA2E0 eax(ecx,s0,s1,s2)
StdString* string_assign_007AA2E0(StdString* self, const StdString* other, uint32_t from, uint32_t count);

// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);

// @abi 0x00618642 eax(ecx,s0)
void* exception_00618642(StdException* self, const char* const* message);
// @abi 0x00618964 void(s0,s1)
void _CxxThrowException_00618964(void* object, void* throwInfo);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x006185D6 eax(s0,s1,s2,s3)
int32_t _memmove_s_006185D6(void* dest, uint32_t destSize, const void* source, uint32_t count);

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
}

static inline int32_t StringCount(const StdString* first, const StdString* last)
{
    return (int32_t)(((const uint8_t*)last - (const uint8_t*)first) / (ptrdiff_t)sizeof(StdString));
}

// Number of whole elements between two addresses, for sizes that are a power of two. Written as a shift, like
// the original: a stray part of an element is dropped (a C++ pointer difference may assume there is none).
template <class T> static inline int32_t WholeCount(const T* first, const T* last)
{
    static_assert((sizeof(T) & (sizeof(T) - 1)) == 0, "the element size must be a power of two");
    return (int32_t)(((intptr_t)last - (intptr_t)first) >> __builtin_ctz((uint32_t)sizeof(T)));
}

static inline void CopyEntry(HashEntry* to, const HashEntry* from)
{
    to->value = from->value;
    to->key = from->key;
}

// Memory for count elements; throws std::bad_alloc when the size does not fit in 32 bits.
template <class T> static inline T* AllocateArray(uint32_t count)
{
    if (count > 0 && 0xFFFFFFFFu / count < sizeof(T)) {
        const char* message = nullptr;
        StdException error;
        exception_00618642(&error, &message);
        error.vtable = vt_std_bad_alloc_0063BC58;
        _CxxThrowException_00618964(&error, g_ThrowInfoBadAlloc_00681288);
    }
    return (T*)Mem_Alloc_00580ED0(count * (uint32_t)sizeof(T));
}

// ---- std::vector of 16-bit values ---------------------------------------------------------------

// Copies a range into raw memory and returns the end of the copy.
// @fn 0x005344F0 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" uint16_t* UninitCopy16_005344F0(const uint16_t* first, const uint16_t* last, uint16_t* dest,
    void* /*allocator*/, uint16_t* /*destTag*/, uint8_t /*tag*/)
{
    for (; first != last; first++, dest++) {
        Construct16_005344D0(dest, first);
    }
    return dest;
}

// Puts count copies of value into raw memory.
// @fn 0x00534600 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void UninitFill16_00534600(uint16_t* dest, uint32_t count, const uint16_t* value, void* /*allocator*/,
    const uint16_t* /*valueTag*/, uint8_t /*tag*/)
{
    for (; count > 0; count--, dest++) {
        Construct16_005344D0(dest, value);
    }
}

// std::copy_backward; returns the start of the destination.
// @fn 0x00534B80 eax(s0,s1,s2)
extern "C" uint16_t* CopyBackward16_00534B80(const uint16_t* first, const uint16_t* last, uint16_t* destEnd)
{
    uint16_t* destBegin = destEnd - (last - first);
    while (last != first) {
        last--;
        destEnd--;
        *destEnd = *last;
    }
    return destBegin;
}

// Puts count copies of value at dest and returns the end of them.
// @fn 0x005350C0 eax(ecx,s0,s1,s2)
extern "C" uint16_t* UninitFillN16_005350C0(StdVector<uint16_t>* self, uint16_t* dest, uint32_t count,
    const uint16_t* value)
{
    UninitFill16_00534600(dest, count, value, self, value, 0);
    return dest + (int32_t)count;
}

// Removes [first, last) and returns, through result, an iterator to what followed it.
// @fn 0x00535100 eax(ecx,s0,s1:2,s3:2)
extern "C" StdVectorIterator<uint16_t>* vector_u16_t_Erase_00535100(StdVector<uint16_t>* self,
    StdVectorIterator<uint16_t>* result, StdVectorIterator<uint16_t> first, StdVectorIterator<uint16_t> last)
{
    if (!first.container || first.container != last.container) {
        _invalid_parameter_noinfo_00618954();
    }
    if (first.position != last.position) {
        const uint16_t* oldLast = self->last;
        uint16_t* newLast = first.position + (oldLast - last.position);
        uint16_t* dest = first.position;
        for (const uint16_t* source = last.position; source != oldLast; source++, dest++) {
            *dest = *source;
        }
        self->last = newLast;
    }
    result->position = first.position;
    result->container = first.container;
    return result;
}

// Copies the values between two iterators to dest and returns the end of the copy.
// @fn 0x00535170 eax(ecx,s0:2,s2:2,s4)
extern "C" uint16_t* UninitCopyRange16_00535170(StdVector<uint16_t>* self, StdVectorIterator<uint16_t> first,
    StdVectorIterator<uint16_t> last, uint16_t* dest)
{
    return UninitCopy16_005344F0(first.position, last.position, dest, self, dest, 0);
}

// The same for plain pointers.
// @fn 0x005351A0 eax(ecx,s0,s1,s2)
extern "C" uint16_t* UninitCopy16Thunk_005351A0(StdVector<uint16_t>* self, const uint16_t* first,
    const uint16_t* last, uint16_t* dest)
{
    return UninitCopy16_005344F0(first, last, dest, self, dest, 0);
}

// Inserts value before where and returns, through result, an iterator to it.
// The checks are the library's iterator checks.
// @fn 0x005355B0 eax(ecx,s0,s1:2,s3)
extern "C" StdVectorIterator<uint16_t>* vector_u16_t_Insert_005355B0(StdVector<uint16_t>* self,
    StdVectorIterator<uint16_t>* result, StdVectorIterator<uint16_t> where, const uint16_t* value)
{
    int32_t index = 0;
    uint16_t* first = self->first;
    if (first && WholeCount(first, self->last) != 0) {
        if (first > self->last) {
            _invalid_parameter_noinfo_00618954();
        }
        if (!where.container || where.container != self) {
            _invalid_parameter_noinfo_00618954();
        }
        index = WholeCount(first, where.position);
    }

    vector_u16_t_InsertN_00535270(self, where.container, where.position, 1, value);

    first = self->first;
    if (first > self->last) {
        _invalid_parameter_noinfo_00618954();
    }
    uint16_t* inserted = first + index;
    if (inserted > self->last || inserted < self->first) {
        _invalid_parameter_noinfo_00618954();
    }
    result->position = inserted;
    result->container = self;
    return result;
}

// @fn 0x00535640 void(ecx,s0)
extern "C" void vector_u16_t_PushBack_00535640(StdVector<uint16_t>* self, const uint16_t* value)
{
    uint16_t* first = self->first;
    uint32_t size = first ? (uint32_t)(self->last - first) : 0;
    if (first && size < (uint32_t)(self->end - first)) {
        uint16_t* last = self->last;
        UninitFill16_00534600(last, 1, value, self, value, 0);
        self->last = last + 1;
        return;
    }

    uint16_t* last = self->last;
    if (first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<uint16_t> inserted;
    StdVectorIterator<uint16_t> where = {self, last};
    vector_u16_t_Insert_005355B0(self, &inserted, where, value);
}

// ---- StringHashMap_t ----------------------------------------------------------------------------

// The ELF hash with 13 * character, plus the length. text points at the string's pointer
// (a String_t starts with one).
// @fn 0x00537A40 eax(s0)
extern "C" int32_t HashString_00537A40(const char* const* text)
{
    const char* start = *text;
    const char* p = start;
    uint32_t hash = 0;
    for (; *p != 0; p++) {
        hash = (hash << 4) + (uint32_t)((int8_t)*p * 13);
        uint32_t high = hash & 0xF0000000u;
        if (high != 0) {
            hash ^= (high >> 24) ^ high;
        }
    }
    return (int32_t)(hash + (uint32_t)(p - start));
}

// std::fill
// @fn 0x00539D40 void(s0,s1,s2)
extern "C" void Fill8_00539D40(HashEntry* first, HashEntry* last, const HashEntry* value)
{
    for (; first != last; first++) {
        CopyEntry(first, value);
    }
}

// Removes [first, last) from a bucket and returns, through result, an iterator to what followed it.
// The other hash maps with two-word entries use it too.
// @fn 0x00539E60 eax(ecx,s0,s1:2,s3:2)
extern "C" StdVectorIterator<HashEntry>* vector_t_Erase8_00539E60(StdVector<HashEntry>* self,
    StdVectorIterator<HashEntry>* result, StdVectorIterator<HashEntry> first, StdVectorIterator<HashEntry> last)
{
    if (!first.container || first.container != last.container) {
        _invalid_parameter_noinfo_00618954();
    }
    if (first.position != last.position) {
        const HashEntry* oldLast = self->last;
        HashEntry* newLast = first.position + (oldLast - last.position);
        HashEntry* dest = first.position;
        for (const HashEntry* source = last.position; source != oldLast; source++, dest++) {
            CopyEntry(dest, source);
        }
        self->last = newLast;
    }
    result->position = first.position;
    result->container = first.container;
    return result;
}

// Empties every bucket and frees its memory.
// @fn 0x0053A600 void(ecx)
extern "C" void StringHashMap_t_ClearBuckets_0053A600(StringHashBuckets* self)
{
    for (uint32_t i = 0; i < kHashBuckets; i++) {
        StdVector<HashEntry>* bucket = &self->buckets[i];

        HashEntry* last = bucket->last;
        if (bucket->first > last) {
            _invalid_parameter_noinfo_00618954();
        }
        HashEntry* first = bucket->first;
        if (first > bucket->last) {
            _invalid_parameter_noinfo_00618954();
        }
        StdVectorIterator<HashEntry> next;
        StdVectorIterator<HashEntry> from = {bucket, first};
        StdVectorIterator<HashEntry> to = {bucket, last};
        vector_t_Erase8_00539E60(bucket, &next, from, to);

        HashEntry* storage = bucket->first;
        bucket->first = nullptr;
        bucket->last = nullptr;
        bucket->end = nullptr;
        if (storage) {
            Mem_Free_00580EF0(storage);
        }
    }
}

// Adds value under key. Both are passed by address; an existing entry is not replaced.
// @fn 0x0053A690 void(ecx,s0,s1)
extern "C" void StringHashMap_t_Insert_0053A690(StringHashBuckets* self, const word_t* value, const char* const* key)
{
    int32_t hash = HashString_00537A40(key);
    uint32_t magnitude = hash < 0 ? 0u - (uint32_t)hash : (uint32_t)hash;
    HashEntry entry;
    entry.value = *value;
    entry.key = *key;
    VectorPushBack8_007D21D0(&self->buckets[magnitude % kHashBuckets], &entry);
}

// ---- Allocation ---------------------------------------------------------------------------------

// std::vector<std::string>::size
// @fn 0x0053F900 eax(ecx)
extern "C" int32_t string_size_0053F900(const StdVector<StdString>* self)
{
    if (!self->first) {
        return 0;
    }
    return StringCount(self->first, self->last);
}

// @fn 0x0053F930 eax(s0,s1)
extern "C" StdString* string_allocate_0053F930(uint32_t count, const void* /*hint*/)
{
    return AllocateArray<StdString>(count);
}

// Used for every element of 8 bytes: String_t, Vec2 and hash map entries.
// @fn 0x0053F9A0 eax(s0,s1)
extern "C" String_t* allocator_8_allocate_0053F9A0(uint32_t count, const void* /*hint*/)
{
    return AllocateArray<String_t>(count);
}

// ---- std::vector<String_t> ----------------------------------------------------------------------

// Copy-constructs a string in place.
// @fn 0x00543320 void(s0,s1)
extern "C" void vector_String_t_construct_00543320(String_t* dest, const String_t* source)
{
    if (dest) {
        String_t_String_t_005FDE20(dest, source);
    }
}

// std::fill
// @fn 0x00543610 void(s0,s1,s2)
extern "C" void vector_String_t_fill_00543610(String_t* first, String_t* last, const String_t* value)
{
    for (; first != last; first++) {
        String_t_AssignString_005FDD40(first, value);
    }
}

// Copy-constructs a range in raw memory and returns the end of the copy.
// @fn 0x00543640 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" String_t* vector_String_t_uninitializedCopy_00543640(const String_t* first, const String_t* last,
    String_t* dest, void* /*allocator*/, String_t* /*destTag*/, uint8_t /*tag*/)
{
    for (; first != last; first++, dest++) {
        vector_String_t_construct_00543320(dest, first);
    }
    return dest;
}

// std::copy_backward; returns the start of the destination.
// @fn 0x00544000 eax(s0,s1,s2)
extern "C" String_t* vector_String_t_copyBackward_00544000(const String_t* first, const String_t* last,
    String_t* destEnd)
{
    String_t* destBegin = destEnd - (last - first);
    while (last != first) {
        last--;
        destEnd--;
        String_t_AssignString_005FDD40(destEnd, last);
    }
    return destBegin;
}

// Constructs count copies of value in raw memory.
// @fn 0x00544040 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void vector_String_t_uninitializedFillN_00544040(String_t* dest, uint32_t count, const String_t* value,
    void* /*allocator*/, const String_t* /*valueTag*/, uint8_t /*tag*/)
{
    for (; count > 0; count--, dest++) {
        vector_String_t_construct_00543320(dest, value);
    }
}

// Constructs count copies of value at dest and returns the end of them.
// @fn 0x00544FD0 eax(ecx,s0,s1,s2)
extern "C" String_t* vector_String_t_ufill_00544FD0(StdVector<String_t>* self, String_t* dest, uint32_t count,
    const String_t* value)
{
    vector_String_t_uninitializedFillN_00544040(dest, count, value, self, value, 0);
    return dest + (int32_t)count;
}

// @fn 0x00545010 void(s0,s1)
extern "C" void vector_String_t_destroyRange_00545010(String_t* first, String_t* last)
{
    for (; first != last; first++) {
        String_t_Dtor_005FDB40(first);
    }
}

// Constructs copies of a range at dest and returns the end of them.
// @fn 0x00545A90 eax(ecx,s0,s1,s2)
extern "C" String_t* vector_String_t_ucopy_00545A90(StdVector<String_t>* self, const String_t* first,
    const String_t* last, String_t* dest)
{
    return vector_String_t_uninitializedCopy_00543640(first, last, dest, self, dest, 0);
}

// Inserts value before where and returns, through result, an iterator to it.
// @fn 0x00546180 eax(ecx,s0,s1:2,s3)
extern "C" StdVectorIterator<String_t>* vector_String_t_insert_00546180(StdVector<String_t>* self,
    StdVectorIterator<String_t>* result, StdVectorIterator<String_t> where, const String_t* value)
{
    int32_t index = 0;
    String_t* first = self->first;
    if (first && WholeCount(first, self->last) != 0) {
        if (first > self->last) {
            _invalid_parameter_noinfo_00618954();
        }
        if (!where.container || where.container != self) {
            _invalid_parameter_noinfo_00618954();
        }
        index = WholeCount(first, where.position);
    }

    vector_String_t_insertN_00545C20(self, where.container, where.position, 1, value);

    first = self->first;
    if (first > self->last) {
        _invalid_parameter_noinfo_00618954();
    }
    String_t* inserted = first + index;
    if (inserted > self->last || inserted < self->first) {
        _invalid_parameter_noinfo_00618954();
    }
    result->position = inserted;
    result->container = self;
    return result;
}

// @fn 0x00546290 void(ecx,s0)
extern "C" void vector_String_t_push_back_00546290(StdVector<String_t>* self, const String_t* value)
{
    String_t* first = self->first;
    uint32_t size = first ? (uint32_t)(self->last - first) : 0;
    if (first && size < (uint32_t)(self->end - first)) {
        String_t* last = self->last;
        vector_String_t_uninitializedFillN_00544040(last, 1, value, self, value, 0);
        self->last = last + 1;
        return;
    }

    String_t* last = self->last;
    if (first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<String_t> inserted;
    StdVectorIterator<String_t> where = {self, last};
    vector_String_t_insert_00546180(self, &inserted, where, value);
}

// ---- std::string and std::vector<std::string> ---------------------------------------------------

// Frees the text if it is on the heap and makes the string empty.
static inline void TidyString(StdString* string)
{
    if (string->capacity >= kStringInPlace) {
        Mem_Free_00580EF0(string->text.heap);
    }
    string->capacity = kStringInPlace - 1;
    string->length = 0;
    string->text.inPlace[0] = 0;
}

// @fn 0x00545040 void(s0)
extern "C" void string_Tidy_00545040(StdString* string)
{
    TidyString(string);
}

// @fn 0x00545AC0 void(s0,s1,s2,s3:b)
extern "C" void string_destroyRange_00545AC0(StdString* first, StdString* last, void* /*allocator*/, uint8_t /*tag*/)
{
    for (; first != last; first++) {
        TidyString(first);
    }
}

// Copy-constructs a string in place.
// @fn 0x00545B00 void(s0,s1)
extern "C" void string_copyConstruct_00545B00(StdString* dest, const StdString* source)
{
    if (dest) {
        dest->length = 0;
        dest->capacity = kStringInPlace - 1;
        dest->text.inPlace[0] = 0;
        string_assign_007AA2E0(dest, source, 0, kStringToEnd);
    }
}

// std::fill
// @fn 0x00545EB0 void(s0,s1,s2)
extern "C" void string_fill_00545EB0(StdString* first, StdString* last, const StdString* value)
{
    for (; first != last; first++) {
        string_assign_007AA2E0(first, value, 0, kStringToEnd);
    }
}

// Constructs count copies of value in raw memory.
// @fn 0x00545EE0 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void string_uninitializedFillN_00545EE0(StdString* dest, uint32_t count, const StdString* value,
    void* /*allocator*/, const StdString* /*valueTag*/, uint8_t /*tag*/)
{
    for (; count > 0; count--, dest++) {
        string_copyConstruct_00545B00(dest, value);
    }
}

// Moves a range backwards by swapping each string with the one it replaces.
// @fn 0x005460A0 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void string_copyBackward_005460A0(StdString* first, StdString* last, StdString* destEnd,
    word_t /*tag*/, word_t /*tag*/, uint8_t /*tag*/)
{
    while (last != first) {
        last--;
        destEnd--;

        StdString::Text text = destEnd->text;
        destEnd->text = last->text;
        last->text = text;

        uint32_t length = destEnd->length;
        destEnd->length = last->length;
        last->length = length;

        uint32_t capacity = destEnd->capacity;
        destEnd->capacity = last->capacity;
        last->capacity = capacity;
    }
}

// The same, returning the start of the destination.
// @fn 0x00546230 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" StdString* string_copyBackward2_00546230(StdString* first, StdString* last, StdString* destEnd,
    word_t /*tag*/, word_t swapTag, uint8_t /*tag*/)
{
    string_copyBackward_005460A0(first, last, destEnd, (word_t)destEnd, swapTag, 0);
    return destEnd - StringCount(first, last);
}

// Constructs count copies of value at dest and returns the end of them.
// @fn 0x00546320 eax(ecx,s0,s1,s2)
extern "C" StdString* string_ufill_00546320(StdVector<StdString>* self, StdString* dest, uint32_t count,
    const StdString* value)
{
    string_uninitializedFillN_00545EE0(dest, count, value, self, value, 0);
    return dest + (int32_t)count;
}

// Constructs copies of a range at dest and returns the end of them.
// @fn 0x00546360 eax(ecx,s0,s1,s2)
extern "C" StdString* string_ucopy_00546360(StdVector<StdString>* self, const StdString* first,
    const StdString* last, StdString* dest)
{
    return string_uninitializedCopy_00545F80(first, last, dest, self, dest, 0);
}

// Moves a range towards the end of the vector and returns its new start. The two tags are
// uninitialized empty objects in the original, which happen to hold last.
// @fn 0x00546390 eax(s0,s1,s2)
extern "C" StdString* string_moveBackward_00546390(StdString* first, StdString* last, StdString* destEnd)
{
    return string_copyBackward2_00546230(first, last, destEnd, (word_t)last, (word_t)last, 0);
}

// ---- std::vector of words and of key frames -----------------------------------------------------

// Moves a range of words to dest and returns the end of the copy.
// @fn 0x0054F650 eax(s0,s1,s2)
extern "C" word_t* ptrUninitializedCopy_0054F650(const word_t* first, const word_t* last, word_t* dest)
{
    int32_t count = WholeCount(first, last);
    if (count != 0) {
        uint32_t size = (uint32_t)count * (uint32_t)sizeof(word_t);
        _memmove_s_006185D6(dest, size, first, size);
    }
    return dest + count;
}

// @fn 0x00551880 eax(s0,s1)
extern "C" KeyFrame_t* allocator_KeyFrame_t_allocate_00551880(uint32_t count, const void* /*hint*/)
{
    return AllocateArray<KeyFrame_t>(count);
}

// std::copy_backward; destEnd is the end of the destination.
// @fn 0x005518E0 void(s0,s1,s2,s3,s4:b,s5:b)
extern "C" void vector_KeyFrame_t_copyBackward_005518E0(KeyFrame_t* first, KeyFrame_t* last, KeyFrame_t* destEnd,
    KeyFrame_t* /*destTag*/, uint8_t /*tag*/, uint8_t /*tag*/)
{
    while (last != first) {
        last--;
        destEnd--;
        destEnd->offsetX = last->offsetX;
        destEnd->offsetY = last->offsetY;
        destEnd->scaleX = last->scaleX;
        destEnd->scaleY = last->scaleY;
        destEnd->time = last->time;
    }
}
