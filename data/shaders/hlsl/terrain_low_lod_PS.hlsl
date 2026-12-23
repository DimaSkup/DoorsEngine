//==================================================================================
// Desc:  a pixel shader for terrain rendering of patches which are completely fogged
//==================================================================================
#include "const_buffers/cb_per_frame.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_weather.hlsli"
#include "const_buffers/cb_terrain_material.hlsli"

#include "helpers/color.hlsli"
#include "helpers/light.hlsli"


//---------------------------
// GLOBALS
//---------------------------
Texture2D    gTextures[22]  : register(t100);
SamplerState gSamLinearWrap : register(s3);

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_IN
{
    float4   posH       : SV_POSITION;  // homogeneous position
    float3   posW       : POSITION;     // position in world
    float    texU       : TEXCOORD0;
    float3   normalW    : NORMAL;       // normal in world
    float    texV       : TEXCOORD1;
	float4   splatMap   : COLOR0;
	float4   fogColor   : COLOR1;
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

    const float2 uv = float2(pin.texU, pin.texV);

          float4 diffMap1 = gTextures[1].Sample(gSamLinearWrap, uv*128);
    const float4 diffMap2 = gTextures[2].Sample(gSamLinearWrap, uv * scaleMap2);
    const float4 diffMap3 = gTextures[3].Sample(gSamLinearWrap, uv * scaleMap3);
    const float4 diffMap4 = gTextures[4].Sample(gSamLinearWrap, uv * scaleMap4);      

    // blend diffuse maps 
    const float4 pixelDiff1 = lerp(diffMap1,   diffMap2, pin.splatMap.r);
    const float4 pixelDiff2 = lerp(pixelDiff1, diffMap3, pin.splatMap.g);
    const float4 diffMap    = lerp(pixelDiff2, diffMap4, pin.splatMap.b);

    // --------------------  LIGHTING  --------------------

	// sum the light contribution from the SUN (ambient, diffuse)
    float4 ambient = 0;
    float4 diffuse = 0;

	CalcDirLightAmbDiff(
		gMatAmbient,
		gMatDiffuse,
		gDirLights[0],
		normalize(pin.normalW),
		ambient,
		diffuse);

    // modulate with late add
    float4 color = diffMap * (ambient + diffuse);

    // more contrast
    color = pow(abs(color), 1.2);

    color = saturate(color * 1.2);

	
    // ---------------------  FOG  ----------------------
    if (gFogEnabled)
    {
		 // compute the distance to the eye from this surface point
		const float distToEye = length(gCamPosW - pin.posW);
		
		// compute linear interpolation of the fog
		const float fogLerp = saturate((distToEye - gFogStart) / gFogRange);
		
        // blend using lerp the fog color and the final color
        return lerp(color, pin.fogColor, fogLerp);
    }

    return saturate(color);
}
