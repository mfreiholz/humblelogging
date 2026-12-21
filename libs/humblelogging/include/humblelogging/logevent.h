#ifndef HL_LOGEVENT_H
#define HL_LOGEVENT_H

#include "humblelogging/defines.h"
#include <chrono>
#include <ctime>
#include <string>

HL_NAMESPACE_BEGIN

class HUMBLE_EXPORT_API LogEvent final
{
public:
	LogEvent(std::string loggerName, int level, std::string message, int line, std::string file, std::string func,
		std::chrono::system_clock::time_point time = std::chrono::system_clock::now());
	LogEvent(const LogEvent&);
	LogEvent(LogEvent&&) noexcept;
	LogEvent& operator=(const LogEvent&) = delete;
	~LogEvent();

	const std::string& getLoggerName() const { return _loggerName; }
	int getLogLevel() const { return _level; }
	const std::string& getMessage() const { return _message; }
	int getLine() const { return _line; }
	const std::string& getFile() const { return _file; }
	const std::string& getFunction() const { return _function; }
	const time_t& getTime() const { return _time; } // Whole seconds, see also `getMicroseconds()`.
	int getMicroseconds() const { return _microseconds; } // Part of the current second: 0 - 999999
	unsigned int getPid() const { return _pid; }
	unsigned int getTid() const { return _tid; }

	static std::string fileName(const std::string& filePath);

private:
	std::string _loggerName;
	int _level;
	std::string _message;
	int _line;
	std::string _file;
	std::string _function;
	time_t _time;
	int _microseconds;
	unsigned int _pid;
	unsigned int _tid;
};

HL_NAMESPACE_END
#endif