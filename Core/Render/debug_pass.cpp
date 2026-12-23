#include <CoreCommon/pch.h>
#include <CoreCommon/sys_state.h>
#include "debug_pass.h"
#include <Engine/gpu_profiler.h>
#include <Render/CRender.h>
#include <DirectXCollision.h>
#include <Model/model_mgr.h>
#include <Mesh/material_mgr.h>
#include <Texture/texture_mgr.h>
#include <math/intersection_tests.h>


// debug drawing stuff
#include "debug_draw_mgr.h"
#include <UI/Text/text_mgr.h>

#include <colors.h>


namespace Core
{

//=============================================================================
// INTERNAL HELPERS
//=============================================================================

//---------------------------------------------------------
// Desc:  add a new axis-aligned bounding box for debug visualization
//---------------------------------------------------------
inline void AddBBoxToRender(const Rect3d& r, const Vec3& color)
{
    g_DbgDrawMgr.AddAABB(r.MinPoint(), r.MaxPoint(), color);
}

//---------------------------------------------------------

inline void AddBBoxToRender(const DirectX::BoundingBox& box, const Vec3& color)
{
    const Vec3 c = ToVec3(box.Center);
    const Vec3 e = ToVec3(box.Extents);
    g_DbgDrawMgr.AddAABB(c - e, c + e, color);
}

//---------------------------------------------------------
// Desc:   add a view frustum of camera by id to the debug shapes render list
// Args:   - camId:  identifier of a camera which frustum we want to visualize
//---------------------------------------------------------
void AddFrustumToRender(const EntityID camId, ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);

    CameraParams camParams;
    pEnttMgr->cameraSys_.GetCameraParams(camId, camParams);

    //
    // add frustum volume for visualization
    //
    const float aspectRatio = camParams.viewportWidth / camParams.viewportHeight;
    const Frustum frustum(camParams.fov, aspectRatio, camParams.zn, camParams.zf);
    const Matrix invView(camParams.invView);

    // 8 corner points of the frustum volume
    Vec3 p[8];
    frustum.GetPointsInWorld(p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], &invView);
    g_DbgDrawMgr.AddFrustum(p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], COLOR_GREEN);

    //
    // add frustum's AABB for rendering
    //
    const Rect3d aabb(p, 8);

    // clamp to world
    Rect3d aabbInWorld;
    IntersectRect3d(aabb, g_ModelMgr.GetTerrain().GetAABB(), aabbInWorld);

    AddBBoxToRender(aabbInWorld, COLOR_RED);
}

enum eAxisType
{
    AXIS_X = 0,
    AXIS_Y, // vertical
    AXIS_Z,
};

//---------------------------------------------------------
// Desc:   a helper to push a 2d line which represents an axis for rendering
// Args:   type   - which type of axis to draw
//         goFrom - the axis line goes in both directions starting from this point in world space
//                  (usually it's a center of a selected entity or center of the world)
//---------------------------------------------------------
void PushAxisToDraw(
    const eAxisType type,
    const Vec3 goFrom,
    const ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);

    // setup params for a 2D line
    Vec3 worldPosBeg = goFrom;
    Vec3 worldPosEnd = goFrom;
    Vec2 beg = { 0,0 };
    Vec2 end = { 800,600 };
    Vec3 color;
    const float width = 3.0f;
    const float dotLen = 1.0f;
    const float gapLen = 0.0f;

    switch (type)
    {
        case AXIS_X:
            worldPosBeg.x -= 1;
            worldPosEnd.x += 1;
            color = { 1,0,0 };
            break;

        case AXIS_Y:
            worldPosBeg.y -= 1;
            worldPosEnd.y += 1;
            color = { 0,1,0 };
            break;

        case AXIS_Z:
            worldPosBeg.z -= 1;
            worldPosEnd.z += 1;
            color = { 0,0,1 };
            break;

        default:
            LogErr(LOG, "can't draw an axis: invalid axis type: %d", type);
            return;
    }

    // calc points of the line on the screen
    const EntityID camId = pEnttMgr->cameraSys_.GetActiveCamera();
    beg = pEnttMgr->cameraSys_.WorldToScreen(camId, worldPosBeg);
    end = pEnttMgr->cameraSys_.WorldToScreen(camId, worldPosEnd);

    // continue the line in both directions
    Vec2 dir = {end.x-beg.x, end.y-beg.y};
    const float invLen = 1.0f / sqrtf(SQR(dir.x) + SQR(dir.y));
    dir.x *= invLen;
    dir.y *= invLen;

    beg.x -= dir.x * 1000;
    beg.y -= dir.y * 1000;
    end.x += dir.x * 1000;
    end.y += dir.y * 1000;

    // push a line for drawing
    g_DbgDrawMgr.AddLine2d(beg, end, color, width, dotLen, gapLen);
}


//=============================================================================
//=============================================================================
//                          PUBLIC FUNCTIONS
//=============================================================================
//=============================================================================

//---------------------------------------------------------
// gather data for rendering debug shapes
// (visualization of lines, bounding boxes, spheres, wireframes, etc. )
//---------------------------------------------------------
void DebugPass::Prepare(ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);

    const ECS::ColliderSystem& colliderSys = pEnttMgr->colliderSys_;
    const ECS::NameSystem&     nameSys     = pEnttMgr->nameSys_;
    const ECS::RenderSystem&   renderSys   = pEnttMgr->renderSys_;

    // add frustum (frustum volume and AABB around it)
    if (g_DbgDrawMgr.IsRenderableType(DBG_SHAPE_FRUSTUM))
        AddFrustumToRender(nameSys.GetIdByName("game_camera"), pEnttMgr);

    // add AABBs of entities (models)
    if (g_DbgDrawMgr.IsRenderableType(DBG_SHAPE_MODEL_AABB))
    {
        for (EntityID id : pEnttMgr->modelSys_.GetEntts())
        {
            AddBBoxToRender(colliderSys.GetWorldBoundBox(id), COLOR_CYAN);
        }
    }

    // add AABBs of terrain's patches (sectors)
    if (g_DbgDrawMgr.IsRenderableType(DBG_SHAPE_TERRAIN_AABB))
    {
        const Terrain&         terrain      = g_ModelMgr.GetTerrain();
        const cvector<Rect3d>& patchesAABBs = terrain.GetPatchesAABBs();

        for (const int i : terrain.GetAllVisiblePatches())
        {
            AddBBoxToRender(patchesAABBs[i], COLOR_YELLOW);
        }
    }

    // add debug AABB around each visible particles emitter
    if (g_DbgDrawMgr.IsRenderableType(DBG_SHAPE_PARTICLE_EMITTER))
    {
        for (const EntityID id : pEnttMgr->particleSys_.visEmitters_)
        {
            AddBBoxToRender(colliderSys.GetWorldBoundBox(id), COLOR_ORANGE);
        }
    }

    // visualize boundings of TRIGGERS
    if (g_DbgDrawMgr.IsRenderableType(DBG_SHAPE_TRIGGER))
    {
        for (const ECS::Trigger& trig : pEnttMgr->triggerSys_.GetTriggers())
        {
            if (trig.shape == ECS::TRIGGER_SHAPE_SPHERE)
                g_DbgDrawMgr.AddSphere(trig.pos, trig.ext.x, COLOR_GREEN);

            else if (trig.shape == ECS::TRIGGER_SHAPE_AABB)
                AddBBoxToRender(Rect3d{ trig.pos, trig.ext}, COLOR_GREEN);
        }
    }

    if (!Sys_IsGameMode())
    {
        const EntityID enttId = Sys_EdGetSelectedEnttId();
        const eEnttTransformMode mode = Sys_EdGetSelectedEnttTransformMode();

        // draw a line from selected entity to the mouse cursor
        if ((enttId != INVALID_ENTT_ID) && mode && !(mode & ENTT_TRANSFORM_TRANSLATION))
            DrawLineFromEnttToMouse(pEnttMgr, enttId);

        // draw helper axis according to the entity's current
        // transformation type (in the editor)
        // NOTE: for some modes we don't need to render axis
        if (mode & ENTT_TRANSFORM_DRAW_AXIS)
            DrawAxis(mode, pEnttMgr);
    }

    // print onto the screen some debug info
    if (g_SysState.isShowDbgInfo)
        PushDbgInfoToRender();
}

//---------------------------------------------------------
// render debug shapes on the screen (AABBs, bounding spheres, frustum, etc.)
//---------------------------------------------------------
void DebugPass::Render(ECS::EntityMgr* pEnttMgr)
{
    Render::g_Render.ResetRenderStates();
    g_DbgDrawMgr.Render();

    // if we have selected any entity in the editor - render an outline around it
    const EntityID id = Sys_EdGetSelectedEnttId();
    if (id != INVALID_ENTT_ID && !Sys_IsGameMode())
        RenderEnttOutline(pEnttMgr, id);
}

//---------------------------------------------------------
// render an outline around selected entity to highlight it
//---------------------------------------------------------
void DebugPass::RenderEnttOutline(const ECS::EntityMgr* pEnttMgr, const EntityID id)
{
    assert(pEnttMgr);
    assert(id != INVALID_ENTT_ID);

    // if input entity has no model (id == 0) then just go out
    const ModelID modelId = pEnttMgr->modelSys_.GetModelIdRelatedToEntt(id);
    if (modelId == INVALID_MODEL_ID)
        return;

    const Model& model = g_ModelMgr.GetModelById(modelId);
    const MeshGeometry& meshes = model.GetMeshes();

    Render::g_Render.SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    Render::g_Render.BindShaderByName("Outline");
    Render::g_Render.BindVB(meshes.vb_.GetAddrOf(), meshes.vb_.GetStride(), 0);
    Render::g_Render.BindIB(meshes.ib_.Get(), DXGI_FORMAT_R32_UINT);

    Render::RenderStates& rStates = Render::g_Render.GetRenderStates();
    rStates.ResetBs();
    rStates.SetRs("outline");
    rStates.SetDss("outline", 0);

    const DirectX::XMMATRIX& W = pEnttMgr->transformSys_.GetWorld(id);
    Render::g_Render.UpdateCbWorld(DirectX::XMMatrixTranspose(W));

    // render each mesh of the model separately so we will receive a complete image
    for (int i = 0; i < model.GetNumSubsets(); ++i)
    {
        // bind a diffuse texture to use it for alpha clipping
        const Subset& mesh = meshes.subsets_[i];
        const Material& m = g_MaterialMgr.GetMatById(mesh.materialId);
        ID3D11ShaderResourceView* pSRV = g_TextureMgr.GetTexSRV(m.texIds[TEX_TYPE_DIFFUSE]);
        const UINT texStartSlot = Render::TEX_START_SLOT + TEX_TYPE_DIFFUSE;
        const UINT numTex = 1;

        // render geometry
        Render::g_Render.SetTexturesPS(texStartSlot, numTex, &pSRV);
        Render::g_Render.DrawIndexed(mesh.indexCount, mesh.indexStart, mesh.vertexStart);
    }
}

//---------------------------------------------------------
// push a debugging text with rendering information so later it will be drawn
//---------------------------------------------------------
void DebugPass::PushDbgInfoToRender()
{
    const SysState& sysState = g_SysState;

    const int fontHeight = (int)g_Text.GetFontHeight(FONT_TYPE_DEBUG);
    assert(fontHeight > 0);

    g_Text.FlushAttr();
    //g_Text.SetFontType(FONT_TYPE_DEBUG);
    g_Text.SetFontScale(1.0f);
    g_Text.SetTextColor(200, 200, 200, 255);

    const int offsetX = 30;

    //
    // 1. push all the necessary debug text to render
    //
    int px = 5;
    int py = 10;
    int offY = 20;

    // common
    g_Text.SetPos(px, py);
    g_Text.Draw("GPU: %s", sysState.gpuName);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("VRAM:        %dmb", sysState.vramSizeMb);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("Fps:         %d", sysState.fps);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("Frame_time:  %02.2fms", sysState.deltaTime * 0.001f);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("VERT:        %u", sysState.renderStageStats.VSInvocations);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("POLY:        %u", sysState.renderStageStats.CPrimitives);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("INST:        %u", sysState.numDrawnEnttsInstances);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("DRAW_CALLS:  %u", sysState.numDrawCallsEnttsInstances);
    py += offY;

    // player position and rotation
    g_Text.SetPos(px, py);
    g_Text.Draw("Pos:         %.2f %.2f %.2f", sysState.cameraPos.x, sysState.cameraPos.y, sysState.cameraPos.z);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("Dir:         %.2f %.2f %.2f", sysState.cameraDir.x, sysState.cameraDir.y, sysState.cameraDir.z);
    py += (offY + 10);

    // update info
    g_Text.SetPos(px, py);
    g_Text.Draw("***Update:   %02.2fms", sysState.updateTime);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  Avg:       %02.2fms", sysState.updateTimeAvg);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  Engine:    %02.2fms", sysState.updateTimeEngine);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  Game:      %02.2fms", sysState.updateTimeGame);
    py += (offY + 10);

    // render info
    g_Text.SetPos(px, py);
    g_Text.Draw("***Render:   %02.2fms", sysState.msRenderTimings[R_FullFrame]);
    py += offY;

    for (int i = 0; i < sysState.numExecRenderStagesColorPass; ++i)
    {
        const eRenderStage stage = sysState.executedRenderStages[i];
        const char* prefix = s_GpuTimestampNames[stage];
        const float           dt = sysState.msRenderTimings[stage];
        g_Text.SetPos(px, py);
        g_Text.Draw("  %-11s%02.2fms", prefix, dt);
        py += offY;
    }

    // terrain render info
    py += 10;
    g_Text.SetPos(px, py);
    g_Text.Draw("***R_Stats");
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  Vis_trn_cell:  %u", sysState.numDrawnTrnCell);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  Cull_trn_cell: %u", sysState.numCullTrnCell);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  Vis_Light:     %u/%u/%u", sysState.numVisDirLight, sysState.numVisPointLight, sysState.numVisSpotLight);
    py += offY;

    //
    // rendering stats of particular render stage
    //
    py += 10;
    const Core::RenderStats& stat = sysState.renderStageStats;
    const eRenderStage     rStage = sysState.renderStageToObserve;
    const char*   renderStageName = s_GpuTimestampNames[rStage];
    const float        durationMs = sysState.msRenderTimings[rStage];

    char label[64];
    snprintf(label, sizeof(label), "***%-22s%02.2fms", renderStageName, durationMs);

    g_Text.SetPos(px, py);
    g_Text.Draw(label);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  Vertex Count:          %lld\n", stat.IAVertices);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  VS Invocations:        %lld\n", stat.VSInvocations);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  Primitive Count:       %lld\n", stat.IAPrimitives);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  Post-GS Primitives:    %lld\n", stat.GSPrimitives);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  Post-Clip Primitives:  %lld\n", stat.CPrimitives);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  PS Invocations:        %lld\n", stat.PSInvocations);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  HS Invocations:        %lld\n", stat.HSInvocations);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  GS Invocations:        %lld\n", stat.GSInvocations);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  DS Invocations:        %lld\n", stat.DSInvocations);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  Clipper Invocations:   %lld\n", stat.CInvocations);
    py += offY;

    g_Text.SetPos(px, py);
    g_Text.Draw("  CS Invocations:        %lld\n", stat.CSInvocations);
    py += offY;
}

//---------------------------------------------------------
// draw a 2D line from entity by input ID (from entity's center) to the mouse cursor
//---------------------------------------------------------
void DebugPass::DrawLineFromEnttToMouse(const ECS::EntityMgr* pEnttMgr, const EntityID id)
{
    assert(pEnttMgr);

    const Vec2 mouse = ToVec2(Sys_GetMousePos());

    // get center of entity in screen coordinates
    const Vec3  worldPos = pEnttMgr->transformSys_.GetPosVec3(id);
    const EntityID camId = pEnttMgr->cameraSys_.GetActiveCamera();
    const Vec2    screen = pEnttMgr->cameraSys_.WorldToScreen(camId, worldPos);

    // 2D line params
    const float width = 3.0f;
    const float dotLen = 7.0f;
    const float gapLen = 3.0f;
    Vec2 shadowOffset = { 0.0f, 2.0f };
    Vec2 beg = { screen.x + shadowOffset.x, screen.y + shadowOffset.y };
    Vec2 end = { mouse.x  + shadowOffset.x, mouse.y  + shadowOffset.y };

    // shadow of a line (draw it first so it will be behind the line)
    g_DbgDrawMgr.AddLine2d(beg, end, Vec3(0.0f, 0.0f, 0.0f), width, dotLen, gapLen);

    // line by itself
    g_DbgDrawMgr.AddLine2d(screen, mouse, Vec3(1.0f, 1.0f, 1.0f), width, dotLen, gapLen);
}

//---------------------------------------------------------
// draw a world space axis (or several) according to input mode
//---------------------------------------------------------
void DebugPass::DrawAxis(const eEnttTransformMode mode, const ECS::EntityMgr* pEnttMgr)
{
    assert(pEnttMgr);
    assert(mode & ENTT_TRANSFORM_DRAW_AXIS);

    const Vec3 p = Sys_EdGetSelectedEnttOrigPos();

    if (mode & (ENTT_TRANSFORM_MOVE_X | ENTT_TRANSFORM_ROTATE_X))
    {
        PushAxisToDraw(AXIS_X, p, pEnttMgr);
    }
    else if (mode & (ENTT_TRANSFORM_MOVE_Y | ENTT_TRANSFORM_ROTATE_Y))
    {
        PushAxisToDraw(AXIS_Y, p, pEnttMgr);
    }
    else if (mode & (ENTT_TRANSFORM_MOVE_Z | ENTT_TRANSFORM_ROTATE_Z))
    {
        PushAxisToDraw(AXIS_Z, p, pEnttMgr);
    }
    else if (mode == ENTT_TRANSFORM_MOVE_XY)
    {
        PushAxisToDraw(AXIS_X, p, pEnttMgr);
        PushAxisToDraw(AXIS_Y, p, pEnttMgr);
    }
    else if (mode == ENTT_TRANSFORM_MOVE_XZ)
    {
        PushAxisToDraw(AXIS_X, p, pEnttMgr);
        PushAxisToDraw(AXIS_Z, p, pEnttMgr);
    }
    else if (mode == ENTT_TRANSFORM_MOVE_ZY)
    {
        PushAxisToDraw(AXIS_Y, p, pEnttMgr);
        PushAxisToDraw(AXIS_Z, p, pEnttMgr);
    }

    else
    {
        LogErr(LOG, "can't setup a 2D line: unknown type of entity transformation (mode: %d)", mode);
        return;
    }
}


} // namespace
