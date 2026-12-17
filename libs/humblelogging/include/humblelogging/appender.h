#ifndef HL_APPENDER_H
#define HL_APPENDER_H

#include "humblelogging/defines.h"
#include <memory>
#include <mutex>
#include <string>

HL_NAMESPACE_BEGIN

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
	void setFormatter(std::unique_ptr<Formatter> formatter);

	/*!
		This function is called whenever one of the logging macros is used.
		\see HL_INFO
	*/
	virtual void log(const LogEvent& logEvent) = 0;

protected:
	mutable std::mutex _mutex;
	std::unique_ptr<Formatter> _formatter;

private:
	friend class Factory;

	/*
		Sets the Factory's default Formatter, unless the Appender has its own.
	*/
	void setDefaultFormatter(std::unique_ptr<Formatter> formatter);

	// `true` as long as `setFormatter()` has not been called.
	bool _usesDefaultFormatter = true;
};

HL_NAMESPACE_END
#endif