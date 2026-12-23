//==================================================================================
// Filename:  cb_per_object.hlsli
// Desc:      const buffer for data changed per each object
//==================================================================================
#ifndef CB_PER_OBJECT_HLSLI
#define CB_PER_OBJECT_HLSLI

cbuffer cbPerObject : register(b4)
{
    matrix gWorld;
    matrix gWorldViewProj;
    matrix gWorldInvTranspose;
}

#endif