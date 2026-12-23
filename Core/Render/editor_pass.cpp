#include <CoreCommon/pch.h>
#include "editor_pass.h"
#include <Render/CRender.h>
#include "../Model/model_mgr.h"
#include "../Mesh/material_mgr.h"
#include "../Texture/texture_mgr.h"

using namespace DirectX;

namespace Core
{

//---------------------------------------------------------
// bind textures of input material
//---------------------------------------------------------
inline void BindMaterialTextures(const Material& mat)
{
    ID3D11ShaderResourceView* texViews[NUM_TEX_TYPES]{ nullptr };
    g_TextureMgr.GetTexSRVs(mat.texIds, NUM_TEX_TYPES, texViews);
    Render::g_Render.SetTexturesPS(Render::TEX_START_SLOT, NUM_TEX_TYPES, texViews);
}

//---------------------------------------------------------
// destructor
//---------------------------------------------------------
EditorPass::~EditorPass()
{
    modelPreviewFrameBuf_.Shutdown();
    materialPreviewFrameBuf_.Shutdown();

    for (FrameBuffer& fb : materialsFrameBuffers_)
        fb.Shutdown();
    materialsFrameBuffers_.purge();
}

//---------------------------------------------------------
// Desc:   init a single frame buffer which is used to render a preview of material
//         (for the editor's material browser)
// 
// Args:   - imageSize:   frame buffer's dimensions
//---------------------------------------------------------
bool EditorPass::InitMaterialPreview(const Vec2i imageSize)
{
    assert(imageSize.w > 0 && imageSize.h > 0);

    // setup params for the frame buffers
    FrameBufSpec fbSpec;
    memset(&fbSpec, 0, sizeof(fbSpec));

    snprintf(fbSpec.name, sizeof(fbSpec.name), "mat_preview");
    fbSpec.width     = imageSize.w;
    fbSpec.height    = imageSize.h;
    fbSpec.texFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    fbSpec.rtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    fbSpec.srvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    fbSpec.dsvFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
    fbSpec.nearZ     = INTERNAL_FRAME_BUF_NEAR_Z;
    fbSpec.farZ      = INTERNAL_FRAME_BUF_FAR_Z;

    if (!materialPreviewFrameBuf_.Init(fbSpec))
    {
        LogErr(LOG, "can't init a frame buffer");
        return false;
    }

    return true;
}

//---------------------------------------------------------
// Desc:   initialize frame buffers which will be used to render material icons
//         (for material browser in the editor)
// Args:   - numBuffers:  how many buffers we will init
//         - iconSize:    frame buffer's dimensions
//---------------------------------------------------------
bool EditorPass::InitMaterialsIcons(const size numBuffers, const Vec2i iconSize)
{
    assert(numBuffers > 0);
    assert(iconSize.w > 0 && iconSize.h > 0);

    cvector<FrameBuffer>& frameBufs = materialsFrameBuffers_;

    // if we don't have any changes for frame buffers
    //if (frameBufs.size() == numBuffers &&
    //    frameBufs[0].GetWidth() == iconSize.w &&
    //    frameBufs[0].GetHeight() == iconSize.h)
    //    return true;

    // setup params for the frame buffers (we will use the same params for each)
    FrameBufSpec fbSpec;
    memset(&fbSpec, 0, sizeof(fbSpec));

    snprintf(fbSpec.name, sizeof(fbSpec.name), "mat_icons");
    fbSpec.width     = (UINT)iconSize.w;
    fbSpec.height    = (UINT)iconSize.h;
    fbSpec.texFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    fbSpec.rtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    fbSpec.srvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    fbSpec.dsvFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
    fbSpec.nearZ     = INTERNAL_FRAME_BUF_NEAR_Z;
    fbSpec.farZ      = INTERNAL_FRAME_BUF_FAR_Z;

    // release memory from the previous set of frame buffers
    for (FrameBuffer& buf : frameBufs)
        buf.Shutdown();

    // alloc memory for frame buffers and init them
    frameBufs.resize(numBuffers);
    frameBufs.shrink_to_fit();
    assert(frameBufs.size() == numBuffers);

    for (index i = 0; i < numBuffers; ++i)
    {
        if (!frameBufs[i].Init(fbSpec))
        {
            LogErr(LOG, "can't init a frame buffer (idx: %d)", (int)i);
            return false;
        }
    }

    bForceRenderMaterialsIcons_ = true;
    //printf("init buffers: %d\n", numBuffers);

    return true;
}

//---------------------------------------------------------
// Desc:   create and initialize a frame buffer for models rendering
// Args:   - imageSize:  frame buffer's dimensions
//---------------------------------------------------------
bool EditorPass::InitModelPreview(const Vec2i imageSize)
{
    assert(imageSize.w > 0 && imageSize.h > 0);

    // setup params for the frame buffer
    FrameBufSpec fbSpec;
    memset(&fbSpec, 0, sizeof(fbSpec));

    snprintf(fbSpec.name, sizeof(fbSpec.name), "model_preview");
    fbSpec.width     = imageSize.w;
    fbSpec.height    = imageSize.h;
    fbSpec.texFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    fbSpec.rtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    fbSpec.srvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    fbSpec.dsvFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
    fbSpec.nearZ     = INTERNAL_FRAME_BUF_NEAR_Z;
    fbSpec.farZ      = INTERNAL_FRAME_BUF_FAR_Z;

    modelPreviewParams_.frameBufSz = imageSize;

    if (modelPreviewFrameBuf_.Init(fbSpec))
    {
        LogErr(LOG, "can't init a frame buffer");
        return false;
    }

    return true;
}

//---------------------------------------------------------
// Desc:  render a material preview (when we are in the material's editor)
//---------------------------------------------------------
bool EditorPass::RenderMaterialPreview(const MaterialID matId, const float yRotationAngle)
{
    assert(matId != INVALID_MAT_ID);

    // get a sphere model
    const Model&          sphere     = g_ModelMgr.GetModelByName("basic_sphere");
    const MeshGeometry&   sphereMesh = sphere.GetMeshes();

    const VertexBuffer<Vertex3D>& vb = sphereMesh.vb_;
    const IndexBuffer<UINT>&      ib = sphereMesh.ib_;
    const UINT                offset = 0;

    // setup MVP matrix for this icon
    const XMMATRIX W = XMMatrixRotationY(yRotationAngle);
    const XMMATRIX V = XMMatrixTranslation(0, 0, 1.1f);
    const XMMATRIX P = XMMatrixPerspectiveFovLH(1.0f, 1.0f, 0.1f, 100.0f);

    Render::CRender* pRender = &Render::g_Render;
    pRender->UpdateCbEditorIconMVP(XMMatrixTranspose(W*V*P));

    // bind shader and prepare IA for rendering
    pRender->BindShaderByName("MaterialIconShader");
    pRender->SetPrimTopology (D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    pRender->BindVB          (vb.GetAddrOf(), vb.GetStride(), offset);
    pRender->BindIB          (ib.Get(), DXGI_FORMAT_R32_UINT);

    // bind material
    const Material& mat = g_MaterialMgr.GetMatById(matId);
    pRender->SetRenderStates(mat.rsId, mat.bsId, mat.dssId);
    pRender->UpdateCbMaterialColors(mat.ambient, mat.diffuse, mat.specular, mat.reflect);
    BindMaterialTextures(mat);

    // bind a frame buffer and render
    materialPreviewFrameBuf_.BindAndClear();
    pRender->DrawIndexed(ib.GetIndexCount(), 0U, 0U);

    // reset to previous render target and viewport
    materialPreviewFrameBuf_.Unbind();

    return true;
}

//-----------------------------------------------------------------------------
// Desc:   render material icons (just sphere models with particular material) into
//         frame buffers, so later we will use its shader resource views
//         for visualization of materials (in the editor)
//
// Args:   - matMinIdx, matMaxIdx:  render materials only from this range
//-----------------------------------------------------------------------------
bool EditorPass::RenderMaterialsIcons(const int matMinIdx, const int matMaxIdx)
{
    assert(matMinIdx >= 0);
    assert(matMaxIdx >= matMinIdx);
    assert(matMaxIdx <= g_MaterialMgr.GetNumMaterials());

    // check if we really need to render/re-render material icons 
    //bool bSameRange = ((prevMatMinIdx_ == matMinIdx) && (prevMatMaxIdx_ == matMaxIdx));
    //if (!bForceRenderMaterialsIcons_ && bSameRange)
    //    return true;
    //
    //bForceRenderMaterialsIcons_ = false;
    //prevMatMinIdx_ = matMinIdx;
    //prevMatMaxIdx_ = matMaxIdx;


    // get a sphere model
    const ModelID       sphereId   = g_ModelMgr.GetModelIdByName("basic_sphere");
    const Model&        sphere     = g_ModelMgr.GetModelById(sphereId);
    const MeshGeometry& sphereMesh = sphere.GetMeshes();

    const VertexBuffer<Vertex3D>& vb = sphereMesh.vb_;
    const IndexBuffer<UINT>&      ib = sphereMesh.ib_;
    const UINT            indexCount = ib.GetIndexCount();

    // setup world, view and proj matrices
    const XMMATRIX W = XMMatrixIdentity();
    const XMMATRIX V = XMMatrixTranslation(0, 0, 1.1f);
    const XMMATRIX P = XMMatrixPerspectiveFovLH(1.0f, 1.0f, 0.1f, 100.0f);

    // prepare IA for rendering, bind shaders, set matrices
    Render::CRender* pRender = &Render::g_Render;
    pRender->UpdateCbWorld(W);
    pRender->UpdateCbEditorIconMVP(XMMatrixTranspose(W * V * P));
    pRender->BindShaderByName("MaterialIconShader");

    pRender->SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    pRender->BindVB(vb.GetAddrOf(), vb.GetStride(), 0);
    pRender->BindIB(ib.Get(), DXGI_FORMAT_R32_UINT);

    // render material by idx into responsible frame buffer
    for (int matIdx = matMinIdx, fbIdx = 0; matIdx <= matMaxIdx; ++matIdx, ++fbIdx)
    {
        if (fbIdx >= materialsFrameBuffers_.size())
            return true;

        // bind a material
        const Material& m = g_MaterialMgr.GetMatByIdx(matIdx);
        pRender->SetRenderStates(m.rsId, m.bsId, m.dssId);
        pRender->UpdateCbMaterialColors(m.ambient, m.diffuse, m.specular, m.reflect);
        BindMaterialTextures(m);

        // render geometry into frame buffer
        materialsFrameBuffers_[fbIdx].BindAndClear();
        pRender->DrawIndexed(indexCount, 0U, 0U);
        materialsFrameBuffers_[fbIdx].Unbind();
    }

    if (matMaxIdx == (materialsFrameBuffers_.size()-1))
    {
        // bind a material
        const Material& m = g_MaterialMgr.GetMatByIdx(matMaxIdx);
        pRender->SetRenderStates(m.rsId, m.bsId, m.dssId);
        pRender->UpdateCbMaterialColors(m.ambient, m.diffuse, m.specular, m.reflect);
        BindMaterialTextures(m);

        // render geometry into frame buffer
        materialsFrameBuffers_.back().BindAndClear();
        pRender->DrawIndexed(indexCount, 0U, 0U);
        materialsFrameBuffers_.back().Unbind();
    }

    printf("render mat icons [%d, %d] into %d buffers\n", matMinIdx, matMaxIdx, (int)materialsFrameBuffers_.size());

    return true;
}

//---------------------------------------------------------
// Desc:  render a model into responsible frame buffer;
//        later we can use a texture with rendered model for any our purposes
//---------------------------------------------------------
bool EditorPass::RenderModelPreview()
{
    Render::CRender* pRender = &Render::g_Render;

    // prepare model's instance
    const ModelPreviewParams& params = modelPreviewParams_;
    Model&                    model  = g_ModelMgr.GetModelById(params.modelId);
    const MeshGeometry&       meshes = model.GetMeshes();

    // calc model world matrix
    const XMMATRIX S = XMMatrixScaling             (params.modelScale, params.modelScale, params.modelScale);
    const XMMATRIX R = XMMatrixRotationRollPitchYaw(params.modelRot.x, params.modelRot.y, params.modelRot.z);
    const XMMATRIX T = XMMatrixTranslation         (params.modelPos.x, params.modelPos.y, params.modelPos.z);

    // transform camera and calc view matrix 
    const XMVECTOR eyePos   = { params.camPos.x, params.camPos.y, params.camPos.z };
    const XMMATRIX VR       = XMMatrixRotationRollPitchYaw(params.camRot.x, params.camRot.y, params.camRot.z);

    const XMVECTOR focusPos = { 0,0,0 };
    const XMVECTOR upDir    = { 0,1,0 };
    XMFLOAT3 trCamPos;
    XMStoreFloat3(&trCamPos, XMVector3Transform(eyePos, VR));

    const XMMATRIX V = XMMatrixLookAtLH(XMVector3Transform(eyePos, VR), focusPos, upDir);


    // calc projection / ortho matrix
    XMMATRIX P;
    FrameBuffer& fb = modelPreviewFrameBuf_;
    const float zn = fb.GetNearZ();
    const float zf = fb.GetFarZ();

    if (!params.useOrthoMatrix)
        P = XMMatrixPerspectiveFovLH(DEG_TO_RAD(75), fb.GetAspect(), zn, zf);
    else
        P = XMMatrixOrthographicLH(DEG_TO_RAD(75), params.orthoViewHeight, zn, zf);

   
    // save pos for later restoring
    const XMFLOAT3 prevCamPos = pRender->GetCameraPos();

    // reset render states to prevent rendering bugs
    pRender->ResetRenderStates();

    pRender->UpdateCbEditorIconMVP(DirectX::XMMatrixTranspose(S*R*T*V*P));
    pRender->UpdateCbCameraPos(trCamPos);

    // bind a shader, prepare IA for rendering
    pRender->SetPrimTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    pRender->BindShaderByName("DebugModelShader");
    pRender->BindVB(meshes.vb_.GetAddrOf(), meshes.vb_.GetStride(), 0);
    pRender->BindIB(meshes.ib_.Get(), DXGI_FORMAT_R32_UINT);

    fb.BindAndClear();

    // render each mesh of the model separately so we will receive a complete image
    for (int i = 0; i < model.GetNumSubsets(); ++i)
    {
        const Subset& mesh  = meshes.subsets_[i];
        const Material& m = g_MaterialMgr.GetMatById(mesh.materialId);

        // bind material
        BindMaterialTextures(m);
        pRender->SetRenderStates(m.rsId, m.bsId, m.dssId);
        pRender->UpdateCbMaterialColors(m.ambient, m.diffuse, m.specular, m.reflect);

        // render
        pRender->DrawIndexed(mesh.indexCount, mesh.indexStart, mesh.vertexStart);
    }

    // reset camera position
    pRender->UpdateCbCameraPos(prevCamPos);

    // reset to previous render target and viewport
    fb.Unbind();

    return true;
}

//---------------------------------------------------------
// Desc:  setup a model preview's parameter by input type
//
// NOTE:  input param type is casted to uint8 to we
//        need to cast it to our enum
//---------------------------------------------------------
void EditorPass::SetModelPreviewParam(const uint8 param, const float val)
{
    const eModelPreviewParam type = (eModelPreviewParam)param;
    ModelPreviewParams&    params = modelPreviewParams_;

    if (type >= NUM_MODEL_PREVIEW_PARAMS)
    {
        LogErr(LOG, "invalid input parameter type: %d", (int)param);
        return;
    }

    switch (param)
    {
        // which model to render
        case MODEL_ID:                  params.modelId = (ModelID)val;      break;

        case MODEL_POS_X:               params.modelPos.x = val;            break;
        case MODEL_POS_Y:               params.modelPos.y = val;            break;
        case MODEL_POS_Z:               params.modelPos.z = val;            break;

        case MODEL_ROT_X:               params.modelRot.x = val;            break;
        case MODEL_ROT_Y:               params.modelRot.y = ClampYaw(val);  break;
        case MODEL_ROT_Z:               params.modelRot.z = val;            break;
        case MODEL_SCALE:               params.modelScale = val;            break;

        case CAMERA_POS_X:              params.camPos.x = val;              break;
        case CAMERA_POS_Y:              params.camPos.y = val;              break;
        case CAMERA_POS_Z:              params.camPos.z = val;              break;
        case CAMERA_ROT_X:              params.camRot.x = ClampPitch(val);  break;
        case CAMERA_ROT_Y:              params.camRot.y = ClampYaw(val);    break;
        case CAMERA_ROT_Z:              params.camRot.z = val;              break;

        case FRAME_BUF_WIDTH:           params.frameBufSz.w = (int)val;     break;
        case FRAME_BUF_HEIGHT:          params.frameBufSz.h = (int)val;     break;

        case ORTHO_MATRIX_VIEW_HEIGHT:  params.orthoViewHeight = val;       break;
        case USE_ORTHO_MATRIX:          params.useOrthoMatrix = (bool)val;  break;

        case BG_COLOR_R:                params.bgColor.r = val;             break;
        case BG_COLOR_G:                params.bgColor.g = val;             break;
        case BG_COLOR_B:                params.bgColor.b = val;             break;

        default:
            LogErr(LOG, "invalid input parameter type: %d", (int)param);
    }
}

//---------------------------------------------------------
// Desc:  get a model preview's parameter by input type
//
// NOTE:  input param type is casted to uint8 to we
//        need to cast it to our enum
//---------------------------------------------------------
float EditorPass::GetModelPreviewParam(const uint8 param) const
{
    const eModelPreviewParam  type   = (eModelPreviewParam)param;
    const ModelPreviewParams& params = modelPreviewParams_;

    if (type >= NUM_MODEL_PREVIEW_PARAMS)
    {
        LogErr(LOG, "invalid input parameter type: %d", (int)param);
        return FLT_MIN;
    }


    switch (param)
    {
        // which model to render
        case MODEL_ID:                  return (float)params.modelId;

        case MODEL_POS_X:               return params.modelPos.x;
        case MODEL_POS_Y:               return params.modelPos.y;
        case MODEL_POS_Z:               return params.modelPos.z;
        case MODEL_ROT_X:               return params.modelRot.x;
        case MODEL_ROT_Y:               return params.modelRot.y;
        case MODEL_ROT_Z:               return params.modelRot.z;
        case MODEL_SCALE:               return params.modelScale;

        case CAMERA_POS_X:              return params.camPos.x;
        case CAMERA_POS_Y:              return params.camPos.y;
        case CAMERA_POS_Z:              return params.camPos.z;
        case CAMERA_ROT_X:              return params.camRot.x;
        case CAMERA_ROT_Y:              return params.camRot.y;
        case CAMERA_ROT_Z:              return params.camRot.z;

        case FRAME_BUF_WIDTH:           return (float)params.frameBufSz.w;
        case FRAME_BUF_HEIGHT:          return (float)params.frameBufSz.h;

        case ORTHO_MATRIX_VIEW_HEIGHT:  return (float)params.orthoViewHeight;
        case USE_ORTHO_MATRIX:          return (float)params.useOrthoMatrix;

        case BG_COLOR_R:                return params.bgColor.r;
        case BG_COLOR_G:                return params.bgColor.g;
        case BG_COLOR_B:                return params.bgColor.b;

        default:
            LogErr(LOG, "invalid input parameter type: %d", (int)param);
    }

    return FLT_MIN;
}

} // namespace
