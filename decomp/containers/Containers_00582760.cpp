// Container helpers the compiler generated from the C++ library: std::vector of cutscene camera
// keys, of Vec4 and of path-search paths (each path is itself a vector of words), the head node of
// a std::list, and the red-black tree behind the entity parameter map of CInstanceData_t.
//
// The unused trailing arguments (tags, allocators) are the library's. The uninitialized copies and
// fills, and the functions that create nodes, also have an exception handler in the original;
// nothing they call throws, so it is left out.
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CutsceneCamKey_t.h"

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

// A path of the path search: a vector of words.
typedef StdVector<word_t> Path;
MH2_SIZE(Path, 0x10);
typedef StdVector<Path> PathVector;
typedef StdVectorIterator<Path> PathIterator;

struct ListNode {
    ListNode* next;
    ListNode* prev;
    word_t value;
};
MH2_SIZE(ListNode, 0xC);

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
MH2_OFFSET(InstanceMapNode, color, 0x18);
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

enum : uint8_t { kNodeRed = 0, kNodeBlack = 1 };

// ---- Other functions ----------------------------------------------------------------------------

extern "C" {
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(word_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();

// @abi 0x00581270 eax(ecx,s0)
CutsceneCamKey_t* CutsceneCamKey_t_Assign_00581270(CutsceneCamKey_t* self, const CutsceneCamKey_t* other);
// @abi 0x00581330 void(s0,s1,s2,s3,s4:b,s5:b)
void CopyCamKeys_00581330(CutsceneCamKey_t* first, CutsceneCamKey_t* last, CutsceneCamKey_t* dest,
    CutsceneCamKey_t* destTag, uint8_t tag1, uint8_t tag2);
// @abi 0x005813B0 void(s0,s1,s2,s3,s4:b,s5:b)
void CopyBackwardCamKeys_005813B0(CutsceneCamKey_t* first, CutsceneCamKey_t* last, CutsceneCamKey_t* destEnd,
    CutsceneCamKey_t* destTag, uint8_t tag1, uint8_t tag2);
// @abi 0x005826A0 eax(s0,s1,s2,s3:b,s4:b,s5:b)
Vec4* CopyVec4Range_005826A0(Vec4* first, Vec4* last, Vec4* dest, uint8_t tag1, uint8_t tag2, uint8_t tag3);

// @abi 0x00586850 eax(ecx,s0,s1,s2,s3,s4:b)
InstanceMapNode* InitParamNode_00586850(InstanceMapNode* self, InstanceMapNode* left, InstanceMapNode* parent,
    InstanceMapNode* right, const InstanceParameter* parameter, uint8_t color);

// Copy constructor and assignment of a path.
// @abi 0x0041B510 eax(ecx,s0)
Path* vector_CopyCtor_0041B510(Path* self, const Path* other);
// @abi 0x007AAB80 eax(ecx,s0)
Path* vector_Assign_007AAB80(Path* self, const Path* other);
// @abi 0x0044F420 void(s0,s1)
void DestroyVectorRange_0044F420(Path* first, Path* last);
// @abi 0x00587E80 void(s0,s1)
void SwapVectorContents_00587E80(Path* a, Path* b);
// @abi 0x005884B0 void(ecx,s0,s1,s2,s3)
void vector_InsertNPaths_005884B0(PathVector* self, PathVector* container, Path* position, uint32_t count,
    const Path* value);
}

// Number of elements from first to last.
template <class T> static inline int32_t CountOf(const T* first, const T* last)
{
    return (int32_t)(((const uint8_t*)last - (const uint8_t*)first) / (ptrdiff_t)sizeof(T));
}

// The same for the 16-byte elements, which the original divides with a shift.
static inline int32_t Count16(const void* first, const void* last)
{
    return (int32_t)(((const uint8_t*)last - (const uint8_t*)first) >> 4);
}

static inline int32_t PathCount(const Path* first, const Path* last)
{
    return sizeof(Path) == 0x10 ? Count16(first, last) : CountOf(first, last);
}

// The original copies these as integers.
static inline void CopyVec4(Vec4* to, const Vec4* from)
{
    for (int i = 0; i < 4; i++) {
        AT(uint32_t, to, i * 4) = AT(uint32_t, from, i * 4);
    }
}

template <class T> static inline void Swap(T& a, T& b)
{
    T old = a;
    a = b;
    b = old;
}

// ---- std::vector<CutsceneCamKey_t> and std::vector<Vec4> ------------------------------------------

// Copy-constructs a camera key in place.
// @fn 0x00582760 void(s0,s1)
extern "C" void ConstructCamKey_00582760(CutsceneCamKey_t* dest, const CutsceneCamKey_t* source)
{
    if (dest) {
        CutsceneCamKey_t_Assign_00581270(dest, source);
    }
}

// Copy-constructs a vector in place.
// @fn 0x00582780 void(s0,s1)
extern "C" void ConstructVec4_00582780(Vec4* dest, const Vec4* source)
{
    if (dest) {
        CopyVec4(dest, source);
    }
}

// Copies a range backwards and returns the start of the destination.
// @fn 0x005827B0 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" CutsceneCamKey_t* MoveBackwardCamKeys_005827B0(CutsceneCamKey_t* first, CutsceneCamKey_t* last,
    CutsceneCamKey_t* destEnd, CutsceneCamKey_t* /*destTag*/, CutsceneCamKey_t* /*destTag*/, uint8_t /*tag*/)
{
    CopyBackwardCamKeys_005813B0(first, last, destEnd, destEnd, 0, 0);
    return destEnd - CountOf(first, last);
}

// std::copy_backward; returns the start of the destination.
// @fn 0x00582810 eax(s0,s1,s2)
extern "C" Vec4* CopyBackwardVec4_00582810(const Vec4* first, const Vec4* last, Vec4* destEnd)
{
    Vec4* destBegin = destEnd - Count16(first, last);
    while (last != first) {
        last--;
        destEnd--;
        CopyVec4(destEnd, last);
    }
    return destBegin;
}

// std::copy; returns the end of the destination.
// @fn 0x00582BC0 eax(s0,s1,s2)
extern "C" CutsceneCamKey_t* CopyCamKeysRet_00582BC0(CutsceneCamKey_t* first, CutsceneCamKey_t* last,
    CutsceneCamKey_t* dest)
{
    CopyCamKeys_00581330(first, last, dest, dest, 0, 0);
    return dest + CountOf(first, last);
}

// Constructs count copies of value in raw memory.
// @fn 0x00582C20 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void UninitFillVec4_00582C20(Vec4* dest, uint32_t count, const Vec4* value, void* /*allocator*/,
    const Vec4* /*valueTag*/, uint8_t /*tag*/)
{
    for (; count > 0; count--, dest++) {
        ConstructVec4_00582780(dest, value);
    }
}

// Copy-constructs a range in raw memory and returns the end of the destination.
// @fn 0x00582CB0 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" CutsceneCamKey_t* UninitCopyCamKeys_00582CB0(const CutsceneCamKey_t* first,
    const CutsceneCamKey_t* last, CutsceneCamKey_t* dest, void* /*allocator*/, CutsceneCamKey_t* /*destTag*/,
    uint8_t /*tag*/)
{
    for (; first != last; first++, dest++) {
        ConstructCamKey_00582760(dest, first);
    }
    return dest;
}

// Moves a range towards the end of the vector.
// @fn 0x005832F0 eax(s0,s1,s2)
extern "C" CutsceneCamKey_t* MoveBackwardCamKeysWrap_005832F0(CutsceneCamKey_t* first, CutsceneCamKey_t* last,
    CutsceneCamKey_t* destEnd)
{
    return MoveBackwardCamKeys_005827B0(first, last, destEnd, destEnd, destEnd, 0);
}

// Constructs count copies of value in raw memory.
// @fn 0x00583320 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void UninitFillCamKeys_00583320(CutsceneCamKey_t* dest, uint32_t count, const CutsceneCamKey_t* value,
    void* /*allocator*/, const CutsceneCamKey_t* /*valueTag*/, uint8_t /*tag*/)
{
    for (; count > 0; count--, dest++) {
        ConstructCamKey_00582760(dest, value);
    }
}

// Constructs count copies of value at dest and returns the end of them.
// @fn 0x005833B0 eax(ecx,s0,s1,s2)
extern "C" Vec4* UninitFillVec4Ret_005833B0(StdVector<Vec4>* self, Vec4* dest, uint32_t count, const Vec4* value)
{
    UninitFillVec4_00582C20(dest, count, value, self, value, 0);
    return dest + (int32_t)count;
}

// @fn 0x005833F0 eax(ecx,s0,s1,s2)
extern "C" CutsceneCamKey_t* UninitFillCamKeysRet_005833F0(StdVector<CutsceneCamKey_t>* self,
    CutsceneCamKey_t* dest, uint32_t count, const CutsceneCamKey_t* value)
{
    UninitFillCamKeys_00583320(dest, count, value, self, value, 0);
    return dest + (int32_t)count;
}

// Erases [first, last) and returns, through result, an iterator to what follows.
// @fn 0x00583430 eax(ecx,s0,s1,s2,s3,s4)
extern "C" StdVectorIterator<Vec4>* vector_EraseVec4Range_00583430(StdVector<Vec4>* self,
    StdVectorIterator<Vec4>* result, StdVector<Vec4>* firstContainer, Vec4* first,
    StdVector<Vec4>* lastContainer, Vec4* last)
{
    if (!firstContainer || firstContainer != lastContainer) {
        _invalid_parameter_noinfo_00618954();
    }
    if (first != last) {
        // Two of the tags are uninitialized in the original and hold what is left of result.
        uint8_t staleTag = (uint8_t)(uintptr_t)result;
        self->last = CopyVec4Range_005826A0(last, self->last, first, staleTag, staleTag, 0);
    }
    result->position = first;
    result->container = firstContainer;
    return result;
}

// Constructs copies of a range at dest and returns the end of them.
// @fn 0x00583490 eax(ecx,s0,s1,s2)
extern "C" CutsceneCamKey_t* UninitCopyCamKeysWrap_00583490(StdVector<CutsceneCamKey_t>* self,
    const CutsceneCamKey_t* first, const CutsceneCamKey_t* last, CutsceneCamKey_t* dest)
{
    return UninitCopyCamKeys_00582CB0(first, last, dest, self, dest, 0);
}

// ---- std::list ------------------------------------------------------------------------------------

// Creates the head node of an empty list, linked to itself.
// @fn 0x005841D0 eax()
extern "C" ListNode* ListCreateHead_005841D0()
{
    ListNode* head = (ListNode*)Mem_Alloc_00580ED0(sizeof(ListNode));
    if (head) {
        head->next = head;
    }
    head->prev = head;  // no useful null check in the original either
    return head;
}

// ---- std::map of entity parameters ----------------------------------------------------------------

// The last node of a subtree.
// @fn 0x00586890 eax(s0)
extern "C" InstanceMapNode* MapNodeMax_00586890(InstanceMapNode* node)
{
    while (!node->right->isNil) {
        node = node->right;
    }
    return node;
}

// The first node of a subtree.
// @fn 0x005868B0 eax(s0)
extern "C" InstanceMapNode* MapNodeMin_005868B0(InstanceMapNode* node)
{
    while (!node->left->isNil) {
        node = node->left;
    }
    return node;
}

// Moves the iterator to the next node.
// @fn 0x005868D0 void(ecx)
extern "C" void MapIteratorIncrement_005868D0(InstanceMapIterator* self)
{
    if (!self->container) {
        _invalid_parameter_noinfo_00618954();
    }
    InstanceMapNode* node = self->node;
    if (node->isNil) {
        _invalid_parameter_noinfo_00618954();
        return;
    }

    if (!node->right->isNil) {
        InstanceMapNode* next = node->right;
        while (!next->left->isNil) {
            next = next->left;
        }
        self->node = next;
        return;
    }

    // Climb until we come from a left child.
    InstanceMapNode* parent = node->parent;
    while (!parent->isNil && self->node == parent->right) {
        self->node = parent;
        parent = parent->parent;
    }
    self->node = parent;
}

// Turns node's right child into its parent.
// @fn 0x00586A10 void(ecx,s0)
extern "C" void MapRotateLeft_00586A10(InstanceMap* self, InstanceMapNode* node)
{
    InstanceMapNode* pivot = node->right;
    node->right = pivot->left;
    if (!pivot->left->isNil) {
        pivot->left->parent = node;
    }
    pivot->parent = node->parent;

    if (node == self->head->parent) {
        self->head->parent = pivot;
    } else if (node == node->parent->left) {
        node->parent->left = pivot;
    } else {
        node->parent->right = pivot;
    }
    pivot->left = node;
    node->parent = pivot;
}

// Turns node's left child into its parent.
// @fn 0x00586A60 void(ecx,s0)
extern "C" void MapRotateRight_00586A60(InstanceMap* self, InstanceMapNode* node)
{
    InstanceMapNode* pivot = node->left;
    node->left = pivot->right;
    if (!pivot->right->isNil) {
        pivot->right->parent = node;
    }
    pivot->parent = node->parent;

    if (node == self->head->parent) {
        self->head->parent = pivot;
    } else if (node == node->parent->right) {
        node->parent->right = pivot;
    } else {
        node->parent->left = pivot;
    }
    pivot->right = node;
    node->parent = pivot;
}

// Moves the iterator to the previous node; from the end to the last one.
// @fn 0x00586AC0 void(ecx)
extern "C" void MapIteratorDecrement_00586AC0(InstanceMapIterator* self)
{
    if (!self->container) {
        _invalid_parameter_noinfo_00618954();
    }
    InstanceMapNode* node = self->node;
    if (node->isNil) {
        self->node = node->right;
        if (self->node->isNil) {
            _invalid_parameter_noinfo_00618954();
        }
        return;
    }

    if (!node->left->isNil) {
        InstanceMapNode* previous = node->left;
        while (!previous->right->isNil) {
            previous = previous->right;
        }
        self->node = previous;
        return;
    }

    // Climb until we come from a right child.
    InstanceMapNode* parent = node->parent;
    while (!parent->isNil && self->node == parent->left) {
        self->node = parent;
        parent = parent->parent;
    }
    if (self->node->isNil) {
        _invalid_parameter_noinfo_00618954();
        return;
    }
    self->node = parent;
}

// Allocates a node and fills it in; null when out of memory.
// @fn 0x00586B50 eax(s0,s1,s2,s3,s4:b)
extern "C" InstanceMapNode* MapCreateNode_00586B50(InstanceMapNode* left, InstanceMapNode* parent,
    InstanceMapNode* right, const InstanceParameter* parameter, uint8_t color)
{
    InstanceMapNode* node = (InstanceMapNode*)Mem_Alloc_00580ED0(sizeof(InstanceMapNode));
    if (node) {
        InitParamNode_00586850(node, left, parent, right, parameter, color);
    }
    return node;
}

// Allocates the head node of a map. The caller links it to itself and marks it as nil.
// @fn 0x00586BF0 eax()
extern "C" InstanceMapNode* MapCreateHead_00586BF0()
{
    InstanceMapNode* head = (InstanceMapNode*)Mem_Alloc_00580ED0(sizeof(InstanceMapNode));
    if (head) {
        head->left = nullptr;
    }
    // no useful null check from here on, in the original either
    head->parent = nullptr;
    head->right = nullptr;
    head->color = kNodeBlack;
    head->isNil = false;
    return head;
}

// Frees a node and everything below it, without rebalancing.
// @fn 0x00586CA0 void(ecx,s0)
extern "C" void MapEraseSubtree_00586CA0(InstanceMap* self, InstanceMapNode* node)
{
    while (!node->isNil) {
        MapEraseSubtree_00586CA0(self, node->right);
        InstanceMapNode* left = node->left;
        Mem_Free_00580EF0(node);
        node = left;
    }
}

// Finds a parameter by name hash; result is the end of the map when there is none.
// @fn 0x00586CE0 eax(ecx,s0,s1)
extern "C" InstanceMapIterator* MapFind_00586CE0(InstanceMap* self, InstanceMapIterator* result,
    const uint32_t* nameHash)
{
    // The first node whose hash is not below the one we want.
    InstanceMapNode* found = self->head;
    InstanceMapNode* node = found->parent;
    while (!node->isNil) {
        if (node->parameter.nameHash < *nameHash) {
            node = node->right;
        } else {
            found = node;
            node = node->left;
        }
    }

    InstanceMapNode* end = self->head;
    if (found != end && *nameHash < found->parameter.nameHash) {
        found = end;
    }
    result->container = self;
    result->node = found;
    return result;
}

// ---- std::vector of 16-byte elements, and of paths --------------------------------------------------

// Number of elements there is room for.
// @fn 0x00587AF0 eax(ecx)
extern "C" int32_t vector_Capacity16_00587AF0(const PathVector* self)
{
    return self->first ? PathCount(self->first, self->end) : 0;
}

// @fn 0x00587B10 eax(ecx)
extern "C" int32_t vector_Size16_00587B10(const PathVector* self)
{
    return self->first ? PathCount(self->first, self->last) : 0;
}

// std::fill
// @fn 0x00587F60 void(s0,s1,s2)
extern "C" void FillPaths_00587F60(Path* first, Path* last, const Path* value)
{
    for (; first != last; first++) {
        vector_Assign_007AAB80(first, value);
    }
}

// Copy-constructs a path in place.
// @fn 0x00587F90 void(s0,s1)
extern "C" void ConstructPath_00587F90(Path* dest, const Path* source)
{
    if (dest) {
        vector_CopyCtor_0041B510(dest, source);
    }
}

// Moves a range into raw memory: each new path starts as a copy of an empty one and is swapped
// with its source. Returns the end of the destination.
// @fn 0x00587FB0 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" Path* UninitMovePaths_00587FB0(Path* first, Path* last, Path* dest, void* /*allocator*/,
    Path* /*destTag*/, uint8_t /*tag*/)
{
    Path empty;  // its container word stays uninitialized, as in the original
    empty.first = nullptr;
    empty.last = nullptr;
    empty.end = nullptr;

    for (; first != last; first++, dest++) {
        if (dest) {
            vector_CopyCtor_0041B510(dest, &empty);
        }
        SwapVectorContents_00587E80(dest, first);
    }

    if (empty.first) {
        Mem_Free_00580EF0(empty.first);
    }
    return dest;
}

// Moves a range backwards by swapping each path with its destination.
// @fn 0x00588070 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void SwapBackwardPaths_00588070(Path* first, Path* last, Path* destEnd, Path* /*destTag*/,
    Path* /*destTag*/, uint8_t /*tag*/)
{
    while (last != first) {
        last--;
        destEnd--;
        Swap(destEnd->first, last->first);
        Swap(destEnd->last, last->last);
        Swap(destEnd->end, last->end);
    }
}

// std::copy; returns the end of the destination.
// @fn 0x005880C0 eax(s0,s1,s2)
extern "C" Path* CopyPaths_005880C0(const Path* first, const Path* last, Path* dest)
{
    Path* destEnd = dest + PathCount(first, last);
    for (; first != last; first++, dest++) {
        vector_Assign_007AAB80(dest, first);
    }
    return destEnd;
}

// Constructs count copies of value in raw memory.
// @fn 0x00588100 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void UninitFillPaths_00588100(Path* dest, uint32_t count, const Path* value, void* /*allocator*/,
    const Path* /*valueTag*/, uint8_t /*tag*/)
{
    for (; count > 0; count--, dest++) {
        ConstructPath_00587F90(dest, value);
    }
}

// Erases one path and returns, through result, an iterator to what follows.
// @fn 0x005881A0 eax(ecx,s0,s1,s2)
extern "C" PathIterator* vector_ErasePath_005881A0(PathVector* self, PathIterator* result, PathVector* container,
    Path* position)
{
    Path* last = self->last;
    Path* dest = position;
    for (Path* source = position + 1; source != last; source++, dest++) {
        vector_Assign_007AAB80(dest, source);
    }
    DestroyVectorRange_0044F420(self->last - 1, self->last);
    self->last--;
    result->container = container;
    result->position = position;
    return result;
}

// Erases [first, last) and returns, through result, an iterator to what follows.
// @fn 0x00588200 eax(ecx,s0,s1,s2,s3,s4)
extern "C" PathIterator* vector_ErasePathRange_00588200(PathVector* self, PathIterator* result,
    PathVector* firstContainer, Path* first, PathVector* lastContainer, Path* last)
{
    if (!firstContainer || firstContainer != lastContainer) {
        _invalid_parameter_noinfo_00618954();
    }
    if (first != last) {
        Path* newLast = CopyPaths_005880C0(last, self->last, first);
        DestroyVectorRange_0044F420(newLast, self->last);
        self->last = newLast;
    }
    result->container = firstContainer;
    result->position = first;
    return result;
}

// Moves a range, given as two checked iterators, into raw memory and returns the end of it.
// @fn 0x00588260 eax(ecx,s0,s1,s2,s3,s4)
extern "C" Path* UninitMovePathsWrap_00588260(PathVector* self, PathVector* /*firstContainer*/, Path* first,
    PathVector* /*lastContainer*/, Path* last, Path* dest)
{
    return UninitMovePaths_00587FB0(first, last, dest, self, dest, 0);
}

// The same with plain pointers.
// @fn 0x00588290 eax(ecx,s0,s1,s2)
extern "C" Path* UninitMovePathsWrap2_00588290(PathVector* self, Path* first, Path* last, Path* dest)
{
    return UninitMovePaths_00587FB0(first, last, dest, self, dest, 0);
}

// Moves a range towards the end of the vector and returns the start of the destination.
// @fn 0x005882C0 eax(s0,s1,s2)
extern "C" Path* MoveBackwardPaths_005882C0(Path* first, Path* last, Path* destEnd)
{
    SwapBackwardPaths_00588070(first, last, destEnd, destEnd, destEnd, 0);
    return destEnd - PathCount(first, last);
}

// Constructs count copies of value at dest and returns the end of them.
// @fn 0x00588470 eax(ecx,s0,s1,s2)
extern "C" Path* UninitFillPathsRet_00588470(PathVector* self, Path* dest, uint32_t count, const Path* value)
{
    UninitFillPaths_00588100(dest, count, value, self, value, 0);
    return dest + (int32_t)count;
}

// Inserts value before position and returns, through result, an iterator to it.
// The checks are the library's iterator checks.
// @fn 0x00588730 eax(ecx,s0,s1,s2,s3)
extern "C" PathIterator* vector_InsertPath_00588730(PathVector* self, PathIterator* result, PathVector* container,
    Path* position, const Path* value)
{
    int32_t index = 0;
    Path* first = self->first;
    if (first && PathCount(first, self->last) != 0) {
        if (first > self->last) {
            _invalid_parameter_noinfo_00618954();
        }
        if (!container || container != self) {
            _invalid_parameter_noinfo_00618954();
        }
        index = PathCount(first, position);
    }

    vector_InsertNPaths_005884B0(self, container, position, 1, value);

    first = self->first;
    if (first > self->last) {
        _invalid_parameter_noinfo_00618954();
    }
    Path* inserted = first + index;
    if (inserted > self->last || inserted < self->first) {
        _invalid_parameter_noinfo_00618954();
    }
    result->position = inserted;
    result->container = self;
    return result;
}

// @fn 0x005887C0 void(ecx,s0)
extern "C" void vector_PushBackPath_005887C0(PathVector* self, const Path* value)
{
    Path* first = self->first;
    uint32_t size = first ? (uint32_t)PathCount(first, self->last) : 0;
    if (first && size < (uint32_t)PathCount(first, self->end)) {
        Path* last = self->last;
        UninitFillPaths_00588100(last, 1, value, self, value, 0);
        self->last = last + 1;
        return;
    }

    Path* last = self->last;
    if (first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    PathIterator inserted;
    vector_InsertPath_00588730(self, &inserted, self, last, value);
}
