//==================================================================================
// Filename:  fooliageVS.hlsl
// Desc:      pixel shader for foliage rendering
//==================================================================================
#include "const_buffers/cb_per_frame.hlsli"
#include "const_buffers/cb_rare_changed.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_weather.hlsli"

#include "helpers/light.hlsli"
#include "helpers/noise_rand.hlsli"
#include "helpers/color.hlsli"


//---------------------------
// GLOBALS
//---------------------------
Texture2D               gShadowMap          : register(t7);
Texture2D               gTextures[22]       : register(t100);
SamplerState            gBasicSampler       : register(s0);
SamplerComparisonState  gSamShadow          : register(s5);

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_IN
{
    float4x4 material           : MATERIAL;
    float4   posH               : SV_POSITION;  // homogeneous position
    float3   posW               : POSITION;     // position in world
    float2   tex                : TEXCOORD0;
	float4   projTex            : TEXCOORD1;    // coordinate onto shadow map
    float3   origToPosL         : NORMAL0;      // vec from origin to local pos
    float3   normalW            : NORMAL1;      // normal in world
    float4   tangentW           : TANGENT;      // tangent in world
    float3   fogColor           : COLOR;
	uint     SampleId 	        : SV_SampleIndex;
    bool     isFrontFace        : SV_IsFrontFace;
};

//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_IN pin) : SV_Target
{
    const float4 diffTex = gTextures[1].Sample(gBasicSampler, pin.tex);
    
	// alpha test
    clip(diffTex.a - 0.1f);

    
	bool bHasDistToEye = false;
	float distToEye = 0;
	
	// ---------------  DISSOLVE BLENDING  --------------------
	
    // a vector in the world space from vertex to eye pos
    float3 toEyeW = gCamPosW - pin.posW;

    // compute the distance to the eye from this surface point
    float sqrDistToEye = dot(toEyeW, toEyeW);
	
	// distance where model fades in and fades out
	const float2 fadeRange = float2(50.0, 65.0);
	
	// completely discarded if our of range
	if (sqrDistToEye > (fadeRange.y*fadeRange.y))
		discard;
	
	// if we are in "switch" range from model to its LOD (or billboard)
	// so generate a noise for smooth transition
	if (sqrDistToEye > (fadeRange.x*fadeRange.x))
	{
        float2 wndSize = float2(gWindowWidth, gWindowHeight);
		
		 // fragment_coord / screen_size + sample_id * factor
        const float f = rand(pin.posH.xy * rcp(wndSize) + pin.SampleId * 37.45128);
		
		distToEye = length(toEyeW);
		
		if (f > 1.0-(distToEye-fadeRange.x)*rcp(fadeRange.y-fadeRange.x))
			discard;
		
		bHasDistToEye = true;
	}
	
	if (!bHasDistToEye)
		distToEye = length(toEyeW);
	
	// normalize a vector from vertex to eye position
    toEyeW *= rcp(distToEye);
	
    const float3 normalMap = gTextures[6].Sample(gBasicSampler, pin.tex).rgb;
	const float  specPower = RGBtoBW(diffTex.rgb);

	
    // --------------------  NORMAL  --------------------

    // normalize the normal vector after interpolation
    float3 normalL = normalize(pin.origToPosL);
	
	// for foliage, tree branches, bushes: fix normals (when cull:none)
	float3 normalW = normalize(pin.normalW);
	
	if (pin.isFrontFace)
		normalW = -normalW;

	float3 normalWL = normalize(normalL + normalW);
	
    // compute the bumped normal in the world space
    const float3 normal = NormalSampleToWorldSpace(normalMap, normalWL, pin.tangentW);

	
    // --------------------  LIGHT   --------------------
	
	// only the first light (sun) casts a shadow
    float shadow = CalcShadowFactor(gSamShadow, gShadowMap, pin.projTex);


    // start with a sum of zero
    float4 ambient = 0;
    float4 diffuse = 0;
    float4 spec    = 0;

    // sum the light contribution from each light source (ambient, diffuse, specular)
    float4 A, D, S;
    int i = 0;

    Material material = (Material)pin.material;

    // sum the light contribution from each directional light source
    for (i = 0; i < gCurrNumDirLights; ++i)
    {
        ComputeDirectionalLight(
            (Material)pin.material,
            gDirLights[i],
            normal,
            toEyeW,
            specPower,
            A, D, S);

        ambient += A;
        diffuse += (D * shadow);
        spec    += (S * shadow);
    }
	
	
	// sum the light contribution from each point light source
    for (i = 0; i < gCurrNumPointLights; ++i)
    {
        ComputePointLight(
            (Material)pin.material,
            gPointLights[i],
            pin.posW,
            normal,
            toEyeW,
            specPower,
            A, D, S);

        ambient += A;
        diffuse += D;
        spec += S;
    }


    // compute light from the flashlight
    if (gTurnOnFlashLight)
    {
        ComputeSpotLight(
            (Material)pin.material,
            gSpotLights[0],
            pin.posW,
            normal,
            toEyeW,
            specPower,
            A, D, S);

        ambient += A;
        diffuse += D;
        spec += S;
    }


    // sum the light contribution from each spot light source
    for (i = 1; i < gCurrNumSpotLights; ++i)
    {
        ComputeSpotLight(
            (Material)pin.material,
            gSpotLights[i],
            pin.posW,
            normal, 
            toEyeW,
            specPower,
            A, D, S);

        ambient += A;
        diffuse += D;
        spec += S;
    }
	
	// modulate with late add
    float4 litColor = diffTex * saturate(ambient + diffuse) + spec;
	
	
	// ---------------------  FOG  ----------------------

    if (gFogEnabled)
    {
        float fogLerp = saturate((distToEye - gFogStart) * rcp(gFogRange));

        // blend the fog color and the lit color
        litColor = lerp(litColor, float4(pin.fogColor, 1.0), fogLerp);
    }
	
   return litColor;
}
