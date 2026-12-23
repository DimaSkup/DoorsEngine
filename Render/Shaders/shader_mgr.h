/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: shader_mgr.h
    Desc:     a manager for all the shaders (wrappers over HLSL-shaders)
\**********************************************************************************/
#pragma once

#include "input_layouts_mgr.h"
#include <types.h>
#include <d3d11.h>


namespace Render
{

//-----------------------------------------------
// forward declaration (pointer use only)
//-----------------------------------------------
struct ShaderInitParams;
struct ShadersCommonParams;
class Shader;

//-----------------------------------------------
// class name:  ShaderMgr
//-----------------------------------------------
class ShaderMgr
{
public:
    ShaderMgr();
    ~ShaderMgr();

    bool Init(ID3D11Device* pDevice);
    bool HotReload(ID3D11Device* pDevice);

    // for main color-light rendering pass
    void BindShader (ID3D11DeviceContext* pCtx, Shader* pShader);

    // for depth pre-pass (we need only vertex shader)
    void DepthPrePassBindShaderById  (ID3D11DeviceContext* pCtx, const ShaderID id);
    void DepthPrePassBindShaderByName(ID3D11DeviceContext* pCtx, const char* shaderName);
    void DepthPrePassBindShader      (ID3D11DeviceContext* pCtx, Shader* pShader);

    // getters
    bool        HasShaderById    (const ShaderID id) const;
    Shader*     GetShaderById    (const ShaderID id) const;
    Shader*     GetShaderByName  (const char* name) const;
    ShaderID    GetShaderIdByName(const char* name) const;
    const char* GetShaderNameById(const ShaderID id);

    const cvector<ShaderID>&   GetArrShadersIds() const;
    const cvector<ShaderName>& GetArrShadersNames() const;

    const VertexInputLayoutMgr& GetInputLayoutsMgr() const;

private:
    bool AddShader(ID3D11Device* pDevice,
                   const ShaderInitParams* pInitParams,
                   const ShadersCommonParams* pCommonParams);

    index GetIdxById  (const ShaderID id) const;
    index GetIdxByName(const char* name) const;

private:
    VertexInputLayoutMgr    inputLayoutsMgr_;

    cvector<ShaderID>       ids_;
    cvector<ShaderName>     names_;
    cvector<Shader*>        shaders_;
    cvector<time_t>         modifTimes_;

    ShaderID                lastShaderId_ = 0;
};

//---------------------------------------------------------
// Desc:  return a ref to the manager of vertex input layouts
//---------------------------------------------------------
inline const VertexInputLayoutMgr& ShaderMgr::GetInputLayoutsMgr() const
{
    return inputLayoutsMgr_;
}

//---------------------------------------------------------

inline const cvector<ShaderID>& ShaderMgr::GetArrShadersIds() const
{
    return ids_;
}

//---------------------------------------------------------

inline const cvector<ShaderName>& ShaderMgr::GetArrShadersNames() const
{
    return names_;
}

} // namespace

