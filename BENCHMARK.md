# Benchmarks

## Submit your benchmark

You can commit your own benchmark with a pull-request on GitHub for this file.

## Existing benchmarks

All benchmarks are created with the *benchmark* binary,
which is shipped within the `apps/` directory with HumbleLogging source.

```
Usage:
    benchmark [thread-count] [events-per-thread] [appender] [formatted:bool(0,1)] [formatter] [level]
```

The result gets more accurate by increasing the number of log-events.
You should use a minimum of 20000000 log-events per thread to get a good
result. The benchmarks on this page always use the *null* appender.
The number of threads should equal the number of real-cores of your
machine (no Hyperthreading cores), e.g:

```bash
benchmark 4 20000000 null 0
```

## Compare versions

`apps/benchmark/compare.sh` builds different versions of the library in release
mode, runs the same scenarios with all of them and prints the median throughput.
It requires CMake, git and a Linux shell.

```bash
# Last commit against the current files, including uncommitted changes.
apps/benchmark/compare.sh

# Specific versions.
apps/benchmark/compare.sh f6f58c2 e873b8a worktree

# Only some scenarios, with more runs.
FILTER="File" ROUNDS=15 apps/benchmark/compare.sh HEAD worktree
```

Only compare numbers of the same run. Pass the same version twice to see how
much the results vary on your machine.

### 2026-12-21: Microseconds, appender levels, flush, daily files, async

Same environment as below, median of 3 runs. Since this version the
benchmark includes the time of `Factory::flush()` after the last event.

Scenario | Threads | Before (`25d24d1`) | After
---------|--------:|-------:|-----:
Null appender | 1 | 30.20 | 18.65
Null appender, printf-style | 1 | 9.84 | 8.49
File, SimpleFormatter | 1 | 2.85 | 2.62
Daily file, SimpleFormatter | 1 | - | 2.68
Async file, SimpleFormatter | 1 | - | 2.80
Null appender | 4 | 35.71 | 31.62
File, SimpleFormatter | 4 | 1.48 | 1.37
Daily file, SimpleFormatter | 4 | - | 1.37
Async file, SimpleFormatter | 4 | - | 2.57

The time with microseconds (`std::chrono::system_clock::now()`, about 19 ns)
costs more than whole seconds (`time()`, about 1 ns). This is most visible
with the NullAppender; real outputs lose about 8%. With 4 threads, the
AsyncAppender writes to a file almost twice as fast as a FileAppender,
because the logging threads no longer wait for each other while writing.

### 2026-12-20: Logger name without mutex, SimpleFormatter without stringstream

Same environment as below, median of 5 runs.

Scenario | Threads | Before (`0e227aa`) | After
---------|--------:|-------:|-----:
Null appender | 1 | 22.67 | 30.30
Null appender, printf-style | 1 | 8.08 | 9.95
File, SimpleFormatter | 1 | 1.64 | 2.96
Null appender | 4 | 11.65 | 36.06
Null appender, printf-style | 4 | 9.24 | 22.44
File, SimpleFormatter | 4 | 0.82 | 1.50

### 2026-12-17: Cached process and thread IDs, fewer string copies

Same environment as below, median of 5 runs.

Scenario | Threads | Before (`789980b`) | After
---------|--------:|-------:|-----:
Null appender | 1 | 3.11 | 23.90
Null appender, printf-style | 1 | 2.43 | 8.81
File, SimpleFormatter | 1 | 1.03 | 1.71
File, PatternFormatter | 1 | 1.48 | 2.87
Null appender | 4 | 7.58 | 13.46
Null appender, printf-style | 4 | 6.49 | 10.21
File, SimpleFormatter | 4 | 0.72 | 1.04
File, PatternFormatter | 4 | 0.96 | 1.62

### 2026-12-17: Log level check without mutex

Same environment as below, median of 9 runs.

Scenario | Threads | Before | After
---------|--------:|-------:|-----:
Disabled level | 1 | 94.39 | 1050.79
Null appender | 1 | 3.03 | 3.01
Null appender, printf-style | 1 | 2.40 | 2.39
File, SimpleFormatter | 1 | 1.02 | 1.05
Disabled level | 4 | 46.80 | 2744.57
Null appender | 4 | 5.90 | 7.46
Null appender, printf-style | 4 | 5.53 | 6.25
File, SimpleFormatter | 4 | 0.66 | 0.67

### 2026-12-17: Bug fixes

Ubuntu 26.04.1 / GCC 15.2 / AMD Ryzen AI 9 HX 370 (4 CPUs available), log files
in RAM (tmpfs), million events per second (higher is better), median of 5 runs.

- `f6f58c2`: Before the fixes
- `e873b8a`: Log level lookup, config parsing and appender handling
- `08de6ab`: FileAppender recovery after write errors
- `next`: Thread-safe `localtime_r()`, single pass PatternFormatter, `std::map`

Scenario | Threads | f6f58c2 | e873b8a | 08de6ab | next
---------|--------:|--------:|--------:|--------:|-----:
Disabled level | 1 | 96.00 | 96.71 | 95.44 | 95.91
Null appender | 1 | 3.06 | 3.04 | 3.06 | 3.11
Null appender, printf-style | 1 | 2.43 | 2.42 | 2.40 | 2.43
File, SimpleFormatter | 1 | 0.35 | 0.35 | 0.36 | 1.03
File, PatternFormatter | 1 | 0.39 | 0.39 | 0.38 | 1.40
Rolling file, SimpleFormatter | 1 | 0.32 | 0.31 | 0.32 | 0.77
Disabled level | 4 | 44.36 | 39.41 | 39.02 | 40.67
Null appender | 4 | 7.02 | 6.50 | 6.65 | 6.45
Null appender, printf-style | 4 | 6.08 | 6.37 | 6.22 | 6.51
File, SimpleFormatter | 4 | 0.24 | 0.24 | 0.25 | 0.60
File, PatternFormatter | 4 | 0.26 | 0.26 | 0.26 | 0.80
Rolling file, SimpleFormatter | 4 | 0.22 | 0.23 | 0.22 | 0.51

### Release 4.0.0

Environment | Events | Threads | Duration (ms) | Throughput (events/second)
------------|--------|---------|---------------|---------------------------
Windows 11 Pro 22H2 22621.963 / VS 2022 / AMD Ryzen 7 5800X @ 3.80 GHz | 80000000 | 4 | 3651 | 26666666

### Release 3.0.1

Environment | Events | Threads | Duration (ms) | Throughput (events/second)
------------|--------|---------|---------------|---------------------------
Windows 8.1 Update 2 32 bit / VC 2013 Community / Core i7 3770K @ 3.50 GHz | 80000000 | 4 | 10619 | 7533666

### Release 1.0

Environment | Events | Threads | Duration (ms) | Throughput (events/second)
------------|--------|---------|---------------|---------------------------
Windows 8.1 Update 1 32 bit / VC 2012 / Core i7 3770K @ 3.50 GHz | 80000000 | 4 | 12468 | 6416426
Windows 8.1 Update 2 32 bit / VC 2013 Community / Core i7 920 @ 2.67 GHz | 80000000 | 4 | 18645 | 4290695
Windows 8.1 Update 2 64 bit / VC 2013 Community / Core i7 920 @ 2.67 GHz | 80000000 | 4 | 15320 | 5221932
