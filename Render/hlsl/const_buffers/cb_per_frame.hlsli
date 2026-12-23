//==================================================================================
// const buffer for pixel shaders: container for params changed each frame
//==================================================================================
#ifndef CB_PER_FRAME_HLSLI
#define CB_PER_FRAME_HLSLI

#include "types/light_types.hlsli"


cbuffer cbPerFrame  : register(b5)
{
    // transform NDC space [-1,+1]^2 to texture space [0,1]^2
    matrix gToTexSpace;

     // transform from world space into shadow map texture space
    matrix gShadowTransform;

    // transform to main light (sun) space
    matrix gSunViewProj;

    // world*view*proj matrix for rendering of material/model icons in editor
    matrix gEditorIconMVP;
    
    // light sources data
    DirectionalLight  gDirLights[3];
    PointLight        gPointLights[20];
    SpotLight         gSpotLights[20];
    
    int               gCurrNumDirLights;
    int               gCurrNumPointLights;
    int               gCurrNumSpotLights;

    // time
    float gDeltaTime;
    float gTime;

    // clouds params
    float gCloud1TranslationX;
    float gCloud1TranslationZ;
    float gCloud2TranslationX;
    float gCloud2TranslationZ;
    float gCloudBrightness;
};

#endif
