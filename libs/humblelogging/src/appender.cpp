#include "humblelogging/appender.h"
#include "humblelogging/formatter.h"
#include "humblelogging/formatter/simpleformatter.h"
#include "humblelogging/logevent.h"
#include <cassert>

HL_NAMESPACE_BEGIN

Appender::Appender()
	: _formatter(std::make_unique<SimpleFormatter>())
{}

Appender::~Appender()
{}

void Appender::setFormatter(std::unique_ptr<Formatter> formatter)
{
	assert(formatter);

	std::lock_guard lock(_mutex);
	_formatter = std::move(formatter);
	_usesDefaultFormatter = false;
}

void Appender::setLogLevel(int level)
{
	_level.store(level, std::memory_order_relaxed);
}

int Appender::getLogLevel() const
{
	return _level.load(std::memory_order_relaxed);
}

void Appender::setFlushLevel(int level)
{
	_flushLevel.store(level, std::memory_order_relaxed);
}

int Appender::getFlushLevel() const
{
	return _flushLevel.load(std::memory_order_relaxed);
}

void Appender::append(const LogEvent& logEvent)
{
	const int level = logEvent.getLogLevel();
	if (level > getLogLevel())
	{
		return;
	}
	log(logEvent);
	if (level <= getFlushLevel())
	{
		flush();
	}
}

void Appender::flush()
{}

void Appender::setDefaultFormatter(std::unique_ptr<Formatter> formatter)
{
	assert(formatter);

	std::lock_guard lock(_mutex);
	if (!_usesDefaultFormatter)
	{
		return;
	}
	_formatter = std::move(formatter);
}

HL_NAMESPACE_END