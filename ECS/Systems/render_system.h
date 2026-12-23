/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  render_system.h
    Desc:      an ECS system to setup/handle some rendering stuff of entities
    Created:   21.05.2024 by DimaSkup
\**********************************************************************************/
#pragma once
#include "../Components/rendered.h"

namespace ECS
{

class RenderSystem
{
public:
    RenderSystem(Rendered* pRenderComponent);

    ~RenderSystem() {}

    void AddRecords   (const EntityID* ids, const size numEntts);
    void RemoveRecords(const EntityID* ids, const size numEntts);
    void RemoveRecord (const EntityID id);
    bool HasEntity    (const EntityID id) const;

    // clear an arr of entities that were visible in the previous frame;
    // so we will be able to use it again for the current frame;
    void ClearVisibleEntts();

    // clear the array of visible light sources (were visible in the prev frame);
    // so we will be able to use it again for the current frame;
    void ClearVisibleLightSources();

    const cvector<EntityID>& GetAllEnttsIds()  const;
    cvector<EntityID>& GetVisiblePointLights() const;

    void               SetVisibleEntts(const cvector<EntityID>& inEntts);
    cvector<EntityID>& GetAllVisibleEntts()   const;
    size               GetVisibleEnttsCount() const;

private:
    Rendered* pRenderComponent_ = nullptr;
};

//=============================================================================
// INLINE FUNCTIONS
//=============================================================================
inline bool RenderSystem::HasEntity(const EntityID id) const
{
    return pRenderComponent_->ids.binary_search(id);
}

// clear an arr of entities that were visible in the previous frame;
// so we will be able to use it again for the current frame;
inline void RenderSystem::ClearVisibleEntts()
{
    pRenderComponent_->visibleEnttsIDs.clear();
}

// clear the array of visible light sources (were visible in the prev frame);
// so we will be able to use it again for the current frame;
inline void RenderSystem::ClearVisibleLightSources()
{
    pRenderComponent_->visiblePointLightsIDs.clear();
}

inline const cvector<EntityID>& RenderSystem::GetAllEnttsIds()  const
{
    return pRenderComponent_->ids;
}

inline cvector<EntityID>& RenderSystem::GetVisiblePointLights() const
{
    return pRenderComponent_->visiblePointLightsIDs;
}

inline void RenderSystem::SetVisibleEntts(const cvector<EntityID>& inEntts)
{
    pRenderComponent_->visibleEnttsIDs = inEntts;
}

inline cvector<EntityID>& RenderSystem::GetAllVisibleEntts() const
{
    return pRenderComponent_->visibleEnttsIDs;
}

inline size RenderSystem::GetVisibleEnttsCount() const
{
    return pRenderComponent_->visibleEnttsIDs.size();
}

}
