//==================================================================================
// Desc:  a pixel shader for 2D sprites rendering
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
    float4 posH         : SV_POSITION;
    float2 tex          : TEXCOORD;
    float  translucency : TRANSLUCENCY;
};

//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_INPUT pin) : SV_TARGET
{
    float4 texColor = gTextures[1].Sample(gSamLinearWrap, pin.tex);

    return saturate(float4(texColor.rgb, texColor.a * pin.translucency * 2.0));
}
