#ifndef HL_DAILYFILEAPPENDER_H
#define HL_DAILYFILEAPPENDER_H

#include "humblelogging/appender.h"
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>

HL_NAMESPACE_BEGIN

/*
	\brief Writes the events of every day to their own file.

	The date (local time) is added before the file extension:
	"logs/app.log" becomes "logs/app.2026-12-21.log". The date of an event
	selects its file, so a restart on the same day appends to its file.
*/
class HUMBLE_EXPORT_API DailyFileAppender
	: public Appender
{
public:
	/*
		\param[in] filename
			Path to log file, without date. A relative path is resolved
			immediately, later changes of the working directory have no effect.
		\param[in] immediate
			If `true` the file is flushed after every event.
		\param[in] maxFiles
			Number of daily files to keep, including the current one. Older
			files are deleted when a new day begins. 0 keeps all files.
	*/
	DailyFileAppender(const std::string& filename, bool immediate = false, int maxFiles = 0);
	~DailyFileAppender() override;

	void log(const LogEvent& logEvent) override;
	void flush() override;

	/*
		Gets the path of the file for `date` ("YYYY-MM-DD").
	*/
	std::filesystem::path getFilePath(const std::string& date) const;

private:
	// \pre Appender::_mutex.lock()
	void open(const std::string& date);
	// \pre Appender::_mutex.lock()
	void deleteOldFiles();

	std::filesystem::path _filename; // Absolute path, without date.
	bool _immediate;
	int _maxFiles;
	std::ofstream _stream;
	std::string _date;      // Date of the open file.
	time_t _lastTime = -1;  // Time of the last event, to skip date calculations.
	std::string _lastDate;  // Date of `_lastTime`.
};

HL_NAMESPACE_END
#endif
