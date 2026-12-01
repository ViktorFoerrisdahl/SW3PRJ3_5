#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <stop_token>
#include <thread>
#include <vector>

#include "dc_remover.h"
#include "detector_config.h"
#include "event_queue.h"
#include "frame.h"        // Frame (fra common/frame.h)
#include "ring_buffer.h"
#include "sliding_rms.h"

/**
 * @class EventDetector
 * @brief Event detection on one microphone node.
 *
 * Runs in its own thread and reads frames from the node's ring buffer with its
 * own read pointer. For each microphone the sample is shifted to 18 bits, the
 * DC offset is removed, and the sliding RMS sum is compared with N * THRESHOLD_RAW^2.
 *
 * An event is reported only if both microphones cross the threshold within
 * pair_window_ms. The first crossing is the trigger point T. When post_ms of data
 * after T is written, the raw excerpt [T - pre, T + post) is pushed to the
 * EventQueue. New events are then ignored for holdoff_ms from T.
 */
class EventDetector {
public:
    /**
     * @brief Create the detector.
     * @param ring_buffer Node ring buffer to read from (not owned).
     * @param output Queue that receives detected events (not owned).
     * @param config Detector parameters (copied).
     * @throw std::invalid_argument if the configuration is invalid, e.g. the threshold is not set.
     */
    EventDetector(const RingBuffer& ring_buffer, EventQueue& output, const DetectorConfig& config);
    /** @brief Stop the detector thread if it is running. */
    ~EventDetector();

    EventDetector(const EventDetector&) = delete;
    EventDetector& operator=(const EventDetector&) = delete;

    /** @brief Start the detector thread. Does nothing if it is already running. */
    void start();

    /** @brief Request the detector thread to stop and wait until it has finished. */
    void stop();

    /**
     * @brief Process all frames written to the ring buffer so far, without waiting for new ones.
     *
     * Used by run() and directly by the tests.
     */
    void processAvailable();

    /** @brief Number of events pushed to the queue. Thread-safe. */
    uint64_t eventsSent() const { return events_sent_; }
    /** @brief Number of excerpts discarded (overwritten or without timestamp). Thread-safe. */
    uint64_t eventsDiscarded() const { return events_discarded_; }
    /** @brief Number of triggers where only one microphone crossed the threshold. Thread-safe. */
    uint64_t unpairedTriggers() const { return unpaired_triggers_; }
    /** @brief Number of times the detector was overtaken by the writer. Thread-safe. */
    uint64_t resyncs() const { return resyncs_; }

private:
    /**
     * @enum State
     * @brief State of the detection.
     */
    enum class State {
        Listening,      ///< Waiting for a microphone to cross the threshold.
        WaitingSecond,  ///< One microphone crossed, waiting for the other.
        WaitingPost,    ///< Both crossed, waiting for data after the trigger point.
    };

    /**
     * @brief Thread main loop: wait for new frames and process them until stop.
     * @param st Stop token from the jthread.
     */
    void run(std::stop_token st);

    /**
     * @brief Process one frame.
     * @param f Global frame number.
     * @param frame The frame to process.
     */
    void processFrame(uint64_t f, const Frame& frame);

    /** @brief Copy the excerpt around the trigger point and push it to the queue. */
    void extractAndSend();

    /**
     * @brief Restart from frame new_read, e.g. when the writer has overtaken the detector.
     * @param new_read Global frame number to continue from.
     */
    void resync(uint64_t new_read);

    const RingBuffer& ring_buffer_; ///< Ring buffer to read from (not owned).
    EventQueue& output_; ///< Queue for detected events (not owned).
    DetectorConfig config_; ///< Copy of the configuration.

    uint32_t window_frames_; ///< RMS window length N in frames.
    uint32_t pair_frames_; ///< Pair window in frames.
    uint32_t pre_frames_; ///< Excerpt frames before the trigger point.
    uint32_t post_frames_; ///< Excerpt frames after the trigger point.
    uint32_t holdoff_frames_; ///< Holdoff in frames.
    uint32_t warmup_frames_; ///< Frames to skip before detection starts.

    std::array<int64_t, 2> limit_{}; ///< N * THRESHOLD_RAW^2 per microphone, computed once at startup.

    std::array<DcRemover, 2> dc_; ///< DC removers, one per microphone.
    std::array<SlidingRms, 2> rms_; ///< Sliding RMS windows, one per microphone.

    uint64_t read_ = 0;               ///< Detector read pointer (global frame number).
    uint32_t warmup_left_ = 0;        ///< Frames left before detection is allowed.
    State state_ = State::Listening; ///< Current detection state.
    uint64_t trigger_ = 0;            ///< Trigger point T (global frame number).
    int first_channel_ = 0;           ///< Microphone that crossed the threshold first.
    uint64_t pair_deadline_ = 0;      ///< Last frame where the second microphone may cross.
    uint64_t holdoff_until_ = 0;      ///< First frame where a new event may start.
    uint32_t next_seq_ = 0;           ///< Sequence number for the next event.

    std::vector<Frame> chunk_;        ///< Work buffer for frames read from the ring buffer.

    std::atomic<uint64_t> events_sent_{0}; ///< See eventsSent().
    std::atomic<uint64_t> events_discarded_{0}; ///< See eventsDiscarded().
    std::atomic<uint64_t> unpaired_triggers_{0}; ///< See unpairedTriggers().
    std::atomic<uint64_t> resyncs_{0}; ///< See resyncs().

    std::jthread thread_; ///< Detector thread.
};
