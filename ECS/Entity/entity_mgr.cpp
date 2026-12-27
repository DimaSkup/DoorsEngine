/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: entity_mgr.cpp

    Desc:     an entity manager for COMPONENT-centric Entity-Component-System (ECS)

\**********************************************************************************/
#include "../Common/pch.h"
#include "entity_mgr.h"
#include "entity_load.h"

#pragma warning (disable : 4996)


namespace ECS
{

//---------------------------------------------------------
// global instance
//---------------------------------------------------------
//EntityMgr g_EnttMgr;

//---------------------------------------------------------

// after creation of each new entity this value is increased by 1
int EntityMgr::lastEntityID_ = 1;

// static array of entities IDs for internal purposes
static cvector<EntityID> s_Ids;
static cvector<index>    s_Idxs;


//---------------------------------------------------------
// default constructor
//---------------------------------------------------------
EntityMgr::EntityMgr() :
    hierarchy_{},
    nameSys_         { &names_ },
    transformSys_    { &transform_ },
    moveSys_         { &transform_, &movement_ },
    modelSys_        { &modelComp_ },
    renderSys_       { &renderComp_ },
    materialSys_     { &materials_, &nameSys_ },
    lightSys_        { &light_, &transformSys_ },
    colliderSys_     { &collider_, &transformSys_ },
    cameraSys_       { &camera_, &transformSys_, &colliderSys_ },
    hierarchySys_    { &hierarchy_, &transformSys_ },
    weaponSys_       { &weapons_ },
    playerSys_       { &transformSys_, &cameraSys_, &hierarchySys_, &weaponSys_ },
    particleSys_     { &particleEmitter_, &transformSys_, &colliderSys_ },
    inventorySys_    { &inventory_ },
    animationSys_    { &animations_ },
    spriteSys_       { &sprites_ },
    triggerSys_      { &triggers_ }
{
    LogDbg(LOG, "start of entity mgr init");

    constexpr int reserveMemForEntts = 4096;

    ids_.reserve(reserveMemForEntts);
    componentFlags_.reserve(reserveMemForEntts);

    sceneObjectsIds_.reserve(reserveMemForEntts);
    sceneObjects_.reserve(reserveMemForEntts);

    // make pairs ['component_type' => 'component_name']
    componentNames_ =
    {
        { NameComponent,                "Name" },
        { TransformComponent,           "Transform" },
        { MoveComponent,                "Movement" },
        { RenderedComponent,            "Rendered" },
        { ModelComponent,               "Model" },

        { CameraComponent,              "Camera" },
        { MaterialComponent,            "Textured" },
        { TextureTransformComponent,    "Texture transform" },
        { LightComponent,               "Light" },
        { ColliderComponent,            "Collider" },

        { PlayerComponent,              "Player" },
        { ParticlesComponent,           "Particle emitter" },
        { InventoryComponent,           "Intentory" },
        { AnimationComponent,           "Animation" },
        { SpriteComponent,              "Sprite" },

        { WeaponComponent,              "Weapon component" },
        { TriggerComponent,             "Trigger component" },
        { HierarchyComponent,           "Hierarchy component" },

        { AIComponent,                  "AI component" },
        { HealthComponent,              "Health component" },
        { DamageComponent,              "Damage component" },
        { EnemyComponent,               "Enemy component" },
    };

    if (componentNames_.size() != NUM_COMPONENTS)
        LogFatal(LOG, "you must assign enough names for components!!!");

    // add "invalid" entity with ID == 0
    ids_.push_back(INVALID_ENTT_ID);
    componentFlags_.push_back(0);

    sceneObjectsIds_.push_back(0);
    sceneObjects_.push_back(SceneObject());

    LogDbg(LOG, "entity mgr is initialized");
}

///////////////////////////////////////////////////////////

EntityMgr::~EntityMgr()
{
    LogDbg(LOG, "ECS destroyment");

    quadTree_.Shutdown();
}

//---------------------------------------------------------
// Desc:  load all the entities and its components from files in the levelDir
// Args:  - levelDir: its a directory with all the data of the currently loaded level
//---------------------------------------------------------
void EntityMgr::LoadEntts(const char* levelDir)
{
    assert(levelDir && levelDir[0] != '\0');

    EntityLoader loader;
    loader.Load(levelDir, this);
}

//---------------------------------------------------------
//---------------------------------------------------------
void SaveEntts(const char* levelDir);



//---------------------------------------------------------
// Desc:  join all the input ids into a single str and separate it with glue
//---------------------------------------------------------
std::string GetEnttsIDsAsString(
    const EntityID* ids,
    const size numEntts,
    const std::string& glue = ", ")
{
    std::stringstream ss;

    for (index i = 0; i < numEntts; ++i)
        ss << ids[i] << glue;

    return ss.str();
}

//---------------------------------------------------------
// Desc:   return a string: "prefix + arr_of_ids"
//---------------------------------------------------------
inline std::string GetErrMsg(const std::string& prefix, const EntityID* ids, const size numEntts)
{
    return prefix + GetEnttsIDsAsString(ids, numEntts);
}

///////////////////////////////////////////////////////////

std::string GetErrMsgFailedAddComponent(const char* componentName, const EntityID id)
{
    memset(g_String, 0, sizeof(g_String));

    if (!IsStrEmpty(componentName))
    {
        sprintf(g_String, "no entt by id: %" PRIu32 ", so can't add a component (%s)", id, componentName);
    }
    else
    {
        sprintf(g_String, "no entt by id: %" PRIu32 ", so can't add a component", id);
    }

    return g_String;
}

///////////////////////////////////////////////////////////

std::string GetErrMsgNoEntt(const EntityID id)
{
    return "no entity by Id: " + std::to_string(id);
}

// ************************************************************************************
//                     PUBLIC CREATION/DESTROYMENT API
// ************************************************************************************

//---------------------------------------------------------
// Desc:   create a new empty entity;
// Ret:    its ID
//---------------------------------------------------------
EntityID EntityMgr::AddEntt()
{
    const EntityID id = lastEntityID_++;
    ids_.push_back(id);
    componentFlags_.push_back(0);

    return id;
}

//---------------------------------------------------------
// Desc:   create a new entity and set a name for it
// Ret:    id of created entity or 0 (in case if we didn't manage to create)
//---------------------------------------------------------
EntityID EntityMgr::AddEntt(const char* enttName)
{
    if (IsStrEmpty(enttName))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return INVALID_ENTT_ID;
    }

    const EntityID id = AddEntt();
    AddNameComponent(id, enttName);

    return id;
}

//---------------------------------------------------------
// Desc:   create a batch of new empty entities, generate for each entity 
//         unique ID and set that it hasn't any component by default;
// Args:   - newEnttsCount:  how many entitties we want to create
// Ret:    SORTED array of IDs of just created entities;
//---------------------------------------------------------
cvector<EntityID> EntityMgr::CreateEntities(const int newEnttsCount)
{
    if (newEnttsCount <= 0)
    {
        LogErr(LOG, "new entitites count cannot be <= 0");
        return cvector<EntityID>();
    }

    s_Ids.resize(newEnttsCount);

    // "generate" consistent IDs
    for (EntityID& id : s_Ids)
        id = lastEntityID_++;

    // store ids and components flags of entities into the manager
    ids_.append_vector(s_Ids);

    const size newSize = componentFlags_.size() + newEnttsCount;
    componentFlags_.resize(newSize, 0);

    return s_Ids;
}

//---------------------------------------------------------
// Desc:  remove entities from the manager and remove records from components as well
//---------------------------------------------------------
void EntityMgr::DestroyEntities(const EntityID* ids, const size numEntts)
{
    //CAssert::True(ids != nullptr, "input ptr to enitites IDs arr == nullptr");
    //CAssert::True(numEntts > 0, "input number of entts must be > 0");

    assert("TODO: IMPLEMENT IT!" && 0);
}


// ************************************************************************************
//                          PUBLIC UPDATING FUNCTIONS
// ************************************************************************************

void EntityMgr::Update(const float gameTime, const float dt)
{
    // handle events
    for (int i = 0; i < currNumEvents_; ++i)
    {
        s_Ids.clear();
        Event& e = eventsList_[i];

        switch (e.type)
        {
            case EVENT_TRANSLATE:
            {
                // make an arr of entt and all its children's ids
                hierarchySys_.GetChildrenArr(e.enttId, s_Ids);
                s_Ids.push_back(e.enttId);

                const DirectX::XMFLOAT3 prevPos = transformSys_.GetPosFloat3(e.enttId);
                const DirectX::XMFLOAT3 offset  = { e.x-prevPos.x, e.y-prevPos.y, e.z-prevPos.z };

                // adjust position for entt and all its children
                transformSys_.AdjustPositions(s_Ids.data(), s_Ids.size(), offset);

                // update relative position (relatively to parent if we have any)
                hierarchySys_.UpdateRelativePos(e.enttId);

                // update bounding component: world AABB of entity and all its children
                colliderSys_.UpdateWorldBoundings(s_Ids.data(), s_Ids.size());

                UpdateQuadTreeMembership(s_Ids.data(), s_Ids.size());
               
                break;
            }
            case EVENT_ROTATE:
            {
                transformSys_.RotateLocalSpaceByQuat(e.enttId, { e.x, e.y, e.z, e.w });
                colliderSys_.UpdateWorldBoundings(e.enttId);
                UpdateQuadTreeMembership(e.enttId);
                break;
            }
            case EVENT_SET_ROTATION_QUAT:
            {
                transformSys_.SetRotQuat(e.enttId, { e.x, e.y, e.z, e.w });
                colliderSys_.UpdateWorldBoundings(e.enttId);
                UpdateQuadTreeMembership(e.enttId);
                break;
            }
            case EVENT_SCALE:
            {
                transformSys_.SetScale(e.enttId, e.x);
                colliderSys_.UpdateWorldBoundings(e.enttId);
                UpdateQuadTreeMembership(e.enttId);
                break;
            }
        }
    }

    // update systems
    animationSys_.Update(dt);
    playerSys_.Update(dt);
    particleSys_.Update(dt);
    triggerSys_.Update();

    // we handled all the events so reset the events list
    currNumEvents_ = 0;
}

//---------------------------------------------------------
// Desc:   add a new event into the events list
//---------------------------------------------------------
void EntityMgr::PushEvent(const Event& e)
{
    if (currNumEvents_ >= MAX_NUM_EVENTS)
    {
        LogErr(LOG, "can't push one more event (limit: %d)", MAX_NUM_EVENTS);
        return;
    }
    eventsList_[currNumEvents_++] = e;
}

//---------------------------------------------------------
// Desc:  unbind a component from entity
//---------------------------------------------------------
void EntityMgr::RemoveComponent(const EntityID id, eComponentType component)
{
    bool updateBitfield = false;

    // remove a record from component
    switch (component)
    {
        case RenderedComponent:
            renderSys_.RemoveRecord(id);
            updateBitfield = true;
            break;

        default:
        {
            LogErr(LOG, "can't remove component (%d) of entt (%" PRIu32 "): there is no such component", (int)component, id);
            return;
        }
    }

    // set that an entity by id already DON'T have such a component 
    if (updateBitfield)
    {
        componentFlags_[GetEnttIdx(id)].ClearBit(component);
    }
}

//---------------------------------------------------------
// Desc:  return an instance of ECS's quad tree
//---------------------------------------------------------
::QuadTree& EntityMgr::GetQuadTree()
{
    return quadTree_;
}

//---------------------------------------------------------
//---------------------------------------------------------
size EntityMgr::GetNumSceneObjects() const
{
    return sceneObjects_.size();
}

//---------------------------------------------------------
// Desc:  attach a single input entity to quad tree spatial structure
//---------------------------------------------------------
void EntityMgr::AttachEnttToQuadTree(const EntityID id)
{
    AttachEnttsToQuadTree(&id, 1);
}

//---------------------------------------------------------
// Desc:  attach input entities to quad tree spatial structure
//---------------------------------------------------------
void EntityMgr::AttachEnttsToQuadTree(const EntityID* ids, const size numEntts)
{
    assert(ids);
    assert(numEntts > 0);

    // create new scene objects (elements of the quad tree) by input entts
    CreateQuadTreeObjects(ids, numEntts);
}

//---------------------------------------------------------
// create and insert objects into the quad tree by input entities 
//---------------------------------------------------------
void EntityMgr::CreateQuadTreeObjects(const EntityID* ids, const size numEntts)
{
    assert(ids);
    assert(numEntts > 0);

    for (index i = 0; i < numEntts; ++i)
    {
        const EntityID id = ids[i];

        sceneObjectsIds_.push_back(id);
        sceneObjects_.push_back(SceneObject());

        Rect3d worldBox;
        Sphere worldSphere;
        colliderSys_.GetWorldBoxAndSphere(ids[i], worldBox, worldSphere);

        SceneObject& obj = sceneObjects_.back();
        obj.Init(&quadTree_, id, worldSphere, worldBox);
    }
}

//---------------------------------------------------------
// update entity's (scene object) location within the quad tree
//---------------------------------------------------------
void EntityMgr::UpdateQuadTreeMembership(const EntityID id)
{
    UpdateQuadTreeMembership(&id, 1);
}

//---------------------------------------------------------

void EntityMgr::UpdateQuadTreeMembership(const EntityID* ids, const size count)
{
    assert(ids);
    assert(count > 0);

    sceneObjectsIds_.get_idxs(ids, count, s_Idxs);


    // don't update entities which for some reason aren't in the quad tree
    // and print error msg if we have any such
    LogErr(LOG, "OPTIMIZE ME!");
    if (!sceneObjectsIds_.binary_search(ids, count))
    {
        LogErr(LOG, "these entities aren't in the quad-tree(!!!):");
        SetConsoleColor(RED);

        // print each invalid entt in a separate way
        for (index i = 0; i < count; ++i)
        {
            if (sceneObjectsIds_.binary_search(ids[i]))
                continue;

            printf("\t%s (id: %d)\n", nameSys_.GetNameById(ids[i]), (int)ids[i]);
        }

        SetConsoleColor(RESET);
        return;
    }




    for (index i = 0; i < count; ++i)
    {
        Rect3d worldBox;
        Sphere worldSphere;
        colliderSys_.GetWorldBoxAndSphere(ids[i], worldBox, worldSphere);

        sceneObjects_[s_Idxs[i]].UpdateWorldBounds(worldSphere, worldBox);
    }
}

// *********************************************************************************
// 
//                              ADD COMPONENTS 
// 
// *********************************************************************************

//---------------------------------------------------------
// Desc:  set that an entity by ID has a component by type
//---------------------------------------------------------
void EntityMgr::SetHasComponent(const EntityID id, const eComponentType comp)
{
    componentFlags_[GetEnttIdx(id)].SetBit(comp);
}

//---------------------------------------------------------
// Desc:   add the same component to each input entt
//---------------------------------------------------------
void EntityMgr::SetHasComponent(
    const EntityID* ids,
    const size numEntts,
    const eComponentType compType)
{
    ids_.get_idxs(ids, numEntts, s_Idxs);

    // generate hash mask by input component type
    for (const index idx : s_Idxs)
        componentFlags_[idx].SetBit(compType);
}

//---------------------------------------------------------
// Desc:  add the Name component to entity by id
//---------------------------------------------------------
bool EntityMgr::AddNameComponent(const EntityID& id, const char* name)
{
    if (!nameSys_.AddRecord(id, name))
    {
        LogErr(LOG, "can't add a NAME component to entt: %" PRIu32, id);
        return false;
    }

    SetHasComponent(id, NameComponent);
    return true;
}

//---------------------------------------------------------
// Desc:  add the Name component to all the input entities
//        so each entity will have its own name
//---------------------------------------------------------
void EntityMgr::AddNameComponent(
    const EntityID* ids,
    const std::string* names,
    const size numEntts)
{
    if (!nameSys_.AddRecords(ids, names, numEntts))
    {
        std::string errMsg = GetErrMsg("can't add a NAME component to entts: ", ids, numEntts);
        LogErr(LOG, errMsg.c_str());
    }

    SetHasComponent(ids, numEntts, NameComponent);
}

//---------------------------------------------------------
// Desc:  add the Transform component to a single entity in terms of arrays
//---------------------------------------------------------
void EntityMgr::AddTransformComponent(
    const EntityID enttId,
    const DirectX::XMFLOAT3& position,
    const DirectX::XMVECTOR& rotQuat,
    const float scale)
{
    constexpr size numEntts = 1;
    AddTransformComponent(&enttId, numEntts, &position, &rotQuat, &scale);
}

void EntityMgr::AddTransformComponent(
    const EntityID enttId,
    const Vec3& p,      // position
    const Vec4& q,      // rotation quaternion
    const float s)      // uniform scale
{
    constexpr size numEntts = 1;
    const DirectX::XMFLOAT3 position = { p.x, p.y, p.z };
    const DirectX::XMVECTOR rotQuat = { q.x, q.y, q.z, q.w };
    AddTransformComponent(&enttId, numEntts, &position, &rotQuat, &s);
}

//---------------------------------------------------------
// Desc:  add transform component to each input entity by ID
// Args:  - ids:         array of entities IDs
//        - numEntts:    how many entities we will handle
//        - positions:   arr of positions for each input entity
//        - rotQuats:    arr of rotation quaternions
//        - scales:      arr of uniform scales
//---------------------------------------------------------
void EntityMgr::AddTransformComponent(
    const EntityID* ids,
    const size numEntts,
    const DirectX::XMFLOAT3* positions,
    const DirectX::XMVECTOR* rotQuats,
    const float* scales)
{
    try
    {
        transformSys_.AddRecords(ids, positions, rotQuats, scales, numEntts);
        SetHasComponent(ids, numEntts, TransformComponent);
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
        LogErr(LOG, "can't add TRANSFORM component to entts: %s", GetEnttsIDsAsString(ids, numEntts).c_str());
    }
}

//---------------------------------------------------------
// Desc:   add a Move component to a single entity
//---------------------------------------------------------
void EntityMgr::AddMoveComponent(
    const EntityID& id,
    const DirectX::XMFLOAT3& translation,
    const DirectX::XMVECTOR& rotationQuat,
    const float uniformScaleFactor)
{
    AddMoveComponent(&id, &translation, &rotationQuat, &uniformScaleFactor, 1);
}

//---------------------------------------------------------
// Desc:  add a Move component to all the input entities;
//        and setup entities movement using input data arrays
//---------------------------------------------------------
void EntityMgr::AddMoveComponent(
    const EntityID* ids,
    const DirectX::XMFLOAT3* translations,
    const DirectX::XMVECTOR* rotationQuats,
    const float* uniformScaleFactors,
    const size numEntts)
{
    try
    {
        moveSys_.AddRecords(ids, translations, rotationQuats, uniformScaleFactors, numEntts);
        SetHasComponent(ids, numEntts, MoveComponent);
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
        LogErr(LOG, "can't add MOVE component to entts: %s", GetEnttsIDsAsString(ids, numEntts).c_str());
    }
}

//---------------------------------------------------------
// Desc:   add a Model component: relate a single entity ID to a single modelID
//---------------------------------------------------------
void EntityMgr::AddModelComponent(
    const EntityID enttID,
    const ModelID modelID)
{
    AddModelComponent(&enttID, modelID, 1);
}

//---------------------------------------------------------
// Desc:   add a Model component to each input entity by ID in terms of arrays;
//         here we relate the same model to each input entt
//---------------------------------------------------------
void EntityMgr::AddModelComponent(
    const EntityID* enttsIDs,
    const ModelID modelID,
    const size numEntts)
{
    try
    {
        modelSys_.AddRecords(enttsIDs, modelID, numEntts);
        SetHasComponent(enttsIDs, numEntts, ModelComponent);
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
        LogErr(LOG, "can't add MODEL component to entts: %s; \nmodel ID: %" PRIu32, GetEnttsIDsAsString(enttsIDs, numEntts).c_str(), modelID);
    }
}

//---------------------------------------------------------
// Desc:   add rendering component to a single entity by ID
//---------------------------------------------------------
void EntityMgr::AddRenderingComponent(const EntityID id)
{
    AddRenderingComponent(&id, 1);
}

//---------------------------------------------------------
// Desc:   add RenderComponent to each entity by its ID; 
//         so these entities will be rendered onto the screen
//---------------------------------------------------------
void EntityMgr::AddRenderingComponent(const EntityID* ids, const size numEntts)
{
    try
    {
        renderSys_.AddRecords(ids, numEntts);
        SetHasComponent(ids, numEntts, RenderedComponent);
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
        LogErr(LOG, "can't add RENDERING component to entts: %s", GetEnttsIDsAsString(ids, numEntts).c_str());
    }
}

//---------------------------------------------------------
// Desc:   add material component to entity which has a single mesh
// Args:   - enttId:                entity identifier
//         - matId:                 material identifier
//         - isMaterialMeshBased:   is material the same as a model (geometry) bounded to entity
//---------------------------------------------------------
void EntityMgr::AddMaterialComponent(
    const EntityID enttId,
    const MaterialID matId)
{
    AddMaterialComponent(enttId, &matId, 1);
}

//---------------------------------------------------------
// Desc:  add a material component and set THE SAME material for each input entity
//---------------------------------------------------------
void EntityMgr::AddMaterialComponent(
    const EntityID* enttsIds,
    const size numEntts,
    const MaterialID matId)
{
    assert(enttsIds);
    assert(numEntts);
    assert(matId > 0);

    for (index i = 0; i < numEntts; ++i)
        AddMaterialComponent(enttsIds[i], &matId, 1);
}

//---------------------------------------------------------
// Desc:  add material component for input entity by ID;
// Args:  - enttId:         entity identifier
//        - materialsIDs:   arr of materials ids
//                          (each material ID will be related to
//                          a single submesh of the entity)
//        - numMeshes:      how many meshes does input entity have
//---------------------------------------------------------
void EntityMgr::AddMaterialComponent(
    const EntityID enttId,
    const MaterialID* materialsIds,
    const size numMeshes)
{
    try
    {
        if (!HasEntt(enttId))
        {
            LogErr(LOG, "no entity by ID: %" PRIu32, enttId);
            return;
        }
        
        materialSys_.AddRecord(enttId, materialsIds, numMeshes);
        SetHasComponent(enttId, MaterialComponent);
    }
    catch (EngineException& e)
    {
        const char* enttName = nameSys_.GetNameById(enttId);

        LogErr(LOG, e.what());
        LogErr(LOG, "can't add Material component to entt (id: %d; name: %s)", (int)enttId, enttName);
    }
}

//---------------------------------------------------------
// Desc:   add a light component according to input type
//---------------------------------------------------------
void EntityMgr::AddLightComponent(const EntityID id, const DirLight& initData)
{
    lightSys_.AddDirLight(id, initData);
    SetHasComponent(id, LightComponent);
}

void EntityMgr::AddLightComponent(const EntityID id, const PointLight& initData)
{
    lightSys_.AddPointLight(id, initData);
    SetHasComponent(id, LightComponent);
}

void EntityMgr::AddLightComponent(const EntityID id, const SpotLight& initData)
{
    lightSys_.AddSpotLight(id, initData);
    SetHasComponent(id, LightComponent);
}

//---------------------------------------------------------
// Desc:  add a COLLIDER component to a single entity
//---------------------------------------------------------
void EntityMgr::AddColliderComponent(
    const EntityID id,
    const DirectX::BoundingSphere& localSphere,
    const DirectX::BoundingBox& localBox,
    const eColliderType type)
{
    // add a component in terms of arrays
    if (!colliderSys_.Add(&id, 1, &localSphere, &localBox, &type))
    {
        LogErr(LOG, "can't add Collider component to entt: %" PRIu32, id);
        return;
    }

    SetHasComponent(id, ColliderComponent);
}
//---------------------------------------------------------
// Desc:  add a COLLIDER component to multiple entities at once
//---------------------------------------------------------
void EntityMgr::AddColliderComponent(
    const EntityID* ids,
    const size numEntts,
    const DirectX::BoundingSphere* localSpheres,
    const DirectX::BoundingBox* localBoxes,
    const eColliderType* types)
{
    if (!colliderSys_.Add(ids, numEntts, localSpheres, localBoxes, types))
    {
        LogErr(LOG, "can't add Collider component");
        return;
    }

    SetHasComponent(ids, numEntts, ColliderComponent);
}

//---------------------------------------------------------
// Desc:   add a camera component to the entity by input ID
//---------------------------------------------------------
void EntityMgr::AddCameraComponent(const EntityID id, const CameraData& data)
{
    try
    {
        cameraSys_.AddRecord(id, data);
        SetHasComponent(id, CameraComponent);
    }
    catch (EngineException& e)
    {
        LogErr(LOG, "can't add CAMERA component to entt: %" PRIu32, id);
        LogErr(LOG, e.what());
    }
}

//---------------------------------------------------------
// Desc:   add a player component to the entity by input ID
//---------------------------------------------------------
void EntityMgr::AddPlayerComponent(const EntityID id)
{
    if (!HasEntt(id))
    {
        LogErr(LOG, GetErrMsgFailedAddComponent("player", id).c_str());
        return;
    }

    try
    {
        playerSys_.SetPlayer(id);
        SetHasComponent(id, PlayerComponent);
    }
    catch (EngineException& e)
    {
        LogErr(LOG, "can't add a PLAYER component to entt: %" PRIu32, id);
        LogErr(LOG, e.what());
    }
}

//---------------------------------------------------------
// Desc:   add a particle emitter to the entity by input ID
// Args:   - id:  entity identifier
//---------------------------------------------------------
void EntityMgr::AddParticleEmitterComponent(const EntityID id)
{
    if (!HasEntt(id))
    {
        LogErr(LOG, GetErrMsgFailedAddComponent("PARTICLE EMITTER", id).c_str());
        return;
    }

    particleSys_.AddEmitter(id);
    SetHasComponent(id, ParticlesComponent);
}

//---------------------------------------------------------
// Desc:   an entity by input id will have its own inventory
//---------------------------------------------------------
void EntityMgr::AddInventoryComponent(const EntityID id)
{
    if (!HasEntt(id))
    {
        LogErr(LOG, GetErrMsgFailedAddComponent("INVENTORY", id).c_str());
        return;
    }

    inventorySys_.AddInventory(id);
    SetHasComponent(id, InventoryComponent);
}

//---------------------------------------------------------
// Desc:  bind a skeleton to entity and set current animation (for model skinning)
//---------------------------------------------------------
void EntityMgr::AddAnimationComponent(
    const EntityID enttId,
    const SkeletonID skeletonId,
    const AnimationID animId,
    const float animEndTime)
{
    if (!HasEntt(enttId))
    {
        LogErr(LOG, GetErrMsgFailedAddComponent("ANIMATION", enttId).c_str());
        return;
    }

    if (!animationSys_.AddRecord(enttId, skeletonId, animId, animEndTime))
    {
        LogErr(LOG, "can't add a skeleton and animation for entt: %" PRIu32, enttId);
        return;
    }

    SetHasComponent(enttId, AnimationComponent);
}

//---------------------------------------------------------
// Desc:  bind a sprite component to entity by id
// Args:  - enttId:  entity identifier
//        - texId:   identifier of a texture which will be used as a 2D sprite
//        - leftPos: position of left edge of sprite
//                   in screen pixels coords (starting from upper left <0,0>)
//        - topPos:  position of top edge of sprite
//        - width:   width of the sprite in pixels
//        - height:  height of the sprite in pixels
//---------------------------------------------------------
void EntityMgr::AddSpriteComponent(
    const EntityID enttId,
    const TexID texId,
    const float translucency,
    const uint16 leftPos,
    const uint16 topPos,
    const uint16 width,
    const uint16 height)
{
    if (!HasEntt(enttId))
    {
        LogErr(LOG, GetErrMsgFailedAddComponent("SPRITE", enttId).c_str());
        return;
    }

    if (!spriteSys_.Add(enttId, texId, translucency, leftPos, topPos, width, height))
    {
        LogErr(LOG, "can't add a 2D sprite component for entt: %" PRIu32, enttId);
        return;
    }

    SetHasComponent(enttId, SpriteComponent);
}

//---------------------------------------------------------
// Desc:  add a WEAPON component to entity by id
// Args:  id      - entity identifier
//        wpnData - weapon parameters
//---------------------------------------------------------
void EntityMgr::AddWeaponComponent(const EntityID id, const Weapon& wpnData)
{
    if (!HasEntt(id) && id != INVALID_ENTT_ID)
    {
        LogErr(LOG, GetErrMsgFailedAddComponent("WEAPON", id).c_str());
        return;
    }

    if (!weaponSys_.AddRecord(id, wpnData))
    {
        LogErr(LOG, "can't add a WEAPON component for entt: %" PRIu32, id);
        return;
    }

    SetHasComponent(id, WeaponComponent);
}

//---------------------------------------------------------
// Desc:  add a TRIGGER component to entity by id
// Args:  id        - entity identifier
//        type      - what kind of trigger we want to create
//        initData  - initial data for this trigger
//---------------------------------------------------------
void EntityMgr::AddTriggerComponent(
    const EntityID id,
    const eTriggerType type,
    const TriggerInitData& initData)
{
    if (!HasEntt(id) && id != INVALID_ENTT_ID)
    {
        LogErr(LOG, GetErrMsgFailedAddComponent("TRIGGER", id).c_str());
        return;
    }

    if (!triggerSys_.AddRecord(id, type, initData))
    {
        LogErr(LOG, "can't add a TRIGGER component for entt: %" PRIu32, id);
        return;
    }

    SetHasComponent(id, TriggerComponent);
}

//---------------------------------------------------------
// Desc:  add a HIERARCHY component to entity by id
//---------------------------------------------------------
void EntityMgr::AddHierarchyComponent(const EntityID parentId,
                                      const EntityID childId,
                                      const Vec3& relPos)
{
    if (!hierarchySys_.AddChild(parentId, childId))
    {
        LogErr(LOG, "can't add a HIERARCHY component (parent: [%u] '%s', child: [%u] '%s')",
                    parentId, nameSys_.GetNameById(parentId),
                    childId, nameSys_.GetNameById(childId));
        return;
    }
    hierarchySys_.SetRelPos(childId, relPos);
    SetHasComponent(parentId, HierarchyComponent);
    SetHasComponent(childId, HierarchyComponent);
}


// ************************************************************************************
//                               PRIVATE HELPERS
// ************************************************************************************

//---------------------------------------------------------
// check if entity by id has a component of type
//---------------------------------------------------------
bool EntityMgr::HasComponent(const EntityID id, ECS::eComponentType comp) const
{
    return GetComponents(id) & (1 << comp);
}

//---------------------------------------------------------
// out:     array of components (its types) which added to entity by id
// return:  false if there is no entity by ID
//---------------------------------------------------------
bool EntityMgr::GetComponents(
    const EntityID id,
    ECS::eComponentType* outArr,
    size& outNumComponents) const
{
    assert(outArr);

    outNumComponents = 0;
    const index idx = GetEnttIdx(id);

    if (idx == 0 || ids_[idx] != id)
        return false;

    const u32Flags flags = componentFlags_[idx];

    // store into arr a code of each added component
    for (int i = 0; i < NUM_COMPONENTS; ++i)
    {
        if (flags.TestBit(i))
            outArr[outNumComponents++] = eComponentType(i);
    }

    return true;
}

//---------------------------------------------------------
// dump particular component of entity by id
//---------------------------------------------------------
void EntityMgr::DumpEntt(const EntityID id, const eComponentType comp) const
{
    // check input args
    if (!HasEntt(id))
    {
        LogErr(LOG, "no entity by id: %d", id);
        return;
    }
    if (comp < 0 || comp >= NUM_COMPONENTS)
    {
        LogErr(LOG, "no component by code: %d", (int)comp);
        return;
    }
    if (!HasComponent(id, comp))
    {
        LogErr(LOG, "no component (%d) of entt by id: %d", (int)comp, id);
        return;
    }


    const char* enttName = nameSys_.GetNameById(id);
    const char* compName = componentNames_.at(comp).c_str();
    SetConsoleColor(CYAN);
    LogMsg("\nDUMP entt's (id: %d, name: %s) component (%s)", (int)id, enttName, compName);

    switch (comp)
    {
        case ColliderComponent:
        {
            const Rect3d localBox    = colliderSys_.GetLocalBox(id);
            const Rect3d worldBox    = colliderSys_.GetWorldBox(id);
            const Sphere localSphere = colliderSys_.GetLocalSphere(id);
            const Sphere worldSphere = colliderSys_.GetWorldSphere(id);

            LogMsg("\tlocal_box:    (minP: %.2f, %.2f, %.2f) (maxP: %.2f, %.2f, %.2f)",
                    localBox.x0, localBox.y0, localBox.z0,
                    localBox.x1, localBox.y1, localBox.z1);

            LogMsg("\tworld_box:    (minP: %.2f, %.2f, %.2f) (maxP: %.2f, %.2f, %.2f)",
                    worldBox.x0, worldBox.y0, worldBox.z0,
                    worldBox.x1, worldBox.y1, worldBox.z1);

            const Vec3& lsc = localSphere.center;
            LogMsg("\tlocal_sphere: (c: %2.f, %.2f, %.2f) (r: %.2f)", lsc.x, lsc.y, lsc.z, localSphere.radius);

            const Vec3& wsc = worldSphere.center;
            LogMsg("\tlocal_sphere: (c: %.2f, %.2f, %.2f) (r: %.2f)", wsc.x, wsc.y, wsc.z, localSphere.radius);

            break;
        }
    }

    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// print dump of all the currently existed entities 
//---------------------------------------------------------
void EntityMgr::DumpEntts() const
{
    printf("Dump entities:\n");

    for (index i = 0; i < ids_.size(); ++i)
    {
        const EntityID id = ids_[i];

        printf("[%td]:  ", i);
        printf("id: %-5u    ", id);
        printf("name: %s\n", nameSys_.GetNameById(id));
    }
    printf("\n");
}

//---------------------------------------------------------
// print dump of all the currently existed scene objects
//---------------------------------------------------------
void EntityMgr::DumpQuadTreeObjects() const
{
    printf("Dump scene objects (quad tree members):\n");

    for (index i = 0; i < sceneObjects_.size(); ++i)
    {
        const EntityID id = sceneObjects_[i].GetId();

        printf("[%td]:  ", i);
        printf("id: %5d    ", (int)id);
        printf("name: %s\n", nameSys_.GetNameById(id));
    }
    printf("\n");
}

} // namespace ECS
