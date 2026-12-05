/*
 * FramerateManager.cpp, part of VCMI engine
 *
 * Authors: listed in file AUTHORS in main folder
 *
 * License: GNU General Public License v2.0 or later
 * Full text of license available in license.txt file, in main folder
 *
 */

#include "StdInc.h"
#include "FramerateManager.h"

#include "../../lib/CConfigHandler.h"

FramerateManager::FramerateManager(int targetFrameRate)
	: targetFrameTime(Duration(std::chrono::seconds(1)) / targetFrameRate)
	, lastFrameIndex(0)
	, lastFrameTimes({})
	, lastTimePoint(Clock::now())
	, vsyncEnabled(settings["video"]["vsync"].Bool())
{
	std::ranges::fill(lastFrameTimes, targetFrameTime);
}

void FramerateManager::framerateDelay()
{
	Duration timeSpentBusy = Clock::now() - lastTimePoint;

	if(!vsyncEnabled && timeSpentBusy < targetFrameTime)
	{
		// if FPS is higher than it should be, then wait some time
		std::this_thread::sleep_for(targetFrameTime - timeSpentBusy);
	}

	// compute actual timeElapsed taking into account actual sleep interval
	// Clamp simulation time only; retain real elapsed durations for FPS measurement.
	TimePoint currentTicks = Clock::now();
	Duration timeElapsed = currentTicks - lastTimePoint;
	const Duration animationElapsed = std::min(timeElapsed, Duration(std::chrono::milliseconds(100)));

	lastTimePoint = currentTicks;
	lastFrameIndex = (lastFrameIndex + 1) % lastFrameTimes.size();
	lastFrameTimes[lastFrameIndex] = timeElapsed;
	elapsedSinceConsumed += animationElapsed;
}

ui32 FramerateManager::getElapsedMilliseconds() const
{
	return std::min(lastFrameTimes[lastFrameIndex], Duration(std::chrono::milliseconds(100))) / std::chrono::milliseconds(1);
}

ui32 FramerateManager::consumeElapsedMilliseconds()
{
	ui32 result = elapsedSinceConsumed / std::chrono::milliseconds(1);
	elapsedSinceConsumed -= std::chrono::milliseconds(result);
	return result;
}

ui32 FramerateManager::getFramerate() const
{
	Duration accumulatedTime = std::accumulate(lastFrameTimes.begin(), lastFrameTimes.end(), Duration());

	auto actualFrameTime = accumulatedTime / lastFrameTimes.size();
	if(actualFrameTime == actualFrameTime.zero())
		return 0;

	return std::round(std::chrono::duration<double>(1) / actualFrameTime);
};

// The overlay reports the existing rolling 60-frame window, including stalls.
double FramerateManager::getActualFrameMs() const
{
	return std::chrono::duration<double, std::milli>(lastFrameTimes[lastFrameIndex]).count();
}

double FramerateManager::getMaxFrameMs() const
{
	return std::chrono::duration<double, std::milli>(*std::max_element(lastFrameTimes.begin(), lastFrameTimes.end())).count();
}

ui32 FramerateManager::getOnePercentLow() const
{
	// ceil(60 * 0.01) == 1: the slowest sample in this short rolling window.
	const double ms = getMaxFrameMs();
	return ms > 0 ? static_cast<ui32>(std::round(1000.0/ms)) : 0;
}
