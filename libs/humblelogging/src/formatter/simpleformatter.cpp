#include "humblelogging/formatter/simpleformatter.h"
#include "humblelogging/logevent.h"
#include "humblelogging/loglevel.h"
#include "../util/timeformat.h"
#include <sstream>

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
	std::string logLevelString = LogLevel::resolveLogLevel(logEvent.getLogLevel());

	std::stringstream ss;
	ss
		<< "[" << formatLocalTime(logEvent.getTime(), "%Y-%m-%d %H:%M:%S") << "]"
		<< "[" << logEvent.getLoggerName() << "]"
		<< "[" << logLevelString << "]"
		<< "[pid=" << logEvent.getPid() << "]"
		<< "[tid=" << logEvent.getTid() << "]"
		<< "[file=" << LogEvent::fileName(logEvent.getFile()) << "]"
		<< "[line=" << logEvent.getLine() << "]"
		<< "[func=" << logEvent.getFunction() << "]"
		<< " "
		<< logEvent.getMessage()
		<< "\n";
	return ss.str(); // optional: std::move(ss.str())
}

HL_NAMESPACE_END
