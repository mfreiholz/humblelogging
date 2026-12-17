#include "humblelogging/appender.h"
#include "humblelogging/formatter.h"
#include "humblelogging/formatter/simpleformatter.h"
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