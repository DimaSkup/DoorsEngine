// ====================================================================================
// Filename:      ui_ed_entt_transform_view.h
// Description:   (MVC view)
//                fields for changing transformation of the selected entity
// 
// Created:       01.01.25
// ====================================================================================
#pragma once

namespace Editor
{

//---------------------------------------------------------
// forward declarations
//---------------------------------------------------------
class IEditorController;
class EnttTransformData;


class EnttTransformView
{
public:
    void Render(IEditorController* pController, const EnttTransformData* pData);
};

}
