/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  hierarchy_system.cpp
    Created:   26.09.2024
\**********************************************************************************/
#include "../Common/pch.h"
#include "hierarchy_system.h"

#pragma warning (disable : 4996)

namespace ECS
{

using DirectX::XMFLOAT3;
using DirectX::XMVECTOR;

//---------------------------------------------------------
// Desc:  constructor, setup pointers to used components and systems
//---------------------------------------------------------
HierarchySystem::HierarchySystem(
    Hierarchy* pHierarchyComponent,
    TransformSystem* pTransformSys)
    :
    pHierarchy_(pHierarchyComponent),
    pTransformSys_(pTransformSys)
{
    assert(pHierarchyComponent);
    assert(pTransformSys);
}

//---------------------------------------------------------
// FOR DEBUG: print out hierarchy relations of all the entities
//---------------------------------------------------------
void HierarchySystem::PrintDump() const
{
    LogDbg(LOG, "PRINT DUMP of HIERARCHY");

    for (const auto& it : pHierarchy_->data)
    {
        EntityID id = it.first;
        const HierarchyNode& n = it.second;

        printf("\tentt: %d {\n", id);
        printf("\t\tparent: %d\n", n.parentId);
        printf("\t\trelPos: %.3f %.3f %.3f\n", n.relativePos.x, n.relativePos.y, n.relativePos.z);

        for (int i = 0; const EntityID childId : n.children)
        {
            printf("\t\tchild_%d:  %d\n", i, childId);
            i++;
        }

        printf("\t}\n");
    }
}

//---------------------------------------------------------
// Desc:  add a child for the entity by ID;
// Args:  - parentId:   this entt will be a parent
//        - childId:    this entt will be a child
// Ret:   true if we managed to did it
//---------------------------------------------------------
bool HierarchySystem::AddChild(const EntityID parentId, const EntityID childID)
{
    Hierarchy& comp = *pHierarchy_;

    // if child already has some another parent
    if (comp.data[childID].parentId != 0)
    {
        LogErr(
            LOG,
            "can't add child (id: %" PRIu32 " for parent (id: %" PRIu32 ") because the child "
            "is already an element of another hierarchy and has another parent",
            childID, parentId);
        return false;
    }

    const XMFLOAT3 parentPos = pTransformSys_->GetPosFloat3(parentId);
    const XMFLOAT3 childPos  = pTransformSys_->GetPosFloat3(childID);

    // compute position of child relatively to its parent (offset from parent to child)
    const XMFLOAT3 relPos =
    {
        childPos.x - parentPos.x,
        childPos.y - parentPos.y,
        childPos.z - parentPos.z,
    };

    // set a new parent and relative position
    comp.data[childID].parentId = parentId;
    comp.data[childID].relativePos = relPos;

    // add a child entity for the parent entity by ID
    comp.data[parentId].children.insert(childID);

    return true;
}

//---------------------------------------------------------
// Desc:   update a position of child relatively to its parent
//---------------------------------------------------------
void HierarchySystem::UpdateRelativePos(const EntityID childID)
{
    Hierarchy& comp = *pHierarchy_;

    if (comp.data.contains(childID))
    {
        HierarchyNode& node = comp.data[childID];

        // if we have a parent of this child
        if (node.parentId)
        {
            const XMFLOAT3 posParent = pTransformSys_->GetPosFloat3(node.parentId);
            const XMFLOAT3 posChild  = pTransformSys_->GetPosFloat3(childID);

            // compute new relative position
            node.relativePos =
            {
                posChild.x - posParent.x,
                posChild.y - posParent.y,
                posChild.z - posParent.z
            };
        }
    }
}

//---------------------------------------------------------
// Desc:   set a position of child relatively to its parent
// Args:   - childId:    identifier of a child entity to update
//         - newRelPos:  new relative position
//---------------------------------------------------------
void HierarchySystem::SetRelPos(const EntityID childId, const XMFLOAT3& newRelPos)
{
    Hierarchy& comp = *pHierarchy_;

    if (!comp.data.contains(childId))
    {
        LogErr(LOG, "no child by id: %d", childId);
        return;
    }

    comp.data[childId].relativePos = newRelPos;
}

//---------------------------------------------------------

void HierarchySystem::SetRelPos(const EntityID childId, const XMVECTOR& newRelPos)
{
    XMFLOAT3 relPos;
    XMStoreFloat3(&relPos, newRelPos);
    SetRelPos(childId, relPos);
}

//---------------------------------------------------------

void HierarchySystem::SetRelPos(const EntityID childId, const Vec3& newRelPos)
{
    SetRelPos(childId, XMFLOAT3{ newRelPos.x, newRelPos.y, newRelPos.z });
}

//---------------------------------------------------------
// Desc:  set a new parent to child entity;
//        if necessary we detach this child from its previous parent
//---------------------------------------------------------
void HierarchySystem::SetParent(const EntityID childID, const EntityID parentID)
{
    Hierarchy& comp = *pHierarchy_;

    // if there is already a record with this child entity 
    if (comp.data.contains(childID))
    {
        // detach this child from its previous parent
        const EntityID prevParentID = comp.data[childID].parentId;
        comp.data[prevParentID].children.erase(childID);
    }
}

//---------------------------------------------------------
// Desc:   get a position relatively to parent
//---------------------------------------------------------
XMFLOAT3 HierarchySystem::GetRelPos(const EntityID childID) const
{
    const Hierarchy& comp = *pHierarchy_;

    if (comp.data.contains(childID))
    {
        return comp.data.at(childID).relativePos;
    }
    else
    {
        LogErr(LOG, "no hierarchy data for entt: %" PRIu32, childID);
        return { 0,0,0 };
    }
}

//---------------------------------------------------------

void HierarchySystem::GetRelPositions(
    const EntityID* ids,
    const size numEntts,
    XMFLOAT3* outPositions) const
{
    if (!ids || !outPositions)
    {
        LogErr(LOG, "some of input ptrs == NULL");
        return;
    }


    const Hierarchy& comp = *pHierarchy_;

    for (index i = 0; i < numEntts; ++i)
    {
        const EntityID childId = ids[i];

        if (comp.data.contains(childId))
            outPositions[i] = comp.data.at(childId).relativePos;

        else
        {
            LogErr(LOG, "no hierarchy data for entt: %" PRIu32, childId);
            outPositions[i] = { 0,0,0 };
        }
    }
}

} // namespace ECS
