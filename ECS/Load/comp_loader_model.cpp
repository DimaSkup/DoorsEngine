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


    // read in each binding of model to entity
    while (fgets(buf, sizeof(buf), fp))
    {
        // skip a comment
        if (buf[0] == ';')
            continue;

        count = sscanf(buf, "%s %s", enttName, modelName);
        assert(count == 2);

        const EntityID enttId = pEnttMgr->nameSys_.GetIdByName(enttName);

        const ModelID modelId = pEnttMgr->GetFacade()->GetModelIdByName(modelName);

        if (enttId == INVALID_ENTT_ID)
            LogFatal(LOG, "can't bind a model to entity: no entt by name '%s'", enttName);

        if (modelId == INVALID_MODEL_ID)
            LogFatal(LOG, "can't bind a model to entity: no model by name '%s'", modelName);

        LogErr(LOG, "OPTIMIZE BINDING OF THE MODELS!!!");
        pEnttMgr->modelSys_.AddRecords(&enttId, modelId, 1);
    }

    fclose(fp);
}


} // namespace
