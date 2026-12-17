#ifndef HL_PATTERNCONFIGREGISTRY_H
#define HL_PATTERNCONFIGREGISTRY_H

#include "humblelogging/defines.h"
#include <iosfwd>
#include <map>
#include <string>

HL_NAMESPACE_BEGIN

class HUMBLE_EXPORT_API PatternConfigRegistry
{
public:
	PatternConfigRegistry();
	PatternConfigRegistry(const PatternConfigRegistry&) = delete;
	PatternConfigRegistry& operator=(const PatternConfigRegistry&) = delete;
	~PatternConfigRegistry();

	bool loadFromFile(const std::string& filepath);
	bool loadFromString(const std::string& buffer);
	bool load(std::istream& istream);

	void insert(const std::string& pattern, int level);

	/*
		An exact match is preferred over the longest matching recursive pattern.

		\return Returns `LogLevel::Off` if nothing matches.
	*/
	int getLogLevel(const std::string& loggerName) const;

private:
	// Levels of patterns without asterisk, e.g. "core.network".
	std::map<std::string, int> _exactLevels;

	// Levels of patterns with asterisk by their prefix, e.g. "core.network*".
	std::map<std::string, int> _recursiveLevels;
};

HL_NAMESPACE_END
#endif