/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: entity_mgr.h

    Desc:     an entity manager for COMPONENT-centric Entity-Component-System (ECS)

\**********************************************************************************/
#pragma once

#include <bit_flags.h>
#include <math/vec4.h>

// components (ECS)
#include "../Components/transform.h"
#include "../Components/movement.h"
#include "../Components/model.h"
#include "../Components/rendered.h"
#include "../Components/name.h"
#include "../Components/material.h"   
#include "../Components/light.h"
#include "../Components/collider.h"
#include "../Components/camera.h"
#include "../Components/player.h"
#include "../Components/hierarchy.h"
#include "../Components/inventory.h"
#include "../Components/particle_emitter.h"
#include "../Components/animation.h"
#include "../Components/sprite.h"
#include "../Components/weapon.h"
#include "../Components/trigger.h"

// systems (ECS)
#include "../Systems/transform_system.h"
#include "../Systems/move_system.h"
#include "../Systems/model_system.h"
#include "../Systems/render_system.h"
#include "../Systems/name_system.h"
#include "../Systems/material_system.h"
#include "../Systems/light_system.h"
#include "../Systems/collider_system.h"
#include "../Systems/camera_system.h"
#include "../Systems/player_system.h"
#include "../Systems/hierarchy_system.h"
#include "../Systems/inventory_system.h"
#include "../Systems/particle_system.h"
#include "../Systems/animation_system.h"
#include "../Systems/sprite_system.h"
#include "../Systems/weapon_system.h"
#include "../Systems/trigger_system.h"

// events (ECS)
#include "../Events/IEvent.h"

// quad tree related stuff
#include "../QuadTree/quad_tree.h"
#include "../QuadTree/scene_object.h"


namespace ECS
{

//---------------------------------------------------------
// forward declaration (pointer use only)
//---------------------------------------------------------
class IECSFacade;

//---------------------------------------------------------
// some internal constants
//---------------------------------------------------------
constexpr int MAX_NUM_EVENTS = 64;


//---------------------------------------------------------
// Class name:  EntityMgr
//---------------------------------------------------------
class EntityMgr
{
public:
    EntityMgr();
    ~EntityMgr();

    // restrict any copying of instances of this class
    EntityMgr(const EntityMgr&)             = delete;
    EntityMgr(EntityMgr&&)                  = delete;
    EntityMgr& operator=(const EntityMgr&)  = delete;
    EntityMgr& operator=(EntityMgr&&)       = delete;


    void LoadEntts(const char* levelDir);
    void SaveEntts(const char* levelDir);

    void                SetFacade(IECSFacade* pFacade);
    IECSFacade*         GetFacade() const;

    // public creation/destroyment API
    cvector<EntityID>   CreateEntities(const int newEnttsCount);
    void                DestroyEntities(const EntityID* ids, const size numEntts);

    EntityID            AddEntt();
    EntityID            AddEntt(const char* enttName);

    void                Update(const float gameTime, const float dt);
    void                PushEvent(const Event& e);

    void                RemoveComponent(const EntityID id, eComponentType component);

    // quad tree functions...
    size                GetNumSceneObjects() const;
    ::QuadTree&         GetQuadTree();
    void                AttachEnttToQuadTree(const EntityID id);
    void                AttachEnttsToQuadTree(const EntityID* ids, const size count);
    void                UpdateQuadTreeMembership(const EntityID id);
    void                UpdateQuadTreeMembership(const EntityID* ids, const size count);

    //
    // debugging functions...
    //
    void DumpEntt(const EntityID id, const eComponentType comp) const;
    void DumpEntts() const;
    void DumpQuadTreeObjects() const;
    

    // =============================================================================
    // PUBLIC METHODS: ADD COMPONENTS 
    // =============================================================================

    // add TRANSFORM component
    void AddTransformComponent(
        const EntityID enttID,
        const DirectX::XMFLOAT3& position = { 0,0,0 },
        const DirectX::XMVECTOR& rotQuat  = { 0,0,0,1 },
        const float scale = 1.0f);

    void AddTransformComponent(
        const EntityID enttId,
        const Vec3& position = { 0,0,0 },
        const Vec4& rotQuat = { 0,0,0,1 },
        const float scale = 1.0f);

    void AddTransformComponent(
        const EntityID* ids,
        const size numEntts,
        const DirectX::XMFLOAT3* positions,
        const DirectX::XMVECTOR* directions,
        const float* uniformScales);


    // add MOVEMENT component
    void AddMoveComponent(
        const EntityID& enttID,
        const DirectX::XMFLOAT3& translation,
        const DirectX::XMVECTOR& rotationQuat,
        const float uniformScaleFactor);

    void AddMoveComponent(
        const EntityID* ids,
        const DirectX::XMFLOAT3* translations,
        const DirectX::XMVECTOR* rotationQuats,
        const float* uniformScaleFactors,
        const size numEntts);

  
    // add NAME component
    bool AddNameComponent(const EntityID& id, const char* name);
    void AddNameComponent(const EntityID* ids, const std::string* names, const size numEntts);

    
    // add MODEL component
    void AddModelComponent(
        const EntityID enttID,
        const ModelID modelID);

    void AddModelComponent(
        const EntityID* enttsIDs,
        const ModelID modelID,
        const size numEntts);

    // add RENDER component
    void AddRenderingComponent(const EntityID id);
    void AddRenderingComponent(const EntityID* ids, const size numEntts);
  
    // add MATERIAL component
    void AddMaterialComponent(const EntityID enttId, const MaterialID matId);

    void AddMaterialComponent(
        const EntityID* enttsIds,
        const size numEntts,
        const MaterialID matId);

    void AddMaterialComponent(
        const EntityID enttId,
        const MaterialID* materialsIds,
        const size numMeshes);

    // add LIGHT component
    void AddLightComponent(const EntityID id, const DirLight& initData);
    void AddLightComponent(const EntityID id, const PointLight& initData);
    void AddLightComponent(const EntityID id, const SpotLight& initData);

    // add COLLIDER component
    void AddColliderComponent(
        const EntityID id,
        const DirectX::BoundingSphere& localSphere,
        const DirectX::BoundingBox& localBox,
        const eColliderType type);

    // add multiple records
    void AddColliderComponent(
        const EntityID* ids,
        const size numEntts,
        const DirectX::BoundingSphere* localSpheres,
        const DirectX::BoundingBox* localBoxes,
        const eColliderType* types);


    void AddCameraComponent         (const EntityID id, const CameraData& data);
    void AddPlayerComponent         (const EntityID id);
    void AddParticleEmitterComponent(const EntityID id);
    void AddInventoryComponent      (const EntityID id);

    void AddAnimationComponent(
        const EntityID enttId,
        const SkeletonID skeletonId,
        const AnimationID animId,
        const float animEndTime);

    void AddSpriteComponent(
        const EntityID enttId,
        const TexID spriteTexId,
        const float translucency,
        const uint16 leftPos,
        const uint16 topPos,
        const uint16 width,
        const uint16 height);

    void AddWeaponComponent(const EntityID id, const Weapon& wpnData);

    void AddTriggerComponent(
        const EntityID id,
        const eTriggerType type,
        const TriggerInitData& initData);

    void AddHierarchyComponent(const EntityID parentId,
                               const EntityID childId,
                               const Vec3& relativePos);

    // =============================================================================
    // public API: QUERY
    // =============================================================================
    const char*              GetComponentName(const eComponentType comp) const;

    const size               GetNumAllEntts(void) const;
    const cvector<EntityID>& GetAllEnttsIDs(void) const;

    bool                     HasEntt (const EntityID id)                        const;
    bool                     HasEntts(const EntityID* ids, const size numEntts) const;

    // get entity's components info
    bool     HasComponent(const EntityID id, ECS::eComponentType comp) const;
    bool     GetComponents(const EntityID id, ECS::eComponentType* outArr, size& outNumComponents) const;
    u32Flags GetComponents(const EntityID id) const;


private:
    index GetEnttIdx(const EntityID id) const;

    void CreateQuadTreeObjects(const EntityID* ids, const size numEntts);

    void SetHasComponent(const EntityID id, const eComponentType comp);
    void SetHasComponent(const EntityID* ids, const size numEntts, const eComponentType compType);

public:

    // public data...
    QuadTree                quadTree_;

    cvector<EntityID>       sceneObjectsIds_;
    cvector<SceneObject>    sceneObjects_;

    // systems...
    LightSystem             lightSys_;
    NameSystem              nameSys_;
    TransformSystem         transformSys_;
    MoveSystem              moveSys_;
    ModelSystem             modelSys_;
    RenderSystem            renderSys_;
    MaterialSystem          materialSys_;
    ColliderSystem          colliderSys_;
    CameraSystem            cameraSys_;
    PlayerSystem            playerSys_;
    HierarchySystem         hierarchySys_;
    ParticleSystem          particleSys_;
    InventorySystem         inventorySys_;
    AnimationSystem         animationSys_;
    SpriteSystem            spriteSys_;
    WeaponSystem            weaponSys_;
    TriggerSystem           triggerSys_;
    
    // "ID" of an entity is just a numeral index
    cvector<EntityID> ids_;

    // bit flags for every component, indicating whether this object "has it"
    cvector<u32Flags> componentFlags_;

    std::map<eComponentType, std::string> componentNames_;

private:

    // private data...
    Event       eventsList_[MAX_NUM_EVENTS];
    int         currNumEvents_ = 0;

    static int  lastEntityID_;

    // components
    Transform       transform_;
    Movement        movement_;
    Model           modelComp_;
    Rendered        renderComp_;
    Material        materials_;
    Name            names_;
    Light           light_;
    Collider        collider_;
    Camera          camera_;
    Hierarchy       hierarchy_;
    Inventory       inventory_;
    ParticleEmitter particleEmitter_;
    Animations      animations_;
    Sprite          sprites_;
    WeaponComp      weapons_;
    TriggerComp     triggers_;

    IECSFacade* pFacade_ = nullptr;
};

//---------------------------------------------------------
// global instance
//---------------------------------------------------------
//extern EntityMgr g_EnttMgr;


//==================================================================================
// inline functions
//==================================================================================

//---------------------------------------------------------
// return an index of entity by id
//---------------------------------------------------------
inline index EntityMgr::GetEnttIdx(const EntityID id) const
{
    const index idx = ids_.get_idx(id);
    assert(idx > 0 && idx < ids_.size());
    return idx;
}

//---------------------------------------------------------
// return a name of the component by its type
//---------------------------------------------------------
inline const char* EntityMgr::GetComponentName(const eComponentType comp) const
{
    return componentNames_.at(comp).c_str();
}

//---------------------------------------------------------
// how many entities we currently have at all?
//---------------------------------------------------------
inline const size EntityMgr::GetNumAllEntts() const
{
    return ids_.size();
}

//---------------------------------------------------------
// return an array of all the entities IDs
//---------------------------------------------------------
inline const cvector<EntityID>& EntityMgr::GetAllEnttsIDs() const
{
    return ids_;
}

//---------------------------------------------------------
// return a components bitfield of entity by id
//---------------------------------------------------------
inline u32Flags EntityMgr::GetComponents(const EntityID id) const
{
    return componentFlags_[GetEnttIdx(id)];
}

//---------------------------------------------------------
// simply check if entities exist in the manager
//---------------------------------------------------------
inline bool EntityMgr::HasEntt(const EntityID id) const
{
    return ids_.binary_search(id);
}

inline bool EntityMgr::HasEntts(const EntityID* ids, const size numEntts) const
{
    return ids_.binary_search(ids, numEntts);
}

//---------------------------------------------------------
// this facade is used to get some data from other modules of the engine
//---------------------------------------------------------
inline void EntityMgr::SetFacade(IECSFacade* pFacade)
{
    assert(pFacade);
    pFacade_ = pFacade;
}

inline IECSFacade* EntityMgr::GetFacade() const
{
    assert(pFacade_);
    return pFacade_;
}


};
