#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

#include <netinet/in.h>

#include "detected_event.h"	  // DetectedEvent (fra common/detected_event.h)
#include "event_pair_queue.h" // EventPairQueue, EventPair

/**
 * @class OrchestratorTCP
 * @brief Receives DetectedEvents from the two nodes over TCP and pairs them.
 *
 * Each event is one JSON line. Events from the two nodes that belong to the same
 * clap are pushed to the EventPairQueue for TDOA. All network code runs in one
 * thread that uses poll() on the listening socket and both node sockets, so a
 * node that loses its connection can always reconnect.
 */
class OrchestratorTCP
{
public:
	/**
	 * @brief Create the listening socket.
	 * @param port TCP port to listen on.
	 * @param queue Queue that receives event pairs (not owned).
	 * @throw std::runtime_error if the socket cannot be created, bound or set to listen.
	 */
	OrchestratorTCP(int port, EventPairQueue &queue);
	/** @brief Stop the TCP thread and close the listening socket. */
	~OrchestratorTCP();

	OrchestratorTCP(const OrchestratorTCP &) = delete;
	OrchestratorTCP &operator=(const OrchestratorTCP &) = delete;

	/** @brief Start the TCP thread and return immediately. Does nothing if it is already running. */
	void start();

	/** @brief Request the TCP thread to stop and wait until it has finished. */
	void stop();

private:
	static constexpr int MAX_NODES = 2; ///< Max number of connected nodes.
	static constexpr int POLL_TIMEOUT_MS = 100;						  ///< How often stop and old events are checked.
	static constexpr std::size_t MAX_BUFFER_SIZE = 1'000'000;		  ///< Max bytes from one node without '\n'.
	static constexpr int64_t PAIR_WINDOW_NS = 20'000'000;			  ///< Max |dt| between the events of a pair (20 ms).
	static constexpr std::chrono::milliseconds PENDING_TIMEOUT{1000}; ///< How long an event waits for its partner.

	/** @brief One connection from a node. */
	struct Connection
	{
		int fd = -1;		///< Socket, -1 = slot is free.
		int nodeId = -1;	///< node_id from the first event, -1 = not known yet.
		std::string buffer; ///< Received bytes that are not a complete line yet.
	};

	/** @brief An event waiting for its partner from the other node. */
	struct Pending
	{
		DetectedEvent ev; ///< The waiting event.
		int64_t clapTimeNs;							   ///< Node PTP time of the trigger point in ns.
		std::chrono::steady_clock::time_point arrived; ///< Orchestrator time when the event was received.
	};

	/**
	 * @brief Thread main loop: poll the sockets, read events and discard old pending events until stop.
	 * @param st Stop token from the jthread.
	 */
	void run(std::stop_token st);

	/** @brief Accept a new node connection, or reject it if all slots are taken. */
	void acceptConnection();

	/**
	 * @brief Enable TCP keep-alive, so a node that disappears without closing the
	 * connection (e.g. power loss) is detected after about 5 s.
	 * @param fd Socket to configure.
	 */
	void enableKeepAlive(int fd);

	/**
	 * @brief Close a node connection and free its slot.
	 * @param conn Connection to close.
	 */
	void closeConnection(Connection &conn);

	/**
	 * @brief Name of a connection for log output, e.g. "Node 2 (plads 1)".
	 * @param conn Connection to name.
	 * @return The label.
	 */
	std::string nodeLabel(const Connection &conn) const;

	/**
	 * @brief Read available data from a connection and handle all complete lines.
	 * @param conn Connection to read from.
	 * @return false if the connection must be closed.
	 */
	bool readFromConnection(Connection &conn);

	/**
	 * @brief Handle one JSON line: parse, validate, register the node_id and pair the event.
	 * @param conn Connection the line came from.
	 * @param line One JSON line without '\n'.
	 */
	void handleLine(Connection &conn, const std::string &line);

	/**
	 * @brief Parse a JSON line to a DetectedEvent.
	 * @param jsonLine JSON line to parse.
	 * @return The event, or std::nullopt if the JSON does not match the struct.
	 */
	std::optional<DetectedEvent> jsonToStruct(const std::string &jsonLine);

	/**
	 * @brief Check that an event can be used for pairing.
	 * @param ev Event to check.
	 * @return true if sample_rate > 0, frames is not empty and trigger_offset is inside frames.
	 */
	bool isValid(const DetectedEvent &ev);

	/**
	 * @brief Pair an event with the closest pending event from the other node.
	 *
	 * If one is within PAIR_WINDOW_NS, the pair is pushed to the queue.
	 * Otherwise the event is stored as pending.
	 * @param ev Received event (moved).
	 */
	void pairOrStore(DetectedEvent &&ev);

	/**
	 * @brief Discard pending events that have waited longer than PENDING_TIMEOUT
	 * (e.g. because only one node heard the clap).
	 */
	void discardOldPending();

	/**
	 * @brief Node PTP time of the trigger point: t_first_ns + trigger_offset frames.
	 * @param ev Event to compute the time for.
	 * @return Time in ns.
	 */
	static int64_t clapTimeNs(const DetectedEvent &ev);

	int listenFd_ = -1; ///< Listening socket.
	sockaddr_in addr_{}; ///< Listening address.
	EventPairQueue &queue_; ///< Queue for event pairs (not owned).
	Connection connections_[MAX_NODES]; ///< Connection slots, one per node.
	std::vector<Pending> pending_; ///< Events waiting for a partner.
	std::jthread thread_; ///< TCP thread. Must be last, so the thread stops before the other members are destroyed.
};
