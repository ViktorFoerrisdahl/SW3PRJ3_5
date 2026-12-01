#pragma once
#include <string>
#include <vector>
#include "detected_event.h"  // DetectedEvent (code/common)
#include "microphones.h"  // MIC_POSITION

// Estimated source position (in metres)
struct TDOA_RESULT
{
    bool valid;
    double x_m;
    double y_m;
    int64_t time_stamp_ns;
    double rms;
};


class tdoa
{

private:
    // Initialise fixed values for tdoa calculation
    static constexpr size_t NOISE_SAMPLES = 128;       // Start of buffer used as noise reference (2.7 ms at 48 kHz)
    static constexpr double ONSET_FRACTION = 0.2;      // Onset at 20% of the peak...
    static constexpr double NOISE_FACTOR = 6.0;        // ...but at least 6x the noise
    static constexpr double MAX_RESIDUAL_M = 0.15;     // Max allowed in metres (15 cm)
    static constexpr double GRID_STEP_M = 0.20;        // 20 cm between grid points

    //Initiliase functions
    static const MIC_POSITION* FindMic(const std::vector<MIC_POSITION> &mics, const uint16_t &node_id, const uint16_t &channel);
    static size_t FindOnset(const DetectedEvent &event, int channel);
    static void GridSearch(const std::vector<MIC_POSITION> &mics, const std::vector<double> &tdoa_s, double &x_m, double &y_m);
    static double GaussNewton(const std::vector<MIC_POSITION> &mics, const std::vector<double> &tdoa_s, double &x_m, double &y_m);
    static double SolvePosition(const std::vector<MIC_POSITION> &mics, const std::vector<double> &tdoa_s, double &x_m, double &y_m);

public:
    // For converting samples to time
    static constexpr double SPEED_OF_SOUND_M_PER_S = 343.0;

    // Compute the position using solvePosition and return struct TDOA_RESULT
    TDOA_RESULT ComputePosition(const std::vector<DetectedEvent> &events, const std::vector<MIC_POSITION> &mics);
};
