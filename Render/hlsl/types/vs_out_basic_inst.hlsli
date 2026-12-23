struct VS_OUT
{
    float4x4 material     : MATERIAL;
    float4   posH         : SV_POSITION;  // homogeneous position
	float3   posW         : POSITION;
	float2   tex          : TEXCOORD;
	float3   normalW      : NORMAL;
	float4   projTex      : TEXCOORD2;    // coordinate onto shadow map
    float4   tangentW     : TANGENT;      // tangent in world
};
