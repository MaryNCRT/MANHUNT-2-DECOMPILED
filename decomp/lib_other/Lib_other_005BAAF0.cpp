// Library code the compiler put into the game: std::sort of 12-byte entries with a float key,
// std::vector::push_back for the random effects of a level's settings, and parts of zlib 1.1.4
// (checksum, the deflate window, the Huffman trees, setting up inflate and its output).
//
// The compiler gave zlib's local functions their own register arguments; the parameters here are
// in zlib's order and the @fn lines say where each one lives.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/call.h"

// ---- Types ------------------------------------------------------------------------------------

struct SortEntry {
    float key;
    word_t value1;
    word_t value2;
};
MH2_SIZE(SortEntry, 0xC);

// Entries equal to the pivot after partitioning.
struct SortRange {
    SortEntry* first;
    SortEntry* last;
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
    void* container;
    T* position;
};

// Random effect of a level's settings.
struct RandomFx {
    float weight;
    uint32_t words[20];
};
MH2_SIZE(RandomFx, 0x54);

enum {
    Z_OK = 0,
    Z_STREAM_ERROR = -2,
    Z_MEM_ERROR = -4,
    Z_BUF_ERROR = -5,
    Z_VERSION_ERROR = -6,

    Z_UNKNOWN = 2,  // data type not guessed yet

    MIN_MATCH = 3,
    MAX_MATCH = 258,
    MIN_LOOKAHEAD = MAX_MATCH + MIN_MATCH + 1,

    MAX_BITS = 15,  // longest Huffman code
    L_CODES = 286,  // literals, end of block and length codes
    D_CODES = 30,   // distance codes
    BL_CODES = 19,  // codes for the bit lengths
    HEAP_SIZE = 2 * L_CODES + 1,
    REP_3_6 = 16,      // repeat the previous bit length 3-6 times
    REPZ_3_10 = 17,    // repeat a zero length 3-10 times
    REPZ_11_138 = 18,  // repeat a zero length 11-138 times
    BUF_SIZE = 16,     // bits in bi_buf
    STATIC_TREES = 1,
    DYN_TREES = 2,

    MANY = 1440,  // entries for the inflate code tables
};

struct inflate_blocks_state {
    int32_t mode;
    uint32_t sub[5];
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
MH2_OFFSET(inflate_blocks_state, hufts, 0x24);
MH2_OFFSET(inflate_blocks_state, window, 0x28);
MH2_OFFSET(inflate_blocks_state, checkfn, 0x38);
MH2_SIZE(inflate_blocks_state, 0x40);

struct InflateState {
    int32_t mode;
    uint32_t sub[2];
    int32_t nowrap;  // raw data without zlib header and checksum
    uint32_t wbits;
    inflate_blocks_state* blocks;
};
MH2_OFFSET(InflateState, nowrap, 0xC);
MH2_OFFSET(InflateState, blocks, 0x14);
MH2_SIZE(InflateState, 0x18);

struct z_stream {
    uint8_t* next_in;
    uint32_t avail_in;
    uint32_t total_in;
    uint8_t* next_out;
    uint32_t avail_out;
    uint32_t total_out;
    const char* msg;
    InflateState* state;  // a deflate_state when compressing
    void* zalloc;         // void* (opaque, items, size)
    void* zfree;          // void (opaque, address)
    void* opaque;
    int32_t data_type;
    uint32_t adler;
    uint32_t reserved;
};
MH2_OFFSET(z_stream, state, 0x1C);
MH2_OFFSET(z_stream, adler, 0x30);
MH2_SIZE(z_stream, 0x38);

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

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
SortRange* UnguardedPartition_005B9E90(SortRange* result, SortEntry* first, SortEntry* last, word_t compare);
SortRange* UnguardedPartitionDesc_005BA420(SortRange* result, SortEntry* first, SortEntry* last, word_t compare);
void InsertionSort_005BA3A0(SortEntry* first, SortEntry* last, word_t compare);
void InsertionSortDesc_005BA930(SortEntry* first, SortEntry* last, word_t compare);
void MakeHeap_005B9CF0(SortEntry* first, SortEntry* last, word_t compare, word_t unused1, word_t unused2);
void MakeHeapDesc_005B9E20(SortEntry* first, SortEntry* last, word_t compare, word_t unused1, word_t unused2);
void SortHeap_005BA9B0(SortEntry* first, SortEntry* last, word_t compare);
void SortHeapDesc_005BAA50(SortEntry* first, SortEntry* last, word_t compare);

void _invalid_parameter_noinfo_00618954();
void VectorInsertNBody_005C92B0(StdVector<RandomFx>* self, void* container, RandomFx* position, uint32_t count,
                                const RandomFx* value);
void VectorUninitFill_005C9110(RandomFx* dest, uint32_t count, const RandomFx* value, void* allocator,
                               const RandomFx* valueAgain, uint8_t tag);

uint32_t read_buf_0060F470(z_stream* strm, uint8_t* buffer, uint32_t size);
void inflate_blocks_reset_0060FF10(inflate_blocks_state* blocks, z_stream* strm, uint32_t* oldCheck);
int32_t inflateReset_00611600(z_stream* strm);
int32_t inflateEnd_00611650(z_stream* strm);
void init_block_00612380(deflate_state* s);
void pqdownheap_006123F0(deflate_state* s, const ct_data* tree, int32_t k);
deflate_state* send_tree_006127D0(deflate_state* s, ct_data* tree, int32_t maxCode);
void compress_block_00612F40(deflate_state* s, const ct_data* ltree, const ct_data* dtree);
void set_data_type_00613350(deflate_state* s);
deflate_state* bi_windup_00613400(deflate_state* s);
void gen_codes_00613510(ct_data* tree, int32_t maxCode, const uint16_t* lengthCounts);
int32_t build_bl_tree_00613790(deflate_state* s);
void _tr_stored_block_00613860(deflate_state* s, const uint8_t* data, uint32_t length, int32_t isLast);
void* zcalloc_00613AF0(void* opaque, uint32_t items, uint32_t size);
void zcfree_00613B10(void* opaque, void* memory);

extern const uint8_t g_LengthOrder_0066DA8C[];  // zlib's bl_order: the least likely lengths last
extern const ct_data g_StaticLtree_0066DB68[];
extern const ct_data g_StaticDtree_0066DFE8[];
}
// @abi 0x005B9E90 eax(s0,s1,s2,s3)
// @abi 0x005BA420 eax(s0,s1,s2,s3)
// @abi 0x005BA3A0 void(s0,s1,s2)
// @abi 0x005BA930 void(s0,s1,s2)
// @abi 0x005B9CF0 void(s0,s1,s2,s3,s4)
// @abi 0x005B9E20 void(s0,s1,s2,s3,s4)
// @abi 0x005BA9B0 void(s0,s1,s2)
// @abi 0x005BAA50 void(s0,s1,s2)
// @abi 0x00618954 void()
// @abi 0x005C92B0 void(ecx,s0,s1,s2,s3)
// @abi 0x005C9110 void(s0,s1,s2,s3,s4,s5:b)
// @abi 0x0060F470 eax(edi,s0,ecx)
// @abi 0x0060FF10 void(s0,s1,s2)
// @abi 0x00611600 eax(s0)
// @abi 0x00611650 eax(s0)
// @abi 0x00612380 void(edx)
// @abi 0x006123F0 void(eax,edi,s0)
// @abi 0x006127D0 eax(eax,edx,ecx)
// @abi 0x00612F40 void(eax,s0,s1)
// @abi 0x00613350 void(ecx)
// @abi 0x00613400 eax(eax)
// @abi 0x00613510 void(edi,ebx,edx)
// @abi 0x00613790 eax(eax)
// @abi 0x00613860 void(s0,s1,s2,s3)
// @abi 0x00613AF0 eax(s0,s1,s2)
// @abi 0x00613B10 void(s0,s1)

// Number of whole elements between two addresses.
template <class T> static int32_t CountBetween(const T* first, const T* last)
{
    return (int32_t)((const uint8_t*)last - (const uint8_t*)first) / (int32_t)sizeof(T);
}

// ---- std::sort of 12-byte entries by their float key -----------------------------------------------

enum { INSERTION_SORT_MAX = 32 };  // shorter ranges are left to the insertion sort

// Quicksort, upwards. When `ideal`, the depth still allowed, runs out it changes to a heap sort.
// @fn 0x005BAAF0 void(s0,s1,s2,s3)
extern "C" void Sort_005BAAF0(SortEntry* first, SortEntry* last, int32_t ideal, word_t compare)
{
    int32_t count = CountBetween(first, last);
    while (count > INSERTION_SORT_MAX && ideal > 0) {
        SortRange middle;
        UnguardedPartition_005B9E90(&middle, first, last, compare);
        ideal /= 2;
        ideal += ideal / 2;
        // Recurse into the smaller part, go on with the larger one.
        if (CountBetween(first, middle.first) < CountBetween(middle.last, last)) {
            Sort_005BAAF0(first, middle.first, ideal, compare);
            first = middle.last;
        } else {
            Sort_005BAAF0(middle.last, last, ideal, compare);
            last = middle.first;
        }
        count = CountBetween(first, last);
    }
    if (count > INSERTION_SORT_MAX) {
        MakeHeap_005B9CF0(first, last, compare, 0, 0);
        SortHeap_005BA9B0(first, last, compare);
    } else if (count > 1) {
        InsertionSort_005BA3A0(first, last, compare);
    }
}

// The same downwards.
// @fn 0x005BAC30 void(s0,s1,s2,s3)
extern "C" void SortDesc_005BAC30(SortEntry* first, SortEntry* last, int32_t ideal, word_t compare)
{
    int32_t count = CountBetween(first, last);
    while (count > INSERTION_SORT_MAX && ideal > 0) {
        SortRange middle;
        UnguardedPartitionDesc_005BA420(&middle, first, last, compare);
        ideal /= 2;
        ideal += ideal / 2;
        if (CountBetween(first, middle.first) < CountBetween(middle.last, last)) {
            SortDesc_005BAC30(first, middle.first, ideal, compare);
            first = middle.last;
        } else {
            SortDesc_005BAC30(middle.last, last, ideal, compare);
            last = middle.first;
        }
        count = CountBetween(first, last);
    }
    if (count > INSERTION_SORT_MAX) {
        MakeHeapDesc_005B9E20(first, last, compare, 0, 0);
        SortHeapDesc_005BAA50(first, last, compare);
    } else if (count > 1) {
        InsertionSortDesc_005BA930(first, last, compare);
    }
}

// ---- std::vector of random effects ------------------------------------------------------------------

// vector::insert of one value before an iterator; gives back the iterator of the new element.
// @fn 0x005C9620 eax(ecx,s0,s1,s2,s3)
extern "C" StdVectorIterator<RandomFx>* VectorInsert_005C9620(StdVector<RandomFx>* self,
                                                              StdVectorIterator<RandomFx>* result, void* container,
                                                              RandomFx* position, const RandomFx* value)
{
    int32_t index = 0;
    RandomFx* first = self->first;
    if (first != nullptr && CountBetween(first, self->last) != 0) {
        if (first > self->last) {
            _invalid_parameter_noinfo_00618954();
        }
        if (container == nullptr || container != self) {
            _invalid_parameter_noinfo_00618954();
        }
        index = CountBetween(first, position);
    }
    VectorInsertNBody_005C92B0(self, container, position, 1, value);

    // The storage may have moved.
    first = self->first;
    if (first > self->last) {
        _invalid_parameter_noinfo_00618954();
    }
    RandomFx* entry = first + index;
    if (entry > self->last || entry < self->first) {
        _invalid_parameter_noinfo_00618954();
    }
    result->container = self;
    result->position = entry;
    return result;
}

// @fn 0x005C98D0 void(ecx,s0)
extern "C" void VectorPushBack_005C98D0(StdVector<RandomFx>* self, const RandomFx* value)
{
    RandomFx* first = self->first;
    if (first != nullptr &&
        (uint32_t)CountBetween(first, self->last) < (uint32_t)CountBetween(first, self->end)) {
        RandomFx* last = self->last;
        VectorUninitFill_005C9110(last, 1, value, self, value, 0);
        self->last = last + 1;
        return;
    }
    RandomFx* last = self->last;
    if (first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<RandomFx> inserted;
    VectorInsert_005C9620(self, &inserted, self, last, value);
}

// ---- zlib: checksum ---------------------------------------------------------------------------------

// Continues an Adler-32 checksum; without data it returns the start value.
// @fn 0x0060F2E0 eax(s0,s1,s2)
extern "C" uint32_t adler32_0060F2E0(uint32_t adler, const uint8_t* data, uint32_t length)
{
    const uint32_t base = 65521;     // largest prime below 65536
    const uint32_t maxBytes = 5552;  // so many bytes cannot overflow the sums

    uint32_t s1 = adler & 0xFFFF;
    uint32_t s2 = adler >> 16;
    if (data == nullptr) {
        return 1;
    }
    while (length > 0) {
        uint32_t count = length < maxBytes ? length : maxBytes;
        length -= count;
        // The original has this loop unrolled 16 times.
        for (; count != 0; count--) {
            s1 += *data++;
            s2 += s1;
        }
        s1 %= base;
        s2 %= base;
    }
    return (s2 << 16) | s1;
}

// ---- zlib: deflate ----------------------------------------------------------------------------------

// Finds the longest earlier string equal to the one at strstart, following the hash chain from
// curMatch. Sets match_start and returns the length, or prev_length if nothing longer was found.
// @fn 0x0060F4C0 eax(edi,eax)
extern "C" uint32_t longest_match_0060F4C0(deflate_state* s, uint32_t curMatch)
{
    uint32_t chainLength = s->max_chain_length;
    const uint8_t* scan = s->window + s->strstart;
    int32_t bestLength = (int32_t)s->prev_length;
    int32_t niceMatch = s->nice_match;
    uint32_t maxDistance = s->w_size - MIN_LOOKAHEAD;
    uint32_t limit = s->strstart > maxDistance ? s->strstart - maxDistance : 0;
    uint8_t scanEnd1 = scan[bestLength - 1];
    uint8_t scanEnd = scan[bestLength];

    if (s->prev_length >= s->good_match) {
        chainLength >>= 2;  // already a good match, try less
    }
    if ((uint32_t)niceMatch > s->lookahead) {
        niceMatch = (int32_t)s->lookahead;
    }

    do {
        const uint8_t* match = s->window + curMatch;
        // The bytes that would make the match longer first: they rule out most candidates.
        if (match[bestLength] == scanEnd && match[bestLength - 1] == scanEnd1 && match[0] == scan[0] &&
            match[1] == scan[1]) {
            // The third byte is equal too, since the hash is.
            int32_t length = 2;
            do {
                length++;
            } while (scan[length] == match[length] && length < MAX_MATCH);

            if (length > bestLength) {
                s->match_start = curMatch;
                bestLength = length;
                if (length >= niceMatch) {
                    break;
                }
                scanEnd1 = scan[length - 1];
                scanEnd = scan[length];
            }
        }
        curMatch = s->prev[curMatch & s->w_mask];
    } while (curMatch > limit && --chainLength != 0);

    return (uint32_t)bestLength <= s->lookahead ? (uint32_t)bestLength : s->lookahead;
}

// Moves the last `count` hash table positions before `end` down by one window half; positions
// that fall out of the window become 0.
static void SlidePositions(uint16_t* end, uint32_t count, uint32_t windowSize)
{
    do {
        uint32_t position = *--end;
        *end = (uint16_t)(position >= windowSize ? position - windowSize : 0);
    } while (--count != 0);
}

// Reads input until there is enough lookahead or no input left, sliding the window when needed.
// @fn 0x0060F640 void(esi)
extern "C" void fill_window_0060F640(deflate_state* s)
{
    uint32_t wsize = s->w_size;
    do {
        uint32_t more = s->window_size - s->strstart - s->lookahead;  // free space at the end
        if (more == 0 && s->strstart == 0 && s->lookahead == 0) {
            more = wsize;
        } else if (more == 0xFFFFFFFFu) {
            more--;  // only possible on 16-bit machines
        } else if (s->strstart >= wsize + s->w_size - MIN_LOOKAHEAD) {
            // Move the upper half of the window down.
            memcpy(s->window, s->window + wsize, wsize);
            s->match_start -= wsize;
            s->strstart -= wsize;
            s->block_start -= (int32_t)wsize;
            SlidePositions(s->head + s->hash_size, s->hash_size, wsize);
            SlidePositions(s->prev + wsize, wsize, wsize);
            more += wsize;
        }
        if (s->strm->avail_in == 0) {
            return;
        }
        s->lookahead += read_buf_0060F470(s->strm, s->window + s->strstart + s->lookahead, more);

        // Start the hash with the first two bytes.
        if (s->lookahead >= MIN_MATCH) {
            const uint8_t* text = s->window + s->strstart;
            s->ins_h = text[0];
            s->ins_h = ((s->ins_h << (s->hash_shift & 31)) ^ text[1]) & s->hash_mask;
        }
    } while (s->lookahead < MIN_LOOKAHEAD && s->strm->avail_in != 0);
}

// ---- zlib: inflate ----------------------------------------------------------------------------------

// Creates the block decoder with a window of windowSize bytes; null if there is no memory.
// @fn 0x0060FF90 eax(s0,s1,s2)
extern "C" inflate_blocks_state* inflate_blocks_new_0060FF90(z_stream* strm, void* checkfn, uint32_t windowSize)
{
    inflate_blocks_state* blocks = CallC<inflate_blocks_state*>(strm->zalloc, strm->opaque, (uint32_t)1,
                                                                (uint32_t)0x40);
    if (blocks == nullptr) {
        return nullptr;
    }
    blocks->hufts = CallC<void*>(strm->zalloc, strm->opaque, (uint32_t)8, (uint32_t)MANY);
    if (blocks->hufts == nullptr) {
        CallC<void>(strm->zfree, strm->opaque, blocks);
        return nullptr;
    }
    blocks->window = CallC<uint8_t*>(strm->zalloc, strm->opaque, (uint32_t)1, windowSize);
    if (blocks->window == nullptr) {
        CallC<void>(strm->zfree, strm->opaque, blocks->hufts);
        CallC<void>(strm->zfree, strm->opaque, blocks);
        return nullptr;
    }
    blocks->end = blocks->window + windowSize;
    blocks->checkfn = checkfn;
    blocks->mode = 0;
    inflate_blocks_reset_0060FF10(blocks, strm, nullptr);
    return blocks;
}

// Sets a stream up for decompression. A negative windowBits means raw data without zlib header.
// @fn 0x006116A0 eax(s0,s1,s2,s3)
extern "C" int32_t inflateInit2__006116A0(z_stream* strm, int32_t windowBits, const char* version, int32_t streamSize)
{
    if (version == nullptr || version[0] != '1' || streamSize != 0x38) {
        return Z_VERSION_ERROR;
    }
    if (strm == nullptr) {
        return Z_STREAM_ERROR;
    }
    strm->msg = nullptr;
    if (strm->zalloc == nullptr) {
        strm->zalloc = (void*)&zcalloc_00613AF0;
        strm->opaque = nullptr;
    }
    if (strm->zfree == nullptr) {
        strm->zfree = (void*)&zcfree_00613B10;
    }
    strm->state = CallC<InflateState*>(strm->zalloc, strm->opaque, (uint32_t)1, (uint32_t)0x18);
    if (strm->state == nullptr) {
        return Z_MEM_ERROR;
    }
    strm->state->blocks = nullptr;
    strm->state->nowrap = 0;
    if (windowBits < 0) {
        windowBits = -windowBits;
        strm->state->nowrap = 1;
    }
    if (windowBits < 8 || windowBits > 15) {
        inflateEnd_00611650(strm);
        return Z_STREAM_ERROR;
    }
    strm->state->wbits = (uint32_t)windowBits;
    void* checkfn = strm->state->nowrap ? nullptr : (void*)&adler32_0060F2E0;
    inflate_blocks_state* blocks = inflate_blocks_new_0060FF90(strm, checkfn, 1u << windowBits);
    strm->state->blocks = blocks;
    if (strm->state->blocks == nullptr) {
        inflateEnd_00611650(strm);
        return Z_MEM_ERROR;
    }
    inflateReset_00611600(strm);
    return Z_OK;
}

// Copies as much of the window as fits to the output, in two parts if the data wraps around its
// end. Returns `result`, but Z_OK instead of Z_BUF_ERROR once there was something to copy.
// @fn 0x00612290 eax(s0,s1,s2)
extern "C" int32_t inflate_flush_00612290(inflate_blocks_state* blocks, z_stream* strm, int32_t result)
{
    uint8_t* dest = strm->next_out;
    uint8_t* source = blocks->read;

    // As far as the write position or the end of the window.
    uint32_t count = (uint32_t)((source <= blocks->write ? blocks->write : blocks->end) - source);
    if (count > strm->avail_out) {
        count = strm->avail_out;
    }
    if (count != 0 && result == Z_BUF_ERROR) {
        result = Z_OK;
    }
    strm->total_out += count;
    strm->avail_out -= count;
    if (blocks->checkfn != nullptr) {
        blocks->check = CallC<uint32_t>(blocks->checkfn, blocks->check, source, count);
        strm->adler = blocks->check;
    }
    memcpy(dest, source, count);
    dest += count;
    source += count;

    if (source == blocks->end) {
        // Go on at the start of the window.
        source = blocks->window;
        if (blocks->write == blocks->end) {
            blocks->write = blocks->window;
        }
        count = (uint32_t)(blocks->write - source);
        if (count > strm->avail_out) {
            count = strm->avail_out;
        }
        if (count != 0 && result == Z_BUF_ERROR) {
            result = Z_OK;
        }
        strm->total_out += count;
        strm->avail_out -= count;
        if (blocks->checkfn != nullptr) {
            blocks->check = CallC<uint32_t>(blocks->checkfn, blocks->check, source, count);
            strm->adler = blocks->check;
        }
        memcpy(dest, source, count);
        dest += count;
        source += count;
    }
    strm->next_out = dest;
    blocks->read = source;
    return result;
}

// ---- zlib: trees ------------------------------------------------------------------------------------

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

// Gives every node of a tree its code length, none longer than the maximum, and adds up the
// length of the block. Needs the heap as build_tree leaves it, sorted by frequency.
// @fn 0x006124C0 void(eax,ecx)
extern "C" void gen_bitlen_006124C0(deflate_state* s, tree_desc* desc)
{
    ct_data* tree = desc->dyn_tree;
    int32_t maxCode = desc->max_code;
    const ct_data* staticTree = desc->stat_desc->static_tree;
    const int32_t* extraBits = desc->stat_desc->extra_bits;
    int32_t extraBase = desc->stat_desc->extra_base;
    int32_t maxLength = desc->stat_desc->max_length;

    for (int32_t bits = 0; bits <= MAX_BITS; bits++) {
        s->bl_count[bits] = 0;
    }

    // First pass: the ideal lengths, cut off at the maximum.
    int32_t overflow = 0;
    tree[s->heap[s->heap_max]].len = 0;  // the root
    int32_t h = s->heap_max + 1;
    for (; h < HEAP_SIZE; h++) {
        int32_t n = s->heap[h];
        int32_t bits = tree[tree[n].dad].len + 1;
        if (bits > maxLength) {
            bits = maxLength;
            overflow++;
        }
        tree[n].len = (uint16_t)bits;  // replaces dad, which is no longer needed
        if (n > maxCode) {
            continue;  // not a leaf
        }
        s->bl_count[bits]++;
        int32_t extra = n >= extraBase ? extraBits[n - extraBase] : 0;
        uint32_t freq = tree[n].freq;
        s->opt_len += freq * (uint32_t)(bits + extra);
        if (staticTree != nullptr) {
            s->static_len += freq * (uint32_t)(staticTree[n].len + extra);
        }
    }
    if (overflow == 0) {
        return;
    }

    // Find the first length that could be longer, and move two overflowing leaves below it.
    do {
        int32_t bits = maxLength - 1;
        while (s->bl_count[bits] == 0) {
            bits--;
        }
        s->bl_count[bits]--;
        s->bl_count[bits + 1] += 2;
        s->bl_count[maxLength]--;
        overflow -= 2;
    } while (overflow > 0);

    // Give out the lengths again in order of increasing frequency.
    for (int32_t bits = maxLength; bits != 0; bits--) {
        uint32_t left = s->bl_count[bits];
        while (left != 0) {
            int32_t n = s->heap[--h];
            if (n > maxCode) {
                continue;
            }
            if (tree[n].len != bits) {
                s->opt_len += (uint32_t)(bits - tree[n].len) * tree[n].freq;
                tree[n].len = (uint16_t)bits;
            }
            left--;
        }
    }
}

// Counts how often each bit length code is needed to send a tree.
// @fn 0x006126E0 void(s0,eax,ecx)
extern "C" void scan_tree_006126E0(deflate_state* s, ct_data* tree, int32_t maxCode)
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
    tree[maxCode + 1].len = 0xFFFF;  // guard

    for (int32_t n = 0; n <= maxCode; n++) {
        int32_t current = next;
        next = tree[n + 1].len;
        count++;
        if (count < maxCount && current == next) {
            continue;
        }
        if (count < minCount) {
            s->bl_tree[current].freq += (uint16_t)count;
        } else if (current != 0) {
            if (current != previous) {
                s->bl_tree[current].freq++;
            }
            s->bl_tree[REP_3_6].freq++;
        } else if (count <= 10) {
            s->bl_tree[REPZ_3_10].freq++;
        } else {
            s->bl_tree[REPZ_11_138].freq++;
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
}

// Sends the header of a block with dynamic trees: the counts, the code lengths of the bit length
// tree, and the literal and distance trees.
// @fn 0x00612CE0 void(eax,s0,s1,s2)
extern "C" void send_all_trees_00612CE0(deflate_state* s, int32_t literalCodes, int32_t distanceCodes,
                                        int32_t lengthCodes)
{
    SendBits(s, (uint32_t)(literalCodes - 257), 5);
    SendBits(s, (uint32_t)(distanceCodes - 1), 5);
    SendBits(s, (uint32_t)(lengthCodes - 4), 4);
    for (int32_t rank = 0; rank < lengthCodes; rank++) {
        SendBits(s, s->bl_tree[g_LengthOrder_0066DA8C[rank]].len, 3);
    }
    // send_tree returns nothing in zlib; here the second call relies on the state left in eax.
    s = send_tree_006127D0(s, s->dyn_ltree, literalCodes - 1);
    send_tree_006127D0(s, s->dyn_dtree, distanceCodes - 1);
}

// Builds the Huffman tree for the frequencies in desc and gives every node its code.
// @fn 0x00613590 void(esi,s0)
extern "C" void build_tree_00613590(deflate_state* s, tree_desc* desc)
{
    ct_data* tree = desc->dyn_tree;
    const ct_data* staticTree = desc->stat_desc->static_tree;
    int32_t elems = desc->stat_desc->elems;
    int32_t maxCode = -1;

    // Put all used codes on the heap.
    s->heap_len = 0;
    s->heap_max = HEAP_SIZE;
    for (int32_t n = 0; n < elems; n++) {
        if (tree[n].freq != 0) {
            s->heap[++s->heap_len] = n;
            maxCode = n;
            s->depth[n] = 0;
        } else {
            tree[n].len = 0;
        }
    }

    // There must be at least two codes.
    while (s->heap_len < 2) {
        int32_t added = maxCode < 2 ? ++maxCode : 0;
        s->heap[++s->heap_len] = added;
        tree[added].freq = 1;
        s->depth[added] = 0;
        s->opt_len--;
        if (staticTree != nullptr) {
            s->static_len -= staticTree[added].len;
        }
    }
    desc->max_code = maxCode;

    for (int32_t n = s->heap_len / 2; n >= 1; n--) {
        pqdownheap_006123F0(s, tree, n);
    }

    // Join the two least frequent nodes until one is left. The upper end of the heap array
    // collects the nodes sorted by frequency.
    int32_t node = elems;
    do {
        int32_t n = s->heap[1];
        s->heap[1] = s->heap[s->heap_len--];
        pqdownheap_006123F0(s, tree, 1);
        int32_t m = s->heap[1];

        s->heap[--s->heap_max] = n;
        s->heap[--s->heap_max] = m;

        tree[node].freq = (uint16_t)(tree[n].freq + tree[m].freq);
        uint8_t depth = s->depth[n] >= s->depth[m] ? s->depth[n] : s->depth[m];
        s->depth[node] = (uint8_t)(depth + 1);
        tree[m].dad = (uint16_t)node;
        tree[n].dad = (uint16_t)node;

        s->heap[1] = node++;
        pqdownheap_006123F0(s, tree, 1);
    } while (s->heap_len >= 2);
    s->heap[--s->heap_max] = s->heap[1];

    gen_bitlen_006124C0(s, desc);
    gen_codes_00613510(tree, maxCode, s->bl_count);
}

// Finishes a block: sends it stored, with the static trees or with its own, whichever is
// shortest. `data` is null if the block is no longer in the window.
// @fn 0x00613900 void(s0,s1,s2,s3)
extern "C" void _tr_flush_block_00613900(deflate_state* s, const uint8_t* data, uint32_t length, int32_t isLast)
{
    uint32_t optBytes;
    uint32_t staticBytes;
    int32_t lastLengthCode = 0;

    if (s->level > 0) {
        if (s->data_type == Z_UNKNOWN) {
            set_data_type_00613350(s);
        }
        build_tree_00613590(s, &s->l_desc);
        build_tree_00613590(s, &s->d_desc);
        lastLengthCode = build_bl_tree_00613790(s);
        optBytes = (s->opt_len + 3 + 7) >> 3;
        staticBytes = (s->static_len + 3 + 7) >> 3;
        if (staticBytes <= optBytes) {
            optBytes = staticBytes;
        }
    } else {
        staticBytes = length + 5;
        optBytes = staticBytes;
    }

    if (length + 4 <= optBytes && data != nullptr) {
        _tr_stored_block_00613860(s, data, length, isLast);
    } else if (staticBytes == optBytes) {
        SendBits(s, (uint32_t)((STATIC_TREES << 1) + isLast), 3);
        compress_block_00612F40(s, g_StaticLtree_0066DB68, g_StaticDtree_0066DFE8);
    } else {
        SendBits(s, (uint32_t)((DYN_TREES << 1) + isLast), 3);
        send_all_trees_00612CE0(s, s->l_desc.max_code + 1, s->d_desc.max_code + 1, lastLengthCode + 1);
        compress_block_00612F40(s, s->dyn_ltree, s->dyn_dtree);
    }
    init_block_00612380(s);
    if (isLast) {
        bi_windup_00613400(s);
    }
}
