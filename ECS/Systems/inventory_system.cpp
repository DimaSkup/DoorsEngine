/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  inventory_system.cpp
    Desc:      an ECS system for handling inventory data
    Created:   06.09.25 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "inventory_system.h"

namespace ECS
{

static const char ERR_NO_INVENTORY[] = "entity (%u) has no inventory";

//---------------------------------------------------------

InventorySystem::InventorySystem(Inventory* pInventory) : pInventory_(pInventory)
{
    assert(pInventory);
}

//---------------------------------------------------------
// Desc:   an entity by input id will have its own inventory
//---------------------------------------------------------
bool InventorySystem::AddInventory(const EntityID id)
{
    Inventory& comp = *pInventory_;

    // check if input entity already has an inventory
    if (comp.ownersIds.binary_search(id))
    {
        LogErr(LOG, ERR_RECORD_ALREADY_EXIST, id);
        return false;
    }

    // find a place for sorted insertion
    const index idx = comp.ownersIds.get_insert_idx(id);

    // add an empty inventory for entity
    comp.ownersIds.insert_before(idx, id);
    comp.inventories.insert_before(idx, InventoryData());

    return true;
}

//---------------------------------------------------------
// Desc:   add a new item into inventory of entity
//---------------------------------------------------------
void InventorySystem::AddItem(const EntityID ownerId, const EntityID itemId)
{
    index idx = GetIdx(ownerId);
    if (idx == 0)
    {
        LogErr(LOG, ERR_NO_INVENTORY, ownerId);
        return;
    }

    // prevent double adding
    InventoryData& inventory = pInventory_->inventories[idx];

    if (inventory.items.binary_search(itemId))
    {
        LogErr(LOG, "entity (%u) already has an item (%u) in its inventory", ownerId, itemId);
        return;
    }

    // add an item
    idx = inventory.items.get_insert_idx(itemId);
    inventory.items.insert_before(idx, itemId);
}

//---------------------------------------------------------
// Desc:   drop an item from inventory of entity
//---------------------------------------------------------
void InventorySystem::DropItem(const EntityID ownerId, const EntityID itemId)
{
    assert(0 && "IMPELEMENT ME!");
}

//---------------------------------------------------------
// Desc:   move an item from inventory of entity by ownerIdSrc id
//         into inventory of entity by ownerIdDst id
//---------------------------------------------------------
void InventorySystem::MoveItem(
    const EntityID ownerIdSrc,
    const EntityID ownerIdDst,
    const EntityID itemId)
{
    assert(0 && "IMPLEMENT ME!");
}

//---------------------------------------------------------
// Desc:   return from inventory an id of item by idx
// Args:   - ownerId:  owner of the inventory
//         - idx:      item's idx in arr
//---------------------------------------------------------
EntityID InventorySystem::GetItemByIdx(const EntityID ownerId, const index itemIdx)
{
    const index ownerIdx = GetIdx(ownerId);

    if (ownerIdx == 0)
    {
        LogErr(LOG, ERR_NO_INVENTORY, ownerId);
        return INVALID_ENTT_ID;
    }

    const InventoryData& inventory = pInventory_->inventories[ownerIdx];

    if (itemIdx < 0 && itemIdx >= inventory.items.size())
    {
        LogErr(LOG, "invalid item idx (%d) for inventory of entt (%u)", (int)itemIdx, ownerId);
        return INVALID_ENTT_ID;
    }

    return inventory.items[itemIdx];
}

//---------------------------------------------------------
// return an index to data of entity by ID
//---------------------------------------------------------
index InventorySystem::GetIdx(const EntityID id) const
{
    const cvector<EntityID>& ids = pInventory_->ownersIds;
    const index idx = ids.get_idx(id);

    if (ids.is_valid_index(idx) && ids[idx] == id)
        return idx;

    LogErr(LOG, ERR_INVALID_ID, id);
    return 0;
}

} // namespace
