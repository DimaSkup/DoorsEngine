// =================================================================================
// Filename:   MaterialMgr.cpp
//
// Created:    25.03.2025 by DimaSkup
// =================================================================================
#include <CoreCommon/pch.h>
#include "material_mgr.h"
#include <Mesh/material_reader.h>

namespace Core
{

// init a global instance of the material manager
MaterialMgr g_MaterialMgr;

// setup some static fields
MaterialMgr* MaterialMgr::pInstance_ = nullptr;

// since we already have an "invalid" material by ID == 0 we start from 1
MaterialID   MaterialMgr::lastMaterialID_ = 1;

// static array of indices for internal purposes
static cvector<index> s_Idxs;

#define DEFAULT_SHADER_ID 3
#define INITIAL_NUM_MATERIALS 128


//---------------------------------------------------------
// default constructor
//---------------------------------------------------------
MaterialMgr::MaterialMgr()
{
    LogDbg(LOG, "creation of the MaterialMgr");

    if (pInstance_ != nullptr)
        LogFatal(LOG, "you can create only one instance of the MaterialMgr");

    pInstance_ = this;
    ids_.reserve(INITIAL_NUM_MATERIALS);
    materials_.reserve(INITIAL_NUM_MATERIALS);
}

//---------------------------------------------------------
// Desc:   just destructor
//---------------------------------------------------------
MaterialMgr::~MaterialMgr()
{
    LogMsg(LOG, "is destroyed");
}

//---------------------------------------------------------
// Desc:  1. add and setup a material which serve us as default/invalid
//
//        for instance: we try to get a material by wrong ID/name
//                      so in this case we return the default/invalid material
//
//        2. load materials from a file by filepath
//---------------------------------------------------------
void MaterialMgr::Init(const char* filepath)
{
    assert(filepath && filepath[0] != '\0');
    assert((ids_.size() == 0) && (materials_.size() == 0) && "wtf? manager is expected to be empty!");

    ids_.push_back(INVALID_MAT_ID);
    materials_.push_back(Material("invalid"));

    Material& invalidMat = materials_.back();
    invalidMat.shaderId = INVALID_SHADER_ID;
    invalidMat.rsId = 0;
    invalidMat.bsId = 0;
    invalidMat.dssId = 0;
    invalidMat.alphaClip = false;
    invalidMat.SetTexture(TEX_TYPE_DIFFUSE, INVALID_TEX_ID);


    const TimePoint start = g_Timer.GetTimePoint();
    MaterialReader matReader;
    matReader.Read(filepath);

    // calc the duration of the whole process of materials loading
    SetConsoleColor(MAGENTA);
    LogMsg("Materials loading took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:   add a new EMPTY material
// Args:   - matName:      each material must have its unique name
// Ret:    a ref to the added material
//---------------------------------------------------------
Material& MaterialMgr::AddMaterial(const char* matName)
{
    if (!matName || matName[0] == '\0')
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return materials_[INVALID_MAT_ID];
    }

    // generate a new id
    const MaterialID id = lastMaterialID_;
    ++lastMaterialID_;

    ids_.push_back(id);
    materials_.push_back(Material(matName));

    Material& newMat = materials_.back();
    newMat.id = id;
    newMat.shaderId = DEFAULT_SHADER_ID;

    return newMat;
}

//---------------------------------------------------------
// Desc:  bind a texture to material at a particular texture slot by texType
//---------------------------------------------------------
bool MaterialMgr::SetMatTexture(
    const MaterialID matId,
    const TexID texId,
    const uint texType)
{
    Material& mat = GetMatById(matId);

    if (mat.id == INVALID_MAT_ID || texType >= NUM_TEX_TYPES)
        return false;

    mat.SetTexture((eTexType)texType, texId);
    return true;
}

//---------------------------------------------------------
// Desc:   setup color properties for material by ID
//---------------------------------------------------------
bool MaterialMgr::SetMatColors(
    const MaterialID id,
    const Vec4& ambient,
    const Vec4& diffuse,
    const Vec4& specular,
    const Vec4& reflect)
{
    Material& mat = GetMatById(id);

    if (mat.id == INVALID_MAT_ID)
        return false;

    mat.ambient  = ambient;
    mat.diffuse  = diffuse;
    mat.specular = specular;
    mat.reflect  = reflect;

    return true;
}

//---------------------------------------------------------
// Desc:   get a material by input id
//---------------------------------------------------------
Material& MaterialMgr::GetMatById(const MaterialID id)
{
    const index idx = ids_.get_idx(id);

    if (!ids_.is_valid_index(idx))
        return materials_[0];

    return materials_[idx];
}

//---------------------------------------------------------
// Desc:   find a material by input name
//---------------------------------------------------------
Material& MaterialMgr::GetMatByName(const char* name)
{
    if (IsStrEmpty(name))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return materials_[INVALID_MAT_ID];
    }

    // find a material by name
    for (Material& mat : materials_)
    {
        if (strcmp(mat.name, name) == 0)
            return mat;
    }

    LogErr(LOG, "no material by name: %s", name);
    return materials_[INVALID_MAT_ID];
}

//---------------------------------------------------------
// Desc:  return a material by exact index
//---------------------------------------------------------
Material& MaterialMgr::GetMatByIdx(const index idx)
{
    if (idx >= 0 && idx < materials_.size())
        return materials_[idx];

    LogErr(LOG, "no material by idx: %d", idx);
    return materials_[INVALID_MAT_ID];
}

//---------------------------------------------------------
// Desc:   get an array of material by input identifiers
// Args:   - ids:      arr of identifiers
//         - numMats:  how many materials we want to get
//         - outMats:  output array of materials
//---------------------------------------------------------
void MaterialMgr::GetMaterialsByIds(
    const MaterialID* ids,
    const size numMats,
    cvector<Material>& outMats)
{
    if (numMats <= 0)
    {
        LogErr(LOG, "number of materials must be > 0");
        return;
    }
    if (!ids)
    {
        // out: arr of empty materials
        outMats.resize(numMats, Material());
        LogErr(LOG, "a ptr to materials IDs arr == nullptr");
        return;
    }


    // get idxs to materials data by its ids
    ids_.get_idxs(ids, numMats, s_Idxs);

    // get materials by idxs
    outMats.resize(numMats);

    for (index i = 0; i < numMats; ++i)
        outMats[i] = materials_[s_Idxs[i]];
}

//---------------------------------------------------------
// Desc:   find a material identifier by input name
// Ret:    a material ID or 0 if there is no such material
//---------------------------------------------------------
MaterialID MaterialMgr::GetMatIdByName(const char* name) const
{
    if (IsStrEmpty(name))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return INVALID_MAT_ID;
    }

    for (index i = 0; i < materials_.size(); ++i)
    {
        if (strcmp(materials_[i].name, name) == 0)
            return ids_[i];
    }

    return INVALID_MAT_ID;
}

//---------------------------------------------------------
// Desc:   find a material identifier by input index
// Ret:    a material identifier (is 0 if input idx is invalid)
//---------------------------------------------------------
MaterialID MaterialMgr::GetMatIdByIdx(const index idx) const
{
    const bool isValid = ((idx > 0) && (idx < ids_.size()));
    return ids_[idx * isValid];
}

} // namespace Core
