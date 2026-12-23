#ifndef LIGHT_TYPES_HLSLI
#define LIGHT_TYPES_HLSLI

///////////////////////////////////////
// LIGHT / MATERIAL DATA STRUCTURES
///////////////////////////////////////

struct Material
{
    float4 ambient;
    float4 diffuse;
    float4 specular; // w = specPower
    float4 reflect;
};

struct DirectionalLight
{
    float4 ambient;
    float4 diffuse;
    float4 specular;
    float3 direction;
    float  pad;
};

struct PointLight
{
    float4 ambient;
    float4 diffuse;
    float4 specular;

    float3 position;
    float  range;

    float3 att;
    float  pad;
};

struct SpotLight
{
    float4 ambient;
    float4 diffuse;
    float4 specular;

    float3 position;
    float  range;

    float3 direction;
    float  spot;

    float3 att;
    float  pad;
};

#endif
