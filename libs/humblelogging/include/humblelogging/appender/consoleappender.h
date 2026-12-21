#ifndef HL_CONSOLEAPPENDER_H
#define HL_CONSOLEAPPENDER_H

#include "humblelogging/appender.h"
#include <iosfwd>

HL_NAMESPACE_BEGIN

/*
	\brief Writes all log output to `stdout` or `stderr`.

	Colors are ANSI escape codes, by log level: fatal bold red, error red,
	warn yellow, info unchanged, debug and trace gray.
*/
class HUMBLE_EXPORT_API ConsoleAppender
	: public Appender
{
public:
	enum class Stream
	{
		StdOut,
		StdErr
	};

	enum class Colors
	{
		// No colors.
		Never,
		// Always colors, also when the output goes to a file or pipe.
		Always,
		// Colors if the stream is a terminal and `NO_COLOR` is not set.
		Auto
	};

	explicit ConsoleAppender(Stream stream = Stream::StdOut, Colors colors = Colors::Never);

	void log(const LogEvent& logEvent) override;
	void flush() override;

private:
	std::ostream& _out;
	bool _colors;
};

HL_NAMESPACE_END
#endif
