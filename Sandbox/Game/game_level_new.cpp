#include "../Common/pch.h"
#include "game_level_new.h"


namespace Game
{

//---------------------------------------------------------
// Desc:  initialize this level
//---------------------------------------------------------
bool GameLevelNew::OnInit(const char* levelName,
                          Core::Engine* pEngine,
                          EventMgr* pEventMgr)
{
    assert(levelName && levelName[0] != '\0');
    assert(strlen(levelName) < sizeof(levelName_));
    assert(pEngine);
    assert(pEngine->GetECS());
    assert(pEventMgr);

    // store a name of this level
    strcpy(levelName_, levelName);

    pEngine_ = pEngine;
    pEnttMgr_ = pEngine->GetECS();
    pEventMgr_ = pEventMgr;

    return true;
}

//---------------------------------------------------------
// Desc:  update the game level
// Args:  dt       - delta time
//        gameTime - time passed since the start of the game session
//---------------------------------------------------------
bool GameLevelNew::OnUpdate(const float dt, const float gameTime)
{
    deltaTime_ = dt;
    gameTime_ = gameTime;

    //UpdatePlayerActions(dt);

    return true;
}

//---------------------------------------------------------
// Desc:  stop all the life on the level (sounds, simulations, etc.)
//---------------------------------------------------------
bool GameLevelNew::OnStop()
{
    return true;
}

//---------------------------------------------------------
// Desc:  handle input from mouse
//---------------------------------------------------------
void GameLevelNew::OnMouseEvent()
{
}


//---------------------------------------------------------
// Desc:  handle input from keyboard
//---------------------------------------------------------
void GameLevelNew::OnKeyboardEvent()
{
}


} // namespace
