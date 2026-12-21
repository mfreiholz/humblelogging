#include "humblelogging/formatter/simpleformatter.h"
#include "humblelogging/logevent.h"
#include "humblelogging/loglevel.h"
#include "../util/timeformat.h"
#include <string>

HL_NAMESPACE_BEGIN

SimpleFormatter::SimpleFormatter()
{}

SimpleFormatter::SimpleFormatter(const SimpleFormatter&)
{}

std::unique_ptr<Formatter> SimpleFormatter::clone() const
{
	return std::make_unique<SimpleFormatter>(*this);
}

std::string SimpleFormatter::format(const LogEvent& logEvent) const
{
	std::string s;
	s.reserve(128 + logEvent.getLoggerName().length() + logEvent.getFile().length() + logEvent.getFunction().length() + logEvent.getMessage().length());
	s += "[";
	s += formatLocalTime(logEvent.getTime(), "%Y-%m-%d %H:%M:%S");
	s += ".";
	s += formatMilliseconds(logEvent.getMicroseconds());
	s += "][";
	s += logEvent.getLoggerName();
	s += "][";
	s += LogLevel::resolveLogLevel(logEvent.getLogLevel());
	s += "][pid=";
	s += std::to_string(logEvent.getPid());
	s += "][tid=";
	s += std::to_string(logEvent.getTid());
	s += "][file=";
	s += LogEvent::fileName(logEvent.getFile());
	s += "][line=";
	s += std::to_string(logEvent.getLine());
	s += "][func=";
	s += logEvent.getFunction();
	s += "] ";
	s += logEvent.getMessage();
	s += "\n";
	return s;
}

HL_NAMESPACE_END
