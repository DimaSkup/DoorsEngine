/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  material_system.h
    Desc:      ECS system to control materials of entities
    Created:   28.06.2024 by DimaSkup
\**********************************************************************************/
#pragma once

#include <consts.h>
#include <log.h>
#include "../Components/material.h"
#include "../Systems/name_system.h"

namespace ECS
{

class MaterialSystem
{
public:
    MaterialSystem(Material* pMaterialComponent, NameSystem* pNameSys);
    ~MaterialSystem() {};

    void AddRecord(
        const EntityID enttID,
        const MaterialID* materialsIDs,
        const size numSubmeshes);

    void SetMaterial(
        const EntityID enttID,
        const SubmeshID enttSubmeshID,
        const MaterialID matID);


    const MaterialData& GetDataByEnttId(const EntityID enttID) const;
    void GetDataByEnttsIds(const cvector<EntityID>& ids, cvector<MaterialData>& outData);

private:
    void CheckEnttsHaveMaterialComponent(
        const EntityID* ids,
        const index* idxs,
        const size numEntts) const;

    index GetIdx(const EntityID id) const;

private:
    Material*   pMaterialComponent_ = nullptr;
    NameSystem* pNameSystem_        = nullptr;
};

//---------------------------------------------------------
// Desc:  get VALID index to data by entity id
//        if there is no data we return 0
//---------------------------------------------------------
inline index MaterialSystem::GetIdx(const EntityID id) const
{
    const Material& comp = *pMaterialComponent_;
    const index idx = comp.enttsIds.get_idx(id);

    if (comp.enttsIds.is_valid_index(idx) && comp.enttsIds[idx] == id)
        return idx;

    LogErr(LOG, ERR_INVALID_ID, id);
    return 0;
}

//---------------------------------------------------------
// Desc:   get arr of material Ids for entity by input ID
//---------------------------------------------------------
inline const MaterialData& MaterialSystem::GetDataByEnttId(const EntityID id) const
{
    return pMaterialComponent_->data[GetIdx(id)];
}


}
