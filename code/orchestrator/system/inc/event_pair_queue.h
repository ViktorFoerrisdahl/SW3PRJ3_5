#pragma once

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <stop_token>
#include <vector>

#include "detected_event.h" // DetectedEvent (fra common/detected_event.h)

/**
 * @brief Two events from different nodes that belong to the same clap.
 * @details Always size 2, and [0] is the event from the node with the lowest node_id.
 */
using EventPair = std::vector<DetectedEvent>;

/**
 * @class EventPairQueue
 * @brief Thread-safe queue from OrchestratorTCP (producer) to TDOA (consumer).
 * @details When the queue is full, the oldest pair is dropped, so the newest always gets through.
 */
class EventPairQueue
{
public:
	/**
	 * @brief Create the queue.
	 * @param max_size Max number of pairs, 0 = unlimited.
	 */
	explicit EventPairQueue(std::size_t max_size) : max_size_(max_size) {}

	/**
	 * @brief Push a pair and wake a waiting consumer. Drops the oldest pair if full.
	 * @param pair Pair to push (moved).
	 */
	void push(EventPair &&pair)
	{
		{
			std::lock_guard lock(mutex_);
			if (max_size_ > 0 && queue_.size() >= max_size_)
			{
				queue_.pop_front();
				++dropped_;
			}
			queue_.push_back(std::move(pair));
		}
		cv_.notify_one();
	}

	/**
	 * @brief Wait for the next pair.
	 * @param st Stop token that aborts the wait.
	 * @return The pair, or std::nullopt if stop is requested before a pair arrives.
	 */
	std::optional<EventPair> pop(std::stop_token st)
	{
		std::unique_lock lock(mutex_);
		if (!cv_.wait(lock, st, [this]
					  { return !queue_.empty(); }))
		{
			return std::nullopt;
		}
		EventPair pair = std::move(queue_.front());
		queue_.pop_front();
		return pair;
	}

	/**
	 * @brief Get a pair without waiting.
	 * @return The pair, or std::nullopt if the queue is empty.
	 */
	std::optional<EventPair> tryPop()
	{
		std::lock_guard lock(mutex_);
		if (queue_.empty())
		{
			return std::nullopt;
		}
		EventPair pair = std::move(queue_.front());
		queue_.pop_front();
		return pair;
	}

	/**
	 * @brief Number of pairs in the queue.
	 * @return Current queue size.
	 */
	std::size_t size() const
	{
		std::lock_guard lock(mutex_);
		return queue_.size();
	}

	/**
	 * @brief Number of pairs dropped because the queue was full.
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
	 * @brief Queued pairs, oldest first.
	 */
	std::deque<EventPair> queue_;

	/**
	 * @brief Max number of pairs, 0 = unlimited.
	 */
	std::size_t max_size_;

	/**
	 * @brief Number of dropped pairs.
	 */
	uint64_t dropped_ = 0;
};
