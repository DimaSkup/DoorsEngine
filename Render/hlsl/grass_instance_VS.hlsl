//==================================================================================
// Desc:  a vertex shader for grass rendering
//==================================================================================
#include "helpers/fog.hlsli"
#include "helpers/noise_rand.hlsli"
#include "helpers/light.hlsli"

#include "const_buffers/cb_grass.hlsli"
#include "const_buffers/cb_material_colors.hlsli"

#include "const_buffers/cb_per_frame.hlsli"
#include "const_buffers/cb_rare_changed.hlsli"
#include "const_buffers/cb_camera.hlsli"
#include "const_buffers/cb_weather.hlsli"


//--------------------------------
// GLOBALS
//--------------------------------
Texture2D gShadowMap : register(t7);
SamplerComparisonState gSamShadow : register(s5);

//--------------------------------
// TYPEDEFS
//--------------------------------
struct VS_IN
{
    // data per instance
    float3 worldPos    : WORLD_POS;
    float  scale       : SCALE;
    uint   texColumn   : TEX_COLUMN;
    uint   texRow      : TEX_ROW;
    uint   instanceID  : SV_InstanceID;

    // data per vertex
    float3 posL : POSITION; // vertex position in local space
    float2 tex  : TEXCOORD;
};

struct VS_OUT
{
    float4 posH   : SV_POSITION;
    float2 tex    : TEXCOORD;
    float4 light  : COLOR0; // light color on this fragment
    float4 fog    : COLOR1; // rgb = fog_color, a = fog_lerp_factor
};

//---------------------------------------------------------
// for grass we have to compute directed light contibution
// in a specific way
//---------------------------------------------------------
void ComputeDirL(
    float4 matAmbient, // material properties
    float4 matDiffuse,
    float4 lightAmbient,
    float4 lightDiffuse,
    float3 lightDir,
    float3 N, // unit normal vector
    out float4 ambient,
    out float4 diffuse)
{
    ambient = matAmbient * lightAmbient;

    const float diffuseFactor = dot(-lightDir, N);
    
    // if diff > 0, then multiply by diffuse factor, 
    // or multiply by minDiff in another case to light up the backface of the grass plane
    static const float minDiff = 0.3;
    diffuse = (matDiffuse * lightDiffuse);
    diffuse *= lerp(minDiff, diffuseFactor, step(minDiff, diffuseFactor));
}

//---------------------------------------------------------
// for grass we have to compute point light contibution in a specific way
//---------------------------------------------------------
void ComputePointL(
    float4 matAmbient, // material properties
    float4 matDiffuse,
    PointLight light,
    float3 pos, // position of the fragment
    float3 N, // normal vector
    out float4 ambient,
    out float4 diffuse)
{
    // initialize output
    ambient = 0;
    diffuse = 0;

    float3 L = light.position - pos;

    float d = length(L);
    
    // range test
    if (d > light.range)
        return;
    
    L = normalize(L);

    // Ambient
    ambient = matAmbient * light.ambient;
    
    // Diffuse
    static const float minDiff = 0.3;
    const float diff = dot(L, N);

    // if diff > 0, then multiply by diffuse factor, 
    // or multiply by minDiff in another case to light up the backface of the grass plane
    diffuse = (matDiffuse * light.diffuse);
    diffuse *= lerp(minDiff, diff, step(minDiff, diff));
    
    // attenuation = 1.0 / dot()
    float att = rcp(dot(light.att, float3(1.0, d, d * d)));

    diffuse *= att;
    ambient *= att;
}

//---------------------------------------------------------
// for grass we compute spotlight contibution in a specific way
//---------------------------------------------------------
void ComputeSpotL(
    float4 matAmbient,
    float4 matDiffuse,
    SpotLight light,
    float3 pos, // vertex pos in world
    float3 N, // unit normal vector of grass plane
    out float4 ambient,
    out float4 diffuse)
{
    // initialize outputs
    ambient = 0;
    diffuse = 0;
    
    // a vector from vertex to the light
    float3 L = light.position - pos;
    
    float distSqr = dot(L, L);
    
    // range test
    if (distSqr > light.range * light.range)
        return;
    
    float invDist = rsqrt(distSqr);
    
    L *= invDist;
    
    // ambient term
    ambient = matAmbient * light.ambient;

    // diffuse
    static const float minDiff = 0.3;
    float diff = dot(N, L);

    // if diff > 0, then multiply by diffuse factor, 
    // or multiply by minDiff in another case to light up the backface of the grass plane
    diffuse = (matDiffuse * light.diffuse);
    diffuse *= lerp(minDiff, diff, step(minDiff, diff));
    
    // scale by spotlight factor and attenuate
    float3 spotlightDir = normalize(light.direction);
    
    float spot = pow(max(dot(-L, spotlightDir), 0.0), light.spot);
    float att = spot * dot(light.att, float3(1.0, invDist, invDist * invDist));
    
    ambient *= att;
    diffuse *= att;
}


//---------------------------------------------------------
// calculate fog color and fog factor
//---------------------------------------------------------
float4 CalcFog(float distToEye)
{
    const float3 fogColor = GetFogColor();
    const float fogLerp = saturate((distToEye - gFogStart) * rcp(gFogRange));
    
    return float4(fogColor, fogLerp);
}

//---------------------------------------------------------
// calculate light contribution from light sources
//---------------------------------------------------------
float4 CalcLight(float3 posL, float3 posW, float3 normal)
{
    // calc "light factor": make grass darker when closer to the ground
    static const float topColor = 1.0;
    static const float bottomColor = 0.3;
    const float lightFactor = bottomColor + step(0.01, posL.y) * (1.0 - bottomColor);
    
    // start with a sum of zero
    float4 ambient = 0;
    float4 diffuse = 0;

    // sum the light contribution from each light source (ambient, diffuse, specular)
    float4 A, D;

    // SHADOW: only the first light (sun) casts a shadow
    float4 projTex = mul(float4(posW, 1.0), gShadowTransform);
    float shadow = CalcShadowFactor(gSamShadow, gShadowMap, projTex);
    
    //-----------------------------------------------------
    // calc light contribution from the sun
    //-----------------------------------------------------
#if 1
    ComputeDirL(
        gAmbient,
        gDiffuse,
        gDirLights[0].ambient,
        gDirLights[0].diffuse,
        gDirLights[0].direction,
        normal,
        A, D);
        
    ambient += A;
    diffuse += D * shadow;
#endif
    
#if 1
    //-----------------------------------------------------
    // calc light contribution from point light sources
    //-----------------------------------------------------
    for (int i = 0; i < gCurrNumPointLights; ++i)
    {
        ComputePointL(
            gAmbient,
            gDiffuse,
            gPointLights[i],
            posW,
            normal,
            A, D);

        ambient += A;
        diffuse += D;
    }
#endif

#if 1
    // compute light from the flashlight
    if (gTurnOnFlashLight)
    {
        ComputeSpotL(
            gAmbient,
            gDiffuse,
            gSpotLights[0],
            posW,
            normal,
            A, D);

        ambient += A;
        diffuse += D;
    }
#endif
    
    return (diffuse + ambient) * lightFactor;
}

//---------------------------------------------------------
// compute a per-vertex "blade height" factor in [0,1]
// We'll use vertex local Y (model space) as height by convention
//---------------------------------------------------------
float HeightFactor(float3 localPos)
{
    // assume model's base at y = 0 and tips at higher y
    // clamp to 0..1 base on bounding expectations; user can scale model appropriately
    float h = saturate(localPos.y); // if your mesh uses 0..1 height

    // exaggerate with power of smoother root stiffness
    const float heightFalloff = 2.0;

    return pow(h, heightFalloff);
}

//--------------------------------
// Desc:  wind for grass at point posW
// Ret:   displacement factor for a vertex
//--------------------------------
void CalcWind(const float3 posW, const float sizeFactor, out float3 disp)
{
    const float3 eyeToGrass = posW - gCamPosW;
    const float sqrDistToGrass = dot(eyeToGrass, eyeToGrass);

    // no displacement by default
    disp = 0;
    
    if (sqrDistToGrass >= (gSwayDistance * gSwayDistance))
        return;
        
    
    // compute height-based falloff
    float hf = HeightFactor(float3(0, posW.y, 0));

    // global time (seconds)
    float t = gTime * gWindSpeed;

    // --- larget smooth waving (sine waves along wind direction + cross waves) ---
    // position along wind direction to phase waves
    const float phasePos = dot(posW.xz, gWindDir.xz) * gWaveFrequency;

    // primary long-wave
    const float longWave = sin(phasePos + t) * gWaveAmplitude;

    // cross wave for variety (perpendicular)
    const float2 perp = float2(-gWindDir.z, gWindDir.x);
    const float crossPhase = dot(posW.xz, perp) * (gWaveFrequency * 0.7);
    const float crossWave = sin(crossPhase + t * 1.3) * (gWaveAmplitude * 0.4);


    // --- turbulence / small scale noise ---
    const float n = noise(float3(posW.xz * 0.5, t * 0.5)); // [-1,1]
    const float smallTurb = n * gTurbulence;


    // --- gust (a simple envelope) ---
    // gustPower is expected 0...1;  amplify waves momentarily
    const float gust = gGustPower * 2.0; // scale impact
    const float gustSpeedMod = 1.0 + gust;


    // combine motions
    float sway = (longWave + crossWave) * (1.0 + gust * 1.5) + smallTurb * (1.0 + gust);
    sway *= (0.5 + 0.5 * (sway >= 0.0));

    // farther grass == smaller grass == less swaying
    sway *= sizeFactor;

    // final horizontal displacement vector (world space)
    const float3 horiz = float3(gWindDir.x, 0, gWindDir.y) *
                         sway * gWindStrength * hf * gBendScale;

    // vertical list component (optional subtle lift)
    const float vertical =
        (sin(phasePos * 0.5 + t * 0.8) * 0.05 +
        noise(float3(posW.xy, t * 0.2)) * 0.02) * hf;
    
    // return final displacement
    disp = horiz + float3(0, vertical, 0);
}


//--------------------------------
// VERTEX SHADER
//--------------------------------
VS_OUT VS(VS_IN vin)
{
    VS_OUT vout;

    // vector from vertex to camera (both in world space)
    float3 toEyeW = gCamPosW - vin.worldPos;
    const float distSqr = dot(toEyeW, toEyeW);
    
    const float sqrDistMaxVisible = gDistGrassVisible * gDistGrassVisible;
    
#if 1
    // if grass is out of visibility we "discard" it
    if (distSqr > sqrDistMaxVisible)
    {
        // ... set all the output values to zero
        // and skip all the rest calculations
        vout.posH = 0;
        vout.tex = 0;
        vout.light = 0;
        vout.fog = 0;
        
        return vout;
    }
#endif 

    float sizeFactor = 1.0;
    const float sqrDistFullSize = gDistGrassFullSize * gDistGrassFullSize;
    
#if 1
    // farther grass becomes smaller...
    if (distSqr > sqrDistFullSize)
    {
        sizeFactor -= (distSqr - sqrDistFullSize) * rcp(sqrDistMaxVisible - sqrDistFullSize);
    }
    
    
    // "discard" grass instance if it is too small...
    if (sizeFactor <= 0)
    {
        // ... set all the output values to zero
        // and skip all the rest calculations
        vout.posH = 0;
        vout.tex = 0;
        vout.light = 0;
        vout.fog = 0;
        
        return vout;
    }
#endif
    
    // scale grass instance
    float3 posL = vin.posL * (sizeFactor * vin.scale);
    
    // transform to world space
    float3 posW = posL + vin.worldPos;
    
    // wind displacement
    float3 displacement = 0;
        
    
    // if this vertex isn't part of grass root then it is affected by wind
    if (posL.y > 0 && (sizeFactor > 0))
    {
    
#if 0
        // sway around itself
        const float dispX = cos(gGameTime * 0.1) * 0.1;
        const float dispZ = sin(gGameTime * 0.1) * 0.1;
        displacement = float3(dispX, 0, dispZ);	
#else		
        // fancy winding
        CalcWind(posW, sizeFactor, displacement);
#endif
        
        // displace vertex by wind
        posW += displacement;
    }
  
    // transform to homogeneous clip space
    vout.posH = mul(float4(posW, 1.0), gViewProj);

    
    //-----------------------------------------------------
    // get a fog color + fog lerp factor for this vertex
    //-----------------------------------------------------
    const float distToEye = length(gCamPosW - posW);
    vout.fog = CalcFog(distToEye);
    
    
    //-----------------------------------------------------
    // use local position as a NORMAL vector so all the normals
    // looks "outside" of the instance
    //-----------------------------------------------------
    //const float3 normal = normalize(posL + displacement);
    const float3 normal = normalize(posL);

    
    //-----------------------------------------------------
    // setup texture coords
    //-----------------------------------------------------
    const float tu = rcp(gNumTexColumns);
    const float tv = rcp(gNumTexRows);
    
    float tx = 0;
    float ty = 0;
    
    // if left edge of tex image...
    [flatten]
    if (vin.tex.x == 0)
        tx = tu * vin.texColumn;
    
    // right edge...
    else
        tx = tu * vin.texColumn + tu;
    
    // if top edge of tex image...
    [flatten]
    if (vin.tex.y == 0)
        ty = tv * vin.texRow;
    
    // bottom edge...
    else
        ty = tv * vin.texRow + tv;
    
    vout.tex = float2(tx, ty);
    

    //-----------------------------------------------------
    // light on vertex
    //-----------------------------------------------------
    vout.light = CalcLight(posL, posW, normal);

    return vout;
}
