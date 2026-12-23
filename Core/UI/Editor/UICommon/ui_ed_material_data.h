//=============================================================================
// Desc:  just a container for material's data to use it in the editor
//        (mainly in the material browser)
//=============================================================================
#pragma once

#include <types.h>
#include <math/vec4.h>

namespace Editor
{

struct MaterialData
{
    MaterialID matId    = INVALID_MAT_ID;
    ShaderID   shaderId = INVALID_SHADER_ID;     // shader which is used to render this material

    //char matName[MAX_LEN_MAT_NAME];

    Vec4 ambient  = { 1,1,1,1 };
    Vec4 diffuse  = { 1,1,1,1 };
    Vec4 specular = { 0,0,0,1 };                 // w-component is a specular power
    Vec4 reflect  = { .5f, .5f, .5f, 1 };

    TexID textureIDs[NUM_TEX_TYPES]{ INVALID_TEX_ID };

    RsID  currRsId = 0;      // current raster state of this material
    BsID  currBsId = 0;      // current blend state of this material
    DssID currDssId = 0;     // current depth-stencil state of this material
};

} // namespace
