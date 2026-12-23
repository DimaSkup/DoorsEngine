//==================================================================================
// Filename:  cbvs_skinned.hlsli
// Desc:      a const buffer for vertex shaders:
//            contains matrices for bones transformations (model skinning/animation)
//==================================================================================
#ifndef CB_SKINNED_HLSLI
#define CB_SKINNED_HLSLI

cbuffer cbSkinned : register(b9)
{
    // max support of 192 bones per character
    matrix gBoneTransforms[192];

    // max support of 96 bones per character
    //matrix gBoneTransforms[96];
}

#endif