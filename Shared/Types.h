// *********************************************************************************
// Filename:     types.h
// Description:  contains some common typedefs and constants for the engine
// 
// Created:      10.07.24
// *********************************************************************************
#pragma once

#include "consts.h"
#include <stdint.h>

using int8              = int8_t;
using uint8             = uint8_t;
using uint16            = uint16_t;
using uint32            = uint32_t;
using uint64            = uint64_t;
using uint              = unsigned int;
using ushort            = unsigned short;
                        
using size              = ptrdiff_t;
using index             = ptrdiff_t;
using UINT              = unsigned int;

using EntityID          = uint32_t;             // ECS entity ID

using SentenceID        = uint32_t;             // UI sentence ID
using SubmeshID         = uint16_t;             // entity/model submesh (subset) ID
using SubsetID          = uint16_t;             // entity/model submesh (subset) ID (wtf?)

// each resource instance (like model, shader, skeleton, etc.) has its own unique ID
using ModelID           = uint32_t;
using MaterialID        = uint32_t;         
using TexID             = uint32_t;
using SkeletonID        = uint32_t;         // for model skinning
using AnimationID       = uint32_t;         // for model skinning
using ShaderID          = uint32_t;
using SoundID           = uint32_t;

// render states related stuff
using RsID              = uint16_t;         // rasterizer state id
using BsID              = uint16_t;         // blending state id
using DssID             = uint16_t;         // depth-stencil state id

using EventID           = uint16_t;


struct EnttName
{
    char name[MAX_LEN_ENTT_NAME]{ '\0' };
};

struct ModelName
{
    char name[MAX_LEN_MODEL_NAME]{ '\0' };
};

// texture name
struct TexName
{
    char name[MAX_LEN_TEX_NAME]{ '\0' };
};

struct ShaderName
{
    char name[MAX_LEN_SHADER_NAME]{ '\0' };
};

struct SoundName
{
    char name[MAX_LEN_SOUND_NAME]{ '\0' };
};

struct RenderStateName
{
    char name[MAX_LEN_RND_STATE_NAME]{ '\0' };
};

struct EventName
{
    char name[MAX_LEN_EVENT_NAME]{ '\0' };
};

// used for registration of C/C++ enumerations in the Lua as a bunch of globals
struct EnumValue
{
    const char* name;
    int         value;
};

//---------------------------------------------------------
// helper defines/structures/enums for skinned data (vertex skinning, animations)
//---------------------------------------------------------
#define MAX_NUM_BONES_PER_VERTEX 4
#define MAX_LEN_ANIMATION_NAME   48
#define MAX_LEN_BONE_NAME        32
#define MAX_LEN_SKELETON_NAME    32

struct AnimationName
{
    char name[MAX_LEN_ANIMATION_NAME]{ '\0' };
};

struct BoneName
{
    char name[MAX_LEN_BONE_NAME]{ '\0' };
};

struct SkeletonName
{
    char name[MAX_LEN_SKELETON_NAME]{ '\0' };
};

//---------------------------------------------------------
// data about intersection of a ray and some geometry
//---------------------------------------------------------
struct IntersectionData
{
    EntityID enttId = 0;                    // intersected entity
    ModelID modelId = 0;                    // intersected model

    // intersected triangle's indices
    uint idxV0 = 0;
    uint idxV1 = 0;
    uint idxV2 = 0;

    float rayOrigX, rayOrigY, rayOrigZ;     // ray origin
    float distToIntersect;                  // distance to the intersection point
    
    float vx0, vy0, vz0;                    // intersected triangle endpoints positions (in world space)
    float vx1, vy1, vz1;
    float vx2, vy2, vz2;

    float px, py, pz;                       // intersection point
    float nx, ny, nz;                       // normal vector of intersected triangle
};

//---------------------------------------------------------
// transformation modes for the selected entity (in the editor)
//---------------------------------------------------------
enum eEnttTransformMode
{
    ENTT_TRANSFORM_NONE         = 0,

    ENTT_TRANSFORM_MOVE         = (1 << 0),     // press G:          grab/move entity (entity slides on the plane which is parallel to the screen)
    ENTT_TRANSFORM_MOVE_X       = (1 << 1),     // press G+X:        move entity only by X-axis
    ENTT_TRANSFORM_MOVE_Y       = (1 << 2),     // press G+Y:        move entity only by Y-axis
    ENTT_TRANSFORM_MOVE_Z       = (1 << 3),     // press G+Z:        move entity only by Z-axis
    ENTT_TRANSFORM_MOVE_XY      = (1 << 4),     // press G+SHIFT+X:  move entity in XY-plane (exclude Z)
    ENTT_TRANSFORM_MOVE_XZ      = (1 << 5),     // press G+SHIFT+Y:  move entity in XZ-plane (exclude Y)
    ENTT_TRANSFORM_MOVE_ZY      = (1 << 6),     // press G+SHIFT+Z:  move entity in ZY-plane (exclude X)
    ENTT_TRANSFORM_ROTATE       = (1 << 7),     // press R:          rotation axis goes through the center of entity and is collinear to the camera's look direction
    ENTT_TRANSFORM_ROTATE_X     = (1 << 8),     // press R+X:        rotate entity around world's X-axis
    ENTT_TRANSFORM_ROTATE_Y     = (1 << 9),     // press R+Y:        rotate entity around world's Y-axis
    ENTT_TRANSFORM_ROTATE_Z     = (1 << 10),    // press R+Z:        rotate entity around world's Z-axis
    ENTT_TRANSFORM_SCALE        = (1 << 11),    // press S:          uniform scaling

    ENTT_TRANSFORM_TRANSLATION = ENTT_TRANSFORM_MOVE |
                                 ENTT_TRANSFORM_MOVE_X |
                                 ENTT_TRANSFORM_MOVE_Y |
                                 ENTT_TRANSFORM_MOVE_Z |
                                 ENTT_TRANSFORM_MOVE_XY |
                                 ENTT_TRANSFORM_MOVE_XZ |
                                 ENTT_TRANSFORM_MOVE_ZY,

    ENTT_TRANSFORM_ROTATION    = ENTT_TRANSFORM_ROTATE |
                                 ENTT_TRANSFORM_ROTATE_X |
                                 ENTT_TRANSFORM_ROTATE_Y |
                                 ENTT_TRANSFORM_ROTATE_Z,

    ENTT_TRANSFORM_ALL         = ENTT_TRANSFORM_TRANSLATION |
                                 ENTT_TRANSFORM_ROTATION |
                                 ENTT_TRANSFORM_SCALE,

    // we render axis only for these modes
    ENTT_TRANSFORM_DRAW_AXIS   = ENTT_TRANSFORM_MOVE_X |
                                 ENTT_TRANSFORM_MOVE_Y |
                                 ENTT_TRANSFORM_MOVE_Z |
                                 ENTT_TRANSFORM_MOVE_XY |
                                 ENTT_TRANSFORM_MOVE_XZ |
                                 ENTT_TRANSFORM_MOVE_ZY |
                                 ENTT_TRANSFORM_ROTATE_X |
                                 ENTT_TRANSFORM_ROTATE_Y |
                                 ENTT_TRANSFORM_ROTATE_Z,
};                     
