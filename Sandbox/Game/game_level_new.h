#pragma once

#include "game_level_base.h"

namespace Game
{

class GameLevelNew : public GameLevelBase
{
public:
    virtual bool OnInit(const char* levelName,
                        Core::Engine* pEngine,
                        EventMgr* pEventMgr) override;

    virtual bool OnUpdate(const float dt, const float gameTime) override;
    virtual bool OnStop() override;

    virtual void OnMouseEvent() override;
    virtual void OnKeyboardEvent() override;

private:
    void UpdatePlayerActions(const float dt);
};


} // namespace
