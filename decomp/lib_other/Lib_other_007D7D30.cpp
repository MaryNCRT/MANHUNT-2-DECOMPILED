// Library code the compiler put into the game: pieces of std::vector for several element types,
// the heap and insertion parts of std::sort for a 12-byte entry with a float key, two exception
// helpers, and parts of zlib 1.1.4 (deflate output/input, inflate blocks and codes).
//
// The std::vector helpers forward unused words (the allocator, a repeated argument, an empty tag
// object); they are declared because the callers really pass them. Where the original has an
// exception frame, its handler only cleans up after a throwing copy; that part is not written out.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"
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
    void* container;
    T* position;
};

// Element of the 0x14-byte vector; begins with a string that has to be destroyed.
struct StringEntry {
    String_t text;
    uint32_t words[3];
};
MH2_SIZE(StringEntry, 0x14);

struct Pair8 {
    uint32_t words[2];
};
MH2_SIZE(Pair8, 0x8);

// Random effect of a level's settings (LevelSettings_t_PickRandomFx).
struct RandomFx {
    float weight;
    uint32_t words[20];
};
MH2_SIZE(RandomFx, 0x54);

struct SortEntry {
    float key;
    word_t value1;
    word_t value2;
};
MH2_SIZE(SortEntry, 0xC);

struct StdException {
    void* vtable;
    const char* what;
    int32_t ownsWhat;
};
MH2_SIZE(StdException, 0xC);

struct StdLogicError {
    StdException base;
    uint32_t allocator;
    union {
        char inPlace[16];
        char* heap;  // used when capacity is 16 or more
    } text;
    uint32_t length;
    uint32_t capacity;
};
MH2_OFFSET(StdLogicError, text, 0x10);
MH2_OFFSET(StdLogicError, length, 0x20);
MH2_OFFSET(StdLogicError, capacity, 0x24);

struct deflate_state;

struct z_stream {
    uint8_t* next_in;
    uint32_t avail_in;
    uint32_t total_in;
    uint8_t* next_out;
    uint32_t avail_out;
    uint32_t total_out;
    const char* msg;
    deflate_state* state;
    void* zalloc;  // void* (opaque, items, size)
    void* zfree;   // void (opaque, address)
    void* opaque;
    int32_t data_type;
    uint32_t adler;
    uint32_t reserved;
};
MH2_OFFSET(z_stream, state, 0x1C);
MH2_OFFSET(z_stream, adler, 0x30);
MH2_SIZE(z_stream, 0x38);

// Only the start, as far as it is used here.
struct deflate_state {
    z_stream* strm;
    int32_t status;
    uint8_t* pending_buf;
    uint32_t pending_buf_size;
    uint8_t* pending_out;  // next pending byte to output
    uint32_t pending;      // number of bytes waiting there
    int32_t noheader;      // no zlib header, so no checksum either
};
MH2_OFFSET(deflate_state, noheader, 0x18);

struct inflate_codes_state {
    int32_t mode;
    uint32_t len;
    uint32_t sub[2];
    uint8_t lbits;
    uint8_t dbits;
    const void* ltree;
    const void* dtree;
};
MH2_OFFSET(inflate_codes_state, lbits, 0x10);
MH2_OFFSET(inflate_codes_state, ltree, 0x14);
MH2_SIZE(inflate_codes_state, 0x1C);

enum InflateBlockMode {
    BLOCK_TYPE = 0,
    BLOCK_BTREE = 4,
    BLOCK_DTREE = 5,
    BLOCK_CODES = 6,
};

struct inflate_blocks_state {
    int32_t mode;
    union {
        uint32_t left;
        struct {
            uint32_t table;
            uint32_t index;
            uint32_t* blens;
            uint32_t bb;
            void* tb;
        } trees;
        struct {
            inflate_codes_state* codes;
        } decode;
    } sub;
    int32_t last;
    uint32_t bitk;
    uint32_t bitb;
    void* hufts;
    uint8_t* window;
    uint8_t* end;
    uint8_t* read;
    uint8_t* write;
    void* checkfn;  // uint32_t (check, buffer, length); may be null
    uint32_t check;
};
MH2_OFFSET(inflate_blocks_state, sub.trees.blens, 0xC);
MH2_OFFSET(inflate_blocks_state, bitk, 0x1C);
MH2_OFFSET(inflate_blocks_state, window, 0x28);
MH2_OFFSET(inflate_blocks_state, checkfn, 0x38);
MH2_SIZE(inflate_blocks_state, 0x40);

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
void* vector_CopyBackwardDispatch_004CC020(StringEntry* first, StringEntry* last, StringEntry* destEnd,
                                         StringEntry* destEndAgain, StringEntry* destEndThird, uint8_t tag);
void LipsyncEntry_t_CopyConstruct_007D78A0(StringEntry* dest, const StringEntry* source);
StringEntry* vector_UninitializedCopy_007D7CA0(const StringEntry* first, const StringEntry* last, StringEntry* dest,
                                                void* allocator, StringEntry* destAgain, uint8_t tag);
void String_t_Dtor_005FDB40(String_t* self);
void CopyPair_004EA650(Pair8* dest, const Pair8* source);

void AdjustHeap_005B9950(SortEntry* first, int32_t hole, int32_t count, SortEntry value, word_t compare);
void AdjustHeapDesc_005B9AA0(SortEntry* first, int32_t hole, int32_t count, SortEntry value, word_t compare);
void Rotate_005B9570(SortEntry* first, SortEntry* middle, SortEntry* last, word_t unused1, word_t unused2);

void vector__Xlen_004195E0();
void VectorXran_005C9240();
word_t* AllocateArray4_004A18B0(uint32_t count, word_t hint);
word_t* FillN4_004A4010(word_t* first, uint32_t count, const word_t* value);

void* Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
void* exception_00618642(StdException* self, const char* const* message);
void exception_Dtor_006186E8(StdException* self);
void _CxxThrowException_00618964(void* object, const void* throwInfo);
void _invalid_parameter_noinfo_00618954();
int32_t _memmove_s_006185D6(void* dest, uint32_t destSize, const void* source, uint32_t count);

uint32_t adler32_0060F2E0(uint32_t adler, const uint8_t* data, uint32_t length);

extern uint8_t vt_std_bad_alloc_0063BC58[];
extern uint8_t vt_std_logic_error_0063BC74[];
extern uint8_t g_ThrowInfoBadAlloc_00681288[];
}
// @abi 0x004CC020 eax(s0,s1,s2,s3,s4,s5:b)
// @abi 0x007D78A0 void(s0,s1)
// @abi 0x007D7CA0 eax(s0,s1,s2,s3,s4,s5:b)
// @abi 0x005FDB40 void(ecx)
// @abi 0x004EA650 void(s0,s1)
// @abi 0x005B9950 void(s0,s1,s2,s3:3,s6)
// @abi 0x005B9AA0 void(s0,s1,s2,s3:3,s6)
// @abi 0x005B9570 void(s0,s1,s2,s3,s4)
// @abi 0x004195E0 void()
// @abi 0x005C9240 void()
// @abi 0x004A18B0 eax(s0,s1)
// @abi 0x004A4010 eax(s0,s1,s2)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x00618642 eax(ecx,s0)
// @abi 0x006186E8 void(ecx)
// @abi 0x00618964 void(s0,s1)
// @abi 0x00618954 void()
// @abi 0x006185D6 eax(s0,s1,s2,s3)
// @abi 0x0060F2E0 eax(s0,s1,s2)

// Number of whole elements between two addresses.
template <class T> static int32_t CountBetween(const T* first, const T* last)
{
    return (int32_t)((const uint8_t*)last - (const uint8_t*)first) / (int32_t)sizeof(T);
}

// Allocates an array, or throws std::bad_alloc if its size does not fit in 32 bits.
static void* AllocateArray(uint32_t count, uint32_t elementSize)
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

// ---- std::vector of 0x14-byte entries that start with a string -----------------------------------

// Copies a range to the storage that ends at destEnd, last entry first.
// @fn 0x007D7D30 eax(s0,s1,s2)
extern "C" void* vector_MoveBackward_007D7D30(StringEntry* first, StringEntry* last, StringEntry* destEnd)
{
    return vector_CopyBackwardDispatch_004CC020(first, last, destEnd, destEnd, destEnd, 0);
}

// Copy-constructs count entries from one value in raw storage.
// @fn 0x007D7D70 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void vector_UninitializedFillN_007D7D70(StringEntry* dest, uint32_t count, const StringEntry* value,
                                                   void* allocator, const StringEntry* valueAgain, uint8_t tag)
{
    for (; count > 0; count--) {
        LipsyncEntry_t_CopyConstruct_007D78A0(dest, value);
        dest++;
    }
}

// The same, returning the end of the filled range.
// @fn 0x004BE410 eax(ecx,s0,s1,s2)
extern "C" StringEntry* vector_UninitializedFillNRet_004BE410(void* allocator, StringEntry* dest, uint32_t count,
                                                              const StringEntry* value)
{
    vector_UninitializedFillN_007D7D70(dest, count, value, allocator, value, 0);
    return dest + count;
}

// Destroys the strings of a range of entries.
// @fn 0x007D7E40 void(s0,s1)
extern "C" void vector_DestroyRange_007D7E40(StringEntry* first, StringEntry* last)
{
    for (; first != last; first++) {
        String_t_Dtor_005FDB40(&first->text);
    }
}

// Destroys all entries, frees the storage and leaves the vector empty.
// @fn 0x007D7E80 void(ecx)
extern "C" void vector_Tidy_007D7E80(StdVector<StringEntry>* self)
{
    if (self->first != nullptr) {
        StringEntry* last = self->last;
        for (StringEntry* entry = self->first; entry != last; entry++) {
            String_t_Dtor_005FDB40(&entry->text);
        }
        Mem_Free_00580EF0(self->first);
    }
    self->first = nullptr;
    self->last = nullptr;
    self->end = nullptr;
}

// Copy-constructs a range in raw storage; returns the end of the new range.
// @fn 0x004756F0 eax(ecx,s0,s1,s2)
extern "C" StringEntry* vector_UninitializedMove_004756F0(void* allocator, const StringEntry* first,
                                                          const StringEntry* last, StringEntry* dest)
{
    return vector_UninitializedCopy_007D7CA0(first, last, dest, allocator, dest, 0);
}

// ---- std::vector of 16-bit values ------------------------------------------------------------

// Copies a range, which may overlap its destination; returns the end of the copy.
// @fn 0x007D7E00 eax(s0,s1,s2)
extern "C" uint16_t* vector_MoveU16_007D7E00(const uint16_t* first, const uint16_t* last, uint16_t* dest)
{
    int32_t count = (int32_t)((const uint8_t*)last - (const uint8_t*)first) >> 1;
    if (count != 0) {
        uint32_t size = (uint32_t)count * 2;
        _memmove_s_006185D6(dest, size, first, size);
    }
    return dest + count;
}

// Fills count values; returns the end of the filled range.
// @fn 0x004CC2A0 eax(s0,s1,s2)
extern "C" uint16_t* vector_FillNU16_004CC2A0(uint16_t* first, uint32_t count, const uint16_t* value)
{
    uint16_t* dest = first;
    for (uint32_t left = count; left > 0; left--) {
        *dest++ = *value;
    }
    return first + count;
}

// ---- Small shared pieces -----------------------------------------------------------------------

// Empty function; the linker merged many unrelated empty functions into this one.
// @fn 0x004E1150 void()
extern "C" void NullStub_004E1150()
{
}

// Destroys a std::logic_error and frees it if bit 0 of the flags is set.
// @fn 0x005723C0 eax(ecx,s0:b)
extern "C" StdLogicError* logic_error_ScalarDeletingDtor_005723C0(StdLogicError* self, uint8_t flags)
{
    self->base.vtable = vt_std_logic_error_0063BC74;
    if (self->capacity >= 16) {
        Mem_Free_00580EF0(self->text.heap);
    }
    self->capacity = 15;
    self->length = 0;
    self->text.inPlace[0] = 0;
    exception_Dtor_006186E8(&self->base);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- std::sort of 12-byte entries by their float key -----------------------------------------------
// The plain versions sort upwards, the Desc versions downwards. The trailing words are the
// comparison object and the library's unused type arguments.

// Moves a value up from a hole in the heap to where it belongs (largest key on top).
// @fn 0x005B94F0 void(s0,s1,s2,s3:3,s6)
extern "C" void PushHeap_005B94F0(SortEntry* first, int32_t hole, int32_t top, SortEntry value, word_t compare)
{
    int32_t parent = (hole - 1) / 2;
    while (top < hole && first[parent].key < value.key) {
        first[hole] = first[parent];
        hole = parent;
        parent = (hole - 1) / 2;
    }
    first[hole] = value;
}

// The same with the smallest key on top.
// @fn 0x005B9680 void(s0,s1,s2,s3:3,s6)
extern "C" void PushHeapDesc_005B9680(SortEntry* first, int32_t hole, int32_t top, SortEntry value, word_t compare)
{
    int32_t parent = (hole - 1) / 2;
    while (top < hole && first[parent].key > value.key) {
        first[hole] = first[parent];
        hole = parent;
        parent = (hole - 1) / 2;
    }
    first[hole] = value;
}

// Turns a range into a heap.
// @fn 0x005B9CF0 void(s0,s1,s2,s3,s4)
extern "C" void MakeHeap_005B9CF0(SortEntry* first, SortEntry* last, word_t compare, word_t unused1, word_t unused2)
{
    int32_t count = CountBetween(first, last);
    for (int32_t hole = count / 2; hole > 0;) {
        hole--;
        AdjustHeap_005B9950(first, hole, count, first[hole], compare);
    }
}

// @fn 0x005B9E20 void(s0,s1,s2,s3,s4)
extern "C" void MakeHeapDesc_005B9E20(SortEntry* first, SortEntry* last, word_t compare, word_t unused1, word_t unused2)
{
    int32_t count = CountBetween(first, last);
    for (int32_t hole = count / 2; hole > 0;) {
        hole--;
        AdjustHeapDesc_005B9AA0(first, hole, count, first[hole], compare);
    }
}

// Moves the entry at `next` down to `position`, shifting the ones between up by one.
static void InsertAt(SortEntry* position, SortEntry* next)
{
    if (position != next) {
        Rotate_005B9570(position, next, next + 1, 0, 0);
    }
}

// @fn 0x005BA3A0 void(s0,s1,s2)
extern "C" void InsertionSort_005BA3A0(SortEntry* first, SortEntry* last, word_t compare)
{
    if (first == last) {
        return;
    }
    for (SortEntry* next = first + 1; next != last; next++) {
        SortEntry* position = first;
        if (!(first->key > next->key)) {
            // The first entry stops this search, so it needs no bounds check.
            position = next;
            while (position[-1].key > next->key) {
                position--;
            }
        }
        InsertAt(position, next);
    }
}

// @fn 0x005BA930 void(s0,s1,s2)
extern "C" void InsertionSortDesc_005BA930(SortEntry* first, SortEntry* last, word_t compare)
{
    if (first == last) {
        return;
    }
    for (SortEntry* next = first + 1; next != last; next++) {
        SortEntry* position = first;
        if (!(next->key > first->key)) {
            position = next;
            while (next->key > position[-1].key) {
                position--;
            }
        }
        InsertAt(position, next);
    }
}

// Sorts a heap by moving its top entry to the end again and again.
// @fn 0x005BA9B0 void(s0,s1,s2)
extern "C" void SortHeap_005BA9B0(SortEntry* first, SortEntry* last, word_t compare)
{
    for (; CountBetween(first, last) > 1; last--) {
        SortEntry value = last[-1];
        last[-1] = *first;
        AdjustHeap_005B9950(first, 0, CountBetween(first, last - 1), value, compare);
    }
}

// @fn 0x005BAA50 void(s0,s1,s2)
extern "C" void SortHeapDesc_005BAA50(SortEntry* first, SortEntry* last, word_t compare)
{
    for (; CountBetween(first, last) > 1; last--) {
        SortEntry value = last[-1];
        last[-1] = *first;
        AdjustHeapDesc_005B9AA0(first, 0, CountBetween(first, last - 1), value, compare);
    }
}

// ---- std::vector of words and of 8-byte pairs ----------------------------------------------------

// vector::erase(first, last) with checked iterators; the result points at the first entry kept.
// @fn 0x005C2470 eax(ecx,s0,s1,s2,s3,s4)
extern "C" StdVectorIterator<word_t>* VectorEraseRange_005C2470(StdVector<word_t>* self, StdVectorIterator<word_t>* result,
                                                                void* firstContainer, word_t* first,
                                                                void* lastContainer, word_t* last)
{
    if (firstContainer == nullptr || firstContainer != lastContainer) {
        _invalid_parameter_noinfo_00618954();
    }
    if (first != last) {
        const int32_t wordShift = sizeof(word_t) == 4 ? 2 : 3;
        int32_t count = (int32_t)((uint8_t*)self->last - (uint8_t*)last) >> wordShift;
        word_t* newLast = first + count;
        if (count > 0) {
            uint32_t size = (uint32_t)count * (uint32_t)sizeof(word_t);
            _memmove_s_006185D6(first, size, last, size);
        }
        self->last = newLast;
    }
    result->position = first;
    result->container = firstContainer;
    return result;
}

// Copy-constructs a range of pairs in raw storage; returns the end of the new range.
// @fn 0x005C26E0 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" Pair8* VectorUninitCopy_005C26E0(const Pair8* first, const Pair8* last, Pair8* dest, void* allocator,
                                            Pair8* destAgain, uint8_t tag)
{
    for (; first != last; first++) {
        CopyPair_004EA650(dest, first);
        dest++;
    }
    return dest;
}

// @fn 0x005C2870 eax(ecx,s0,s1,s2)
extern "C" Pair8* VectorUninitCopyWrap_005C2870(void* allocator, const Pair8* first, const Pair8* last, Pair8* dest)
{
    return VectorUninitCopy_005C26E0(first, last, dest, allocator, dest, 0);
}

// Constructs a vector that holds count copies of a word.
// @fn 0x005C5460 void(ecx,s0,s1)
extern "C" void VectorConstructFill_005C5460(StdVector<word_t>* self, uint32_t count, const word_t* value)
{
    self->first = nullptr;
    self->last = nullptr;
    self->end = nullptr;
    if (count != 0) {
        if (count > 0x3FFFFFFF) {
            vector__Xlen_004195E0();
        }
        word_t* storage = AllocateArray4_004A18B0(count, 0);
        self->first = storage;
        self->last = storage;
        self->end = storage + count;
        self->last = FillN4_004A4010(self->first, count, value);
    }
}

// ---- std::vector<RandomFx> ----------------------------------------------------------------------

// @fn 0x005C8760 eax(ecx)
extern "C" int32_t VectorSize_005C8760(const StdVector<RandomFx>* self)
{
    if (self->first == nullptr) {
        return 0;
    }
    return CountBetween(self->first, self->last);
}

// @fn 0x005C8780 eax(s0,s1)
extern "C" void* VectorAllocate_005C8780(uint32_t count, word_t hint)
{
    return AllocateArray(count, 0x54);
}

// @fn 0x005C8FE0 void(s0,s1)
extern "C" void VectorConstructElement_005C8FE0(RandomFx* dest, const RandomFx* source)
{
    if (dest != nullptr) {
        *dest = *source;
    }
}

// Copy-constructs a range in raw storage; returns the end of the new range.
// @fn 0x005C9000 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" RandomFx* VectorUninitCopy54_005C9000(const RandomFx* first, const RandomFx* last, RandomFx* dest,
                                                 void* allocator, RandomFx* destAgain, uint8_t tag)
{
    for (; first != last; first++) {
        VectorConstructElement_005C8FE0(dest, first);
        dest++;
    }
    return dest;
}

// Copies a range to the storage that ends at destEnd, last entry first; returns the start of the copy.
// @fn 0x005C9090 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" RandomFx* VectorMoveBackward_005C9090(const RandomFx* first, const RandomFx* last, RandomFx* destEnd,
                                                 RandomFx* destEndAgain, RandomFx* destEndThird, uint8_t tag)
{
    RandomFx* destFirst = destEnd - CountBetween(first, last);
    while (last != first) {
        last--;
        destEnd--;
        *destEnd = *last;
    }
    return destFirst;
}

// Assigns one value to every entry of a range.
// @fn 0x005C90E0 void(s0,s1,s2)
extern "C" void VectorFill_005C90E0(RandomFx* first, RandomFx* last, const RandomFx* value)
{
    for (; first != last; first++) {
        *first = *value;
    }
}

// Copy-constructs count entries from one value in raw storage.
// @fn 0x005C9110 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void VectorUninitFill_005C9110(RandomFx* dest, uint32_t count, const RandomFx* value, void* allocator,
                                          const RandomFx* valueAgain, uint8_t tag)
{
    for (; count > 0; count--) {
        VectorConstructElement_005C8FE0(dest, value);
        dest++;
    }
}

// @fn 0x005C91A0 eax(s0,s1,s2)
extern "C" RandomFx* VectorMoveBackwardWrap_005C91A0(const RandomFx* first, const RandomFx* last, RandomFx* destEnd)
{
    return VectorMoveBackward_005C9090(first, last, destEnd, destEnd, destEnd, 0);
}

// Fills raw storage; returns the end of the filled range.
// @fn 0x005C91D0 eax(ecx,s0,s1,s2)
extern "C" RandomFx* VectorUfill_005C91D0(void* allocator, RandomFx* dest, uint32_t count, const RandomFx* value)
{
    VectorUninitFill_005C9110(dest, count, value, allocator, value, 0);
    return dest + count;
}

// @fn 0x005C9210 eax(ecx,s0,s1,s2)
extern "C" RandomFx* VectorUmove_005C9210(void* allocator, const RandomFx* first, const RandomFx* last, RandomFx* dest)
{
    return VectorUninitCopy54_005C9000(first, last, dest, allocator, dest, 0);
}

// vector::operator[] with the library's checks.
// @fn 0x005C95B0 eax(ecx,s0)
extern "C" RandomFx* VectorAt_005C95B0(StdVector<RandomFx>* self, uint32_t index)
{
    RandomFx* first = self->first;
    RandomFx* last = self->last;
    if (first == nullptr || (uint32_t)CountBetween(first, last) <= index) {
        VectorXran_005C9240();  // throws std::out_of_range, never returns
    }
    if (first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    RandomFx* entry = first + index;
    if (entry > self->last || entry < self->first) {
        _invalid_parameter_noinfo_00618954();
    }
    if (entry >= self->last) {
        _invalid_parameter_noinfo_00618954();
    }
    return entry;
}

// Storage for a vector of 0x28-byte elements.
// @fn 0x005F99A0 eax(s0,s1)
extern "C" void* AllocateArray28_005F99A0(uint32_t count, word_t hint)
{
    return AllocateArray(count, 0x28);
}

// ---- zlib 1.1.4 ---------------------------------------------------------------------------------

// Copies as much pending compressed output as fits into the caller's output buffer.
// @fn 0x0060F420 void(eax)
extern "C" void flush_pending_0060F420(z_stream* strm)
{
    uint32_t length = strm->state->pending;
    if (length > strm->avail_out) {
        length = strm->avail_out;
    }
    if (length == 0) {
        return;
    }
    memcpy(strm->next_out, strm->state->pending_out, length);
    strm->next_out += length;
    strm->state->pending_out += length;
    strm->total_out += length;
    strm->avail_out -= length;
    strm->state->pending -= length;
    if (strm->state->pending == 0) {
        strm->state->pending_out = strm->state->pending_buf;
    }
}

// Reads up to size bytes of input, updating the checksum; returns how many were read.
// @fn 0x0060F470 eax(edi,s0,ecx)
extern "C" uint32_t read_buf_0060F470(z_stream* strm, uint8_t* buffer, uint32_t size)
{
    uint32_t length = strm->avail_in;
    if (length > size) {
        length = size;
    }
    if (length == 0) {
        return 0;
    }
    strm->avail_in -= length;
    if (strm->state->noheader == 0) {
        strm->adler = adler32_0060F2E0(strm->adler, strm->next_in, length);
    }
    memcpy(buffer, strm->next_in, length);
    strm->next_in += length;
    strm->total_in += length;
    return length;
}

// Frees the state of a code decoder.
// @fn 0x00611230 void(s0,s1)
extern "C" void inflate_codes_free_00611230(inflate_codes_state* codes, z_stream* strm)
{
    CallC<void>(strm->zfree, strm->opaque, codes);
}

// Returns the block decoder to its start state; hands out the old checksum if asked to.
// @fn 0x0060FF10 void(s0,s1,s2)
extern "C" void inflate_blocks_reset_0060FF10(inflate_blocks_state* blocks, z_stream* strm, uint32_t* oldCheck)
{
    if (oldCheck != nullptr) {
        *oldCheck = blocks->check;
    }
    if (blocks->mode == BLOCK_BTREE || blocks->mode == BLOCK_DTREE) {
        CallC<void>(strm->zfree, strm->opaque, blocks->sub.trees.blens);
    }
    if (blocks->mode == BLOCK_CODES) {
        inflate_codes_free_00611230(blocks->sub.decode.codes, strm);
    }
    blocks->write = blocks->window;
    blocks->read = blocks->window;
    blocks->mode = BLOCK_TYPE;
    blocks->bitk = 0;
    blocks->bitb = 0;
    if (blocks->checkfn != nullptr) {
        blocks->check = CallC<uint32_t>(blocks->checkfn, (uint32_t)0, (const uint8_t*)nullptr, (uint32_t)0);
        strm->adler = blocks->check;
    }
}

// Frees the block decoder and everything it owns. Always returns 0 (Z_OK).
// @fn 0x00610B10 eax(s0,s1)
extern "C" int32_t inflate_blocks_free_00610B10(inflate_blocks_state* blocks, z_stream* strm)
{
    inflate_blocks_reset_0060FF10(blocks, strm, nullptr);
    CallC<void>(strm->zfree, strm->opaque, blocks->window);
    CallC<void>(strm->zfree, strm->opaque, blocks->hufts);
    CallC<void>(strm->zfree, strm->opaque, blocks);
    return 0;
}

// Creates a code decoder for the given literal/length and distance trees; null if out of memory.
// @fn 0x00610B50 eax(s0:b,s1:b,s2,s3,s4)
extern "C" inflate_codes_state* inflate_codes_new_00610B50(uint8_t literalBits, uint8_t distanceBits, const void* literalTree,
                                                           const void* distanceTree, z_stream* strm)
{
    inflate_codes_state* codes = CallC<inflate_codes_state*>(strm->zalloc, strm->opaque, (uint32_t)1, (uint32_t)sizeof(inflate_codes_state));
    if (codes != nullptr) {
        codes->lbits = literalBits;
        codes->dbits = distanceBits;
        codes->mode = 0;
        codes->ltree = literalTree;
        codes->dtree = distanceTree;
    }
    return codes;
}
