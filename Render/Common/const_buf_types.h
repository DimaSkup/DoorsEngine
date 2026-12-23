// ================================================================================================
// Filename:      ConstBufferTypes.h
// Description:   contains declarations of constant buffer types for shaders;
// 
// Created:       28.11.24
// ================================================================================================
#pragma once
#include "material_light_types.h"
#include <types.h>
#include <DirectXMath.h>

namespace Render
{

namespace ConstBufType
{

    // ----------------------------------------------------
    // STRUCTURES
    // ----------------------------------------------------
    struct InstancedWorld
    {
        DirectX::XMMATRIX world;
    };

    struct InstancedMatColors
    {
        MaterialColors matColors;
    };

    // is used for different types of debug geometry: AABB, OBB, SPHERES
    struct InstancedDbgGeom
    {
        DirectX::XMFLOAT3 minPoint;
        DirectX::XMFLOAT3 maxPoint;
        DirectX::XMFLOAT3 rotation;
        uint32 color;
    };

    // ----------------------------------------------------

    __declspec(align(16)) struct InstancedDataBillboards
    {
        MaterialColors    matColors;
        DirectX::XMFLOAT3 posW;        // billboard position in world
        DirectX::XMFLOAT2 size;        // billboard size
    };

    // ----------------------------------------------------

    struct CbPerObject
    {
        // a structur for const buffer which is updated per each object

        DirectX::XMMATRIX world             = DirectX::XMMatrixIdentity();
        DirectX::XMMATRIX worldViewProj     = DirectX::XMMatrixIdentity();
        DirectX::XMMATRIX worldInvTranspose = DirectX::XMMatrixIdentity();
    };

    //----------------------------------------------------
    // a structure for const buffer which is updated per each frame
    //----------------------------------------------------
    struct CbPerFrame
    {
        // transform NDC space [-1,+1]^2 to texture space [0,1]^2
        DirectX::XMMATRIX toTexSpace;

        // transform from world space into shadow map texture space
        DirectX::XMMATRIX shadowTransform;

        // transform to main light (sun) space
        DirectX::XMMATRIX sunViewProj;

        // world*view*proj matrix for rendering of material/model icons in editor
        DirectX::XMMATRIX editorIconMVP;

        DirLight        dirLights[MAX_NUM_DIRECTED_LIGHTS];
        PointLight      pointLights[MAX_NUM_POINT_LIGHTS];
        SpotLight       spotLights[MAX_NUM_SPOT_LIGHTS];

        int             numDirLights = 1;       // current number of directed lights 
        int             numPointLights = 0;     // current number of point lights
        int             numSpotLights = 0;      // current number of spotlights

        float deltaTime = 0;
        float gameTime = 0;

        float cloud1TranslationX = 0;
        float cloud1TranslationZ = 0;
        float cloud2TranslationX = 0;
        float cloud2TranslationZ = 0;
        float cloudBrightness = 1;
    };

    // ----------------------------------------------------

    struct CbRareChanged
    {
        // a structure for pixel shader data which is rarely changed

        DirectX::XMMATRIX worldViewOrtho = DirectX::XMMatrixIdentity();

        DirectX::XMFLOAT3 skyboxOffset;    // offset relatively to the camera

        float  windowWidth;
        float  windowHeight;
        float  texelSizeX;
        float  texelSizeY;

        int    debugType;               // (int type in shader) by default render as usual
        int    turnOnFlashLight;        // turn on/off the flashlight
        int    alphaClipping;           // do we use alpha clipping?
    };

    // ----------------------------------------------------

    struct CbGrass
    {
        // range from camera where grass is full sized
        float distGrassFullSize = 0;    

        // grass visibility range
        float distGrassVisible = 40;    

        // how many texture columns/rows we have on a grass atlas
        float numTexColumns = 1;        
        float numTexRows    = 1;        
    };

    // ----------------------------------------------------

    // container for different weather params (is used in different shader stages: VS, GS)
    struct CbWeather
    {
        DirectX::XMFLOAT3 windDir   = { 0.707f, 0.0f, 0.707f };  // normalized direction of wind
        float windSpeed             = 1.0f;
        float waveAmplitude         = 0.3f;     // control how far blades bend
        float windStrength          = 2.0f;     // control how far blades bend
        float turbulence            = 0.5f;     // adds jitter / small ripples (noise)
        float gustDecay             = 0.5f;
        float gustPower             = 0.1f;      
        float waveFrequency         = 0.5f;     // controls wavelength; higher = faster small waves
        float bendScale             = 0.5f;
        float swayDistance          = 30.0f;    // from us (camera) and to this distance the swaying is linearly goes down
                                                // after this distance we see no swaying

        DirectX::XMFLOAT3  fogColor = { 0.5f, 0.5f, 0.5f };
        float              fogStart = 15.0f;                    // how far from camera the fog starts?

        DirectX::XMFLOAT3  skyColorCenter = { 1,1,1 };          // near horizon
        float              fogRange = 250.0f;                   // how far from camera the object is fully fogged?

        DirectX::XMFLOAT3  skyColorApex = { 1,1,1 };            // top color

      
        int                fogEnabled = true;                   // turn on/off the fog effect     
    };

    // ----------------------------------------------------

    // container for bone transformation matrices which are used for model skinning (animation)
    struct CbSkinned
    {
        DirectX::XMMATRIX boneTransforms[MAX_NUM_BONES_PER_CHARACTER];
    };

    // ----------------------------------------------------

    // 2D sprite
    struct CbSprite
    {
        float translucency  = 1.0f;
        float left          = 0;
        float top           = 0;
        float width         = 100;
        float height        = 100;
    };

    // ----------------------------------------------------

    struct CbCamera
    {
        DirectX::XMMATRIX view;
        DirectX::XMMATRIX proj;
        DirectX::XMMATRIX invView;
        DirectX::XMMATRIX invProj;
        DirectX::XMMATRIX viewProj;

        DirectX::XMFLOAT3 cameraPosW = { 0,0,0 };
        float nearPlane = 0.01f;
        float farPlane  = 100.0f;
    };

    // ----------------------------------------------------

    struct CbMaterialData
    {
        // material data for the pixel shader
        DirectX::XMFLOAT4 ambient;
        DirectX::XMFLOAT4 diffuse;
        DirectX::XMFLOAT4 specular;
        DirectX::XMFLOAT4 reflect;
    };

    // ----------------------------------------------------

    struct CbFont
    {
        DirectX::XMFLOAT3 fontColor = {1,0,0};
        float padding = 0.0f;
    };

    // ----------------------------------------------------

    struct CbPostFx
    {
        float data[256];       // for meaning of each index look at enum ePostFxParam
    };
};


} // namespace
