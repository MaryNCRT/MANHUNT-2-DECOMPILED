// Container code the compiler generated from the C++ library: insert and push_back of the
// std::vectors of std::string, key frames, cutscene camera keys and light cone configs, reserve of
// the path vector, the std::sort of key frames, and insert/erase of the parameter map of
// CInstanceData_t. Also the key lookup of KeyFrameAnim_t and the erase of the pointer hash map.
//
// The unused trailing arguments (tags, allocators) are the library's.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/CutsceneCamKey_t.h"
#include "mh2/classes/KeyFrameAnim_t.h"
#include "mh2/classes/KeyFrame_t.h"
#include "mh2/classes/LightConeConfig_t.h"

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
MH2_SIZE(StdString, 0x1C);

// A path of the path search: a vector of words.
typedef StdVector<word_t> Path;
MH2_SIZE(Path, 0x10);
typedef StdVector<Path> PathVector;

// What a bucket of the pointer hash map holds.
struct HashEntry {
    void* value;
    word_t key;
};
MH2_SIZE(HashEntry, 0x8);

typedef StdVector<HashEntry> HashBucket;
MH2_SIZE(HashBucket, 0x10);

enum : uint32_t { kHashBuckets = 16 };

// What the parameter map stores: std::pair of a name hash and a typed value.
struct InstanceParameter {
    uint32_t nameHash;
    int32_t type;
    word_t value;
};
MH2_SIZE(InstanceParameter, 0xC);

// Node of the parameter map. The head node is the nil of the tree: its parent is the root, its
// left and right are the first and the last node.
struct InstanceMapNode {
    InstanceMapNode* left;
    InstanceMapNode* parent;
    InstanceMapNode* right;
    InstanceParameter parameter;
    uint8_t color;  // 0 red, 1 black
    bool isNil;
};
MH2_OFFSET(InstanceMapNode, parameter, 0xC);
MH2_OFFSET(InstanceMapNode, isNil, 0x19);
MH2_SIZE(InstanceMapNode, 0x1C);

struct InstanceMap {
    void* container;  // iterator debugging word, not used here
    InstanceMapNode* head;
    uint32_t size;
};
MH2_SIZE(InstanceMap, 0xC);

struct InstanceMapIterator {
    InstanceMap* container;
    InstanceMapNode* node;
};
MH2_SIZE(InstanceMapIterator, 0x8);

struct InstanceMapInsertResult {
    InstanceMapIterator position;
    bool inserted;
};
MH2_SIZE(InstanceMapInsertResult, 0xC);

// The keys equal to the pivot after a partition: [first, last).
struct KeyFrameRange {
    KeyFrame_t* first;
    KeyFrame_t* last;
};
MH2_SIZE(KeyFrameRange, 0x8);

enum : int32_t {
    kInsertionSortMax = 32,  // std::sort finishes ranges up to this size with an insertion sort
    kMedianOfNineMin = 40    // above this the pivot is the median of nine keys instead of three
};

enum : uint32_t { kMaxPaths = 0x0FFFFFFF };  // max_size() of the path vector

// ---- Other functions ----------------------------------------------------------------------------

extern "C" {
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();

// @abi 0x00545EE0 void(s0,s1,s2,s3,s4,s5:b)
void string_uninitializedFillN_00545EE0(StdString* dest, uint32_t count, const StdString* value, void* allocator,
    const StdString* valueTag, uint8_t tag);
// @abi 0x00546C20 eax(ecx,s0,s1,s2,s3)
StdVectorIterator<StdString>* string_insert_00546C20(StdVector<StdString>* self, StdVectorIterator<StdString>* result,
    StdVector<StdString>* container, StdString* position, const StdString* value);

// @abi 0x00552040 void(s0,s1,s2,s3,s4,s5:b)
void vector_KeyFrame_t_uninitializedFillN_00552040(KeyFrame_t* dest, uint32_t count, const KeyFrame_t* value,
    void* allocator, const KeyFrame_t* valueTag, uint8_t tag);
// @abi 0x005526C0 void(ecx,s0,s1,s2,s3)
void vector_KeyFrame_t_insertN_005526C0(StdVector<KeyFrame_t>* self, StdVector<KeyFrame_t>* container,
    KeyFrame_t* position, uint32_t count, const KeyFrame_t* value);

// @abi 0x00583320 void(s0,s1,s2,s3,s4,s5:b)
void UninitFillCamKeys_00583320(CutsceneCamKey_t* dest, uint32_t count, const CutsceneCamKey_t* value,
    void* allocator, const CutsceneCamKey_t* valueTag, uint8_t tag);
// @abi 0x005834C0 void(ecx,s0,s1,s2,s3)
void vector_InsertNCamKeys_005834C0(StdVector<CutsceneCamKey_t>* self, StdVector<CutsceneCamKey_t>* container,
    CutsceneCamKey_t* position, uint32_t count, const CutsceneCamKey_t* value);

// @abi 0x005FB8B0 void(s0,s1,s2,s3,s4,s5:b)
void UninitializedFillConeConfigs_005FB8B0(LightConeConfig_t* dest, uint32_t count, const LightConeConfig_t* value,
    void* allocator, const LightConeConfig_t* valueTag, uint8_t tag);
// @abi 0x005FBBA0 void(ecx,s0,s1,s2,s3)
void vector_t_InsertConeConfigs_005FBBA0(StdVector<LightConeConfig_t>* self, StdVector<LightConeConfig_t>* container,
    LightConeConfig_t* position, uint32_t count, const LightConeConfig_t* value);

// @abi 0x00553A60 void(s0,s1,s2,s3:5,s8:b)
void sort_KeyFrame_t_pushHeap_00553A60(KeyFrame_t* first, int32_t hole, int32_t top, KeyFrame_t value,
    uint8_t predicate);
// @abi 0x00553DA0 void(s0,s1,s2,s3:5,s8:b,s9)
void sort_KeyFrame_t_popHeap_00553DA0(KeyFrame_t* first, KeyFrame_t* last, KeyFrame_t* dest, KeyFrame_t value,
    uint8_t predicate, word_t distanceTag);
// @abi 0x00553E20 void(s0,s1,s2:b,s3,s4)
void sort_KeyFrame_t_makeHeap_00553E20(KeyFrame_t* first, KeyFrame_t* last, uint8_t predicate, word_t distanceTag,
    word_t valueTag);
// @abi 0x00553EA0 void(s0,s1,s2,s3:b)
void sort_KeyFrame_t_med3_00553EA0(KeyFrame_t* first, KeyFrame_t* middle, KeyFrame_t* last, uint8_t predicate);
// @abi 0x00553FC0 void(s0,s1,s2,s3:b)
void sort_KeyFrame_t_partition_00553FC0(KeyFrameRange* equal, KeyFrame_t* first, KeyFrame_t* last, uint8_t predicate);
// @abi 0x00554770 void(s0,s1,s2:b)
void sort_KeyFrame_t_insertionSort_00554770(KeyFrame_t* first, KeyFrame_t* last, uint8_t predicate);

// @abi 0x005868D0 void(ecx)
void MapIteratorIncrement_005868D0(InstanceMapIterator* self);
// @abi 0x00586AC0 void(ecx)
void MapIteratorDecrement_00586AC0(InstanceMapIterator* self);
// @abi 0x00586CA0 void(ecx,s0)
void MapEraseSubtree_00586CA0(InstanceMap* self, InstanceMapNode* node);
// @abi 0x00586FB0 eax(ecx,s0,s1,s2)
InstanceMapIterator* MapEraseIterator_00586FB0(InstanceMap* self, InstanceMapIterator* result, InstanceMap* container,
    InstanceMapNode* node);
// @abi 0x00587260 eax(ecx,s0,s1:b,s2,s3)
InstanceMapIterator* MapInsertNode_00587260(InstanceMap* self, InstanceMapIterator* result, bool addLeft,
    InstanceMapNode* parent, const InstanceParameter* parameter);

// @abi 0x004195E0 void()
void vector__Xlen_004195E0();
// @abi 0x004155D0 eax(s0,s1)
Vec4* AllocateN16_004155D0(uint32_t count, word_t hint);
// @abi 0x007AA080 eax(ecx,s0)
StdVectorIterator<Path>* vector_end_007AA080(PathVector* self, StdVectorIterator<Path>* result);
// @abi 0x007AA9C0 eax(ecx,s0)
StdVectorIterator<Path>* vector_begin_007AA9C0(PathVector* self, StdVectorIterator<Path>* result);
// @abi 0x00588260 eax(ecx,s0,s1,s2,s3,s4)
Path* UninitMovePathsWrap_00588260(PathVector* self, PathVector* firstContainer, Path* first,
    PathVector* lastContainer, Path* last, Path* dest);
// @abi 0x0044F420 void(s0,s1)
void DestroyVectorRange_0044F420(Path* first, Path* last);

// @abi 0x005F9970 eax(s0)
int32_t HashKey_005F9970(const word_t* key);
// @abi 0x00539E60 eax(ecx,s0,s1:2,s3:2)
StdVectorIterator<HashEntry>* vector_t_Erase8_00539E60(StdVector<HashEntry>* self,
    StdVectorIterator<HashEntry>* result, StdVectorIterator<HashEntry> first, StdVectorIterator<HashEntry> last);
}

// ---- Shared by the vectors ------------------------------------------------------------------------

// Number of elements from first to last.
template <class T> static inline int32_t CountOf(const T* first, const T* last)
{
    return (int32_t)(((const uint8_t*)last - (const uint8_t*)first) / (ptrdiff_t)sizeof(T));
}

// The same for the 8- and 16-byte elements, which the original divides with a shift.
static inline int32_t Count8(const void* first, const void* last)
{
    return (int32_t)(((const uint8_t*)last - (const uint8_t*)first) >> 3);
}

static inline int32_t Count16(const void* first, const void* last)
{
    return (int32_t)(((const uint8_t*)last - (const uint8_t*)first) >> 4);
}

// True when the vector has storage and room in it for one more element.
template <class T> static inline bool HasSpareRoom(const StdVector<T>* self)
{
    const T* first = self->first;
    uint32_t size = first ? (uint32_t)CountOf(first, self->last) : 0;
    return first && size < (uint32_t)CountOf(first, self->end);
}

// The vector's end, with the library's iterator check.
template <class T> static inline T* CheckedEnd(const StdVector<T>* self)
{
    T* last = self->last;
    if (self->first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    return last;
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

static inline void CopyKeyFrame(KeyFrame_t* to, const KeyFrame_t* from)
{
    to->offsetX = from->offsetX;
    to->offsetY = from->offsetY;
    to->scaleX = from->scaleX;
    to->scaleY = from->scaleY;
    to->time = from->time;
}

// ---- std::vector<std::string> ---------------------------------------------------------------------

// @fn 0x00546CE0 void(ecx,s0)
extern "C" void string_push_back_00546CE0(StdVector<StdString>* self, const StdString* value)
{
    if (HasSpareRoom(self)) {
        StdString* last = self->last;
        string_uninitializedFillN_00545EE0(last, 1, value, self, value, 0);
        self->last = last + 1;
        return;
    }
    StdVectorIterator<StdString> inserted;
    string_insert_00546C20(self, &inserted, self, CheckedEnd(self), value);
}

// ---- Key frames -----------------------------------------------------------------------------------

// Returns the key at index. An index past the last key gives the end of the keys, which is no key;
// the library's index check reports that.
// @fn 0x00551920 eax(ecx,s0)
extern "C" KeyFrame_t* KeyFrameAnim_t_GetKey_00551920(KeyFrameAnim_t* self, uint32_t index)
{
    if (!self->begin || (uint32_t)CountOf(self->begin, self->end) <= index) {
        index = self->begin ? (uint32_t)CountOf(self->begin, self->end) : 0;
    }
    if (!self->begin || index >= (uint32_t)CountOf(self->begin, self->end)) {
        _invalid_parameter_noinfo_00618954();
    }
    return self->begin + index;
}

// Inserts value before position and returns, through result, an iterator to it.
// @fn 0x00552C60 eax(ecx,s0,s1,s2,s3)
extern "C" StdVectorIterator<KeyFrame_t>* vector_KeyFrame_t_insert_00552C60(StdVector<KeyFrame_t>* self,
    StdVectorIterator<KeyFrame_t>* result, StdVector<KeyFrame_t>* container, KeyFrame_t* position,
    const KeyFrame_t* value)
{
    int32_t index = CheckedIndex(self, container, position);
    vector_KeyFrame_t_insertN_005526C0(self, container, position, 1, value);
    return CheckedIterator(self, result, index);
}

// @fn 0x00552DA0 void(ecx,s0)
extern "C" void vector_KeyFrame_t_push_back_00552DA0(StdVector<KeyFrame_t>* self, const KeyFrame_t* value)
{
    if (HasSpareRoom(self)) {
        KeyFrame_t* last = self->last;
        vector_KeyFrame_t_uninitializedFillN_00552040(last, 1, value, self, value, 0);
        self->last = last + 1;
        return;
    }
    StdVectorIterator<KeyFrame_t> inserted;
    vector_KeyFrame_t_insert_00552C60(self, &inserted, self, CheckedEnd(self), value);
}

// ---- std::sort of key frames by time
// The predicate is only passed along; the comparison itself was inlined.

// Moves the hole down to a leaf, pulling up the later child each time, then puts value in from there.
// @fn 0x00553B60 void(s0,s1,s2,s3:5,s8:b)
extern "C" void sort_KeyFrame_t_adjustHeap_00553B60(KeyFrame_t* first, int32_t hole, int32_t count, KeyFrame_t value,
    uint8_t predicate)
{
    int32_t top = hole;
    int32_t child = 2 * hole + 2;
    while (child < count) {
        if (first[child - 1].time > first[child].time) {
            child--;
        }
        CopyKeyFrame(&first[hole], &first[child]);
        hole = child;
        child = 2 * child + 2;
    }
    if (child == count) {  // the last parent has only a left child
        CopyKeyFrame(&first[hole], &first[count - 1]);
        hole = count - 1;
    }
    sort_KeyFrame_t_pushHeap_00553A60(first, hole, top, value, predicate);
}

// Rotates [first, last) so that middle becomes the first key, one cycle of moves at a time.
// @fn 0x00553C60 void(s0,s1,s2,s3,s4)
extern "C" void sort_KeyFrame_t_rotate_00553C60(KeyFrame_t* first, KeyFrame_t* middle, KeyFrame_t* last,
    word_t /*distanceTag*/, word_t /*valueTag*/)
{
    int32_t shift = CountOf(first, middle);
    int32_t count = CountOf(first, last);

    // The number of cycles is the greatest common divisor of both.
    int32_t cycles = count;
    for (int32_t divisor = shift; divisor != 0;) {
        int32_t remainder = cycles % divisor;
        cycles = divisor;
        divisor = remainder;
    }
    if (cycles >= count) {
        return;
    }

    for (; cycles > 0; cycles--) {
        KeyFrame_t* start = first + cycles;
        KeyFrame_t saved;
        CopyKeyFrame(&saved, start);

        KeyFrame_t* hole = start;
        KeyFrame_t* next = start + shift;
        if (next == last) {
            next = first;
        }
        while (next != start) {
            CopyKeyFrame(hole, next);
            hole = next;
            int32_t left = CountOf(next, last);
            next = shift < left ? next + shift : first + (shift - left);
        }
        CopyKeyFrame(hole, &saved);
    }
}

// Puts the median of three keys, or of nine in a long range, in the middle.
// @fn 0x00553F00 void(s0,s1,s2,s3:b)
extern "C" void sort_KeyFrame_t_median_00553F00(KeyFrame_t* first, KeyFrame_t* middle, KeyFrame_t* last,
    uint8_t predicate)
{
    int32_t count = CountOf(first, last);
    if (count <= kMedianOfNineMin) {
        sort_KeyFrame_t_med3_00553EA0(first, middle, last, predicate);
        return;
    }
    int32_t step = (count + 1) / 8;
    sort_KeyFrame_t_med3_00553EA0(first, first + step, first + 2 * step, predicate);
    sort_KeyFrame_t_med3_00553EA0(middle - step, middle, middle + step, predicate);
    sort_KeyFrame_t_med3_00553EA0(last - 2 * step, last - step, last, predicate);
    sort_KeyFrame_t_med3_00553EA0(first + step, middle, last - step, predicate);
}

// Turns a heap into a sorted range.
// @fn 0x005547F0 void(s0,s1,s2:b)
extern "C" void sort_KeyFrame_t_sortHeap_005547F0(KeyFrame_t* first, KeyFrame_t* last, uint8_t predicate)
{
    while (CountOf(first, last) > 1) {
        last--;
        sort_KeyFrame_t_popHeap_00553DA0(first, last, last, *last, predicate, 0);
    }
}

// Sorts [first, last): quicksort, a heap sort once `ideal` (the key count at first) is used up by
// too many uneven partitions, an insertion sort for what is short.
// @fn 0x00554890 void(s0,s1,s2,s3:b)
extern "C" void sort_KeyFrame_t_sort_00554890(KeyFrame_t* first, KeyFrame_t* last, int32_t ideal, uint8_t predicate)
{
    int32_t count = CountOf(first, last);
    while (count > kInsertionSortMax && ideal > 0) {
        KeyFrameRange equal;
        sort_KeyFrame_t_partition_00553FC0(&equal, first, last, predicate);
        ideal /= 2;
        ideal += ideal / 2;
        // Recurse into the shorter side and go on with the longer one.
        if (CountOf(first, equal.first) < CountOf(equal.last, last)) {
            sort_KeyFrame_t_sort_00554890(first, equal.first, ideal, predicate);
            first = equal.last;
        } else {
            sort_KeyFrame_t_sort_00554890(equal.last, last, ideal, predicate);
            last = equal.first;
        }
        count = CountOf(first, last);
    }

    if (count > kInsertionSortMax) {
        if (CountOf(first, last) > 1) {
            sort_KeyFrame_t_makeHeap_00553E20(first, last, predicate, 0, 0);
        }
        sort_KeyFrame_t_sortHeap_005547F0(first, last, predicate);
    } else if (count > 1) {
        sort_KeyFrame_t_insertionSort_00554770(first, last, predicate);
    }
}

// ---- std::vector<CutsceneCamKey_t> ------------------------------------------------------------------

// Inserts value before position and returns, through result, an iterator to it.
// @fn 0x005837C0 eax(ecx,s0,s1,s2,s3)
extern "C" StdVectorIterator<CutsceneCamKey_t>* vector_InsertCamKey_005837C0(StdVector<CutsceneCamKey_t>* self,
    StdVectorIterator<CutsceneCamKey_t>* result, StdVector<CutsceneCamKey_t>* container, CutsceneCamKey_t* position,
    const CutsceneCamKey_t* value)
{
    int32_t index = CheckedIndex(self, container, position);
    vector_InsertNCamKeys_005834C0(self, container, position, 1, value);
    return CheckedIterator(self, result, index);
}

// @fn 0x00583870 void(ecx,s0)
extern "C" void vector_PushBackCamKey_00583870(StdVector<CutsceneCamKey_t>* self, const CutsceneCamKey_t* value)
{
    if (HasSpareRoom(self)) {
        CutsceneCamKey_t* last = self->last;
        UninitFillCamKeys_00583320(last, 1, value, self, value, 0);
        self->last = last + 1;
        return;
    }
    StdVectorIterator<CutsceneCamKey_t> inserted;
    vector_InsertCamKey_005837C0(self, &inserted, self, CheckedEnd(self), value);
}

// ---- The parameter map of CInstanceData_t -------------------------------------------------------------

// Erases the nodes from first up to last and returns, through result, an iterator to what follows.
// @fn 0x00587450 eax(ecx,s0,s1,s2,s3,s4)
extern "C" InstanceMapIterator* MapEraseRange_00587450(InstanceMap* self, InstanceMapIterator* result,
    InstanceMap* firstMap, InstanceMapNode* firstNode, InstanceMap* lastMap, InstanceMapNode* lastNode)
{
    InstanceMapNode* begin = self->head->left;
    if (!firstMap || firstMap != self) {
        _invalid_parameter_noinfo_00618954();
    }
    if (firstNode == begin) {
        InstanceMapNode* end = self->head;
        if (!lastMap || lastMap != self) {
            _invalid_parameter_noinfo_00618954();
        }
        if (lastNode == end) {
            // The whole map: drop the tree at once.
            MapEraseSubtree_00586CA0(self, self->head->parent);
            self->head->parent = self->head;
            self->size = 0;
            self->head->left = self->head;
            self->head->right = self->head;
            InstanceMapNode* newBegin = self->head->left;
            result->container = self;
            result->node = newBegin;
            return result;
        }
    }

    InstanceMapIterator next = {firstMap, firstNode};
    for (;;) {
        InstanceMapIterator current = next;
        if (!current.container || current.container != lastMap) {
            _invalid_parameter_noinfo_00618954();
        }
        if (current.node == lastNode) {
            *result = current;
            return result;
        }
        MapIteratorIncrement_005868D0(&next);
        InstanceMapIterator afterErased;
        MapEraseIterator_00586FB0(self, &afterErased, current.container, current.node);
    }
}

// Adds the parameter unless its name is already there. Returns, through result, an iterator to the
// new or the existing node, and whether it was added.
// @fn 0x00587520 eax(ecx,s0,s1)
extern "C" InstanceMapInsertResult* MapInsertUnique_00587520(InstanceMap* self, InstanceMapInsertResult* result,
    const InstanceParameter* parameter)
{
    InstanceMapNode* parent = self->head;
    bool addLeft = true;
    for (InstanceMapNode* node = parent->parent; !node->isNil;) {
        parent = node;
        addLeft = parameter->nameHash < node->parameter.nameHash;
        node = addLeft ? node->left : node->right;
    }

    // The node before the new place is the only one that can have the same name.
    InstanceMapIterator position = {self, parent};
    bool isNew = false;
    if (addLeft) {
        if (parent == self->head->left) {
            isNew = true;
        } else {
            MapIteratorDecrement_00586AC0(&position);
        }
    }
    if (isNew || position.node->parameter.nameHash < parameter->nameHash) {
        result->position = *MapInsertNode_00587260(self, &position, addLeft, parent, parameter);
        result->inserted = true;
        return result;
    }
    result->position = position;
    result->inserted = false;
    return result;
}

// ---- std::vector<Path> ------------------------------------------------------------------------------

// Makes room for at least count paths. The original also frees the new storage if moving the paths
// throws; nothing it calls there throws, so that handler is left out.
// @fn 0x00588350 void(ecx,s0)
extern "C" void vector_ReservePaths_00588350(PathVector* self, uint32_t count)
{
    if (count > kMaxPaths) {
        vector__Xlen_004195E0();
    }
    uint32_t capacity = self->first ? (uint32_t)Count16(self->first, self->end) : 0;
    if (capacity >= count) {
        return;
    }

    Path* storage = (Path*)AllocateN16_004155D0(count, 0);
    StdVectorIterator<Path> endStorage;
    StdVectorIterator<Path> beginStorage;
    StdVectorIterator<Path>* end = vector_end_007AA080(self, &endStorage);
    StdVectorIterator<Path>* begin = vector_begin_007AA9C0(self, &beginStorage);
    UninitMovePathsWrap_00588260(self, begin->container, begin->position, end->container, end->position, storage);

    int32_t size = self->first ? Count16(self->first, self->last) : 0;
    if (self->first) {
        DestroyVectorRange_0044F420(self->first, self->last);
        Mem_Free_00580EF0(self->first);
    }
    self->end = storage + count;
    self->last = storage + size;
    self->first = storage;
}

// ---- std::vector<LightConeConfig_t> -------------------------------------------------------------------

// Inserts value before position and returns, through result, an iterator to it.
// @fn 0x005FBEB0 eax(ecx,s0,s1,s2,s3)
extern "C" StdVectorIterator<LightConeConfig_t>* vector_t_InsertConeConfig_005FBEB0(
    StdVector<LightConeConfig_t>* self, StdVectorIterator<LightConeConfig_t>* result,
    StdVector<LightConeConfig_t>* container, LightConeConfig_t* position, const LightConeConfig_t* value)
{
    int32_t index = CheckedIndex(self, container, position);
    vector_t_InsertConeConfigs_005FBBA0(self, container, position, 1, value);
    return CheckedIterator(self, result, index);
}

// @fn 0x005FBF60 void(ecx,s0)
extern "C" void vector_t_PushBackConeConfig_005FBF60(StdVector<LightConeConfig_t>* self,
    const LightConeConfig_t* value)
{
    if (HasSpareRoom(self)) {
        LightConeConfig_t* last = self->last;
        UninitializedFillConeConfigs_005FB8B0(last, 1, value, self, value, 0);
        self->last = last + 1;
        return;
    }
    StdVectorIterator<LightConeConfig_t> inserted;
    vector_t_InsertConeConfig_005FBEB0(self, &inserted, self, CheckedEnd(self), value);
}

// ---- PtrHashMap_t -------------------------------------------------------------------------------------

// Removes the entry with this key, if there is one, and frees the bucket's storage once it is empty.
// The checks are the library's iterator checks.
// @fn 0x005FC010 void(ecx,s0)
extern "C" void PtrHashMap_t_Erase_005FC010(HashBucket* self, const word_t* key)
{
    int32_t hash = HashKey_005F9970(key);
    uint32_t magnitude = hash < 0 ? 0u - (uint32_t)hash : (uint32_t)hash;
    HashBucket* bucket = &self[magnitude % kHashBuckets];

    HashEntry* entry = bucket->first;
    if (entry > bucket->last) {
        _invalid_parameter_noinfo_00618954();
    }
    for (;; entry++) {
        if (entry == CheckedEnd(bucket)) {
            return;
        }
        if (entry >= bucket->last) {
            _invalid_parameter_noinfo_00618954();
        }
        if (entry->key == *key) {
            break;
        }
        if (entry >= bucket->last) {
            _invalid_parameter_noinfo_00618954();
        }
    }

    // Close the gap.
    HashEntry* oldLast = bucket->last;
    for (HashEntry* source = entry + 1; source != oldLast; source++) {
        source[-1] = *source;
    }
    bucket->last--;

    HashEntry* first = bucket->first;
    HashEntry* last = bucket->last;
    if (first && Count8(first, last) != 0) {
        return;
    }

    // Empty: clear the vector and swap its storage away.
    if (first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    first = bucket->first;
    if (first > bucket->last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<HashEntry> erased;
    vector_t_Erase8_00539E60(bucket, &erased, {bucket, first}, {bucket, last});
    HashEntry* storage = bucket->first;
    bucket->first = nullptr;
    bucket->last = nullptr;
    bucket->end = nullptr;
    if (storage) {
        Mem_Free_00580EF0(storage);
    }
}
