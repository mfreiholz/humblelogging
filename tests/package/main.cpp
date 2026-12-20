#include "humblelogging/humblelogging.h"
#include "humblelogging/version.h"
#include <iostream>
#include <memory>

HUMBLE_LOGGER(logger, "package.test");

int main()
{
	using namespace humble::logging;

	Factory& fac = Factory::getInstance();
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::Info));
	fac.registerAppender(std::make_shared<ConsoleAppender>());
	HL_INFO(logger, "Found HumbleLogging " HL_VERSION);

	std::cout << (logger->wouldLog(LogLevel::Info) ? "ok" : "failed") << std::endl;
	return logger->wouldLog(LogLevel::Info) ? 0 : 1;
}
