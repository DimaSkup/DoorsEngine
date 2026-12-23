#ifndef LIGHT_HELPERS_HLSLI
#define LIGHT_HELPERS_HLSLI

#include "types/light_types.hlsli"


//------------------------------------------------------------------------
// performs shadowmap test to determine if a pixel is in shadow
//------------------------------------------------------------------------

static const float SMAP_SIZE = 8192.0;
static const float SMAP_DX = 1.0 / SMAP_SIZE;

float CalcShadowFactor(SamplerComparisonState samShadow,
                       Texture2D shadowMap,
                       float4 shadowPosH)
{
    // complete projection by doing division by w (need only for projective texturing)
    shadowPosH.xyz /= shadowPosH.w;

    // depth in NDC space
    const float depth = shadowPosH.z;

    // texel size
    const float dx = SMAP_DX;

    // 3x3 box filter pattern
    const float2 offsets[9] =
    {
        float2(-dx, -dx), float2(0.0, -dx), float2(dx, -dx),
        float2(-dx, 0.0), float2(0.0, 0.0), float2(dx, 0.0),
        float2(-dx, +dx), float2(0.0, +dx), float2(dx, +dx)
    };

    float percentLit = 0.0f;
    
    [unroll]
    for (int i = 0; i < 9; ++i)
    {
        percentLit += shadowMap.SampleCmpLevelZero(
            samShadow,
            shadowPosH.xy + offsets[i],
            depth).r;
    }

    return percentLit /= 9.0;
}

//------------------------------------------------------------------------
// do only one sample from the shadow map
//------------------------------------------------------------------------
float CalcShadowFactorLQ(SamplerComparisonState samShadow,
                       Texture2D shadowMap,
                       float4 shadowPosH)
{
    // complete projection by doing division by w (need only for projective texturing)
    shadowPosH.xyz /= shadowPosH.w;

    // depth in NDC space
    const float depth = shadowPosH.z;

    return shadowMap.SampleCmpLevelZero(samShadow, shadowPosH.xy, depth).r;
}

//------------------------------------------------------------------------
// COMPUTE DIRECTIONAL LIGHT
//------------------------------------------------------------------------
void ComputeDirectionalLight(
    Material mat, 
    DirectionalLight light,
    float3 N,                // unit normal vector
    float3 toEye,            // vector (in world) from fragment pos to camera
    float specStrength,      // specular strength
    out float4 ambient,
    out float4 diffuse,
    out float4 spec)
{
    // this HLSL function outputs the lit color of a point given a material, directional 
    // light source, surface normal, and the unit vector from the surface being lit to the eye

    // initialize outputs
    ambient = 0;
    diffuse = 0;
    spec    = 0;

    
    // the light vector aims opposite the direction the light rays travel
    float3 L = -light.direction;

    // add ambient term
    ambient = mat.ambient * light.ambient;

    // use Lambert's cosine law to define a magnitude of the light intensity
    float diffuseFactor = dot(N, L);

    // flatten to avoit dynamic branching
    [flatten]
    if (diffuseFactor > 0.0f)
    {
        float3 R = reflect(-L, N);
        float specFactor = pow(max(dot(R, toEye), 0.0), mat.specular.w);

        diffuse = diffuseFactor * (mat.diffuse * light.diffuse);
        spec    = (specStrength * specFactor) * (mat.specular * light.specular);
    }

    
    // toon shading
    /*
    if (diffuseFactor < 0.0f)
    {
        diffuse = 0.4f;
    }
    else if (diffuseFactor <= 0.3f)
    {
        diffuse = 0.5f;
    }
    else if (diffuseFactor <= 0.5f)
    {
        diffuse = 0.6f;
    }
    else if (diffuseFactor <= 0.8f)
    {
        diffuse = 0.8f;
    }
    else if (diffuseFactor <= 1.0f)
    {
        diffuse = 1.0f;
    }
    */
}

//---------------------------------------------------------
// Desc:  calculate directed light contribution but only for ambient + diffuse components
//        (we use it preferably for LODs with low detalization)
//---------------------------------------------------------
void CalcDirLightAmbDiff(
    float4 matAmbient,
    float4 matDiffuse,
    DirectionalLight light,
    float3 N,                 // unit normal vector
    out float4 ambient,
    out float4 diffuse)
{
    // this HLSL function outputs the lit color of a point given a material, directional 
    // light source, surface normal, and the unit vector from the surface being lit to the eye

    // initialize outputs
    ambient = 0;
    diffuse = 0;

    // the light vector aims opposite the direction the light rays travel
    const float3 L = -light.direction;

    // Ambient
    ambient = matAmbient * light.ambient;
    
    // Diffuse
    const float diffuseFactor = dot(N, L);
    
     // flatten to avoid dynamic branching
    [flatten]
    if (diffuseFactor > 0.0)
    {
        diffuse = diffuseFactor * (matDiffuse * light.diffuse);
    }
}

///////////////////////////////////////
// COMPUTE POINT LIGHT
///////////////////////////////////////

//---------------------------------------------------------
// Desc:  calculate point light contribution but only for ambient + diffuse components
//        (we use it preferably for LODs with low detalization)
//---------------------------------------------------------
void CalcPointLightAmbDiff(
    const float4 matAmbient,
    const float4 matDiffuse,
    const PointLight L,
    const float3 pos,
    const float3 normal,
    out float4 ambient,
    out float4 diffuse)
{
    // this HLSL function outputs the lit color of a point given a material, point light
    // source, surface position, surface normal, and the unit vector from the surface
    // point being lit to the eye
    
    // initialize outputs
    ambient = 0;
    diffuse = 0;

    float3 lightDir = L.position - pos;
    precise float normFactor = saturate(rsqrt(dot(lightDir, lightDir)));

     // distance to point light
    float d = rcp(normFactor);
    
    // range test
    if (d > L.range)
        return;

    // normalize
    lightDir *= normFactor;
   
    float diffuseFactor = dot(lightDir, normal);
    float hasDiffuse    = (diffuseFactor > 0.0);
    
    ambient = matAmbient * L.ambient;
    diffuse = (hasDiffuse * diffuseFactor) * (matDiffuse * L.diffuse);

    // 1.0 / dot()
    float att = rcp(dot(L.att, float3(1.0, d, d*d)));
    
    diffuse *= att;
    ambient *= att;
}

//---------------------------------------------------------
// this HLSL function outputs the lit color of a point given a material, point light
// source, surface position, surface normal, and the unit vector from the surface
// point being lit to the eye
//---------------------------------------------------------
void ComputePointLight(
    Material mat, 
    PointLight light,
    float3 pos,         // position of the vertex
    float3 N,           // normal vector
    float3 toEye,
    float specPower,    // specular strength
    out float4 ambient,
    out float4 diffuse,
    out float4 spec)
{
    // initialize output
    ambient = 0;
    diffuse = 0;
    spec    = 0;

#if 1

    // basic (not optimized), high precision
    float3 L = light.position - pos;

    // distance to point light
    float d = length(L);

    if (d > light.range)
        return;

    // normalize
    L = normalize(L);
    
#else
    
    // optimized (due to assembly), but less precise
    float3 L = light.position - pos;
    precise float normFactor = saturate(rsqrt(dot(L, L)));

    // distance to point light
    float d = rcp(normFactor);

    if (d > light.range)
        return;

    // normalize
    L *= normFactor;
    
#endif

    // Ambient
    ambient = mat.ambient * light.ambient;

    // Diffuse
    float diff = dot(N, L);

    [flatten]
    if (diff > 0.0)
    {
        float3 R = reflect(-L, N);
        float specFactor = pow(max(dot(R, toEye), 0.0), mat.specular.w);

        diffuse = diff * (mat.diffuse * light.diffuse);
        spec    = (specPower * specFactor) * (mat.specular * light.specular);
    }
    
    // 1.0 / dot()
    float att = rcp(dot(light.att, float3(1.0, d, d * d)));

    diffuse *= att;
    ambient *= att;
    spec    *= att;
}

//---------------------------------------------------------
//---------------------------------------------------------
void ComputePointLightBlinnPhong(
    Material mat, 
    PointLight light,
    float3 pos,         // position of the vertex
    float3 N,           // normal vector 
    float3 V,           // fragment pos -> camera pos
    float specPower,    // specular strength
    out float4 ambient,
    out float4 diffuse,
    out float4 spec)
{
    // initialize output
    ambient = 0;
    diffuse = 0;
    spec    = 0;

    
    float3 L = light.position - pos;
    precise float normFactor = saturate(rsqrt(dot(L, L)));

    // distance to point light
    float d = rcp(normFactor);

    if (d > light.range)
        return;

    // normalize
    L *= normFactor;

    // ambient
    ambient = mat.ambient * light.ambient;

    // diffuse
    float diff = max(dot(N, L), 0.0);
    diffuse = diff * mat.diffuse * light.diffuse;
    
    // specular (Blinn-Phong)
    float shininess = mat.specular.w;
    float3 H = normalize(L + V);
    float specFactor = pow(max(dot(N, H), 0.0), shininess);
    spec = (specFactor * specPower) * (mat.specular * light.specular);
    
    // 1.0 / dot()
    float att = rcp(dot(light.att, float3(1.0f, d, d * d)));

    // apply attenuation
    ambient *= att;
    diffuse *= att;
    spec *= att;
}


//------------------------------------------------------------------------
// COMPUTE SPOTLIGHT
//------------------------------------------------------------------------
void ComputeSpotLight(
    Material mat, 
    SpotLight L,
    float3 pos,
    float3 normal,
    float3 toEye,
    float specStrength,
    out float4 ambient,
    out float4 diffuse,
    out float4 spec)
{
    // this HLSL function outputs the lit color of a point given a material, spotlight
    // source, surface position, surface normal, and the unit vector from the surface
    // point being lit to the eye

    // initialize outputs
    ambient = 0;
    diffuse = 0;
    spec    = 0;
    
    // the vector from the surface to the light
    float3 lightVec = L.position - pos;
    
    float distSqr = dot(lightVec, lightVec);
    
    // range test (just compare squares of the distance and range)
    if (distSqr > dot(L.range, L.range))
        return;

    // 1.0f / sqrt(distSqrt)
    float distInv = rsqrt(distSqr);
    
    // normalize the light vector
    lightVec *= distInv;
    
    // ambient term
    ambient = mat.ambient * L.ambient;

    // add diffuse and specular term, provided the surface is in
    // the line of site of the light
    float diffuseFactor = dot(lightVec, normal);

    // flatten to avoid dynamic branching
    [flatten]
    if (diffuseFactor > 0.0f)
    {
        const float3 R          = reflect(-lightVec, normal);
        const float  specFactor = pow(max(dot(R, toEye), 0.0f), mat.specular.w);

        diffuse = diffuseFactor * mat.diffuse * L.diffuse;
        spec = specStrength * specFactor * mat.specular * L.specular;
    }

    // scale by spotlight factor and attenuate
    float3 lightDir = normalize(L.direction);
    
    float spot = pow(max(dot(-lightVec, lightDir), 0.0f), L.spot);
    float att = spot * dot(L.att, float3(1.0f, distInv, pow(distInv, 2)));

    ambient *= att;
    diffuse *= att;
    spec *= att;
}

//---------------------------------------------------------
// Desc:  calculate spotlight contribution but only for ambient + diffuse components
//        (we use it preferably for LODs with low detalization)
//---------------------------------------------------------
void CalcSpotLightAmbDiff(
    const float4 matAmbient,
    const float4 matDiffuse,
    const SpotLight L,
    const float3 pos,
    const float3 normal,
    out float4 ambient,
    out float4 diffuse)
{
    // this HLSL function outputs the lit color of a point given a material, spotlight
    // source, surface position, surface normal, and the unit vector from the surface
    // point being lit to the eye

    // initialize outputs
    ambient = 0;
    diffuse = 0;
    
    // the vector from the surface to the light
    float3 lightVec = L.position - pos;
    float  distSqr  = dot(lightVec, lightVec);
    
    // range test (just compare squares of the distance and range)
    if (distSqr > dot(L.range, L.range))
        return;

    // 1.0f / sqrt(distSqrt)
    float distInv = rsqrt(distSqr);
    
    // normalize the light vector
    lightVec *= distInv;
    
    const float diffuseFactor = dot(lightVec, normal);
    const float hasDiffuse    = (diffuseFactor > 0.0);
    
    ambient = matAmbient * L.ambient;
    diffuse = (hasDiffuse * diffuseFactor) * (matDiffuse * L.diffuse);

    // scale by spotlight factor and attenuate
    float3 lightDir = normalize(L.direction);
    
    float spot = pow(max(dot(-lightVec, lightDir), 0.0f), L.spot);
    float att  = spot * dot(L.att, float3(1.0, distInv, pow(distInv, 2)));

    ambient *= att;
    diffuse *= att;
}

//---------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------
void CalcFog(
    const float4 skyColor,
    const float3 fogColor,
    const float distToEye,
    const float fogStart,
    const float fogRange,
    inout float4 pixelColor)
{
    // blend sky pixel color with fixed fog color
    const float4 finalFogCol = skyColor * float4(fogColor, 1.0);

    const float fogLerp = saturate((distToEye - fogStart) / fogRange);

    // blend the fog color and the lit color
    pixelColor = lerp(pixelColor, finalFogCol, fogLerp);
}

//---------------------------------------------------------------------------------------
// Transforms a normal map sample to world space.
//---------------------------------------------------------------------------------------
float3 NormalSampleToWorldSpace(
    const float3 normalMapSample, 
    const float3 N,                 // unit normal vector
    const float4 tangentW)
{
    // Uncompress each component from [0,1] to [-1,1].
    float3 tsNormal = 2.0f * normalMapSample - 1.0f;

    // Build orthonormal basis.
    float3 T = normalize(tangentW.xyz - N * dot(tangentW.xyz, N)) * tangentW.w;
    float3 B = cross(N, T);
    
    // Transform from tangent space to world space.
    return mul(tsNormal, float3x3(T, B, N));
}

#endif
