#pragma once

#include "menu1.h"
#include "microphones.h"
#include "plot.h"

/**
 * @class TUI
 * @brief Text user interface of the orchestrator: reads user input from the terminal.
 * @details Holds references to the shared microphone list and the plot, and owns the menu texts.
 */
class TUI
{
public:
    /**
     * @brief Create the TUI and run the first set-up in the terminal.
     * @details Shows the title and the welcome text, reads the microphone positions with inputMics()
     * and shows the start-up progress bar. Blocks until the user has entered valid positions,
     * so the microphone list is filled when the constructor returns.
     * @param mics Microphone positions that inputMics() writes to (not owned).
     * @param p Plot that shows the microphones and events (not owned).
     */
    TUI(microphones &mics, plot &p);

    /**
     * @brief Reads the number of mics and their positions (m) from the terminal and stores them in the microphone list.
     * @details Negative positions are rejected. Asks again if the mics do not span at least 1 x 1 m.
     * @note Mics 0-1 are mapped to node 0 and mics 2-3 to node 1 (channel 0, then 1).
     */
    void inputMics();

    /**
     * @brief Runs the user menu until the user chooses to shut down ATLAS. Acts as TUI thread.
     * @details Option 0 returns, option 1 reads new mic positions and sends them to the plot.
     */
    void run();

private:
    /**
     * @brief Microphone positions written by inputMics() (not owned).
     */
    microphones &mics_;

    /**
     * @brief Plot that shows the microphones and events (not owned).
     */
    plot &plot_;

    /**
     * @brief Prints the TUI texts.
     */
    menu menu_;
};
