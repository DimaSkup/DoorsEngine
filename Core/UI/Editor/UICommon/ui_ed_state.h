// =================================================================================
// Filename:     ui_ed_state.h
// Description:  editor states container
// 
// Created:      07.02.25  by DimaSkup
// =================================================================================
#pragma once

#include <types.h>
#include <math/vec2.h>
#include <math/vec3.h>
#include <math/vec4.h>

namespace Editor
{


struct EditorState
{
    // flags to show windows
    uint32 showWndEngineOptions         : 1 = false;
    uint32 showWndEnttCreation          : 1 = false;
    uint32 showWndEnttsList             : 1 = true;
    uint32 showWndEnttProperties        : 1 = true;
    uint32 showWndImportModels          : 1 = false;
    uint32 showWndImportSound           : 1 = false;
    uint32 showWndModelScreenshot       : 1 = false;

    uint32 showWndModelsBrowser         : 1 = false;
    uint32 showWndTexturesBrowser       : 1 = true;
    uint32 showWndMaterialsBrowser      : 1 = true;
    uint32 bSceneViewportIsHovered      : 1 = false;
    uint32 bCameraNoClip                : 1 = false;    // "no_clip" but in the editor

    // browsers stuff
    uint32 bNeedUpdateMatBrowserIcons   : 1 = false;    // we recalc the layout of browser when we do some move/resize of the browser's window, or zooming icons, etc.
    uint32 bNeedUpdateTexBrowserIcons   : 1 = false;  

    uint32 bSysCursorVisible            : 1 = true;     // the mouse cursor is visible by default

#if 0
    // selected entity transformation
    uint32 bEnttGrab                    : 1 = false;    // toggle G to grab/move selected entity
    uint32 bEnttRotate                  : 1 = false;    // toggle R to rotate selected entity
    uint32 bEnttScale                   : 1 = false;    // toggle S to scale selected entity
#endif

    // gizmo stuff
    uint32 useSnapping                  : 1 = false;    // use stride by some fixed value when we transform with guizmo or with fields
    uint32 isGizmoHovered               : 1 = false;    // is any gizmo manipulator is hovered by a mouse
    uint32 isGizmoClicked               : 1 = false;    // is any gizmo manipulator is clicked by a mouse

    EntityID           selectedEnttId = 0;                        // id of entity which is currently selected in the editor (if 0 then no entity is selected)

    // WTF:     when begin transformation of selected entity we have to store its initial transformation
    //          so we will be able to switch between modes and start from the responsible NOT modified value
    // EXAMPLE: we grab and move entity, but didn't apply it and switch to rotation, so we
    //          will use initial position (not modified) and place entity at exact place where
    //          it was before translation
    eEnttTransformMode enttTransformMode = ENTT_TRANSFORM_NONE;
    Vec3  enttOrigPos;
    Vec4  enttOrigRotQuat;
    float enttOrigScale;

    // temp transformation
    Vec3  enttOffset;
    Vec3  enttRotAxis;       // rotate entity around this axis
    float enttScale;

    // entity slides (when we translate it) on the plane 
    Vec3 planePoint;
    Vec3 planeNorm;


    float snapTranslationX = 0.1f;
    float snapTranslationY = 0.1f;
    float snapTranslationZ = 0.1f;

    // rotation in degrees
    uint8 snapRotationX = 45;
    uint8 snapRotationY = 45;
    uint8 snapRotationZ = 45;

    float snapScaleX = 0.1f;
    float snapScaleY = 0.1f;
    float snapScaleZ = 0.1f;

    // current snapping values (are changed when we select any gizmo type: translation, rotation, scale)
    float snapX = 0;
    float snapY = 0;
    float snapZ = 0;

    int gizmoOperation = -1;       // none gizmo operation is chosen
    int gizmoMode      = 1;        // world model
};

//=========================================================
// GLOBAL instance of the editor's states container
//=========================================================
extern EditorState g_EditorState;


//=========================================================
// specific helper structures
//=========================================================

#if 0
// store here your data from "model import" window
struct ImportModelWndData
{
    char modelName[MAX_LEN_MODEL_NAME]{ '\0' };
    char filePath[1024]{L'\0'};
};
#endif

} // namespace UI
