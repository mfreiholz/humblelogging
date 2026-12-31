#include "humblelogging/appender/rollingfileappender.h"
#include "humblelogging/formatter.h"
#include "../util/filepath.h"

HL_NAMESPACE_BEGIN

RollingFileAppender::RollingFileAppender(const std::string& filename, bool immediate, int maxRoll, uint64_t maxFileSize)
	: Appender()
	, _filename(makeAbsolute(filename))
	, _immediate(immediate)
	, _maxRoll(maxRoll)
	, _maxFileSize(maxFileSize)
{
	roll();
}

RollingFileAppender::~RollingFileAppender()
{
	if (_stream.is_open())
	{
		_stream.flush();
		_stream.close();
	}
}

void RollingFileAppender::log(const LogEvent& logEvent)
{
	std::lock_guard lock(Appender::_mutex);
	if (!roll())
	{
		return;
	}
	_stream << _formatter->format(logEvent);
	if (_immediate)
	{
		_stream.flush();
	}
}

bool RollingFileAppender::roll()
{
	// A failed write (e.g. disk full) leaves the stream in an error state.
	// Reopen the file to continue as soon as writing is possible again.
	if (!_stream.good())
	{
		_stream.close();
		_stream.clear();
	}
	if (!_stream.is_open())
	{
		openLogFile(_stream, _filename, std::ios::out | std::ios::app | std::ios::ate);
		if (!_stream.is_open())
		{
			return false;
		}
	}
	const std::streampos fpos = _stream.tellp();
	if (fpos < 0)
	{
		return false;
	}
	if (static_cast<uint64_t>(fpos) < _maxFileSize)
	{
		return true;
	}

	// Do the roll (exactly once, no recursion).
	_stream.flush();
	_stream.close();

	std::error_code ec;
	const auto rolledName = [this](int i) {
		auto path = _filename;
		path += "." + std::to_string(i);
		return path;
	};

	std::ios::openmode reopenMode = std::ios::out | std::ios::app | std::ios::ate;
	if (_maxRoll > 0)
	{
		// Drop the oldest, shift file.N-1 -> file.N ... file.1 -> file.2
		std::filesystem::remove(rolledName(_maxRoll), ec);
		for (int i = _maxRoll - 1; i >= 1; --i)
		{
			std::filesystem::rename(rolledName(i), rolledName(i + 1), ec);
		}
		// Current file -> file.1
		std::filesystem::rename(_filename, rolledName(1), ec);
		if (!ec)
		{
			reopenMode = std::ios::out | std::ios::trunc;
		}
		// If the rename failed we reopen in append mode: the file stays
		// oversized and we simply try again on the next log() call.
	}
	else
	{
		// No backups configured: start the file over.
		reopenMode = std::ios::out | std::ios::trunc;
	}

	openLogFile(_stream, _filename, reopenMode);
	return _stream.is_open();
}

void RollingFileAppender::flush()
{
	std::lock_guard lock(Appender::_mutex);
	_stream.flush();
}

HL_NAMESPACE_END
