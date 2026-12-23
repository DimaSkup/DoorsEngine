// =================================================================================
// Filename:    MaterialMgr.h
// Description: a manager/storage for all the loaded materials;
//              each unique material has its own ID so we are able
//              to receive material data by its ID;
//
// Created:     25.03.2025 by DimaSkup
// =================================================================================
#pragma once

#include <types.h>
#include "material.h"
#include <cvector.h>

namespace Core
{

class MaterialMgr
{
public:
    MaterialMgr();
    ~MaterialMgr();

    void Init(const char* materialsAssetsFilepath);

    // adders/setters
    Material& AddMaterial(const char* matName);

    bool SetMatTexture(const MaterialID matId, const TexID texId, const uint texType);

    bool SetMatColors(
        const MaterialID id,
        const Vec4& ambient,
        const Vec4& diffuse,
        const Vec4& specular,
        const Vec4& reflect);

    // getters
    Material&  GetMatById       (const MaterialID id);
    Material&  GetMatByName     (const char* name);
    Material&  GetMatByIdx      (const index idx);

    void       GetMaterialsByIds(const MaterialID* ids, const size numMaterials, cvector<Material>& outMaterials);

    MaterialID GetMatIdByName   (const char* name) const;
    MaterialID GetMatIdByIdx    (const index idx) const;

    size GetNumMaterials() const { return materials_.size(); }

private:
    cvector<MaterialID> ids_;
    cvector<Material>   materials_;

    static MaterialMgr* pInstance_;
    static MaterialID   lastMaterialID_;
};


// =================================================================================
// Declare a global instance of the material manager
// =================================================================================
extern MaterialMgr g_MaterialMgr;

} // namespace Core
