#include "humblelogging/humblelogging.h"
// Older versions of the library are benchmarked with this file, too.
#if __has_include("humblelogging/appender/asyncappender.h")
#define HAS_ASYNC_APPENDER
#endif
#include <chrono>
#include <cinttypes>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

using namespace humble::logging;
HUMBLE_LOGGER(logger, "default");

int THREAD_COUNT = 1;
uint64_t EVENTS_PER_THREAD = 20000000ull;
bool FORMATTED_MESSAGES = false;

static void logEvents()
{
	if (FORMATTED_MESSAGES)
	{
		for (uint64_t i = 0; i < EVENTS_PER_THREAD; ++i)
			HL_TRACE_F(logger, "A %s doesn't taste like a %s. Surprise!", "apple", "banana");
	}
	else
	{
		for (uint64_t i = 0; i < EVENTS_PER_THREAD; ++i)
			HL_TRACE(logger, "A apple doesn't taste like a banana. Surprise!");
	}
}

/*
  Parameters:
  *.exe [threadCount] [eventsPerThread] [appender] [formatted:bool(0,1)] [formatter] [level]

  Defaults:
	threadCount = 1
	eventsPerThread = 20000000
	appender = none
	formatted = 0
	formatter = simple
	level = all

  Possible values for "appender":
  none, null, console, file, rfile, daily (since 5.1), async (file, since 5.1)

  Possible values for "formatter":
  simple, pattern

  Possible values for "level":
  Same as in the configuration file. All events are "trace" events,
  use e.g. "info" to measure the costs of disabled log events.
*/
int main(int argc, char** argv)
{
	Factory& fac = Factory::getInstance();

	if (argc > 1)
	{
		int threadCount = atoi(argv[1]);
		if (threadCount > 0)
			THREAD_COUNT = threadCount;
	}
	if (argc > 2)
	{
		const uint64_t num = strtoull(argv[2], nullptr, 10);
		if (num > 0)
			EVENTS_PER_THREAD = num;
	}
	if (argc > 4)
	{
		FORMATTED_MESSAGES = atoi(argv[4]) != 0;
	}
	// The default formatter must be set before the appender is registered.
	const std::string formatter = argc > 5 ? argv[5] : "simple";
	if (formatter == "pattern")
	{
		fac.setDefaultFormatter(std::make_unique<PatternFormatter>("%date\t%lls\t%name\t%filename:%line\t%m\n"));
	}
	const std::string level = argc > 6 ? argv[6] : "all";
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::resolveLogLevel(level)));

	const std::string appender = argc > 3 ? argv[3] : "none";
	if (appender == "null")
		fac.registerAppender(std::make_shared<NullAppender>());
	else if (appender == "console")
		fac.registerAppender(std::make_shared<ConsoleAppender>());
	else if (appender == "file")
		fac.registerAppender(std::make_shared<FileAppender>("humble.log", false));
	else if (appender == "rfile")
		fac.registerAppender(std::make_shared<RollingFileAppender>("humble-rolling.log", false, 5, 1024L * 1024L));
#ifdef HAS_ASYNC_APPENDER
	else if (appender == "daily")
		fac.registerAppender(std::make_shared<DailyFileAppender>("humble-daily.log", false));
	else if (appender == "async")
		fac.registerAppender(std::make_shared<AsyncAppender>(std::make_shared<FileAppender>("humble.log", false)));
#endif
	else if (appender != "none")
	{
		fprintf(stderr, "Unknown appender: %s\n", appender.c_str());
		return 2;
	}

	printf("\n");
	printf("Setup\n");
	printf("  Threads: %d\n", THREAD_COUNT);
	printf("  Events per thread: %" PRIu64 "\n", EVENTS_PER_THREAD);
	printf("  Appender: %s\n", appender.c_str());
	printf("  Formatted messages: %s\n", FORMATTED_MESSAGES ? "Yes" : "No");
	printf("  Formatter: %s\n", formatter.c_str());
	printf("  Level: %s\n", level.c_str());
	printf("\n");
	printf("... running - please wait ...\n");
	fflush(stdout);

	// Startup workers.
	// They do not start logging until all of them are ready.
	std::mutex mutex;
	std::condition_variable condition;
	int ready = 0;
	bool go = false;
	std::vector<std::thread> workers;
	for (int i = 0; i < THREAD_COUNT; ++i)
	{
		workers.emplace_back([&]() {
			{
				std::unique_lock lock(mutex);
				++ready;
				condition.notify_all();
				condition.wait(lock, [&]() { return go; });
			}
			logEvents();
		});
	}

	// Run !!!
	std::unique_lock lock(mutex);
	condition.wait(lock, [&]() { return ready == THREAD_COUNT; });
	const auto startedAt = std::chrono::steady_clock::now();
	go = true;
	lock.unlock();
	condition.notify_all();
	for (auto& worker : workers)
		worker.join();
#ifdef HAS_ASYNC_APPENDER
	// Includes the time to write queued events.
	fac.flush();
#endif
	const auto endedAt = std::chrono::steady_clock::now();

	// Prepare result.
	const double seconds = std::chrono::duration<double>(endedAt - startedAt).count();
	const uint64_t logEventsCount = EVENTS_PER_THREAD * static_cast<uint64_t>(THREAD_COUNT);

	printf("\n");
	printf("Done.\n");
	printf("  Events: %" PRIu64 "\n", logEventsCount);
	printf("  Duration: %.0f ms\n", seconds * 1000.0);
	printf("  Throughput: %.0f events/second\n", static_cast<double>(logEventsCount) / seconds);
	printf("\n");

	return 0;
}
