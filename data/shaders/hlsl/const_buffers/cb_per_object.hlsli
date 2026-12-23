//==================================================================================
// Filename:  cb_per_object.hlsli
// Desc:      const buffer for data changed per each object
//==================================================================================

cbuffer cbPerObject : register(b4)
{
    matrix gWorld;
    matrix gWorldViewProj;
    matrix gWorldInvTranspose;
}
