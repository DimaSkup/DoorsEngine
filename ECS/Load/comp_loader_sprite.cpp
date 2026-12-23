/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_sprite.cpp
    Desc:     functional for loading ECS component: Sprite (2d sprites)

    Created:  02.04.2026  by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "../Common/i_ecs_facade.h"
#include "comp_loader_sprite.h"
#include <parse_helpers.h>

#pragma warning (disable : 4996)


namespace ECS
{

//---------------------------------------------------------
// internal helper structures
//---------------------------------------------------------
struct SpriteInitParams
{
    char textureName[MAX_LEN_TEX_NAME];      // which texture to use for this sprite
    float translucency;                      // sprite's translucency
    int top, left;                           // position on screen (in pixels)
    int width, height;                       // size on screen (in pixels)
};

//---------------------------------------------------------
// Desc:  load sprites declarations from a file
//        and the Sprite component to related entities
//---------------------------------------------------------
void ComponentLoaderSprite::Load(const char* filepath, EntityMgr* pEnttMgr)
{
    assert(filepath && filepath[0] != '\0');
    assert(pEnttMgr);

    int count = 0;
    char buf[128];
    char enttName[MAX_LEN_ENTT_NAME];
    SpriteInitParams params;

    // we built our UI layout according these dimensions,
    // so for another window/screen sizes we scale them
    constexpr int baseWndWidth = 1600;
    constexpr int baseWndHeight = 900;

    IECSFacade* pFacade = pEnttMgr->GetFacade();
    const Vec2 wndSz = ToVec2(pFacade->GetWndSizeFullscreen());
    const Vec2 ratio = { wndSz.w / (float)baseWndWidth,
                         wndSz.h / (float)baseWndHeight };

    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);


    // read declaration of each sprite
    while (fgets(buf, sizeof(buf), fp))
    {
        // skip a comment
        if (buf[0] == ';')
            continue;

        // expect beginning of a declaration...
        if (strncmp(buf, "sprite", 6) != 0)
            continue;


        count = sscanf(buf, "sprite %s", enttName);
        assert(count == 1);

        const EntityID spriteId = pEnttMgr->nameSys_.GetIdByName(enttName);
        if (spriteId == INVALID_ENTT_ID)
            LogFatal(LOG, "%s%s", ERR_NO_ENTT_BY_NAME, enttName);

        //-----------------------------

        memset(&params, 0, sizeof(params));

        FileReadStr  (fp, "texture",       params.textureName);
        FileReadFloat(fp, "translucency", &params.translucency);
        FileReadInt  (fp, "top",          &params.top);
        FileReadInt  (fp, "left",         &params.left);

        FileReadInt  (fp, "width",        &params.width);
        FileReadInt  (fp, "height",       &params.height);

        // adjust a position and size of sprite according to the current window's size
        params.left   = (int)floorf(params.left   * ratio.w);
        params.top    = (int)floorf(params.top    * ratio.h);
        params.width  = (int)floorf(params.width  * ratio.w);
        params.height = (int)floorf(params.height * ratio.h);

        //-----------------------------

        // bind a sprite to entity
        pEnttMgr->AddSpriteComponent(
            spriteId,
            pFacade->GetTexIdByName(params.textureName),
            params.translucency,
            params.left,
            params.top,
            params.width,
            params.height);
        
    }

    fclose(fp);
}

} // namespace
