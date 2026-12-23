// =================================================================================
// Filename:      App.h
// Description:   the application main class where everything starts
// 
// Created:       19.01.25  by DimaSkup
// =================================================================================
#pragma once

// core stuff
#include <Core/Engine/event_handler.h>
#include <Core/Engine/engine.h>
#include <Core/Window/window_container.h>
//#include "Engine/engine_configs.h"

#include "Game.h"


namespace Game
{

class App
{
public:
    App();
    ~App();

    void Init();
    void Run();
    void Update(const float deltaTime, const float gameTime);
    void Render();
    void Close();

    bool InitWindow();
    void InitEngine();
    bool InitRender();
    bool InitGUI   (ID3D11Device* pDevice, const int wndWidth, const int wndHeight);

private:
    HINSTANCE hInstance_ = GetModuleHandle(NULL);

    Game                   game_;
    Core::Engine           engine_;
    ECS::EntityMgr         entityMgr_;

    HWND                   mainHWND_;
   
    Core::EventHandler     eventHandler_;
    Core::WindowContainer  wndContainer_;
};

} // namespace Game
