// vertex shader for generating projective texture
// coordinates used for shadow mapping

struct VS_IN
{
    float3 posL : POSITION;
};

struct VS_OUT
{
    float4 posH : SV_POSITION;
};

VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;

    vout.posH = float4(1, 1, 1, 1);
    
    return vout;
}
