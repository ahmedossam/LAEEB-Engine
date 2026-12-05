#pragma once

#include <cstddef>
#include <cstdint>
#include <atomic>

namespace LAEEB {

    struct MemoryStats {
        size_t TotalAllocated = 0;
        size_t TotalFreed = 0;
        size_t CurrentUsage() const { return TotalAllocated - TotalFreed; }
        size_t AllocationCount = 0;
    };

    class Memory {
    public:
        static void Init();
        static void Shutdown();

        static void TrackAlloc(size_t size);
        static void TrackFree(size_t size);

        static const MemoryStats& GetStats();

    private:
        static MemoryStats s_Stats;
    };

} // namespace LAEEB
