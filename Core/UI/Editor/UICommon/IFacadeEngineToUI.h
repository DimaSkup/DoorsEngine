// =================================================================================
// Filename:      IFacadeEngineToUI.h
// 
// Description:   the Facade class provides an interface to the complex
//                logic of the sereral engine subsystem (render, physics, ECS, etc.)
//                The Facade delegates the client requests to the appropritate
//                objects withing the subsystem. All of this shields the client 
//                from the undesired complexity of the subsystem.
// 
// Created:       31.12.24
// =================================================================================
#pragma once

#include "ui_ed_types.h"
#include <ui_ed_color.h>

#include <types.h>
#include <enum_dbg_shapes.h>
#include <enum_weather_params.h>
#include <math/vec2.h>
#include <math/vec3.h>
#include <math/vec4.h>
#include <math/rect3d.h>
#include <math/sphere.h>
#include "ui_ed_material_data.h"
#include <Render/enum_r_stages.h>

#include <cvector.h>
#include <string>

#include <d3d11.h>


namespace Editor
{

//---------------------------------------------------------
// is used when we want to get some string by invalid data
//---------------------------------------------------------
using SRV = ID3D11ShaderResourceView;

//---------------------------------------------------------
// IFacadeEngineToUI
//---------------------------------------------------------
class IFacadeEngineToUI
{
public:
    virtual ~IFacadeEngineToUI() {};

    virtual float GetDeltaTime() const = 0;
    virtual void SetDeltaTime(const float dt) = 0;

    //------------------------------------------------------------------------------

    virtual ModelID GetModelIdByName(const char* name)                                                  = 0;
    virtual const cvector<ModelName>* GetModelsNamesArrPtr() const                                      = 0;
                                                                                                        
    virtual bool IsKeyPressed(const unsigned char keycode) const                                        = 0;

    // =============================================================================
    // Graphics control
    // =============================================================================
    virtual void SetAntiAliasingType(const uint8 type)                                                  = 0;
    virtual uint8 GetAntiAliasingType() const                                                           = 0;

    // =============================================================================
    // get/set camera properties
    // =============================================================================
    virtual EntityID           GetActiveCameraId   (void) const                                         = 0;
    virtual void               GetCameraViewAndProj(const EntityID camEnttId, float* view, float* proj) = 0;
    virtual void               FocusCameraOnEntity (const EntityID id)                                  = 0;
                               
    virtual Vec3               GetCameraPos        (const EntityID camId) const                         = 0;
    virtual Vec3               GetCameraLookDir    (const EntityID camId) const                         = 0;
    virtual Vec3               GetCameraLookAtPoint(const EntityID camId) const                         = 0;
    virtual DirectX::XMVECTOR  GetCameraRightVec   (const EntityID camId) const                         = 0;

    virtual void               SetCameraPos        (const EntityID camId, const Vec3& p)                = 0;
    virtual void               SetCameraLookAtPoint(const EntityID camId, const Vec3& p)                = 0;
    virtual void               SetCameraRightVec   (const EntityID camId, const DirectX::XMVECTOR& R)   = 0;
                               
    virtual void               CameraWalk          (const EntityID camId, const float dist)             = 0;
    virtual void               CameraStrafe        (const EntityID camId, const float dist)             = 0;
    virtual void               CameraMoveUp        (const EntityID camId, const float dist)             = 0;

    //
    // converters btw spaces relatively to the camera by ID
    //
    virtual Vec2 WorldToScreen(const EntityID camId, const Vec3& worldPos) const = 0;
    virtual void ScreenToWorld(const EntityID camId, const int sx, const int sy, DirectX::XMVECTOR& rayOrig, DirectX::XMVECTOR& rayDir) const = 0;

    // =============================================================================
    // entity editor
    // =============================================================================
    virtual EntityID CreateEntity(void) = 0;

    virtual bool GetEnttAddedComponents(const EntityID id, eEnttComponentType* components, size& numComponents) const = 0;

    virtual const cvector<EntityID>* GetAllEnttsIDs (void)                                                                          const = 0;
    virtual EntityID                 GetEnttIdByName(const char* name)                                                              const = 0;
    virtual const char*              GetEnttNameById(const EntityID id)                                                             const = 0;


    // extract entities with particular component
    virtual bool        GetEnttTransformData        (const EntityID id, Vec3& pos, Vec3& dir, Vec4& rotQuat, float& uniScale)       const = 0;
    virtual bool        GetEnttWorldMatrix          (const EntityID id, DirectX::XMMATRIX& outMat)                                  const = 0;


    // get/set entity position/direction/uniform_scale
    virtual Vec3        GetEnttPosition             (const EntityID id)                                                             const = 0;
    virtual Vec3        GetEnttDirection            (const EntityID id)                                                             const = 0;
    virtual Vec4        GetEnttRotQuat              (const EntityID id)                                                             const = 0;
    virtual float       GetEnttScale                (const EntityID id)                                                             const = 0;

    virtual bool        SetEnttPosition             (const EntityID id, const Vec3& pos)                                                  = 0;
    virtual bool        SetEnttDirection            (const EntityID id, const Vec3& dir)                                                  = 0;
    virtual bool        SetEnttRotQuat              (const EntityID id, const Vec4& quat)                                                 = 0;
    virtual bool        SetEnttScale                (const EntityID id, const float scale)                                                = 0;

    virtual bool        RotateEnttByQuat            (const EntityID id, const Vec4& rotQuat)                                              = 0;
    

    // animations
    virtual bool                            SetEnttSkeletonAnimation  (const EntityID enttId, const AnimationID animId)                   = 0;

    virtual SkeletonID                      GetEnttSkeletonId         (const EntityID id)                                           const = 0;
    virtual const char*                     GetSkeletonName           (const SkeletonID id)                                         const = 0;
    virtual size                            GetSkeletonNumAnimations  (const SkeletonID id)                                         const = 0;
    virtual const cvector<AnimationName>*   GetSkeletonAnimNames      (const SkeletonID id)                                         const = 0;
    virtual const char*                     GetSkeletonAnimName       (const SkeletonID skeletonId, const AnimationID animId)       const = 0;

    virtual AnimationID                     GetEnttAnimationId        (const EntityID id)                                           const = 0;
    virtual float                           GetEnttCurrAnimTime       (const EntityID id)                                           const = 0;
    virtual float                           GetEnttEndAnimTime        (const EntityID id)                                           const = 0;
    

    // =============================================================================
    // get entity collider data
    // =============================================================================
    virtual Rect3d GetEnttColliderLocalBox   (const EntityID id) const = 0;
    virtual Rect3d GetEnttColliderWorldBox   (const EntityID id) const = 0;
    virtual Sphere GetEnttColliderLocalSphere(const EntityID id) const = 0;
    virtual Sphere GetEnttColliderWorldSphere(const EntityID id) const = 0;

    virtual bool   SetEnttLocalCollider(const EntityID id, const Vec3 center, const Vec3 extents, const float radius) = 0;

    // =============================================================================
    // get light entity data by ID
    // =============================================================================
    virtual bool GetEnttLightType(const EntityID id, int& lightType) const = 0;

    virtual bool GetEnttDirectedLightData(
        const EntityID id,
        ColorRGBA& ambient,
        ColorRGBA& diffuse,
        ColorRGBA& specular,
        bool& bActive) = 0;

    virtual bool GetEnttPointLightData(
        const EntityID id,
        ColorRGBA& ambient,
        ColorRGBA& diffuse,
        ColorRGBA& specular,
        Vec3& attenuation,
        float& range,
        bool& isActive) = 0;

    virtual bool GetEnttSpotLightData(
        const EntityID id,
        ColorRGBA& ambient,
        ColorRGBA& diffuse,
        ColorRGBA& specular,
        Vec3& attenuation,
        float& range,
        float& spotExponent,
        bool& bActive) = 0;

    virtual bool SetLightActive  (const EntityID id, const bool state)       = 0;
    virtual bool GetLightIsActive(const EntityID id)                   const = 0;


    // =============================================================================
    // set/get directed light props
    // =============================================================================
    virtual bool        SetDirectedLightAmbient  (const EntityID id, const ColorRGBA& rgba)       = 0;
    virtual bool        SetDirectedLightDiffuse  (const EntityID id, const ColorRGBA& rgba)       = 0;
    virtual bool        SetDirectedLightSpecular (const EntityID id, const ColorRGBA& rgba)       = 0;
    virtual bool        SetDirectedLightDirection(const EntityID id, const Vec3& dir)             = 0;

    virtual ColorRGBA   GetDirectedLightAmbient  (const EntityID id)                        const = 0;
    virtual ColorRGBA   GetDirectedLightDiffuse  (const EntityID id)                        const = 0;
    virtual ColorRGBA   GetDirectedLightSpecular (const EntityID id)                        const = 0;
    virtual Vec3        GetDirectedLightDirection(const EntityID id)                        const = 0;


    // =============================================================================
    // set/get point light props
    // =============================================================================
    virtual bool        SetPointLightAmbient    (const EntityID id, const ColorRGBA& color)       = 0;
    virtual bool        SetPointLightDiffuse    (const EntityID id, const ColorRGBA& color)       = 0;
    virtual bool        SetPointLightSpecular   (const EntityID id, const ColorRGBA& color)       = 0;
    virtual bool        SetPointLightPos        (const EntityID id, const Vec3& pos)              = 0;
    virtual bool        SetPointLightRange      (const EntityID id, const float range)            = 0;
    virtual bool        SetPointLightAttenuation(const EntityID id, const Vec3& attenuation)      = 0;

    virtual ColorRGBA   GetPointLightAmbient    (const EntityID id)                         const = 0;
    virtual ColorRGBA   GetPointLightDiffuse    (const EntityID id)                         const = 0;
    virtual ColorRGBA   GetPointLightSpecular   (const EntityID id)                         const = 0;
    virtual Vec3        GetPointLightPos        (const EntityID id)                         const = 0;
    virtual Vec3        GetPointLightAttenuation(const EntityID id)                         const = 0;
    virtual float       GetPointLightRange      (const EntityID id)                         const = 0;


    // =============================================================================
    // set/get spotlight props
    // =============================================================================
    virtual bool        SetSpotLightAmbient     (const EntityID id, const ColorRGBA& color)       = 0;
    virtual bool        SetSpotLightDiffuse     (const EntityID id, const ColorRGBA& color)       = 0;
    virtual bool        SetSpotLightSpecular    (const EntityID id, const ColorRGBA& color)       = 0;
    virtual bool        SetSpotLightPos         (const EntityID id, const Vec3& pos)              = 0;
    virtual bool        SetSpotLightDirection   (const EntityID id, const Vec3& direction)        = 0;
    virtual bool        SetSpotLightAttenuation (const EntityID id, const Vec3& att)              = 0;
    virtual bool        SetSpotLightRange       (const EntityID id, const float range)            = 0;
    virtual bool        SetSpotLightSpotExponent(const EntityID id, const float spotExp)          = 0;

    virtual ColorRGBA   GetSpotLightAmbient     (const EntityID id)                         const = 0;
    virtual ColorRGBA   GetSpotLightDiffuse     (const EntityID id)                         const = 0;
    virtual ColorRGBA   GetSpotLightSpecular    (const EntityID id)                         const = 0;
    virtual Vec3        GetSpotLightPos         (const EntityID id)                         const = 0;
    virtual Vec3        GetSpotLightDirection   (const EntityID id)                         const = 0;
    virtual Vec3        GetSpotLightAttenuation (const EntityID id)                         const = 0;
    virtual float       GetSpotLightRange       (const EntityID id)                         const = 0;
    virtual float       GetSpotLightSpotExponent(const EntityID id)                         const = 0;


    // =============================================================================
    // sky editor
    // =============================================================================
    virtual bool GetSkyData(const EntityID skyEnttId, ColorRGB& center, ColorRGB& apex, Vec3& offset) = 0;

    virtual bool        SetSkyColorCenter       (const ColorRGB& color)                           = 0;
    virtual bool        SetSkyColorApex         (const ColorRGB& color)                           = 0;
    virtual bool        SetSkyOffset            (const Vec3& offset)                              = 0;
    virtual bool        SetSkyTexture           (const int idx, const TexID textureID)            = 0;


    // =============================================================================
    // weather control
    // =============================================================================
    virtual bool GetFogData(
        ColorRGB& fogColor,
        float& fogStart,
        float& fogRange,
        bool& fogEnabled) = 0;

    virtual bool         SetFogStart             (const float startDist)                           = 0;
    virtual bool         SetFogRange             (const float range)                               = 0;
    virtual bool         SetFogEnabled           (const bool onOff)                                = 0;
    virtual bool         SetFogColor             (const ColorRGB& color)                           = 0;
                         
    virtual void         SetWeatherParam         (const eWeatherParam prop, const float val)       = 0;
    virtual float        GetWeatherParam         (const eWeatherParam prop)                  const = 0;
    

    // =============================================================================
    // DEBUG
    // =============================================================================
    virtual void         SwitchDebugState        (const int debugType)                             = 0;
    virtual void         SwitchRenderDebugShape  (eDbgShape type, bool onOff)                      = 0;
                         
    virtual bool         IsEnabledRenderDbgShapes(eDbgShape type)                            const = 0;
                         
    virtual void         SetFullscreenInGameMode (const bool state)                                = 0;
    virtual bool         IsFullscreenInGameMode  (void)                                      const = 0;
                         
    virtual void         LockFrustumCulling      (const bool onOff)                                = 0;
    virtual bool         IsLockedFrustumCulling  (void)                                      const = 0;
                         
    virtual void         EnableDepthVisualize    (const bool state)                                = 0;
    virtual bool         IsEnabledDepthVisualize (void)                                      const = 0;
                         
    virtual int          GetNumRenderPasses      (void)                                      const = 0;
    virtual bool         IsEnabledRenderPass     (const char* passName)                      const = 0;
    virtual const char** GetRenderPassesNames    (void)                                      const = 0;
    virtual void         SwitchRenderPass        (const char* passName, const bool onOff)          = 0;

    virtual eRenderStage GetRenderStageForStatsCollection   (void)                           const = 0;
    virtual void         SwitchRenderStageForStatsCollection(const eRenderStage stage)             = 0;

    // =============================================================================
    // POST EFFECTS
    // =============================================================================
    virtual void         EnablePostFxs           (const bool state)                                = 0;
    virtual bool         IsPostFxsEnabled        (void)                                      const = 0;
                         
    virtual void         GetPostFxsQueue         (const void** queue)                              = 0;
    virtual uint8        GetNumUsedPostFxs       (void)                                      const = 0;
                         
    virtual void         PushPostFx              (const uint16 type)                               = 0;
    virtual void         RemovePostFx            (const uint8 orderNum)                            = 0;
    virtual void         SetPostFxParam          (const uint16 param, const float value)           = 0;
    virtual float        GetPostFxParam          (const uint16 param)                        const = 0;


    // =============================================================================
    // for assets managers: models/textures/materials/sounds/etc.
    // =============================================================================
    virtual bool        ImportModelFromFile     (const char* path, const char* modelName)    const = 0;
                                                                                             
    virtual TexID       LoadTextureFromFile     (const char* path)                           const = 0;
    virtual bool        ReloadTextureFromFile   (const TexID id, const char* path)           const = 0;
                                                                                             
    virtual bool        GetModelsNamesList      (cvector<std::string>& names)                const = 0;
    virtual TexID       GetTextureIdByIdx       (const index idx)                            const = 0;

    virtual MaterialID  GetMaterialIdByName     (const char* matName)                        const = 0;
    virtual MaterialID  GetMaterialIdByIdx      (const index idx)                            const = 0;
    virtual const char* GetMaterialNameById     (const MaterialID id)                        const = 0;
    virtual bool        GetMaterialTexIds       (const MaterialID id, TexID* outTexIds)      const = 0;
    virtual const char* GetTextureNameById      (const TexID id)                             const = 0;
    virtual size        GetNumMaterials         (void)                                       const = 0;

    virtual bool        GetMaterialDataById     (const MaterialID id, MaterialData& outData) const = 0;

    virtual uint         GetNumTexTypesNames    (void)                                       const = 0;
    virtual const char** GetTexTypesNames       (void)                                       const = 0;
    virtual const char*  GetTexTypeName         (const uint texType)                         const = 0;


    // get render states info (about rasterizer states, blending states, or depth-stencil states)
    virtual size                            GetNumRenderStates (const eRndStatesGroup type)             const = 0;
    virtual const cvector<RenderStateName>* GetRenderStateNames(const eRndStatesGroup type)             const = 0;

    // get info specific to rasterizer states
    virtual int          GetNumRsParams             (const eRasterProp type)                            const = 0;
    virtual const char** GetRsParamsNames           (const eRasterProp type)                            const = 0;
    virtual const char*  GetRsParamStr              (const RsID id, const eRasterProp type)             const = 0;
    virtual int          GetRsParamInt              (const RsID id, const eRasterProp type)             const = 0;
    virtual float        GetRsParamFloat            (const RsID id, const eRasterProp type)             const = 0;
    virtual bool         GetRsParamBool             (const RsID id, const eRasterProp type)             const = 0;

    // get info specific to blend states
    virtual int          GetNumBsParams             (const eBlendProp type)                             const = 0;
    virtual const char** GetBsParamsNames           (const eBlendProp type)                             const = 0;
    virtual const char*  GetBsParamStr              (const BsID id, const eBlendProp type)              const = 0;
    virtual bool         GetBsParamBool             (const BsID id, const eBlendProp type)              const = 0;

    // get info specific to depth-stencil states
    virtual int          GetNumDssParams            (const eDepthStencilProp type)                      const = 0;
    virtual const char** GetDssParamsNames          (const eDepthStencilProp type)                      const = 0;
    virtual const char*  GetDssParamStr             (const DssID id, const eDepthStencilProp type)      const = 0;
    virtual bool         GetDssParamBool            (const DssID id, const eDepthStencilProp type)      const = 0;

    // update render param
    virtual void         UpdateCustomRsParam        (const eRasterProp type, const bool value)          const = 0;
    virtual void         UpdateCustomRsParam        (const eRasterProp type, const int value)           const = 0;
    virtual void         UpdateCustomRsParam        (const eRasterProp type, const float value)         const = 0;
    virtual void         UpdateCustomRsParam        (const eRasterProp type, const char* value)         const = 0;

    virtual void         UpdateCustomBsParam        (const eBlendProp type, const bool value)           const = 0;
    virtual void         UpdateCustomBsParam        (const eBlendProp type, const char* value)          const = 0;

    virtual void         UpdateCustomDssParam       (const eDepthStencilProp type, const bool value)    const = 0;
    virtual void         UpdateCustomDssParam       (const eDepthStencilProp type, const char* value)   const = 0;

    // setup render states of material
    virtual uint         GetMaterialRenderStateId   (const MaterialID id, const eRndStatesGroup type)   const = 0;
    virtual bool         SetMaterialRenderState     (const RenderStateSetup& params)                          = 0;


    virtual bool SetMaterialTexture(const MaterialID matId, const TexID texId, const uint texType) const = 0;

    virtual bool SetMaterialColorData(
        const MaterialID id,
        const Vec4& ambient,
        const Vec4& diffuse,
        const Vec4& specular,                      // vec3(specular_color) + float(glossiness)
        const Vec4& reflect) = 0;

    virtual bool SetTerrainMaterialColors(
        const MaterialID terrainMatId,
        const Vec4& ambient,
        const Vec4& diffuse,
        const Vec4& specular,                      // vec3(specular_color) + float(glossiness)
        const Vec4& reflect) = 0;

    // get SRV (shader resource view)
    virtual bool GetArrTexturesSRVs         (SRV**& outTexViews, size& outNumViews)                                     const = 0;
    virtual bool GetTexViewsByIds           (TexID* texIds, SRV** outTexViews, size numTexTypes)                        const = 0;
    virtual SRV* GetTexViewById             (const TexID texId)                                                         const = 0;

    virtual bool SetEnttMaterial            (const EntityID enttId, const SubsetID meshId, const MaterialID matId)            = 0;
    virtual const cvector<ShaderID>*   GetAllShadersIds()                                                               const = 0;
    virtual const cvector<ShaderName>* GetAllShadersNames()                                                             const = 0;
    virtual bool SetMaterialShaderId        (const MaterialID matId, const ShaderID shaderId)                                 = 0;

    //-------------------------------------------
    // material preview
    //-------------------------------------------
    virtual bool InitMaterialPreviewImage   (const Vec2i size)                                                          const = 0;
    virtual bool InitMaterialsIcons         (const size numIcons, const Vec2i iconSize)                                 const = 0;

    virtual bool RenderMaterialsIcons       (const int matMinIdx, const int matMaxIdx)                                  const = 0;
    virtual bool RenderMaterialPreview      (const MaterialID matId, const float yAxisRotation)                               = 0;

    virtual SRV* GetMaterialPreviewImage()                 const = 0;
    virtual SRV* GetMaterialIconImageByIdx(const uint idx) const = 0;

    //-------------------------------------------
    // model preview configuration (for model browser, or model screenshot tool)
    //-------------------------------------------
    virtual bool    InitModelPreviewImage   (const Vec2i imageSize)                                                     const = 0;
    virtual bool    RenderModelPreviewImage (void)                                                                            = 0;
    virtual SRV*    GetModelPreviewImage    (void)                                                                      const = 0;
    virtual void    SetModelPreviewParam    (const eModelPreviewParams param, const float val)                                = 0;
    virtual float   GetModelPreviewParam    (const eModelPreviewParams param)                                           const = 0;


    // make screenshot of model in the tool
    virtual void    CreateEmptyTexAtlas     (const uint elemWidth, const uint elemHeight, const uint numElems)                = 0;
    virtual void    PushTexIntoAtlas        (SRV* pSRV)                                                                       = 0;
    virtual void    SaveTexAtlasToFile      (const char* filename)                                                            = 0;
    virtual void    ClearTexAtlasMemory     (void)                                                                            = 0;
    virtual void    SaveTexToFile           (const char* filename, SRV* pSRV, const DXGI_FORMAT targetFormat)                 = 0;

    // =============================================================================
    // PARTICLES
    // =============================================================================
    virtual bool SetParticlesColor      (const EntityID id, const ColorRGB& c)         = 0;
    virtual bool SetParticlesExternForce(const EntityID id, const Vec3& force)         = 0;
    virtual bool SetParticlesSpawnRate  (const EntityID id, const int num)             = 0;
    virtual bool SetParticlesLifespanMs (const EntityID id, const int milliseconds)    = 0;
    virtual bool SetParticlesMass       (const EntityID id, const float mass)          = 0;
    virtual bool SetParticlesSize       (const EntityID id, const float size)          = 0;
    virtual bool SetParticlesFriction   (const EntityID id, const float airResistance) = 0;

    virtual bool GetEnttParticleEmitterData(
        const EntityID id,
        ColorRGB& color,
        Vec3& externForce,
        int& spawnRate,
        int& lifespanMs,
        float& mass,
        float& size,
        float& friction) = 0;

    // =============================================================================
    // TERRAIN
    // =============================================================================
    virtual int      GetTerrainNumMaxLOD     (void)                           const = 0;
    virtual int      GetTerrainDistanceToLOD (const int lod)                  const = 0;
    virtual bool     SetTerrainDistanceToLOD (const int lod, const int dist)        = 0;


    // =============================================================================
    // GRASS
    // =============================================================================
    virtual float    GetGrassDistFullSize    (void)                          const = 0;
    virtual float    GetGrassDistVisible     (void)                          const = 0;

    virtual bool     SetGrassDistFullSize    (const float dist)                    = 0;
    virtual bool     SetGrassDistVisible     (const float dist)                    = 0;
};

//---------------------------------------------------------
// a GLOBAL pointer to the facade interface
//---------------------------------------------------------
extern IFacadeEngineToUI* g_pFacade;

} // namespace
