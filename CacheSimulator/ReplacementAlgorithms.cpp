#include "ReplacementAlgorithms.h"
#include <cstdlib>
#include <algorithm>
#include <stdexcept>

void RandomReplacement::SetWays(uint8_t numOfWays) {
	// set the number of cache ways
	ways = numOfWays;
}

uint8_t RandomReplacement::GetVictim() const {
	// choose a random victim
	return rand() % ways;
}

void LRUReplacement::SetWays(uint8_t numOfWays)
{
    if (numOfWays == 0)
    {
        throw std::invalid_argument(
            "Number of cache ways must be greater than zero"
        );
    }

    ways = numOfWays;
    lastUsed.assign(ways, 0);
    accessCounter = 0;
}

void LRUReplacement::RecordAccess(uint8_t way)
{
    if (way >= ways)
    {
        throw std::out_of_range("Invalid cache way");
    }

    // Update the logical clock.
    accessCounter++;

    // Remember when this way was last accessed.
    lastUsed[way] = accessCounter;
}

uint8_t LRUReplacement::GetVictim() const
{
    if (ways == 0)
    {
        throw std::runtime_error(
            "LRU replacement has not been initialized"
        );
    }

    // Find the way with the smallest timestamp.
    auto oldest = std::min_element(
        lastUsed.begin(),
        lastUsed.end()
    );

    return static_cast<uint8_t>(
        std::distance(lastUsed.begin(), oldest)
        );
}
