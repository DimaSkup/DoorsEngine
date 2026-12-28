// =================================================================================
// Filename:  FacadeEngineToUI.cpp
// 
// Created:   31.12.24
// =================================================================================
#include <CoreCommon/pch.h>
#include <enum_pfx.h>
#include "FacadeEngineToUI.h"

#include <Mesh/material_mgr.h>
#include <Texture/texture_mgr.h>   // texture mgr is used to get textures by its IDs
#include <Shaders/Shader.h>
#include <Render/debug_draw_mgr.h>
#include <Model/model_mgr.h>
#include <Model/model_creator.h>
#include <Model/model_exporter.h>
#include <Model/animation_mgr.h>
#include <Model/grass_mgr.h>
#include <ImgConverter.h>

// render passes
#include <Render/editor_pass.h>  // from the Core module

#pragma warning (disable : 4996)

using namespace DirectX;
using namespace Core;

namespace Editor
{


//---------------------------------------------------------
// static variables for internal purposes
//---------------------------------------------------------
static DirectX::Image texAtlasImg;
static uint atlasElemIdx = 0;

//---------------------------------------------------------

FacadeEngineToUI::FacadeEngineToUI(
    Core::Engine* pEngine,
    Render::CRender* pRender,
    ECS::EntityMgr* pEntityMgr,
    Core::CGraphics* pGraphics,
    Core::Terrain* pTerrain)
    :
    pEngine_(pEngine),
    pRender_(pRender),
    pEnttMgr_(pEntityMgr),
    pGraphics_(pGraphics),
    pTerrain_(pTerrain)
{
    assert(pEngine);
    assert(pRender);
    assert(pEntityMgr);
    assert(pGraphics);
    assert(pTerrain);

    static_assert(eEnttComponentType::NUM_COMPONENTS == ECS::eComponentType::NUM_COMPONENTS);
}

//---------------------------------------------------------

ModelID FacadeEngineToUI::GetModelIdByName(const char* name)
{
    if (IsStrEmpty(name))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return INVALID_MODEL_ID;
    }

    return g_ModelMgr.GetModelIdByName(name);
}

//---------------------------------------------------------
// Desc:  get a ptr to array of all the models names
//---------------------------------------------------------
const cvector<ModelName>* FacadeEngineToUI::GetModelsNamesArrPtr() const
{
    return g_ModelMgr.GetModelsNamesArrPtr();
}

//---------------------------------------------------------
// is a key currently pressed?
//---------------------------------------------------------
bool FacadeEngineToUI::IsKeyPressed(const unsigned char keycode) const
{
    return pEngine_->GetKeyboard().IsPressed(keycode);
}

// =============================================================================
// Graphics control
// =============================================================================
void FacadeEngineToUI::SetAntiAliasingType(const uint8 type)
{
    pRender_->SetAntiAliasingType(type);
}

uint8 FacadeEngineToUI::GetAntiAliasingType() const
{
    return pRender_->GetAntiAliasingType();
}

// =================================================================================
// Get camera info
// =================================================================================

EntityID FacadeEngineToUI::GetActiveCameraId(void) const
{
    return pEnttMgr_->cameraSys_.GetActiveCamera();
}

//---------------------------------------------------------

void FacadeEngineToUI::GetCameraViewAndProj(
    const EntityID camEnttID,
    float* outViewMatrix,
    float* outProjMatrix)
{
    assert(outViewMatrix);
    assert(outProjMatrix);

    const DirectX::XMMATRIX& view = pEnttMgr_->cameraSys_.GetView(camEnttID);
    const DirectX::XMMATRIX& proj = pEnttMgr_->cameraSys_.GetProj(camEnttID);

    // copy view and proj matrices into raw array of 16 floats
    memcpy(outViewMatrix, (void*)view.r->m128_f32, sizeof(float) * 16);
    memcpy(outProjMatrix, (void*)proj.r->m128_f32, sizeof(float) * 16);
}

//---------------------------------------------------------

void FacadeEngineToUI::FocusCameraOnEntity(const EntityID id)
{
    const EntityID camId = pEnttMgr_->cameraSys_.GetActiveCamera();
    pEnttMgr_->cameraSys_.FocusOnEntity(camId, id);
}

//---------------------------------------------------------
// return a position of camera by input id
//---------------------------------------------------------
Vec3 FacadeEngineToUI::GetCameraPos(const EntityID camId) const
{
    return pEnttMgr_->cameraSys_.GetPos(camId);
}

//---------------------------------------------------------
// return look direction of a camera by input id
//---------------------------------------------------------
Vec3 FacadeEngineToUI::GetCameraLookDir(const EntityID camId) const
{
    return pEnttMgr_->cameraSys_.GetLookDir(camId);
}

//---------------------------------------------------------
// return a "look at" point of a camera by input ID
//---------------------------------------------------------
Vec3 FacadeEngineToUI::GetCameraLookAtPoint(const EntityID camId) const
{
    return pEnttMgr_->cameraSys_.GetLookAtPoint(camId);
}

//---------------------------------------------------------
// return a "right" vector of a camera by input ID
//---------------------------------------------------------
DirectX::XMVECTOR FacadeEngineToUI::GetCameraRightVec(const EntityID camId) const
{
    return pEnttMgr_->cameraSys_.GetRightVec(camId);
}

//---------------------------------------------------------
// set position of a camera by input ID
//---------------------------------------------------------
void FacadeEngineToUI::SetCameraPos(const EntityID camId, const Vec3& p)
{
    SetEnttPosition(camId, p);
}

//---------------------------------------------------------
// set a "look at" point of a camera by input ID
//---------------------------------------------------------
void FacadeEngineToUI::SetCameraLookAtPoint(const EntityID camId, const Vec3& p)
{
    pEnttMgr_->cameraSys_.SetLookAtPoint(camId, p);
}

//---------------------------------------------------------
// set a "right" vector of a camera by input ID
//---------------------------------------------------------
void FacadeEngineToUI::SetCameraRightVec(const EntityID camId, const DirectX::XMVECTOR& R)
{
    pEnttMgr_->cameraSys_.SetRightVec(camId, R);
}

//---------------------------------------------------------
// offset the camera along its direction vector
// forward (positive distance) or backward (negative distance)
//---------------------------------------------------------
void FacadeEngineToUI::CameraWalk(const EntityID camId, const float dist)
{
    pEnttMgr_->cameraSys_.Walk(camId, dist);
}

//---------------------------------------------------------
// offset the camera along its "right" vector;
// go right if positive distance, or left if negative distance
//---------------------------------------------------------
void FacadeEngineToUI::CameraStrafe(const EntityID camId, const float dist)
{
    pEnttMgr_->cameraSys_.Strafe(camId, dist);
}

//---------------------------------------------------------
// offset the camera up (positive distance) or down (negative distance)
//---------------------------------------------------------
void FacadeEngineToUI::CameraMoveUp(const EntityID camId, const float dist)
{
    pEnttMgr_->cameraSys_.MoveUp(camId, dist);
}

//---------------------------------------------------------
// convert a world 3D position into a screen 2D coord (pixel position)
//---------------------------------------------------------
Vec2 FacadeEngineToUI::WorldToScreen(const EntityID camId, const Vec3& worldPos) const
{
    return pEnttMgr_->cameraSys_.WorldToScreen(camId, worldPos);
}

//---------------------------------------------------------
// convert a screen 2D coord (pixel position) into a world 3D ray (which goes from camera by id)
//---------------------------------------------------------
void FacadeEngineToUI::ScreenToWorld(const EntityID camId,
                                     const int screenX,
                                     const int screenY,
                                     DirectX::XMVECTOR& outRayOrigin,
                                     DirectX::XMVECTOR& outRayDir) const
{
    return pEnttMgr_->cameraSys_.ScreenToWorld(camId, screenX, screenY, outRayOrigin, outRayDir);
}

//---------------------------------------------------------
// create a new empty entity and return its ID
//---------------------------------------------------------
EntityID FacadeEngineToUI::CreateEntity()
{
    return pEnttMgr_->AddEntt();
}

//---------------------------------------------------------
// out:    array of components types which are added to entity by ID;
// return: false if there is no entity by ID in the Entity Manager
//---------------------------------------------------------
bool FacadeEngineToUI::GetEnttAddedComponents(
    const EntityID id,
    eEnttComponentType* outArr,
    size& numAddedComponents) const
{
    assert(outArr);

    ECS::eComponentType addedComponents[NUM_COMPONENTS];

    if (!pEnttMgr_->GetComponents(id, addedComponents, numAddedComponents))
        return false;

    for (index i = 0; i < numAddedComponents; ++i)
        outArr[i] = eEnttComponentType(addedComponents[i]);

    return true;
}

//---------------------------------------------------------

const cvector<EntityID>* FacadeEngineToUI::GetAllEnttsIDs(void) const
{
    return &pEnttMgr_->GetAllEnttsIDs();
}

//---------------------------------------------------------
// Desc:  return an ID of entity by its name
//---------------------------------------------------------
EntityID FacadeEngineToUI::GetEnttIdByName(const char* name) const
{
    return pEnttMgr_->nameSys_.GetIdByName(name);
}

//---------------------------------------------------------
// Desc:  return a name of entity by its id
//---------------------------------------------------------
const char* FacadeEngineToUI::GetEnttNameById(const EntityID id) const
{
    return pEnttMgr_->nameSys_.GetNameById(id);
}

//---------------------------------------------------------
// Desc:   get position, direction, and uniform scale of entt by ID
//---------------------------------------------------------
bool FacadeEngineToUI::GetEnttTransformData(
    const EntityID id,
    Vec3& outPos,
    Vec3& outDir,
    Vec4& outRotQuat,
    float& outScale) const
{
    outPos     = GetEnttPosition(id);
    outDir     = GetEnttDirection(id);
    outRotQuat = GetEnttRotQuat(id);
    outScale   = GetEnttScale(id);
    return true;
}

//---------------------------------------------------------

bool FacadeEngineToUI::GetEnttWorldMatrix(const EntityID id, DirectX::XMMATRIX& outMat) const
{
    outMat = pEnttMgr_->transformSys_.GetWorld(id);
    return true;
}

//---------------------------------------------------------

Vec3 FacadeEngineToUI::GetEnttPosition(const EntityID id) const
{
    return pEnttMgr_->transformSys_.GetPosVec3(id);
}

Vec3 FacadeEngineToUI::GetEnttDirection(const EntityID id) const
{
    return pEnttMgr_->transformSys_.GetDirVec3(id);
}

Vec4 FacadeEngineToUI::GetEnttRotQuat(const EntityID id) const
{
    return ToVec4(pEnttMgr_->transformSys_.GetRotationQuat(id));
}

float FacadeEngineToUI::GetEnttScale(const EntityID id) const
{
    return pEnttMgr_->transformSys_.GetScale(id);
}

//---------------------------------------------------------

bool FacadeEngineToUI::SetEnttPosition(const EntityID id, const Vec3& pos)
{
    pEnttMgr_->PushEvent(ECS::EventTranslate(id, pos.x, pos.y, pos.z));
    return true;
}

bool FacadeEngineToUI::SetEnttDirection(const EntityID id, const Vec3& dir)
{
    return pEnttMgr_->transformSys_.SetDir(id, { dir.x, dir.y, dir.z, 0.0f });
}

bool FacadeEngineToUI::SetEnttRotQuat(const EntityID id, const Vec4& q)
{
    const ECS::Event e(ECS::EVENT_SET_ROTATION_QUAT, id, q.x, q.y, q.z, q.w);
    pEnttMgr_->PushEvent(e);
    return true;
}

bool FacadeEngineToUI::SetEnttScale(const EntityID id, const float scale)
{
    const ECS::Event e(ECS::EVENT_SCALE, id, scale);
    pEnttMgr_->PushEvent(e);
    return true;
}

bool FacadeEngineToUI::RotateEnttByQuat(const EntityID id, const Vec4& q)
{
    const ECS::Event e(ECS::EVENT_ROTATE, id, q.x, q.y, q.z, q.w);
    pEnttMgr_->PushEvent(e);
    return true;
}

// =============================================================================
// get entity collider data
// =============================================================================
Rect3d FacadeEngineToUI::GetEnttColliderLocalBox(const EntityID id) const
{
    return pEnttMgr_->colliderSys_.GetLocalBox(id);
}

Rect3d FacadeEngineToUI::GetEnttColliderWorldBox(const EntityID id) const
{
    return pEnttMgr_->colliderSys_.GetWorldBox(id);
}

Sphere FacadeEngineToUI::GetEnttColliderLocalSphere(const EntityID id) const
{
    return pEnttMgr_->colliderSys_.GetLocalSphere(id);
}

Sphere FacadeEngineToUI::GetEnttColliderWorldSphere(const EntityID id) const
{
    return pEnttMgr_->colliderSys_.GetWorldSphere(id);
}

//---------------------------------------------------------
// update collider (in local space) of entity by id
//---------------------------------------------------------
bool FacadeEngineToUI::SetEnttLocalCollider(const EntityID id,
                                            const Vec3 center,
                                            const Vec3 extents,
                                            const float radius)
{
    return pEnttMgr_->colliderSys_.SetLocalCollider(id, center, extents, radius);
}

//---------------------------------------------------------
// output:  a code of light type which is added to entity by ID
// return:  false - if there is no light which is added to the entity;
//---------------------------------------------------------
bool FacadeEngineToUI::GetEnttLightType(const EntityID id, int& lightType) const
{
    if (!pEnttMgr_->lightSys_.IsLightSource(id))
    {
        lightType = -1;
        return false;
    }

    lightType = pEnttMgr_->lightSys_.GetLightType(id);
    return true;
}

//---------------------------------------------------------
// Desc:  change skeleton animation for entity by enttId
//---------------------------------------------------------
bool FacadeEngineToUI::SetEnttSkeletonAnimation(const EntityID enttId, const AnimationID animId)
{
    ECS::AnimationSystem& animSys        = pEnttMgr_->animationSys_;
    const SkeletonID      skeletonId     = animSys.GetSkeletonId(enttId);
    const AnimSkeleton&   skeleton       = g_AnimationMgr.GetSkeleton(skeletonId);
    const AnimationClip&  anim           = skeleton.GetAnimation(animId);

    return animSys.SetAnimation(enttId, animId, anim.GetEndTime(), ECS::ANIM_PLAY_LOOP);
}

//---------------------------------------------------------
// Desc:  get animation data of entity
//---------------------------------------------------------
SkeletonID FacadeEngineToUI::GetEnttSkeletonId(const EntityID enttId) const
{
    return pEnttMgr_->animationSys_.GetSkeletonId(enttId);
}

//---------------------------------------------------------

const char* FacadeEngineToUI::GetSkeletonName(const SkeletonID id) const
{
    return g_AnimationMgr.GetSkeleton(id).GetName();
}

//---------------------------------------------------------

size FacadeEngineToUI::GetSkeletonNumAnimations(const SkeletonID id) const
{
    return g_AnimationMgr.GetSkeleton(id).GetNumAnimations();
}

//---------------------------------------------------------

const cvector<AnimationName>* FacadeEngineToUI::GetSkeletonAnimNames(const SkeletonID id) const
{
    Core::AnimSkeleton& skeleton = g_AnimationMgr.GetSkeleton(id);
    return &skeleton.GetAnimNames();
}

//---------------------------------------------------------

const char* FacadeEngineToUI::GetSkeletonAnimName(
    const SkeletonID skeletonId,
    const AnimationID animId) const
{
    return g_AnimationMgr.GetSkeleton(skeletonId).GetAnimationName(animId);
}

//---------------------------------------------------------

AnimationID FacadeEngineToUI::GetEnttAnimationId(const EntityID id) const
{
    return pEnttMgr_->animationSys_.GetAnimationId(id);
}

//---------------------------------------------------------

float FacadeEngineToUI::GetEnttCurrAnimTime(const EntityID id) const
{
    return pEnttMgr_->animationSys_.GetCurrAnimTime(id);
}

//---------------------------------------------------------

float FacadeEngineToUI::GetEnttEndAnimTime(const EntityID id) const
{
    return pEnttMgr_->animationSys_.GetEndAnimTime(id);
}


//---------------------------------------------------------
// Desc:   get directed light data of entt by id
// Ret:    false if entt hasn't any directed light component
//---------------------------------------------------------
bool FacadeEngineToUI::GetEnttDirectedLightData(
    const EntityID id,
    ColorRGBA& ambient,
    ColorRGBA& diffuse,
    ColorRGBA& specular,
    bool& bActive)
{
    ECS::DirLight data;

    if (!pEnttMgr_->lightSys_.GetDirectedLightData(id, data))
    {
        LogErr(LOG, "failed to get light source data of the entity by ID: %d", (int)id);
        return false;
    }

    ambient  = data.ambient;
    diffuse  = data.diffuse;
    specular = data.specular;
    bActive  = GetLightIsActive(id);

    return true;
}

//---------------------------------------------------------
// Desc:   get point light data of entt by id
// Ret:    false if entt hasn't any point light component
//---------------------------------------------------------
bool FacadeEngineToUI::GetEnttPointLightData(
    const EntityID id,
    ColorRGBA& ambient,
    ColorRGBA& diffuse,
    ColorRGBA& specular,
    Vec3& attenuation,
    float& range,
    bool& isActive)
{
    ECS::PointLight data;

    if (!pEnttMgr_->lightSys_.GetPointLightData(id, data))
    {
        LogErr(LOG, "failed to get light source data of the entity by ID: %d", (int)id);
        return false;
    }

    ambient     = data.ambient;
    diffuse     = data.diffuse;
    specular    = data.specular;
    range       = data.range;
    attenuation = Vec3(data.att.x, data.att.y, data.att.z);
    isActive    = GetLightIsActive(id);

    return true;
}

//---------------------------------------------------------
// Desc:   get spotlight data of entt by id
// Ret:    false if entt hasn't any spotlight component
//---------------------------------------------------------
bool FacadeEngineToUI::GetEnttSpotLightData(
    const EntityID id,
    ColorRGBA& ambient,
    ColorRGBA& diffuse,
    ColorRGBA& specular,
    Vec3& attenuation,
    float& range,
    float& spotExponent,
    bool& bActive)
{
    ECS::SpotLight data;

    if (!pEnttMgr_->lightSys_.GetSpotLightData(id, data))
    {
        LogErr(LOG, "failed to get light source data of the entity by ID: %d", (int)id);
        return false;
    }

    ambient      = data.ambient;
    diffuse      = data.diffuse;
    specular     = data.specular;
    range        = data.range;
    spotExponent = data.spot;
    attenuation  = Vec3(data.att.x, data.att.y, data.att.z);
    bActive      = GetLightIsActive(id);

    return true;
}

//---------------------------------------------------------
// Desc:  turn on/off light source by ID
//---------------------------------------------------------
bool FacadeEngineToUI::SetLightActive(const EntityID id, const bool state)
{
    return pEnttMgr_->lightSys_.SetLightIsActive(id, state);
}

//---------------------------------------------------------
// Desc:  is light source by ID currently active?
//---------------------------------------------------------
bool FacadeEngineToUI::GetLightIsActive(const EntityID id) const
{
    return pEnttMgr_->lightSys_.IsLightActive(id);
}


// =============================================================================
// SET directed light props
// =============================================================================
bool FacadeEngineToUI::SetDirectedLightAmbient(const EntityID id, const ColorRGBA& rgba)
{
    return pEnttMgr_->lightSys_.SetDirLightProp(id, ECS::LightProp::AMBIENT, rgba.ToFloat4());
}

bool FacadeEngineToUI::SetDirectedLightDiffuse(const EntityID id, const ColorRGBA& rgba)
{
    return pEnttMgr_->lightSys_.SetDirLightProp(id, ECS::LightProp::DIFFUSE, rgba.ToFloat4());
}

bool FacadeEngineToUI::SetDirectedLightSpecular(const EntityID id, const ColorRGBA& rgba)
{
    return pEnttMgr_->lightSys_.SetDirLightProp(id, ECS::LightProp::SPECULAR, rgba.ToFloat4());
}

bool FacadeEngineToUI::SetDirectedLightDirection(const EntityID id, const Vec3& dir)
{
    return pEnttMgr_->lightSys_.SetDirLightProp(id, ECS::LightProp::DIRECTION, XMFLOAT3(dir.x, dir.y, dir.z));
}


// =============================================================================
// GET directed light props
// =============================================================================
ColorRGBA FacadeEngineToUI::GetDirectedLightAmbient(const EntityID id) const
{
    return pEnttMgr_->lightSys_.GetDirLightProp(id, ECS::LightProp::AMBIENT);
}

ColorRGBA FacadeEngineToUI::GetDirectedLightDiffuse(const EntityID id) const
{
    return pEnttMgr_->lightSys_.GetDirLightProp(id, ECS::LightProp::DIFFUSE);
}

ColorRGBA FacadeEngineToUI::GetDirectedLightSpecular(const EntityID id) const
{
    return pEnttMgr_->lightSys_.GetDirLightProp(id, ECS::LightProp::SPECULAR);
}

Vec3 FacadeEngineToUI::GetDirectedLightDirection(const EntityID id) const
{
    DirectX::XMFLOAT4 dir = pEnttMgr_->lightSys_.GetDirLightProp(id, ECS::LightProp::DIRECTION);
    return Vec3(dir.x, dir.y, dir.z);
}


// =================================================================================
// SET point light properties
// =================================================================================

bool FacadeEngineToUI::SetPointLightAmbient(const EntityID id, const ColorRGBA& color)
{
    return pEnttMgr_->lightSys_.SetPointLightProp(id, ECS::LightProp::AMBIENT, color.ToFloat4());
}

bool FacadeEngineToUI::SetPointLightDiffuse(const EntityID id, const ColorRGBA& color)
{
    return pEnttMgr_->lightSys_.SetPointLightProp(id, ECS::LightProp::DIFFUSE, color.ToFloat4());
}

bool FacadeEngineToUI::SetPointLightSpecular(const EntityID id, const ColorRGBA& color)
{
    return pEnttMgr_->lightSys_.SetPointLightProp(id, ECS::LightProp::SPECULAR, color.ToFloat4());
}

///////////////////////////////////////////////////////////

bool FacadeEngineToUI::SetPointLightPos(const EntityID id, const Vec3& pos)
{
    const ECS::LightProp prop     = ECS::LightProp::POSITION;
    const XMFLOAT4       position = { pos.x, pos.y, pos.z, 1.0f };

    if (pEnttMgr_->lightSys_.SetPointLightProp(id, prop, position))
    {
        return SetEnttPosition(id, pos);
    }

    return false;
}

///////////////////////////////////////////////////////////

bool FacadeEngineToUI::SetPointLightRange(const EntityID id, const float range)
{
    return pEnttMgr_->lightSys_.SetPointLightProp(id, ECS::LightProp::RANGE, range);
}

///////////////////////////////////////////////////////////

bool FacadeEngineToUI::SetPointLightAttenuation(const EntityID id, const Vec3& att)
{
    const ECS::LightProp prop        = ECS::LightProp::ATTENUATION;
    const XMFLOAT4       attenuation = { att.x, att.y, att.z, 1.0f };

    return pEnttMgr_->lightSys_.SetPointLightProp(id, prop, attenuation);
}


// =================================================================================
// GET point light properties
// =================================================================================

ColorRGBA FacadeEngineToUI::GetPointLightAmbient(const EntityID id) const
{
    return pEnttMgr_->lightSys_.GetPointLightProp(id, ECS::LightProp::AMBIENT);
}

ColorRGBA FacadeEngineToUI::GetPointLightDiffuse(const EntityID id) const
{
    return pEnttMgr_->lightSys_.GetPointLightProp(id, ECS::LightProp::DIFFUSE);
}

ColorRGBA FacadeEngineToUI::GetPointLightSpecular(const EntityID id) const
{
    return pEnttMgr_->lightSys_.GetPointLightProp(id, ECS::LightProp::SPECULAR);
}

///////////////////////////////////////////////////////////

Vec3 FacadeEngineToUI::GetPointLightPos(const EntityID id) const
{
    // position values are stored in x,y,z
    XMFLOAT4 pos = pEnttMgr_->lightSys_.GetPointLightProp(id, ECS::LightProp::POSITION);
    return Vec3(pos.x, pos.y, pos.z);
}

Vec3 FacadeEngineToUI::GetPointLightAttenuation(const EntityID id) const
{
    // attenuation values are stored in x,y,z
    XMFLOAT4 att = pEnttMgr_->lightSys_.GetPointLightProp(id, ECS::LightProp::ATTENUATION);
    return Vec3(att.x, att.y, att.z);
}

///////////////////////////////////////////////////////////

float FacadeEngineToUI::GetPointLightRange(const EntityID id) const
{
    // the same value of range is stored in each component of Vec4
    XMFLOAT4 range = pEnttMgr_->lightSys_.GetPointLightProp(id, ECS::LightProp::RANGE);
    return range.x;
}


// =================================================================================
// SET spotlight properties
// =================================================================================

bool FacadeEngineToUI::SetSpotLightAmbient(const EntityID id, const ColorRGBA& color)
{
    return pEnttMgr_->lightSys_.SetSpotLightProp(id, ECS::LightProp::AMBIENT, color.ToFloat4());
}

bool FacadeEngineToUI::SetSpotLightDiffuse(const EntityID id, const ColorRGBA& color)
{
    return pEnttMgr_->lightSys_.SetSpotLightProp(id, ECS::LightProp::DIFFUSE, color.ToFloat4());
}

bool FacadeEngineToUI::SetSpotLightSpecular(const EntityID id, const ColorRGBA& color)
{
    return pEnttMgr_->lightSys_.SetSpotLightProp(id, ECS::LightProp::SPECULAR, color.ToFloat4());
}

///////////////////////////////////////////////////////////

bool FacadeEngineToUI::SetSpotLightPos(const EntityID id, const Vec3& pos)
{
    if (pEnttMgr_->lightSys_.SetSpotLightProp(id, ECS::LightProp::POSITION, XMFLOAT4(pos.x, pos.y, pos.z, 1.0f)))
    {
        return SetEnttPosition(id, pos);
    }

    return false;
}

bool FacadeEngineToUI::SetSpotLightDirection(const EntityID id, const Vec3& dir)
{
    return pEnttMgr_->lightSys_.SetSpotLightProp(id, ECS::LightProp::DIRECTION, { dir.x, dir.y, dir.z, 0.0f });
}

bool FacadeEngineToUI::SetSpotLightAttenuation(const EntityID id, const Vec3& att)
{
    return pEnttMgr_->lightSys_.SetSpotLightProp(id, ECS::LightProp::ATTENUATION, XMFLOAT4(att.x, att.y, att.z, 1.0f));
}

///////////////////////////////////////////////////////////

bool FacadeEngineToUI::SetSpotLightRange(const EntityID id, const float range)
{
    return pEnttMgr_->lightSys_.SetSpotLightProp(id, ECS::LightProp::RANGE, range);
}

bool FacadeEngineToUI::SetSpotLightSpotExponent(const EntityID id, const float spotExp)
{
    return pEnttMgr_->lightSys_.SetSpotLightProp(id, ECS::LightProp::SPOT_EXP, spotExp);
}


// =================================================================================
// GET spotlight properties
// =================================================================================

ColorRGBA FacadeEngineToUI::GetSpotLightAmbient(const EntityID id) const
{
    return pEnttMgr_->lightSys_.GetSpotLightProp(id, ECS::LightProp::AMBIENT);
}

ColorRGBA FacadeEngineToUI::GetSpotLightDiffuse(const EntityID id) const
{
    return pEnttMgr_->lightSys_.GetSpotLightProp(id, ECS::LightProp::DIFFUSE);
}

ColorRGBA FacadeEngineToUI::GetSpotLightSpecular(const EntityID id) const
{
    return pEnttMgr_->lightSys_.GetSpotLightProp(id, ECS::LightProp::SPECULAR);
}

///////////////////////////////////////////////////////////

Vec3 FacadeEngineToUI::GetSpotLightPos(const EntityID id) const
{
    // spotlight position is stored in the Transform component
    return pEnttMgr_->transformSys_.GetPosVec3(id);
}

Vec3 FacadeEngineToUI::GetSpotLightDirection(const EntityID id) const
{
    // spotlight direction is stored in the Transform component
    return pEnttMgr_->transformSys_.GetDirVec3(id);
}

Vec3 FacadeEngineToUI::GetSpotLightAttenuation(const EntityID id) const
{
    // attenuation values are stored in x,y,z
    const XMFLOAT4 att = pEnttMgr_->lightSys_.GetSpotLightProp(id, ECS::LightProp::ATTENUATION);
    return Vec3(att.x, att.y, att.z);
}

///////////////////////////////////////////////////////////

float FacadeEngineToUI::GetSpotLightRange(const EntityID id) const
{
    // the same value of range is stored in each component of Vec4 (so just return x)
    return pEnttMgr_->lightSys_.GetSpotLightProp(id, ECS::LightProp::RANGE).x;
}

float FacadeEngineToUI::GetSpotLightSpotExponent(const EntityID id) const
{
    // the same value of exponent is stored in each component of Vec4 (so just return x)
    return pEnttMgr_->lightSys_.GetSpotLightProp(id, ECS::LightProp::SPOT_EXP).x;
}


// =================================================================================
// For the sky editor
// =================================================================================
bool FacadeEngineToUI::GetSkyData(
    const uint32_t skyEnttID,
    ColorRGB& center,
    ColorRGB& apex,
    Vec3& offset)
{
    // the sky editor model must be initialized with some reasonable data
    // so we gather this data here

    center = pRender_->GetSkyCenterColor();
    apex   = pRender_->GetSkyApexColor();

    offset = pEnttMgr_->transformSys_.GetPosVec3(skyEnttID);

    return true;
}

///////////////////////////////////////////////////////////

bool FacadeEngineToUI::SetSkyColorCenter(const ColorRGB& color)
{
    pRender_->SetSkyColorCenter(color.ToFloat3());
    return true;
}

bool FacadeEngineToUI::SetSkyColorApex(const ColorRGB& color)
{
    pRender_->SetSkyColorApex(color.ToFloat3());
    return true;
}

///////////////////////////////////////////////////////////

bool FacadeEngineToUI::SetSkyOffset(const Vec3& offset)
{
    const EntityID id = pEnttMgr_->nameSys_.GetIdByName("sky");

    // if we found the sky entity we change its offset
    if (id != 0)
    {
        return pEnttMgr_->transformSys_.SetPos(id, offset.x, offset.y, offset.z);
    }

    LogErr(LOG, "there is no entity by such a name: sky");
    return false;
}

///////////////////////////////////////////////////////////

bool FacadeEngineToUI::SetSkyTexture(const int idx, const TexID textureID)
{
    assert(0 && "IMPLEMENT ME GOD DAMN!");
    return true;
}


// =================================================================================
// weather control
// =================================================================================

bool FacadeEngineToUI::GetFogData(
    ColorRGB& fogColor,
    float& fogStart,     // distance where the fog starts
    float& fogRange,     // distance after which the objects are fully fogged
    bool& fogEnabled)
{
    DirectX::XMFLOAT3 color;

    pRender_->GetFogData(color, fogStart, fogRange, fogEnabled);
    fogColor = color;

    return true;
}

///////////////////////////////////////////////////////////

bool FacadeEngineToUI::SetFogStart  (const float start)     { pRender_->SetFogStart(start);             return true; }
bool FacadeEngineToUI::SetFogRange  (const float range)     { pRender_->SetFogRange(range);             return true; }
bool FacadeEngineToUI::SetFogEnabled(const bool enabled)    { pRender_->SetFogEnabled(enabled);         return true; }
bool FacadeEngineToUI::SetFogColor  (const ColorRGB& color) { pRender_->SetFogColor(color.ToFloat3());  return true; }

void FacadeEngineToUI::SetWeatherParam(const eWeatherParam param, const float val)
{
    pRender_->UpdateCbWeatherParam(param, val);
}

float FacadeEngineToUI::GetWeatherParam(const eWeatherParam param) const
{
    return pRender_->GetWeatherParam(param);
}

// =================================================================================
// For the debug editor
// =================================================================================

//---------------------------------------------------------
// switch between different debug states:
// visualize only diffuse map, normal maps, light only, wireframe mode, etc.
//---------------------------------------------------------
void FacadeEngineToUI::SwitchDebugState(const int debugType)
{
    pRender_->UpdateCbDebugType((eRndDbgType)debugType);
}

// =================================================================================
// For assets manager
// =================================================================================

//---------------------------------------------------------
// Desc:   import a model from external format (.fbx, .obj, etc.)
//         and convert it into model's internal format (.de3d)
//---------------------------------------------------------
bool FacadeEngineToUI::ImportModelFromFile(const char* filepath, const char* modelName) const
{
    if (IsStrEmpty(filepath))
    {
        LogErr(LOG, ERR_EMPTY_PATH);
        return false;
    }
    if (IsStrEmpty(modelName))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return false;
    }

    ModelsCreator creator;
    ModelExporter exporter;
    const ModelID modelId = creator.ImportFromFile(filepath);

    if (modelId == INVALID_MODEL_ID)
    {
        LogErr(LOG, "can't import a model from file: %s", filepath);
        return false;
    }

    char targetDir[256]{'\0'};
    snprintf(targetDir, sizeof(targetDir), "%s/", modelName);

    return exporter.ExportIntoDE3D(
        &g_ModelMgr.GetModelById(modelId),
        targetDir,
        modelName);
}

//---------------------------------------------------------
// Desc:   load a new texture from file and add it into textures manager
//---------------------------------------------------------
TexID FacadeEngineToUI::LoadTextureFromFile(const char* path) const
{
    char texName[MAX_LEN_TEX_NAME];
    FileSys::GetFileStem(path, texName);
    return g_TextureMgr.LoadFromFile(texName, path);
}

//---------------------------------------------------------
// Desc:   reinit a texture by id with new data loaded from a file by path
//---------------------------------------------------------
bool FacadeEngineToUI::ReloadTextureFromFile(const TexID id, const char* path) const
{
    return g_TextureMgr.ReloadFromFile(id, path);
}

//---------------------------------------------------------
// Desc:   get a name of each loaded model (geometry)
//---------------------------------------------------------
bool FacadeEngineToUI::GetModelsNamesList(cvector<std::string>& outNames) const
{
    cvector<ModelName> modelsNames;
    g_ModelMgr.GetModelsNamesList(modelsNames);

    outNames.resize(modelsNames.size());

    for (int i = 0; const ModelName& name : modelsNames)
        outNames[i++] = name.name;

    return true;
}

//---------------------------------------------------------
// Desc:  get texture ID by its index in the texture manager
//---------------------------------------------------------
TexID FacadeEngineToUI::GetTextureIdByIdx(const index idx) const
{
    return g_TextureMgr.GetTexIdByIdx(idx);
}

//---------------------------------------------------------
// Desc:  get ID of a material by input name
//---------------------------------------------------------
MaterialID FacadeEngineToUI::GetMaterialIdByName(const char* matName) const
{
    return g_MaterialMgr.GetMatIdByName(matName);
}

//---------------------------------------------------------
// Desc:  get material ID by its index in the material manager
//---------------------------------------------------------
MaterialID FacadeEngineToUI::GetMaterialIdByIdx(const index idx) const
{
    return g_MaterialMgr.GetMatIdByIdx(idx);
}

//---------------------------------------------------------
// Desc:   get a name of material by its id
// Args:   - id:          material identifier
//---------------------------------------------------------
const char* FacadeEngineToUI::GetMaterialNameById(const MaterialID id) const
{
    return g_MaterialMgr.GetMatById(id).name;
}

//---------------------------------------------------------
// Desc:   get an arr of texture ids which are bounded to this material by id
// Args:   - id:         material identifier
//         - outTexIds:  output arr of textures ids
//---------------------------------------------------------
bool FacadeEngineToUI::GetMaterialTexIds(const MaterialID id, TexID* outTexIds) const
{
    assert(outTexIds);

    Material& mat = g_MaterialMgr.GetMatById(id);

    if (mat.id == INVALID_TEX_ID)
    {
        LogErr(LOG, "no material by id: %u", id);
        return false;
    }

    memcpy(outTexIds, mat.texIds, sizeof(TexID) * NUM_TEX_TYPES);
    return true;
}

//---------------------------------------------------------
// Desc:   get a name of texture by input ID
//---------------------------------------------------------
const char* FacadeEngineToUI::GetTextureNameById(const TexID id) const
{
    return g_TextureMgr.GetTexById(id).GetName().c_str();
}

//---------------------------------------------------------
// get the number of all the currenly loaded materials
//---------------------------------------------------------
size FacadeEngineToUI::GetNumMaterials(void) const
{
    return g_MaterialMgr.GetNumMaterials();
}

//---------------------------------------------------------
// Desc:  write data of material by id into output structure (outData)
// Ret:   true if we managed to get proper data
//---------------------------------------------------------
bool FacadeEngineToUI::GetMaterialDataById(const MaterialID id, MaterialData& outData) const
{
    const Core::Material& mat = g_MaterialMgr.GetMatById(id);

    if (mat.id != id)
    {
        LogErr(LOG, "got material id '%u', but asked for material with id '%u'", id, mat.id);
        return false;
    }

    outData.matId       = id;
    outData.shaderId    = mat.shaderId;

    outData.ambient     = mat.ambient;
    outData.diffuse     = mat.diffuse;
    outData.specular    = mat.specular;
    outData.reflect     = mat.reflect;

    //strncpy(outData.name, mat.name, MAX_LEN_MAT_NAME);
    memcpy(outData.textureIDs, mat.texIds, sizeof(TexID) * NUM_TEX_TYPES);

    return true;
}

//---------------------------------------------------------
// Desc:  get number of render state props by input group type
//---------------------------------------------------------
size FacadeEngineToUI::GetNumRenderStates(const eRndStatesGroup type) const
{
    const Render::RenderStates& states = pRender_->GetRenderStates();

    switch (type)
    {
        case RND_STATES_RASTER:        return states.GetNumRasterStates();
        case RND_STATES_BLEND:         return states.GetNumBlendStates();
        case RND_STATES_DEPTH_STENCIL: return states.GetNumDepthStencilStates();
    }

    LogErr(LOG, "unknown render states group: %d\n so return a number of raster states (by default)", (int)type);
    return pRender_->GetRenderStates().GetNumRasterStates();
}

//---------------------------------------------------------
// Desc:   get names array of particular render states group
//         (groups: fill, cull, blending, etc.)
// 
// Args:   - type: what kind of names we want to get
// Ret:    - ptr to arr of names
//---------------------------------------------------------
const cvector<RenderStateName>* FacadeEngineToUI::GetRenderStateNames(const eRndStatesGroup type) const
{
    const Render::RenderStates& states = pRender_->GetRenderStates();

    switch (type)
    {
        case RND_STATES_RASTER:        return &states.GetRasterStatesNames();
        case RND_STATES_BLEND:         return &states.GetBlendStatesNames();
        case RND_STATES_DEPTH_STENCIL: return &states.GetDepthStencilStatesNames();
    }

    LogErr(LOG, "unknown render states group: %d\n so return a list of raster states names by default", (int)type);
    return &pRender_->GetRenderStates().GetRasterStatesNames();
}

//---------------------------------------------------------
// Desc:  get responsible render's rasterizer state param / params group by input type
//---------------------------------------------------------
Render::eRsParamType GetRasterParamType(const eRasterProp type)
{
    switch (type)
    {
        case UI_RS_FILL:                     return Render::RS_FILL;
        case UI_RS_CULL:                     return Render::RS_CULL;
        case UI_RS_FRONT_CCW:                return Render::RS_FRONT_COUNTER_CLOCKWISE;
        case UI_RS_DEPTH_BIAS:               return Render::RS_DEPTH_BIAS;
        case UI_RS_DEPTH_BIAS_CLAMP:         return Render::RS_DEPTH_BIAS_CLAMP;
        case UI_RS_SLOPE_SCALED_DEPTH_BIAS:  return Render::RS_SLOPE_SCALED_DEPTH_BIAS;
        case UI_RS_DEPTH_CLIP_ENABLE:        return Render::RS_DEPTH_CLIP_ENABLE;
        case UI_RS_SCISSOR_ENABLE:           return Render::RS_SCISSOR_ENABLE;
        case UI_RS_MULTISAMPLE_ENABLE:       return Render::RS_MULTISAMPLE_ENABLE;
        case UI_RS_ANTIALIASED_LINE_ENABLE:  return Render::RS_ANTIALIASED_LINE_ENABLE;
    }

    return Render::eRsParamType(0);
}

//---------------------------------------------------------
// Desc:  get responsible render's blend state param / params group by input type
//---------------------------------------------------------
Render::eBsParamType GetBlendParamType(const eBlendProp type)
{
    switch (type)
    {
        case UI_BLEND_OPERATION:             return Render::BLEND_OPERATION;
        case UI_BLEND_FACTOR:                return Render::BLEND_FACTOR;
        case UI_BLEND_RND_TARGET_WRITE_MASK: return Render::BLEND_RND_TARGET_WRITE_MASK;
        case UI_BLEND_SRC_BLEND:             return Render::BLEND_SRC_BLEND;
        case UI_BLEND_DST_BLEND:             return Render::BLEND_DST_BLEND;
        case UI_BLEND_OP:                    return Render::BLEND_OP;
        case UI_BLEND_SRC_BLEND_ALPHA:       return Render::BLEND_SRC_BLEND_ALPHA;
        case UI_BLEND_DST_BLEND_ALPHA:       return Render::BLEND_DST_BLEND_ALPHA;
        case UI_BLEND_OP_ALPHA:              return Render::BLEND_OP_ALPHA;
        case UI_BLEND_IS_ALPHA_TO_COVERAGE:  return Render::BLEND_IS_ALPHA_TO_COVERAGE;
        case UI_BLEND_IS_INDEPENDENT:        return Render::BLEND_IS_INDEPENDENT;
        case UI_BLEND_IS_ENABLED:            return Render::BLEND_IS_ENABLED;
    }

    return Render::eBsParamType(0);
}

//---------------------------------------------------------
// Desc:  get responsible render's dss param / params group by input type
//---------------------------------------------------------
Render::eDssParamType GetDepthStencilParamType(const eDepthStencilProp type)
{
    switch (type)
    {
        case UI_DSS_STENCIL_OP:         return Render::DSS_STENCIL_OP;
        case UI_DSS_COMPARISON_FUNC:    return Render::DSS_COMPARISON_FUNC;
        case UI_DSS_DEPTH_ENABLED:      return Render::DSS_DEPTH_ENABLED;
        case UI_DSS_DEPTH_WRITE_MASK:   return Render::DSS_DEPTH_WRITE_MASK;
        case UI_DSS_DEPTH_FUNC:         return Render::DSS_DEPTH_FUNC;
        case UI_DSS_STENCIL_ENABLED:    return Render::DSS_STENCIL_ENABLED;

        // -- front face
        case UI_DSS_FRONT_FACE_STENCIL_FAIL_OP:
            return Render::DSS_FRONT_FACE_STENCIL_FAIL_OP;

        case UI_DSS_FRONT_FACE_STENCIL_DEPTH_FAIL_OP:
            return Render::DSS_FRONT_FACE_STENCIL_DEPTH_FAIL_OP;

        case UI_DSS_FRONT_FACE_STENCIL_PASS_OP:
            return Render::DSS_FRONT_FACE_STENCIL_PASS_OP;

        case UI_DSS_FRONT_FACE_STENCIL_FUNC:
            return Render::DSS_FRONT_FACE_STENCIL_FUNC;

        // -- back face
        case UI_DSS_BACK_FACE_STENCIL_FAIL_OP:
            return Render::DSS_BACK_FACE_STENCIL_FAIL_OP;

        case UI_DSS_BACK_FACE_STENCIL_DEPTH_FAIL_OP:
            return Render::DSS_BACK_FACE_STENCIL_DEPTH_FAIL_OP;

        case UI_DSS_BACK_FACE_STENCIL_PASS_OP:
            return Render::DSS_BACK_FACE_STENCIL_PASS_OP;

        case UI_DSS_BACK_FACE_STENCIL_FUNC:
            return Render::DSS_BACK_FACE_STENCIL_FUNC;
    }

    return Render::eDssParamType(0);
}


//**********************************************************************************
// get info specific to rasterizer states
//**********************************************************************************

//---------------------------------------------------------
// Desc:  return a name number of properties for some specific
//        parameter of rasterizer state (RS)
//        (for instance:  a number of all possible cull modes)
//---------------------------------------------------------
int FacadeEngineToUI::GetNumRsParams(const eRasterProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eRsParamType  paramType = GetRasterParamType(type);

    return rndStates.GetNumRsParams(paramType);
}

//---------------------------------------------------------
// Desc:  return an array of properties names for some specific
//        parameter of rasterizer state (RS)
//        (for instance:  names of all possible cull modes)
//---------------------------------------------------------
const char** FacadeEngineToUI::GetRsParamsNames(const eRasterProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eRsParamType  paramType = GetRasterParamType(type);

    return rndStates.GetArrRsParamsNames(paramType);
}

//---------------------------------------------------------
// Desc:  get string representation of current value of rasterizer state's (RS) property
//---------------------------------------------------------
const char* FacadeEngineToUI::GetRsParamStr(const RsID id, const eRasterProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eRsParamType  paramType = GetRasterParamType(type);

    return rndStates.GetRsParamStr(id, paramType);
}

//---------------------------------------------------------
// Desc:  get current value (integer) of rasterizer state's (RS) property
//---------------------------------------------------------
int FacadeEngineToUI::GetRsParamInt(const RsID id, const eRasterProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eRsParamType  paramType = GetRasterParamType(type);

    return rndStates.GetRsParamInt(id, paramType);
}

//---------------------------------------------------------
// Desc:  get current value (float) of rasterizer state's (RS) property
//---------------------------------------------------------
float FacadeEngineToUI::GetRsParamFloat(const RsID id, const eRasterProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eRsParamType  paramType = GetRasterParamType(type);

    return rndStates.GetRsParamFloat(id, paramType);
}

//---------------------------------------------------------
// Desc:  get current value (boolean) of rasterizer state's (RS) property
//---------------------------------------------------------
bool FacadeEngineToUI::GetRsParamBool(const RsID id, const eRasterProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eRsParamType  paramType = GetRasterParamType(type);

    return rndStates.GetRsParamBool(id, paramType);
}


//**********************************************************************************
// get info specific to blending states
//**********************************************************************************

//---------------------------------------------------------
// Desc:  return a name number of properties for some specific
//        parameter of blending state (BS)
//        (for instance:  a number of all possible blend operations)
//---------------------------------------------------------
int FacadeEngineToUI::GetNumBsParams(const eBlendProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eBsParamType  paramType = GetBlendParamType(type);

    return rndStates.GetNumBsParams(paramType);
}

//---------------------------------------------------------
// Desc:  return an array of properties names for some specific
//        parameter of blending state (BS)
//        (for instance:  names of all possible blend operations)
//---------------------------------------------------------
const char** FacadeEngineToUI::GetBsParamsNames(const eBlendProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eBsParamType  paramType = GetBlendParamType(type);

    return rndStates.GetArrBsParamsNames(paramType);
}

//---------------------------------------------------------
// Desc:  get string representation of current value of blend state's (BS) property
//---------------------------------------------------------
const char* FacadeEngineToUI::GetBsParamStr(const BsID id, const eBlendProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eBsParamType  paramType = GetBlendParamType(type);

    return rndStates.GetBsParamStr(id, paramType);
}

//---------------------------------------------------------
// Desc:  get current value (boolean) of blend state's (BS) property
//---------------------------------------------------------
bool FacadeEngineToUI::GetBsParamBool(const BsID id, const eBlendProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eBsParamType  paramType = GetBlendParamType(type);

    return rndStates.GetBsParamBool(id, paramType);
}


//**********************************************************************************
// get info specific to depth-stencil states
//**********************************************************************************

//---------------------------------------------------------
// Desc:  return a names number of available properties for some specific
//        parameter of depth-stencil state (DSS)
//        (for instance:  a number of all possible depth functions)
//---------------------------------------------------------
int FacadeEngineToUI::GetNumDssParams(const eDepthStencilProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eDssParamType paramType = GetDepthStencilParamType(type);

    return rndStates.GetNumDssParams(paramType);
}

//---------------------------------------------------------
// Desc:  return an arr of properties names for some specific
//        parameter of depth-stencil state (DSS)
//        (for instance:  names of all possible depth functions)
//---------------------------------------------------------
const char** FacadeEngineToUI::GetDssParamsNames(const eDepthStencilProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eDssParamType paramType = GetDepthStencilParamType(type);

    return rndStates.GetArrDssParamsNames(paramType);
}

//---------------------------------------------------------
// Desc:  get string representation of current value of
//        depth-stencil state's (DSS) property
//---------------------------------------------------------
const char* FacadeEngineToUI::GetDssParamStr(
    const DssID id,
    const eDepthStencilProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eDssParamType paramType = GetDepthStencilParamType(type);

    return rndStates.GetDssParamStr(id, paramType);
}

//---------------------------------------------------------
// Desc:  get current value (boolean) of depth-stencil state's (DSS) property
//---------------------------------------------------------
bool FacadeEngineToUI::GetDssParamBool(
    const DssID id,
    const eDepthStencilProp type) const
{
    const Render::RenderStates& rndStates = pRender_->GetRenderStates();
    const Render::eDssParamType paramType = GetDepthStencilParamType(type);

    return rndStates.GetDssParamBool(id, paramType);
}


//**********************************************************************************
// Update the custom rasterizer / blending / depth-stencil state
//**********************************************************************************

//---------------------------------------------------------
// Desc:  update a rasterizer state's param with input boolean-value
//---------------------------------------------------------
void FacadeEngineToUI::UpdateCustomRsParam(const eRasterProp type, const bool value) const
{
    const Render::eRsParamType paramType = GetRasterParamType(type);
    Render::RenderStates&      rndStates = pRender_->GetRenderStates();

    rndStates.UpdateCustomRsParam(paramType, value);
}

//---------------------------------------------------------
// Desc:  update a rasterizer state's param with input integer-value 
//---------------------------------------------------------
void FacadeEngineToUI::UpdateCustomRsParam(const eRasterProp type, const int value) const
{
    const Render::eRsParamType paramType = GetRasterParamType(type);
    Render::RenderStates& rndStates = pRender_->GetRenderStates();

    rndStates.UpdateCustomRsParam(paramType, value);
}

//---------------------------------------------------------
// Desc:  update a rasterizer state's param with input float-value
//---------------------------------------------------------
void FacadeEngineToUI::UpdateCustomRsParam(const eRasterProp type, const float value) const
{
    const Render::eRsParamType paramType = GetRasterParamType(type);
    Render::RenderStates&      rndStates = pRender_->GetRenderStates();

    rndStates.UpdateCustomRsParam(paramType, value);
}

//---------------------------------------------------------
// Desc:  update a rasterizer state's param with input string-value
//---------------------------------------------------------
void FacadeEngineToUI::UpdateCustomRsParam(const eRasterProp type, const char* value) const
{
    const Render::eRsParamType paramType = GetRasterParamType(type);
    Render::RenderStates&      rndStates = pRender_->GetRenderStates();

    rndStates.UpdateCustomRsParam(paramType, value);
}

//---------------------------------------------------------
// Desc:  update a blending state's param with input boolean-value
//---------------------------------------------------------
void FacadeEngineToUI::UpdateCustomBsParam(const eBlendProp type, const bool value) const
{
    const Render::eBsParamType paramType = GetBlendParamType(type);
    Render::RenderStates&      rndStates = pRender_->GetRenderStates();

    rndStates.UpdateCustomBsParam(paramType, value);
}

//---------------------------------------------------------
// Desc:  update a blending state's param with input string-value
//---------------------------------------------------------
void FacadeEngineToUI::UpdateCustomBsParam(const eBlendProp type, const char* value) const
{
    assert(value && value[0] != '\0');

    const Render::eBsParamType paramType = GetBlendParamType(type);
    Render::RenderStates&      rndStates = pRender_->GetRenderStates();

    rndStates.UpdateCustomBsParam(paramType, value);
}

//---------------------------------------------------------
// Desc:  update a depth-stencil state's param with input boolean-value
//---------------------------------------------------------
void FacadeEngineToUI::UpdateCustomDssParam(const eDepthStencilProp type, const bool value) const
{
    const Render::eDssParamType paramType = GetDepthStencilParamType(type);
    Render::RenderStates&       rndStates = pRender_->GetRenderStates();

    rndStates.UpdateCustomDssParam(paramType, value);
}

//---------------------------------------------------------
// Desc:  update a depth-stencil state's param with input string-value
//---------------------------------------------------------
void FacadeEngineToUI::UpdateCustomDssParam(
    const eDepthStencilProp type,
    const char* value) const
{
    assert(value && value[0] != '\0');

    const Render::eDssParamType paramType = GetDepthStencilParamType(type);
    Render::RenderStates&       rndStates = pRender_->GetRenderStates();

    rndStates.UpdateCustomDssParam(paramType, value);
}

//**********************************************************************************
// Get/set material's data related to render states
//**********************************************************************************

//---------------------------------------------------------
// Desc:  get id of material's current render state 
//---------------------------------------------------------
uint FacadeEngineToUI::GetMaterialRenderStateId(
    const MaterialID id,
    const eRndStatesGroup type) const
{
    const Material& mat = g_MaterialMgr.GetMatById(id);

    if (mat.id == INVALID_MAT_ID)
    {
        LogErr(LOG, ERR_INVALID_ID, id);
        return 0;
    }

    switch (type)
    {
        case RND_STATES_RASTER:         return (uint)mat.rsId;
        case RND_STATES_BLEND:          return (uint)mat.bsId;
        case RND_STATES_DEPTH_STENCIL:  return (uint)mat.dssId;
    }

    LogErr(LOG, "unknown render state group (%d) for material (id: %u, name: %s)", type, mat.id, mat.name);
    return 0;
}

//---------------------------------------------------------
// Desc:  switch material's render state to some predefined state
//        (one of raster state, blend state or depth-stencil state)
//---------------------------------------------------------
bool FacadeEngineToUI::SetMaterialRenderState(const RenderStateSetup& params)
{
    Material& mat = g_MaterialMgr.GetMatById(params.matId);

    if (mat.id == INVALID_MAT_ID)
    {
        LogErr(LOG, "no material by id: %d", (int)mat.id);
        return false;
    }

    switch (params.rndState)
    {
        case RND_STATES_RASTER:
            mat.rsId = (RsID)params.rndStateId;
            break;

        case RND_STATES_BLEND:
            mat.bsId = (BsID)params.rndStateId;
            break;

        case RND_STATES_DEPTH_STENCIL:
            mat.dssId = (DssID)params.rndStateId;
            break;

        default:
            LogErr(LOG, "unknown render state group: %d", params.rndState);
            return false;
    }

    return true;
}


//---------------------------------------------------------
// Desc:  return a number of texture types names,
//        arr of texture types names,
//        or a name of texture type by its code (idx)
//---------------------------------------------------------
uint FacadeEngineToUI::GetNumTexTypesNames() const
{
    return g_TextureMgr.GetNumTexTypesNames();
}

const char** FacadeEngineToUI::GetTexTypesNames() const
{
    return g_TextureMgr.GetTexTypesNames();
}

const char* FacadeEngineToUI::GetTexTypeName(const uint texType) const
{
    return g_TextureMgr.GetTexTypeName(texType);
}

//---------------------------------------------------------
// Desc:  bind a texture to material at a particular texture slot by texType
//---------------------------------------------------------
bool FacadeEngineToUI::SetMaterialTexture(
    const MaterialID matId,
    const TexID texId,
    const uint texType) const
{
    return g_MaterialMgr.SetMatTexture(matId, texId, texType);
}

//---------------------------------------------------------
// Desc:   change color properties of material by id
//---------------------------------------------------------
bool FacadeEngineToUI::SetMaterialColorData(
    const MaterialID id,
    const Vec4& amb,           // ambient
    const Vec4& diff,          // diffuse
    const Vec4& spec,          // specular = vec3(specular_color) + float(specular_power)
    const Vec4& refl)          // reflect
{
    return g_MaterialMgr.SetMatColors(id, amb, diff, spec, refl);
}

//---------------------------------------------------------
// Desc:  change color properties of terrain's material
//---------------------------------------------------------
bool FacadeEngineToUI::SetTerrainMaterialColors(
    const MaterialID terrainMatId,
    const Vec4& ambient,
    const Vec4& diffuse,
    const Vec4& specular,                      // vec3(specular_color) + float(glossiness)
    const Vec4& reflect)
{
    SetMaterialColorData(terrainMatId, ambient, diffuse, specular, reflect);
    pRender_->UpdateCbTerrainMaterial(ambient, diffuse, specular, reflect);

    return true;
}


//---------------------------------------------------------
// output: 1. a ptr to arr of pointers to shader resource views (of all the loaded textures)
//         2. size of this array (number of currently loaded textures)
//---------------------------------------------------------
bool FacadeEngineToUI::GetArrTexturesSRVs(
    ID3D11ShaderResourceView**& outTexViews,
    size& outNumViews) const
{
    outTexViews = (ID3D11ShaderResourceView**)g_TextureMgr.GetAllShaderResourceViews();
    outNumViews                = g_TextureMgr.GetNumShaderResourceViews();
    return true;
}

//---------------------------------------------------------
// Desc:   get arr of shader resource views by ids of its texture objects
// Args:   - texIds:       texture objects identifiers (look at TextureMgr)
//         - outTexViews:  output array of ptrs to shader resource views
//         - numTexTypes:  size of texIds and outTextures arr
//---------------------------------------------------------
bool FacadeEngineToUI::GetTexViewsByIds(
    TexID* texIds,
    ID3D11ShaderResourceView** outTexViews,
    size numTexTypes) const
{
    assert(texIds);
    assert(outTexViews);
    assert(numTexTypes == NUM_TEX_TYPES);

    g_TextureMgr.GetTexSRVs(texIds, NUM_TEX_TYPES, outTexViews);
    return true;
}

//---------------------------------------------------------
// Desc:  get shader resource view (SRV) of a texture by ID
//---------------------------------------------------------
SRV* FacadeEngineToUI::GetTexViewById(const TexID texId) const
{
    return g_TextureMgr.GetTexSRV(texId);
}

//---------------------------------------------------------
// set a material (matID) for subset/mesh (subsetID) of entity (enttID)
//---------------------------------------------------------
bool FacadeEngineToUI::SetEnttMaterial(
    const EntityID enttId,
    const SubsetID subsetId,
    const MaterialID matId)
{
    pEnttMgr_->materialSys_.SetMaterial(enttId, subsetId, matId);
    return true;
}



//---------------------------------------------------------
// Desc:   init a frame buffer for rendering of material preview (from material editor)
// Args:   - imageSize:  frame buffer's dimensions
//---------------------------------------------------------
bool FacadeEngineToUI::InitMaterialPreviewImage(const Vec2i imageSize) const
{
    return pGraphics_->GetEditorPass()->InitMaterialPreview(imageSize);
}

//---------------------------------------------------------
// Desc:   init frame buffers for rendering of materials icons,
//         so each frame buffer will be responsible for visualization of one material
//---------------------------------------------------------
bool FacadeEngineToUI::InitMaterialsIcons(const size numIcons, const Vec2i iconSize) const
{
    return pGraphics_->GetEditorPass()->InitMaterialsIcons(numIcons, iconSize);
}


//*****************************************************************************
// model preview configuration (for model editor, or model screenshot tool)
//*****************************************************************************

//---------------------------------------------------------
// Desc:   create and initialize a frame buffer for model rendering 
// Args:   - imageSize:  dimensions for the frame buffer to render into
//
// NOTE:  we also use this function for "resizing" of the buffer
//---------------------------------------------------------
bool FacadeEngineToUI::InitModelPreviewImage(const Vec2i imageSize) const
{
    return pGraphics_->GetEditorPass()->InitModelPreview(imageSize);
}

//---------------------------------------------------------
// Desc:  render a model into responsible frame buffer;
//        later we can use a texture with rendered model for any our purposes
//---------------------------------------------------------
bool FacadeEngineToUI::RenderModelPreviewImage()
{
    return pGraphics_->GetEditorPass()->RenderModelPreview();
}

//---------------------------------------------------------
// Desc:  get a shader resource view of rendered model
//---------------------------------------------------------
ID3D11ShaderResourceView* FacadeEngineToUI::GetModelPreviewImage() const
{
    ID3D11ShaderResourceView* pSRV = pGraphics_->GetEditorPass()->GetModelPreviewImage();
    if (!pSRV)
        LogErr(LOG, "SRV of model's preview == NULL");
    return pSRV;
}

//---------------------------------------------------------
// Desc:  SET a model's preview parameter value by input type
// NOTE:  different primitive types are casted to float (uint, booleans, etc.)
//        so we are able to use only one method (this)
//---------------------------------------------------------
void FacadeEngineToUI::SetModelPreviewParam(eModelPreviewParams param, float val)
{
    pGraphics_->GetEditorPass()->SetModelPreviewParam(param, val);
}

//---------------------------------------------------------
// Desc:  GET a model's preview parameter value by input type
// NOTE:  different primitive types are casted to float (uint, booleans, etc.)
//        so we are able to use only one method (this)
//---------------------------------------------------------
float FacadeEngineToUI::GetModelPreviewParam(eModelPreviewParams param) const
{
    return pGraphics_->GetEditorPass()->GetModelPreviewParam(param);
}


//---------------------------------------------------------
// Desc:  create an empty atlas texture and fill it with zeros;
//        this atlas will be built from the frames of the same size
//
// Args:  - elemWidth:   width of a single frame
//        - elemHeight:  height of a single frame (and atlas as well)
//        - numElems:    the number of frames
//---------------------------------------------------------
void FacadeEngineToUI::CreateEmptyTexAtlas(
    const uint elemWidth,
    const uint elemHeight,
    const uint numElems)
{
    const uint bytesPerPixel     = 4;
    const uint atlasWidth        = elemWidth * numElems;          // in pixels
    const uint atlasWidthInBytes = atlasWidth * bytesPerPixel;
    const uint atlasSizeInBytes  = atlasWidthInBytes * elemHeight;

    texAtlasImg.width      = atlasWidth;
    texAtlasImg.height     = elemHeight;
    texAtlasImg.format     = DXGI_FORMAT_R8G8B8A8_UNORM;
    texAtlasImg.rowPitch   = atlasWidthInBytes;
    texAtlasImg.slicePitch = atlasSizeInBytes;


    // prevent memory leak
    if (texAtlasImg.pixels != nullptr)
        SafeDeleteArr(texAtlasImg.pixels);

    // alloc memory
    texAtlasImg.pixels = NEW uint8_t[atlasSizeInBytes];
    if (!texAtlasImg.pixels)
    {
        LogErr(LOG, "can't alloc mem for texture atlas");
        return;
    }
    memset(texAtlasImg.pixels, 0, atlasSizeInBytes);
}

//---------------------------------------------------------
// Desc:  append pixels of input texture line by line at the right side of
//        the previous frame of the atlas, so it goes one by one like that:
//
//        *-------*-------*-------*-------*-------*
//        |       |       |       |       |       |
//        |   1   |   2   |   3   |   4   |   5   |
//        |       |       |       |       |       |
//        *-------*-------*-------*-------*-------*
//---------------------------------------------------------
void FacadeEngineToUI::PushTexIntoAtlas(ID3D11ShaderResourceView* pSRV)
{
    DirectX::ScratchImage srcImage;
    Img::ImgConverter converter;

    ID3D11Resource* pTexResource = nullptr;
    pSRV->GetResource(&pTexResource);

    converter.LoadFromMemory(pRender_->GetDevice(), pRender_->GetContext(), pTexResource, srcImage);

    const uint8_t* pixels = srcImage.GetPixels();
    uint srcOffset = 0;
    uint dstOffset = 0;

    uint srcRowPitch = (uint)srcImage.GetImages()->rowPitch;
    uint dstRowPitch = (uint)texAtlasImg.rowPitch;

    for (uint y = 0; y < texAtlasImg.height; ++y)
    {
        srcOffset = y * srcRowPitch;
        dstOffset = y * dstRowPitch + (atlasElemIdx * srcRowPitch);

        memcpy(texAtlasImg.pixels + dstOffset, pixels + srcOffset, srcRowPitch);
    }

    atlasElemIdx++;
}

//---------------------------------------------------------
// Desc:  save the atlas texture into a .dds file
//
// NOTE:  don't forget to clear memory from the atlas if you don't need it anymore
//---------------------------------------------------------
void FacadeEngineToUI::SaveTexAtlasToFile(const char* filepath)
{
    assert(filepath && filepath[0] != '\0');

    // check if we have any data to save
    if (texAtlasImg.pixels == nullptr)
    {
        LogErr(LOG, "no pixels data for file: %s", filepath);
        return;
    }

    DirectX::ScratchImage scratchImg;
    HRESULT hr = scratchImg.InitializeFromImage(texAtlasImg);
    if (FAILED(hr))
    {
        LogErr(LOG, "can't create scratch image from src image");
        SafeDeleteArr(texAtlasImg.pixels);
        return;
    }

    // save into .dds
    Img::ImgConverter converter;
    converter.SaveToFile(scratchImg, DirectX::DDS_FLAGS_NONE, filepath);
}

//---------------------------------------------------------
// Desc:  clear memory from the atlas texture, and reset some counters
//---------------------------------------------------------
void FacadeEngineToUI::ClearTexAtlasMemory()
{
    SafeDeleteArr(texAtlasImg.pixels);
    atlasElemIdx = 0;
}

//---------------------------------------------------------
// Desc:  save input texture into .dds file (into screenshot directory)
// 
// Args:  - filename:      a path for saving the texture (relatively to working directory)
//        - pSRV:
//        - targetFormat:  output image compression type or save without compression
//                         (by default no compression)
//---------------------------------------------------------
void FacadeEngineToUI::SaveTexToFile(
    const char* filepath,
    SRV* pSRV,
    const DXGI_FORMAT targetFormat)
{
    assert(filepath && filepath[0] != '\0');
    assert(pSRV);

    // target image params
    // DXGI_FORMAT targetFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    // DXGI_FORMAT targetFormat = DXGI_FORMAT_BC3_UNORM;
    const DirectX::TEX_FILTER_FLAGS filter = DirectX::TEX_FILTER_DEFAULT;

    // ---------------------------------------------

    // load a texture data from memory and store it as .dds file
    DirectX::ScratchImage srcImage;
    DirectX::ScratchImage dstImage;
    Img::ImgConverter converter;

    ID3D11Resource* pTexResource = nullptr;
    pSRV->GetResource(&pTexResource);


    converter.LoadFromMemory(pRender_->GetDevice(), pRender_->GetContext(), pTexResource, srcImage);

    // if we need to execute any processing
    if (srcImage.GetMetadata().format != targetFormat)
    {
        if (srcImage.GetMetadata().width == 1 || srcImage.GetMetadata().height == 1)
        {
            LogErr(LOG, "failed to create a mipmap for 1x1 texture so skip storing texture into .dds: %s", filepath);
            return;
        }

        DirectX::ScratchImage mipChain(converter.GenMipMaps(srcImage, filter));

        // do compression if necessary (according to targetFormat)
        converter.ProcessImage(mipChain, targetFormat, dstImage);
        
        // save into .dds
        converter.SaveToFile(dstImage, DirectX::DDS_FLAGS_NONE, filepath);

        LogMsg(LOG, "texture is saved into: %s", filepath);
    }
    // src texture is already has the proper format
    else
    {
        dstImage = std::move(converter.GenMipMaps(srcImage, filter));
        converter.SaveToFile(dstImage, DirectX::DDS_FLAGS_NONE, filepath);
    }
}

//---------------------------------------------------------
// Desc:   in the material browser: we see a bunch of material icons
//         (so here we call its rendering)
//---------------------------------------------------------
bool FacadeEngineToUI::RenderMaterialsIcons(const int matMinIdx, const int matMaxIdx) const
{
    return pGraphics_->GetEditorPass()->RenderMaterialsIcons(matMinIdx, matMaxIdx);
}

//---------------------------------------------------------
// Desc:  render a selected material into frame buffer, so later we can get
//        its image and show in the materials editor
//---------------------------------------------------------
bool FacadeEngineToUI::RenderMaterialPreview(MaterialID matId, float yAxisRotation)
{
    return pGraphics_->GetEditorPass()->RenderMaterialPreview(matId, yAxisRotation);
}

//---------------------------------------------------------
// get a visualization of material to show it in the editor
//---------------------------------------------------------
SRV* FacadeEngineToUI::GetMaterialPreviewImage() const
{
    return pGraphics_->GetEditorPass()->GetMaterialPreviewImage();
}

SRV* FacadeEngineToUI::GetMaterialIconImageByIdx(const uint idx) const
{
    return pGraphics_->GetEditorPass()->GetMaterialIconImage(idx);
}

//---------------------------------------------------------
// Desc:   get arr of IDs/names of all the currently loaded shaders
//---------------------------------------------------------
const cvector<ShaderID>* FacadeEngineToUI::GetAllShadersIds() const
{
    return &pRender_->GetArrShadersIds();
}
const cvector<ShaderName>* FacadeEngineToUI::GetAllShadersNames() const
{
    return &pRender_->GetArrShadersNames();
}

//---------------------------------------------------------
// Desc:   setup a rendering shader for material
//---------------------------------------------------------
bool FacadeEngineToUI::SetMaterialShaderId(
    const MaterialID matId,
    const ShaderID shaderId)
{
    if (!pRender_->IsShaderExist(shaderId))
    {
        LogErr(LOG, ERR_INVALID_ID, shaderId);
        return false;
    }

    // setup rendering shader for material
    Material& mat = g_MaterialMgr.GetMatById(matId);
    mat.shaderId = shaderId;

    return true;
}


// =============================================================================
// PARTICLES
// =============================================================================
bool FacadeEngineToUI::SetParticlesColor(const EntityID id, const ColorRGB& color)
{
    pEnttMgr_->particleSys_.SetColor(id, color.r, color.g, color.b);
    return true;
}

bool FacadeEngineToUI::SetParticlesExternForce(const EntityID id, const Vec3& force)
{
    pEnttMgr_->particleSys_.SetExternForces(id, force.x, force.y, force.z);
    return true;
}

bool FacadeEngineToUI::SetParticlesSpawnRate(const EntityID id, const int num)
{
    pEnttMgr_->particleSys_.SetSpawnRate(id, num);
    return true;
}

bool FacadeEngineToUI::SetParticlesLifespanMs(const EntityID id, const int milliseconds)
{
    pEnttMgr_->particleSys_.SetLife(id, (float)milliseconds);
    return true;
}

bool FacadeEngineToUI::SetParticlesMass(const EntityID id, const float mass)
{
    pEnttMgr_->particleSys_.SetMass(id, mass);
    return true;
}

bool FacadeEngineToUI::SetParticlesSize(const EntityID id, const float size)
{
    pEnttMgr_->particleSys_.SetSize(id, size);
    return true;
}

bool FacadeEngineToUI::SetParticlesFriction(const EntityID id, const float airResistance)
{
    pEnttMgr_->particleSys_.SetFriction(id, airResistance);
    return true;
}

//---------------------------------------------------------
// Desc:   get params of particle emitter which is bound to entt by ID
//---------------------------------------------------------
bool FacadeEngineToUI::GetEnttParticleEmitterData(
    const EntityID id,
    ColorRGB& color,
    Vec3& externForce,
    int& spawnRate,
    int& lifespanMs,
    float& mass,
    float& size,
    float& friction)
{
    ECS::EmitterData& emitter = pEnttMgr_->particleSys_.GetEmitterData(id);

    color           = emitter.startColor;
    externForce.x   = DirectX::XMVectorGetX(emitter.forces);
    externForce.y   = DirectX::XMVectorGetY(emitter.forces);
    externForce.z   = DirectX::XMVectorGetZ(emitter.forces);
    spawnRate       = emitter.spawnRate;
    lifespanMs      = (int)(emitter.life * 1000.0f);
    mass            = emitter.mass;
    size            = emitter.size;
    friction        = emitter.friction;

    return true;
}


// =============================================================================
// TERRAIN
// =============================================================================

//---------------------------------------------------------
// Desc:   return a maximal number for terrain LOD
//---------------------------------------------------------
int FacadeEngineToUI::GetTerrainNumMaxLOD() const
{
    return pTerrain_->GetNumMaxLOD();
}

//---------------------------------------------------------
// Desc:   return a distance from the camera where LOD starts
//---------------------------------------------------------
int FacadeEngineToUI::GetTerrainDistanceToLOD(const int lod) const
{
    const int dist = pTerrain_->GetDistanceToLOD(lod);

    if (dist == -1)
        LogErr(LOG, "can't get a distance to lod: %d", lod);

    return dist;
}

//---------------------------------------------------------
// Desc:   set a distance from the camera where LOD starts
// Args:   - lod:   lod number to change
//         - dist:  new distance to this lod
//---------------------------------------------------------
bool FacadeEngineToUI::SetTerrainDistanceToLOD(const int lod, const int dist)
{
    return pTerrain_->SetDistanceToLOD(lod, dist);
}

// =============================================================================
// GRASS
// =============================================================================
float FacadeEngineToUI::GetGrassDistFullSize() const
{
    return pRender_->GetGrassDistFullSize();
}

float FacadeEngineToUI::GetGrassDistVisible() const
{
    return pRender_->GetGrassDistVisible();
}

bool FacadeEngineToUI::SetGrassDistFullSize(const float dist)
{
    return pRender_->SetGrassDistFullSize(dist);
}

bool FacadeEngineToUI::SetGrassDistVisible(const float dist)
{
    if (pRender_->SetGrassDistVisible(dist))
    {
        g_GrassMgr.SetGrassVisibilityRange(dist);
        return true;
    }
    return false;
}

//*****************************************************************************
//                         RENDER PASSESS STUFF
//*****************************************************************************


int FacadeEngineToUI::GetNumRenderPasses(void) const
{
    return pRender_->GetNumRenderPasses();
}

bool FacadeEngineToUI::IsEnabledRenderPass(const char* passName) const
{
    const Render::eRenderPass pass = pRender_->GetRenderPassTypeByName(passName);
    return pRender_->IsEnabledRenderPass(pass);
}

const char** FacadeEngineToUI::GetRenderPassesNames(void) const
{
    return pRender_->GetRenderPassesNames();
}

void FacadeEngineToUI::SwitchRenderPass(const char* passName, const bool onOff)
{
    const Render::eRenderPass pass = pRender_->GetRenderPassTypeByName(passName);

    // handle debug pass in a specific way
    if (pass == Render::PASS_DEBUG)
        pEngine_->EnableRenderingDebugStuff(onOff);
    else
        pRender_->DoRenderPass(pass, onOff);
}

//---------------------------------------------------------
// GET/SET a rendering stage for which we will collect pipeline statistics
// (number of vertices, primitives, shaders calls, etc.)
//---------------------------------------------------------
eRenderStage FacadeEngineToUI::GetRenderStageForStatsCollection(void) const
{
    return pEngine_->GetSysState().renderStageToObserve;
}

//---------------------------------------------------------

void FacadeEngineToUI::SwitchRenderStageForStatsCollection(const eRenderStage stage)
{
    assert(stage >= 0 && stage < R_Max);
    pEngine_->GetSysState().renderStageToObserve = stage;
}
 
//---------------------------------------------------------
// enable/disable rendering of particular debug shapes type
//---------------------------------------------------------
void FacadeEngineToUI::SwitchRenderDebugShape(eDbgShape type, bool onOff)
{
    g_DbgDrawMgr.SwitchRenderingType(type, onOff);
}

//---------------------------------------------------------
// is enabled rendering of debug shapes for this type ?
//---------------------------------------------------------
bool FacadeEngineToUI::IsEnabledRenderDbgShapes(eDbgShape type) const
{
    return g_DbgDrawMgr.IsRenderableType(type);
}

//---------------------------------------------------------
// Desc:  enable/disable visualization of the depth
// Desc:  check if visualization of the depth is enabled
//---------------------------------------------------------
void FacadeEngineToUI::EnableDepthVisualize(bool onOff)
{
    pRender_->SetVisualizeDepth(onOff);
}

bool FacadeEngineToUI::IsEnabledDepthVisualize() const
{
    return pRender_->IsVisualizeDepth();
}

//---------------------------------------------------------
// Desc:  enable/disable fullscreen when we are in the game mode
// Desc:  check if we fullscreen is turned on for the game mode
//---------------------------------------------------------
void FacadeEngineToUI::SetFullscreenInGameMode(const bool state)
{
    pEngine_->SetFullscreenInGameMode(state);
}

bool FacadeEngineToUI::IsFullscreenInGameMode(void) const
{
    return pEngine_->IsFullscreenInGameMode();
}

//---------------------------------------------------------
// 1. turn on/off locking of the frustum culling for the scene camera
// 2. is frustum culling is locked?
//---------------------------------------------------------
void FacadeEngineToUI::LockFrustumCulling(const bool onOff)
{
    pEngine_->LockFrustumCulling(onOff);
}

bool FacadeEngineToUI::IsLockedFrustumCulling(void) const
{
    return pEngine_->IsLockedFrustumCulling();
}

//---------------------------------------------------------
// Desc:  turn on/off using of post effects
//---------------------------------------------------------
void FacadeEngineToUI::EnablePostFxs(bool onOff)
{
    pRender_->DoRenderPass(Render::PASS_POST_FX, onOff);
}

//---------------------------------------------------------
// Desc:  is using of post effects enabled?
//---------------------------------------------------------
bool FacadeEngineToUI::IsPostFxsEnabled() const
{
    return pRender_->IsEnabledRenderPass(Render::PASS_POST_FX);
}

//---------------------------------------------------------
// Desc:  get a ptr to queue of currently used post effects
//        (a ptr to arr of ePostFxType)
//---------------------------------------------------------
void FacadeEngineToUI::GetPostFxsQueue(const void** queue)
{
    *queue = pRender_->GetPostFxsQueue();
}

//---------------------------------------------------------
// Desc:  return a number of currently used post effects
//---------------------------------------------------------
uint8 FacadeEngineToUI::GetNumUsedPostFxs() const
{
    return pRender_->GetNumUsedPostFxs();
}

//---------------------------------------------------------
// Desc:  push back a post fx into the post effects rendering queue
// NOTE:  as input param we pass ePostFxParam casted to uint16
//---------------------------------------------------------
void FacadeEngineToUI::PushPostFx(const uint16 type)
{
    pRender_->PushPostFx((ePostFx)type);
}

//---------------------------------------------------------
// Desc:  remove a post fx by input order number from the post effects rendering queue
//---------------------------------------------------------
void FacadeEngineToUI::RemovePostFx(const uint8 orderNum)
{
    pRender_->RemovePostFx(orderNum);
}

//---------------------------------------------------------
// Desc:  update a post effect parameter by input type (param)
// NOTE:  as input param we pass ePostFxParam casted to uint16
//---------------------------------------------------------
void FacadeEngineToUI::SetPostFxParam(const uint16 param, const float value)
{
    pRender_->SetPostFxParam(param, value);
}

//---------------------------------------------------------
// Desc:  get a post effect parameter value by input param type
// NOTE:  as input param we pass ePostFxParam casted to uint16
//---------------------------------------------------------
float FacadeEngineToUI::GetPostFxParam(const uint16 param) const
{
    return pRender_->GetPostFxParam(param);
}

} // namespace
