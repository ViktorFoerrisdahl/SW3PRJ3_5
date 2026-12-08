#pragma once

#include <cstdint>

/**
 * @brief Max allowed PTP offset budget in ns (200 us).
 */
inline constexpr std::int64_t PTP_MAX_OFFSET_NS = 200000;

/**
 * @enum PtpRole
 * @brief PTP role of the node.
 */
enum class PtpRole
{
    /**
     * @brief Sets the clock of the other node.
     */
    Grandmaster,

    /**
     * @brief Follows the grandmaster's clock.
     */
    Slave
};

/**
 * @class PtpService
 * @brief Controls the local ptp4l and phc2sys systemd services.
 */
class PtpService
{
public:
    /**
     * @brief Create the service controller.
     * @param role PTP role of this node.
     */
    PtpService(PtpRole role);

    /**
     * @brief Start the ptp4l and phc2sys services for the role.
     * @return true if systemctl succeeded.
     */
    bool start();
    /**
     * @brief Stop the ptp4l and phc2sys services for the role.
     * @return true if systemctl succeeded.
     */
    bool stop();

    /**
     * @brief Read the current PTP offset budget from the service logs.
     * @param offset_ns Set to the offset budget in ns on success.
     * @return true if the services are running, synchronized and within PTP_MAX_OFFSET_NS.
     */
    bool readOffsetBudgetNs(std::int64_t &offset_ns) const;

private:
    /**
     * @brief PTP role of this node.
     */
    PtpRole role_;
};
