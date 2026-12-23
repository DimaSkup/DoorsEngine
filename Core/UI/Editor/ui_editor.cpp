// =================================================================================
// Filename:     ui_editor.cpp
// 
// Created:      25.05.23
// =================================================================================
#include <CoreCommon/pch.h>
#include <CoreCommon/sys.h>
#include "ui_editor.h"
#include "UICommon/IFacadeEngineToUI.h"
#include "UICommon/ui_ed_state.h"
#include "UICommon/ui_ed_cmd.h"

#include "UICommon/ui_ed_state.h"
#include "UICommon/ui_ed_events_history.h"
#include "MainMenuBar/ui_ed_main_menu_bar.h"
#include "Panels/ui_ed_panels.h"
#include "Panels/ui_model_importer.h"

#include "../../Input/inputcodes.h"
#include <math/intersection_tests.h>    // is used for handling transformations of the selected entity


#include <imgui.h>
#include <ImGuizmo.h>
#include <imgui_internal.h>

#pragma warning(disable : 4996)



namespace Editor
{

//---------------------------------------------------------
// an instance to the GLOBAL pointer to the facade
// (we use this pointer throughout the editor)
//---------------------------------------------------------
IFacadeEngineToUI* g_pFacade = nullptr;

// --------------------------------------------------------
// instantiate here a global instance of the editor's states container
// --------------------------------------------------------
EditorState g_EditorState;

// --------------------------------------------------------
// constructor
// --------------------------------------------------------
UI_Editor::UI_Editor(IFacadeEngineToUI* pFacadeEngineToUI)
{
    assert(pFacadeEngineToUI);
    g_pFacade = pFacadeEngineToUI;

    pMainMenuBar_ = NEW MainMenuBar();
    pPanels_ = NEW EditorPanels();
}

// --------------------------------------------------------
// destructor
// --------------------------------------------------------
UI_Editor::~UI_Editor()
{
    SafeDelete(pModelImporter_);
    SafeDelete(pMainMenuBar_);
    SafeDelete(pPanels_);
}

//---------------------------------------------------------
// Desc: update the editor
//---------------------------------------------------------
void UI_Editor::Update()
{
    static bool bInit = false;
    if (!bInit)
    {
        pPanels_->Init();
    }

    assert(g_pFacade);
    g_pFacade->SetDeltaTime(Sys_GetDeltaTime());

    // refresh data of selected entity in the editor UI
    // TODO: why am I doint it ?
    SetSelectedEntt(GetSelectedEnttId());
}

//---------------------------------------------------------
// Desc:   render the editor's panels and related stuff
//---------------------------------------------------------
void UI_Editor::Render()
{
    // a bar on the top of the editor: (File, Import, Options, etc.)
    pMainMenuBar_->RenderBar();

    // show window for models importing
    if (g_EditorState.showWndImportModels)
        ShowWndModelImport();

    // show window to control engine options
    if (g_EditorState.showWndEngineOptions)
    {
        bool showWndEngineOptions = g_EditorState.showWndEngineOptions;
        pMainMenuBar_->RenderWndEngineOptions(&showWndEngineOptions);
        g_EditorState.showWndEngineOptions = showWndEngineOptions;
    }

    // render main panels: scene hierarchy, browsers, debug into, logs, etc.
    pPanels_->Render();
}

//---------------------------------------------------------
// push last action into the editor's history, so later we will be able to undo it
//---------------------------------------------------------
void UI_Editor::CreateHistoryItem()
{
    if (g_EventsHistory.HasTempHistory())
        g_EventsHistory.CreateHistoryItem();
}

//---------------------------------------------------------
// wtf:  for instance, we can move a selected entity around, these changes (position)
//       are accumulated into editor's temp history, BUT if we discard these changes
//       (example: press ESC) we want to flush it from the temp history, and don't save it
//---------------------------------------------------------
void UI_Editor::FlushTempHistory()
{
    g_EventsHistory.FlushTempHistory();
}

//---------------------------------------------------------
// Desc:   undo the last action in the editor
// 
//         for instance: if we moved some entity at the new position then we
//                       can undo this event and place the entt at the beginning pos
//---------------------------------------------------------
void UI_Editor::UndoLastEvent()
{
    if (!g_EventsHistory.HasHistory())
        return;

    const HistoryItem item = g_EventsHistory.Undo();
    pPanels_->enttEditorController_.UndoCmd(&item.cmd_, item.enttId_);
}

//---------------------------------------------------------
// render the scene screen space window and gizmos (if we selected any entity)
//---------------------------------------------------------
void UI_Editor::RenderSceneViewport()
{
    if (ImGui::Begin("Scene", nullptr, ImGuiWindowFlags_NoMove))
    {
        g_EditorState.bSceneViewportIsHovered = ImGui::IsWindowHovered();

        // gizmo stuff
        const EntityID selectedEntt       = GetSelectedEnttId();
        const bool anyOperationIsSelected = (g_EditorState.gizmoOperation != -1);
        
        if (selectedEntt && anyOperationIsSelected)
            RenderAndHandleGizmo(selectedEntt);
    }
    ImGui::End();
}

//---------------------------------------------------------
// Desc:   render gizmo manipulators according to chosen manipulation type
//         and handle manipulations over selected entt if we execute any
//---------------------------------------------------------
void UI_Editor::RenderAndHandleGizmo(const EntityID selectedEntt)
{
    // set rendering of the gizmos only in the screen window space:
    // to make gizmo be rendered behind editor panels BUT in this case the gizmo is inactive :(
    //ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList());                

    g_EditorState.isGizmoHovered = ImGuizmo::IsOver();

    const Vec2i wndSz = Sys_GetWndSize();

    ImGuizmo::SetDrawlist();
    ImGuizmo::SetRect(0, 0, (float)wndSz.w, (float)wndSz.h);

    const Vec3  p = g_pFacade->GetEnttPosition(selectedEntt);
    const float s = g_pFacade->GetEnttScale(selectedEntt);

    DirectX::XMMATRIX world =
    {
        s,      0,    0,   0,
        0,      s,    0,   0,
        0,      0,    s,   0,
        p.x,  p.y,  p.z,   1
    };

    float* rawWorld = world.r->m128_f32;

    float cameraView[16];
    float cameraProj[16];
    const EntityID camId = g_pFacade->GetActiveCameraId();
    g_pFacade->GetCameraViewAndProj(camId, cameraView, cameraProj);

    // setup current snapping params (if we turn on snapping)
    if (g_EditorState.useSnapping)
    {
        switch (g_EditorState.gizmoOperation)
        {
            case ImGuizmo::TRANSLATE:
            {
                g_EditorState.snapX = g_EditorState.snapTranslationX;
                g_EditorState.snapY = g_EditorState.snapTranslationY;
                g_EditorState.snapZ = g_EditorState.snapTranslationZ;
                ImGui::InputFloat3("Translation Snap", &g_EditorState.snapX);
                break;
            }
            case ImGuizmo::ROTATE:
            {
                g_EditorState.snapX = g_EditorState.snapRotationX;
                g_EditorState.snapY = g_EditorState.snapRotationY;
                g_EditorState.snapZ = g_EditorState.snapRotationZ;
                ImGui::InputFloat("Angle Snap", &g_EditorState.snapX);
                break;
            }
            case ImGuizmo::SCALE:
            {
                g_EditorState.snapX = g_EditorState.snapScaleX;
                g_EditorState.snapY = g_EditorState.snapScaleY;
                g_EditorState.snapZ = g_EditorState.snapScaleZ;
                ImGui::InputFloat("Scale Snap", &g_EditorState.snapX);
                break;
            }
            default:
                LogErr(LOG, "unknown gizmo operation: %d", g_EditorState.gizmoOperation);
        }
    }

    ImGuizmo::Manipulate(
        cameraView,
        cameraProj,
        ImGuizmo::OPERATION(g_EditorState.gizmoOperation),
        ImGuizmo::MODE::WORLD,
        rawWorld,
        NULL,
        (g_EditorState.useSnapping) ? &g_EditorState.snapX : NULL);

    if (ImGuizmo::IsUsingAny())
        pPanels_->enttEditorController_.UpdateSelectedEnttWorld(world);
}

//---------------------------------------------------------
// restore original transformation of the currently selected entity
//---------------------------------------------------------
void UI_Editor::RestoreSelectedEnttOrigTransform()
{
    const Vec3& p = g_EditorState.enttOrigPos;
    printf("ORIG POS: %.2f %.2f %.2f\n", p.x, p.y, p.z);

    g_pFacade->SetEnttPosition(g_EditorState.selectedEnttId, g_EditorState.enttOrigPos);
    g_pFacade->SetEnttRotQuat(g_EditorState.selectedEnttId, g_EditorState.enttOrigRotQuat);
    g_pFacade->SetEnttScale(g_EditorState.selectedEnttId, g_EditorState.enttOrigScale);
}

//---------------------------------------------------------
// switch transformation mode for the selected entity + do some related setup stuff
//---------------------------------------------------------
void UI_Editor::SetSelectedEnttTransformMode(const eEnttTransformMode mode)
{
    // disable transformation
    if (mode == 0)
    {
        g_EditorState.enttTransformMode = ENTT_TRANSFORM_NONE;
        return;
    }

    const EntityID id = GetSelectedEnttId();
    assert(id != INVALID_ENTT_ID && "no entity is selected");
    assert(mode & ENTT_TRANSFORM_ALL && "invalid mode to set");

    
    // save initial transformation of the entity before modifying it
    // so later we will be able to backup it if reject our transformation (if press ECS)
    const eEnttTransformMode prevMode = GetSelectedEnttTransformMode();
    if (prevMode == ENTT_TRANSFORM_NONE)
    {
        g_EditorState.enttOrigPos     = g_pFacade->GetEnttPosition(id);
        g_EditorState.enttOrigRotQuat = g_pFacade->GetEnttRotQuat(id);
        g_EditorState.enttOrigScale   = g_pFacade->GetEnttScale(id);
    }
    // we switched from some another mode, just reset the transformation
    else
    {
        RestoreSelectedEnttOrigTransform();
    }

    g_EventsHistory.FlushTempHistory();
    g_EditorState.enttTransformMode = mode;
    g_EditorState.enttOffset = { 0,0,0 };

    // calculate a plane in world on which surface the selected entity will slide
    const Rect3d box = g_pFacade->GetEnttColliderWorldBox(id);
    g_EditorState.planePoint = box.MidPoint();
    
    const EntityID camId = g_pFacade->GetActiveCameraId();
    const Vec3    camPos = g_pFacade->GetCameraPos(camId);
    const Vec3    camDir = g_pFacade->GetCameraLookDir(camId);

    // do setup setup according to the new mode of transformation
    if (mode == ENTT_TRANSFORM_MOVE)
    {
        // a plane is parallel to camera and its normal is collinear to the camera's direction
        g_EditorState.planeNorm = { -camDir.x, -camDir.y, -camDir.z };
    }

    // entity goes only by axis (NOTE: for Y-axit it's up/down movement)
    else if (mode & (ENTT_TRANSFORM_MOVE_X | ENTT_TRANSFORM_MOVE_Y | ENTT_TRANSFORM_MOVE_Z))
    {
    }

    // entity slides on XY-plane (exclude Z-axis)
    else if (mode == ENTT_TRANSFORM_MOVE_XY)
    {
        if (camPos.z > g_EditorState.planePoint.z)
            g_EditorState.planeNorm = { 0,0,1 };
        else
            g_EditorState.planeNorm = { 0,0,-1 };
    }

    // entity slides on XZ-plane (horizontal plane, exclude Y-axis)
    else if (mode == ENTT_TRANSFORM_MOVE_XZ)
    {
        // if camera is above the plane then normal vector of the plane looks upward
        if (camPos.y > g_EditorState.planePoint.y)
            g_EditorState.planeNorm = { 0,1,0 };
        else
            g_EditorState.planeNorm = { 0,-1,0 };
    }

    // entity slides on ZY-plane (exclude X-axis)
    else if (mode == ENTT_TRANSFORM_MOVE_ZY)
    {
        if (camPos.x > g_EditorState.planePoint.x)
            g_EditorState.planeNorm = { 1,0,0 };
        else
            g_EditorState.planeNorm = { -1,0,0 };
    }

    else if (mode == ENTT_TRANSFORM_ROTATE)
    {
        // rotate the entity around the camera's direction vector
        g_EditorState.enttRotAxis = camDir;
    }

    else if (mode == ENTT_TRANSFORM_ROTATE_X)
    {
        g_EditorState.enttRotAxis = { 1,0,0 };

        // direction of the rotation axis must be "from us"
        if (Vec3Dot(camDir, g_EditorState.enttRotAxis) < 0)
            g_EditorState.enttRotAxis.x = -1;
    }

    else if (mode == ENTT_TRANSFORM_ROTATE_Y)
    {
        g_EditorState.enttRotAxis = { 0,1,0 };

        // direction of the rotation axis must be "from us"
        if (Vec3Dot(camDir, g_EditorState.enttRotAxis) < 0)
            g_EditorState.enttRotAxis.y = -1;
    }

    else if (mode == ENTT_TRANSFORM_ROTATE_Z)
    {
        g_EditorState.enttRotAxis = { 0,0,1 };

        // direction of the rotation axis must be "from us"
        if (Vec3Dot(camDir, g_EditorState.enttRotAxis) < 0)
            g_EditorState.enttRotAxis.z = -1;
    }

    else if (mode == ENTT_TRANSFORM_SCALE)
    {
        g_EditorState.enttScale = g_EditorState.enttOrigScale;
    }
}

//---------------------------------------------------------
// Desc:  transform the selected entity according to the current transformation mode
// Args:  mouseDX, mouseDY - mouse position delta for the current frame
//---------------------------------------------------------
void UI_Editor::HandleSelectedEnttTransform(const int mouseDX, const int mouseDY)
{
    // if we didn't move the mouse we don't change transformation
    if (mouseDX == 0 && mouseDY == 0)
        return;

    const eEnttTransformMode mode = GetSelectedEnttTransformMode();
    assert(mode & ENTT_TRANSFORM_ALL && "why do you call me?");
    assert(GetSelectedEnttId() != INVALID_ENTT_ID && "we must have some entity to be selected");


    const Vec2 mouseCurr = ToVec2(Sys_GetMousePos());
    const Vec2 mousePrev = { mouseCurr.x - (float)mouseDX, mouseCurr.y - (float)mouseDY };

    // find a position of the selected entity on the screen (pixel coords)
    const EntityID camId = g_pFacade->GetActiveCameraId();
    const Vec2    posScr = g_pFacade->WorldToScreen(camId, g_EditorState.enttOrigPos);

    // if we have some kind of translation
    if (mode & ENTT_TRANSFORM_TRANSLATION)
    {
        const Vec3 offset = GetSelectedEnttTransformOffset(mouseDX, mouseDY);

        // slide selected entity on the plane which parallel to the camera
        if (mode == ENTT_TRANSFORM_MOVE)
            Vec3Offset(g_EditorState.enttOffset, offset);

        //
        // move entity only along axis (NOTE: for Y-axis it is up/down)
        //
        else if (mode == ENTT_TRANSFORM_MOVE_X)
            g_EditorState.enttOffset.x += offset.x;

        else if (mode == ENTT_TRANSFORM_MOVE_Y)
            g_EditorState.enttOffset.y += offset.y;

        else if (mode == ENTT_TRANSFORM_MOVE_Z)
            g_EditorState.enttOffset.z += offset.z;

        //
        // slide entity on plane
        //
        else if (mode == ENTT_TRANSFORM_MOVE_XY)
        {
            g_EditorState.enttOffset.x += offset.x;
            g_EditorState.enttOffset.y += offset.y;
        }

        else if (mode == ENTT_TRANSFORM_MOVE_XZ)    // (horizontal plane)
        {
            g_EditorState.enttOffset.x += offset.x;
            g_EditorState.enttOffset.z += offset.z;
        }

        else if (mode == ENTT_TRANSFORM_MOVE_ZY)
        {
            g_EditorState.enttOffset.y += offset.y;
            g_EditorState.enttOffset.z += offset.z;
        }

        // set new position (orig pos + offset), and store this event into editor's history
        const Vec3 newPos = g_EditorState.enttOrigPos + g_EditorState.enttOffset;
        const CmdChangeVec3 cmd(CHANGE_ENTITY_POSITION, newPos);
        pPanels_->enttEditorController_.ExecCmd(&cmd);
    }

    else if (mode & ENTT_TRANSFORM_ROTATION)
    {
        // find an angle to rotate the entity by
        float x = mouseCurr.x - posScr.x;
        float y = posScr.y - mouseCurr.y;
        const float angleCurr = Math::AngleFromXY(x, y);

        x = mousePrev.x - posScr.x;
        y = posScr.y - mousePrev.y;
        const float anglePrev = Math::AngleFromXY(x, y);

        float angle = (angleCurr - anglePrev);

        // when SHIFT is pressed the rotation is slower
        if (g_pFacade->IsKeyPressed(KEY_SHIFT))
            angle *= 0.1f;

        // rotate the original quat by rotation quat (axis + angle)
        using namespace DirectX;
        const XMVECTOR  axis = ToXmVec(g_EditorState.enttRotAxis, 0.0f);
        const Vec4 rotByQuat = ToVec4(QuatRotAxis(axis, angle));

        // set new rotation quat and store this event into editor's history
        const CmdChangeVec4 cmd(CHANGE_ENTITY_ROTATION, rotByQuat);
        pPanels_->enttEditorController_.ExecCmd(&cmd);
    }

    else if (mode & ENTT_TRANSFORM_SCALE)
    {
        // if the current distance btw mouse and entity got bigger
        // than it was in the previous frame, then we SCALE UP the selected entity
        const Vec2 toMouseCurr = Vec2Sub(posScr, mouseCurr);
        const float distToMouseCurr = Vec2Length(toMouseCurr);

        const Vec2 toMousePrev = Vec2Sub(posScr, mousePrev);
        const float distToMousePrev = Vec2Length(toMousePrev);

        float scaleOffset = g_pFacade->GetDeltaTime();

        // make scaling to be faster when we DO NOT press SHIFT
        if (!g_pFacade->IsKeyPressed(KEY_SHIFT))
            scaleOffset *= 5.0f;

        // SCALE UP
        if (distToMouseCurr > distToMousePrev)
        {
            g_EditorState.enttScale += scaleOffset;
        }

        // SCALE DOWN 
        else
        {
            g_EditorState.enttScale -= scaleOffset;

            if (g_EditorState.enttScale <= 0.0f)
                g_EditorState.enttScale = 0.00001f;
        }

        // set new scale, and save this event into the history
        const CmdChangeFloat cmd(CHANGE_ENTITY_SCALE, g_EditorState.enttScale);
        pPanels_->enttEditorController_.ExecCmd(&cmd);
    }

    else
        LogErr(LOG, "uknown transformation mode: %d", mode);
}

//---------------------------------------------------------
// find an offset btw 2 points on the plane on which the selected entity is sliding:
// 1. intersection point of a ray for the prev mouse position
// 2. intersection point of a ray fro the curr mouse position
//---------------------------------------------------------
Vec3 UI_Editor::GetSelectedEnttTransformOffset(const int mouseDX, const int mouseDY)
{
    // convert mouse positions into rays in world
    const Vec2i mouseCurr = Sys_GetMousePos();
    const Vec2i mousePrev = { mouseCurr.x - mouseDX, mouseCurr.y - mouseDY };

    DirectX::XMVECTOR rayOrig0, rayDir0;
    DirectX::XMVECTOR rayOrig1, rayDir1;

    const EntityID camId = g_pFacade->GetActiveCameraId();
    g_pFacade->ScreenToWorld(camId, mousePrev.x, mousePrev.y, rayOrig0, rayDir0);
    g_pFacade->ScreenToWorld(camId, mouseCurr.x, mouseCurr.y, rayOrig1, rayDir1);

    // find 2 intersection points with the plane
    const Plane3d plane = { g_EditorState.planePoint, g_EditorState.planeNorm };
    float t = 0;
    Vec3 pi0;
    Vec3 pi1;
    eRayIntersectType type = RAY_NO_INTERSECT;

    type = IntersectRayPlane(ToVec3(rayOrig0), ToVec3(rayDir0), plane, t, pi0);
    assert(type != RAY_NO_INTERSECT);

    type = IntersectRayPlane(ToVec3(rayOrig1), ToVec3(rayDir1), plane, t, pi1);
    assert(type != RAY_NO_INTERSECT);


    Vec3 offset = Vec3Sub(pi1, pi0);

    // slow down the offset if SHIFT is pressed
    if (g_pFacade->IsKeyPressed(KEY_SHIFT))
        Vec3Scale(offset, 0.1f);

    return offset;
}

//---------------------------------------------------------
// Desc:  transform input vector using quaternion
// Args:  - Q:         quaternion
//        - invQ:      inversed quaternion
//        - inOutVec:  in/out vector to transform
//---------------------------------------------------------
inline void TransformVecWithQuat(
    const DirectX::XMVECTOR& Q,
    const DirectX::XMVECTOR& invQ,
    DirectX::XMVECTOR& inOutVec)
{
    // rotated_vector = inv_quat * orig_vec * quat; 
    inOutVec = DirectX::XMQuaternionMultiply(DirectX::XMQuaternionMultiply(invQ, inOutVec), Q);
}

//---------------------------------------------------------
// move the editor's camera forward/backward when rotate the mouse wheel;
// the farther camera is located from its look_at point
// the faster the camera moves along its direction vector
//---------------------------------------------------------
void UI_Editor::MoveEditorCameraForward(const bool bForward)
{
    const EntityID camId = g_pFacade->GetActiveCameraId();
    const Vec3    camPos = g_pFacade->GetCameraPos(camId);
    const Vec3    lookAt = g_pFacade->GetCameraLookAtPoint(camId);
    Vec3 rel = camPos - lookAt;
    const float camSpeed = Vec3Length(rel);

    // clamp the minimal dist from look_at to the camera
    if (camSpeed < 0.1f)
    {
        Vec3Normalize(rel);
        g_pFacade->SetCameraPos(camId, lookAt + rel * 0.101f);
        return;
    }

    const int dirFactor = (bForward) ? 15 : -15;
    const float step = g_pFacade->GetDeltaTime() * (camSpeed * dirFactor);

    g_pFacade->CameraWalk(camId, step);
}

//---------------------------------------------------------
// move the editor's camera, the offset is based on delta of mouse position
//---------------------------------------------------------
void UI_Editor::MoveEditorCamera(const int mouseDX, const int mouseDY)
{
    assert(mouseDX != 0 || mouseDY != 0);

    // camera's speed depends on distance from "look at" point to the camera
    const EntityID camId = g_pFacade->GetActiveCameraId();
    Vec3 camPos = g_pFacade->GetCameraPos(camId);
    Vec3 lookAt = g_pFacade->GetCameraLookAtPoint(camId);

    const Vec3 rel = camPos - lookAt;
    const float cameraSpeed = Vec3Length(rel) * g_pFacade->GetDeltaTime();

    // move the camera
    g_pFacade->CameraStrafe(camId, -(float)mouseDX * cameraSpeed);
    g_pFacade->CameraMoveUp(camId, +(float)mouseDY * cameraSpeed);

    // move the look_at point
    camPos = g_pFacade->GetCameraPos(camId);
    lookAt = camPos - rel;
    g_pFacade->SetCameraLookAtPoint(camId, lookAt);
}

//---------------------------------------------------------
// rotate the editor's camera around the "look at" point;
// the rotation angles are based on delta of mouse position
//---------------------------------------------------------
void UI_Editor::RotateEditorCamera(const int mouseDX, const int mouseDY)
{
    assert(mouseDX != 0 || mouseDY != 0);

    using namespace DirectX;

    const EntityID camId = g_pFacade->GetActiveCameraId();
    const Vec3    camPos = g_pFacade->GetCameraPos(camId);
    const Vec3    lookAt = g_pFacade->GetCameraLookAtPoint(camId);
    const Vec3       rel = lookAt - camPos;
    XMVECTOR      relPos = { rel.x, rel.y, rel.z };
    const float       dt = g_pFacade->GetDeltaTime();

    // use only relative position, so we will rotate the camera properly
    g_pFacade->SetCameraPos(camId, rel);   

    // rotate the camera's "right" vector around Y-axis
    const float yaw = (float)mouseDX * dt;
    const XMVECTOR Q1 = QuatRotAxis({ 0,1,0 }, yaw);
    XMVECTOR R = g_pFacade->GetCameraRightVec(camId);
    TransformVecWithQuat(Q1, XMQuaternionConjugate(Q1), R);
    g_pFacade->SetCameraRightVec(camId, R);

    // Q2 - rotation around the "right" vector of the camera
    // Q - combined rotation around Y-axis and the "right" vector
    const float pitch = (float)mouseDY * dt;
    const XMVECTOR Q2 = QuatRotAxis(R, pitch);
    const XMVECTOR Q  = QuatMul(Q1, Q2);

    // calc new position of the camera
    g_pFacade->RotateEnttByQuat(camId, ToVec4(Q));              // rotate the camera around itself
    TransformVecWithQuat(Q, XMQuaternionConjugate(Q), relPos);
    g_pFacade->SetCameraPos(camId, lookAt - ToVec3(relPos));
}

//==================================================================================

bool UI_Editor::IsSceneWndHovered() const
{
    return g_EditorState.bSceneViewportIsHovered;
}

void UI_Editor::SetSelectedEntt(const EntityID id)
{
    pPanels_->enttEditorController_.SetSelectedEntt(id);
}

EntityID UI_Editor::GetSelectedEnttId() const
{
    return g_EditorState.selectedEnttId;
}

bool UI_Editor::IsAnyEnttSelected() const
{
    return (g_EditorState.selectedEnttId != INVALID_ENTT_ID);
}

//
// gizmo stuff
//
void UI_Editor::SetGizmoOperation(const int op)
{
    g_EditorState.gizmoOperation = op;
}

void UI_Editor::SetGizmoClicked(const bool isClicked)
{
    g_EditorState.isGizmoClicked = isClicked;
}

bool UI_Editor::IsGizmoHovered() const
{
    return g_EditorState.isGizmoHovered;
}

void UI_Editor::UseSnapping(const bool onOff)
{
    g_EditorState.useSnapping = onOff;
}

//-------------------------------------------------------

void UI_Editor::ToggleCameraNoClip()
{
    g_EditorState.bCameraNoClip = ~g_EditorState.bCameraNoClip;
}

bool UI_Editor::IsCameraNoClip(void) const
{
    return g_EditorState.bCameraNoClip;
}

// setup visibility of the mouse cursor (hide it in the game mode)
void UI_Editor::ShowCursor(const bool state)
{
    g_EditorState.bSysCursorVisible = state;
}

// is the mouse cursor currently visible?
bool UI_Editor::IsCursorVisible(void) const
{
    return g_EditorState.bSysCursorVisible;
}

// if non-zero value is return then we have chosen some transformation mode
eEnttTransformMode UI_Editor::GetSelectedEnttTransformMode(void) const
{
    return g_EditorState.enttTransformMode;
}

void UI_Editor::GetSelectedEnttOrigTransform(Vec3& pos, Vec4& rotQuat, float& scale)
{
    pos = g_EditorState.enttOrigPos;
    rotQuat = g_EditorState.enttOrigRotQuat;
    scale = g_EditorState.enttOrigScale;
}

//---------------------------------------------------------
// render a window where we can select a model (file) for importing
// into internal asset model format
//---------------------------------------------------------
void UI_Editor::ShowWndModelImport()
{
    if (pModelImporter_ == nullptr)
        pModelImporter_ = NEW UI_ModelImporter();

    assert(pModelImporter_ != nullptr);

    // if we closed a window or finished importing
    if (!pModelImporter_->Render())
        SafeDelete(pModelImporter_);
}


} // namespace
