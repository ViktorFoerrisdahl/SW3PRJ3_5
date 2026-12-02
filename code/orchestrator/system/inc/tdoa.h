#pragma once
#include <string>
#include <vector>
#include "detected_event.h"  // DetectedEvent (code/common)
#include "microphones.h"  // MIC_POSITION

/**
 * @struct TDOA_RESULT
 * @brief Estimated source position from TDOA.
 */
struct TDOA_RESULT
{
    /**
     * @brief true if the residual RMS is below MAX_RESIDUAL_M.
     */
    bool valid;

    /**
     * @brief x position in metres.
     */
    double x_m;

    /**
     * @brief y position in metres.
     */
    double y_m;

    /**
     * @brief PTP time of the trigger point in ns (from the first event).
     */
    int64_t time_stamp_ns;

    /**
     * @brief Residual RMS of the position estimate in metres.
     */
    double rms;
};


/**
 * @class tdoa
 * @brief Computes the source position from a pair of events with TDOA.
 */
class tdoa
{

private:
    /**
     * @brief Max lag between mics in samples: 3x3 m diagonal (4.24 m) / speed of sound * 48 kHz = ~594, capped at 600.
     */
    static const int MAX_LAG_SAMPLES = 600;

    /**
     * @brief Max allowed residual RMS in metres (15 cm).
     */
    static constexpr double MAX_RESIDUAL_M = 0.15;

    /**
     * @brief Find a specific microphone, so the mics are used in the right order.
     * @param mics Microphone list.
     * @param node_id Node the mic is connected to.
     * @param channel Channel on that node.
     * @return Pointer into mics, or nullptr if not found.
     */
    static const MIC_POSITION* FindMic(const std::vector<MIC_POSITION> &mics, const uint16_t &node_id, const uint16_t &channel);
    /**
     * @brief Find the lag in samples where sig best matches ref.
     * @param ref Reference signal.
     * @param sig Signal to compare.
     * @return Lag in samples with sub-sample precision, within +/- MAX_LAG_SAMPLES.
     */
    static double CrossCorrelate(const std::vector<double> &ref, const std::vector<double> &sig);
    /**
     * @brief Rough position estimate with a grid search in 20 cm steps.
     * @param mics Microphone positions.
     * @param tdoa_s Time differences in s relative to the first mic.
     * @param x_m Set to the estimated x position in metres.
     * @param y_m Set to the estimated y position in metres.
     */
    static void GridSearch(const std::vector<MIC_POSITION> &mics, const std::vector<double> &tdoa_s, double &x_m, double &y_m);
    /**
     * @brief Refine a position with Gauss-Newton least squares.
     * @param mics Microphone positions.
     * @param tdoa_s Time differences in s relative to the first mic.
     * @param x_m Start guess in, refined x position out (metres).
     * @param y_m Start guess in, refined y position out (metres).
     * @return Residual RMS in metres.
     */
    static double GaussNewton(const std::vector<MIC_POSITION> &mics, const std::vector<double> &tdoa_s, double &x_m, double &y_m);
    /**
     * @brief Solve the position with GridSearch() followed by GaussNewton().
     * @param mics Microphone positions.
     * @param tdoa_s Time differences in s relative to the first mic.
     * @param x_m Set to the x position in metres.
     * @param y_m Set to the y position in metres.
     * @return Residual RMS in metres.
     */
    static double SolvePosition(const std::vector<MIC_POSITION> &mics, const std::vector<double> &tdoa_s, double &x_m, double &y_m);

public:
    /**
     * @brief Speed of sound in m/s. Public because the mock test uses it.
     */
    static constexpr double SPEED_OF_SOUND_M_PER_S = 343.0;

    /**
     * @brief Compute the position from a pair of events.
     * @param events Two events, one per node, each with two channels.
     * @param mics Microphone positions with node_id and channel.
     * @return The result. valid is false if a mic is missing or the residual RMS is too large.
     */
    TDOA_RESULT ComputePosition(const std::vector<DetectedEvent> &events, const std::vector<MIC_POSITION> &mics);
};
