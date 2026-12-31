# HumbleLogging Framework (C++)

<img src="logo.png" title="HumbleLogging" align="right">

HumbleLogging is a lightweight C++ logging framework.  
It aims to be extensible, easy to understand and as fast as possible.

[![CI](https://github.com/mfreiholz/humblelogging/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mfreiholz/humblelogging/actions/workflows/ci.yml)

__For production, use a release tag such as `v5.1.0`.__
The `main` branch contains the latest development state.

# Documentation

- [Features](#features)
	- [Built-in Appenders](#built-in-appenders)
	- [Built-in Formatters](#built-in-formatters)
- [Quick start](#quick-start)
	- [Add to your CMake project](#add-to-your-cmake-project)
	- [First log messages](#first-log-messages)
- [Usage](#usage)
	- [Logging macros](#logging-macros)
	- [Configuration](#configuration)
	- [Pattern placeholders](#pattern-placeholders)
	- [Appender levels and flushing](#appender-levels-and-flushing)
	- [Asynchronous logging](#asynchronous-logging)
	- [Custom appenders](#custom-appenders)
- [Build & Installation](#build--installation)
	- [Build from source](#build-from-source)
	- [Run tests](#run-tests)
	- [Install](#install)
	- [Build options](#build-options)
- [Upgrading](#upgrading)
- [Benchmarks](BENCHMARK.md)
- [Contribute & Feedback](#contribute--feedback)
- [License](#license)


# Features

- Portable logging library (C++17).
- Dependency free, no third-party libraries required.
- Synchronized logging across multiple threads.
- Configuration from an external file.
- Log levels, appenders (outputs) and formats can be changed at runtime.
- No restriction on logger names.
- Multiple appenders for loggers (outputs).
- Simple API to implement custom appenders and formatters.
- Log level and automatic flushing per appender.
- Asynchronous logging in a background thread.
- Timestamps with milliseconds or microseconds.
- Type-safe `{}` formatting with C++20 `std::format()`.
- Fast: about 30 million events per second to the NullAppender and
  3 million to a file on a single thread ([details](BENCHMARK.md)).

## Built-in Appenders

- **NullAppender**  
  Doesn't log anything. It is mostly used for performance testing.

- **ConsoleAppender**  
  Prints log-events to `stdout` or `stderr`, optionally colored by level:
  `ConsoleAppender(ConsoleAppender::Stream::StdErr, ConsoleAppender::Colors::Auto)`.
  `Auto` uses colors only for terminals and respects
  [`NO_COLOR`](https://no-color.org). Stream and colors are available since 5.1.0.

- **FileAppender**  
  Writes all log-events to a single file.

- **DailyFileAppender** (since 5.1.0)  
  Writes the events of every day to their own file:
  `DailyFileAppender("logs/app.log", false, 7)` writes to
  `logs/app.2026-12-21.log` and keeps the files of the last 7 days.
  The default `0` keeps all files.

- **AsyncAppender** (since 5.1.0)  
  Wraps another appender and writes its events in a background thread,
  so logging threads don't wait for slow outputs. See
  [Asynchronous logging](#asynchronous-logging).

- **RollingFileAppender**  
  Writes all log-events to a file which gets rolled as it reaches
  a configured size (e.g.: file.log, file.log.1, file.log.2, ...).
  The file's size and the number of files can be configured.

Relative file paths are resolved when the appender is created, so a later
change of the working directory does not move the log file. Missing folders
are created (since 5.1.1).
All file appenders reopen the file after a write error, e.g. a full disk.

## Built-in Formatters

- **SimpleFormatter**  
  The default Formatter includes the most important information in a
  predefined layout.

- **PatternFormatter**  
  Provides [placeholders](#pattern-placeholders) to define a custom
  log message format  
  (e.g.: `[%date] [%lls] [line=%line] [file=%filename] %m\n`)


# Quick start

## Add to your CMake project

With `FetchContent` (CMake >= 3.14):

```cmake
include(FetchContent)
FetchContent_Declare(
	humblelogging
	GIT_REPOSITORY https://github.com/mfreiholz/humblelogging.git
	GIT_TAG v5.1.0
)
set(BuildApps OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(humblelogging)

target_link_libraries(myapp PRIVATE humblelogging::humblelogging)
```

Or with a copy of the sources, e.g. as a git submodule:

```cmake
set(BuildApps OFF)
add_subdirectory(thirdparty/humblelogging)

target_link_libraries(myapp PRIVATE humblelogging::humblelogging)
```

Or after [installing](#install) it (since 5.1.0):

```cmake
find_package(humblelogging 5.1 REQUIRED)

target_link_libraries(myapp PRIVATE humblelogging::humblelogging)
```

## First log messages

```cpp
#include "humblelogging/humblelogging.h"

HUMBLE_LOGGER(logger, "app.main");

int main()
{
	using namespace humble::logging;

	Factory& fac = Factory::getInstance();
	fac.setConfiguration(std::make_unique<Configuration>(LogLevel::Info));
	fac.registerAppender(std::make_shared<ConsoleAppender>());

	HL_INFO(logger, "Application started");
	HL_DEBUG(logger, "Not logged, the level is info");
	return 0;
}
```

See [`apps/basic_example`](apps/basic_example/main.cpp) for a longer example.


# Usage

## Logging macros

`HUMBLE_LOGGER(variable, "name")` defines a static logger. Loggers with the
same name share their level and appenders.

Macro | Description
------|------------
`HL_FATAL(logger, msg)` ... `HL_TRACE(logger, msg)` | Logs a message. Levels: `FATAL`, `ERROR`, `WARN`, `INFO`, `DEBUG`, `TRACE`.
`HL_INFO_F(logger, "%d items", n)` | Same as above with `printf()` syntax. GCC and Clang warn about arguments that don't match the format.
`HL_INFO_FMT(logger, "{} items", n)` | Same with the type-safe `{}` syntax of `std::format()`. Since 5.1.0, needs C++20 (`HL_HAS_STD_FORMAT` is defined if available).
`HL_IF_DEBUG(logger)` | `true` if the logger would log on this level. Use it to skip expensive work.

The message is only built if the level is enabled:

```cpp
HL_DEBUG(logger, "Loaded " + std::to_string(items.size()) + " items");

if (HL_IF_TRACE(logger))
	HL_TRACE(logger, dumpState());
```

To remove less important levels from the program entirely, define
`HL_MIN_LEVEL` when compiling (since 5.1.1). Their log statements cost
nothing, and `HL_IF_*` returns `false` for them:

```cmake
# Removes all HL_DEBUG and HL_TRACE calls.
target_compile_definitions(myapp PRIVATE HL_MIN_LEVEL=HL_LEVEL_INFO)
```

Values: `HL_LEVEL_OFF`, `HL_LEVEL_FATAL`, `HL_LEVEL_ERROR`, `HL_LEVEL_WARN`,
`HL_LEVEL_INFO`, `HL_LEVEL_DEBUG`, `HL_LEVEL_TRACE`, `HL_LEVEL_ALL` (default).

## Configuration

Log levels are set by a `Configuration`, either for all loggers or by rules
from a file or string:

```
# Everything logs errors, the network code logs more.
logger.level(*)=error
logger.level(core.network*)=info
logger.level(core.network.tcp*)=debug
logger.level(core.network.udp)=trace
```

- Levels: `off`, `fatal`, `error`, `warn`, `info`, `debug`, `trace`, `all`
  (case-insensitive).
- A name without `*` matches only that logger.
  A name ending with `*` matches all loggers starting with it.
- An exact name wins. Otherwise the longest matching `*` rule wins.
  Loggers without a matching rule are `off`.
- Lines starting with `#` and empty lines are ignored.

```cpp
auto config = std::make_unique<Configuration>();
config->loadFromFile("logging.conf");
for (const auto& line : config->getIgnoredLines())
	std::cerr << "Ignored: " << line << "\n";
Factory::getInstance().setConfiguration(std::move(config));
```

Invalid lines are skipped. `getIgnoredLines()` lists them with their line
number, e.g. `line 3: logger.level(*)=inof`, so typos don't go unnoticed.

`setConfiguration()` can be called at any time. It applies the new levels to
all existing loggers, replacing levels set with `Logger::setLogLevel()`.

## Pattern placeholders

```cpp
auto fmt = std::make_unique<PatternFormatter>("%date [%lls] %name: %m\n");
Factory::getInstance().setDefaultFormatter(std::move(fmt));
```

Placeholder | Value
------------|------
`%date` | Date and time, `%Y-%m-%d %H:%M:%S` by default
`%f3` | Milliseconds, 3 digits, e.g. `%date.%f3` (since 5.1.0)
`%f6` | Microseconds, 6 digits, e.g. `%date.%f6` (since 5.1.0)
`%lls` | Log level, e.g. `info`
`%name` | Logger name
`%m` | Message
`%line` | Line number
`%filename` | Source file name
`%file` | Full source file path at compile time
`%func` | Function signature
`%pid` | Process ID
`%tid` | Thread ID

The date format is the second, optional argument of `PatternFormatter` and
uses the syntax of `strftime()`.

The default formatter is used by all appenders without their own formatter.
Use `Appender::setFormatter()` to give a single appender its own format.

## Appender levels and flushing

Since 5.1.0, every appender has its own level in addition to the level of
the logger. File appenders buffer their output and can be flushed when it
matters:

```cpp
auto console = std::make_shared<ConsoleAppender>();
console->setLogLevel(LogLevel::Warn);   // Only warnings and errors.

auto file = std::make_shared<FileAppender>("app.log");
file->setFlushLevel(LogLevel::Error);   // Written to disk right after errors.

fac.registerAppender(console);
fac.registerAppender(file);

fac.flush();                            // Flushes all registered appenders.
```

## Asynchronous logging

`AsyncAppender` (since 5.1.0) puts events into a queue, and a background
thread passes them to the wrapped appender. Logging threads don't wait for
the disk, which helps most with bursts of messages:

```cpp
auto file = std::make_shared<FileAppender>("app.log");
fac.registerAppender(std::make_shared<AsyncAppender>(file));
```

- `AsyncAppender(appender, queueSize = 8192, Overflow::Block)`: while the
  queue is full, logging threads wait (`Block`) or the events are dropped
  (`Drop`, see `getDroppedCount()`).
- Queued events are written when the appender is destroyed. Call
  `flush()` or `Factory::flush()` to wait until everything is written.
- The wrapped appender must not log through HumbleLogging itself.
- In a child process after `fork()`, events are dropped. Create
  `AsyncAppender`s after forking.
- With the Windows DLL, call `Factory::getInstance().flush()` before the
  program ends: Windows stops all threads before the DLL is unloaded.

## Custom appenders

Derive from `Appender` and implement `log()`. Lock `_mutex` while using
members, `log()` is called from all threads that log.

```cpp
class StderrAppender : public humble::logging::Appender
{
public:
	void log(const humble::logging::LogEvent& event) override
	{
		std::lock_guard<std::mutex> lock(_mutex);
		std::cerr << _formatter->format(event);
	}
};

Factory::getInstance().registerAppender(std::make_shared<StderrAppender>());
```

Custom formatters derive from `Formatter` and implement `format()` and
`clone()`.


# Build & Installation

## Prerequisites

HumbleLogging only needs a _C++17_ compiler and the C++ standard library.
Building requires [CMake][cmake-homepage] (>= 3.14).

It is tested on Linux (GCC, Clang), macOS (Clang) and Windows (MSVC, MinGW),
as static and shared library.

## Build from source

```bash
git clone https://github.com/mfreiholz/humblelogging.git
cd humblelogging
git checkout v5.1.0
```

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

On Windows you can also open the generated Visual Studio solution in the
`build` directory.

## Run tests

The first run downloads GoogleTest.

```bash
cmake -S . -B build -DBuildTests=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

## Install

```bash
cmake --install build --config Release --prefix /path/to/install
```

This copies the headers to `include/`, the library to `lib/` (the DLL to
`bin/`) and, since 5.1.0, a CMake package to `lib/cmake/humblelogging/`.
Pass the install path as `CMAKE_PREFIX_PATH` to use it with
[`find_package()`](#add-to-your-cmake-project).
The package sets all needed include paths, defines and dependencies, also
`HUMBLELOGGING_SHARED` for the Windows DLL.

## Build options

All build options are CMake options and are passed with `-D`.

**-DBuildShared=ON** `default=OFF`
> Builds a shared library instead of a static one.
> If you use the Windows DLL without its CMake target or package, you have to
> define `HUMBLELOGGING_SHARED` in your project.

**-DBuildTests=ON** `default=OFF`
> Builds the tests in the `./tests/` folder, based on GoogleTest.

**-DBuildApps=OFF** `default=ON`
> Builds the examples and the benchmark in the `./apps/` folder.
> You do not need them to use the library.


# Upgrading

## From 5.0 to 5.1

- `SimpleFormatter` adds milliseconds to the time, e.g.
  `[2026-12-21 12:00:00.042]`.
- Code using the shared library must be recompiled. Its file name now
  contains the version, e.g. `libhumblelogging.so.5.1`.
- The library no longer disables the MSVC warning C4996 in your code.

## From 4.x to 5.0

Version 5.0.0 has breaking changes:

- `Logger::setName()` and the header `humblelogging/util/ternarytree.h`
  were removed.
- Code using the library must be recompiled.
- Log level rules work as [documented](#configuration). Before, some
  loggers got the level of the wrong rule, so they may now log more or less.
- `HL_*_F` arguments are checked against the format string with GCC and
  Clang, which may show new warnings.
- Unknown levels and invalid lines in a configuration are ignored instead of
  turning a logger off. Check them with `getIgnoredLines()`.


# Contribute & Feedback

Feel free to write a review, comparison, benchmark or
[submit bugs and features][github-issues] on GitHub.

## Contributors

- Manuel Freiholz, Germany, [GitHub Profile](https://github.com/mfreiholz)
- Daniel Toplak, Germany, [GitHub Profile](https://github.com/hsimpson)


# License

HumbleLogging is released under the [Beerware license](LICENSE).


[cmake-homepage]: https://www.cmake.org/
[github-issues]: https://github.com/mfreiholz/humblelogging/issues
