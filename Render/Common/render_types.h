// ********************************************************************************
// Filename:     RenderTypes.h
// Description:  some common types for the Render module
// 
// Created:      17.10.24
// ********************************************************************************
#pragma once

#include "material_light_types.h"

#include <mem_helpers.h>
#include <CAssert.h>
#include <Types.h>
#include <log.h>
#include <cvector.h>

#include <d3d11.h>
#include <DirectXMath.h>

#pragma warning (disable : 4996)


namespace Render
{

// =================================================================================
// DEFINES / TYPEDEFS / CONSTANTS
// =================================================================================
using SRV = ID3D11ShaderResourceView;

// =================================================================================
// STRUCTURES
// =================================================================================

//---------------------------------------------------------
// just 2D sprite
//---------------------------------------------------------
struct Sprite2D
{
    SRV* pSRV = nullptr;
    float translucency = 1.0f;
    float left = 0;
    float top = 0;
    float width = 0;
    float height = 0;
};

//---------------------------------------------------------
// 3D decal
//---------------------------------------------------------
struct Decal
{
    float px, py, pz;    // decal center position
    float nx, ny, nz;    // decal normal vector
    float size;
    SRV* pSRV = nullptr;
};

//---------------------------------------------------------
// Desc:   a container for entities materials (its part: textures + render states)
//---------------------------------------------------------
struct MaterialDataForBinding
{
    uint32 properties;                        // bitfild about render states
    SRV*   textures[NUM_TEX_TYPES];   // textures of this material
};

//---------------------------------------------------------
// Desc:   a container for data which is updated each frame
//---------------------------------------------------------
struct PerFrameData
{
    // common data
    DirectX::XMMATRIX toTexSpace;
    DirectX::XMMATRIX shadowTransform;

    // light data
    DirLight*         dirLights   = nullptr;     // directional light sources
    PointLight*       pointLights = nullptr;
    SpotLight*        spotLights  = nullptr;
    int               numDirLights   = 0;        // number of directional light src
    int               numPointLights = 0;
    int               numSpotLights  = 0;

    float             deltaTime      = 0;        // time passed since the previous frame
    float             totalGameTime  = 0;        // time passed since the start of the application

    //-------------------------------------------

    void ResizeLightData(
        const int nDirLights,                    // number of dir lights
        const int nPointLights,
        const int nSpotLights)
    {
        // do we need a reallocation for dir lights?
        if (nDirLights > numDirLights)
        {
            SafeDeleteArr(dirLights);

            dirLights = NEW DirLight[nDirLights];
            if (!dirLights)
            {
                LogErr(LOG, "can't allocate memory for directed lights data buffer");
            }
        }
        numDirLights = nDirLights;


        // do we need a reallocation for point lights?
        if (nPointLights > numPointLights)
        {
            SafeDeleteArr(pointLights);

            pointLights = NEW PointLight[nPointLights];
            if (!pointLights)
            {
                LogErr(LOG, "can't allocate memory for point lights data buffer");
            }
        }
        numPointLights = nPointLights;

        // do we need a reallocation for spot lights?
        if (nSpotLights > numSpotLights)
        {
            SafeDeleteArr(spotLights);

            spotLights = NEW SpotLight[nSpotLights];
            if (!spotLights)
            {
                LogErr(LOG, "can't allocate memory for spotlights data buffer");
            }
        }
        numSpotLights = nSpotLights;
    }
};

//---------------------------------------------------------
// Desc:   a transient data container for the instances buffer
//---------------------------------------------------------
struct InstancesBuf
{
    cvector<DirectX::XMMATRIX> worlds;  
    cvector<MaterialColors>    materials;   // material color data (ambient/diffuse/specular/reflection/etc.)

    void Resize(const vsize newSize)
    {
        worlds.resize(newSize);
        materials.resize(newSize);
    }

    void Clear()
    {
        worlds.clear();
        materials.clear();
    }

    vsize GetSize() const
    {
        assert(worlds.size() == materials.size());
        return worlds.size();
    }
};

//---------------------------------------------------------
// Desc:   a container for subset (mesh) data of the model
//---------------------------------------------------------
struct Subset
{
    uint32  vertexStart = 0;        // start pos of vertex in the common buffer
    uint32  vertexCount = 0;        // how many vertices this subset has
    uint32  indexStart = 0;         // start pos of index in the common buffer
    uint32  indexCount = 0;         // how many indices this subset has
};

//---------------------------------------------------------
// Desc:   a data container for rendering instances (it can be one or multiple meshes)
//---------------------------------------------------------
struct InstanceBatch
{
    // vertex / index buffers
    ID3D11Buffer* pVB;
    ID3D11Buffer* pIB;

    // textures for these instances
    SRV* textures[NUM_TEX_TYPES];

    // mesh metadata
    Subset subset;

    D3D11_PRIMITIVE_TOPOLOGY primTopology;
    ShaderID                 shaderId;           // which shader to use
    uint32                   numInstances;       // how many times this geometry will be rendered as different instances
    UINT                     vertexStride;       // size in bytes of a single vertex
    ModelID                  modelId;            // which model to use
    SubmeshID                subsetId;           // index of model's mesh to use 
   
    // render states
    RsID  rsId;
    BsID  bsId;
    DssID dssId;
};

//---------------------------------------------------------
// instances batch data for depth prepass / shadow map pass
//---------------------------------------------------------
struct InstanceBatchDepth
{
    uint32        numInstances;     // how many times this geometry will be rendered as different instances
    UINT          vertexStride;     // size in bytes of a single vertex
    ModelID       modelId;          // which model to use
    SubmeshID     subsetId;         // index of model's mesh to use 
    ID3D11Buffer* pVB;              // vertex buffer
    ID3D11Buffer* pIB;              // index buffer
    SRV*          pDiffuseTex;
    Subset        subset;           // mesh metadata
};

//---------------------------------------------------------
// Desc:   a data container for the terrain model
//---------------------------------------------------------
struct TerrainInstance
{
    UINT           numVertices   = 0;
    UINT           indexCount    = 0;
    UINT           baseIndex     = 0;
    UINT           baseVertex    = 0;
    UINT           vertexStride  = 0;
    ID3D11Buffer*  pVB           = nullptr;
    ID3D11Buffer*  pIB           = nullptr;
    MaterialColors matColors;
    bool           wantDebug = false;
};

//---------------------------------------------------------
// data used for depth-only rendering
// (used both for shadow map generation and for depth pre-pass from the player's view)
//---------------------------------------------------------
struct RenderCacheDepth
{
    void Clear()
    {
        worlds.clear();
        masked.clear();
        opaque.clear();
    }

    // we will copy this data into GPU's instanced buffer
    cvector<DirectX::XMMATRIX>  worlds;

    // instances
    cvector<InstanceBatchDepth> masked;
    cvector<InstanceBatchDepth> opaque;
};

//---------------------------------------------------------
// data used for color/light rendering (from the player's view)
//---------------------------------------------------------
struct RenderCacheColorPass
{
    void Clear()
    {
        instancesBuf.Clear();
        masked.clear();
        opaque.clear();
        blended.clear();
        translucent.clear();
    }

    // we will copy this data into GPU's instanced buffer
    InstancesBuf           instancesBuf;

    // instances used for color pass
    cvector<InstanceBatch> masked;          // grass, foliage, wireframe, etc.
    cvector<InstanceBatch> opaque;          // fully opaque geometry
    cvector<InstanceBatch> blended;         // blended geometry (add/sub/mul)
    cvector<InstanceBatch> translucent;     // translucent geometry
};

}  // namespace
