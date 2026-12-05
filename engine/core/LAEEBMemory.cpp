#include "LAEEBMemory.h"
#include "Log.h"

namespace LAEEB {

    MemoryStats Memory::s_Stats;

    void Memory::Init() {
        s_Stats = MemoryStats();
        LAEEB_LOG_INFO("Memory Subsystem Initialized.");
    }

    void Memory::Shutdown() {
        LAEEB_LOG_INFO("Memory Subsystem Shutdown. Leaked: ", s_Stats.CurrentUsage(), " bytes across ", s_Stats.AllocationCount, " allocations.");
    }

    void Memory::TrackAlloc(size_t size) {
        s_Stats.TotalAllocated += size;
        s_Stats.AllocationCount++;
    }

    void Memory::TrackFree(size_t size) {
        s_Stats.TotalFreed += size;
        if (s_Stats.AllocationCount > 0)
            s_Stats.AllocationCount--;
    }

    const MemoryStats& Memory::GetStats() {
        return s_Stats;
    }

} // namespace LAEEB
