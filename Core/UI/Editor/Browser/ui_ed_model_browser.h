// =================================================================================
// Filename:    ui_ed_model_browser.h
// Description: a common element which is used several times in the editor and
//              represents a selectable (!) list of models
//              (it can be a list of names or pictures of these models/assets)
//
// Created:     22.03.2025 by DimaSkup
// =================================================================================
#pragma once

#include <types.h>

namespace Editor
{

class UIModelsBrowser
{
public:
    void RenderModelsNamesList(void);

private:
    char selectedModelName_[MAX_LEN_MODEL_NAME];
};

}; // namespace
