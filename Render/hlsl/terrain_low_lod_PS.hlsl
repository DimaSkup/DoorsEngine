//========================================================================
// Desc:  a pixel shader for terrain geometry with lowest detalization
//========================================================================
#include "const_buffers/cb_weather.hlsli"


//---------------------------
// GLOBALS
//---------------------------
Texture2D    gTextures[22]    : register(t100);
SamplerState gSamLinearWrap   : register(s3);

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_IN
{
    float4 posH     : SV_POSITION;  // homogeneous position
    float3 posW     : POSITION;
    float2 tex      : TEXCOORD;
    float4 splatMap : COLOR0;
    float4 fog      : COLOR1;       // xyz = fog_color, w = fog_lerp_factor
    float4 light    : COLOR2;       // light intensity for this vertex
};

//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_IN pin) : SV_Target
{
    // -------------  SAMPLE TEXTURES  ------------------

    // how many times we scale the detail map
    const float scaleDetailMap  = 256.0;
    const float scaleMap2       = 128.0;
    const float scaleMap3       = 128.0;
    const float scaleMap4       = 256.0;

    const float2 uv = pin.tex;

          float4 diffMap1 = gTextures[1].Sample(gSamLinearWrap, uv*128);
    const float4 diffMap2 = gTextures[2].Sample(gSamLinearWrap, uv * scaleMap2);
    const float4 diffMap3 = gTextures[3].Sample(gSamLinearWrap, uv * scaleMap3);
    const float4 diffMap4 = gTextures[4].Sample(gSamLinearWrap, uv * scaleMap4);      

    // blend diffuse maps 
    const float4 pixelDiff1 = lerp(diffMap1,   diffMap2, pin.splatMap.r);
    const float4 pixelDiff2 = lerp(pixelDiff1, diffMap3, pin.splatMap.g);
    const float4 diffMap    = lerp(pixelDiff2, diffMap4, pin.splatMap.b);

    
    // --------------------  LIGHTING  --------------------

    // modulate with late add
    float4 color = diffMap * pin.light;
 
    // more contrast
    color = pow(abs(color), 1.2);

    // adjust brightness
    color = saturate(color * 1.2);

    
    // ---------------------  FOG  ----------------------
    if (gFogEnabled)
    {
        // blend using lerp the fog color and the final color
        color = lerp(color, float4(pin.fog.xyz, 1.0), pin.fog.w);
    }

    return saturate(color);
}
