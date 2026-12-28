// tests/funk_machine_limiter_probe.cpp -- does funk_machine's output limiter
// ever actually reach its nonlinear region?
//
// After the control chain went libm-free (see funk_machine_approx_probe.cpp),
// the only newlib transcendental left in the effect is the tanhf inside
// dsp::softLimit. Malleus_Fuzz's cascaded x/(1+|x|) is the obvious
// replacement, and this probe exists to decide whether that swap is worth
// making rather than assuming it is.
//
// dsp::softLimit passes |x| <= threshold through untouched, so the tanhf only
// costs anything on overshoot. The question is how often that happens at the
// effect's real operating levels. The output is hottest where the input sits
// on the filter's resonance, so the probe sweeps frequency, bias and all four
// modes and prints the worst case.
//
// Result (see docs/funk-machine-envelope-filter-build-walkthrough.md): up to a
// quarter of full scale the limiter never engages. From half of full scale it
// can, also with the knobs at their defaults, and then the tanhf runs. An
// earlier version tried only 220 Hz and wrongly found it cold up to full scale.
//
// Build and run:
//   g++ -std=c++20 -O2 -fsingle-precision-constant -I source
//       tests/funk_machine_limiter_probe.cpp -o build/funk_limiter
//   build/funk_limiter
#include "../effects/funk_machine_envelope_filter.cpp"
#include <cstdio>
#include <cmath>
#include <vector>
namespace {
constexpr float kThreshold = 0.90f;  // the value funk_machine passes

struct Result {
    float peak = 0.0f;
    float hz = 0.0f;
    float bias = 0.0f;
    int mode = 0;   // presses of Hold: bass down, guitar down, guitar up, bass up
    long over = 0;
    long total = 0;
};

// 0.4 s of a steady sine at one setting.
Result run(Patch* p, float scale, float hz, float sens, float res, float bias, int mode)
{
    p->init();
    p->setParamValue(0, sens);
    p->setParamValue(1, res);
    p->setParamValue(2, bias);
    for (int m = 0; m < mode; ++m)
        p->handleAction(static_cast<int>(endless::ActionId::kLeftFootSwitchHold));

    Result r;
    r.hz = hz;
    r.bias = bias;
    r.mode = mode;
    std::vector<float> left(128), right(128);
    for (int blk = 0; blk < 150; ++blk) {
        for (int i = 0; i < 128; ++i) {
            const float t = static_cast<float>(blk * 128 + i) / 48000.0f;
            left[i] = right[i] = scale * std::sin(2.0f * 3.14159265f * hz * t);
        }
        p->processAudio(std::span<float>(left.data(), left.size()),
                        std::span<float>(right.data(), right.size()));
        for (float s : left) {
            const float a = std::fabs(s);
            if (a > r.peak) r.peak = a;
            if (a > kThreshold) ++r.over;
            ++r.total;
        }
    }
    return r;
}

// The hottest frequency, bias and mode for one input level and knob setting.
void sweep(Patch* p, const char* knobs, float sens, float res, float scale)
{
    Result worst;
    for (int mode = 0; mode < 4; ++mode)
        for (int b = 0; b <= 4; ++b)
            for (float hz = 55.0f; hz < 5000.0f; hz *= 1.122462f) {  // whole tones
                const Result r = run(p, scale, hz, sens, res, 0.25f * static_cast<float>(b), mode);
                if (r.peak > worst.peak || (r.peak == worst.peak && r.over > worst.over))
                    worst = r;
            }
    std::printf("  %-8s input x%-5.2f peak_out=%.4f  over %.2f: %5.1f%%   (%.0f Hz, bias %.2f, mode %d)\n",
                knobs, static_cast<double>(scale), static_cast<double>(worst.peak),
                static_cast<double>(kThreshold),
                100.0 * static_cast<double>(worst.over) / static_cast<double>(worst.total),
                static_cast<double>(worst.hz), static_cast<double>(worst.bias), worst.mode);
}
}

int main()
{
    Patch* p = Patch::getInstance();
    for (const float scale : {0.1f, 0.25f, 0.5f, 1.0f, 4.0f}) {
        sweep(p, "default", 0.58f, 0.56f, scale);
        sweep(p, "maximum", 1.0f, 1.0f, scale);
    }
    return 0;
}
