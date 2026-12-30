#pragma once
#include <cstdint>
#include <vector>

class RandomReplacement {
public:
	void SetWays(uint8_t numOfWays);
	uint8_t GetVictim() const;

private:
	uint8_t ways = 0; // number of ways in the cache

};

class LRUReplacement
{
public:
    void SetWays(uint8_t numOfWays);

    // Record that a particular way was accessed.
    void RecordAccess(uint8_t way);

    // Return the least recently used way.
    uint8_t GetVictim() const;

private:
    uint8_t ways = 0;

    // Tracks when each way was last accessed.
    std::vector<uint64_t> lastUsed;

    // Increases whenever a way is accessed.
    uint64_t accessCounter = 0;
};
