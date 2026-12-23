// =================================================================================
// Filename:     ui_ed_main_menu_bar.h
// Description:  main menu bar (on the top of the editor)
// 
// Created:      08.01.25 by DimaSkup
// =================================================================================
#pragma once

namespace Editor
{

class MainMenuBar
{
public:
    void RenderBar();
    void RenderWndEngineOptions (bool* pOpen);
  
private:
    void ShowOptionsGui();
    void ShowFontSelector();
};

}
