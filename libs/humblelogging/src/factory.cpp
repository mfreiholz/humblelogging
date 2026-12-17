#include "humblelogging/factory.h"
#include "humblelogging/appender.h"
#include "humblelogging/configuration.h"
#include "humblelogging/formatter.h"
#include "humblelogging/formatter/simpleformatter.h"
#include "humblelogging/logger.h"
#include "humblelogging/loglevel.h"
#include "humblelogging/version.h"
#include <algorithm>
#include <cassert>
#include <list>
#include <cstring>

HL_NAMESPACE_BEGIN

Factory::Factory()
	: _config(std::make_unique<Configuration>())
	, _defaultFormatter(std::make_unique<SimpleFormatter>())
{}

Factory::~Factory()
{}

Factory& Factory::getInstance()
{
	static Factory _instance;
	return _instance;
}

void Factory::setConfiguration(std::unique_ptr<Configuration> config)
{
	assert(config);

	std::lock_guard lock(_mutex);
	_config = std::move(config);
	for (const auto& logger : _loggers)
	{
		logger->setLogLevel(_config->getLogLevel(logger.get()));
	}
}

void Factory::setDefaultFormatter(std::unique_ptr<Formatter> formatter)
{
	assert(formatter);

	std::lock_guard lock(_mutex);
	_defaultFormatter = std::move(formatter);
	for (const auto& appender : _appenders)
	{
		appender->setDefaultFormatter(_defaultFormatter->clone());
	}
}

void Factory::registerAppender(std::shared_ptr<Appender> appender)
{
	assert(appender);

	std::lock_guard lock(_mutex);
	appender->setDefaultFormatter(_defaultFormatter->clone());
	_appenders.push_back(appender);
	for (const auto& logger : _loggers)
	{
		if (!logger->hasAppender(appender))
		{
			logger->addAppender(appender);
		}
	}
}

std::shared_ptr<Logger> Factory::getLogger(const std::string& name)
{
	std::lock_guard lock(_mutex);
	std::shared_ptr<Logger> l;

	char* tmp = new char[name.length() + 1];
	strcpy(tmp, name.c_str());
	auto node = _loggersTree.findNodeEnd(tmp);
	delete[] tmp;
	if (node)
	{
		l = node->_value;
	}

	if (!l)
	{
		l = std::make_shared<Logger>(name);
		l->setLogLevel(_config->getLogLevel(l.get(), NULL));
		for (const auto& appender : _appenders)
		{
			if (!l->hasAppender(appender))
			{
				l->addAppender(appender);
			}
		}
		_loggers.push_back(l);

		char* tmp = new char[name.length() + 1];
		strcpy(tmp, name.c_str());
		_loggersTree.insert(tmp, l);
		delete[] tmp;
	}
	return l;
}

std::list<std::shared_ptr<Logger>> Factory::getLoggers() const
{
	std::lock_guard lock(_mutex);
	return _loggers;
}

std::string Factory::getVersion() const
{
	return std::string(HL_VERSION);
}

HL_NAMESPACE_END