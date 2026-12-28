/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  inventory_system.h
    Desc:      an ECS system for handling inventory data
    Created:   06.09.25 by DimaSkup
\**********************************************************************************/
#pragma once
#include "../Components/inventory.h"

namespace ECS
{

class InventorySystem
{
public:
    InventorySystem(Inventory* pInventory);
    ~InventorySystem() {};

    bool AddInventory(const EntityID id);

    void AddItem(const EntityID ownerId, const EntityID itemId);
    void DropItem(const EntityID ownerId, const EntityID itemId);
    void MoveItem(const EntityID ownerIdSrc, const EntityID ownerIdDst, const EntityID itemId);

    EntityID GetItemByIdx(const EntityID ownerId, const index itemIdx);

private:
    index GetIdx(const EntityID ownerId) const;

private:
    Inventory* pInventory_ = nullptr;   // a ptr to the inventory component
};

} // namespace

