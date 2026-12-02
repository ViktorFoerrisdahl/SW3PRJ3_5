#pragma once

#include <array>
#include <cmath>
#include <cstdint>

/**
 * @struct DetectorConfig
 * @brief All parameters for the event detection, collected in one place.
 * @details Times are given in ms and converted to frames with msToFrames().
 * One frame = one sample from each of the node's two microphones.
 */
struct DetectorConfig {
    /**
     * @brief ID of the microphone node. Sent with every event.
     */
    uint16_t node_id = 0;

    /**
     * @brief Sample rate in Hz (48 kHz, ALSA format S32_LE).
     */
    uint32_t sample_rate = 48000;

    /**
     * @brief Right shift applied to a raw S32_LE sample before detection.
     * @details The SPH0645LM4H-B has 18 valid bits at the top of a 32-bit container
     * (to be verified on the setup).
     */
    int sample_shift = 14;

    /**
     * @brief Threshold in raw PCM value (after shift to 18 bits), one per microphone.
     * @details This is THRESHOLD_RAW. Sensitivity can vary +/-3 dB between microphones.
     * Not decided yet; can be computed with thresholdRaw(). The detector
     * refuses to start unless both values are > 0.
     */
    std::array<double, 2> threshold_raw{0.0, 0.0};

    /**
     * @brief Length of the sliding RMS window in ms (2-5 ms, i.e. 96-240 samples at 48 kHz).
     */
    double rms_window_ms = 3.0;

    /**
     * @brief Max time in ms for the second microphone to cross the threshold after the first.
     * @details 3 m / 343 m/s = ~8.7 ms plus a margin.
     */
    double pair_window_ms = 10.0;

    /**
     * @brief Excerpt length in ms before the trigger point.
     */
    double pre_ms = 15.0;
    /**
     * @brief Excerpt length in ms after the trigger point.
     */
    double post_ms = 35.0;

    /**
     * @brief Time in ms after a trigger point where new events are ignored (reverberation, echo).
     * @details Must be at least post_ms, so the same clap is not sent twice.
     */
    double holdoff_ms = 200.0;

    /**
     * @brief Time constant shift k for the running mean that removes DC offset.
     * @details The time constant is ~2^k / fs, so k = 15 gives ~0.68 s at 48 kHz.
     */
    int dc_shift_k = 15;

    /**
     * @brief Max number of frames copied from the ring buffer at a time.
     */
    uint32_t chunk_frames = 512;

    /**
     * @brief Max number of events in the queue to the TCP module. When full, the oldest is dropped.
     */
    uint32_t max_queued_events = 16;

    /**
     * @brief Convert a time in ms to a number of frames (rounded to nearest).
     * @param ms Time in milliseconds.
     * @return Number of frames.
     */
    uint32_t msToFrames(double ms) const {
        return static_cast<uint32_t>(std::lround(ms * 1e-3 * sample_rate));
    }
};

/**
 * @brief Compute the threshold in raw PCM value from a threshold in dB SPL.
 * @details THRESHOLD_RAW = (2^(N-1) - 1) * 10^((S_dBFS + (SPL_target - SPL_ref)) / 20)
 * @param bits N, number of bits in the sample representation (18 after shift).
 * @param s_dbfs Microphone sensitivity in dBFS (typically -26 for SPH0645LM4H-B).
 * @param spl_target Threshold in dB SPL chosen by the group.
 * @param spl_ref Sound pressure the sensitivity is measured at (94 dB SPL).
 * @return Threshold in raw PCM value.
 */
inline double thresholdRaw(int bits, double s_dbfs, double spl_target, double spl_ref) {
    const double full_scale = std::pow(2.0, bits - 1) - 1.0;
    return full_scale * std::pow(10.0, (s_dbfs + (spl_target - spl_ref)) / 20.0);
}
