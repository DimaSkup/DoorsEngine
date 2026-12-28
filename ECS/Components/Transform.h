// *********************************************************************************
// Filename:     Transform.h
// Description:  an ECS component which contains transformation data of entities;
// 
// Created:
// *********************************************************************************
#pragma once

#include <Types.h>
#include <cvector.h>
#include <DirectXMath.h>

namespace ECS
{

__declspec(align(16)) struct Transform
{
    Transform()
    {
        // add invalid data; this data is returned when we ask for wrong entity
        ids.push_back(INVALID_ENTT_ID);
        posAndScale.push_back(DirectX::XMFLOAT4{ 0,0,0,1 });
        rotQuats.push_back(DirectX::XMVECTOR{ 0,0,0,0 });

        worlds.push_back(DirectX::XMMatrixIdentity());
        invWorlds.push_back(DirectX::XMMatrixIdentity());
    }

    cvector<EntityID> ids;
    cvector<DirectX::XMMATRIX> worlds;
    cvector<DirectX::XMMATRIX> invWorlds;    // inverse world matrices
    cvector<DirectX::XMFLOAT4> posAndScale;  // pos (x,y,z); uniform scale (w)
    cvector<DirectX::XMVECTOR> rotQuats;     // rotation quaternion (NOTE: default forward direction for all the entities is <0,0,1>)
};

}
