#include "humblelogging/util/processinfo.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <atomic>
#include <cstdint>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>
#if defined(__linux__)
#include <sys/syscall.h>
#elif !defined(__APPLE__)
#include <functional>
#include <thread>
#endif
#endif

HL_NAMESPACE_BEGIN

#ifndef _WIN32
// Both IDs are cached, because the system calls are the most expensive part of
// creating a LogEvent. They change in the child process after `fork()`.
static std::atomic<unsigned int> cachedProcessID(0);
static thread_local unsigned int cachedThreadID = 0;

static unsigned int systemThreadID()
{
#if defined(__linux__)
	return static_cast<unsigned int>(syscall(SYS_gettid));
#elif defined(__APPLE__)
	uint64_t id = 0;
	pthread_threadid_np(nullptr, &id);
	return static_cast<unsigned int>(id);
#else
	return static_cast<unsigned int>(std::hash<std::thread::id>()(std::this_thread::get_id()));
#endif
}

static bool canCache()
{
	static const bool registered = pthread_atfork(nullptr, nullptr, []() {
		// Only the thread which called `fork()` exists in the child process.
		cachedProcessID.store(0, std::memory_order_relaxed);
		cachedThreadID = 0;
	}) == 0;
	return registered;
}
#endif

unsigned int ProcessInfo::getProcessID()
{
#ifdef _WIN32
	return GetCurrentProcessId();
#else
	unsigned int id = cachedProcessID.load(std::memory_order_relaxed);
	if (id == 0)
	{
		id = getpid();
		if (canCache())
			cachedProcessID.store(id, std::memory_order_relaxed);
	}
	return id;
#endif
}

unsigned int ProcessInfo::getThreadID()
{
#ifdef _WIN32
	return GetCurrentThreadId();
#else
	unsigned int id = cachedThreadID;
	if (id == 0)
	{
		id = systemThreadID();
		if (canCache())
			cachedThreadID = id;
	}
	return id;
#endif
}

HL_NAMESPACE_END
