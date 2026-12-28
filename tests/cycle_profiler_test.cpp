// Host test for tests/profiler/cycle_profiler.h with a fake cycle counter.
//
//   g++ -std=c++20 -I source tests/cycle_profiler_test.cpp -o build/cycle_profiler_test
//   build/cycle_profiler_test
#include "profiler/cycle_profiler.h"

#include <cstdio>
#include <string>
#include <vector>

namespace
{
constexpr int kBlock = 128;

uint32_t g_cycles = 0;
uint32_t readCycles() { return g_cycles; }

struct FakeEffect final : Patch
{
    uint32_t cost = 0; // cycles the next processAudio takes
    int calls = 0;
    int actions = 0;
    void init() override {}
    void setWorkingBuffer(std::span<float, kWorkingBufferSize>) override {}
    void processAudio(std::span<float> left, std::span<float>) override
    {
        ++calls;
        g_cycles += cost;
        left[0] = 0.0f;
    }
    ParameterMetadata getParameterMetadata(int) override { return { 0.0f, 1.0f, 0.5f }; }
    void setParamValue(int, float) override {}
    void handleAction(int) override { ++actions; }
    Color getStateLedColor() override { return Color::kBlue; }
};

int g_failures = 0;
void check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "  ok  " : "  FAIL", what);
    g_failures += ok ? 0 : 1;
}

struct Rig
{
    FakeEffect effect;
    CycleProfiler profiler{ effect, readCycles };
    float left[kBlock] = {};
    float right[kBlock] = {};
    uint32_t cyclesPerSample;
    uint32_t blockStart = 0xFFF00000u; // so the 32-bit counter wraps during the run

    explicit Rig(uint32_t clock) : cyclesPerSample(clock) {}

    Patch::Color block()
    {
        g_cycles = blockStart;
        left[0] = 1.0f;
        profiler.processAudio({ left, kBlock }, { right, kBlock });
        blockStart += cyclesPerSample * kBlock;
        return profiler.getStateLedColor();
    }

    void run(int blocks, float load)
    {
        effect.cost = static_cast<uint32_t>(load * static_cast<float>(cyclesPerSample * kBlock));
        for (int i = 0; i < blocks; ++i)
        {
            block();
        }
    }
};

// Turns the LED over one readout back into the seven digits.
std::string decode(Rig& rig)
{
    using Color = Patch::Color;
    // Find the start marker: first dim cyan after something else.
    Color previous = rig.block();
    Color color = previous;
    while (!(color == Color::kDimCyan && previous != Color::kDimCyan))
    {
        previous = color;
        color = rig.block();
    }

    std::vector<std::pair<Color, int>> runs{ { color, 1 } };
    for (;;)
    {
        color = rig.block();
        if (color == Color::kDimCyan && runs.back().first != Color::kDimCyan)
        {
            break;
        }
        if (color == runs.back().first)
        {
            ++runs.back().second;
        }
        else
        {
            runs.push_back({ color, 1 });
        }
    }

    const int blocksPerSlot = CycleProfiler::kSlotSamples / kBlock;
    std::string digits;
    int blinks = 0;
    bool longBlink = false;
    for (size_t i = 1; i < runs.size(); ++i)
    {
        const int slots = (runs[i].second + blocksPerSlot / 2) / blocksPerSlot;
        if (runs[i].first != Color::kDimWhite)
        {
            ++blinks;
            longBlink = slots >= 2;
        }
        else if (slots >= 3 && blinks > 0)
        {
            digits += longBlink ? '0' : static_cast<char>('0' + blinks);
            blinks = 0;
        }
    }
    return digits;
}
} // namespace

int main()
{
    for (const uint32_t clock : { 15000u, 11000u })
    {
        Rig rig(clock);
        rig.run(2000, 0.23f);
        const std::string expected = clock == 15000u ? "7202323" : "5282323";
        // The first readout can be latched before the load was set; read the next.
        decode(rig);
        const std::string got = decode(rig);
        std::printf("  clock %u cycles/sample: LED says %s\n", clock, got.c_str());
        check(got == expected, "LED digits give clock, average and peak");
        check(rig.left[0] == 0.0f, "effect processes the audio");
    }
    {
        Rig rig(15000u);
        rig.run(400, 0.05f);
        rig.run(1, 0.60f);
        rig.run(400, 0.05f);
        rig.profiler.handleAction(0);
        check(rig.effect.actions == 1, "footswitch reaches the effect");
        rig.run(400, 0.10f);
        const auto r = rig.profiler.reading();
        check(r.averagePercent == 10 && r.peakPercent == 10,
              "figures restart after a footswitch action");
        rig.run(1, 0.70f);
        rig.run(8000, 0.10f);
        check(!rig.profiler.tripped(), "one slow block does not trip");
    }
    {
        Rig rig(15000u);
        rig.run(100, 0.10f);
        rig.run(4, 0.90f);
        check(rig.profiler.tripped(), "sustained overload trips");
        const int calls = rig.effect.calls;
        check(rig.block() == Patch::Color::kRed, "trip shows red");
        check(rig.effect.calls == calls && rig.left[0] == 1.0f, "trip passes the dry signal");
        rig.profiler.handleAction(0);
        rig.run(1, 0.10f);
        check(!rig.profiler.tripped() && rig.effect.calls == calls + 1 && rig.effect.actions == 0,
              "footswitch clears the trip without reaching the effect");
    }
    {
        Rig rig(0u); // counter not running
        rig.run(600, 0.0f);
        check(rig.block() == Patch::Color::kDarkRed, "stopped counter shows dark red");
    }
    std::printf("%s\n", g_failures == 0 ? "cycle_profiler test PASS" : "cycle_profiler test FAIL");
    return g_failures == 0 ? 0 : 1;
}
