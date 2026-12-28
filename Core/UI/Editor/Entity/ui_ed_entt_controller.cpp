// =================================================================================
// Filename:       ui_ed_entt_controller.cpp
// Created:        01.01.25
// =================================================================================
#include <CoreCommon/pch.h>
#include "ui_ed_entt_controller.h"

#include <UICommon/ui_ed_state.h>
#include <UICommon/ui_ed_cmd.h>
#include <UICommon/ui_ed_events_history.h>

#include <UICommon/IFacadeEngineToUI.h>

#include <imgui.h>
#include <ImGuizmo.h>
#include <stdexcept>

#pragma warning (disable : 4996)


namespace Editor
{

//=================================================================================
// public API
//=================================================================================

//---------------------------------------------------------
// Desc:  if input enttId != 0 then we have selected (picked) some entity
//                             in the editor, so gather its data;
// 
//        if input enttId == 0 then we have deselected entity in the editor,
//                             so do nothing
//---------------------------------------------------------
void EnttEditorController::SetSelectedEntt(const EntityID enttId)
{
    g_EditorState.selectedEnttId = enttId;

    // no entity is currently selected in the editor
    if (enttId == 0)
        return;

    assert(g_pFacade);

    eEnttComponentType addedComponents[eEnttComponentType::NUM_COMPONENTS];
    size numAddedComponents = 0;

    g_pFacade->GetEnttAddedComponents(enttId, addedComponents, numAddedComponents);

    // load data for each component which is added to the selected entity
    for (int i = 0; i < numAddedComponents; ++i)
    {
        switch (addedComponents[i])
        {
            case NameComponent:
            {
                break;
            }
            case TransformComponent:
            {
                controllerTransform_.LoadData(enttId);
                break;
            }
            case MoveComponent:
            {
                break;
            }
            case RenderedComponent:
            {
                break;
            }
            case ModelComponent:
            {
                break;
            }
            case CameraComponent:
            {
                break;
            }
            case MaterialComponent:
            {
                break;
            }
            case TextureTransformComponent:
            {
                break;
            }
            case ParticlesComponent:
            {
                controllerParticles_.LoadData(enttId);
                break;
            }
            case LightComponent:
            {
                controllerLight_.LoadData(enttId);
                break;
            }
            case ColliderComponent:
            {
                controllerCollider_.LoadData(enttId);
                break;
            }
            case AnimationComponent:
            {
                controllerAnim_.LoadData(enttId);
                break;
            }
        } // switch
    } // for
}

//---------------------------------------------------------
// Desc:  render a panel for controlling properties of the chosen entity
//---------------------------------------------------------
void EnttEditorController::Render()
{
    // if we have no entity as selected...
    if (g_EditorState.selectedEnttId == 0)
        return;

    assert(g_pFacade);

    // we want the next editor panel to be visible
    static bool isOpen = true;
    ImGui::SetNextItemOpen(isOpen);

    // render a list of components which are added to the entity (for editing these components)
    const char* enttName = g_pFacade->GetEnttNameById(g_EditorState.selectedEnttId);
    ImGui::Separator();
    ImGui::Text("Entity ID:   %d", g_EditorState.selectedEnttId);
    ImGui::Text("Entity name: %s", enttName);

    
    // render view (editor control fields) for each added component
    const ImGuiTreeNodeFlags_ flags = ImGuiTreeNodeFlags_SpanFullWidth;

    eEnttComponentType addedComponents[eEnttComponentType::NUM_COMPONENTS];
    size numAddedComponents = 0;

    g_pFacade->GetEnttAddedComponents(g_EditorState.selectedEnttId,
                                      addedComponents,
                                      numAddedComponents);

    for (index i = 0; i < numAddedComponents; ++i)
    {
        switch (addedComponents[i])
        {
            case NameComponent:
            {
                if (ImGui::CollapsingHeader("Name", flags))
                    ImGui::Text("Entity name: %s", enttName);
                break;
            }
            case TransformComponent:
            {
                if (ImGui::CollapsingHeader("Transformation", flags))
                    viewTransform_.Render(this, controllerTransform_.GetData());
                break;
            }
            case MoveComponent:
            {
                break;
            }
            case RenderedComponent:
            {
                break;
            }
            case ModelComponent:
            {
                break;
            }
            case CameraComponent:
            {
                break;
            }
            case MaterialComponent:
            {
                break;
            }
            case TextureTransformComponent:
            {
                break;
            }
            case ParticlesComponent:
            {
                if (ImGui::CollapsingHeader("Particle Emitter", flags))
                    viewParticles_.Render(this, controllerParticles_.GetData());

                break;
            }
            case LightComponent:
            {
                const eEnttLightType lightType = controllerLight_.GetLightType();

                // according to the light type which is added to entity we render
                // responsible view (set of editor fields)
                if (lightType == ENTT_LIGHT_TYPE_DIRECTED)
                {
                    if (ImGui::CollapsingHeader("Directed light", flags))
                        viewLight_.Render(this, controllerLight_.GetDirLightData());
                }
                else if (lightType == ENTT_LIGHT_TYPE_POINT)
                {
                    if (ImGui::CollapsingHeader("Point light", flags))
                        viewLight_.Render(this, controllerLight_.GetPointLightData());
                }
                else if (lightType == ENTT_LIGHT_TYPE_SPOT)
                {
                    if (ImGui::CollapsingHeader("Spotlight", flags))
                        viewLight_.Render(this, controllerLight_.GetSpotLightData());
                }
                break;
            }
            case ColliderComponent:
            {
                if (ImGui::CollapsingHeader("Collider", flags))
                {
                    // for colliders we have to actively update its info
                    controllerCollider_.LoadData(g_EditorState.selectedEnttId);
                    viewCollider_.Render(this, controllerCollider_.GetData());
                }
                break;
            }
            case AnimationComponent:
            {
                if (ImGui::CollapsingHeader("Animations", flags))
                {
                    // for animations we have to actively update its info
                    controllerAnim_.LoadData(g_EditorState.selectedEnttId);
                    viewAnimation_.Render(this, controllerAnim_.GetData());
                }
                break;
            }
        } // switch
    } // for 
}


// =================================================================================
// For manipulation with gizmos
// =================================================================================

//---------------------------------------------------------
// Desc:   when we used a gizmo to modify a world of the selected entity
//         we call this method to actual update of the world properties
// Args:   - world:  new world matrix for the currently selected entity
//---------------------------------------------------------
void EnttEditorController::UpdateSelectedEnttWorld(const DirectX::XMMATRIX& world)
{
    DirectX::XMVECTOR S, R, T;
    XMMatrixDecompose(&S, &R, &T, world);

    // execute transformation of the selected entity according to the transformation type
    switch (g_EditorState.gizmoOperation)
    {
        case ImGuizmo::OPERATION::TRANSLATE:
        {
            DirectX::XMFLOAT3 t;
            DirectX::XMStoreFloat3(&t, T);
            CmdChangeVec3 cmd(CHANGE_ENTITY_POSITION, Vec3(t.x, t.y, t.z));
            ExecCmd(&cmd);
            break;
        }
        case ImGuizmo::OPERATION::ROTATE:
        {
            DirectX::XMFLOAT4 q;
            DirectX::XMStoreFloat4(&q, R);
            CmdChangeVec4 cmd(CHANGE_ENTITY_ROTATION, Vec4(q.x, q.y, q.z, q.w));
            ExecCmd(&cmd);
            break;
        }
        case ImGuizmo::OPERATION::SCALE:
        {
            const float scale = DirectX::XMVectorGetX(S);
            CmdChangeFloat cmd(CHANGE_ENTITY_SCALE, scale);
            ExecCmd(&cmd);
            break;
        }
        default:
        {
            LogErr(LOG, "Unknown ImGuizmo::OPERATION: %d", g_EditorState.gizmoOperation);
        }
    }
}


// =================================================================================
// private API: commands executors
// =================================================================================

//---------------------------------------------------------
// execute a command according to its type for the currently selected entity
//---------------------------------------------------------
void EnttEditorController::ExecCmd(const CmdBase* pCmd)
{
    assert(pCmd);
    assert(g_EditorState.selectedEnttId != INVALID_ENTT_ID);

    switch (pCmd->type_)
    {
        case CHANGE_ENTITY_POSITION:
        case CHANGE_ENTITY_ROTATION:
        case CHANGE_ENTITY_SCALE:
        {
            controllerTransform_.ExecCmd(pCmd, g_EditorState.selectedEnttId);
            break;
        }
        case CHANGE_DIR_LIGHT_ACTIVATION:
        case CHANGE_POINT_LIGHT_ACTIVATION:
        case CHANGE_SPOT_LIGHT_ACTIVATION:
        case CHANGE_DIR_LIGHT_AMBIENT:
        case CHANGE_DIR_LIGHT_DIFFUSE:
        case CHANGE_DIR_LIGHT_SPECULAR:
        case CHANGE_POINT_LIGHT_AMBIENT:
        case CHANGE_POINT_LIGHT_DIFFUSE:
        case CHANGE_POINT_LIGHT_SPECULAR:
        case CHANGE_POINT_LIGHT_RANGE:
        case CHANGE_POINT_LIGHT_ATTENUATION:
        case CHANGE_SPOT_LIGHT_AMBIENT:
        case CHANGE_SPOT_LIGHT_DIFFUSE:
        case CHANGE_SPOT_LIGHT_SPECULAR:
        case CHANGE_SPOT_LIGHT_RANGE:           // how far spotlight can lit
        case CHANGE_SPOT_LIGHT_ATTENUATION:
        case CHANGE_SPOT_LIGHT_SPOT_EXPONENT:   // light intensity fallof (for control the spotlight cone)
        {
            controllerLight_.ExecCmd(pCmd, g_EditorState.selectedEnttId);
            break;
        }

        // collider
        case CHANGE_COLLIDER_LOCAL_CENTER:
        case CHANGE_COLLIDER_LOCAL_BOX_EXTENTS:
        case CHANGE_COLLIDER_LOCAL_SPHERE_RADIUS:
        {
            controllerCollider_.ExecCmd(pCmd, g_EditorState.selectedEnttId);
            break;
        }

        case CHANGE_PARTICLES_COLOR:
        case CHANGE_PARTICLES_EXTERNAL_FORCE:
        case CHANGE_PARTICLES_SPAWN_NUM_PER_SECOND:
        case CHANGE_PARTICLES_LIFESPAN_MS:
        case CHANGE_PARTICLES_MASS:
        case CHANGE_PARTICLES_SIZE:
        case CHANGE_PARTICLES_FRICTION:   // air resistance
        {
            controllerParticles_.ExecCmd(pCmd, g_EditorState.selectedEnttId);
            break;
        }
        case CHANGE_ENTITY_ANIMATION_SKELETON:
        case CHANGE_ENTITY_ANIMATION_TYPE:
        {
            controllerAnim_.ExecCmd(pCmd, g_EditorState.selectedEnttId);
            break;
        }
        default:
        {
            assert(g_pFacade);
            const EntityID id = g_EditorState.selectedEnttId;
            const char* name = g_pFacade->GetEnttNameById(id);
            LogErr(LOG, "unknown cmd (%d) for entt '%s' (id: %d)", pCmd->type_, name, id);
        }
    }
}

//---------------------------------------------------------
// Desc:  undo/alt_undo an event from the events history for entity by ID
//---------------------------------------------------------
void EnttEditorController::UndoCmd(const CmdBase* pCmd, const EntityID id)
{
    assert(pCmd);
    assert(id != INVALID_ENTT_ID);

    switch (pCmd->type_)
    {
        case CHANGE_ENTITY_POSITION:
        case CHANGE_ENTITY_ROTATION:
        case CHANGE_ENTITY_SCALE:
        {
            controllerTransform_.UndoCmd(pCmd, id);
            break;
        }
        case CHANGE_DIR_LIGHT_ACTIVATION:
        case CHANGE_POINT_LIGHT_ACTIVATION:
        case CHANGE_SPOT_LIGHT_ACTIVATION:
        case CHANGE_DIR_LIGHT_AMBIENT:
        case CHANGE_DIR_LIGHT_DIFFUSE:
        case CHANGE_DIR_LIGHT_SPECULAR:
        case CHANGE_POINT_LIGHT_AMBIENT:
        case CHANGE_POINT_LIGHT_DIFFUSE:
        case CHANGE_POINT_LIGHT_SPECULAR:
        case CHANGE_POINT_LIGHT_RANGE:
        case CHANGE_POINT_LIGHT_ATTENUATION:
        case CHANGE_SPOT_LIGHT_AMBIENT:
        case CHANGE_SPOT_LIGHT_DIFFUSE:
        case CHANGE_SPOT_LIGHT_SPECULAR:
        case CHANGE_SPOT_LIGHT_RANGE:           // how far spotlight can lit
        case CHANGE_SPOT_LIGHT_ATTENUATION:
        case CHANGE_SPOT_LIGHT_SPOT_EXPONENT:   // light intensity fallof (for control the spotlight cone)
        {
            controllerLight_.UndoCmd(pCmd, id);
            break;
        }
        case CHANGE_PARTICLES_COLOR:
        case CHANGE_PARTICLES_EXTERNAL_FORCE:
        case CHANGE_PARTICLES_SPAWN_NUM_PER_SECOND:
        case CHANGE_PARTICLES_LIFESPAN_MS:
        case CHANGE_PARTICLES_MASS:
        case CHANGE_PARTICLES_SIZE:
        case CHANGE_PARTICLES_FRICTION:   // air resistance
        {
            controllerParticles_.UndoCmd(pCmd, id);
            break;
        }
        case CHANGE_ENTITY_ANIMATION_SKELETON:
        case CHANGE_ENTITY_ANIMATION_TYPE:
        {
            controllerAnim_.UndoCmd(pCmd, id);
            break;
        }
        default:
        {
            assert(g_pFacade);
            const char* enttName = g_pFacade->GetEnttNameById(id);
            LogErr(LOG, "unknown cmd (%d) for entt '%s' (%" PRIu32 ")", pCmd->type_, enttName, id);
        }
    }
}

} // namespace
