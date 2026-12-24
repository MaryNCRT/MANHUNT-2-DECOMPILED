// The game's containers: the linked lists (32-bit count: PtrList_t, 16-bit count: CPtrArray_t),
// the 16-bucket hash map with its iterator, and the std::vector<LightConeConfig_t> helpers the
// compiler generated for the light cones.
#include "mh2/types.h"
#include "mh2/classes/CPtrArray_t.h"
#include "mh2/classes/LightConeConfig_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"

// A std::vector as MSVC 2005 lays it out; the first word is not used here.
struct RawVector {
    uint32_t unused;
    void* begin;
    void* end;
    void* capacityEnd;
};
MH2_SIZE(RawVector, 0x10);

struct ConeConfigVector {
    uint32_t unused;
    LightConeConfig_t* begin;
    LightConeConfig_t* end;
    LightConeConfig_t* capacityEnd;
};
MH2_SIZE(ConeConfigVector, 0x10);

// A checked std::vector iterator.
struct ConeConfigIterator {
    ConeConfigVector* container;
    LightConeConfig_t* position;
};
MH2_SIZE(ConeConfigIterator, 0x8);

struct HashEntry {
    void* value;
    word_t key;
};
MH2_SIZE(HashEntry, 0x8);

// One bucket of the hash maps: a std::vector<HashEntry>.
struct HashBucket {
    uint32_t unused;
    HashEntry* begin;
    HashEntry* end;
    HashEntry* capacityEnd;
};
MH2_SIZE(HashBucket, 0x10);

enum { kHashBuckets = 16 };

// Walks every entry of a hash map.
struct HashMapIterator {
    HashBucket* buckets;
    int32_t bucket;
    int32_t item;
};
MH2_SIZE(HashMapIterator, 0xC);

// One cell of the entity lookup grid.
struct EntityGridBucket {
    RawVector entities;
    uint32_t unk_10[2];
};
MH2_SIZE(EntityGridBucket, 0x18);

extern "C" {
extern EntityGridBucket g_EntityGrid_00706520[1024];

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(int32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();

// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x007B7970 eax(ecx,s0)
PtrListNode_t* cLinkedList_t_Append_007B7970(PtrList_t* self, void* data);
// @abi 0x004154A0 eax(ecx)
void* List_t_GetCurrent_004154A0(PtrList_t* self);
// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);

// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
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

// Entries in a bucket; an unused bucket has no storage at all.
static inline int32_t BucketSize(const HashBucket* bucket)
{
    return bucket->begin ? (int32_t)(bucket->end - bucket->begin) : 0;
}

static inline int32_t ConeConfigCount(const LightConeConfig_t* first, const LightConeConfig_t* last)
{
    return (int32_t)(((const uint8_t*)last - (const uint8_t*)first) / (ptrdiff_t)sizeof(LightConeConfig_t));
}

// Everything in a light cone config after its name: four words, then four floats.
static inline void CopyConeSettings(LightConeConfig_t* to, const LightConeConfig_t* from)
{
    AT(uint32_t, to, 0x8) = AT(uint32_t, from, 0x8);
    AT(uint32_t, (&AT(uint8_t, to, 0x8)), 0x4) = AT(uint32_t, (&AT(uint8_t, from, 0x8)), 0x4);
    AT(uint32_t, (&AT(uint8_t, to, 0x8)), 0x8) = AT(uint32_t, (&AT(uint8_t, from, 0x8)), 0x8);
    AT(uint32_t, (&AT(uint8_t, to, 0x8)), 0xC) = AT(uint32_t, (&AT(uint8_t, from, 0x8)), 0xC);
    AT(float, (&AT(uint8_t, to, 0x8)), 0x10) = AT(float, (&AT(uint8_t, from, 0x8)), 0x10);
    AT(float, (&AT(uint8_t, to, 0x8)), 0x14) = AT(float, (&AT(uint8_t, from, 0x8)), 0x14);
    AT(float, (&AT(uint8_t, to, 0x8)), 0x18) = AT(float, (&AT(uint8_t, from, 0x8)), 0x18);
    AT(float, (&AT(uint8_t, to, 0x8)), 0x1C) = AT(float, (&AT(uint8_t, from, 0x8)), 0x1C);
}

// Inserts data before the list's cursor.
// @fn 0x005A0CF0 void(ecx,s0)
extern "C" void ListInsertBefore_005A0CF0(PtrList_t* self, void* data)
{
    if (self->cursor == self->head) {
        PtrList_t_PushFront_00556F10(self, data);
        return;
    }
    if (self->cursor == self->tail) {
        // Original bug: with the cursor on the last node this adds after it, not before.
        cLinkedList_t_Append_007B7970(self, data);
        return;
    }
    PtrListNode_t* node = NewNode();
    node->next = self->cursor;
    node->prev = self->cursor->prev;
    node->data = data;
    self->cursor->prev->next = node;
    self->cursor->prev = node;
    self->count++;
}

// Adds data at the front and returns its node.
// @fn 0x005DF6E0 eax(ecx,s0)
extern "C" PtrListNode_t* CPtrArray_t_AddHead_005DF6E0(CPtrArray_t* self, void* data)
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

// Adds data at the end and returns its node.
// @fn 0x005DF780 eax(ecx,s0)
extern "C" PtrListNode_t* CPtrArray_t_AddTail_005DF780(CPtrArray_t* self, void* data)
{
    if (self->count == 0) {
        PtrListNode_t* node = NewNode();
        self->tail = node;
        self->head = node;
        node->data = data;
    } else {
        PtrListNode_t* oldTail = self->tail;
        PtrListNode_t* node = NewNode();
        self->tail = node;
        node->prev = oldTail;
        oldTail->next = self->tail;
        self->tail->data = data;
    }
    self->count++;
    return self->tail;
}

// Unlinks and frees a node; a cursor on it moves to the next one.
// @fn 0x005DFA30 void(ecx,s0)
extern "C" void CPtrArray_t_Remove_005DFA30(CPtrArray_t* self, PtrListNode_t* node)
{
    if (node == self->cursor) {
        self->cursor = self->cursor->next;
    }
    if (node == self->head) {
        self->head = node->next;
    }
    if (node == self->tail) {
        self->tail = node->prev;
    }
    if (node->prev) {
        node->prev->next = node->next;
    }
    if (node->next) {
        node->next->prev = node->prev;
    }
    self->count--;
    Mem_Free_00580EF0(node);
}

// Removes every node.
// @fn 0x005DFD40 void(ecx)
extern "C" void CPtrArray_t_Clear_005DFD40(CPtrArray_t* self)
{
    self->cursor = self->head;
    while (self->head) {
        CPtrArray_t_Remove_005DFA30(self, self->head);
    }
    self->count = 0;
    self->head = nullptr;
    self->tail = nullptr;
    self->cursor = nullptr;
}

// Removes the first node that holds data. The search stops at a node holding null.
// @fn 0x005F4450 void(ecx,s0)
extern "C" void PtrList_t_RemoveData_005F4450(PtrList_t* self, void* data)
{
    self->cursor = self->head;
    void* current = self->head ? self->head->data : nullptr;
    while (current) {
        if (current == data) {
            LinkedList_t_Remove_004EBA80(self, self->cursor);
            return;
        }
        if (self->cursor) {
            self->cursor = self->cursor->next;
        }
        current = List_t_GetCurrent_004154A0(self);
    }
}

// Moves the iterator to the map's first entry (bucket 16 when the map is empty).
// @fn 0x005F9030 void(ecx)
extern "C" void StringHashMap_t_First_005F9030(HashMapIterator* self)
{
    HashBucket* buckets = self->buckets;
    self->item = 0;
    self->bucket = 0;
    do {
        if (BucketSize(&buckets[self->bucket]) != 0) {
            return;
        }
        self->bucket++;
    } while (self->bucket < kHashBuckets);
}

// Destroys a hash map: frees the buckets' storage, last bucket first.
// @fn 0x005F96D0 void(ecx)
extern "C" void StringHashMap_t_Dtor_005F96D0(HashBucket* self)
{
    for (int i = kHashBuckets - 1; i >= 0; i--) {
        HashBucket* bucket = &self[i];
        if (bucket->begin) {
            Mem_Free_00580EF0(bucket->begin);
        }
        bucket->begin = nullptr;
        bucket->end = nullptr;
        bucket->capacityEnd = nullptr;
    }
}

// Hashes a pointer key (Thomas Wang's 32-bit integer hash, with signed shifts).
// @fn 0x005F9970 eax(s0)
extern "C" int32_t HashKey_005F9970(const word_t* key)
{
    uint32_t hash = (uint32_t)*key;
    hash += ~(hash << 15);
    hash ^= (uint32_t)((int32_t)hash >> 10);
    hash *= 9;
    hash ^= (uint32_t)((int32_t)hash >> 6);
    hash += ~(hash << 11);
    hash ^= (uint32_t)((int32_t)hash >> 16);
    return (int32_t)hash;
}

// @fn 0x005F9980 eax(ecx)
extern "C" int32_t vector_t_Size_005F9980(const ConeConfigVector* self)
{
    if (!self->begin) {
        return 0;
    }
    return ConeConfigCount(self->begin, self->end);
}

// std::fill
// @fn 0x005F9A00 void(s0,s1,s2)
extern "C" void FillConeConfigs_005F9A00(LightConeConfig_t* first, LightConeConfig_t* last, const LightConeConfig_t* value)
{
    for (; first != last; first++) {
        String_t_AssignString_005FDD40(&first->name, &value->name);
        CopyConeSettings(first, value);
    }
}

// std::copy; returns the end of the destination. The last three arguments are the library's
// unused type tags, here and below.
// @fn 0x005F9A60 eax(s0,s1,s2,s3,s4:b,s5:b)
extern "C" LightConeConfig_t* CopyConeConfigs_005F9A60(LightConeConfig_t* first, LightConeConfig_t* last,
    LightConeConfig_t* dest, LightConeConfig_t* /*destTag*/, uint8_t /*tag*/, uint8_t /*tag*/)
{
    for (; first != last; first++, dest++) {
        String_t_AssignString_005FDD40(&dest->name, &first->name);
        CopyConeSettings(dest, first);
    }
    return dest;
}

// std::copy_backward; destEnd is the end of the destination, the result its start.
// @fn 0x005F9AD0 eax(s0,s1,s2,s3,s4:b,s5:b)
extern "C" LightConeConfig_t* CopyBackwardConeConfigs_005F9AD0(LightConeConfig_t* first, LightConeConfig_t* last,
    LightConeConfig_t* destEnd, LightConeConfig_t* /*destTag*/, uint8_t /*tag*/, uint8_t /*tag*/)
{
    while (last != first) {
        last--;
        destEnd--;
        String_t_AssignString_005FDD40(&destEnd->name, &last->name);
        CopyConeSettings(destEnd, last);
    }
    return destEnd;
}

// Moves the iterator to the next entry; false when there is none left.
// @fn 0x005F9D40 al(ecx)
extern "C" bool StringHashMap_t_Next_005F9D40(HashMapIterator* self)
{
    HashBucket* buckets = self->buckets;
    if (self->item < BucketSize(&buckets[self->bucket]) - 1) {
        self->item++;
        return true;
    }
    self->bucket++;
    self->item = 0;
    while (self->bucket < kHashBuckets) {
        if (BucketSize(&buckets[self->bucket]) != 0) {
            return true;
        }
        self->bucket++;
    }
    return false;
}

// Copy-constructs a config in place.
// @fn 0x005F9DC0 void(s0,s1)
extern "C" void CopyConstructConeConfig_005F9DC0(LightConeConfig_t* dest, const LightConeConfig_t* source)
{
    if (dest) {
        String_t_String_t_005FDE20(&dest->name, &source->name);
        CopyConeSettings(dest, source);
    }
}

// @fn 0x005F9E10 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" LightConeConfig_t* CopyBackwardConeConfigsWrapper_005F9E10(LightConeConfig_t* first, LightConeConfig_t* last,
    LightConeConfig_t* destEnd, LightConeConfig_t* /*destTag*/, LightConeConfig_t* /*destTag*/, uint8_t /*tag*/)
{
    CopyBackwardConeConfigs_005F9AD0(first, last, destEnd, destEnd, 0, 0);
    return destEnd - ConeConfigCount(first, last);
}

// @fn 0x005FB780 eax(s0,s1,s2)
extern "C" LightConeConfig_t* CopyConeConfigsWrapper_005FB780(LightConeConfig_t* first, LightConeConfig_t* last,
    LightConeConfig_t* dest)
{
    CopyConeConfigs_005F9A60(first, last, dest, dest, 0, 0);
    return dest + ConeConfigCount(first, last);
}

// Copy-constructs a range in raw memory and returns the end of the destination. The original
// also destroys the finished copies if a constructor throws; that handler is left out.
// @fn 0x005FB7E0 eax(s0,s1,s2,s3,s4,s5:b)
extern "C" LightConeConfig_t* UninitializedCopyConeConfigs_005FB7E0(LightConeConfig_t* first, LightConeConfig_t* last,
    LightConeConfig_t* dest, void* /*allocator*/, LightConeConfig_t* /*destTag*/, uint8_t /*tag*/)
{
    for (; first != last; first++, dest++) {
        CopyConstructConeConfig_005F9DC0(dest, first);
    }
    return dest;
}

// Moves a range towards the end of the vector (it destroys nothing, whatever its old name said).
// @fn 0x005FB880 eax(s0,s1,s2)
extern "C" LightConeConfig_t* MoveBackwardConeConfigs_005FB880(LightConeConfig_t* first, LightConeConfig_t* last,
    LightConeConfig_t* destEnd)
{
    return CopyBackwardConeConfigsWrapper_005F9E10(first, last, destEnd, destEnd, destEnd, 0);
}

// Copy-constructs count copies of value in raw memory (exceptions: as in UninitializedCopy).
// @fn 0x005FB8B0 void(s0,s1,s2,s3,s4,s5:b)
extern "C" void UninitializedFillConeConfigs_005FB8B0(LightConeConfig_t* dest, uint32_t count,
    const LightConeConfig_t* value, void* /*allocator*/, const LightConeConfig_t* /*valueTag*/, uint8_t /*tag*/)
{
    for (; count > 0; count--, dest++) {
        CopyConstructConeConfig_005F9DC0(dest, value);
    }
}

// Finds the entry with this key, or null. The checks are the library's iterator checks.
// @fn 0x005FB950 eax(ecx,s0)
extern "C" HashEntry* PtrHashMap_t_Find_005FB950(HashBucket* self, const word_t* key)
{
    int32_t hash = HashKey_005F9970(key);
    uint32_t magnitude = hash < 0 ? 0u - (uint32_t)hash : (uint32_t)hash;
    HashBucket* bucket = &self[magnitude % kHashBuckets];

    HashEntry* entry = bucket->begin;
    if (entry > bucket->end) {
        _invalid_parameter_noinfo_00618954();
    }
    HashEntry* end = bucket->end;
    if (bucket->begin > end) {
        _invalid_parameter_noinfo_00618954();
    }
    for (; entry != end; entry++) {
        if (entry >= bucket->end) {
            _invalid_parameter_noinfo_00618954();
        }
        if (entry->key == *key) {
            if (entry >= bucket->end) {
                _invalid_parameter_noinfo_00618954();
            }
            return entry;
        }
        if (entry >= bucket->end) {
            _invalid_parameter_noinfo_00618954();
        }
    }
    return nullptr;
}

// Constructs count copies of value at dest and returns the end of them.
// @fn 0x005FBA40 eax(ecx,s0,s1,s2)
extern "C" LightConeConfig_t* vector_t_FillNewConeConfigs_005FBA40(ConeConfigVector* self, LightConeConfig_t* dest,
    uint32_t count, const LightConeConfig_t* value)
{
    UninitializedFillConeConfigs_005FB8B0(dest, count, value, self, value, 0);
    return dest + count;
}

// Destroys a range; only the name owns anything.
// @fn 0x005FBA80 void(s0,s1)
extern "C" void DestroyConeConfigRange_005FBA80(LightConeConfig_t* first, LightConeConfig_t* last)
{
    for (; first != last; first++) {
        String_t_Dtor_005FDB40(&first->name);
    }
}

// Constructs copies of a range at dest and returns the end of them.
// @fn 0x005FBAB0 eax(ecx,s0,s1,s2)
extern "C" LightConeConfig_t* vector_t_CopyNewConeConfigs_005FBAB0(ConeConfigVector* self, LightConeConfig_t* first,
    LightConeConfig_t* last, LightConeConfig_t* dest)
{
    return UninitializedCopyConeConfigs_005FB7E0(first, last, dest, self, dest, 0);
}

// Erases [first, last) and returns an iterator to what follows, through result.
// @fn 0x005FBAE0 eax(ecx,s0,s1:2,s3:2)
extern "C" ConeConfigIterator* vector_t_EraseConeConfigs_005FBAE0(ConeConfigVector* self, ConeConfigIterator* result,
    ConeConfigIterator first, ConeConfigIterator last)
{
    if (!first.container || first.container != last.container) {
        _invalid_parameter_noinfo_00618954();
    }
    if (first.position != last.position) {
        LightConeConfig_t* newEnd = CopyConeConfigsWrapper_005FB780(last.position, self->end, first.position);
        LightConeConfig_t* oldEnd = self->end;
        for (LightConeConfig_t* config = newEnd; config != oldEnd; config++) {
            String_t_Dtor_005FDB40(&config->name);
        }
        self->end = newEnd;
    }
    result->container = first.container;
    result->position = first.position;
    return result;
}

// Removes every node.
// @fn 0x00605A80 void(ecx)
extern "C" void PtrList_t_Clear_00605A80(PtrList_t* self)
{
    self->cursor = self->head;
    while (self->head) {
        LinkedList_t_Remove_004EBA80(self, self->head);
    }
    self->count = 0;
    self->head = nullptr;
    self->tail = nullptr;
    self->cursor = nullptr;
}

// Frees the entity lists of the lookup grid at exit, last cell first.
// @fn 0x00635CE0 void()
extern "C" void StaticDtorEntityGridBuckets_00635CE0()
{
    for (int i = 1023; i >= 0; i--) {
        RawVector* entities = &g_EntityGrid_00706520[i].entities;
        if (entities->begin) {
            Mem_Free_00580EF0(entities->begin);
        }
        entities->begin = nullptr;
        entities->end = nullptr;
        entities->capacityEnd = nullptr;
    }
}
