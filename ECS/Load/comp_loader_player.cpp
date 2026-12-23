/*********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_player.cpp
    Desc:     functional for loading ECS component: Player

    Created:  03.04.2026  by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "comp_loader_player.h"
#include <parse_helpers.h>
#pragma warning (disable : 4996)

namespace ECS
{

//---------------------------------------------------------
// private helpers (forward declarations)
//---------------------------------------------------------
void AddWeapon(const char* buf,
               const EntityID playerId,
               const uint wpnSlot,
               EntityMgr* pEnttMgr);

//---------------------------------------------------------
// Desc:  read player's params from a file
//        and bind a Player component to the player :)
//---------------------------------------------------------
void ComponentLoaderPlayer::Load(const char* filepath, EntityMgr* pEnttMgr)
{
    assert(filepath && filepath[0] != '\0');
    assert(pEnttMgr);

    int count = 0;
    char buf[128];
    char key[32];

    NameSystem&           nameSys = pEnttMgr->nameSys_;
    HierarchySystem& hierarchySys = pEnttMgr->hierarchySys_;
    InventorySystem& inventorySys = pEnttMgr->inventorySys_;

    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);


    // add some components to the 'player' entity and setup them
    const EntityID playerId = nameSys.GetIdByName("player");
    if (playerId == INVALID_ENTT_ID)
        LogFatal(LOG, "you must create a player first!");

    pEnttMgr->AddInventoryComponent(playerId);
    pEnttMgr->AddPlayerComponent(playerId);

    //
    // read player's params
    //
    PlayerSystem& player = pEnttMgr->playerSys_;

    while (fgets(buf, sizeof(buf), fp))
    {
        // skip comment
        if (buf[0] == ';')
            continue;

        if (!isalpha(buf[0]))
            continue;


        count = sscanf(buf, "%s", key);
        assert(count == 1);

        // add player's child entity: weapon_0
        if (strcmp(key, "weapon_0") == 0)
        {
            const uint wpnSlot = 0;
            AddWeapon(buf, playerId, wpnSlot, pEnttMgr);
        }

        // add player's child entity: weapon_1
        else if (strcmp(key, "weapon_1") == 0)
        {
            const uint wpnSlot = 1;
            AddWeapon(buf, playerId, wpnSlot, pEnttMgr);
        }

        // add player's child entity: weapon_2
        else if (strcmp(key, "weapon_2") == 0)
        {
            const uint wpnSlot = 2;
            AddWeapon(buf, playerId, wpnSlot, pEnttMgr);
        }

        else if (strcmp(key, "active_weapon") == 0)
        {
            char activeWpnName[MAX_LEN_ENTT_NAME];
            count = sscanf(buf, "%s %s", key, activeWpnName);
            assert(count == 2);

            player.SetActiveWeaponId(nameSys.GetIdByName(activeWpnName));
        }

        // setup a flashlight
        else if (strcmp(key, "flashlight") == 0)
        {
            char flashlightName[MAX_LEN_ENTT_NAME];
            count = sscanf(buf, "%s %s", key, flashlightName);
            assert(count == 2);

            const EntityID flashlightId = nameSys.GetIdByName(flashlightName);
            player.SetFlashlight(flashlightId);
        }

        // add player's child entity: camera
        else if (strcmp(key, "camera") == 0)
        {
            // get camera entt and bind it to the player
            char cameraName[MAX_LEN_ENTT_NAME];
            count = sscanf(buf, "%s %s", key, cameraName);
            assert(count == 2);

            const EntityID camId = nameSys.GetIdByName(cameraName);
            player.SetCamera(camId);
        }

        else if (strcmp(key, "speed_walk") == 0)
        {
            float speed = -1;
            ReadFloat(buf, "speed_walk %f", &speed);
            player.SetSpeed(SPEED_WALK, speed);
            player.SetSpeed(SPEED_CURR, speed);
        }

        else if (strcmp(key, "speed_run") == 0)
        {
            float speed = -1;
            ReadFloat(buf, "speed_run %f", &speed);
            player.SetSpeed(SPEED_RUN, speed);
        }

        else if (strcmp(key, "speed_crawl") == 0)
        {
            float speed = -1;
            ReadFloat(buf, "speed_crawl %f", &speed);
            player.SetSpeed(SPEED_CRAWL, speed);
        }

        else if (strcmp(key, "speed_noclip") == 0)
        {
            float speed = -1;
            ReadFloat(buf, "speed_noclip %f", &speed);
            player.SetSpeed(SPEED_FREE_FLY, speed);
        }

        else if (strcmp(key, "offset_y") == 0)
        {
            float offsetY = 0;
            ReadFloat(buf, "offset_y %f", &offsetY);
            player.SetOffsetOverTerrain(offsetY);       // eye height
        }

        else if (strcmp(key, "jump_height") == 0)
        {
            float h = 0;
            ReadFloat(buf, "jump_height %f", &h);
            player.SetJumpMaxHeight(h);
        }

        else if (strcmp(key, "start_in_noclip") == 0)
        {
            int bStartInNoClip = 0;
            ReadInt(buf, "start_in_noclip %d", &bStartInNoClip);
            player.SetFreeFlyMode((bool)bStartInNoClip);
        }

        else if (strcmp(key, "player_init_pos") == 0)
        {
            float px, py, pz;
            count = sscanf(buf, "player_init_pos %f %f %f", &px, &py, &pz);
            assert(count == 3);
            pEnttMgr->PushEvent(EventTranslate(playerId, px, py, pz));
        }
    };

    fclose(fp);
}

//---------------------------------------------------------
// add a weapon into player's arsenal
//---------------------------------------------------------
void AddWeapon(const char* buf,
               const EntityID playerId,
               const uint wpnSlot,
               EntityMgr* pEnttMgr)
{
    assert(buf && buf[0] != '\0');
    assert(pEnttMgr);

    char wpnEnttName[MAX_LEN_ENTT_NAME];
    char key[32];

    // get weapon's entity name
    int count = sscanf(buf, "%s %s", key, wpnEnttName);
    assert(count == 2);

    const EntityID wpnId = pEnttMgr->nameSys_.GetIdByName(wpnEnttName);
    if (wpnId == INVALID_ENTT_ID)
    {
        LogFatal(LOG, ERR_NO_ENTT_BY_NAME, wpnEnttName);
    }

    // add to player's arsenal
    pEnttMgr->inventorySys_.AddItem(playerId, wpnId);
    pEnttMgr->playerSys_.BindWeapon(wpnSlot, wpnId);
}

} // namespace

