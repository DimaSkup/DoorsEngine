/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: intersection_tests.h
    Desc:     implementation for a lot of intersection tests

              This code I mainly rewrote from sources to the amazing book
              "Real Time 3D Terrain Engines Using C++ and DirectX"
              by Greg Snook

    Created:  17.09.2025 by DimaSkup
\**********************************************************************************/
#pragma once

#include "rect3d.h"
#include "sphere.h"
#include "plane3d.h"
#include "plane3d_functions.h"


enum ePlaneClassifications
{
    PLANE_FRONT = 0,
    PLANE_BACK,
    PLANE_INTERSECT
};

enum eRayIntersectType
{
    RAY_NO_INTERSECT          = 0,
    RAY_INTERSECT_IN_SEGMENT  = 1,   // we have intersection in range [0,1] for param line
    RAY_INTERSECT_OUT_SEGMENT = 2,
    RAY_INTERSECT_EVERYWHERE  = 3,   // ray lay completely in plane
};

//---------------------------------------------------------

bool IntersectRect3d(const Rect3d& a, const Rect3d& b, Rect3d& result);
bool IntersectRect3d(const Rect3d& a, const Rect3d& b);

int  PlaneClassify(const Sphere& sphere, const Plane3d& plane);
int  PlaneClassify(const Rect3d& rect, const Plane3d& plane);
 
bool IntersectSphereSphere(const Sphere& a, const Sphere& b);
bool IntersectRectSphere(const Rect3d& r, const Sphere& sph);


float ComputePointInPlane(const Vec3& p, const Plane3d& pl);

bool IntersectRaySphere(const Sphere& sph, const Vec3& rayOrig, const Vec3& rayDir, float& t);

eRayIntersectType IntersectRayPlane(const Vec3& p0,
                                    const Vec3& v,
                                    const Plane3d& pl,
                                    float& t,
                                    Vec3& pi);
