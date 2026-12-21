#ifndef HL_ASYNCAPPENDER_H
#define HL_ASYNCAPPENDER_H

#include "humblelogging/appender.h"
#include <cstddef>
#include <cstdint>
#include <memory>

HL_NAMESPACE_BEGIN

/*
	\brief Passes events to another Appender, which writes them in a background thread.

	Logging threads only copy the event into a queue, so slow outputs (files,
	network) don't block them. Register the AsyncAppender instead of the
	wrapped Appender:

		auto file = std::make_shared<FileAppender>("app.log");
		Factory::getInstance().registerAppender(std::make_shared<AsyncAppender>(file));

	Formatters set on the AsyncAppender, and the default Formatter of the
	Factory, are used by the wrapped Appender.

	Events still in the queue are written when the AsyncAppender is destroyed.
	Call `flush()` (or `Factory::flush()`) to wait until everything logged so
	far is written, e.g. before the program ends.

	Notes:
	- The wrapped Appender must not log through HumbleLogging itself.
	- After `fork()`, the child process has no background thread: events of
	  the child are dropped. Create AsyncAppenders after forking.
	- In a Windows DLL, call `flush()` before the program ends: Windows stops
	  all threads before the destructors of a DLL run.
*/
class HUMBLE_EXPORT_API AsyncAppender
	: public Appender
{
public:
	enum class Overflow
	{
		// Logging threads wait until the queue has space again. No event is lost.
		Block,
		// New events are dropped while the queue is full, logging never waits.
		Drop
	};

	/*
		Starts the background thread.

		\param[in] appender
			The Appender which writes the events.
		\param[in] queueSize
			Maximum number of events waiting to be written.
		\param[in] overflow
			What happens to events while the queue is full.
	*/
	explicit AsyncAppender(std::shared_ptr<Appender> appender, size_t queueSize = 8192, Overflow overflow = Overflow::Block);

	/*
		Writes all queued events and stops the background thread.
	*/
	~AsyncAppender() override;

	/*
		Sets the Formatter of the wrapped Appender.
	*/
	void setFormatter(std::unique_ptr<Formatter> formatter) override;

	void log(const LogEvent& logEvent) override;

	/*
		Waits until all events logged before are written, then flushes the
		wrapped Appender.
	*/
	void flush() override;

	/*
		Gets the number of events which were dropped, because the queue was
		full (Overflow::Drop), the wrapped Appender threw an exception, or they
		were logged in a child process after `fork()`.
	*/
	uint64_t getDroppedCount() const;

private:
	void setDefaultFormatter(std::unique_ptr<Formatter> formatter) override;

	struct State;
	std::unique_ptr<State> _state;
};

HL_NAMESPACE_END
#endif
