// Tests of the HL_*_FMT macros, compiled as C++20.
#include "humblelogging/humblelogging.h"
#include "gtest/gtest.h"
#include <mutex>
#include <string>
#include <vector>

using namespace humble::logging;

#ifdef HL_HAS_STD_FORMAT
namespace
{
class Recorder : public Appender
{
public:
	void log(const LogEvent& logEvent) override
	{
		std::lock_guard lock(_mutex);
		messages.push_back(logEvent.getMessage());
	}
	std::vector<std::string> messages;
};
} // namespace

TEST(StdFormat, Macros)
{
	auto& fac = Factory::getInstance();
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::Debug));
	auto recorder = std::make_shared<Recorder>();
	fac.registerAppender(recorder);
	auto l = fac.getLogger("StdFormat");

	const std::string name = "apples";
	HL_FATAL_FMT(l, "{} {}", 1, "fatal");
	HL_ERROR_FMT(l, "{} {}", 2, name);
	HL_WARN_FMT(l, "{:>5}|{:.2f}", 3, 1.5);
	HL_INFO_FMT(l, "no arguments");
	HL_DEBUG_FMT(l, "{{}} {}", true);
	HL_TRACE_FMT(l, "not logged {}", 6);
	EXPECT_EQ(recorder->messages, (std::vector<std::string>{"1 fatal", "2 apples", "    3|1.50", "no arguments", "{} true"}));
}

TEST(StdFormat, NotEvaluatedIfDisabled)
{
	auto& fac = Factory::getInstance();
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::Info));
	auto l = fac.getLogger("StdFormatDisabled");
	int calls = 0;
	const auto count = [&calls]() { return ++calls; };
	HL_DEBUG_FMT(l, "{}", count());
	HL_INFO_FMT(l, "{}", count());
	EXPECT_EQ(calls, 1);
}
#else
TEST(StdFormat, NotAvailable)
{
	GTEST_SKIP() << "std::format is not available with this standard library.";
}
#endif
