#include "humblelogging/appender/asyncappender.h"
#include "humblelogging/formatter.h"
#include "humblelogging/logevent.h"
#include "humblelogging/util/processinfo.h"
#include <atomic>
#include <cassert>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

HL_NAMESPACE_BEGIN

struct AsyncAppender::State
{
	std::shared_ptr<Appender> appender;
	size_t capacity;
	Overflow overflow;
	unsigned int pid; // Process which owns the background thread.

	std::mutex mutex;
	std::condition_variable wake;  // Signals the background thread.
	std::condition_variable space; // Signals threads waiting for space in the queue.
	std::condition_variable done;  // Signals threads waiting in `flush()`.
	std::vector<LogEvent> queue;
	uint64_t queued = 0;  // Number of events added to the queue.
	uint64_t written = 0; // Number of events taken from the queue and written.
	bool stop = false;
	std::atomic<uint64_t> dropped{0};

	std::thread thread;
	std::thread::id threadId;

	bool inChildProcess() const { return ProcessInfo::getProcessID() != pid; }

	void run()
	{
		std::vector<LogEvent> batch;
		batch.reserve(capacity);
		std::unique_lock lock(mutex);
		for (;;)
		{
			wake.wait(lock, [this]() { return stop || !queue.empty(); });
			if (queue.empty())
			{
				break; // Stopped, and everything is written.
			}
			batch.swap(queue);
			lock.unlock();
			space.notify_all();

			for (const auto& event : batch)
			{
				try
				{
					appender->append(event);
				}
				catch (...)
				{
					dropped.fetch_add(1, std::memory_order_relaxed);
				}
			}
			const size_t count = batch.size();
			batch.clear();

			lock.lock();
			written += count;
			done.notify_all();
		}
	}
};

AsyncAppender::AsyncAppender(std::shared_ptr<Appender> appender, size_t queueSize, Overflow overflow)
	: Appender()
	, _state(std::make_unique<State>())
{
	assert(appender);

	_state->appender = std::move(appender);
	_state->capacity = queueSize > 0 ? queueSize : 1;
	_state->overflow = overflow;
	_state->pid = ProcessInfo::getProcessID();
	_state->queue.reserve(_state->capacity);

	std::lock_guard lock(_state->mutex);
	_state->thread = std::thread([state = _state.get()]() { state->run(); });
	_state->threadId = _state->thread.get_id();
}

AsyncAppender::~AsyncAppender()
{
	if (_state->inChildProcess())
	{
		// The background thread doesn't exist here, and its mutex may be locked
		// forever. Destroying them could block, so they are left alone.
		(void)_state.release();
		return;
	}
	{
		std::lock_guard lock(_state->mutex);
		_state->stop = true;
	}
	_state->wake.notify_one();
	_state->thread.join();
	_state->appender->flush();
}

void AsyncAppender::setFormatter(std::unique_ptr<Formatter> formatter)
{
	_state->appender->setFormatter(std::move(formatter));
}

void AsyncAppender::setDefaultFormatter(std::unique_ptr<Formatter> formatter)
{
	_state->appender->setDefaultFormatter(std::move(formatter));
}

void AsyncAppender::log(const LogEvent& logEvent)
{
	State& s = *_state;
	if (s.inChildProcess())
	{
		s.dropped.fetch_add(1, std::memory_order_relaxed);
		return;
	}

	std::unique_lock lock(s.mutex);
	if (s.queue.size() >= s.capacity)
	{
		if (s.overflow == Overflow::Drop)
		{
			s.dropped.fetch_add(1, std::memory_order_relaxed);
			return;
		}
		// The background thread itself must never wait for its own queue.
		if (std::this_thread::get_id() != s.threadId)
		{
			s.space.wait(lock, [&s]() { return s.queue.size() < s.capacity || s.stop; });
		}
	}
	// The background thread only waits while the queue is empty.
	const bool wasEmpty = s.queue.empty();
	s.queue.push_back(logEvent);
	++s.queued;
	lock.unlock();
	if (wasEmpty)
	{
		s.wake.notify_one();
	}
}

void AsyncAppender::flush()
{
	State& s = *_state;
	if (s.inChildProcess())
	{
		return;
	}
	if (std::this_thread::get_id() != s.threadId)
	{
		std::unique_lock lock(s.mutex);
		const uint64_t target = s.queued;
		s.done.wait(lock, [&s, target]() { return s.written >= target; });
	}
	s.appender->flush();
}

uint64_t AsyncAppender::getDroppedCount() const
{
	return _state->dropped.load(std::memory_order_relaxed);
}

HL_NAMESPACE_END
