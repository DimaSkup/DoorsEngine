/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: animation_mgr.cpp
    Desc:

    Created:  02.12.2025  by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "animation_mgr.h"
#include <Model/animation_loader.h>
#pragma warning (disable:4996)


namespace Core
{

//---------------------------------------------------------
// GLOBAL instance of the AnimationMgr
//---------------------------------------------------------
AnimationMgr g_AnimationMgr;

//---------------------------------------------------------
// default constructor
//---------------------------------------------------------
AnimationMgr::AnimationMgr()
{
}

//---------------------------------------------------------
// Desc:  1. create a "default/invalid" skeleton
//        2. load animations/skeletons from a file
//---------------------------------------------------------
void AnimationMgr::Init(const char* filepath)
{
    //
    // add default animation which will be return in cases when
    // we want to get skeleton by wrong id or name
    //
    const SkeletonID invSkeletonId = AddSkeleton("invalid");
    assert(invSkeletonId == INVALID_SKELETON_ID);

    SetConsoleColor(YELLOW);
    LogMsg("\n");
    LogMsg("-----------------------------------------------------------");
    LogMsg("                INITIALIZATION: ANIMATIONS                 ");
    LogMsg("-----------------------------------------------------------");
    SetConsoleColor(RESET);

    //
    // load animations/skeletons
    //
    if (IsStrEmpty(filepath))
        LogFatal(LOG, ERR_EMPTY_PATH);

    const TimePoint start = g_Timer.GetTimePoint();
    AnimationLoader animLoader;
    char buf[256];
    int count = 0;

    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    // check if we opened a valid file
    fgets(buf, sizeof(buf), fp);
    if (strncmp(buf, "animations", 10) != 0)
        LogFatal(LOG, "invalid file for animations: %s", filepath);

    // read in each path to animation and load this animation
    while (!feof(fp))
    {
        count = fscanf(fp, "%s", buf);
        assert(count == 1);

        animLoader.Load(buf);
    }

    SetConsoleColor(MAGENTA);
    LogMsg("loading of animations took:  %.3f ms", g_Timer.GetMillisecondsSince(start));
    SetConsoleColor(RESET);
}

//---------------------------------------------------------
// Desc:  add a new skeleton and set a name for it
//---------------------------------------------------------
SkeletonID AnimationMgr::AddSkeleton(const char* name)
{
    if (IsStrEmpty(name))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return 0;
    }

    // alloc new skeleton
    AnimSkeleton* pSkeleton = NEW AnimSkeleton();
    if (!pSkeleton)
    {
        LogErr(LOG, ERR_ALLOC_MEM_FOR, name);
        return 0;
    }

    // init
    SkeletonID id = (SkeletonID)skeletons_.size();

    ids_.push_back(id);
    skeletons_.push_back(pSkeleton);

    names_.push_back(SkeletonName());
    SetSkeletonNameById(id, name);

    pSkeleton->id_ = id;

    return id;
}

//---------------------------------------------------------
// Desc:  return an ID (idx) of skeleton by input name
//---------------------------------------------------------
SkeletonID AnimationMgr::GetSkeletonId(const char* name) const
{
    return ids_[GetIdx(name)];
}

//---------------------------------------------------------
// Desc:  return a ref to skeleton by its id or name
//---------------------------------------------------------
AnimSkeleton& AnimationMgr::GetSkeleton(const SkeletonID id)
{
    return *skeletons_[GetIdx(id)];
}

//---------------------------------------------------------

AnimSkeleton& AnimationMgr::GetSkeleton(const char* name)
{
    return *skeletons_[GetIdx(name)];
}

//---------------------------------------------------------
// Desc:  remove a skeleton by input id
//---------------------------------------------------------
bool AnimationMgr::RemoveSkeleton(const SkeletonID id)
{
    const index idx = GetIdx(id);
    if (idx == 0)
        return false;

    ids_.erase(idx);
    names_.erase(idx);

    SafeDelete(skeletons_[idx]);
    skeletons_.erase(idx);

    LogErr(LOG, "skeleton was removed: %d", id);
    return true;
}

//---------------------------------------------------------
// Desc:  the only way supposed to rename a skeleton by id
//        (because we also need to update names arr in the animation manager)
//---------------------------------------------------------
void AnimationMgr::SetSkeletonNameById(const SkeletonID id, const char* name)
{
    if (IsStrEmpty(name))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return;
    }

    const index idx = GetIdx(id);
    if (idx == 0)
        return;

    snprintf(names_[idx].name,       MAX_LEN_SKELETON_NAME, "%s", name);
    snprintf(skeletons_[idx]->name_, MAX_LEN_SKELETON_NAME, "%s", name);
}

//---------------------------------------------------------
// Desc:  return a number of all the currently loaded skeletons
//---------------------------------------------------------
uint AnimationMgr::GetNumSkeletons() const
{
    return (uint)skeletons_.size();
}

//---------------------------------------------------------
// Desc:  get index of skeleton by its id
//---------------------------------------------------------
index AnimationMgr::GetIdx(const SkeletonID id) const
{
    const index idx = ids_.get_idx(id);

    if (ids_.is_valid_index(idx) && ids_[idx] == id)
        return id;

    LogErr(LOG, ERR_NO_RESOURCE_BY_ID, (int)id);
    DumpSkeletons();
    return 0;
}

//---------------------------------------------------------
// Desc:  get index of skeleton by its name
//---------------------------------------------------------
index AnimationMgr::GetIdx(const char* name) const
{
    if (IsStrEmpty(name))
    {
        LogErr(LOG, ERR_EMPTY_NAME);
        return 0;
    }

    for (index i = 0; i < names_.size(); ++i)
    {
        if (strcmp(names_[i].name, name) == 0)
            return i;
    }

    LogErr(LOG, ERR_NO_RESOURCE_BY_NAME, name);
    DumpSkeletons();
    return 0;
}


//---------------------------------------------------------
// for debug
//---------------------------------------------------------
void AnimationMgr::DumpSkeletons() const
{
    printf("\n\nDUMP all the skeletons in animation mgr:\n");
    printf(" - num skeletons: %d\n", (int)skeletons_.size());

    for (int i = 0; AnimSkeleton* pSkeleton : skeletons_)
    {
        const char* skeletonName = names_[i].name;
        const int   numAnims     = (int)pSkeleton->animations_.size();

        printf("\tskeleton_%u:  %-36s animations %d\n", i++, skeletonName, numAnims);
    }
    printf("\n");
}

} // namespace
