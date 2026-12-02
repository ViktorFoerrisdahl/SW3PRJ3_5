#ifndef PLOT_H
#define PLOT_H

#include <vector>
#include <stdio.h>
#include <mutex>
#include "microphones.h"

/**
 * @class plot
 * @brief Controls plot.py through a pipe, which shows mics and events in a web plot.
 */
class plot
{
private:
    /**
     * @brief Event counter, starts at 0.
     */
    int EventID_;

    /**
     * @brief Pipe to plot.py's stdin.
     */
    FILE* plot_ = nullptr;

    /**
     * @brief Protects writes to the pipe.
     */
    std::mutex python_lock_;
public:
    /**
     * @brief Creates the plot. plot.py is not started until startPyPlot().
     */
    plot();

    /**
     * @brief Starts plot.py with the given microphone positions.
     * @param AmountOfMics Number of microphones.
     * @param vectorMic Microphone positions in metres.
     */
    void startPyPlot(int AmountOfMics, std::vector<MIC_POSITION> vectorMic);

    /**
     * @brief Shows an event, waits, and then removes it again. Blocks for @p waittime.
     * @param ID Event ID shown next to the point.
     * @param x x position in metres.
     * @param y y position in metres.
     * @param waittime Seconds the event is shown.
     * @param RMS Residual RMS of the position estimate in metres.
     */
    void plotNewEventAndDelete(int ID, double x, double y, int waittime, double RMS);

    /**
     * @brief Tells plot.py to stop its web server.
     */
    void stopPyPlot();

    /**
     * @brief Sends the current microphone positions to plot.py.
     * @param m Microphones to send. Read them first with microphones::inputMics().
     */
    void EnterNewMics(microphones &m);
};


#endif
