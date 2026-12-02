#pragma once

#include <cstdint>
#include <vector>

#include <json_dto/pub.hpp>

#include "frame.h" // Frame (fra common/frame.h)

/**
 * @struct FramesJsonRW
 * @brief json_dto read/write helper for std::vector<Frame>.
 * @details Frames are stored as one flat JSON array with interleaved channels
 * [ch0, ch1, ch0, ch1, ...], same order as in the ALSA buffer.
 */
struct FramesJsonRW
{
	/**
	 * @brief Write frames as a flat interleaved JSON array.
	 * @param frames Frames to write.
	 * @param to Destination JSON value.
	 * @param allocator RapidJSON allocator.
	 */
	void write(const std::vector<Frame> &frames, rapidjson::Value &to,
			   rapidjson::MemoryPoolAllocator<> &allocator) const
	{
		to.SetArray();
		to.Reserve(static_cast<rapidjson::SizeType>(frames.size() * 2), allocator);
		for (const Frame &f : frames)
		{
			to.PushBack(f.ch[0], allocator);
			to.PushBack(f.ch[1], allocator);
		}
	}

	/**
	 * @brief Read frames from a flat interleaved JSON array.
	 * @param frames Output frames, cleared before reading.
	 * @param from Source JSON value.
	 * @throw json_dto::ex_t if from is not an array with an even number of samples.
	 */
	void read(std::vector<Frame> &frames, const rapidjson::Value &from) const
	{
		if (!from.IsArray() || from.Size() % 2 != 0)
		{
			throw json_dto::ex_t{"frames: forventede et array med et lige antal samples"};
		}
		frames.clear();
		frames.reserve(from.Size() / 2);
		for (rapidjson::SizeType i = 0; i < from.Size(); i += 2)
		{
			frames.push_back(Frame{{from[i].GetInt(), from[i + 1].GetInt()}});
		}
	}
};

/**
 * @struct DetectedEvent
 * @brief One detected event, the output of the event detection on a node.
 * @details Sent as one JSON line from NodeTCP to OrchestratorTCP.
 */
struct DetectedEvent
{
	/**
	 * @brief ID of the microphone node that detected the event.
	 */
	uint16_t node_id = 0;

	/**
	 * @brief Sequence number of the event on this node.
	 */
	uint32_t event_seq = 0;

	/**
	 * @brief Sample rate in Hz, e.g. 48000.
	 */
	uint32_t sample_rate = 0;

	/**
	 * @brief PTP-synchronised timestamp of the first frame in ns.
	 */
	int64_t t_first_ns = 0;

	/**
	 * @brief Position of the trigger point in the excerpt (frame index).
	 */
	uint32_t trigger_offset = 0;

	/**
	 * @brief Raw S32_LE samples, channels interleaved in each frame.
	 */
	std::vector<Frame> frames;

	/**
	 * @brief Define the JSON format for json_dto (used for both reading and writing).
	 * @param io json_dto reader or writer.
	 */
	template <typename Json_Io>
	void json_io(Json_Io &io)
	{
		io & json_dto::mandatory("node_id", node_id)
		   & json_dto::mandatory("event_seq", event_seq)
		   & json_dto::mandatory("sample_rate", sample_rate)
		   & json_dto::mandatory("t_first_ns", t_first_ns)
		   & json_dto::mandatory("trigger_offset", trigger_offset)
		   & json_dto::mandatory(FramesJsonRW{}, "frames", frames);
	}
};
