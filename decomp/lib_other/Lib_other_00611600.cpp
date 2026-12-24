// Library code: zlib 1.1.4 (inflateReset, the Huffman tree output of trees.c, the default
// allocator) and three exit handlers that take down DXUT's global objects.
//
// The compiler gave zlib's local functions their own register arguments; the parameters here are
// in zlib's order and the @fn lines say where each one lives.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CD3D10Enumeration_t.h"
#include "mh2/classes/CD3D9Enumeration_t.h"
#include "mh2/classes/CGrowableArray_t.h"
#include "mh2/classes/DXUTState_t.h"

// ---- zlib types -------------------------------------------------------------------------------

struct inflate_blocks_state;

enum InflateMode {
    INFLATE_METHOD = 0,  // expects the zlib header
    INFLATE_BLOCKS = 7,  // straight to the compressed blocks
};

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
    InflateState* state;
    void* zalloc;
    void* zfree;
    void* opaque;
    int32_t data_type;
    uint32_t adler;
    uint32_t reserved;
};
MH2_OFFSET(z_stream, state, 0x1C);
MH2_SIZE(z_stream, 0x38);

enum {
    Z_OK = 0,
    Z_STREAM_ERROR = -2,

    Z_BINARY = 0,
    Z_ASCII = 1,

    MAX_BITS = 15,        // longest Huffman code
    LITERALS = 256,
    L_CODES = 286,        // literals, end of block and length codes
    D_CODES = 30,         // distance codes
    BL_CODES = 19,        // codes for the bit lengths
    HEAP_SIZE = 2 * L_CODES + 1,
    END_BLOCK = 256,
    BUF_SIZE = 16,        // bits in bi_buf
    STORED_BLOCK = 0,
};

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

struct tree_desc {
    ct_data* dyn_tree;
    int32_t max_code;  // largest code with a non-zero frequency
    const void* stat_desc;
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
    uint16_t* prev;
    uint16_t* head;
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
MH2_OFFSET(deflate_state, pending, 0x14);
MH2_OFFSET(deflate_state, data_type, 0x1C);
MH2_OFFSET(deflate_state, lookahead, 0x6C);
MH2_OFFSET(deflate_state, dyn_ltree, 0x8C);
MH2_OFFSET(deflate_state, dyn_dtree, 0x980);
MH2_OFFSET(deflate_state, bl_tree, 0xA74);
MH2_OFFSET(deflate_state, l_desc, 0xB10);
MH2_OFFSET(deflate_state, bl_count, 0xB34);
MH2_OFFSET(deflate_state, heap, 0xB54);
MH2_OFFSET(deflate_state, heap_len, 0x1448);
MH2_OFFSET(deflate_state, depth, 0x1450);
MH2_OFFSET(deflate_state, last_lit, 0x1698);
MH2_OFFSET(deflate_state, opt_len, 0x16A0);
MH2_OFFSET(deflate_state, last_eob_len, 0x16AC);
MH2_OFFSET(deflate_state, bi_buf, 0x16B0);
MH2_OFFSET(deflate_state, bi_valid, 0x16B4);

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
void inflate_blocks_reset_0060FF10(inflate_blocks_state* blocks, z_stream* strm, uint32_t* oldCheck);
void scan_tree_006126E0(deflate_state* s, ct_data* tree, int32_t maxCode);
void build_tree_00613590(deflate_state* s, tree_desc* desc);

int32_t CGrowableArray_t_SetSizeInternal_00403B90(CGrowableArray_t* self, int32_t newMaxSize);
void DXUTShutdown_0040AE00(int32_t exitCode);
void CD3D10Enumeration_t_Dtor_0046A410(CD3D10Enumeration_t* self);
void CD3D9Enumeration_t_Dtor_007A8B70(CD3D9Enumeration_t* self);
void Mem_Free_00580EF0(void* memory);
void imp_DeleteCriticalSection(void* section);

extern DXUTState_t* g_DxutState_006DDBB8;
extern uint8_t g_DXUTCriticalSection_006DDBA0[];  // CRITICAL_SECTION
extern CD3D9Enumeration_t* g_D3D9Enumeration_006DDBD0;
extern CD3D10Enumeration_t* g_D3D10Enumeration_006DDBD4;
}

// @abi 0x0060FF10 void(s0,s1,s2)
// @abi 0x006126E0 void(s0,eax,ecx)
// @abi 0x00613590 void(esi,s0)
// @abi 0x00403B90 eax(ecx,s0)
// @abi 0x0040AE00 void(s0)
// @abi 0x0046A410 void(ecx)
// @abi 0x007A8B70 void(ecx)
// @abi 0x00580EF0 void(s0)

// ---- zlib: inflate ----------------------------------------------------------------------------

// Makes an inflate stream ready for new data, keeping its memory.
// @fn 0x00611600 eax(s0)
extern "C" int32_t inflateReset_00611600(z_stream* strm)
{
    if (strm == nullptr || strm->state == nullptr) {
        return Z_STREAM_ERROR;
    }
    strm->total_out = 0;
    strm->total_in = 0;
    strm->msg = nullptr;
    strm->state->mode = strm->state->nowrap ? INFLATE_BLOCKS : INFLATE_METHOD;
    inflate_blocks_reset_0060FF10(strm->state->blocks, strm, nullptr);
    return Z_OK;
}

// ---- zlib: trees ------------------------------------------------------------------------------

// Clears the statistics for a new block.
// @fn 0x00612380 void(edx)
extern "C" void init_block_00612380(deflate_state* s)
{
    for (int32_t n = 0; n < L_CODES; n++) {
        s->dyn_ltree[n].freq = 0;
    }
    for (int32_t n = 0; n < D_CODES; n++) {
        s->dyn_dtree[n].freq = 0;
    }
    for (int32_t n = 0; n < BL_CODES; n++) {
        s->bl_tree[n].freq = 0;
    }
    s->static_len = 0;
    s->opt_len = 0;
    s->matches = 0;
    s->last_lit = 0;
    s->dyn_ltree[END_BLOCK].freq = 1;
}

// Heap order: by frequency, the shallower subtree first when equal.
static bool IsSmaller(const deflate_state* s, const ct_data* tree, int32_t n, int32_t m)
{
    return tree[n].freq < tree[m].freq || (tree[n].freq == tree[m].freq && s->depth[n] <= s->depth[m]);
}

// Moves the node at heap index k down until both its sons are larger.
// @fn 0x006123F0 void(eax,edi,s0)
extern "C" void pqdownheap_006123F0(deflate_state* s, const ct_data* tree, int32_t k)
{
    int32_t node = s->heap[k];
    int32_t son = k * 2;
    while (son <= s->heap_len) {
        if (son < s->heap_len && IsSmaller(s, tree, s->heap[son + 1], s->heap[son])) {
            son++;
        }
        if (IsSmaller(s, tree, node, s->heap[son])) {
            break;
        }
        s->heap[k] = s->heap[son];
        k = son;
        son *= 2;
    }
    s->heap[k] = node;
}

// Guesses from the literal counts whether the data is text or binary.
// @fn 0x00613350 void(ecx)
extern "C" void set_data_type_00613350(deflate_state* s)
{
    uint32_t asciiCount = 0;
    uint32_t binaryCount = 0;
    int32_t n = 0;
    for (; n < 7; n++) {
        binaryCount += s->dyn_ltree[n].freq;
    }
    for (; n < 128; n++) {
        asciiCount += s->dyn_ltree[n].freq;
    }
    for (; n < LITERALS; n++) {
        binaryCount += s->dyn_ltree[n].freq;
    }
    s->data_type = binaryCount > (asciiCount >> 2) ? Z_BINARY : Z_ASCII;
}

// Reverses the lowest `length` bits of a code (at least one).
// @fn 0x006133E0 eax(ecx,edx)
extern "C" uint32_t bi_reverse_006133E0(uint32_t code, int32_t length)
{
    uint32_t result = 0;
    do {
        result |= code & 1;
        code >>= 1;
        result <<= 1;
    } while (--length > 0);
    return result >> 1;
}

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

// Writes out the bits still waiting and continues on a byte boundary. zlib's version returns
// nothing; here the caller goes on using the state left in eax.
// @fn 0x00613400 eax(eax)
extern "C" deflate_state* bi_windup_00613400(deflate_state* s)
{
    if (s->bi_valid > 8) {
        PutShort(s, s->bi_buf);
    } else if (s->bi_valid > 0) {
        PutByte(s, (uint8_t)s->bi_buf);
    }
    s->bi_buf = 0;
    s->bi_valid = 0;
    return s;
}

// Copies a stored block to the output, with its length and the inverted length in front if wanted.
// @fn 0x00613480 void(eax,edx,ecx,s0)
extern "C" void copy_block_00613480(deflate_state* s, const uint8_t* data, uint32_t length, int32_t header)
{
    s = bi_windup_00613400(s);
    s->last_eob_len = 8;
    if (header) {
        PutShort(s, (uint16_t)length);
        PutShort(s, (uint16_t)~length);
    }
    while (length-- != 0) {
        PutByte(s, *data++);
    }
}

// Gives every used node of a tree its code, from the number of codes of each length.
// @fn 0x00613510 void(edi,ebx,edx)
extern "C" void gen_codes_00613510(ct_data* tree, int32_t maxCode, const uint16_t* lengthCounts)
{
    uint16_t nextCode[MAX_BITS + 1];
    uint16_t code = 0;
    for (int32_t bits = 1; bits <= MAX_BITS; bits++) {
        code = (uint16_t)((code + lengthCounts[bits - 1]) << 1);
        nextCode[bits] = code;
    }
    for (int32_t n = 0; n <= maxCode; n++) {
        int32_t length = tree[n].len;
        if (length != 0) {
            tree[n].code = (uint16_t)bi_reverse_006133E0(nextCode[length]++, length);
        }
    }
}

// Builds the tree for the bit lengths and returns the index of the last length code to send.
// @fn 0x00613790 eax(eax)
extern "C" int32_t build_bl_tree_00613790(deflate_state* s)
{
    // Order in which the lengths are sent, the least likely ones last.
    static const uint8_t lengthOrder[BL_CODES] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

    scan_tree_006126E0(s, s->dyn_ltree, s->l_desc.max_code);
    scan_tree_006126E0(s, s->dyn_dtree, s->d_desc.max_code);
    build_tree_00613590(s, &s->bl_desc);

    int32_t last = BL_CODES - 1;
    while (last >= 3 && s->bl_tree[lengthOrder[last]].len == 0) {
        last--;
    }
    // 3 bits per length, plus the three counts in front.
    s->opt_len += 3 * (last + 1) + 5 + 5 + 4;
    return last;
}

// Sends a block uncompressed; `isLast` marks the end of the stream.
// @fn 0x00613860 void(s0,s1,s2,s3)
extern "C" void _tr_stored_block_00613860(deflate_state* s, const uint8_t* data, uint32_t length, int32_t isLast)
{
    // zlib's send_bits for the 3-bit block type. The processor only looks at 5 bits of a shift count.
    const int32_t typeBits = 3;
    uint32_t value = (STORED_BLOCK << 1) + (uint32_t)isLast;
    s->bi_buf |= (uint16_t)(value << (s->bi_valid & 31));
    if (s->bi_valid > BUF_SIZE - typeBits) {
        PutShort(s, s->bi_buf);
        s->bi_buf = (uint16_t)((uint16_t)value >> ((BUF_SIZE - s->bi_valid) & 31));
        s->bi_valid += typeBits - BUF_SIZE;
    } else {
        s->bi_valid += typeBits;
    }
    copy_block_00613480(s, data, length, 1);
}

// zlib's default allocator.
// @fn 0x00613AF0 eax(s0,s1,s2)
extern "C" void* zcalloc_00613AF0(void* opaque, uint32_t items, uint32_t size)
{
    (void)opaque;
    return calloc(items, size);
}

// ---- DXUT exit handlers -----------------------------------------------------------------------

// Deletes the DXUT state: its timers, the window and device, and the lock.
// @fn 0x00403E90 void()
extern "C" void ShutdownDxut_00403E90()
{
    DXUTState_t* state = g_DxutState_006DDBB8;
    if (state == nullptr) {
        return;
    }
    CGrowableArray_t* timers = (CGrowableArray_t*)state->TimerList;
    (&AT(uint8_t, state, 0x2FC))[0] = 1;  // state is being destroyed (?)
    if (timers != nullptr) {
        CGrowableArray_t_SetSizeInternal_00403B90(timers, 0);
        Mem_Free_00580EF0(timers);
        state->TimerList = nullptr;
    }
    DXUTShutdown_0040AE00(0);
    imp_DeleteCriticalSection(g_DXUTCriticalSection_006DDBA0);
    Mem_Free_00580EF0(state);
    g_DxutState_006DDBB8 = nullptr;
}

// Deletes the list of Direct3D 10 adapters and modes.
// @fn 0x004126E0 void()
extern "C" void ShutdownD3D10Enumeration_004126E0()
{
    CD3D10Enumeration_t* enumeration = g_D3D10Enumeration_006DDBD4;
    if (enumeration != nullptr) {
        CD3D10Enumeration_t_Dtor_0046A410(enumeration);
        Mem_Free_00580EF0(enumeration);
        g_D3D10Enumeration_006DDBD4 = nullptr;
    }
}

// Deletes the list of Direct3D 9 adapters and modes.
// @fn 0x00412710 void()
extern "C" void ShutdownD3D9Enumeration_00412710()
{
    CD3D9Enumeration_t* enumeration = g_D3D9Enumeration_006DDBD0;
    if (enumeration != nullptr) {
        CD3D9Enumeration_t_Dtor_007A8B70(enumeration);
        Mem_Free_00580EF0(enumeration);
        g_D3D9Enumeration_006DDBD0 = nullptr;
    }
}
