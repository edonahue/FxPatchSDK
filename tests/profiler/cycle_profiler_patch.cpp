// Links CycleProfiler around an effect, without editing the effect. Built by
// scripts/build_profiler.sh with
//   -Wl,--wrap=_ZN5Patch11getInstanceEv
// so the SDK wrapper's calls to Patch::getInstance() arrive here.
#include "cycle_profiler.h"

extern "C" Patch* __real__ZN5Patch11getInstanceEv(); // the effect's instance

namespace
{
volatile uint32_t& reg(uint32_t address)
{
    return *reinterpret_cast<volatile uint32_t*>(address);
}

// ARMv7-M debug registers: enable trace, unlock the DWT, start CYCCNT.
void startCycleCounter()
{
    reg(0xE000EDFC) = reg(0xE000EDFC) | (1u << 24); // DEMCR.TRCENA
    reg(0xE0001FB0) = 0xC5ACCE55u;                  // DWT_LAR
    reg(0xE0001000) = reg(0xE0001000) | 1u;         // DWT_CTRL.CYCCNTENA
}

uint32_t readCycles()
{
    static bool started = false;
    if (!started)
    {
        startCycleCounter();
        started = true;
    }
    return reg(0xE0001004); // DWT_CYCCNT
}
} // namespace

extern "C" Patch* __wrap__ZN5Patch11getInstanceEv()
{
    static CycleProfiler profiler(*__real__ZN5Patch11getInstanceEv(), readCycles);
    return &profiler;
}
