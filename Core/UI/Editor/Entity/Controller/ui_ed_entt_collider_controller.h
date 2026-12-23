/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_ed_entt_collider_controller.h
    Desc:     editor controller (MVC pattern) for execution/undoing of commands
              related to changing of entity collider (boundings)

    Created:  27.05.2026 by DimaSkup
\**********************************************************************************/
#pragma once
#include <types.h>

namespace Editor
{

//---------------------------------------------------------
// forward declarations (pointer use only)
//---------------------------------------------------------
struct EnttColliderData;    // MVC model
class CmdBase;

//---------------------------------------------------------
// class name:  EnttColliderController
//---------------------------------------------------------
class EnttColliderController
{
public:
    EnttColliderController();
    ~EnttColliderController();

    void LoadData(const EntityID id);
    const EnttColliderData* GetData() const;

    void ExecCmd(const CmdBase* pCmd, const EntityID id);
    void UndoCmd(const CmdBase* pCmd, const EntityID id);

private:
    EnttColliderData* pData_;
};

} // namespace
