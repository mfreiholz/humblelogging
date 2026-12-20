#include "humblelogging/util/processinfo.h"

#ifdef _WIN32
#include <Windows.h>
#else
#include <atomic>
#include <pthread.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <unistd.h>
#endif

HL_NAMESPACE_BEGIN

#ifndef _WIN32
// Both IDs are cached, because the system calls are the most expensive part of
// creating a LogEvent. They change in the child process after `fork()`.
static std::atomic<unsigned int> cachedProcessID(0);
static thread_local unsigned int cachedThreadID = 0;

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
		id = static_cast<unsigned int>(syscall(SYS_gettid));
		if (canCache())
			cachedThreadID = id;
	}
	return id;
#endif
}

HL_NAMESPACE_END
