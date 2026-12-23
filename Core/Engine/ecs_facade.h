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
#pragma once
#include <types.h>
#include <math/vec2.h>
#include <ECS/Common/i_ecs_facade.h>

namespace Core
{

class ECSFacade : public ECS::IECSFacade
{
public:
    virtual Vec2i       GetWndSizeWindowed()                          const override;
    virtual Vec2i       GetWndSizeFullscreen()                        const override;

    virtual ModelID     GetModelIdByName   (const char* modelName)    const override;
    virtual MaterialID  GetMaterialIdByName(const char* matName)      const override;
    virtual TexID       GetTexIdByName     (const char* textureName)  const override;
    virtual SkeletonID  GetAnimSkeletonId  (const char* skeletonName) const override;
    virtual SoundID     GetSoundIdByName   (const char* soundName)    const override;

    virtual AnimationID GetAnimId     (const SkeletonID id,         const char* animName)     const override;
    virtual float       GetAnimEndTime(const SkeletonID skeletonId, const AnimationID animId) const override;
};

} // namespace
