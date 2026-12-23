/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: sprite_system.cpp
    Desc:     implementation ECS system to handle 2D sprites of entities

    Created:  04.01.2026  by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "sprite_system.h"

namespace ECS
{

//---------------------------------------------------------
// constructor
//---------------------------------------------------------
SpriteSystem::SpriteSystem(Sprite* pSpriteComponent) :
    pSpriteComponent_(pSpriteComponent)
{
    assert(pSpriteComponent);
}

//---------------------------------------------------------
// add a Sprite component to entity by enttId
//---------------------------------------------------------
bool SpriteSystem::Add(
    const EntityID enttId,
    const TexID texId,
    const float translucency,
    const uint16 leftPos,
    const uint16 topPos,
    const uint16 width,
    const uint16 height)
{
    Sprite& comp = *pSpriteComponent_;

    if (comp.ids.binary_search(enttId))
    {
        LogErr(LOG, "there is already a sprite by id: %" PRIu32, enttId);
        return false;
    }

    const index idx = comp.ids.get_insert_idx(enttId);

    comp.ids.insert_before(idx, enttId);
    comp.data.insert_before(idx, SpriteData(texId, translucency, leftPos, topPos, width, height));

    return true;
}

//---------------------------------------------------------
// Desc:  get data of sprite by id
//---------------------------------------------------------
void SpriteSystem::GetData(
    const EntityID enttId,
    TexID& texId,
    float& translucency,
    float& left,
    float& top,
    float& width,
    float& height) const
{
    const SpriteData& data = GetSpriteData(enttId);

    texId        = data.texId;
    translucency = data.translucency;
    left         = (float)data.left;
    top          = (float)data.top;
    width        = (float)data.width;
    height       = (float)data.height;
}

//---------------------------------------------------------
// Desc:  setup parameters of sprite by id
//---------------------------------------------------------
void SpriteSystem::SetTranslucency(const EntityID spriteId, float translucency)
{
    GetSpriteData(spriteId).translucency = clampf(translucency, 0, 1);
}

//---------------------------------------------------------
// Desc:  get index to data of entity by id
//        or return 0 if there is no such a record
//---------------------------------------------------------
index SpriteSystem::GetIdx(const EntityID id) const
{
    const index idx = pSpriteComponent_->ids.get_idx(id);

    if (idx > 0 && idx < pSpriteComponent_->ids.size())
        return idx;

    LogErr(LOG, "there is no 2D sprites by entt id: %" PRIu32, id);
    return 0;
}

} // namespace 

