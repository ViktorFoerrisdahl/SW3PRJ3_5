#include "plot.h"
#include "microphones.h"
#include <iostream>
#include <unistd.h>
#include <vector>

plot::plot() : EventID_(0)
{
}

void plot::startPyPlot(int AmountOfMics, std::vector<MIC_POSITION> vectorMic)
{
    std::string command = "python3 plot.py " + std::to_string(AmountOfMics) + " ";
    for (auto m : vectorMic)
    {
        command.append(std::to_string(m.x_m));
        command.append(" ");
        command.append(std::to_string(m.y_m));
        command.append(" ");
    }

    {
        std::lock_guard<std::mutex> lock(python_lock_);

        FILE *plot = popen(command.c_str(), "w");
        if (plot == nullptr)
        {
            perror("popen in plot contructor");
            return;
        }
        plot_ = plot;
    }
}

void plot::plotNewEventAndDelete(int ID, double x, double y, int waittime, double rms)
{
    std::string event;
    event.append("NEW");
    event.append(" ");
    event.append(std::to_string(x));
    event.append(" ");
    event.append(std::to_string(y));
    event.append(" ");
    event.append(std::to_string(ID));
    event.append(" ");
    event.append(std::to_string(rms));
    event.append("\n");

    {
        std::lock_guard<std::mutex> lock(python_lock_);
        if (plot_ == nullptr)
        {
            perror("plot_ == nulptr when sending");
            return;
        }
        fputs(event.c_str(), plot_);
        fflush(plot_);
    }

    sleep(waittime);

    std::string DEL;

    DEL.append("DEL");
    DEL.append("\n");

    {
        std::lock_guard<std::mutex> lock(python_lock_);
        if (plot_ == nullptr) // plot was stopped while waiting
            return;
        fputs(DEL.c_str(), plot_);
        fflush(plot_);
    }
}

void plot::stopPyPlot()
{
    std::string STOP;

    STOP.append("STOP");
    STOP.append("\n");

    FILE *pipe = nullptr;
    {
        std::lock_guard<std::mutex> lock(python_lock_);
        if (plot_ == nullptr) // never started or already stopped
            return;
        fputs(STOP.c_str(), plot_);
        fflush(plot_);
        pipe = plot_;
        plot_ = nullptr; // later writers see nullptr and skip
    }
    pclose(pipe); // waits for plot.py to exit, so it is done outside the lock
}

void plot::EnterNewMics(microphones &mics)
{
    std::string NEWMICS;
    NEWMICS.append("MICS");
    NEWMICS.append(" ");
    NEWMICS.append(std::to_string(mics.snapshot().size()));
    NEWMICS.append(" ");

    for (auto m : mics.snapshot())
    {
        NEWMICS.append(std::to_string(m.x_m));
        NEWMICS.append(" ");
        NEWMICS.append(std::to_string(m.y_m));
        NEWMICS.append(" ");
    }

    NEWMICS.append("\n");

    {
        std::lock_guard<std::mutex> lock(python_lock_);
        if (plot_ == nullptr) // plot is not running
            return;
        fputs(NEWMICS.c_str(), plot_);
        fflush(plot_);
    }
}
