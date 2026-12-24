// AI helper: snapping a position to the navigation graph.
#include "mh2/math.h"

// Returns the graph node closest to a position, or null when no graph is loaded.
// The node starts with its position.
// @abi 0x00419B70 eax(s0)
extern "C" Vec4* Graph_FindNearestNode_00419B70(const Vec4* position);

// Writes the position of the navigation node nearest to `position` into `result`,
// or `position` itself when there is no node. Returns `result`.
// @fn 0x005867C0 eax(s0,s1)
extern "C" Vec4* GetNearestNodePosition_005867C0(Vec4* result, const Vec4* position)
{
    const Vec4* source = Graph_FindNearestNode_00419B70(position);
    if (source == nullptr)
        source = position;

    // One component at a time, as the original does.
    result->x = source->x;
    result->y = source->y;
    result->z = source->z;
    result->w = source->w;
    return result;
}
