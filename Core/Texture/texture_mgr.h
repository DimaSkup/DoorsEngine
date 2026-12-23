// =================================================================================
// Filename:      TextureMgr.h
// Description:   a manager for work with textures: 
//                when we ask for the texture for the first time we initialize it from 
//                the file and store it in the manager so later it'll be faster to just copy it
//                but not to read it from the file anew.
//                 
// Created:       06.06.23
// =================================================================================
#pragma once

#include "texture.h"

#include <cvector.h>
#include <d3d11.h>
#include <string>


namespace Core
{

class TextureMgr
{
public:
    // typedefs and constants
    using SRV = ID3D11ShaderResourceView;
    //const TexID TEX_ID_UNLOADED = 0;
    //const TexID TEX_ID_UNHANDLED = 1;

public:
    TextureMgr();
    ~TextureMgr();

    // restrict shallow copying
    TextureMgr(const TextureMgr&) = delete;
    TextureMgr& operator=(const TextureMgr&) = delete;

    void PrintDump() const;

    void Init(const char* filepath);

    TexID CreateTextureFromRawData(
        const char* name,
        const uint8* data,
        const uint width,
        const uint height,
        const int bpp,
        const bool mipMapped);

    void RecreateTextureFromRawData(
        const char* name,
        const uint8* data,
        const uint width,
        const uint height,
        const int bpp,
        const bool mipMapped,
        Texture& inOutTex);

    TexID LoadTextureArray(
        const char* textureObjName,
        const std::string* texturePaths,
        const size numTextures,
        const DXGI_FORMAT format);

    bool         ReloadFromFile (const TexID id, const char* path);
    TexID        Add            (const char* name, Texture&& tex);
    TexID        LoadFromFile   (const char* name, const char* path);
    TexID        CreateCubeMap  (const char* name, const CubeMapInitParams& params);
    TexID        CreateWithColor(const Color& textureColor);
    
	// getters...
    Texture&     GetTexById     (const TexID id);
    Texture*     GetTexPtrById  (const TexID id);
    Texture&     GetTexByName   (const char* name);
    Texture*     GetTexPtrByName(const char* name);
    void         SetTexName     (const TexID id, const char* inName);

    const char*  GetTexTypeName     (const uint texType) const;
    const char** GetTexTypesNames   (void)               const;
    const uint   GetNumTexTypesNames(void)               const;

    TexID        GetTexIdByName     (const char* name);
    TexID        GetTexIdByIdx      (const index idx)    const;


    SRV* GetTexSRV(const TexID texId);
    SRV* GetTexSRV(const char* texName);

    void GetTexSRVs(
        const TexID* texIds,
        const size numTex,
        ID3D11ShaderResourceView** outSRVs);

    const ID3D11ShaderResourceView** GetAllShaderResourceViews();
    size                             GetNumShaderResourceViews() const;

	
private:
    index GetIdx(const TexID id) const;
    index GetIdx(const char* name) const;

    int  GenId          (void);
    bool IsTexNameUnique(const char* texName) const;

private:
    static TexID         lastTexID_;

    cvector<TexID>       ids_;                 // SORTED array of unique IDs
    cvector<SRV*>        shaderResourceViews_;
    cvector<TexName>     names_;               // aliases for textures
    cvector<Texture>     textures_;

    // transient arrays are used in GetSRVsByTexIDs()
    //cvector<index> idxsToNotZero_;
    cvector<TexID> texIds_;
    cvector<index> tempIdxs_;
    cvector<SRV*>  preparedSRVs_;

    // for the editor
    SRV* pMaterialBigIcon_ = nullptr;      // big material icon for browsing/editing particular chosen material
    cvector<SRV*> materialIcons_;          // list of icons in the editor material browser
};


// =================================================================================
// Declare a global instance of the texture manager
// =================================================================================
extern TextureMgr g_TextureMgr;


//---------------------------------------------------------
// Desc:  return a ptr to array of all the currently allocated shader resource views
//---------------------------------------------------------
inline const ID3D11ShaderResourceView** TextureMgr::GetAllShaderResourceViews()
{
    return (const ID3D11ShaderResourceView**)shaderResourceViews_.data();
}

//---------------------------------------------------------
// Desc:  return a number of all the currently allocated shader resource views
//---------------------------------------------------------
inline size TextureMgr::GetNumShaderResourceViews() const
{
    return shaderResourceViews_.size();
}

//-----------------------------------------------------
// Desc:  generate a values which will be an ID for new texture
//-----------------------------------------------------
inline int TextureMgr::GenId()
{
    return lastTexID_++;
}

//---------------------------------------------------------
// Desc:  return a texture by input id or return an unloaded texture
//        (id: 0) if there is no texture by such ID
//---------------------------------------------------------
inline Texture& TextureMgr::GetTexById(const TexID id)
{
    const index idx = ids_.get_idx(id);

    if (ids_.is_valid_index(idx))
        return textures_[idx];

    return textures_[INVALID_TEX_ID];
}

//---------------------------------------------------------
// Desc:  return a ptr to the texture by ID or nullptr if there is no such a texture
//---------------------------------------------------------
inline Texture* TextureMgr::GetTexPtrById(const TexID id)
{
    const index idx = ids_.get_idx(id);

    if (ids_.is_valid_index(idx))
        return &textures_[idx];

    return &textures_[INVALID_TEX_ID];
}

//---------------------------------------------------------
// Desc:   return a ref to the texture by name
//         or nullptr if there is no such a texture
//---------------------------------------------------------
inline Texture& TextureMgr::GetTexByName(const char* name)
{
    return *GetTexPtrByName(name);
}

//---------------------------------------------------------
// Desc:   return a texture ID by input idx; if idx is invalid we return 0
//---------------------------------------------------------
inline TexID TextureMgr::GetTexIdByIdx(const index idx) const
{
    if (ids_.is_valid_index(idx))
        return ids_[idx];

    return INVALID_TEX_ID;
}

//---------------------------------------------------------
// Desc:   get a shader resource view of texture by input ID
//---------------------------------------------------------
inline ID3D11ShaderResourceView* TextureMgr::GetTexSRV(const TexID texId)
{
    const index idx = ids_.get_idx(texId);

    if (shaderResourceViews_.is_valid_index(idx))
        return shaderResourceViews_[idx];

    return shaderResourceViews_[INVALID_TEX_ID];
}

//---------------------------------------------------------
// Desc:  get a shader resource view of a texture by input name
//---------------------------------------------------------
inline ID3D11ShaderResourceView* TextureMgr::GetTexSRV(const char* texName)
{
    return GetTexPtrByName(texName)->GetResourceView();
}

} // namespace
