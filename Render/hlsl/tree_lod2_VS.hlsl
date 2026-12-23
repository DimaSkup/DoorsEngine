//==================================================================================
// Desc:  a vertex shader which is used as default (texturing + lighting)
//==================================================================================
#include "helpers/fog.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_weather.hlsli"
#include "const_buffers/cb_material_colors.hlsli"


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
    float3 posL       : POSITION;       // stores width and height (in X and Y)          
};

struct VS_OUT
{
    float4 matAmbient : TEXCOORD0;
    float4 matDiffuse : TEXCOORD1;
    float3 posW       : POSITION;   // xyz = posW
    float4 fog        : COLOR;      // xyz = fog_color, w = fog_lerp
    float3 size_stage : TEXCOORD2;  // xy = size of billboard (in world)
                                    // z = stage (index of billboard on texture atlas)
};

//---------------------------
// VERTEX SHADER
//---------------------------
VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;
    
    vout.fog.xyz    = GetFogColor();
    vout.matAmbient = vin.matAmbient;
    vout.matDiffuse = vin.matDiffuse;

    // translation in world 
    vout.posW = float3(vin.world[3][0], vin.world[3][1], vin.world[3][2]);

    // calc camera local position relatively to the lod instance
    float3 toEyeW = gCamPosW - vout.posW;

    // compute the distance to the eye from this vertex
    const float distToEye = length(toEyeW);

    toEyeW *= rcp(distToEye);

    // calc fog lerp factor
    vout.fog.w = CalcFogLerp(distToEye);
    
    // transform the vector using a world matrix of the tree
    float2 toEye = mul(float3(toEyeW.x, 0, toEyeW.y), (float3x3)vin.world).xz;

    static const float PI      = 3.14159;
    static const float INV_2PI = rcp(2.0 * PI);
    float angle = (atan2(toEye.y, toEye.x) + PI) * INV_2PI - (0.25*PI);
    
    // pass index of the billboard image
    vout.size_stage.z = floor(angle * NUM_BILLBOARD_VIEWS);

    // width and height are stored in x and y component of position
    const float scale = length(vin.world[0].xyz);
    vout.size_stage.x = vin.posL.x * scale;
    vout.size_stage.y = vin.posL.y * scale;

    return vout;
}
