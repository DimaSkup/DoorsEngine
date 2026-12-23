#pragma once
#include <types.h>
#include <Core/Engine/engine.h>
#include "game_level_base.h"


namespace Game
{

class Game
{
public:
    Game() {}
    ~Game();

    bool Init(Core::Engine* pEngine);

    void ProcessInput();
    bool Update(const float dt, const float gameTime);

    // handle input
    void HandleTriggers(const float dt, const float gameTime);

private:
    void HandleGameEventMouse();
    void HandleGameEventKeyboard();

    void RegEvents();
    void InitLua();

private:
    Core::Engine*   pEngine_    = nullptr;
    GameLevelBase*  pCurrLevel_ = nullptr;
    ECS::EntityMgr* pEnttMgr_   = nullptr;

    EventMgr eventMgr_;

    float deltaTime_ = 0;
    float gameTime_ = 0;
};

} // namespace
