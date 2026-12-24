// More of the game's containers: std::vector and std::sort helpers the compiler generated for
// Vec2, KeyFrame_t and the cutscene camera keys, the push-front of PtrList_t, the byte array
// behind cGEN_String, and the intrusive list of the effects code.
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CutsceneCamKey_t.h"
#include "mh2/classes/KeyFrame_t.h"
#include "mh2/classes/ListItem_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/aGEN_Array.h"
#include "mh2/classes/cGEN_CharArray.h"

// std::vectors as MSVC 2005 lays them out; the first word is not used here.
struct Vec2Vector {
    uint32_t unused;
    Vec2* begin;
    Vec2* end;
    Vec2* capacityEnd;
};
MH2_SIZE(Vec2Vector, 0x10);

struct CamKeyVector {
    uint32_t unused;
    CutsceneCamKey_t* begin;
    CutsceneCamKey_t* end;
    CutsceneCamKey_t* capacityEnd;
};
MH2_SIZE(CamKeyVector, 0x10);

// A checked std::vector iterator.
struct Vec2Iterator {
    Vec2Vector* container;
    Vec2* position;
};
MH2_SIZE(Vec2Iterator, 0x8);

// The effects code's list of ListItem_t: unlike PtrList_t it starts with the head and has no cursor.
struct ItemList {
    ListItem_t* head;
    ListItem_t* tail;
    int32_t count;
};
MH2_SIZE(ItemList, 0xC);

// std::exception, enough of it to throw std::bad_alloc.
struct StdException {
    void* vtable;
    const char* message;
    int32_t ownsMessage;
};
MH2_SIZE(StdException, 0xC);

extern "C" {
extern uint8_t vt_aGEN_Array_006672A0[];
extern uint8_t vt_cGEN_CharArray_006672AC[];
extern uint8_t vt_std_bad_alloc_0063BC58[];
extern uint8_t g_ThrowInfoBadAlloc_00681288[];

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x00618642 eax(ecx,s0)
void* exception_00618642(StdException* self, const char* const* message);
// @abi 0x00618964 void(s0,s1)
__attribute__((noreturn)) void _CxxThrowException_00618964(void* object, void* throwInfo);

// @abi 0x005518E0 void(s0,s1,s2,s3,s4:b,s5:b)
void vector_KeyFrame_t_copyBackward_005518E0(KeyFrame_t* first, KeyFrame_t* last, KeyFrame_t* destEnd,
    KeyFrame_t* destTag, uint8_t tag1, uint8_t tag2);
// @abi 0x00552A00 void(ecx,s0,s1,s2,s3)
void vector_Vec2_insertN_00552A00(Vec2Vector* self, Vec2Vector* container, Vec2* position, uint32_t count,
    const Vec2* value);
// @abi 0x00553AF0 void(s0,s1)
void sort_KeyFrame_t_swap_00553AF0(KeyFrame_t* a, KeyFrame_t* b);
// @abi 0x00553B60 void(s0,s1,s2,s3:5,s8:b)
void sort_KeyFrame_t_adjustHeap_00553B60(KeyFrame_t* first, int32_t hole, int32_t count, KeyFrame_t value,
    uint8_t predicate);
// @abi 0x00553C60 void(s0,s1,s2,s3,s4)
void sort_KeyFrame_t_rotate_00553C60(KeyFrame_t* first, KeyFrame_t* middle, KeyFrame_t* last,
    word_t distanceTag, word_t valueTag);

// @abi 0x005BB950 void(ecx)
void Sub_005BB950(void* self);
// @abi 0x0056A9B0 void(ecx)
void aGEN_Array_SetAllocated_0056A9B0(aGEN_Array* self);
// @abi 0x0056A9C0 eax(ecx)
word_t aGEN_Array_IsAllocated_0056A9C0(aGEN_Array* self);
// @abi 0x0056A9D0 void(ecx)
void aGEN_Array_UpdateSize_0056A9D0(aGEN_Array* self);
// @abi 0x0056AAA0 void(ecx,s0)
void cGEN_CharArray_AllocData_0056AAA0(cGEN_CharArray* self, word_t size);
// @abi 0x0056AB20 eax(ecx)
word_t cGEN_CharArray_Free_0056AB20(cGEN_CharArray* self);
}

static inline int32_t Vec2Count(const Vec2* first, const Vec2* last)
{
    return (int32_t)(((const uint8_t*)last - (const uint8_t*)first) >> 3);
}

static inline int32_t KeyFrameCount(const KeyFrame_t* first, const KeyFrame_t* last)
{
    return (int32_t)(((const uint8_t*)last - (const uint8_t*)first) / (ptrdiff_t)sizeof(KeyFrame_t));
}

static inline int32_t CamKeyCount(const CutsceneCamKey_t* first, const CutsceneCamKey_t* last)
{
    return (int32_t)(((const uint8_t*)last - (const uint8_t*)first) / (ptrdiff_t)sizeof(CutsceneCamKey_t));
}

static inline void CopyVec2(Vec2* to, const Vec2* from)
{
    to->x = from->x;
    to->y = from->y;
}

static inline void CopyKeyFrame(KeyFrame_t* to, const KeyFrame_t* from)
{
    to->offsetX = from->offsetX;
    to->offsetY = from->offsetY;
    to->scaleX = from->scaleX;
    to->scaleY = from->scaleY;
    to->time = from->time;
}

// A camera key is 13 floats.
static inline void CopyCamKey(CutsceneCamKey_t* to, const CutsceneCamKey_t* from)
{
    for (int i = 0; i < 13; i++) {
        AT(float, to, i * 4) = AT(float, from, i * 4);
    }
}

// Allocates an unlinked node. The callers write to the result without checking for null.
static inline PtrListNode_t* NewNode()
{
    PtrListNode_t* node = (PtrListNode_t*)Mem_Alloc_00580ED0(sizeof(PtrListNode_t));
    if (node) {
        node->prev = nullptr;
        node->next = nullptr;
    }
    return node;
}

// ---- std::vector<Vec2> and std::vector<KeyFrame_t>
// The unused trailing arguments (tags, allocators) are the library's. The uninitialized copies and
// fills also have an exception handler in the original; nothing they call throws, so it is left out.

// Copy-constructs a vector in place.
// @fn 0x00551AF0 void(s0,s1)
extern "C" void vector_Vec2_construct_00551AF0(Vec2* dest, const Vec2* source)
{
    if (dest) {
        CopyVec2(dest, source);
    }
}

// Copies a range backwards and returns the start of the destination.
// @fn 0x00551B10 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" KeyFrame_t* vector_KeyFrame_t_copyBackwardN_00551B10(KeyFrame_t* first, KeyFrame_t* last,
    KeyFrame_t* destEnd, KeyFrame_t* /*destTag*/, KeyFrame_t* /*destTag*/, uint8_t /*tag*/)
{
    vector_KeyFrame_t_copyBackward_005518E0(first, last, destEnd, destEnd, 0, 0);
    return destEnd - KeyFrameCount(first, last);
}

// std::fill
// @fn 0x00551E20 void(s0,s1,s2)
extern "C" void vector_Vec2_fill_00551E20(Vec2* first, Vec2* last, const Vec2* value)
{
    for (; first != last; first++) {
        CopyVec2(first, value);
    }
}

// Copy-constructs a key frame in place: default constructor first, then the assignment.
// @fn 0x00551E50 void(s0,s1)
extern "C" void vector_KeyFrame_t_construct_00551E50(KeyFrame_t* dest, const KeyFrame_t* source)
{
    if (dest) {
        dest->offsetX = 0.0f;
        dest->offsetY = 0.0f;
        dest->scaleX = 0.0f;
        dest->scaleY = 0.0f;
        CopyKeyFrame(dest, source);
    }
}

// Copy-constructs a range in raw memory and returns the end of the destination.
// @fn 0x00551E90 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" KeyFrame_t* vector_KeyFrame_t_uninitializedCopy_00551E90(KeyFrame_t* first, KeyFrame_t* last,
    KeyFrame_t* dest, void* /*allocator*/, KeyFrame_t* /*destTag*/, uint8_t /*tag*/)
{
    for (; first != last; first++, dest++) {
        vector_KeyFrame_t_construct_00551E50(dest, first);
    }
    return dest;
}

// @fn 0x00551F20 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" Vec2* vector_Vec2_uninitializedCopy_00551F20(Vec2* first, Vec2* last, Vec2* dest,
    void* /*allocator*/, Vec2* /*destTag*/, uint8_t /*tag*/)
{
    for (; first != last; first++, dest++) {
        vector_Vec2_construct_00551AF0(dest, first);
    }
    return dest;
}

// Moves a range towards the end of the vector.
// @fn 0x00551FD0 eax(s0,s1,s2)
extern "C" KeyFrame_t* vector_KeyFrame_t_moveBackward_00551FD0(KeyFrame_t* first, KeyFrame_t* last,
    KeyFrame_t* destEnd)
{
    return vector_KeyFrame_t_copyBackwardN_00551B10(first, last, destEnd, destEnd, destEnd, 0);
}

// std::copy_backward; returns the start of the destination.
// @fn 0x00552000 eax(s0,s1,s2)
extern "C" Vec2* vector_Vec2_copyBackward_00552000(Vec2* first, Vec2* last, Vec2* destEnd)
{
    Vec2* destBegin = destEnd - Vec2Count(first, last);
    while (last != first) {
        last--;
        destEnd--;
        CopyVec2(destEnd, last);
    }
    return destBegin;
}

// Constructs count copies of value in raw memory.
// @fn 0x00552040 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void vector_KeyFrame_t_uninitializedFillN_00552040(KeyFrame_t* dest, uint32_t count,
    const KeyFrame_t* value, void* /*allocator*/, const KeyFrame_t* /*valueTag*/, uint8_t /*tag*/)
{
    for (; count > 0; count--, dest++) {
        vector_KeyFrame_t_construct_00551E50(dest, value);
    }
}

// @fn 0x005520D0 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void vector_Vec2_uninitializedFillN_005520D0(Vec2* dest, uint32_t count, const Vec2* value,
    void* /*allocator*/, const Vec2* /*valueTag*/, uint8_t /*tag*/)
{
    for (; count > 0; count--, dest++) {
        vector_Vec2_construct_00551AF0(dest, value);
    }
}

// Constructs count copies of value at dest and returns the end of them.
// @fn 0x005525E0 eax(ecx,s0,s1,s2)
extern "C" KeyFrame_t* vector_KeyFrame_t_ufill_005525E0(void* self, KeyFrame_t* dest, uint32_t count,
    const KeyFrame_t* value)
{
    vector_KeyFrame_t_uninitializedFillN_00552040(dest, count, value, self, value, 0);
    return dest + (int32_t)count;
}

// @fn 0x00552620 eax(ecx,s0,s1,s2)
extern "C" Vec2* vector_Vec2_ufill_00552620(Vec2Vector* self, Vec2* dest, uint32_t count, const Vec2* value)
{
    vector_Vec2_uninitializedFillN_005520D0(dest, count, value, self, value, 0);
    return dest + (int32_t)count;
}

// Constructs copies of a range at dest and returns the end of them.
// @fn 0x00552660 eax(ecx,s0,s1,s2)
extern "C" KeyFrame_t* vector_KeyFrame_t_ucopy_00552660(void* self, KeyFrame_t* first, KeyFrame_t* last,
    KeyFrame_t* dest)
{
    return vector_KeyFrame_t_uninitializedCopy_00551E90(first, last, dest, self, dest, 0);
}

// @fn 0x00552690 eax(ecx,s0,s1,s2)
extern "C" Vec2* vector_Vec2_ucopy_00552690(Vec2Vector* self, Vec2* first, Vec2* last, Vec2* dest)
{
    return vector_Vec2_uninitializedCopy_00551F20(first, last, dest, self, dest, 0);
}

// Inserts value before where and returns, through result, an iterator to it.
// The checks are the library's iterator checks.
// @fn 0x00552D10 eax(ecx,s0,s1:2,s3)
extern "C" Vec2Iterator* vector_Vec2_insert_00552D10(Vec2Vector* self, Vec2Iterator* result, Vec2Iterator where,
    const Vec2* value)
{
    int32_t index = 0;
    Vec2* begin = self->begin;
    if (begin && Vec2Count(begin, self->end) != 0) {
        if (begin > self->end) {
            _invalid_parameter_noinfo_00618954();
        }
        if (!where.container || where.container != self) {
            _invalid_parameter_noinfo_00618954();
        }
        index = Vec2Count(begin, where.position);
    }

    vector_Vec2_insertN_00552A00(self, where.container, where.position, 1, value);

    begin = self->begin;
    if (begin > self->end) {
        _invalid_parameter_noinfo_00618954();
    }
    Vec2* inserted = begin + index;
    if (inserted > self->end || inserted < self->begin) {
        _invalid_parameter_noinfo_00618954();
    }
    result->position = inserted;
    result->container = self;
    return result;
}

// @fn 0x00552E40 void(ecx,s0)
extern "C" void vector_Vec2_push_back_00552E40(Vec2Vector* self, const Vec2* value)
{
    Vec2* begin = self->begin;
    uint32_t size = begin ? (uint32_t)Vec2Count(begin, self->end) : 0;
    if (begin && size < (uint32_t)Vec2Count(begin, self->capacityEnd)) {
        Vec2* end = self->end;
        vector_Vec2_uninitializedFillN_005520D0(end, 1, value, self, value, 0);
        self->end = end + 1;
        return;
    }

    Vec2* end = self->end;
    if (begin > end) {
        _invalid_parameter_noinfo_00618954();
    }
    Vec2Iterator inserted;
    Vec2Iterator where = {self, end};
    vector_Vec2_insert_00552D10(self, &inserted, where, value);
}

// ---- std::sort of key frames by time
// The predicate is only passed along; the comparison itself was inlined.

// Moves the hole up the heap, not past top, until its parent is not earlier than value; fills it.
// @fn 0x00553A60 void(s0,s1,s2,s3:5,s8:b)
extern "C" void sort_KeyFrame_t_pushHeap_00553A60(KeyFrame_t* first, int32_t hole, int32_t top, KeyFrame_t value,
    uint8_t /*predicate*/)
{
    int32_t parent = (hole - 1) / 2;
    while (top < hole && first[parent].time < value.time) {
        CopyKeyFrame(&first[hole], &first[parent]);
        hole = parent;
        parent = (hole - 1) / 2;
    }
    CopyKeyFrame(&first[hole], &value);
}

// Moves the heap's top to dest and puts value back into the heap [first, last).
// @fn 0x00553DA0 void(s0,s1,s2,s3:5,s8:b,s9)
extern "C" void sort_KeyFrame_t_popHeap_00553DA0(KeyFrame_t* first, KeyFrame_t* last, KeyFrame_t* dest,
    KeyFrame_t value, uint8_t predicate, word_t /*distanceTag*/)
{
    CopyKeyFrame(dest, first);
    sort_KeyFrame_t_adjustHeap_00553B60(first, 0, KeyFrameCount(first, last), value, predicate);
}

// @fn 0x00553E20 void(s0,s1,s2:b,s3,s4)
extern "C" void sort_KeyFrame_t_makeHeap_00553E20(KeyFrame_t* first, KeyFrame_t* last, uint8_t predicate,
    word_t /*distanceTag*/, word_t /*valueTag*/)
{
    int32_t count = KeyFrameCount(first, last);
    for (int32_t hole = count / 2; hole > 0;) {
        hole--;
        sort_KeyFrame_t_adjustHeap_00553B60(first, hole, count, first[hole], predicate);
    }
}

// Puts three key frames in order, so the median ends up in the middle.
// @fn 0x00553EA0 void(s0,s1,s2,s3:b)
extern "C" void sort_KeyFrame_t_med3_00553EA0(KeyFrame_t* first, KeyFrame_t* middle, KeyFrame_t* last,
    uint8_t /*predicate*/)
{
    if (middle->time < first->time) {
        sort_KeyFrame_t_swap_00553AF0(middle, first);
    }
    if (last->time < middle->time) {
        sort_KeyFrame_t_swap_00553AF0(last, middle);
    }
    if (middle->time < first->time) {
        sort_KeyFrame_t_swap_00553AF0(middle, first);
    }
}

// Insertion sort, for short ranges.
// @fn 0x00554770 void(s0,s1,s2:b)
extern "C" void sort_KeyFrame_t_insertionSort_00554770(KeyFrame_t* first, KeyFrame_t* last, uint8_t /*predicate*/)
{
    if (first == last) {
        return;
    }
    for (KeyFrame_t* next = first + 1; next != last; next++) {
        KeyFrame_t* dest = next;
        if (next->time < first->time) {
            dest = first;
        } else {
            while (next->time < (dest - 1)->time) {
                dest--;
            }
        }
        if (dest != next) {
            sort_KeyFrame_t_rotate_00553C60(dest, next, next + 1, 0, 0);
        }
    }
}

// ---- PtrList_t

// Adds data at the front and returns its node.
// @fn 0x00556F10 eax(ecx,s0)
extern "C" PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data)
{
    if (self->count == 0) {
        PtrListNode_t* node = NewNode();
        self->head = node;
        self->tail = node;
        node->data = data;
    } else {
        PtrListNode_t* oldHead = self->head;
        PtrListNode_t* node = NewNode();
        self->head = node;
        node->next = oldHead;
        oldHead->prev = self->head;
        self->head->data = data;
    }
    self->count++;
    return self->head;
}

// ---- cGEN_CharArray, the buffer of a cGEN_String

// Clears the bounds, unless the array still has its memory.
// @fn 0x0056A9E0 void(ecx)
extern "C" void aGEN_Array_Reset_0056A9E0(aGEN_Array* self)
{
    if (!self->allocated) {
        self->low = 0;
        self->high = 0;
        self->size = 0;
        Sub_005BB950(self);
    }
}

// Sets the first and last valid index, unless the array already has its memory.
// @fn 0x0056AA00 void(ecx,s0,s1)
extern "C" void aGEN_Array_SetBounds_0056AA00(aGEN_Array* self, int32_t low, int32_t high)
{
    if (!self->allocated) {
        self->low = low;
        self->high = high;
        aGEN_Array_UpdateSize_0056A9D0(self);
    }
}

// @fn 0x0056AA20 eax(ecx)
extern "C" aGEN_Array* aGEN_Array_Ctor_0056AA20(aGEN_Array* self)
{
    self->vtable = (void**)vt_aGEN_Array_006672A0;
    self->allocated = 0;
    aGEN_Array_Reset_0056A9E0(self);
    return self;
}

// @fn 0x0056AA40 eax(ecx,s0:b)
extern "C" aGEN_Array* aGEN_Array_ScalarDeletingDtor_0056AA40(aGEN_Array* self, uint8_t flags)
{
    self->vtable = (void**)vt_aGEN_Array_006672A0;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x0056AA80 void(ecx)
extern "C" void cGEN_CharArray_Zero_0056AA80(cGEN_CharArray* self)
{
    uint32_t size = (uint32_t)self->size;
    for (uint32_t i = 0; i < size; i++) {
        self->data[i] = 0;
    }
}

// Gives the array size zeroed bytes, indexed from 0.
// @fn 0x0056AAE0 void(ecx,s0)
extern "C" void cGEN_CharArray_Allocate_0056AAE0(cGEN_CharArray* self, int32_t size)
{
    aGEN_Array_Reset_0056A9E0(self);
    aGEN_Array_SetBounds_0056AA00(self, 0, size - 1);
    cGEN_CharArray_AllocData_0056AAA0(self, (word_t)size);
    cGEN_CharArray_Zero_0056AA80(self);
    aGEN_Array_SetAllocated_0056A9B0(self);
}

// @fn 0x0056AB40 void(ecx)
extern "C" void cGEN_CharArray_Dtor_0056AB40(cGEN_CharArray* self)
{
    self->vtable = (void**)vt_cGEN_CharArray_006672AC;
    if (aGEN_Array_IsAllocated_0056A9C0(self)) {
        cGEN_CharArray_Free_0056AB20(self);
    }
    self->vtable = (void**)vt_aGEN_Array_006672A0;
}

// @fn 0x0056AB70 eax(ecx,s0:b)
extern "C" cGEN_CharArray* cGEN_CharArray_ScalarDeletingDtor_0056AB70(cGEN_CharArray* self, uint8_t flags)
{
    cGEN_CharArray_Dtor_0056AB40(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- The effects code's list

// Adds the item at the head.
// @fn 0x0057A1E0 void(ecx,s0)
extern "C" void List_t_AddItem_0057A1E0(ItemList* self, ListItem_t* item)
{
    ListItem_t* oldHead = self->head;
    self->head = item;
    item->prev = nullptr;
    item->next = oldHead;
    if (oldHead) {
        oldHead->prev = item;
    } else {
        self->tail = item;
    }
    self->count++;
}

// Unlinks the item if it is in the list.
// @fn 0x0057A220 void(ecx,s0)
extern "C" void List_t_RemoveItem_0057A220(ItemList* self, ListItem_t* item)
{
    ListItem_t* found = self->head;
    while (found && found != item) {
        found = found->next;
    }
    if (!found) {
        return;
    }

    ListItem_t* prev = found->prev;
    ListItem_t* next = found->next;
    if (next) {
        next->prev = prev;
    } else {
        self->tail = prev;
    }
    if (prev) {
        prev->next = next;
    } else {
        self->head = found->next;
    }
    self->count--;
}

// Unlinks the first item and returns it, or null when the list is empty.
// @fn 0x0057A280 eax(ecx)
extern "C" ListItem_t* List_t_RemoveHead_0057A280(ItemList* self)
{
    ListItem_t* item = self->head;
    if (!item) {
        return nullptr;
    }
    ListItem_t* next = item->next;
    self->head = next;
    if (next) {
        next->prev = nullptr;
    }
    self->count--;
    return item;
}

// ---- std::vector<CutsceneCamKey_t>, and a copy for the camera's 16-byte elements

// @fn 0x00581210 eax(ecx)
extern "C" int32_t vector_SizeCamKey_00581210(const CamKeyVector* self)
{
    if (!self->begin) {
        return 0;
    }
    return CamKeyCount(self->begin, self->end);
}

// operator[] with the library's range check.
// @fn 0x00581230 eax(ecx,s0)
extern "C" CutsceneCamKey_t* vector_AtCamKey_00581230(CamKeyVector* self, uint32_t index)
{
    if (!self->begin || index >= (uint32_t)CamKeyCount(self->begin, self->end)) {
        _invalid_parameter_noinfo_00618954();
    }
    return self->begin + (int32_t)index;
}

// Memory for count keys; throws std::bad_alloc when the size does not fit in 32 bits.
// @fn 0x005812D0 eax(s0,s1)
extern "C" CutsceneCamKey_t* AllocateCamKeys_005812D0(uint32_t count, const void* /*hint*/)
{
    if (count > 0 && 0xFFFFFFFFu / count < sizeof(CutsceneCamKey_t)) {
        const char* message = nullptr;
        StdException error;
        exception_00618642(&error, &message);
        error.vtable = vt_std_bad_alloc_0063BC58;
        _CxxThrowException_00618964(&error, g_ThrowInfoBadAlloc_00681288);
    }
    return (CutsceneCamKey_t*)Mem_Alloc_00580ED0(count * (uint32_t)sizeof(CutsceneCamKey_t));
}

// std::copy
// @fn 0x00581330 void(s0,s1,s2,s3,s4:b,s5:b)
extern "C" void CopyCamKeys_00581330(CutsceneCamKey_t* first, CutsceneCamKey_t* last, CutsceneCamKey_t* dest,
    CutsceneCamKey_t* /*destTag*/, uint8_t /*tag*/, uint8_t /*tag*/)
{
    for (; first != last; first++, dest++) {
        CopyCamKey(dest, first);
    }
}

// std::copy_backward; destEnd is the end of the destination.
// @fn 0x005813B0 void(s0,s1,s2,s3,s4:b,s5:b)
extern "C" void CopyBackwardCamKeys_005813B0(CutsceneCamKey_t* first, CutsceneCamKey_t* last,
    CutsceneCamKey_t* destEnd, CutsceneCamKey_t* /*destTag*/, uint8_t /*tag*/, uint8_t /*tag*/)
{
    while (last != first) {
        last--;
        destEnd--;
        CopyCamKey(destEnd, last);
    }
}

// std::copy of 16-byte elements, as integers; returns the end of the destination.
// @fn 0x005826A0 eax(s0,s1,s2,s3:b,s4:b,s5:b)
extern "C" Vec4* CopyVec4Range_005826A0(Vec4* first, Vec4* last, Vec4* dest, uint8_t /*tag*/, uint8_t /*tag*/,
    uint8_t /*tag*/)
{
    Vec4* destEnd = dest + (((const uint8_t*)last - (const uint8_t*)first) >> 4);
    for (; first != last; first++, dest++) {
        for (int i = 0; i < 4; i++) {
            AT(uint32_t, dest, i * 4) = AT(uint32_t, first, i * 4);
        }
    }
    return destEnd;
}

// std::fill
// @fn 0x005826F0 void(s0,s1,s2)
extern "C" void FillCamKeys_005826F0(CutsceneCamKey_t* first, CutsceneCamKey_t* last, const CutsceneCamKey_t* value)
{
    for (; first != last; first++) {
        CopyCamKey(first, value);
    }
}
