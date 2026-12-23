// =================================================================================
// Filename:  ui_ed_entt_light_controller.cpp
// Desc:      (MVC controller)
//            execution/undoing of commands for modification
//            a light source of the selected entity
// 
// Created:   29.09.2026 by DimaSkup
// =================================================================================
#include <CoreCommon/pch.h>
#include "ui_ed_entt_light_controller.h"
#include "../Model/ui_ed_entt_light_data.h"     // MVC model
#include <UICommon/ui_ed_cmd.h>
#include <UICommon/ui_ed_events_history.h>
#include <UICommon/IFacadeEngineToUI.h>

#pragma warning (disable : 4996)


namespace Editor
{

//---------------------------------------------------------
// controller
//---------------------------------------------------------
EnttLightController::EnttLightController() :
    pDirLightData_(nullptr),
    pPointLightData_(nullptr),
    pSpotLightData_(nullptr)
{
}

//---------------------------------------------------------
// get a light type of currently selected entity
// (at the moment only one ptr is initialized, and represents the current type)
//---------------------------------------------------------
eEnttLightType EnttLightController::GetLightType() const
{
    if (pDirLightData_)         return ENTT_LIGHT_TYPE_DIRECTED;
    else if (pPointLightData_)  return ENTT_LIGHT_TYPE_POINT;
    else if (pSpotLightData_)   return ENTT_LIGHT_TYPE_SPOT;
    else                        return NUM_LIGHT_TYPES;
}

//---------------------------------------------------------
// load data of a light source attached to entity by input ID
// (is called when we select another entity in the editor)
//---------------------------------------------------------
void EnttLightController::LoadData(const EntityID id)
{
    assert(g_pFacade);

    int lightType = -1;
    bool bHasLight = g_pFacade->GetEnttLightType(id, lightType);

    assert(bHasLight);
    assert(lightType >= 0 && lightType < NUM_LIGHT_TYPES);

    // accoring to the type we allocate specific data buffer...
    switch (lightType)
    {
        case ENTT_LIGHT_TYPE_DIRECTED:
        {
            SafeDelete(pPointLightData_);
            SafeDelete(pSpotLightData_);

            if (!pDirLightData_)
                pDirLightData_ = NEW EnttDirLightData();

            assert(pDirLightData_);
            break;
        }

        case ENTT_LIGHT_TYPE_POINT:
        {
            SafeDelete(pDirLightData_);
            SafeDelete(pSpotLightData_);

            if (!pPointLightData_)
                pPointLightData_ = NEW EnttPointLightData();

            assert(pPointLightData_);
            break;
        }

        case ENTT_LIGHT_TYPE_SPOT:
        {
            SafeDelete(pDirLightData_);
            SafeDelete(pPointLightData_);

            if (!pSpotLightData_)
                pSpotLightData_ = NEW EnttSpotLightData();

            assert(pSpotLightData_);
            break;
        }
    }

    // ...and collect valid data for this light type
    RefreshData(id);
}

//---------------------------------------------------------
// Desc:  execute change of a light property for entity by ID
//        according to input command
//---------------------------------------------------------
void EnttLightController::ExecCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(g_pFacade);
    assert(pCmd);
    assert(id != INVALID_ENTT_ID);

    switch (pCmd->type_)
    {
        //
        // ACTIVE/INACTIVE
        //
        case CHANGE_DIR_LIGHT_ACTIVATION:
        case CHANGE_POINT_LIGHT_ACTIVATION:
        case CHANGE_SPOT_LIGHT_ACTIVATION:
            ExecChangeActivation(id, (bool)pCmd->GetFloat());
            break;

        //
        // AMBIENT
        //
        case CHANGE_DIR_LIGHT_AMBIENT:
        case CHANGE_POINT_LIGHT_AMBIENT:
        case CHANGE_SPOT_LIGHT_AMBIENT:
            ExecChangeAmbient(id, pCmd->GetColorRGBA());
            break;

        //
        // DIFFUSE
        //
        case CHANGE_DIR_LIGHT_DIFFUSE:
        case CHANGE_POINT_LIGHT_DIFFUSE:
        case CHANGE_SPOT_LIGHT_DIFFUSE:
            ExecChangeDiffuse(id, pCmd->GetColorRGBA());
            break;

        //
        // SPECULAR
        //
        case CHANGE_DIR_LIGHT_SPECULAR:
        case CHANGE_POINT_LIGHT_SPECULAR:
        case CHANGE_SPOT_LIGHT_SPECULAR:
            ExecChangeSpecular(id, pCmd->GetColorRGBA());
            break;

        //
        // RANGE (how far the light can lit)
        //
        case CHANGE_POINT_LIGHT_RANGE:
        case CHANGE_SPOT_LIGHT_RANGE:
            ExecChangeRange(id, pCmd->GetFloat());
            break;

        //
        // ATTENUATION
        //
        case CHANGE_POINT_LIGHT_ATTENUATION:
        case CHANGE_SPOT_LIGHT_ATTENUATION:
            ExecChangeAttenuation(id, pCmd->GetVec3());
            break;

        case CHANGE_SPOT_LIGHT_SPOT_EXPONENT:   // light intensity fallof (for control the spotlight cone)
            ExecChangeSpotExponent(id, pCmd->GetFloat());
            break;

        default:
            LogErr(LOG, "unknown cmd: %d", pCmd->type_);
    }
}

// =================================================================================
// Private API: commands executors 
// (execute some change of point light source and store this event into history)
// =================================================================================

static std::string GenMsgForHistory(const EntityID id, const char* propName)
{
    assert(g_pFacade);
    assert(propName && propName[0] != '\0');

    const char* fmt = "changed light '%s' of entt '%s' (id: %d)";

    char buf[512];
    snprintf(buf, sizeof(buf), fmt, propName, g_pFacade->GetEnttNameById(id), id);

    return buf;
}

//---------------------------------------------------------

static std::string GenErrMsg(const EntityID id, const char* propName)
{
    assert(g_pFacade);
    assert(propName && propName[0] != '\0');
    
    const char* fmt = "can't change light '%s' of entt '%s' (id: %d)";

    char buf[512];
    snprintf(buf, sizeof(buf), fmt, propName, g_pFacade->GetEnttNameById(id), id);

    return buf;
}

//---------------------------------------------------------
// recollect data of a light source attached to the entity by ID
// (update MVC model which is used in the editor)
//---------------------------------------------------------
void EnttLightController::RefreshData(const EntityID id)
{
    assert(g_pFacade);

    const eEnttLightType lightType = GetLightType();

    if (lightType == ENTT_LIGHT_TYPE_DIRECTED)
    {
        EnttDirLightData& L = *pDirLightData_;

        if (!g_pFacade->GetEnttDirectedLightData(
            id,
            L.ambient,
            L.diffuse,
            L.specular,
            L.bActive))
        {
            LogErr(LOG, "can't load dir light data of entt: %s (id: %d)", g_pFacade->GetEnttNameById(id), id);
        }
    }
    else if (lightType == ENTT_LIGHT_TYPE_POINT)
    {
        EnttPointLightData& L = *pPointLightData_;

        if (!g_pFacade->GetEnttPointLightData(
            id,
            L.ambient,
            L.diffuse,
            L.specular,
            L.attenuation,
            L.range,
            L.bActive))
        {
            LogErr(LOG, "can't load point light data of entt: %s (id: %d)", g_pFacade->GetEnttNameById(id), id);
        }
    }
    else if (lightType == ENTT_LIGHT_TYPE_SPOT)
    {
        EnttSpotLightData& L = *pSpotLightData_;

        if (!g_pFacade->GetEnttSpotLightData(
            id,
            L.ambient,
            L.diffuse,
            L.specular,
            L.attenuation,
            L.range,
            L.spotExp,
            L.bActive))
        {
            LogErr(LOG, "can't load spot light data of entt: %s (id: %d)", g_pFacade->GetEnttNameById(id), id);
        }
    }

    else
        LogErr(LOG, "invalid light type: %d", lightType);
}

//---------------------------------------------------------
// 1. change "activation" property of a light source attached to entity by ID
// 2. generate an "undo" command and store it into the editor's history
// 3. update related editor's field
//---------------------------------------------------------
void EnttLightController::ExecChangeActivation(const EntityID id,
                                               const float bActive)
{
    assert(g_pFacade);

    const bool oldVal = g_pFacade->GetLightIsActive(id);
    eEditorCmdType cmdType = INVALID_CMD;

    if (GetLightType() == ENTT_LIGHT_TYPE_DIRECTED)
        cmdType = CHANGE_DIR_LIGHT_ACTIVATION;

    else if (GetLightType() == ENTT_LIGHT_TYPE_POINT)
        cmdType = CHANGE_POINT_LIGHT_ACTIVATION;

    else if (GetLightType() == ENTT_LIGHT_TYPE_SPOT)
        cmdType = CHANGE_SPOT_LIGHT_ACTIVATION;

    else
    {
        LogErr(LOG, "wtf, wrong light type!");
        return;
    }

    // update entity
    if (!g_pFacade->SetLightActive(id, bActive))
    {
        LogErr(LOG, GenErrMsg(id, "activation").c_str());
        return;
    }

    // generate an "UNDO" cmd
    const std::string msg = GenMsgForHistory(id, "activation");
    g_EventsHistory.Push(CmdChangeFloat(cmdType, oldVal), msg, id);

    // update editor's fields
    RefreshData(id);
}

//---------------------------------------------------------
// 1. change "ambient" property of a light source attached to entity by ID
// 2. generate an "undo" command and store it into the editor's history
// 3. update related editor's field
//---------------------------------------------------------
void EnttLightController::ExecChangeAmbient(const EntityID id,
                                            const ColorRGBA& ambient)
{
    assert(g_pFacade);

    bool res = false;
    ColorRGBA oldVal = { 0,0,0,0 };
    eEditorCmdType cmdType = INVALID_CMD;

    if (GetLightType() == ENTT_LIGHT_TYPE_DIRECTED)
    {
        oldVal  = g_pFacade->GetDirectedLightAmbient(id);
        res     = g_pFacade->SetDirectedLightAmbient(id, ambient);
        cmdType = CHANGE_DIR_LIGHT_AMBIENT;
    }
    else if (GetLightType() == ENTT_LIGHT_TYPE_POINT)
    {
        oldVal  = g_pFacade->GetPointLightAmbient(id);
        res     = g_pFacade->SetPointLightAmbient(id, ambient);
        cmdType = CHANGE_POINT_LIGHT_AMBIENT;
    }
    else if (GetLightType() == ENTT_LIGHT_TYPE_SPOT)
    {
        oldVal  = g_pFacade->GetSpotLightAmbient(id);
        res     = g_pFacade->SetSpotLightAmbient(id, ambient);
        cmdType = CHANGE_SPOT_LIGHT_AMBIENT;
    }
    else
    {
        LogErr(LOG, "wtf, wrong light type!");
        return;
    }

    // if we failed to update entity
    if (!res)
    {
        LogErr(LOG, GenErrMsg(id, "ambient").c_str());
        return;
    }

    // generate an "UNDO" cmd
    const std::string msg = GenMsgForHistory(id, "ambient");
    g_EventsHistory.Push(CmdChangeColor(cmdType, oldVal), msg, id);

    // update editor's fields
    RefreshData(id);
}

//---------------------------------------------------------
// 1. change "diffuse" property of a light source attached to entity by ID
// 2. generate an "undo" command and store it into the editor's history
// 3. update related editor's field
//---------------------------------------------------------
void EnttLightController::ExecChangeDiffuse(const EntityID id,
                                            const ColorRGBA& diffuse)
{
    assert(g_pFacade);

    bool res = false;
    ColorRGBA oldVal = { 0,0,0,0 };
    eEditorCmdType cmdType = INVALID_CMD;

    if (GetLightType() == ENTT_LIGHT_TYPE_DIRECTED)
    {
        oldVal  = g_pFacade->GetDirectedLightDiffuse(id);
        res     = g_pFacade->SetDirectedLightDiffuse(id, diffuse);
        cmdType = CHANGE_DIR_LIGHT_DIFFUSE;
    }
    else if (GetLightType() == ENTT_LIGHT_TYPE_POINT)
    {
        oldVal  = g_pFacade->GetPointLightDiffuse(id);
        res     = g_pFacade->SetPointLightDiffuse(id, diffuse);
        cmdType = CHANGE_POINT_LIGHT_DIFFUSE;
    }
    else if (GetLightType() == ENTT_LIGHT_TYPE_SPOT)
    {
        oldVal  = g_pFacade->GetSpotLightDiffuse(id);
        res     = g_pFacade->SetSpotLightDiffuse(id, diffuse);
        cmdType = CHANGE_SPOT_LIGHT_DIFFUSE;
    }
    else
    {
        LogErr(LOG, "wtf, wrong light type!");
        return;
    }
    
    // if we failed to update entity
    if (!res)
    {
        LogErr(LOG, GenErrMsg(id, "diffuse").c_str());
        return;
    }

    // generate an "undo" cmd
    const std::string msg = GenMsgForHistory(id, "diffuse");
    g_EventsHistory.Push(CmdChangeColor(cmdType, oldVal), msg, id);

    // update editor's fields
    RefreshData(id);
}

//---------------------------------------------------------
// 1. change "specular" property of a light source attached to entity by ID
// 2. generate an "undo" command and store it into the editor's history
// 3. update related editor's field
//---------------------------------------------------------
void EnttLightController::ExecChangeSpecular(const EntityID id,
                                             const ColorRGBA& specular)
{
    assert(g_pFacade);

    bool res = false;
    ColorRGBA oldVal = { 0,0,0,0 };
    eEditorCmdType cmdType = INVALID_CMD;

    if (GetLightType() == ENTT_LIGHT_TYPE_DIRECTED)
    {
        oldVal  = g_pFacade->GetDirectedLightSpecular(id);
        res     = g_pFacade->SetDirectedLightSpecular(id, specular);
        cmdType = CHANGE_DIR_LIGHT_SPECULAR;
    }
    else if (GetLightType() == ENTT_LIGHT_TYPE_POINT)
    {
        oldVal  = g_pFacade->GetPointLightSpecular(id);
        res     = g_pFacade->SetPointLightSpecular(id, specular);
        cmdType = CHANGE_POINT_LIGHT_SPECULAR;
    }
    else if (GetLightType() == ENTT_LIGHT_TYPE_SPOT)
    {
        oldVal  = g_pFacade->GetSpotLightSpecular(id);
        res     = g_pFacade->SetSpotLightSpecular(id, specular);
        cmdType = CHANGE_SPOT_LIGHT_SPECULAR;
    }
    else
    {
        LogErr(LOG, "wtf, wrong light type!");
        return;
    }

    // if we failed to update the entity
    if (!res)
    {
        LogErr(LOG, GenErrMsg(id, "specular").c_str());
        return;
    }

    // generate an "undo" cmd
    const std::string msg = GenMsgForHistory(id, "specular");
    g_EventsHistory.Push(CmdChangeColor(cmdType, oldVal), msg, id);

    // update editor's fields
    RefreshData(id);
}

//---------------------------------------------------------
// 1. change "range" property of a light source attached to entity by ID
// 2. generate an "undo" command and store it into the editor's history
// 3. update related editor's field
//---------------------------------------------------------
void EnttLightController::ExecChangeRange(const EntityID id, const float range)
{
    assert(g_pFacade);

    bool res = false;
    float oldVal = 0.0f;
    eEditorCmdType cmdType = INVALID_CMD;

    if (GetLightType() == ENTT_LIGHT_TYPE_POINT)
    {
        oldVal  = g_pFacade->GetPointLightRange(id);
        res     = g_pFacade->SetPointLightRange(id, range);
        cmdType = CHANGE_POINT_LIGHT_RANGE;
    }
    else if (GetLightType() == ENTT_LIGHT_TYPE_POINT)
    {
        oldVal  = g_pFacade->GetSpotLightRange(id);
        res     = g_pFacade->SetSpotLightRange(id, range);
        cmdType = CHANGE_SPOT_LIGHT_RANGE;
    }
    else
    {
        LogErr(LOG, "wtf, wrong light type!");
        return;
    }

    // if we failed to update the entity
    if (!res)
    {
        LogErr(LOG, GenErrMsg(id, "range").c_str());
        return;
    }

    // generate an "undo" cmd
    const std::string msg = GenMsgForHistory(id, "range");
    g_EventsHistory.Push(CmdChangeFloat(cmdType, oldVal), msg, id);

    // update editor's fields
    RefreshData(id);
}

//---------------------------------------------------------
// 1. change "attenuation" property of a light source attached to entity by ID
// 2. generate an "undo" command and store it into the editor's history
// 3. update related editor's field
//---------------------------------------------------------
void EnttLightController::ExecChangeAttenuation(const EntityID id,
                                                const Vec3& att)
{
    assert(g_pFacade);

    bool res = false;
    Vec3 oldVal = { 0,0,0 };
    eEditorCmdType cmdType = INVALID_CMD;

    if (GetLightType() == ENTT_LIGHT_TYPE_POINT)
    {
        oldVal  = g_pFacade->GetPointLightAttenuation(id);
        res     = g_pFacade->SetPointLightAttenuation(id, att);
        cmdType = CHANGE_POINT_LIGHT_ATTENUATION;
    }
    else if (GetLightType() == ENTT_LIGHT_TYPE_SPOT)
    {
        oldVal  = g_pFacade->GetSpotLightAttenuation(id);
        res     = g_pFacade->SetSpotLightAttenuation(id, att);
        cmdType = CHANGE_SPOT_LIGHT_ATTENUATION;
    }
    else
    {
        LogErr(LOG, "wtf, wrong light type!");
        return;
    }

    // if we failed to update the entity
    if (!res)
    {
        LogErr(LOG, GenErrMsg(id, "attenuation").c_str());
        return;
    }

    // generate an "undo" cmd
    const std::string msg = GenMsgForHistory(id, "attenuation");
    g_EventsHistory.Push(CmdChangeVec3(cmdType, oldVal), msg, id);

    // update editor's fields
    RefreshData(id);
}

//---------------------------------------------------------
// 1. change "fallof / spot_exponent" property for spotlight of entity by ID
// 2. generate an "undo" command and store it into the editor's history
// 3. update related editor's field
//---------------------------------------------------------
void EnttLightController::ExecChangeSpotExponent(const EntityID id,
                                                 const float spotExponent)
{
    assert(g_pFacade);

    const float oldVal = g_pFacade->GetSpotLightSpotExponent(id);

    if (!g_pFacade->SetSpotLightSpotExponent(id, spotExponent))
    {
        LogErr(LOG, GenErrMsg(id, "spot exponent (fallof)").c_str());
        return;
    }

    // "undo" cmd
    const std::string msg = GenMsgForHistory(id, "spot exponent");
    const CmdChangeFloat cmd(CHANGE_SPOT_LIGHT_SPOT_EXPONENT, oldVal);
    g_EventsHistory.Push(cmd, msg, id);

    // update editor's fields
    RefreshData(id);
}

//---------------------------------------------------------
// UNDO the light property changing
//---------------------------------------------------------
void EnttLightController::UndoCmd(const CmdBase* pCmd,
                                  const EntityID id)
{
    assert(g_pFacade);
    assert(pCmd);
    assert(id != INVALID_ENTT_ID);

    assert(0 && "IMPLEMENT ME");
}

#if 0

//---------------------------------------------------------
// 1. change "direction" property for spotlight of entity by ID
// 2. generate an "undo" command and store it into the editor's history
// 3. update related editor's field
//---------------------------------------------------------
void EnttSpotLightController::ExecChangeDirection(IFacadeEngineToUI* g_pFacade,
    IFacadeEngineToUI* g_pFacade,
    const EntityID id,
    const Vec3& direction)
{
    const Vec3 oldDirection = g_pFacade_->GetSpotLightDirection(id);

    if (g_pFacade_->SetSpotLightDirection(id, direction))
    {
        // update editor fields
        spotLightModel_.SetDirection(direction);

        // generate an "undo" command and store it into the history
        gEventsHistory.Push(
            CmdChangeVec3(CHANGE_SPOT_LIGHT_DIRECTION, oldDirection),
            GenerateMsgForHistory(id, "direction"),
            id);
    }
    else
    {
        Core::LogErr(GenerateErrMsg(id, "direction"));
    }
}

//---------------------------------------------------------
// 1. change "direction" property for spotlight of entity by ID
// 2. generate an "undo" command and store it into the editor's history
// 3. update related editor's field
//---------------------------------------------------------
void EnttSpotLightController::ExecChangeDirectionByQuat(
    IFacadeEngineToUI* g_pFacade,
    const EntityID id,
    const Vec4& dirQuat)
{
    // rotate current direction vector of directed light source by input quaternion
    using namespace DirectX;

    const Vec3 origDirection = g_pFacade_->GetSpotLightDirection(id);
    const XMVECTOR vec = origDirection.ToXMVector();
    const XMVECTOR quat = dirQuat.ToXMVector();
    const XMVECTOR invQuat = XMQuaternionInverse(quat);

    // rotated_vec = inv_quat * vec * quat;
    XMVECTOR newVec = DirectX::XMQuaternionMultiply(invQuat, vec);
    newVec = DirectX::XMQuaternionMultiply(newVec, quat);

    if (g_pFacade_->SetSpotLightDirection(id, newVec))
    {
        // update editor fields
        spotLightModel_.SetDirection(newVec);

        // generate an "undo" command and store it into the history
        gEventsHistory.Push(
            CmdChangeVec3(CHANGE_SPOT_LIGHT_DIRECTION, origDirection),
            GenerateMsgForHistory(id, "direction"),
            id);
    }
    else
    {
        Core::LogErr(GenerateErrMsg(id, "direction"));
    }
}
#endif

} // namespace
