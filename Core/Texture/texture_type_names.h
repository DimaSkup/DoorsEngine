// =================================================================================
#pragma once
#include <types.h>

static const char* namesOfTexTypes[NUM_TEX_TYPES+1] =
{
    // to understand wtf you need to look at the enum aiTextureType 
    // inside of material.h of the ASSIMP
    "NONE",
    "DIFFUSE",
    "SPECULAR",
    "AMBIENT",
    "EMISSIVE",
    "HEIGHT",
    "NORMALS",
    "SHININESS",
    "OPACITY",
    "DISPLACEMENT",
    "LIGHTMAP",
    "REFLECTION",
    "BASE_COLOR",
    "NORMAL_CAMERA",
    "EMISSION_COLOR",
    "METALNESS",
    "DIFFUSE_ROUGHNESS",
    "AMBIENT_OCCLUSION",
    "UNKNOWN",
    "SHEEN",
    "CLEARCOAT",
    "TRANSMISSION",
};

///////////////////////////////////////////////////////////

static const char* namesOfTexTypes2[NUM_TEX_TYPES + 1] =
{
    // to understand wtf you need to look at the enum aiTextureType 
    // inside of material.h of the ASSIMP
    "none",
    "DiffuseMap",
    "SpecularMap",
    "AmbientMap",
    "EmissiveMap",
    "HeightMap",
    "NormalMap",
    "ShininessMap",
    "OpacityMap",
    "DisplacementMap",
    "LightMap",
    "ReflectionMap",
    "BaseColorMap",
    "NormalCameraMap",
    "EmissionColorMap",
    "MetalnessMap",
    "DiffuseRoughnessMap",
    "AmbientOcclusionMap",
    "Unknown",
    "SheenMap",
    "ClearCoatMap",
    "TransmissionMap",
};

