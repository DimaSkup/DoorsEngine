// =================================================================================
// Filename:     ui_ed_cmd.h
// Description:  commands for the editor
// 
// Created:      01.01.25
// =================================================================================
#pragma once

#include "ui_ed_cmd_base.h"

namespace Editor
{

enum eEditorCmdType
{
	INVALID_CMD,

	// model
	CHANGE_ENTITY_POSITION,
	CHANGE_ENTITY_ROTATION,     // set rotation quaternion
	CHANGE_ENTITY_SCALE,

	// sky
	CHANGE_SKY_COLOR_CENTER,    // change the horizon color of the sky gradient
	CHANGE_SKY_COLOR_APEX,      // change the top color of the sky gradient
	CHANGE_SKY_OFFSET,          // change offset of the sky mesh

	// directed light
    CHANGE_DIR_LIGHT_ACTIVATION,
	CHANGE_DIR_LIGHT_AMBIENT,
	CHANGE_DIR_LIGHT_DIFFUSE,
	CHANGE_DIR_LIGHT_SPECULAR,

	// point light
    CHANGE_POINT_LIGHT_ACTIVATION,
	CHANGE_POINT_LIGHT_AMBIENT,
	CHANGE_POINT_LIGHT_DIFFUSE,
	CHANGE_POINT_LIGHT_SPECULAR,
	CHANGE_POINT_LIGHT_ATTENUATION,
	CHANGE_POINT_LIGHT_RANGE,

	// spotlight
    CHANGE_SPOT_LIGHT_ACTIVATION,
	CHANGE_SPOT_LIGHT_AMBIENT,
	CHANGE_SPOT_LIGHT_DIFFUSE,
	CHANGE_SPOT_LIGHT_SPECULAR,
	CHANGE_SPOT_LIGHT_RANGE,           // how far spotlight can lit
	CHANGE_SPOT_LIGHT_ATTENUATION,
	CHANGE_SPOT_LIGHT_SPOT_EXPONENT,   // light intensity fallof (for control the spotlight cone)

    // fog
    CHANGE_FOG_ENABLED,   // enable/disabled the fog on the scene
	CHANGE_FOG_COLOR,
	CHANGE_FOG_START,     // distance where for starts
	CHANGE_FOG_RANGE,     // distance after which the objects are fully fogged

    // collider
    CHANGE_COLLIDER_TYPE,
    CHANGE_COLLIDER_LOCAL_CENTER,
    CHANGE_COLLIDER_LOCAL_BOX_EXTENTS,
    CHANGE_COLLIDER_LOCAL_SPHERE_RADIUS,

    // particles
    CHANGE_PARTICLES_COLOR,
    CHANGE_PARTICLES_EXTERNAL_FORCE,
    CHANGE_PARTICLES_SPAWN_NUM_PER_SECOND,
    CHANGE_PARTICLES_LIFESPAN_MS,
    CHANGE_PARTICLES_MASS,
    CHANGE_PARTICLES_SIZE,
    CHANGE_PARTICLES_FRICTION,   // air resistance

    // model animations (vertex skinning)
    CHANGE_ENTITY_ANIMATION_SKELETON,
    CHANGE_ENTITY_ANIMATION_TYPE,
};

///////////////////////////////////////////////////////////

class CmdChangeVec3 : public CmdBase
{
public:
	CmdChangeVec3(const eEditorCmdType type, const Vec3& vec3)
		: CmdBase(type, vec3) {}
};

///////////////////////////////////////////////////////////

class CmdChangeVec4 : public CmdBase
{
public:
	CmdChangeVec4(const eEditorCmdType type, const Vec4& vec4)
		: CmdBase(type, vec4) {}
};

///////////////////////////////////////////////////////////

class CmdChangeFloat : public CmdBase
{
public:
	CmdChangeFloat(const eEditorCmdType type, const float value)
		: CmdBase(type, value) {}
};

///////////////////////////////////////////////////////////

class CmdChangeColor : public CmdBase
{
public:
	CmdChangeColor(const eEditorCmdType type, const ColorRGB& color)
		: CmdBase(type, color) {}

	CmdChangeColor(const eEditorCmdType type, const ColorRGBA& color)
		: CmdBase(type, color) {}
};

} // namespace
