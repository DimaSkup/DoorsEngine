/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  name_system.h
    Desc:      an ECS system to control entities names
    Created:   12.06.2024 by DimaSkup
\**********************************************************************************/
#pragma once

#include <Types.h>
#include "../Components/name.h"

namespace ECS
{

class NameSystem
{
public:
    NameSystem(Name* pNameComponent);
    ~NameSystem() {}

    // for debug
    void Dump() const;

    bool AddRecord(const EntityID id, const char* name);

    bool AddRecords(
        const EntityID* ids,
        const std::string* names,
        const size numEntts);

    EntityID    GetIdByName(const char* name) const;
    const char* GetNameById(const EntityID id) const;

    void GetIdsByNames(const char** names, const size numNames, cvector<EntityID>& outIds) const;
    void GetIdsByNames(const char** names, const size numNames, EntityID* outIdsArr)       const;

    bool IsUnique(const char* name) const;

private:
    index GetIdx(const char* name) const;

private:
    Name* pNameComponent_ = nullptr;
};

}
