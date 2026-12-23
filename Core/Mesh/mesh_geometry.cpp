// =================================================================================
// Filename:    MeshGeometry.cpp
// 
// Created:     29.10.24
// =================================================================================
#include <CoreCommon/pch.h>
#include "mesh_geometry.h"
#pragma warning (disable : 4996)


namespace Core
{

static const char ERR_INVALID_MESH_IDX[] = "invalid mesh idx: %d";

//---------------------------------------------------------
// constructor and destructor
//---------------------------------------------------------
MeshGeometry::MeshGeometry() 
{
}

MeshGeometry::~MeshGeometry() 
{
    Shutdown();
}

//---------------------------------------------------------
// move constructor
//---------------------------------------------------------
MeshGeometry::MeshGeometry(MeshGeometry&& rhs) noexcept :
    vb_                 (std::move(rhs.vb_)),
    ib_                 (std::move(rhs.ib_)),
    subsets_            (std::exchange(rhs.subsets_, nullptr)),
    localSpaceMatrices_ (std::exchange(rhs.localSpaceMatrices_, nullptr)),
    numSubsets_         (std::exchange(rhs.numSubsets_, 0))
{
}

//---------------------------------------------------------
// move assignment
//---------------------------------------------------------
MeshGeometry& MeshGeometry::operator=(MeshGeometry&& rhs) noexcept
{
    if (this != &rhs)
    {
        this->Shutdown();
        std::construct_at(this, std::move(rhs));
    }

    return *this;
}


// =================================================================================
//                              PUBLIC METHODS
// =================================================================================
void MeshGeometry::Shutdown()
{
    // release memory
    SafeDeleteArr(subsets_);
    SafeDeleteArr(localSpaceMatrices_);
    numSubsets_ = 0;

    vb_.Shutdown();
    ib_.Shutdown();
}

//---------------------------------------------------------
// Desc:   deep copy of data from the input mesh geometry obj
//---------------------------------------------------------
void MeshGeometry::Copy(
    const Vertex3D* vertices,
    const UINT* indices,
    const int numVertices,
    const int numIndices,
    const MeshGeometry& mesh)
{
    // I just want to be sure that it won't be a pain in my ass someday :)
    assert(vertices);
    assert(indices);
    assert(numVertices > 0);
    assert(numIndices > 0);

    InitVertexBuffer(vertices, numVertices);
    InitIndexBuffer(indices, numIndices);
    SetSubsets(mesh.subsets_, mesh.numSubsets_);
}

//---------------------------------------------------------
// Desc:   allocate memory for subsets data
// Args:   - numSubsets:  how many subsets/sumeshes/meshes we have
//---------------------------------------------------------
bool MeshGeometry::AllocateSubsets(const int numSubsets)
{
    if (numSubsets <= 0)
    {
        LogErr(LOG, "num of meshes must be > 0");
        return false;
    }

    // we already have enough memory; just go out
    if (this->numSubsets_ == numSubsets)
        return true;

    // release memory before allocation
    Shutdown();


    subsets_ = NEW Subset[numSubsets];
    if (!subsets_)
    {
        Shutdown();
        LogErr(LOG, ERR_ALLOC_MEM_FOR, "meshes of model");
        return false;
    }

    localSpaceMatrices_ = NEW DirectX::XMMATRIX[numSubsets];
    if (!localSpaceMatrices_)
    {
        Shutdown();
        LogErr(LOG, ERR_ALLOC_MEM_FOR, "local space matrices of model");
        return false;
    }

    numSubsets_ = numSubsets;

    // setup ID for each subset
    for (int i = 0; i < numSubsets_; ++i)
        subsets_[i].id = i;

    return true;
}

//---------------------------------------------------------
// Desc:   set new subsets (meshes) data
//---------------------------------------------------------
void MeshGeometry::SetSubsets(const Subset* subsets, const int numSubsets)
{
    assert(subsets);
    assert(numSubsets);
    
    AllocateSubsets(numSubsets);
    std::copy(subsets, subsets + numSubsets, subsets_);
}

//---------------------------------------------------------
// Desc:   initialize a vertex buffer with input data
//---------------------------------------------------------
void MeshGeometry::InitVertexBuffer(const Vertex3D* vertices, const int numVertices)
{
    assert(vertices);
    assert(numVertices > 0);

    vb_.Shutdown();
    vb_.Init(vertices, numVertices, !DYNAMIC_BUFFER);
}

//---------------------------------------------------------
// Desc:   initialize an index buffer with input data
//---------------------------------------------------------
void MeshGeometry::InitIndexBuffer(const UINT* indices, int numIndices)
{
    assert(indices);
    assert(numIndices > 0);

    ib_.Shutdown();
    ib_.Init(indices, numIndices, !DYNAMIC_BUFFER);
}

//---------------------------------------------------------
// Desc:   set a name for subset by Id (identifier is the same as subset's idx)
//---------------------------------------------------------
void MeshGeometry::SetSubsetName(const SubsetID meshIdx, const char* inName)
{
    if (meshIdx >= numSubsets_)
    {
        LogErr(LOG, ERR_INVALID_MESH_IDX, (int)meshIdx);
        return;
    }

    if (IsStrEmpty(inName))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return;
    }

    // set new name
    snprintf(subsets_[meshIdx].name, MAX_LEN_MESH_NAME, "%s", inName);
}

//---------------------------------------------------------
// Desc:   setup local space matrix for subset (submesh) by id (its idx)
//---------------------------------------------------------
void MeshGeometry::SetSubsetLSpaceMatrix(const SubsetID meshIdx, const DirectX::XMMATRIX& m)
{
    if (meshIdx >= numSubsets_)
    {
        LogErr(LOG, ERR_INVALID_MESH_IDX, (int)meshIdx);
        return;
    }

    localSpaceMatrices_[meshIdx] = m;
}

//---------------------------------------------------------
// Desc:   setup a material for subset by ID (index)
//---------------------------------------------------------
void MeshGeometry::SetMaterialForSubset(const SubsetID subsetId, const MaterialID matID)
{
    // check input args
    if (subsetId < 0 || subsetId > numSubsets_)
    {
        LogErr(LOG, ERR_INVALID_MESH_IDX, (int)subsetId);
        return;
    }

    if (matID == INVALID_MAT_ID)
    {
        LogErr(LOG, "invalid material ID: %d", (int)matID);
        return;
    }

    subsets_[subsetId].materialId = matID;
}

//---------------------------------------------------------
// Desc:   setup materials for subsets by ID
//---------------------------------------------------------
void MeshGeometry::SetMaterialsForSubsets(
    const SubsetID* subsetsIDs,
    const MaterialID* materialsIDs,
    const size count)
{
    if (!CheckInputParamsForMaterialsSetting(subsetsIDs, materialsIDs, count))
    {
        LogErr(LOG, "invalid input args");
        return;
    }

    for (index i = 0; i < count; ++i)
        subsets_[subsetsIDs[i]].materialId = materialsIDs[i];
}

//---------------------------------------------------------
// Desc:   check if input subsets IDs and materials IDs are valid
//---------------------------------------------------------
bool MeshGeometry::CheckInputParamsForMaterialsSetting(
    const SubsetID* subsetsIDs,
    const MaterialID* materialsIDs,
    const size count)
{
    try
    {
        CAssert::True(subsetsIDs != nullptr,   "input ptr to subsets IDs arr == nullptr");
        CAssert::True(materialsIDs != nullptr, "input ptr to materials IDs arr == nullptr");
        CAssert::True(count > 0,               "input number of elements must be > 0");

        bool isValid = true;
        const uint16_t numSubsets = numSubsets_;

        // check input subsets IDs
        for (index i = 0; i < count; ++i)
            isValid &= (bool)((subsetsIDs[i] >= 0) & (subsetsIDs[i] < numSubsets));

        // check input materials IDs
        for (index i = 0; i < count; ++i)
            isValid &= (materialsIDs[i] != INVALID_MAT_ID);

        return isValid;
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
        return false;
    }
}

} // namespace Core
