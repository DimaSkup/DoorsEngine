// =================================================================================
// Filename:     CRender.h
// Description:  this class is responsible for rendering all the 
//               graphics onto the screen;
// 
// Created:      02.12.22 (moved into the Render module at 29.08.24)
// =================================================================================
#pragma once

#include <enum_rnd_debug_type.h>
#include <enum_weather_params.h>
#include <enum_pfx.h>

#include "../Common/const_buf_types.h"
#include "../Common/render_types.h"

#include "../Shaders/sampler_state.h"        // for using the ID3D11SamplerState 
#include "../Shaders/constant_buffer.h"
#include "instance_buf.h"

#include "d3dclass.h"
#include <bit_flags.h>

#include <math/vec4.h>
#include <d3d11.h>
#include <DirectXMath.h>


namespace Render
{
//---------------------------------------------------------
// forward declaration (pointer use only)
//---------------------------------------------------------
class ShaderMgr;

//---------------------------------------------------------
// constants
//---------------------------------------------------------
constexpr int MAX_NUM_2D_SPRITES = 32;

//---------------------------------------------------------
// numbers of texture slots for specific purposes
//---------------------------------------------------------
enum eTextureSlots
{
    // bindless textures
    TEX_SLOT_SKY_CUBEMAP        = 0,
    TEX_SLOT_SKY_CLOUD1         = 4,
    TEX_SLOT_SKY_CLOUD2         = 5,
    TEX_SLOT_PERLIN_NOISE       = 6,
    TEX_SLOT_SHADOW_MAP         = 7,
    TEX_SLOT_DEPTH              = 10,           // resolved (non-MSAA) texture with depth values
    TEX_SLOT_DEPTH_MSAA         = 11,           // 4xMSAA texture with depth values
    TEX_SLOT_POST_FX_SRC        = 12,           // source texture for our post process pass
    TEX_SLOT_FONT               = 20,           // is used for font rendering

    // binding of textures for scene geometry (its materials)
    // starts from this texture slot
    TEX_START_SLOT              = 100,

    // specific texture types
    TEX_SLOT_DIFFUSE            = 101,
};

//-----------------------------------------------------
// enumeration of render passes
//-----------------------------------------------------
enum eRenderPass
{
    PASS_SHADOW,
    PASS_DEPTH,
    PASS_COLOR,
    PASS_DEBUG,    // rendering of debug shapes: AABBs, spheres, frustum, etc.
    PASS_POST_FX,

    NUM_RENDER_PASSES
};

static const char* s_RenderPassNames[] = {
    "ShadowPass",
    "DepthPass",
    "ColorPass",
    "DebugPass",
    "PostFxPass"
};

//-----------------------------------------------------
// geometry types of instances (entities);
// this enum is used for frame stat gathering
//-----------------------------------------------------
enum eGeomType
{
    GEOM_TYPE_FULL_FRAME,

    GEOM_TYPE_ENTTS,         // all the entts on scene (masked + opaque + blended + translucent_
    GEOM_TYPE_MASKED,        // masked: grass/trees/bushes/wireframe gates/etc.
    GEOM_TYPE_OPAQUE,        // opaque geometry
    GEOM_TYPE_BLENDED,       // blended geometry
    GEOM_TYPE_TRANSLUCENT,   // translucent geometry
    GEOM_TYPE_GRASS,         
    GEOM_TYPE_TERRAIN,
    GEOM_TYPE_PARTICLE,
    GEOM_TYPE_SKY,           // sky sphere/box/dome
    GEOM_TYPE_SKY_PLANE,     // clouds

    NUM_GEOM_TYPES,
};

//-----------------------------------------------------
// GPU-side rendering statistics
//-----------------------------------------------------
struct RenderStats
{
    uint32 clipPrimitives;  // primitives that survived clipping
    uint32 drawInstances;   // (is set when instancing was used) it can be a number of drawn entts, or grass instances
};

//---------------------------------------------------------
// Desc:  this struct contains init params for the rendering
//---------------------------------------------------------
struct InitParams
{
    // for 2D rendering
    DirectX::XMMATRIX worldViewOrtho = DirectX::XMMatrixIdentity();

    // fog params
    DirectX::XMFLOAT3 fogColor{ 0.5f, 0.5f, 0.5f };
    float             fogStart = 50;                 // a distance where the fog starts
    float             fogRange = 200;                // start+range = after this distance all the objects are fully fogged

    MaterialColors    terrainMatColors;

    bool              vsyncEnabled    = false;
    bool              fullscreen      = true;
    bool              enable4xMSAA    = false;
};

//---------------------------------------------------------
// class name:  CRender
//---------------------------------------------------------
class CRender
{
private:
    struct RenderTargets
    {
        UINT numViews;
        ID3D11RenderTargetView* rtvs[8];
        ID3D11DepthStencilView* dsv;
    };

#if 0
    enum eConstBufType
    {
        CB_PER_OBJECT,
        CB_PER_FRAME,
        CB_RARE_CHANGED,
        CB_CAMERA,
        CB_WEATHER,
        CB_GRASS,
        CB_SKINNED,
        CB_SPRITE,
        CB_MATERIAL,
        CB_FONT,
        CB_MATERIAL_TERRAIN,
        CB_POST_FX,
    };
#endif


public:
    CRender();
    ~CRender();

    // restrict a copying of this class instance
    CRender(const CRender& obj) = delete;
    CRender& operator=(const CRender& obj) = delete;


    // initialize the rendering subsystem
    bool Init(HWND hwnd, const InitParams& params);
    void Shutdown();

    bool ShadersHotReload();

    //-------------------------------------------
    // common getters
    //-------------------------------------------
    D3DClass&            GetD3D()             { return d3d_; }
    const D3DClass&      GetD3D() const       { return d3d_; }
    RenderStates&        GetRenderStates()    { return d3d_.renderStates_; }
    ID3D11Device*        GetDevice()          { return Render::g_pDevice; }
    ID3D11DeviceContext* GetContext()         { return Render::g_pContext; }
    int                  GetWndWidth()  const { return d3d_.GetWndWidth(); }
    int                  GetWndHeight() const { return d3d_.GetWndHeight(); }

    static void PrintHRESULT(HRESULT hr);


    // ================================================================================
    //                                   Updating 
    // ================================================================================
    void Update();
    void UpdatePerFrame(const PerFrameData& data);


    // ================================================================================
    //                                  Binders
    // ================================================================================
    void BindVB(ID3D11Buffer* const* ppVB, const UINT stride, const UINT offset);

    void BindVB(
        const UINT startSlot,
        ID3D11Buffer* const* ppVB,
        const UINT stride,
        const UINT offset);

    void BindVBs(
        const UINT startSlot,
        const UINT numBuffers,
        ID3D11Buffer* const* vbs,
        const UINT* strides,
        const UINT* offsets);

    void BindIB(ID3D11Buffer* pIB, const DXGI_FORMAT format);

    void BindShaderById(const ShaderID id);
    void BindShaderByName(const char* shaderName);

    void BindShaderByIdDepthPrepass(const ShaderID id);
    void BindShaderByNameDepthPrepass(const char* shaderName);

    void BindPostFxShader(const ePostFx fxType);
   
    void SetPrimTopology(const D3D_PRIMITIVE_TOPOLOGY type);


    // ================================================================================
    //                                  drawing
    // ================================================================================
    void ResetRenderStates();

    void Draw                (const UINT vertexCount, const UINT startVertexLocation);
    void DrawIndexed         (const UINT indexCount, const UINT startIndexLocation, const UINT baseVertexLocation);

    void DrawInstanced(
        const UINT vertexCountPerInstance,
        const UINT instanceCount,
        const UINT startVertexLocation,
        const UINT startInstanceLocation);

    void DrawIndexedInstanced(
        const UINT indexCount,
        const UINT numInstances,
        const UINT indexStart,
        const UINT vertexStart,
        const UINT startInstanceLocation);

    void DrawIndexedInstanced(const InstanceBatch& batch, UINT& instanceLocation);

    void VisualizeDepthBuffer();

    //----------------------------

    void PushSpriteToRender(const Render::Sprite2D& sprite);
    void Render2dSprites();

    void RenderInstances(
        ID3D11Buffer* pVB,
        ID3D11Buffer* pIB,
        const UINT vertexStride,
        const DXGI_FORMAT ibFormat,
        const UINT indexCount,
        const UINT numInstances,
        const UINT indexStart,
        const UINT vertexStart,
        const UINT startInstanceLocation);

    void RenderInstances(
        const InstanceBatch& instances,
        const UINT startInstanceLocation);

    void DepthPrepassInstances(
        const InstanceBatch& instances,
        const UINT startInstanceLocation);

    void RenderFont(
        ID3D11Buffer* const* vb,
        ID3D11Buffer* ib,
        const uint32 indexCount,
        const uint32 startIndexLocation,
        const uint32 baseVertexLocation,
        const UINT fontVertexStride);

    void RenderPostFxs();

    void RenderFXAA();

    // ================================================================================
    //                                   Getters
    // ================================================================================
    const RenderStats& GetRenderStats(eGeomType geomType);
    bool  IsFogEnabled() const;
    void  GetFogData(DirectX::XMFLOAT3& color, float& start, float& range, bool& enabled);
    float GetDistFogged(void) const;

    const DirectX::XMFLOAT3& GetSkyCenterColor() const;
    const DirectX::XMFLOAT3& GetSkyApexColor()   const;

    bool        IsShaderExist    (const ShaderID id)      const;
    ShaderID    GetShaderIdByName(const char* shaderName) const;
    const char* GetShaderNameById(const ShaderID id)      const;

    const cvector<ShaderID>&   GetArrShadersIds()   const;
    const cvector<ShaderName>& GetArrShadersNames() const;

    bool IsEnabledFXAA() const;
    bool IsEnabledMSAA() const;

    //---------------------------------
    // post effects stuff
    //---------------------------------
    const ePostFx* GetPostFxsQueue() const;
    uint8 GetNumUsedPostFxs() const;

    bool IsPostFxEnabled(ePostFx type) const;
    void PushPostFx(ePostFx type);
    void RemovePostFx(ePostFx type);
    void RemovePostFx(uint8 orderNum);

    //---------------------------------
    // render passes stuff
    //---------------------------------
    eRenderPass GetRenderPassTypeByName(const char* passName) const;
    const char* GetRenderPassNameByType(const eRenderPass pass) const;

    int          GetNumRenderPasses(void) const;
    const char** GetRenderPassesNames(void) const;
    bool         IsEnabledRenderPass(eRenderPass pass) const;
    void         DoRenderPass(eRenderPass pass, bool onOff);
    void         SetVisualizeDepth(bool onOff);
    bool         IsVisualizeDepth(void) const;


    // ================================================================================
    //                                   Setters
    // ================================================================================
    bool ResizeSwapChain(HWND hwnd, const UINT width, const UINT height);

    void SetAntiAliasingType(const uint8 aaTypeCode);
    uint8 GetAntiAliasingType() const;

    //-----------------------------------------------------
    // render targets / depth-stencil views / viewports STACK methods
    //-----------------------------------------------------
    size GetNumRenderTargetsOnStack() const;
    void AssertIsValidRTV();

    // render targets stack push/pop
    void PushRenderTargets(
        const UINT numViews,
        ID3D11RenderTargetView* const* ppRTVs,
        ID3D11DepthStencilView* pDSV);
  
    void PopRenderTargets();
    void PopRenderTargets(const UINT popNumFromStack);

    // clear RTVs/DSV which are on a top of the stack
    void ClearRenderTargets();
    void ClearDepthStencilView(UINT clearFlags, float depth, uint8 stencil);

    // viewports stack push/pop
    void PushViewport(D3D11_VIEWPORT* pViewports);
    void PopViewport();
    void PushRenderTargetsForPostFX();

    //-------------------------------------------

    void SetRenderStates(
        const RsID rasterStateId,
        const BsID blendStateId,
        const DssID depthStencilStateId);

    void SetTexturesVS(
        const UINT startSlot,
        const UINT numViews,
        ID3D11ShaderResourceView* const* ppSRVs);

    void SetTexturesPS(
        const UINT startSlot,
        const UINT numViews,
        ID3D11ShaderResourceView* const* ppSRVs);

    void SetFogEnabled          (const bool state);
    void SetFogStart            (const float start);
    void SetFogRange            (const float range);
    void SetFogColor            (const DirectX::XMFLOAT3 color);

    void  UpdateCbWeatherParam  (const eWeatherParam param, const float val);
    float GetWeatherParam       (const eWeatherParam param) const;

    void SwitchFlashLight       (const bool state);

    void SwitchAlphaClipping    (const bool state);
    void UpdateCbDirLightsCount (const uint numOfLights);

    void SetDebugFontColor      (const DirectX::XMFLOAT3& color);

    void SetSkyGradient(
        const DirectX::XMFLOAT3& colorCenter,
        const DirectX::XMFLOAT3& colorApex);

    void SetSkyColorCenter      (const DirectX::XMFLOAT3& color);
    void SetSkyColorApex        (const DirectX::XMFLOAT3& color);

    void UpdateCbBoneTransforms (const cvector<DirectX::XMMATRIX>& boneTransforms);

    void UpdateCbMaterialColors(
        const Vec4& ambient,
        const Vec4& diffuse,
        const Vec4& specular,
        const Vec4& reflect);

    void UpdateCbTerrainMaterial(
        const Vec4& ambient,
        const Vec4& diffuse,
        const Vec4& specular,
        const Vec4& reflect);

    //-----------------------------------------------------
   
    void UpdateCbWorldAndViewProj(
        const DirectX::XMMATRIX& world,
        const DirectX::XMMATRIX& viewProj);

    void UpdateCbSunViewProj      (const DirectX::XMMATRIX& sunViewProj);
    void UpdateCbWorld            (const DirectX::XMMATRIX& world);
    void UpdateCbEditorIconMVP    (const DirectX::XMMATRIX& MVP);
    void UpdateCbViewProj         (const DirectX::XMMATRIX& viewProj);
    void UpdateCbWorldViewProj    (const DirectX::XMMATRIX& wvp);
    void UpdateCbWorldViewOrtho   (const DirectX::XMMATRIX& WVO);
    void UpdateCbWorldInvTranspose(const DirectX::XMMATRIX& worldInvTranspose);

    void UpdateCbWindowSize(const float wndWidth, const float wndHeight);
    void UpdateCbDebugType(const eRndDbgType type);
    void UpdateCbTime(const float deltaTime, const float gameTime);

    void UpdateCbSkyboxOffset(float px, float py, float pz);

    void UpdateCbSky(
        const float cloud1TranslationX,
        const float cloud1TranslationZ,
        const float cloud2TranslationX,
        const float cloud2TranslationZ,
        const float cloudBrightness);

    void UpdateCbCamera(
        const DirectX::XMMATRIX& view,
        const DirectX::XMMATRIX& proj,
        const DirectX::XMMATRIX& invView,
        const DirectX::XMMATRIX& invProj,
        const DirectX::XMFLOAT3& cameraPos,
        const float nearZ,
        const float farZ);

    void UpdateCbCameraPos(const DirectX::XMFLOAT3& pos);
    DirectX::XMFLOAT3 GetCameraPos() const;

    void  SetPostFxParam(const uint16 postFxParamIdx, const float value);
    float GetPostFxParam(const uint16 postFxParamIdx);

    // GRASS
    inline float GetGrassDistFullSize() const { return cbGrass_.data.distGrassFullSize; }
    inline float GetGrassDistVisible()  const { return cbGrass_.data.distGrassVisible; }

    bool SetGrassDistFullSize(const float dist);
    bool SetGrassDistVisible(const float dist);

    void SetGrassTexRowsCols(const uint cols, const uint rows);


    //=========================================================================
    //                        INSTANCE BUFFERS
    //=========================================================================
    void UpdateInstanceBufWorlds   (const DirectX::XMMATRIX* worlds, const vsize count);
    void UpdateInstanceBufMatColors(const MaterialColors* matColors, const vsize count);
    void UpdateInstanceBufDbgGeom  (const ConstBufType::InstancedDbgGeom* data, const vsize count);

    InstanceBuffer& GetInstanceBufWorlds()  { return instBufWorlds_; }
    InstanceBuffer& GetInstanceBufDbgGeom() { return instBufDbgGeom_; }

private:
    void InitPostFxParams(float wndWidth, float wndHeight);
    bool InitConstBuffers(const InitParams& params);

    bool InitInstancesBuffers(void);
    bool InitSamplers        (void);

    void UpdateLights(
        const DirLight* dirLights,
        const PointLight* pointLights,
        const SpotLight* spotLights,
        uint numDirLights,
        uint numPointLights,
        uint numSpotLights);

    void SetRenderTargets(
        const UINT numViews,
        ID3D11RenderTargetView* const* ppRTVs,
        ID3D11DepthStencilView* pDSV);

    void SetViewports(UINT numViewports, const D3D11_VIEWPORT* pViewports);

public:
    D3DClass d3d_;

    InstanceBuffer instBufWorlds_;
    InstanceBuffer instBufMaterials_;
    InstanceBuffer instBufDbgGeom_;

    // const buffers
    ConstantBuffer<ConstBufType::CbPerObject>         cbPerObject_;
    ConstantBuffer<ConstBufType::CbPerFrame>          cbPerFrame_;
    ConstantBuffer<ConstBufType::CbRareChanged>       cbRareChanged_;

    ConstantBuffer<ConstBufType::CbCamera>            cbCamera_;
    ConstantBuffer<ConstBufType::CbWeather>           cbWeather_;
    ConstantBuffer<ConstBufType::CbGrass>             cbGrass_;
    ConstantBuffer<ConstBufType::CbSkinned>           cbSkinned_;
    ConstantBuffer<ConstBufType::CbSprite>            cbSprite_;
 
    ConstantBuffer<ConstBufType::CbMaterialData>      cbTerrainMaterial_;
    ConstantBuffer<ConstBufType::CbFont>              cbFont_;
    ConstantBuffer<ConstBufType::CbMaterialData>      cbMaterial_;
    ConstantBuffer<ConstBufType::CbPostFx>            cbPostFx_;

    u32Flags constBufUpdateFlags_;

    // caches for rendering data
    RenderCacheDepth      renderCacheDepthPass_;  // used both for "depth pre-pass" and "shadow pass"
    RenderCacheColorPass  renderCacheColorPass_;

    PerFrameData        perFrameData_;           // we need to keep this data because we use it multiple times during the frame

    // samplers for texturing
    SamplerState        samplerAnisotrop_;
    SamplerState        samplerSky_;
    SamplerState        samplerLinearClamp_;
    SamplerState        samplerLinearWrap_;
    SamplerState        samplerShadowMap_;

    bool                isDebugMode_      = false;                     // do we use the debug shader?
    bool                isChangedPostFxs_ = false;                     // did we change any post effect parameter?
    bool                isGatherRenderStats_ = false;                  // turn on/off collection of rendering statistics

    ShaderID            currShaderId_ = INVALID_SHADER_ID;             // id of the currently bounded shader
    char                currShaderName_[MAX_LEN_SHADER_NAME]{'\0'};    // name of the currently bounded shader

    D3D11_PRIMITIVE_TOPOLOGY currPrimTopology_ = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

private:
    bool bExecRenderPass_[NUM_RENDER_PASSES];
    bool bVisualizeDepth_;

    ePostFx postFxsQueue_[MAX_NUM_POST_EFFECTS];
    uint8 numPostFxsInQueue_;


    ID3D11RenderTargetView* pCurrRTV_ = nullptr;

    ShaderMgr* pShaderMgr_ = nullptr;

    Sprite2D spritesRenderList_[MAX_NUM_2D_SPRITES];
    int      numSpritesToRender_ = 0;


    // STACKs for render target views, depth-stencil views, viewposts
    cvector<RenderTargets>   renderTargetsStack_;
    cvector<D3D11_VIEWPORT*> viewportsStack_;
};


//==================================================================================
// GLOBAL instance of the Render
//==================================================================================
extern CRender g_Render;


//==================================================================================
// INLINE FUNCTIONS
//==================================================================================

//-----------------------------------------------------
// bind input vertex buffer at startSlot == 0 by default
//-----------------------------------------------------
inline void CRender::BindVB(ID3D11Buffer* const* ppVB, const UINT stride, const UINT offset)
{
    GetContext()->IASetVertexBuffers(0U, 1U, ppVB, &stride, &offset);
}

//-----------------------------------------------------
// bind input vertex buffer at particular start slot
//-----------------------------------------------------
inline void CRender::BindVB(
    const UINT startSlot,
    ID3D11Buffer* const* vb,
    const UINT stride,
    const UINT offset)
{
    GetContext()->IASetVertexBuffers(startSlot, 1, vb, &stride, &offset);
}

//-----------------------------------------------------

inline void CRender::BindVBs(
    const UINT startSlot,
    const UINT numBuffers,
    ID3D11Buffer* const* vbs,
    const UINT* strides,
    const UINT* offsets)
{
    GetContext()->IASetVertexBuffers(startSlot, numBuffers, vbs, strides, offsets);
}

//-----------------------------------------------------

inline void CRender::BindIB(ID3D11Buffer* pIB, const DXGI_FORMAT format)
{
    GetContext()->IASetIndexBuffer(pIB, format, 0);
}

//-----------------------------------------------------

inline void CRender::SetPrimTopology(const D3D_PRIMITIVE_TOPOLOGY type)
{
    if (currPrimTopology_ == type)
        return;

    currPrimTopology_ = type;
    GetContext()->IASetPrimitiveTopology(type);
}

//-----------------------------------------------------
// Desc:  reset rasterizer state, blend state, and depth-stencil state
//        to its default value
//-----------------------------------------------------
inline void CRender::ResetRenderStates()
{
    GetRenderStates().ResetRenderStates();
}

//-----------------------------------------------------
// draw vertexCount vertices starting from startVertexLocation
//-----------------------------------------------------
inline void CRender::Draw(const UINT vertexCount, const UINT startVertexLocation)
{
    GetContext()->Draw(vertexCount, startVertexLocation);
}

//-----------------------------------------------------

inline void CRender::DrawIndexed(
    const UINT indexCount,
    const UINT startIndexLocation,
    const UINT baseVertexLocation)
{
    GetContext()->DrawIndexed(indexCount, startIndexLocation, baseVertexLocation);
}

//-----------------------------------------------------
// draw instances by input batch starting from instanceLocation
//-----------------------------------------------------
inline void CRender::DrawIndexedInstanced(const InstanceBatch& batch, UINT& instanceLocation)
{
    GetContext()->DrawIndexedInstanced(
        batch.subset.indexCount,
        batch.numInstances,
        batch.subset.indexStart,
        batch.subset.vertexStart,
        instanceLocation);

    // stride idx in the instances buffer
    instanceLocation += (UINT)batch.numInstances;
}

//-----------------------------------------------------
// wrapper over DX11 DrawInstanced method
//-----------------------------------------------------
inline void CRender::DrawInstanced(
    const UINT vertexCountPerInstance,
    const UINT instanceCount,
    const UINT startVertexLocation,
    const UINT startInstanceLocation)
{
    GetContext()->DrawInstanced(
        vertexCountPerInstance,
        instanceCount,
        startVertexLocation,
        startInstanceLocation);
}

//-----------------------------------------------------
// wrapper over DX11 DrawIndexedInstanced method
//-----------------------------------------------------
inline void CRender::DrawIndexedInstanced(
    const UINT indexCount,
    const UINT numInstances,
    const UINT indexStart,
    const UINT vertexStart,
    const UINT startInstanceLocation)
{
    GetContext()->DrawIndexedInstanced(
        indexCount,
        numInstances,
        indexStart,
        vertexStart,
        startInstanceLocation);
}

//---------------------------------------------------------
// is enabled anti-aliasing: FXAA or MSAA ?
//---------------------------------------------------------
inline bool CRender::IsEnabledFXAA() const
{
    return GetD3D().IsEnabledFXAA();
}

inline bool CRender::IsEnabledMSAA() const
{
    return GetD3D().IsEnabled4xMSAA();
}

//---------------------------------------------------------
// get currently applied type anti-aliasing
//---------------------------------------------------------
inline uint8 CRender::GetAntiAliasingType() const
{
    return (uint8)(d3d_.GetAntiAliasingType());
}

//---------------------------------------------------------
// render passed related stuff
//---------------------------------------------------------
inline int CRender::GetNumRenderPasses(void) const
{
    return NUM_RENDER_PASSES;
}

inline const char** CRender::GetRenderPassesNames(void) const
{
    return s_RenderPassNames;
}

inline bool CRender::IsEnabledRenderPass(eRenderPass pass) const
{
    assert(pass >= 0 && pass < NUM_RENDER_PASSES);
    return bExecRenderPass_[pass];
}

inline void CRender::DoRenderPass(eRenderPass pass, bool onOff)
{
    assert(pass >= 0 && pass < NUM_RENDER_PASSES);
    bExecRenderPass_[pass] = onOff;
}

inline void CRender::SetVisualizeDepth(bool onOff)
{
    bVisualizeDepth_ = onOff;
}

inline bool CRender::IsVisualizeDepth() const
{
    return bVisualizeDepth_;
}

}; // namespace Render
