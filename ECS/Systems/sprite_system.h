/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: sprite_system.h
    Desc:     ECS system to handle 2D sprites of entities

    Created:  04.01.2026  by DimaSkup
\**********************************************************************************/
#pragma once

#include "../Components/sprite.h"

namespace ECS
{

class SpriteSystem
{
public:
    SpriteSystem(Sprite* pSpriteComponent);

    bool Add(
        const EntityID enttId,
        const TexID texId,
        const float translucency,
        const uint16 leftPos,
        const uint16 topPos,
        const uint16 width,
        const uint16 height);

    void GetData(
        const EntityID enttId,
        TexID& texId,
        float& translucency,
        float& left,
        float& top,
        float& width,
        float& height) const;

    void SetTranslucency(const EntityID spriteId, float translucency);

    const EntityID* GetAllSpritesIds() const;
    size            GetNumAllSprites() const;

private:
    SpriteData& GetSpriteData(const EntityID spriteId) const;
    index       GetIdx(const EntityID id) const;

private:
    Sprite* pSpriteComponent_ = nullptr;
};


//==================================================================================
// INLINE FUNCTIONS
//==================================================================================

//---------------------------------------------------------
// Desc:  get data of sprite by id
//---------------------------------------------------------
inline SpriteData& SpriteSystem::GetSpriteData(const EntityID spriteId) const
{
    return pSpriteComponent_->data[GetIdx(spriteId)];
}

//---------------------------------------------------------
// Desc:  return a ptr to all sprites arr (except of 0 "invalid" sprite)
//---------------------------------------------------------
inline const EntityID* SpriteSystem::GetAllSpritesIds() const
{
    return pSpriteComponent_->ids.data() + 1;
}

//---------------------------------------------------------
// Desc:  return a number of all sprites (except of 0 "invalid" sprite)
//---------------------------------------------------------
inline size SpriteSystem::GetNumAllSprites() const
{
    return pSpriteComponent_->ids.size() - 1;
}


} // namespace
