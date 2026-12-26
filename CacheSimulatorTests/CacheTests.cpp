#include "catch_amalgamated.hpp"
#include "Cache.h"
#include "MainMemory.h"
#include <stdexcept>
#include <cstdint>

TEST_CASE("Cache reads back a written value", "[cache]")
{
    // Arrange: create memory and initialize the cache
    MainMemory ram;
    Cache cache;
    cache.Initialize(&ram);

    // Act: write a value and read it back
    cache.Write(0x20, 12345);
    uint32_t result = cache.Read(0x20);

    // Assert: verify the result is correct
    REQUIRE(result == 12345);
}

TEST_CASE("Cache hit statistics are accurate", "[statistics]")
{
    MainMemory ram;
    Cache cache;
    cache.Initialize(&ram);

    cache.ResetStatistics();

    // First read: miss, second read: hit
    cache.Read(0x20);
    cache.Read(0x20);

    CacheStatistics stats = cache.GetStatistics();

    REQUIRE(stats.cacheAccesses == 2);
    REQUIRE(stats.cacheHits == 1);
    REQUIRE(stats.GetHitRate() == 0.5f);
}

TEST_CASE("Cross-line reads are rejected", "[bounds]")
{
    MainMemory ram;
    Cache cache;
    cache.Initialize(&ram);

    // Bytes 62-65 span two different 64-byte lines.
    REQUIRE_THROWS_AS(cache.Read(62), std::out_of_range);

    // Bytes 60-63 stay inside one line.
    REQUIRE_NOTHROW(cache.Read(60));
}

TEST_CASE("Out-of-bounds memory accesses are rejected", "[bounds]")
{
    MainMemory ram;
    Cache cache;
    cache.Initialize(&ram);

    // This address is outside the 4 MiB memory.
    REQUIRE_THROWS_AS(cache.Read(0x400000), std::out_of_range);

    // This write extends beyond the end of memory.
    REQUIRE_THROWS_AS(cache.Write(0x3FFFFE, 123), std::out_of_range);

    // The last valid 4-byte access should succeed.
    REQUIRE_NOTHROW(cache.Read(0x3FFFFC));
}

TEST_CASE("Cross-line writes are rejected", "[bounds]")
{
    MainMemory ram;
    Cache cache;
    cache.Initialize(&ram);

    // Address 62 requires bytes 62-65.
    // Those bytes span two cache lines.
    REQUIRE_THROWS_AS(
        cache.Write(62, 12345),
        std::out_of_range
    );

    // Address 60 requires bytes 60-63.
    // All four bytes fit within one cache line.
    REQUIRE_NOTHROW(cache.Write(60, 12345));

    REQUIRE(cache.Read(60) == 12345);
}

TEST_CASE("Resetting statistics preserves cached data", "[statistics]")
{
    MainMemory ram;
    Cache cache;
    cache.Initialize(&ram);

    // First read: cache miss.
    cache.Read(0x20);

    // Second read: cache hit.
    cache.Read(0x20);

    CacheStatistics before = cache.GetStatistics();

    REQUIRE(before.cacheAccesses == 2);
    REQUIRE(before.cacheHits == 1);

    // Reset the statistics.
    cache.ResetStatistics();

    CacheStatistics after = cache.GetStatistics();

    REQUIRE(after.cacheAccesses == 0);
    REQUIRE(after.cacheHits == 0);

    // The cached block should still be present.
    cache.Read(0x20);

    CacheStatistics finalStats = cache.GetStatistics();

    REQUIRE(finalStats.cacheAccesses == 1);
    REQUIRE(finalStats.cacheHits == 1);
}

TEST_CASE("Write-through updates main memory", "[write]")
{
    MainMemory ram;
    Cache cache;
    cache.Initialize(&ram);

    const uint32_t expected = 0x12345678;

    // Write through the cache interface.
    cache.Write(0x20, expected);

    // Inspect the underlying RAM directly.
    uint32_t actual = 0;

    ram.Read(
        0x20,
        sizeof(actual),
        reinterpret_cast<uint8_t*>(&actual)
    );

    REQUIRE(actual == expected);
}

TEST_CASE("Conflicting blocks cause cache misses", "[eviction]")
{
    MainMemory ram;
    Cache cache;
    cache.Initialize(&ram);

    const uint32_t addresses[] = {
        0x0000,
        0x1000,
        0x2000,
        0x3000,
        0x4000
    };

    // Access five blocks that map to the same set.
    for (uint32_t address : addresses)
    {
        cache.Read(address);
    }

    // Reset only the statistics.
    cache.ResetStatistics();

    // Access those same five blocks again.
    for (uint32_t address : addresses)
    {
        cache.Read(address);
    }

    CacheStatistics stats = cache.GetStatistics();

    REQUIRE(stats.cacheAccesses == 5);

    // At least one miss must occur because the set
    // can hold only four distinct blocks.
    REQUIRE(stats.cacheHits < 5);
}
