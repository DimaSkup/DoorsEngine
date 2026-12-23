// =================================================================================
// Filename:     CRender.cpp
// Description:  there are functions for rendering graphics;
// Created:      01.01.23
// =================================================================================
#include "../Common/pch.h"
#include "CRender.h"
#include "d3dclass.h"

#include <math/dx_math_helpers.h>

#include "../Shaders/shader_mgr.h"
#include "../Shaders/Shader.h"

// aliases
using XMFLOAT3 = DirectX::XMFLOAT3;
using XMFLOAT4 = DirectX::XMFLOAT4;
using XMMATRIX = DirectX::XMMATRIX;

namespace Render
{

//---------------------------------------------------------
// GLOBAL instance of the Render
//---------------------------------------------------------
CRender g_Render;

//---------------------------------------------------------
// constructor/destructor
//---------------------------------------------------------
CRender::CRender()
{
    static_assert(ARRAYSIZE(s_RenderPassNames) == NUM_RENDER_PASSES);

    constBufUpdateFlags_ = 0;

    for (int i = 0; i < MAX_NUM_POST_EFFECTS; ++i)
        postFxsQueue_[i] = ePostFx(-1);
    numPostFxsInQueue_ = 0;

    memset(&bExecRenderPass_, 0, sizeof(bExecRenderPass_));

    DoRenderPass(Render::PASS_COLOR, true);
    SetVisualizeDepth(false);
}

CRender::~CRender()
{
    Shutdown();
}

// =================================================================================
//                               public methods
// =================================================================================

bool CRender::Init(HWND hwnd, const InitParams& params) 
{
    try
    {
        bool result = true;

        result = d3d_.Init(hwnd,
                           params.vsyncEnabled,
                           params.fullscreen,
                           params.enable4xMSAA);
        CAssert::True(result, "can't initialize the D3DClass");

        result = InitConstBuffers(params);
        CAssert::True(result, "can't init const buffers");

        result = InitInstancesBuffers();
        CAssert::True(result, "can't init instances buffer");

        result = InitSamplers();
        CAssert::True(result, "can't init samplers");

        pShaderMgr_ = NEW ShaderMgr();
        CAssert::NotNullptr(pShaderMgr_, "can't alloc memory from a shader manager");

        result = pShaderMgr_->Init(GetDevice());
        CAssert::True(result, "can't init shaders manager");
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
        LogErr(LOG, "can't initialize the CRender module");
        Shutdown();
        return false;
    }

    return true;
}

//---------------------------------------------------------
// Desc:  clean memory from stuff
//---------------------------------------------------------
void CRender::Shutdown()
{
    d3d_.Shutdown();
    SafeDelete(pShaderMgr_);
}

//---------------------------------------------------------
// Desc:       initialize and bind constant buffers
// NOTATION:   cb - const buffer
//---------------------------------------------------------
bool CRender::InitConstBuffers(const InitParams& params)
{
    try
    {
        // check some input init params
        CAssert::True(params.fogStart > 0.0f,            "fog start distance can't be <= 0");
        CAssert::True(params.fogRange > params.fogStart, "fog range can't be < fog start");

        HRESULT                hr = S_FALSE;
        ID3D11Device*     pDevice = GetDevice();
        ID3D11DeviceContext* pCtx = GetContext();

        const float wndWidth  = (float)d3d_.GetWndWidth();
        const float wndHeight = (float)d3d_.GetWndHeight();


        // -------------------- INIT CONST BUFFERS --------------------

        hr = cbPerObject_.Init(pDevice);
        CAssert::NotFailed(hr, "can't init CB (per object)");

        hr = cbPerFrame_.Init(pDevice);
        CAssert::NotFailed(hr, "can't init CB (per frame)");

        hr = cbRareChanged_.Init(pDevice);
        CAssert::NotFailed(hr, "can't init CB (rare changed)");

        hr = cbCamera_.Init(pDevice);
        CAssert::NotFailed(hr, "can't init CB (camera params)");

        hr = cbWeather_.Init(pDevice);
        CAssert::NotFailed(hr, "can't init CB (weather params)");

        hr = cbGrass_.Init(pDevice);
        CAssert::NotFailed(hr, "can't init CB (grass)");

        hr = cbSkinned_.Init(pDevice);
        CAssert::NotFailed(hr, "can't init CB (model skinning/animation)");

        hr = cbSprite_.Init(pDevice);
        CAssert::NotFailed(hr, "can't init CB (2D sprites)");

     
        hr = cbTerrainMaterial_.Init(pDevice);
        CAssert::NotFailed(hr, "can't init CB (terrain material)");

        hr = cbFont_.Init(pDevice);
        CAssert::NotFailed(hr, "can't init CB (font)");

        hr = cbMaterial_.Init(pDevice);
        CAssert::NotFailed(hr, "can't init CB (material)");

        hr = cbPostFx_.Init(pDevice);
        CAssert::NotFailed(hr, "can't init CB (postFX)");


        // SETUP SOME CONST BUFFERS ---------------------------------

        cbPerObject_.data.worldInvTranspose = DirectX::XMMatrixIdentity();

        // setup time params
        cbPerFrame_.data.deltaTime = 0;
        cbPerFrame_.data.gameTime  = 0;


        cbRareChanged_.data.worldViewOrtho = params.worldViewOrtho;
        cbRareChanged_.data.windowWidth    = wndWidth;
        cbRareChanged_.data.windowHeight   = wndHeight;

        // since fog props is changed very rarely we setup rare changed cbps (const buffer for pixel shader)
        cbWeather_.data.fogColor = params.fogColor;
        cbWeather_.data.fogStart = params.fogStart;
        cbWeather_.data.fogRange = params.fogRange;

        // setup the material colors for terrain
        cbTerrainMaterial_.data.ambient  = params.terrainMatColors.ambient;
        cbTerrainMaterial_.data.diffuse  = params.terrainMatColors.diffuse;
        cbTerrainMaterial_.data.specular = params.terrainMatColors.specular;
        cbTerrainMaterial_.data.reflect  = params.terrainMatColors.reflect;

        // setup 2D font color
        cbFont_.data.fontColor = { 1,1,1 };

        // setup camera's params (with default params, but they are changed
        // each time when we switch currently active camera)
        cbCamera_.data.nearPlane = INTERNAL_FRAME_BUF_NEAR_Z;
        cbCamera_.data.farPlane  = INTERNAL_FRAME_BUF_FAR_Z;

        InitPostFxParams(wndWidth, wndHeight);

        // setup default bones transformations (model skinning)
        for (int i = 0; i < MAX_NUM_BONES_PER_CHARACTER; ++i)
        {
            cbSkinned_.data.boneTransforms[i] = DirectX::XMMatrixIdentity();
        }


        // load data for const buffers into GPU
        cbPerObject_.ApplyChanges(pCtx);
        cbPerFrame_.ApplyChanges(pCtx);
        cbRareChanged_.ApplyChanges(pCtx);

        cbCamera_.ApplyChanges(pCtx);
        cbWeather_.ApplyChanges(pCtx);
        cbGrass_.ApplyChanges(pCtx);
        cbSkinned_.ApplyChanges(pCtx);
        cbSprite_.ApplyChanges(pCtx);

        cbTerrainMaterial_.ApplyChanges(pCtx);
        cbFont_.ApplyChanges(pCtx);
        cbMaterial_.ApplyChanges(pCtx);
        cbPostFx_.ApplyChanges(pCtx);


        // BIND CONST BUFFERS ---------------------------------------

        // NOTE: we bind some const buffers to the same slot for each stage
        //       (since they are common for each)

        // const buffers for vertex shaders
        ID3D11Buffer* vsCBs[] =
        {
            nullptr,                                // slot_0:
            nullptr,                                // slot_1:
            cbTerrainMaterial_.Get(),               // slot_2: material color data for terrain
            nullptr,                                // slot_3:
            cbPerObject_.Get(),                     // slot_4:  for data changed per each object 
            cbPerFrame_.Get(),                      // slot_5:  for data changed each frame
            cbRareChanged_.Get(),                   // slot_6:  for rarely changed data
            cbCamera_.Get(),                        // slot_7:  camera params (matrices, camera position, etc.)
            cbWeather_.Get(),                       // slot_8:  weather params (wind direction, wind strength, etc.)
            cbSkinned_.Get(),                       // slot_9:  bones transformations (model skinning)
            cbSprite_.Get(),                        // slot_10: 2D sprites
            cbGrass_.Get(),                         // slot_11: grass parameters
            cbMaterial_.Get(),                      // slot_12: material color props
        };	

        // const buffers for geometry shaders
        ID3D11Buffer* gsCBs[] =
        {
            nullptr,                                // slot_0:
            nullptr,                                // slot_1:
            nullptr,                                // slot_2:
            nullptr,                                // slot_3:
            cbPerObject_.Get(),                     // slot_4:  for data changed per each object 
            cbPerFrame_.Get(),                      // slot_5:  for data changed each frame
            cbRareChanged_.Get(),                   // slot_6:  for rarely changed data
            cbCamera_.Get(),                        // slot_7:  camera params (matrices, camera position, etc.)
            nullptr,                                // slot_8:  weather params (wind direction, wind strength, etc.)
            nullptr,                                // slot_9:
            nullptr,                                // slot_10:
            nullptr,                                // slot_11: grass parameters
            nullptr,                                // slot_12: material color props
        };

        // const buffers for pixel shaders
        ID3D11Buffer* psCBs[] =
        {
            cbPostFx_.Get(),                        // slot_0:  post effects params
            cbFont_.Get(),                          // slot_1: font (2D text) pixel color
            cbTerrainMaterial_.Get(),               // slot_2: material color data for terrain
            nullptr,                                // slot_3:
            cbPerObject_.Get(),                     // slot_4:  for data changed per each object 
            cbPerFrame_.Get(),                      // slot_5:  for data changed each frame
            cbRareChanged_.Get(),                   // slot_6:  for rarely changed data
            cbCamera_.Get(),                        // slot_7:  camera params (matrices, camera position, etc.)
            cbWeather_.Get(),                       // slot_8:  weather params (wind direction, wind strength, etc.)
            cbSkinned_.Get(),                       // slot_9:  bones transformations (model skinning)
            cbSprite_.Get(),                        // slot_10: 2D sprites
            cbGrass_.Get(),                         // slot_11: grass parameters
            cbMaterial_.Get(),                      // slot_12: material color props
        };

        const UINT numBuffersVS = sizeof(vsCBs) / sizeof(ID3D11Buffer*);
        const UINT numBuffersGS = sizeof(gsCBs) / sizeof(ID3D11Buffer*);
        const UINT numBuffersPS = sizeof(psCBs) / sizeof(ID3D11Buffer*);

        // bind constant buffers 
        pCtx->VSSetConstantBuffers(0, numBuffersVS, vsCBs);
        pCtx->GSSetConstantBuffers(0, numBuffersGS, gsCBs);
        pCtx->PSSetConstantBuffers(0, numBuffersPS, psCBs);


        LogMsg(LOG, "all the const buffers are initialized");
        return true;
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
        LogErr(LOG, "can't initialize constant buffers");
        return false;
    } 
}

//---------------------------------------------------------
// Desc:  setup initial parameters for post effects
//---------------------------------------------------------
void CRender::InitPostFxParams(float wndWidth, float wndHeight)
{
     // setup post effects with initial params
    cbPostFx_.data.data[PFX_PARAM_SCREEN_WIDTH]  = wndWidth;
    cbPostFx_.data.data[PFX_PARAM_SCREEN_HEIGHT] = wndHeight;

    cbPostFx_.data.data[PFX_PARAM_TEXEL_SIZE_X] = 1.0f / wndWidth;
    cbPostFx_.data.data[PFX_PARAM_TEXEL_SIZE_Y] = 1.0f / wndHeight;

    // shockwave distortion
    cbPostFx_.data.data[PFX_PARAM_SHOCKWAVE_DISTORT_CX]        = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_SHOCKWAVE_DISTORT_CY]        = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_SHOCKWAVE_DISTORT_SPEED]     = 3.0f;
    cbPostFx_.data.data[PFX_PARAM_SHOCKWAVE_DISTORT_THICKNESS] = 0.3f;
    cbPostFx_.data.data[PFX_PARAM_SHOCKWAVE_DISTORT_AMPLITUDE] = 0.06f;
    cbPostFx_.data.data[PFX_PARAM_SHOCKWAVE_DISTORT_SHARPNESS] = 6.0f;

    // glitch
    cbPostFx_.data.data[PFX_PARAM_GLITCH_INTENSITY]     = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_GLITCH_COLOR_SPLIT]   = 2.0f;
    cbPostFx_.data.data[PFX_PARAM_GLITCH_BLOCK_SIZE]    = 0.05f;
    cbPostFx_.data.data[PFX_PARAM_GLITCH_SPEED]         = 2.0f;
    cbPostFx_.data.data[PFX_PARAM_GLITCH_SCANLINE]      = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_GLITCH_NOISE_AMOUNT]  = 0.5f;

    cbPostFx_.data.data[PFX_PARAM_POSTERIZATION_LEVELS] = 6;
    cbPostFx_.data.data[PFX_PARAM_BLOOM_THRESHOLD]      = 0.5f;

    // brightness/contrast adjust
    cbPostFx_.data.data[PFX_PARAM_BRIGHTNESS] = 0.2f;
    cbPostFx_.data.data[PFX_PARAM_CONTRAST] = 1.5f;

    cbPostFx_.data.data[PFX_PARAM_CHROMATIC_ABERRATION_STRENGTH] = 0.1f;
    cbPostFx_.data.data[PFX_PARAM_COLOR_SHIFT_HUE]               = 1.3f;

    cbPostFx_.data.data[PFX_PARAM_COLOR_SPLIT_CX]           = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_COLOR_SPLIT_CY]           = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_COLOR_SPLIT_INTENSITY]    = 0.1f;
    cbPostFx_.data.data[PFX_PARAM_COLOR_SPLIT_RADIAL_POWER] = 1.0f;
    cbPostFx_.data.data[PFX_PARAM_COLOR_SPLIT_CHROMA_MUL_R] = 1.0f;
    cbPostFx_.data.data[PFX_PARAM_COLOR_SPLIT_CHROMA_MUL_G] = 1.0f;
    cbPostFx_.data.data[PFX_PARAM_COLOR_SPLIT_CHROMA_MUL_B] = 1.0f;
    cbPostFx_.data.data[PFX_PARAM_COLOR_SPLIT_SAMPLES]      = 5.0f;

    cbPostFx_.data.data[PFX_PARAM_COLOR_TINT_R] = 1.0f;
    cbPostFx_.data.data[PFX_PARAM_COLOR_TINT_G] = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_COLOR_TINT_B] = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_COLOR_TINT_INTENSITY] = 1.0f;

    cbPostFx_.data.data[PFX_PARAM_CRT_CURVATURE]             = 0.2f;
    cbPostFx_.data.data[PFX_PARAM_FILM_GRAIN_STRENGTH]       = 0.2f;
    cbPostFx_.data.data[PFX_PARAM_FROST_GLASS_BLUR_STRENGTH] = 5.0f;
    cbPostFx_.data.data[PFX_PARAM_HEAT_DISTORT_STRENGTH]     = 0.01f;
    cbPostFx_.data.data[PFX_PARAM_NEGATIVE_GLOW_STRENGTH]    = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_NEGATIVE_GLOW_THRESHOLD]   = 0.7f;

    cbPostFx_.data.data[PFX_PARAM_PIXELATION_PIXEL_SIZE]  = 4.0f;
    cbPostFx_.data.data[PFX_PARAM_RADIAL_BLUR_CX]         = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_RADIAL_BLUR_CY]         = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_RADIAL_BLUR_SAMPLES]    = 10.0f;
    cbPostFx_.data.data[PFX_PARAM_RADIAL_BLUR_STRENGTH]   = 0.02f;

    cbPostFx_.data.data[PFX_PARAM_SWIRL_DISTORT_CX]       = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_SWIRL_DISTORT_CY]       = 0.5f;
    cbPostFx_.data.data[PFX_PARAM_SWIRL_DISTORT_RADIUS]   = 1.0f;
    cbPostFx_.data.data[PFX_PARAM_SWIRL_DISTORT_ANGLE]    = 1.3f;

    cbPostFx_.data.data[PFX_PARAM_OLD_TV_DISTORT_STRENGTH] = 0.005f;
    cbPostFx_.data.data[PFX_PARAM_VIGNETTE_STRENGTH]       = 0.75f;

    cbPostFx_.data.data[PFX_PARAMS_GRAYSCALE_INTENSITY] = 0.0f;
    cbPostFx_.data.data[PFX_PARAM_FILM_GRAIN_STRENGTH] = 0.0f;

    cbPostFx_.data.data[PFX_RADIATION_STRENGTH] = 0.82f;
    cbPostFx_.data.data[PFX_RADIATION_EXPOSURE] = 1.11f;
    cbPostFx_.data.data[PFX_RADIATION_CONTRAST] = 1.05f;
    cbPostFx_.data.data[PFX_RADIATION_SATURATION] = 0.02f;
    cbPostFx_.data.data[PFX_RADIATION_FOG_AMOUNT] = 0.2f;
    cbPostFx_.data.data[PFX_RADIATION_GRAIN_STRENGTH] = 0.05f;
    cbPostFx_.data.data[PFX_RADIATION_COLOR_TINT_R] = 197.0f / 255.0f;
    cbPostFx_.data.data[PFX_RADIATION_COLOR_TINT_G] = 155.0f / 255.0f;
    cbPostFx_.data.data[PFX_RADIATION_COLOR_TINT_B] = 136.0f / 255.0f;
    cbPostFx_.data.data[PFX_RADIATION_GRAIN_SCALE] = 1.0f;
}

//---------------------------------------------------------
// Desc:   setup and create instances buffer
//---------------------------------------------------------
bool CRender::InitInstancesBuffers()
{
    UINT numElems = 0;
    UINT elemSize = 0;
    D3D11_BUFFER_DESC vbd;
    constexpr UINT MAX_ENTT_INSTANCES = 9000;

    //
    // setup an instance buffer for world matrices (entities rendering)
    //
    numElems = MAX_ENTT_INSTANCES;
    elemSize = sizeof(ConstBufType::InstancedWorld);

    vbd.ByteWidth           = elemSize * numElems;
    vbd.Usage               = D3D11_USAGE_DYNAMIC;
    vbd.BindFlags           = D3D11_BIND_VERTEX_BUFFER;
    vbd.CPUAccessFlags      = D3D11_CPU_ACCESS_WRITE;
    vbd.MiscFlags           = 0;
    vbd.StructureByteStride = 0;

    if (!instBufWorlds_.Init(GetDevice(), vbd, elemSize, numElems))
    {
        LogErr(LOG, "can't init an instance buffer (entts worlds)");
        return false;
    }

    //
    // setup an instance buffer for materials (entities rendering)
    //
    numElems = MAX_ENTT_INSTANCES;
    elemSize = sizeof(ConstBufType::InstancedMatColors);

    vbd.ByteWidth           = elemSize * numElems;
    vbd.Usage               = D3D11_USAGE_DYNAMIC;
    vbd.BindFlags           = D3D11_BIND_VERTEX_BUFFER;
    vbd.CPUAccessFlags      = D3D11_CPU_ACCESS_WRITE;
    vbd.MiscFlags           = 0;
    vbd.StructureByteStride = 0;

    if (!instBufMaterials_.Init(GetDevice(), vbd, elemSize, numElems))
    {
        LogErr(LOG, "can't init an instance buffer (entts materials)");
        return false;
    }

    //
    // setup an instance buffer for debug geometry
    //
    numElems = NUM_DBG_GEOM_INSTANCES;
    elemSize = sizeof(ConstBufType::InstancedDbgGeom);

    vbd.ByteWidth           = elemSize * numElems;
    vbd.Usage               = D3D11_USAGE_DYNAMIC;
    vbd.BindFlags           = D3D11_BIND_VERTEX_BUFFER;
    vbd.CPUAccessFlags      = D3D11_CPU_ACCESS_WRITE;
    vbd.MiscFlags           = 0;
    vbd.StructureByteStride = 0;

    if (!instBufDbgGeom_.Init(GetDevice(), vbd, elemSize, numElems))
    {
        LogErr(LOG, "can't init an instance buffer (debug geometry)");
        return false;
    }

    LogMsg(LOG, "instances buffers for entities are initialized!");
    return true;
}

//---------------------------------------------------------
// Desc:   setup and create sampler states
//---------------------------------------------------------
bool CRender::InitSamplers()
{
    bool               result = false;
    ID3D11Device*     pDevice = GetDevice();
    ID3D11DeviceContext* pCtx = GetContext();

    // sampler with anisotropic filtering
    // (it is recreated when we change anisotropy max level: MaxAnisotropy)
    D3D11_SAMPLER_DESC samAnisotropDesc = {};
    samAnisotropDesc.Filter         = D3D11_FILTER_ANISOTROPIC;
    samAnisotropDesc.AddressU       = D3D11_TEXTURE_ADDRESS_CLAMP;
    samAnisotropDesc.AddressV       = D3D11_TEXTURE_ADDRESS_CLAMP;
    samAnisotropDesc.AddressW       = D3D11_TEXTURE_ADDRESS_CLAMP;
    samAnisotropDesc.BorderColor[0] = 1.0f;
    samAnisotropDesc.BorderColor[1] = 0.0f;
    samAnisotropDesc.BorderColor[2] = 0.0f;
    samAnisotropDesc.BorderColor[3] = 1.0f;
    samAnisotropDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
    samAnisotropDesc.MinLOD         = 0.0f;
    samAnisotropDesc.MaxLOD         = D3D11_FLOAT32_MAX;
    samAnisotropDesc.MaxAnisotropy  = D3D11_REQ_MAXANISOTROPY;
    samAnisotropDesc.MipLODBias     = 0.0f;


    // a sampler is used for sampling a sky texture (it can be a cubemap)
    D3D11_SAMPLER_DESC skySamplerDesc = {};
    skySamplerDesc.Filter           = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    skySamplerDesc.AddressU         = D3D11_TEXTURE_ADDRESS_CLAMP;
    skySamplerDesc.AddressV         = D3D11_TEXTURE_ADDRESS_CLAMP;
    skySamplerDesc.AddressW         = D3D11_TEXTURE_ADDRESS_CLAMP;
    skySamplerDesc.BorderColor[0]   = 1.0f;
    skySamplerDesc.BorderColor[1]   = 0.0f;
    skySamplerDesc.BorderColor[2]   = 0.0f;
    skySamplerDesc.BorderColor[3]   = 1.0f;
    skySamplerDesc.ComparisonFunc   = D3D11_COMPARISON_ALWAYS;
    skySamplerDesc.MinLOD           = 0.0f;
    skySamplerDesc.MaxLOD           = D3D11_FLOAT32_MAX;
    skySamplerDesc.MaxAnisotropy    = 1;
    skySamplerDesc.MipLODBias       = 0.0f;


    D3D11_SAMPLER_DESC linearClampDesc = {};
    linearClampDesc.Filter          = D3D11_FILTER_MIN_MAG_MIP_LINEAR;  // Controls interpolation between texels
    linearClampDesc.AddressU        = D3D11_TEXTURE_ADDRESS_CLAMP;      // Controls what happens when UVs go outside [0,1]
    linearClampDesc.AddressV        = D3D11_TEXTURE_ADDRESS_CLAMP; 
    linearClampDesc.AddressW        = D3D11_TEXTURE_ADDRESS_CLAMP;
    linearClampDesc.BorderColor[0]  = 0.0f;
    linearClampDesc.BorderColor[1]  = 0.0f;
    linearClampDesc.BorderColor[2]  = 0.0f;
    linearClampDesc.BorderColor[3]  = 0.0f;
    linearClampDesc.ComparisonFunc  = D3D11_COMPARISON_NEVER;
    linearClampDesc.MinLOD          = 0.0f;                             // Restrict mip levels that can be used
    linearClampDesc.MaxLOD          = D3D11_FLOAT32_MAX;
    linearClampDesc.MaxAnisotropy   = 1;
    linearClampDesc.MipLODBias      = 0.0f;


    D3D11_SAMPLER_DESC linearWrapDesc = {};
    linearWrapDesc.Filter           = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    linearWrapDesc.AddressU         = D3D11_TEXTURE_ADDRESS_WRAP;
    linearWrapDesc.AddressV         = D3D11_TEXTURE_ADDRESS_WRAP;
    linearWrapDesc.AddressW         = D3D11_TEXTURE_ADDRESS_WRAP;
    linearWrapDesc.BorderColor[0]   = 1.0f;
    linearWrapDesc.BorderColor[1]   = 1.0f;
    linearWrapDesc.BorderColor[2]   = 1.0f;
    linearWrapDesc.BorderColor[3]   = 0.0f;
    linearWrapDesc.ComparisonFunc   = D3D11_COMPARISON_NEVER;
    linearWrapDesc.MinLOD           = 0.0f;
    linearWrapDesc.MaxLOD           = D3D11_FLOAT32_MAX;
    linearWrapDesc.MaxAnisotropy    = 1;
    linearWrapDesc.MipLODBias       = 0.0f;

    D3D11_SAMPLER_DESC samShadowDesc = {};
    samShadowDesc.Filter         = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
    samShadowDesc.AddressU       = D3D11_TEXTURE_ADDRESS_BORDER;
    samShadowDesc.AddressV       = D3D11_TEXTURE_ADDRESS_BORDER;
    samShadowDesc.AddressW       = D3D11_TEXTURE_ADDRESS_BORDER;
    samShadowDesc.BorderColor[0] = 0.0f;
    samShadowDesc.BorderColor[1] = 0.0f;
    samShadowDesc.BorderColor[2] = 0.0f;
    samShadowDesc.BorderColor[3] = 1.0f;
    samShadowDesc.ComparisonFunc = D3D11_COMPARISON_LESS;
    samShadowDesc.MinLOD         = 0.0f;
    samShadowDesc.MaxLOD         = 0.0f;
    samShadowDesc.MaxAnisotropy  = 1;
    samShadowDesc.MipLODBias     = 0.0f;
    
    //
    // init samplers
    //
    if (!samplerAnisotrop_.Init(pDevice))
    {
        LogErr(LOG, "can't init an anisotropic sampler state");
        return false;
    }

    if (!samplerSky_.Init(pDevice, &skySamplerDesc))
    {
        LogErr(LOG, "can't init a sky sampler state");
        return false;
    }

    if (!samplerLinearClamp_.Init(pDevice, &linearClampDesc))
    {
        LogErr(LOG, "can't init a linear clamp sampler");
        return false;
    }

    if (!samplerLinearWrap_.Init(pDevice, &linearWrapDesc))
    {
        LogErr(LOG, "can't init a linear wrap sampler");
        return false;
    }

    if (!samplerShadowMap_.Init(pDevice, &samShadowDesc))
    {
        LogErr(LOG, "can't init a sampler for shadow maps");
        return false;
    }

    //
    // bind samplers
    //

    // bind to vertex shader stage
    pCtx->VSSetSamplers(1, 1, samplerSky_.GetAddressOf());
    pCtx->VSSetSamplers(2, 1, samplerLinearClamp_.GetAddressOf());
    pCtx->VSSetSamplers(3, 1, samplerLinearWrap_.GetAddressOf());
    pCtx->VSSetSamplers(4, 1, samplerAnisotrop_.GetAddressOf());
    pCtx->VSSetSamplers(5, 1, samplerShadowMap_.GetAddressOf());


    // set basic sampler (is used as default for pixel shaders)
    pCtx->VSSetSamplers(0, 1, samplerAnisotrop_.GetAddressOf());
    pCtx->PSSetSamplers(0, 1, samplerAnisotrop_.GetAddressOf());

    // bind to pixel shader stage
    pCtx->PSSetSamplers(1, 1, samplerSky_.GetAddressOf());
    pCtx->PSSetSamplers(2, 1, samplerLinearClamp_.GetAddressOf());
    pCtx->PSSetSamplers(3, 1, samplerLinearWrap_.GetAddressOf());
    pCtx->PSSetSamplers(4, 1, samplerAnisotrop_.GetAddressOf());   // duplicate anisotropic at this slot
    pCtx->PSSetSamplers(5, 1, samplerShadowMap_.GetAddressOf());

    LogMsg(LOG, "all the sampler states are initialized");
    return true;
}

//---------------------------------------------------------
// Desc:   execute hot reload of shaders (runtime reinitialization)
//---------------------------------------------------------
bool CRender::ShadersHotReload()
{
    return pShaderMgr_->HotReload(GetDevice());
}

//---------------------------------------------------------
// Desc:  call it to print out a code of HRESULT
//---------------------------------------------------------
void CRender::PrintHRESULT(HRESULT hr)
{
    _com_error err(hr);
    char errMsg[512];

    memset(errMsg, 0, sizeof(errMsg));
    ConvToStr(err.ErrorMessage(), errMsg);

    LogErr(LOG, "HRESULT: 0x%08X - %s\n\n", hr, errMsg);
}


// =================================================================================
//                               updating methods
// =================================================================================

//---------------------------------------------------------
// Desc:  update all the render shit 
//---------------------------------------------------------
void CRender::Update()
{
    if (isChangedPostFxs_)
    {
        cbPostFx_.ApplyChanges(GetContext());
        isChangedPostFxs_ = false;
    }

    // reset the sprites render list before the next frame
    numSpritesToRender_ = 0;

    // clear rendering caches
    renderCacheDepthPass_.Clear();
    renderCacheColorPass_.Clear();
}

//---------------------------------------------------------
// Desc:  update const buffer for this frame
//---------------------------------------------------------
void CRender::UpdatePerFrame(const PerFrameData& data)
{
    try 
    {
        // transform NDC space [-1,+1]^2 to texture space [0,1]^2
        cbPerFrame_.data.toTexSpace = data.toTexSpace;

        // transform from world space into shadow map texture space
        cbPerFrame_.data.shadowTransform = data.shadowTransform;

        // update light sources data
        UpdateLights(
            data.dirLights,
            data.pointLights,
            data.spotLights,
            data.numDirLights,
            data.numPointLights,
            data.numSpotLights);

        // after all we apply updates
        cbPerFrame_.ApplyChanges(GetContext());
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
    }
    catch (...)
    {
        LogErr(LOG, "something went wrong during updating data for rendering");
    }
}

//---------------------------------------------------------
// Desc:  fill in the instanced buffer with world matrices
//---------------------------------------------------------
void CRender::UpdateInstanceBufWorlds(const DirectX::XMMATRIX* worlds, const vsize count)
{
    assert(worlds);
    assert(count > 0);

    HRESULT hr = S_OK;
    ConstBufType::InstancedWorld* data = nullptr;
    ID3D11DeviceContext* pCtx = GetContext();
    D3D11_MAPPED_SUBRESOURCE mappedData;


    // map the instanced buffer to write into it
    hr = pCtx->Map(instBufWorlds_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedData);
    if (FAILED(hr))
    {
        LogErr(LOG, "can't map the instanced buffer");
        return;
    }

    data = (ConstBufType::InstancedWorld*)mappedData.pData;

    // write data into the subresource
    for (int i = 0; i < count; ++i)
        data[i].world = worlds[i];

    // unmap the buffer
    pCtx->Unmap(instBufWorlds_.Get(), 0);
}

//---------------------------------------------------------
// Desc:  fill in the instanced buffer with material/color data
//---------------------------------------------------------
void CRender::UpdateInstanceBufMatColors(const MaterialColors* matColors, const vsize count)
{
    assert(matColors);
    assert(count > 0);

    HRESULT hr = S_OK;
    ConstBufType::InstancedMatColors* data = nullptr;
    ID3D11DeviceContext* pCtx = GetContext();
    D3D11_MAPPED_SUBRESOURCE mappedData;


    // map the instanced buffer to write into it
    hr = pCtx->Map(instBufMaterials_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedData);
    if (FAILED(hr))
    {
        LogErr(LOG, "can't map the instanced buffer");
        return;
    }

    data = (ConstBufType::InstancedMatColors*)mappedData.pData;

    // write data into the subresource
    for (int i = 0; i < count; ++i)
        data[i].matColors = matColors[i];

    // unmap the buffer
    pCtx->Unmap(instBufMaterials_.Get(), 0);
}

//---------------------------------------------------------
// Desc:  update the instance buffer with debug geometry instances data
//---------------------------------------------------------
void CRender::UpdateInstanceBufDbgGeom(const ConstBufType::InstancedDbgGeom* data,
                                       const vsize count)
{
    assert(data);
    assert(count > 0);
    assert(count <= instBufDbgGeom_.GetNumElems());

    D3D11_MAPPED_SUBRESOURCE mappedData;
    HRESULT hr = GetContext()->Map(instBufDbgGeom_.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedData);
    if (FAILED(hr))
    {
        LogErr(LOG, "can't map the instance buffer (dbg geom)");
        return;
    }

    memcpy(mappedData.pData, (const void*)data, sizeof(ConstBufType::InstancedDbgGeom) * count);

    GetContext()->Unmap(instBufDbgGeom_.Get(), 0);
}

//=================================================================================
//                                 SETTERS
//=================================================================================

//-----------------------------------------------------
// Desc:  resize swap chain and recreate all the related
//        stuff according to new resolution
//-----------------------------------------------------
bool CRender::ResizeSwapChain(HWND hwnd, const UINT width, const UINT height)
{
    // maybe we got an WM_SIZE event after CreateWindowEx and currently our
    // swap chain isn't created yet so just go out
    if (d3d_.pSwapChain_ == nullptr)
        return true;

    // flush all the render targets and viewports on the stack
    renderTargetsStack_.clear();
    viewportsStack_.clear();

    if (!d3d_.ResizeSwapChain(hwnd, width, height))
    {
        LogErr(LOG, "can't resize the swap chain");
        return false;
    }

    assert(d3d_.pSwapChainRTV_);
    assert(d3d_.pDepthStencilView_);

    // push and apply a new render target view, depth-stencil view and viewport
    PushRenderTargets(1, &d3d_.pSwapChainRTV_, d3d_.pDepthStencilView_);
    PushViewport(&d3d_.viewport_);

    return true;
}

//---------------------------------------------------------
// switch anti-aliasing: NONE, FXAA, 4xMSAA
//---------------------------------------------------------
void CRender::SetAntiAliasingType(const uint8 aaTypeCode)
{
    const AntiAliasingType aaType = (AntiAliasingType)aaTypeCode;

    if (aaType >= NUM_AA_TYPES)
    {
        LogErr(LOG, "can't set anti-aliasing type: wrong type (%d)", (int)aaTypeCode);
        return;
    }

    if (aaType == d3d_.GetAntiAliasingType())
        return;


    // flush all the render targets and viewports on the stack
    renderTargetsStack_.clear();
    viewportsStack_.clear();

    d3d_.SetAntiAliasingType(aaType);

    assert(d3d_.pSwapChainRTV_);
    assert(d3d_.pDepthStencilView_);

    // push and apply a new render target, depth-stencil view, and viewport
    PushRenderTargets(1, &d3d_.pSwapChainRTV_, d3d_.pDepthStencilView_);
    PushViewport(&d3d_.viewport_);
}

//---------------------------------------------------------
// bind render targets and depth-stencil view to the output-merger stage
//---------------------------------------------------------
void CRender::SetRenderTargets(
    const UINT numViews,
    ID3D11RenderTargetView* const* ppRTVs,
    ID3D11DepthStencilView* pDSV)
{
    GetContext()->OMSetRenderTargets(numViews, ppRTVs, pDSV);

    if (numViews == 1)
        pCurrRTV_ = ppRTVs[0];
    else if (numViews == 0)
        pCurrRTV_ = nullptr;
}

//---------------------------------------------------------
// setup current viewports
//---------------------------------------------------------
void CRender::SetViewports(UINT numViewports, const D3D11_VIEWPORT* pViewports)
{
    GetContext()->RSSetViewports(numViewports, pViewports);
}

//---------------------------------------------------------
// if we will do any postFX stuff we have to call this func before
// the color/lights pass to bind the proper render target view
//---------------------------------------------------------
void CRender::PushRenderTargetsForPostFX()
{
    Render::D3DClass& d3d = GetD3D();
    ID3D11RenderTargetView* pRTV = nullptr;

    // for MSAA we need to bind sufficient render target view (RTV)
    if (d3d.IsEnabled4xMSAA())
        pRTV = d3d.pMSAARTV_;

    // bind non-MSAA render target
    else
        pRTV = d3d.postFxsPassRTV_[0];

    assert(pRTV && "for post process: RTV tex == NULL");

    PushRenderTargets(1, &pRTV, d3d.pDepthStencilView_);
    ClearRenderTargets();
}

//---------------------------------------------------------
// Desc:  setup rendering states
// Args:  - rsId:   id of rasterizer state
//        - bsId:   id of blending state
//        - dssId:  id of depth-stencil state
//---------------------------------------------------------
void CRender::SetRenderStates(
    const RsID rsId,
    const BsID bsId,
    const DssID dssId)
{
    static RsID  prevRsId = 0;
    static BsID  prevBsId = 0;
    static DssID prevDssId = 0;

    // switch raster state (fill mode, cull mode, etc.) if need...
    if (prevRsId != rsId)
    {
        GetRenderStates().SetRs(rsId);
        prevRsId = rsId;
    }

    // switch blending state if need...
    if (prevBsId != bsId)
    {
        GetRenderStates().SetBs(bsId);
        prevBsId = bsId;
    }

    // switch depth-stencil state if need...
    if (prevDssId != dssId)
    {
        GetRenderStates().SetDss(dssId, 0);
        prevDssId = dssId;
    }
}

//---------------------------------------------------------
// Desc:  bind shader resource views to a texture slots in VERTEX shader
//---------------------------------------------------------
void CRender::SetTexturesVS(
    const UINT startSlot,
    const UINT numViews,
    ID3D11ShaderResourceView* const* ppSRVs)
{
    GetContext()->VSSetShaderResources(startSlot, numViews, ppSRVs);
}

//---------------------------------------------------------
// Desc:  bind shader resource views to a texture slots in PIXEl shader
//---------------------------------------------------------
void CRender::SetTexturesPS(
    const UINT startSlot,
    const UINT numViews,
    ID3D11ShaderResourceView* const* ppSRVs)
{
    GetContext()->PSSetShaderResources(startSlot, numViews, ppSRVs);
}

// =================================================================================
//                               rendering methods
// =================================================================================

void CRender::RenderInstances(
    ID3D11Buffer* pVB,
    ID3D11Buffer* pIB,
    const UINT vertexStride,
    const DXGI_FORMAT ibFormat,
    const UINT indexCount,
    const UINT numInstances,
    const UINT indexStart,
    const UINT vertexStart,
    const UINT startInstanceLocation)
{
    assert(pVB);
    assert(pIB);
    assert(instBufWorlds_.Get());
    assert(instBufMaterials_.Get());
    assert(vertexStride > 0);

    constexpr UINT numBuffers = 3;

    ID3D11Buffer* const vbs[numBuffers] = {
        pVB,
        instBufWorlds_.Get(),
        instBufMaterials_.Get(),
    };

    const UINT strides[numBuffers] = {
        vertexStride,
        sizeof(ConstBufType::InstancedWorld),
        sizeof(ConstBufType::InstancedMatColors)
    };

    const UINT offsets[numBuffers] = { 0, 0, 0 };

    ID3D11DeviceContext* pCtx = GetContext();
    pCtx->IASetVertexBuffers(0, numBuffers, vbs, strides, offsets);
    pCtx->IASetIndexBuffer(pIB, ibFormat, 0);

    pCtx->DrawIndexedInstanced(
        indexCount,
        numInstances,
        indexStart,
        vertexStart,
        startInstanceLocation);
}

//---------------------------------------------------------
// Desc:    render input instances batch onto the screen
// Args:    - instances:             batch of instances to render
//          - startInstanceLocation: from where we get instances data
//                                   (world matrices, materials) in the instances buf
//---------------------------------------------------------
void CRender::RenderInstances(
    const InstanceBatch& instances,
    const UINT startInstanceLocation)
{
    RenderInstances(
        instances.pVB,                          // vertex buffer
        instances.pIB,                          // index buffer
        instances.vertexStride,
       
        DXGI_FORMAT_R32_UINT,                     // index buffer DXGI format
        instances.subset.indexCount,
        instances.numInstances,
        instances.subset.indexStart,
        instances.subset.vertexStart,
        startInstanceLocation);
}

//---------------------------------------------------------
// Desc:  push a new sprite into the sprites render list
//---------------------------------------------------------
void CRender::PushSpriteToRender(const Render::Sprite2D& sprite)
{
    if (numSpritesToRender_ >= MAX_NUM_2D_SPRITES)
        return;

    // check a texture
    if (sprite.pSRV == nullptr)
        return;

    spritesRenderList_[numSpritesToRender_++] = sprite;
}

//---------------------------------------------------------
// Desc:  render 2D sprites onto the screen
//---------------------------------------------------------
void CRender::Render2dSprites()
{
    BindShaderByName("SpriteShader");
    ID3D11DeviceContext* pCtx = GetContext();

    for (int i = 0; i < numSpritesToRender_; ++i)
    {
        const Sprite2D& sprite = spritesRenderList_[i];

        // update params which we will use to generate a 2D sprite (in geometry shader)
        cbSprite_.data.translucency = sprite.translucency;
        cbSprite_.data.left         = sprite.left;
        cbSprite_.data.top          = sprite.top;
        cbSprite_.data.width        = sprite.width;
        cbSprite_.data.height       = sprite.height;
        cbSprite_.ApplyChanges(pCtx);

        SetTexturesPS(TEX_SLOT_DIFFUSE, 1, &sprite.pSRV);  // bind texture
        Draw(1, 0);                                        // render
    }
}

//---------------------------------------------------------
// Desc:   render 2D text onto the screen
//---------------------------------------------------------
void CRender::RenderFont(
    ID3D11Buffer* const* vb,        // vertex buffer with prepared vertices of text
    ID3D11Buffer* ib,               // index buffer
    const uint32 indexCount,
    const uint32 startIndexLocation,
    const uint32 baseVertexLocation,
    const UINT fontVertexStride)
{
    assert(vb);
    assert(ib);
    assert(indexCount > 0);
    assert(fontVertexStride > 0);

    BindShaderByName("FontShader");
    BindVB(vb, fontVertexStride, 0);
    BindIB(ib, DXGI_FORMAT_R32_UINT);
    DrawIndexed(indexCount, startIndexLocation, baseVertexLocation);
}

//---------------------------------------------------------
// Desc:  when we have multiple post process passes we have to flip btw
//        two render targets each time when render a pass;
//        for the final pass we do rendering into the swap chain't RTV
//---------------------------------------------------------
void CRender::RenderPostFxs()
{
    const ePostFx* pfxTypes = postFxsQueue_;
    const uint8    numPfxs  = numPostFxsInQueue_;
    const Render::D3DClass& d3d = GetD3D();

    if (numPfxs <= 0)
        return;

    if (numPfxs == 1)
    {
        // final pass we render directly into swap chain's RTV
        BindPostFxShader(pfxTypes[0]);

        // disable depth writing
        PushRenderTargets(1, &d3d.pSwapChainRTV_, nullptr);

        SetTexturesPS(TEX_SLOT_POST_FX_SRC, 1, &d3d.postFxsPassSRV_[0]);
        Draw(3, 0);

        // bind depth stencil back
        PopRenderTargets();
    }

    // we have multiple post FXs in queue
    else
    {
        // disable depth writing, set RTV for rendering
        PushRenderTargets(1, &d3d.postFxsPassRTV_[1], nullptr);

        // set SRV for sampling (this SRV has the original image of the scene)
        SetTexturesPS(TEX_SLOT_POST_FX_SRC, 1, &d3d.postFxsPassSRV_[0]);

        int i = 0;
        int lastDstIdx = 0;

        for (i = 0; i < numPfxs - 1; ++i)
        {
            // by this index we will get a source SRV for the last post process pass
            lastDstIdx = (i % 2 == 0);

            BindPostFxShader(pfxTypes[i]);
            Draw(3, 0);

            // flip render targets and shader resource views
            // (one target becomes a dst, and another becomes a src)
            const int nextTargetIdx = (i % 2 != 0);
            const int nextSrcIdx    = (i % 2 == 0);

            PushRenderTargets(1, &d3d.postFxsPassRTV_[nextTargetIdx], nullptr);
            SetTexturesPS(TEX_SLOT_POST_FX_SRC, 1, &d3d.postFxsPassSRV_[nextSrcIdx]);
        }

        // final pass we render directly into swap chain's RTV
        BindPostFxShader(pfxTypes[i]);
        PushRenderTargets(1, &d3d.pSwapChainRTV_, nullptr);
        SetTexturesPS(TEX_SLOT_POST_FX_SRC, 1, &d3d.postFxsPassSRV_[lastDstIdx]);
        Draw(3, 0);

        // pop all the render targets used for post fx rendering, so reset to initial state
        PopRenderTargets(numPfxs + 1);
    }
}

//---------------------------------------------------------
// Desc:  execute Fast Approximate Anti-Aliasing (FXAA)
//---------------------------------------------------------
void CRender::RenderFXAA()
{
    // reset raster state, blend state, depth-stencil state to default
    ResetRenderStates();

    Render::D3DClass& d3d = GetD3D();
    assert(d3d.pSwapChainRTV_ && "swap chain RTV is wrong");
    assert(d3d.postFxsPassSRV_[0] && "resolved SRV is wrong");

    // bind dst render target (+ unbind depth stencil view) and src shader resource view
    SetRenderTargets(1, &d3d.pSwapChainRTV_, nullptr);
    SetTexturesPS(TEX_SLOT_POST_FX_SRC, 1, &d3d.postFxsPassSRV_[0]);

    BindShaderByName("FXAA");
    Draw(3, 0);

    // bind depth stencil view back
    SetRenderTargets(1, &d3d.pSwapChainRTV_, d3d.pDepthStencilView_);
}

// =================================================================================
//                              effects control
// =================================================================================

//---------------------------------------------------------
// turn on/off the flashlight
//---------------------------------------------------------
void CRender::SwitchFlashLight(const bool state)
{
    cbRareChanged_.data.turnOnFlashLight = state;
    cbRareChanged_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// turn on/off alpha clipping
//---------------------------------------------------------
void CRender::SwitchAlphaClipping(const bool state)
{
    cbRareChanged_.data.alphaClipping = state;
    cbRareChanged_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:  set how many directional lights we used for lighting of the scene
//---------------------------------------------------------
void CRender::UpdateCbDirLightsCount(const uint numOfLights)
{
    constexpr uint maxNumDirLights = 3;

    if (numOfLights > maxNumDirLights)
    {
        LogErr(LOG, "wrong number (%d) of directed lights (must be in range [0, %d])", (int)numOfLights, (int)maxNumDirLights);
        return;
    }

    cbPerFrame_.data.numDirLights = numOfLights;
    cbPerFrame_.ApplyChanges(GetContext());
}

// =================================================================================
// Grass control
// =================================================================================

//---------------------------------------------------------
// Desc:   set a distance around camera where grass planes are in full size
//---------------------------------------------------------
bool CRender::SetGrassDistFullSize(const float dist)
{
    if ((dist < 0) || (dist > cbGrass_.data.distGrassVisible))
    {
        LogErr(LOG, "can't set distance for full sized grass (input dist == %.2f; must be <= %.2f)", dist, cbGrass_.data.distGrassVisible);
        return false;
    }

    cbGrass_.data.distGrassFullSize = dist;
    cbGrass_.ApplyChanges(GetContext());
    return true;
}

//---------------------------------------------------------
// Desc:   set a distance after which we don't see any grass
//---------------------------------------------------------
bool CRender::SetGrassDistVisible(const float dist)
{
    if ((dist < 0) || (dist < cbGrass_.data.distGrassFullSize))
    {
        LogErr(LOG, "can't set grass vis distance (input dist == %.2f; must be >= %.2f)", dist, cbGrass_.data.distGrassFullSize);
        return false;
    }

    cbGrass_.data.distGrassVisible = dist;
    cbGrass_.ApplyChanges(GetContext());
    return true;
}

//---------------------------------------------------------
// Desc:  setup a number of grass texture rows and columns on a texture atlas
//---------------------------------------------------------
void CRender::SetGrassTexRowsCols(const uint cols, const uint rows)
{
    if (rows == 0 || rows > 4 || cols == 0 || cols > 4)
    {
        LogErr(LOG, "invalid grass tex atlas params (rows: %u,  columns: %u)", rows, cols);
        return;
    }

    // prevent useless updating of the const buffer
    if ((uint)cbGrass_.data.numTexColumns == cols &&
        (uint)cbGrass_.data.numTexRows    == rows)
        return;

    cbGrass_.data.numTexColumns = (float)cols;
    cbGrass_.data.numTexRows    = (float)rows;
    cbGrass_.ApplyChanges(GetContext());
    return;
}

// =================================================================================
// Fog control
// =================================================================================

//---------------------------------------------------------
// Desc:   turn on/off the fog effect
//---------------------------------------------------------
void CRender::SetFogEnabled(const bool onOff)
{
    cbWeather_.data.fogEnabled = onOff;
    cbWeather_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:   setup where the for starts
//---------------------------------------------------------
void CRender::SetFogStart(const float startDist)
{
    cbWeather_.data.fogStart = (startDist > 0) ? startDist : 0.0f;
    cbWeather_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:   setup distance after start where objects will be fully fogged
//
//         you        fog_start      <-- fog_range -->      fully_fogged
//          *-------------*-------------------------------------*
// 
//---------------------------------------------------------
void CRender::SetFogRange(const float range)
{
    cbWeather_.data.fogRange = (range > 1) ? range : 1.0f;
    cbWeather_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:   setup RGB color for the fog
//---------------------------------------------------------
void CRender::SetFogColor(const DirectX::XMFLOAT3 color)
{
    cbWeather_.data.fogColor = color;
    cbWeather_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:  update const buffer;  setup a weather parameter with input value
//---------------------------------------------------------
void CRender::UpdateCbWeatherParam(const eWeatherParam param, const float val)
{
    switch (param)
    {
        case WEATHER_WIND_DIR_X:        cbWeather_.data.windDir.x = val;        break;
        case WEATHER_WIND_DIR_Y:        cbWeather_.data.windDir.y = val;        break;
        case WEATHER_WIND_DIR_Z:        cbWeather_.data.windDir.z = val;        break;
        case WEATHER_WIND_SPEED:        cbWeather_.data.windSpeed = val;        break;

        // swaying
        case WEATHER_WIND_STRENGTH:     cbWeather_.data.windStrength = val;     break;
        case WEATHER_WAVE_AMPLITUDE:    cbWeather_.data.waveAmplitude = val;    break;
        case WEATHER_TURBULENCE:        cbWeather_.data.turbulence = val;       break;
        case WEATHER_GUST_DECAY:        cbWeather_.data.gustDecay = val;        break;
        case WEATHER_GUST_POWER:        cbWeather_.data.gustPower = val;        break;
        case WEATHER_WAVE_FREQUENCY:    cbWeather_.data.waveFrequency = val;    break;
        case WEATHER_BEND_SCALE:        cbWeather_.data.bendScale = val;        break;
        case WEATHER_SWAY_DISTANCE:     cbWeather_.data.swayDistance = val;     break;

        default:
            LogErr(LOG, "unknown weather param: %d", (int)param);
    }

    cbWeather_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:  get a weather parameter value by input type
//---------------------------------------------------------
float CRender::GetWeatherParam(const eWeatherParam param) const
{
    switch (param)
    {
        case WEATHER_WIND_DIR_X:        return cbWeather_.data.windDir.x;
        case WEATHER_WIND_DIR_Y:        return cbWeather_.data.windDir.y;
        case WEATHER_WIND_DIR_Z:        return cbWeather_.data.windDir.z;
        case WEATHER_WIND_SPEED:        return cbWeather_.data.windSpeed;

        // swaying
        case WEATHER_WIND_STRENGTH:     return cbWeather_.data.windStrength;
        case WEATHER_WAVE_AMPLITUDE:    return cbWeather_.data.waveAmplitude;
        case WEATHER_TURBULENCE:        return cbWeather_.data.turbulence;
        case WEATHER_GUST_DECAY:        return cbWeather_.data.gustDecay;
        case WEATHER_GUST_POWER:        return cbWeather_.data.gustPower;
        case WEATHER_WAVE_FREQUENCY:    return cbWeather_.data.waveFrequency;
        case WEATHER_BEND_SCALE:        return cbWeather_.data.bendScale;
        case WEATHER_SWAY_DISTANCE:     return cbWeather_.data.swayDistance;

        default:
            LogErr(LOG, "unknown weather param: %d", (int)param);
    }

    return NAN;
}

//---------------------------------------------------------
// Desc:   setup a const buffer with another color for debug text
//---------------------------------------------------------
void CRender::SetDebugFontColor(const DirectX::XMFLOAT3& color)
{
    cbFont_.data.fontColor = color;
    cbFont_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
 // Desc:   setup the sky gradient from the horizon up to the apex
 // Args:   - colorCenter:   sky horizon color
 //         - colorApex:     sky top color
 //---------------------------------------------------------
void CRender::SetSkyGradient(const XMFLOAT3& colorCenter, const XMFLOAT3& colorApex)
{
    cbWeather_.data.skyColorCenter = colorCenter;
    cbWeather_.data.skyColorApex   = colorApex;
    cbWeather_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:   setup only the sky horizon color for the gradient
// Args:   - color:   sky horizon color
//---------------------------------------------------------
void CRender::SetSkyColorCenter(const XMFLOAT3& color)
{
    SetSkyGradient(color, cbWeather_.data.skyColorCenter);
}

//---------------------------------------------------------
// Desc:   setup only the sky apex(top) color for the gradient
// Args:   - color:   sky apex color
//---------------------------------------------------------
void CRender::SetSkyColorApex(const XMFLOAT3& color)
{
    SetSkyGradient(cbWeather_.data.skyColorApex, color);
}

//---------------------------------------------------------
// Desc:  update a const buffer which holds bone transformations for model skinning
//---------------------------------------------------------
void CRender::UpdateCbBoneTransforms(const cvector<DirectX::XMMATRIX>& boneTransforms)
{
    assert(boneTransforms.size() <= MAX_NUM_BONES_PER_CHARACTER);

    for (index i = 0; i < boneTransforms.size(); ++i)
        cbSkinned_.data.boneTransforms[i] = DirectX::XMMatrixTranspose(boneTransforms[i]);

    cbSkinned_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:  update a const buffer with new material's colors
//---------------------------------------------------------
void CRender::UpdateCbMaterialColors(
    const Vec4& ambient,
    const Vec4& diffuse,
    const Vec4& specular,
    const Vec4& reflect)
{
    cbMaterial_.data =
    {
        XMFLOAT4(&ambient.x),
        XMFLOAT4(&diffuse.x),
        XMFLOAT4(&specular.x),
        XMFLOAT4(&reflect.x)
    };

    cbMaterial_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:  update a const buffer with new terrain's material colors
//---------------------------------------------------------
void CRender::UpdateCbTerrainMaterial(
    const Vec4& ambient,
    const Vec4& diffuse,
    const Vec4& specular,
    const Vec4& reflect)
{
    cbTerrainMaterial_.data =
    {
        XMFLOAT4(&ambient.x),
        XMFLOAT4(&diffuse.x),
        XMFLOAT4(&specular.x),
        XMFLOAT4(&reflect.x)
    };

    cbTerrainMaterial_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:   load updated light sources data into const buffers
//---------------------------------------------------------
void CRender::UpdateLights(
    const DirLight* dirLights,
    const PointLight* pointLights,
    const SpotLight* spotLights,
    uint numDirLights,
    uint numPointLights,
    uint numSpotlights)
{
    //assert(dirLights);
    //assert(pointLights);
    //assert(spotLights);

    assert(numDirLights   <= MAX_NUM_DIRECTED_LIGHTS);
    assert(numPointLights <= MAX_NUM_POINT_LIGHTS);
    assert(numSpotlights  <= MAX_NUM_SPOT_LIGHTS);

    cbPerFrame_.data.numDirLights   = numDirLights;
    cbPerFrame_.data.numPointLights = numPointLights;
    cbPerFrame_.data.numSpotLights  = numSpotlights;

    // update light sources data
    for (uint i = 0; i < numDirLights; ++i)
        cbPerFrame_.data.dirLights[i] = dirLights[i];

    for (uint i = 0; i < numPointLights; ++i)
        cbPerFrame_.data.pointLights[i] = pointLights[i];

    for (uint i = 0; i < numSpotlights; ++i)
        cbPerFrame_.data.spotLights[i] = spotLights[i];
}

//---------------------------------------------------------
// setup view*proj matrix of main directed light (SUN):
// (to transform vertices into light space)
//---------------------------------------------------------
void CRender::UpdateCbSunViewProj(const DirectX::XMMATRIX& sunViewProj)
{
    cbPerFrame_.data.sunViewProj = sunViewProj;
    cbPerFrame_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:   update a const buffer with view*proj matrix
// NOTE:   the matrix must be already transposed
//---------------------------------------------------------
void CRender::UpdateCbViewProj(const DirectX::XMMATRIX& viewProj)
{
    cbCamera_.data.viewProj = viewProj;
    cbCamera_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:   update a const buffer with 2 matrices: world and viewProj
//---------------------------------------------------------
void CRender::UpdateCbWorldAndViewProj(
    const DirectX::XMMATRIX& world,
    const DirectX::XMMATRIX& viewProj)
{
    cbPerObject_.data.world = world;
    cbPerObject_.ApplyChanges(GetContext());

    cbCamera_.data.viewProj = viewProj;
    cbCamera_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:  update a const buffer with new world matrix
//---------------------------------------------------------
void CRender::UpdateCbWorld(const DirectX::XMMATRIX& world)
{
    cbPerObject_.data.world = world;
    cbPerObject_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:  update model*view*proj matrix for the material/model icon in the editor
//---------------------------------------------------------
void CRender::UpdateCbEditorIconMVP(const DirectX::XMMATRIX& MVP)
{
    cbPerFrame_.data.editorIconMVP = MVP;
    cbPerFrame_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:   update a const buffer with world_view_proj matrix (wvp)
//---------------------------------------------------------
void CRender::UpdateCbWorldViewProj(const DirectX::XMMATRIX& wvp)
{
    cbPerObject_.data.worldViewProj = wvp;
    cbPerObject_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:  update a const buffer with world inverse transposed matrix
//---------------------------------------------------------
void CRender::UpdateCbWorldInvTranspose(const DirectX::XMMATRIX& m)
{
    cbPerObject_.data.worldInvTranspose = m;
    cbPerObject_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:   update a const buffer with world*view*ortho matrix for 2D rendering
// NOTE:   the matrix must be already transposed
//---------------------------------------------------------
void CRender::UpdateCbWorldViewOrtho(const DirectX::XMMATRIX& WVO)
{
    cbRareChanged_.data.worldViewOrtho = WVO;
    cbRareChanged_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:  update a const buffer with new window's size
//---------------------------------------------------------
void CRender::UpdateCbWindowSize(const float wndWidth, const float wndHeight)
{
    // this func can be called before init of DirectX so just skip it
    if (GetContext() == nullptr)
        return;

    if (wndWidth <= 0 || wndHeight <= 0)
    {
        LogErr(LOG, "invalid wnd size (%d_x_%d)", (int)wndWidth, (int)wndHeight);
        return;
    }

    cbRareChanged_.data.windowWidth = wndWidth;
    cbRareChanged_.data.windowHeight = wndHeight;
    cbRareChanged_.data.texelSizeX = 1.0f / wndWidth;
    cbRareChanged_.data.texelSizeY = 1.0f / wndHeight;
    cbRareChanged_.ApplyChanges(GetContext());

    // also we have to update pfx const buffer since some pfx
    // shaders use the window dimensions
    isChangedPostFxs_ = true;
    cbPostFx_.data.data[PFX_PARAM_SCREEN_WIDTH] = wndWidth;
    cbPostFx_.data.data[PFX_PARAM_SCREEN_HEIGHT] = wndHeight;
    cbPostFx_.data.data[PFX_PARAM_TEXEL_SIZE_X] = 1.0f / wndWidth;
    cbPostFx_.data.data[PFX_PARAM_TEXEL_SIZE_Y] = 1.0f / wndHeight;
}

//---------------------------------------------------------
// Desc:  update a const buffer with new rendering debug type
//---------------------------------------------------------
void CRender::UpdateCbDebugType(const eRndDbgType type)
{
    if (type < 0 || type >= NUM_RENDER_DEBUG_TYPES)
    {
        LogErr(LOG, "invalid debug type: %d", (int)type);
        return;
    }

    cbRareChanged_.data.debugType = (int)type;
    cbRareChanged_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:   update a const buffer for vertex shader stage with time values 
//---------------------------------------------------------
void CRender::UpdateCbTime(const float deltaTime, const float gameTime)
{
    cbPerFrame_.data.deltaTime = deltaTime;
    cbPerFrame_.data.gameTime  += deltaTime;
    cbPerFrame_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:  update offset of the skybox relatively to the camera
//---------------------------------------------------------
void CRender::UpdateCbSkyboxOffset(float px, float py, float pz)
{
    cbRareChanged_.data.skyboxOffset = { px, py, pz };
    cbRareChanged_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:   update sky related params (sky gradient, sky clouds, etc.)
//---------------------------------------------------------
void CRender::UpdateCbSky(
    const float cloud1TranslationX,
    const float cloud1TranslationZ,
    const float cloud2TranslationX,
    const float cloud2TranslationZ,
    const float cloudBrightness)
{
    cbPerFrame_.data.cloud1TranslationX = cloud1TranslationX;
    cbPerFrame_.data.cloud1TranslationZ = cloud1TranslationZ;
    cbPerFrame_.data.cloud2TranslationX = cloud2TranslationX;
    cbPerFrame_.data.cloud2TranslationZ = cloud2TranslationZ;
    cbPerFrame_.data.cloudBrightness    = cloudBrightness;
    cbPerFrame_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:   update constant buffer with camera's params
//---------------------------------------------------------
void CRender::UpdateCbCamera(
    const DirectX::XMMATRIX& view,
    const DirectX::XMMATRIX& proj,
    const DirectX::XMMATRIX& invView,
    const DirectX::XMMATRIX& invProj,
    const DirectX::XMFLOAT3& cameraPos,
    const float nearZ,
    const float farZ)
{
    cbCamera_.data.view       = view;
    cbCamera_.data.proj       = proj;
    cbCamera_.data.invView    = invView;
    cbCamera_.data.invProj    = invProj;
    cbCamera_.data.cameraPosW = cameraPos;
    cbCamera_.data.nearPlane  = nearZ;
    cbCamera_.data.farPlane   = farZ;
    cbCamera_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:  update constant buffer ONLY with camera position
//        (all the rest values remains the same)
//---------------------------------------------------------
void CRender::UpdateCbCameraPos(const DirectX::XMFLOAT3& pos)
{
    cbCamera_.data.cameraPosW = pos;
    cbCamera_.ApplyChanges(GetContext());
}

//---------------------------------------------------------
// Desc:  get current camera position
//        (which is stored in the const buffer)
//---------------------------------------------------------
DirectX::XMFLOAT3 CRender::GetCameraPos() const
{
    return cbCamera_.data.cameraPosW;
}

//---------------------------------------------------------
// Desc:  update a post effect parameter by input type
// NOTE:  as input param we pass ePostFxParam casted to uint16
//---------------------------------------------------------
void CRender::SetPostFxParam(const uint16 fxParamIdx, const float value)
{
    const ePostFxParam paramType = (ePostFxParam)fxParamIdx;

    if (paramType >= NUM_POST_FX_PARAMS)
    {
        LogErr(LOG, "input pfx index (%d) is invalid", (int)fxParamIdx);
        return;
    }
    
    cbPostFx_.data.data[paramType] = value;
    isChangedPostFxs_ = true;
}

//---------------------------------------------------------
// Desc:  get a post effect parameter value by input param type
// NOTE:  as input param we pass ePostFxParam casted to uint16
//---------------------------------------------------------
float CRender::GetPostFxParam(const uint16 fxParamIdx)
{
    const ePostFxParam paramType = (ePostFxParam)fxParamIdx;

    if (paramType >= NUM_POST_FX_PARAMS)
    {
        LogErr(LOG, "input pfx index (%d) is invalid, so return 0.0f", (int)fxParamIdx);
        return 0.0f;
    }

    return cbPostFx_.data.data[paramType];
}

//---------------------------------------------------------
// Desc:  are we currently using the fog?
//---------------------------------------------------------
bool CRender::IsFogEnabled() const
{
    return cbWeather_.data.fogEnabled;
}

//---------------------------------------------------------
// Desc:  get fog parameters
//---------------------------------------------------------
void CRender::GetFogData(DirectX::XMFLOAT3& color, float& start, float& range, bool& enabled)
{
    // cbps - const buffer for pixel shader
    color   = cbWeather_.data.fogColor;
    start   = cbWeather_.data.fogStart;
    range   = cbWeather_.data.fogRange;
    enabled = cbWeather_.data.fogEnabled;
}

//---------------------------------------------------------
// Desc:  return a distance after which all the geometry
//        is completely fogged
//---------------------------------------------------------
float CRender::GetDistFogged(void) const
{
    return cbWeather_.data.fogStart + cbWeather_.data.fogRange;
}

//---------------------------------------------------------

const DirectX::XMFLOAT3& CRender::GetSkyCenterColor() const
{
    return cbWeather_.data.skyColorCenter;
}

//---------------------------------------------------------

const DirectX::XMFLOAT3& CRender::GetSkyApexColor() const
{
    return cbWeather_.data.skyColorApex;
}

//---------------------------------------------------------
// Desc:  check if there is such a shader by ID
//---------------------------------------------------------
bool CRender::IsShaderExist(const ShaderID id) const
{
    return pShaderMgr_->HasShaderById(id);
}

//---------------------------------------------------------
// return an arr of IDs of all the loaded shaders
//---------------------------------------------------------
const cvector<ShaderID>& CRender::GetArrShadersIds() const
{
    return pShaderMgr_->GetArrShadersIds();
}

//---------------------------------------------------------
// return an arr of names of all the loaded shaders
//---------------------------------------------------------
const cvector<ShaderName>& CRender::GetArrShadersNames() const
{
    return pShaderMgr_->GetArrShadersNames();
}

//---------------------------------------------------------
// Desc:  return shader id/name by input name/id
//---------------------------------------------------------
ShaderID CRender::GetShaderIdByName(const char* shaderName) const
{
    assert(!IsStrEmpty(shaderName));
    return pShaderMgr_->GetShaderIdByName(shaderName);
}

const char* CRender::GetShaderNameById(const ShaderID id) const
{
    return pShaderMgr_->GetShaderNameById(id);
}

//---------------------------------------------------------
// Desc:  bind a shader by input id
//---------------------------------------------------------
void CRender::BindShaderById(const ShaderID id)
{
    if (id == currShaderId_)
        return;

    Shader* pShader = pShaderMgr_->GetShaderById(id);
    assert(pShader);

    pShaderMgr_->BindShader(GetContext(), pShader);

    currShaderId_ = id;
    strcpy(currShaderName_, GetShaderNameById(id));
}

//---------------------------------------------------------
// Desc:  bind a shader by input name
//---------------------------------------------------------
void CRender::BindShaderByName(const char* shaderName)
{
    assert(!IsStrEmpty(shaderName));

    if (strcmp(currShaderName_, shaderName) == 0)
        return;

    Shader* pShader = pShaderMgr_->GetShaderByName(shaderName);
    assert(pShader);

    pShaderMgr_->BindShader(GetContext(), pShader);

    currShaderId_ = pShader->GetId();
    strcpy(currShaderName_, shaderName);
}

//---------------------------------------------------------
// Desc:  bind a shader by id for depth pre-pass (no pixel shader)
//---------------------------------------------------------
void CRender::BindShaderByIdDepthPrepass(const ShaderID id)
{
    if (id == currShaderId_)
        return;

    Shader* pShader = pShaderMgr_->GetShaderById(id);
    if (!pShader)
    {
        LogErr(LOG, "no shader by id: %d", (int)id);
        return;
    }

    pShaderMgr_->DepthPrePassBindShader(GetContext(), pShader);

    currShaderId_ = id;
}

//---------------------------------------------------------
// Desc:  bind a shader by name for depth pre-pass (no pixel shader)
//---------------------------------------------------------
void CRender::BindShaderByNameDepthPrepass(const char* shaderName)
{
    assert(!IsStrEmpty(shaderName));

    if (strcmp(currShaderName_, shaderName) == 0)
        return;

    Shader* pShader = pShaderMgr_->GetShaderByName(shaderName);
    if (!pShader)
    {
        LogErr(LOG, ERR_NO_RESOURCE_BY_NAME, shaderName);
        return;
    }

    pShaderMgr_->DepthPrePassBindShader(GetContext(), pShader);

    currShaderId_ = pShader->GetId();
    strcpy(currShaderName_, shaderName);
}

//---------------------------------------------------------
// Desc:  bind a shader according to the input post effect's type
//---------------------------------------------------------
void CRender::BindPostFxShader(const ePostFx fxType)
{
    switch (fxType)
    {
        case PFX_VISUALIZE_DEPTH:
            BindShaderByName("DepthResolveShader");
            GetContext()->Draw(3, 0);
            BindShaderByName("VisualizeDepthShader");
            break;

        case PFX_GRAYSCALE:
        case PFX_INVERT_COLORS:
        case PFX_BRIGHT_CONTRAST_ADJ:
        case PFX_SEPIA:
        case PFX_CHROMATIC_ABERRATION:
        case PFX_COLOR_TINT:
        case PFX_VIGNETTE_EFFECT:
        case PFX_BLOOM_BRIGHT_EXTRACT:
        case PFX_EDGE_DETECTION:
        case PFX_POSTERIZATION:
        case PFX_FILM_GRAIN:
        case PFX_CRT_SCANLINES:
        case PFX_PIXELATION:
        case PFX_COLOR_SHIFT:
        case PFX_NEGATIVE_GLOW:
        case PFX_THERMAL_VISION:
        case PFX_NIGHT_VISION:
        case PFX_HEAT_DISTORTION:
        case PFX_SHOCKWAVE_DISTORTION:
        case PFX_FROST_GLASS_BLUR:
        case PFX_OLD_TV_DISTORTION:
        case PFX_COLOR_SPLIT:
        case PFX_RADIAL_BLUR:
        case PFX_SWIRL_DISTORTION:
        case PFX_GLITCH:
        case PFX_DITHERING_ORDERED:
        case PFX_RADIATION:
        {
            const char* shaderName = g_PostFxShaderName[fxType];
            BindShaderByName(shaderName);
            break;
        }

        // gaussian blur we do in 2 passes
        case PFX_GAUSSIAN_BLUR:
        {
            const char* shaderName = g_PostFxShaderName[fxType];
            BindShaderByName(shaderName);
            break;
        }

        //-----------------------------------

        default:
            LogErr(LOG, "wrong post effect type (maybe you add a new postFx but forgot to add a new case here?): %d", (int)fxType);
            return;
    }
}

//---------------------------------------------------------
// Desc:   visualize values from the depth buffer (we do it after usual rendering)
//---------------------------------------------------------
void CRender::VisualizeDepthBuffer()
{
    // unbind depth before depth visualization
    PushRenderTargets(1, &d3d_.pSwapChainRTV_, nullptr);

    if (d3d_.IsEnabled4xMSAA())
    {
        ID3D11ShaderResourceView* pSRV_DepthMSAA = d3d_.GetDepthSRV();
        SetTexturesPS(TEX_SLOT_DEPTH_MSAA, 1, &pSRV_DepthMSAA);

        BindShaderByName("DepthResolveShader");
        Draw(3, 0);
    }
    else
    {
        // setup depth SRV
        ID3D11ShaderResourceView* pDepthSRV = d3d_.GetDepthSRV();
        SetTexturesPS(TEX_SLOT_DEPTH, 1, &pDepthSRV);

        BindShaderByName("VisualizeDepthShader");
        Draw(3, 0);
    }

    // after rendering we bind depth buffer again
    PopRenderTargets();
}


//==================================================================================
// RENDER PASSES STUFF
//==================================================================================
eRenderPass CRender::GetRenderPassTypeByName(const char* passName) const
{
    if (!passName || passName[0] == '\0')
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return NUM_RENDER_PASSES;
    }

    for (int i = 0; i < NUM_RENDER_PASSES; ++i)
    {
        if (strcmp(s_RenderPassNames[i], passName) == 0)
            return eRenderPass(i);
    }

    LogErr(LOG, "no render pass by name: %s", passName);
    return NUM_RENDER_PASSES;
}

//---------------------------------------------------------

const char* CRender::GetRenderPassNameByType(const eRenderPass pass) const
{
    if (pass < 0 || pass >= NUM_RENDER_PASSES)
    {
        LogErr(LOG, "no render pass by index: %d", (int)pass);
        return "invalid";
    }

    return s_RenderPassNames[pass];
}

//==================================================================================
// STACK: render targets, depth-stencil views, viewports
//==================================================================================

//-----------------------------------------------------
// get a current number of stack elements on the render targets stack
//-----------------------------------------------------
size CRender::GetNumRenderTargetsOnStack() const
{
    return renderTargetsStack_.size();
}

//-----------------------------------------------------
// at the beginning of the frame we want to make sure that
// we start with proper (default) render target
//-----------------------------------------------------
void CRender::AssertIsValidRTV()
{
    assert(pCurrRTV_ == d3d_.pSwapChainRTV_);
}

//-----------------------------------------------------
// Desc:  push render target views / depth-stencil view
//        onto the stack and apply them
// Args:  numViews - (can be 0) how many render targets we want to bind 
//        ppRTVs   - (can be NULL) array of render targets
//        pDSV     - (can be NULL) depth stencil view
//-----------------------------------------------------
void CRender::PushRenderTargets(
    const UINT numViews,
    ID3D11RenderTargetView* const* ppRTVs,
    ID3D11DepthStencilView* pDSV)
{
    // push render targets onto the stack
    renderTargetsStack_.push_back(RenderTargets());

    // init render targets onto stack
    RenderTargets& targets = renderTargetsStack_.back();
    memset(&targets, 0, sizeof(targets));

    targets.numViews = numViews;

    for (UINT i = 0; i < numViews; ++i)
        targets.rtvs[i] = ppRTVs[i];

    targets.dsv = pDSV;

    // bind these render targets to the render pipeline
    SetRenderTargets(targets.numViews, targets.rtvs, targets.dsv);
}

//-----------------------------------------------------
// pop render target views / depth-stencil view from the stack
// and apply the previous ones
//-----------------------------------------------------
void CRender::PopRenderTargets()
{
    if (renderTargetsStack_.size() <= 1)
        return;

    renderTargetsStack_.pop_back();
    RenderTargets& targets = renderTargetsStack_.back();
    SetRenderTargets(targets.numViews, targets.rtvs, targets.dsv);
}

//-----------------------------------------------------
// pop particular number of render target views / depth-stencil view
// from the stack and apply that ones which leaves on the top of the stack
//-----------------------------------------------------
void CRender::PopRenderTargets(const UINT popNumFromStack)
{
    if (renderTargetsStack_.size() <= 1)
        return;

    if (popNumFromStack == 0)
        return;

    for (UINT i = 0; i < popNumFromStack; ++i)
        renderTargetsStack_.pop_back();

    RenderTargets& targets = renderTargetsStack_.back();
    SetRenderTargets(targets.numViews, targets.rtvs, targets.dsv);
}

//-----------------------------------------------------
// clear RTVs which are on a top of the stack
//-----------------------------------------------------
void CRender::ClearRenderTargets()
{
    // get topmost targets on the stack
    RenderTargets& targets = renderTargetsStack_.back();
    ID3D11DeviceContext* pCtx = GetContext();
    const float clearColor[4] = { 0,0,0,1 };

    for (UINT i = 0; i < targets.numViews; ++i)
    {
        ID3D11RenderTargetView* pRTV = targets.rtvs[i];
        assert(pRTV);
        pCtx->ClearRenderTargetView(pRTV, clearColor);
    }
}

//-----------------------------------------------------
// clear DSV which are on a top of the stack
//-----------------------------------------------------
void CRender::ClearDepthStencilView(UINT clearFlags, float depth, uint8 stencil)
{
    ID3D11DepthStencilView* pDSV = renderTargetsStack_.back().dsv;
    assert(pDSV);

    GetContext()->ClearDepthStencilView(pDSV, clearFlags, depth, stencil);
}

//-----------------------------------------------------
// push a viewport on the stack and set an input viewport
//-----------------------------------------------------
void CRender::PushViewport(D3D11_VIEWPORT* pViewports)
{
    assert(pViewports);
    viewportsStack_.push_back(pViewports);
    SetViewports(1, pViewports);
}

//-----------------------------------------------------
// pop from the stack a viewport and set the previous one
//-----------------------------------------------------
void CRender::PopViewport()
{
    if (viewportsStack_.size() <= 1)
        return;

    viewportsStack_.pop_back();
    D3D11_VIEWPORT* pViewport = viewportsStack_.back();
    assert(pViewport);
    SetViewports(1, pViewport);
}


//==================================================================================
// POST EFFECTS CONTROL
//==================================================================================

//---------------------------------------------------------
// return a ptr to post fxs queue (it's just an array)
//---------------------------------------------------------
const ePostFx* CRender::GetPostFxsQueue() const
{
    return postFxsQueue_;
}

//---------------------------------------------------------
// how many post fxs are currently enabled?
//---------------------------------------------------------
uint8 CRender::GetNumUsedPostFxs() const
{
    return numPostFxsInQueue_;
}

//---------------------------------------------------------
// Desc:  is post fx by input type currently enabled?
//---------------------------------------------------------
bool CRender::IsPostFxEnabled(ePostFx type) const
{
    assert(type >= 0 && type < NUM_POST_EFFECTS);

    bool bEnabled = false;

    for (uint8 i = 0; i < numPostFxsInQueue_; ++i)
        bEnabled |= (postFxsQueue_[i] == type);

    return bEnabled;
}

//---------------------------------------------------------
// Desc:  push a new post fx at the end of post effects rendering queue
//---------------------------------------------------------
void CRender::PushPostFx(const ePostFx type)
{
    assert(type >= 0 && type < NUM_POST_EFFECTS);

    // check input args
    if (numPostFxsInQueue_ >= MAX_NUM_POST_EFFECTS)
    {
        LogErr(LOG, "post fxs queue overflow (max: %d)", MAX_NUM_POST_EFFECTS);
        return;
    }

    // push back this post fx
    postFxsQueue_[numPostFxsInQueue_] = type;
    numPostFxsInQueue_++;
}

//---------------------------------------------------------
// Desc:  remove post fx of particular type from the post-effect queue
//---------------------------------------------------------
void CRender::RemovePostFx(const ePostFx type)
{
    assert(type >= 0 && type < NUM_POST_EFFECTS);

    for (uint8 i = 0; i < numPostFxsInQueue_; ++i)
    {
        if (postFxsQueue_[i] == type)
            RemovePostFx(i);
    }
}

//---------------------------------------------------------
// Desc:  remove post fx by input order number from the post-effects queue
//---------------------------------------------------------
void CRender::RemovePostFx(const uint8 orderNum)
{
    if (orderNum >= numPostFxsInQueue_)
    {
        LogErr(LOG, "wrong order num (%d)", (int)orderNum);
        return;
    }

    // shirt left
    for (int i = (int)orderNum; i < numPostFxsInQueue_; ++i)
        postFxsQueue_[i] = postFxsQueue_[i + 1];

    // decrease the counter
    numPostFxsInQueue_--;     
}

}; // namespace
