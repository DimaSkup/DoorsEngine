//==================================================================================
// Filename:  cb_camera.hlsli
// Desc:      const buffer for camera params
//==================================================================================
#ifndef CB_CAMERA_HLSLI
#define CB_CAMERA_HLSLI

cbuffer cbCamera : register(b7)
{
    matrix gView;
    matrix gProj;
    matrix gInvProj;
    matrix gInvView;
    matrix gViewProj;
    
    float3 gCamPosW;     // camera position in world
    float  gNearZ;
    float  gFarZ;
}

#endif