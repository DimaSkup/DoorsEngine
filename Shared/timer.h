// =================================================================================
// Filename:     timer.h
// Description:  this class is a high precision timer that measures
//               the exact time between frames of execution. It's 
//               primary use if for synchronizing objects that 
//               require a standard time frame for movement.
// Revising:     01.08.22
// =================================================================================
#pragma once
#include <chrono>

//---------------------------------------------------------
// some typedefs to get timings
//---------------------------------------------------------
using TimeDurationMs = std::chrono::duration<float, std::milli>;
using TimePoint      = std::chrono::steady_clock::time_point;

//---------------------------------------------------------
// class:  GameTimer
//---------------------------------------------------------
class GameTimer
{
public:
    GameTimer();

    // get time in seconds
    float GetGameTime()  const;

    void Reset();  // is called before message loop
    void Start();  // is called when unpaused
    void Stop();   // is called when paused
    void Tick();   // is called every frame

    //---------------------------------------------------------
    // Desc:  get current point of time (aka timestamp)
    //---------------------------------------------------------
    TimePoint GetTimePoint()
    {
        return std::chrono::steady_clock::now();
    }

    //---------------------------------------------------------
    // get duration in milliseconds between two input time points
    //---------------------------------------------------------
    float GetMilliseconds(const TimePoint& start, const TimePoint& end)
    {
        const TimeDurationMs elapsed = end - start;
        return elapsed.count();
    }

    //---------------------------------------------------------
    // how much time passed since the start (in milliseconds)
    //---------------------------------------------------------
    float GetMillisecondsSince(const TimePoint& start)
    {
        const TimeDurationMs elapsed = GetTimePoint() - start;
        return elapsed.count();
    }

    //---------------------------------------------------------
    // how much time passed since the start (in seconds)
    //---------------------------------------------------------
    float GetSecondsSince(const TimePoint& start)
    {
        return GetMillisecondsSince(start) * 0.001f;
    }

    //---------------------------------------------------------
    // Desc:  return a time (in seconds) passed since the last frame 
    //---------------------------------------------------------
    float GetDeltaTime() const
    {
        return (float)deltaTime_;
    }

private:
    bool isStopped_ = false;

    __int64 currTime_ = 0;
    __int64 pausedTime_ = 0;
    __int64 baseTime_ = 0;
    __int64 prevTime_ = 0;
    __int64 stopTime_ = 0;

    double secondsPerCount_ = 0.0f;  // 1.0 / counts_per_sec
    double deltaTime_       = -1.0f;
};

//---------------------------------------------------------
// global instance
//---------------------------------------------------------
extern GameTimer g_Timer;

