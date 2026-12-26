#include "Processor.h"
#include <iostream>
#include <format>
#include <string>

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

int main() {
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
    }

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
    */

    // memory.PrintMainMemory();

    system("PAUSE");
    return 0;
}

