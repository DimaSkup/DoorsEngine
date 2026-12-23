// 25.04.2026 by DimaSkup
#pragma once

#include <Core/Engine/engine.h>
#include <ECS/Entity/entity_mgr.h>
#include "event_mgr.h"

namespace Game
{

// abstract base class for all the game levels
class GameLevelBase
{
public:
    virtual bool OnInit(
        const char* levelName,
        Core::Engine* pEngine,
        EventMgr* pEventMgr) = 0;

    virtual bool OnUpdate(const float dt, const float gameTime) = 0;

    virtual bool OnStop() = 0;

    virtual void OnMouseEvent() = 0;
    virtual void OnKeyboardEvent() = 0;


    const char* GetLevelName() const { return levelName_; }

protected:
    Core::Engine*   pEngine_   = nullptr;
    EventMgr*       pEventMgr_ = nullptr;
    ECS::EntityMgr* pEnttMgr_  = nullptr;

    float deltaTime_ = 0;
    float gameTime_ = 0;

    char levelName_[32];
};

} // namespace
