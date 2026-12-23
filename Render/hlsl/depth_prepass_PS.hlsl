//=============================================================================
// pixel shader for depth pre-pass or creation of shadow maps
//=============================================================================

//---------------------------
// GLOBALS
//---------------------------
Texture2D    gDiffuseMap : register(t101);
SamplerState gSamLinear  : register(s3);

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_IN
{
    float4 posH : SV_POSITION;
    float2 tex  : TEXCOORD;
};

//---------------------------
// PIXEL SHADER:
// this is only used for alpha cut out geometry, so that depth values
// or shadows show up correctly. Geometry that does not need to sample a
// texture can use a NULL pixel shader for depth pass
//---------------------------
void PS(PS_IN pin)
{
    float4 diffuse = gDiffuseMap.Sample(gSamLinear, pin.tex);
    
    // don't write transparent pixels to the depth/shadow map
    clip(diffuse.a - 0.15);
}
