// =================================================================================
// Filename:  ui_ed_sky.h
// Desc:      editing the sky
// Created:   30.09.2026 by DimaSkup
// =================================================================================
#pragma once

#include "../UICommon/ui_ieditor_controller.h"

namespace Editor
{

class SkyEditor : public IEditorController
{
public:
    void Render(void);

    virtual void ExecCmd(const CmdBase* pCmd) override;
    virtual void UndoCmd(const CmdBase* pCmd, const EntityID id) override;
};

} // namespace
