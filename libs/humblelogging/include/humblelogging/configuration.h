#ifndef HL_CONFIGURATION_H
#define HL_CONFIGURATION_H

#include "humblelogging/defines.h"
#include "humblelogging/util/patternconfigregistry.h"
#include <string>
#include <vector>

HL_NAMESPACE_BEGIN

class Logger;
class Appender;

/*
	\class Configuration
	\brief Manages log level configuration of logging engine.

	__Config File Syntax:__
	```
	logger.level(<LOGGER-NAME>[*])=<LOG-LEVEL>
	```
	The asterix (\*) is used to indicate recursive behavior.

	__Config File Example:__
	```
	logger.level(*)=fatal
	logger.level(core.network*)=error
	logger.level(core.network.tcp*)=debug
	```
	Valid values for LOG-LEVEL: `off`, `fatal`, `error`, `warn`, `info`, `debug`, `trace`, `all`
	Lines with any other value are ignored, see `getIgnoredLines()`.
*/
class HUMBLE_EXPORT_API Configuration final
{
public:
	Configuration();
	Configuration(int level);
	Configuration(const Configuration&) = delete;
	Configuration& operator=(const Configuration&) = delete;
	~Configuration();

	/*
		Initializes configuration by single LogLevel.

		\param[in] level
			LogLevel for all Loggers.
	*/
	void setupFromLogLevel(int level);

	/*
		Loads configuration from file.

		\param[in] filepath
			Path to file with configuration.
	*/
	bool loadFromFile(const std::string& filepath);

	/*
		Loads configuration from string.

		\param[in] buffer
			String formatted in config-file format.
	*/
	bool loadFromString(const std::string& buffer);

	/*
		Gets all lines which have been ignored by the last `load...()` call,
		because they are invalid. Use it to find typos in the configuration.

		\return List of lines with line number, e.g. "line 3: logger.level(*)=inof"
	*/
	const std::vector<std::string>& getIgnoredLines() const;

	/*
		Gets the log level for a specific logger/appender pair.

		\param logger
			The Logger instance.
		\param appender
			Not used. See `Appender::setLogLevel()` for the level of an Appender.
	*/
	int getLogLevel(Logger* logger, Appender* appender = 0) const;

	/*
		Gets the log level for a specific logger/appender pair.

		\param loggerName
			Name of the Logger.
		\param appender
			Not used. See `Appender::setLogLevel()` for the level of an Appender.
	*/
	int getLogLevel(const std::string& loggerName, Appender* appender = 0) const;

private:
	PatternConfigRegistry _registry;
};

HL_NAMESPACE_END
#endif