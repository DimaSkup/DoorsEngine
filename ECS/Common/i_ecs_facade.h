/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename:  i_ecs_facade.h
    Desc:      this facade is used to get some data from other modules of the engine
    Created:   02.12.2026 by DimaSkup
\**********************************************************************************/
#pragma once
#include <types.h>
#include <math/vec2.h>

namespace ECS
{

class IECSFacade
{
public:
    virtual Vec2i       GetWndSizeWindowed()                          const = 0;
    virtual Vec2i       GetWndSizeFullscreen()                        const = 0;

    virtual ModelID     GetModelIdByName   (const char* modelName)    const = 0;
    virtual MaterialID  GetMaterialIdByName(const char* matName)      const = 0;
    virtual TexID       GetTexIdByName     (const char* textureName)  const = 0;
    virtual SkeletonID  GetAnimSkeletonId  (const char* skeletonName) const = 0;
    virtual SoundID     GetSoundIdByName   (const char* soundName)    const = 0;

    virtual AnimationID GetAnimId     (const SkeletonID id,         const char* animName)     const = 0;
    virtual float       GetAnimEndTime(const SkeletonID skeletonId, const AnimationID animId) const = 0;
};

} // namespace
