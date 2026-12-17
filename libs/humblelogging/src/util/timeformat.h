#ifndef HL_TIMEFORMAT_H
#define HL_TIMEFORMAT_H

#include "humblelogging/defines.h"
#include <ctime>
#include <string>

HL_NAMESPACE_BEGIN

/*
	Thread-safe formatting of `time` as local time.
	See `strftime()` for valid patterns.

	\return Returns an empty string if the result is longer than 255 characters.
*/
inline std::string formatLocalTime(const time_t& time, const char* pattern)
{
	struct tm timeinfo = {};
#ifdef _WIN32
	localtime_s(&timeinfo, &time);
#else
	localtime_r(&time, &timeinfo);
#endif
	char buff[256];
	return std::string(buff, strftime(buff, sizeof(buff), pattern, &timeinfo));
}

HL_NAMESPACE_END
#endif
