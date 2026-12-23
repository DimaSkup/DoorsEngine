// =================================================================================
// Filename:  ui_ed_entt_particles_controller.h
// Desc:      (MVC controller)
//            execution/undoing of commands for particles modification of the selected entity
// 
// Created:   04.08.25  by DimaSkup
// =================================================================================
#pragma once

#include "../Model/ui_ed_entt_particles_data.h"   // MVC model


namespace Editor
{

//---------------------------------------------------------
// forward declarations
//---------------------------------------------------------
class CmdBase;

//---------------------------------------------------------

class EnttParticlesController
{
public:
    EnttParticlesController() {};

    void LoadData(const EntityID id);

    void ExecCmd(const CmdBase* pCmd, const EntityID id);
    void UndoCmd(const CmdBase* pCmd, const EntityID id);

    const EnttParticlesModel* GetData() const { return &model_; }

private:
    EnttParticlesModel model_;
};

} // namespace
