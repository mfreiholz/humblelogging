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

/*
	Formats the milliseconds of `microseconds` with leading zeros, e.g. "007".
*/
inline std::string formatMilliseconds(int microseconds)
{
	const int ms = microseconds / 1000;
	const char digits[] = {static_cast<char>('0' + ms / 100), static_cast<char>('0' + ms / 10 % 10), static_cast<char>('0' + ms % 10)};
	return std::string(digits, sizeof(digits));
}

/*
	Formats `microseconds` with leading zeros, e.g. "007042".
*/
inline std::string formatMicroseconds(int microseconds)
{
	std::string s = std::to_string(microseconds);
	return s.length() < 6 ? std::string(6 - s.length(), '0') + s : s;
}

HL_NAMESPACE_END
#endif
