//---------------------------------------------------------
// Desc:  (view: a part of MVC pattern)
//        draw a fields for controlling particles of the selected entity
//---------------------------------------------------------
#pragma once

namespace Editor
{
//---------------------------------------------------------
// forward declaration
//---------------------------------------------------------
class IEditorController;
struct EnttParticlesModel;

//---------------------------------------------------------

class EnttParticlesView
{
public:
    void Render(IEditorController* pController, const EnttParticlesModel* pData);
};

} // namespace
