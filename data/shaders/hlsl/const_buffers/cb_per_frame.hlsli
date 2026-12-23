//==================================================================================
// const buffer for pixel shaders: container for params changed each frame
//==================================================================================
#include "helpers/light.hlsli"

cbuffer cbPerFrame  : register(b5)
{
    // light sources data
    DirectionalLight  gDirLights[3];
    PointLight        gPointLights[10];
    SpotLight         gSpotLights[10];
    
    int               gCurrNumDirLights;
    int               gCurrNumPointLights;
    int               gCurrNumSpotLights;

    // time
    float gDeltaTime;
    float gGameTime;

    // clouds params
    float gCloud1TranslationX;
    float gCloud1TranslationZ;
    float gCloud2TranslationX;
    float gCloud2TranslationZ;
    float gCloudBrightness;
};
