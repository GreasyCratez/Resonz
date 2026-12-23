// Resonz DSP tests: the core effect measured on the engine, then the Lab set's common tests on the real plugin.
// Build and run: python tools/run_tests.py
#include "../src/Resonz.cpp"
#include "gc_stress.h"
#include "lab_test.h"

#include <chrono>

using rsn::Engine;

namespace {

struct Run
{
    Engine e;
    float v[Engine::kNum];
    std::vector<float> oL, oR;
    Run() { for (int i = 0; i < Engine::kNum; ++i) v[i] = Engine::kDesc[i].def; e.prepare(48000.0f); }
    template <class F> void go(int frames, F in)
    {
        float iL[lab::kChunk], iR[lab::kChunk], wL[lab::kChunk], wR[lab::kChunk];
        for (int pos = 0; pos < frames; pos += lab::kChunk)
        {
            const int n = std::min(lab::kChunk, frames - pos);
            for (int i = 0; i < n; ++i) iL[i] = iR[i] = in((int)oL.size() + i);
            e.process(v, iL, iR, wL, wR, n);
            oL.insert(oL.end(), wL, wL + n); oR.insert(oR.end(), wR, wR + n);
        }
    }
};

float impulse(int i) { return i == 0 ? 0.7f : 0.0f; }

// magnitude of one frequency in a[from .. to), Hann-windowed
double dft(const std::vector<float>& a, size_t from, size_t to, double hz)
{
    double re = 0.0, im = 0.0;
    for (size_t i = from; i < to; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos(6.283185307 * (double)(i - from) / (double)(to - from));
        re += w * a[i] * std::cos(6.283185307 * hz * (double)i / 48000.0);
        im += w * a[i] * std::sin(6.283185307 * hz * (double)i / 48000.0);
    }
    return std::sqrt(re * re + im * im);
}

double peakNear(const std::vector<float>& a, double hz)
{
    double best = 0.0, at = 0.0;
    for (double f = hz * 0.94; f <= hz * 1.06; f += hz * 0.001)
    {
        const double m = dft(a, 480, 48480, f);
        if (m > best) { best = m; at = f; }
    }
    return at;
}

double windowDb(const std::vector<float>& a, double from, double len)
{
    double s = 0.0;
    const size_t i0 = (size_t)(from * 48000.0), n = (size_t)(len * 48000.0);
    for (size_t i = i0; i < i0 + n; ++i) s += (double)a[i] * a[i];
    return 10.0 * std::log10(s / (double)n + 1e-30);
}

}  // namespace

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    using namespace rsn;
    {   // two resonators, one octave around 440 Hz: the tail rings at 311 and 622 Hz
        Run r;
        r.v[kFilters] = 2; r.v[kSpan] = 1; r.v[kCenter] = 440; r.v[kStereo] = 0;
        r.go(96000, impulse);
        for (double want : { 311.127, 622.254 })
        {
            const double got = peakNear(r.oL, want);
            LAB_CHECK(std::fabs(got / want - 1.0) < 0.01, "peak at %.1f Hz, wanted %.1f", got, want);
            std::printf("  impulse tail peaks at %.1f Hz (wanted %.1f)\n", got, want);
        }
    }
    {   // ring time against the design, 5 ms * 2000 ^ Resonance
        for (float res : { 50.0f, 80.0f })
        {
            Run r;
            r.e.setGovernor(false);
            r.v[kFilters] = 2; r.v[kSpan] = 0.1f; r.v[kCenter] = 1000; r.v[kStereo] = 0; r.v[kResonance] = res;
            r.go(48000 * 4, impulse);
            const double want = 0.005 * std::pow(2000.0, res * 0.01);
            // the two resonators beat against each other: measure one alone through its own frequency
            const double f = r.e.frequency(0);
            const size_t n = (size_t)(48000.0 * want * 0.4);
            const size_t a = (size_t)(48000.0 * want * 0.1), b = (size_t)(48000.0 * want * 0.5);
            const double m0 = dft(r.oL, a, a + n, f), m1 = dft(r.oL, b, b + n, f);
            const double t60 = 60.0 * (double)(b - a) / 48000.0 / (20.0 * std::log10(m0 / m1));
            LAB_CHECK(std::fabs(t60 / want - 1.0) < 0.25, "Resonance %.0f: ring %.3f s, design %.3f", (double)res, t60, want);
            std::printf("  Resonance %.0f: ring time %.3f s (design %.3f s)\n", (double)res, t60, want);
        }
    }
    {   // and a single decay read as level, well apart so there is no beating
        Run r;
        r.e.setGovernor(false);
        r.v[kFilters] = 2; r.v[kSpan] = 3; r.v[kCenter] = 800;
        r.go(96000, impulse);
        const double drop = windowDb(r.oL, 0.1, 0.1) - windowDb(r.oL, 0.6, 0.1);
        const double t60 = 60.0 * 0.5 / drop, want = 0.005 * std::pow(2000.0, 0.7);
        LAB_CHECK(std::fabs(t60 / want - 1.0) < 0.25, "level decay: %.3f s, design %.3f", t60, want);
        std::printf("  level decay at Resonance 70: %.3f s (design %.3f s)\n", t60, want);
    }
    {   // Scale: every resonator on a note of the scale (A = 440)
        const unsigned major = 1u << 0 | 1u << 2 | 1u << 4 | 1u << 5 | 1u << 7 | 1u << 9 | 1u << 11;
        Run r;
        r.v[kScale] = 2; r.v[kFilters] = 32; r.v[kSpan] = 8; r.v[kRandom] = 100;
        r.go(4800, impulse);
        double worst = 0.0;
        bool in = true;
        for (int k = 0; k < r.e.count(); ++k)
        {
            const double s = 12.0 * std::log2(r.e.frequency(k) / 440.0);
            const int note = (int)std::lround(s);
            worst = std::max(worst, std::fabs(s - note));
            in = in && (major >> (((note % 12) + 12) % 12) & 1u);
        }
        LAB_CHECK(r.e.count() == 32 && in && worst < 0.01, "Scale Major: off the scale (worst %.3f st)", worst);
        std::printf("  Scale Major: 32 resonators on A major, worst %.4f st off\n", worst);
    }
    {   // Curve: +100 = even in Hz, -100 = crowded at the bottom
        for (float curve : { 100.0f, 0.0f, -100.0f })
        {
            Run r;
            r.v[kFilters] = 9; r.v[kCurve] = curve; r.v[kCenter] = 1000; r.v[kSpan] = 4;
            r.go(64, impulse);
            const double lo = r.e.frequency(0), mid = r.e.frequency(4), hi = r.e.frequency(8);
            const double want = curve > 0 ? 0.5 * (lo + hi) : curve == 0 ? std::sqrt(lo * hi) : lo * std::pow(hi / lo, 0.125);
            LAB_CHECK(std::fabs(mid / want - 1.0) < 0.01, "Curve %.0f: middle %.0f Hz, wanted %.0f", (double)curve, mid, want);
            std::printf("  Curve %+4.0f: %.0f / %.0f / %.0f Hz\n", (double)curve, lo, mid, hi);
        }
    }
    {   // Random stays between an octave down and a fifth up; Retune moves resonators, Retune off does not
        Run r;
        r.v[kFilters] = 16; r.v[kSpan] = 2; r.v[kRandom] = 0;
        r.go(64, impulse);
        float base[16];
        for (int k = 0; k < 16; ++k) base[k] = r.e.frequency(k);
        r.v[kRandom] = 100;
        r.go(64, impulse);
        float first[16];
        for (int k = 0; k < 16; ++k)
        {
            first[k] = r.e.frequency(k);
            const double oct = std::log2(first[k] / base[k]);
            LAB_CHECK(oct > -1.001 && oct < 0.586, "Random: offset %.3f octaves", oct);
        }
        r.go(48000, impulse);
        int moved = 0;
        for (int k = 0; k < 16; ++k) moved += r.e.frequency(k) != first[k] ? 1 : 0;
        LAB_CHECK(moved == 0, "Retune off: %d resonators moved", moved);
        r.v[kRetune] = 20;
        r.go(48000, impulse);
        for (int k = 0; k < 16; ++k) moved += r.e.frequency(k) != first[k] ? 1 : 0;
        LAB_CHECK(moved >= 5, "Retune 20 Hz: only %d resonators moved in a second", moved);
        std::printf("  Retune 20 Hz: %d of 16 resonators moved in one second\n", moved);
    }
    {   // noise into full Resonance for 20 s, and a full-scale square wave with Drive up, stay bounded
        for (int square = 0; square < 2; ++square)
        {
            Run r;
            r.v[kResonance] = 100; r.v[kFilters] = 32; r.v[kDrive] = 12;
            if (square) { r.v[kRetune] = 20; r.v[kRandom] = 100; r.v[kSlide] = 0; r.v[kSpan] = 8; }
            lab::Rng rng; rng.seed(9);
            r.go(48000 * 20, [&](int i) { return square ? ((i / 109) & 1 ? 1.0f : -1.0f) : rng.b(); });
            const float pk = std::max(lab::test::peakOf(r.oL), lab::test::peakOf(r.oR));
            LAB_CHECK(std::isfinite(pk) && pk < 6.0f, "runaway: peak %.2f", (double)pk);
            std::printf("  full Resonance, %s, 20 s: peak %.2f\n", square ? "full-scale square + retune" : "full-scale noise", (double)pk);
        }
    }
    {   // the governor: a tone sitting on a resonator comes out no louder than it went in (and not silent)
        Run r;
        r.v[kFilters] = 2; r.v[kSpan] = 1; r.v[kCenter] = 440; r.v[kResonance] = 85;
        r.go(48000 * 6, [](int i) { return 0.3f * (float)std::sin(6.283185307 * 311.127 * i / 48000.0); });
        const double in = 20.0 * std::log10(0.3 / std::sqrt(2.0));
        const double out = 0.5 * (lab::test::rmsDb(r.oL, 48000 * 3) + lab::test::rmsDb(r.oR, 48000 * 3));
        LAB_CHECK(out - in < 1.0 && out - in > -8.0, "tone on a resonator: %+.1f dB re input", out - in);
        std::printf("  steady tone on a resonator: %+.1f dB re input\n", out - in);
    }
    {   // speed on this computer
        Run r;
        r.v[kFilters] = 32; r.v[kRetune] = 20; r.v[kRandom] = 100; r.v[kSlide] = 2000;
        lab::Rng rng; rng.seed(3);
        const auto t0 = std::chrono::steady_clock::now();
        r.go(48000 * 20, [&](int) { return 0.3f * rng.b(); });
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("  engine, 32 moving resonators: %.2f %% of one core on this computer\n", s / 20.0 * 100.0);
    }
    return lab::test::common<Engine>() ? 1 : 0;
}
