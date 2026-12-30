#include "Processor.h"
#include <iostream>
#include <format>
#include <string>
#include <vector>
#include <cstdint>
#include <random>
#include <cstdlib>

MemorySystem::MemorySystem()
{
    cache.Initialize(&mainMemory);
}

MemorySystem::~MemorySystem()
{
}

uint32_t MemorySystem::Read(uint32_t address)
{
    return cache.Read(address);
}

void MemorySystem::Write(uint32_t address, uint32_t data)
{
    return cache.Write(address, data);
}

void MemorySystem::PrintMainMemory()
{
    mainMemory.Print();
}

CacheStatistics MemorySystem::GetCacheStatistics() const {
    return cache.GetStatistics();
}

void MemorySystem::ResetCacheStatistics() {
    cache.ResetStatistics();
}

void ComparePolicies(const std::string& workloadName, const std::vector<uint32_t>& addresses)
{
    // Both policies use the same underlying RAM.
    MainMemory ram;

    // Random replacement
    std::srand(42);

    Cache randomCache;
    randomCache.Initialize(&ram, ReplacementPolicy::Random);

    for (uint32_t address : addresses)
    {
        randomCache.Read(address);
    }

    CacheStatistics randomStats = randomCache.GetStatistics();

    // LRU replacement
    Cache lruCache;
    lruCache.Initialize(&ram, ReplacementPolicy::LRU);

    for (uint32_t address : addresses)
    {
        lruCache.Read(address);
    }

    CacheStatistics lruStats = lruCache.GetStatistics();

    // Display results
    std::cout << "\n===== " << workloadName << " =====\n";

    std::cout << "Total accesses: "
        << addresses.size() << '\n';

    std::cout << "Random hit rate: "
        << randomStats.GetHitRate() * 100 << "%\n";

    std::cout << "LRU hit rate: "
        << lruStats.GetHitRate() * 100 << "%\n";
}
void CompareRandomSeeds(const std::vector<uint32_t>& addresses)
{
    constexpr uint32_t numberOfSeeds = 10;
    double totalRandomHitRate = 0.0;

    MainMemory ram;

    std::cout << "\n===== RANDOM REPLACEMENT: MULTIPLE SEEDS =====\n";

    for (uint32_t i = 0; i < numberOfSeeds; i++)
    {
        // Set a different, reproducible seed.
        unsigned int seed = 100 + i;
        std::srand(seed);

        // Create a fresh cache for each experiment.
        Cache randomCache;
        randomCache.Initialize(&ram, ReplacementPolicy::Random);

        // Use the exact same addresses for every seed.
        for (uint32_t address : addresses)
        {
            randomCache.Read(address);
        }

        CacheStatistics stats = randomCache.GetStatistics();

        double hitRate = stats.GetHitRate() * 100.0;

        totalRandomHitRate += hitRate;

        std::cout << "Seed " << seed
            << ": " << hitRate << "%\n";
    }

    double averageRandomHitRate =
        totalRandomHitRate / numberOfSeeds;

    // Calculate the LRU result once.
    Cache lruCache;
    lruCache.Initialize(&ram, ReplacementPolicy::LRU);

    for (uint32_t address : addresses)
    {
        lruCache.Read(address);
    }

    double lruHitRate =
        lruCache.GetStatistics().GetHitRate() * 100.0;

    std::cout << "\n===== MULTI-SEED SUMMARY =====\n";
    std::cout << "Random average hit rate: "
        << averageRandomHitRate << "%\n";

    std::cout << "LRU hit rate: "
        << lruHitRate << "%\n";
}

void RunReplacementBenchmark()
{
    // Workload 1: Sequential access
    std::vector<uint32_t> sequentialAddresses;

    for (uint32_t i = 0; i < 800; i++)
    {
        sequentialAddresses.push_back(i * 4);
    }

    // Workload 2: Random access
    std::vector<uint32_t> randomAddresses;

    std::mt19937 generator(42);
    std::uniform_int_distribution<uint32_t> distribution(
        0, 2047
    );

    for (uint32_t i = 0; i < 800; i++)
    {
        uint32_t address =
            0x1000 + distribution(generator) * 4;

        randomAddresses.push_back(address);
    }

    // Workload 3: Conflict-heavy access
    std::vector<uint32_t> conflictAddresses;

    for (uint32_t i = 0; i < 100; i++)
    {
        conflictAddresses.push_back(0x0000);
        conflictAddresses.push_back(0x1000);
        conflictAddresses.push_back(0x0000);
        conflictAddresses.push_back(0x2000);
        conflictAddresses.push_back(0x0000);
        conflictAddresses.push_back(0x3000);
        conflictAddresses.push_back(0x0000);
        conflictAddresses.push_back(0x4000);
    }

    // Compare both policies on identical workloads.
    ComparePolicies("SEQUENTIAL ACCESS", sequentialAddresses);
    ComparePolicies("RANDOM ACCESS", randomAddresses);
    ComparePolicies("CONFLICT-HEAVY ACCESS", conflictAddresses);
    CompareRandomSeeds(conflictAddresses);
}



int main()
{
    RunReplacementBenchmark();

    system("PAUSE");
    return 0;
}


/*int main() {
    MemorySystem memory;

    try
    {
        memory.Write(60, 12345);
        std::cout << "Valid write succeeded!" << std::endl;

        uint32_t value = memory.Read(60);
        std::cout << "Read value: " << value << std::endl;

        // This should fail because it crosses a cache line.
        memory.Read(62);
    }
    catch (const std::out_of_range& error)
    {
        std::cout << "Caught expected error: "
            << error.what() << std::endl;
    }*/

    /*
    // Random write (initially fill memory)
    for (uint32_t writeCommand = 0; writeCommand < 128; writeCommand++)
    {
        // Write a random value to a random address (up to 0x4000)
        memory.Write(rand() % 0x4000, rand() % 0xFFFFFFFF);
    }

    // Sequential read cycles
    // Expected: first cycle with lower hit rate. Following cycles with higher hit rate
    for (uint8_t cycle = 0; cycle < 4; cycle++)
    {
        memory.ResetCacheStatistics();

        // Sequential read
        for (uint32_t readCommand = 0; readCommand < 128; readCommand++)
        {
            memory.Read(readCommand * 4);
        }

        std::cout << std::format("Cache hit rate: {}% (sequential read {})",
            memory.GetCacheStatistics().GetHitRate() * 100, cycle) << std::endl;
    }


    // Random read cycles
    // Expected: cache hit rate increases with each cycle
    for (uint8_t cycle = 0; cycle < 4; cycle++)
    {
        memory.ResetCacheStatistics();

        for (uint32_t readCommand = 0; readCommand < 128; readCommand++)
        {
            uint32_t address = 0x1000 + (rand() % (0x2000 / 4)) * 4;
            memory.Read(address);
        }

        std::cout << std::format("Cache hit rate: {}% (random read {})",
            memory.GetCacheStatistics().GetHitRate() * 100, cycle) << std::endl;
    }



    
    // Print a slice of the main memory
    memory.PrintMainMemory();

    // Expected: read from main memory at address 0x00 (64 bytes) the value 0x00
    uint32_t data1 = memory.Read(0x20);
    std::cout << std::format("Value: 0x{:x}", data1) << std::endl;

    // Expected: read from cache address 0x20 the value 0x00
    data1 = memory.Read(0x20);
    std::cout << std::format("Value: 0x{:x}", data1) << std::endl;

    // Expected: write to both cache and main memory (write-through) the value 0x6139 at address 0x20
    memory.Write(0x20, 0x6139);

    // Expected: read from cache the value 0x6139 at address 0x20
    uint32_t data2 = memory.Read(0x20);
    std::cout << std::format("Value: 0x{:x}", data2) << std::endl;

    // Expected: write to both cache and main memory
    memory.Write(0x10, 0x12345678);
    memory.Write(0x10, 0x77777777);
    memory.Write(0x10, 0x52690723);

    // Expected: read from cache at address 0x10 the value 0x52690723
    uint32_t data3 = memory.Read(0x10);
    std::cout << std::format("Value: 0x{:x}", data3) << std::endl;


    // Thrashing
    for (uint8_t i = 0; i < 4; i++)
    {
        // Expected: first loop reads from main memory and updates cache
        // Second loop reads from cache only
        memory.Read(0x0040);
        memory.Read(0x1040);
        memory.Read(0x2040);
        memory.Read(0x3040);
        memory.Read(0x4040); // causes an eviction and a cache miss
    }
    

    // memory.PrintMainMemory();

    system("PAUSE");
    return 0;
} */

