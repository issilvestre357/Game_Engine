#include "Globals.h"
#include "Logger.h"


Logger& Logger::get()
{
		static Logger instance;
		return instance;
}

void Logger::add(const char* line)
{
	lines.emplace_back(line);
}
