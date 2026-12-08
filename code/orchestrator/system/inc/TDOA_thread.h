#pragma once
#include <stop_token>
#include "event_pair_queue.h"   // EventPairQueue, EventPair (from TCP)
#include "microphones.h"
#include "plot.h"

/**
 * @brief Thread function: wait for an event pair from TCP, compute the position, log it and start a plot thread.
 * @param st Stop token. The function returns when stop is requested.
 * @param queue Queue with event pairs from OrchestratorTCP (not owned).
 * @param mics Microphone positions (not owned).
 * @param p Plot used to show valid results (not owned).
 */
void TdoaThread(std::stop_token st, EventPairQueue& queue, microphones& mics, plot& p);
