#include "humblelogging/humblelogging.h"
#include "humblelogging/util/patternconfigregistry.h"
#include "humblelogging/util/processinfo.h"
#include "gtest/gtest.h"
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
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
	// Skips the timestamp "[YYYY-MM-DD hh:mm:ss]".
	ASSERT_GT(s.length(), 21u);
	EXPECT_EQ(s[0], '[');
	EXPECT_EQ(s.substr(20), "][name][info][pid=" + std::to_string(ev.getPid()) + "][tid=" + std::to_string(ev.getTid()) + "][file=file.cpp][line=42][func=func] msg\n");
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
