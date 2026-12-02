#pragma once

#include <string>
#include <vector>

class Logger
{
public:
	
	static Logger& get();

	void add(const char* line);
	void clear() { lines.clear(); }
	const std::vector<std::string>& getLines() const { return lines; }

private:
	Logger() = default;
	std::vector<std::string> lines;
};