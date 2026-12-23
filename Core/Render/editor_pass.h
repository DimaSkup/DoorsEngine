/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: editor_pass.h
    Desc:     rendering functional used in the editor
              (drawing texture icons, materials icons, etc.)

    Created:  19.05.2026 by DimaSkup
\**********************************************************************************/
#pragma once
#include <d3d11.h>
#include "frame_buffer.h"     // for rendering to texture

namespace Core
{

class EditorPass
{
public:

    //---------------------------------------------------------
    // model preview parameters (for model editor, or model screenshot tool)
    //---------------------------------------------------------
    enum eModelPreviewParam
    {
        MODEL_ID,                    // which model to render
        MODEL_POS_X,
        MODEL_POS_Y,
        MODEL_POS_Z,
        MODEL_ROT_X,
        MODEL_ROT_Y,
        MODEL_ROT_Z,
        MODEL_SCALE,                 // uniform scale

        CAMERA_POS_X,
        CAMERA_POS_Y,
        CAMERA_POS_Z,
        CAMERA_ROT_X,
        CAMERA_ROT_Y,
        CAMERA_ROT_Z,

        FRAME_BUF_WIDTH,
        FRAME_BUF_HEIGHT,

        ORTHO_MATRIX_VIEW_HEIGHT,
        USE_ORTHO_MATRIX,            // flag: use ortho matrix or not

        BG_COLOR_R,
        BG_COLOR_G,
        BG_COLOR_B,

        NUM_MODEL_PREVIEW_PARAMS,
    };

    //---------------------------------------------------------
    // params for model previewer
    //---------------------------------------------------------
    struct ModelPreviewParams
    {
        // currently selected model for rendering
        ModelID modelId = 0;

        // model transformation
        Vec3 modelPos = { 0,0,0 };
        Vec3 modelRot = { 0,0,0 };
        float modelScale = 1.0f;

        // camera transformation
        Vec3 camPos = { 0,0,-3 };
        Vec3 camRot = { 0,0,0 };

        // frame buffer params (and output image as well)
        Vec2i frameBufSz = { 480, 320 };
        Vec3  bgColor  = { 0.5f, 0.5f, 0.5f };

        // ortho matrix params
        float orthoViewHeight = 1.0f;  // height of the frustum at the near clipping plane
        bool useOrthoMatrix = false;
    };

public:
    ~EditorPass();

    //
    // INITIALIZE
    //
    bool InitMaterialPreview(const Vec2i imageSize);
    bool InitModelPreview(const Vec2i imageSize);
    bool InitMaterialsIcons(const size numBuffers, const Vec2i iconSize);

    //
    // RENDER
    //
    bool RenderMaterialPreview(const MaterialID matId, const float yRotationAngle);
    bool RenderMaterialsIcons(const int matMinIdx, const int matMaxIdx);
    bool RenderModelPreview();

    //
    // GET/SET
    //
    void SetModelPreviewParam(const uint8 param, const float val);
    float GetModelPreviewParam(const uint8 param) const;

    //
    // get SRVs to show it in the editor
    //
    ID3D11ShaderResourceView* GetModelPreviewImage() const
    {
        return modelPreviewFrameBuf_.GetSRV();
    }

    ID3D11ShaderResourceView* GetMaterialPreviewImage() const
    {
        return materialPreviewFrameBuf_.GetSRV();
    }

    ID3D11ShaderResourceView* GetMaterialIconImage(const uint iconIdx) const
    {
        if (iconIdx > materialsFrameBuffers_.size())
            return nullptr;
        //assert(iconIdx < materialsFrameBuffers_.size());
        return materialsFrameBuffers_[iconIdx].GetSRV();
    }

private:
    // for model preview (used in the model browser / screenshot tool)
    FrameBuffer modelPreviewFrameBuf_;

    // for a single material preview (in the material's editor)
    FrameBuffer materialPreviewFrameBuf_;

    // to render materials icons into (for editor's material browser)
    cvector<FrameBuffer> materialsFrameBuffers_;

    ModelPreviewParams modelPreviewParams_;

    uint32 prevMatMinIdx_              : 15;    // previously we have rendered materials by indices in this range
    uint32 prevMatMaxIdx_              : 15;
    uint32 bForceRenderMaterialsIcons_ : 1;     // is set to true after (re)initialization of frame buffers for materials icons
};

} // namespace
