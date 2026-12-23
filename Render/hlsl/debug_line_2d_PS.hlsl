// =================================================================================
// Filename:  debug_line_2d_PS.hlsl
// Desc:      a pixel shader for rendering 2d lines
// =================================================================================
#define div_255(x) ((x) * 0.003921f)

//---------------------------
// TYPEDEFS
//---------------------------
struct PS_INPUT
{
    float4 posH      : SV_POSITION;
    uint   color     : COLOR;
    float  dist      : TEXCOORD0;
    float  dotLength : TEXCOORD1;
    float  gapLength : TEXCOORD2;
};

//---------------------------
// PIXEL SHADER
//---------------------------
float4 PS(PS_INPUT pin) : SV_TARGET
{
    const float period = pin.dotLength + pin.gapLength;

    if (fmod(pin.dist, period) > pin.dotLength)
        discard;

    // unpack the color
    const float r = div_255((pin.color >> 24) & 0xFF);
    const float g = div_255((pin.color >> 16) & 0xFF);
    const float b = div_255((pin.color >> 8)  & 0xFF);
    
    return float4(r, g, b, 1.0f);
};
