// Portal visibility of a world that is split into areas: finds the area the camera is in, which
// areas can be seen from it, and the view through each portal that leads out of it.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/VisiblePortal_t.h"
#include "mh2/classes/WorldAreaNode_t.h"
#include "mh2/classes/WorldSector_t.h"
#include "mh2/classes/World_t.h"

// ---- Types ------------------------------------------------------------------------------------

// The opening between an area and one of its visible areas: a rectangle, corners in order around it.
// If the first two corners are equal the area is always visible.
struct AreaPortal {
    Vec4 corners[4];
};
MH2_SIZE(AreaPortal, 0x40);

enum { kNodeTypeArea = 0x29A };  // a world whose root node has this type is split into areas
enum { kMaxAreas = 32 };
enum { kMaxPortals = 16 };
enum { kPortalUnused = 33 };  // area number of a portal that is not to be tested

static const float kEpsilon = 1e-5f;
static const float kProbeDepth = 10.0f;       // how far below the camera to look for a portal or the floor
static const float kPortalViewDistance = 250.0f;

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
extern Camera_t* g_Camera_00789488;
extern const Vec4 g_AxisY_006B3228;
extern ViewFrustum_t g_ViewFrustum_0077D6B0;
extern uint32_t g_VisibleAreaMasks_0078B220[kMaxAreas];  // per area, one bit for every area seen from it
extern int32_t g_CameraArea_0078B2A8;                    // area the camera is in, 0 if none
extern uint16_t g_NumVisiblePortals_0078B2AC;
extern VisiblePortal_t g_VisiblePortals_0078C740[kMaxPortals];

// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(Vec4* out, const Vec4* v);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* v, float scale);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const Vec4* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x0057DE70 al(s0,s1,s2)
bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);

// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);

// One bit for every area whose box contains the position.
// @abi 0x005C3C90 eax(s0)
word_t GetSectorMaskAt_005C3C90(const Vec4* position);
// @abi 0x005CC630 void(ecx)
void World_t_BuildVisibilityMasks_005CC630(World_t* self);

// Tests a box given by half extents, centre and orientation against the frustum's four planes, starting
// with plane *firstPlane. Returns 0 and stores the plane if the box is outside one of them.
// @abi 0x0041CAB1 eax(ecx,s0,s1,s2,s3)
int32_t ViewFrustum_t_DrawPlaneQuad_0041CAB1(ViewFrustum_t* self, const Vec4* halfExtents, const Vec4* centre,
    const Matrix* matrix, int32_t* firstPlane);
// @abi 0x00433756 void(ecx,s0,s1,s2)
void ViewFrustum_t_Set_00433756(ViewFrustum_t* self, float fovX, float fovY, float distance);
// @abi 0x004D3740 void(ecx)
void ViewFrustum_t_UpdatePlanes_004D3740(ViewFrustum_t* self);
// @abi 0x004D32C0 void(ecx)
void ViewFrustum_t_SetPlanePointers_004D32C0(ViewFrustum_t* self);
}

// ---- Helpers ----------------------------------------------------------------------------------

// The first area of a world that is split into areas, otherwise null.
static WorldAreaNode_t* FirstArea(const World_t* world)
{
    WorldAreaNode_t* root = (WorldAreaNode_t*)world->rootNode;
    return root->type == kNodeTypeArea ? root : nullptr;
}

// The area's portals, one for each entry of visibleAreas.
static const AreaPortal* PortalsOf(const WorldAreaNode_t* area)
{
    return AT(const AreaPortal*, area, 0x14);
}

// Bit of an area in the visibility masks.
static uint32_t AreaBit(uint32_t areaId)
{
    return 1u << (areaId & 31);
}

static Vec4* RowOf(Matrix* matrix, int32_t row)
{
    return (Vec4*)matrix->m[row];
}

static Vec4 Sum(const Vec4* a, const Vec4* b)
{
    Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&result, a, b);
    return result;
}

static Vec4 Difference(const Vec4* a, const Vec4* b)
{
    Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&result, a, b);
    return result;
}

static Vec4 Scaled(const Vec4* v, float scale)
{
    Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&result, v, scale);
    return result;
}

static Vec4 Cross(const Vec4* a, const Vec4* b)
{
    Vec4 result = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&result, a, b);
    return result;
}

static bool IsNearlyZero(float value)
{
    return (float)fabs(value) <= kEpsilon;
}

// Makes the vector one unit long, unless it is nearly zero.
static void Normalise(Vec4* v)
{
    if (IsNearlyZero(v->x) && IsNearlyZero(v->y) && IsNearlyZero(v->z)) {
        return;
    }
    float scale = (float)(1.0 / Vec3_Length_0060DA40(v));
    Vec3_Scale_0060D860(v, v, scale);
}

// Where the offset lies along the edge: 0 at its start, 1 at its end.
static float FractionAlong(const Vec4* offset, const Vec4* edge)
{
    float dot = Vec3_Dot_0060D8E0(offset, edge);
    return (float)((double)dot / Vec3_LengthSquared_0060DA30(edge));
}

static bool IsInsideEdge(float fraction)
{
    return fraction > 0.0f && fraction < 1.0f;
}

static float ClampToEdge(float fraction)
{
    if (fraction < 0.0f) {
        return 0.0f;
    }
    return fraction > 1.0f ? 1.0f : fraction;
}

// Angle in degrees between two unit vectors.
static float AngleBetween(const Vec4* a, const Vec4* b)
{
    float cosine = Vec3_Dot_0060D8E0(a, b);
    return (float)((double)ACos_004226E0(cosine) * 180.0 / 3.1415927410125732);
}

// Does the line from start to end go through the portal, against the direction of its normal?
static bool LineCrossesPortal(const AreaPortal* portal, const Vec4* start, const Vec4* end)
{
    const Vec4* corners = portal->corners;
    Vec4 origin = corners[0];
    Vec4 edgeA = Difference(&corners[1], &corners[0]);
    Vec4 edgeB = Difference(&corners[3], &corners[0]);
    Vec4 normal = Cross(&edgeA, &edgeB);
    Normalise(&normal);

    float planeDistance = Vec3_Dot_0060D8E0(&normal, &origin);
    float startDistance = Vec3_Dot_0060D8E0(&normal, start);
    float endDistance = Vec3_Dot_0060D8E0(&normal, end);
    if (!(planeDistance <= startDistance && endDistance < planeDistance)) {
        return false;
    }

    float fraction = (float)(((double)planeDistance - startDistance) / ((double)endDistance - startDistance));
    Vec4 direction = Difference(end, start);
    Vec4 step = Scaled(&direction, fraction);
    Vec4 crossing = Sum(start, &step);
    crossing = Difference(&crossing, &origin);
    float alongB = FractionAlong(&crossing, &edgeB);
    float alongA = FractionAlong(&crossing, &edgeA);
    return IsInsideEdge(alongB) && IsInsideEdge(alongA);
}

// Is any part of the portal in the camera's view? Tests the box around it.
// The original passes the full size of the box where half of it is expected, so the test is generous.
static bool IsPortalInView(const AreaPortal* portal, const Vec4* centre)
{
    const float kHuge = 3.4028234663852886e+38f;
    Vec3 boxMin = {kHuge, kHuge, kHuge};
    Vec3 boxMax = {-kHuge, -kHuge, -kHuge};
    for (int32_t i = 0; i < 4; i++) {
        const Vec4* corner = &portal->corners[i];
        boxMin.x = boxMin.x > corner->x ? corner->x : boxMin.x;
        boxMin.y = boxMin.y > corner->y ? corner->y : boxMin.y;
        boxMin.z = boxMin.z > corner->z ? corner->z : boxMin.z;
        boxMax.x = boxMax.x < corner->x ? corner->x : boxMax.x;
        boxMax.y = boxMax.y < corner->y ? corner->y : boxMax.y;
        boxMax.z = boxMax.z < corner->z ? corner->z : boxMax.z;
    }
    Vec4 size = {boxMax.x - boxMin.x, boxMax.y - boxMin.y, boxMax.z - boxMin.z, 0.0f};

    Matrix identity = {};
    identity.m[3][3] = 1.0f;
    Matrix_SetIdentity_0057E390(&identity);
    int32_t firstPlane = 0;
    return ViewFrustum_t_DrawPlaneQuad_0041CAB1(&g_ViewFrustum_0077D6B0, &size, centre, &identity, &firstPlane) != 0;
}

// ---- Visibility -------------------------------------------------------------------------------

// Finds the area the camera is in: first by the portals just below the camera, in the areas whose box it
// is in, then by the floor. With more than one match the last area wins. False if there is no floor either.
static bool FindCameraArea(World_t* world, const Vec4* cameraPosition)
{
    Vec4 down = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&down, &g_AxisY_006B3228);
    Vec4 drop = Scaled(&down, kProbeDepth);
    Vec4 below = Sum(cameraPosition, &drop);
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, cameraPosition, &below);

    bool found = false;
    uint32_t areaMask = (uint32_t)GetSectorMaskAt_005C3C90(cameraPosition);
    for (WorldAreaNode_t* area = FirstArea(world); area; area = area->next) {
        uint32_t areaId = area->areaId;
        if (!(areaMask & AreaBit(areaId))) {
            continue;
        }
        const AreaPortal* portals = PortalsOf(area);
        uint32_t numPortals = area->numVisibleAreas;
        for (uint32_t i = 0; i < numPortals; i++) {
            const Vec4* corners = portals[i].corners;
            if (Vec4NearlyEqual_0057DE70(&corners[0], &corners[1], kEpsilon)) {
                continue;
            }
            if (LineCrossesPortal(&portals[i], cameraPosition, &below)) {
                found = true;
                g_CameraArea_0078B2A8 = areaId;
                break;
            }
        }
    }
    if (found) {
        return true;
    }

    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float distance = line.Length;
    AT(bool, &result, 0x4C) = true;
    if (!ColLine_t_FindWorldHit_004D5BC0(&line, &result, &distance)) {
        return false;
    }
    g_CameraArea_0078B2A8 = AT(uint16_t, result.worldSector, 0x4C);
    return true;
}

// Adds the view from the camera through a portal to the list of visible portals. edgeA and edgeB are the
// portal's sides, alongA and alongB the place on them that is nearest to the camera.
// Returns false if the portal looks too narrow from the camera to be seen through.
static bool AddVisiblePortal(int32_t fromArea, int32_t toArea, const Vec4* cameraPosition, const Vec4* origin,
    const Vec4* edgeA, const Vec4* edgeB, float alongA, float alongB)
{
    // Directions from the camera to the four sides of the portal, straight across from the camera.
    Vec4 toSides[4] = {};
    Vec4 offset = Scaled(edgeA, alongA);
    toSides[0] = Sum(origin, &offset);
    toSides[1] = Sum(&toSides[0], edgeB);
    offset = Scaled(edgeB, alongB);
    toSides[2] = Sum(origin, &offset);
    toSides[3] = Sum(&toSides[2], edgeA);
    for (int32_t i = 0; i < 4; i++) {
        toSides[i] = Difference(&toSides[i], cameraPosition);
        Normalise(&toSides[i]);
    }

    float angleB = AngleBetween(&toSides[0], &toSides[1]);
    float angleA = AngleBetween(&toSides[2], &toSides[3]);
    if (!(angleB > 0.1f && angleA > 0.1f)) {
        return false;
    }

    Vec4 sum = Sum(&toSides[0], &toSides[1]);
    sum = Sum(&sum, &toSides[2]);
    sum = Sum(&sum, &toSides[3]);
    Vec4 forward = Scaled(&sum, 0.25f);
    Normalise(&forward);

    VisiblePortal_t* portal = &g_VisiblePortals_0078C740[g_NumVisiblePortals_0078B2AC];
    Matrix* matrix = &AT(Matrix, portal, 0x8);
    Matrix_SetIdentity_0057E390(matrix);
    *RowOf(matrix, 3) = *cameraPosition;
    *RowOf(matrix, 2) = forward;
    *RowOf(matrix, 0) = Cross(&forward, edgeA);
    Normalise(RowOf(matrix, 0));
    *RowOf(matrix, 1) = Cross(&forward, RowOf(matrix, 0));
    Normalise(RowOf(matrix, 1));

    ViewFrustum_t* frustum = &AT(ViewFrustum_t, portal, 0x48);
    portal->fromArea = fromArea;
    portal->toArea = toArea;
    frustum->matrix = matrix;
    ViewFrustum_t_Set_00433756(frustum, angleB, angleA, kPortalViewDistance);
    ViewFrustum_t_UpdatePlanes_004D3740(frustum);
    ViewFrustum_t_SetPlanePointers_004D32C0(frustum);
    g_NumVisiblePortals_0078B2AC++;
    return true;
}

// Works out for this frame which area the camera is in, which areas it can see from there, and the views
// through the portals to them. Does nothing for a world without areas. If the camera's area is not known
// every area sees what its file list says. Once all 16 portals are used the original stops at once and
// leaves the visibility masks as they were.
// @fn 0x005CD3E0 void(ecx)
extern "C" void World_t_UpdatePortalVisibility_005CD3E0(World_t* self)
{
    if (!FirstArea(self)) {
        return;
    }
    g_NumVisiblePortals_0078B2AC = 0;

    Frame_t* cameraFrame = (Frame_t*)g_Camera_00789488->frame;
    if (cameraFrame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(cameraFrame);
    }
    const float* position = cameraFrame->world.m[3];
    Vec4 cameraPosition = {position[0], position[1], position[2], 0.0f};
    cameraFrame = (Frame_t*)g_Camera_00789488->frame;
    if (cameraFrame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(cameraFrame);
    }

    if (!FindCameraArea(self, &cameraPosition)) {
        g_CameraArea_0078B2A8 = 0;
        World_t_BuildVisibilityMasks_005CC630(self);
        return;
    }

    uint32_t visibleMask = AreaBit(g_CameraArea_0078B2A8);
    uint32_t openMask = 0;  // areas that are visible as a whole, not only through a portal
    for (WorldAreaNode_t* area = FirstArea(self); area; area = area->next) {
        int32_t areaId = area->areaId;
        if (areaId != g_CameraArea_0078B2A8) {
            continue;
        }
        const uint8_t* visibleAreas = area->visibleAreas;
        const AreaPortal* portals = PortalsOf(area);
        uint32_t numPortals = area->numVisibleAreas;
        for (uint32_t i = 0; i < numPortals; i++) {
            int32_t toArea = visibleAreas[i];
            uint32_t toAreaBit = AreaBit(toArea);
            const Vec4* corners = portals[i].corners;
            if (Vec4NearlyEqual_0057DE70(&corners[0], &corners[1], kEpsilon)) {
                visibleMask |= toAreaBit;
                openMask |= toAreaBit;
                continue;
            }

            Vec4 origin = corners[0];
            Vec4 edgeA = Difference(&corners[1], &corners[0]);
            Vec4 edgeB = Difference(&corners[3], &corners[0]);
            Vec4 diagonal = Sum(&corners[0], &corners[2]);
            Vec4 centre = Scaled(&diagonal, 0.5f);
            Vec4 centreToCamera = Difference(&cameraPosition, &centre);
            Vec4 normal = Cross(&edgeA, &edgeB);
            float length = Vec3_Length_0060DA40(&normal);
            float scale = length == 0.0f ? 0.0f : (float)(1.0 / length);
            Vec3_Scale_0060D860(&normal, &normal, scale);
            float cameraDistance = Vec3_Dot_0060D8E0(&centreToCamera, &normal);
            if (openMask & toAreaBit) {
                continue;
            }

            Vec4 originToCamera = Difference(&cameraPosition, &origin);
            float alongB = FractionAlong(&originToCamera, &edgeB);
            float alongA = FractionAlong(&originToCamera, &edgeA);
            if (IsInsideEdge(alongB) && IsInsideEdge(alongA) && cameraDistance < 0.1f) {
                // The camera is in the opening, or straight behind it.
                visibleMask |= toAreaBit;
                openMask |= toAreaBit;
                continue;
            }
            if (!(cameraDistance > 0.0f) || !IsPortalInView(&portals[i], &centre)) {
                continue;
            }

            if (!AddVisiblePortal(areaId, toArea, &cameraPosition, &origin, &edgeA, &edgeB, ClampToEdge(alongA),
                    ClampToEdge(alongB))) {
                continue;
            }
            visibleMask |= toAreaBit;
            if (g_NumVisiblePortals_0078B2AC >= kMaxPortals) {
                return;
            }
        }
    }

    // An area that is visible as a whole needs no test against its other portals.
    int32_t numVisiblePortals = g_NumVisiblePortals_0078B2AC;
    for (int32_t i = 0; i < numVisiblePortals; i++) {
        VisiblePortal_t* portal = &g_VisiblePortals_0078C740[i];
        if (openMask & AreaBit(portal->toArea)) {
            portal->fromArea = kPortalUnused;
            portal->toArea = kPortalUnused;
        }
    }

    for (int32_t i = 0; i < kMaxAreas; i++) {
        g_VisibleAreaMasks_0078B220[i] = 0;
    }
    g_VisibleAreaMasks_0078B220[g_CameraArea_0078B2A8] = visibleMask;
}
