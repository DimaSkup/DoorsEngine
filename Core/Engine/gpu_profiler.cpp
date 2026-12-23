/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: gpu_profiler.cpp
    Desc:     GPU performance-measurement subsystem implementation

    Created:  14.10.2025 by DimaSkup
\**********************************************************************************/
#include <CoreCommon/pch.h>
#include "gpu_profiler.h"
#include <Render/d3dclass.h>


//---------------------------------------------------------
// global instance of the GPU profiler
//---------------------------------------------------------
GpuProfiler g_GpuProfiler;


//---------------------------------------------------------
// Desc:   constructor 
//---------------------------------------------------------
GpuProfiler::GpuProfiler() :
    pData_(nullptr)
{
    static_assert(R_Max == ARRAYSIZE(s_GpuTimestampNames));
    static_assert(5 == ARRAYSIZE(s_RenderPasses));
}

//---------------------------------------------------------
// Desc:   destructor 
//---------------------------------------------------------
GpuProfiler::~GpuProfiler()
{
    Shutdown();
}

//---------------------------------------------------------
// Desc:  when turn on we initialize the GPU profiler and set metrics gathering;
//        when turn off we shutdown the GPU profiler, release memory, don't do metrics gathering
//---------------------------------------------------------
void GpuProfiler::SwitchMetricsCollection(const bool state)
{
    if (state == false)
    {
        Shutdown();
        return;
    }

    if (!Init())
    {
        LogErr(LOG, "can't init a GPU profiler");
        LogErr(LOG, "can't turn on GPU metrics collection");
        Shutdown();
    }
}

//---------------------------------------------------------
// Desc:   begin measurements for the current frame
//---------------------------------------------------------
void GpuProfiler::BeginFrame()
{
    if (!pData_)
        return;

    ID3D11Query* query = pData_->queriesTsDisjoint[pData_->currFrame];
    Render::g_pContext->Begin(query);

    memset(pData_->timestamps, 0, sizeof(pData_->timestamps));
    pData_->numTimestamps = 0;
    
    Timestamp(R_BeginFrame);
}

//---------------------------------------------------------
// Desc:   make a timestamp according to input type 
//---------------------------------------------------------
void GpuProfiler::Timestamp(const eRenderStage rs)
{
    if (!pData_)
        return;

    assert(rs >= 0 && rs < R_Max);

    const int frame = pData_->currFrame;
    ID3D11Query* query = pData_->queriesTs[rs][frame];
    Render::g_pContext->End(query);

    // set that we used this render stage for this frame
    uint8& numTs = pData_->numTimestamps;
    pData_->timestamps[numTs] = rs;
    numTs++;
}

//---------------------------------------------------------
// Desc:   end measurements for the current frame
//---------------------------------------------------------
void GpuProfiler::EndFrame()
{
    if (!pData_)
        return;

    ID3D11Query* query = pData_->queriesTsDisjoint[pData_->currFrame];
    Render::g_pContext->End(query);

    ++pData_->currFrame;
    if (pData_->currFrame >= MAX_FRAMES)
        pData_->currFrame = 0;
}

//---------------------------------------------------------
// collect pipeline statistics between calling of RenderStatBegin and RenderStatEnd
//---------------------------------------------------------
void GpuProfiler::RenderStatBegin(const eRenderStage rs)
{
    if (!pData_)
        return;

    if (rs != pData_->renderStageToObserve)
        return;

    ID3D11Query* query = pData_->queriesStat[rs][pData_->currFrame];
    Render::g_pContext->Begin(query);
}

//---------------------------------------------------------

void GpuProfiler::RenderStatEnd(const eRenderStage rs)
{
    if (!pData_)
        return;

    if (rs != pData_->renderStageToObserve)
        return;

    const int frame = pData_->currFrame;
    ID3D11Query* query = pData_->queriesStat[rs][frame];
    Render::g_pContext->End(query);

    // set that we collected render statistics for this rendering stage
    //pData_->renderStatsMask[frame] |= (1 << rs);
}

//---------------------------------------------------------
// Desc:  wait for GPU timings, and then update delta times, and average deltas as well
//---------------------------------------------------------
void GpuProfiler::WaitForDataAndUpdate(const float gameTime)
{
    if (pData_->prevFrame < 0)
    {
        // haven't run enough frames yet to have data
        pData_->prevFrame = 0;
        return;
    }

    ID3D11DeviceContext* pCtx = Render::g_pContext;

    int prevFrame = pData_->prevFrame;
    int frame = -1;

    // check if we can get any valid timestamps (from the previous frames)
    for (int i = 0; i < MAX_FRAMES; ++i)
    {
        if (pCtx->GetData(pData_->queriesTsDisjoint[prevFrame], NULL, 0, 0) == S_OK)
        {
            frame = prevFrame;
            i = MAX_FRAMES;  // interrupt the for-loop
        }
        else
        {
            prevFrame--;
            if (prevFrame < 0)
                prevFrame = MAX_FRAMES -1;
        }
    }

    ++pData_->prevFrame;
    if (pData_->prevFrame >= MAX_FRAMES)
        pData_->prevFrame = 0;

    if (frame == -1)
        return;

    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT tsDisjoint;
    if (S_OK != pCtx->GetData(pData_->queriesTsDisjoint[frame], &tsDisjoint, sizeof(tsDisjoint), 0))
    {
        //LogErr(LOG, "can't retrieve timestamp disjoint query data (for frame: %d)", frame);
        return;
    }

    // timestamp queries are only reliable if Disjoint is FALSE.
    if (tsDisjoint.Disjoint)
    {
        // throw out this frame's data
        LogDbg(LOG, "Timestamps disjoint");
        return;
    }

    const float invFreq = 1.0f / (float)(tsDisjoint.Frequency);
    CalcDeltaTimes   (frame, invFreq);
    CalcDeltaTimesAvg(gameTime);
    CalcPipelineStats(frame);
}

//---------------------------------------------------------
// Desc:   if 0.5 seconds passed our averaged timings was
//         recomputed so we check if it was done
//---------------------------------------------------------
bool GpuProfiler::IsAvgTimingsWasUpdated()
{
    const bool ret = pData_->avgTimingsWasUpdated;
    pData_->avgTimingsWasUpdated = false;
    return ret;
}

//*****************************************************************************
//                           PRIVATE METHODS
//*****************************************************************************

//---------------------------------------------------------
// Desc:   create all the queries we'll need
//---------------------------------------------------------
bool GpuProfiler::Init()
{
    ID3D11Device* pDevice = Render::g_pDevice;
    assert(pDevice != nullptr);

    assert(pData_ == nullptr);
    pData_ = NEW(GpuProfilerData);
    assert(pData_);

    // reset all the data to initial state
    Reset();

    HRESULT hr = S_OK;
    D3D11_QUERY_DESC queryDesc;
    queryDesc.Query     = D3D11_QUERY_TIMESTAMP_DISJOINT;
    queryDesc.MiscFlags = 0;

    const char* errFmtDisjoint = "can't create timestamp disjoint query for frame %d!";
    const char* errFmtTS       = "can't create start-frame timestamp query for a stage '%s' (code: %d), frame %d!";
    const char* errFmtStat     = "can't create a query for gathering pipeling statistics for a stage '%s' (code: %d), frame %d";

    //
    // create disjoint timestamp queries
    //
    for (int frame = 0; frame < MAX_FRAMES; ++frame)
    {
        ID3D11Query** ppQuery = &pData_->queriesTsDisjoint[frame];
        assert(*ppQuery == nullptr);

        hr = pDevice->CreateQuery(&queryDesc, ppQuery);
        if (FAILED(hr))
        {
            LogErr(LOG, errFmtDisjoint, frame);
            return false;
        }
    }

    //
    // create timestamp queries
    //
    queryDesc.Query = D3D11_QUERY_TIMESTAMP;

    for (int i = 0; i < R_Max; ++i)
    {
        const eRenderStage s = eRenderStage(i);

        // for each "frame"
        for (int frame = 0; frame < MAX_FRAMES; ++frame)
        {
            ID3D11Query** ppQuery = &pData_->queriesTs[s][frame];
            assert(*ppQuery == nullptr);

            hr = pDevice->CreateQuery(&queryDesc, ppQuery);
            if (FAILED(hr))
            {
                LogErr(LOG, errFmtTS, s_GpuTimestampNames[s], s, frame);
                return false;
            }
        }
    }

    //
    // create queries for gathering pipeline statistics
    //
    queryDesc.Query = D3D11_QUERY_PIPELINE_STATISTICS;

    for (int i = 0; i < R_Max; ++i)
    {
        const eRenderStage s = eRenderStage(i);

        // for each "frame"
        for (int frame = 0; frame < MAX_FRAMES; ++frame)
        {
            ID3D11Query** ppQuery = &pData_->queriesStat[s][frame];
            assert(*ppQuery == nullptr);

            hr = pDevice->CreateQuery(&queryDesc, ppQuery);
            if (FAILED(hr))
            {
                LogErr(LOG, errFmtStat, s_GpuTimestampNames[s], s, frame);
                return false;
            }
        }
    }

    LogMsg(LOG, ": initialized");
    return true;
}

//---------------------------------------------------------
// Desc:   release memory
//---------------------------------------------------------
void GpuProfiler::Shutdown()
{
    if (!pData_)
        return;

    // release all the GPU queries
    for (int frame = 0; frame < MAX_FRAMES; ++frame)
    {
        SafeRelease(&pData_->queriesTsDisjoint[frame]);

        for (int i = 0; i < R_Max; ++i)
        {
            const eRenderStage stage = eRenderStage(i);
            SafeRelease(&pData_->queriesTs[stage][frame]);
            SafeRelease(&pData_->queriesStat[stage][frame]);
        }
    }

    SafeDelete(pData_);

    LogDbg(LOG, "is shutted down");
}

//---------------------------------------------------------
// reset all the GPU profiler's data to initial state (do it before start profiling)
//---------------------------------------------------------
void GpuProfiler::Reset()
{
    assert(pData_);
    memset(pData_, 0, sizeof(*pData_));
    pData_->prevFrame = -1;
}

//---------------------------------------------------------
// gather pipeline statistics for a chosen rendering stage
//---------------------------------------------------------
void GpuProfiler::CalcPipelineStats(const int frame)
{
    assert(pData_);

    const eRenderStage                   stage = pData_->renderStageToObserve;
    D3D11_QUERY_DATA_PIPELINE_STATISTICS& stat = pData_->renderStats;
    ID3D11Query*                         query = pData_->queriesStat[stage][frame];

    if (S_OK != Render::g_pContext->GetData(query, &stat, sizeof(stat), 0))
    {
        LogErr(LOG, "can't get pipeline stats for a stage: %s (code: %d)", s_GpuTimestampNames[stage], stage);
        memset(&stat, 0, sizeof(stat));
    }
}

//---------------------------------------------------------
// compute duration of each render stage on the stack
//---------------------------------------------------------
void GpuProfiler::CalcDeltaTimes(const int frame, const float invFreq)
{
    // reset all the prev deltas
    memset(pData_->deltas, 0, sizeof(pData_->deltas));

    ID3D11DeviceContext* pCtx = Render::g_pContext;
    ID3D11Query*        query = pData_->queriesTs[R_BeginFrame][frame];
    HRESULT                hr = S_OK;
    UINT64              delta = 0;
    UINT64             tsPrev = 0;
    UINT64            tsBegin = 0;
    UINT64         tsPrevPass = 0;
    UINT64                 ts = 0;
    const char*        errMsg = "can't get timestamp data for a stage: %s (code: %d)";

    //
    // get the first timestamp
    //
    hr = pCtx->GetData(query, &tsBegin, sizeof(tsBegin), 0);
    if (hr != S_OK)
    {
        LogDbg(LOG, errMsg, s_GpuTimestampNames[R_BeginFrame], R_BeginFrame);
        return;
    }

    tsPrev = tsBegin;
    tsPrevPass = tsBegin;

    //
    // start from 1 since we've already got a timestamp for a query by idx 0 right before
    //
    for (int i = 1; i < pData_->numTimestamps; ++i)
    {
        const eRenderStage stage = pData_->timestamps[i];
        query = pData_->queriesTs[stage][frame];

        // get a timestamp for the stage
        hr = pCtx->GetData(query, &ts, sizeof(UINT64), 0);
        if (hr != S_OK)
        {
            LogDbg(LOG, errMsg, s_GpuTimestampNames[stage], stage);
            return;
        }

        if (IsRenderPass(stage))
        {
            // calc duration of this pass only starting from the prev pass
            delta = ts - tsPrevPass;
            tsPrevPass = ts;
        }
        else if (stage == R_FullFrame)
        {
            delta = ts - tsBegin;
        }
        else
        {
            delta = ts - tsPrev;
        }
        tsPrev = ts;

        pData_->deltas[stage] = float(delta) * invFreq;
        pData_->timingTotalAvg[stage] += pData_->deltas[stage];  // accumulate duration of the stage for last 0.5 second
    }
}

//---------------------------------------------------------
//---------------------------------------------------------
void GpuProfiler::DumpDeltas()
{
    printf("\nDUMP DELTAS:\n");

    for (int i = 1; i < pData_->numTimestamps; ++i)
    {
        const eRenderStage stage = pData_->timestamps[i];
        printf("%s: %.3f\n", s_GpuTimestampNames[stage], pData_->deltas[stage] * 1000.0f);
    }
    printf("\n");
}

//---------------------------------------------------------
// compute timings averaged over 0.5 seconds
//---------------------------------------------------------
void GpuProfiler::CalcDeltaTimesAvg(const float gameTime)
{
    ++pData_->numFramesAvg;

    // has 0.5 seconds already passed?
    if (gameTime <= (pData_->timeBeginAvg + 0.5f))
        return;

    // reset all the prev averaged timings
    memset(pData_->deltaTimesAvg, 0, sizeof(pData_->deltaTimesAvg));

    const float invNumFramesAvg = 1.0f / pData_->numFramesAvg;

    // go through each used rendering stage and calc its average timing
    for (int i = 0; i < R_Max; ++i)
    {
        const eRenderStage s = eRenderStage(i);
        pData_->deltaTimesAvg[s] = pData_->timingTotalAvg[s] * invNumFramesAvg;
        pData_->timingTotalAvg[s] = 0.0f;
    }

    pData_->numFramesAvg = 0;
    pData_->timeBeginAvg = gameTime;
    pData_->avgTimingsWasUpdated = true;
}
