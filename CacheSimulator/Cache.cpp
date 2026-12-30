#include "Cache.h"
#include <string>
#include <iostream>
#include <format>
#include <cstdint>
#include <stdexcept>
#include <cstring>

namespace
{
    void ValidateCacheAccess(uint32_t address)
    {
        constexpr uint32_t accessSize = sizeof(uint32_t);

        // Verify the entire access fits in main memory.
        if (address > MAIN_MEMORY_SIZE - accessSize)
        {
            throw std::out_of_range(
                "Memory access exceeds main memory bounds"
            );
        }

        // Verify the access stays within one cache line.
        uint32_t byteOffset = address % CACHE_LINE_SIZE;

        if (byteOffset > CACHE_LINE_SIZE - accessSize)
        {
            throw std::out_of_range(
                "Memory access crosses a cache line boundary"
            );
        }
    }
}


CacheSet::CacheSet(){
	// set the number of cache ways in the replacement algorithm
	replacement.SetWays(CACHE_WAYS);
    lruReplacement.SetWays(CACHE_WAYS);
}

void CacheSet::SetPolicy(ReplacementPolicy policy)
{
    activePolicy = policy;
}

CacheSet::~CacheSet() {

}

CacheLine* CacheSet::Find(uint32_t tag) {
    // find the cache line based on the given tag
    for (uint8_t way = 0; way < CACHE_WAYS; way++)
    {
        if (lines[way].valid && lines[way].tag == tag)
        {
            if (activePolicy == ReplacementPolicy::LRU)
            {
                lruReplacement.RecordAccess(way);
            }

            return &lines[way];
        }
    }

    // cache line wasn't found
	return nullptr;
}

CacheLine* CacheSet::Replace(uint32_t tag, uint8_t* sourceData)
{
    uint8_t victim = 0;
    bool foundEmpty = false;

    // First, look for an unused cache way.
    for (uint8_t way = 0; way < CACHE_WAYS; way++)
    {
        if (!lines[way].valid)
        {
            victim = way;
            foundEmpty = true;
            break;
        }
    }

    if (!foundEmpty)
    {
        if (activePolicy == ReplacementPolicy::LRU)
        {
            victim = lruReplacement.GetVictim();
        }
        else
        {
            victim = replacement.GetVictim();
        }
    }

    // Populate the selected cache line.
    lines[victim].valid = true;
    lines[victim].tag = tag;

    std::memcpy(
        lines[victim].data.data(),
        sourceData,
        CACHE_LINE_SIZE
    );

    if (activePolicy == ReplacementPolicy::LRU)
    {
        lruReplacement.RecordAccess(victim);
    }

    return &lines[victim];
}

void Cache::Initialize(MainMemory* memory, ReplacementPolicy policy)
{
    mainMemory = memory;

    // Apply the selected policy to every cache set.
    for (CacheSet& set : sets)
    {
        set.SetPolicy(policy);
    }
}


uint32_t Cache::Read(uint32_t address) {

    if (mainMemory == nullptr)
    {
        throw std::runtime_error("Cache is not initialized");
    }

    ValidateCacheAccess(address);

    AddressParts addressParts(address);

    // Find the requested cache line
    CacheLine* line = sets[addressParts.setIndex].Find(addressParts.tag);

    // Update cache statistics (cache accesses)
    statistics.cacheAccesses += 1;

    if (line) // Cache hit
    {
        std::string message = std::format(
            "Reading from cache (address: 0x{:x}, set: {}, tag: {})",
            address, addressParts.setIndex, addressParts.tag);

        std::cout << message << std::endl;

        // Update cache statistics (cache hits)
        statistics.cacheHits += 1;


        uint32_t value = 0;

        std::memcpy(
            &value,
            &line->data[addressParts.byteOffset],
            sizeof(uint32_t)
        );

        return value;

    }
    else // Cache miss
    {
        // Find the beginning of the cache line
        uint32_t lineStart = address & ~(CACHE_LINE_SIZE - 1);

        // Allocate data buffer
        std::array<uint8_t, CACHE_LINE_SIZE> buffer;

        // Read the requested data from main memory
        mainMemory->Read(lineStart, CACHE_LINE_SIZE, buffer.data());

        // Replace the cache line in the set
        CacheLine* newLine = sets[addressParts.setIndex].Replace(addressParts.tag, buffer.data());

        uint32_t value = 0;

        std::memcpy(
            &value,
            &newLine->data[addressParts.byteOffset],
            sizeof(uint32_t)
        );

        return value;

    }

    return 0;
}

void Cache::Write(uint32_t address, uint32_t data) {

    if (mainMemory == nullptr)
    {
        throw std::runtime_error("Cache is not initialized");
    }

    ValidateCacheAccess(address);

    AddressParts addressParts(address);

    // Find the requested line in the cache
    CacheLine* line = sets[addressParts.setIndex].Find(addressParts.tag);

    // Update cache statistics (cache accesses)
    statistics.cacheAccesses += 1;

    if (line) // Cache hit
    {
        std::string message = std::format(
            "Writing to cache (address: 0x{:x}, set: {}, tag: {})",
            address, addressParts.setIndex, addressParts.tag);

        std::cout << message << std::endl;

        // Update cache statistics (cache hits)
        statistics.cacheHits += 1;

        std::memcpy(
            &line->data[addressParts.byteOffset],
            &data,
            sizeof(uint32_t)
        );

    }

    // Write-through cache (immediately write modified data to main memory)
    mainMemory->Write(address, sizeof(uint32_t), reinterpret_cast<uint8_t*>(&data));
}

CacheStatistics Cache::GetStatistics() const {
    return statistics;
}

void Cache::ResetStatistics() {
    // Reset all cache statistics
    statistics.cacheAccesses = 0;
    statistics.cacheHits = 0;
}