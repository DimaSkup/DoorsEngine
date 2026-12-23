/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  ecs_facade.h
    Desc:      concrete implementation of the facade which is used by the ECS
               to get data from other modules of the engine

    Created:   02.12.2026 by DimaSkup
\**********************************************************************************/

#include <CoreCommon/pch.h>
#include "ecs_facade.h"
#include <Render/crender.h>
#include <Model/model_mgr.h>
#include <Model/animation_mgr.h>
#include <Mesh/material_mgr.h>
#include <Texture/texture_mgr.h>
#include <Sound/sound_mgr.h>

namespace Core
{

Vec2i ECSFacade::GetWndSizeWindowed() const
{
    return Render::g_Render.GetD3D().GetWndSizeWindowed();
}

Vec2i ECSFacade::GetWndSizeFullscreen() const
{
    return Render::g_Render.GetD3D().GetWndSizeFullscreen();
}

ModelID ECSFacade::GetModelIdByName(const char* modelName) const
{
    return g_ModelMgr.GetModelIdByName(modelName);
}

MaterialID ECSFacade::GetMaterialIdByName(const char* matName) const
{
    return g_MaterialMgr.GetMatIdByName(matName);
}

TexID ECSFacade::GetTexIdByName(const char* textureName) const
{
    return g_TextureMgr.GetTexIdByName(textureName);
}

SkeletonID ECSFacade::GetAnimSkeletonId(const char* skeletonName) const
{
    return g_AnimationMgr.GetSkeletonId(skeletonName);
}

SoundID ECSFacade::GetSoundIdByName(const char* soundName) const
{
    return g_SoundMgr.GetSoundIdByName(soundName);
}

AnimationID ECSFacade::GetAnimId(const SkeletonID id, const char* animName) const
{
    return g_AnimationMgr.GetSkeleton(id).GetAnimationId(animName);
}

float ECSFacade::GetAnimEndTime(const SkeletonID skeletonId, const AnimationID animId) const
{
    return g_AnimationMgr.GetSkeleton(skeletonId).GetAnimation(animId).GetEndTime();
}

} // namespace
