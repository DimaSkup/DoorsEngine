// =================================================================================
// Filename:       intentory.h
// Description     an ECS component for storing inventory data
// 
// Created:        06.09.25   by DimaSkup
// =================================================================================
#pragma once

#include <cvector.h>
#include <types.h>

namespace ECS
{

struct InventoryData
{
    cvector<EntityID> items;
};

struct Inventory
{
    Inventory()
    {
        ownersIds.push_back(INVALID_ENTT_ID);
        inventories.push_back(InventoryData{});
    }

    cvector<EntityID>      ownersIds;
    cvector<InventoryData> inventories;
};

} // namespace
