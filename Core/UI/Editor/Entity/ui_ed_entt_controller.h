// =================================================================================
// Filename:       ui_ed_entt_controller.h
// Desc:           main controller over all the entity related MVC
//                 (model-view-controller)
// 
//                 1. handle all the entity editor events
//                 2. execute changes of the entity properties 
//                 3. store this change as a command into the events history stack
//
//                 this controller is passed into each view and used to call
//                 execution of commands, then we handle a type of this command
//                 and call concrete implementation of command executor (concrete controller)
// 
// Created:        01.01.25
// =================================================================================
#pragma once

#include "../UICommon/ui_ieditor_controller.h"

// view
#include "View/ui_ed_entt_transform_view.h"
#include "View/ui_ed_entt_light_view.h"
#include "View/ui_ed_entt_particles_view.h"
#include "View/ui_ed_entt_animation_view.h"
#include "View/ui_ed_entt_collider_view.h"

// controller
#include "Controller/ui_ed_entt_transform_controller.h"
#include "Controller/ui_ed_entt_light_controller.h"
#include "Controller/ui_ed_entt_particles_controller.h"
#include "Controller/ui_ed_entt_animation_controller.h"
#include "Controller/ui_ed_entt_collider_controller.h"


namespace Editor
{

//---------------------------------------------------------
// a controller (MVC) for setup a selected entity
//---------------------------------------------------------
class EnttEditorController : public IEditorController
{
private:
    // entities MVC views
    EnttTransformView           viewTransform_;
    EnttLightView               viewLight_;
    EnttParticlesView           viewParticles_;
    EnttAnimationView           viewAnimation_;
    EnttColliderView            viewCollider_;

    // entities MVC controllers
    EnttTransformController     controllerTransform_;
    EnttParticlesController     controllerParticles_;
    EnttAnimationController     controllerAnim_;
    EnttColliderController      controllerCollider_;
    EnttLightController         controllerLight_;

public:
    void Render();

    void SetSelectedEntt(const EntityID id);

    void UpdateSelectedEnttWorld(const DirectX::XMMATRIX& world);

    virtual void ExecCmd(const CmdBase* pCmd) override;
    virtual void UndoCmd(const CmdBase* pCmd, const EntityID id) override;
};

} // namespace
