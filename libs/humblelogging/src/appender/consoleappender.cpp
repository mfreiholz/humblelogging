#include "humblelogging/appender/consoleappender.h"
#include "humblelogging/formatter.h"
#include "humblelogging/logevent.h"
#include "humblelogging/loglevel.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <io.h>
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <unistd.h>
#endif

HL_NAMESPACE_BEGIN

namespace
{

bool isTerminal(ConsoleAppender::Stream stream)
{
	FILE* file = stream == ConsoleAppender::Stream::StdErr ? stderr : stdout;
#ifdef _WIN32
	return _isatty(_fileno(file)) != 0;
#else
	return isatty(fileno(file)) != 0;
#endif
}

#ifdef _WIN32
// Windows consoles show ANSI escape codes only with this mode.
bool enableVirtualTerminal(ConsoleAppender::Stream stream)
{
	HANDLE handle = GetStdHandle(stream == ConsoleAppender::Stream::StdErr ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);
	DWORD mode = 0;
	if (handle == INVALID_HANDLE_VALUE || !GetConsoleMode(handle, &mode))
		return false;
	return (mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0
		|| SetConsoleMode(handle, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
}
#endif

bool useColors(ConsoleAppender::Stream stream, ConsoleAppender::Colors colors)
{
	if (colors == ConsoleAppender::Colors::Never)
		return false;
	if (colors == ConsoleAppender::Colors::Auto)
	{
		const char* noColor = std::getenv("NO_COLOR");
		if ((noColor && noColor[0] != '\0') || !isTerminal(stream))
			return false;
	}
#ifdef _WIN32
	// Always: also colors for pipes, where the console mode is not available.
	const bool vt = enableVirtualTerminal(stream);
	return vt || colors == ConsoleAppender::Colors::Always;
#else
	return true;
#endif
}

const char* colorCode(int level)
{
	switch (level)
	{
		case LogLevel::Fatal:
			return "\x1b[1;31m";
		case LogLevel::Error:
			return "\x1b[31m";
		case LogLevel::Warn:
			return "\x1b[33m";
		case LogLevel::Debug:
		case LogLevel::Trace:
			return "\x1b[90m";
		default:
			return nullptr;
	}
}

} // namespace

ConsoleAppender::ConsoleAppender(Stream stream, Colors colors)
	: Appender()
	, _out(stream == Stream::StdErr ? std::cerr : std::cout)
	, _colors(useColors(stream, colors))
{
}

void ConsoleAppender::log(const LogEvent& logEvent)
{
	std::lock_guard lock(_mutex);
	std::string text = _formatter->format(logEvent);
	if (_colors)
	{
		if (const char* code = colorCode(logEvent.getLogLevel()))
		{
			// Resets before the line break, so the next line keeps its color.
			const bool newline = !text.empty() && text.back() == '\n';
			if (newline)
				text.pop_back();
			text.insert(0, code);
			text.append("\x1b[0m");
			if (newline)
				text.push_back('\n');
		}
	}
	_out << text;
}

void ConsoleAppender::flush()
{
	std::lock_guard lock(_mutex);
	_out.flush();
}

HL_NAMESPACE_END
