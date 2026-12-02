#pragma once

#include <cstdint>

/**
 * @class DcRemover
 * @brief Removes DC offset from one channel with a running mean (1st-order filter).
 * @details mean_new = mean_old + (x - mean_old) / 2^k and y = x - mean_new.
 * The mean is stored in fixed point (acc = mean * 2^k), so only integer
 * operations are used. With a large k a short clap barely moves the mean,
 * while slow offset drift is followed.
 */
class DcRemover {
public:
    /**
     * @brief Create the filter.
     * @param k Shift that sets the time constant (about 2^k samples).
     */
    explicit DcRemover(int k) : k_(k) {}

    /**
     * @brief Remove the DC offset from one sample.
     * @param x Sample already shifted down to 18 bits.
     * @return Sample without DC offset, roughly in [-2^18, 2^18].
     */
    int32_t process(int32_t x) {
        if (!initialized_) {
            // Start gennemsnittet på det første sample i stedet for 0, så
            // filteret ikke først skal svinge ind fra nul.
            acc_ = static_cast<int64_t>(x) << k_;
            initialized_ = true;
        }
        // acc >> k er det nuværende gennemsnit. Aritmetisk skift af et
        // negativt tal er veldefineret fra C++20.
        acc_ += static_cast<int64_t>(x) - (acc_ >> k_);
        return x - static_cast<int32_t>(acc_ >> k_);
    }

    /**
     * @brief Forget the mean, so it restarts on the next sample.
     */
    void reset() { initialized_ = false; }

private:
    /**
     * @brief Time constant shift k.
     */
    int k_;

    /**
     * @brief Mean in fixed point (mean * 2^k).
     */
    int64_t acc_ = 0;

    /**
     * @brief true once the first sample has been seen.
     */
    bool initialized_ = false;
};
