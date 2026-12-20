#include "humblelogging/util/patternconfigregistry.h"
#include "humblelogging/loglevel.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <istream>
#include <sstream>

HL_NAMESPACE_BEGIN

static void trim(std::string& s)
{
	s.erase(0, s.find_first_not_of(" \t\n\r\f\v"));
	s.erase(s.find_last_not_of(" \t\n\r\f\v") + 1);
}

PatternConfigRegistry::PatternConfigRegistry()
{}

PatternConfigRegistry::~PatternConfigRegistry()
{}

bool PatternConfigRegistry::loadFromFile(const std::string& filepath)
{
	std::ifstream in;
	_ignoredLines.clear();
	in.open(filepath.c_str(), std::ifstream::binary); // TODO Handle exception?
	if (in.fail() || !in.is_open())
	{
		return false;
	}
	return load(in);
}

bool PatternConfigRegistry::loadFromString(const std::string& buffer)
{
	std::istringstream in(buffer, std::ios_base::in);
	return load(in);
}

bool PatternConfigRegistry::load(std::istream& in)
{
	_ignoredLines.clear();

	std::string line;
	unsigned int lineNumber = 0;
	const auto ignoreLine = [&]() {
		_ignoredLines.push_back("line " + std::to_string(lineNumber) + ": " + line);
	};
	while (std::getline(in, line))
	{
		++lineNumber;
		trim(line);

		// Skip empty lines.
		if (line.empty())
			continue;

		// Skip comments.
		bool skip = false;
		for (std::string::size_type i = 0; i < line.length(); ++i)
		{
			if (line[i] == ' ' || line[i] == '\t')
				continue;
			else if (line[i] == '#')
				skip = true;
			break;
		}
		if (skip)
			continue;

		// Separate <key>=<value>.
		std::size_t pos = std::string::npos;
		if ((pos = line.find_last_of('=')) == std::string::npos)
		{
			ignoreLine();
			continue;
		}
		std::string key = line.substr(0, pos);
		std::string value = line.substr(pos + 1);
		trim(value);
		std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

		// Extract logger name pattern from <key>.
		std::string pattern = "";
		if ((pos = key.find('(')) != std::string::npos)
		{
			std::size_t pos2 = key.find_last_of(')');
			if (pos2 != std::string::npos)
			{
				pattern = key.substr(pos + 1, pos2 - (pos + 1));
			}
			key = key.substr(0, pos);
		}

		// Unknown keys, missing patterns and unknown levels are ignored.
		const int level = LogLevel::resolveLogLevel(value);
		const bool validLevel = level != LogLevel::Off || value == "off";
		if (key.find("logger.level") != 0 || pattern.empty() || !validLevel)
		{
			ignoreLine();
			continue;
		}
		insert(pattern, level);
	}
	return true;
}

void PatternConfigRegistry::insert(const std::string& pattern, int level)
{
	// Without a pattern there is nothing to match (e.g. "logger.level=info").
	if (pattern.empty())
		return;

	// Only a single asterisk at the end makes the pattern recursive.
	if (pattern.find('*') == pattern.length() - 1)
		_recursiveLevels[pattern.substr(0, pattern.length() - 1)] = level;
	else
		_exactLevels[pattern] = level;
}

int PatternConfigRegistry::getLogLevel(const std::string& loggerName) const
{
	const auto exact = _exactLevels.find(loggerName);
	if (exact != _exactLevels.end())
	{
		return exact->second;
	}

	// Search the longest recursive prefix. The empty prefix is the "*" pattern.
	std::string prefix = loggerName;
	while (true)
	{
		const auto recursive = _recursiveLevels.find(prefix);
		if (recursive != _recursiveLevels.end())
		{
			return recursive->second;
		}
		if (prefix.empty())
		{
			return LogLevel::Off;
		}
		prefix.pop_back();
	}
}

HL_NAMESPACE_END
