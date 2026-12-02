#include "Globals.h"
#include "Timer.h"


void Timer::start()
{
	startTime = std::chrono::steady_clock::now();
	running = true;
}

double Timer::readMs() const
{
	if (!running)
	{
		return stoppedMs;
	}
	
	const std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - startTime;
	return elapsed.count();

}

double Timer::stop()
{
	stoppedMs = readMs();
	running = false;

	return stoppedMs;
}