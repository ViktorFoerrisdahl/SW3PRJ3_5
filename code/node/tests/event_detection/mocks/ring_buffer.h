#pragma once


#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <stop_token>
#include <vector>

#include "frame.h"  // Frame (fra common/frame.h)

/**
 * @class RingBuffer
 * @brief Mock of the ring buffer, only for testing the event detection.
 *
 * Has the same name and functions as the real ring buffer, so the event detection
 * can be tested without hardware. The tests are built with
 * -I tests/event_detection/mocks, so "ring_buffer.h" is found here.
 */
class RingBuffer {
public:
    /**
     * @brief Create an empty mock ring buffer.
     * @param capacity Number of frames the buffer holds.
     * @param sample_rate Sample rate in Hz, used to compute timestamps.
     * @param t0_ns Timestamp in ns of frame 0. The real ring buffer gets timestamps from ALSA/PTP.
     */
    RingBuffer(std::size_t capacity, uint32_t sample_rate, int64_t t0_ns)
        : data_(capacity), sample_rate_(sample_rate), t0_ns_(t0_ns) {}

    /**
     * @brief Mock only: write frames as the ALSA thread would, and wake waiting readers.
     * @param frames Frames to copy.
     * @param n Number of frames.
     */
    void write(const Frame* frames, std::size_t n) {
        {
            std::lock_guard lock(mutex_);
            for (std::size_t i = 0; i < n; ++i) {
                data_[(write_ + i) % data_.size()] = frames[i];
            }
            write_ += n;
        }
        cv_.notify_all();
    }

    // ---- Functions the event detection expects ----

    /**
     * @brief Global, monotonically increasing number of frames written in total.
     * @return The write index.
     */
    uint64_t writeIndex() const {
        std::lock_guard lock(mutex_);
        return write_;
    }

    /**
     * @brief Wait until writeIndex() >= min_write_index, or until stop is requested.
     * @param min_write_index Write index to wait for.
     * @param st Stop token that aborts the wait.
     * @return writeIndex().
     */
    uint64_t waitForFrames(uint64_t min_write_index, std::stop_token st) const {
        std::unique_lock lock(mutex_);
        cv_.wait(lock, st, [&] { return write_ >= min_write_index; });
        return write_;
    }

    /**
     * @brief Copy @p count frames starting at global frame number @p start to @p dst.
     * @param start Global frame number of the first frame.
     * @param count Number of frames to copy.
     * @param dst Destination with room for count frames.
     * @return false if some of them are not written yet or already overwritten.
     */
    bool copyFrames(uint64_t start, std::size_t count, Frame* dst) const {
        std::lock_guard lock(mutex_);
        if (start + count > write_ || write_ - start > data_.size()) {
            return false;
        }
        for (std::size_t i = 0; i < count; ++i) {
            dst[i] = data_[(start + i) % data_.size()];
        }
        return true;
    }

    /**
     * @brief PTP-synchronised timestamp in ns for a global frame number.
     * @param frame Global frame number.
     * @param t_ns Set to the timestamp in ns.
     * @return Always true in the mock.
     */
    bool timestampNs(uint64_t frame, int64_t& t_ns) const {
        t_ns = t0_ns_ + static_cast<int64_t>(frame) * 1'000'000'000LL / sample_rate_;
        return true;
    }

private:
    mutable std::mutex mutex_; ///< Protects all members below.
    mutable std::condition_variable_any cv_; ///< Wakes readers in waitForFrames().
    std::vector<Frame> data_; ///< Frames, used as a ring buffer.
    uint64_t write_ = 0; ///< Global write index (frames written in total).
    uint32_t sample_rate_; ///< Sample rate in Hz.
    int64_t t0_ns_; ///< Timestamp in ns of frame 0.
};
