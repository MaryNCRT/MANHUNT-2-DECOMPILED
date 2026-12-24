// Library code the compiler put into the game: the partition step of std::sort (MSVC 2005) for
// 12-byte entries with a float key, sorted from the largest key to the smallest.
#include "mh2/types.h"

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

extern "C" {
// @abi 0x005B9D60 void(s0,s1,s2,s3)
void MedianDesc_005B9D60(SortEntry* first, SortEntry* middle, SortEntry* last, word_t compare);
}

static inline bool GoesBefore(const SortEntry* a, const SortEntry* b)
{
    return a->key > b->key;
}

static inline void SwapEntries(SortEntry* a, SortEntry* b)
{
    SortEntry saved = *a;
    *a = *b;
    *b = saved;
}

// Splits [first, last) around a median pivot: larger keys end up in front of the returned range,
// equal ones inside it, smaller ones behind it. Returns `result`.
// The original has both forward scans unrolled four times. `compare` is only passed on.
// @fn 0x005BA420 eax(s0,s1,s2,s3)
extern "C" SortRange* UnguardedPartitionDesc_005BA420(SortRange* result, SortEntry* first, SortEntry* last,
                                                      word_t compare)
{
    SortEntry* equalFirst = first + (last - first) / 2;
    MedianDesc_005B9D60(first, equalFirst, last - 1, compare);
    SortEntry* equalLast = equalFirst + 1;

    // Grow the range over neighbours that already equal the pivot.
    while (first < equalFirst && !GoesBefore(equalFirst - 1, equalFirst) && !GoesBefore(equalFirst, equalFirst - 1))
        --equalFirst;
    while (equalLast < last && !GoesBefore(equalLast, equalFirst) && !GoesBefore(equalFirst, equalLast))
        ++equalLast;

    SortEntry* right = equalLast;  // everything between the range and here belongs behind the pivot
    SortEntry* left = equalFirst;  // everything between here and the range belongs in front of it

    for (;;) {
        // Find an entry on the right that belongs in front.
        for (; right < last; ++right) {
            if (GoesBefore(equalFirst, right))
                continue;
            if (GoesBefore(right, equalFirst))
                break;
            SwapEntries(equalLast, right);
            ++equalLast;
        }

        // Find an entry on the left (just before `left`) that belongs behind.
        for (; first < left; --left) {
            if (GoesBefore(left - 1, equalFirst))
                continue;
            if (GoesBefore(equalFirst, left - 1))
                break;
            --equalFirst;
            SwapEntries(equalFirst, left - 1);
        }

        if (left == first) {
            if (right == last) {
                result->first = equalFirst;
                result->last = equalLast;
                return result;
            }
            // Only the right side has a misplaced entry: move the range up by one.
            if (equalLast != right)
                SwapEntries(equalFirst, equalLast);
            ++equalLast;
            SwapEntries(equalFirst, right);
            ++equalFirst;
            ++right;
        } else {
            --left;
            if (right == last) {
                // Only the left side has one: move the range down by one.
                --equalFirst;
                if (left != equalFirst)
                    SwapEntries(left, equalFirst);
                --equalLast;
                SwapEntries(equalFirst, equalLast);
            } else {
                SwapEntries(right, left);
                ++right;
            }
        }
    }
}
