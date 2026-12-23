// 25.04.2026 by DimaSkup
#include "../Common/pch.h"
#include "game_level_test.h"
#include "event_handlers.h"
#include <Core/Sound/sound_mgr.h>
#include <Core/Sound/sound.h>


namespace Game
{

//---------------------------------------------------------
// Desc:  initialize this level
//---------------------------------------------------------
bool GameLevelTest::OnInit(
    const char* levelName,
    Core::Engine* pEngine,
    EventMgr* pEventMgr)
{
    return true;
}

//---------------------------------------------------------
// Desc:  update the game level
// Args:  dt       - delta time
//        gameTime - time passed since the start of the game session
//---------------------------------------------------------
bool GameLevelTest::OnUpdate(const float dt, const float gameTime)
{
    return true;
}

//---------------------------------------------------------
// Desc:  stop all the life on the level (sounds, simulations, etc.)
//---------------------------------------------------------
bool GameLevelTest::OnStop()
{
    return true;
}

//---------------------------------------------------------
// Desc:  handle input from mouse
//---------------------------------------------------------
void GameLevelTest::OnMouseEvent()
{
   
}

//---------------------------------------------------------
// Desc:  handle input from keyboard
//---------------------------------------------------------
void GameLevelTest::OnKeyboardEvent()
{
    
}

} // namespace
