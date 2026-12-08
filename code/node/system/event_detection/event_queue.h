#pragma once

#include <condition_variable>
#include <cstdint>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <stop_token>

#include "detected_event.h" // DetectedEvent (fra common/detected_event.h)

/**
 * @class EventQueue
 * @brief Thread-safe queue from the detector thread (producer) to the TCP module (consumer).
 * @details The detector never waits for the network: when the queue is full, the oldest
 * event is dropped, so the newest always gets through.
 */
class EventQueue
{
public:
	/**
	 * @brief Create the queue.
	 * @param max_size Max number of events, 0 = unlimited.
	 */
	explicit EventQueue(std::size_t max_size) : max_size_(max_size) {}

	/**
	 * @brief Push an event and wake a waiting consumer. Drops the oldest event if full.
	 * @param ev Event to push (moved).
	 */
	void push(DetectedEvent &&ev)
	{
		{
			std::lock_guard lock(mutex_);
			if (max_size_ > 0 && queue_.size() >= max_size_)
			{
				queue_.pop_front();
				++dropped_;
			}
			queue_.push_back(std::move(ev));
		}
		cv_.notify_one();
	}

	/**
	 * @brief Wait for the next event.
	 * @param st Stop token that aborts the wait.
	 * @return The event, or std::nullopt if stop is requested before an event arrives.
	 */
	std::optional<DetectedEvent> pop(std::stop_token st)
	{
		std::unique_lock lock(mutex_);
		if (!cv_.wait(lock, st, [this]
					  { return !queue_.empty(); }))
		{
			return std::nullopt;
		}
		DetectedEvent ev = std::move(queue_.front());
		queue_.pop_front();
		return ev;
	}

	/**
	 * @brief Get an event without waiting.
	 * @return The event, or std::nullopt if the queue is empty.
	 */
	std::optional<DetectedEvent> tryPop()
	{
		std::lock_guard lock(mutex_);
		if (queue_.empty())
		{
			return std::nullopt;
		}
		DetectedEvent ev = std::move(queue_.front());
		queue_.pop_front();
		return ev;
	}

	/**
	 * @brief Number of events in the queue.
	 * @return Current queue size.
	 */
	std::size_t size() const
	{
		std::lock_guard lock(mutex_);
		return queue_.size();
	}

	/**
	 * @brief Number of events dropped because the queue was full.
	 * @return Drop counter.
	 */
	uint64_t dropped() const
	{
		std::lock_guard lock(mutex_);
		return dropped_;
	}

private:
	/**
	 * @brief Protects queue_ and dropped_.
	 */
	mutable std::mutex mutex_;

	/**
	 * @brief _any, so pop() can be aborted with a stop_token.
	 */
	std::condition_variable_any cv_;

	/**
	 * @brief Queued events, oldest first.
	 */
	std::deque<DetectedEvent> queue_;

	/**
	 * @brief Max number of events, 0 = unlimited.
	 */
	std::size_t max_size_;

	/**
	 * @brief Number of dropped events.
	 */
	uint64_t dropped_ = 0;
};
