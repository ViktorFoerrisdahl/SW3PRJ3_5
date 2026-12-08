#pragma once

#include <cstdint>
#include <vector>

/**
 * @class SlidingRms
 * @brief Sliding RMS window for one channel.
 * @details For each new sample its square is added to the sum and the square of the
 * oldest sample is subtracted (sum_new = sum_old + x_n^2 - x_(n-N)^2), so the
 * window is not summed again. The square root is avoided by comparing the sum
 * directly with N * THRESHOLD_RAW^2.
 */
class SlidingRms {
public:
    /**
     * @brief Create an empty window.
     * @param window_frames N, number of samples in the window.
     */
    explicit SlidingRms(uint32_t window_frames);

    /**
     * @brief Add a new sample to the window and remove the oldest.
     * @param x Sample without DC offset.
     */
    void push(int32_t x);

    /**
     * @brief Sum of the squares in the window.
     * @details With 18-bit samples (up to ~2^18 after DC removal) even 240 squares give
     * ~1.6e13, far below the int64_t limit of ~9.2e18.
     * @return Sum of squares.
     */
    int64_t sum() const { return sum_; }

    /**
     * @brief Check if the window has been filled since construction or reset().
     * @return true when the window is full.
     */
    bool full() const { return count_ >= squares_.size(); }

    /**
     * @brief Empty the window.
     */
    void reset();

private:
    /**
     * @brief Squares in the window, used as a ring buffer.
     */
    std::vector<int64_t> squares_;

    /**
     * @brief Position of the oldest square.
     */
    std::size_t pos_ = 0;

    /**
     * @brief Number of samples added since reset.
     */
    std::size_t count_ = 0;

    /**
     * @brief Current sum of squares.
     */
    int64_t sum_ = 0;
};
