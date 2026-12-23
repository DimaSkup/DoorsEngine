// =================================================================================
// Filename:  ui_ed_entt_light_controller.h
// Desc:      (MVC controller)
//            execution/undoing of commands for modification
//            a light source of the selected entity
// 
// Created:   29.09.2026 by DimaSkup
// =================================================================================
#pragma once

#include <types.h>
#include <ui_ed_color.h>
#include "../../UICommon/ui_ed_types.h"


namespace Editor
{

//---------------------------------------------------------
// forward declaration
//---------------------------------------------------------
class CmdBase;
class EnttDirLightData;
class EnttPointLightData;
class EnttSpotLightData;

//---------------------------------------------------------

class EnttLightController
{
public:
    EnttLightController();

    void LoadData(const EntityID id);

    void ExecCmd(const CmdBase* pCmd, const EntityID id);
    void UndoCmd(const CmdBase* pCmd, const EntityID id);

    eEnttLightType            GetLightType() const;

    const EnttDirLightData*   GetDirLightData()   const { return pDirLightData_; }
    const EnttPointLightData* GetPointLightData() const { return pPointLightData_; }
    const EnttSpotLightData*  GetSpotLightData()  const { return pSpotLightData_;  }

private:
    void RefreshData(const EntityID id);

    // execute change of entt's light props
    void ExecChangeActivation  (const EntityID id, const float isActive);
    void ExecChangeAmbient     (const EntityID id, const ColorRGBA& ambient);
    void ExecChangeDiffuse     (const EntityID id, const ColorRGBA& diffuse);
    void ExecChangeSpecular    (const EntityID id, const ColorRGBA& specular);
    void ExecChangeRange       (const EntityID id, const float range);
    void ExecChangeAttenuation (const EntityID id, const Vec3& att);
    void ExecChangeSpotExponent(const EntityID id, const float spotExponent);

private:
    // MVC models (at the moment only one ptr is initialized, and others are nullptr)
    EnttDirLightData*   pDirLightData_;
    EnttPointLightData* pPointLightData_;
    EnttSpotLightData*  pSpotLightData_;
};

} // namespace
