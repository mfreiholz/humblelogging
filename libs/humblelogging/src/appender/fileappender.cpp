#include "humblelogging/appender/fileappender.h"
#include "humblelogging/formatter.h"
#include "../util/filepath.h"

HL_NAMESPACE_BEGIN

FileAppender::FileAppender(const std::string& filename, bool immediate)
	: Appender()
	, _filename(makeAbsolute(filename))
	, _stream()
	, _immediate(immediate)
{
	openLogFile(_stream, _filename, std::ios::out | std::ios::app);
}

FileAppender::~FileAppender()
{
	if (_stream.is_open())
	{
		_stream.flush();
		_stream.close();
	}
}

void FileAppender::log(const LogEvent& logEvent)
{
	std::lock_guard lock(Appender::_mutex);

	// A failed open or write (e.g. disk full) leaves the stream in an error state.
	// Reopen the file to continue as soon as writing is possible again.
	if (!_stream.good())
	{
		_stream.close();
		_stream.clear();
		openLogFile(_stream, _filename, std::ios::out | std::ios::app);
	}

	if (_stream.is_open())
	{
		_stream << _formatter->format(logEvent);
		if (_immediate)
		{
			_stream.flush();
		}
	}
}

void FileAppender::flush()
{
	std::lock_guard lock(Appender::_mutex);
	_stream.flush();
}

HL_NAMESPACE_END
