// The partition step of the std::sort of key frames (by time), as the MSVC 2005 library has it.
#include "mh2/types.h"
#include "mh2/classes/KeyFrame_t.h"

// std::pair of two iterators: the keys [first, last) are equal to the pivot.
struct KeyFrameRange {
    KeyFrame_t* first;
    KeyFrame_t* last;
};

// Puts a median of [first, last] into middle; last is the last key itself, not the end.
// @abi 0x00553F00 void(s0,s1,s2,s3:b)
extern "C" void sort_KeyFrame_t_median_00553F00(KeyFrame_t* first, KeyFrame_t* middle, KeyFrame_t* last,
    uint8_t predicate);

// The predicate of the sort, inlined in the original.
static bool IsEarlier(const KeyFrame_t& a, const KeyFrame_t& b)
{
    return a.time < b.time;
}

static void SwapKeys(KeyFrame_t* a, KeyFrame_t* b)
{
    KeyFrame_t old = *a;
    *a = *b;
    *b = old;
}

// Splits [first, last) into earlier keys, keys equal to a pivot and later keys. Returns the range
// of the equal ones through result.
// @fn 0x00553FC0 eax(s0,s1,s2,s3:b)
extern "C" KeyFrameRange* sort_KeyFrame_t_partition_00553FC0(KeyFrameRange* result, KeyFrame_t* first,
    KeyFrame_t* last, uint8_t predicate)
{
    KeyFrame_t* middle = first + (last - first) / 2;
    sort_KeyFrame_t_median_00553F00(first, middle, last - 1, predicate);

    // [equalFirst, equalLast) holds the keys known to equal the pivot; widen it both ways.
    KeyFrame_t* equalFirst = middle;
    KeyFrame_t* equalLast = middle + 1;
    while (first < equalFirst && !IsEarlier(equalFirst[-1], *equalFirst) && !IsEarlier(*equalFirst, equalFirst[-1])) {
        --equalFirst;
    }
    while (equalLast < last && !IsEarlier(*equalLast, *equalFirst) && !IsEarlier(*equalFirst, *equalLast)) {
        ++equalLast;
    }

    // [equalLast, upper) is later than the pivot, [lower, equalFirst) is earlier.
    KeyFrame_t* upper = equalLast;
    KeyFrame_t* lower = equalFirst;
    for (;;) {
        // Go up to a key that belongs below, collecting equal ones.
        for (; upper < last; ++upper) {
            if (IsEarlier(*equalFirst, *upper)) {
                continue;
            }
            if (IsEarlier(*upper, *equalFirst)) {
                break;
            }
            SwapKeys(equalLast, upper);
            ++equalLast;
        }

        // Go down to a key that belongs above, collecting equal ones.
        for (; first < lower; --lower) {
            if (IsEarlier(lower[-1], *equalFirst)) {
                continue;
            }
            if (IsEarlier(*equalFirst, lower[-1])) {
                break;
            }
            --equalFirst;
            SwapKeys(equalFirst, lower - 1);
        }

        if (lower == first && upper == last) {
            result->first = equalFirst;
            result->last = equalLast;
            return result;
        }

        if (lower == first) {
            // No room below: move the equal range up by one.
            if (equalLast != upper) {
                SwapKeys(equalFirst, equalLast);
            }
            ++equalLast;
            SwapKeys(equalFirst, upper);
            ++equalFirst;
            ++upper;
        } else if (upper == last) {
            // No room above: move the equal range down by one.
            --lower;
            --equalFirst;
            if (lower != equalFirst) {
                SwapKeys(lower, equalFirst);
            }
            --equalLast;
            SwapKeys(equalFirst, equalLast);
        } else {
            --lower;
            SwapKeys(upper, lower);
            ++upper;
        }
    }
}
