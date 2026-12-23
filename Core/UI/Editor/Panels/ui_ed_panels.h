// =================================================================================
// Filename:     ui_ed_panels.h
// Description:  wrapper for rendering and handling editor's panels
// Created:      08.01.25 by DimaSkup
// =================================================================================
#pragma once

#include "../Browser/ui_ed_model_browser.h"
#include "../Browser/ui_ed_texture_browser.h"
#include "../Browser/ui_ed_material_browser.h"

#include "../Tools/model_screenshot.h"
#include "../Debug/ui_ed_debug_control.h"
#include "../Entity/ui_ed_entt_controller.h"
#include "../Fog/ui_ed_fog.h"
#include "../Sky/ui_ed_sky.h"
#include "ui_post_fx_control.h"


namespace Editor
{

class EditorPanels
{
public:
    void Init(void);
    void Render(void);

private:
    void RenderEntitiesListWnd();
    void RenderPropertiesControllerWnd();
    void RenderDebugPanel();
    void RenderLogPanel();
    void RenderModelsBrowser();
    void RenderTexturesBrowser();
    void RenderMaterialsBrowser();
    void RenderEditorEventHistory();

    void RenderWndModelAssetsCreation(bool* pOpen);

public:
    DebugControl          debugControl_;
    EnttEditorController  enttEditorController_;
    FogEditor             fogEditor_;
    SkyEditor             skyEditor_;

private:
    UITexturesBrowser     texturesBrowser_;
    UIMaterialsBrowser    materialsBrowser_;
    UIModelsBrowser       modelsBrowser_;
    ModelScreenshot       modelScreenshot_;
    UI_PostFxControl      postFxController_;
};

} // namespace
