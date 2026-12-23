// =================================================================================
// Filename:      TextureMgr.cpp
// Description:   a manager for work with textures: initialization of
//                ALL the textures, getting it and releasing;
// Created:       06.06.23
// =================================================================================
#include <CoreCommon/pch.h>
#include "texture_mgr.h"
#include <Render/d3dclass.h>    // for using global pointers to DX11 device and context
#include "ImageReader.h"        // from Image module


namespace Core
{

//---------------------------------------------------------
// array of names for each texture type
//---------------------------------------------------------
static const char* s_TexTypesNames[] =
{
    "NONE",
    "DIFFUSE",
    "SPECULAR",
    "AMBIENT",
    "EMISSIVE",
    "HEIGHT",
    "NORMALS",
    "SHININESS",
    "OPACITY",
    "DISPLACEMENT",
    "LIGHTMAP",
    "REFLECTION",
    "BASE_COLOR",
    "NORMAL_CAMERA",
    "EMISSION_COLOR",
    "METALNESS",
    "DIFFUSE_ROUGHNESS",
    "AMBIENT_OCCLUSION",
    "UNKNOWN",
    "SHEEN",
    "CLEARCOAT",
    "TRANSMISSION"
};


// init a global instance of the texture manager
TextureMgr g_TextureMgr;

// we use this value as ID for each created/added texture
TexID TextureMgr::lastTexID_ = 0;


///////////////////////////////////////////////////////////

TextureMgr::TextureMgr()
{
    // reserve some memory ahead
    const size reserve = 256;

    ids_.reserve(reserve);
    names_.reserve(reserve);
    textures_.reserve(reserve);
    shaderResourceViews_.reserve(reserve);
}

///////////////////////////////////////////////////////////

TextureMgr::~TextureMgr()
{
    ids_.purge();
    names_.purge();
    textures_.purge();
    shaderResourceViews_.purge();
}

//---------------------------------------------------------
// FOR DEBUG: print a dump of all the loaded textures
//---------------------------------------------------------
void TextureMgr::PrintDump() const
{
    printf("\nALL TEXTURES DUMP: \n");

    for (int i = 0; i < (int)ids_.size(); ++i)
    {
        const TexID id   = ids_[i];
        const char* name = names_[i].name;
        
        // [idx]: (id: ID) Name: tex_name
        printf("[%d]: (id: %6" PRIu32 ") Name:%-32s\n", i, id, name);
    }

    printf("\n");
}

//---------------------------------------------------------
// read textures' declarations from a file and load them
//---------------------------------------------------------
void TextureMgr::Init(const char* filepath)
{
    assert(filepath && filepath[0] != '\0');

    const TimePoint start = g_Timer.GetTimePoint();
    FILE* fp = nullptr;
    char buf[256]{ '\0' };
    char name[MAX_LEN_TEX_NAME];
    char path[128];
    int count = 0;
    int texCountInit = 0;
    int texCountAll = 0;
    

    SetConsoleColor(YELLOW);
    LogMsg("\n");
    LogMsg("-----------------------------------------------------------");
    LogMsg("                INITIALIZATION: TEXTURES                   ");
    LogMsg("-----------------------------------------------------------");
    SetConsoleColor(RESET);


    fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    // skip comments block
    do {
        fgets(buf, sizeof(buf), fp);
    } while (buf[0] == ';');


    // check that we will read proper data block
    if (strncmp(buf, "textures", 8) != 0)
    {
        LogFatal(LOG, "read wrong data block: %s", buf);
    }

    // load textures
    while (fgets(buf, sizeof(buf), fp))
    {
        // we've read all the declarations
        if (buf[0] == '}')
            break;

        count = sscanf(buf, " %s %s", name, path);
        if (count != 2)
        {
            LogErr(LOG, "can't read in a texture from: %s", filepath);
            PrintDump();
            exit(0);
        }

        if (!IsTexNameUnique(name))
        {
            LogErr(LOG, "there is already a texture with name: %s", name);
            PrintDump();
            exit(0);
        }

        //printf("\tname: %-32s  path: %s\n", name, path);


        // create a full path to the texture (relatively to the project working directory)
        memset(g_String, 0, LOG_BUF_SIZE);
        strcat(g_String, g_RelPathTexDir);
        strcat(g_String, path);

        if (LoadFromFile(name, g_String))
            texCountInit++;

        texCountAll++;
    }


    SetConsoleColor(MAGENTA);
    LogMsg("--------------------------------------");
    LogMsg("Init: %d / %d textures", texCountInit, texCountAll);
    LogMsg("Init of textures took: %.3f ms", g_Timer.GetMillisecondsSince(start));
    LogMsg("--------------------------------------\n");
    SetConsoleColor(RESET);

    fclose(fp);
}

//-----------------------------------------------------
// Desc:  check that input texture name is unique
//        (to prevent names duplication)
//-----------------------------------------------------
bool TextureMgr::IsTexNameUnique(const char* texName) const
{
    if (!texName || texName[0] == '\0')
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return false;
    }

    bool bUnique = true;

    // check all the names
    for (const TexName& data : names_)
    {
        bUnique &= (strcmp(data.name, texName) != 0);
    }

    return bUnique;
}

// --------------------------------------------------------
// Desc:   convert input image raw data into 32 bits per pixel data
// Args:   - data:      actual pixels data (one element per channel)
//         - width:     the texture width
//         - height:    the texture height
//         - bpp:       bits per pixel (24 or 8)
// Out:    - outData:   array of converted data
// --------------------------------------------------------
void ConvertInto32bits(
    const uint8* data,
    const uint width,
    const uint height,
    const int bpp,
    cvector<uint8>& outData)
{
    assert(data != nullptr);
    
    const uint bytesPerPixel = 4;
    const uint numPixels     = width * height;
    const uint sizeInBytes   = numPixels * bytesPerPixel;
    int i1 = 0;
    int i2 = 0;

    // alloc memory for the output 32 bits image data
    outData.resize(sizeInBytes, 0);

    // convert 24 bits => 32 bits
    if (bpp == 24)
    {
        for (int i = 0; i < (int)numPixels; i++, i1 = i * 4, i2 = i * 3)
        {
            // convert from RGB to RGBA
            outData[i1 + 0] = data[i2 + 0];        // R
            outData[i1 + 1] = data[i2 + 1];        // G
            outData[i1 + 2] = data[i2 + 2];        // B
            outData[i1 + 3] = 255;                 // A (255 because we use uint8)
        }
    }
    // convert 8 bits => 32 bits (it will be a grayscale image)
    else if (bpp == 8)
    {
        for (int i = 0; i < (int)numPixels; i++, i1 = i * 4, i2++)
        {
            // convert from RGB to RGBA
            outData[i1 + 0] = data[i2 + 0];        // R
            outData[i1 + 1] = data[i2 + 0];        // G
            outData[i1 + 2] = data[i2 + 0];        // B
            outData[i1 + 3] = 255;                 // A (255 because we use uint8)
        }
    }
    else
    {
        LogErr(LOG, "wrong number of bits per pixel (expected: 8 or 24; received: %d)", bpp);
    }
}

// --------------------------------------------------------
// Desc:   create a new DirectX texture with the image's input raw data
// Args:   - name:      a name for texture identification
//         - data:      actual pixels data (one element per channel)
//         - width:     the texture width
//         - height:    the texture height
//         - bpp:       bits per pixel (8, 24 or 32)
//         - mipMapped: defines if we will generate mipmaps of not
// Ret:    an ID of created texture (for details look at TextureMgr)
// --------------------------------------------------------
TexID TextureMgr::CreateTextureFromRawData(
    const char* name,
    const uint8* data,
    const uint width,
    const uint height,
    const int bpp,
    const bool mipMapped)
{
    uint8* initData = nullptr;
    cvector<uint8> convertedData;

    try
    {
        // check input params
        CAssert::True(!IsStrEmpty(name),                  ERR_EMPTY_NAME);
        CAssert::True(data,                               "input ptr to image data array == nullptr");
        CAssert::True(bpp == 8 || bpp == 24 || bpp == 32, "input number of bits per pixel must be equal to 24 or 32");

        // if we want to create mipmaps
        if (mipMapped)
        {
            CAssert::True(IS_POW2(width),  "input width must be a power of 2");
            CAssert::True(IS_POW2(height), "input height must be a power of 2");
        }
        // create a texture with only one mipmap
        else
        {
            CAssert::True(width & height,  "input width and height must be > 0");
            CAssert::True(width == height, "input width != height (for square texture)");
        }


        if (bpp == 32)
        {
            // we already have a 32 bits image
            initData = (uint8*)data;
        }
        else
        {
            // we need to convert from 8 or 24 bits into 32 bits image data
            ConvertInto32bits(data, width, height, bpp, convertedData);
            initData = convertedData.data();
        }

        // create a DirectX texture
        Texture texture(name, initData, width, height, mipMapped);

        // move texture into the textures manager and return an ID of this texture
        return Add(name, std::move(texture));
    }
    catch (std::bad_alloc& e)
    {
        LogErr(LOG, e.what());
        LogErr(LOG, ERR_ALLOC_MEM);
        return INVALID_TEX_ID;
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
        return INVALID_TEX_ID;
    }
}

// --------------------------------------------------------
// Desc:   recreate a DirectX texture with the image's input raw data
//         (release the previous data and init with new)
// Args:   - name:      a name for texture identification
//         - data:      actual pixels data (one element per channel)
//         - width:     the texture width
//         - height:    the texture height
//         - bpp:       bits per pixel (24 or 32)
//         - mipMapped: defines if we will generate mipmaps of not
//         - inOutTex:  texture object which will be filled with new pixel data
// --------------------------------------------------------
void TextureMgr::RecreateTextureFromRawData(
    const char* name,
    const uint8* data,
    const uint width,
    const uint height,
    const int bpp,
    const bool mipMapped,
    Texture& inOutTex)
{
    uint8* initData = nullptr;
    cvector<uint8> convertedData;
   
    try
    {
        // check input params
        CAssert::True(!IsStrEmpty(name),                  ERR_EMPTY_NAME);
        CAssert::True(data,                               "input ptr to image data array == nullptr");
        CAssert::True(IS_POW2(width),                     "input width must be a power of 2");
        CAssert::True(IS_POW2(height),                    "input height must be a power of 2");
        CAssert::True(bpp == 8 || bpp == 24 || bpp == 32, "input number of bits per pixel must be equal to 24 or 32");
        
        if (bpp == 32)
        {
            // we already have a 32 bits image
            initData = (uint8*)data;
        }
        
        else
        {
            // we need to convert from 8 or 24 bits into 32 bits image data
            ConvertInto32bits(data, width, height, bpp, convertedData);
            initData = convertedData.data();
        }

        const char* texName = inOutTex.GetName().c_str();
        const TexID id      = GetTexIdByName(texName);

        // do we have such a texture?
        const index idx = GetIdx(id);
        if (idx == 0)
            return;

        // init texture with raw data
        if (!inOutTex.Init(name, initData, width, height, mipMapped))
        {
            LogErr(LOG, "can't init a texture: %s", name);
            return;
        }

        // update shader resource view by this texture
        shaderResourceViews_[idx] = inOutTex.GetResourceView();
    }
    catch (std::bad_alloc& e)
    {
        LogErr(LOG, e.what());
        LogErr(LOG, ERR_ALLOC_MEM);
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
    }
}

//---------------------------------------------------------
// Desc:  set a name of the texture by id
// Args:  - id:      texture identifier
//        - inName:  new name (alias) for the texture
//---------------------------------------------------------
void TextureMgr::SetTexName(const TexID id, const char* inName)
{
    const index idx = GetIdx(id);

    if (idx == 0)
        return;

    // update a name
    snprintf(names_[idx].name, MAX_LEN_ENTT_NAME, inName);
    textures_[idx].SetName(inName);
}

//---------------------------------------------------------
// Desc:   add a new texture and return its generated ID
// Args:   - name:  a name for the new texture
//         - tex:   a texture obj which will be moved into the manager
// Ret:    identifier of added texture
//---------------------------------------------------------
TexID TextureMgr::Add(const char* name, Texture&& tex)
{
    if (IsStrEmpty(name))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return INVALID_TEX_ID;
    }


    // if there is already a texture with such a name...
    TexID id = GetTexIdByName(name);
    if (id != 0)
        return id;

    // ... we add a new texture
    id = GenId();

    // store texture into the manager
    ids_.push_back(id);
    textures_.push_back(std::move(tex));
    shaderResourceViews_.push_back(textures_.back().GetResourceView());

    // setup an alias
    names_.push_back(TexName());
    char* alias = names_.back().name;
    snprintf(alias, MAX_LEN_TEX_NAME, name);

    return id;
}

//---------------------------------------------------------
// Desc:  load a texture from file and create a texture resource with it
// Args:  - name:  alias for the texture
//        - path:  full path to the texture file
// Ret:   an ID to the loaded texture
//---------------------------------------------------------
TexID TextureMgr::LoadFromFile(const char* name, const char* path)
{
    if (IsStrEmpty(name))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return INVALID_TEX_ID;
    }
    if (IsStrEmpty(path))
    {
        LogErr(LOG, ERR_EMPTY_PATH);
        return INVALID_TEX_ID;
    }

    //
    // if there is already a texture by such a name...
    //
    index idx = 0;
    for (index i = 0; i < names_.size(); ++i)
    {
        if (strcmp(names_[i].name, name) == 0)
        {
            idx = i;
            break;      // interrupt the for-loop
        }
    }

    // we have a texture by input name
    if (idx != 0)
    {
        return ids_[idx];
    }

    //
    // ... or create a new one
    //
    Texture tex(path, name);
    const TexID id = GenId();
    
    // store texture into the manager
    ids_.push_back(id);
    textures_.push_back(std::move(tex));
    shaderResourceViews_.push_back(textures_.back().GetResourceView());

    // setup an alias
    names_.push_back(TexName());
    char* alias = names_.back().name;
    snprintf(alias, MAX_LEN_TEX_NAME, name);
        
    return id;	
}

//---------------------------------------------------------
// Desc:   reinit a texture object by id with a new texture resource
//         (load another texture from file)
// Args:   - id:    texture identifier
//         - path:  path to texture file
//---------------------------------------------------------
bool TextureMgr::ReloadFromFile(const TexID id, const char* path)
{
    // do we have such a texture?
    const index idx = GetIdx(id);
    if (idx == 0)
        return false;

    if (IsStrEmpty(path))
    {
        LogErr(LOG, ERR_EMPTY_PATH);
        return false;
    }


    // release all the prev data
    Texture& tex = textures_[id];
    tex.Release();

    // generate a new name for texture
    char name[64]{ '\0' };
    FileSys::GetFileStem(path, name);

    // reinit
    tex.LoadFromFile(path);
    tex.SetName(name);

    // update data
    snprintf(names_[idx].name, MAX_LEN_TEX_NAME, name);
    shaderResourceViews_[idx] = tex.GetResourceView();

    return true;
}

//---------------------------------------------------------
// Desc:   load 6 textures from directory by directoryPath
//         and create a single cube map texture from them
// Args:   - name:   just a name for this texture (can be used when search for this texture)
//         - params: initial parameters for cubemap
// Ret:    identifier of created texture or 0 if we failed
//---------------------------------------------------------
TexID TextureMgr::CreateCubeMap(const char* name, const CubeMapInitParams& params)
{
    // if there is already such a texture we just return its ID
    TexID id = GetTexIdByName(name);

    if (id != INVALID_TEX_ID)
        return id;

    // create a cubemap texture
    Texture cubeMap;
    if (!cubeMap.CreateCubeMap(name, params))
    {
        cubeMap.Release();
        return INVALID_TEX_ID;
    }

    id = GenId();

    // store cubemap into the manager
    ids_.push_back(id);
    textures_.push_back(std::move(cubeMap));
    shaderResourceViews_.push_back(textures_.back().GetResourceView());

    // setup an alias
    names_.push_back(TexName());
    char* alias = names_.back().name;
    snprintf(alias, MAX_LEN_TEX_NAME, name);

    return id;
}

//---------------------------------------------------------
// create a texture array loading each separate texture by
// a path in the texPaths array
//---------------------------------------------------------
TexID TextureMgr::LoadTextureArray(
    const char* name,
    const std::string* texPaths,
    const size numTextures,
    const DXGI_FORMAT format)
{
    try
    {
        CAssert::True(!IsStrEmpty(name), ERR_EMPTY_NAME);
        CAssert::True(texPaths,          "input arr of filenames == NULL");
        CAssert::True(numTextures > 0,   "input number of texture must be > 0");

        // create a texture array object
        Texture texArr(name, texPaths, (int)numTextures, format);

        const TexID id = GenId();

        // store texture into the manager
        ids_.push_back(id);
        shaderResourceViews_.push_back(texArr.GetResourceView());
        textures_.push_back(std::move(texArr));

        // setup an alias
        names_.push_back(TexName());
        char* alias = names_.back().name;
        snprintf(alias, MAX_LEN_TEX_NAME, texArr.GetName().c_str());

        return id;
    }
    catch (EngineException& e)
    {
        LogErr(LOG, e.what());
        LogErr(LOG, "can't create a texture 2D array");
        return INVALID_TEX_ID;
    }
}

//---------------------------------------------------------
// Desc:   create a texture filled with input color
// Args:   - color:  a color which will be used to fill in the whole texture
//---------------------------------------------------------
TexID TextureMgr::CreateWithColor(const Color& c)
{
    // generate a name
    sprintf(g_String, "color_tex_%d_%d_%d", c.r, c.g, c.b);
    TexID id = GetTexIdByName(g_String);

    // if we already have a texture by such name...
    if (id != INVALID_TEX_ID)
        return id;

    // ... or create a new one and ret its ID
    return Add(g_String, Texture(c));
}

//---------------------------------------------------------
// Desc:   return a ptr to the texture by name
//         or nullptr if there is no such a texture
//---------------------------------------------------------
Texture* TextureMgr::GetTexPtrByName(const char* name)
{
    return &textures_[GetIdx(name)];
}

//---------------------------------------------------------
// Desc:    return a texture ID of texture object by input name;
//         if there is no such a textures we return 0;
//---------------------------------------------------------
TexID TextureMgr::GetTexIdByName(const char* name)
{
    return ids_[GetIdx(name)];
}

//---------------------------------------------------------
// Desc:    get SRV (shader resource view) of each input texture by its ID
// Args:    - texIds:  textures identifiers
//          - numTex:  how many textures we want to get
//          - outSRVs: output arr of shader resource views
//
// NOTE:    size of outSRVs arr MUST be equal to numTex
//---------------------------------------------------------
void TextureMgr::GetTexSRVs(
    const TexID* texIds,
    const size numTex,
    ID3D11ShaderResourceView** outSRVs)
{
    assert(texIds != nullptr);
    assert(numTex > 0);

    ids_.get_idxs(texIds, numTex, tempIdxs_);

#if _DEBUG || DEBUG
    // check idxs
    for (const index idx : tempIdxs_)
        assert(shaderResourceViews_.is_valid_index(idx));
#endif

    for (int i = 0; const index idx : tempIdxs_)
        outSRVs[i++] = shaderResourceViews_[idx];
}

//---------------------------------------------------------

const char** TextureMgr::GetTexTypesNames() const
{
    return (const char**)s_TexTypesNames;
}

const uint TextureMgr::GetNumTexTypesNames() const
{
    return NUM_TEX_TYPES + 1;
}

const char* TextureMgr::GetTexTypeName(const uint texType) const
{
    eTexType type = eTexType(texType);

    if (type >= NUM_TYPES)
        s_TexTypesNames[TEX_TYPE_NONE];

    return s_TexTypesNames[type];
}

//---------------------------------------------------------
// get an index to texture data by input ID
//---------------------------------------------------------
index TextureMgr::GetIdx(const TexID id) const
{
    const index idx = ids_.get_idx(id);

    if (idx > 0 && idx < ids_.size())
        return idx;

    LogErr(LOG, ERR_NO_RESOURCE_BY_ID, id);
    return 0;
}

//---------------------------------------------------------
// get an index to texture data by input name
//---------------------------------------------------------
index TextureMgr::GetIdx(const char* name) const
{
    if (IsStrEmpty(name))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return 0;
    }

    for (index i = 0; i < names_.size(); ++i)
    {
        if (strcmp(names_[i].name, name) == 0)
            return i;
    }

    LogErr(LOG, ERR_NO_RESOURCE_BY_NAME, name);
    return 0;
}

} // namespace Core
