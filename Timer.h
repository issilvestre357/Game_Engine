#pragma once

#include <chrono>


class Timer
{
public:

	void start();
	double readMs() const;
	double stop();

private:

	std::chrono::steady_clock::time_point startTime;
	double stoppedMs = 0.0;
	bool running = false;
};