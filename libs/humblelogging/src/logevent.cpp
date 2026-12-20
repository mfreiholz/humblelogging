#include "humblelogging/logevent.h"
#include "humblelogging/util/processinfo.h"
#include <utility>

HL_NAMESPACE_BEGIN

LogEvent::LogEvent(std::string loggerName, int level, std::string message, int line, std::string file, std::string func)
	: _loggerName(std::move(loggerName))
	, _level(level)
	, _message(std::move(message))
	, _line(line)
	, _file(std::move(file))
	, _function(std::move(func))
	, _time(time(NULL))
	, _pid(ProcessInfo::getProcessID())
	, _tid(ProcessInfo::getThreadID())
{
}

LogEvent::~LogEvent()
{
}

std::string LogEvent::fileName(const std::string& filePath)
{
	size_t pos2;
	if ((pos2 = filePath.find_last_of("/")) != std::string::npos || (pos2 = filePath.find_last_of("\\")) != std::string::npos)
	{
		return filePath.substr(pos2 + 1);
	}
	return filePath;
}

HL_NAMESPACE_END
