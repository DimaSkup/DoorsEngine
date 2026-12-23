//==================================================================================
// Desc:  a vertex shader for rendering of metallic surfaces
//==================================================================================
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_per_frame.hlsli"
#include "types/vs_in_basic_inst.hlsli"
#include "types/vs_out_basic_inst.hlsli"


//---------------------------
// VERTEX SHADER
//---------------------------
VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;

    vout.material = vin.material;

    // transform pos from local to world space
    vout.posW = mul(float4(vin.posL, 1.0), vin.world).xyz;

    // transform to homogeneous clip space
    vout.posH = mul(float4(vout.posW, 1.0), gViewProj);

    // interpolating normal can unnormalize it, so normalize it
    vout.normalW = mul(vin.normalL, (float3x3)vin.world);

    // calculate the tangent and normalize it
    vout.tangentW = mul(vin.tangentL, vin.world);

    // texture coords
    vout.tex = vin.tex;

    // transform to light's projective space
    vout.projTex = mul(float4(vout.posW, 1.0), gShadowTransform);

    return vout;
}
