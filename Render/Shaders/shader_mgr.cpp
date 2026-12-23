/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: shader_mgr.cpp
    Desc:     a manager for all the shaders (wrappers over HLSL-shaders)
\**********************************************************************************/
#include "../Common/pch.h"
#include "shader_mgr.h"
#include "shader.h"
#include <sys/stat.h>
#include <timer.h>
#pragma warning (disable : 4996)


namespace Render
{
//---------------------------------------------------------
// Desc:   a container for shaders common params
//         (is used during initialization or hot reload)
//---------------------------------------------------------
struct ShadersCommonParams
{
    char dirPathShaders[64];
    char dirPathHLSL[64];
    char shaderModel[8];
    char shaderFileExt[8];
    bool bRuntimeCompilation;
};

//---------------------------------------------------------
// Forward declaration of initialization helpers
//---------------------------------------------------------
bool ShaderDirExists      (const char* dirPath);
void ReadCommonInitParams (FILE* fp, ShadersCommonParams* pParams, const bool bForceRuntimeCompilation);
void ReadShaderDeclaration(FILE* fp, ShaderInitParams* pParams, const ShadersCommonParams* pCommon, const VertexInputLayoutMgr* pLayoutMgr);

//---------------------------------------------------------
// Desc:   just a constructor and destructor
//---------------------------------------------------------
ShaderMgr::ShaderMgr()
{
}

ShaderMgr::~ShaderMgr()
{
    for (Shader* pShader : shaders_)
        SafeDelete(pShader);

    shaders_.purge();
    ids_.purge();
    names_.purge();
    modifTimes_.purge();
}

//---------------------------------------------------------
// Desc:   initialize all the shader classes (color, texture, light, etc.)
// Args:   - pDevice:                 a ptr to DirectX11 device
// Ret:    true if everything is ok
//---------------------------------------------------------
bool ShaderMgr::Init(ID3D11Device* pDevice)
{
    assert(pDevice);

    SetConsoleColor(YELLOW);
    LogMsg("\n");
    LogMsg("---------------------------------------------------------");
    LogMsg("                INITIALIZATION: SHADERS                  ");
    LogMsg("---------------------------------------------------------");


    const char* filepath = "data/shaders/shaders.cfg";
    FILE* fp = fopen(filepath, "r");
    if (!fp)
    {
        LogErr(LOG, ERR_OPEN_FILE, filepath);
        return false;
    }

    char buf[128];
    ShadersCommonParams commonParams;
    ShaderInitParams    shaderParams;
    bool bCommonParamsInitialized = false;

    // read in shaders declarations
    while (fgets(buf, sizeof(buf), fp))
    {
        if (!isalpha(buf[0]))
            continue;

        if (buf[0] == 's')
        {
            assert(bCommonParamsInitialized == true && "init common params first!");

            ReadShaderDeclaration(fp, &shaderParams, &commonParams, &inputLayoutsMgr_);
            AddShader(pDevice, &shaderParams, &commonParams);
        }

        else if (buf[0] == 'p')
        {
            const bool bForceRuntimeCompilation = false;
            ReadCommonInitParams(fp, &commonParams, bForceRuntimeCompilation);
            bCommonParamsInitialized = true;
        }
    }

    fclose(fp);
    LogMsg(LOG, "shaders init: finished successfully");
    return true;
}

//---------------------------------------------------------
// Desc:   shaders hot reload
//---------------------------------------------------------
bool ShaderMgr::HotReload(ID3D11Device* pDevice)
{
    assert(pDevice);
    assert(ids_.size() == names_.size()&&
           ids_.size() == shaders_.size() &&
           ids_.size() == modifTimes_.size());

    const auto start = g_Timer.GetTimePoint();

    FILE* fp = fopen(g_RelPathShadersCfg, "r");
    if (!fp)
    {
        LogErr(LOG, ERR_OPEN_FILE, g_RelPathShadersCfg);
        return false;
    }

    char buf[128];
    ShadersCommonParams commonParams;
    ShaderInitParams    shaderParams;
    int numHotReloads = 0;
    bool bCommonParamsInitialized = false;


    while (fgets(buf, sizeof(buf), fp))
    {
        // read a Shader declaration
        if (buf[0] == 's')
        {
            assert(bCommonParamsInitialized && "init common params first!");

            //
            // read shader's metadata from a file
            //
            ReadShaderDeclaration(fp, &shaderParams, &commonParams, &inputLayoutsMgr_);

            commonParams.bRuntimeCompilation = true;

            if (strcmp(shaderParams.name, "InvalidShader") == 0)
                continue;

            const index idx = GetIdxByName(shaderParams.name);
            if (idx == 0)
            {
                LogErr(LOG, "no shader by name (%s)", shaderParams.name);
                break;
            }

            //
            // check if we actually need to hot reload this shader
            //
            struct stat st;
            time_t modifTime = 0;

            if (shaderParams.vsPath[0] != '\0' && (stat(shaderParams.vsPath, &st) == 0))
                modifTime += st.st_mtime;

            if (shaderParams.gsPath[0] != '\0' && (stat(shaderParams.gsPath, &st) == 0))
                modifTime += st.st_mtime;

            if (shaderParams.psPath[0] != '\0' && (stat(shaderParams.psPath, &st) == 0))
                modifTime += st.st_mtime;

            if (modifTimes_[idx] == modifTime)
                continue;

            //
            // try to hot reload this shader
            //
            Shader* pShader = GetShaderByName(shaderParams.name);
            assert(pShader);

            if (!pShader->HotReload(pDevice, shaderParams))
            {
                LogErr(LOG, "can't hot reload a shader: %s", shaderParams.name);
                break;  // break the while-loop
            }

            modifTimes_[idx] = modifTime;
            numHotReloads++;
        }

        // read in common Params
        else if (buf[0] == 'p')
        {
            const bool bForceRuntimeCompilation = true;
            ReadCommonInitParams(fp, &commonParams, bForceRuntimeCompilation);

            // check if there is such a directory of shaders 
            const char* dirPath = commonParams.dirPathShaders;

            if (!ShaderDirExists(dirPath))
            {
                LogErr(LOG, "no dir for shaders: %s",
                            (dirPath) ? dirPath : "unknown_dir_path");
                break;  // break the while-loop
            }

            bCommonParamsInitialized = true;
        }
    }

    const float duration = g_Timer.GetSecondsSince(start);
    fclose(fp);
    LogDbg(LOG, "shaders hot reload: finished (reloaded: %d shaders, it took: %.3fsec)", numHotReloads, duration);
    LogMsg("%s---------------------------------------------------------%s\n", YELLOW, RESET);
    return true;
}

//---------------------------------------------------------
// read in common params from a file for initialization of all the shaders
//---------------------------------------------------------
void ReadCommonInitParams(FILE* fp, ShadersCommonParams* pParams, bool bForceRuntimeCompilation)
{
    assert(fp);
    assert(pParams);
    assert(sizeof(pParams->shaderFileExt) == 8);

    memset(pParams, 0, sizeof(*pParams));

    char buf[128];
    char key[32];
    char value[32];
    int count = 0;

    while (fgets(buf, sizeof(buf), fp))
    {
        // we've done here
        if (buf[0] == '}' || buf[0] == '\n')
            break;

        // +1 to skip '\t'
        count = sscanf(buf, "%s %s", key, value);
        if (count != 2)
        {
            LogErr(LOG, "can't get [key => value] from buffer: %s", buf);
            continue;
        }

        if (strcmp(key, "is_runtime_compilation") == 0)
        {
            if (bForceRuntimeCompilation)
            {
                pParams->bRuntimeCompilation = true;
                continue;
            }

            // can be only 0 or 1 (boolean)
            if (value[0] != '0' && value[0] != '1')
            {
                LogErr(LOG, "is_runtime_compilation value is invalid: %s", value);
                continue;
            }

            pParams->bRuntimeCompilation = (bool)atoi(value);
        }

        else if (strcmp(key, "shader_model") == 0)
        {
            strncpy(pParams->shaderModel, value, 3);
        }

        else if (strcmp(key, "dir_path_to_precompiled") == 0)
        {
            

            if (pParams->bRuntimeCompilation)
                continue;

            if (!ShaderDirExists(value))
            {
                LogErr(LOG, "no dir (precompiled shaders) by path: ", value);
                continue;
            }

            strncpy(pParams->dirPathShaders, value, sizeof(pParams->dirPathShaders));
        }

        else if (strcmp(key, "dir_path_to_hlsl") == 0)
        {
            if (!ShaderDirExists(value))
            {
                LogErr(LOG, "no dir (HLSL shaders) by path: ", value);
                continue;
            }

            // store a path to dir with .hlsl shaders so later we will use it for hot reload
            strncpy(pParams->dirPathHLSL, value, sizeof(pParams->dirPathHLSL));

            if (pParams->bRuntimeCompilation)
                strncpy(pParams->dirPathShaders, value, sizeof(pParams->dirPathShaders));
        }

        else
        {
            LogErr(LOG, "unknown key: %s", key);
        }
    } // while

    if (pParams->bRuntimeCompilation)
        strcpy(pParams->shaderFileExt, ".hlsl");
    else
        strcpy(pParams->shaderFileExt, ".cso");


    // check output params are valid
    if (pParams->dirPathShaders[0] == '\0')
        LogErr(LOG, "%s (%s)", ERR_EMPTY_PATH, "shaders dir");

    // check SM (shader model): must be something like: "4_1", "5_0", etc.
    const char* sm = pParams->shaderModel;
    const bool bValid = (isdigit(sm[0]) && (sm[1] == '_') && isdigit(sm[2]));
    if (!bValid)
        LogErr(LOG, "invalid Shader Model: %s", sm);
}

//---------------------------------------------------------
// read in a declaration of a single shader (name, paths for vs, gs, ps, name of input layout)
//---------------------------------------------------------
void ReadShaderDeclaration(
    FILE* fp,
    ShaderInitParams* pParams,
    const ShadersCommonParams* pCommon,
    const VertexInputLayoutMgr* pLayoutMgr)
{
    assert(fp);
    assert(pParams);
    assert(pCommon);
    assert(pLayoutMgr);

    memset(pParams, 0, sizeof(*pParams));

    char buf[128];
    char vsPath[64];
    char gsPath[64];
    char psPath[64];
    char inputLayoutName[64];
    int count = 0;

    vsPath[0] = '\0';
    gsPath[0] = '\0';
    psPath[0] = '\0';
    inputLayoutName[0] = '\0';

    strncpy(pParams->shaderModel, pCommon->shaderModel, 3);
    pParams->runtimeCompilation = pCommon->bRuntimeCompilation;

    const char* errMsg = "failed parsing a shader declaration (field: %s) from str: %s";

    // read declaration line by line
    while (fgets(buf, sizeof(buf), fp))
    {
        // we've done here
        if (buf[0] == '}' || buf[0] == '\n')
            break;

        // name
        if (buf[1] == 'n')
        {
            count = sscanf(buf, "\tname %s", pParams->name);
            if (count != 1)
                LogErr(LOG, errMsg, "name", buf);
        }

        // vertex shader
        else if (buf[1] == 'v')
        {
            if (sscanf(buf, "\tvs %s", vsPath) != 1)
                LogErr(LOG, errMsg, "vs", buf);
        }

        // geometry shader
        else if (buf[1] == 'g')
        {
            if (sscanf(buf, "\tgs %s", gsPath) != 1)
                LogErr(LOG, errMsg, "gs", buf);
        }

        // pixel shader
        else if (buf[1] == 'p')
        {
            if (sscanf(buf, "\tps %s", psPath) != 1)
                LogErr(LOG, errMsg, "ps", buf);
        }

        // input layout
        else if (buf[1] == 'i')
        {
            if (sscanf(buf, "\tinput_layout %s", inputLayoutName) != 1)
                LogErr(LOG, errMsg, "input_layout", buf);
        }

        else
            LogErr(LOG, "an unknown shader parameter in str buf: %s", buf);
    }

    // check output params are valid
    if (IsStrEmpty(pParams->name))
        LogErr(LOG, "empty shader name");

    if (IsStrEmpty(vsPath))
        LogErr(LOG, "empty vs path (shader: %s)", pParams->name);

    if (IsStrEmpty(psPath))
        LogErr(LOG, "empty ps path (shader: %s)", pParams->name);

    if (IsStrEmpty(inputLayoutName))
        LogErr(LOG, "empty name of input layout (shader: %s)", pParams->name);

    // generate a full path to vertex shader file
    strcat(pParams->vsPath, pCommon->dirPathShaders);
    strcat(pParams->vsPath, vsPath);
    strcat(pParams->vsPath, pCommon->shaderFileExt);
    pParams->vsPath[sizeof(pParams->vsPath) - 1] = '\0';

    // generate a full path to pixel shader file
    strcat(pParams->psPath, pCommon->dirPathShaders);
    strcat(pParams->psPath, psPath);
    strcat(pParams->psPath, pCommon->shaderFileExt);
    pParams->psPath[sizeof(pParams->psPath) - 1] = '\0';

    // generate a full path to geometry shader file if necessary
    if (!IsStrEmpty(gsPath))
    {
        strcat(pParams->gsPath, pCommon->dirPathShaders);
        strcat(pParams->gsPath, gsPath);
        strcat(pParams->gsPath, pCommon->shaderFileExt);
        pParams->gsPath[sizeof(pParams->gsPath) - 1] = '\0';
    }

    // setup input layout
    const VertexInputLayout& layout = pLayoutMgr->GetInputLayoutByName(inputLayoutName);
    const UINT             numElems = (UINT)layout.elems.size();
    
    pParams->inputLayoutNumElems = numElems;
    memcpy(pParams->inputLayoutDesc, layout.elems.data(), numElems * sizeof(D3D11_INPUT_ELEMENT_DESC));
}

//---------------------------------------------------------
// Desc:   add and init a new shader
// Args:   pInitParams:  initial params for a shader
//---------------------------------------------------------
bool ShaderMgr::AddShader(
    ID3D11Device* pDevice,
    const ShaderInitParams* pInitParams,
    const ShadersCommonParams* pCommonParams)
{
    assert(pDevice);
    assert(pInitParams);
    assert(pInitParams->name && pInitParams->name[0] != '\0');
    assert(pCommonParams);
    assert(pCommonParams->dirPathHLSL && pCommonParams->dirPathHLSL[0] != '\0');
    assert(strlen(pInitParams->name) < MAX_LEN_SHADER_NAME);

    const ShaderID shaderId = lastShaderId_;

    Shader* pShader = NEW Shader(pDevice, shaderId, *pInitParams);
    if (!pShader)
    {
        LogErr(LOG, "can't alloc mem for a new shader: %s", pInitParams->name);
        return false;
    }

    // a modification time for the shader is
    // a sum of modification time of each related shader file;
    // so if during hot reload we get any differ modification time (sum) then we
    // reload this shader, and if modif time is the same we skip it;
    struct stat st;
    time_t modifTime = 0;

    char filename[32];
    char hlslPath[64];

    if (pInitParams->vsPath[0] != '\0')
    {
        FileSys::GetFileStem(pInitParams->vsPath, filename);
        snprintf(hlslPath, sizeof(hlslPath), "%s%s.hlsl", pCommonParams->dirPathHLSL, filename);

        if (stat(hlslPath, &st) == 0)
            modifTime += st.st_mtime;
    }

    if (pInitParams->gsPath[0] != '\0')
    {
        FileSys::GetFileStem(pInitParams->gsPath, filename);
        snprintf(hlslPath, sizeof(hlslPath), "%s%s.hlsl", pCommonParams->dirPathHLSL, filename);

        if (stat(hlslPath, &st) == 0)
            modifTime += st.st_mtime;
    }

    if (pInitParams->psPath[0] != '\0')
    {
        FileSys::GetFileStem(pInitParams->psPath, filename);
        snprintf(hlslPath, sizeof(hlslPath), "%s%s.hlsl", pCommonParams->dirPathHLSL, filename);

        if (stat(hlslPath, &st) == 0)
            modifTime += st.st_mtime;
    }

    ids_.push_back(shaderId);
    shaders_.push_back(pShader);
    names_.push_back(ShaderName());
    modifTimes_.push_back(modifTime);

    // setup the name
    char* name = names_.back().name;
    strncpy(name, pInitParams->name, MAX_LEN_SHADER_NAME);
    name[MAX_LEN_SHADER_NAME - 1] = '\0';

    lastShaderId_++;
    return true;
}

//---------------------------------------------------------
// Desc:   bind input shader so we will use it for rendering
//---------------------------------------------------------
void ShaderMgr::BindShader(ID3D11DeviceContext* pCtx, Shader* pShader)
{
    assert(pCtx);
    assert(pShader);

    static GeometryShader* pPrevGS = nullptr;

    pCtx->VSSetShader     (pShader->GetVS()->GetShader(), nullptr, 0);
    pCtx->IASetInputLayout(pShader->GetVS()->GetInputLayout());
    pCtx->PSSetShader     (pShader->GetPS()->GetShader(), nullptr, 0);

    GeometryShader* pGS = pShader->GetGS();

    if (pPrevGS == pGS)
        return;

    pPrevGS = pGS;

    // if we have a geometry shader we bind it
    if (pGS)
        pCtx->GSSetShader(pGS->GetShader(), nullptr, 0);

    // unbind any geometry shaders for sure
    else
        pCtx->GSSetShader(nullptr, nullptr, 0);
}

//---------------------------------------------------------
// Desc:  is used for depth pre-pass
//---------------------------------------------------------
void ShaderMgr::DepthPrePassBindShaderById(ID3D11DeviceContext* pCtx, const ShaderID id)
{
    DepthPrePassBindShader(pCtx, GetShaderById(id));
}

//---------------------------------------------------------
// Desc:  is used for depth pre-pass
//---------------------------------------------------------
void ShaderMgr::DepthPrePassBindShaderByName(ID3D11DeviceContext* pCtx, const char* name)
{
    DepthPrePassBindShader(pCtx, GetShaderByName(name));
}

//---------------------------------------------------------
// Desc:  is used for depth pre-pass: we need only vertex shader, and
//        geometry shader if we have such
//---------------------------------------------------------
void ShaderMgr::DepthPrePassBindShader(ID3D11DeviceContext* pCtx, Shader* pShader)
{
    assert(pCtx);
    assert(pShader);

    pCtx->VSSetShader     (pShader->GetVS()->GetShader(), nullptr, 0);
    pCtx->IASetInputLayout(pShader->GetVS()->GetInputLayout());
    pCtx->PSSetShader     (nullptr, nullptr, 0);

    // if we have a geometry shader we bind it
    if (pShader->GetGS())
        pCtx->GSSetShader(pShader->GetGS()->GetShader(), nullptr, 0);

    // unbind any geometry shaders for sure
    else
        pCtx->GSSetShader(nullptr, nullptr, 0);
}

//---------------------------------------------------------
// Desc:   return a ptr to shader by input ID / name
//---------------------------------------------------------
Shader* ShaderMgr::GetShaderById(const ShaderID id) const
{
    return shaders_[GetIdxById(id)];
}

Shader* ShaderMgr::GetShaderByName(const char* name) const
{
    return shaders_[GetIdxByName(name)];
}

//---------------------------------------------------------
// Desc:   return a shader name by input id
//---------------------------------------------------------
const char* ShaderMgr::GetShaderNameById(const ShaderID id)
{
    return names_[GetIdxById(id)].name;
}

//---------------------------------------------------------
// Desc:  return a shader id by input name
//---------------------------------------------------------
ShaderID ShaderMgr::GetShaderIdByName(const char* name) const
{
    return ids_[GetIdxByName(name)];
}

//---------------------------------------------------------
// check if there is a shader by input ID
//---------------------------------------------------------
bool ShaderMgr::HasShaderById(const ShaderID id) const
{
    const index i = ids_.get_idx(id);
    return (ids_.is_valid_index(i) && ids_[i] == id);
}

//---------------------------------------------------------
// get an index of shader by input ID / name
//---------------------------------------------------------
index ShaderMgr::GetIdxById(const ShaderID id) const
{
    const index i = ids_.get_idx(id);

    if (ids_.is_valid_index(i) && ids_[i] == id)
        return i;

    LogErr(LOG, "no shader by id: %d", (int)id);
    return INVALID_SHADER_ID;
}

//---------------------------------------------------------

index ShaderMgr::GetIdxByName(const char* shaderName) const
{
    assert(shaderName && shaderName[0] != '\0');

    for (index i = 1; i < names_.size(); ++i)
    {
        if (strcmp(names_[i].name, shaderName) == 0)
            return i;
    }

    LogErr(LOG, "no shader by name: %s", shaderName);
    return INVALID_SHADER_ID;
}

//---------------------------------------------------------
// does a directory by input path exist?
//---------------------------------------------------------
bool ShaderDirExists(const char* dirPath)
{
    if (!dirPath || dirPath[0] == '\0')
    {
        LogErr(LOG, ERR_EMPTY_PATH);
        return false;
    }

    const DWORD ftyp = GetFileAttributesA(dirPath);

    if (ftyp == INVALID_FILE_ATTRIBUTES)
    {
        LogErr(LOG, "wrong path: %s", dirPath);
        return false;
    }

    return (ftyp & FILE_ATTRIBUTE_DIRECTORY);
}

} // namespace
