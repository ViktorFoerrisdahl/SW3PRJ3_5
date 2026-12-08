#pragma once

#include "event_queue.h"

#include <netinet/in.h>
#include <string>
#include <stop_token>
#include <thread>

/**
 * @brief Convert a DetectedEvent to the message sent to the orchestrator.
 * @param ev Event to convert.
 * @return One JSON object followed by '\n', so the orchestrator can split the messages.
 */
std::string eventToJSONMessage(const DetectedEvent& ev);

/**
 * @class NodeTCP
 * @brief Sends DetectedEvents from the EventQueue to the orchestrator over TCP.
 * @details Runs in its own thread and reconnects when the connection is lost.
 */
class NodeTCP {
public:

	/**
	 * @brief Create the TCP client.
	 * @param serverIp IPv4 address of the orchestrator.
	 * @param serverPort TCP port of the orchestrator.
	 * @param queue Queue to send events from (not owned).
	 * @throw std::invalid_argument if serverIp is not a valid IPv4 address.
	 */
	NodeTCP(std::string serverIp, int serverPort, EventQueue& queue);

	/**
	 * @brief Start the sender thread and return immediately.
	 */
	void start();

private:

	/**
	 * @brief Connect to the orchestrator, retrying every second until connected or stopped.
	 * @param st Stop token from the jthread.
	 */
	void connectToOrchestrator(std::stop_token st);

	/**
	 * @brief Thread main loop: connect, send events from the queue and reconnect on connection loss.
	 * @param st Stop token from the jthread.
	 */
	void senderLoop(std::stop_token st);

	/**
	 * @brief Send one event as a JSON line. Sets running to false if sending fails.
	 * @param ev Event to send.
	 */
	void sendAsJSON(DetectedEvent& ev);

	/**
	 * @brief Socket to the orchestrator, -1 = not connected.
	 */
	int fd_ = -1;

	/**
	 * @brief Address of the orchestrator.
	 */
	sockaddr_in addr_;

	/**
	 * @brief Queue to send events from (not owned).
	 */
	EventQueue& queue_;

	/**
	 * @brief true while connected.
	 */
	bool running = false;

	/**
	 * @brief Sender thread.
	 */
	std::jthread thread_;
};
