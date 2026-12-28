// Times another patch's processAudio with a cycle counter and reports the
// result on the state LED. Measurement tool, not an effect.
//
// The counter is passed in as a function, so the logic runs in a host test
// (tests/cycle_profiler_test.cpp) with a fake one.
//
// Clock speed is measured, not assumed: the cycles between the starts of
// successive audio blocks, divided by the samples in a block, are the cycle
// budget per sample. Load is reported against that budget.
//
// LED readout, repeating (see docs/cycle-budget.md):
//   dim cyan, held     start of a readout
//   beige blinks       clock in MHz, three digits
//   blue, light green  average load in percent, two digits
//   magenta, yellow    peak load in percent, two digits
// A digit is that many short blinks; zero is one long blink. Dim white between.
//   solid red          overload: the effect is switched off and the dry signal
//                      passes. Press the footswitch to switch it back on.
//   solid dark red     the cycle counter is not running
#pragma once

#include "Patch.h"

#include <cstdint>

class CycleProfiler final : public Patch
{
  public:
    using CycleReader = uint32_t (*)();

    static constexpr uint32_t kSlotSamples = kSampleRate * 3 / 10;

    CycleProfiler(Patch& inner, CycleReader readCycles)
        : inner_(inner), readCycles_(readCycles)
    {
    }

    struct Reading
    {
        int clockMhz = 0;
        int averagePercent = 0;
        int peakPercent = 0;
    };

    // The figures currently being blinked out. For the host test.
    Reading reading() const { return reading_; }
    bool tripped() const { return tripped_; }

    void init() override { inner_.init(); }

    void setWorkingBuffer(std::span<float, kWorkingBufferSize> buffer) override
    {
        inner_.setWorkingBuffer(buffer);
    }

    void processAudio(std::span<float> left, std::span<float> right) override
    {
        const auto samples = static_cast<uint32_t>(left.size());
        const uint32_t start = readCycles_();

        // Intervals outside this range are pauses or a stopped counter.
        if (previousSamples_ > 0)
        {
            const uint32_t interval = start - previousStart_;
            const uint32_t perSample = interval / previousSamples_;
            if (perSample >= kMinClockCycles && perSample <= kMaxClockCycles)
            {
                intervalCycles_ += interval;
                intervalSamples_ += previousSamples_;
            }
        }
        previousStart_ = start;
        previousSamples_ = samples;
        time_ += samples;

        if (tripped_ || samples == 0)
        {
            return; // buffers are in place, so returning passes the dry signal
        }

        const uint32_t before = readCycles_();
        inner_.processAudio(left, right);
        const uint32_t used = readCycles_() - before;

        usedCycles_ += used;
        usedSamples_ += samples;
        const float perSample = static_cast<float>(used) / static_cast<float>(samples);
        if (perSample > peakPerSample_)
        {
            peakPerSample_ = perSample;
        }

        // An overloaded patch is reported to lock the pedal, so give up early.
        // Several blocks in a row, so one slow block (a cold cache) does not.
        overBlocks_ = perSample > kTripLoad * budget() ? overBlocks_ + 1 : 0;
        if (overBlocks_ >= kTripBlocks)
        {
            tripped_ = true;
        }
    }

    ParameterMetadata getParameterMetadata(int idx) override
    {
        return inner_.getParameterMetadata(idx);
    }
    const char* getParameterName(int idx) override { return inner_.getParameterName(idx); }
    const char* getParameterUnit(int idx) override { return inner_.getParameterUnit(idx); }
    void setParamValue(int idx, float value) override { inner_.setParamValue(idx, value); }

    // The footswitch still drives the effect, so each of its modes can be
    // measured. Figures restart so they describe the new mode only.
    void handleAction(int idx) override
    {
        if (tripped_)
        {
            tripped_ = false;
            overBlocks_ = 0;
        }
        else
        {
            inner_.handleAction(idx);
        }
        restartLoadWindow();
        hasReading_ = false;
        windowStart_ = time_;
    }

    Color getStateLedColor() override
    {
        inner_.getStateLedColor(); // in case the effect advances state here
        if (tripped_)
        {
            return Color::kRed;
        }
        if (!hasReading_)
        {
            if (time_ - windowStart_ < kSampleRate)
            {
                return Color::kDimCyan;
            }
            if (intervalSamples_ == 0)
            {
                return Color::kDarkRed;
            }
            latch();
        }

        uint32_t slot = (time_ - readoutStart_) / kSlotSamples;
        if (slot >= readoutSlots_)
        {
            latch();
            slot = 0;
        }
        return colorAt(slot);
    }

  private:
    static constexpr uint32_t kMinClockCycles = 2000;  // 96 MHz
    static constexpr uint32_t kMaxClockCycles = 30000; // 1440 MHz
    static constexpr float kAssumedBudget = 11000.0f;  // lower of the two reported clocks
    static constexpr float kTripLoad = 0.85f;
    static constexpr int kTripBlocks = 4;
    static constexpr uint32_t kMarkerSlots = 4;
    static constexpr uint32_t kGapSlots = 3;
    static constexpr uint32_t kLongSlots = 3;
    static constexpr int kDigits = 7;

    float budget() const
    {
        return intervalSamples_ > 0
                 ? static_cast<float>(intervalCycles_) / static_cast<float>(intervalSamples_)
                 : kAssumedBudget;
    }

    static int toPercent(float fraction)
    {
        const int percent = static_cast<int>(fraction * 100.0f + 0.5f);
        return percent > 99 ? 99 : percent;
    }

    void restartLoadWindow()
    {
        usedCycles_ = 0;
        usedSamples_ = 0;
        peakPerSample_ = 0.0f;
    }

    void latch()
    {
        const float cyclesPerSample = budget();
        reading_.clockMhz = static_cast<int>(cyclesPerSample * 0.048f + 0.5f);
        const float average = usedSamples_ > 0 ? static_cast<float>(usedCycles_)
                                                   / static_cast<float>(usedSamples_)
                                               : 0.0f;
        reading_.averagePercent = toPercent(average / cyclesPerSample);
        reading_.peakPercent = toPercent(peakPerSample_ / cyclesPerSample);
        restartLoadWindow();
        hasReading_ = true;
        readoutStart_ = time_;

        readoutSlots_ = kMarkerSlots + kGapSlots;
        for (int i = 0; i < kDigits; ++i)
        {
            readoutSlots_ += digitSlots(digit(i)) + kGapSlots;
        }
    }

    int digit(int index) const
    {
        const int values[kDigits] = {
            reading_.clockMhz / 100 % 10,  reading_.clockMhz / 10 % 10,
            reading_.clockMhz % 10,        reading_.averagePercent / 10,
            reading_.averagePercent % 10,  reading_.peakPercent / 10,
            reading_.peakPercent % 10,
        };
        return values[index];
    }

    static uint32_t digitSlots(int value)
    {
        // Blinks are one slot lit and one slot dim.
        return value == 0 ? kLongSlots + 1 : 2u * static_cast<uint32_t>(value);
    }

    Color colorAt(uint32_t slot) const
    {
        static constexpr Color kColors[kDigits] = {
            Color::kBeige,   Color::kBeige,   Color::kBeige,       Color::kBlue,
            Color::kLightGreen, Color::kMagenta, Color::kLightYellow,
        };
        if (slot < kMarkerSlots)
        {
            return Color::kDimCyan;
        }
        slot -= kMarkerSlots;
        if (slot < kGapSlots)
        {
            return Color::kDimWhite;
        }
        slot -= kGapSlots;
        for (int i = 0; i < kDigits; ++i)
        {
            const int value = digit(i);
            const uint32_t length = digitSlots(value);
            if (slot < length)
            {
                const bool lit = value == 0 ? slot < kLongSlots : (slot & 1u) == 0;
                return lit ? kColors[i] : Color::kDimWhite;
            }
            slot -= length;
            if (slot < kGapSlots)
            {
                return Color::kDimWhite;
            }
            slot -= kGapSlots;
        }
        return Color::kDimWhite;
    }

    Patch& inner_;
    CycleReader readCycles_;

    uint64_t intervalCycles_ = 0;
    uint64_t intervalSamples_ = 0;
    uint64_t usedCycles_ = 0;
    uint64_t usedSamples_ = 0;
    float peakPerSample_ = 0.0f;
    uint32_t previousStart_ = 0;
    uint32_t previousSamples_ = 0;
    int overBlocks_ = 0;
    bool tripped_ = false;

    uint32_t time_ = 0;
    uint32_t windowStart_ = 0;
    uint32_t readoutStart_ = 0;
    uint32_t readoutSlots_ = 0;
    bool hasReading_ = false;
    Reading reading_;
};
