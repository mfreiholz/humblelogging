// Compiled with HL_MIN_LEVEL=HL_LEVEL_INFO, see CMakeLists.txt.
#include "humblelogging/humblelogging.h"
#include "gtest/gtest.h"
#include <mutex>
#include <string>
#include <vector>

using namespace humble::logging;

static_assert(HL_MIN_LEVEL == HL_LEVEL_INFO, "This file must be compiled with HL_MIN_LEVEL=HL_LEVEL_INFO");

namespace
{
class MinLevelRecorder : public Appender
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

TEST(MinLevel, RemovesLessImportantLevels)
{
	auto& fac = Factory::getInstance();
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::All));
	auto recorder = std::make_shared<MinLevelRecorder>();
	fac.registerAppender(recorder);
	auto l = fac.getLogger("MinLevel");
	ASSERT_TRUE(l->wouldLog(LogLevel::Trace)); // The logger itself would log.

	int evaluated = 0;
	const auto message = [&evaluated](const char* s) {
		++evaluated;
		return std::string(s);
	};
	HL_ERROR(l, message("error"));
	HL_INFO(l, message("info"));
	HL_DEBUG(l, message("debug"));
	HL_TRACE(l, message("trace"));
	HL_INFO_F(l, "%s", "info f");
	HL_DEBUG_F(l, "%s", message("debug f").c_str());

	EXPECT_EQ(recorder->messages, (std::vector<std::string>{"error", "info", "info f"}));
	EXPECT_EQ(evaluated, 2);

	EXPECT_TRUE(HL_IF_INFO(l));
	EXPECT_FALSE(HL_IF_DEBUG(l));
	EXPECT_FALSE(HL_IF_TRACE(l));
}
