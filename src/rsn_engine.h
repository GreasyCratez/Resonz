// rsn_engine.h - Resonz: the sound, the parameter table and the factory programs.
//
// A bank of up to 32 resonators. Everything that goes in excites them, and what comes out is their ringing: drums turn
// into chimes, noise turns into a chord.
//
// Signal flow:
//
//   in L+R /2 --> Drive (soft-limited) --+--> resonator 1  --> gain (Tilt) --> pan (Stereo) --+
//                                        +--> resonator 2  --> ...                           +--> make-up --> limit --> wet
//                                        +--> resonator N  -->                               +
//
//   then a level governor: the wet is turned down (never up) while it is louder than what has been coming in.
//
//   where each resonator sits:  Center, Span, Curve  ->  + its random offset (Random, Retune)  ->  Scale  ->  Slide
//
// Each resonator is a two-pole band-pass (topology-preserving state variable form, so its frequency can move while it
// rings without blowing up), with gain one at its own frequency and the same ring time at every frequency. Its two
// states go through lab::softLimit.
//
// Controls (the order is permanent once released: append only):
//   Center     middle of the bank, 59 Hz .. 15 kHz                                              (pad, left / right)
//   Span       width of the bank, 0.1 .. 8 octaves                                              (pad, up / down)
//   Filters    number of resonators, 2 .. 32
//   Resonance  ring time, about 5 ms .. 10 s
//   Curve      spacing: 0 = even in pitch, +100 = even in Hz, below 0 = crowded at the low end
//   Random     random offset per resonator, 100 % = from an octave down to a fifth up
//   Retune     how often one resonator (picked at random) draws a new offset; heard only with Random above 0
//   Slide      how long a resonator takes to travel to a new frequency
//   Stereo     how far the resonators are panned apart
//   Tilt       favour the low (below 0) or the high resonators
//   Drive      level into the bank, -24 .. +12 dB
//   Scale      Free, or snap every resonator to a note of the chosen scale on A (A = 440 Hz)
//
// Our reading of the classic "resonator bank" idea; no code, presets or artwork were taken (docs/DESIGN.md).
// CPU: one state variable filter per resonator per sample; pow, tan, log once per block at most.
//
// SPDX-License-Identifier: MIT
#ifndef RSN_ENGINE_H
#define RSN_ENGINE_H

#include "lab_kit.h"

#include <cstdio>

namespace rsn {

using namespace lab;

enum P { kCenter, kSpan, kFilters, kResonance, kCurve, kRandom, kRetune, kSlide, kStereo, kTilt, kDrive, kScale, kNum };

static constexpr const char* const kScales[] = { "Free", "Chromatic", "Major", "Minor", "Penta", "Fifths" };

class Engine
{
public:
    static constexpr int kNum = rsn::kNum;
    static constexpr int kPadX = kCenter, kPadY = kSpan;
    static constexpr int kMaxFilters = 32;
    static constexpr Desc kDesc[kNum] = {
        { "center",    "Center",    59.0f, 15000.0f, 600.0f, kLog,    uHz,   true,  nullptr },
        { "span",      "Span",      0.1f,  8.0f,     3.0f,   kLog,    uNone, true,  nullptr },
        { "filters",   "Filters",   2.0f,  32.0f,    12.0f,  kLin,    uInt,  false, nullptr },
        { "resonance", "Resonance", 0.0f,  100.0f,   70.0f,  kLin,    uPct,  true,  nullptr },
        { "curve",     "Curve",    -100.0f, 100.0f,  0.0f,   kLin,    uInt,  true,  nullptr },
        { "random",    "Random",    0.0f,  100.0f,   0.0f,   kLin,    uPct,  true,  nullptr },
        { "retune",    "Retune",    0.0f,  20.0f,    0.0f,   kSkew,   uHz,   true,  nullptr },
        { "slide",     "Slide",     0.0f,  2000.0f,  60.0f,  kSkew,   uMs,   true,  nullptr },
        { "stereo",    "Stereo",    0.0f,  100.0f,   80.0f,  kLin,    uPct,  true,  nullptr },
        { "tilt",      "Tilt",     -100.0f, 100.0f,  0.0f,   kLin,    uPct,  true,  nullptr },
        { "drive",     "Drive",    -24.0f, 12.0f,    0.0f,   kLin,    uDb,   true,  nullptr },
        { "scale",     "Scale",     0.0f,  5.0f,     0.0f,   kChoice, uNone, false, kScales },
    };
    static bool format(int i, float v, char* out, size_t size)
    {
        if (i == kSpan) { std::snprintf(out, size, "%.1f oct", (double)v); return true; }
        if (i == kRetune && v < 0.005f) { std::snprintf(out, size, "Off"); return true; }
        return false;
    }

    struct Prog { const char* name; float v[kNum]; float mix, glide, wander; };
    //                        center span  n   res curve rand retune slide ster tilt drive scale   mix  glide wander
    static constexpr Prog kProgs[] = {
        { "Resonator Bank",    { 600,  3.0f, 12, 70,   0,    0,  0,     60,   80,   0,   0,    0 }, 100, 2.0f, 0 },
        { "Glass Chimes",      { 1600, 2.5f, 16, 78,   30,   35, 0,     60,  100, -30,  -6,    4 }, 100, 2.0f, 0 },
        { "Minor Choir",       { 440,  3.0f, 16, 82,   0,    0,  0,    200,   90, -15,   0,    3 }, 100, 3.0f, 0 },
        { "Fifth Drone",       { 220,  3.0f, 10, 92,   0,    0,  0,    600,   70, -10,  -3,    5 }, 100, 5.0f, 10 },
        { "Metal Plate",       { 900,  4.0f, 32, 62,   100,  40, 0,     30,   90,   0,   0,    0 }, 100, 1.5f, 0 },
        { "Low Body",          { 180,  2.0f,  8, 52,  -60,   15, 0,     80,   40, -25,   3,    0 }, 100, 2.0f, 0 },
        { "Wooden Bars",       { 440,  2.5f, 10, 45,    0,    0, 0,     20,   60,   0,   5,    4 }, 100, 1.0f, 0 },
        { "Restless Bells",    { 1200, 3.5f, 20, 76,   0,    70, 8,      5,  100,   0,   0,    2 }, 100, 2.5f, 0 },
        { "Sliding Swarm",     { 700,  2.5f, 24, 72,   0,   100, 14,   700,  100,   0,   0,    0 }, 100, 4.0f, 20 },
        { "Narrow Howl",       { 330,  0.8f,  6, 86,    0,   25, 1.5f, 400,   60,   0,   3,    0 },  80, 3.0f, 25 },
        { "Chromatic Rain",    { 3000, 3.0f, 32, 58,  -30,   90, 20,    40,  100, -20,   0,    1 }, 100, 1.0f, 0 },
        { "Slow Weather",      { 500,  5.0f, 24, 84,   0,    40, 0.7f, 1500,  90, -20,   0,    4 },  75, 6.0f, 60 },
    };
    static constexpr int kNumProgs = (int)(sizeof(kProgs) / sizeof(kProgs[0]));

    void prepare(float fs)
    {
        fs_ = fs;
        reset();
    }

    void reset()
    {
        rng_.seed(0x2e502au);
        for (Res& z : res_)
        {
            z = Res();
            z.offset = draw();
        }
        clock_ = 1.0f;
        inPow_ = held_ = outPow_ = 0.0f;
        gov_ = 1.0f;
        fresh_ = true;
        dirty_ = true;
        count_ = 0;
        for (float& x : key_) x = -1.0e9f;
    }

    // for the tests: the ring-time measurements read the bank without the level governor
    void setGovernor(bool on) { governed_ = on; }

    // for the tests: the number of resonators and where each one is heading, in Hz
    int count() const { return count_; }
    float frequency(int k) const { return std::pow(2.0f, res_[k].target); }

    // n <= lab::kChunk; in and out never overlap. Writes the wet signal only.
    void process(const float* v, const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        const float center = clampf(v[kCenter], 59.0f, 15000.0f);
        const float span = clampf(v[kSpan], 0.1f, 8.0f);
        const int count = (int)(clampf(v[kFilters], 2.0f, (float)kMaxFilters) + 0.5f);
        const float resonance = clampf(v[kResonance], 0.0f, 100.0f) * 0.01f;
        const float curve = clampf(v[kCurve], -100.0f, 100.0f) * 0.01f;
        const float random = clampf(v[kRandom], 0.0f, 100.0f) * 0.01f;
        const float retune = clampf(v[kRetune], 0.0f, 20.0f);
        const float slide = clampf(v[kSlide], 0.0f, 2000.0f) * 0.001f;
        const float stereo = clampf(v[kStereo], 0.0f, 100.0f) * 0.01f;
        const float tilt = clampf(v[kTilt], -100.0f, 100.0f) * 0.01f;
        const float driveDb = clampf(v[kDrive], -24.0f, 12.0f);
        const int scale = (int)(clampf(v[kScale], 0.0f, 5.0f) + 0.5f);
        const float rate = fs_ / (float)std::max(1, n);

        // Retune: a Poisson clock. clock_ counts down in "expected events".
        clock_ -= retune / rate;
        if (clock_ <= 0.0f)
        {
            res_[rng_.u() % (uint32_t)count].offset = draw();
            clock_ = -std::log(1.0f - 0.999f * rng_.f());
            dirty_ = true;
        }

        // where every resonator wants to be: only when something changed
        const float key[8] = { center, span, (float)count, curve, random, stereo, tilt, (float)scale };
        for (int i = 0; i < 8; ++i)
            if (key[i] != key_[i]) { key_[i] = key[i]; dirty_ = true; }
        if (dirty_) { retarget(center, span, count, curve, random, stereo, tilt, scale); dirty_ = false; }
        count_ = count;

        // ring time, smoothed
        const float resBefore = res01_;
        res01_ = fresh_ ? resonance : res01_ + OnePole::coef(0.02f, rate) * (resonance - res01_);
        if (std::fabs(res01_ - resonance) < 1.0e-4f) res01_ = resonance;
        const bool ringMoved = fresh_ || res01_ != resBefore;
        if (ringMoved)
        {
            const float t60 = 0.005f * std::pow(2000.0f, res01_);
            r2_ = std::exp(-13.8155106f / (t60 * fs_));                 // radius^2 for -60 dB after t60
            // make-up: a sharper resonator passes less of a broad signal. Measured with a drum break (tests).
            makeup_ = kMakeup * std::pow(0.5f * (1.0f - r2_) * fs_ / 48000.0f, -kMakeupPower);
        }

        const float aFreq = OnePole::coef(std::max(0.005f, slide * 0.33f), rate);
        const float aGain = OnePole::coef(0.01f, rate);
        const float drive = fresh_ ? dbToGain(driveDb) : drive_;
        drive_ = fresh_ ? drive : drive_ + aGain * (dbToGain(driveDb) - drive_);
        const float step = 1.0f / (float)std::max(1, n);

        float x[kChunk], l[kChunk], r[kChunk];
        for (int i = 0; i < n; ++i)
        {
            const float d = drive + (drive_ - drive) * step * (float)(i + 1);
            x[i] = softLimit(0.5f * (inL[i] + inR[i]) * d);
            l[i] = r[i] = 0.0f;
        }

        for (int k = 0; k < kMaxFilters; ++k)
        {
            Res& z = res_[k];
            const bool wanted = k < count;
            if (!wanted && !z.on) continue;
            bool recompute = ringMoved;
            if (!z.on || fresh_)                                        // a resonator that was off starts where it belongs
            {
                z.pitch = z.target;
                z.gl = z.gr = 0.0f;
                z.ic1 = z.ic2 = 0.0f;
                if (fresh_) { z.gl = z.glT; z.gr = z.grT; }
                z.on = true;
                recompute = true;
            }
            else if (z.pitch != z.target)
            {
                z.pitch += aFreq * (z.target - z.pitch);
                if (std::fabs(z.pitch - z.target) < 2.0e-4f) z.pitch = z.target;
                recompute = true;
            }
            if (recompute) coefficients(z);

            const float gl0 = z.gl, gr0 = z.gr;
            z.gl += aGain * (z.glT - z.gl);
            z.gr += aGain * (z.grT - z.gr);
            const float dl = (z.gl - gl0) * step, dr = (z.gr - gr0) * step;
            float gl = gl0, gr = gr0, ic1 = z.ic1, ic2 = z.ic2;
            const float a1 = z.a1, a2 = z.a2, a3 = z.a3, kk = z.k;
            for (int i = 0; i < n; ++i)
            {
                const float v3 = kk * x[i] - ic2;                       // input scaled by k: gain one at the resonance
                const float v1 = a1 * ic1 + a2 * v3;
                const float v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = softLimit(2.0f * v1 - ic1);
                ic2 = softLimit(2.0f * v2 - ic2);
                gl += dl; gr += dr;
                l[i] += v1 * gl;
                r[i] += v1 * gr;
            }
            z.ic1 = ic1; z.ic2 = ic2;
            if (!wanted && std::fabs(z.gl) + std::fabs(z.gr) < 1.0e-4f) z.on = false;
        }

        const float m0 = fresh_ ? makeup_ : lastMakeup_, dm = (makeup_ - m0) * step;
        float in = 0.0f, out = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float m = m0 + dm * (float)(i + 1);
            l[i] *= m;
            r[i] *= m;
            in += inL[i] * inL[i] + inR[i] * inR[i];
            out += l[i] * l[i] + r[i] * r[i];
        }
        lastMakeup_ = makeup_;

        // the governor: resonators can pile a sustained note up far above what went in
        in *= 0.5f * step;
        out *= 0.5f * step;
        inPow_ += OnePole::coef(in > inPow_ ? 0.1f : 0.4f, rate) * (in - inPow_);
        held_ = std::max(inPow_, held_ * (1.0f - OnePole::coef(4.0f, rate)));
        outPow_ += OnePole::coef(out > outPow_ ? 0.035f : 0.4f, rate) * (out - outPow_);
        float want = 1.0f;
        if (governed_ && outPow_ > kCeiling * held_) want = std::sqrt(kCeiling * held_ / outPow_);
        const float g0 = gov_;
        gov_ += OnePole::coef(want < gov_ ? 0.016f : 0.3f, rate) * (want - gov_);
        const float dg = (gov_ - g0) * step;
        for (int i = 0; i < n; ++i)
        {
            const float g = g0 + dg * (float)(i + 1);
            // resonances are peaky: a soft ceiling at 0.85 keeps room above them
            outL[i] = kTop * softLimit(l[i] * g * (1.0f / kTop));
            outR[i] = kTop * softLimit(r[i] * g * (1.0f / kTop));
        }
        fresh_ = false;
    }

private:
    static constexpr float kMakeup = 7.0f, kMakeupPower = 0.40f;
    static constexpr float kTiltDb = 24.0f;                             // low to high at Tilt 100 %
    static constexpr float kCeiling = 0.68f;                             // governor: wet power at most this times the input's
    static constexpr float kTop = 0.68f;                                // scales softLimit: straight to 0.48, never above 0.85

    struct Res
    {
        bool on = false;
        float offset = 0.0f;                                            // octaves at Random 100 %
        float target = 9.0f, pitch = 9.0f;                              // log2(Hz)
        float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, k = 1.0f, ic1 = 0.0f, ic2 = 0.0f;
        float gl = 0.0f, gr = 0.0f, glT = 0.0f, grT = 0.0f;
    };

    float draw() { return -1.0f + 1.5849625f * rng_.f(); }              // an octave down .. a fifth up

    // the nearest note of the scale (on A, A = 440 Hz) that lies inside lo .. hi, as log2(Hz)
    static float snap(float pitch, int scale, float lo, float hi)
    {
        static constexpr unsigned kMask[6] = { 0xfffu,
            0xfffu,                                                                 // chromatic
            1u << 0 | 1u << 2 | 1u << 4 | 1u << 5 | 1u << 7 | 1u << 9 | 1u << 11,   // major
            1u << 0 | 1u << 2 | 1u << 3 | 1u << 5 | 1u << 7 | 1u << 8 | 1u << 10,   // minor
            1u << 0 | 1u << 2 | 1u << 4 | 1u << 7 | 1u << 9,                        // major pentatonic
            1u << 0 | 1u << 7 };                                                    // fifths
        const float a4 = 8.7813597f;                                                // log2(440)
        const float semi = 12.0f * (pitch - a4);
        const int base = (int)std::floor(semi);
        float best = pitch, bestDist = 1.0e9f;
        for (int s = base - 12; s <= base + 13; ++s)
        {
            if (!(kMask[scale] >> (((s % 12) + 12) % 12) & 1u)) continue;
            const float p = a4 + (float)s * (1.0f / 12.0f);
            const float dist = std::fabs((float)s - semi);
            if (p >= lo && p <= hi && dist < bestDist) { bestDist = dist; best = p; }
        }
        return best;
    }

    void retarget(float center, float span, int count, float curve, float random, float stereo, float tilt, int scale)
    {
        const float minP = std::log2(40.0f), maxP = std::log2(0.45f * fs_);
        const float c = std::log2(center);
        const float lo = clampf(c - 0.5f * span, minP, maxP), hi = clampf(c + 0.5f * span, minP, maxP);
        const float loHz = std::pow(2.0f, lo), hiHz = std::pow(2.0f, hi);
        float power = 0.0f;
        float g[kMaxFilters];
        for (int k = 0; k < count; ++k)
        {
            Res& z = res_[k];
            const float u = (float)k / (float)(count - 1);
            float p;
            if (curve > 0.0f) p = lerp(lerp(lo, hi, u), std::log2(lerp(loHz, hiHz, u)), curve);
            else p = lerp(lo, hi, curve < 0.0f ? std::pow(u, 1.0f - 2.0f * curve) : u);
            p = clampf(p + random * z.offset, minP, maxP);
            if (scale > 0) p = snap(p, scale, minP, maxP);
            z.target = p;
            g[k] = dbToGain(tilt * kTiltDb * (u - 0.5f));
            power += g[k] * g[k];
        }
        const float norm = 1.0f / std::sqrt(power);
        for (int k = 0; k < kMaxFilters; ++k)
        {
            Res& z = res_[k];
            z.glT = z.grT = 0.0f;
            if (k >= count) continue;
            // left, right, right, left, ...: low and high end up on both sides
            const float side = ((k + 1) >> 1 & 1) ? 1.0f : -1.0f;
            // bass stays near the middle, the rest is scattered
            const float bass = clampf((std::pow(2.0f, z.target) - 60.0f) / 700.0f, 0.15f, 1.0f);
            const float spread = bass * (0.55f + 0.45f * std::fmod((float)(k >> 1) * 0.618034f, 1.0f));
            float pl, pr;
            panGains(side * stereo * spread, pl, pr);
            // music falls by about 3 dB per octave, and every resonator is equally narrow in Hz: give the high ones back
            const float colour = clampf(std::sqrt(std::pow(2.0f, z.target) / 500.0f), 0.6f, 3.0f);
            z.glT = g[k] * norm * colour * pl;
            z.grT = g[k] * norm * colour * pr;
        }
    }

    void coefficients(Res& z) const
    {
        const float hz = clampf(std::pow(2.0f, z.pitch), 40.0f, 0.45f * fs_);
        const float g = std::tan(kPi * hz / fs_);
        // k from the wanted pole radius; never below a Q of one half (the very short, very low end)
        z.k = std::min(2.0f, (1.0f - r2_) * (1.0f + g * g) / (g * (1.0f + r2_)));
        z.a1 = 1.0f / (1.0f + g * (g + z.k));
        z.a2 = g * z.a1;
        z.a3 = g * z.a2;
    }

    float fs_ = 44100.0f;
    Res res_[kMaxFilters];
    Rng rng_;
    float clock_ = 1.0f, res01_ = 0.0f, r2_ = 0.0f, makeup_ = 1.0f, lastMakeup_ = 1.0f, drive_ = 1.0f;
    float key_[8] = {};
    int count_ = 0;
    float inPow_ = 0.0f, held_ = 0.0f, outPow_ = 0.0f, gov_ = 1.0f;
    bool fresh_ = true, dirty_ = true, governed_ = true;
};

}  // namespace rsn

#endif  // RSN_ENGINE_H
