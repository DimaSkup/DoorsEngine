/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_ed_entt_animation_controller.h
    Desc:     (MVC controller)
              commands execution/undoing for animations modification of the selected entity

    Created:  24.12.2025  by DimaSkup
\**********************************************************************************/
#pragma once

#include <types.h>

namespace Editor
{

//---------------------------------------------------------
// forward declarations (pointer use only)
//---------------------------------------------------------
class EnttAnimationData;    // MVC model
class CmdBase;

//---------------------------------------------------------
// class name:  EnttAnimationController
//---------------------------------------------------------
class EnttAnimationController
{
public:
    EnttAnimationController();
    ~EnttAnimationController();

    void LoadData(const EntityID id);
    void ExecCmd(const CmdBase* pCmd, const EntityID id);
    void UndoCmd(const CmdBase* pCmd, const EntityID id);

    const EnttAnimationData* GetData() const { return pData_; }

private:
    EnttAnimationData* pData_;
};

}
