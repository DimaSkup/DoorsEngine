// =================================================================================
// Filename:      Engine.h
// Description:   this class is responsible for initialization and running
//                all the main parts of the engine.
// 
// Created:       05.10.22
// =================================================================================
#pragma once


#include "../CoreCommon/sys_state.h"
#include "event_listener.h"

// input
#include "../Input/inputmanager.h"
#include "../Input/keyboard.h"
#include "../Input/mouse.h"

// cpu/times
//#include "../Timers/cpuclass.h"
#include <timer.h>

// graphics stuff
#include "../Mesh/material_mgr.h"
#include "../Render/CGraphics.h"

// ui
#include "../ImGui/imgui_layer.h"
#include "../UI/Editor/ui_editor.h"

// from the Render module
#include "Render/CRender.h"

// from the ECS module: Entity-Component-System
#include <ECS/Entity/entity_mgr.h>

#include <Core/Collision/collisions.h>


namespace Core
{

class Engine : public EventListener
{
public:
    Engine();
    ~Engine();

    // restrict a copying of this class instance
    Engine(const Engine& obj) = delete;
    Engine& operator=(const Engine& obj) = delete;


    // initializes the private members for the Engine class
    void Init(HINSTANCE hInstance, HWND hwnd);

    void BindRender(Render::CRender* pRender);
    void BindECS(ECS::EntityMgr* pEnttMgr);
    bool BindBindlessTextures(const char* configPath);


    void ProcessInput();
    
    // update the state of the engine/game for the current frame
    void Update(const float deltaTime, const float gameTime);

    void UpdateRenderTimingStat(SysState& sysState);

    void CalculateFrameStats();            // measure the number of frames being rendered per second (FPS)
    void RenderFrame();                    // do all the rendering onto the screen
    void RenderInEditorMode();
    void RenderInGameMode();
    void RenderUI();

    void SwitchGpuMetricsCollection(const bool onOff);

    // switch game/editor mode (we will use this flag to define if we need to switch)
    bool                    IsGameMode()     const { return !g_SysState.isEditorMode; }
    bool                    IsPaused()       const { return isPaused_; }
    bool                    IsExit()         const { return isExit_; }
    void                    DoExit()               { isExit_ = true; }


                            
    // inline getters       
    ECS::EntityMgr*         GetECS()               { return pEnttMgr_; }
    Render::CRender*        GetRender()            { return pRender_; }
                            
    HWND                    GetHWND()        const { return hwnd_; }
    HINSTANCE               GetInstance()    const { return hInstance_; }
    CGraphics&              GetGraphics()          { return graphics_; }
    Render::D3DClass&       GetD3D()               { return pRender_->GetD3D(); }
    const Render::D3DClass& GetD3D()         const { return pRender_->GetD3D(); }
    Vec2i                   GetWndSize()     const { return GetD3D().GetWndSize(); }

    SysState&               GetSysState()          { return g_SysState; }
    Keyboard&               GetKeyboard()          { return keyboard_; }
    Mouse&                  GetMouse()             { return mouse_; }
    Collisions*             GetCollision()         { return &collisions_; }
    const EngineConfigs&    GetConfigs()     const { return engineCfg_; }
    Editor::UI_Editor*      GetEditor()            { return pEditor_; }

    void ShowSysCursor(const bool state);

    void SetFullscreenInGameMode(const bool state);
    bool IsFullscreenInGameMode(void) const;

    void LockFrustumCulling(const bool onOff);
    bool IsLockedFrustumCulling(void) const;

    void EnableRenderingDebugStuff(const bool onOff);

    // event listener methods implementation
    virtual void EventActivate            (const APP_STATE state) override;
    virtual void EventWindowMove          (HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) override;
    virtual void EventWindowResize        (HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) override;
    virtual void EventWindowSizing        (HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) override;
    virtual void EventKeyboard            (HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) override;
    virtual void EventMouse               (HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) override;

    void SwitchToEditorMode();
    void SwitchToGameMode();

private:
    void HandleEditorEventKeyboard();
    void HandleEditorEventMouse();
    void TurnOnClipCursorMode(HWND hwnd);

private:
    HWND      hwnd_         = NULL;             // main window handle
    HINSTANCE hInstance_    = NULL;             // application instance handle

    uint32    isFullscreenInGameMode_ : 1 = true;
    uint32    isPaused_               : 1 = false;    // defines if the engine/game is currently paused
    uint32    isExit_                 : 1 = false;    // are we going to exit?
    uint32    isMinimized_            : 1 = false;    // is the window minimized?
    uint32    isMaximized_            : 1 = true;     // is the window maximized?
    uint32    isResizing_             : 1 = false;    // are we resizing the window?

    float deltaTime_ = 0.0f;         // the time since the previous frame

    std::string windowTitle_{ "" };             // window title/caption

    //CpuClass            cpu_;                 // cpu usage counter

    InputManager        inputMgr_;
    Keyboard            keyboard_;              // represents a keyboard device
    Mouse               mouse_;                 // represents a mouse device
    CGraphics           graphics_;              // rendering system

    MouseEvent          mouseEvent_;            // the current mouse event
    ImGuiLayer          imGuiLayer_;
    Collisions          collisions_;

    EngineConfigs       engineCfg_;     // configs are loaded by itself (look at its constructor)

    ECS::EntityMgr* pEnttMgr_ = nullptr;
    ECS::IECSFacade* pIECSFacade_ = nullptr;
    Render::CRender* pRender_ = nullptr;

    Editor::IFacadeEngineToUI* pFacadeEngineToEditor_ = nullptr;   // a facade to use engine's stuff in the editor
    Editor::UI_Editor* pEditor_ = nullptr;


    // window's zone width/height
    UINT windowWidth_   = 0;
    UINT windowHeight_  = 0;

    // client's zone width/height
    UINT clientWidth_   = 0;
    UINT clientHeight_ = 0;
};


//==================================================================================
// INLINE FUNCTIONS
//==================================================================================
inline void Engine::SetFullscreenInGameMode(const bool state)
{
    isFullscreenInGameMode_ = state;
}

inline bool Engine::IsFullscreenInGameMode() const
{
    return isFullscreenInGameMode_;
}

inline void Engine::LockFrustumCulling(const bool onOff)
{
    graphics_.LockFrustumCulling(onOff);
}

inline bool Engine::IsLockedFrustumCulling(void) const
{
    return graphics_.IsLockedFrustumCulling();
}

} // namespace
