#include "tdoa.h"
#include <limits>
#include <cmath>
#include <iostream>
#include <algorithm>

// Function to find specific microphone. Failsafe to get mics in right order.
const MIC_POSITION *tdoa::FindMic(const std::vector<MIC_POSITION> &mics, const uint16_t &node_id, const uint16_t &channel)
{
    for (const auto &mic : mics)
    {
        if (mic.node_id == node_id && mic.channel == channel)
            return &mic;
    }
    return nullptr;
}

// Computes a rough estimate using grid search. 20cm steps.
void tdoa::GridSearch(const std::vector<MIC_POSITION> &mics, const std::vector<double> &tdoa_s, double &x_m, double &y_m)
{
    double min_error = std::numeric_limits<double>::max(); // Maximum limit

    // Find min and max values for x and y
    double min_x = mics[0].x_m; double max_x = mics[0].x_m; // Initialise x 
    double min_y = mics[0].y_m; double max_y = mics[0].y_m; // Initialise y
    
    // Loop through mics and overwrite min and max values
    for (const auto &mic : mics){
        max_x = std::max(max_x, mic.x_m);
        max_y = std::max(max_y, mic.y_m);
        min_x = std::min(min_x, mic.x_m);
        min_y = std::min(min_y, mic.y_m);
    }

    // For x and y move 20 cm in the grid
    for (double x = min_x; x < max_x; x += GRID_STEP_M)
    {
        for (double y = min_y; y < max_y; y += GRID_STEP_M)
        {
            double current_error = 0.0; // Current error to be measured for the given x and y values

            double dist_ref = std::sqrt(std::pow(mics[0].x_m - x, 2) + std::pow(mics[0].y_m - y, 2)); // The distance to the reference microphone

            for (size_t i = 1; i < mics.size(); i++) // Looping through each microphone except reference 0
            {
                double dist_i = std::sqrt(std::pow(mics[i].x_m - x, 2) + std::pow(mics[i].y_m - y, 2)); // Distance to any of the other microphones

                double theoretical_diff = dist_i - dist_ref;               // The theoretical difference in distance
                double measured_diff = tdoa_s[i] * SPEED_OF_SOUND_M_PER_S; // The measured difference in distance

                current_error += std::pow(theoretical_diff - measured_diff, 2); // Comparing the two differences with Sum of Squared Errors (SSE)
            }

            if (current_error < min_error) // Using SSE to find the lowest sum, which will give the most likely (x,y) coordinate
            {
                min_error = current_error;
                x_m = x;
                y_m = y;
            }
        }
    }
}

// Computes the position using gauss newton least squares.
double tdoa::GaussNewton(const std::vector<MIC_POSITION> &mics, const std::vector<double> &tdoa_s, double &x_m, double &y_m)
{
    // Current guessed position from Grid Search
    double x = x_m;
    double y = y_m;

    // Position of mic 0
    double x0 = mics[0].x_m;
    double y0 = mics[0].y_m;

    int MAX_ITERATIONS = 80; // Maximum wanted iterations to ensure quick solution
    double TOLERANCE = 1e-4; // 0.1 mm

    for (int iter = 0; iter < MAX_ITERATIONS; iter++)
    {
        // Elements in 2x2 Matrix
        double Hxx = 0.0, Hxy = 0.0, Hyy = 0.0;

        // Elements in vector
        double gx = 0.0, gy = 0.0;

        double d0 = std::sqrt((x - x0) * (x - x0) + (y - y0) * (y - y0)); // Distance til referencemikrofon

        for (size_t i = 1; i < mics.size(); i++)
        {
            double xi = mics[i].x_m;
            double yi = mics[i].y_m;

            double di = std::sqrt((x - xi) * (x - xi) + (y - yi) * (y - yi)); // Distance til den enkelte mikrofon

            // Calculating error r (residual)
            double theoretical_diff = di - d0;
            double measured_diff = tdoa_s[i] * SPEED_OF_SOUND_M_PER_S;
            double r = theoretical_diff - measured_diff;

            // The slope of the given mic
            double Jx = (x - xi) / di - (x - x0) / d0;
            double Jy = (y - yi) / di - (y - y0) / d0;

            // Building J^T * J
            Hxx += Jx * Jx;
            Hxy += Jx * Jy;
            Hyy += Jy * Jy;

            // Building J^T * r
            gx += Jx * r;
            gy += Jy * r;
        }

        // Calculating determinant
        double det = (Hxx * Hyy) - (Hxy * Hxy);

        // If determinant is close to 0 it is unsolvable
        if (std::abs(det) < 1e-9)
            break;

        // Solve the step to take using the inverse matrix
        double delta_x = (Hyy * gx - Hxy * gy) / det;
        double delta_y = (Hxx * gy - Hxy * gx) / det;

        x -= delta_x;
        y -= delta_y;

        // Check if the step is so small that we're there
        if (std::sqrt(delta_x * delta_x + delta_y * delta_y) < TOLERANCE)
            break;
    }
    // Updating final result
    x_m = x;
    y_m = y;

    // Calculating RMS value
    double d0 = std::hypot(x - x0, y - y0);  // Distance from final position to reference mic 0
    double sse = 0.0;                        // Sum of squared errors, starts at 0
    for (size_t i = 1; i < mics.size(); i++) // Each mic except the reference
    {
        double di = std::hypot(x - mics[i].x_m, y - mics[i].y_m);  // Distance from final position to mic i
        double r = (di - d0) - tdoa_s[i] * SPEED_OF_SOUND_M_PER_S; // Theoretical distance difference minus measured one
        sse += r * r;                                              // Square it so + and - errors don't cancel, then add up
    }
    return std::sqrt(sse / (mics.size() - 1)); // Average error over the mics (RMS), in metres
}

// Calls both GridSearch and GaussNewton and returns the RMS value
double tdoa::SolvePosition(const std::vector<MIC_POSITION> &mics, const std::vector<double> &tdoa_s, double &x_m, double &y_m)
{
    tdoa::GridSearch(mics, tdoa_s, x_m, y_m); // Call grid search (initial guess)

    double rms = tdoa::GaussNewton(mics, tdoa_s, x_m, y_m); // Refine the grid search guess, keep the error

    return rms;  // Return rms value
}

// Finds the onset (first sound to arrive)
// Returns the sample index of the onset or frames.size() if no sound was found
size_t tdoa::FindOnset(const DetectedEvent &event, int channel)
{
    // De-interleave samples and remove DC-offset
    std::vector<double> samples;
    double sum = 0.0;
    for (const Frame &f : event.frames)
    {
        samples.push_back((double)f.ch[channel]);
        sum += f.ch[channel];
    }
    double mean = sum / samples.size();
    for (double &s : samples)
        s -= mean;

    // Noise level
    double noise = 0.0;
    double peak = 0.0;

    // Number of samples used for the noise measurement (fewer if the buffer is shorter)
    size_t noise_n = std::min<size_t>(NOISE_SAMPLES, samples.size());

    // RMS of the start of the buffer (pre-trigger silence): square, average, square root
    for (size_t n = 0; n < noise_n; n++){
        noise += samples[n] * samples[n];
    }
    noise = std::sqrt(noise / noise_n);

    // Peak: largest absolute sample in the buffer (the loudest point of the sound)
    for (double s : samples){
        peak = std::max(peak, std::abs(s));
    }

    // Onset: first sample clearly above the noise
    double threshold = std::max(ONSET_FRACTION * peak, NOISE_FACTOR * noise);
    size_t onset = 0;

    // Step forward until the first sample above the threshold (stops at the end if none is found)
    while (onset < samples.size() && std::abs(samples[onset]) <= threshold){
        onset++;
    }
    return onset;
}

TDOA_RESULT tdoa::ComputePosition(const std::vector<DetectedEvent> &events, const std::vector<MIC_POSITION> &mics)
{
    // Intialise lists and result
    TDOA_RESULT result = {false, 0.0, 0.0, 0LL, 0.0}; // Invalid until proven otherwise
    std::vector<MIC_POSITION> positions;              // Position of each microphone
    std::vector<double> arrival_s;                    // When the sound reached each mic (s, relative to events[0])

    // Unpack events (One from each pi, two microphones per pi)
    for (const auto &event : events)
    {
        for (int i = 0; i < 2; i++)
        {                                                                      // For each microphone
            const MIC_POSITION *p_mic = tdoa::FindMic(mics, event.node_id, i); // Find mic
            if (p_mic == nullptr)
                return result; // Unknown id: Abandon

            size_t onset = tdoa::FindOnset(event, i); // First arrival on this mic
            if (onset == event.frames.size())
                return result; // No sound found

            // Arrival time = buffer start (PTP) + onset position
            double buffer_start_s = (event.t_first_ns - events[0].t_first_ns) * 1e-9;
            positions.push_back(*p_mic);
            arrival_s.push_back(buffer_start_s + (double)onset / event.sample_rate);
        }
    }

    // Needs four mics: If not abandon
    if (positions.size() < 4){
        std::cerr << "Result invalid: only " << positions.size() << " mics\n";
        return result;
    }

    // Time difference of each mic relative to mic 0
    std::vector<double> tdoa_s;
    for (double t : arrival_s)
        tdoa_s.push_back(t - arrival_s[0]);

    // Call solveposition using vector
    double rms = tdoa::SolvePosition(positions, tdoa_s, result.x_m, result.y_m); // Solve, and get the error

    // Check RMS value
    if (rms < MAX_RESIDUAL_M) {
        result.valid = true;
    }
    else {
        result.valid = false;
        std::cerr << "Event rejected: residual RMS above limit, not plotted. RMS value: " << rms << "\n";
    }

    // Set RMS value in result struct
    result.rms = rms;

    // Update timestamp
    const DetectedEvent &event = events[0];
    result.time_stamp_ns = event.t_first_ns + (int64_t)((double)event.trigger_offset / event.sample_rate * 1e9); // frames -> s -> ns

    // Return result
    return result;
}
