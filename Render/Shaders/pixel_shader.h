/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: pixel_shader.h
    Desc:     a wrapper over DirectX11/HLSL pixel shaders

    Created:  05.11.2022 by DimaSkup
\**********************************************************************************/
#pragma once
#include <d3d11.h>

namespace Render
{

class PixelShader
{
public:
    PixelShader();
    ~PixelShader();

    bool LoadPrecompiled(ID3D11Device* pDevice, const char* path);

    bool CompileFromFile(
        ID3D11Device* pDevice,
        const char* path,
        const char* funcName,
        const char* shaderProfile);

    void Shutdown();

    inline ID3D11PixelShader* GetShader() { return pShader_; };

private:
    ID3D11PixelShader* pShader_ = nullptr;
};

} // namespace
