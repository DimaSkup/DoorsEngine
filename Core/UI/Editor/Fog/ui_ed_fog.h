// =================================================================================
// Filename:       ui_ed_fog.h
// Description:    handle all the fog editor events and executes changes
// Created:        30.09.2026 by DimaSkup
// =================================================================================
#pragma once

#include "../UICommon/ui_ieditor_controller.h"

namespace Editor
{

class FogEditor : public IEditorController
{
public:
    void Render(void);

    virtual void ExecCmd(const CmdBase* pCmd) override;
    virtual void UndoCmd(const CmdBase* pCmd, const EntityID id) override;
};

}
