//==================================================================================
// Desc:  a vertex shader which is used as default (texturing + lighting)
//==================================================================================
#include "helpers/fog.hlsli"
#include "const_buffers/cb_camera.hlsli"

// how many different billboard images we have for this lod
#define NUM_BILLBOARD_VIEWS 16


//---------------------------
// TYPEDEFS
//---------------------------
struct VS_IN
{
    // data per instance
    row_major matrix world : WORLD;
    float4 matAmbient : MAT_AMBIENT;
    float4 matDiffuse : MAT_DIFFUSE;

    // data per vertex
    float3 posL : POSITION;            // xy = width, height of billboard (in local space)
};

struct VS_OUT
{
    matrix world        : WORLD;
    float3 posW         : POSITION;
    float4 matAmbient   : MAT_AMBIENT;
    float4 matDiffuse   : MAT_DIFFUSE;
    float2 blend_dist   : TEXCOORD0;    // x = blend_factor btw two billboards, y = distance btw camera and vertex
    float4 fog          : TEXCOORD1;    // xyz = fog_color, w = fog_lerp_factor
    float2 stages       : TEXCOORD2;    // xy = stage: indices of left and right billboards
    float2 size         : TEXCOORD3;    // xy = width and height of billboard (in world)
};

//---------------------------
// VERTEX SHADER
//---------------------------
VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;
    
    vout.fog.xyz    = GetFogColor();
    vout.world      = vin.world;
    vout.matAmbient = vin.matAmbient;
    vout.matDiffuse = vin.matDiffuse;
    
    // use only world translation
    vout.posW = float3(vin.world[3][0], vin.world[3][1], vin.world[3][2]);
    
    // calc vector from vertex to camera and its length
    float3 toEyeW = gCamPosW - vout.posW;
	const float distToEye = length(toEyeW);
    toEyeW *= rcp(distToEye);

    vout.blend_dist.y = distToEye;

    // calc fog lerp factor
    vout.fog.w = CalcFogLerp(distToEye);
    
    // transform the vector using a world matrix of the tree
    float2 toEye = mul(float3(toEyeW.x, 0, toEyeW.z), (float3x3) vin.world).xz;
    
    static const float PI      = 3.14159;
    static const float INV_2PI = 0.15915;   // 1.0 / (2*PI)
    float angle = (atan2(toEye.y, toEye.x) + PI) * INV_2PI - (0.25*PI);
    
    // index of the left and right billboard image for this lod
    vout.stages.x = floor(angle * NUM_BILLBOARD_VIEWS);
    vout.stages.y = ceil(angle * NUM_BILLBOARD_VIEWS);

    // calc billboard width and height
    const float scale = length(vin.world[0].xyz);
    vout.size = vin.posL.xy * scale;

    // pass blend factor between 2 billboard images
    vout.blend_dist.x = angle * NUM_BILLBOARD_VIEWS - vout.stages.x;

    return vout;
}
