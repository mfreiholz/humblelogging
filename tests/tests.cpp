#include "humblelogging/humblelogging.h"
#include "humblelogging/util/patternconfigregistry.h"
#include "humblelogging/util/processinfo.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <vector>
#ifndef _WIN32
#include <csignal>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#if defined(__linux__)
#include <sys/syscall.h>
#endif
#endif
using namespace humble::logging;

TEST(Util, func_strfmt)
{
	const auto str = strfmt("hello %s!", "world");
	ASSERT_STREQ(str.c_str(), "hello world!");
}

//TEST(Util, MutexTest)
//{
//	Mutex m;
//	std::string buf;
//	auto f1 = [&]() {
//		MutexLockGuard l(m);
//		for (auto i = 0; i < 4096; i++)
//			buf.append("1\n");
//	};
//	auto f2 = [&]() {
//		MutexLockGuard l(m);
//		for (auto i = 0; i < 4096; i++)
//			buf.append("1\n");
//	};
//}

TEST(Util, StrfmtSpecialCases)
{
	EXPECT_EQ(strfmt("100%%"), "100%");
	EXPECT_EQ(strfmt("%s", ""), "");
	EXPECT_EQ(strfmt("%s|%d", std::string(5000, 'x').c_str(), 42), std::string(5000, 'x') + "|42");
#ifndef _WIN32
	// Not a valid character: Must not throw.
	EXPECT_EQ(strfmt("%lc", static_cast<wint_t>(0x110000)), "%lc");
#endif
}

TEST(Configuration, IgnoredLines)
{
	Configuration config;
	ASSERT_TRUE(config.loadFromString(
		"# Comment\n"
		"\n"
		"logger.level(*)=inof\n"
		"logger.level=info\n"
		"logger.level(a)=off\n"
		"no assignment\r\n"
		"unknown.key(a)=info\n"));
	const std::vector<std::string> expected = {
		"line 3: logger.level(*)=inof",
		"line 4: logger.level=info",
		"line 6: no assignment",
		"line 7: unknown.key(a)=info"};
	EXPECT_EQ(config.getIgnoredLines(), expected);

	// Only contains lines of the last call.
	ASSERT_TRUE(config.loadFromString("logger.level(*)=info\n"));
	EXPECT_TRUE(config.getIgnoredLines().empty());
}

TEST(SimpleFormatter, Format)
{
	const LogEvent ev("name", LogLevel::Info, "msg", 42, "/path/to/file.cpp", "func");
	const std::string s = SimpleFormatter().format(ev);
	// Skips the timestamp "[YYYY-MM-DD hh:mm:ss.mmm]".
	ASSERT_GT(s.length(), 25u);
	EXPECT_EQ(s[0], '[');
	EXPECT_EQ(s[20], '.');
	EXPECT_EQ(std::stoi(s.substr(21, 3)), ev.getMicroseconds() / 1000);
	EXPECT_EQ(s.substr(24), "][name][info][pid=" + std::to_string(ev.getPid()) + "][tid=" + std::to_string(ev.getTid()) + "][file=file.cpp][line=42][func=func] msg\n");
}

TEST(Util, PatternConfigRegistryTest)
{
	PatternConfigRegistry reg;
	reg.loadFromString(
		"logger.level(*)=fatal\n"
		"logger.level(one*)=error\n"
		"logger.level(one.two*)=info\n"
		"logger.level(two*)=error\n"
		"logger.level(three.four.five)=debug\n"
		"logger.level(three.four.five.*)=fatal\n");
	ASSERT_EQ(reg.getLogLevel("any"), LogLevel::Fatal);
	ASSERT_EQ(reg.getLogLevel("one"), LogLevel::Error);
	ASSERT_EQ(reg.getLogLevel("one.two"), LogLevel::Info);
	ASSERT_EQ(reg.getLogLevel("one.two.three"), LogLevel::Info);
	ASSERT_EQ(reg.getLogLevel("one.any.other"), LogLevel::Error);
	ASSERT_EQ(reg.getLogLevel("two"), LogLevel::Error);
	ASSERT_EQ(reg.getLogLevel("three.four.five"), LogLevel::Debug);
	ASSERT_EQ(reg.getLogLevel("three.four.five.any"), LogLevel::Fatal);
}

TEST(Util, PatternConfigRegistryIgnoresSiblings)
{
	PatternConfigRegistry reg;
	reg.loadFromString(
		"logger.level(*)=info\n"
		"logger.level(core.b*)=error\n");
	ASSERT_EQ(reg.getLogLevel("core.a"), LogLevel::Info);
	ASSERT_EQ(reg.getLogLevel("core.b"), LogLevel::Error);
	ASSERT_EQ(reg.getLogLevel("core.b.sub"), LogLevel::Error);
	ASSERT_EQ(reg.getLogLevel("core.c"), LogLevel::Info);
}

TEST(Util, PatternConfigRegistryIgnoresMissingPattern)
{
	PatternConfigRegistry reg;
	reg.loadFromString(
		"logger.level(*)=warn\n"
		"logger.level=info\n"
		"logger.level()=info\n"
		"logger.level(one)=debug\n");
	ASSERT_EQ(reg.getLogLevel("any"), LogLevel::Warn);
	ASSERT_EQ(reg.getLogLevel("one"), LogLevel::Debug);
}

TEST(Util, PatternConfigRegistryLongLine)
{
	PatternConfigRegistry reg;
	reg.loadFromString("# " + std::string(5000, 'x') + "\nlogger.level(*)=info");
	ASSERT_EQ(reg.getLogLevel("any"), LogLevel::Info);
}

TEST(Util, PatternConfigRegistryLevelSpacesAndCase)
{
	PatternConfigRegistry reg;
	reg.loadFromString(
		"logger.level(*) = info\r\n"
		"logger.level(one) =\tDEBUG \r\n");
	ASSERT_EQ(reg.getLogLevel("any"), LogLevel::Info);
	ASSERT_EQ(reg.getLogLevel("one"), LogLevel::Debug);
}

TEST(Configuration, CommonConfigurationTest)
{
	auto config = std::make_unique<Configuration>();
	ASSERT_EQ(config->getLogLevel("test", nullptr), LogLevel::All);

	config->setupFromLogLevel(LogLevel::Info);
	ASSERT_EQ(config->getLogLevel("foo.bar", nullptr), LogLevel::Info);
}

TEST(Log, WouldLog)
{
	// Default behavior: Log ALL.
	auto config = std::make_unique<Configuration>();
	ASSERT_EQ(config->getLogLevel("test", nullptr), LogLevel::All);

	auto& fac = Factory::getInstance();
	config = std::make_unique<Configuration>();
	config->setupFromLogLevel(LogLevel::Info);
	fac.setConfiguration(std::move(config));

	auto myLogger = fac.getLogger("MyLogger");
	ASSERT_TRUE(myLogger->wouldLog(LogLevel::Fatal));
	ASSERT_TRUE(myLogger->wouldLog(LogLevel::Error));
	ASSERT_TRUE(myLogger->wouldLog(LogLevel::Info));
	ASSERT_FALSE(myLogger->wouldLog(LogLevel::Debug));
	ASSERT_FALSE(myLogger->wouldLog(LogLevel::Trace));

	// The macros must work with the type returned by `getLogger()`.
	ASSERT_TRUE(HL_IF_FATAL(myLogger));
	ASSERT_TRUE(HL_IF_ERROR(myLogger));
	ASSERT_TRUE(HL_IF_WARN(myLogger));
	ASSERT_TRUE(HL_IF_INFO(myLogger));
	ASSERT_FALSE(HL_IF_DEBUG(myLogger));
	ASSERT_FALSE(HL_IF_TRACE(myLogger));
}

// Remembers the last formatted message.
class CaptureAppender : public Appender
{
public:
	void log(const LogEvent& logEvent) override
	{
		std::lock_guard lock(_mutex);
		last = _formatter->format(logEvent);
	}
	std::string last;
};

TEST(Factory, KeepsCustomFormatter)
{
	auto& fac = Factory::getInstance();
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::All));
	auto l = fac.getLogger("KeepsCustomFormatter");

	// One formatter set before registration, the other one after it.
	auto before = std::make_shared<CaptureAppender>();
	before->setFormatter(std::make_unique<PatternFormatter>("before %m"));
	fac.registerAppender(before);
	auto after = std::make_shared<CaptureAppender>();
	fac.registerAppender(after);
	after->setFormatter(std::make_unique<PatternFormatter>("after %m"));

	fac.getLogger("KeepsCustomFormatter.other");
	fac.setDefaultFormatter(std::make_unique<SimpleFormatter>());
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::All));

	HL_INFO(l, "x");
	ASSERT_EQ(before->last, "before x");
	ASSERT_EQ(after->last, "after x");
}

TEST(Factory, DefaultFormatterUpdatesRegisteredAppenders)
{
	auto& fac = Factory::getInstance();
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::All));
	auto l = fac.getLogger("DefaultFormatter");
	auto appender = std::make_shared<CaptureAppender>();
	fac.registerAppender(appender);

	fac.setDefaultFormatter(std::make_unique<PatternFormatter>("one %m"));
	HL_INFO(l, "x");
	ASSERT_EQ(appender->last, "one x");

	fac.setDefaultFormatter(std::make_unique<PatternFormatter>("two %m"));
	HL_INFO(l, "x");
	ASSERT_EQ(appender->last, "two x");

	fac.setDefaultFormatter(std::make_unique<SimpleFormatter>());
}

TEST(Factory, KeepsManualLogLevel)
{
	auto& fac = Factory::getInstance();
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::Info));
	auto l = fac.getLogger("KeepsManualLogLevel");
	ASSERT_EQ(l->getLogLevel(), LogLevel::Info);

	l->setLogLevel(LogLevel::Error);
	fac.getLogger("KeepsManualLogLevel.other");
	fac.registerAppender(std::make_shared<NullAppender>());
	ASSERT_EQ(l->getLogLevel(), LogLevel::Error);

	// A new configuration applies to all loggers.
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::Warn));
	ASSERT_EQ(l->getLogLevel(), LogLevel::Warn);
}

TEST(Factory, NewLoggerGetsRegisteredAppenders)
{
	auto& fac = Factory::getInstance();
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::All));
	auto appender = std::make_shared<CaptureAppender>();
	fac.registerAppender(appender);

	auto l = fac.getLogger("NewLoggerGetsRegisteredAppenders");
	ASSERT_TRUE(l->hasAppender(appender));
	HL_INFO(l, "x");
	ASSERT_NE(appender->last.find("x"), std::string::npos);
}

// Changes the working directory and restores it at the end of the scope.
class WorkingDirectory
{
public:
	explicit WorkingDirectory(const std::filesystem::path& dir)
		: _old(std::filesystem::current_path())
	{
		std::filesystem::current_path(dir);
	}
	~WorkingDirectory()
	{
		std::filesystem::current_path(_old);
	}

private:
	std::filesystem::path _old;
};

#ifndef _WIN32
// Simulates a full disk with a file size limit and removes the limit again.
template<typename AppenderType>
static void testRecoversAfterWriteError(bool immediate)
{
	const auto path = std::filesystem::temp_directory_path() / ("humblelogging_recover_" + std::to_string(getpid()) + ".log");
	std::filesystem::remove(path);
	{
		// The relative path must still work after the directory has changed.
		const WorkingDirectory dir(path.parent_path());
		AppenderType appender(path.filename().string(), immediate);
		const WorkingDirectory otherDir(path.root_path());
		appender.setFormatter(std::make_unique<PatternFormatter>("%m\n"));
		const LogEvent during("test", LogLevel::Info, std::string(100, 'x'), 1, "file", "func");
		const LogEvent after("test", LogLevel::Info, "after", 1, "file", "func");

		rlimit oldLimit;
		ASSERT_EQ(getrlimit(RLIMIT_FSIZE, &oldLimit), 0);
		const auto oldHandler = std::signal(SIGXFSZ, SIG_IGN);
		rlimit limit = oldLimit;
		limit.rlim_cur = 1000;
		const int limited = setrlimit(RLIMIT_FSIZE, &limit);
		// More than any stream buffer, to fail without `immediate` as well.
		for (int i = 0; i < 1000; ++i)
			appender.log(during);
		const int restored = setrlimit(RLIMIT_FSIZE, &oldLimit);
		std::signal(SIGXFSZ, oldHandler);
		ASSERT_EQ(limited, 0);
		ASSERT_EQ(restored, 0);
		ASSERT_LE(std::filesystem::file_size(path), 1000u);

		appender.log(after);
	}
	std::stringstream content;
	content << std::ifstream(path).rdbuf();
	std::filesystem::remove(path);
	ASSERT_NE(content.str().find("after\n"), std::string::npos);
}

TEST(RollingFileAppender, RecoversAfterWriteError)
{
	testRecoversAfterWriteError<RollingFileAppender>(false);
}

TEST(RollingFileAppender, RecoversAfterWriteErrorImmediate)
{
	testRecoversAfterWriteError<RollingFileAppender>(true);
}

TEST(FileAppender, RecoversAfterWriteError)
{
	testRecoversAfterWriteError<FileAppender>(false);
}

TEST(FileAppender, RecoversAfterWriteErrorImmediate)
{
	testRecoversAfterWriteError<FileAppender>(true);
}
#endif

TEST(RollingFileAppender, RollsFiles)
{
	const auto dir = std::filesystem::temp_directory_path() / "humblelogging_roll";
	std::filesystem::remove_all(dir);
	std::filesystem::create_directory(dir);
	const auto path = (dir / "roll.log").string();
	{
		RollingFileAppender appender(path, true, 2, 10);
		appender.setFormatter(std::make_unique<PatternFormatter>("%m\n"));
		for (const char* msg : {"message 1", "message 2", "message 3", "message 4"})
			appender.log(LogEvent("test", LogLevel::Info, msg, 1, "file", "func"));
	}
	const auto read = [](const std::string& file) {
		std::stringstream content;
		content << std::ifstream(file).rdbuf();
		return content.str();
	};
	EXPECT_EQ(read(path), "message 4\n");
	EXPECT_EQ(read(path + ".1"), "message 3\n");
	EXPECT_EQ(read(path + ".2"), "message 2\n");
	EXPECT_FALSE(std::filesystem::exists(path + ".3"));
	std::filesystem::remove_all(dir);
}

TEST(Util, PatternConfigRegistryExactAndRecursive)
{
	// The order must not matter.
	for (const char* config : {
			 "logger.level(*)=info\nlogger.level(a.b)=debug\nlogger.level(a.b*)=error\n",
			 "logger.level(a.b*)=error\nlogger.level(a.b)=debug\nlogger.level(*)=info\n"})
	{
		PatternConfigRegistry reg;
		reg.loadFromString(config);
		EXPECT_EQ(reg.getLogLevel("a"), LogLevel::Info);
		EXPECT_EQ(reg.getLogLevel("a.b"), LogLevel::Debug);
		EXPECT_EQ(reg.getLogLevel("a.b.c"), LogLevel::Error);
	}
}

TEST(Util, PatternConfigRegistryIgnoresUnknownLevels)
{
	PatternConfigRegistry reg;
	reg.loadFromString(
		"logger.level(*)=info\n"
		"logger.level(*)=inof\n"
		"logger.level(one)=\n"
		"logger.level(two)=debugg\n"
		"logger.level(three)=off\n");
	EXPECT_EQ(reg.getLogLevel("any"), LogLevel::Info);
	EXPECT_EQ(reg.getLogLevel("one"), LogLevel::Info);
	EXPECT_EQ(reg.getLogLevel("two"), LogLevel::Info);
	EXPECT_EQ(reg.getLogLevel("three"), LogLevel::Off);
}

TEST(Util, PatternConfigRegistryNoMatch)
{
	PatternConfigRegistry reg;
	EXPECT_EQ(reg.getLogLevel("any"), LogLevel::Off);
	reg.loadFromString("logger.level(a.b)=debug\n");
	EXPECT_EQ(reg.getLogLevel("a.b.c"), LogLevel::Off);
	EXPECT_EQ(reg.getLogLevel(""), LogLevel::Off);
}

TEST(PatternFormatter, KeepsMessageText)
{
	const PatternFormatter fmt("%name|%m|%line");
	const LogEvent ev("%m", LogLevel::Info, "100%file %date %line", 42, "/path/to/file.cpp", "func");
	ASSERT_EQ(fmt.format(ev), "%m|100%file %date %line|42");
}

TEST(PatternFormatter, AllPlaceholders)
{
	const LogEvent ev("name", LogLevel::Info, "msg", 42, "/path/to/file.cpp", "func");
	const PatternFormatter fmt("%name %lls %m %line %pid %tid %filename %file %func %date", "fixed");
	ASSERT_EQ(fmt.format(ev), "name info msg 42 " + std::to_string(ev.getPid()) + " " + std::to_string(ev.getTid()) + " file.cpp /path/to/file.cpp func fixed");
}

TEST(PatternFormatter, RepeatedAndUnknownPlaceholders)
{
	const LogEvent ev("name", LogLevel::Info, "msg", 42, "file.cpp", "func");
	ASSERT_EQ(PatternFormatter("%m %m 100% %x %").format(ev), "msg msg 100% %x %");
}

TEST(Factory, EmptyLoggerName)
{
	auto& fac = Factory::getInstance();
	auto l = fac.getLogger("");
	ASSERT_EQ(l->getName(), "");
	ASSERT_EQ(fac.getLogger(""), l);
	ASSERT_NE(fac.getLogger("EmptyLoggerName"), l);
}

TEST(Appender, LogsWithoutRegistration)
{
	CaptureAppender appender;
	appender.log(LogEvent("test", LogLevel::Info, "message", 1, "file", "func"));
	ASSERT_NE(appender.last.find("message"), std::string::npos);
}

#if defined(__linux__) || defined(__APPLE__)
static unsigned int systemThreadID()
{
#if defined(__linux__)
	return static_cast<unsigned int>(syscall(SYS_gettid));
#else
	uint64_t id = 0;
	pthread_threadid_np(nullptr, &id);
	return static_cast<unsigned int>(id);
#endif
}
#endif

TEST(Util, ThreadIDs)
{
	const unsigned int id = ProcessInfo::getThreadID();
	unsigned int other = id;
	std::thread([&]() { other = ProcessInfo::getThreadID(); }).join();
	ASSERT_NE(other, id);
	ASSERT_EQ(ProcessInfo::getThreadID(), id);
}

#if defined(__linux__) || defined(__APPLE__)
TEST(Util, ProcessInfoAfterFork)
{
	ASSERT_EQ(ProcessInfo::getProcessID(), static_cast<unsigned int>(getpid()));
	ASSERT_EQ(ProcessInfo::getThreadID(), systemThreadID());

	const pid_t pid = fork();
	ASSERT_GE(pid, 0);
	if (pid == 0)
	{
		const bool ok = ProcessInfo::getProcessID() == static_cast<unsigned int>(getpid())
			&& ProcessInfo::getThreadID() == systemThreadID();
		_exit(ok ? 0 : 1);
	}
	int status = -1;
	ASSERT_EQ(waitpid(pid, &status, 0), pid);
	ASSERT_TRUE(WIFEXITED(status));
	ASSERT_EQ(WEXITSTATUS(status), 0);
}
#endif

TEST(RollingFileAppender, RelativePathAfterDirectoryChange)
{
	const auto root = std::filesystem::temp_directory_path() / "humblelogging_relative";
	std::filesystem::remove_all(root);
	std::filesystem::create_directories(root / "logs");
	std::filesystem::create_directories(root / "other");
	{
		const WorkingDirectory dir(root / "logs");
		RollingFileAppender appender("roll.log", true, 2, 10);
		const WorkingDirectory otherDir(root / "other");
		for (int i = 0; i < 4; ++i)
			appender.log(LogEvent("test", LogLevel::Info, "message", 1, "file", "func"));
	}
	EXPECT_TRUE(std::filesystem::exists(root / "logs" / "roll.log"));
	EXPECT_TRUE(std::filesystem::exists(root / "logs" / "roll.log.1"));
	EXPECT_TRUE(std::filesystem::exists(root / "logs" / "roll.log.2"));
	EXPECT_TRUE(std::filesystem::is_empty(root / "other"));
	std::filesystem::remove_all(root);
}

int main(int argc, char** argv)
{
	// Init Logging.
	Factory::getInstance();
	::testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}
namespace
{
// Captures everything written to `stream` while it exists.
class StreamCapture
{
public:
	explicit StreamCapture(std::ostream& stream)
		: _stream(stream)
		, _old(stream.rdbuf(_buffer.rdbuf()))
	{
	}
	~StreamCapture() { _stream.rdbuf(_old); }
	std::string str() const { return _buffer.str(); }

private:
	std::ostream& _stream;
	std::ostringstream _buffer;
	std::streambuf* _old;
};

std::string logToConsole(ConsoleAppender& appender, int level, std::ostream& stream)
{
	appender.setFormatter(std::make_unique<PatternFormatter>("%lls %m\n"));
	StreamCapture capture(stream);
	appender.log(LogEvent("console", level, "msg", 1, "file.cpp", "func"));
	return capture.str();
}
} // namespace

TEST(ConsoleAppender, WritesToStdOutByDefault)
{
	ConsoleAppender appender;
	EXPECT_EQ(logToConsole(appender, LogLevel::Error, std::cout), "error msg\n");
}

TEST(ConsoleAppender, WritesToStdErr)
{
	ConsoleAppender appender(ConsoleAppender::Stream::StdErr);
	std::string out;
	{
		StreamCapture capture(std::cout);
		EXPECT_EQ(logToConsole(appender, LogLevel::Warn, std::cerr), "warn msg\n");
		out = capture.str();
	}
	EXPECT_EQ(out, "");
}

TEST(ConsoleAppender, ColorsByLevel)
{
	ConsoleAppender appender(ConsoleAppender::Stream::StdOut, ConsoleAppender::Colors::Always);
	EXPECT_EQ(logToConsole(appender, LogLevel::Fatal, std::cout), "\x1b[1;31mfatal msg\x1b[0m\n");
	EXPECT_EQ(logToConsole(appender, LogLevel::Error, std::cout), "\x1b[31merror msg\x1b[0m\n");
	EXPECT_EQ(logToConsole(appender, LogLevel::Warn, std::cout), "\x1b[33mwarn msg\x1b[0m\n");
	EXPECT_EQ(logToConsole(appender, LogLevel::Info, std::cout), "info msg\n");
	EXPECT_EQ(logToConsole(appender, LogLevel::Debug, std::cout), "\x1b[90mdebug msg\x1b[0m\n");
	EXPECT_EQ(logToConsole(appender, LogLevel::Trace, std::cout), "\x1b[90mtrace msg\x1b[0m\n");

	// Without a line break at the end.
	appender.setFormatter(std::make_unique<PatternFormatter>("%m"));
	StreamCapture capture(std::cout);
	appender.log(LogEvent("console", LogLevel::Error, "msg", 1, "file.cpp", "func"));
	EXPECT_EQ(capture.str(), "\x1b[31mmsg\x1b[0m");
}

TEST(ConsoleAppender, NoColorsByDefault)
{
	ConsoleAppender appender;
	EXPECT_EQ(logToConsole(appender, LogLevel::Fatal, std::cout), "fatal msg\n");
}

#ifndef _WIN32
TEST(ConsoleAppender, AutoColorsOnlyForTerminals)
{
	// Tests run with stdout as pipe or file, or with a terminal.
	ConsoleAppender appender(ConsoleAppender::Stream::StdOut, ConsoleAppender::Colors::Auto);
	const char* noColor = std::getenv("NO_COLOR");
	const bool colors = isatty(fileno(stdout)) && !(noColor && noColor[0]);
	EXPECT_EQ(logToConsole(appender, LogLevel::Error, std::cout),
		colors ? "\x1b[31merror msg\x1b[0m\n" : "error msg\n");
}

TEST(ConsoleAppender, AutoColorsRespectNoColor)
{
	const char* old = std::getenv("NO_COLOR");
	const std::string oldValue = old ? old : "";
	setenv("NO_COLOR", "1", 1);
	ConsoleAppender appender(ConsoleAppender::Stream::StdOut, ConsoleAppender::Colors::Auto);
	if (old)
		setenv("NO_COLOR", oldValue.c_str(), 1);
	else
		unsetenv("NO_COLOR");
	EXPECT_EQ(logToConsole(appender, LogLevel::Error, std::cout), "error msg\n");
}
#endif

namespace
{
// Local time point, for tests which depend on the date.
std::chrono::system_clock::time_point localTime(int year, int month, int day, int hour = 12, int microseconds = 0)
{
	std::tm tm = {};
	tm.tm_year = year - 1900;
	tm.tm_mon = month - 1;
	tm.tm_mday = day;
	tm.tm_hour = hour;
	tm.tm_isdst = -1;
	return std::chrono::system_clock::from_time_t(std::mktime(&tm)) + std::chrono::microseconds(microseconds);
}

LogEvent event(const std::string& message, int level = LogLevel::Info,
	std::chrono::system_clock::time_point time = std::chrono::system_clock::now())
{
	return LogEvent("test", level, message, 1, "file.cpp", "func", time);
}

std::string readFile(const std::filesystem::path& path)
{
	std::stringstream content;
	content << std::ifstream(path).rdbuf();
	return content.str();
}

// Records messages and calls of `flush()`.
class RecordingAppender : public Appender
{
public:
	void log(const LogEvent& logEvent) override
	{
		std::lock_guard lock(_mutex);
		messages.push_back(_formatter->format(logEvent));
	}
	void flush() override
	{
		std::lock_guard lock(_mutex);
		++flushes;
	}
	std::vector<std::string> getMessages() const
	{
		std::lock_guard lock(_mutex);
		return messages;
	}
	int getFlushes() const
	{
		std::lock_guard lock(_mutex);
		return flushes;
	}

private:
	std::vector<std::string> messages;
	int flushes = 0;
};

// Blocks in `log()` until `open()` is called.
class GateAppender : public RecordingAppender
{
public:
	void log(const LogEvent& logEvent) override
	{
		{
			std::unique_lock lock(_gateMutex);
			_gate.wait(lock, [this]() { return _open; });
		}
		RecordingAppender::log(logEvent);
	}
	void open()
	{
		std::lock_guard lock(_gateMutex);
		_open = true;
		_gate.notify_all();
	}

private:
	std::mutex _gateMutex;
	std::condition_variable _gate;
	bool _open = false;
};

std::shared_ptr<RecordingAppender> recordMessages()
{
	auto appender = std::make_shared<RecordingAppender>();
	appender->setFormatter(std::make_unique<PatternFormatter>("%m"));
	return appender;
}
} // namespace

// ---- Timestamps

TEST(LogEvent, Microseconds)
{
	const auto time = localTime(2026, 12, 21, 12, 7042);
	const LogEvent ev = event("msg", LogLevel::Info, time);
	EXPECT_EQ(ev.getTime(), std::chrono::system_clock::to_time_t(localTime(2026, 12, 21)));
	EXPECT_EQ(ev.getMicroseconds(), 7042);

	EXPECT_EQ(PatternFormatter("%date.%f3|%f6", "%H:%M:%S").format(ev), "12:00:00.007|007042");
	EXPECT_EQ(PatternFormatter("%f3", "").format(event("x", LogLevel::Info, localTime(2026, 12, 21, 12, 999999))), "999");
	EXPECT_EQ(PatternFormatter("%f6", "").format(event("x", LogLevel::Info, localTime(2026, 12, 21, 12, 0))), "000000");
}

TEST(LogEvent, Copy)
{
	const LogEvent ev = event("msg", LogLevel::Warn, localTime(2026, 12, 21, 12, 5));
	const LogEvent copy(ev);
	EXPECT_EQ(copy.getMessage(), "msg");
	EXPECT_EQ(copy.getLogLevel(), LogLevel::Warn);
	EXPECT_EQ(copy.getTime(), ev.getTime());
	EXPECT_EQ(copy.getMicroseconds(), 5);
	EXPECT_EQ(copy.getTid(), ev.getTid());
}

// ---- Level per appender

TEST(Appender, LogLevel)
{
	auto& fac = Factory::getInstance();
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::All));
	auto all = recordMessages();
	auto warn = recordMessages();
	warn->setLogLevel(LogLevel::Warn);
	EXPECT_EQ(warn->getLogLevel(), LogLevel::Warn);
	EXPECT_EQ(all->getLogLevel(), LogLevel::All);
	fac.registerAppender(all);
	fac.registerAppender(warn);

	auto l = fac.getLogger("AppenderLogLevel");
	HL_DEBUG(l, "debug");
	HL_WARN(l, "warn");
	HL_ERROR(l, "error");
	EXPECT_EQ(all->getMessages(), (std::vector<std::string>{"debug", "warn", "error"}));
	EXPECT_EQ(warn->getMessages(), (std::vector<std::string>{"warn", "error"}));

	// `log()` itself doesn't check the level.
	warn->log(event("direct", LogLevel::Trace));
	EXPECT_EQ(warn->getMessages().back(), "direct");
}

// ---- Flush

TEST(Appender, FlushLevel)
{
	auto appender = recordMessages();
	EXPECT_EQ(appender->getFlushLevel(), LogLevel::Off);
	appender->append(event("fatal", LogLevel::Fatal));
	EXPECT_EQ(appender->getFlushes(), 0);

	appender->setFlushLevel(LogLevel::Error);
	appender->append(event("info", LogLevel::Info));
	EXPECT_EQ(appender->getFlushes(), 0);
	appender->append(event("error", LogLevel::Error));
	EXPECT_EQ(appender->getFlushes(), 1);
	appender->append(event("fatal", LogLevel::Fatal));
	EXPECT_EQ(appender->getFlushes(), 2);

	// Ignored events are not flushed.
	appender->setLogLevel(LogLevel::Off);
	appender->append(event("fatal", LogLevel::Fatal));
	EXPECT_EQ(appender->getFlushes(), 2);
	EXPECT_EQ(appender->getMessages().size(), 4u);
}

TEST(Factory, Flush)
{
	auto& fac = Factory::getInstance();
	auto appender = recordMessages();
	fac.registerAppender(appender);
	fac.flush();
	EXPECT_EQ(appender->getFlushes(), 1);
}

TEST(FileAppender, Flush)
{
	const auto path = std::filesystem::temp_directory_path() / ("humblelogging_flush_" + std::to_string(ProcessInfo::getProcessID()) + ".log");
	std::filesystem::remove(path);
	{
		FileAppender appender(path.string());
		appender.setFormatter(std::make_unique<PatternFormatter>("%m\n"));
		appender.log(event("first"));
		appender.flush();
		EXPECT_EQ(readFile(path), "first\n");

		appender.setFlushLevel(LogLevel::Warn);
		appender.append(event("warn", LogLevel::Warn));
		EXPECT_EQ(readFile(path), "first\nwarn\n");
	}
	std::filesystem::remove(path);
}

// ---- Daily files

TEST(DailyFileAppender, FilePath)
{
	const auto dir = std::filesystem::temp_directory_path();
	EXPECT_EQ(DailyFileAppender((dir / "app.log").string()).getFilePath("2026-12-21"), dir / "app.2026-12-21.log");
	EXPECT_EQ(DailyFileAppender((dir / "app").string()).getFilePath("2026-12-21"), dir / "app.2026-12-21");
}

TEST(DailyFileAppender, WritesFilePerDay)
{
	const auto dir = std::filesystem::temp_directory_path() / ("humblelogging_daily_" + std::to_string(ProcessInfo::getProcessID()));
	std::filesystem::remove_all(dir);
	std::filesystem::create_directory(dir);
	// Files which must never be deleted.
	for (const char* name : {"app.2026-01-01.txt", "other.2026-01-01.log", "app.notadate.log", "app.2026-1-01.log"})
		std::ofstream(dir / name) << "keep";
	std::ofstream(dir / "app.2026-01-01.log") << "old\n";
	{
		DailyFileAppender appender((dir / "app.log").string(), false, 2);
		appender.setFormatter(std::make_unique<PatternFormatter>("%m\n"));
		appender.log(event("day 1", LogLevel::Info, localTime(2026, 12, 20, 23)));
		appender.log(event("day 2", LogLevel::Info, localTime(2026, 12, 21, 0)));
		// Late event of another thread.
		appender.log(event("day 1 late", LogLevel::Info, localTime(2026, 12, 20, 23)));
		appender.log(event("day 2 again", LogLevel::Info, localTime(2026, 12, 21, 1)));
		appender.flush();
		EXPECT_EQ(readFile(dir / "app.2026-12-20.log"), "day 1\nday 1 late\n");
		EXPECT_EQ(readFile(dir / "app.2026-12-21.log"), "day 2\nday 2 again\n");

		appender.log(event("day 3", LogLevel::Info, localTime(2026, 12, 22)));
	}
	// Keeps 2 files: the current one and the newest older one.
	EXPECT_EQ(readFile(dir / "app.2026-12-22.log"), "day 3\n");
	EXPECT_TRUE(std::filesystem::exists(dir / "app.2026-12-21.log"));
	EXPECT_FALSE(std::filesystem::exists(dir / "app.2026-12-20.log"));
	EXPECT_FALSE(std::filesystem::exists(dir / "app.2026-01-01.log"));
	for (const char* name : {"app.2026-01-01.txt", "other.2026-01-01.log", "app.notadate.log", "app.2026-1-01.log"})
		EXPECT_TRUE(std::filesystem::exists(dir / name)) << name;

	// Restart on the same day: appends.
	{
		DailyFileAppender appender((dir / "app.log").string(), true, 2);
		appender.setFormatter(std::make_unique<PatternFormatter>("%m\n"));
		appender.log(event("day 3 restart", LogLevel::Info, localTime(2026, 12, 22, 13)));
	}
	EXPECT_EQ(readFile(dir / "app.2026-12-22.log"), "day 3\nday 3 restart\n");
	std::filesystem::remove_all(dir);
}

TEST(DailyFileAppender, KeepsAllFilesByDefault)
{
	const auto dir = std::filesystem::temp_directory_path() / ("humblelogging_daily_all_" + std::to_string(ProcessInfo::getProcessID()));
	std::filesystem::remove_all(dir);
	std::filesystem::create_directory(dir);
	{
		DailyFileAppender appender((dir / "app.log").string());
		for (int day = 1; day <= 5; ++day)
			appender.log(event("x", LogLevel::Info, localTime(2026, 12, day)));
	}
	size_t files = 0;
	for (const auto& entry : std::filesystem::directory_iterator(dir))
		files += entry.is_regular_file() ? 1 : 0;
	EXPECT_EQ(files, 5u);
	std::filesystem::remove_all(dir);
}

// ---- Async

TEST(AsyncAppender, WritesAllInOrder)
{
	auto inner = recordMessages();
	{
		AsyncAppender async(inner, 16);
		for (int i = 0; i < 1000; ++i)
			async.append(event(std::to_string(i)));
		async.flush();
		const auto messages = inner->getMessages();
		ASSERT_EQ(messages.size(), 1000u);
		for (int i = 0; i < 1000; ++i)
			ASSERT_EQ(messages[i], std::to_string(i));
		EXPECT_EQ(inner->getFlushes(), 1);
		EXPECT_EQ(async.getDroppedCount(), 0u);
	}
}

TEST(AsyncAppender, ManyThreads)
{
	auto& fac = Factory::getInstance();
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::All));
	auto inner = recordMessages();
	auto async = std::make_shared<AsyncAppender>(inner, 64);
	fac.registerAppender(async);
	auto l = fac.getLogger("AsyncManyThreads");

	std::vector<std::thread> threads;
	for (int t = 0; t < 4; ++t)
		threads.emplace_back([l, t]() {
			for (int i = 0; i < 2000; ++i)
				HL_INFO(l, std::to_string(t));
		});
	for (auto& thread : threads)
		thread.join();
	fac.flush();

	const auto messages = inner->getMessages();
	ASSERT_EQ(messages.size(), 8000u);
	for (int t = 0; t < 4; ++t)
		EXPECT_EQ(std::count(messages.begin(), messages.end(), std::to_string(t)), 2000);
}

TEST(AsyncAppender, DestructorWritesQueue)
{
	auto inner = std::make_shared<GateAppender>();
	inner->setFormatter(std::make_unique<PatternFormatter>("%m"));
	{
		AsyncAppender async(inner, 100);
		for (int i = 0; i < 50; ++i)
			async.append(event("x"));
		inner->open();
	}
	EXPECT_EQ(inner->getMessages().size(), 50u);
	EXPECT_GE(inner->getFlushes(), 1);
}

TEST(AsyncAppender, Drop)
{
	auto inner = std::make_shared<GateAppender>();
	inner->setFormatter(std::make_unique<PatternFormatter>("%m"));
	AsyncAppender async(inner, 4, AsyncAppender::Overflow::Drop);
	for (int i = 0; i < 100; ++i)
		async.append(event(std::to_string(i)));
	// One batch may be taken by the background thread, everything else waits
	// in a queue of 4 events.
	EXPECT_GE(async.getDroppedCount(), 92u);
	inner->open();
	async.flush();
	EXPECT_EQ(inner->getMessages().size() + async.getDroppedCount(), 100u);
	EXPECT_EQ(inner->getMessages().front(), "0");
}

TEST(AsyncAppender, BlockWaitsForSpace)
{
	auto inner = std::make_shared<GateAppender>();
	inner->setFormatter(std::make_unique<PatternFormatter>("%m"));
	AsyncAppender async(inner, 4, AsyncAppender::Overflow::Block);
	std::atomic<int> logged{0};
	std::thread producer([&]() {
		for (int i = 0; i < 100; ++i)
		{
			async.append(event(std::to_string(i)));
			++logged;
		}
	});
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	EXPECT_LT(logged.load(), 100);
	inner->open();
	producer.join();
	async.flush();
	EXPECT_EQ(inner->getMessages().size(), 100u);
	EXPECT_EQ(async.getDroppedCount(), 0u);
}

TEST(AsyncAppender, Formatters)
{
	auto inner = std::make_shared<RecordingAppender>();
	auto async = std::make_shared<AsyncAppender>(inner);

	// Default formatter of the Factory.
	auto& fac = Factory::getInstance();
	fac.setDefaultFormatter(std::make_unique<PatternFormatter>("default %m"));
	fac.registerAppender(async);
	async->append(event("a"));
	async->flush();
	EXPECT_EQ(inner->getMessages().back(), "default a");

	// Own formatter.
	async->setFormatter(std::make_unique<PatternFormatter>("own %m"));
	async->append(event("b"));
	async->flush();
	EXPECT_EQ(inner->getMessages().back(), "own b");
	fac.setDefaultFormatter(std::make_unique<SimpleFormatter>());
}

TEST(AsyncAppender, LevelsOfBothAppenders)
{
	auto inner = recordMessages();
	inner->setLogLevel(LogLevel::Info);
	inner->setFlushLevel(LogLevel::Error);
	AsyncAppender async(inner);
	async.setLogLevel(LogLevel::Warn);
	for (int level : {LogLevel::Trace, LogLevel::Info, LogLevel::Warn, LogLevel::Error})
		async.append(event(LogLevel::resolveLogLevel(level), level));
	async.flush();
	EXPECT_EQ(inner->getMessages(), (std::vector<std::string>{"warn", "error"}));
	// One flush after "error", one by `flush()`.
	EXPECT_EQ(inner->getFlushes(), 2);
}

TEST(AsyncAppender, ExceptionsAreDropped)
{
	class Throwing : public Appender
	{
	public:
		void log(const LogEvent& e) override
		{
			if (e.getMessage() == "throw")
				throw std::runtime_error("failed");
			++count;
		}
		std::atomic<int> count{0};
	};
	auto inner = std::make_shared<Throwing>();
	AsyncAppender async(inner);
	async.append(event("ok"));
	async.append(event("throw"));
	async.append(event("ok"));
	async.flush();
	EXPECT_EQ(inner->count.load(), 2);
	EXPECT_EQ(async.getDroppedCount(), 1u);
}

#ifndef _WIN32
TEST(AsyncAppender, ForkedChild)
{
	auto inner = recordMessages();
	auto async = std::make_unique<AsyncAppender>(inner);
	async->append(event("parent"));
	const pid_t pid = fork();
	ASSERT_GE(pid, 0);
	if (pid == 0)
	{
		alarm(10); // Fails instead of hanging forever.
		async->append(event("child"));
		async->flush();
		const bool dropped = async->getDroppedCount() == 1;
		async.reset();
		_exit(dropped ? 0 : 1);
	}
	int status = 0;
	ASSERT_EQ(waitpid(pid, &status, 0), pid);
	EXPECT_TRUE(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	async->flush();
	EXPECT_EQ(inner->getMessages(), (std::vector<std::string>{"parent"}));
}
#endif

// ---- Missing folders

TEST(FileAppenders, CreateMissingFolders)
{
	const auto dir = std::filesystem::temp_directory_path() / ("humblelogging_folders_" + std::to_string(ProcessInfo::getProcessID()));
	std::filesystem::remove_all(dir);
	{
		FileAppender file((dir / "a" / "file.log").string(), true);
		RollingFileAppender rolling((dir / "b" / "c" / "rolling.log").string(), true);
		DailyFileAppender daily((dir / "d" / "daily.log").string(), true);
		const LogEvent ev = event("x", LogLevel::Info, localTime(2026, 12, 31));
		file.log(ev);
		rolling.log(ev);
		daily.log(ev);
	}
	EXPECT_TRUE(std::filesystem::exists(dir / "a" / "file.log"));
	EXPECT_TRUE(std::filesystem::exists(dir / "b" / "c" / "rolling.log"));
	EXPECT_TRUE(std::filesystem::exists(dir / "d" / "daily.2026-12-31.log"));
	std::filesystem::remove_all(dir);
}

#ifndef _WIN32
// Windows can't delete folders with open files, so this can't happen there.
TEST(DailyFileAppender, RecreatesDeletedFolder)
{
	const auto dir = std::filesystem::temp_directory_path() / ("humblelogging_refolder_" + std::to_string(ProcessInfo::getProcessID()));
	std::filesystem::remove_all(dir);
	{
		DailyFileAppender appender((dir / "sub" / "app.log").string(), true);
		appender.setFormatter(std::make_unique<PatternFormatter>("%m\n"));
		appender.log(event("day 1", LogLevel::Info, localTime(2026, 12, 30)));
		ASSERT_EQ(readFile(dir / "sub" / "app.2026-12-30.log"), "day 1\n");

		// E.g. deleted by a cleanup job while the program runs.
		appender.flush();
		std::filesystem::remove_all(dir);
		appender.log(event("day 2", LogLevel::Info, localTime(2026, 12, 31)));
	}
	EXPECT_EQ(readFile(dir / "sub" / "app.2026-12-31.log"), "day 2\n");
	std::filesystem::remove_all(dir);
}
#endif
