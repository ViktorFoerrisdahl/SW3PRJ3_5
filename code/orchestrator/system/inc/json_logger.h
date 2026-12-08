#pragma once

#include <string>
#include "tdoa.h"

/**
 * @brief Append one TDOA result as a JSON line to code/orchestrator/system/logs/events.jsonl.
 * @param result Localization result with coordinates in metres. The logs folder must exist.
 * @return true if writing and closing the file succeed, false on file error.
 */
bool JsonLogger_AppendEvent(
    const TDOA_RESULT& result);
