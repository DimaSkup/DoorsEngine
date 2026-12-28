// =================================================================================
// Filename:   ui_ed_panels.cpp
// 
// Created:    08.01.25 by DimaSkup
// =================================================================================
#include <CoreCommon/pch.h>
#include "ui_ed_panels.h"

#include <UICommon/ui_ed_state.h>
#include <UICommon/ui_ed_events_history.h>

#include <UICommon/IFacadeEngineToUI.h>
#include <imgui.h>

#pragma warning (disable : 4996)


namespace Editor
{

//---------------------------------------------------------
// initialize the editor's panels
//---------------------------------------------------------
void EditorPanels::Init(void)
{
}

//---------------------------------------------------------
// visualize the editor's panels
//---------------------------------------------------------
void EditorPanels::Render()
{
    RenderEntitiesListWnd();
    RenderPropertiesControllerWnd();
    RenderDebugPanel();
    RenderLogPanel();
    RenderEditorEventHistory();

    if (g_EditorState.showWndModelsBrowser)
        RenderModelsBrowser();

    if (g_EditorState.showWndTexturesBrowser)
        RenderTexturesBrowser();

    if (g_EditorState.showWndMaterialsBrowser)
        RenderMaterialsBrowser();

    if (g_EditorState.showWndModelScreenshot)
    {
        bool open = g_EditorState.showWndModelScreenshot;
        modelScreenshot_.Render(&open);
        g_EditorState.showWndModelScreenshot = open;
    }
}

//---------------------------------------------------------
// Desc:   show logger messages in a separate window
//---------------------------------------------------------
void EditorPanels::RenderLogPanel()
{
    if (ImGui::Begin("Log"))
    {
        constexpr ImVec4 textColors[4] = {
            ImVec4(0, 1, 0, 1),             // green:  color for LOG_TYPE_MESSAGE
            ImVec4(1, 1, 1, 1),             // white:  color for LOG_TYPE_DEBUG
            ImVec4(1, 0, 0, 1),             // red:    color for LOG_TYPE_ERROR
            ImVec4(1, 1, 0, 1)              // yellow: color for LOG_TYPE_FORMATTED
        };

        for (int i = 0; i < GetNumLogMsgs(); ++i)
        {
            const eLogType logType = GetLogTypeByIdx(i);
            const char*    logMsg  = GetLogTextByIdx(i);

            ImGui::TextColored(textColors[logType], logMsg);
        }
    }
    ImGui::End();
}

//---------------------------------------------------------
// Desc:   render a list of models assets into a separate window (models browser)
//---------------------------------------------------------
void EditorPanels::RenderModelsBrowser()
{
    bool showWndTexturesBrowser = g_EditorState.showWndTexturesBrowser;

    if (ImGui::Begin("Models browser", &showWndTexturesBrowser))
    {
        modelsBrowser_.RenderModelsNamesList();
    }
    ImGui::End();
    g_EditorState.showWndTexturesBrowser = showWndTexturesBrowser;
}

//---------------------------------------------------------
// Desc:   render a list of textures icons into a separate window (textures browser);
//         in the browser we can add/remove/observe currently loaded textures
//---------------------------------------------------------
void EditorPanels::RenderTexturesBrowser()
{
    const float wndSizeX = texturesBrowser_.GetWndSizeX();
    const float wndSizeY = texturesBrowser_.GetWndSizeY();
    ImGui::SetNextWindowSize(ImVec2(wndSizeX, wndSizeY), ImGuiCond_FirstUseEver);

    bool showWndTexBrowser = g_EditorState.showWndTexturesBrowser;

    if (ImGui::Begin("Textures browser", &showWndTexBrowser, ImGuiWindowFlags_MenuBar))
    {
        texturesBrowser_.Render(&showWndTexBrowser);
    }
    ImGui::End();
    g_EditorState.showWndTexturesBrowser = showWndTexBrowser;
}

//---------------------------------------------------------
// Desc:   render a list of materials icons (spheres with material)
//         into a separate window (material browser)
//---------------------------------------------------------
void EditorPanels::RenderMaterialsBrowser()
{
    const float wndSizeX = materialsBrowser_.GetWndSizeX();
    const float wndSizeY = materialsBrowser_.GetWndSizeY();
    ImGui::SetNextWindowSize(ImVec2(wndSizeX, wndSizeY), ImGuiCond_FirstUseEver);

    bool showWndMatBrowser = g_EditorState.showWndMaterialsBrowser;

    if (ImGui::Begin("Materials browser", &showWndMatBrowser, ImGuiWindowFlags_None))
    {
        materialsBrowser_.Render();
    }
    ImGui::End();
    g_EditorState.showWndMaterialsBrowser = showWndMatBrowser;
}

//---------------------------------------------------------
// Desc:   render a list of editor's events (history)
//---------------------------------------------------------
void EditorPanels::RenderEditorEventHistory()
{
    if (ImGui::Begin("Events history"))
    {
        const std::deque<HistoryItem>& eventsHistory = g_EventsHistory.history_;
        int idx = 0;

        for (auto it = eventsHistory.begin(); it != eventsHistory.end(); ++it)
        {
            ImGui::Text("Event[%d]: %s", idx, it->msg_.c_str());
            ++idx;
        }
    }
    ImGui::End();
}

//---------------------------------------------------------
// Desc:   render the scene hierarchy list
//---------------------------------------------------------
void EditorPanels::RenderEntitiesListWnd()
{
    bool showWndEnttsList = g_EditorState.showWndEnttsList;

    if (ImGui::Begin("Entities List", &showWndEnttsList))
    {
        const cvector<EntityID>& enttsIds = *g_pFacade->GetAllEnttsIDs();
        const EntityID     selectedEnttId = g_EditorState.selectedEnttId;

        // render selectable menu with pairs [entt_id => entt_name]
        // (start from 1 to skip "invalid" entity by index 0)
        for (index i = 1; i < enttsIds.size(); ++i)
        {
            const EntityID    id = enttsIds[i];
            const char*     name = g_pFacade->GetEnttNameById(id);
            const bool bSelected = (enttsIds[i] == selectedEnttId);

            char label[64];
            sprintf(label, "[%" PRIu32 "]: %s", id, name);
            
            if (ImGui::Selectable(label, bSelected, ImGuiSelectableFlags_AllowDoubleClick))
            {
                enttEditorController_.SetSelectedEntt(id);   // and update the editor to show data of this entt

                // if we do double click on the selectable item we move our camera
                // to this item in world and focus on it
                if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0))
                {
                    g_pFacade->FocusCameraOnEntity(id);
                    g_EditorState.gizmoOperation = 7;   // ImGizmo::OPERATION::TRANSLATE
                }
            }
        }
    }
    ImGui::End();
    g_EditorState.showWndEnttsList = showWndEnttsList;
}

//---------------------------------------------------------
// Desc:   render a panel with debug info and some fields for debugging 
//---------------------------------------------------------
void EditorPanels::RenderDebugPanel()
{
    if (ImGui::Begin("Debug"))
    {
        ImGuiIO& io = ImGui::GetIO();

        ImGui::SeparatorText("Common data:");

        ImGui::Text("mouse pos: %f %f", io.MousePos.x, io.MousePos.y);
        ImGui::Text("is clicked: %d", (int)ImGui::IsMouseDown(ImGuiMouseButton_Left));

        // show fps and frame time
        ImGui::Text("Fps:        %d", Sys_GetFps());
        ImGui::Text("Frame time: %f", Sys_GetDeltaTime() * 0.001f);

        const Vec3 camPos = Sys_GetCameraPos();
        const Vec3 camDir = Sys_GetCameraDir();
        ImGui::Text("Camera pos: %.2f %.2f %.2f", camPos.x, camPos.y, camPos.z);
        ImGui::Text("Camera dir: %.2f %.2f %.2f", camDir.x, camDir.y, camDir.z);

        //-------------------------------------------------


        postFxController_.Render();

        //-------------------------------------------------

        // show debug options
        if (ImGui::TreeNode("Debug:"))
        {
            debugControl_.Render();
            ImGui::TreePop();
        }
    }
    ImGui::End();
}

//---------------------------------------------------------
// Desc:  a little helper for rendering weather control fields
// NOTE:  I check fucking nothing (input args), so be careful
//---------------------------------------------------------
inline void DragWeatherParam(const char* label, const eWeatherParam param)
{
    assert(label && label[0] != '\0');

    float value = g_pFacade->GetWeatherParam(param);

    if (ImGui::DragFloat(label, &value, 0.01f))
        g_pFacade->SetWeatherParam(param, value);
}

//---------------------------------------------------------
// Desc:   render editor elements which are responsible for editing of:
//         sky, scene fog, entities, grass, etc.
//---------------------------------------------------------
void EditorPanels::RenderPropertiesControllerWnd()
{
    bool showWndEnttProperties = g_EditorState.showWndEnttProperties;

    if (ImGui::Begin("Properties"), &showWndEnttProperties)
    {
        // if we have selected any entity
        if (g_EditorState.selectedEnttId != INVALID_ENTT_ID)
            enttEditorController_.Render();
        

        if (ImGui::TreeNodeEx("Weather control", ImGuiTreeNodeFlags_SpanFullWidth))
        {
            fogEditor_.Render();

            DragWeatherParam("wind direction x", WEATHER_WIND_DIR_X);
            DragWeatherParam("wind direction y", WEATHER_WIND_DIR_Y);
            DragWeatherParam("wind direction z", WEATHER_WIND_DIR_Z);

            DragWeatherParam("wind speed",       WEATHER_WIND_SPEED);
            DragWeatherParam("wind strenght",    WEATHER_WIND_STRENGTH);
            DragWeatherParam("wave amplitude",   WEATHER_WAVE_AMPLITUDE);
            DragWeatherParam("turbulence",       WEATHER_TURBULENCE);
            DragWeatherParam("gust decay",       WEATHER_GUST_DECAY);
            DragWeatherParam("gust power",       WEATHER_GUST_POWER);
            DragWeatherParam("wave frequency",   WEATHER_WAVE_FREQUENCY);
            DragWeatherParam("bend scale",       WEATHER_BEND_SCALE);
            DragWeatherParam("sway distance",    WEATHER_SWAY_DISTANCE);

            ImGui::TreePop();
        }

        if (ImGui::TreeNodeEx("SkyEditor", ImGuiTreeNodeFlags_SpanFullWidth))
        {
            skyEditor_.Render();
            ImGui::TreePop();
        }

        if (ImGui::TreeNodeEx("GrassEditor", ImGuiTreeNodeFlags_SpanFullWidth))
        {
            float distFullSize = g_pFacade->GetGrassDistFullSize();
            float distVisible  = g_pFacade->GetGrassDistVisible();

            // setup a distance from camera where grass is in its full size
            if (ImGui::DragFloat("dist full size", &distFullSize, 1.0f, 0.0f, distVisible))
            {
                if (distFullSize >= 0 && distFullSize <= distVisible)
                    g_pFacade->SetGrassDistFullSize(distFullSize);
            }

            // setup distance from the camera after which we don't see any grass
            // ALSO from distFullSize to distVisible grass instances are linearly getting smaller until it won't dissapear
            if (ImGui::DragFloat("dist visible", &distVisible, 1.0f, distFullSize))
            {
                if (distVisible >= 0 && distVisible >= distFullSize)
                    g_pFacade->SetGrassDistVisible(distVisible);
            }

            ImGui::TreePop();
        }


        if (ImGui::TreeNodeEx("TerrainEditor", ImGuiTreeNodeFlags_SpanFullWidth))
        {
            int numMaxLOD = g_pFacade->GetTerrainNumMaxLOD();

            for (int i = 0; i <= numMaxLOD; ++i)
            {
                int dist = g_pFacade->GetTerrainDistanceToLOD(i);

                ImGui::Text("LOD %d:  ", i);
                ImGui::SameLine();
                ImGui::PushID(i);

                // LOD distance control
                if (ImGui::DragInt("distance", &dist, 1.0f, 0))
                {
                    g_pFacade->SetTerrainDistanceToLOD(i, dist);
                }
                ImGui::PopID();
            }

            ImGui::TreePop();
        }
    }
    ImGui::End();
    g_EditorState.showWndEnttProperties = showWndEnttProperties;
}

//---------------------------------------------------------
// Desc:   render a modal window for loading/importing/generation of assets
//---------------------------------------------------------
void EditorPanels::RenderWndModelAssetsCreation(bool* pOpen)
{
    ImGuiViewport* pViewport = ImGui::GetMainViewport();

    const ImVec2 wndSize     = { 0.5f * pViewport->Size.x, 0.5f * pViewport->Size.y };
    const ImVec2 halfWndSize = { 0.5f * wndSize.x, 0.5f * wndSize.y };
    const ImVec2 midPoint    = wndSize;
    const ImVec2 pos         = { midPoint.x - halfWndSize.x, midPoint.y - halfWndSize.y };

    ImGui::SetNextWindowSize(wndSize, ImGuiCond_Once);
    ImGui::SetNextWindowPos(pos, ImGuiCond_Once);

    if (ImGui::Begin("Assets creator", pOpen))
    {
        if (ImGui::BeginTabBar("##TabBarAssetsControl"))
        {
            if (ImGui::BeginTabItem("Load"))
            {
                ImGui::Text("Load a new asset from the engine internal format ");
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Import"))
            {
                ImGui::Text("Import a new asset from the external format");
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Create"))
            {
                ImGui::Text("Create (generate) a new asset");
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }

    ImGui::End();
}

} // namespace
