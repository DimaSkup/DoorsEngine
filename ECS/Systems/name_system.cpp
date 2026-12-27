/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  name_system.cpp
    Desc:      an ECS system to control entities names
    Created:   12.06.2024 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "name_system.h"
#pragma warning (disable : 4996)

namespace ECS
{

// static arrays for internal purposes
cvector<index> s_Idxs;

//---------------------------------------------------------
// Desc:  internal private helper to check if input arr of names is completely valid
//---------------------------------------------------------
bool IsNamesNotEmpty(const char** names, const size numNames)
{
    assert(names);
    assert(numNames > 0);

    bool bNamesValid = true;

    // check if each input name has any data
    for (uint i = 0; i < numNames; ++i)
        bNamesValid &= (!IsStrEmpty(names[i]));

    // if we have some invalid name -- print out a dump of input names arr
    if (bNamesValid == false)
    {
        LogErr(LOG, "some input name is empty:");
        printf("\tprint dump of input arr:\n");

        for (int i = 0; i < (int)numNames; ++i)
        {
            printf("\tname [%d]:  ", i);

            if (names[i])
                printf("%s", names[i]);
            else
                printf("ERR: invalid name");

            printf("\n");
        }

        return false;
    }

    // all the names are valid
    return true;
}

//---------------------------------------------------------
// Desc:  constructor
//---------------------------------------------------------
NameSystem::NameSystem(Name* pNameComponent) : pNameComponent_(pNameComponent)
{
    assert(pNameComponent);
}

//---------------------------------------------------------
// Desc:   add a name of entity by id
//---------------------------------------------------------
bool NameSystem::AddRecord(const EntityID id, const char* name)
{
    if (IsStrEmpty(name))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return false;
    }

    if (!IsUnique(name))
    {
        LogErr(LOG, "not unique name (entt_id: %" PRIu32 ", name: %s)", id, name);
        return false;
    } 


    Name& comp = *pNameComponent_;
    const index idx = comp.ids.get_insert_idx(id);

    // execute sorted insertion of ID + name
    comp.ids.insert_before(idx, id);
    comp.names.insert_before(idx, EnttName());
    strcpy(comp.names[idx].name, name);

    return true;
}

//---------------------------------------------------------
// Desc:    add a name for each entity from the input arr
//          (for instance: ids[2] => names[2])
//---------------------------------------------------------
bool NameSystem::AddRecords(
    const EntityID* ids,
    const std::string* names,
    const size numEntts)
{
    assert(ids);
    assert(names);
    assert(numEntts > 0);


    // check if each input name is not empty and is unique
    for (index i = 0; i < numEntts; ++i)
    {
        const char* name = names[i].c_str();

        if (IsStrEmpty(name))
        {
            LogErr(LOG, "name by idx[%td] is empty (entt_id: %" PRIu32 ")", i, ids[i]);
            return false;
        }

        if (!IsUnique(name))
        {
            LogErr(LOG, "name by idx[%td] isn't unique (entt_id: %" PRIu32 ", name: %s)", i, ids[i], name);
            return false;
        }
    }

    //*******************************

    Name& comp = *pNameComponent_;

    cvector<index>& idxs = s_Idxs;
    comp.ids.get_insert_idxs(ids, numEntts, idxs);

    // allocate additional memory ahead
    const size newCapacity = comp.ids.size() + numEntts;
    comp.ids.reserve(newCapacity);
    comp.names.reserve(newCapacity);

    // execute sorted insertion of IDs
    for (index i = 0; i < numEntts; ++i)
        comp.ids.insert_before(idxs[i] + i, ids[i]);

    for (index i = 0; i < numEntts; ++i)
    {
        comp.names.insert_before(idxs[i] + i, EnttName());
        strcpy(comp.names[idxs[i]].name, names[i].c_str());
    }

    return true;
}

//---------------------------------------------------------
// get a data index of entity by name
//---------------------------------------------------------
index NameSystem::GetIdx(const char* name) const
{
    assert(name && name[0] != '\0');

    for (index i = 0; i < pNameComponent_->names.size(); ++i)
    {
        if (strcmp(pNameComponent_->names[i].name, name) == 0)
        {
            return i;
        }
    }

    return 0;
}

//---------------------------------------------------------
// Desc:  get entity ID by input name
//        (if there is no record with such name we return 0)
//---------------------------------------------------------
EntityID NameSystem::GetIdByName(const char* name) const
{
    if (IsStrEmpty(name))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return INVALID_ENTT_ID;
    }

    const Name& comp = *pNameComponent_;
    const index idx  = GetIdx(name);

    // if index is valid
    if (idx != 0)
        return comp.ids[idx];

    Dump();

    LogErr(LOG, "no entity by name (%s)", name);
    return INVALID_ENTT_ID;
}

//---------------------------------------------------------
// Desc:  get arr of entities IDs by input arr of names
//---------------------------------------------------------
void NameSystem::GetIdsByNames(
    const char** names,
    const size numNames,
    cvector<EntityID>& outIds) const
{
    outIds.resize(numNames);
    GetIdsByNames(names, numNames, outIds.data());
}

//---------------------------------------------------------
// Desc:  get arr of entities IDs by input arr of names
//
// NOTE:  hardcore version since it's supposed that outIdsArr has size >= numNames
//---------------------------------------------------------
void NameSystem::GetIdsByNames(
    const char** names,
    const size numNames,
    EntityID* outIdsArr) const
{
    assert(names);
    assert(numNames > 0);
    assert(outIdsArr);
    assert(IsNamesNotEmpty(names, numNames) == true);


    s_Idxs.resize(numNames);
    s_Idxs.fill_zeros();

    // find idxs by names
    for (uint i = 0; i < numNames; ++i)
    {
        const index idx = GetIdx(names[i]);

        if (idx == 0)
            LogErr(LOG, "can't get an index of entity by name: %s", names[i]);

        s_Idxs[i] = idx;
    }

    // gather IDs by idxs
    for (uint i = 0; const index idx : s_Idxs)
        outIdsArr[i++] = pNameComponent_->ids[idx];
}

//---------------------------------------------------------
// Desc:   get a name of entity by input identifier
//---------------------------------------------------------
const char* NameSystem::GetNameById(const EntityID id) const
{
    const Name& comp = *pNameComponent_;
    index        idx = comp.ids.get_idx(id);

    if (!comp.names.is_valid_index(idx))
        idx = 0;

    return comp.names[idx].name;
}

//-----------------------------------------------------
// Desc:   check if input name is unique
//-----------------------------------------------------
bool NameSystem::IsUnique(const char* name) const
{
    if (IsStrEmpty(name))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return false;
    }

    for (index i = 0; i < pNameComponent_->names.size(); ++i)
    {
        if (strcmp(pNameComponent_->names[i].name, name) == 0)
            return false;   // we found the same name, so it isn't unique
    }

    return true;
}

//-----------------------------------------------------
// for debug
//-----------------------------------------------------
void NameSystem::Dump() const
{
    Name& comp = *pNameComponent_;

    assert(comp.ids.size() == comp.names.size());

    LogMsg("\n");
    LogMsg(LOG, "DUMP all the entities names:");

    for (int i = 0; const EntityID id : comp.ids)
    {
        LogMsg("\t[%u] %s", id, comp.names[i].name);
        i++;
    }

    LogMsg("\n");
}

} // namespace
