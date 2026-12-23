// =================================================================================
// Filename:     IEditorController.h
// Description:  declares a pure virtual interface for each editor controller
// =================================================================================
#pragma once

#include <types.h>

namespace Editor
{

// forward declaration (pointer use only)
class CmdBase;

//---------------------------------------------------------

class IEditorController
{
public:
    // execute command and store this change into the events history
    virtual void ExecCmd(const CmdBase* pCmd) = 0;

    // undo/alt_undo an event from the events history
    virtual void UndoCmd(const CmdBase* pCmd, const EntityID id) = 0;
};

}
