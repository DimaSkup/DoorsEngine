/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  material_system.cpp
    Desc:      ECS system to control materials of entities
    Created:   28.06.2024 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "material_system.h"

#pragma warning (disable : 4996)

namespace ECS
{

// static array for internal purposes
static cvector<index> s_Idxs;

//---------------------------------------------------------
// constructor
//---------------------------------------------------------
MaterialSystem::MaterialSystem(Material* pMaterialComponent, NameSystem* pNameSys) :
    pMaterialComponent_(pMaterialComponent),
    pNameSystem_(pNameSys)
{
    assert(pMaterialComponent);
    assert(pNameSys);
}

//---------------------------------------------------------
// Desc:   add own materials set to each input entity
// Args:   - materialsIDs: arr of material IDs (each material ID will be related
//                         to a single submesh of the entity)
//         - numSubmeshes: how many meshes does input entity have
//---------------------------------------------------------
bool MaterialSystem::AddRecord(
    const EntityID enttId,
    const MaterialID* materialsIds,
    const size numSubmeshes)
{
    assert(enttId != INVALID_ENTT_ID);
    assert(materialsIds);
    assert(numSubmeshes);

    Material& comp = *pMaterialComponent_;

    if (comp.enttsIds.binary_search(enttId))
    {
        LogErr(LOG, ERR_RECORD_ALREADY_EXIST, enttId);
        return false;
    }

    // add a record (here we execute sorted insertion into the data arrays)
    const index idx = comp.enttsIds.get_insert_idx(enttId);

    comp.enttsIds.insert_before(idx, enttId);
    comp.data.insert_before(idx, MaterialData(materialsIds, numSubmeshes));

    return true;
}

//---------------------------------------------------------
// Desc:   set a material (matID) for subset/mesh (meshIdx) of entity (enttID)
//---------------------------------------------------------
void MaterialSystem::SetMaterial(
    const EntityID enttId,
    const SubmeshID meshIdx,
    const MaterialID matId)
{
    Material& comp = *pMaterialComponent_;
    const cvector<EntityID>& ids = comp.enttsIds;

    const index idx = GetIdx(enttId);
    if (idx == 0)
        return;

    // is mesh index valid?
    if (meshIdx >= 0 && (vsize)meshIdx >= comp.data[idx].materialsIds.size())
    {
        LogErr(LOG, ERR_INVALID_ID, meshIdx);
        return;
    }

    // set new material id for a submesh
    comp.data[idx].materialsIds[meshIdx] = matId;
}

//---------------------------------------------------------
// Desc:   get an array of materials data per each input entity id;
//         (array per entity because each entity can have multiple meshes with one material)
// Args:   - ids:      arr of entities identifiers
//         - outData:  arr of material data per each entity
//---------------------------------------------------------
void MaterialSystem::GetDataByEnttsIds(
    const cvector<EntityID>& ids,
    cvector<MaterialData>& outData)
{
    const Material& comp = *pMaterialComponent_;

    comp.enttsIds.get_idxs(ids, s_Idxs);
    outData.resize(ids.size());

    for (int i = 0; const index idx : s_Idxs)
    {
        assert(comp.enttsIds.is_valid_index(idx));
        assert(comp.enttsIds[idx] == ids[i]);

        outData[i++] = comp.data[idx];
    }
}

} // namespace
