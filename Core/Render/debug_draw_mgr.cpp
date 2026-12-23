/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: debug_draw_mgr.cpp
    Desc:     implementation of the debug drawing API

    Created:  06.10.2025  by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "debug_draw_mgr.h"
#include "../Model/model_mgr.h"
#include <Render/CRender.h>
#include <colors.h>
#include <assert.h>

namespace Core
{

//---------------------------------------------------------
// global instance of the manager
//---------------------------------------------------------
DbgDrawMgr g_DbgDrawMgr;

//---------------------------------------------------------
// default constructor
//---------------------------------------------------------
DbgDrawMgr::DbgDrawMgr()
{
    assert((size_t)(eDbgShape::NUM_DBG_SHAPES) == ARRAYSIZE(s_DbgShapeNames) && "the number of debug shapes types and number of relative names must be the same");
}

//---------------------------------------------------------
// do it when we turn on the debug rendering
//---------------------------------------------------------
void DbgDrawMgr::Init()
{
    Reset();

    // allow rendering all the debug shapes by default
    for (int i = 0; i < NUM_DBG_SHAPES; ++i)
        data_.renderDbgShapesMask |= (1 << i);

    SwitchRenderingType(DBG_SHAPE_MODEL_AABB, false);
    SwitchRenderingType(DBG_SHAPE_TERRAIN_AABB, false);
    SwitchRenderingType(DBG_SHAPE_MODEL_WIREFRAME, false);
}

//---------------------------------------------------------
// reset arrays from the previous frame's data
//---------------------------------------------------------
void DbgDrawMgr::Reset()
{
    memset(data_.lines2d, 0, sizeof(data_.lines2d));
    memset(data_.frustum, 0, sizeof(data_.frustum));

    data_.boxInstances.clear();
    data_.sphereInstances.clear();
    data_.numLines2d = 0;
}

//---------------------------------------------------------
// do we want to render a debug geometry of specific type?
//---------------------------------------------------------
bool DbgDrawMgr::IsRenderableType(const eDbgShape type) const
{
    assert(type >= 0 && type < NUM_DBG_SHAPES);
    return data_.renderDbgShapesMask & (1 << type);
}

//---------------------------------------------------------
// turn on/off rendering of debug geometry of specific type
//---------------------------------------------------------
void DbgDrawMgr::SwitchRenderingType(const eDbgShape type, const bool bEnableRendering)
{
    assert(type >= 0 && type < NUM_DBG_SHAPES);

    if (bEnableRendering)
        data_.renderDbgShapesMask |= (1 << type);
    else
        data_.renderDbgShapesMask &= ~(1 << type);

    //
    // in some specific cases we free the memory
    //
    constexpr uint16 renderBoxesMask   = (1 << DBG_SHAPE_MODEL_AABB) |
                                         (1 << DBG_SHAPE_TERRAIN_AABB) |
                                         (1 << DBG_SHAPE_FRUSTUM) |
                                         (1 << DBG_SHAPE_PARTICLE_EMITTER) |
                                         (1 << DBG_SHAPE_TRIGGER) |
                                         (1 << DBG_SHAPE_OBB);

    constexpr uint16 renderSpheresMask = (1 << DBG_SHAPE_SPHERE) |
                                         (1 << DBG_SHAPE_TRIGGER);

    // if rendering of any AABB/OBB is disabled
    if (!(renderBoxesMask & data_.renderDbgShapesMask))
        data_.boxInstances.purge();
    else
        data_.boxInstances.shrink_to_fit();

    // if rendering of any spheres is disabled
    if (!(renderSpheresMask & data_.renderDbgShapesMask))
        data_.sphereInstances.purge();
    else
        data_.sphereInstances.shrink_to_fit();
}

//---------------------------------------------------------
// Desc:   add a 2D line segment to the debug drawing queue
//---------------------------------------------------------
void DbgDrawMgr::AddLine2d(
    const Vec2& from,
    const Vec2& to,
    const Vec3& color,
    const float width,
    const float dotLen,
    const float gapLen)
{
    assert(width > 0);
    assert(dotLen > 0);
    assert(gapLen >= 0);

    const uint8 idx = data_.numLines2d;
    if (idx >= MAX_DBG_LINES_2D)
    {
        LogErr(LOG, "can't add one more 2d line, since buffer overflow (max: %d)", MAX_DBG_LINES_2D);
        return;
    }

    data_.lines2d[idx] = Line2D{ from, to, GetU32Color(color), width, dotLen, gapLen };
    data_.numLines2d++;
}

//---------------------------------------------------------
// Desc:   add a line segment to the debug drawing queue
//---------------------------------------------------------
void DbgDrawMgr::AddLine3d(const Vec3& from, const Vec3& to, const Vec3& color)
{
    uint8& lineIdx = data_.lineIdx3d;
    data_.lines3d[lineIdx] = Line3D{ from, to, GetU32Color(color) };

    lineIdx++;
    lineIdx &= (MAX_DBG_LINES_3D - 1);    // ring buffer: idx % MAX_NUM_DBG_LINES
}

//---------------------------------------------------------
// Desc:   add a wireframe sphere instance (sphere is 3 perpendicular circles)
//         to the debug render list
//---------------------------------------------------------
void DbgDrawMgr::AddSphere(const Vec3& center, float radius, const Vec3& color)
{
    data_.sphereInstances.push_back(SphereInstance());
    SphereInstance& instance = data_.sphereInstances.back();

    instance.center = center;
    instance.radius = radius;
    instance.color  = GetU32Color(color);
}

//---------------------------------------------------------
// Desc:   add an axis-aligned bounding box to the debug queue
//---------------------------------------------------------
void DbgDrawMgr::AddAABB(const Vec3& minP, const Vec3& maxP, const Vec3& color)
{
    data_.boxInstances.push_back(BoxInstance());
    BoxInstance& instance = data_.boxInstances.back();

    instance.minPoint = minP;
    instance.maxPoint = maxP;
    instance.rotation = { 0,0,0 };      // since AABB has no rotation
    instance.color    = GetU32Color(color);
}

//---------------------------------------------------------
// Desc:   add a view frustum to the debug drawing queue
//---------------------------------------------------------
void DbgDrawMgr::AddFrustum(
    const Vec3& nearTopLeft,
    const Vec3& nearBottomLeft,
    const Vec3& nearTopRight,
    const Vec3& nearBottomRight,
    const Vec3& farTopLeft,
    const Vec3& farBottomLeft,
    const Vec3& farTopRight,
    const Vec3& farBottomRight,
    const Vec3& colorRGB)
{
    const uint32 color = GetU32Color(colorRGB);

    // near plane
    data_.frustum[0]  = Line3D{ nearTopLeft,     nearBottomLeft,  color };
    data_.frustum[1]  = Line3D{ nearBottomLeft,  nearBottomRight, color };
    data_.frustum[2]  = Line3D{ nearBottomRight, nearTopRight,    color };
    data_.frustum[3]  = Line3D{ nearTopRight,    nearTopLeft,     color };

    // far plane
    data_.frustum[4]  = Line3D{ farTopLeft,      farBottomLeft,   color };
    data_.frustum[5]  = Line3D{ farBottomLeft,   farBottomRight,  color };
    data_.frustum[6]  = Line3D{ farBottomRight,  farTopRight,     color };
    data_.frustum[7]  = Line3D{ farTopRight,     farTopLeft,      color };

    // lines from the near to far plane
    data_.frustum[8]  = Line3D{ nearTopLeft,     farTopLeft,      color };
    data_.frustum[9]  = Line3D{ nearBottomLeft,  farBottomLeft,   color };
    data_.frustum[10] = Line3D{ nearTopRight,    farTopRight,     color };
    data_.frustum[11] = Line3D{ nearBottomRight, farBottomRight,  color };
}

//---------------------------------------------------------
// compute geometry for a default debug axis-aligned bounding box (AABB)
//---------------------------------------------------------
void DbgDrawMgr::GetBoxGeometry(Vec3* outVertices, uint16* outIndices)
{
    const Vec3 minP = { 0,0,0 };
    const Vec3 maxP = { 1,1,1 };

    const Vec3 vertices[] = {
        {minP.x, minP.y, minP.z},
        {minP.x, minP.y, maxP.z},
        {maxP.x, minP.y, maxP.z},
        {maxP.x, minP.y, minP.z},

        {minP.x, maxP.y, minP.z},
        {minP.x, maxP.y, maxP.z},
        {maxP.x, maxP.y, maxP.z},
        {maxP.x, maxP.y, minP.z},
    };

    const uint16 indices[] = {
        0,1, 1,2, 2,3, 0,3,   // bottom lines
        4,5, 5,6, 6,7, 4,7,   // upper lines
        0,4, 1,5, 2,6, 3,7,   // vertical lines
    };

    assert(ARRAYSIZE(vertices) == NUM_DBG_AABB_VERTICES);
    assert(ARRAYSIZE(indices) == NUM_DBG_AABB_INDICES);

    memcpy(outVertices, vertices, sizeof(Vec3) * NUM_DBG_AABB_VERTICES);
    memcpy(outIndices,  indices,  sizeof(uint16) * NUM_DBG_AABB_INDICES);
}

//---------------------------------------------------------
// compute geometry for a default debug sphere
//---------------------------------------------------------
void DbgDrawMgr::GetSphereGeometry(Vec3* outVertices, uint16* outIndices)
{
    //
    // precompute sines and cosines for a circle
    //
    float sines[NUM_DBG_CIRCLE_VERTICES];
    float cosines[NUM_DBG_CIRCLE_VERTICES];
    const int angleStep = 360 / NUM_DBG_CIRCLE_VERTICES;

    for (int i = 0; i < NUM_DBG_CIRCLE_VERTICES; ++i)
    {
        const float angle = DEG_TO_RAD(i * angleStep);
        sines[i]   = sinf(angle);
        cosines[i] = cosf(angle);
    }

    //
    // compute vertices (positions) of each vertex of a sphere
    // NOTE: sphere consists of 3 perpendicular circles with radius 1.0
    //
    const Vec3 center = { 0,0,0 };
    int vertexIdx = 0;

    // compute a circle in x-z plane
    for (int i = 0; i < NUM_DBG_CIRCLE_VERTICES; ++i)
    {
        Vec3& v = outVertices[vertexIdx++];
        v.x = center.x + cosines[i];
        v.y = center.y;
        v.z = center.z + sines[i];
    }

    // compute a circle in x-y plane
    for (int i = 0; i < NUM_DBG_CIRCLE_VERTICES; ++i)
    {
        Vec3& v = outVertices[vertexIdx++];
        v.x = center.x + cosines[i];
        v.y = center.y + sines[i];
        v.z = center.z;
    }

    // compute a circle in y-z plane
    for (int i = 0; i < NUM_DBG_CIRCLE_VERTICES; ++i)
    {
        Vec3& v = outVertices[vertexIdx++];
        v.x = center.x;
        v.y = center.y + sines[i];
        v.z = center.z + cosines[i];
    }


    //
    // precompute indices for sphere
    //
    int i = 0;
    int index = 0;
    vertexIdx = 0;

    // indices for a circle in x-z plane
    for (; vertexIdx < NUM_DBG_CIRCLE_VERTICES; ++vertexIdx, ++index)
    {
        outIndices[i++] = index;
        outIndices[i++] = index + 1;
    }
    outIndices[i - 1] = 0;

    // indices for a circle in x-y plane
    for (; vertexIdx < NUM_DBG_CIRCLE_VERTICES * 2; ++vertexIdx, ++index)
    {
        outIndices[i++] = index;
        outIndices[i++] = index + 1;
    }
    outIndices[i - 1] = NUM_DBG_CIRCLE_VERTICES;

    // indices for a circle in y-z plane
    for (; vertexIdx < NUM_DBG_CIRCLE_VERTICES * 3; ++vertexIdx, ++index)
    {
        outIndices[i++] = index;
        outIndices[i++] = index + 1;
    }
    outIndices[i - 1] = NUM_DBG_CIRCLE_VERTICES * 2;
}


//*****************************************************************************
//*****************************************************************************
//                            RENDERING
//*****************************************************************************
//*****************************************************************************

//---------------------------------------------------------
// private internal helpers
//---------------------------------------------------------
inline VertexBuffer<Vec3>& GetVB(void)
{
    return g_ModelMgr.GetDebugLinesVB();
}

inline IndexBuffer<uint16>& GetIB(void)
{
    return g_ModelMgr.GetDebugLinesIB();
}

//---------------------------------------------------------
// forward declaration of internal helpers
//---------------------------------------------------------
void RenderLines2d();           // render all the pushed 2d lines
void RenderLines3d();           // render all the pushed 3d lines + frustum
void RenderBoxes();             // render AABBs + OBBs
void RenderSpheres();           // render bounding spheres
void RenderModelsWireframe();   // visualize wireframes of the models on the scene

//---------------------------------------------------------
// render all the visible debug shapes onto the screen
//---------------------------------------------------------
void DbgDrawMgr::Render()
{
    // first of all we render models wireframes (if need) to prevent later additional
    // switches between the render states and the GPU buffers
    if (g_DbgDrawMgr.IsRenderableType(DBG_SHAPE_MODEL_WIREFRAME))
        RenderModelsWireframe();

    // we render all the debug geometry using the same VB, IB, and instance buffer
    // just update it each time for each specific case
    Render::InstanceBuffer& instanceBuf = Render::g_Render.GetInstanceBufDbgGeom();
    const UINT numVBs = 2;
    ID3D11Buffer* const vbs[] = { GetVB().Get(), instanceBuf.Get() };
    const UINT strides[] = { GetVB().GetStride(), instanceBuf.GetElemSize() };
    const UINT offsets[] = { 0, 0 };

    assert(numVBs == ARRAYSIZE(vbs));
    assert(numVBs == ARRAYSIZE(strides));
    assert(numVBs == ARRAYSIZE(offsets));

    Render::CRender* pRender = &Render::g_Render;
    pRender->BindVBs(0, numVBs, vbs, strides, offsets);
    pRender->BindIB(GetIB().Get(), DXGI_FORMAT_R16_UINT);

    RenderBoxes();
    RenderSpheres();
    RenderLines3d();

    if (g_DbgDrawMgr.IsRenderableType(DBG_SHAPE_LINE_2D))
        RenderLines2d();

    g_DbgDrawMgr.Reset();
}


//---------------------------------------------------------
// render all the pushed 2d lines
//---------------------------------------------------------
void RenderLines2d()
{
    const int numLines = g_DbgDrawMgr.GetNumLines2d();

    // no lines to render, just go out
    if (numLines == 0)
        return;

    const int VERTICES_PER_LINE = 2;
    const DbgDrawMgr::Line2D* lines = g_DbgDrawMgr.GetLines2d();

    Render::ConstBufType::InstancedDbgGeom instances[NUM_DBG_GEOM_INSTANCES];
    assert(numLines < NUM_DBG_GEOM_INSTANCES);

    // each line is a separate instance
    for (int lineIdx = 0, vertIdx = 0; lineIdx < numLines; ++lineIdx)
    {
        const DbgDrawMgr::Line2D& line = lines[lineIdx];
        instances[lineIdx].minPoint = { line.from.x, line.from.y, 0.0f };
        instances[lineIdx].maxPoint = { line.to.x,   line.to.y,   0.0f };
        instances[lineIdx].rotation = { line.width,  line.dotLength, line.gapLength };
        instances[lineIdx].color    = line.color;
    }

    // render lines
    Render::g_Render.UpdateInstanceBufDbgGeom(instances, numLines);
    Render::g_Render.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
    Render::g_Render.BindShaderByName("DebugLine2dShader");
    Render::g_Render.DrawInstanced(numLines * VERTICES_PER_LINE, numLines, 0, 0);
}

//---------------------------------------------------------
// render 3D lines: shooting traces, frustum, etc.
//---------------------------------------------------------
void RenderLines3d()
{
    if (!g_DbgDrawMgr.IsRenderableType(DBG_SHAPE_LINE_3D) &&
        !g_DbgDrawMgr.IsRenderableType(DBG_SHAPE_FRUSTUM))
        return;

    // each line is a separate instance
    static_assert(NUM_DBG_GEOM_INSTANCES > (MAX_DBG_LINES_3D + NUM_DBG_LINES_IN_FRUSTUM));
    Render::ConstBufType::InstancedDbgGeom instances[NUM_DBG_GEOM_INSTANCES];
    int instIdx = 0;

    // do we render usual 3D lines? (for instance: bullet traces)
    if (g_DbgDrawMgr.IsRenderableType(DBG_SHAPE_LINE_3D))
    {
        const DbgDrawMgr::Line3D* lines3d = g_DbgDrawMgr.GetLines3d();

        for (int lineIdx = 0; lineIdx < MAX_DBG_LINES_3D; ++lineIdx, ++instIdx)
        {
            const DbgDrawMgr::Line3D& line = lines3d[lineIdx];
            instances[instIdx].minPoint = { line.from.x, line.from.y, line.from.z };
            instances[instIdx].maxPoint = { line.to.x,   line.to.y,   line.to.z };
            instances[instIdx].color    = line.color;
        }
    }

    // render the camera's frustum volume only when we're in the editor
    if (!Sys_IsGameMode() && g_DbgDrawMgr.IsRenderableType(DBG_SHAPE_FRUSTUM))
    {
        const DbgDrawMgr::Line3D* frustum = g_DbgDrawMgr.GetFrustumLines();

        // convert each debug line into 2 vertices
        for (int lineIdx = 0; lineIdx < NUM_DBG_LINES_IN_FRUSTUM; ++lineIdx, ++instIdx)
        {
            const DbgDrawMgr::Line3D& line = frustum[lineIdx];
            instances[instIdx].minPoint = { line.from.x, line.from.y, line.from.z };
            instances[instIdx].maxPoint = { line.to.x,   line.to.y,   line.to.z };
            instances[instIdx].color    = line.color;
        }
    }

    // update dynamic VB and render lines
    Render::g_Render.UpdateInstanceBufDbgGeom(instances, instIdx);
    Render::g_Render.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
    Render::g_Render.BindShaderByName("DebugLine3dShader");
    Render::g_Render.DrawInstanced(20, instIdx, 0, 0);
}

//---------------------------------------------------------
// Desc:  draw instances of debug geometry (boxes: AABB, OBB, etc.)
// Args:  instances - src buffer of instances
//        startIdx  - where start getting instances from the input buffer
//        count     - how many instances to render
//---------------------------------------------------------
void DrawBoxInstances(const cvector<DbgDrawMgr::BoxInstance>& instances,
                      const UINT startIdx,
                      const UINT count)
{
    assert(count > 0);
    assert((startIdx + count) <= instances.size());

    Render::ConstBufType::InstancedDbgGeom gpuInstances[NUM_DBG_GEOM_INSTANCES];

    for (UINT i = 0; i < count; ++i)
    {
        const DbgDrawMgr::BoxInstance& box = instances[startIdx + i];
        gpuInstances[i].minPoint = ToFloat3(box.minPoint);
        gpuInstances[i].maxPoint = ToFloat3(box.maxPoint);
        gpuInstances[i].rotation = ToFloat3(box.rotation);
        gpuInstances[i].color    = box.color;
    }
    Render::g_Render.UpdateInstanceBufDbgGeom(gpuInstances, count);

    const UINT indexStart = 0;
    const UINT vertexStart = 0;
    const UINT startInstanceLocation = 0;

    Render::g_Render.DrawIndexedInstanced(
        NUM_DBG_AABB_INDICES,
        count,
        indexStart,
        vertexStart,
        startInstanceLocation);
}

//---------------------------------------------------------
// Desc:  draw instances of debug geometry (spheres)
// Args:  instances - src buffer of instances
//        startIdx  - where start getting instances from the input buffer
//        count     - how many instances to render
//---------------------------------------------------------
void DrawSphereInstances(const cvector<DbgDrawMgr::SphereInstance>& instances,
                         const UINT startIdx,
                         const UINT count)
{
    assert(count > 0);
    assert((startIdx + count) <= instances.size());

    Render::ConstBufType::InstancedDbgGeom gpuInstances[NUM_DBG_GEOM_INSTANCES];

    for (UINT i = 0; i < count; ++i)
    {
        const DbgDrawMgr::SphereInstance& sph = instances[startIdx + i];
        gpuInstances[i].minPoint   = ToFloat3(sph.center); 
        gpuInstances[i].maxPoint.x = sph.radius;
        gpuInstances[i].color      = sph.color;
    }
    Render::g_Render.UpdateInstanceBufDbgGeom(gpuInstances, count);

    const UINT indexStart = 0;
    const UINT vertexStart = 0;
    const UINT startInstanceLocation = 0;

    Render::g_Render.DrawIndexedInstanced(
        NUM_DBG_SPHERE_INDICES,
        count,
        indexStart,
        vertexStart,
        startInstanceLocation);
}

//---------------------------------------------------------
// Desc:  visualize AABBs + OBBs
//---------------------------------------------------------
void RenderBoxes()
{
    const cvector<DbgDrawMgr::BoxInstance>& boxInstances = g_DbgDrawMgr.GetBoxInstances();

    if (boxInstances.empty())
        return;

    // update the vertex and index buffers with BOX-specific geometry
    Vec3 vertices[NUM_DBG_AABB_VERTICES];
    uint16 indices[NUM_DBG_AABB_INDICES];
    g_DbgDrawMgr.GetBoxGeometry(vertices, indices);
    GetVB().UpdateDynamic(vertices, NUM_DBG_AABB_VERTICES);
    GetIB().Update       (indices, NUM_DBG_AABB_INDICES);

    Render::g_Render.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
    Render::g_Render.BindShaderByName("DebugBoxShader");

    // since the instance buffer can be smaller than the number of actual instances
    // we have to split the rendering into several iterations
    const UINT numBoxes          = (UINT)boxInstances.size();
    const UINT numFullIterations = numBoxes / NUM_DBG_GEOM_INSTANCES;
    const UINT numRestBoxes      = numBoxes % NUM_DBG_GEOM_INSTANCES;
    UINT startIdx = 0;

    for (UINT i = 0; i < numFullIterations; ++i)
    {
        DrawBoxInstances(boxInstances, startIdx, NUM_DBG_GEOM_INSTANCES);
        startIdx += NUM_DBG_GEOM_INSTANCES;
    }

    // draw the rest box instances
    if (numRestBoxes != 0)
        DrawBoxInstances(boxInstances, startIdx, numRestBoxes);
}

//---------------------------------------------------------
// Desc:  visualize debug spheres (3 crossed circles)
//---------------------------------------------------------
void RenderSpheres()
{
    const cvector<DbgDrawMgr::SphereInstance>& sphereInstances = g_DbgDrawMgr.GetSphereInstances();

    if (sphereInstances.empty())
        return;

    // update the vertex and index buffers with SPHERE-specific geometry
    Vec3 vertices[NUM_DBG_SPHERE_VERTICES];
    uint16 indices[NUM_DBG_SPHERE_INDICES];

    g_DbgDrawMgr.GetSphereGeometry(vertices, indices);
    GetVB().UpdateDynamic(vertices, NUM_DBG_SPHERE_VERTICES);
    GetIB().Update       (indices,  NUM_DBG_SPHERE_INDICES);

    Render::g_Render.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
    Render::g_Render.BindShaderByName("DebugSphereShader");

    // since the instance buffer can be smaller than the number of actual instances
    // we have to split the rendering into several iterations
    const UINT numSpheres        = (UINT)sphereInstances.size();
    const UINT numFullIterations = numSpheres / NUM_DBG_GEOM_INSTANCES;
    const UINT numRestSpheres    = numSpheres % NUM_DBG_GEOM_INSTANCES;
    UINT startIdx = 0;

    for (UINT i = 0; i < numFullIterations; ++i)
    {
        DrawSphereInstances(sphereInstances, startIdx, NUM_DBG_GEOM_INSTANCES);
        startIdx += NUM_DBG_GEOM_INSTANCES;
    }

    // draw the rest sphere instances
    if (numRestSpheres != 0)
        DrawSphereInstances(sphereInstances, startIdx, numRestSpheres);

}

//---------------------------------------------------------
// Desc:  visualize wireframe for each instance from input instances group (batch)
//---------------------------------------------------------
void RenderInstancesDebugWireframe(
    const cvector<Render::InstanceBatch>& instancesGroup,
    Render::CRender* pRender,
    UINT& startInstanceLocation)
{
    assert(pRender);

    const UINT offset = 0;

    // bind and render each instances batch
    for (const Render::InstanceBatch& batch : instancesGroup)
    {
        pRender->BindVB(&batch.pVB, batch.vertexStride, offset);
        pRender->BindIB(batch.pIB, DXGI_FORMAT_R32_UINT);
        pRender->DrawIndexedInstanced(batch, startInstanceLocation);
    }
}

//---------------------------------------------------------
// Desc:  visualize wireframe of each entity on the scene
//---------------------------------------------------------
void RenderModelsWireframe()
{
    Render::CRender* pRender = &Render::g_Render;

    //
    // bind the common instance buffer (which contains world matrices)
    //
    Render::InstanceBuffer& instanceBuf = pRender->GetInstanceBufWorlds();
    constexpr UINT startSlot = 1;
    constexpr UINT stride = (UINT)(sizeof(Render::ConstBufType::InstancedWorld));
    constexpr UINT offset = 0;
    pRender->BindVB(startSlot, instanceBuf.GetAddrOf(), stride, offset);

    //
    // render wireframes of each group of instances
    //
    UINT startInstanceLocation = 0;
    const Render::RenderCacheColorPass& cache = pRender->renderCacheColorPass_;

    pRender->SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    pRender->BindShaderByName("WireframeShader");

    RenderInstancesDebugWireframe(cache.opaque,      pRender, startInstanceLocation);
    RenderInstancesDebugWireframe(cache.masked,      pRender, startInstanceLocation);
    RenderInstancesDebugWireframe(cache.blended,     pRender, startInstanceLocation);
    RenderInstancesDebugWireframe(cache.translucent, pRender, startInstanceLocation);
}

} // namespace
