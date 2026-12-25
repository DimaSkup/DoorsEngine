#include "../Common/pch.h"
#include "game_level_new.h"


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
    Keyboard& keyboard = pEngine_->GetKeyboard();
    EventData eventData;
    Vec3 playerMoveDir = { 0,0,0 };

    // go through each currently pressed key and handle related events
    for (const eKeyCodes code : keyboard.GetPressedKeysList())
    {
        memset(&eventData, 0, sizeof(EventData));

        switch (code)
        {
            // switch weapon
            case KEY_1:
            case KEY_2:
            case KEY_3:
            case KEY_4:
            case KEY_5:
            case KEY_6:
            case KEY_7:
            case KEY_8:
            case KEY_9:
            {
                if (keyboard.WasPressedBefore(code))
                    break;

                // define a weapon index (slot)
                eventData.ix = code - KEY_1;

                // exec switch
                pEventMgr_->PostEvent("player_switch_weapon", NO_DELAY, &eventData);
                break;
            }
            case KEY_SHIFT:
            {
                // set player is running
                eventData.ix = true;
                pEventMgr_->PostEvent("player_run", NO_DELAY, &eventData);
                break;
            }
            case KEY_A:
            {
                playerMoveDir.x -= 1.0f;
                break;
            }
            case KEY_D:
            {
                playerMoveDir.x += 1.0f;
                break;
            }
            case KEY_L:
            {
                // switch the flashlight
                if (!keyboard.WasPressedBefore(KEY_L))
                    pEventMgr_->PostEvent("toggle_flashlight", NO_DELAY, NO_ADDITIONAL_DATA);
                break;
            }
            case KEY_R:
            {
                if (!keyboard.WasPressedBefore(KEY_R))
                    pEventMgr_->PostEvent("player_reload_weapon", NO_DELAY, NO_ADDITIONAL_DATA);
                break;
            }
            case KEY_S:
            {
                playerMoveDir.z -= 1.0f;
                break;
            }
            case KEY_W:
            {
                playerMoveDir.z += 1.0f;
                break;
            }
            case KEY_Z:
            {
                // move down when free fly (no_clip)
                if (pEnttMgr_->playerSys_.IsFreeFlyMode())
                    playerMoveDir.y -= 1.0f;
                break;
            }
            case KEY_SPACE:
            {
                if (pEnttMgr_->playerSys_.IsFreeFlyMode())
                    playerMoveDir.y += 1.0f;

                else
                    pEventMgr_->PostEvent("player_jump", NO_DELAY, NO_ADDITIONAL_DATA);
                
                break;
            }
        }
    }

    // if player moves in some direction...
    if (Vec3Dot(playerMoveDir, playerMoveDir) > 0)
    {
        EventData data;
        data.fx = playerMoveDir.x;
        data.fy = playerMoveDir.y;
        data.fz = playerMoveDir.z;
        pEventMgr_->PostEvent("player_move", NO_DELAY, &data);
    }

    //-------------------------------------------

    // handle released keys
    while (int key = keyboard.ReadReleasedKey())
    {
        switch (key)
        {
            case KEY_SHIFT:
            {
                // set player stop running (switch to walking mode)
                eventData.ix = false;
                pEventMgr_->PostEvent("player_run", NO_DELAY, &eventData);
                break;
            }
        }
    }
}
