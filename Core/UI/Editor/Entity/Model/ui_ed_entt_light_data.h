// =================================================================================
// Filename:    ui_ed_entt_light_data.h
// Desc:        (model: a part of the MVC pattern)
//              entity's light data containers for the editor view 
// 
// Created:     30.01.25
// =================================================================================
#pragma once

#include <ui_ed_color.h>
#include <math/vec3.h>

namespace Editor
{

// =================================================================================
// Directed light data (for instance: sun)
// =================================================================================
class EnttDirLightData 
{
public:
    ColorRGBA ambient;
    ColorRGBA diffuse;
    ColorRGBA specular;
    bool bActive;

public:
    inline void SetData(
        const ColorRGBA& inAmbient,
        const ColorRGBA& inDiffuse,
        const ColorRGBA& inSpecular,
        const bool isActive)
    {
        ambient   = inAmbient;
        diffuse   = inDiffuse;
        specular  = inSpecular;
        bActive   = isActive;
    }

    inline EnttDirLightData GetData() const { return *this; }
};


// =================================================================================
// Point light data (for instance: light bulb, candle)
// =================================================================================
class EnttPointLightData
{
public:
    ColorRGBA ambient;
    ColorRGBA diffuse;
    ColorRGBA specular;
    Vec3      position;
    float     range = 0;
    Vec3      attenuation;
    bool      bActive;

public:
    inline void SetData(
        const ColorRGBA& inAmbient,
        const ColorRGBA& inDiffuse,
        const ColorRGBA& inSpecular,
        const float inRange,
        const Vec3& inAttenuation,
        const bool inIsActive)
    {
        ambient     = inAmbient;
        diffuse     = inDiffuse;
        specular    = inSpecular;
        range       = inRange;
        attenuation = inAttenuation;
        bActive     = inIsActive;
    }

    inline EnttPointLightData GetData() const { return *this; }
};


// =================================================================================
// Spotlight data (for instance: flashlight)
// =================================================================================
class EnttSpotLightData 
{
public:
    ColorRGBA ambient;
    ColorRGBA diffuse;
    ColorRGBA specular;

    Vec3 attenuation;
    float range   = 0.0f;
    float spotExp = 0.0f;    // spot exponent: light intensity fallof (for control the spotlight cone)
    bool bActive;

public:
    inline void SetData(
        const ColorRGBA& inAmbient,
        const ColorRGBA& inDiffuse,
        const ColorRGBA& inSpecular,
        const Vec3& inAttenuation,
        const float inRange,
        const float inSpotExp,
        const bool isActive)
    {
        ambient     = inAmbient;
        diffuse     = inDiffuse;
        specular    = inSpecular;
        attenuation = inAttenuation;
        range       = inRange;
        spotExp     = inSpotExp;
        bActive     = isActive;
    }

    inline EnttSpotLightData GetData() const { return *this; }
};

} // namespace
