#pragma once
#include "MainMemory.h"
#include "ReplacementAlgorithms.h"
#include <array>

const uint8_t MEMORY_ADDRESS_SIZE = 32; // 32 bit memory addresses
const uint8_t CACHE_LINE_SIZE = 64;		// 64 byte cache lines
const uint8_t CACHE_SETS = 64;			// cache with 64 sets
const uint8_t CACHE_WAYS = 4;			// 4 way set associative cache

const uint8_t CACHE_LINE_BYTE_OFFSET_SIZE = 6;
const uint8_t CACHE_LINE_SET_INDEX_SIZE = 6;
const uint8_t CACHE_LINE_TAG_SIZE = 20;

struct CacheLine {
	uint32_t tag = 0;
	std::array<uint8_t, CACHE_LINE_SIZE> data{};
	bool valid = false;
};

struct AddressParts {
	uint32_t tag;
	uint8_t setIndex;
	uint8_t byteOffset;

	AddressParts(uint32_t address)
	{
		byteOffset = address & (CACHE_LINE_SIZE - 1);
		setIndex = (address >> CACHE_LINE_BYTE_OFFSET_SIZE) & ((1 << CACHE_LINE_SET_INDEX_SIZE) - 1);
		tag = address >> (CACHE_LINE_BYTE_OFFSET_SIZE + CACHE_LINE_SET_INDEX_SIZE);
	}
};



struct CacheStatistics
{
	uint32_t cacheAccesses = 0;
	uint32_t cacheHits = 0;

	float GetHitRate() const
	{
		if (cacheAccesses == 0)
			return 0.0f;

		return static_cast<float>(cacheHits) / cacheAccesses;
	}
};

enum class ReplacementPolicy
{
	Random,
	LRU
};

class CacheSet {
public:
	CacheSet();
	~CacheSet();

	void SetPolicy(ReplacementPolicy policy);

	CacheLine* Find(uint32_t tag);
	CacheLine* Replace(uint32_t tag, uint8_t* sourceData);


private:
	std::array<CacheLine, CACHE_WAYS> lines; // array of cache lines
	RandomReplacement replacement;			 // random replacement algorithm
	LRUReplacement lruReplacement;
	ReplacementPolicy activePolicy = ReplacementPolicy::LRU;
};

class Cache {
public:

	void Initialize(
		MainMemory* memory,
		ReplacementPolicy policy = ReplacementPolicy::LRU
	);

	uint32_t Read(uint32_t address);
	void Write(uint32_t address, uint32_t data);

	CacheStatistics GetStatistics() const;
	void ResetStatistics();

private:
	std::array<CacheSet, CACHE_SETS> sets;  // array of cache sets
	MainMemory* mainMemory = nullptr;                 // link to main memory
	CacheStatistics statistics;
};
