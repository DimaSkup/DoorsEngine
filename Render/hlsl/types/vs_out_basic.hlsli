struct VS_OUT
{
    float4 posH      : SV_POSITION;   // homogeneous position
    float3 posW      : POSITION;      // position in world
    float2 tex       : TEXCOORD;
    float3 normalW   : NORMAL;        // normal in world
    float4 tangentW  : TANGENT;       // tangent in world
};
