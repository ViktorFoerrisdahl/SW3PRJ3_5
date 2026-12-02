#pragma once
#include <string>
#include <vector>
#include "detected_event.h"  // DetectedEvent (code/common)
#include "microphones.h"     // MIC_POSITION

/**
 * @brief Estimated source position from one event pair.
 */
struct TDOA_RESULT
{
    bool valid;             ///< True if the residual RMS is below the limit; false if the event was rejected.
    double x_m;             ///< Estimated x position in metres.
    double y_m;             ///< Estimated y position in metres.
    int64_t time_stamp_ns;  ///< PTP time of the trigger point on the first node, in ns since the epoch.
    double rms;             ///< RMS of the residuals at the final position, in metres.
};

/**
 * @class tdoa
 * @brief Locates a sound source from the time difference of arrival (TDOA) between four microphones.
 *
 * The arrival time on each microphone is the onset (first arrival) of the sound, so
 * reflections arriving later are ignored. The position is found with a coarse grid
 * search followed by Gauss-Newton least squares.
 */
class tdoa
{

private:
    static constexpr size_t NOISE_SAMPLES = 128;    ///< Samples at the start of the buffer used as noise reference (2.7 ms at 48 kHz).
    static constexpr double ONSET_FRACTION = 0.2;   ///< Onset threshold as a fraction of the peak...
    static constexpr double NOISE_FACTOR = 6.0;     ///< ...but at least this many times the noise RMS.
    static constexpr double MAX_RESIDUAL_M = 0.15;  ///< Max allowed residual RMS in metres for a valid result.
    static constexpr double GRID_STEP_M = 0.20;     ///< Distance between grid search points in metres.

    /**
     * @brief Finds the microphone with a given node id and channel.
     * @param mics Configured microphone positions.
     * @param node_id Node the channel belongs to.
     * @param channel Channel on the node (0 or 1).
     * @return Pointer into @p mics, or nullptr if no microphone matches.
     */
    static const MIC_POSITION* FindMic(const std::vector<MIC_POSITION> &mics, const uint16_t &node_id, const uint16_t &channel);

    /**
     * @brief Finds the onset (first arrival) of the sound on one channel.
     *
     * Removes the DC offset, measures the noise in the first NOISE_SAMPLES samples and
     * returns the first sample above max(ONSET_FRACTION * peak, NOISE_FACTOR * noise).
     * Assumes the start of the buffer is silence (the node sends 15 ms before the trigger).
     * @param event Event containing the interleaved samples.
     * @param channel Channel to analyse (0 or 1).
     * @return Sample index of the onset, or event.frames.size() if no sound was found.
     */
    static size_t FindOnset(const DetectedEvent &event, int channel);

    /**
     * @brief Coarse search for a start guess for Gauss-Newton.
     *
     * Searches the rectangle spanned by the microphones in steps of GRID_STEP_M and picks
     * the point with the smallest sum of squared residuals. Assumes the microphones span at
     * least 1 x 1 m (validated in the TUI).
     * @param mics Microphone positions; mics[0] is the reference.
     * @param tdoa_s Time difference to the reference for each microphone, in seconds (tdoa_s[0] = 0).
     * @param[out] x_m Best x position in metres.
     * @param[out] y_m Best y position in metres.
     */
    static void GridSearch(const std::vector<MIC_POSITION> &mics, const std::vector<double> &tdoa_s, double &x_m, double &y_m);

    /**
     * @brief Refines a position with Gauss-Newton least squares.
     *
     * Stops after 80 iterations, when the step is below 0.1 mm, or when the
     * 2 x 2 matrix is (nearly) singular.
     * @param mics Microphone positions; mics[0] is the reference.
     * @param tdoa_s Time difference to the reference for each microphone, in seconds.
     * @param[in,out] x_m Start guess on input, refined x position in metres on output.
     * @param[in,out] y_m Start guess on input, refined y position in metres on output.
     * @return RMS of the residuals at the final position, in metres.
     */
    static double GaussNewton(const std::vector<MIC_POSITION> &mics, const std::vector<double> &tdoa_s, double &x_m, double &y_m);

    /**
     * @brief Runs GridSearch() followed by GaussNewton().
     * @param mics Microphone positions; mics[0] is the reference.
     * @param tdoa_s Time difference to the reference for each microphone, in seconds.
     * @param[out] x_m Estimated x position in metres.
     * @param[out] y_m Estimated y position in metres.
     * @return RMS of the residuals at the final position, in metres.
     */
    static double SolvePosition(const std::vector<MIC_POSITION> &mics, const std::vector<double> &tdoa_s, double &x_m, double &y_m);

public:
    static constexpr double SPEED_OF_SOUND_M_PER_S = 343.0;  ///< Converts time differences to distance differences (m/s, ~20 °C).

    /**
     * @brief Computes the source position from one event pair.
     * @param events One event per node from the same sound (normally two).
     * @param mics Configured microphone positions; each channel is matched by node_id and channel.
     * @return Position, residual RMS and timestamp. valid is false if a microphone is unknown,
     *         an event is unusable, no onset was found, fewer than four microphones were matched,
     *         or the residual RMS is at or above MAX_RESIDUAL_M.
     */
    TDOA_RESULT ComputePosition(const std::vector<DetectedEvent> &events, const std::vector<MIC_POSITION> &mics);
};
