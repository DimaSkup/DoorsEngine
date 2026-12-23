// =================================================================================
// Filename:     shader.h
// Description:  a wrapper over HLSL shaders
// 
// Created:      24.08.2025  by DimaSkup
// =================================================================================
#pragma once

#include "vertex_shader.h"
#include "geometry_shader.h"
#include "pixel_shader.h"

namespace Render
{

//---------------------------------------------------------
// a container of initial params for shader
//---------------------------------------------------------
struct ShaderInitParams
{
    // if we have any data in path then we want to init this type of shader
    inline bool NeedInitGS() const
    {
        return gsPath[0] != '\0';
    }

    char name[MAX_LEN_SHADER_NAME];     // a name for shader class
    char vsPath[64];                    // path to vertex shader 
    char gsPath[64];                    // path to geometry shader 
    char psPath[64];                    // path to pixel shader
    char shaderModel[4];
    bool runtimeCompilation;            // do we execute runtime compilation of hlsl files?

    D3D11_INPUT_ELEMENT_DESC inputLayoutDesc[32];
    UINT inputLayoutNumElems = 0;
};

//---------------------------------------------------------
// class name:  Shader
//---------------------------------------------------------
class Shader
{
public:
    Shader(ID3D11Device* pDevice, const ShaderID id, const ShaderInitParams& params);

    // restrict copying of this class instance
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
        
    bool HotReload(ID3D11Device* pDevice, const ShaderInitParams& params);

    // getters
    inline ShaderID        GetId()   const { return id_; }
    inline VertexShader*   GetVS()   const { return pVS_; }
    inline PixelShader*    GetPS()   const { return pPS_; }
    inline GeometryShader* GetGS()   const { return pGS_; }

private:
    bool LoadPrecompiled(ID3D11Device* pDevice, const ShaderInitParams& params);
    bool CompileFromFile(ID3D11Device* pDevice, const ShaderInitParams& params);

private:
    ShaderID        id_  = -1;
    VertexShader*   pVS_ = nullptr;
    GeometryShader* pGS_ = nullptr;
    PixelShader*    pPS_ = nullptr;
};

} // namespace
