#include "sys.h"
#include "sys_state.h"
#include <UI/Editor/UICommon/ui_ed_state.h>


// get the mouse cursor current position
Vec2i Sys_GetMousePos()
{
    return Core::g_SysState.mousePos;
}

// is the engine in the game mode?
bool Sys_IsGameMode()
{
    return !Core::g_SysState.isEditorMode;
}

// get current size of the window
Vec2i Sys_GetWndSize()
{
    return Core::g_SysState.wndSize;
}

// get current values of frames per-second
int Sys_GetFps()
{
    return Core::g_SysState.fps;
}

// get duration in seconds of the previous frame
float Sys_GetDeltaTime()
{
    return Core::g_SysState.deltaTime;
}

// get duration in milliseconds of the previous frame
float Sys_GetFrameTimeMs()
{
    return Core::g_SysState.deltaTime * 0.001f;
}

// get time passed since the start of the application
float Sys_GetGameTime()
{
    return Core::g_SysState.gameTime;
}

// get position of the currently active camera
Vec3 Sys_GetCameraPos()
{
    return Core::g_SysState.cameraPos;
}

// get look direction of the currently active camera
Vec3 Sys_GetCameraDir()
{
    return Core::g_SysState.cameraDir;
}

// Ed - editor
// get an ID of currently selected entity (in the editor);
// return 0 if no entity is selected
EntityID Sys_EdGetSelectedEnttId()
{
    return Editor::g_EditorState.selectedEnttId;
}

// Ed - editor
// get the currently selected transformation mode for the selected entity
eEnttTransformMode Sys_EdGetSelectedEnttTransformMode()
{
    return Editor::g_EditorState.enttTransformMode;
}

// Ed - editor
// get original position of the selected entity
Vec3 Sys_EdGetSelectedEnttOrigPos()
{
    return Editor::g_EditorState.enttOrigPos;
}

// Ed - editor
// get current position of the selected entity
Vec3 Sys_EdGetSelectedEnttCurrPos()
{
    const Vec3& pos = Editor::g_EditorState.enttOrigPos;
    const Vec3& off = Editor::g_EditorState.enttOffset;

    return Vec3(pos.x+off.x, pos.y+off.y, pos.z+off.z);
}
