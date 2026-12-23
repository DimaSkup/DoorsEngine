// =================================================================================
// Filename:      ui_ed_entt_transform_controller.h
// Description:   editor controller for execution/undoing of commands 
//                related to entities transformation (changing pos, dir, scale)
// 
// Created:       20.02.25  by DimaSkup
// =================================================================================
#pragma once

#include "../Model/ui_ed_entt_transform_data.h"   // data container


namespace Editor
{

// forward declarations
class CmdBase;

//--------------------------------

class EnttTransformController
{
public:
    void LoadData(const EntityID id);

    void ExecCmd(const CmdBase* pCmd, const EntityID id);
    void UndoCmd(const CmdBase* pCmd, const EntityID id);

    const EnttTransformData* GetData() const { return &data_; }

private:
    void ExecChangePos  (const EntityID id, const Vec3& pos);
    void ExecChangeRot  (const EntityID id, const Vec4& rotationQuat);
    void ExecChangeScale(const EntityID id, const float scale);
    
    void UndoChangePos  (const EntityID id, const Vec3& pos);
    void UndoChangeRot  (const EntityID id, const Vec4& rotQuat);
    void UndoChangeScale(const EntityID id, const float uniformScale);

private:
    EnttTransformData data_;
};

} // namespace
