/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: input_layouts_mgr.cpp
    Desc:     a manager/container for vertex input layouts

    Created:  11.05.2025 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "input_layouts_mgr.h"
#pragma warning (disable : 4996)

namespace Render
{

//---------------------------------------------------------
// Desc:  just default constructor
//---------------------------------------------------------
VertexInputLayoutMgr::VertexInputLayoutMgr()
{
    inputLayouts.reserve(32);
    LoadAndCreateInputLayouts("data/shaders/input_layouts.cfg");
    inputLayouts.shrink_to_fit();
}

//---------------------------------------------------------
// Desc:  return a ref to vertex input layout by its name
//        or return InputLayout by idx 0 if there is no such name
//---------------------------------------------------------
const VertexInputLayout& VertexInputLayoutMgr::GetInputLayoutByName(const char* name) const
{
    // check input name
    if (!name || name[0] == '\0')
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return inputLayouts[0];
    }

    // find a layout by name
    for (const VertexInputLayout& layout : inputLayouts)
    {
        if (strcmp(layout.name, name) == 0)
            return layout;
    }

    LogErr(LOG, "no input layout by name: %s", name);
    return inputLayouts[0];
}

//---------------------------------------------------------
// Desc:  load declarations of vertex input layouts from file
//        and create these layouts
//---------------------------------------------------------
void VertexInputLayoutMgr::LoadAndCreateInputLayouts(const char* filePath)
{
    assert(filePath && filePath[0] != '\0');

    FILE* fp = fopen(filePath, "r");
    if (!fp)
    {
        LogFatal(LOG, ERR_OPEN_FILE, filePath);
    }

    int count = 0;
    char buf[128];

    while (fgets(buf, sizeof(buf), fp))
    {
        // skip comments and new lines
        if (buf[0] == ';' || buf[0] == '\n')
            continue;

        // expect to read a beginning of layout declaration
        if (strncmp(buf, "layout", 6) != 0)
            continue;

        // push an empty input layout
        inputLayouts.push_back(VertexInputLayout());
        VertexInputLayout& layout = inputLayouts.back();

        // get layout name (semantic name)
        count = sscanf(buf, "layout \"%s", layout.name);
        assert(count == 1);

        // skip last quote (") symbol in the name
        layout.name[strlen(layout.name)-1] = '\0';

        ReadLayoutDeclaration(fp, layout);
        layout.elems.shrink_to_fit();
    }

    fclose(fp);
}

//---------------------------------------------------------
// define DXGI_FORMAT by input string
//---------------------------------------------------------
DXGI_FORMAT GetFormatDXGI(const char* fmt)
{
    assert(fmt && fmt[0] != '\0');

    // if we have some "custom" format:
    // FLOAT, FLOAT2, FLOAT3, FLOAT4, FLOAT16(for matrices)
    if (fmt[0] == 'F')
    {
        if (strcmp(fmt, "FLOAT") == 0)      return DXGI_FORMAT_R32_FLOAT;
        if (strcmp(fmt, "FLOAT2") == 0)     return DXGI_FORMAT_R32G32_FLOAT;
        if (strcmp(fmt, "FLOAT3") == 0)     return DXGI_FORMAT_R32G32B32_FLOAT;
        if (strcmp(fmt, "FLOAT4") == 0)     return DXGI_FORMAT_R32G32B32A32_FLOAT;
        if (strcmp(fmt, "FLOAT16") == 0)    return DXGI_FORMAT_R32G32B32A32_FLOAT;
    }

    // we have exact DXGI format
    else
    {
        if (strcmp(fmt, "R8G8B8A8_UINT") == 0)      return DXGI_FORMAT_R8G8B8A8_UINT;
        if (strcmp(fmt, "R8G8B8A8_UNORM") == 0)     return DXGI_FORMAT_R8G8B8A8_UNORM;
        if (strcmp(fmt, "R32_UINT") == 0)           return DXGI_FORMAT_R32_UINT;
        if (strcmp(fmt, "R32G32B32A32_UINT") == 0)  return DXGI_FORMAT_R32G32B32A32_UINT;
    }

    return DXGI_FORMAT_UNKNOWN;
}

//---------------------------------------------------------
// read from file a declaration of a single vertex input layout 
//---------------------------------------------------------
void VertexInputLayoutMgr::ReadLayoutDeclaration(FILE* fp, VertexInputLayout& layout)
{
    assert(fp);

    char buf[128]{'\0'};

    while (fgets(buf, sizeof(buf), fp))
    {
        // if we finished reading a declaration of this input layout
        if (buf[0] == '}')
            return;

        // skip comments and new lines
        if (buf[0] == ';' || buf[0] == '\n')
            continue;

        // read in a new element
        if (buf[0] == '\t' && buf[1] == '{')
        {
            ReadInputLayoutElementDesc(buf, layout);
            continue;
        }

        LogFatal(LOG, "SOMETHING IS WRONG WITH YOUR INPUT LAYOUT (check its declaration in file): %s", layout.name);
    }
}

//---------------------------------------------------------
// push into the input layout an "element" which consists of 16 floats
// (it may be matrix, material colors, or something else)
//---------------------------------------------------------
void VertexInputLayoutMgr::PushIntoLayoutElemFloat16(
    VertexInputLayout& layout,
    const D3D11_INPUT_ELEMENT_DESC& initDesc,
    const char* elemSemanticName)
{
    // alloc mem for semantic name so each element's SemanticName will point at this data
    const char* semanticName = new char[strlen(elemSemanticName) + 1] {'\0'};
    strcpy((char*)semanticName, elemSemanticName);

    // add elements into the input layout
    for (UINT i = 0; i < 4; ++i)
    {
        layout.elems.push_back(initDesc);
        D3D11_INPUT_ELEMENT_DESC& desc = layout.elems.back();

        // setup a description
        desc.SemanticName = semanticName;
        desc.SemanticIndex = i;
    }
}

//---------------------------------------------------------
// parse a single input layout description from input buffer
// and push it into in-out layout
//---------------------------------------------------------
void VertexInputLayoutMgr::ReadInputLayoutElementDesc(char* buf, VertexInputLayout& layout)
{
    assert(buf && buf[0] != '\0');

    char* token             = NULL;
    char* semanticName      = NULL;
    char* format            = NULL;
    char* alignedByteOffset = NULL;
    char* inputSlotClass    = NULL;

    D3D11_INPUT_ELEMENT_DESC desc;
    memset(&desc, 0, sizeof(desc));

    //
    // read in description fields:
    //

    // 1. semantic name:
    // (buf+2 to skip '\t' and '{' at the beginning)
    semanticName = strtok(buf+2, ", ");

    // 2. semantic index:
    token = strtok(NULL, ", ");
    desc.SemanticIndex = atoi(token);

    // 3. format:
    format = strtok(NULL, ", ");
    desc.Format = GetFormatDXGI(format);

    // 4. input slot:
    token = strtok(NULL, ", ");
    desc.InputSlot = atoi(token);

    // 5. aligned byte offset 
    alignedByteOffset = strtok(NULL, ", ");
    if (strcmp(alignedByteOffset, "append") == 0)
        desc.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
    else
        desc.AlignedByteOffset = atoi(alignedByteOffset);

    // 6. input slot class
    inputSlotClass = strtok(NULL, ", ");

    if (strcmp(inputSlotClass, "per_vertex") == 0)
        desc.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

    else if (strcmp(inputSlotClass, "per_instance") == 0)
        desc.InputSlotClass = D3D11_INPUT_PER_INSTANCE_DATA;

    else
        LogErr(LOG, "unknown InputSlotClass value: %s", inputSlotClass);

    // 7. instance data step rate:
    token = strtok(NULL, " ");
    desc.InstanceDataStepRate = atoi(token);

    //----------------------------------------

    // push an "element" which consists of 16 floats
    // (so there will be 4 separate elements:
    // it may be a matrix, material colors, or something else)
    if (strcmp(format, "FLOAT16") == 0)
        PushIntoLayoutElemFloat16(layout, desc, semanticName);

    // we have a single element so push it into the layout
    else
    {
        desc.SemanticName = new char[strlen(semanticName) + 1] {'\0'};
        strcpy((char*)desc.SemanticName, semanticName);

        // push a single element into the layout
        layout.elems.push_back(desc);
    }
}

} // namespace
