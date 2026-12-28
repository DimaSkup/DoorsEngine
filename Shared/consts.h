/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: consts.h
    Desc:     a bunch of constants values used everywhere

    Created:  01.08.2026 by DimaSkup
\**********************************************************************************/
#pragma once

//
// common constants
//
constexpr int        INVALID_ENTT_ID             = 0;
constexpr int        INVALID_MODEL_ID            = 0;
constexpr int        INVALID_MAT_ID              = 0;        // invalid material id
constexpr int        INVALID_TEX_ID              = 0;        // invalid texture id
constexpr int        INVALID_SHADER_ID           = 0;
constexpr int        INVALID_SOUND_ID            = 0;
constexpr int        INVALID_EVENT_ID            = 0;
constexpr int        INVALID_SKELETON_ID         = 0;        // animation skeleton
constexpr int        INVALID_ANIM_ID             = -1;
                                                 
constexpr int        NUM_TEX_TYPES               = 21;       // limit of textures per mesh
                                                 
constexpr int        MAX_LEN_MESH_NAME           = 32;       // max length for a model subset's (mesh) name
constexpr int        MAX_LEN_ENTT_NAME           = 32;
constexpr int        MAX_LEN_MODEL_NAME          = 32;       // limit for the model's name length
constexpr int        MAX_LEN_TEX_NAME            = 32;       // limit for the texture's name length
constexpr int        MAX_LEN_MAT_NAME            = 32;       // limit for the material's name length
constexpr int        MAX_LEN_SHADER_NAME         = 32;
constexpr int        MAX_LEN_SKY_MODEL_NAME      = 16;
constexpr int        MAX_LEN_SOUND_NAME          = 32;
constexpr int        MAX_LEN_RND_STATE_NAME      = 32;
constexpr int        MAX_LEN_EVENT_NAME          = 32;
constexpr int        MAX_LEN_EVENT_LISTENER_NAME = 32;  // name of LUA-function

constexpr int        MAX_NUM_POST_EFFECTS = 8;          // maximal number of post effects that can be applied at the same time

constexpr int        MAX_NUM_BONES_PER_CHARACTER = 192;

// light constants (max number of light sources per scene)
constexpr int MAX_NUM_DIRECTED_LIGHTS = 3;
constexpr int MAX_NUM_POINT_LIGHTS    = 20;
constexpr int MAX_NUM_SPOT_LIGHTS     = 20;

// distances to near and far planes (used for internal frame buffers)
constexpr float INTERNAL_FRAME_BUF_NEAR_Z = 0.01f;
constexpr float INTERNAL_FRAME_BUF_FAR_Z  = 1000.0f;

//---------------------------------------------------------
// debug constants
//---------------------------------------------------------
constexpr int MAX_DBG_LINES_2D         = 8;
constexpr int MAX_DBG_LINES_3D         = 16;

constexpr int NUM_DBG_LINES_IN_FRUSTUM = 12;

constexpr int NUM_DBG_AABB_VERTICES    = 8;
constexpr int NUM_DBG_AABB_INDICES     = 24;                      // 12 lines, 2 indices per each
constexpr int NUM_DBG_CIRCLE_VERTICES  = 36;
constexpr int NUM_DBG_SPHERE_VERTICES  = NUM_DBG_CIRCLE_VERTICES * 3; // consists of 3 circles
constexpr int NUM_DBG_SPHERE_INDICES   = NUM_DBG_CIRCLE_VERTICES * 6;
constexpr int NUM_VERTS_DBG_LINES_VB   = NUM_DBG_AABB_VERTICES + NUM_DBG_SPHERE_VERTICES;    // size of vertex buffer for debug lines
constexpr int NUM_INDEX_DBG_LINES_IB   = NUM_DBG_AABB_INDICES + NUM_DBG_SPHERE_INDICES;      // size of index buffer for debug lines
constexpr int NUM_DBG_GEOM_INSTANCES   = 128;   // size of the instanced buffer for debug shapes

constexpr bool DYNAMIC_BUFFER = true;

//
// localization
//
#define ENGINE_NAME "DoorsEngine\\"
#define DEFAULT_LOCALE "ua"

static const char* AVAIL_LOCALES[] = { "en", "ru", "ua" };

//
// errors
//
static const char ERR_INVALID_FILE[]            = "you've opened a wrong file";
static const char ERR_INVALID_ID[]              = "invalid id: %u";
static const char ERR_EMPTY_NAME[]              = "empty name";
static const char ERR_EMPTY_PATH[]              = "empty path";
static const char ERR_OPEN_FILE[]               = "can't open a file: %s";
static const char ERR_EMPTY_STR[]               = "empty str";
static const char ERR_EMPTY_KEY[]               = "empty key";
static const char ERR_NO_ENTT_BY_NAME[]         = "no entt by name: %s";
static const char ERR_ALLOC_MEM[]               = "can't allocate memory";
static const char ERR_ALLOC_MEM_FOR[]           = "can't allocate memory for: %s";
static const char ERR_NO_RESOURCE_BY_ID[]       = "no resource by id: %d";
static const char ERR_NO_RESOURCE_BY_NAME[]     = "no resource by name: %s";
static const char ERR_RECORD_ALREADY_EXIST[]    = "there is already a record for entt by id: %u";

//
// paths ( Rel - relative )
//
static const char g_RelPathExtModelsDir[]   = "data/models/ext/";      // external models (.obj, .blend, .fbx, etc.)
static const char g_RelPathAssetsDir[]      = "data/models/assets/";   // assets (models in the internal format: .de3d)
static const char g_RelPathShadersDir[]     = "data/shaders/";
static const char g_RelPathSoundsDir[]      = "data/sounds/";

static const char g_RelPathTexDir[]         = "data/textures/";
static const char g_RelPathUIDataDir[]      = "data/ui/";
static const char g_RelPathAudioDir[]       = "data/audio/";
static const char g_RelPathShadersCfg[]     = "data/shaders/shaders.cfg";
