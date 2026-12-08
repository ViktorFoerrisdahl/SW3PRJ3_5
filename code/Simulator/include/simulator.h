// Simulator/include/simulator.h
#pragma once
#include "node_event.h"

/** @brief Position in metres. */
struct POSITION_M { double x; double y; double z; };

/** @brief Simulated microphone: ID and position. */
struct SIM_MIC  { std::string id; POSITION_M position; };

/** @brief Simulated microphone node with its microphones. */
struct SIM_NODE
{
  std::string id; ///< Node ID.
  std::vector<SIM_MIC> mics; ///< Microphones on the node.
  double clock_offset_s;   ///< Simulated sync error in s, 0 = perfect sync.
};

/** @brief Settings for one simulation run. */
struct SIM_CONFIG
{
  std::vector<SIM_NODE> nodes; ///< Simulated nodes.
  POSITION_M source_position; ///< Position of the sound source (the clap).
  double clap_time_s; ///< Time of the clap in s.
  double pre_trigger_s; ///< Time in s before the first arrival where the excerpt starts.
  double window_s; ///< Excerpt length in s.
  uint32_t sample_rate_hz; ///< Sample rate in Hz.
  double noise_rms;        ///< Noise RMS relative to full scale, 0 = no noise.
  double speed_of_sound_mps; ///< Speed of sound in m/s.
  uint32_t seed;           ///< Same seed gives the same noise every run.
};

/**
 * @brief Default configuration: 3x3 m field with 2 nodes and 2 mics each in the corners.
 * @return The default configuration.
 */
SIM_CONFIG Simulator_DefaultConfig();

/**
 * @brief Generate one NODE_EVENT per node, as the real nodes would send them.
 * @param config Simulation settings.
 * @return One event per node.
 */
std::vector<NODE_EVENT> Simulator_GenerateEvents(const SIM_CONFIG &config);
