// =================================================================================
// Filename:    ui_ed_model_browser.cpp
// 
// Created:     22.03.2025 by DimaSkup
// =================================================================================
#include <CoreCommon/pch.h>
#include "ui_ed_model_browser.h"
#include <UICommon/IFacadeEngineToUI.h>
#include <cvector.h>
#include <imgui.h>

namespace Editor
{

//---------------------------------------------------------
// print a selectable list of models names
//---------------------------------------------------------
void UIModelsBrowser::RenderModelsNamesList()
{
    assert(g_pFacade);

    const ImGuiSelectableFlags flags = ImGuiSelectableFlags_DontClosePopups;

    assert(0 && "refactor to prevent dynamic allocation when cvector<std::string>:  get each name of model separately by its ID");
    cvector<std::string> modelsNames;
    g_pFacade->GetModelsNamesList(modelsNames);

    for (const std::string& name : modelsNames)
    {
        const char* label = name.c_str();
        const bool bSelected = (strcmp(selectedModelName_, label) == 0);

        if (ImGui::Selectable(label, bSelected, flags))
            snprintf(selectedModelName_, sizeof(selectedModelName_), label);
    }
}

} // namespace
