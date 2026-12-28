// functional for loading ECS component: Model
// 01.12.2026 by DimaSkup
#include "../Common/pch.h"
#include "../Common/i_ecs_facade.h"
#include "comp_loader_model.h"

#pragma warning (disable : 4996)

namespace ECS
{

//---------------------------------------------------------
// Desc:  read bindings of models to entities (entt_name <- model_name)
//        and bind a Model component to related entities
//---------------------------------------------------------
void ComponentLoaderModel::Load(const char* filepath, EntityMgr* pEnttMgr)
{
    assert(filepath && filepath[0] != '\0');
    assert(pEnttMgr);

    char buf[128];
    char enttName[MAX_LEN_ENTT_NAME];
    char modelName[MAX_LEN_MODEL_NAME];
    int count = 0;

    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    // skip comments section
    do {
        fgets(buf, sizeof(buf), fp);
    } while (buf[0] == ';');

    // read in each binding of model to entity
    while (fgets(buf, sizeof(buf), fp))
    {
        // we've done here
        if (buf[0] == '}')
            break;

        count = sscanf(buf, "%s %s", enttName, modelName);
        assert(count == 2);

        const EntityID enttId = pEnttMgr->nameSys_.GetIdByName(enttName);

        const ModelID modelId = pEnttMgr->GetFacade()->GetModelIdByName(modelName);

        if (enttId == INVALID_ENTT_ID)
            LogFatal(LOG, ERR_NO_ENTT_BY_NAME, enttName);

        if (modelId == INVALID_MODEL_ID)
            LogFatal(LOG, ERR_NO_RESOURCE_BY_NAME, modelName);

        pEnttMgr->AddModelComponent(enttId, modelId);
    }

    LogErr(LOG, "OPTIMIZE BINDING OF THE MODELS!!!");

    fclose(fp);
}


} // namespace
