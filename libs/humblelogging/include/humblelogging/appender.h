#ifndef HL_APPENDER_H
#define HL_APPENDER_H

#include "humblelogging/defines.h"
#include "humblelogging/loglevel.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <string>

HL_NAMESPACE_BEGIN

class AsyncAppender;
class Factory;
class Formatter;
class LogEvent;

/*!
	\brief Appenders shows or stores log-events to different locations.

	__Thread-Safety / Subclasses:__ Access to local members should always be protected with `Appender::_mutex`.
*/
class HUMBLE_EXPORT_API Appender
{
public:
	Appender();
	Appender(const Appender&) = delete;
	Appender& operator=(const Appender&) = delete;
	virtual ~Appender();

	/*!
		Sets the formatter for this Appender.
		The Appender takes ownership of the Formatter.

		Appenders without their own Formatter use the default Formatter of the
		Factory, or SimpleFormatter as long as they are not registered.
		A Formatter set by this function is never replaced by the Factory.

		\param[in] formatter
			The new formatter for the Appender.
	*/
	virtual void setFormatter(std::unique_ptr<Formatter> formatter);

	/*!
		Sets the log level of this Appender. Less important events are ignored,
		even if the level of the Logger allows them.
		Default: LogLevel::All
	*/
	void setLogLevel(int level);
	int getLogLevel() const;

	/*!
		Calls `flush()` after every event of this level or a more important one.
		E.g. LogLevel::Error flushes after "error" and "fatal" events.
		Default: LogLevel::Off (never)
	*/
	void setFlushLevel(int level);
	int getFlushLevel() const;

	/*!
		Used by Loggers to log an event: Calls `log()` and `flush()`, depending
		on the log level and flush level of this Appender.
	*/
	void append(const LogEvent& logEvent);

	/*!
		Writes the event, without checking the log level of the Appender.
		This function is called whenever one of the logging macros is used.
		\see HL_INFO
	*/
	virtual void log(const LogEvent& logEvent) = 0;

	/*!
		Writes buffered events to their destination.
		Appenders without buffer don't need to implement it.
	*/
	virtual void flush();

protected:
	mutable std::mutex _mutex;
	std::unique_ptr<Formatter> _formatter;

private:
	friend class AsyncAppender;
	friend class Factory;

	/*
		Sets the Factory's default Formatter, unless the Appender has its own.
	*/
	virtual void setDefaultFormatter(std::unique_ptr<Formatter> formatter);

	// `true` as long as `setFormatter()` has not been called.
	bool _usesDefaultFormatter = true;

	// Atomic, because they are checked without lock for every log event.
	std::atomic<int> _level{LogLevel::All};
	std::atomic<int> _flushLevel{LogLevel::Off};
};

HL_NAMESPACE_END
#endif