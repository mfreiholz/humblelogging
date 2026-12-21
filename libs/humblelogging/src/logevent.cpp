#include "humblelogging/logevent.h"
#include "humblelogging/util/processinfo.h"
#include <utility>

HL_NAMESPACE_BEGIN

LogEvent::LogEvent(std::string loggerName, int level, std::string message, int line, std::string file, std::string func,
	std::chrono::system_clock::time_point time)
	: _loggerName(std::move(loggerName))
	, _level(level)
	, _message(std::move(message))
	, _line(line)
	, _file(std::move(file))
	, _function(std::move(func))
	, _time(0)
	, _microseconds(0)
	, _pid(ProcessInfo::getProcessID())
	, _tid(ProcessInfo::getThreadID())
{
	const auto seconds = std::chrono::floor<std::chrono::seconds>(time);
	_time = std::chrono::system_clock::to_time_t(seconds);
	_microseconds = static_cast<int>(std::chrono::duration_cast<std::chrono::microseconds>(time - seconds).count());
}

LogEvent::LogEvent(const LogEvent&) = default;

LogEvent::LogEvent(LogEvent&&) noexcept = default;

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
