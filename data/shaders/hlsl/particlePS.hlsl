//==================================================================================
// Desc:  a pixel shader for particles rendering
//==================================================================================


//---------------------------
// GLOBALS
//---------------------------
Texture2D    gTextures[22]  : register(t100);
SamplerState gSamLinearWrap : register(s3);

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_INPUT
{
	float4 posH        : SV_POSITION;
	
	float4 posW        : TEXCOORD0;   // xyz = posW
	float4 color       : TEXCOORD1;   // rgb = color, a = translucency
	float4 tex         : TEXCOORD2;   // xy = tex
};

//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_INPUT pin) : SV_TARGET
{
    const float4 tex = gTextures[1].Sample(gSamLinearWrap, pin.tex.xy);
	
    return float4(tex.rgb * pin.color.rgb, tex.a * pin.color.a);
}
