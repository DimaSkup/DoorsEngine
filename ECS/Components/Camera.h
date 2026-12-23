// =================================================================================
// Filename:       Camera.h
// Description     an ECS component for storing data of UVN cameras data
// 
// Created:        14.01.25   by DimaSkup
// =================================================================================
#pragma once

#include "../Common/ECSTypes.h"
#include <Types.h>
#include <map>


namespace ECS
{

// camera's data container
struct CameraData
{
    // frustum properties
    float fovY           = -1.0f;
    float viewportWidth  = -1.0f;
    float viewportHeight = -1.0f;
    //float aspect         = -1.0f;      // aspect ratio = viewport width / viewport height
    float nearZ          = -1.0f;
    float farZ           = -1.0f;

    float nearWndHeight  = -1.0f;
    float farWndHeight   = -1.0f;

    DirectX::XMMATRIX baseView = DirectX::XMMatrixIdentity();
    DirectX::XMMATRIX view     = DirectX::XMMatrixIdentity();
    DirectX::XMMATRIX invView  = DirectX::XMMatrixIdentity();
    DirectX::XMMATRIX proj     = DirectX::XMMatrixIdentity();   // projection matrix
    DirectX::XMMATRIX ortho    = DirectX::XMMatrixIdentity();   // orthographic matrix

    // camera coordinate system with coordinates relative to world space
    DirectX::XMVECTOR right { 1,0,0 };    // world space right vector of the camera
    DirectX::XMVECTOR up    { 0,1,0 };
    DirectX::XMVECTOR target{ 0,0,1 };    // the look_at point in world space

    // defines if camera is fixed at some particular look_at point
    bool bUseLookAtPoint = false;
};

///////////////////////////////////////////////////////////

// ECS component
struct Camera
{
    Camera()
    {
        data.emplace(0, CameraData());
    }

    std::map<EntityID, CameraData> data;
};

}
