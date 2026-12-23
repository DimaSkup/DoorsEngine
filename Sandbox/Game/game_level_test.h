// 25.04.2026 by DimaSkup
#pragma once

#include "game_level_base.h"

namespace Game
{

class GameLevelTest : public GameLevelBase
{
public:
    virtual bool OnInit(const char* levelName,
                        Core::Engine* pEngine,
                        EventMgr* pEventMgr) override;

    virtual bool OnUpdate(const float dt, const float gameTime) override;
    virtual bool OnStop() override;

    virtual void OnMouseEvent()    override;
    virtual void OnKeyboardEvent() override;

private:
    // sounds related stuff
    HANDLE eventStepLDone = nullptr;
};

}
