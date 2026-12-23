/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: model_loader.cpp

    Created:  19.10.2025  by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "model_loader.h"
#include "model.h"
#include <Mesh/material_mgr.h>
#include <Mesh/material_reader.h>

namespace Core
{

//---------------------------------------------------------
// helpers forward declaration
//---------------------------------------------------------
void ReadHeaderAndAllocMem(FILE* fp, Model& model);
void ReadMaterials        (FILE* fp, Model& model, const char* path);
void ReadSubsets          (FILE* fp, Model& model);
void ReadAABBs            (FILE* fp, Model& model);
void ReadVertices         (FILE* fp, Model& model);
void ReadIndices          (FILE* fp, Model& model);


//---------------------------------------------------------
// Desc:   init input model with data loaded from file
//---------------------------------------------------------
bool ModelLoader::Load(const char* filepath, Model* pModel)
{
    assert(filepath && filepath[0] != '\0');
    assert(pModel);

    // open file for reading
    char path[512]{ '\0' };
    strcat(path, g_RelPathAssetsDir);
    strcat(path, filepath);

    FILE* fp = fopen(path, "rb");
    if (!fp)
    {
        LogErr(LOG, ERR_OPEN_FILE, path);
        return false;
    }

    LogMsg(LOG, "load model: %s", filepath);

    ReadHeaderAndAllocMem(fp, *pModel);
    ReadMaterials        (fp, *pModel, path);
    ReadSubsets          (fp, *pModel);
    ReadAABBs            (fp, *pModel);
    ReadVertices         (fp, *pModel);
    ReadIndices          (fp, *pModel);

    fclose(fp);
    return true;
}

//---------------------------------------------------------
// Desc:   read common params for this model
//         and allocate memory for model's vertices, indices, and meshes (subsets)
//---------------------------------------------------------
void ReadHeaderAndAllocMem(FILE* fp, Model& model)
{
    assert(fp);

    int numVertices, numIndices, numSubsets;

    // skip chunk/block header
    fscanf(fp, "%s", g_String);

    fscanf(fp, "\nName: %s", g_String);
    model.SetName(g_String);

    fscanf(fp, "\nMeshes:   %d", &numSubsets);
    fscanf(fp, "\nVertices: %d", &numVertices);
    fscanf(fp, "\nIndices:  %d", &numIndices);
    fscanf(fp, "\n\n");

    // allocate memory for the model and some temp data
    model.AllocMem(numVertices, numIndices, numSubsets);
}

//---------------------------------------------------------
// Desc:   load materials from file and bind them to this model
//---------------------------------------------------------
void ReadMaterials(FILE* fp, Model& model, const char* relFilePath)
{
    assert(fp);
    assert(relFilePath && relFilePath[0] != '\0');

    char relMatFilePath[256]{ '\0' };
    char matFileName[128]{'\0'};
    char matName[MAX_LEN_MAT_NAME]{ '\0' };
    int meshIdx = 0;
    int numMats = 0;
    int count = 0;

    // skip chunk/block header
    fgets(g_String, sizeof(g_String), fp);
    
    count = fscanf(fp, "MatFile: %s\n", matFileName);
    assert(count == 1);

    // generate a relative path to the materials file
    FileSys::GetParentPath(relFilePath, relMatFilePath);
    strcat(relMatFilePath, matFileName);

    // read materials from file and add them into the material manager
    MaterialReader matReader;
    matReader.Read(relMatFilePath);

    // setup material ID for each subset (mesh)
    count = fscanf(fp, "NumMaterials: %d\n", &numMats);
    assert(count == 1);

    Subset* subsets = model.GetSubsets();

    for (int i = 0; i < numMats; ++i)
    {
        count = fscanf(fp, "Subset%d_MatName: %s\n", &meshIdx, matName);
        assert(count == 2);

        subsets[i].materialId = g_MaterialMgr.GetMatIdByName(matName);
    }

    fscanf(fp, "\n\n");
}

//---------------------------------------------------------
// read in each subset (mesh) data of this model
//---------------------------------------------------------
void ReadSubsets(FILE* fp, Model& model)
{
    assert(fp);

    // skip block comment
    int c;
    while ((c = fgetc(fp)) != EOF && c != '\n')
        continue;

    Subset* subsets = model.GetSubsets();

    for (int i = 0; i < model.GetNumSubsets(); ++i)
    {
        fscanf(fp, "\nSubsetID: %"    SCNu16, &subsets[i].id);
        fscanf(fp, "\nVertexStart: %" SCNu32, &subsets[i].vertexStart);
        fscanf(fp, "\nVertexCount: %" SCNu32, &subsets[i].vertexCount);
        fscanf(fp, "\nIndexStart: %"  SCNu32, &subsets[i].indexStart);
        fscanf(fp, "\nIndexCount: %"  SCNu32, &subsets[i].indexCount);
        fscanf(fp, "\nName: %s",              subsets[i].name);
        fscanf(fp, "\n");
    }
}

//---------------------------------------------------------
// Desc:   read AABB for the whole model and for each mesh
//---------------------------------------------------------
void ReadAABBs(FILE* fp, Model& model)
{
    assert(fp);

    // skip block comment
    int sym;
    while ((sym = fgetc(fp)) != EOF && sym != '\n')
        continue;

    // center, extents
    DirectX::XMFLOAT3 c;
    DirectX::XMFLOAT3 e;

    // read model's local AABB
    int count = fscanf(fp, "Model: %f %f %f %f %f %f\n", &c.x, &c.y, &c.z, &e.x, &e.y, &e.z);
    assert(count == 6);
    model.SetModelAABB(DirectX::BoundingBox(c, e));


    // setup model's local bounding sphere
    DirectX::BoundingSphere sphere;
    DirectX::BoundingSphere::CreateFromBoundingBox(sphere, model.GetModelAABB());
    model.SetModelBoundSphere(sphere);


    // read AABB for each subset (mesh)
    for (int i = 0; i < model.GetNumSubsets(); ++i)
    {
        int idx = 0;
        count = fscanf(fp, "Subset_%d: %f %f %f %f %f %f\n", &idx, &c.x, &c.y, &c.z, &e.x, &e.y, &e.z);

        assert(count == 7 && "invalid count of data elements");
        assert(idx == i   && "read data for invalid subset");

        model.SetSubsetAABB(i, DirectX::BoundingBox(c, e));
    }
    fscanf(fp, "\n");
}

//---------------------------------------------------------
// Desc:   read in vertices in binary representation
//---------------------------------------------------------
void ReadVertices(FILE* fp, Model& model)
{
    assert(fp);

    // skip block comment
    int c;
    while ((c = fgetc(fp)) != EOF && c != '\n')
        continue;

    Vertex3D* verts = model.GetVertices();
    const int numVerts = model.GetNumVertices();

    if (fread(verts, sizeof(Vertex3D), numVerts, fp) != numVerts)
    {
        assert(!IsStrEmpty(model.GetName()));
        LogErr(LOG, "can't read vertices for model: %s", model.GetName());
    }
}

//---------------------------------------------------------
// Desc:   read in indices in binary representation
//---------------------------------------------------------
void ReadIndices(FILE* fp, Model& model)
{
    assert(fp);

    fscanf(fp, "%s\n", g_String);     // skip chunk/block header

    UINT*  indices = model.GetIndices();
    const int numIndices = model.GetNumIndices();

    if (fread(indices, sizeof(UINT), numIndices, fp) != numIndices)
    {
        assert(!IsStrEmpty(model.GetName()));
        LogErr(LOG, "can't read indices for model: %s", model.GetName());
    }
}

} // namespace
