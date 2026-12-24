// Library code the compiler put into the game: the growing insert of std::vector for the random
// effects of a level's settings with its "invalid subscript" exception, and parts of zlib 1.1.4
// (the fast deflate loop, the inflate code tables, sending trees and compressed blocks).
//
// The compiler gave zlib's local functions their own register arguments; the parameters here are
// in zlib's order and the @fn lines say where each one lives. Where the original has an exception
// frame, its handler only cleans up after a throwing copy; that part is not written out.
#include "mh2/types.h"
#include "mh2/crt.h"

// ---- Types ------------------------------------------------------------------------------------

// MSVC 2005 std::vector.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

// Random effect of a level's settings.
struct RandomFx {
    float weight;
    uint32_t words[20];
};
MH2_SIZE(RandomFx, 0x54);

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
    kMaxRandomFx = 0x30C30C3,    // vector::max_size for 0x54-byte elements
};

enum {
    Z_OK = 0,
    Z_DATA_ERROR = -3,
    Z_BUF_ERROR = -5,

    Z_NO_FLUSH = 0,
    Z_FINISH = 4,
    Z_HUFFMAN_ONLY = 2,

    MIN_MATCH = 3,
    MAX_MATCH = 258,
    MIN_LOOKAHEAD = MAX_MATCH + MIN_MATCH + 1,

    MAX_BITS = 15,   // longest Huffman code
    LITERALS = 256,  // literal bytes; the length codes follow the end of block code
    END_BLOCK = 256,
    L_CODES = 286,  // literals, end of block and length codes
    D_CODES = 30,   // distance codes
    BL_CODES = 19,  // codes for the bit lengths
    HEAP_SIZE = 2 * L_CODES + 1,
    REP_3_6 = 16,      // repeat the previous bit length 3-6 times
    REPZ_3_10 = 17,    // repeat a zero length 3-10 times
    REPZ_11_138 = 18,  // repeat a zero length 11-138 times
    BUF_SIZE = 16,     // bits in bi_buf

    MANY = 1440,  // entries for the inflate code tables
};

// What a deflate function reports to its caller.
enum block_state {
    need_more = 0,       // block not finished, needs more input or more output space
    block_done = 1,      // block flushed
    finish_started = 2,  // finishing, needs only more output space
    finish_done = 3,     // finished
};

struct z_stream {
    uint8_t* next_in;
    uint32_t avail_in;
    uint32_t total_in;
    uint8_t* next_out;
    uint32_t avail_out;
};
MH2_OFFSET(z_stream, avail_out, 0x10);

// Entry of an inflate code table.
struct inflate_huft {
    uint8_t exop;  // number of extra bits or operation
    uint8_t bits;  // bits of this code or subcode
    uint16_t pad;
    uint32_t base;  // literal, length base, distance base or offset of the next table
};
MH2_OFFSET(inflate_huft, base, 0x4);
MH2_SIZE(inflate_huft, 0x8);

// One node of a Huffman tree.
struct ct_data {
    union {
        uint16_t freq;
        uint16_t code;
    };
    union {
        uint16_t dad;  // parent node
        uint16_t len;  // code length in bits
    };
};
MH2_SIZE(ct_data, 4);

struct static_tree_desc {
    const ct_data* static_tree;  // may be null
    const int32_t* extra_bits;   // for the codes from extra_base on
    int32_t extra_base;
    int32_t elems;       // size of the alphabet
    int32_t max_length;  // longest code allowed
};
MH2_OFFSET(static_tree_desc, max_length, 0x10);

struct tree_desc {
    ct_data* dyn_tree;
    int32_t max_code;  // largest code with a non-zero frequency
    const static_tree_desc* stat_desc;
};
MH2_SIZE(tree_desc, 0xC);

struct deflate_state {
    z_stream* strm;
    int32_t status;
    uint8_t* pending_buf;
    uint32_t pending_buf_size;
    uint8_t* pending_out;
    int32_t pending;  // bytes waiting in pending_buf
    int32_t noheader;
    uint8_t data_type;
    uint8_t method;
    int32_t last_flush;
    uint32_t w_size;
    uint32_t w_bits;
    uint32_t w_mask;
    uint8_t* window;
    uint32_t window_size;
    uint16_t* prev;  // older position with the same hash, for each position
    uint16_t* head;  // newest position for each hash
    uint32_t ins_h;
    uint32_t hash_size;
    uint32_t hash_bits;
    uint32_t hash_mask;
    uint32_t hash_shift;
    int32_t block_start;
    uint32_t match_length;
    uint32_t prev_match;
    int32_t match_available;
    uint32_t strstart;
    uint32_t match_start;
    uint32_t lookahead;
    uint32_t prev_length;
    uint32_t max_chain_length;
    uint32_t max_lazy_match;
    int32_t level;
    int32_t strategy;
    uint32_t good_match;
    int32_t nice_match;
    ct_data dyn_ltree[HEAP_SIZE];
    ct_data dyn_dtree[2 * D_CODES + 1];
    ct_data bl_tree[2 * BL_CODES + 1];
    tree_desc l_desc;
    tree_desc d_desc;
    tree_desc bl_desc;
    uint16_t bl_count[MAX_BITS + 1];
    int32_t heap[HEAP_SIZE];  // heap[1] is the least frequent node
    int32_t heap_len;
    int32_t heap_max;
    uint8_t depth[HEAP_SIZE];  // depth of each subtree, breaks ties
    uint8_t* l_buf;
    uint32_t lit_bufsize;
    uint32_t last_lit;
    uint16_t* d_buf;
    uint32_t opt_len;     // bits of the block with the dynamic trees
    uint32_t static_len;  // and with the static ones
    uint32_t matches;
    int32_t last_eob_len;
    uint16_t bi_buf;  // bits not written yet, lowest first
    int32_t bi_valid;
};
MH2_OFFSET(deflate_state, data_type, 0x1C);
MH2_OFFSET(deflate_state, w_size, 0x24);
MH2_OFFSET(deflate_state, prev, 0x38);
MH2_OFFSET(deflate_state, hash_shift, 0x50);
MH2_OFFSET(deflate_state, strstart, 0x64);
MH2_OFFSET(deflate_state, max_chain_length, 0x74);
MH2_OFFSET(deflate_state, level, 0x7C);
MH2_OFFSET(deflate_state, nice_match, 0x88);
MH2_OFFSET(deflate_state, dyn_ltree, 0x8C);
MH2_OFFSET(deflate_state, dyn_dtree, 0x980);
MH2_OFFSET(deflate_state, bl_tree, 0xA74);
MH2_OFFSET(deflate_state, l_desc, 0xB10);
MH2_OFFSET(deflate_state, d_desc, 0xB1C);
MH2_OFFSET(deflate_state, bl_count, 0xB34);
MH2_OFFSET(deflate_state, heap, 0xB54);
MH2_OFFSET(deflate_state, heap_len, 0x1448);
MH2_OFFSET(deflate_state, heap_max, 0x144C);
MH2_OFFSET(deflate_state, depth, 0x1450);
MH2_OFFSET(deflate_state, opt_len, 0x16A0);
MH2_OFFSET(deflate_state, bi_buf, 0x16B0);
MH2_OFFSET(deflate_state, bi_valid, 0x16B4);
MH2_OFFSET(deflate_state, ins_h, 0x40);
MH2_OFFSET(deflate_state, match_length, 0x58);
MH2_OFFSET(deflate_state, lookahead, 0x6C);
MH2_OFFSET(deflate_state, max_lazy_match, 0x78);
MH2_OFFSET(deflate_state, strategy, 0x80);
MH2_OFFSET(deflate_state, l_buf, 0x1690);
MH2_OFFSET(deflate_state, lit_bufsize, 0x1694);
MH2_OFFSET(deflate_state, last_lit, 0x1698);
MH2_OFFSET(deflate_state, d_buf, 0x169C);
MH2_OFFSET(deflate_state, last_eob_len, 0x16AC);

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
// @abi 0x007AA460 eax(ecx,s0,s1)
StdString* string_assign_007AA460(StdString* self, const char* text, uint32_t length);
// @abi 0x007AA2E0 eax(ecx,s0,s1,s2)
StdString* string_assign_007AA2E0(StdString* self, const StdString* other, uint32_t from, uint32_t count);
// @abi 0x00618631 eax(ecx)
StdException* exception_Ctor_00618631(StdException* self);
// @abi 0x00618964 void(s0,s1)
void _CxxThrowException_00618964(void* object, const void* throwInfo);
// @abi 0x004195E0 void()
void vector__Xlen_004195E0();
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);

// @abi 0x005C8760 eax(ecx)
int32_t VectorSize_005C8760(const StdVector<RandomFx>* self);
// @abi 0x005C8780 eax(s0,s1)
void* VectorAllocate_005C8780(uint32_t count, word_t hint);
// @abi 0x005C9210 eax(ecx,s0,s1,s2)
RandomFx* VectorUmove_005C9210(void* allocator, const RandomFx* first, const RandomFx* last, RandomFx* dest);
// @abi 0x005C91D0 eax(ecx,s0,s1,s2)
RandomFx* VectorUfill_005C91D0(void* allocator, RandomFx* dest, uint32_t count, const RandomFx* value);
// @abi 0x005C90E0 void(s0,s1,s2)
void VectorFill_005C90E0(RandomFx* first, RandomFx* last, const RandomFx* value);
// @abi 0x005C91A0 eax(s0,s1,s2)
RandomFx* VectorMoveBackwardWrap_005C91A0(const RandomFx* first, const RandomFx* last, RandomFx* destEnd);

// @abi 0x0060F640 void(esi)
void fill_window_0060F640(deflate_state* s);
// @abi 0x0060F4C0 eax(edi,eax)
uint32_t longest_match_0060F4C0(deflate_state* s, uint32_t curMatch);
// @abi 0x00613900 void(s0,s1,s2,s3)
void _tr_flush_block_00613900(deflate_state* s, const uint8_t* data, uint32_t length, int32_t isLast);
// @abi 0x0060F420 void(eax)
void flush_pending_0060F420(z_stream* strm);

extern uint8_t vt_std_logic_error_0063BC74[];
extern uint8_t vt_std_out_of_range_00667A44[];
extern uint8_t g_ThrowInfoOutOfRange_006821E0[];

extern const int32_t g_ExtraLengthBits_0066DA18[];     // zlib's extra_lbits, per length code
extern const int32_t g_ExtraDistanceBits_0066DAA0[];   // extra_dbits, per distance code
extern const uint8_t g_DistanceCode_0066E060[];        // _dist_code for distances below 256
extern const uint8_t g_DistanceCodeFar_0066E160[];     // its second half, by distance / 128
extern const uint8_t g_LengthCode_0066E260[];          // _length_code, by match length - 3
extern const int32_t g_BaseLength_0066E360[];          // first length of each length code
extern const int32_t g_BaseDistance_0066E3D8[];        // first distance of each distance code
}

// ---- std::vector of random effects ------------------------------------------------------------

// Number of whole elements between two addresses.
template <class T> static int32_t CountBetween(const T* first, const T* last)
{
    return (int32_t)((const uint8_t*)last - (const uint8_t*)first) / (int32_t)sizeof(T);
}

// Throws std::out_of_range for a bad vector index.
// @fn 0x005C9240 void()
extern "C" void VectorXran_005C9240()
{
    StdString message;
    message.capacity = kStringInPlaceCapacity;
    message.length = 0;
    message.text.inPlace[0] = '\0';
    string_assign_007AA460(&message, "invalid vector<T> subscript", 27);

    StdLogicError error;
    exception_Ctor_00618631(&error.base);
    error.base.vtable = vt_std_logic_error_0063BC74;
    error.message.capacity = kStringInPlaceCapacity;
    error.message.length = 0;
    error.message.text.inPlace[0] = '\0';
    string_assign_007AA2E0(&error.message, &message, 0, kStringToEnd);
    error.base.vtable = vt_std_out_of_range_00667A44;
    _CxxThrowException_00618964(&error, g_ThrowInfoOutOfRange_006821E0);  // never returns
}

// Inserts count copies of a value before position, growing the storage by half if it is too small.
// @fn 0x005C92B0 void(ecx,s0,s1,s2,s3)
extern "C" void VectorInsertNBody_005C92B0(StdVector<RandomFx>* self, void* /*container*/, RandomFx* position,
                                           uint32_t count, const RandomFx* value)
{
    RandomFx copy = *value;  // the value may be an element of this vector
    uint32_t capacity = self->first ? (uint32_t)CountBetween(self->first, self->end) : 0;
    if (count == 0) {
        return;
    }
    uint32_t size = self->first ? (uint32_t)CountBetween(self->first, self->last) : 0;
    if (kMaxRandomFx - size < count) {
        vector__Xlen_004195E0();  // throws std::length_error
    }

    if (capacity < size + count) {
        capacity = kMaxRandomFx - capacity / 2 < capacity ? 0 : capacity + capacity / 2;
        if (capacity < size + count) {
            capacity = (uint32_t)VectorSize_005C8760(self) + count;
        }
        RandomFx* storage = (RandomFx*)VectorAllocate_005C8780(capacity, 0);
        RandomFx* next = VectorUmove_005C9210(self, self->first, position, storage);
        next = VectorUfill_005C91D0(self, next, count, &copy);
        VectorUmove_005C9210(self, position, self->last, next);

        uint32_t newSize = count + (self->first ? (uint32_t)CountBetween(self->first, self->last) : 0);
        if (self->first != nullptr) {
            Mem_Free_00580EF0(self->first);
        }
        self->end = storage + capacity;
        self->last = storage + newSize;
        self->first = storage;
        return;
    }

    RandomFx* last = self->last;
    if ((uint32_t)CountBetween(position, last) < count) {
        // The new elements reach past the old end.
        VectorUmove_005C9210(self, position, last, position + count);
        VectorUfill_005C91D0(self, self->last, count - (uint32_t)CountBetween(position, self->last), &copy);
        self->last += count;
        VectorFill_005C90E0(position, self->last - count, &copy);
    } else {
        RandomFx* tail = last - count;
        self->last = VectorUmove_005C9210(self, tail, last, last);
        VectorMoveBackwardWrap_005C91A0(position, tail, last);
        VectorFill_005C90E0(position, position + count, &copy);
    }
}

// ---- zlib: deflate ----------------------------------------------------------------------------

// Code of a match distance, counted from 0.
static uint32_t DistanceCode(uint32_t distance)
{
    return distance < 256 ? g_DistanceCode_0066E060[distance] : g_DistanceCodeFar_0066E160[distance >> 7];
}

// Adds a byte to the running hash of the last three. The processor only looks at 5 bits of a
// shift count.
static void UpdateHash(deflate_state* s, uint8_t value)
{
    s->ins_h = ((s->ins_h << (s->hash_shift & 31)) ^ value) & s->hash_mask;
}

// Enters the string at strstart in the hash table; returns the previous position with its hash.
static uint32_t InsertString(deflate_state* s)
{
    UpdateHash(s, s->window[s->strstart + 2]);
    uint32_t hashHead = s->head[s->ins_h];
    s->prev[s->strstart & s->w_mask] = (uint16_t)hashHead;
    s->head[s->ins_h] = (uint16_t)s->strstart;
    return hashHead;
}

// Records a literal byte; true if the block has to be flushed.
static bool TallyLiteral(deflate_state* s, uint8_t literal)
{
    s->d_buf[s->last_lit] = 0;
    s->l_buf[s->last_lit] = literal;
    s->last_lit++;
    s->dyn_ltree[literal].freq++;
    return s->last_lit == s->lit_bufsize - 1;
}

// Records a match, its length counted from MIN_MATCH; true if the block has to be flushed.
static bool TallyMatch(deflate_state* s, uint16_t distance, uint8_t length)
{
    s->d_buf[s->last_lit] = distance;
    s->l_buf[s->last_lit] = length;
    s->last_lit++;
    s->dyn_ltree[g_LengthCode_0066E260[length] + LITERALS + 1].freq++;
    s->dyn_dtree[DistanceCode((uint16_t)(distance - 1))].freq++;
    return s->last_lit == s->lit_bufsize - 1;
}

// Finishes the current block and writes out as much as fits.
static void FlushBlock(deflate_state* s, int32_t isLast)
{
    const uint8_t* data = s->block_start >= 0 ? s->window + s->block_start : nullptr;
    _tr_flush_block_00613900(s, data, s->strstart - (uint32_t)s->block_start, isLast);
    s->block_start = (int32_t)s->strstart;
    flush_pending_0060F420(s->strm);
}

// Compresses the input without lazy matching, for the fast levels. Returns a block_state.
// @fn 0x0060F870 eax(s0,s1)
extern "C" int32_t deflate_fast_0060F870(deflate_state* s, int32_t flush)
{
    uint32_t hashHead = 0;  // keeps its value between rounds, as in zlib

    for (;;) {
        if (s->lookahead < MIN_LOOKAHEAD) {
            fill_window_0060F640(s);
            if (s->lookahead < MIN_LOOKAHEAD && flush == Z_NO_FLUSH) {
                return need_more;
            }
            if (s->lookahead == 0) {
                break;
            }
        }

        if (s->lookahead >= MIN_MATCH) {
            hashHead = InsertString(s);
        }
        if (hashHead != 0 && s->strstart - hashHead <= s->w_size - MIN_LOOKAHEAD && s->strategy != Z_HUFFMAN_ONLY) {
            s->match_length = longest_match_0060F4C0(s, hashHead);
        }

        bool blockFull;
        if (s->match_length >= MIN_MATCH) {
            blockFull = TallyMatch(s, (uint16_t)(s->strstart - s->match_start), (uint8_t)(s->match_length - MIN_MATCH));
            s->lookahead -= s->match_length;

            if (s->match_length <= s->max_lazy_match && s->lookahead >= MIN_MATCH) {
                // Short match: enter all its strings in the hash table.
                s->match_length--;
                do {
                    s->strstart++;
                    hashHead = InsertString(s);
                } while (--s->match_length != 0);
                s->strstart++;
            } else {
                s->strstart += s->match_length;
                s->match_length = 0;
                s->ins_h = s->window[s->strstart];
                UpdateHash(s, s->window[s->strstart + 1]);
            }
        } else {
            blockFull = TallyLiteral(s, s->window[s->strstart]);
            s->lookahead--;
            s->strstart++;
        }

        if (blockFull) {
            FlushBlock(s, 0);
            if (s->strm->avail_out == 0) {
                return need_more;
            }
        }
    }

    FlushBlock(s, flush == Z_FINISH);
    if (s->strm->avail_out == 0) {
        return flush == Z_FINISH ? finish_started : need_more;
    }
    return flush == Z_FINISH ? finish_done : block_done;
}

// ---- zlib: inflate ----------------------------------------------------------------------------

// Builds the decoding tables for a set of code lengths. `lengths` holds n lengths; values below
// `simpleCount` are literals or the end of block, the rest use the base and extra bit lists.
// *tableBits is the wanted size of the first table and receives the real one, *used counts the
// entries taken from `space`, and `values` is work space. Returns Z_OK, Z_BUF_ERROR for an
// incomplete set or Z_DATA_ERROR for an impossible one.
// @fn 0x004349AD eax(ecx,s0,s1,s2,s3,s4,eax,s5,s6,s7)
extern "C" int32_t huft_build_004349AD(const uint32_t* lengths, uint32_t n, uint32_t simpleCount,
                                       const uint32_t* baseList, const uint32_t* extraList, inflate_huft** table,
                                       uint32_t* tableBits, inflate_huft* space, uint32_t* used, uint32_t* values)
{
    uint32_t lengthCount[MAX_BITS + 1] = {};  // number of codes of each length
    uint32_t symbol = 0;
    do {
        lengthCount[lengths[symbol]]++;
    } while (++symbol != n);
    if (lengthCount[0] == n) {
        *table = nullptr;  // no codes at all
        *tableBits = 0;
        return Z_OK;
    }

    // Keep the table size between the shortest and the longest code length.
    uint32_t bits = *tableBits;
    uint32_t shortest = 1;
    while (shortest <= MAX_BITS && lengthCount[shortest] == 0) {
        shortest++;
    }
    if (bits < shortest) {
        bits = shortest;
    }
    uint32_t longest = MAX_BITS;
    while (longest != 0 && lengthCount[longest] == 0) {
        longest--;
    }
    if (bits > longest) {
        bits = longest;
    }
    *tableBits = bits;

    // Count the unused codes and give them to the longest length.
    int32_t unused = (int32_t)(1u << shortest);
    for (uint32_t length = shortest; length < longest; length++) {
        unused -= (int32_t)lengthCount[length];
        if (unused < 0) {
            return Z_DATA_ERROR;
        }
        unused <<= 1;
    }
    unused -= (int32_t)lengthCount[longest];
    if (unused < 0) {
        return Z_DATA_ERROR;
    }
    lengthCount[longest] += (uint32_t)unused;

    // Sort the values by code length. offsets[length] is where the values of that length start.
    uint32_t offsets[MAX_BITS + 1];
    uint32_t total = 0;
    offsets[1] = 0;
    for (uint32_t length = 1; length < longest; length++) {
        total += lengthCount[length];
        offsets[length + 1] = total;
    }
    symbol = 0;
    do {
        uint32_t length = lengths[symbol];
        if (length != 0) {
            values[offsets[length]++] = symbol;
        }
    } while (++symbol < n);
    const uint32_t* valuesEnd = values + offsets[longest];

    // Make the tables, going through the codes in order. From here on offsets[level] holds the
    // code bits that lead to the table of that level.
    inflate_huft* tables[MAX_BITS];
    inflate_huft* current = nullptr;
    inflate_huft entry = {};  // the original leaves pad, and base until its first use, uninitialised
    const uint32_t* nextValue = values;
    uint32_t code = 0;                      // bit-reversed
    int32_t level = -1;                     // of the current table
    int32_t bitsBefore = -(int32_t)bits;    // decoded before the current table
    uint32_t tableSize = 0;
    offsets[0] = 0;
    tables[0] = nullptr;

    for (int32_t length = (int32_t)shortest; length <= (int32_t)longest; length++) {
        for (uint32_t left = lengthCount[length]; left != 0; left--) {
            // Make tables until the code fits in the current one.
            while (length > bitsBefore + (int32_t)bits) {
                level++;
                bitsBefore += (int32_t)bits;

                uint32_t maxIndexBits = longest - (uint32_t)bitsBefore;
                if (maxIndexBits > bits) {
                    maxIndexBits = bits;
                }
                uint32_t indexBits = (uint32_t)(length - bitsBefore);
                uint32_t room = 1u << (indexBits & 31);
                if (room > left) {
                    // Too few codes of this length: see how many longer ones share the table.
                    room -= left;
                    const uint32_t* longer = &lengthCount[length];
                    while (indexBits < maxIndexBits && ++indexBits < maxIndexBits) {
                        room <<= 1;
                        if (room <= *++longer) {
                            break;
                        }
                        room -= *longer;
                    }
                }
                tableSize = 1u << (indexBits & 31);

                if (*used + tableSize > MANY) {
                    return Z_DATA_ERROR;
                }
                current = space + *used;
                tables[level] = current;
                *used += tableSize;

                if (level != 0) {
                    // Link the table from the one before.
                    offsets[level] = code;
                    entry.bits = (uint8_t)bits;
                    entry.exop = (uint8_t)indexBits;
                    uint32_t index = code >> ((bitsBefore - (int32_t)bits) & 31);
                    entry.base = (uint32_t)(current - tables[level - 1]) - index;
                    tables[level - 1][index] = entry;
                } else {
                    *table = current;
                }
            }

            entry.bits = (uint8_t)(length - bitsBefore);
            if (nextValue >= valuesEnd) {
                entry.exop = 128 + 64;  // invalid code
            } else if (*nextValue < simpleCount) {
                entry.exop = *nextValue < 256 ? 0 : 32 + 64;  // literal or end of block
                entry.base = *nextValue++;
            } else {
                uint32_t index = *nextValue++ - simpleCount;
                entry.exop = (uint8_t)(extraList[index] + 16 + 64);
                entry.base = baseList[index];
            }

            // Fill all entries that begin with this code.
            uint32_t step = 1u << ((length - bitsBefore) & 31);
            for (uint32_t index = code >> (bitsBefore & 31); index < tableSize; index += step) {
                current[index] = entry;
            }

            // Next code: add 1 from the highest bit down.
            uint32_t bit = 1u << (length - 1);
            while (code & bit) {
                code ^= bit;
                bit >>= 1;
            }
            code ^= bit;

            // Go back up to the table this code belongs to.
            while ((code & ((1u << (bitsBefore & 31)) - 1)) != offsets[level]) {
                level--;
                bitsBefore -= (int32_t)bits;
            }
        }
    }
    return unused != 0 && longest != 1 ? Z_BUF_ERROR : Z_OK;
}

// ---- zlib: trees ------------------------------------------------------------------------------

static void PutByte(deflate_state* s, uint8_t value)
{
    s->pending_buf[s->pending] = value;
    s->pending++;
}

static void PutShort(deflate_state* s, uint16_t value)
{
    PutByte(s, (uint8_t)value);
    PutByte(s, (uint8_t)(value >> 8));
}

// Appends the lowest `length` bits of a value to the output. The processor only looks at 5 bits
// of a shift count.
static void SendBits(deflate_state* s, uint32_t value, int32_t length)
{
    s->bi_buf |= (uint16_t)(value << (s->bi_valid & 31));
    if (s->bi_valid > BUF_SIZE - length) {
        PutShort(s, s->bi_buf);
        s->bi_buf = (uint16_t)((uint16_t)value >> ((BUF_SIZE - s->bi_valid) & 31));
        s->bi_valid += length - BUF_SIZE;
    } else {
        s->bi_valid += length;
    }
}

// Sends the code of one symbol.
static void SendCode(deflate_state* s, const ct_data* tree, uint32_t symbol)
{
    SendBits(s, tree[symbol].code, tree[symbol].len);
}

// Sends the code lengths of a tree, with the codes of the bit length tree. zlib's version returns
// nothing; here the caller relies on the state left in eax.
// @fn 0x006127D0 eax(eax,edx,ecx)
extern "C" deflate_state* send_tree_006127D0(deflate_state* s, ct_data* tree, int32_t maxCode)
{
    int32_t previous = -1;
    int32_t next = tree[0].len;
    int32_t count = 0;
    int32_t maxCount = 7;  // longest and shortest run for a repeat code
    int32_t minCount = 4;
    if (next == 0) {
        maxCount = 138;
        minCount = 3;
    }

    for (int32_t n = 0; n <= maxCode; n++) {
        int32_t current = next;
        next = tree[n + 1].len;
        count++;
        if (count < maxCount && current == next) {
            continue;
        }
        if (count < minCount) {
            do {
                SendCode(s, s->bl_tree, (uint32_t)current);
            } while (--count != 0);
        } else if (current != 0) {
            if (current != previous) {
                SendCode(s, s->bl_tree, (uint32_t)current);
                count--;
            }
            SendCode(s, s->bl_tree, REP_3_6);
            SendBits(s, (uint32_t)(count - 3), 2);
        } else if (count <= 10) {
            SendCode(s, s->bl_tree, REPZ_3_10);
            SendBits(s, (uint32_t)(count - 3), 3);
        } else {
            SendCode(s, s->bl_tree, REPZ_11_138);
            SendBits(s, (uint32_t)(count - 11), 7);
        }

        count = 0;
        previous = current;
        if (next == 0) {
            maxCount = 138;
            minCount = 3;
        } else if (current == next) {
            maxCount = 6;
            minCount = 3;
        } else {
            maxCount = 7;
            minCount = 4;
        }
    }
    return s;
}

// Sends the recorded literals and matches of a block with the given trees, then the end code.
// @fn 0x00612F40 void(eax,s0,s1)
extern "C" void compress_block_00612F40(deflate_state* s, const ct_data* ltree, const ct_data* dtree)
{
    for (uint32_t i = 0; i < s->last_lit; i++) {
        uint32_t distance = s->d_buf[i];
        uint32_t value = s->l_buf[i];  // literal, or match length - MIN_MATCH
        if (distance == 0) {
            SendCode(s, ltree, value);
            continue;
        }

        uint32_t code = g_LengthCode_0066E260[value];
        SendCode(s, ltree, code + LITERALS + 1);
        int32_t extra = g_ExtraLengthBits_0066DA18[code];
        if (extra != 0) {
            SendBits(s, value - (uint32_t)g_BaseLength_0066E360[code], extra);
        }

        distance--;
        code = DistanceCode(distance);
        SendCode(s, dtree, code);
        extra = g_ExtraDistanceBits_0066DAA0[code];
        if (extra != 0) {
            SendBits(s, distance - (uint32_t)g_BaseDistance_0066E3D8[code], extra);
        }
    }
    SendCode(s, ltree, END_BLOCK);
    s->last_eob_len = ltree[END_BLOCK].len;
}
