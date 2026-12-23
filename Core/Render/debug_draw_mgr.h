/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: debug_draw_mgr.h
    Desc:     the debug drawing API

    Created:  06.10.2025  by DimaSkup
\**********************************************************************************/
#pragma once

#include <types.h>
#include <enum_dbg_shapes.h>
#include <math/vec3.h>
#include <cvector.h>


namespace Core
{

//---------------------------------------------------------
// class: DbgDrawMgr
//---------------------------------------------------------
class DbgDrawMgr
{
public:

    //---------------------------------------------------------
    // definitions of primitives which are used to construct debug shapes
    //---------------------------------------------------------
    struct Line2D
    {
        Vec2   from      = {0,0};            // already screen coords
        Vec2   to        = {0,0};            // already screen coords
        uint32 color     = 0;
        float  width     = 0;
        float  dotLength = 0;                // if gapLength is zero, then dotLength can have any non-zero value, since it is needed only for dotted lines
        float  gapLength = 0;               // set non-zero length of the gap to make dotted line
    };

    struct Line3D
    {
        Vec3   from     = {0,0,0};          // position in world
        Vec3   to       = {0,0,0};          // position in world
        uint32 color    = 0;
    };

    struct BoxGeom
    {
        Vec3 verts[NUM_DBG_AABB_VERTICES];
    };

    struct SphereGeom
    {
        Vec3 verts[NUM_DBG_SPHERE_VERTICES];
    };

    struct SphereInstance
    {
        Vec3 center;
        float radius;
        uint32 color;
    };

    struct BoxInstance
    {
        Vec3 minPoint;
        Vec3 maxPoint;
        Vec3 rotation;
        uint32 color;
    };

    //-----------------------------------------------------

    struct DrawData
    {
        Line2D lines2d[MAX_DBG_LINES_2D];
        Line3D lines3d[MAX_DBG_LINES_3D];
        Line3D frustum[NUM_DBG_LINES_IN_FRUSTUM];

        cvector<BoxInstance>    boxInstances;
        cvector<SphereInstance> sphereInstances;

        uint8 numLines2d;
        uint8 lineIdx3d;

        // a BITMASK which defines what particular kinds of
        // debug geometry we want to render
        uint16 renderDbgShapesMask;
    };

public:
    DbgDrawMgr();

    void Init();
    void Render();
    void Reset();

    bool IsRenderableType   (const eDbgShape type) const;
    void SwitchRenderingType(const eDbgShape type, const bool bEnableRendering);

    const Line2D* GetLines2d()      const;
    const Line3D* GetLines3d()      const;
    const Line3D* GetFrustumLines() const;

    uint8 GetNumLines2d() const;

    const cvector<BoxInstance>& GetBoxInstances() const;
    const cvector<SphereInstance>& GetSphereInstances() const;

    // add a 2D line for rendering
    void AddLine2d(const Vec2& from,
                   const Vec2& to,
                   const Vec3& color,
                   const float width,
                   const float dotLength,
                   const float gapLength);

    // add a line segment to the debug drawing queue
    void AddLine3d(const Vec3& from, const Vec3& to, const Vec3& color);

    // add a wireframe sphere to the debug drawing queue
    void AddSphere(const Vec3& center, float radius, const Vec3& color);

    // add an axis-aligned bounding box to the debug drawing queue
    void AddAABB(const Vec3& minPoint,
                 const Vec3& maxPoint,
                 const Vec3& color);

    // add a view frustum to the debug drawing queue
    void AddFrustum(const Vec3& nearTopLeft,
                    const Vec3& nearBottomLeft,
                    const Vec3& nearTopRight,
                    const Vec3& nearBottomRight,
                    const Vec3& farTopLeft,
                    const Vec3& farBottomLeft,
                    const Vec3& farTopRight,
                    const Vec3& farBottomRight,
                    const Vec3& color);

    void GetBoxGeometry   (Vec3* outVertices, uint16* outIndices);
    void GetSphereGeometry(Vec3* outVertices, uint16* outIndices);

private:
    DrawData data_;
};

//---------------------------------------------------------
// this global debug drawing manager is configured for drawing 
// in full 3D with a perspective projection
//---------------------------------------------------------
extern DbgDrawMgr g_DbgDrawMgr;


//---------------------------------------------------------
// inline functions 
//---------------------------------------------------------

inline const DbgDrawMgr::Line2D* DbgDrawMgr::GetLines2d() const
{
    return data_.lines2d;
}

inline const DbgDrawMgr::Line3D* DbgDrawMgr::GetLines3d() const
{
    return data_.lines3d;
}

inline const DbgDrawMgr::Line3D* DbgDrawMgr::GetFrustumLines() const
{
    return data_.frustum;
}

inline uint8 DbgDrawMgr::GetNumLines2d() const
{
    return data_.numLines2d;
}

inline const cvector<DbgDrawMgr::BoxInstance>& DbgDrawMgr::GetBoxInstances() const
{
    return data_.boxInstances;
}
inline const cvector<DbgDrawMgr::SphereInstance>& DbgDrawMgr::GetSphereInstances() const
{
    return data_.sphereInstances;
}

} // namespace

