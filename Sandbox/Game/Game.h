#pragma once
#include <types.h>
#include <Core/Engine/engine.h>
#include "game_level_base.h"


// to make life easier...
#define Game CGame::Instance()

class CGame
{
private:
    CGame() {}

    // copy constructor and assignment is prohibited
    CGame(const CGame&);
    CGame& operator= (const CGame&);

public:
    // this is a singleton
    static CGame* Instance();

    ~CGame();

    bool Init(Core::Engine* pEngine);

    void ProcessInput();
    bool Update(const float dt, const float gameTime);

    // handle input
    void HandleTriggers(const float dt, const float gameTime);

    EventMgr* GetEventMgr() { return &eventMgr_; }
    ECS::EntityMgr* GetECS() { return pEnttMgr_; }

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
