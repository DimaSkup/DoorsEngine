/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: ui_model_importer.h
    Desc:     editor's window where we can select a model (file)
              for importing into internal model format, so we will be able
              to use it as asset

    Created:  07.12.2026 by DimaSkup
\**********************************************************************************/
#pragma once

#include <consts.h>

namespace Editor
{

class UI_ModelImporter
{
public:
    bool Render();

private:
    char modelName_[MAX_LEN_MODEL_NAME]{ '\0' };
    char modelFilepath_[1024]{ L'\0' };
};

} // namespace
