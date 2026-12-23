#include "const_buffers/cb_per_object.hlsli"
#include "const_buffers/cb_per_frame.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "types/vs_in_basic.hlsli"
#include "types/vs_out_basic.hlsli"


//---------------------------
// VERTEX SHADER
//---------------------------
VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;

    // transform pos from local to world space
    vout.posW     = mul(float4(vin.posL, 1.0f), gWorld).xyz;

    // transform to homogeneous clip space
    vout.posH = mul(float4(vout.posW, 1.0f), gEditorIconMVP);

    // calc normal in world space
    vout.normalW  = mul(vin.normalL, (float3x3)gWorld);

    // calc tangent in world space
    float tangHandedness = vin.tangentL.w;
    vout.tangentW = mul(vin.tangentL, gWorld);
    vout.tangentW.w = tangHandedness;

    // texture coords
    vout.tex = vin.tex;

    return vout;
}
