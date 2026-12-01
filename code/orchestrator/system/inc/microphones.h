#ifndef MICROPHONES_H
#define MICROPHONES_H

#include <cstdint>
#include <mutex>
#include <utility>
#include <vector>

/**
 * @struct MIC_POSITION
 * @brief Position of one microphone and the node channel it is connected to.
 */
struct MIC_POSITION
{
    /**
     * @brief x position in metres.
     */
    double x_m;

    /**
     * @brief y position in metres.
     */
    double y_m;

    /**
     * @brief Microphone node the mic is connected to.
     */
    uint16_t node_id;

    /**
     * @brief Channel on that node (0 or 1).
     */
    uint16_t channel;
};

/**
 * @class microphones
 * @brief Thread-safe list of the microphone positions, written by the TUI thread and read by the TDOA thread.
 */
class microphones
{
  private:
    /**
     * @brief The microphone positions.
     */
    std::vector<MIC_POSITION> Microphones_;

    /**
     * @brief Protects Microphones_.
     */
    mutable std::mutex dataLock_;

  public:
    /**
     * @brief Replaces all microphone positions.
     * @param newMics New positions.
     */
    void replace(std::vector<MIC_POSITION> newMics);

    /**
     * @brief Copies the current positions.
     * @return Copy of the list, safe to use without the lock.
     */
    std::vector<MIC_POSITION> snapshot() const;

    /**
     * @brief Reads the number of mics and their positions (m) from the terminal. Negative positions are rejected.
     * @note Mics 0-1 are mapped to node 0 and mics 2-3 to node 1 (channel 0, then 1).
     */
    void inputMics();
};

#endif
