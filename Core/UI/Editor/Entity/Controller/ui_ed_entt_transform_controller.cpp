// =================================================================================
// Filename:      ui_ed_entt_transform_controller.cpp
// 
// Created:       20.02.25  by DimaSkup
// =================================================================================
#include <CoreCommon/pch.h>
#include "ui_ed_entt_transform_controller.h"

#include <UICommon/ui_ed_events_history.h>
#include <UICommon/ui_ed_cmd.h>
#include <UICommon/IFacadeEngineToUI.h>

#pragma warning (disable : 4996)


namespace Editor
{

//---------------------------------------------------------
// Desc:  execute the entity changes according to the input command
//---------------------------------------------------------
void EnttTransformController::ExecCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(pCmd);

    switch (pCmd->type_)
    {
        case CHANGE_ENTITY_POSITION:
            ExecChangePos(id, pCmd->GetVec3());
            break;

        case CHANGE_ENTITY_ROTATION:
            // rotate entt using quaternion (so get vec4)
            ExecChangeRot(id, pCmd->GetVec4());
            break;

        case CHANGE_ENTITY_SCALE:
            ExecChangeScale(id, pCmd->GetFloat());
            break;

        default:
            LogErr(LOG, "Unknown entt transform command (cmd: %d, entt_id: %" PRIu32 ")", pCmd->type_, id);
    }
}

//---------------------------------------------------------
// Desc:  execute "undo" command according to input type for entity by id
//---------------------------------------------------------
void EnttTransformController::UndoCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(pCmd);

    switch (pCmd->type_)
    {
        case CHANGE_ENTITY_POSITION:
            UndoChangePos(id, pCmd->GetVec3());
            break;

        case CHANGE_ENTITY_ROTATION:
            // undo change of rotation using the inverse quaternion (so get vec4)
            UndoChangeRot(id, pCmd->GetVec4());
            break;

        case CHANGE_ENTITY_SCALE:
            UndoChangeScale(id, pCmd->GetFloat());
            break;

        default:
            LogErr(LOG, "unknown transform undo command (cmd: %d; entt_id: %" PRIu32 ")", pCmd->type_, id);
    }
}

//---------------------------------------------------------
// Desc:  load/reload data of currently selected entity by ID
//        so we will be able to see refreshed data in the editor
//---------------------------------------------------------
void EnttTransformController::LoadData(const EntityID id)
{
    assert(g_pFacade);
    assert(id != INVALID_ENTT_ID);

    Vec3 pos;
    Vec3 dir;
    Vec4 rotQuat;
    float scale = 0.0f;

    if (!g_pFacade->GetEnttTransformData(id, pos, dir, rotQuat, scale))
    {
        LogErr(LOG, "can't gather data for entt '%s' (id: %d)", g_pFacade->GetEnttNameById(id), id);
        return;
    }

    data_.SetData(pos, dir, rotQuat, scale);
}

// =================================================================================
// Private API: commands executors
// =================================================================================

static std::string GenMsgForHistory(const EntityID id, const char* propName)
{
    assert(g_pFacade);
    assert(propName && propName[0] != '\0');

    const char* fmt = "changed '%s' of entt '%s' (id: %d)";

    char buf[512];
    snprintf(buf, sizeof(buf), fmt, propName, g_pFacade->GetEnttNameById(id), id);

    return buf;
}

//---------------------------------------------------------

static std::string GenErrMsg(const EntityID id, const char* propName)
{
    assert(g_pFacade);
    assert(propName && propName[0] != '\0');

    const char* fmt = "can't change '%s' of entt '%s' (id: %d)";

    char buf[512];
    snprintf(buf, sizeof(buf), fmt, propName, g_pFacade->GetEnttNameById(id), id);

    return buf;
}

//---------------------------------------------------------
// 1. update position of input entity by id
// 2. generate an "undo" command and store it into the editor's history
// 3. update editor's field
//---------------------------------------------------------
void EnttTransformController::ExecChangePos(const EntityID id, const Vec3& pos)
{
    assert(g_pFacade);
    assert(id != INVALID_ENTT_ID);

    if (!g_pFacade->SetEnttPosition(id, pos))
    {
        LogErr(LOG, GenErrMsg(id, "position").c_str());
        return;
    }

    const Vec3 oldPos = data_.position_;
    const CmdChangeVec3 undoCmd(CHANGE_ENTITY_POSITION, oldPos);
    g_EventsHistory.Push(undoCmd, GenMsgForHistory(id, "position"), id);

    // update editor's field
    data_.position_ = pos;
}

//---------------------------------------------------------
// 1. update rotation of input entity by id
// 2. update editor fields
// 3. generate an "undo" command and store it into the editor's history
//---------------------------------------------------------
void EnttTransformController::ExecChangeRot(const EntityID id, const Vec4& Q)
{
    assert(g_pFacade);
    assert(id != INVALID_ENTT_ID);

    if (!g_pFacade->RotateEnttByQuat(id, Q))
    {
        LogErr(LOG, GenErrMsg(id, "rotation").c_str());
        return;
    }

    // update editor's fields
    data_.direction_ = g_pFacade->GetEnttDirection(id);
    data_.rotQuat_   = g_pFacade->GetEnttRotQuat(id);

    // generate "undo"
    const DirectX::XMVECTOR xmInvQuat = DirectX::XMQuaternionInverse({ Q.x, Q.y, Q.z, Q.w });

    const Vec4          invQuat(xmInvQuat.m128_f32);
    const CmdChangeVec4 undoCmd(CHANGE_ENTITY_ROTATION, invQuat);
    g_EventsHistory.Push(undoCmd, GenMsgForHistory(id, "rotation"), id);
}

//---------------------------------------------------------
// 1. update uniform scale of input entity by id
// 2. update editor fields
// 3. generate an "undo" command and store it into the editor's history
//---------------------------------------------------------
void EnttTransformController::ExecChangeScale(const EntityID id, const float scale)
{
    assert(g_pFacade);
    assert(id != INVALID_ENTT_ID);
    assert(scale > 0);

    if (!g_pFacade->SetEnttScale(id, scale))
    {
        LogErr(LOG, GenErrMsg(id, "scale").c_str());
        return;
    }

    // generate "undo"
    const float oldScale = data_.uniformScale_;
    const CmdChangeFloat undoCmd(CHANGE_ENTITY_SCALE, oldScale);
    g_EventsHistory.Push(undoCmd, GenMsgForHistory(id, "scale"), id);

    // update editor's field
    data_.uniformScale_ = scale;
}


// =================================================================================
// Private API: Undo / alternative undo
// =================================================================================

//---------------------------------------------------------
// Desc:  undo change of the entity position
//        (execute the reverted command - just set the prev position)
//---------------------------------------------------------
void EnttTransformController::UndoChangePos(const EntityID id, const Vec3& pos)
{
    assert(g_pFacade);

    if (g_pFacade->SetEnttPosition(id, pos))                   // update entity
        data_.position_ = pos;                                 // update editor fields
}

//---------------------------------------------------------
// Desc:  undo change of the entity rotation using the inverse
//        of the original rotation quaternion
//---------------------------------------------------------
void EnttTransformController::UndoChangeRot(const EntityID id, const Vec4& invRotQuat)
{
    assert(g_pFacade);

    if (g_pFacade->RotateEnttByQuat(id, invRotQuat))             // update entity
    {
        data_.direction_ = g_pFacade->GetEnttDirection(id);      // update editor fields
        data_.rotQuat_   = g_pFacade->GetEnttRotQuat(id);
    }
}

//---------------------------------------------------------
// Desc:  undo change of the entity uniform scale
//---------------------------------------------------------
void EnttTransformController::UndoChangeScale(const EntityID id, const float scale)
{
    assert(g_pFacade);

    if (g_pFacade->SetEnttScale(id, scale))                     // update entity
        data_.uniformScale_ = scale;                            // update editor fields
}

} // namespace
