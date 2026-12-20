# HumbleLogging Framework (C++)

<img src="https://raw.githubusercontent.com/mfreiholz/humblelogging/master/logo.png" title="HumbleLogging" style="float: right;">

HumbleLogging is a lightweight C++ logging framework.  
It aims to be extendible, easy to understand and as fast as possible.

[![CI](https://github.com/mfreiholz/humblelogging/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/mfreiholz/humblelogging/actions/workflows/ci.yml)

__Do NOT use `main` branch for productivity!__

# Documentation

- [Features](#features)
	- [Built-in Appenders](#built-in-appenders)
	- [Built-in Formatters](#built-in-formatters)
- [Build & Installation](#build--installation)
	- [Build from source](#build-from-source)
	- [Run tests](#run-tests)
	- [Build options](#build-options)
- [Usage](#usage)
- [Benchmarks](BENCHMARK.md)
- [Contribute & Feedback](#contribute--feedback)


# Features

- Portable logging library (C++17).
- Dependency free, no third-party libraries required.
- Synchronized logging accross multiple threads.
- Configuration from external file.
- Changable log-levels, appenders (outputs) and formats during runtime.
- No restriction on logger names.
- Multiple appenders for loggers (outputs).
- Simple API to implement custom appenders and formatters.

## Built-in Appenders

- **NullAppender**  
  Doesn't log anything. It is mostly used for performance testing.

- **ConsoleAppender**  
  Prints log-events to `stdout`.

- **FileAppender**  
  Writes all log-events to a single file.

- **RollingFileAppender**  
  Writes all log-events to a file which gets rolled as it reaches
  a configured size (e.g.: file.log, file.log.1, file.log.2, ...).
  The file's size and the number of files can be configured.

## Built-in Formatters

- **SimpleFormatter**  
  The default Formatter includes the most important information in a
  predefined layout.

- **PatternFormatter**  
  Provides placeholders to define a custom log messages format  
  (e.g.: `[%date] [%lls] [line=%line] [file=%filename] %m\n`)


# Build & Installation

## Prerequisites

HumbleLogging only needs a _C++17_ compiler and an available
implementation of the standard template library (STL).

It has been tested on Linux and Microsoft Windows.

## Build from source

Download or clone the latest release package (*.tar* or *.zip*).  
__Note:__ Building from source requires [CMake][cmake-homepage] (>=3.14) installed on your machine.

```bash
git clone git@github.com:mfreiholz/humblelogging.git
cd humblelogging
git checkout <version-tag>
```

```bash
tar -xzf humblelogging-XXX.tar.gz
cd humblelogging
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

## Build options

HumbleLogging can be build in different variants which makes it
possible to run in many different environments with best settings.
All build-options must be provided as CMake command line arguments with
the `-D` parameter. You can append as many options as you want.

**-DBuildShared=ON** `default=OFF`
> Builds the library as static or shared library.
> If you use the Windows DLL without its CMake target, you have to define
> `HUMBLELOGGING_SHARED` in your project.

**-DBuildTests=ON** `default=OFF`
> Builds all sub projects in the `./tests/` folder, based on GTest.
> You do not need these projects to include the library in your project,
> but they might be used for testing purposes.

**-DBuildApps=OFF** `default=ON`
> Builds all sub projects in the `./apps/` folder.
> You do not need these projects to include the library in your project,
> but they might be used for testing purposes.

# Usage

See `./apps/basic_example` for a working example.

Invalid lines in a configuration are ignored. Use `getIgnoredLines()` to find
typos:

```cpp
auto config = std::make_unique<Configuration>();
config->loadFromFile("logging.conf");
for (const auto& line : config->getIgnoredLines())
	std::cerr << "Ignored: " << line << "\n";
```

# Contribute & Feedback

Feel free to write a review, comparison, benchmark or
[submit bugs and features][github-issues] on GitHub.

## Contributors

Manuel Freiholz, Germany, [GitHub Profile](https://github.com/mfreiholz)
Daniel Toplak, Germany, [GitHub Profile](https://github.com/hsimpson)


[cmake-homepage]: https://www.cmake.org/
[github-issues]: https://github.com/mfreiholz/humblelogging/issues