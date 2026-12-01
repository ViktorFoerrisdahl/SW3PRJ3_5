#ifndef TUI_THREAD_H
#define TUI_THREAD_H

/**
 * @brief Runs the TUI: reads mic positions, starts plot, TCP and TDOA, and handles the user menu.
 * @note Returns when the user chooses to shut down ATLAS.
 */
void init_TUI();

#endif
