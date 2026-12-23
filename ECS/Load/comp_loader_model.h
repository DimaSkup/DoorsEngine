// functional for loading ECS component: Model
// 01.12.2026 by DimaSkup
#pragma once

#include "../Entity/entity_mgr.h"

namespace ECS
{

class ComponentLoaderModel
{
public:
    void Load(const char* filepath, EntityMgr* pEnttMgr);
};

} // namespace
