/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: gpu_profiler.h
    Desc:     GPU performance-measurement subsystem

    Created:  14.10.2025 by DimaSkup
\**********************************************************************************/
#pragma once

#include "../Render/enum_r_stages.h"
#include <d3d11.h>

//---------------------------------------------------------
// class: GpuProfiler
//---------------------------------------------------------
class GpuProfiler
{
private:
    static const int MAX_FRAMES = 5;

private:
    struct GpuProfilerData
    {
        D3D11_QUERY_DATA_PIPELINE_STATISTICS renderStats;
        eRenderStage renderStageToObserve;                  // collect pipeline statistics only for this stage

        int          currFrame;            // which of the two sets of queries are we currently issuing?
        int          prevFrame;            // which of the two did we last collect?

        // queries ring buffers to prevent CPU stalling
        ID3D11Query* queriesTsDisjoint[MAX_FRAMES];        // "Timestamp disjoint" query;  records whether timestamps are valid
        ID3D11Query* queriesTs[R_Max][MAX_FRAMES];         // individual timestamp queries for each relevant point in the frame
        ID3D11Query* queriesStat[R_Max][MAX_FRAMES];       // queries for gathering pipeline statistics for each individual timestamp

        float        deltas[R_Max];               // duration in milliseconds of each used rendering stage
        float        deltaTimesAvg[R_Max];        // timings averaged over 0.5 seconds
        float        timingTotalAvg[R_Max];       // accumulated timings within the averaging period

        int          numFramesAvg;                  // frames rendered in current averaging period
        float        timeBeginAvg;                  // time at which current averaging period started

        //uint32       renderStatsMask[MAX_FRAMES];  // bitmask of rendering stages for which we can properly receive pipeline statistics
        eRenderStage timestamps[R_Max];  // used timestamps during the frame
        uint8        numTimestamps;
        bool         avgTimingsWasUpdated;          // if true then we will update average timings for some period of time (usually last 0.5 seconds)
    };


public:
    GpuProfiler();
    ~GpuProfiler();

    void           SwitchMetricsCollection(const bool state);

    void           BeginFrame();
    void           Timestamp(const eRenderStage stage);
    void           EndFrame();

    void           RenderStatBegin(const eRenderStage stage);
    void           RenderStatEnd  (const eRenderStage stage);


    // wait on GPU for last frame's data (not this frame's) to be available
    void           WaitForDataAndUpdate(const float gameTime);
    bool           IsAvgTimingsWasUpdated();

    float          GetDeltaTime          (const eRenderStage stage)   const;
    float          GetDeltaTimeAvg       (const eRenderStage stage)   const;

    const eRenderStage* GetUsedTimestamps()   const;
    int                 GetNumRenderTimings() const;

    void SetRenderStageForStatsCollection(const eRenderStage stage);
    const D3D11_QUERY_DATA_PIPELINE_STATISTICS& GetRenderStats() const;

private:
    bool Init();
    void Shutdown();
    void Reset();

    bool IsRenderPass(const eRenderStage stage) const;

    void CalcDeltaTimes   (const int frame, const float invFreq);
    void CalcDeltaTimesAvg(const float gameTime);
    void CalcPipelineStats(const int frame);

    void DumpDeltas();

private:
    GpuProfilerData* pData_;    // if nullptr, then it means that we currently aren't collecting GPU data
};

//---------------------------------------------------------
// global instace of the GPU profiler
//---------------------------------------------------------
extern GpuProfiler g_GpuProfiler;


//**********************************************************************************
// inline functions
//**********************************************************************************

//---------------------------------------------------------
// get a bitmask of all the used render stages for the last frame
//---------------------------------------------------------
inline const eRenderStage* GpuProfiler::GetUsedTimestamps() const
{
    assert(pData_);
    return pData_->timestamps;
}

//---------------------------------------------------------
// return a number of used render stages for the last frame
//---------------------------------------------------------
inline int GpuProfiler::GetNumRenderTimings() const
{
    assert(pData_);
    return pData_->numTimestamps;
}

//---------------------------------------------------------
// get duration (in milliseconds) of rendering stage for a single frame
//---------------------------------------------------------
inline float GpuProfiler::GetDeltaTime(const eRenderStage rs) const
{
    assert(pData_);
    assert(rs >= 0 && rs < R_Max);
    return pData_->deltas[rs] * 1000.0f;
}

//---------------------------------------------------------
// get duration (in milliseconds) of rendering stage for last 0.5 seconds
//---------------------------------------------------------
inline float GpuProfiler::GetDeltaTimeAvg(const eRenderStage rs) const
{
    assert(pData_);
    assert(rs >= 0 && rs < R_Max);
    return pData_->deltaTimesAvg[rs] * 1000.0f;
}

//---------------------------------------------------------
// get pipeline statistics for a currently chosen rendering stage
//---------------------------------------------------------
inline const D3D11_QUERY_DATA_PIPELINE_STATISTICS& GpuProfiler::GetRenderStats() const
{
    assert(pData_);
    return pData_->renderStats;
}

//---------------------------------------------------------
// setup a rendering stage for which we will collect pipeline statistics (number of vertices, primitives, called shaders, etc.)
//---------------------------------------------------------
inline void GpuProfiler::SetRenderStageForStatsCollection(const eRenderStage stage)
{
    assert(pData_);
    assert(stage >= 0 && stage < R_Max);
    pData_->renderStageToObserve = stage;
}

//---------------------------------------------------------
// is input stage a render pass?
//---------------------------------------------------------
inline bool GpuProfiler::IsRenderPass(const eRenderStage rs) const
{
    constexpr uint32 mask = (1 << R_ShadowPass) |
                            (1 << R_DepthPrepass) |
                            (1 << R_ColorPass) |
                            (1 << R_PostFXPass) |
                            (1 << R_DebugPass);

    return (1 << rs) & mask;
}
