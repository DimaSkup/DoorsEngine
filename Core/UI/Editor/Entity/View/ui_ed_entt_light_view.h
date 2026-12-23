// =================================================================================
// Filename:     ui_ed_entt_light_view.h
// Description:  (MVC view)
//               editor's fields for control a light source attached to the selected entity
// 
// Created:      30.01.25  by DimaSkup
// =================================================================================
#pragma once

namespace Editor
{
// forward declaration
class IEditorController;
class EnttDirLightData;
class EnttPointLightData;
class EnttSpotLightData;

class EnttLightView
{
public:
	void Render(IEditorController* pController, const EnttDirLightData*   pData);
    void Render(IEditorController* pController, const EnttPointLightData* pData);
	void Render(IEditorController* pController, const EnttSpotLightData*  pData);
};

}
