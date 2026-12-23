/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: input_layouts_mgr.h
    Desc:     a manager/container for vertex input layouts

    Created:  11.05.2025 by DimaSkup
\**********************************************************************************/
#pragma once
#include <d3d11.h>
#include <cvector.h>

namespace Render
{

//---------------------------------------------------------
// represents a single vertex input layout
//---------------------------------------------------------
struct VertexInputLayout
{
    char name[32]{'\0'};
    cvector<D3D11_INPUT_ELEMENT_DESC> elems;
};

//---------------------------------------------------------
// class name:  VertexInputLayoutMgr
//---------------------------------------------------------
class VertexInputLayoutMgr
{
public:
    VertexInputLayoutMgr();

    const VertexInputLayout& GetInputLayoutByName(const char* name) const;

private:
    void LoadAndCreateInputLayouts(const char* filePath);

    void ReadLayoutDeclaration(FILE* pFile, VertexInputLayout& layout);

    void PushIntoLayoutElemFloat16(
        VertexInputLayout& layout,
        const D3D11_INPUT_ELEMENT_DESC& initDesc,
        const char* elemSemanticName);

    void ReadInputLayoutElementDesc(char* buf, VertexInputLayout& layout);

public:
    cvector<VertexInputLayout> inputLayouts;
};

} // namespace
