// =================================================================================
// Filename:      SkyModel.cpp
// Description:   a class for the sky model (because it is a specific model)
// 
// Created:       23.12.24
// =================================================================================
#include <CoreCommon/pch.h>
#include "sky_model.h"
#pragma warning (disable : 4996)


namespace Core
{

SkyModel::SkyModel()
{
}

SkyModel::~SkyModel()
{
    Shutdown();
}

//---------------------------------------------------------
// Desc:   release memory
//---------------------------------------------------------
void SkyModel::Shutdown()
{
    materialId_ = INVALID_MAT_ID;
    vb_.Shutdown();
    ib_.Shutdown();
}

//---------------------------------------------------------
// Desc:   initialize vertex and index buffers with input data
//---------------------------------------------------------
bool SkyModel::InitBuffers(
    const Vertex3DPos* vertices,
    const USHORT* indices,
    const int numVertices,
    const int numIndices)
{
    assert(vertices);
    assert(indices);
    assert(numVertices > 0);
    assert(numIndices > 0);

    vb_.Init(vertices, numVertices, DYNAMIC_BUFFER);
    ib_.Init(indices, numIndices, DYNAMIC_BUFFER);

    return true;
}

//---------------------------------------------------------
// Desc:   set new name if it is valid or don't change in another case
//---------------------------------------------------------
void SkyModel::SetName(const char* newName)
{
    if (IsStrEmpty(newName))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return;
    }

    snprintf(name_, sizeof(name_), "%s", newName);
}

//---------------------------------------------------------
// Desc:   setup a material for the sky
//---------------------------------------------------------
void SkyModel::SetMaterialId(const MaterialID id)
{
    if (id == INVALID_MAT_ID)
    {
        LogErr(LOG, ERR_INVALID_ID, id);
        return;
    }

    materialId_ = id;
}

} // namespace
