struct PS_IN
{
    float4x4 material     : MATERIAL;
    float4   posH         : SV_POSITION;  // in homogeneous clip space
	float3   posW         : POSITION;     // in world space 
	float2   tex          : TEXCOORD;
	float3   normalW      : NORMAL;       // normal vector in world space
	float4   projTex      : TEXCOORD2;    // coordinate onto shadow map
    float4   tangentW     : TANGENT;      // tangent in world
};
