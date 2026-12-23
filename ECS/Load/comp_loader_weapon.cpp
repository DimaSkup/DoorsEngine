/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: comp_loader_weapon.cpp
    Desc:     functional for loading ECS component: Weapon

    Created:  05.01.2026  by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "../Common/i_ecs_facade.h"
#include "comp_loader_weapon.h"
#pragma warning (disable : 4996)


namespace ECS
{

//---------------------------------------------------------
// forward declaration of private helpers
//---------------------------------------------------------
void ReadWpnParams      (FILE* fp, Weapon& wpn, EntityMgr* pEnttMgr);
void SetWeaponType      (const char* wpnType, Weapon& wpn);
void BindWeaponSkeleton (const char* skeletonName, Weapon& wpn, IECSFacade* pFacade);
void BindWeaponSound    (const char* soundType, const char* soundName, Weapon& wpn, IECSFacade* pFacade);
void BindWeaponAnimation(const char* animType, const char* animName, Weapon& wpn, IECSFacade* pFacade);

//---------------------------------------------------------
// Desc:  read weapons' params from a file
//        and bind a Weapon component to related entities
//---------------------------------------------------------
void ComponentLoaderWeapon::Load(const char* filepath, EntityMgr* pEnttMgr)
{
    assert(filepath && filepath[0] != '\0');
    assert(pEnttMgr);

    char buf[128];
    char enttName[64];
    int weaponIdx = 0;
    int count = 0;
    Weapon wpnData;


    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    // read declarations
    while (fgets(buf, sizeof(buf), fp))
    {
        // skip comments and empty lines
        if (buf[0] == ';' || buf[0] == '\n')
            continue;

        // expect beginning of the weapon's declarations
        if (strncmp(buf, "wpn", 3) != 0)
            continue;

        
        count = sscanf(buf, "wpn %s", enttName);
        assert(count == 1);

        wpnData.enttId = pEnttMgr->nameSys_.GetIdByName(enttName);
        if (wpnData.enttId == INVALID_ENTT_ID)
        {
            LogFatal(LOG, ERR_NO_ENTT_BY_NAME, enttName);
        }

        // read data from file and add Weapon component
        ReadWpnParams(fp, wpnData, pEnttMgr);
        pEnttMgr->AddWeaponComponent(wpnData.enttId, wpnData);
    }

    fclose(fp);
}

//---------------------------------------------------------
// read properties of a weapon
//---------------------------------------------------------
void ReadWpnParams(FILE* fp, Weapon& wpn, EntityMgr* pEnttMgr)
{
    assert(fp && pEnttMgr);

    int count = 0;
    char buf[128];
    char prop[64];
    char value[64];
    
    while (fgets(buf, sizeof(buf), fp))
    {
        // we've done here
        if (buf[0] == '}')
            return;

        count = sscanf(buf, "%s %s", prop, value);
        assert(count == 2);


        if (strcmp(prop, "type") == 0)
        {
            SetWeaponType(value, wpn);
        }

        else if (strcmp(prop, "skeleton") == 0)
        {
            BindWeaponSkeleton(value, wpn, pEnttMgr->GetFacade());
        }

        else if (strncmp(prop, "sound", 5) == 0)
        {
            BindWeaponSound(prop, value, wpn, pEnttMgr->GetFacade());
        }

        else if (strncmp(prop, "anim", 4) == 0)
        {
            BindWeaponAnimation(prop, value, wpn, pEnttMgr->GetFacade());
        }

        else
        {
            const char* wpnName = pEnttMgr->nameSys_.GetNameById(wpn.enttId);
            LogFatal(LOG, "unknown property '%s' of weapon '%s'", prop, wpnName);
        }
    }
}

//---------------------------------------------------------
// define a kind of this weapon
//---------------------------------------------------------
void SetWeaponType(const char* wpnType, Weapon& wpn)
{
    assert(wpnType && wpnType[0] != '\0');

    if (strcmp(wpnType, "pistol") == 0)
        wpn.type = ECS::WPN_TYPE_PISTOL;

    else if (strcmp(wpnType, "machine_gun") == 0)
        wpn.type = ECS::WPN_TYPE_MACHINE_GUN;

    else if (strcmp(wpnType, "shotgun") == 0)
        wpn.type = ECS::WPN_TYPE_SHOTGUN;

    else
    {
        LogErr(LOG, "uknown weapon type '%s', so set to default", wpnType);
        wpn.type = ECS::WPN_TYPE_PISTOL;
    }
}

//---------------------------------------------------------
// define which skeleton to use to animate this weapon
//---------------------------------------------------------
void BindWeaponSkeleton(const char* skeletonName, Weapon& wpn, IECSFacade* pFacade)
{
    assert(skeletonName && skeletonName[0] != '\0');
    assert(pFacade);

    // get skeleton's id
    wpn.skeletonId = pFacade->GetAnimSkeletonId(skeletonName);
    assert(wpn.skeletonId != 0);
}

//---------------------------------------------------------
// bind a sound (its ID) to particular action with this weapon
//---------------------------------------------------------
void BindWeaponSound(const char* soundType,
                     const char* soundName,
                     Weapon& wpn,
                     IECSFacade* pFacade)
{
    assert(soundType && soundType[0] != '\0');
    assert(soundName && soundName[0] != '\0');
    assert(pFacade);

    eWeaponSoundType type = eWeaponSoundType(0);

    if (strcmp(soundType, "sound_draw") == 0)
        type = WPN_SOUND_TYPE_DRAW;

    else if (strcmp(soundType, "sound_reload") == 0)
        type = WPN_SOUND_TYPE_RELOAD;

    else if (strcmp(soundType, "sound_shoot") == 0)
        type = WPN_SOUND_TYPE_SHOT;

    else
    {
        LogErr(LOG, "unknown weapon sounds type '%s'", soundType);
        return;
    }

    // bind id of the sound to our weapon
    wpn.soundIds[type] = pFacade->GetSoundIdByName(soundName);
}

//---------------------------------------------------------
// bind an animation to particular action with the weapon
//---------------------------------------------------------
void BindWeaponAnimation(const char* animType,
                         const char* animName,
                         Weapon& wpn,
                         IECSFacade* pFacade)
{
    assert(animType && animType[0] != '\0');
    assert(animName && animName[0] != '\0');
    assert(pFacade);

    // define an animation type
    eWeaponAnimType type = eWeaponAnimType(0);

    if (strcmp(animType, "anim_draw") == 0)
        type = WPN_ANIM_TYPE_DRAW;

    else if (strcmp(animType, "anim_reload") == 0)
        type = WPN_ANIM_TYPE_RELOAD;

    else if (strcmp(animType, "anim_shoot") == 0)
        type = WPN_ANIM_TYPE_SHOT;

    else if (strcmp(animType, "anim_run") == 0)
        type = WPN_ANIM_TYPE_RUN;

    else if (strcmp(animType, "anim_idle") == 0)
        type = WPN_ANIM_TYPE_IDLE;

    else
    {
        LogErr(LOG, "unknown type of weapon animation: %s", animType);
        return;
    }

    assert(wpn.skeletonId != 0);
    const AnimationID animId = pFacade->GetAnimId(wpn.skeletonId, animName);

    // bind animation id to the weapon action
    wpn.animIds[type] = animId;

    // setup a shot interval for this weapon
    if (type == WPN_ANIM_TYPE_SHOT)
    {
        constexpr float intervalScale = 0.4f;
        wpn.shotInterval = pFacade->GetAnimEndTime(wpn.skeletonId, animId) * intervalScale;
    }
}

} // namespace
