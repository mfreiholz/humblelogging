#include "humblelogging/appender/dailyfileappender.h"
#include "humblelogging/formatter.h"
#include "humblelogging/logevent.h"
#include "../util/filepath.h"
#include "../util/timeformat.h"
#include <algorithm>
#include <functional>
#include <system_error>
#include <vector>

HL_NAMESPACE_BEGIN

namespace
{

bool isDate(const std::string& s)
{
	if (s.length() != 10 || s[4] != '-' || s[7] != '-')
		return false;
	for (size_t i = 0; i < s.length(); ++i)
	{
		if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9'))
			return false;
	}
	return true;
}

} // namespace

DailyFileAppender::DailyFileAppender(const std::string& filename, bool immediate, int maxFiles)
	: Appender()
	, _filename(makeAbsolute(filename))
	, _immediate(immediate)
	, _maxFiles(maxFiles)
{
}

DailyFileAppender::~DailyFileAppender()
{
	if (_stream.is_open())
	{
		_stream.flush();
		_stream.close();
	}
}

std::filesystem::path DailyFileAppender::getFilePath(const std::string& date) const
{
	auto path = _filename;
	path.replace_filename(_filename.stem().string() + "." + date + _filename.extension().string());
	return path;
}

void DailyFileAppender::log(const LogEvent& logEvent)
{
	std::lock_guard lock(Appender::_mutex);

	if (logEvent.getTime() != _lastTime)
	{
		_lastTime = logEvent.getTime();
		_lastDate = formatLocalTime(_lastTime, "%Y-%m-%d");
	}
	// Events of other threads may arrive slightly out of order around
	// midnight. They are still written into the file of their own date.
	if (_lastDate != _date)
	{
		const bool newDay = _lastDate > _date;
		open(_lastDate);
		if (newDay)
		{
			deleteOldFiles();
		}
	}
	// A failed open or write (e.g. disk full) leaves the stream in an error state.
	// Reopen the file to continue as soon as writing is possible again.
	else if (!_stream.good())
	{
		open(_date);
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

void DailyFileAppender::flush()
{
	std::lock_guard lock(Appender::_mutex);
	_stream.flush();
}

void DailyFileAppender::open(const std::string& date)
{
	if (_stream.is_open())
	{
		_stream.close();
	}
	_stream.clear();
	openLogFile(_stream, getFilePath(date), std::ios::out | std::ios::app);
	_date = date;
}

void DailyFileAppender::deleteOldFiles()
{
	if (_maxFiles <= 0)
	{
		return;
	}

	// Only files named exactly like the ones of this appender.
	const std::string prefix = _filename.stem().string() + ".";
	const std::string suffix = _filename.extension().string();
	std::vector<std::string> dates;
	std::error_code ec;
	std::filesystem::directory_iterator it(_filename.parent_path(), ec), end;
	for (; !ec && it != end; it.increment(ec))
	{
		const std::string name = it->path().filename().string();
		if (name.length() != prefix.length() + 10 + suffix.length()
			|| name.compare(0, prefix.length(), prefix) != 0
			|| name.compare(name.length() - suffix.length(), suffix.length(), suffix) != 0)
		{
			continue;
		}
		const std::string date = name.substr(prefix.length(), 10);
		if (isDate(date) && date != _date)
		{
			dates.push_back(date);
		}
	}

	// The current file counts as one of the files to keep.
	std::sort(dates.begin(), dates.end(), std::greater<std::string>());
	for (size_t i = static_cast<size_t>(_maxFiles) - 1; i < dates.size(); ++i)
	{
		std::filesystem::remove(getFilePath(dates[i]), ec);
	}
}

HL_NAMESPACE_END
