// 25.04.2026 by DimaSkup
#pragma once
#include "game_level_base.h"

namespace Game
{

class GameLevelStalker : public GameLevelBase
{
public:
    virtual bool OnInit(
        const char* levelName,
        Core::Engine* pEngine,
        EventMgr* pEventMgr) override;

    virtual bool OnUpdate(const float dt, const float gameTime) override;
    virtual bool OnStop() override;

    virtual void OnMouseEvent() override;
    virtual void OnKeyboardEvent() override;

private:
    void SetupLevelSounds();

    void UpdatePlayerFootstepsSound(const float dt);
    void UpdatePlayerActions(const float dt);
    void UpdateRainbowAnomaly();
    void UpdateRainPos();
    void UpdateThunderstorm(const float dt);
    void UpdateShootSound(const float dt);

private:

    // sounds related stuff
    HANDLE eventStepLDone = nullptr;
  
    bool rainSoundIsPlaying_ = false;

    // rain over player
    EntityID rainEnttId_ = 0;

    // each thunderInterval seconds we play some thunder sound
    int thunderInterval_ = 30;

    SoundID thunderSoundIds_[4] = { 0 };
    SoundID rainSoundId_ = 0;
};

} // namespace
