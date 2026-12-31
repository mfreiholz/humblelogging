#ifndef HUMBLELOGGING_HEADER_API
#define HUMBLELOGGING_HEADER_API

#include "humblelogging/appender.h"
#include "humblelogging/appender/asyncappender.h"
#include "humblelogging/appender/consoleappender.h"
#include "humblelogging/appender/dailyfileappender.h"
#include "humblelogging/appender/fileappender.h"
#include "humblelogging/appender/nullappender.h"
#include "humblelogging/appender/rollingfileappender.h"
#include "humblelogging/configuration.h"
#include "humblelogging/factory.h"
#include "humblelogging/formatter.h"
#include "humblelogging/formatter/patternformatter.h"
#include "humblelogging/formatter/simpleformatter.h"
#include "humblelogging/logevent.h"
#include "humblelogging/logger.h"
#include "humblelogging/loglevel.h"
#include "humblelogging/util/fmt.h"

/*
	Compile-time cutoff: log statements of less important levels are removed
	from the program, their arguments are never evaluated. E.g. compile with
	-DHL_MIN_LEVEL=HL_LEVEL_INFO to remove all HL_DEBUG and HL_TRACE calls.
	Default: HL_LEVEL_ALL (nothing is removed).
*/
#define HL_LEVEL_OFF 0
#define HL_LEVEL_FATAL 1
#define HL_LEVEL_ERROR 2
#define HL_LEVEL_WARN 3
#define HL_LEVEL_INFO 4
#define HL_LEVEL_DEBUG 5
#define HL_LEVEL_TRACE 6
#define HL_LEVEL_ALL 7

#ifndef HL_MIN_LEVEL
#define HL_MIN_LEVEL HL_LEVEL_ALL
#endif

static_assert(HL_LEVEL_FATAL == HL_NS::LogLevel::Fatal && HL_LEVEL_TRACE == HL_NS::LogLevel::Trace
		&& HL_LEVEL_ALL == HL_NS::LogLevel::All,
	"HL_LEVEL_* must match LogLevel");

// `true` if log statements of level `LL` are compiled into the program.
#define HL_IS_COMPILED(LL) (static_cast<int>(LL) <= (HL_MIN_LEVEL))

/*
	Defines a static variable with access to a new or existing Logger by its name.
*/
#define HUMBLE_LOGGER(L, N) \
	static auto L = HL_NS::Factory::getInstance().getLogger(N)


// Logs a simple message event.
#define HUMBLE_LOG(L, S, LL)                                                           \
	do                                                                                 \
	{                                                                                  \
		if (HL_IS_COMPILED(LL) && L->wouldLog(LL))                                                           \
		{                                                                              \
			HL_NS::LogEvent le(L->getName(), LL, S, __LINE__, __FILE__, __FUNCNAME__); \
			L->log(le);                                                                \
		}                                                                              \
	} while (false)


// Logs a formatted message event.
// Suppports same syntax as `printf()`.
#define HUMBLE_LOG_FMT(L, LL, ...)                                                          \
	do                                                                                      \
	{                                                                                       \
		if (HL_IS_COMPILED(LL) && L->wouldLog(LL))                                                                \
		{                                                                                   \
			HL_NS::LogEvent le(L->getName(), LL, HL_NS::strfmt(__VA_ARGS__), __LINE__, __FILE__, __FUNCNAME__); \
			L->log(le);                                                                     \
		}                                                                                   \
	} while (false)


#define HL_FATAL(L, S) HUMBLE_LOG(L, S, HL_NS::LogLevel::Fatal)
#define HL_ERROR(L, S) HUMBLE_LOG(L, S, HL_NS::LogLevel::Error)
#define HL_WARN(L, S) HUMBLE_LOG(L, S, HL_NS::LogLevel::Warn)
#define HL_INFO(L, S) HUMBLE_LOG(L, S, HL_NS::LogLevel::Info)
#define HL_DEBUG(L, S) HUMBLE_LOG(L, S, HL_NS::LogLevel::Debug)
#define HL_TRACE(L, S) HUMBLE_LOG(L, S, HL_NS::LogLevel::Trace)

#define HL_FATAL_F(L, ...) HUMBLE_LOG_FMT(L, HL_NS::LogLevel::Fatal, __VA_ARGS__)
#define HL_ERROR_F(L, ...) HUMBLE_LOG_FMT(L, HL_NS::LogLevel::Error, __VA_ARGS__)
#define HL_WARN_F(L, ...) HUMBLE_LOG_FMT(L, HL_NS::LogLevel::Warn, __VA_ARGS__)
#define HL_INFO_F(L, ...) HUMBLE_LOG_FMT(L, HL_NS::LogLevel::Info, __VA_ARGS__)
#define HL_DEBUG_F(L, ...) HUMBLE_LOG_FMT(L, HL_NS::LogLevel::Debug, __VA_ARGS__)
#define HL_TRACE_F(L, ...) HUMBLE_LOG_FMT(L, HL_NS::LogLevel::Trace, __VA_ARGS__)

// Same as above with the type-safe syntax of `std::format()`, e.g.
// HL_INFO_FMT(logger, "{} items", n). Requires C++20.
#ifdef HL_HAS_STD_FORMAT
#define HUMBLE_LOG_STDFORMAT(L, LL, ...) HUMBLE_LOG(L, std::format(__VA_ARGS__), LL)
#define HL_FATAL_FMT(L, ...) HUMBLE_LOG_STDFORMAT(L, HL_NS::LogLevel::Fatal, __VA_ARGS__)
#define HL_ERROR_FMT(L, ...) HUMBLE_LOG_STDFORMAT(L, HL_NS::LogLevel::Error, __VA_ARGS__)
#define HL_WARN_FMT(L, ...) HUMBLE_LOG_STDFORMAT(L, HL_NS::LogLevel::Warn, __VA_ARGS__)
#define HL_INFO_FMT(L, ...) HUMBLE_LOG_STDFORMAT(L, HL_NS::LogLevel::Info, __VA_ARGS__)
#define HL_DEBUG_FMT(L, ...) HUMBLE_LOG_STDFORMAT(L, HL_NS::LogLevel::Debug, __VA_ARGS__)
#define HL_TRACE_FMT(L, ...) HUMBLE_LOG_STDFORMAT(L, HL_NS::LogLevel::Trace, __VA_ARGS__)
#endif

#define HL_IF_FATAL(L) (HL_IS_COMPILED(HL_NS::LogLevel::Fatal) && L->wouldLog(HL_NS::LogLevel::Fatal))
#define HL_IF_ERROR(L) (HL_IS_COMPILED(HL_NS::LogLevel::Error) && L->wouldLog(HL_NS::LogLevel::Error))
#define HL_IF_WARN(L) (HL_IS_COMPILED(HL_NS::LogLevel::Warn) && L->wouldLog(HL_NS::LogLevel::Warn))
#define HL_IF_INFO(L) (HL_IS_COMPILED(HL_NS::LogLevel::Info) && L->wouldLog(HL_NS::LogLevel::Info))
#define HL_IF_DEBUG(L) (HL_IS_COMPILED(HL_NS::LogLevel::Debug) && L->wouldLog(HL_NS::LogLevel::Debug))
#define HL_IF_TRACE(L) (HL_IS_COMPILED(HL_NS::LogLevel::Trace) && L->wouldLog(HL_NS::LogLevel::Trace))

#endif