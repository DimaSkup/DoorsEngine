/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_ed_entt_animation_controller.h
    Desc:     editor controller (MVC pattern) for execution/undoing of commands
              related to changing of entity animations

    Created:  24.12.2025  by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "ui_ed_entt_animation_controller.h"
#include "../Model/ui_ed_entt_animation_data.h"     // MVC model
#include <UICommon/ui_ed_cmd.h>
#include <UICommon/IFacadeEngineToUI.h>

#pragma warning (disable : 4996)


namespace Editor
{

//---------------------------------------------------------
// constructor
//---------------------------------------------------------
EnttAnimationController::EnttAnimationController()
{
    pData_ = NEW EnttAnimationData();
    assert(pData_);
}

//---------------------------------------------------------
// destructor
//---------------------------------------------------------
EnttAnimationController::~EnttAnimationController()
{
    SafeDelete(pData_);
}

//---------------------------------------------------------
// Desc:  load animations data related to entity by id
//---------------------------------------------------------
void EnttAnimationController::LoadData(const EntityID id)
{
    assert(g_pFacade);
    assert(pData_);

    const SkeletonID skeletonId = g_pFacade->GetEnttSkeletonId(id);

    // if there is no skeleton and animation for this entity...
    if (skeletonId == 0)
    {
        const char* name = g_pFacade->GetEnttNameById(id);
        LogErr(LOG, "no animation skeleton for entity (id: %" PRIu32 ", name: %s)", id, name);
        return;
    }

    pData_->skeletonId   = skeletonId;
    pData_->animationId  = g_pFacade->GetEnttAnimationId(id);
    pData_->currAnimTime = g_pFacade->GetEnttCurrAnimTime(id);
    pData_->endAnimTime  = g_pFacade->GetEnttEndAnimTime(id);

    // get a list of all animations names related to this skeleton
    pData_->animNames = (cvector<AnimationName>*)g_pFacade->GetSkeletonAnimNames(skeletonId);

    // store a name of current skeleton
    const char* skeletonName = g_pFacade->GetSkeletonName(skeletonId);
    strncpy(pData_->skeletonName.name, skeletonName, MAX_LEN_SKELETON_NAME);

    // store a name of current animation
    const char* animName = g_pFacade->GetSkeletonAnimName(skeletonId, pData_->animationId);
    strncpy(pData_->currAnimName.name, animName, MAX_LEN_ANIMATION_NAME);
}

//---------------------------------------------------------
// execute a command to modify animations stuff of entity by enttId
//---------------------------------------------------------
void EnttAnimationController::ExecCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(g_pFacade);
    assert(pCmd);

    switch (pCmd->type_)
    {
        case CHANGE_ENTITY_ANIMATION_SKELETON:
        {
            printf("change skeleton for entt: %u\n", id);
            break;
        }

        case CHANGE_ENTITY_ANIMATION_TYPE:
        {
            const AnimationID newAnimId = (AnimationID)pCmd->GetFloat();

            if (g_pFacade->SetEnttSkeletonAnimation(id, newAnimId))
                LoadData(id);
            break;
        }

        default:
            LogErr(LOG, "unknown cmd (code: %d, entt_id: %d)", pCmd->type_, (int)id);
    }
}

//---------------------------------------------------------
// undo a command which modified animations stuff of entity by id
//---------------------------------------------------------
void EnttAnimationController::UndoCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(g_pFacade);
    assert(pCmd);
    assert(id != INVALID_ENTT_ID);

    assert(0 && "IMPLEMENT ME");
}

} // namespace
