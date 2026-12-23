/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_model_importer.cpp
    Desc:     editor's window where we can select a model (file)
              for importing into internal model format, so we will be able
              to use it as asset

    Created:  07.12.2026 by DimaSkup
\**********************************************************************************/
#include "ui_model_importer.h"
#include <UICommon/ui_ed_state.h>
#include <UICommon/IFacadeEngineToUI.h>
#include <imgui.h>
#include <string>
#include <win_file_dialog.h>    // used to open a dialog window for file selection

namespace Editor
{

//---------------------------------------------------------
// render a window where we can select a model (file) for importing
// into internal asset model format
//---------------------------------------------------------
bool UI_ModelImporter::Render()
{
    // always center this window when appearing
    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    const ImVec2 size = ImGui::GetMainViewport()->Size / 3;
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(size, ImGuiCond_Appearing);

    bool bShowWnd = g_EditorState.showWndImportModels;

    if (ImGui::Begin("Model Import", &bShowWnd))
    {
        // how to call this new model?
        ImGui::InputText("Model name", modelName_, MAX_LEN_MODEL_NAME);

        // where to load model from?
        if (ImGui::Button("Select file"))
        {
            std::string path;
            DialogWndFileOpen(path);
            snprintf(modelFilepath_, sizeof(modelFilepath_), "%s", path.c_str());
        }

        ImGui::SameLine();

        // if we have any model selected
        if (modelFilepath_[0] != '\0')
        {
            ImGui::Text("%s", modelFilepath_);
        }

        ImGui::NewLine();

        if (ImGui::Button("Import"))
        {
            LogMsg(LOG, "import model:\n\tname: %s\n\tpath: %s", modelName_, modelFilepath_);

            if (!g_pFacade->ImportModelFromFile(modelFilepath_, modelName_))
            {
                LogErr(LOG, "can't import a model from file: %s", modelFilepath_);
            }

            bShowWnd = false;
        }
    }
    ImGui::End();
    g_EditorState.showWndImportModels = bShowWnd;

    return bShowWnd;
}


} // namespace

