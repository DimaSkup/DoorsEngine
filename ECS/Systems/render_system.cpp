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

    // reserve some memory ahead
    pRenderComponent->ids.reserve(128);
}

//---------------------------------------------------------
// Desc:   set that input entities by IDs are able to be rendered onto the screen;
//---------------------------------------------------------
void RenderSystem::AddRecords(const EntityID* ids, const size numEntts)
{
    assert(ids);
    assert(numEntts > 0);

    Rendered& comp = *pRenderComponent_;
    cvector<index> idxs;

    comp.ids.get_insert_idxs(ids, numEntts, idxs);

    // execute sorted insertion of input values
    for (index i = 0; i < numEntts; ++i)
        comp.ids.insert_before(idxs[i] + i, ids[i]);
}

/////////////////////////////////////////////////

void RenderSystem::RemoveRecords(const EntityID* ids, const size numEntts)
{
    assert(ids);
    assert(numEntts > 0);

    // remove one record
    if (numEntts == 1)
    {
        RemoveRecord(ids[0]);
        return;
    }

    // remove multiple records at once
    for (index i = 0; i < numEntts; ++i)
        RemoveRecord(ids[i]);
}

/////////////////////////////////////////////////

void RenderSystem::RemoveRecord(const EntityID id)
{
    Rendered& comp = *pRenderComponent_;
    const index idx = comp.ids.get_idx(id);

    if (idx == -1)
    {
        LogErr(LOG, "no entity by id: %" PRIu32, id);
        return;
    }

    comp.ids.erase(idx);
}

} // namespace ECS
