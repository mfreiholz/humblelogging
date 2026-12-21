#include "humblelogging/formatter/patternformatter.h"
#include "humblelogging/logevent.h"
#include "humblelogging/loglevel.h"
#include "../util/timeformat.h"

HL_NAMESPACE_BEGIN

PatternFormatter::PatternFormatter(const std::string& pattern, const std::string& timePattern)
	: _pattern(pattern)
	, _timePattern(timePattern)
{}

PatternFormatter::PatternFormatter(const PatternFormatter& other)
{
	_pattern = other._pattern;
	_timePattern = other._timePattern;
}

std::unique_ptr<Formatter> PatternFormatter::clone() const
{
	return std::make_unique<PatternFormatter>(*this);
}

std::string PatternFormatter::format(const LogEvent& logEvent) const
{
	// Single pass over the pattern, so inserted values are never parsed again.
	std::string s;
	size_t pos = 0;
	while (pos < _pattern.length())
	{
		const size_t next = _pattern.find('%', pos);
		if (next == std::string::npos)
		{
			s.append(_pattern, pos, std::string::npos);
			break;
		}
		s.append(_pattern, pos, next - pos);
		pos = next;

		const auto consume = [&](const char* placeholder) {
			const size_t length = std::char_traits<char>::length(placeholder);
			if (_pattern.compare(pos, length, placeholder) != 0)
				return false;
			pos += length;
			return true;
		};

		if (consume("%name"))
			s += logEvent.getLoggerName();
		else if (consume("%lls"))
			s += LogLevel::resolveLogLevel(logEvent.getLogLevel());
		else if (consume("%line"))
			s += std::to_string(logEvent.getLine());
		else if (consume("%pid"))
			s += std::to_string(logEvent.getPid());
		else if (consume("%tid"))
			s += std::to_string(logEvent.getTid());
		else if (consume("%filename")) // Must be checked before "%file".
			s += LogEvent::fileName(logEvent.getFile());
		else if (consume("%file"))
			s += logEvent.getFile();
		else if (consume("%func"))
			s += logEvent.getFunction();
		else if (consume("%date"))
			s += formatLocalTime(logEvent.getTime(), _timePattern.c_str());
		else if (consume("%f3"))
			s += formatMilliseconds(logEvent.getMicroseconds());
		else if (consume("%f6"))
			s += formatMicroseconds(logEvent.getMicroseconds());
		else if (consume("%m"))
			s += logEvent.getMessage();
		else
			s += _pattern[pos++]; // Not a placeholder.
	}
	return s;
}

HL_NAMESPACE_END
