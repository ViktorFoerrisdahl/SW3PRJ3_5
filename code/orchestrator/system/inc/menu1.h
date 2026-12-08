#ifndef MENU1_H
#define MENU1_H

/**
 * @class menu
 * @brief Prints the TUI texts: title, start-up messages and user menu.
 */
class menu
{
private:

public:
    /**
     * @brief Creates the menu.
     */
    menu();

    /**
     * @brief Prints the ATLAS title as animated ASCII art.
     */
    void showTitle();

    /**
     * @brief Prints a progress bar while ATLAS starts.
     */
    void showStartingSequence();

    /**
     * @brief Prints the welcome text shown before the first set-up.
     */
    void showMenu();

    /**
     * @brief Prints the user options: 0 = shut down, 1 = update mic positions.
     */
    void showUserOptions();
};


#endif
