#pragma once

#include "ptp_service.h"
#include "tdoa.h"

#include <array>
#include <chrono>

/**
 * @struct PTP_NODE_STATUS
 * @brief Latest PTP status of one node.
 */
struct PTP_NODE_STATUS
{
    /**
     * @brief ID of the node.
     */
    std::uint16_t node_id;

    /**
     * @brief Total PTP offset budget in ns.
     */
    std::int64_t offset_budget_ns;

    /**
     * @brief true when the node's clock is synchronized.
     */
    bool synchronized;

    /**
     * @brief Local time when the status was received.
     */
    std::chrono::steady_clock::time_point received_at;

    /**
     * @brief false after the connection to the node is lost.
     */
    bool connected;
};

/**
 * @brief Compute the position only if every contributing node has a fresh, usable PTP status.
 * @param events Two events from the same sound event, one per configured node.
 * @param mics Microphone positions passed to the TDOA solver.
 * @param status Latest status per configured node (max 2 s old). Set received_at
 *               locally on receipt, and clear connected on connection loss.
 * @return Invalid result if a clock status or the event pair is unusable, otherwise the TDOA result.
 */
TDOA_RESULT Ptp_ComputePosition(const std::vector<DetectedEvent> &events,
                                const std::vector<MIC_POSITION> &mics,
                                const std::array<PTP_NODE_STATUS, 2> &status);
