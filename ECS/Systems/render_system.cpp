/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  render_system.cpp
    Desc:      an ECS system to setup/handle some rendering stuff of entities
    Created:   21.05.2024 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "render_system.h"


namespace ECS
{

RenderSystem::RenderSystem(Rendered* pRenderComponent) :
    pRenderComponent_(pRenderComponent)
{
    assert(pRenderComponent);
}

//---------------------------------------------------------
// Desc:   set that input entities by IDs are able to be rendered onto the screen;
//---------------------------------------------------------
bool RenderSystem::AddRecords(const EntityID* ids, const size numEntts)
{
    assert(ids);
    assert(numEntts > 0);

    Rendered& comp = *pRenderComponent_;
    assert(comp.ids.binary_search(ids, numEntts) == false);

    cvector<index> idxs;
    comp.ids.get_insert_idxs(ids, numEntts, idxs);

    // execute sorted insertion of input values
    for (index i = 0; i < numEntts; ++i)
        comp.ids.insert_before(idxs[i] + i, ids[i]);

    return true;
}

//---------------------------------------------------------
// detach the Rendered component from input entities
//---------------------------------------------------------
void RenderSystem::RemoveRecords(const EntityID* ids, const size numEntts)
{
    assert(ids);
    assert(numEntts > 0);

    for (index i = 0; i < numEntts; ++i)
        RemoveRecord(ids[i]);
}

//---------------------------------------------------------
// detach the Rendered component from entity by ID
//---------------------------------------------------------
void RenderSystem::RemoveRecord(const EntityID id)
{
    Rendered& r = *pRenderComponent_;
    const index idx = r.ids.get_idx(id);

    if (idx > 0 && idx < r.ids.size() && r.ids[idx] == id)
    {
        r.ids.erase(idx);
        return;
    }

    LogErr(LOG, ERR_INVALID_ID, id);
}

} // namespace ECS
